/**
 * @file tdd_button_sensor.c
 * @brief This is tdd_button_sensor file
 * @version 1.0
 * @date 2022-11-28
 *
 * @copyright Copyright 2021-2023 Tuya Inc. All Rights Reserved.
 *
 */

#include "tdd_button_sensor.h"
#include "tkl_gpio.h"
#include "tkl_system.h"
#include "tkl_memory.h"
#include "tal_log.h"
#include "tal_sw_timer.h"
#include "tuya_ble_api.h"

/***********************************************************************
 ********************* constant ( macro and enum ) *********************
 **********************************************************************/
#define TDD_BS_LOG_DEBUG_ENABLE ( 0 )

#define TDD_BS_LOGI(...)        TAL_PR_INFO(__VA_ARGS__)
#define TDD_BS_LOGE(...)        TAL_PR_ERR(__VA_ARGS__)

#if (TDD_BS_LOG_DEBUG_ENABLE)
#define TDD_BS_LOGD(...)        TAL_PR_DEBUG(__VA_ARGS__)
#else
#define TDD_BS_LOGD(...)
#endif

#define BS_BASE_INDEX           ( 1 )
#define BS_DEBOUNCE_PERIOD      ( 20 )

typedef enum {
    BS_DEBOUNCE_START_EVENT = 1,
    BS_DEBOUNCE_TIMEOUT_EVENT,
} ENUM_BS_SCHED_EVENTS;

/***********************************************************************
 ********************* struct ******************************************
 **********************************************************************/
typedef struct {
    TUYA_GPIO_NUM_E     pin_id;
    TUYA_GPIO_MODE_E    pin_mode;
} button_sensor_mapping_t;

/***********************************************************************
 ********************* variable ****************************************
 **********************************************************************/
STATIC VOID_T tdd_bs_irq_interrupt_handler(VOID_T *args);
STATIC TIMER_ID sg_bs_debounce_timer_id = NULL;
STATIC button_sensor_mapping_t sg_bs_irq[4] = {0};  // support up to 4-way GPIO IRQ  with simultaneous debouncing
STATIC UINT8_T sg_bs_irq_num = 0;

button_sensor_mapping_t bs_pins_mapping[BUTTON_SENSOR_COUNTS] = {
    #if BUTTON_SENSOR_COUNTS >= 1
    {BS1_PIN_ID, BS1_GPIO_MODE},
    #endif
    #if BUTTON_SENSOR_COUNTS >= 2
    {BS2_PIN_ID, BS2_GPIO_MODE},
    #endif
    #if BUTTON_SENSOR_COUNTS >= 3
    {BS3_PIN_ID, BS3_GPIO_MODE},
    #endif
    #if BUTTON_SENSOR_COUNTS >= 4
    {BS4_PIN_ID, BS4_GPIO_MODE},
    #endif
    #if BUTTON_SENSOR_COUNTS >= 5
    {BS5_PIN_ID, BS5_GPIO_MODE},
    #endif
    #if BUTTON_SENSOR_COUNTS >= 6
    {BS6_PIN_ID, BS6_GPIO_MODE},
    #endif
    #if BUTTON_SENSOR_COUNTS >= 7
    {BS7_PIN_ID, BS7_GPIO_MODE},
    #endif
    #if BUTTON_SENSOR_COUNTS >= 8
    {BS8_PIN_ID, BS8_GPIO_MODE},
    #endif
};

STATIC bs_send_msg_to_app bs_send_msg_to_app_cb = NULL;

/***********************************************************************
 ********************* function ****************************************
 **********************************************************************/
STATIC INT32_T tdd_bs_sched_event_send_only_evt(INT32_T sched_event);

STATIC OPERATE_RET __calculate_bs_index_by_pin_id(UINT8_T pin_id, UINT8_T *bs_index)
{
    for (INT32_T i = 0; i < BUTTON_SENSOR_COUNTS; i++) {
        if (pin_id == bs_pins_mapping[i].pin_id) {
            *bs_index = i+BS_BASE_INDEX;
            return OPRT_OK;
        }
    }
    return OPRT_NOT_FOUND;
}

STATIC VOID_T bs_debounce_timeout_handler(TIMER_ID timer_id, VOID_T *arg)
{
    tdd_bs_sched_event_send_only_evt(BS_DEBOUNCE_TIMEOUT_EVENT);
}

STATIC VOID_T bs_debounce_timer_reset(UINT32_T ticks)
{
    if (sg_bs_debounce_timer_id == NULL) {
        tal_sw_timer_create(bs_debounce_timeout_handler, NULL, &sg_bs_debounce_timer_id);
    }

    if (sg_bs_debounce_timer_id != NULL) {
        tal_sw_timer_start(sg_bs_debounce_timer_id, ticks, TAL_TIMER_ONCE);
    }
}

STATIC VOID_T bs_sched_event_handler(INT32_T evt_id, VOID_T *data)
{
    if (evt_id == BS_DEBOUNCE_START_EVENT) {
        bs_debounce_timer_reset(BS_DEBOUNCE_PERIOD);
    } else if (evt_id == BS_DEBOUNCE_TIMEOUT_EVENT) {
        TUYA_GPIO_LEVEL_E gpio_level;
        UINT8_T pin_index = 0xFF;

        for (UINT8_T i=0; i<sg_bs_irq_num; i++) {
            tkl_gpio_read(sg_bs_irq[i].pin_id, &gpio_level);
            TDD_BS_LOGD("bs irq, pin: TUYA_GPIO_NUM_%d, stu: %d", sg_bs_irq[i].pin_id, gpio_level);

            if (sg_bs_irq[i].pin_mode == TUYA_GPIO_PULLDOWN) {
                gpio_level = !gpio_level;   // pull-down button gpio level 1 means button press
            }

            if (__calculate_bs_index_by_pin_id(sg_bs_irq[i].pin_id, &pin_index) != OPRT_OK) {
                TDD_BS_LOGE("bs index not find");
                return;
            }

            if (bs_send_msg_to_app_cb != NULL) {
                bs_msg_t button_sensor_msg = {
                    .button_action = (ENUM_BUTTON_SENSOR_STU)gpio_level,
                    .pin_no = pin_index,
                };

                bs_send_msg_to_app_cb(&button_sensor_msg);
            }
        }
        sg_bs_irq_num = 0;
    }
}

STATIC INT32_T tdd_bs_sched_event_send_only_evt(INT32_T sched_event)
{
    tuya_ble_custom_evt_t custom_evt;

    custom_evt.evt_id = sched_event;
    custom_evt.data = NULL;
    custom_evt.custom_event_handler = bs_sched_event_handler;

    return tuya_ble_custom_event_send(custom_evt);
}

STATIC VOID_T tdd_bs_irq_interrupt_handler(VOID_T *args)
{
    button_sensor_mapping_t *bs = (button_sensor_mapping_t *)args;
    if (sg_bs_irq_num >= 4) {
        return;
    }
    for (UINT8_T i = 0; i < sg_bs_irq_num; i++) {// filter the same IO IRQ within 20ms
        TDD_BS_LOGD("i: %d, sg_bs_irq_num: %d, pin: %d, pin1: %d", i, sg_bs_irq_num, bs->pin_id, sg_bs_irq[i].pin_id);
        if (sg_bs_irq[i].pin_id == bs->pin_id) {
            return;
        }
    }

    sg_bs_irq[sg_bs_irq_num].pin_id = bs->pin_id;
    sg_bs_irq[sg_bs_irq_num].pin_mode = bs->pin_mode;
    sg_bs_irq_num++;
    TDD_BS_LOGD("bs_irq, id: %d, mode: %d", bs->pin_id, bs->pin_mode);
    if (sg_bs_irq_num == 1) {
        tdd_bs_sched_event_send_only_evt(BS_DEBOUNCE_START_EVENT);
    }
}

INT32_T tdd_bs_get_button_sensor_state(UINT8_T bs_id)
{
    TUYA_GPIO_LEVEL_E pin_state;

    if (bs_id < BS_BASE_INDEX || bs_id > BUTTON_SENSOR_COUNTS) {
        TDD_BS_LOGE("get bs state param err, bs_id=[%d]", bs_id);
        return OPRT_INVALID_PARM;
    }

    if (tkl_gpio_read(bs_pins_mapping[bs_id-1].pin_id, &pin_state) != OPRT_OK) {
        TDD_BS_LOGE("gpio read fail, bs id: %d", bs_id);
    }

    TDD_BS_LOGD("get bs state, bs_id=[%d], bs_state: %d", bs_id, pin_state);
    return pin_state;
}

OPERATE_RET tdd_bs_init(bs_send_msg_to_app cb)
{
    TUYA_GPIO_IRQ_T bs_irq_cfg = {
        .mode = TUYA_GPIO_IRQ_RISE_FALL,
        .cb = tdd_bs_irq_interrupt_handler,
        .arg = NULL,
    };

    TUYA_GPIO_BASE_CFG_T bs_gpio_cfg = {
        .mode   = TUYA_GPIO_PULLUP,
        .direct = TUYA_GPIO_INPUT,
        .level = TUYA_GPIO_LEVEL_HIGH,
    };

    for (INT32_T i = 0; i < BUTTON_SENSOR_COUNTS; i++) {
        bs_gpio_cfg.mode = bs_pins_mapping[i].pin_mode;
        bs_irq_cfg.arg = &bs_pins_mapping[i]; //!< arg points to the address of the button sensor information

        tkl_gpio_init(bs_pins_mapping[i].pin_id, &bs_gpio_cfg);
        tkl_gpio_irq_init(bs_pins_mapping[i].pin_id, &bs_irq_cfg);
        tkl_gpio_irq_enable(bs_pins_mapping[i].pin_id);
    }

    bs_send_msg_to_app_cb = cb;

    TDD_BS_LOGI("button sensor init");
    return OPRT_OK;
}

OPERATE_RET tdd_bs_independent_reinit(UINT8_T button_number, BOOL_T pull_up_stu, BOOL_T irq_stu)
{
    UINT8_T button_index = button_number - 1;

    TUYA_GPIO_IRQ_T bs_irq_cfg = {
        .mode = TUYA_GPIO_IRQ_RISE_FALL,
        .cb = tdd_bs_irq_interrupt_handler,
        .arg = NULL,
    };

    TUYA_GPIO_BASE_CFG_T bs_gpio_cfg = {
        .mode   = TUYA_GPIO_PULLUP,
        .direct = TUYA_GPIO_INPUT,
        .level = TUYA_GPIO_LEVEL_HIGH,
    };

    bs_gpio_cfg.mode = (pull_up_stu != FALSE) ? TUYA_GPIO_PULLUP: TUYA_GPIO_FLOATING;
    bs_irq_cfg.arg = &bs_pins_mapping[button_index]; //!< arg points to the address of the button sensor information

    tkl_gpio_init(bs_pins_mapping[button_index].pin_id, &bs_gpio_cfg);
    tkl_gpio_irq_init(bs_pins_mapping[button_index].pin_id, &bs_irq_cfg);

    if (irq_stu) {
        tkl_gpio_irq_enable(bs_pins_mapping[button_index].pin_id);
    } else {
        tkl_gpio_irq_disable(bs_pins_mapping[button_index].pin_id);
    }

    TDD_BS_LOGI("button sensor reinit");
    return OPRT_OK;
}

