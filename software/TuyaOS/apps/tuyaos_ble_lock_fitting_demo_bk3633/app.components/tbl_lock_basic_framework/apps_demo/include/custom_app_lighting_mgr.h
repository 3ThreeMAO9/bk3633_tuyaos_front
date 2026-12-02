/**
 * @file custom_app_lighting_mgr.h
 * @brief This is custom_app_lighting_mgr file
 * @version 1.0
 * @date 2023-12-21
 *
 * @copyright Copyright 2023-2023 Tuya Inc. All Rights Reserved.
 *
 */

#ifndef __CUSTOM_APP_LIGHTING_MGR_H__
#define __CUSTOM_APP_LIGHTING_MGR_H__

#include "tuya_cloud_types.h"
#include "tuya_error_code.h"

#ifdef __cplusplus
extern "C" {
#endif

/***********************************************************************
 ********************* constant ( macro and enum ) *********************
 **********************************************************************/
#define BACKLIGHT_MIN_BRIGHTNESS        ( 0 )
#define BACKLIGHT_MAX_BRIGHTNESS        ( 255 )
#define BACKLIGHT_DEFAULT_BRIGHTNESS    ( 100 )

#define WATERFALL_LIGHT_SEQUENCE        { 1, 2, 3, 6, 9, 11, 0, 10, 7, 4, 5, 8 } //!< waterfall lighting sequence
#define WATERFALL_LIGHT_FLOW_RATE       ( 80 ) //unit:ms

#define CROSS_LIGHT_SEQUENCE            {1, 3, 5, 7, 9}
#define CROSS_LIGHT_COUNTS              ( 5 )

#define MAX_BACKLIGHT_COUNTS            ( 12 )

#define LED_BLUE_LIGHT                  ( 12 )
#define LED_RED_LIGHT                   ( 13 )
#define LED_GREEN_LIGHT                 ( 14 )

/***********************************************************************
 ********************* struct ******************************************
 **********************************************************************/
typedef struct {
    UINT8_T r;
    UINT8_T g;
    UINT8_T b;
    UINT8_T r_brightness;
    UINT8_T g_brightness;
    UINT8_T b_brightness;
} rgb_led_def_t;

typedef struct {
    rgb_led_def_t rgb_def;

    BOOL_T stu;
    UINT32_T frequency;
    UINT32_T cur_loops;
    UINT32_T total_loops;
} lights_blink_def_t;

/***********************************************************************
 ********************* variable ****************************************
 **********************************************************************/


/***********************************************************************
 ********************* function ****************************************
 **********************************************************************/

/**
 * @brief custom_app_lights_binding_start
 *
 * @param[out] timeout_period: timeout_period
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET custom_app_lights_binding_start(UINT32_T timeout_period);

/**
 * @brief custom_app_lights_binding_stop
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET custom_app_lights_binding_stop(VOID_T);

/**
 * @brief custom_app_lights_openlock_success
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET custom_app_lights_openlock_success(VOID_T);

/**
 * @brief custom_app_lights_openlock_failed
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET custom_app_lights_openlock_failed(VOID_T);

/**
 * @brief custom_app_lights_closelock_success
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET custom_app_lights_closelock_success(VOID_T);

/**
 * @brief custom_app_lock_backlight_blink
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET custom_app_lock_backlight_blink(UINT8_T key, UINT32_T ticks);

/**
 * @brief custom_app_lock_backlight_turn_on
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET custom_app_lock_backlight_turn_on(VOID_T);

/**
 * @brief custom_app_lock_backlight_turn_off
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET custom_app_lock_backlight_turn_off(VOID_T);

/**
 * @brief custom_app_light_get_light_stu
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
BOOL_T custom_app_light_get_light_stu(VOID_T);

/**
 * @brief custom_app_lights_lowpower_warning
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET custom_app_lights_lowpower_warning(VOID_T);

/**
 * @brief custom_app_light_module_init
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET custom_app_light_module_init(VOID_T);


#ifdef __cplusplus
}
#endif

#endif /* __CUSTOM_APP_LIGHTING_MGR_H__ */

