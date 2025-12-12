/*******************************************************************************
* File Name: Speed_button.h  
* Version 2.20
*
* Description:
*  This file contains the Alias definitions for Per-Pin APIs in cypins.h. 
*  Information on using these APIs can be found in the System Reference Guide.
*
* Note:
*
********************************************************************************
* Copyright 2008-2015, Cypress Semiconductor Corporation.  All rights reserved.
* You may use this file only in accordance with the license, terms, conditions, 
* disclaimers, and limitations in the end user license agreement accompanying 
* the software package with which this file was provided.
*******************************************************************************/

#if !defined(CY_PINS_Speed_button_ALIASES_H) /* Pins Speed_button_ALIASES_H */
#define CY_PINS_Speed_button_ALIASES_H

#include "cytypes.h"
#include "cyfitter.h"
#include "cypins.h"


/***************************************
*              Constants        
***************************************/
#define Speed_button_0			(Speed_button__0__PC)
#define Speed_button_0_PS		(Speed_button__0__PS)
#define Speed_button_0_PC		(Speed_button__0__PC)
#define Speed_button_0_DR		(Speed_button__0__DR)
#define Speed_button_0_SHIFT	(Speed_button__0__SHIFT)
#define Speed_button_0_INTR	((uint16)((uint16)0x0003u << (Speed_button__0__SHIFT*2u)))

#define Speed_button_INTR_ALL	 ((uint16)(Speed_button_0_INTR))


#endif /* End Pins Speed_button_ALIASES_H */


/* [] END OF FILE */
