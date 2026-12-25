/**
 * @file tdd_touch_matrix_key.c
 * @brief This is tdd_touch_matrix_key file
 * @version 1.0
 * @date 2026-9-15
 *
 * @copyright Copyright 2021-2023 Tuya Inc. All Rights Reserved.
 *
 */
#include "uart.h"
#include "tdd_touch_matrix_key.h"
#include "tal_sw_timer.h"
#include "tal_memory.h"
#include "tkl_system.h"
#include "tkl_memory.h"
#include "tkl_gpio.h"
#include "tkl_i2c.h"
#include "tal_log.h"
#include "tuya_ble_api.h"
#include "BK3633_RegList.h"
#include "gpio.h"
/***********************************************************************
 ********************* constant ( macro and enum ) *********************
 **********************************************************************/
#define TDD_TOUCH_LOG_DEBUG_ENABLE      ( 1 )

#define TDD_TOUCH_LOGI(...)             TAL_PR_INFO(__VA_ARGS__)
#define TDD_TOUCH_LOGE(...)             TAL_PR_ERR(__VA_ARGS__)

#if (TDD_TOUCH_LOG_DEBUG_ENABLE)
#define TDD_TOUCH_LOGD(...)             TAL_PR_DEBUG(__VA_ARGS__)
#define TDD_TOUCH_LOGD_HEXDUMP(...)     TAL_PR_HEXDUMP_DEBUG(__VA_ARGS__)
#else
#define TDD_TOUCH_LOGD(...)
#define TDD_TOUCH_LOGD_HEXDUMP(...)
#endif
typedef struct {
    TUYA_GPIO_NUM_E     pin_id;
    TUYA_GPIO_MODE_E    pin_mode;
} button_sensor_mapping_t;
#define KEY_VALUE_TAB                {KEY_OK_1, KEY_NUM_7, KEY_NUM_5, KEY_NUM_1, \
                                         KEY_NUM_0, KEY_NUM_9, KEY_NUM_4, KEY_NUM_3, \
                                         KEY_OK_2, KEY_NUM_8, KEY_NUM_6, KEY_NUM_2}


typedef enum{
    KEY_NUM_0 = 0,
    KEY_NUM_1,
    KEY_NUM_2,
    KEY_NUM_3,
    KEY_NUM_4,
    KEY_NUM_5,
    KEY_NUM_6,
    KEY_NUM_7,
    KEY_NUM_8,
    KEY_NUM_9,
    KEY_OK_1,
    KEY_OK_2,
    
    KEY_CNT,

    KEY_LOCK,
    KEY_NULL = 0xFF,

}key_value_t;																				 
/***************Variable***************/
static const matrix_key_gpio_t matrix_key_gpio = {ROW_PIN, COLUMN_PIN};
static const uint8_t keyValueTab[] = KEY_VALUE_TAB;
static matrix_key_handle_t matrixKeyHandle;
VOID_T tdd_touch_irq_interrupt_handler(VOID_T *args);
TUYA_GPIO_IRQ_T bs_irq_cfg = {
        .mode = TUYA_GPIO_IRQ_FALL,
        .cb = tdd_touch_irq_interrupt_handler,
        .arg = NULL,
    };
button_sensor_mapping_t keyboard_pins_mapping[MATRIX_KEY_COLUMN_CNT] = {
    {TUYA_GPIO_NUM_30, TUYA_GPIO_PULLUP},
    {TUYA_GPIO_NUM_31, TUYA_GPIO_PULLUP},
    {TUYA_GPIO_NUM_34, TUYA_GPIO_PULLUP},
    {TUYA_GPIO_NUM_10, TUYA_GPIO_PULLUP},

};
/*****************Macro****************/
// row
#define SET_ROW_HIGH(X)         		        {gpio_set(matrix_key_gpio.row[X], TUYA_GPIO_LEVEL_HIGH);}//TDD_TOUCH_LOGD("SET_ROW_HIGH[%d]",matrix_key_gpio.row[X]);}//matrix_key_gpio.row[X].pGPIO->DATA |= matrix_key_gpio.row[X].pin
#define CLR_ROW_LOW(X)          		        {gpio_set(matrix_key_gpio.row[X], TUYA_GPIO_LEVEL_LOW);}//TDD_TOUCH_LOGD("SET_ROW_LOW[%d]",matrix_key_gpio.row[X]);}//matrix_key_gpio.row[X].pGPIO->DATA &= (~matrix_key_gpio.row[X].pin)

// column
#define SET_COLUMN_HIGH(Y)         		        {gpio_set(matrix_key_gpio.column[Y], TUYA_GPIO_LEVEL_HIGH);}//TDD_TOUCH_LOGD("SET_COLUMN_HIGH[%d]",matrix_key_gpio.column[Y]);}//matrix_key_gpio.column[Y].pGPIO->DATA |= matrix_key_gpio.column[Y].pin
#define CLR_COLUMN_LOW(Y)          		        {gpio_set(matrix_key_gpio.column[Y], TUYA_GPIO_LEVEL_LOW);}//TDD_TOUCH_LOGD("CLR_COLUMN_LOW[%d]",matrix_key_gpio.column[Y]);}//matrix_key_gpio.column[Y].pGPIO->DATA &= (~matrix_key_gpio.column[Y].pin)

#define ROW_PIN_INIT(X)                        {gpio_config(matrix_key_gpio.row[X], OUTPUT, PULL_HIGH);SET_ROW_HIGH(X);}//{GPIO_SetPinMFType(matrix_key_gpio.row[X].pGPIO\
//                                                         , matrix_key_gpio.row[X].pin\
//                                                         , GPIO_MF_TYPE_GPIO\
//                                                         , GPIO_PINMODE_PUSH_PULL);\
//                                                     SET_ROW_HIGH(X);}
                                               

#define COLUMN_PIN_INIT(X)                      {gpio_config(matrix_key_gpio.column[X], INPUT, PULL_HIGH);}//{GPIO_SetPinMFType(matrix_key_gpio.column[X].pGPIO\
                                                    //     , matrix_key_gpio.column[X].pin\
                                                    //     , GPIO_MF_TYPE_GPIO\
                                                    //     , GPIO_PINMODE_PULL_UP);\
                                                    // SET_COLUMN_HIGH(X);}


#define MATRIX_KEY_COLUMN_INT_ENABLE(Y)         {bs_irq_cfg.arg = &keyboard_pins_mapping[Y];\
                                                    tkl_gpio_irq_init(keyboard_pins_mapping[Y].pin_id, &bs_irq_cfg);\
                                                    tkl_gpio_irq_enable(keyboard_pins_mapping[Y].pin_id);}
                                                // {GPIO_EnableINT(matrix_key_gpio.column[Y].pGPIO, \
                                                //                 matrix_key_gpio.column[Y].pin, \
                                                //                 GPIO_INTMODE_BOTH_EDGE);\
                                                //  CLEAR_MATRIX_KEY_COLUMN_INT_STATE(Y);}

#define MATRIX_KEY_COLUMN_INT_DISABLE(Y)        {tkl_gpio_irq_disable(keyboard_pins_mapping[Y].pin_id);}
                                                // {GPIO_EnableINT(matrix_key_gpio.column[Y].pGPIO, \
                                                //                 matrix_key_gpio.column[Y].pin, \
                                                //                 GPIO_INTMODE_DISABLE);\
                                                //  CLEAR_MATRIX_KEY_COLUMN_INT_STATE(Y);}

// ------------------------------------------

#define KEY_SCAN_PERIOD                 ( 15 )
#define LONG_PRESS_TIME                 ( 2000 )

/***********************************************************************
 ********************* struct ******************************************
 **********************************************************************/

/***********************************************************************
 ********************* variable ****************************************
 **********************************************************************/
STATIC TIMER_ID sg_touch_period_scan_timer_id = NULL;
STATIC BOOL_T touch_sleep_state = TRUE;
STATIC touch_send_msg_to_app touch_send_msg_to_app_cb = NULL;

/***********************************************************************
 ********************* function ****************************************
 **********************************************************************/
STATIC VOID_T touch_sched_event_handler(INT32_T evt_id, VOID_T *data);


STATIC INT32_T tdd_touch_sched_event_send_only_evt(INT32_T sched_event)
{
    tuya_ble_custom_evt_t custom_evt;

    custom_evt.evt_id = sched_event;
    custom_evt.data = NULL;
    custom_evt.custom_event_handler = touch_sched_event_handler;

    return tuya_ble_custom_event_send(custom_evt);
}

STATIC INT32_T tdd_touch_sched_event_post_with_data(INT32_T sched_event, UINT8_T *data, UINT16_T len)
{
    tuya_ble_custom_evt_t custom_evt;

    UINT8_T *custom_data = tal_malloc(len);
    if (custom_data == NULL) {
        return OPRT_MALLOC_FAILED;
    }

    memcpy(custom_data, data, len);

    custom_evt.evt_id = sched_event;
    custom_evt.data = custom_data;
    custom_evt.custom_event_handler = touch_sched_event_handler;

    return tuya_ble_custom_event_send(custom_evt);
}

STATIC VOID_T __touch_period_scan_timeout_handler(TIMER_ID timer_id, VOID_T *arg)
{
    //TDD_TOUCH_LOGD("scan key period");
    tdd_touch_sched_event_send_only_evt(TOUCH_SCANED_KEY_EVENT);
}

STATIC VOID_T touch_scan_key_timer_reset(UINT32_T ticks)
{
    if (sg_touch_period_scan_timer_id == NULL) {
        tal_sw_timer_create(__touch_period_scan_timeout_handler, NULL, &sg_touch_period_scan_timer_id);
    }

    if (sg_touch_period_scan_timer_id != NULL) {
        tal_sw_timer_start(sg_touch_period_scan_timer_id, ticks, TAL_TIMER_CYCLE);
    }
}

STATIC VOID_T touch_scan_key_timer_stop(VOID_T)
{
    if (sg_touch_period_scan_timer_id != NULL) {
        tal_sw_timer_stop(sg_touch_period_scan_timer_id);
    }
}

STATIC UINT8_T touch_read_press_key(VOID_T)
{
    uint8_t col;
    uint8_t id;

    // if (false == matrixKeyHandle.init)
    // {
    //     matrixKeyHandle.init = true;
    //     return 0xff;
    // }
    // else if (0xFF == matrixKeyHandle.init)
    // {
    //     return 0xff;
    // }

    for (col = 0; col < MATRIX_KEY_COLUMN_CNT; col++)
    {
        // 如果列从高到低跳变，表示有按键按下
        if ((gpio_get_input(matrix_key_gpio.column[col]) == 0))
        {
            id = (matrixKeyHandle.row * MATRIX_KEY_COLUMN_CNT) + col;  //  记录按键值
            if(id < KEY_CNT)
            {
                matrixKeyHandle.realValue = keyValueTab[id];
                matrixKeyHandle.flag = true;
            }
            
            TDD_TOUCH_LOGD("matrixKeyHandle.realValue:%d",matrixKeyHandle.realValue);
        }
    }

    SET_ROW_HIGH(matrixKeyHandle.row);  //  取消选中行
    matrixKeyHandle.row++;
    if (matrixKeyHandle.row >= MATRIX_KEY_ROW_CNT)
    {
        if (matrixKeyHandle.flag)
        {
            matrixKeyHandle.value = matrixKeyHandle.realValue;
            //TDD_TOUCH_LOGD("matrixKeyHandle.value:%d",matrixKeyHandle.value);
        }
        else
        {
            matrixKeyHandle.value = KEY_NULL;
            //TDD_TOUCH_LOGD("matrixKeyHandle.value0:%d",matrixKeyHandle.value);
        }

        matrixKeyHandle.row = 0;
        matrixKeyHandle.flag = false;
    }
    CLR_ROW_LOW(matrixKeyHandle.row);  //  选中下一行
    return matrixKeyHandle.value;
}

static void matrixKeyGpioInit(void)
{
    uint8_t i;
    //gpio_config(0x23, OUTPUT, PULL_HIGH);
    //gpio_set(0x23,TUYA_GPIO_LEVEL_HIGH);
    for (i = 0; i < MATRIX_KEY_ROW_CNT; i++)
    {
        ROW_PIN_INIT(i);
    }
    for (i = 0; i < MATRIX_KEY_COLUMN_CNT; i++)
    {
        COLUMN_PIN_INIT(i);
        MATRIX_KEY_COLUMN_INT_DISABLE(i);
    }
    CLR_ROW_LOW(MATRIX_KEY_ROW0);  //  选中行
}

static void matrixKeyInit(void)
{
    matrixKeyGpioInit();
    matrixKeyHandle.row = MATRIX_KEY_ROW0;
    matrixKeyHandle.flag = false;
    matrixKeyHandle.realValue = KEY_NULL;
    matrixKeyHandle.value = KEY_NULL;
    matrixKeyHandle.init = false;
}

static void matrixKeyConfigSleep(void)
{
    uint8_t i;
    
    matrixKeyHandle.init = 0xFF;        //开启中断后进休眠前，因定时器还未关闭；因此矩阵键盘不能进中断服务函数轮询

    for (i = 0; i < MATRIX_KEY_ROW_CNT; i++)
    {
        CLR_ROW_LOW(i);
    }

    for (i = 0; i < MATRIX_KEY_COLUMN_CNT; i++)
    {
        MATRIX_KEY_COLUMN_INT_ENABLE(i);
    }
    //gpio_set(0x23,TUYA_GPIO_LEVEL_LOW);
}


VOID_T touch_into_sleep_mode(VOID_T)
{
    //tkl_system_delay(1);
    matrixKeyConfigSleep();
    TDD_TOUCH_LOGD("touch sleep down");
}
STATIC UINT8_T  pre_valid_key = 0xff, pre_temp_key = 0xff;
VOID_T touch_exit_sleep_mode(VOID_T)
{
    //tkl_system_delay(1);
    matrixKeyInit();
    pre_valid_key = 0xff;
    //extern OPERATE_RET tbl_lock_fitting_blec_app_pre_connect_req(VOID_T);
    //tbl_lock_fitting_blec_app_pre_connect_req();//这个有快速连接的作用           
    TDD_TOUCH_LOGD("touch wake up");
}

VOID_T tdd_touch_irq_interrupt_handler(VOID_T *args)
{
    TUYA_GPIO_LEVEL_E gpio_level;
    button_sensor_mapping_t *bs = (button_sensor_mapping_t *)args;
    tkl_system_delay(5);
    tkl_gpio_read(bs->pin_id, &gpio_level);
    TDD_TOUCH_LOGD("bs_irq, id: %d, mode: %d", bs->pin_id, bs->pin_mode);
    TDD_TOUCH_LOGD("touch irq, sleep state: %d ,gpio[%d]", touch_sleep_state,gpio_level);
    if (touch_sleep_state != FALSE && gpio_level == 0) {
        /* Touch interrupt occurs, wake up the system */
#if (configSUPORT_SLEEP_MODE)
        extern OPERATE_RET tuya_sleep_wakeup_handler(BOOL_T is_irq_context_env);
        tuya_sleep_wakeup_handler(TRUE);
#endif

        tdd_touch_sched_event_send_only_evt(TOUCH_IRQ_EVENT);
    }
}
STATIC UINT8_T touch_read_key_comfirm(UINT8_T temp_key_val)
{
    STATIC UINT16_T  normal_key_count = 0;
    STATIC UINT16_T  no_key_count = 0;

    
    STATIC UINT8_T key_long_stu = 0;
    UINT8_T result = 0xff;
    if(matrixKeyHandle.row)return result;
    //TDD_TOUCH_LOGD("pre_valid_key[%d]",pre_valid_key);
    if (temp_key_val == 0xff) { //no any key pressed
        no_key_count++;

        if (no_key_count > 3) {
            pre_valid_key = 0xff;
            no_key_count = 0;
            //TDD_TOUCH_LOGD("test1");
        }
        pre_temp_key = 0xff;
        normal_key_count = 0;
        key_long_stu = 0;
        return 0xff;
    }

    no_key_count = 0;
    if (temp_key_val != pre_temp_key) {
        pre_temp_key = temp_key_val;
        return 0xff;
    }

    if (normal_key_count < 0xffff)
        normal_key_count ++;

    if ((normal_key_count >= 1) && (pre_valid_key == 0xff)) {
        pre_valid_key = temp_key_val;   //key short press
        TDD_TOUCH_LOGD("key short press: %d", pre_valid_key);
        return pre_valid_key;
    }
    //TDD_TOUCH_LOGD("normal_key_count: %d %d", normal_key_count,key_long_stu);
    if ((normal_key_count >= (LONG_PRESS_TIME/(KEY_SCAN_PERIOD*MATRIX_KEY_ROW_CNT))) &&(key_long_stu == 0)) {//这里扫描三行算一个周期
        //key long press
        key_long_stu = 1;
        TDD_TOUCH_LOGD("key long press: %d", pre_valid_key);
        return (pre_valid_key|0x80);  //first bit means long press
    }

    return result;
}

STATIC VOID_T touch_sched_event_handler(INT32_T evt_id, VOID_T *data)
{
    UINT8_T key;
    if(evt_id != TOUCH_SCANED_KEY_EVENT)
        TDD_TOUCH_LOGD("touch sched event handler: %d", evt_id);
    switch (evt_id) {
        case TOUCH_IRQ_EVENT:
        case TOUCH_EXIT_SLEEP_EVENT: {
            //!< The TOUCH_IRQ_EVENT occurs before the TOUCH_EXIT_SLEEP_EVENT, and at this time the i2c has not been reinitialized yet.
            if (touch_sleep_state) {
                touch_exit_sleep_mode();

                touch_scan_key_timer_reset(KEY_SCAN_PERIOD);
                touch_sleep_state = FALSE;
                TDD_TOUCH_LOGI("touch exit sleep");
            }

            if (evt_id == TOUCH_IRQ_EVENT) {
                key = touch_read_key_comfirm(touch_read_press_key());
                if (key != 0xFF) {
                    pwd_msg_t pwd_msg = {0};
                    pwd_msg.key_press_value = key;
                    if (touch_send_msg_to_app_cb != NULL)
                        touch_send_msg_to_app_cb(&pwd_msg);
                }
            }
        } break;

        case TOUCH_INTO_SLEEP_EVENT: {
            if (!touch_sleep_state) {
                touch_scan_key_timer_stop();

                touch_sleep_state = TRUE;
                touch_into_sleep_mode();
                TDD_TOUCH_LOGI("touch into sleep");
            }
        } break;

        case TOUCH_SCANED_KEY_EVENT:
            /* read press key */
            if (touch_sleep_state) {
                TDD_TOUCH_LOGE("touch scan event, but touch sleep!");
                break;
            }
            key = touch_read_key_comfirm(touch_read_press_key());

            if (key != 0xFF) {
                pwd_msg_t pwd_msg;
                pwd_msg.key_press_value = (key&0x7f);
                pwd_msg.key_long_press_stu = (key>>7);
#if (configSUPORT_SLEEP_MODE)
                extern OPERATE_RET tuya_sleep_wakeup_handler(BOOL_T is_irq_context_env);
                tuya_sleep_wakeup_handler(FALSE);
#endif
                if (touch_send_msg_to_app_cb != NULL)
                    touch_send_msg_to_app_cb(&pwd_msg);
            }
            break;

        default: {
        } break;
    }

    if (data != NULL) {
        tal_free((VOID_T*)data);
    }
}
OPERATE_RET tdd_touch_drv_init(touch_send_msg_to_app cb)
{
    matrixKeyInit();
    gpio_config(0x23, OUTPUT, PULL_LOW);
    //gpio_set(0x23,TUYA_GPIO_LEVEL_HIGH);
    touch_send_msg_to_app_cb = cb;
    //tkl_system_delay(500);
    gpio_set(0x23,TUYA_GPIO_LEVEL_LOW);
    touch_into_sleep_mode();
    touch_sleep_state = TRUE;
    TDD_TOUCH_LOGI("touch chip init ok");
    return OPRT_OK;
}

OPERATE_RET tdd_touch_drv_init_enhanced(touch_common_paras_t *param, touch_send_msg_to_app cb)
{
    return OPRT_OK;
}

OPERATE_RET tdd_touch_into_sleep_immediately(VOID_T)
{
    touch_sched_event_handler(TOUCH_INTO_SLEEP_EVENT, NULL);
    return OPRT_OK;
}

OPERATE_RET tdd_touch_exit_sleep_immediately(VOID_T)
{
    return tdd_touch_sched_event_send_only_evt(TOUCH_EXIT_SLEEP_EVENT);
}


