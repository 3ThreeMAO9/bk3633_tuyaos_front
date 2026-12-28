/**
 * @file tdl_lock_port_lpm.c
 * @brief This is tdl_lock_port_lpm file
 * @version 1.0
 * @date 2021-09-10
 *
 * @copyright Copyright 2021-2023 Tuya Inc. All Rights Reserved.
 *
 */

#include "tdl_lock_port_lpm.h"
#include "tdl_lock_port_core.h"
#include "tal_sleep.h"
#include "tal_watchdog.h"

extern void uart_printf(const char *fmt, ...);

#if (configSUPORT_SLEEP_MODE)

/***********************************************************************
 ********************* constant ( macro and enum ) *********************
 **********************************************************************/
#define LP_MGR_LOGE(...)        TAL_PR_ERR(__VA_ARGS__)
#define LP_MGR_LOGI(...)        TAL_PR_INFO(__VA_ARGS__)
#define LP_MGR_LOGD(...)        TAL_PR_DEBUG(__VA_ARGS__)

typedef enum {
    PM_MGR_WAKEUP_EVENT = 1,
} ENUM_PM_MGR_SCHED_EVENTS;

/***********************************************************************
 ********************* struct ******************************************
 **********************************************************************/


/***********************************************************************
 ********************* variable ****************************************
 **********************************************************************/
STATIC BOOL_T lp_mgr_enter_sleep_state = FALSE;
STATIC BOOL_T lp_mgr_sleep_funcion_stu = TRUE;
STATIC lp_mgr_param_t lp_mgr_param = LP_MGR_DEFAULT_PARAM;

STATIC TIMER_ID enter_sleep_timer_id = NULL;
STATIC TIMER_ID sleep_mode_feed_dog_timer_id = NULL;

/***********************************************************************
 ********************* function ****************************************
 **********************************************************************/
TUYA_WEAK_ATTRIBUTE OPERATE_RET lp_mgr_set_enter_sleep_ticks(UINT32_T ticks);
TUYA_WEAK_ATTRIBUTE OPERATE_RET lp_mgr_enter_sleep_prepare_handler(VOID_T);
TUYA_WEAK_ATTRIBUTE BOOL_T lp_mgr_sleep_allowed_check(VOID_T);

STATIC INT32_T lp_mgr_sched_event_send(INT32_T sched_event);
STATIC VOID_T lp_mgr_sched_event_handler(INT32_T evt_id, VOID_T *data);

STATIC OPERATE_RET __enter_sleep(VOID_T)
{
    uart_printf("[lpm] __enter_sleep enter\r\n");

    lp_mgr_enter_sleep_prepare_handler();

#if (configUSE_BLE_MODULE && configLOCK_BLE_CONTINUE_ADV_MODE)
    tbl_lock_ble_advertising_pending_start(ADV_ENTER_SLEEP, TUYA_BLE_APP_ON_DEMAND_ADV_PERIOD);
#endif

    LP_MGR_LOGD("==> lp mgr sleep");

    lp_mgr_enter_sleep_state = TRUE;

    //! system in sleep mode, if needn't feed wdt, stop it
    if (!lp_mgr_param.need_sleep_mode_feed_wdt) {
        tal_watchdog_stop();
    }

    uart_printf("[lpm] calling tal_cpu_allow_sleep\r\n");
    tal_cpu_allow_sleep();
    uart_printf("[lpm] tal_cpu_allow_sleep returned\r\n");
    return OPRT_OK;
}

STATIC VOID_T sleep_mode_feed_dog_timer_callback(TIMER_ID timer_id, VOID_T *arg)
{
    //!< do nothing, tuya_main_loop() will feed watchdog
}

STATIC VOID_T enter_sleep_timeout_callback(TIMER_ID timer_id, VOID_T *arg)
{
    (VOID_T)(arg);
    (VOID_T)(timer_id);

    if (lp_mgr_sleep_funcion_stu == FALSE) {
        lp_mgr_set_enter_sleep_ticks(lp_mgr_param.not_allowed_wait_period);
        return;
    }

    //!< pending whether allow sleep or not.
    if (FALSE == lp_mgr_sleep_allowed_check()) {
        lp_mgr_set_enter_sleep_ticks(lp_mgr_param.not_allowed_wait_period);
        return;
    }

    //!< here allow into sleep, need to control peripheral
    __enter_sleep();
}

TUYA_WEAK_ATTRIBUTE OPERATE_RET lp_mgr_set_enter_sleep_ticks(UINT32_T ticks)
{
    if (enter_sleep_timer_id == NULL) {
        if (tal_sw_timer_create(enter_sleep_timeout_callback, NULL, &enter_sleep_timer_id) != OPRT_OK) {
            return OPRT_RESOURCE_NOT_READY;
        }
    }

    //LP_MGR_LOGD("lp mgr set sleep tick=%d", ticks);
    return tal_sw_timer_start(enter_sleep_timer_id, ticks, TAL_TIMER_ONCE);
}

TUYA_WEAK_ATTRIBUTE OPERATE_RET lp_mgr_stop_enter_sleep_ticks(VOID_T)
{
    if (enter_sleep_timer_id != NULL) {
        return tal_sw_timer_stop(enter_sleep_timer_id);
    }

    return OPRT_RESOURCE_NOT_READY;
}

TUYA_WEAK_ATTRIBUTE BOOL_T lp_mgr_sleep_allowed_check(VOID_T)
{
    // TODO... complete it at custom app layer
    return FALSE;
}

TUYA_WEAK_ATTRIBUTE OPERATE_RET lp_mgr_enter_sleep_prepare_handler(VOID_T)
{
    // TODO... complete it at custom app layer
    return OPRT_OK;
}

TUYA_WEAK_ATTRIBUTE OPERATE_RET lp_mgr_exit_sleep_prepare_handler(VOID_T)
{
    // TODO... complete it at custom app layer
    return OPRT_OK;
}

TUYA_WEAK_ATTRIBUTE OPERATE_RET lp_mgr_force_enter_sleep(VOID_T)
{
    lp_mgr_stop_enter_sleep_ticks();
    lp_mgr_sleep_funcion_stu = TRUE;

    __enter_sleep();
    return OPRT_OK;
}

TUYA_WEAK_ATTRIBUTE BOOL_T lp_mgr_get_sleep_state(VOID_T)
{
    return lp_mgr_enter_sleep_state;
}

TUYA_WEAK_ATTRIBUTE OPERATE_RET lp_mgr_set_sleep_enable(BOOL_T state)
{
    lp_mgr_sleep_funcion_stu = state;
    return OPRT_OK;
}

TUYA_WEAK_ATTRIBUTE OPERATE_RET lp_mgr_init(lp_mgr_param_t *param)
{
    OPERATE_RET ret;

    if (param != NULL) {
        memcpy(&lp_mgr_param, param, SIZEOF(lp_mgr_param_t));
    } else {
        LP_MGR_LOGD("lp mgr set param err, use default");
    }

    //!< create enter sleep timer ticks.
    if (enter_sleep_timer_id == NULL) {
        ret = tal_sw_timer_create(enter_sleep_timeout_callback, NULL, &enter_sleep_timer_id);
    }

    //!< create and start sleep mode feed watchdog interval.
    if (lp_mgr_param.need_sleep_mode_feed_wdt && sleep_mode_feed_dog_timer_id == NULL) {
       ret += tal_sw_timer_create(sleep_mode_feed_dog_timer_callback, NULL, &sleep_mode_feed_dog_timer_id);
       ret += tal_sw_timer_start(sleep_mode_feed_dog_timer_id, lp_mgr_param.feed_wdt_period, TAL_TIMER_CYCLE);
    }

    lp_mgr_sleep_funcion_stu = TRUE;
    lp_mgr_enter_sleep_state = FALSE;
    return ret;
}

TUYA_WEAK_ATTRIBUTE OPERATE_RET lp_mgr_wakeup_handler(BOOL_T is_irq_context_env)
{
    if (lp_mgr_enter_sleep_state) {
        lp_mgr_enter_sleep_state = FALSE;
        tal_cpu_force_wakeup();

        if (is_irq_context_env) {
            //!< It may be woken up by an interrupt, so no further operations are performed in the irq context,
            //!< and the event is sent to the mainloop for execution
            lp_mgr_sched_event_send(PM_MGR_WAKEUP_EVENT);
        } else {
            //!< systerm wakeup, restart wdt
            if (!lp_mgr_param.need_sleep_mode_feed_wdt) {
                TUYA_WDOG_BASE_CFG_T wdog_cfg = {
                    .interval_ms = 3000,
                };
                tal_watchdog_start(&wdog_cfg);
            }

            lp_mgr_exit_sleep_prepare_handler();

#if (configUSE_BLE_MODULE && configLOCK_BLE_CONTINUE_ADV_MODE)
            tbl_lock_ble_advertising_pending_start(ADV_EXIT_SLEEP, TUYA_BLE_APP_ON_DEMAND_ADV_PERIOD);
#endif
        }
    }

    lp_mgr_set_enter_sleep_ticks(lp_mgr_param.enter_sleep_default_period);
    return OPRT_OK;
}

OPERATE_RET tuya_sleep_wakeup_handler(BOOL_T is_irq_context_env)
{
    return lp_mgr_wakeup_handler(is_irq_context_env);
}

STATIC INT32_T lp_mgr_sched_event_send(INT32_T sched_event)
{
    tuya_ble_custom_evt_t custom_evt;

    custom_evt.evt_id = sched_event;
    custom_evt.data = NULL;
    custom_evt.custom_event_handler = lp_mgr_sched_event_handler;
    return tuya_ble_custom_event_send(custom_evt);
}

STATIC VOID_T lp_mgr_sched_event_handler(INT32_T evt_id, VOID_T *data)
{
    if (evt_id == PM_MGR_WAKEUP_EVENT) {
        LP_MGR_LOGD("==> lp mgr wakeup");

        //!< systerm wakeup, restart wdt
        if (!lp_mgr_param.need_sleep_mode_feed_wdt) {
            TUYA_WDOG_BASE_CFG_T wdog_cfg = {
                .interval_ms = 3000,
            };
            tal_watchdog_start(&wdog_cfg);
        }

        lp_mgr_exit_sleep_prepare_handler();

#if (configUSE_BLE_MODULE && configLOCK_BLE_CONTINUE_ADV_MODE)
        tbl_lock_ble_advertising_pending_start(ADV_EXIT_SLEEP, TUYA_BLE_APP_ON_DEMAND_ADV_PERIOD);
#endif
    }
}

dev_lp_mgr_ops_t dev_lp_mgr_ops = {
    .sleep_allowed_check            = &lp_mgr_sleep_allowed_check,
    .enter_sleep_prepare_handler    = &lp_mgr_enter_sleep_prepare_handler,
    .exit_sleep_prepare_handler     = &lp_mgr_exit_sleep_prepare_handler,

    .set_enter_sleep_ticks          = &lp_mgr_set_enter_sleep_ticks,
    .stop_enter_sleep_ticks         = &lp_mgr_stop_enter_sleep_ticks,
    .force_enter_sleep              = &lp_mgr_force_enter_sleep,
    .get_sleep_state                = &lp_mgr_get_sleep_state,
    .set_sleep_enable               = &lp_mgr_set_sleep_enable,

    .wakeup_handler                 = &lp_mgr_wakeup_handler,
    .init                           = &lp_mgr_init,
};

#endif

