/**
 * @file tdd_lighting_gpio.h
 * @brief This is tdd_lighting_gpio file
 * @version 1.0
 * @date 2022-11-28
 *
 * @copyright Copyright 2021-2023 Tuya Inc. All Rights Reserved.
 *
 */

#ifndef __TDD_LIGHTING_GPIO_H__
#define __TDD_LIGHTING_GPIO_H__

#include "tuya_cloud_types.h"
#include "tuya_error_code.h"
#include "board_config.h"

#ifdef __cplusplus
extern "C" {
#endif

/***********************************************************************
 ********************* constant ( macro and enum ) *********************
 **********************************************************************/
#ifndef MAX_LIGHTS_COUNT
#define MAX_LIGHTS_COUNT             ( 12 )
#endif

#ifndef LIGHTS_OFF_IO_LEVEL
#define LIGHTS_OFF_IO_LEVEL          ( TUYA_GPIO_LEVEL_HIGH )
#endif

#ifndef LIGHTS_1_PIN_ID
#define LIGHTS_1_PIN_ID              ( TUYA_GPIO_NUM_21 )
#endif

#ifndef LIGHTS_2_PIN_ID
#define LIGHTS_2_PIN_ID              ( TUYA_GPIO_NUM_21 )
#endif

#ifndef LIGHTS_3_PIN_ID
#define LIGHTS_3_PIN_ID              ( TUYA_GPIO_NUM_21 )
#endif

#ifndef LIGHTS_4_PIN_ID
#define LIGHTS_4_PIN_ID              ( TUYA_GPIO_NUM_21 )
#endif

#ifndef LIGHTS_5_PIN_ID
#define LIGHTS_5_PIN_ID              ( TUYA_GPIO_NUM_21 )
#endif

#ifndef LIGHTS_6_PIN_ID
#define LIGHTS_6_PIN_ID              ( TUYA_GPIO_NUM_21 )
#endif

#ifndef LIGHTS_7_PIN_ID
#define LIGHTS_7_PIN_ID              ( TUYA_GPIO_NUM_21 )
#endif

#ifndef LIGHTS_8_PIN_ID
#define LIGHTS_8_PIN_ID              ( TUYA_GPIO_NUM_21 )
#endif

#ifndef LIGHTS_9_PIN_ID
#define LIGHTS_9_PIN_ID              ( TUYA_GPIO_NUM_21 )
#endif

#ifndef LIGHTS_10_PIN_ID
#define LIGHTS_10_PIN_ID              ( TUYA_GPIO_NUM_21 )
#endif

#ifndef LIGHTS_11_PIN_ID
#define LIGHTS_11_PIN_ID              ( TUYA_GPIO_NUM_21 )
#endif

#ifndef LIGHTS_12_PIN_ID
#define LIGHTS_12_PIN_ID              ( TUYA_GPIO_NUM_21 )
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

/**
 * @brief tdd_lighting_set_led_brightness_unified
 *
 * @param[in] brightness: brightness
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tdd_lighting_set_led_brightness_unified(UINT8_T brightness);

/**
 * @brief tdd_lighting_set_led_brightness_independent
 *
 * @param[in] ch: ch
 * @param[in] brightness: brightness
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tdd_lighting_set_led_brightness_independent(UINT8_T ch, UINT8_T brightness);

/**
 * @brief tdd_lighting_set_led_brightness_multiple
 *
 * @param[in] chs_bits: chs_bits
 * @param[in] brightness: brightness
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tdd_lighting_set_led_brightness_multiple(UINT16_T chs_bits, UINT8_T brightness);

/**
 * @brief tdd_lighting_drv_init
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tdd_lighting_drv_init(VOID_T);


#ifdef __cplusplus
}
#endif

#endif /* __TDD_LIGHTING_GPIO_H__ */
