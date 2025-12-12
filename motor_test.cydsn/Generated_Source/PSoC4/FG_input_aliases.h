/*******************************************************************************
* File Name: FG_input.h  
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

#if !defined(CY_PINS_FG_input_ALIASES_H) /* Pins FG_input_ALIASES_H */
#define CY_PINS_FG_input_ALIASES_H

#include "cytypes.h"
#include "cyfitter.h"
#include "cypins.h"


/***************************************
*              Constants        
***************************************/
#define FG_input_0			(FG_input__0__PC)
#define FG_input_0_PS		(FG_input__0__PS)
#define FG_input_0_PC		(FG_input__0__PC)
#define FG_input_0_DR		(FG_input__0__DR)
#define FG_input_0_SHIFT	(FG_input__0__SHIFT)
#define FG_input_0_INTR	((uint16)((uint16)0x0003u << (FG_input__0__SHIFT*2u)))

#define FG_input_INTR_ALL	 ((uint16)(FG_input_0_INTR))


#endif /* End Pins FG_input_ALIASES_H */


/* [] END OF FILE */
