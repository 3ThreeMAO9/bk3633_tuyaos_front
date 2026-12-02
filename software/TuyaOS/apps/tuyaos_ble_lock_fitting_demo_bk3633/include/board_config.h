/**
 * @file board_config.h
 * @brief This is board_config file
 * @version 1.0
 * @date 2022-12-01
 *
 * @copyright Copyright 2021-2023 Tuya Inc. All Rights Reserved.
 *
 */

#ifndef __BOARD_CONFIG_H__
#define __BOARD_CONFIG_H__

#include "tuya_cloud_types.h"
#include "tuya_error_code.h"

#ifdef __cplusplus
extern "C" {
#endif

/***********************************************************************
 ********************* constant ( macro and enum ) *********************
 **********************************************************************/
// TODO... Here, add macro definitions related to the door lock peripherals, such as pin mappings, etc.
#if (BLE_PLATFORM_BK3633)   //tuya demo board io mapping
#define BS1_PIN_ID                      ( TUYA_GPIO_NUM_33 )
#endif
#if (BLE_PLATFORM_GR551X)   //tuya demo board io mapping
#define VBAT_ADC_CHANNEL                ( 2 ) //M2 msio0/1 default used for uart log

#define BS1_PIN_ID                      ( TUYA_GPIO_NUM_32 )    //GR5515 AON_GPIO0-AON_GPIO7      -->  [TUYA_GPIO_NUM_32 - TUYA_GPIO_NUM_39]
#endif
#if (BLE_PLATFORM_FR801X)   //tuya demo board io mapping
#define BS1_PIN_ID                      ( TUYA_GPIO_NUM_14 )    //FR8018 PB6
#endif

/***********************************************************************
 ********************* struct ******************************************
 **********************************************************************/


/***********************************************************************
 ********************* variable ****************************************
 **********************************************************************/


/***********************************************************************
 ********************* function ****************************************
 **********************************************************************/


#ifdef __cplusplus
}
#endif

#endif /* __BOARD_CONFIG_H__ */

