/**
 * @file tdd_fp_comm.c
 * @brief This is tdd_fp_comm file
 * @version 1.0
 * @date 2021-09-10
 *
 * @copyright Copyright 2021-2023 Tuya Inc. All Rights Reserved.
 *
 */
#include "tdd_fp_comm.h"
#include "tdd_fp_protocol.h"
#include "tal_log.h"
#include "tal_sw_timer.h"
#include "tal_system.h"
#include "tal_memory.h"
#include "tuya_ble_api.h"

/***********************************************************************
 ********************* constant ( macro and enum ) *********************
 **********************************************************************/
#define TDD_FP_LOGI(...)                TAL_PR_INFO(__VA_ARGS__)

#if (TDD_FP_LOG_ENABLE)
#define TDD_FP_LOGD(...)                TAL_PR_DEBUG(__VA_ARGS__)
#define TDD_FP_HEXDUMP_LOGD(...)        TAL_PR_HEXDUMP_DEBUG(__VA_ARGS__)
#else
#define TDD_FP_LOGD(...)
#define TDD_FP_HEXDUMP_LOGD(...)
#endif

/* Timer handles */
#define FP_DRV_TIMER_NUMS               ( 3 )

#define FP_DRV_TIMER_ID_PWR_SUPPLY      ( 0 )   //!< power supply timeout timer
#define FP_DRV_TIMER_ID_UART_TIMEOUT    ( 1 )   //!< uart communicate timeout timer
#define FP_DRV_TIMER_ID_LONG_PRESS      ( 2 )   //!< long touch duration timer

/***********************************************************************
 ********************* struct ******************************************
 **********************************************************************/
#pragma pack(1)
typedef struct {
    UINT32_T period;
    TIMER_TYPE type;
    INT32_T id;
    VOID_T (*cb)(VOID_T *, VOID_T *);
} xTimeParas;
#pragma pack()

#pragma pack(1)
typedef struct {
    UINT32_T len;
    UINT8_T  data[];
} sched_event_data_t;
#pragma pack()

/***********************************************************************
 ********************* variable ****************************************
 **********************************************************************/
fp_send_msg_to_app fp_send_msg_to_app_cb = NULL;

STATIC VOID_T fp_drv_timer_callback_pwrup(TIMER_ID timer_id, VOID_T *arg);
STATIC VOID_T fp_drv_timer_callback_uart_timeout(TIMER_ID timer_id, VOID_T *arg);
STATIC VOID_T fp_drv_timer_callback_long_press(TIMER_ID timer_id, VOID_T *arg);

INT32_T tdd_fp_sched_event_post_only_evt(ENUM_FP_SCHED_EVENTS sched_event);

VOID_T *xFpDrvTimerHandle[FP_DRV_TIMER_NUMS] = {NULL};
STATIC xTimeParas xFpDrvTimer[FP_DRV_TIMER_NUMS] = {
    {(200),         TAL_TIMER_ONCE,         0,        fp_drv_timer_callback_pwrup},
    {(2000),        TAL_TIMER_ONCE,         1,         fp_drv_timer_callback_uart_timeout},
    {(5000),        TAL_TIMER_ONCE,         2,         fp_drv_timer_callback_long_press},
};

fp_op_info_t  fp_op_info;
fp_rcv_info_t fp_rcv_info;

fp_long_press_callback_t fp_long_press_cb = {
    .handler      = NULL,
};

/***********************************************************************
 ********************* function ****************************************
 **********************************************************************/
//protocol
extern VOID_T tdd_fp_protocol_init(VOID_T);
extern VOID_T tdd_fp_reset_protocol_parse(VOID_T);
extern VOID_T tdd_fp_protocol_parse(UINT8_T *p_data, UINT16_T len);
extern VOID_T tdd_fp_pkg_handle(UINT8_T *data, UINT16_T size);
extern VOID_T tdd_fp_app_cmd_match(fp_cmd_info_t *cmd_info);
extern VOID_T tdd_fp_reset_default_cmd(VOID_T);
extern VOID_T tdd_fp_cmd_into_sleep(VOID_T);

//port
extern OPERATE_RET tdd_fp_pwr_supply_on(VOID_T);
extern OPERATE_RET tdd_fp_pwr_supply_off(VOID_T);
extern OPERATE_RET tdd_fp_uart_open(UINT32_T baud_rate);
extern OPERATE_RET tdd_fp_uart_close(VOID_T);
extern OPERATE_RET tdd_fp_uart_send(UINT8_T *data, UINT16_T size);
extern BOOL_T tdd_fp_get_uart_stu(VOID_T);
extern UINT32_T tdd_fp_get_irq_pin_stu(VOID_T);
extern OPERATE_RET tdd_fp_port_init(VOID_T);

STATIC VOID_T create_fp_module_related_timer(VOID_T)
{
    for (INT32_T id=0; id<FP_DRV_TIMER_NUMS; id++) {
        tal_sw_timer_create(xFpDrvTimer[id].cb, NULL, &xFpDrvTimerHandle[id]);

        if (xFpDrvTimerHandle[id] == NULL) {
            TDD_FP_LOGI("create fp timer failed, id->[%d]", id);
        }
    }
}

STATIC VOID_T fp_pwr_supply_timeout_reset(UINT32_T ticks)
{
    INT32_T id = FP_DRV_TIMER_ID_PWR_SUPPLY;
    TDD_FP_LOGD("fp_pwr_supply_timeout_reset:%d", ticks);
    tal_sw_timer_start(xFpDrvTimerHandle[id], ticks, xFpDrvTimer[id].type);
}

//STATIC VOID_T fp_pwr_supply_timeout_stop(VOID_T) {
//   INT32_T id = FP_DRV_TIMER_ID_PWR_SUPPLY;
//   tal_sw_timer_stop(xFpDrvTimerHandle[id]);
//}

STATIC VOID_T fp_uart_timeout_reset(UINT32_T ticks)
{
    INT32_T id = FP_DRV_TIMER_ID_UART_TIMEOUT;
    tal_sw_timer_start(xFpDrvTimerHandle[id], ticks, xFpDrvTimer[id].type);
}

/*STATIC*/ VOID_T fp_uart_timeout_stop(VOID_T)
{
   INT32_T id = FP_DRV_TIMER_ID_UART_TIMEOUT;
   tal_sw_timer_stop(xFpDrvTimerHandle[id]);
}

STATIC VOID_T fp_long_press_timeout_reset(UINT32_T ticks)
{
    INT32_T id = FP_DRV_TIMER_ID_LONG_PRESS;
    tal_sw_timer_start(xFpDrvTimerHandle[id], ticks, xFpDrvTimer[id].type);
}

VOID_T fp_long_press_timeout_stop(VOID_T)
{
   INT32_T id = FP_DRV_TIMER_ID_LONG_PRESS;
   tal_sw_timer_stop(xFpDrvTimerHandle[id]);
}

STATIC VOID_T fp_drv_timer_callback_pwrup(TIMER_ID timer_id, VOID_T *arg)
{
    TDD_FP_LOGD("fp_drv_timer_callback_pwrup");
    tdd_fp_sched_event_post_only_evt(FP_SND_PKT_EVENT);
}

STATIC VOID_T fp_drv_timer_callback_uart_timeout(TIMER_ID timer_id, VOID_T *arg)
{
    tdd_fp_sched_event_post_only_evt(FP_UART_COMMUNICATE_TIMEOUT_EVENT);
}

STATIC VOID_T fp_drv_timer_callback_long_press(TIMER_ID timer_id, VOID_T *arg)
{
    tdd_fp_sched_event_post_only_evt(FP_LONG_PRESS_TRIGGER_EVENT);
}

STATIC VOID_T fp_op_info_stu_reset(VOID_T)
{
    fp_op_info.cur_stu = FP_OP_CUR_STU_IDLE;
}

//STATIC VOID_T fp_op_finish_without_pwrdown(VOID_T) {
//    tdd_fp_uart_close();
//    fp_op_info_stu_reset();
//}

STATIC VOID_T fp_op_finish_with_pwrdown(VOID_T)
{
    /* if irq pin is still low */
    if (tdd_fp_get_irq_pin_stu() != fp_op_info.common_paras.default_int_level) {
        tdd_fp_cmd_into_sleep();
        tdd_fp_sched_event_post_only_evt(FP_SND_PKT_EVENT);
        return;
    }

    tdd_fp_uart_close();
    fp_op_info_stu_reset();

    tdd_fp_pwr_supply_off();
    tdd_fp_reset_default_cmd();
}

OPERATE_RET tdd_fp_uart_occupied_release_handle(VOID_T)
{
    return tdd_fp_sched_event_post_only_evt(FP_UART_OCCUPIED_RELEASE);
}

OPERATE_RET tdd_fp_press_event_handle(UINT32_T int_pin_level)
{
    ENUM_FP_SCHED_EVENTS event = (int_pin_level != fp_op_info.common_paras.default_int_level) ? (FP_FINGER_PRESS_EVENT) : (FP_FINGER_RAISE_EVENT);
    TDD_FP_LOGD("tdd_fp_press_event_handle, fp_stu: %d, pin_level: %d", fp_op_info.cur_stu, int_pin_level);

    if (fp_op_info.cur_stu == FP_OP_CUR_STU_IDLE) {     //If the irq signal is unstable in operating mode
#if (configSUPORT_SLEEP_MODE)
        extern OPERATE_RET tuya_sleep_wakeup_handler(VOID_T);
        tuya_sleep_wakeup_handler();
#endif
        // extern void gpio_set(uint8_t gpio, uint8_t val);
        // gpio_set(0x23,TUYA_GPIO_LEVEL_HIGH);
        tdd_fp_sched_event_post_only_evt(event);
    }
    return OPRT_OK;
}

OPERATE_RET tdd_fp_uart_input_data_handler(UINT8_T *data, UINT16_T len)
{
//    TDD_FP_HEXDUMP_LOGD("fp uart input", data, len);
    tdd_fp_protocol_parse(data, len);
    return OPRT_OK;
}

OPERATE_RET tdd_fp_long_press_handler_register(fp_long_press_callback_t *cb)
{
    fp_long_press_cb.handler = cb->handler;
    fp_long_press_cb.period = cb->period;

    return OPRT_OK;
}

OPERATE_RET tdd_fp_long_press_handler_release(VOID_T)
{
    fp_long_press_cb.handler = NULL;
    fp_long_press_cb.period = 0;

    return OPRT_OK;
}

OPERATE_RET tdd_fp_set_enroll_nbs(UINT8_T capture_nums)
{
    if (capture_nums == 0 || capture_nums > 36)
        return OPRT_INVALID_PARM;

    fp_op_info.common_paras.enroll_counter = capture_nums;
    return OPRT_OK;
}

INT32_T tdd_fp_get_enroll_nbs(VOID_T)
{
    return fp_op_info.common_paras.enroll_counter;
}

VOID_T tdd_fp_op_limit_hold(VOID_T)
{
    UINT32_T irq_mask = tal_system_enter_critical();
    fp_op_info.op_limit = TRUE;
    tal_system_exit_critical(irq_mask);
}

VOID_T tdd_fp_op_limit_release(VOID_T)
{
    UINT32_T irq_mask = tal_system_enter_critical();
    fp_op_info.op_limit = FALSE;
    tal_system_exit_critical(irq_mask);
}

BOOL_T tdd_fp_get_op_limit_state(VOID_T)
{
    return fp_op_info.op_limit;
}

VOID_T tdd_fp_enroll_success_handler(VOID_T)
{

}

VOID_T tdd_fp_enroll_failed_handler(VOID_T)
{
    /* For example: fp enroll cancel */
    fp_op_info.work_mode        = FP_WKM_MATCH;
    fp_op_info.cur_enroll_cnt   = 0;
    fp_op_info.total_enroll_cnt = 0;
    TDD_FP_LOGI("tdd_fp_enroll_failed_handler");
    fp_op_finish_with_pwrdown();
}

OPERATE_RET tdd_fp_module_init(fp_common_paras_t *fixed_paras, fp_send_msg_to_app cb)
{
    fp_op_info.work_mode    = FP_WKM_MATCH;
    fp_op_info.cur_stu      = FP_OP_CUR_STU_IDLE;
    fp_op_info.op_limit     = FALSE;

    /* create fp module used timer */
    create_fp_module_related_timer();

    /* fp long press register, for example */
    //fp_long_press_callback_t example = {.handler = xxx_function, .period = 3000,};
    //fp_long_press_handler_register(&example);

    memcpy(&fp_op_info.common_paras.baud, fixed_paras, SIZEOF(fp_common_paras_t));
    fp_send_msg_to_app_cb = cb;

    /* if uart is multiplexing, wait for other module release*/
    if (fp_op_info.common_paras.uart_is_multiplexing) {
        TDD_FP_LOGI("fp uart is occupied, wait for release");
    } else {
        tdd_fp_port_init();
        tdd_fp_protocol_init();
    }

    TDD_FP_LOGI("fp module init ok");
    return OPRT_OK;
}

STATIC VOID_T tdd_fp_sched_event_handler(INT32_T evt_id, VOID_T *data)
{
    sched_event_data_t *sched_data = (sched_event_data_t *)data;
    fp_msg_t fp_report = {0, 0, 0, 0, 0};

    switch (evt_id) {
        case FP_FINGER_PRESS_EVENT:
            if (fp_op_info.match_wait_finger_raise || fp_op_info.enroll_wait_finger_raise) {
                TDD_FP_LOGD("finger already pressed, please wait it raise");
                fp_uart_timeout_reset(fp_op_info.op_timeout);
                return;
            }

            if (tdd_fp_get_op_limit_state()) {
                fp_op_info.match_wait_finger_raise = TRUE;  //will scan and wait finger raise
                /* currently limit operate */
                fp_report.op_cmd = FP_MATCH1N;
                fp_report.op_result = 1;
                fp_send_msg_to_app_cb(&fp_report);
                TDD_FP_LOGI("fp op limit, fp report: cmd[match], result[1]");
            }

            TDD_FP_LOGI("fp pressed, cur stu->[%d]", fp_op_info.cur_stu);
            if (fp_op_info.cur_stu == FP_OP_CUR_STU_IDLE) {
                fp_op_info.cur_stu = FP_OP_CUR_STU_FINGER_PRESS;
                tdd_fp_sched_event_post_only_evt(FP_PWR_SUPPLY_ON_EVENT);
            }

            /* Based fingerprint long press execution event handler */
            if (fp_long_press_cb.handler != NULL) {
                fp_long_press_timeout_reset(fp_long_press_cb.period);
            }
            break;

        case FP_START_WITHOUT_FINGER_PRESS_EVENT:
            if (fp_op_info.cur_stu == FP_OP_CUR_STU_IDLE) {
                fp_op_info.cur_stu = FP_OP_CUR_STU_FINGER_PRESS;
                tdd_fp_sched_event_post_only_evt(FP_PWR_SUPPLY_ON_EVENT);
            }
            break;

        case FP_PWR_SUPPLY_ON_EVENT:
            tdd_fp_pwr_supply_on();
            tdd_fp_uart_open(fp_op_info.common_paras.baud);
            tdd_fp_reset_protocol_parse();

            fp_pwr_supply_timeout_reset(fp_op_info.common_paras.pwrup_wait_period);
            fp_op_info.cur_stu = FP_OP_CUR_STU_PWR_UP;
            break;

        case FP_SND_PKT_EVENT:
            if (!tdd_fp_get_uart_stu())
                tdd_fp_uart_open(fp_op_info.common_paras.baud);

            tdd_fp_reset_protocol_parse();
            tdd_fp_uart_send(fp_op_info.cmd_buf, fp_op_info.cmd_size);
            fp_uart_timeout_reset(fp_op_info.op_timeout);
            fp_op_info.cur_stu = FP_OP_CUR_STU_COMMUNICATE;
            break;

        case FP_RCV_PKT_EVENT:
            TDD_FP_HEXDUMP_LOGD("fp rcv pkg", sched_data->data, sched_data->len);
            fp_uart_timeout_stop();
            tdd_fp_pkg_handle(sched_data->data, sched_data->len);
            break;

        case FP_UART_COMMUNICATE_TIMEOUT_EVENT:
            /* fp uart communicate timeout, turn off power supply only in match mode */
            TDD_FP_LOGI("fp uart timeout");
            if (fp_op_info.cmd_buf[CMD_CODE_START_POS] != FP_CMD_INTO_SLEEP) {
                tdd_fp_cmd_into_sleep();
                tdd_fp_sched_event_post_only_evt(FP_SND_PKT_EVENT);
            } else {
                tdd_fp_uart_close();
                fp_op_info_stu_reset();

                if (fp_op_info.work_mode != FP_WKM_ENROLL) {
                    tdd_fp_pwr_supply_off();
                    tdd_fp_reset_default_cmd();
                    fp_op_info.match_wait_finger_raise = FALSE; //tudo tuya public test
                    fp_op_info.enroll_wait_finger_raise = FALSE;
                }
            }
            break;

        case FP_OP_FINISH_WITH_PWRDOWN_EVENT:
            fp_op_finish_with_pwrdown();
            break;

        case FP_FINGER_RAISE_EVENT:
            TDD_FP_LOGD("fp raise, it may not be accurate");
            if (fp_long_press_cb.handler != NULL)
                fp_long_press_timeout_stop();
            break;

        case FP_LONG_PRESS_TRIGGER_EVENT:
            if (fp_long_press_cb.handler != NULL)
               (*fp_long_press_cb.handler)();
            break;

        case FP_UART_OCCUPIED_RELEASE: {
            TDD_FP_LOGD("fp uart occupied release, init fp module");
            tdd_fp_port_init();
            tdd_fp_protocol_init();
        } break;

        default:
            break;
    }

    if (sched_data != NULL) {
        tal_free((VOID_T*)sched_data);
    }
}

INT32_T tdd_fp_sched_event_post_with_data(ENUM_FP_SCHED_EVENTS sched_event, VOID_T *data, UINT16_T len)
{
    tuya_ble_custom_evt_t custom_evt;
    sched_event_data_t* custom_data = tal_malloc(SIZEOF(sched_event_data_t) + len);

    if(custom_data == NULL) {
        return OPRT_MALLOC_FAILED;
    }

    custom_data->len = len;
    memcpy(custom_data->data, data, len);

    custom_evt.evt_id = sched_event;
    custom_evt.data = custom_data;
    custom_evt.custom_event_handler = tdd_fp_sched_event_handler;

    return tuya_ble_custom_event_send(custom_evt);
}

INT32_T tdd_fp_sched_event_post_only_evt(ENUM_FP_SCHED_EVENTS sched_event)
{
    tuya_ble_custom_evt_t custom_evt;

    custom_evt.evt_id = sched_event;
    custom_evt.data = NULL;
    custom_evt.custom_event_handler = tdd_fp_sched_event_handler;

    return tuya_ble_custom_event_send(custom_evt);
}


