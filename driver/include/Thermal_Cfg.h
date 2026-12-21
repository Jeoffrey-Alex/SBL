/*=================================================================================================
*   Project              : AUTOSAR 4.4 MCAL
*   Platform             : M57
*   Peripheral           : Thermal
*   Dependencies         : none
*
*
*   (c) Copyright (c) 2019-2024 Axera Semiconductor, Inc.
*       Copyright 2019-2024 AXERA.
*   All Rights Reserved.
=================================================================================================*/

#ifndef THERMAL_CFG_H
#define THERMAL_CFG_H

/**
*   @file
*   @implements Thermal_Cfg.h_Artifact
*   @addtogroup cdd Thermal Driver Configuration
*   @{
*/

#ifdef __cplusplus
extern "C"{
#endif

/*==================================================================================================
                                         INCLUDE FILES
 1) system and project includes
 2) needed interfaces from external units
 3) internal and external interfaces from this unit
==================================================================================================*/

#ifdef PRODUCT_AUTOSAR
#include "Platform_Types.h"
#include "Mcal.h"
#include "Diag_Cfg.h"
#endif

#ifdef PRODUCT_BARE_DEMO
#include "Diag_Cfg.h"
#endif

/*==================================================================================================
*                              SOURCE FILE VERSION INFORMATION
==================================================================================================*/

/*==================================================================================================
*                                     FILE VERSION CHECKS
==================================================================================================*/

/*==================================================================================================
*                                      DEFINES AND MACROS
==================================================================================================*/
/* thm trigger hardware reset function switch */
#define THERMAL_ABORT_EN         (STD_OFF)

/*thermal temp low 80*/
#define THERMAL_TEMP_LOW         80000
/*thermal temp median 105*/
#define THERMAL_TEMP_MEDIAN      105000

/* Trigger thm abort function at this temperature value, hardware will perform a chip-level reset, 120 */
#define THERMAL_TEMP_HIGH        120000

#if (CONFIG_ADC_AXERA_STL == STD_ON)
/* Trigger STL software to report high temperature warning, 115 */
#define THM_TRIGGER_REPORT_TEMP  115000
/* thermal upper rang limit 125*/
#define THM_UPPER_RANGE_LIMIT    125000
/* thermal low rang limit -40 */
#define THM_LOW_RANGE_LIMIT      -40000
/*thermal software redundance diff value*/
#define THM_REDUNDANCE_DIFF (50 * 1000)
#endif

/*==================================================================================================
*                                STRUCTURES AND OTHER TYPEDEFS
==================================================================================================*/

/*==================================================================================================
*                                GLOBAL VARIABLE DECLARATIONS
==================================================================================================*/

/*==================================================================================================
                                       GLOBAL CONSTANTS
==================================================================================================*/

/*==================================================================================================
*                                    FUNCTION PROTOTYPES
==================================================================================================*/

#ifdef __cplusplus
}
#endif

/** @} */

#endif /* THERMAL_CFG_H */
