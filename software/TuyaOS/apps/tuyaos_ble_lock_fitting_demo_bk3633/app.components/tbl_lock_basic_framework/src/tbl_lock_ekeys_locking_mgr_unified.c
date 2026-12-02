/**
 * @file tbl_lock_ekeys_locking_mgr_unified.c
 * @brief This is tbl_lock_ekeys_locking_mgr_unified file
 * @version 1.0
 * @date 2021-09-10
 *
 * @copyright Copyright 2021-2023 Tuya Inc. All Rights Reserved.
 *
 */

#include "tbl_lock_ekeys_locking_mgr.h"
#include "tbl_lock_include.h"

#if (EKEYS_LOCKING_POLICY_UNIFIED)

/***********************************************************************
 ********************* constant ( macro and enum ) *********************
 **********************************************************************/
#define EKEYS_LOCKING_TIMER_NUMS                    ( 3 )

#define EKEYS_LOCKING_TIMER_ID_CLR_MATCH_ERR        ( 0 )   //!< clr pwd match err timer
#define EKEYS_LOCKING_TIMER_ID_LOCKING_PERIOD       ( 1 )   //!< locking period timer
#define EKEYS_LOCKING_TIMER_ID_RESET_LOCKING_PERIOD ( 2 )   //!< reset locking period timer

/***********************************************************************
 ********************* struct ******************************************
 **********************************************************************/


/***********************************************************************
 ********************* variable ****************************************
 **********************************************************************/
STATIC ekeys_locking_mgr_t tysl_ekeys_mgt_data = {0};

/* password locking param table, include locking level & duration */
STATIC CONST locking_time_type locking_ekeys_time_cfg[5] = { \
    {LOCKING_STATE1_DURATION,      EKEYS_LOCKING_TOTAL_TRIALS_NUMS},\
    {EKEYS_LOCKING_DURATION*60000, EKEYS_LOCKING_TOTAL_TRIALS_NUMS},\
    {EKEYS_LOCKING_DURATION*60000, EKEYS_LOCKING_TOTAL_TRIALS_NUMS},\
    {EKEYS_LOCKING_DURATION*60000, EKEYS_LOCKING_TOTAL_TRIALS_NUMS},\
    {EKEYS_LOCKING_DURATION*60000, EKEYS_LOCKING_TOTAL_TRIALS_NUMS},\
};

STATIC VOID_T locking_timer_callback_ekeys_clr_match_err(TIMER_ID timer_id, VOID_T *arg);
STATIC VOID_T locking_timer_callback_ekeys_locked_timeout(TIMER_ID timer_id, VOID_T *arg);
STATIC VOID_T locking_timer_callback_ekeys_reset_locked_timeout(TIMER_ID timer_id, VOID_T *arg);

VOID_T *xLockingTimerHandle[EKEYS_LOCKING_TIMER_NUMS] = {NULL};
STATIC CONST xTimeParas xLockingTimer[EKEYS_LOCKING_TIMER_NUMS] = {
    {(5*60000),       TAL_TIMER_ONCE,      EKEYS_LOCKING_TIMER_ID_CLR_MATCH_ERR,              locking_timer_callback_ekeys_clr_match_err},
    {(1*60000),       TAL_TIMER_ONCE,      EKEYS_LOCKING_TIMER_ID_LOCKING_PERIOD,             locking_timer_callback_ekeys_locked_timeout},
    {(5*60000),       TAL_TIMER_ONCE,      EKEYS_LOCKING_TIMER_ID_RESET_LOCKING_PERIOD,       locking_timer_callback_ekeys_reset_locked_timeout},
};

/***********************************************************************
 ********************* function ****************************************
 **********************************************************************/
STATIC OPERATE_RET tbl_lock_ekeys_update_match_ok_state(VOID_T);
#if 0   //creat before use, delete after use
OPERATE_RET create_ekeys_locking_timer_related_timer(VOID_T)
{
    for (INT32_T id=0; id<EKEYS_LOCKING_TIMER_NUMS; id++) {
        tal_sw_timer_create(xLockingTimer[id].cb, NULL, &xLockingTimerHandle[id]);

        if (xLockingTimerHandle[id] == NULL) {
            tbl_lock_log_info("create ekeys locking timer failed, timer id->[%d]\n", id);
        }
    }

    return OPRT_OK;
}
#endif

STATIC VOID_T ekeys_locking_timer_reset(UINT8_T id)
{
    if (xLockingTimerHandle[id] ==NULL) {
        tal_sw_timer_create(xLockingTimer[id].cb, NULL, &xLockingTimerHandle[id]);
    }
    if (xLockingTimerHandle[id] == NULL) {
        global_err_log_info("create ekeys locking timer failed, timer id->[%d]\n", id);
        return;
    }
    tal_sw_timer_start(xLockingTimerHandle[id], xLockingTimer[id].period, xLockingTimer[id].type);
}

STATIC VOID_T ekeys_locking_timer_stop(UINT8_T id)
{
    if (xLockingTimerHandle[id] == NULL) {
        return;
    }
    tal_sw_timer_stop(xLockingTimerHandle[id]);
    tal_sw_timer_delete(xLockingTimerHandle[id]);
    xLockingTimerHandle[id] = NULL;
}

STATIC VOID_T common_clr_match_err_timer_reset(VOID_T)
{
    INT32_T id = EKEYS_LOCKING_TIMER_ID_CLR_MATCH_ERR;
//    tal_sw_timer_start(xLockingTimerHandle[id], xLockingTimer[id].period, xLockingTimer[id].type);
    ekeys_locking_timer_reset(id);
}

STATIC VOID_T common_clr_match_err_timer_stop(VOID_T)
{
    INT32_T id = EKEYS_LOCKING_TIMER_ID_CLR_MATCH_ERR;
//    tal_sw_timer_stop(xLockingTimerHandle[id]);
    ekeys_locking_timer_stop(id);
}

STATIC VOID_T common_locking_timer_reset(UINT32_T ticks)
{
    INT32_T id = EKEYS_LOCKING_TIMER_ID_LOCKING_PERIOD;
//    tal_sw_timer_start(xLockingTimerHandle[id], ticks, xLockingTimer[id].type);
    ekeys_locking_timer_reset(id);
}

STATIC VOID_T common_locking_timer_stop(VOID_T)
{
    INT32_T id = EKEYS_LOCKING_TIMER_ID_LOCKING_PERIOD;
//    tal_sw_timer_stop(xLockingTimerHandle[id]);
    ekeys_locking_timer_stop(id);
}

STATIC VOID_T common_reset_locking_timer_reset(UINT32_T ticks)
{
    INT32_T id = EKEYS_LOCKING_TIMER_ID_RESET_LOCKING_PERIOD;
//    tal_sw_timer_start(xLockingTimerHandle[id], ticks, xLockingTimer[id].type);
    ekeys_locking_timer_reset(id);
}

STATIC VOID_T common_reset_locking_timer_stop(VOID_T)
{
    INT32_T id = EKEYS_LOCKING_TIMER_ID_RESET_LOCKING_PERIOD;
//    tal_sw_timer_stop(xLockingTimerHandle[id]);
    ekeys_locking_timer_stop(id);
}

STATIC VOID_T locking_timer_callback_ekeys_clr_match_err(TIMER_ID timer_id, VOID_T *arg)
{
    (VOID_T)(timer_id);
    tysl_ekeys_mgt_data.ekeys_match_err_cnt = 0;
    tbl_lock_log_info("clear ekeys match error state");
}

STATIC VOID_T locking_timer_callback_ekeys_locked_timeout(TIMER_ID timer_id, VOID_T *arg)
{
    (VOID_T)(timer_id);
    tbl_lock_log_info("ekeys locked timeout");

    tysl_app_mgt_data.lock_stu.bits1.pwd_locked = 0;
    tysl_app_mgt_data.lock_stu.bits1.fp_locked = 0;
    tysl_app_mgt_data.lock_stu.bits1.nfc_locked = 0;
#if (configUSE_BM_MODULE)
    tysl_app_mgt_data.lock_stu.bits1.bm_locked = 0;
    tysl_app_mgt_data.lock_stu.bits1.face_locked = 0;
    tysl_app_mgt_data.lock_stu.bits1.palm_vein_locked = 0;
    tysl_app_mgt_data.lock_stu.bits1.finger_vein_locked = 0;
    tysl_app_mgt_data.lock_stu.bits1.iris_locked = 0;
#endif
#if (configUSE_PHONEKEY_MODULE)
    tysl_app_mgt_data.lock_stu.bits1.phonekey_locked = 0;
#endif
}

STATIC VOID_T locking_timer_callback_ekeys_reset_locked_timeout(TIMER_ID timer_id, VOID_T *arg)
{
    (VOID_T)(timer_id);
    tbl_lock_log_info("ekeys reset locked timeout");

    tbl_lock_ekeys_update_match_ok_state();
}

OPERATE_RET tbl_lock_ekeys_update_match_err_state(ENUM_OPEN_LOCK_EKEYS_TYPE ekey_type, INT32_T match_result, UINT16_T ret)
{
    (VOID_T)(match_result);
    (VOID_T)(ret);

    tysl_ekeys_mgt_data.ekeys_match_err_cnt++;

    /* first match fails and not locked, start clr match err counter timer */
    if ((tysl_ekeys_mgt_data.ekeys_match_err_cnt == 1) && (tysl_ekeys_mgt_data.ekeys_locking_stage == LOCKING_STAGE1)) {
        common_clr_match_err_timer_reset();
    }

    if (tysl_ekeys_mgt_data.ekeys_match_err_cnt >= locking_ekeys_time_cfg[tysl_ekeys_mgt_data.ekeys_locking_stage].locking_count) {
        if (tysl_ekeys_mgt_data.ekeys_locking_stage < LOCKING_STAGE5) {
            tysl_ekeys_mgt_data.ekeys_locking_stage++;
        }

        tysl_ekeys_mgt_data.ekeys_match_err_cnt = 0;
        common_clr_match_err_timer_stop();
    }

    if ((locking_ekeys_time_cfg[tysl_ekeys_mgt_data.ekeys_locking_stage].locking_duration > 0) && (tysl_ekeys_mgt_data.ekeys_match_err_cnt == 0)) {
        tysl_app_mgt_data.lock_stu.bits1.pwd_locked = 1;
        tysl_app_mgt_data.lock_stu.bits1.fp_locked = 1;
        tysl_app_mgt_data.lock_stu.bits1.nfc_locked = 1;
#if (configUSE_BM_MODULE)
        tysl_app_mgt_data.lock_stu.bits1.bm_locked = 1;
        tysl_app_mgt_data.lock_stu.bits1.face_locked = 1;
        tysl_app_mgt_data.lock_stu.bits1.palm_vein_locked = 1;
        tysl_app_mgt_data.lock_stu.bits1.finger_vein_locked = 1;
        tysl_app_mgt_data.lock_stu.bits1.iris_locked = 1;
#endif
#if (configUSE_PHONEKEY_MODULE)
        tysl_app_mgt_data.lock_stu.bits1.phonekey_locked = 1;
#endif

        common_locking_timer_reset(locking_ekeys_time_cfg[tysl_ekeys_mgt_data.ekeys_locking_stage].locking_duration);
        tbl_lock_log_info("all ekeys locked, stage=[%d]", tysl_ekeys_mgt_data.ekeys_locking_stage);

        if (tysl_ekeys_mgt_data.ekeys_locking_stage < LOCKING_STAGE5) {
            //common_reset_locking_timer_reset(AUTO_UNLOCKING_DURATION);
            common_reset_locking_timer_reset(locking_ekeys_time_cfg[tysl_ekeys_mgt_data.ekeys_locking_stage].locking_duration);
        }

        tbl_lock_record_push_alarm_record(ALARM_PWD_RETRY_ERR_LOCKED); //todo add unified retry_err_then_locked

#if (configCOMBINE_AUTH_ENABLE)
        smartlock_evt_param_t event = {
            .evt_class = SMARTLOCK_EVT_CLASS_COMMON,
            .sub_evt = COMMON_SUB_EVT_COMBINE_AUTH_TIMEOUT,
        };
        tuya_smartlock_event_send(&event);
#endif
    } else {

    }

    return OPRT_OK;
}

STATIC OPERATE_RET tbl_lock_ekeys_update_match_ok_state(VOID_T)
{
    tysl_ekeys_mgt_data.ekeys_match_err_cnt = 0;
    tysl_ekeys_mgt_data.ekeys_locking_stage = 0;

    common_clr_match_err_timer_stop();
    common_reset_locking_timer_stop();

    return OPRT_OK;
}

STATIC VOID_T tbl_lock_ekeys_reset_all_locking_state(VOID_T)
{
    tysl_ekeys_mgt_data.ekeys_match_err_cnt = 0;
    tysl_ekeys_mgt_data.ekeys_locking_stage = 0;

    tysl_app_mgt_data.lock_stu.bits1.pwd_locked = 0;
    tysl_app_mgt_data.lock_stu.bits1.fp_locked = 0;
    tysl_app_mgt_data.lock_stu.bits1.nfc_locked = 0;
#if (configUSE_BM_MODULE)
    tysl_app_mgt_data.lock_stu.bits1.bm_locked = 0;
    tysl_app_mgt_data.lock_stu.bits1.face_locked = 0;
    tysl_app_mgt_data.lock_stu.bits1.palm_vein_locked = 0;
    tysl_app_mgt_data.lock_stu.bits1.finger_vein_locked = 0;
    tysl_app_mgt_data.lock_stu.bits1.iris_locked = 0;
#endif
#if (configUSE_PHONEKEY_MODULE)
    tysl_app_mgt_data.lock_stu.bits1.phonekey_locked = 0;
#endif

    common_clr_match_err_timer_stop();
    common_locking_timer_stop();
    common_reset_locking_timer_stop();
}

OPERATE_RET tbl_lock_ekeys_unified_clear_locking_info(VOID_T)
{
    tbl_lock_ekeys_reset_all_locking_state();

    return OPRT_OK;
}

OPERATE_RET tbl_lock_ekeys_independent_clear_locking_info(ENUM_OPEN_LOCK_EKEYS_TYPE ekey_type)
{
    tbl_lock_ekeys_reset_all_locking_state();
    return OPRT_OK;
}

#endif

