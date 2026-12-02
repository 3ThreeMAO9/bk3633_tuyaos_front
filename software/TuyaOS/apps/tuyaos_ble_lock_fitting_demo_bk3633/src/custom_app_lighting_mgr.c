/**
 * @file custom_app_lighting_mgr.c
 * @brief This is custom_app_lighting_mgr file
 * @version 1.0
 * @date 2023-12-21
 *
 * @copyright Copyright 2023-2023 Tuya Inc. All Rights Reserved.
 *
 */

#include "app_config.h"
#if (configUSE_LIGHT_MODULE)
#include "custom_app_lighting_mgr.h"
#include "tdl_lock_port_pdl.h"

/***********************************************************************
 ********************* constant ( macro and enum ) *********************
 **********************************************************************/
#if (APP_LOCK_LIGHTING_LOG_ENABLE)
#define app_light_log_info(...)            app_lock_log_info(__VA_ARGS__)
#define app_light_log_hexdump_info(...)    app_lock_log_hexdump_info(__VA_ARGS__)
#else
#define app_light_log_info(...)
#define app_light_log_hexdump_info(...)
#endif

/***********************************************************************
 ********************* struct ******************************************
 **********************************************************************/
#pragma pack(1)
typedef struct {
    UINT8_T period_blink_stu;
    UINT8_T period_blink_light_id;
    UINT16_T current_loop;
    UINT16_T total_loop;
} app_lighting_stu_t;
#pragma pack()

/***********************************************************************
 ********************* variable ****************************************
 **********************************************************************/
//STATIC CONST UINT8_T waterfall_lighting_mapping[] = WATERFALL_LIGHT_SEQUENCE;
//STATIC CONST UINT8_T cross_lighting_mapping[] = CROSS_LIGHT_SEQUENCE;

STATIC app_lighting_stu_t app_lighting = {0};

STATIC VOID_T lighting_timer_cb_period_blink(TIMER_ID timer_id, VOID_T *arg);

STATIC TIMER_ID lighting_period_blink_timer_handle = NULL;

/***********************************************************************
 ********************* function ****************************************
 **********************************************************************/

STATIC VOID_T lighting_period_blink_timer_reset(UINT32_T ticks)
{
    app_light_log_info("lighting period blink_timer_reset, ticks: %d", ticks);

    if (lighting_period_blink_timer_handle == NULL) {
        tal_sw_timer_create(lighting_timer_cb_period_blink, NULL, &lighting_period_blink_timer_handle);
    }
    if (lighting_period_blink_timer_handle == NULL) {
        global_err_log_info("lighting period blink timer creat fail");
        return;
    }
    tal_sw_timer_start(lighting_period_blink_timer_handle, ticks, TAL_TIMER_CYCLE);
    app_lighting.period_blink_stu = 1;
}

STATIC VOID_T lighting_period_blink_timer_stop(VOID_T)
{
    app_light_log_info("lighting_blink_timer_stop");
    if (lighting_period_blink_timer_handle == NULL) {
        return;
    }

    tal_sw_timer_stop(lighting_period_blink_timer_handle);
    tal_sw_timer_delete(lighting_period_blink_timer_handle);
    lighting_period_blink_timer_handle = NULL;
    app_lighting.period_blink_stu = 0;
}

STATIC VOID_T lighting_timer_cb_period_blink(TIMER_ID timer_id, VOID_T *arg)
{
    app_lighting.current_loop++;
    app_light_log_info("blink cur loops: %d, total loops: %d", app_lighting.current_loop, app_lighting.total_loop);

    if (app_lighting.current_loop >= app_lighting.total_loop) {
        app_lighting.current_loop   = 0;
        app_lighting.total_loop = 0;

        lighting_period_blink_timer_stop();
        tdl_lighting_ops.set_led_brightness_independent(app_lighting.period_blink_light_id, BACKLIGHT_MIN_BRIGHTNESS);
    } else {
        UINT8_T brightness = (app_lighting.current_loop % 2 == 0)? BACKLIGHT_DEFAULT_BRIGHTNESS: BACKLIGHT_MIN_BRIGHTNESS; 
        tdl_lighting_ops.set_led_brightness_independent(app_lighting.period_blink_light_id, brightness);
    }
}

OPERATE_RET custom_app_lights_binding_start(UINT32_T timeout_period)
{
    app_light_log_info("lighting binding start, period: %d", timeout_period);

    app_lighting.period_blink_light_id = LED_BLUE_LIGHT;
    app_lighting.current_loop   = 0;
    app_lighting.total_loop = timeout_period/200;

    lighting_period_blink_timer_reset(200);
    return OPRT_OK;
}

OPERATE_RET custom_app_lights_binding_stop(VOID_T)
{
    app_light_log_info("lighting binding stop");
    lighting_period_blink_timer_stop();
    tdl_lighting_ops.set_led_brightness_unified(0);
    return OPRT_OK;
}

OPERATE_RET custom_app_lights_openlock_success(VOID_T)
{
    app_light_log_info("custom app lights openlock success");

    tdl_lighting_ops.set_led_brightness_independent(LED_GREEN_LIGHT, BACKLIGHT_DEFAULT_BRIGHTNESS);
    app_lighting.period_blink_light_id = LED_GREEN_LIGHT;
    app_lighting.current_loop   = 0;
    app_lighting.total_loop = 3;

    lighting_period_blink_timer_reset(300);
    return OPRT_OK;
}
OPERATE_RET custom_app_lights_openlock_failed(VOID_T)
{
    app_light_log_info("lighting red single blink, back_stu: %d", app_lighting.back_stu);

    tdl_lighting_ops.set_led_brightness_independent(LED_RED_LIGHT, BACKLIGHT_DEFAULT_BRIGHTNESS);
    app_lighting.period_blink_light_id = LED_RED_LIGHT;
    app_lighting.current_loop   = 0;
    app_lighting.total_loop = 3;

    lighting_period_blink_timer_reset(300);
    return OPRT_OK;
}
OPERATE_RET custom_app_lights_closelock_success(VOID_T)
{
    app_light_log_info("custom_app_lights_closelock_success");

    tdl_lighting_ops.set_led_brightness_independent(LED_GREEN_LIGHT, BACKLIGHT_DEFAULT_BRIGHTNESS);
    app_lighting.period_blink_light_id = LED_GREEN_LIGHT;
    app_lighting.current_loop   = 0;
    app_lighting.total_loop = 1;

    lighting_period_blink_timer_reset(1000);
    return OPRT_OK;
}

OPERATE_RET custom_app_lights_lowpower_warning(VOID_T)
{
    app_light_log_info("lighting red period blink");

    tdl_lighting_ops.set_led_brightness_independent(LED_RED_LIGHT, BACKLIGHT_DEFAULT_BRIGHTNESS);

    app_lighting.period_blink_light_id = LED_RED_LIGHT;
    app_lighting.current_loop   = 0;
    app_lighting.total_loop = 10;

    lighting_period_blink_timer_reset(800);
    return OPRT_OK;
}

BOOL_T custom_app_light_get_light_stu(VOID_T)
{
    return app_lighting.period_blink_stu;
}

#endif //( configUSE_LIGHT_MODULE)

