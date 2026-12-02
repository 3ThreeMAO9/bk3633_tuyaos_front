/**
 * @file tdd_lighting_aw9523b.c
 * @brief This is tdd_lighting_aw9523b file
 * @version 1.0
 * @date 2022-11-28
 *
 * @copyright Copyright 2021-2023 Tuya Inc. All Rights Reserved.
 *
 */

#include "tdd_led_rgb.h"
#include "tkl_system.h"
#include "tkl_memory.h"
#include "tkl_gpio.h"
#include "tal_log.h"
#include "tkl_watchdog.h"
/***********************************************************************
 ********************* constant ( macro and enum ) *********************
 **********************************************************************/
#define TDD_LIGHTING_LOGD_ENABLE    ( 0 )

#define TDD_LIGHTING_LOGI(...)           TAL_PR_INFO(__VA_ARGS__)
#define TDD_LIGHTING_LOGE(...)           TAL_PR_ERR(__VA_ARGS__)

#if ( TDD_LIGHTING_LOGD_ENABLE != 0 )
#define TDD_LIGHTING_LOGD(...)           TAL_PR_DEBUG(__VA_ARGS__)
#define TDD_LIGHTING_LOGD_HEXDUMP(...)   TAL_PR_HEXDUMP_DEBUG(__VA_ARGS__)
#else
#define TDD_LIGHTING_LOGD(...)
#define TDD_LIGHTING_LOGD_HEXDUMP(...)
#endif

#define LED_BLUE_LIGHT                  ( 12 )
#define LED_RED_LIGHT                   ( 13 )
#define LED_GREEN_LIGHT                 ( 14 )

/***********************************************************************
 ********************* struct ******************************************
 **********************************************************************/

/***********************************************************************
 ********************* variable ****************************************
 **********************************************************************/

/***********************************************************************
 ********************* function ****************************************
 **********************************************************************/
UINT8_T __get_rgb_pin_id(UINT8_T ch)
{
	UINT8_T ret = TUYA_GPIO_NUM_MAX;
    if(ch == LED_BLUE_LIGHT)
        ret = LED_BLUE_ID;
    if(ch == LED_GREEN_LIGHT)
        ret = LED_GREEN_ID;
    if(ch == LED_RED_LIGHT)
        ret = LED_RED_ID;
		return ret;
		
}

STATIC OPERATE_RET __lighting_write_bytes(UINT8_T rgb_id, UINT8_T brightness)//开关某个灯
{
    OPERATE_RET ret = OPRT_OK;
    if(brightness)
        tkl_gpio_write(rgb_id, TUYA_GPIO_LEVEL_LOW);
    else
        tkl_gpio_write(rgb_id, TUYA_GPIO_LEVEL_HIGH);
    return ret;
}

OPERATE_RET tdd_lighting_set_led_brightness_unified(UINT8_T brightness)//全亮全灭
{
    OPERATE_RET ret = OPRT_OK;
    __lighting_write_bytes(LED_RED_ID,brightness);
    __lighting_write_bytes(LED_GREEN_ID,brightness);
    __lighting_write_bytes(LED_BLUE_ID,brightness); 
    return ret;
}

OPERATE_RET tdd_lighting_set_led_brightness_unified_with_channels(UINT8_T chl_num, UINT8_T brightness)//没用，原来是想部分通道的亮度，但是只能是前面那连续部分
{
    OPERATE_RET ret = OPRT_OK;
    return ret;
}

OPERATE_RET tdd_lighting_set_led_brightness_independent(UINT8_T ch, UINT8_T brightness)//单独亮制定的灯,不支持灭某个灯
{
    OPERATE_RET ret = OPRT_OK;
    tdd_lighting_set_led_brightness_unified(0);
    if(brightness)
    {
        __lighting_write_bytes(__get_rgb_pin_id(ch),brightness);
    }
    else
    {
        ret = OPRT_COM_ERROR;
    }
    return ret;
}

OPERATE_RET tdd_lighting_set_led_brightness_multiple(UINT16_T chs_bits, UINT8_T brightness)//同时制定亮那几个灯
{
    OPERATE_RET ret = OPRT_OK;
    tdd_lighting_set_led_brightness_unified(0);
    if(brightness)
    {
        if(chs_bits&LED_BLUE_ID_BIT)
            __lighting_write_bytes(LED_BLUE_ID,brightness);
        if(chs_bits&LED_GREEN_ID_BIT)
            __lighting_write_bytes(LED_GREEN_ID,brightness);
        if(chs_bits&LED_RED_ID_BIT)
            __lighting_write_bytes(LED_RED_ID,brightness);
    }
    else
    {
        ret = OPRT_COM_ERROR;
    }
    return ret;
}

OPERATE_RET tdd_lighting_into_sleep(VOID_T)
{
    TDD_LIGHTING_LOGD("lighting into sleep");
    tdd_lighting_set_led_brightness_unified(0);

    return OPRT_OK;
}

OPERATE_RET tdd_lighting_exit_sleep(VOID_T)
{
    TDD_LIGHTING_LOGI("lighting exit sleep");
    tdd_lighting_set_led_brightness_unified(0);
    return OPRT_OK;
}

OPERATE_RET tdd_lighting_drv_init(VOID_T)
{
    INT32_T ret = OPRT_OK;

    TUYA_GPIO_BASE_CFG_T gpio_cfg = {
        .mode = TUYA_GPIO_PUSH_PULL,
        .direct = TUYA_GPIO_OUTPUT,
        .level = TUYA_GPIO_LEVEL_HIGH,
    };
    tkl_gpio_init(LED_RED_ID, &gpio_cfg);
    tkl_gpio_init(LED_GREEN_ID, &gpio_cfg);
    tkl_gpio_init(LED_BLUE_ID, &gpio_cfg);
    tkl_watchdog_refresh();
    tdd_lighting_set_led_brightness_independent(LED_RED_LIGHT, 100);
    tkl_system_delay(100);
    tkl_watchdog_refresh();
    tdd_lighting_set_led_brightness_independent(LED_GREEN_LIGHT, 100);
    tkl_system_delay(100);
    tdd_lighting_set_led_brightness_independent(LED_BLUE_LIGHT, 100);
    tkl_system_delay(100);
    tdd_lighting_set_led_brightness_unified(0);
#if 0
    for (uint8_t i=0; i<12; i++) {
        tdd_lighting_set_led_brightness_independent(i, 100);
        tkl_system_delay(500);
    }
    tkl_system_delay(500);
    tdd_lighting_set_led_brightness_unified(0);
#endif
    return ret;
}

