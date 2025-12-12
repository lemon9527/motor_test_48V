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

// PID控制参数 - 平衡稳定性和响应性
float pid_kp = 0.002f;     // 比例系数 (适度增加)
float pid_ki = 0.0003f;    // 积分系数 (适度增加)
float pid_kd = 0.002f;     // 微分系数 (适度增加)
float pid_integral = 0;    // 积分累积
float pid_last_error = 0;  // 上次误差

// 添加FG信号滤波 - 大幅增加滤波深度减少噪声
#define FG_FILTER_SIZE 20  // 从15增加到20
static float rpm_history[FG_FILTER_SIZE] = {0};
static uint8_t rpm_history_index = 0;
static uint8_t rpm_history_valid_count = 0;

uint16_t Debug_Uart_Send_timer_reload = 200;   //measurement rate should below 10S
uint16_t PID_Control_Timer_Reload = 20;  // PID控制周期 100ms (20 * 5ms)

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
    if(PID_Control_Timer_Reload)                      PID_Control_Timer_Reload--;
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

// PID闭环控制函数 - 优化版
void PID_Speed_Control(void)
{
    float error = target_rpm - current_rpm;
    
    // 如果目标转速为0或FG信号无效，直接返回
    if(target_rpm < 100 || current_rpm < 100 || current_rpm > 2000) {
        pid_integral = 0;
        pid_last_error = 0;
        return;
    }
    
    uint16_t period = PWM_Motor_ReadPeriod();
    
    // 误差过大时使用简单控制
    if(error > 400 || error < -400) {
        pid_integral = 0;
        pid_last_error = 0;
        
        if(error < -400) {
            uint16_t min_compare = (uint16_t)((float)period * 10.0f / 100.0f);
            PWM_Motor_WriteCompare(min_compare);
        } else if(error > 400) {
            float target_duty = RPM_to_Duty(target_rpm);
            uint16_t target_compare = (uint16_t)((float)period * target_duty / 100.0f);
            PWM_Motor_WriteCompare(target_compare);
        }
        
        return;
    }
    
    // 改进的渐变死区：
    // 误差 < 5 RPM: 不响应
    // 误差 5-30 RPM: 渐变响应（从20%到100%）
    // 误差 > 30 RPM: 全力响应
    float error_scale = 1.0f;
    float abs_error = (error > 0) ? error : -error;
    
    if(abs_error < 5) {
        // 完全死区，避免在目标附近抖动
        return;
    }
    else if(abs_error < 30) {
        // 渐变区域：5-30 RPM
        // 在5 RPM时响应20%，在30 RPM时响应100%
        error_scale = 0.2f + 0.8f * (abs_error - 5.0f) / 25.0f;
    }
    // else: error_scale = 1.0f (全力响应)
    
    // 积分项（带抗饱和）- 大幅降低上限
    pid_integral += error * error_scale;
    if(pid_integral > 100) pid_integral = 100;
    if(pid_integral < -100) pid_integral = -100;
    
    // 微分项
    float derivative = error - pid_last_error;
    pid_last_error = error;
    
    // PID输出（单位：Duty%的变化量）- 应用渐变系数
    float pid_output = (pid_kp * error + pid_ki * pid_integral + pid_kd * derivative) * error_scale;
    
    // 严格限制单次调整量避免振荡
    if(pid_output > 0.5f) pid_output = 0.5f;
    if(pid_output < -0.5f) pid_output = -0.5f;
    
    // 获取当前Duty并调整
    uint16_t current_compare = PWM_Motor_ReadCompare();
    float current_duty = (float)current_compare * 100.0f / period;
    
    // 应用PID输出
    float new_duty = current_duty + pid_output;
    
    // 特殊处理：如果当前Duty很低(<10%)且误差为正(需要加速)，强制提升到目标Duty
    if(current_duty < 10.0f && error > 50) {
        float target_duty = RPM_to_Duty(target_rpm);
        if(target_duty > new_duty) {
            new_duty = target_duty * 0.8f;  // 先到目标的80%
            printf("Low speed boost to %.1f%%\r\n", new_duty);
        }
    }
    
    // 限制在10%~95%范围内 - 提高下限避免电机无法启动
    if(new_duty < 10.0f) new_duty = 10.0f;
    if(new_duty > 95.0f) new_duty = 95.0f;
    
    // 更新PWM - 确保至少有最小值
    uint16_t new_compare = (uint16_t)((float)period * new_duty / 100.0f + 0.5f);  // 四舍五入
    uint16_t min_compare = period / 10;  // 10%
    if(new_compare < min_compare) new_compare = min_compare;
    PWM_Motor_WriteCompare(new_compare);
}

// 设置电机转速（RPM）- 修改为闭环控制
void Set_Motor_RPM(float rpm)
{
    float old_target = target_rpm;
    target_rpm = rpm;
    
    // 重置PID参数
    pid_integral = 0;
    pid_last_error = 0;
    
    // 判断是否有显著的转速变化
    if(old_target > 0 && (rpm < old_target * 0.7f || rpm > old_target * 1.3f)) {
        // 转速变化较大时，部分清理滤波器，加快响应
        // 只保留最近3个样本，其余清零
        if(rpm_history_valid_count > 3) {
            for(uint8_t i = 3; i < FG_FILTER_SIZE; i++) {
                rpm_history[i] = 0;
            }
            rpm_history_valid_count = 3;
        }
        printf("Speed change detected, filter adjusted\r\n");
    }
    
    // 判断是大幅降速还是其他情况
    if(old_target > 0 && rpm < old_target * 0.7f) {
        // 大幅降速：直接设置最小Duty
        uint16_t period = PWM_Motor_ReadPeriod();
        uint16_t compare = (uint16_t)((float)period * 10.0f / 100.0f);
        uint16_t min_compare = period / 10;  // 10%
        if(compare < min_compare) compare = min_compare;
        PWM_Motor_WriteCompare(compare);
        printf("Target RPM: %d, Large decrease, Set Duty to 10%%\r\n", (int)rpm);
    } else {
        // 正常情况：设置预估Duty
        float duty = RPM_to_Duty(rpm);
        uint16_t period = PWM_Motor_ReadPeriod();
        uint16_t compare = (uint16_t)((float)period * duty / 100.0f);
        PWM_Motor_WriteCompare(compare);
        
        char buffer[64];
        sprintf(buffer, "Target RPM: %d, Initial Duty: %d%%\r\n", 
                (int)rpm, (int)duty);
        UART_Debug_UartPutString(buffer);
    }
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
                Set_Motor_RPM(1488);  // 1488 rpm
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

    printf("Start Motor test with PID control...\r\n");
    printf("PID: Kp=%d, Ki=%d, Kd=%d (x10000)\r\n", 
           (int)(pid_kp*10000), (int)(pid_ki*10000), (int)(pid_kd*10000));
    printf("Deadzone: <5 RPM no action, 5-30 RPM gradual (20%%-100%%)\r\n");
    
    Set_Motor_RPM(592);
    CyDelay(2000);

    for(;;)
    {
        Read_Button_status();

        // PID闭环控制 - 每100ms执行一次
        if(!PID_Control_Timer_Reload)
        {
            PID_Speed_Control();
            PID_Control_Timer_Reload = 20;
        }
        
        if(!Debug_Uart_Send_timer_reload)
        {
            uint16_t current_compare = PWM_Motor_ReadCompare();
            uint16_t period = PWM_Motor_ReadPeriod();
            float actual_duty = (float)current_compare * 100.0f / period;
            int int_integral = (int)pid_integral;
            
            printf("Tgt:%d, Act:%d, Err:%d, Duty:%d.%d%%, Cmp:%d, I:%d\r\n", 
                   (int)target_rpm, (int)current_rpm, 
                   (int)(target_rpm - current_rpm), 
                   (int)actual_duty, (int)(actual_duty*10)%10, 
                   current_compare, int_integral);
            
            Debug_Uart_Send_timer_reload = 200;
        }
        
        CyDelay(5);
    }
}

/* [] END OF FILE */
