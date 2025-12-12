/*******************************************************************************
* File Name: Speed_button.h  
* Version 2.20
*
* Description:
*  This file contains Pin function prototypes and register defines
*
********************************************************************************
* Copyright 2008-2015, Cypress Semiconductor Corporation.  All rights reserved.
* You may use this file only in accordance with the license, terms, conditions, 
* disclaimers, and limitations in the end user license agreement accompanying 
* the software package with which this file was provided.
*******************************************************************************/

#if !defined(CY_PINS_Speed_button_H) /* Pins Speed_button_H */
#define CY_PINS_Speed_button_H

#include "cytypes.h"
#include "cyfitter.h"
#include "Speed_button_aliases.h"


/***************************************
*     Data Struct Definitions
***************************************/

/**
* \addtogroup group_structures
* @{
*/
    
/* Structure for sleep mode support */
typedef struct
{
    uint32 pcState; /**< State of the port control register */
    uint32 sioState; /**< State of the SIO configuration */
    uint32 usbState; /**< State of the USBIO regulator */
} Speed_button_BACKUP_STRUCT;

/** @} structures */


/***************************************
*        Function Prototypes             
***************************************/
/**
* \addtogroup group_general
* @{
*/
uint8   Speed_button_Read(void);
void    Speed_button_Write(uint8 value);
uint8   Speed_button_ReadDataReg(void);
#if defined(Speed_button__PC) || (CY_PSOC4_4200L) 
    void    Speed_button_SetDriveMode(uint8 mode);
#endif
void    Speed_button_SetInterruptMode(uint16 position, uint16 mode);
uint8   Speed_button_ClearInterrupt(void);
/** @} general */

/**
* \addtogroup group_power
* @{
*/
void Speed_button_Sleep(void); 
void Speed_button_Wakeup(void);
/** @} power */


/***************************************
*           API Constants        
***************************************/
#if defined(Speed_button__PC) || (CY_PSOC4_4200L) 
    /* Drive Modes */
    #define Speed_button_DRIVE_MODE_BITS        (3)
    #define Speed_button_DRIVE_MODE_IND_MASK    (0xFFFFFFFFu >> (32 - Speed_button_DRIVE_MODE_BITS))

    /**
    * \addtogroup group_constants
    * @{
    */
        /** \addtogroup driveMode Drive mode constants
         * \brief Constants to be passed as "mode" parameter in the Speed_button_SetDriveMode() function.
         *  @{
         */
        #define Speed_button_DM_ALG_HIZ         (0x00u) /**< \brief High Impedance Analog   */
        #define Speed_button_DM_DIG_HIZ         (0x01u) /**< \brief High Impedance Digital  */
        #define Speed_button_DM_RES_UP          (0x02u) /**< \brief Resistive Pull Up       */
        #define Speed_button_DM_RES_DWN         (0x03u) /**< \brief Resistive Pull Down     */
        #define Speed_button_DM_OD_LO           (0x04u) /**< \brief Open Drain, Drives Low  */
        #define Speed_button_DM_OD_HI           (0x05u) /**< \brief Open Drain, Drives High */
        #define Speed_button_DM_STRONG          (0x06u) /**< \brief Strong Drive            */
        #define Speed_button_DM_RES_UPDWN       (0x07u) /**< \brief Resistive Pull Up/Down  */
        /** @} driveMode */
    /** @} group_constants */
#endif

/* Digital Port Constants */
#define Speed_button_MASK               Speed_button__MASK
#define Speed_button_SHIFT              Speed_button__SHIFT
#define Speed_button_WIDTH              1u

/**
* \addtogroup group_constants
* @{
*/
    /** \addtogroup intrMode Interrupt constants
     * \brief Constants to be passed as "mode" parameter in Speed_button_SetInterruptMode() function.
     *  @{
     */
        #define Speed_button_INTR_NONE      ((uint16)(0x0000u)) /**< \brief Disabled             */
        #define Speed_button_INTR_RISING    ((uint16)(0x5555u)) /**< \brief Rising edge trigger  */
        #define Speed_button_INTR_FALLING   ((uint16)(0xaaaau)) /**< \brief Falling edge trigger */
        #define Speed_button_INTR_BOTH      ((uint16)(0xffffu)) /**< \brief Both edge trigger    */
    /** @} intrMode */
/** @} group_constants */

/* SIO LPM definition */
#if defined(Speed_button__SIO)
    #define Speed_button_SIO_LPM_MASK       (0x03u)
#endif

/* USBIO definitions */
#if !defined(Speed_button__PC) && (CY_PSOC4_4200L)
    #define Speed_button_USBIO_ENABLE               ((uint32)0x80000000u)
    #define Speed_button_USBIO_DISABLE              ((uint32)(~Speed_button_USBIO_ENABLE))
    #define Speed_button_USBIO_SUSPEND_SHIFT        CYFLD_USBDEVv2_USB_SUSPEND__OFFSET
    #define Speed_button_USBIO_SUSPEND_DEL_SHIFT    CYFLD_USBDEVv2_USB_SUSPEND_DEL__OFFSET
    #define Speed_button_USBIO_ENTER_SLEEP          ((uint32)((1u << Speed_button_USBIO_SUSPEND_SHIFT) \
                                                        | (1u << Speed_button_USBIO_SUSPEND_DEL_SHIFT)))
    #define Speed_button_USBIO_EXIT_SLEEP_PH1       ((uint32)~((uint32)(1u << Speed_button_USBIO_SUSPEND_SHIFT)))
    #define Speed_button_USBIO_EXIT_SLEEP_PH2       ((uint32)~((uint32)(1u << Speed_button_USBIO_SUSPEND_DEL_SHIFT)))
    #define Speed_button_USBIO_CR1_OFF              ((uint32)0xfffffffeu)
#endif


/***************************************
*             Registers        
***************************************/
/* Main Port Registers */
#if defined(Speed_button__PC)
    /* Port Configuration */
    #define Speed_button_PC                 (* (reg32 *) Speed_button__PC)
#endif
/* Pin State */
#define Speed_button_PS                     (* (reg32 *) Speed_button__PS)
/* Data Register */
#define Speed_button_DR                     (* (reg32 *) Speed_button__DR)
/* Input Buffer Disable Override */
#define Speed_button_INP_DIS                (* (reg32 *) Speed_button__PC2)

/* Interrupt configuration Registers */
#define Speed_button_INTCFG                 (* (reg32 *) Speed_button__INTCFG)
#define Speed_button_INTSTAT                (* (reg32 *) Speed_button__INTSTAT)

/* "Interrupt cause" register for Combined Port Interrupt (AllPortInt) in GSRef component */
#if defined (CYREG_GPIO_INTR_CAUSE)
    #define Speed_button_INTR_CAUSE         (* (reg32 *) CYREG_GPIO_INTR_CAUSE)
#endif

/* SIO register */
#if defined(Speed_button__SIO)
    #define Speed_button_SIO_REG            (* (reg32 *) Speed_button__SIO)
#endif /* (Speed_button__SIO_CFG) */

/* USBIO registers */
#if !defined(Speed_button__PC) && (CY_PSOC4_4200L)
    #define Speed_button_USB_POWER_REG       (* (reg32 *) CYREG_USBDEVv2_USB_POWER_CTRL)
    #define Speed_button_CR1_REG             (* (reg32 *) CYREG_USBDEVv2_CR1)
    #define Speed_button_USBIO_CTRL_REG      (* (reg32 *) CYREG_USBDEVv2_USB_USBIO_CTRL)
#endif    
    
    
/***************************************
* The following code is DEPRECATED and 
* must not be used in new designs.
***************************************/
/**
* \addtogroup group_deprecated
* @{
*/
#define Speed_button_DRIVE_MODE_SHIFT       (0x00u)
#define Speed_button_DRIVE_MODE_MASK        (0x07u << Speed_button_DRIVE_MODE_SHIFT)
/** @} deprecated */

#endif /* End Pins Speed_button_H */


/* [] END OF FILE */
