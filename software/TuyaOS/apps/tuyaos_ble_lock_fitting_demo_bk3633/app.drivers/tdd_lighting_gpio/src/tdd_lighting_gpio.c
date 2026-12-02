/**
 * @file tdd_lighting_gpio.c
 * @brief This is tdd_lighting_gpio file
 * @version 1.0
 * @date 2022-11-28
 *
 * @copyright Copyright 2021-2023 Tuya Inc. All Rights Reserved.
 *
 */

#include "tdd_lighting_gpio.h"
#include "tkl_system.h"
#include "tkl_memory.h"
#include "tkl_gpio.h"
#include "tal_log.h"

/***********************************************************************
 ********************* constant ( macro and enum ) *********************
 **********************************************************************/
#define TDD_LIGHTING_LOGD_ENABLE                    ( 0 )

#define TDD_LIGHTING_LOGI(...)                      TAL_PR_INFO(__VA_ARGS__)

#if (TDD_LIGHTING_LOGD_ENABLE != 0)
#define TDD_LIGHTING_LOGD(...)                      TAL_PR_INFO(__VA_ARGS__)
#define TDD_LIGHTING_HEXDUMP_LOGD(...)              TAL_PR_HEXDUMP_INFO(__VA_ARGS__)
#else
#define TDD_LIGHTING_LOGD(...)
#define TDD_LIGHTING_HEXDUMP_LOGD(...)
#endif

/***********************************************************************
 ********************* struct ******************************************
 **********************************************************************/


/***********************************************************************
 ********************* variable ****************************************
 **********************************************************************/
STATIC UINT8_T lights_pin[MAX_LIGHTS_COUNT] = {
#if (MAX_LIGHTS_COUNT >= 1)
    LIGHTS_1_PIN_ID,
#endif
#if (MAX_LIGHTS_COUNT >= 2)
    LIGHTS_2_PIN_ID,
#endif
#if (MAX_LIGHTS_COUNT >= 3)
    LIGHTS_3_PIN_ID,
#endif
#if (MAX_LIGHTS_COUNT >= 4)
    LIGHTS_4_PIN_ID,
#endif
#if (MAX_LIGHTS_COUNT >= 5)
    LIGHTS_5_PIN_ID,
#endif
#if (MAX_LIGHTS_COUNT >= 6)
    LIGHTS_6_PIN_ID,
#endif
#if (MAX_LIGHTS_COUNT >= 7)
    LIGHTS_7_PIN_ID,
#endif
#if (MAX_LIGHTS_COUNT >= 8)
    LIGHTS_8_PIN_ID,
#endif
#if (MAX_LIGHTS_COUNT >= 9)
    LIGHTS_9_PIN_ID,
#endif
#if (MAX_LIGHTS_COUNT >= 10)
    LIGHTS_10_PIN_ID,
#endif
#if (MAX_LIGHTS_COUNT >= 11)
    LIGHTS_11_PIN_ID,
#endif
#if (MAX_LIGHTS_COUNT >= 12)
    LIGHTS_12_PIN_ID,
#endif
};

/***********************************************************************
 ********************* function ****************************************
 **********************************************************************/
OPERATE_RET tdd_lighting_set_led_brightness_unified(UINT8_T brightness)
{
    TDD_LIGHTING_LOGD("set led brightness unified: %d", brightness);
    TUYA_GPIO_LEVEL_E pin_level = (brightness == 0)? LIGHTS_OFF_IO_LEVEL: !LIGHTS_OFF_IO_LEVEL;
    for (UINT8_T i=0; i< MAX_LIGHTS_COUNT; i++) {
        tkl_gpio_write(lights_pin[i], pin_level);
    }

    return OPRT_OK;
}

OPERATE_RET tdd_lighting_set_led_brightness_independent(UINT8_T ch, UINT8_T brightness)
{
    TUYA_GPIO_LEVEL_E pin_level = (brightness == 0)? LIGHTS_OFF_IO_LEVEL: !LIGHTS_OFF_IO_LEVEL;

    if (ch > MAX_LIGHTS_COUNT)
        return OPRT_INVALID_PARM;

    TDD_LIGHTING_LOGD("set led brightness independent, ch[%d] brightness[%d]", ch, brightness);

    tkl_gpio_write(lights_pin[ch], pin_level);
    return OPRT_OK;
}

OPERATE_RET tdd_lighting_set_led_brightness_multiple(UINT16_T chs_bits, UINT8_T brightness)
{
    TUYA_GPIO_LEVEL_E pin_level = (brightness == 0)? LIGHTS_OFF_IO_LEVEL: !LIGHTS_OFF_IO_LEVEL;

    TDD_LIGHTING_LOGD("set led brightness multiple, chs bits[0x%x], brightness[%d]", chs_bits, brightness);

    for (UINT8_T i=0; i < MAX_LIGHTS_COUNT; i++) {
        if (((chs_bits>>i) &0x0001) != 0) {
            tkl_gpio_write(lights_pin[i], pin_level);
        }
    }
    return OPRT_OK;
}

OPERATE_RET tdd_lighting_drv_init(VOID_T)
{
    /* Config reset pin */
    TUYA_GPIO_BASE_CFG_T gpio_cfg = {
        .mode = TUYA_GPIO_PUSH_PULL,
        .direct = TUYA_GPIO_OUTPUT,
        .level = LIGHTS_OFF_IO_LEVEL,
    };
    for (UINT8_T i = 0; i < MAX_LIGHTS_COUNT; i++) {
        tkl_gpio_init(lights_pin[i], &gpio_cfg);
    }
    
    TDD_LIGHTING_LOGI("lights driver init");

//    for (UINT8_T i = 0; i < MAX_LIGHTS_COUNT; i++) {
//        tdd_lighting_set_led_brightness_independent(i, 100);
//        tkl_system_delay(500);
//    }
//    tdd_lighting_set_led_brightness_unified(0);
    
    return OPRT_OK;
}

