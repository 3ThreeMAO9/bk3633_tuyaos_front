#ifndef __TDD_LIGHTING_AW9523B_H__
#define __TDD_LIGHTING_AW9523B_H__

#include "tuya_cloud_types.h"
#include "tuya_error_code.h"
#include "board_config.h"

#ifdef __cplusplus
extern "C" {
#endif

/***********************************************************************
 ********************* constant ( macro and enum ) *********************
 **********************************************************************/
#ifndef LED_RED_ID
#define LED_RED_ID                      ( TUYA_GPIO_NUM_22 )
#endif

#ifndef LED_GREEN_ID
#define LED_GREEN_ID                    ( TUYA_GPIO_NUM_20 )
#endif

#ifndef LED_BLUE_ID
#define LED_BLUE_ID                     ( TUYA_GPIO_NUM_21 )
#endif

#define LED_RED_ID_BIT                  0x01
#define LED_GREEN_ID_BIT                0x02
#define LED_BLUE_ID_BIT                 0x04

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
 * @brief tdd_lighting_into_sleep
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tdd_lighting_into_sleep(VOID_T);

/**
 * @brief tdd_lighting_exit_sleep
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tdd_lighting_exit_sleep(VOID_T);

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

#endif /* __TDD_LIGHTING_AW9523B_H__ */
