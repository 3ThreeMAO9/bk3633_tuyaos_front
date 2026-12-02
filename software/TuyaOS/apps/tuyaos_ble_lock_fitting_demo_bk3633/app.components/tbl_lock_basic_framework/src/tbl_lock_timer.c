/**
 * @file tbl_lock_timer.c
 * @brief This is tbl_lock_timer file
 * @version 1.0
 * @date 2021-09-10
 *
 * @copyright Copyright 2021-2023 Tuya Inc. All Rights Reserved.
 *
 */

#include "tbl_lock_timer.h"
#include "tbl_lock_include.h"

/***********************************************************************
 ********************* constant ( macro and enum ) *********************
 **********************************************************************/
#if (STORAGE_AUTH_RECORD_POLICY == WAIT_OPERATE_DOORLOCK_FINISH)
#define STORAGE_AUTH_RECORD_NUMS        ( 1 )
#else
#define STORAGE_AUTH_RECORD_NUMS        ( 0 )
#endif

#if (configUSE_VOICE_MODULE)
#define INTERACTIVE_TIMER_NUMS          ( 2 )
#else
#define INTERACTIVE_TIMER_NUMS          ( 0 )
#endif

#if (TBL_LOCK_LOG_ENABLE)
#define TRACE_RUN_TIMER_NUMS            ( 1 )
#else
#define TRACE_RUN_TIMER_NUMS            ( 0 )
#endif

#if (configUSE_BM_MODULE)
#define BM_TIMER_USED_NUMS              ( 1 )
#else
#define BM_TIMER_USED_NUMS              ( 0 )
#endif

#if (configUSE_NFC_MODULE)
#define NFC_TIMER_USED_NUMS             ( 1 )
#else
#define NFC_TIMER_USED_NUMS             ( 0 )
#endif

#if (configUSE_FP_MODULE)
#define FP_TIMER_USED_NUMS              ( 1 )
#else
#define FP_TIMER_USED_NUMS              ( 0 )
#endif

#if (configUSE_M2M_MODULE && (TUYA_M2M_TYPE == TUYA_M2M_WIFI) && (TUYA_M2M_MODULE == M2M_WIFI_MODULE_AC7916))
#define STREAM_TIMER_USED_NUMS          ( 1 )
#else
#define STREAM_TIMER_USED_NUMS          ( 0 )
#endif

#if (configSUPPORT_LOCAL_TEST)
#define LOCAL_TEST_TIMER_USED_NUMS      ( 1 )
#else
#define LOCAL_TEST_TIMER_USED_NUMS      ( 0 )
#endif

#define LOCK_BASIC_TIMER_NUMS           ( 8 + STORAGE_AUTH_RECORD_NUMS + INTERACTIVE_TIMER_NUMS + TRACE_RUN_TIMER_NUMS + BM_TIMER_USED_NUMS + NFC_TIMER_USED_NUMS+ FP_TIMER_USED_NUMS + STREAM_TIMER_USED_NUMS + LOCAL_TEST_TIMER_USED_NUMS)

#define LOCK_TIMER_ID_SPECIFIC_ADV_PERIOD         ( 0 ) //!< specific adv timer, such as gw req, doorbell beacom, bingding, on demand adv
#define LOCK_TIMER_ID_SYSTEM_REBOOT               ( 1 )
#define LOCK_TIMER_ID_TRANSMIT_RECORD             ( 2 )
#define LOCK_TIMER_ID_VBAT_PERIOD_SCAN            ( 3 ) //!< block repeat doorbell call requests
#define LOCK_TIMER_ID_VBAT_DELAY_SCAN             ( 4 )
#define LOCK_TIMER_ID_LIMIT_REPEAT_DOORBELL       ( 5 ) //!< block repeat doorbell call requests

#define LOCK_TIMER_ID_STORAGE_AUTH_REOCRD         ( 6 + 0)   //!< storage authentication record timer

#define LOCK_TIMER_ID_VOICE_SET_BACK_TRACK        ( 6 + STORAGE_AUTH_RECORD_NUMS + 0 )
#define LOCK_TIMER_ID_VOICE_LOOP_PLAYBACK         ( 6 + STORAGE_AUTH_RECORD_NUMS + 1 )

#define LOCK_TIMER_ID_TRACE_RUN_DEBUG             ( 6 + STORAGE_AUTH_RECORD_NUMS + INTERACTIVE_TIMER_NUMS + 0)

#define LOCK_TIMER_ID_BM_ENROLL_TIMEOUT           ( 6 + STORAGE_AUTH_RECORD_NUMS + INTERACTIVE_TIMER_NUMS + TRACE_RUN_TIMER_NUMS + 0)   //!< face enroll timeout timer
#define LOCK_TIMER_ID_NFC_ENROLL_TIMEOUT          ( 6 + STORAGE_AUTH_RECORD_NUMS + INTERACTIVE_TIMER_NUMS + TRACE_RUN_TIMER_NUMS + BM_TIMER_USED_NUMS + 0 )  //!< nfc binding timeout timer
#define LOCK_TIMER_ID_FP_ENROLL_TIMEOUT           ( 6 + STORAGE_AUTH_RECORD_NUMS + INTERACTIVE_TIMER_NUMS + TRACE_RUN_TIMER_NUMS + BM_TIMER_USED_NUMS + NFC_TIMER_USED_NUMS + 0 )   //!< fp enroll timeout timer

#define LOCK_TIMER_ID_LOCAL_STREAM                ( 6 + STORAGE_AUTH_RECORD_NUMS + INTERACTIVE_TIMER_NUMS + TRACE_RUN_TIMER_NUMS + BM_TIMER_USED_NUMS + NFC_TIMER_USED_NUMS + FP_TIMER_USED_NUMS + 0 )
#define LOCK_TIMER_ID_MOTOR_AGING_TEST            ( LOCK_TIMER_ID_LOCAL_STREAM + STREAM_TIMER_USED_NUMS + 0 )

/***********************************************************************
 ********************* struct ******************************************
 **********************************************************************/


/***********************************************************************
 ********************* variable ****************************************
 **********************************************************************/
STATIC VOID_T lock_timer_callback_specific_adv_timeout(TIMER_ID timer_id, VOID_T *arg);
STATIC VOID_T lock_timer_callback_reboot(TIMER_ID timer_id, VOID_T *arg);
STATIC VOID_T lock_timer_callback_transmit_record(TIMER_ID timer_id, VOID_T *arg);
STATIC VOID_T lock_timer_callback_vbat_period_scan(TIMER_ID timer_id, VOID_T *arg);
STATIC VOID_T lock_timer_callback_vbat_delay_scan(TIMER_ID timer_id, VOID_T *arg);
STATIC VOID_T lock_timer_callback_limit_repeat_doorbell(TIMER_ID timer_id, VOID_T *arg);
#if (STORAGE_AUTH_RECORD_POLICY == WAIT_OPERATE_DOORLOCK_FINISH)
STATIC VOID_T lock_timer_callback_storage_auth_record(TIMER_ID timer_id, VOID_T *arg);
#endif
#if (configUSE_VOICE_MODULE)
STATIC VOID_T lock_timer_callback_voice_set_back_track(TIMER_ID timer_id, VOID_T *arg);
STATIC VOID_T lock_timer_callback_loop_voice_timeout(TIMER_ID timer_id, VOID_T *arg);
#endif
#if (TBL_LOCK_LOG_ENABLE)
STATIC VOID_T lock_timer_callback_trace_run_debug(TIMER_ID timer_id, VOID_T *arg);
#endif
#if (configUSE_BM_MODULE)
STATIC VOID_T lock_timer_callback_bm_enroll_timeout(TIMER_ID timer_id, VOID_T *arg);
#endif
#if (configUSE_NFC_MODULE)
STATIC VOID_T lock_timer_callback_nfc_enroll_timeout(TIMER_ID timer_id, VOID_T *arg);
#endif
#if (configUSE_FP_MODULE)
STATIC VOID_T lock_timer_callback_fp_enroll_timeout(TIMER_ID timer_id, VOID_T *arg);
#endif
#if (configUSE_M2M_MODULE && (TUYA_M2M_TYPE == TUYA_M2M_WIFI) && (TUYA_M2M_MODULE == M2M_WIFI_MODULE_AC7916))
STATIC VOID_T lock_timer_callback_local_stream(TIMER_ID timer_id, VOID_T *arg);
#endif
#if (configSUPPORT_LOCAL_TEST)
STATIC VOID_T lock_timer_callback_motor_aging_test(TIMER_ID timer_id, VOID_T *arg);
#endif

STATIC TIMER_ID x_lock_timer_handle[LOCK_BASIC_TIMER_NUMS] = {NULL};
STATIC CONST xTimeParas x_lock_timer[LOCK_BASIC_TIMER_NUMS] = {
    {(60000),      TAL_TIMER_ONCE,         LOCK_TIMER_ID_SPECIFIC_ADV_PERIOD,       lock_timer_callback_specific_adv_timeout},
    {(6000),       TAL_TIMER_ONCE,         LOCK_TIMER_ID_SYSTEM_REBOOT,             lock_timer_callback_reboot},
    {(5000),       TAL_TIMER_ONCE,         LOCK_TIMER_ID_TRANSMIT_RECORD,           lock_timer_callback_transmit_record},
    {(10*60000),   TAL_TIMER_CYCLE,        LOCK_TIMER_ID_VBAT_PERIOD_SCAN,          lock_timer_callback_vbat_period_scan},
    {(8000),       TAL_TIMER_ONCE,         LOCK_TIMER_ID_VBAT_DELAY_SCAN,           lock_timer_callback_vbat_delay_scan},
    {(8000),       TAL_TIMER_ONCE,         LOCK_TIMER_ID_LIMIT_REPEAT_DOORBELL,     lock_timer_callback_limit_repeat_doorbell},

#if (STORAGE_AUTH_RECORD_POLICY == WAIT_OPERATE_DOORLOCK_FINISH)
    {(5000),       TAL_TIMER_ONCE,         LOCK_TIMER_ID_STORAGE_AUTH_REOCRD,       lock_timer_callback_storage_auth_record},
#endif

#if (configUSE_VOICE_MODULE)
    {(6000),      TAL_TIMER_ONCE,         LOCK_TIMER_ID_VOICE_SET_BACK_TRACK,      lock_timer_callback_voice_set_back_track},
    {(30000),     TAL_TIMER_ONCE,         LOCK_TIMER_ID_VOICE_LOOP_PLAYBACK,       lock_timer_callback_loop_voice_timeout},
#endif

#if (TBL_LOCK_LOG_ENABLE)
    {(60000),       TAL_TIMER_CYCLE,      LOCK_TIMER_ID_TRACE_RUN_DEBUG,            lock_timer_callback_trace_run_debug},
#endif

#if (configUSE_BM_MODULE)
    {(30000),         TAL_TIMER_ONCE,      LOCK_TIMER_ID_BM_ENROLL_TIMEOUT,         lock_timer_callback_bm_enroll_timeout},
#endif

#if (configUSE_NFC_MODULE)
    {(30000),         TAL_TIMER_ONCE,      LOCK_TIMER_ID_NFC_ENROLL_TIMEOUT,        lock_timer_callback_nfc_enroll_timeout},
#endif

#if (configUSE_FP_MODULE)
    {(30000),         TAL_TIMER_ONCE,      LOCK_TIMER_ID_FP_ENROLL_TIMEOUT,         lock_timer_callback_fp_enroll_timeout},
#endif

#if (configUSE_M2M_MODULE && (TUYA_M2M_TYPE == TUYA_M2M_WIFI) && (TUYA_M2M_MODULE == M2M_WIFI_MODULE_AC7916))
    {(30000),         TAL_TIMER_ONCE,      LOCK_TIMER_ID_LOCAL_STREAM,              lock_timer_callback_local_stream},
#endif

#if (configSUPPORT_LOCAL_TEST)
    {(10000),         TAL_TIMER_CYCLE,     LOCK_TIMER_ID_MOTOR_AGING_TEST,          lock_timer_callback_motor_aging_test},
#endif
};

#if (TIMER_DEBUG)
STATIC CONST CHAR_T *x_lock_timer_str[LOCK_BASIC_TIMER_NUMS] = {
    "LOCK_TIMER_ID_BINDING_TIMEOUT",
    "LOCK_TIMER_ID_SYSTEM_REBOOT",
    "LOCK_TIMER_ID_TRANSMIT_RECORD",
    "LOCK_TIMER_ID_VBAT_PERIOD_SCAN",
    "LOCK_TIMER_ID_VBAT_DELAY_SCAN",
    "LOCK_TIMER_ID_REQUEST_GW_CONN",
    "LOCK_TIMER_ID_LIMIT_REPEAT_DOORBELL",

#if (STORAGE_AUTH_RECORD_POLICY == WAIT_OPERATE_DOORLOCK_FINISH)
    "LOCK_TIMER_ID_STORAGE_AUTH_REOCRD",
#endif

#if (configUSE_VOICE_MODULE)
    "LOCK_TIMER_ID_VOICE_SET_BACK_TRAC",
    "LOCK_TIMER_ID_VOICE_LOOP_PLAYBACK",
#endif

#if (TBL_LOCK_LOG_ENABLE)
    "LOCK_TIMER_ID_TRACE_RUN_DEBUG",
#endif

#if (configUSE_BM_MODULE)
    "LOCK_TIMER_ID_BM_ENROLL_TIMEOUT",
#endif

#if (configUSE_NFC_MODULE)
    "LOCK_TIMER_ID_NFC_ENROLL_TIMEOUT",
#endif

#if (configUSE_FP_MODULE)
    "LOCK_TIMER_ID_FP_ENROLL_TIMEOUT",
#endif

#if (configUSE_M2M_MODULE && (TUYA_M2M_TYPE == TUYA_M2M_WIFI) && (TUYA_M2M_MODULE == M2M_WIFI_MODULE_AC7916))
    "LOCK_TIMER_ID_LOCAL_STREAM",
#endif

#if (configSUPPORT_LOCAL_TEST)
    "LOCK_TIMER_ID_MOTOR_AGING_TEST"
#endif
};
#endif

/***********************************************************************
 ********************* function ****************************************
 **********************************************************************/
STATIC OPERATE_RET tbl_lock_common_timer_create_reset(INT32_T id, UINT32_T ticks)
{
    if (x_lock_timer_handle[id] == NULL) {
        tal_sw_timer_create(x_lock_timer[id].cb, NULL, &x_lock_timer_handle[id]);
    }

    if (x_lock_timer_handle[id] == NULL) {
//        global_err_log_info("create lock timer failed, timer: %d [%s]", id, x_lock_timer_str[id]);
        global_err_log_info("create lock timer failed, timer: %d", id);
        return OPRT_COM_ERROR;
    }

    tal_sw_timer_start(x_lock_timer_handle[id], ticks, x_lock_timer[id].type);
//    tbl_lock_log_info("create and reset timer: [%d] [%s]", id, x_lock_timer_str[id]);
    return OPRT_OK;
}

STATIC VOID_T tbl_lock_common_timer_release(INT32_T id)
{
    if (x_lock_timer_handle[id] != NULL) {
        tal_sw_timer_delete(x_lock_timer_handle[id]);
        x_lock_timer_handle[id] = NULL;
//        tbl_lock_log_info("release timer: [%d] [%s]", id, x_lock_timer_str[id]);
    }
}

STATIC VOID_T tbl_lock_common_timer_stop(INT32_T id)
{
    if (x_lock_timer_handle[id] != NULL) {
        tal_sw_timer_stop(x_lock_timer_handle[id]);
//        tbl_lock_log_info("stop timer: [%d] [%s]", id, x_lock_timer_str[id]);
    }
}

OPERATE_RET tbl_lock_system_reboot_timer_reset(UINT32_T ticks)
{
    INT32_T id = LOCK_TIMER_ID_SYSTEM_REBOOT;

    tal_sw_timer_create(x_lock_timer[id].cb, NULL, &x_lock_timer_handle[id]);

    if (x_lock_timer_handle[id] == NULL) {
        global_err_log_info("create system reboot timer failed, grab period scan vbat timer");
        tal_sw_timer_delete(x_lock_timer_handle[LOCK_TIMER_ID_VBAT_PERIOD_SCAN]);
        tal_sw_timer_create(x_lock_timer[id].cb, NULL, &x_lock_timer_handle[id]);
    }

    tal_sw_timer_start(x_lock_timer_handle[id], ticks, TAL_TIMER_ONCE);
    return OPRT_OK;
}

#if (configUSE_M2M_MODULE && (TUYA_M2M_TYPE == TUYA_M2M_WIFI) && (TUYA_M2M_MODULE == M2M_WIFI_MODULE_AC7916))
STATIC VOID_T lock_timer_callback_local_stream(TIMER_ID timer_id, VOID_T *arg)
{
#if (configSUPORT_SLEEP_MODE)
    dev_lp_mgr_ops.wakeup_handler(TRUE);
#endif

    tbl_lock_log_info("local stream timeout, turn off it");

    smartlock_evt_param_t event;
    event.evt_class = SMARTLOCK_EVT_CLASS_COMMON;
    event.sub_evt = COMMON_SUB_EVT_FINISH_LOCAL_STRAM;
    tuya_smartlock_event_send(&event);
}

OPERATE_RET tbl_lock_m2m_local_stream_timer_reset(UINT32_T ticks)
{
    return tbl_lock_common_timer_create_reset(LOCK_TIMER_ID_LOCAL_STREAM, ticks);
}

VOID_T tbl_lock_m2m_local_stream_timer_release(VOID_T)
{
    tbl_lock_common_timer_release(LOCK_TIMER_ID_LOCAL_STREAM);
}
#endif

OPERATE_RET tbl_lock_specific_adv_timeout_timer_reset(UINT32_T ticks)
{
    tysl_app_mgt_data.specific_adv_timer_stu = 1;
    return tbl_lock_common_timer_create_reset(LOCK_TIMER_ID_SPECIFIC_ADV_PERIOD, ticks);
}

VOID_T tbl_lock_specific_adv_timeout_timer_stop(VOID_T)
{
    tysl_app_mgt_data.specific_adv_timer_stu = 0;
    tbl_lock_common_timer_stop(LOCK_TIMER_ID_SPECIFIC_ADV_PERIOD);
//    tbl_lock_common_timer_release(LOCK_TIMER_ID_SPECIFIC_ADV_PERIOD); // Frequent calls, no need to release
}

#if (STORAGE_AUTH_RECORD_POLICY == WAIT_OPERATE_DOORLOCK_FINISH)
STATIC VOID_T lock_timer_callback_storage_auth_record(TIMER_ID timer_id, VOID_T *arg)
{
    smartlock_evt_param_t event;
    event.evt_class = SMARTLOCK_EVT_CLASS_COMMON;
    event.sub_evt = COMMON_SUB_EVT_STORAGE_AUTH_REOCRD;
    tuya_smartlock_event_send(&event);
}

STATIC OPERATE_RET storage_auth_record_timer_reset(UINT32_T ticks)
{
    return tbl_lock_common_timer_create_reset(LOCK_TIMER_ID_STORAGE_AUTH_REOCRD, ticks);
}
#endif

OPERATE_RET tbl_lock_limit_doorbell_call_timer_reset(UINT32_T ticks)
{
    return tbl_lock_common_timer_create_reset(LOCK_TIMER_ID_LIMIT_REPEAT_DOORBELL, ticks);
}

VOID_T tbl_lock_limit_doorbell_call_timer_release(VOID_T)
{
    tbl_lock_common_timer_release(LOCK_TIMER_ID_LIMIT_REPEAT_DOORBELL);
}

STATIC VOID_T lock_timer_callback_reboot(TIMER_ID timer_id, VOID_T *arg)
{
#if (configSUPORT_SLEEP_MODE)
    dev_lp_mgr_ops.wakeup_handler(TRUE);
#endif

    smartlock_evt_param_t event;
    event.evt_class = SMARTLOCK_EVT_CLASS_COMMON;
    event.sub_evt = COMMON_SUB_EVT_REBOOT;
    tuya_smartlock_event_send(&event);
}

STATIC VOID_T lock_timer_callback_specific_adv_timeout(TIMER_ID timer_id, VOID_T *arg)
{
    smartlock_evt_param_t event;
    event.evt_class = SMARTLOCK_EVT_CLASS_COMMON;

    tysl_app_mgt_data.specific_adv_timer_stu = 0;

    if (!tysl_app_mgt_data.lock_stu.bits1.lock_binding_stu) {
        event.sub_evt = COMMON_SUB_EVT_BINDING_FAILED;
#if (configUSE_PHONEKEY_MODULE)
    } else if (tysl_app_mgt_data.request_phonekey_beacon_stu) {
        event.sub_evt = COMMON_SUB_EVT_PHONEKEY_BEACON_TIMEOUT;
#endif
#if (configSUPPORT_REQUEST_BLE_GW_CONNECT)
    } else if (tysl_app_mgt_data.request_ble_gw_conn_stu) {
        event.sub_evt = COMMON_SUB_EVT_REQUEST_BLE_GW_CONN_TIMEOUT;
#endif
#if (SUPPORT_ADV_BEACON_LINKED_GW_DOORBELL_CALL)
    } else if (tysl_app_mgt_data.request_doorbell_beacon_stu) {
        event.sub_evt = COMMON_SUB_EVT_DOORBELL_BEACON_TIMEOUT;
#endif
    } else {
        event.sub_evt = COMMON_SUB_EVT_ON_DEMAND_ADV_STOP;
    }
    tuya_smartlock_event_send(&event);
}

STATIC VOID_T lock_timer_callback_limit_repeat_doorbell(TIMER_ID timer_id, VOID_T *arg)
{

    smartlock_evt_param_t event;
    event.evt_class = SMARTLOCK_EVT_CLASS_COMMON;
    event.sub_evt = COMMON_SUB_EVT_RELEASE_DOORBELL_CALL;
    tuya_smartlock_event_send(&event);
}

OPERATE_RET tbl_lock_voice_set_back_track_timeout_timer_reset(UINT32_T ticks)
{
    return tbl_lock_common_timer_create_reset(LOCK_TIMER_ID_VOICE_SET_BACK_TRACK, ticks);
}

VOID_T tbl_lock_voice_set_back_track_timeout_timer_stop(VOID_T)
{
    tbl_lock_common_timer_stop(LOCK_TIMER_ID_VOICE_SET_BACK_TRACK);
    tbl_lock_common_timer_release(LOCK_TIMER_ID_VOICE_SET_BACK_TRACK);
}

#if (configUSE_VOICE_MODULE)
STATIC VOID_T lock_timer_callback_voice_set_back_track(TIMER_ID timer_id, VOID_T *arg)
{
    interactive_alarm_voice_volume_setting_back();
}

STATIC VOID_T lock_timer_callback_loop_voice_timeout(TIMER_ID timer_id, VOID_T *arg)
{
    tbl_lock_common_timer_release(LOCK_TIMER_ID_VOICE_LOOP_PLAYBACK);

    extern VOID_T voice_loop_timerout_handler(VOID_T);
    voice_loop_timerout_handler();
}
#endif

#if (TBL_LOCK_LOG_ENABLE)
OPERATE_RET tbl_lock_trace_run_state_timer_start(UINT32_T ticks)
{
    return tbl_lock_common_timer_create_reset(LOCK_TIMER_ID_TRACE_RUN_DEBUG, ticks);
}

STATIC VOID_T lock_timer_callback_trace_run_debug(TIMER_ID timer_id, VOID_T *arg)
{
    //!< The main focus is on what actions to take during this event.
    // By default, it only prints basic device information (timestamp and remaining heap capacity).
    // If other actions are needed, please consider whether it is necessary to wake up the system.
// #if (configSUPORT_SLEEP_MODE)
//     dev_lp_mgr_ops.wakeup_handler(TRUE);
// #endif

    smartlock_evt_param_t event = {.evt_class = SMARTLOCK_EVT_CLASS_SYSTERM_DEBUG};
    tuya_smartlock_event_send(&event);
}

#endif

OPERATE_RET tbl_lock_transmit_record_timer_reset(UINT32_T ticks)
{
    return tbl_lock_common_timer_create_reset(LOCK_TIMER_ID_TRANSMIT_RECORD, ticks);
}

VOID_T tbl_lock_transmit_record_timer_stop(VOID_T)
{
    tbl_lock_common_timer_stop(LOCK_TIMER_ID_TRANSMIT_RECORD);
//    tbl_lock_common_timer_release(LOCK_TIMER_ID_TRANSMIT_RECORD);
}

STATIC VOID_T lock_timer_callback_transmit_record(TIMER_ID timer_id, VOID_T *arg)
{
#if (configSUPORT_SLEEP_MODE)
    dev_lp_mgr_ops.wakeup_handler(TRUE);
#endif

    smartlock_evt_param_t event;
    event.evt_class = SMARTLOCK_EVT_CLASS_RECORD;
    event.sub_evt = RECORD_SUB_EVT_TRANSMIT_RECORD_TIMEOUT;
    tuya_smartlock_event_send(&event);
}

OPERATE_RET tbl_lock_vbat_delay_measure_timer_reset(UINT32_T ticks)
{
    return tbl_lock_common_timer_create_reset(LOCK_TIMER_ID_VBAT_DELAY_SCAN, ticks);
}

VOID_T tbl_lock_vbat_delay_measure_timer_release(VOID_T)
{
    tbl_lock_common_timer_release(LOCK_TIMER_ID_VBAT_DELAY_SCAN);
}

OPERATE_RET tbl_lock_vbat_period_scan_timer_start(UINT32_T ticks)
{
    return tbl_lock_common_timer_create_reset(LOCK_TIMER_ID_VBAT_PERIOD_SCAN, ticks);
}

STATIC VOID_T lock_timer_callback_vbat_period_scan(TIMER_ID timer_id, VOID_T *arg)
{
    //!< There is no need to wake up the system. It wakes up every 10 minutes, and
    // only after accumulating 6 hours will a power collection be performed.
    smartlock_evt_param_t event;
    event.evt_class = SMARTLOCK_EVT_CLASS_VBAT;
    event.sub_evt = COMMON_SUB_EVT_VBAT_MEASURE;
    event.vbat_measure_msg.measure_type = PERIOD_MEASURE;
    tuya_smartlock_event_send(&event);
}

STATIC VOID_T lock_timer_callback_vbat_delay_scan(TIMER_ID timer_id, VOID_T *arg)
{
#if (configSUPORT_SLEEP_MODE)
    dev_lp_mgr_ops.wakeup_handler(TRUE);
#endif

    smartlock_evt_param_t event;
    event.evt_class = SMARTLOCK_EVT_CLASS_VBAT;
    event.sub_evt = COMMON_SUB_EVT_VBAT_MEASURE;
    event.vbat_measure_msg.measure_type = ONCE_MEASURE;
    tuya_smartlock_event_send(&event);
}

#if (configUSE_BM_MODULE)
OPERATE_RET tbl_lock_bm_enroll_timeout_timer_reset(UINT32_T ticks)
{
    return tbl_lock_common_timer_create_reset(LOCK_TIMER_ID_BM_ENROLL_TIMEOUT, ticks);
}

VOID_T tbl_lock_bm_enroll_timeout_timer_stop(VOID_T)
{
    tbl_lock_common_timer_stop(LOCK_TIMER_ID_BM_ENROLL_TIMEOUT);
    tbl_lock_common_timer_release(LOCK_TIMER_ID_BM_ENROLL_TIMEOUT);
}

STATIC VOID_T lock_timer_callback_bm_enroll_timeout(TIMER_ID timer_id, VOID_T *arg)
{
#if (configSUPORT_SLEEP_MODE)
    dev_lp_mgr_ops.wakeup_handler(TRUE);
#endif

    smartlock_evt_param_t event = {
        .evt_class = SMARTLOCK_EVT_CLASS_BM,
        .sub_evt = BM_SUB_EVT_ENROLL_TIMEOUT,
    };
    tuya_smartlock_event_send(&event);
}
#endif

#if (configUSE_FP_MODULE)
OPERATE_RET tbl_lock_fp_enroll_timeout_timer_reset(UINT32_T ticks)
{
    return tbl_lock_common_timer_create_reset(LOCK_TIMER_ID_FP_ENROLL_TIMEOUT, ticks);
}

VOID_T tbl_lock_fp_enroll_timeout_timer_stop(VOID_T)
{
    tbl_lock_common_timer_stop(LOCK_TIMER_ID_FP_ENROLL_TIMEOUT);
    tbl_lock_common_timer_release(LOCK_TIMER_ID_FP_ENROLL_TIMEOUT);
}

STATIC VOID_T lock_timer_callback_fp_enroll_timeout(TIMER_ID timer_id, VOID_T *arg)
{
#if (configSUPORT_SLEEP_MODE)
    dev_lp_mgr_ops.wakeup_handler(TRUE);
#endif

    smartlock_evt_param_t event = {
        .evt_class = SMARTLOCK_EVT_CLASS_FP,
        .sub_evt = BM_SUB_EVT_ENROLL_TIMEOUT,
    };
    tuya_smartlock_event_send(&event);
}
#endif

#if (configUSE_NFC_MODULE)
OPERATE_RET tbl_lock_nfc_binding_timeout_timer_reset(UINT32_T ticks)
{
    return tbl_lock_common_timer_create_reset(LOCK_TIMER_ID_NFC_ENROLL_TIMEOUT, ticks);
}

VOID_T tbl_lock_nfc_binding_timeout_timer_stop(VOID_T)
{
    tbl_lock_common_timer_stop(LOCK_TIMER_ID_NFC_ENROLL_TIMEOUT);
    tbl_lock_common_timer_release(LOCK_TIMER_ID_NFC_ENROLL_TIMEOUT);
}

STATIC VOID_T lock_timer_callback_nfc_enroll_timeout(TIMER_ID timer_id, VOID_T *arg)
{
#if (configSUPORT_SLEEP_MODE)
    dev_lp_mgr_ops.wakeup_handler(TRUE);
#endif

    smartlock_evt_param_t event = {
        .evt_class = SMARTLOCK_EVT_CLASS_NFC,
        .sub_evt = NFC_SUB_EVT_BINDING_TIMEOUT,
    };
    tuya_smartlock_event_send(&event);
}
#endif

OPERATE_RET tbl_lock_voice_loop_playback_timer_reset(UINT32_T ticks)
{
    return tbl_lock_common_timer_create_reset(LOCK_TIMER_ID_VOICE_LOOP_PLAYBACK, ticks);
}

VOID_T tbl_lock_voice_loop_playback_timer_stop(VOID_T)
{
    tbl_lock_common_timer_stop(LOCK_TIMER_ID_VOICE_LOOP_PLAYBACK);
    tbl_lock_common_timer_release(LOCK_TIMER_ID_VOICE_LOOP_PLAYBACK);
}

#if (configSUPPORT_LOCAL_TEST)
OPERATE_RET tbl_lock_factory_test_timer_reset(UINT32_T ticks)
{
    return tbl_lock_common_timer_create_reset(LOCK_TIMER_ID_MOTOR_AGING_TEST, ticks);
}

VOID_T tbl_lock_factory_test_timer_stop(VOID_T)
{
    tbl_lock_common_timer_stop(LOCK_TIMER_ID_MOTOR_AGING_TEST);
    tbl_lock_common_timer_release(LOCK_TIMER_ID_MOTOR_AGING_TEST);
}

STATIC VOID_T lock_timer_callback_motor_aging_test(TIMER_ID timer_id, VOID_T *arg)
{
    ft_sub_evt_t event = (ft_paras.mode == FT_MODE_MOTOR_AGING_TEST) ? FT_SUB_EVT_MOTOR_AGING_TEST: FT_SUB_EVT_LOCK_PRODUCT_TEST;
    tbl_lock_send_factory_test_event(event, NULL);
}
#endif

