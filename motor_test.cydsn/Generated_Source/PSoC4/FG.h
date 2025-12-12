/*******************************************************************************
* File Name: FG.h  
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

#if !defined(CY_PINS_FG_H) /* Pins FG_H */
#define CY_PINS_FG_H

#include "cytypes.h"
#include "cyfitter.h"
#include "FG_aliases.h"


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
} FG_BACKUP_STRUCT;

/** @} structures */


/***************************************
*        Function Prototypes             
***************************************/
/**
* \addtogroup group_general
* @{
*/
uint8   FG_Read(void);
void    FG_Write(uint8 value);
uint8   FG_ReadDataReg(void);
#if defined(FG__PC) || (CY_PSOC4_4200L) 
    void    FG_SetDriveMode(uint8 mode);
#endif
void    FG_SetInterruptMode(uint16 position, uint16 mode);
uint8   FG_ClearInterrupt(void);
/** @} general */

/**
* \addtogroup group_power
* @{
*/
void FG_Sleep(void); 
void FG_Wakeup(void);
/** @} power */


/***************************************
*           API Constants        
***************************************/
#if defined(FG__PC) || (CY_PSOC4_4200L) 
    /* Drive Modes */
    #define FG_DRIVE_MODE_BITS        (3)
    #define FG_DRIVE_MODE_IND_MASK    (0xFFFFFFFFu >> (32 - FG_DRIVE_MODE_BITS))

    /**
    * \addtogroup group_constants
    * @{
    */
        /** \addtogroup driveMode Drive mode constants
         * \brief Constants to be passed as "mode" parameter in the FG_SetDriveMode() function.
         *  @{
         */
        #define FG_DM_ALG_HIZ         (0x00u) /**< \brief High Impedance Analog   */
        #define FG_DM_DIG_HIZ         (0x01u) /**< \brief High Impedance Digital  */
        #define FG_DM_RES_UP          (0x02u) /**< \brief Resistive Pull Up       */
        #define FG_DM_RES_DWN         (0x03u) /**< \brief Resistive Pull Down     */
        #define FG_DM_OD_LO           (0x04u) /**< \brief Open Drain, Drives Low  */
        #define FG_DM_OD_HI           (0x05u) /**< \brief Open Drain, Drives High */
        #define FG_DM_STRONG          (0x06u) /**< \brief Strong Drive            */
        #define FG_DM_RES_UPDWN       (0x07u) /**< \brief Resistive Pull Up/Down  */
        /** @} driveMode */
    /** @} group_constants */
#endif

/* Digital Port Constants */
#define FG_MASK               FG__MASK
#define FG_SHIFT              FG__SHIFT
#define FG_WIDTH              1u

/**
* \addtogroup group_constants
* @{
*/
    /** \addtogroup intrMode Interrupt constants
     * \brief Constants to be passed as "mode" parameter in FG_SetInterruptMode() function.
     *  @{
     */
        #define FG_INTR_NONE      ((uint16)(0x0000u)) /**< \brief Disabled             */
        #define FG_INTR_RISING    ((uint16)(0x5555u)) /**< \brief Rising edge trigger  */
        #define FG_INTR_FALLING   ((uint16)(0xaaaau)) /**< \brief Falling edge trigger */
        #define FG_INTR_BOTH      ((uint16)(0xffffu)) /**< \brief Both edge trigger    */
    /** @} intrMode */
/** @} group_constants */

/* SIO LPM definition */
#if defined(FG__SIO)
    #define FG_SIO_LPM_MASK       (0x03u)
#endif

/* USBIO definitions */
#if !defined(FG__PC) && (CY_PSOC4_4200L)
    #define FG_USBIO_ENABLE               ((uint32)0x80000000u)
    #define FG_USBIO_DISABLE              ((uint32)(~FG_USBIO_ENABLE))
    #define FG_USBIO_SUSPEND_SHIFT        CYFLD_USBDEVv2_USB_SUSPEND__OFFSET
    #define FG_USBIO_SUSPEND_DEL_SHIFT    CYFLD_USBDEVv2_USB_SUSPEND_DEL__OFFSET
    #define FG_USBIO_ENTER_SLEEP          ((uint32)((1u << FG_USBIO_SUSPEND_SHIFT) \
                                                        | (1u << FG_USBIO_SUSPEND_DEL_SHIFT)))
    #define FG_USBIO_EXIT_SLEEP_PH1       ((uint32)~((uint32)(1u << FG_USBIO_SUSPEND_SHIFT)))
    #define FG_USBIO_EXIT_SLEEP_PH2       ((uint32)~((uint32)(1u << FG_USBIO_SUSPEND_DEL_SHIFT)))
    #define FG_USBIO_CR1_OFF              ((uint32)0xfffffffeu)
#endif


/***************************************
*             Registers        
***************************************/
/* Main Port Registers */
#if defined(FG__PC)
    /* Port Configuration */
    #define FG_PC                 (* (reg32 *) FG__PC)
#endif
/* Pin State */
#define FG_PS                     (* (reg32 *) FG__PS)
/* Data Register */
#define FG_DR                     (* (reg32 *) FG__DR)
/* Input Buffer Disable Override */
#define FG_INP_DIS                (* (reg32 *) FG__PC2)

/* Interrupt configuration Registers */
#define FG_INTCFG                 (* (reg32 *) FG__INTCFG)
#define FG_INTSTAT                (* (reg32 *) FG__INTSTAT)

/* "Interrupt cause" register for Combined Port Interrupt (AllPortInt) in GSRef component */
#if defined (CYREG_GPIO_INTR_CAUSE)
    #define FG_INTR_CAUSE         (* (reg32 *) CYREG_GPIO_INTR_CAUSE)
#endif

/* SIO register */
#if defined(FG__SIO)
    #define FG_SIO_REG            (* (reg32 *) FG__SIO)
#endif /* (FG__SIO_CFG) */

/* USBIO registers */
#if !defined(FG__PC) && (CY_PSOC4_4200L)
    #define FG_USB_POWER_REG       (* (reg32 *) CYREG_USBDEVv2_USB_POWER_CTRL)
    #define FG_CR1_REG             (* (reg32 *) CYREG_USBDEVv2_CR1)
    #define FG_USBIO_CTRL_REG      (* (reg32 *) CYREG_USBDEVv2_USB_USBIO_CTRL)
#endif    
    
    
/***************************************
* The following code is DEPRECATED and 
* must not be used in new designs.
***************************************/
/**
* \addtogroup group_deprecated
* @{
*/
#define FG_DRIVE_MODE_SHIFT       (0x00u)
#define FG_DRIVE_MODE_MASK        (0x07u << FG_DRIVE_MODE_SHIFT)
/** @} deprecated */

#endif /* End Pins FG_H */


/* [] END OF FILE */
