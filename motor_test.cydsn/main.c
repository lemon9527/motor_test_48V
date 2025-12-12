/* ========================================
 *
 * Copyright YOUR COMPANY, THE YEAR
 * All Rights Reserved
 * UNPUBLISHED, LICENSED SOFTWARE.
 *
 * CONFIDENTIAL AND PROPRIETARY INFORMATION
 * WHICH IS THE PROPERTY OF your company.
 *
 * ========================================
*/
#include "project.h"
#include <stdio.h>
#include <string.h>

// Defines for True/Faulse
#ifndef TRUE
    #define TRUE 1 90
#endif
#ifndef FALSE
    #define FALSE 0
#endif

volatile float current_rpm = 0;
volatile float current_fg_freq = 0;
float target_rpm = 0;

// 添加FG信号滤波
#define FG_FILTER_SIZE 20  // 从15增加到20
static float rpm_history[FG_FILTER_SIZE] = {0};
static uint8_t rpm_history_index = 0;
static uint8_t rpm_history_valid_count = 0;

// 调试变量：用于显示原始FG数据
uint32_t debug_period = 0;
float debug_instant_rpm = 0;

uint16_t Debug_Uart_Send_timer_reload = 200;   //measurement rate should below 10S
uint16_t Speed_Control_Timer_Reload = 20;  // 速度控制周期 100ms (20 * 5ms)

uint16_t Speed_Button_Debounce_Timer_Reload = 0;
uint8_t speed_button_flag = 0;
uint8_t speed_button_toggle = FALSE;

uint8_t speed_button_state = 0;

/* For GCC compiler revise _write() function for printf functionality */
int _write(int file, char *ptr, int len)
{
    int i;
    file = file;
    for (i = 0; i < len; i++)
    {
        UART_Debug_UartPutChar(*ptr++);
    }
    return len;
}
void Five_ms_ISR(){
    if(Speed_Button_Debounce_Timer_Reload)            Speed_Button_Debounce_Timer_Reload--;
    if(Debug_Uart_Send_timer_reload)                  Debug_Uart_Send_timer_reload--;
    if(Speed_Control_Timer_Reload)                    Speed_Control_Timer_Reload--;
}

void SysTickISRCallback(){// 1ms interrupt service routing
    
    static unsigned char FiveMsCount = 0;
    FiveMsCount ++;
    if(FiveMsCount == 5)
    {
        FiveMsCount = 0;
        Five_ms_ISR();
    }
}

CY_ISR(TCPWM_Capture_ISR)
{
    static uint32_t last_capture = 0;
    uint32_t current_capture = Timer_ReadCapture();
    
    Timer_ClearInterrupt(Timer_INTR_MASK_CC_MATCH);
    
    uint32_t period;
    
    if(current_capture >= last_capture) {
        period = current_capture - last_capture;
    } else {
        period = (0xFFFF - last_capture) + current_capture + 1;
    }

    last_capture = current_capture;

    // 扩大period范围以支持低速
    // 592 RPM = 49 Hz，period约 = 1000000/49 ≈ 20400
    // 1488 RPM = 124 Hz，period约 = 1000000/124 ≈ 8065
    
    if(period > 50 && period < 30000) {  // 扩大到30000
        float instant_freq = (float)1000000 / period;
        float instant_rpm = instant_freq * 12;
        
        debug_period = period;
        debug_instant_rpm = instant_rpm;
        
        // 扩大RPM范围
        if(instant_rpm > 300 && instant_rpm < 2000) {
            // 滑动平均滤波
            rpm_history[rpm_history_index] = instant_rpm;
            rpm_history_index = (rpm_history_index + 1) % FG_FILTER_SIZE;
            
            if(rpm_history_valid_count < FG_FILTER_SIZE) {
                rpm_history_valid_count++;
            }
            
            // 计算平均值
            float sum = 0;
            for(uint8_t i = 0; i < rpm_history_valid_count; i++) {
                sum += rpm_history[i];
            }
            current_rpm = sum / rpm_history_valid_count;
            current_fg_freq = current_rpm / 12;
        }
    }
}

// 根据目标RPM计算PWM Duty (5% ~ 95%)
// RPM = 400 + (Duty - 5) * 17.78
float RPM_to_Duty(float rpm)
{
    float duty = (rpm - 400) / 17.78 + 5;
    
    // 限制在5%~95%范围内
    if(duty < 3.0f) duty = 3.0f;
    if(duty > 95.0f) duty = 95.0f;
    
    return duty;
}

// Bang-Bang闭环速度控制
void BangBang_Speed_Control(void)
{
    float error = target_rpm - current_rpm;
    
    // 如果目标转速为0或FG信号无效，直接返回
    if(target_rpm < 100 || current_rpm < 100 || current_rpm > 2000) {
        return;
    }
    
    uint16_t period = PWM_Motor_ReadPeriod();
    uint16_t current_compare = PWM_Motor_ReadCompare();
    float current_duty = (float)current_compare * 100.0f / period;
    
    float duty_change = 0;
    
    // Bang-Bang控制策略：根据误差大小分段调整
    if(error > 50) {
        // 误差很大，大幅增加
        duty_change = 2.0f;
    }
    else if(error > 20) {
        // 误差中等，中幅增加
        duty_change = 0.5f;
    }
    else if(error > 5) {
        // 误差小，小幅增加
        duty_change = 0.2f;
    }
    else if(error < -50) {
        // 误差很大，大幅减少
        duty_change = -2.0f;
    }
    else if(error < -20) {
        // 误差中等，中幅减少
        duty_change = -0.5f;
    }
    else if(error < -5) {
        // 误差小，小幅减少
        duty_change = -0.2f;
    }
    // else: 误差在 -5 ~ +5 之间，不调整（死区）
    
    // 应用调整
    float new_duty = current_duty + duty_change;
    
    // 限制duty范围 10% ~ 95%
    if(new_duty < 10.0f) new_duty = 10.0f;
    if(new_duty > 95.0f) new_duty = 95.0f;
    
    // 更新PWM
    uint16_t new_compare = (uint16_t)((float)period * new_duty / 100.0f + 0.5f);
    uint16_t min_compare = period / 10;  // 10%
    if(new_compare < min_compare) new_compare = min_compare;
    
    PWM_Motor_WriteCompare(new_compare);
}

// 设置电机转速（RPM）- 初始设置
void Set_Motor_RPM(float rpm)
{
    target_rpm = rpm;
    
    // 清空滤波器历史数据，避免旧数据干扰
    for(uint8_t i = 0; i < FG_FILTER_SIZE; i++) {
        rpm_history[i] = 0;
    }
    rpm_history_index = 0;
    rpm_history_valid_count = 0;
    
    // 设置初始预估duty
    float duty = RPM_to_Duty(rpm);
    uint16_t period = PWM_Motor_ReadPeriod();
    uint16_t compare = (uint16_t)((float)period * duty / 100.0f + 0.5f);
    
    // 限制最小值
    uint16_t min_compare = period / 10;  // 10%
    if(compare < min_compare) compare = min_compare;
    
    PWM_Motor_WriteCompare(compare);
    
    printf("Target RPM=%d, Initial Duty=%.1f%%, Compare=%d (filter cleared)\r\n", 
           (int)rpm, duty, compare);
}

void Read_Button_status()
{
    if(!Speed_button_Read())  // 按键按下（读到0）
    {
        if(!Speed_Button_Debounce_Timer_Reload)
        {
            speed_button_flag = 1;
        }
    }
    else  // 按键释放（读到1）
    {
        // 关键修改：只有在flag=1时才处理释放事件
        if(speed_button_flag == 1)
        {
            printf("Button up, flag=%d, toggle=%d\r\n", speed_button_flag, speed_button_toggle);
            speed_button_flag = 0;
            speed_button_toggle = 1;
            Speed_Button_Debounce_Timer_Reload = 10;
        }
    }
    
    // 处理按键事件：必须同时满足flag和toggle
    if(speed_button_flag && speed_button_toggle)
    {
        printf("button pressed...\r\n");
        if(speed_button_state < 4)  
            speed_button_state++;
        else                        
            speed_button_state = 0;
        
        printf("speed_button_state = %d\r\n", speed_button_state);
        
        switch(speed_button_state)
        {
            case 0:
                LED_R_Write(1);LED_G_Write(1);LED_B_Write(1);
                Set_Motor_RPM(592);  // 592 rpm
                printf("speed -> 0\r\n");
            break;
                
            case 1:
                LED_R_Write(0);LED_G_Write(1);LED_B_Write(1);
                Set_Motor_RPM(710);  // 710 rpm
                printf("speed -> 1\r\n");
            break;
                
            case 2:
                LED_R_Write(1);LED_G_Write(0);LED_B_Write(1);
                Set_Motor_RPM(816);  // 816 rpm
                printf("speed -> 2\r\n");
            break;
                
            case 3:
                LED_R_Write(1);LED_G_Write(1);LED_B_Write(0);
                Set_Motor_RPM(1000);  // 1000 rpm
                printf("speed -> 3\r\n");
            break;
                
            case 4:
                LED_R_Write(0);LED_G_Write(0);LED_B_Write(0);
                Set_Motor_RPM(1988);  // 1988 rpm
                printf("speed -> 4\r\n");
            break;
                
            default:
                break;        
        }
        speed_button_toggle = FALSE;
    }
}


int main(void)
{
    CyGlobalIntEnable; /* Enable global interrupts. */
    // Configure the SysTick timer to generate interrupt every 1 ms and start its operation.
    CySysTickStart();

    // Find unused callback slot. 
    unsigned char i;
    for (i = 0u; i < CY_SYS_SYST_NUM_OF_CALLBACKS; ++i)
    {
        if (CySysTickGetCallback(i) == NULL)
        {
            /* Set callback */
            CySysTickSetCallback(i, SysTickISRCallback);
            break;
        }
    }
    
    PWM_Motor_Start();
    // PWM时钟是1MHz:
    PWM_Motor_WritePeriod(999);  // 10KHz = 1MHz / 1000, 精度0.1%
    
    Timer_Start();
    isr_capture_StartEx(TCPWM_Capture_ISR);
    
    UART_Debug_Start();
    CyDelay(100);  // 等待UART稳定
    LED_R_Write(1);LED_G_Write(1);LED_B_Write(1);
    /* Place your initialization/startup code here (e.g. MyInst_Start()) */

    printf("Start Motor test with Bang-Bang control...\r\n");
    printf("Deadzone: +/-5 RPM, Step: 0.2%%-2.0%% based on error\r\n");
    
    Set_Motor_RPM(592);
    CyDelay(2000);

    for(;;)
    {
        Read_Button_status();

        // Bang-Bang闭环控制 - 已禁用，使用开环控制
        // if(!Speed_Control_Timer_Reload)
        // {
        //     BangBang_Speed_Control();
        //     Speed_Control_Timer_Reload = 20;
        // }
        
        if(!Debug_Uart_Send_timer_reload)
        {
            uint16_t current_compare = PWM_Motor_ReadCompare();
            uint16_t period = PWM_Motor_ReadPeriod();
            float actual_duty = (float)current_compare * 100.0f / period;
            int error = (int)(target_rpm - current_rpm);
            
            printf("Tgt:%d, Raw:%d, Flt:%d, Err:%d, Per:%d, Duty:%d.%d%%\r\n", 
                   (int)target_rpm, (int)debug_instant_rpm, (int)current_rpm, error,
                   (int)debug_period,
                   (int)actual_duty, (int)(actual_duty*10)%10);
            
            Debug_Uart_Send_timer_reload = 200;
        }
        
        CyDelay(5);
    }
}

/* [] END OF FILE */
