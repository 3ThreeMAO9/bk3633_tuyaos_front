/**
 * @file tbl_lock_ekeys_locking_mgr_independent.c
 * @brief This is tbl_lock_ekeys_locking_mgr_independent file
 * @version 1.0
 * @date 2021-09-10
 *
 * @copyright Copyright 2021-2023 Tuya Inc. All Rights Reserved.
 *
 */

#include "tbl_lock_ekeys_locking_mgr.h"
#include "tbl_lock_include.h"

#if (EKEYS_LOCKING_POLICY_INDEPENDENT && (configUSE_FP_MODULE || configUSE_NFC_MODULE || configUSE_PWD_MODULE || configUSE_BM_MODULE || configUSE_PHONEKEY_MODULE))

/***********************************************************************
 ********************* constant ( macro and enum ) *********************
 **********************************************************************/
#if (configUSE_PWD_MODULE)
#define PWD_TIMER_NUMS      ( 3 )
#else
#define PWD_TIMER_NUMS      ( 0 )
#endif

#if (configUSE_FP_MODULE)
#define FP_TIMER_NUMS       ( 3 )
#else
#define FP_TIMER_NUMS       ( 0 )
#endif

#if (configUSE_NFC_MODULE)
#define NFC_TIMER_NUMS      ( 3 )
#else
#define NFC_TIMER_NUMS      ( 0 )
#endif

#if (configUSE_BM_MODULE)
#define BM_TIMER_NUMS       ( 3 )
#else
#define BM_TIMER_NUMS       ( 0 )
#endif

#if (configUSE_PHONEKEY_MODULE)
#define PHONEKEY_TIMER_NUMS      ( 3 )
#else
#define PHONEKEY_TIMER_NUMS      ( 0 )
#endif

#define EKEYS_LOCKING_TIMER_NUMS            ( PWD_TIMER_NUMS + FP_TIMER_NUMS + NFC_TIMER_NUMS + BM_TIMER_NUMS + PHONEKEY_TIMER_NUMS)

#define PWD_TIMER_ID_CLR_MATCH_ERR          ( 0 )  //!< clr pwd match err timer
#define PWD_TIMER_ID_LOCKING_PERIOD         ( 1 )  //!< pwd locking period timer
#define PWD_TIMER_ID_RESET_LOCKING_PERIOD   ( 2 )  //!< pwd reset locking period timer

#define NFC_TIMER_ID_CLR_MATCH_ERR          ( PWD_TIMER_NUMS + 0 )  //!< clr nfc match err timer
#define NFC_TIMER_ID_LOCKING_PERIOD         ( PWD_TIMER_NUMS + 1 )  //!< nfc locking period timer
#define NFC_TIMER_ID_RESET_LOCKING_PERIOD   ( PWD_TIMER_NUMS + 2 )  //!< nfc reset locking period timer

#define FP_TIMER_ID_CLR_MATCH_ERR           ( PWD_TIMER_NUMS + NFC_TIMER_NUMS + 0 ) //!< clr fp match err timer
#define FP_TIMER_ID_LOCKING_PERIOD          ( PWD_TIMER_NUMS + NFC_TIMER_NUMS + 1 ) //!< fp locking period timer
#define FP_TIMER_ID_RESET_LOCKING_PERIOD    ( PWD_TIMER_NUMS + NFC_TIMER_NUMS + 2 ) //!< fp reset locking period timer

#define BM_TIMER_ID_CLR_MATCH_ERR           ( PWD_TIMER_NUMS + NFC_TIMER_NUMS + FP_TIMER_NUMS + 0 ) //!< clr bm match err timer
#define BM_TIMER_ID_LOCKING_PERIOD          ( PWD_TIMER_NUMS + NFC_TIMER_NUMS + FP_TIMER_NUMS + 1 ) //!< bm locking period timer
#define BM_TIMER_ID_RESET_LOCKING_PERIOD    ( PWD_TIMER_NUMS + NFC_TIMER_NUMS + FP_TIMER_NUMS + 2 ) //!< bm reset locking period timer

#define PHONEKEY_TIMER_ID_CLR_MATCH_ERR           ( PWD_TIMER_NUMS + NFC_TIMER_NUMS + FP_TIMER_NUMS + BM_TIMER_NUMS + 0 ) //!< clr phone key match err timer
#define PHONEKEY_TIMER_ID_LOCKING_PERIOD          ( PWD_TIMER_NUMS + NFC_TIMER_NUMS + FP_TIMER_NUMS + BM_TIMER_NUMS + 1 ) //!< phone key locking period timer
#define PHONEKEY_TIMER_ID_RESET_LOCKING_PERIOD    ( PWD_TIMER_NUMS + NFC_TIMER_NUMS + FP_TIMER_NUMS + BM_TIMER_NUMS + 2 ) //!< phone key reset locking period timer

/***********************************************************************
 ********************* struct ******************************************
 **********************************************************************/


/***********************************************************************
 ********************* variable ****************************************
 **********************************************************************/
STATIC ekeys_locking_mgr_t tysl_ekeys_mgt_data = {0};

#if (configUSE_PWD_MODULE)
/* password locking param table, include locking level & duration */
CONST locking_time_type locking_pwd_time_cfg[5] = { \
    {LOCKING_STATE1_DURATION,      EKEYS_LOCKING_PWD_TRIALS_NUMS}, \
    {EKEYS_LOCKING_DURATION*60000, EKEYS_LOCKING_PWD_TRIALS_NUMS}, \
    {EKEYS_LOCKING_DURATION*60000, EKEYS_LOCKING_PWD_TRIALS_NUMS}, \
    {EKEYS_LOCKING_DURATION*60000, EKEYS_LOCKING_PWD_TRIALS_NUMS}, \
    {EKEYS_LOCKING_DURATION*60000, EKEYS_LOCKING_PWD_TRIALS_NUMS}
};

STATIC VOID_T locking_timer_callback_pwd_clr_match_err(TIMER_ID timer_id, VOID_T *arg);
STATIC VOID_T locking_timer_callback_pwd_locked_timeout(TIMER_ID timer_id, VOID_T *arg);
STATIC VOID_T locking_timer_callback_pwd_reset_locked_timeout(TIMER_ID timer_id, VOID_T *arg);

STATIC VOID_T update_pwd_match_ok_state(VOID_T);
#endif

#if (configUSE_NFC_MODULE)
/* nfc locking param table, include locking level & duration */
CONST locking_time_type locking_nfc_time_cfg[5] = { \
    {LOCKING_STATE1_DURATION,      EKEYS_LOCKING_NFC_TRIALS_NUMS}, \
    {EKEYS_LOCKING_DURATION*60000, EKEYS_LOCKING_NFC_TRIALS_NUMS}, \
    {EKEYS_LOCKING_DURATION*60000, EKEYS_LOCKING_NFC_TRIALS_NUMS}, \
    {EKEYS_LOCKING_DURATION*60000, EKEYS_LOCKING_NFC_TRIALS_NUMS}, \
    {EKEYS_LOCKING_DURATION*60000, EKEYS_LOCKING_NFC_TRIALS_NUMS}
};

STATIC VOID_T locking_timer_callback_nfc_clr_match_err(TIMER_ID timer_id, VOID_T *arg);
STATIC VOID_T locking_timer_callback_nfc_locked_timeout(TIMER_ID timer_id, VOID_T *arg);
STATIC VOID_T locking_timer_callback_nfc_reset_locked_timeout(TIMER_ID timer_id, VOID_T *arg);

STATIC VOID_T update_nfc_match_ok_state(VOID_T);
#endif

#if (configUSE_FP_MODULE)
/* fp locking param table, include locking level & duration */
CONST locking_time_type locking_fp_time_cfg[5] = { \
    {LOCKING_STATE1_DURATION,      EKEYS_LOCKING_FP_TRIALS_NUMS}, \
    {EKEYS_LOCKING_DURATION*60000, EKEYS_LOCKING_FP_TRIALS_NUMS}, \
    {EKEYS_LOCKING_DURATION*60000, EKEYS_LOCKING_FP_TRIALS_NUMS}, \
    {EKEYS_LOCKING_DURATION*60000, EKEYS_LOCKING_FP_TRIALS_NUMS}, \
    {EKEYS_LOCKING_DURATION*60000, EKEYS_LOCKING_FP_TRIALS_NUMS}
};

STATIC VOID_T locking_timer_callback_fp_clr_match_err(TIMER_ID timer_id, VOID_T *arg);
STATIC VOID_T locking_timer_callback_fp_locked_timeout(TIMER_ID timer_id, VOID_T *arg);
STATIC VOID_T locking_timer_callback_fp_reset_locked_timeout(TIMER_ID timer_id, VOID_T *arg);

STATIC VOID_T update_fp_match_ok_state(VOID_T);
#endif

#if (configUSE_BM_MODULE)
/* bm locking param table, include locking level & duration */
CONST locking_time_type locking_bm_time_cfg[5] = { \
    {LOCKING_STATE1_DURATION,      EKEYS_LOCKING_BM_TRIALS_NUMS}, \
    {EKEYS_LOCKING_DURATION*60000, EKEYS_LOCKING_BM_TRIALS_NUMS}, \
    {EKEYS_LOCKING_DURATION*60000, EKEYS_LOCKING_BM_TRIALS_NUMS}, \
    {EKEYS_LOCKING_DURATION*60000, EKEYS_LOCKING_BM_TRIALS_NUMS}, \
    {EKEYS_LOCKING_DURATION*60000, EKEYS_LOCKING_BM_TRIALS_NUMS}
};

STATIC VOID_T locking_timer_callback_bm_clr_match_err(TIMER_ID timer_id, VOID_T *arg);
STATIC VOID_T locking_timer_callback_bm_locked_timeout(TIMER_ID timer_id, VOID_T *arg);
STATIC VOID_T locking_timer_callback_bm_reset_locked_timeout(TIMER_ID timer_id, VOID_T *arg);

STATIC VOID_T update_bm_match_ok_state(VOID_T);
#endif

#if (configUSE_PHONEKEY_MODULE)
/* phone key locking param table, include locking level & duration */
CONST locking_time_type locking_phonekey_time_cfg[5] = { \
    {LOCKING_STATE1_DURATION,      EKEYS_LOCKING_PHONEKEY_TRIALS_NUMS}, \
    {EKEYS_LOCKING_DURATION*60000, EKEYS_LOCKING_PHONEKEY_TRIALS_NUMS}, \
    {EKEYS_LOCKING_DURATION*60000, EKEYS_LOCKING_PHONEKEY_TRIALS_NUMS}, \
    {EKEYS_LOCKING_DURATION*60000, EKEYS_LOCKING_PHONEKEY_TRIALS_NUMS}, \
    {EKEYS_LOCKING_DURATION*60000, EKEYS_LOCKING_PHONEKEY_TRIALS_NUMS}
};

STATIC VOID_T locking_timer_callback_phonekey_clr_match_err(TIMER_ID timer_id, VOID_T *arg);
STATIC VOID_T locking_timer_callback_phonekey_locked_timeout(TIMER_ID timer_id, VOID_T *arg);
STATIC VOID_T locking_timer_callback_phonekey_reset_locked_timeout(TIMER_ID timer_id, VOID_T *arg);

STATIC VOID_T update_phonekey_match_ok_state(VOID_T);
#endif

VOID_T *xLockingTimerHandle[EKEYS_LOCKING_TIMER_NUMS] = {NULL};
STATIC CONST xTimeParas xLockingTimer[EKEYS_LOCKING_TIMER_NUMS] = {
#if (configUSE_PWD_MODULE)
    {(5*60000),       TAL_TIMER_ONCE,      PWD_TIMER_ID_CLR_MATCH_ERR,              locking_timer_callback_pwd_clr_match_err},
    {(1*60000),       TAL_TIMER_ONCE,      PWD_TIMER_ID_LOCKING_PERIOD,             locking_timer_callback_pwd_locked_timeout},
    {(5*60000),       TAL_TIMER_ONCE,      PWD_TIMER_ID_RESET_LOCKING_PERIOD,       locking_timer_callback_pwd_reset_locked_timeout},
#endif
#if (configUSE_NFC_MODULE)
    {(5*60000),       TAL_TIMER_ONCE,      NFC_TIMER_ID_CLR_MATCH_ERR,              locking_timer_callback_nfc_clr_match_err},
    {(1*60000),       TAL_TIMER_ONCE,      NFC_TIMER_ID_LOCKING_PERIOD,             locking_timer_callback_nfc_locked_timeout},
    {(5*60000),       TAL_TIMER_ONCE,      NFC_TIMER_ID_RESET_LOCKING_PERIOD,       locking_timer_callback_nfc_reset_locked_timeout},
#endif
#if (configUSE_FP_MODULE)
    {(5*60000),       TAL_TIMER_ONCE,      FP_TIMER_ID_CLR_MATCH_ERR,               locking_timer_callback_fp_clr_match_err},
    {(1*60000),       TAL_TIMER_ONCE,      FP_TIMER_ID_LOCKING_PERIOD,              locking_timer_callback_fp_locked_timeout},
    {(5*60000),       TAL_TIMER_ONCE,      FP_TIMER_ID_RESET_LOCKING_PERIOD,        locking_timer_callback_fp_reset_locked_timeout},
#endif
#if (configUSE_BM_MODULE)
    {(5*60000),       TAL_TIMER_ONCE,      BM_TIMER_ID_CLR_MATCH_ERR,               locking_timer_callback_bm_clr_match_err},
    {(1*60000),       TAL_TIMER_ONCE,      BM_TIMER_ID_LOCKING_PERIOD,              locking_timer_callback_bm_locked_timeout},
    {(5*60000),       TAL_TIMER_ONCE,      BM_TIMER_ID_RESET_LOCKING_PERIOD,        locking_timer_callback_bm_reset_locked_timeout},
#endif
#if (configUSE_PHONEKEY_MODULE)
    {(5*60000),       TAL_TIMER_ONCE,      PHONEKEY_TIMER_ID_CLR_MATCH_ERR,              locking_timer_callback_phonekey_clr_match_err},
    {(1*60000),       TAL_TIMER_ONCE,      PHONEKEY_TIMER_ID_LOCKING_PERIOD,             locking_timer_callback_phonekey_locked_timeout},
    {(5*60000),       TAL_TIMER_ONCE,      PHONEKEY_TIMER_ID_RESET_LOCKING_PERIOD,       locking_timer_callback_phonekey_reset_locked_timeout},
#endif
};

/***********************************************************************
 ********************* function ****************************************
 **********************************************************************/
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

#if (configUSE_NFC_MODULE)

VOID_T nfc_clr_match_err_timer_reset(VOID_T)
{
    INT32_T id = NFC_TIMER_ID_CLR_MATCH_ERR;
//    tal_sw_timer_start(xLockingTimerHandle[id], xLockingTimer[id].period, xLockingTimer[id].type);
    ekeys_locking_timer_reset(id);
}

VOID_T nfc_clr_match_err_timer_stop(VOID_T)
{
    INT32_T id = NFC_TIMER_ID_CLR_MATCH_ERR;
//    tal_sw_timer_stop(xLockingTimerHandle[id]);
    ekeys_locking_timer_stop(id);
}

VOID_T nfc_locking_timer_reset(UINT32_T ticks)
{
    INT32_T id = NFC_TIMER_ID_LOCKING_PERIOD;
//    tal_sw_timer_start(xLockingTimerHandle[id], ticks, xLockingTimer[id].type);
    ekeys_locking_timer_reset(id);
}

VOID_T nfc_locking_timer_stop(VOID_T)
{
    INT32_T id = NFC_TIMER_ID_LOCKING_PERIOD;
//    tal_sw_timer_stop(xLockingTimerHandle[id]);
    ekeys_locking_timer_stop(id);
}

VOID_T nfc_reset_locking_timer_reset(UINT32_T ticks)
{
    INT32_T id = NFC_TIMER_ID_RESET_LOCKING_PERIOD;
//    tal_sw_timer_start(xLockingTimerHandle[id], ticks, xLockingTimer[id].type);
    ekeys_locking_timer_reset(id);
}

VOID_T nfc_reset_locking_timer_stop(VOID_T)
{
    INT32_T id = NFC_TIMER_ID_RESET_LOCKING_PERIOD;
//    tal_sw_timer_stop(xLockingTimerHandle[id]);
    ekeys_locking_timer_stop(id);
}

STATIC VOID_T locking_timer_callback_nfc_clr_match_err(TIMER_ID timer_id, VOID_T *arg)
{
    tbl_lock_log_info("clear nfc match err cnt");
    tysl_ekeys_mgt_data.nfc_match_err_cnt = 0;
}

STATIC VOID_T locking_timer_callback_nfc_locked_timeout(TIMER_ID timer_id, VOID_T *arg)
{
    tbl_lock_log_info("nfc locked timeout");
    tysl_app_mgt_data.lock_stu.bits1.nfc_locked = 0;
}

STATIC VOID_T locking_timer_callback_nfc_reset_locked_timeout(TIMER_ID timer_id, VOID_T *arg)
{
    tbl_lock_log_info("reset nfc locked timout");
    update_nfc_match_ok_state();
}

STATIC VOID_T update_nfc_match_err_state(INT32_T match_result, UINT16_T ret)
{
    (VOID_T)(match_result);
    (VOID_T)(ret);

    tysl_ekeys_mgt_data.nfc_match_err_cnt++;

    /* first match fails and not locked, start clr match err counter timer */
    if ((tysl_ekeys_mgt_data.nfc_match_err_cnt == 1) && (tysl_ekeys_mgt_data.nfc_locking_stage == LOCKING_STAGE1)) {
        nfc_clr_match_err_timer_reset();
    }

    if (tysl_ekeys_mgt_data.nfc_match_err_cnt >= locking_nfc_time_cfg[tysl_ekeys_mgt_data.nfc_locking_stage].locking_count) {
        if (tysl_ekeys_mgt_data.nfc_locking_stage < LOCKING_STAGE5) {
            tysl_ekeys_mgt_data.nfc_locking_stage++;
        }

        tysl_ekeys_mgt_data.nfc_match_err_cnt = 0;
        nfc_clr_match_err_timer_stop();
    }

    if ((locking_nfc_time_cfg[tysl_ekeys_mgt_data.nfc_locking_stage].locking_duration > 0) && (tysl_ekeys_mgt_data.nfc_match_err_cnt == 0)) {
        tysl_app_mgt_data.lock_stu.bits1.nfc_locked = 1;
        nfc_locking_timer_reset(locking_nfc_time_cfg[tysl_ekeys_mgt_data.nfc_locking_stage].locking_duration);
        tbl_lock_log_info("nfc locked, stage=[%d]", tysl_ekeys_mgt_data.nfc_locking_stage);

        if (tysl_ekeys_mgt_data.nfc_locking_stage < LOCKING_STAGE5) {
            //nfc_reset_locking_timer_reset(AUTO_UNLOCKING_DURATION);
            nfc_reset_locking_timer_reset(locking_nfc_time_cfg[tysl_ekeys_mgt_data.nfc_locking_stage].locking_duration);
        }

        tbl_lock_record_push_alarm_record(ALARM_NFC_RETRY_ERR_LOCKED);

#if (configCOMBINE_AUTH_ENABLE)
        smartlock_evt_param_t event = {
            .evt_class = SMARTLOCK_EVT_CLASS_COMMON,
            .sub_evt = COMMON_SUB_EVT_COMBINE_AUTH_TIMEOUT,
        };
        tuya_smartlock_event_send(&event);
#endif
    } else {

    }
}

STATIC VOID_T update_nfc_match_ok_state(VOID_T)
{
    tysl_ekeys_mgt_data.nfc_match_err_cnt = 0;
    tysl_ekeys_mgt_data.nfc_locking_stage = 0;

    nfc_clr_match_err_timer_stop();
    nfc_reset_locking_timer_stop();
}

STATIC VOID_T ekeys_reset_nfc_locking_state(VOID_T)
{
    tysl_ekeys_mgt_data.nfc_match_err_cnt = 0;
    tysl_ekeys_mgt_data.nfc_locking_stage = 0;
    tysl_app_mgt_data.lock_stu.bits1.nfc_locked = 0;

    nfc_clr_match_err_timer_stop();
    nfc_locking_timer_stop();
    nfc_reset_locking_timer_stop();
}

#endif

#if (configUSE_PWD_MODULE)

STATIC VOID_T pwd_clr_match_err_timer_reset(VOID_T)
{
    INT32_T id = PWD_TIMER_ID_CLR_MATCH_ERR;
//    tal_sw_timer_start(xLockingTimerHandle[id], xLockingTimer[id].period, xLockingTimer[id].type);
    ekeys_locking_timer_reset(id);
}

STATIC VOID_T pwd_clr_match_err_timer_stop(VOID_T)
{
    INT32_T id = PWD_TIMER_ID_CLR_MATCH_ERR;
//    tal_sw_timer_stop(xLockingTimerHandle[id]);
    ekeys_locking_timer_stop(id);
}

STATIC VOID_T pwd_locking_timer_reset(UINT32_T ticks)
{
    INT32_T id = PWD_TIMER_ID_LOCKING_PERIOD;
//    tal_sw_timer_start(xLockingTimerHandle[id], ticks, xLockingTimer[id].type);
    ekeys_locking_timer_reset(id);
}

STATIC VOID_T pwd_locking_timer_stop(VOID_T)
{
    INT32_T id = PWD_TIMER_ID_LOCKING_PERIOD;
//    tal_sw_timer_stop(xLockingTimerHandle[id]);
    ekeys_locking_timer_stop(id);
}

STATIC VOID_T pwd_reset_locking_timer_reset(UINT32_T ticks)
{
    INT32_T id = PWD_TIMER_ID_RESET_LOCKING_PERIOD;
//    tal_sw_timer_start(xLockingTimerHandle[id], ticks, xLockingTimer[id].type);
    ekeys_locking_timer_reset(id);
}

STATIC VOID_T pwd_reset_locking_timer_stop(VOID_T)
{
    INT32_T id = PWD_TIMER_ID_RESET_LOCKING_PERIOD;
//    tal_sw_timer_stop(xLockingTimerHandle[id]);
    ekeys_locking_timer_stop(id);
}

STATIC VOID_T locking_timer_callback_pwd_clr_match_err(TIMER_ID timer_id, VOID_T *arg)
{
    tbl_lock_log_info("clear pwd match err cnt");
    tysl_ekeys_mgt_data.pwd_match_err_cnt = 0;
}

STATIC VOID_T locking_timer_callback_pwd_locked_timeout(TIMER_ID timer_id, VOID_T *arg)
{
    tbl_lock_log_info("pwd locked timeout");
    tysl_app_mgt_data.lock_stu.bits1.pwd_locked = 0;
}

STATIC VOID_T locking_timer_callback_pwd_reset_locked_timeout(TIMER_ID timer_id, VOID_T *arg)
{
    tbl_lock_log_info("reset pwd locked timeout");
    update_pwd_match_ok_state();
}

STATIC VOID_T update_pwd_match_err_state(INT32_T match_result, UINT16_T ret)
{
    (VOID_T)(match_result);
    (VOID_T)(ret);

    tysl_ekeys_mgt_data.pwd_match_err_cnt++;

    /* first match fails and not locked, start clr match err counter timer */
    if ((tysl_ekeys_mgt_data.pwd_match_err_cnt == 1) && (tysl_ekeys_mgt_data.pwd_locking_stage == LOCKING_STAGE1)) {
        pwd_clr_match_err_timer_reset();
    }

    if (tysl_ekeys_mgt_data.pwd_match_err_cnt >= locking_pwd_time_cfg[tysl_ekeys_mgt_data.pwd_locking_stage].locking_count) {
        if (tysl_ekeys_mgt_data.pwd_locking_stage < LOCKING_STAGE5) {
            tysl_ekeys_mgt_data.pwd_locking_stage++;
        }

        tysl_ekeys_mgt_data.pwd_match_err_cnt = 0;
        pwd_clr_match_err_timer_stop();
    }

    if ((locking_pwd_time_cfg[tysl_ekeys_mgt_data.pwd_locking_stage].locking_duration > 0) && (tysl_ekeys_mgt_data.pwd_match_err_cnt == 0)) {
        tysl_app_mgt_data.lock_stu.bits1.pwd_locked = 1;
        pwd_locking_timer_reset(locking_pwd_time_cfg[tysl_ekeys_mgt_data.pwd_locking_stage].locking_duration);
        tbl_lock_log_info("pwd locked, stage=[%d]", tysl_ekeys_mgt_data.pwd_locking_stage);

        if (tysl_ekeys_mgt_data.pwd_locking_stage < LOCKING_STAGE5) {
            //pwd_reset_locking_timer_reset(AUTO_UNLOCKING_DURATION);
            pwd_reset_locking_timer_reset(locking_pwd_time_cfg[tysl_ekeys_mgt_data.pwd_locking_stage].locking_duration);
        }

        tbl_lock_record_push_alarm_record(ALARM_PWD_RETRY_ERR_LOCKED);

#if (configCOMBINE_AUTH_ENABLE)
        smartlock_evt_param_t event = {
            .evt_class = SMARTLOCK_EVT_CLASS_COMMON,
            .sub_evt = COMMON_SUB_EVT_COMBINE_AUTH_TIMEOUT,
        };
        tuya_smartlock_event_send(&event);
#endif
    } else {

    }
}

STATIC VOID_T update_pwd_match_ok_state(VOID_T)
{
    tysl_ekeys_mgt_data.pwd_match_err_cnt = 0;
    tysl_ekeys_mgt_data.pwd_locking_stage = 0;

    pwd_clr_match_err_timer_stop();
    pwd_reset_locking_timer_stop();
}

VOID_T ekeys_reset_pwd_locking_state(VOID_T)
{
    tysl_ekeys_mgt_data.pwd_match_err_cnt = 0;
    tysl_ekeys_mgt_data.pwd_locking_stage = 0;
    tysl_app_mgt_data.lock_stu.bits1.pwd_locked = 0;

    pwd_clr_match_err_timer_stop();
    pwd_locking_timer_stop();
    pwd_reset_locking_timer_stop();
}

#endif

#if (configUSE_FP_MODULE)

STATIC VOID_T fp_clr_match_err_timer_reset(VOID_T)
{
    INT32_T id = FP_TIMER_ID_CLR_MATCH_ERR;
//    tal_sw_timer_start(xLockingTimerHandle[id], xLockingTimer[id].period, xLockingTimer[id].type);
    ekeys_locking_timer_reset(id);
}

STATIC VOID_T fp_clr_match_err_timer_stop(VOID_T)
{
    INT32_T id = FP_TIMER_ID_CLR_MATCH_ERR;
//    tal_sw_timer_stop(xLockingTimerHandle[id]);
    ekeys_locking_timer_stop(id);
}

STATIC VOID_T fp_locking_timer_reset(UINT32_T ticks)
{
    INT32_T id = FP_TIMER_ID_LOCKING_PERIOD;
//    tal_sw_timer_start(xLockingTimerHandle[id], ticks, xLockingTimer[id].type);
    ekeys_locking_timer_reset(id);
}

STATIC VOID_T fp_locking_timer_stop(VOID_T)
{
    INT32_T id = FP_TIMER_ID_LOCKING_PERIOD;
//    tal_sw_timer_stop(xLockingTimerHandle[id]);
    ekeys_locking_timer_stop(id);
}

STATIC VOID_T fp_reset_locking_timer_reset(UINT32_T ticks)
{
    INT32_T id = FP_TIMER_ID_RESET_LOCKING_PERIOD;
//     tal_sw_timer_start(xLockingTimerHandle[id], ticks, xLockingTimer[id].type);
    ekeys_locking_timer_reset(id);
}

STATIC VOID_T fp_reset_locking_timer_stop(VOID_T)
{
    INT32_T id = FP_TIMER_ID_RESET_LOCKING_PERIOD;
//    tal_sw_timer_stop(xLockingTimerHandle[id]);
    ekeys_locking_timer_stop(id);
}

STATIC VOID_T locking_timer_callback_fp_clr_match_err(TIMER_ID timer_id, VOID_T *arg)
{
    tbl_lock_log_info("clear fp match err cnt");
    tysl_ekeys_mgt_data.fp_match_err_cnt = 0;
}

STATIC VOID_T locking_timer_callback_fp_locked_timeout(TIMER_ID timer_id, VOID_T *arg)
{
    tbl_lock_log_info("fp locked timeout");
    tysl_app_mgt_data.lock_stu.bits1.fp_locked = 0;
    tbl_lock_fp_op_limit_release();
}

STATIC VOID_T locking_timer_callback_fp_reset_locked_timeout(TIMER_ID timer_id, VOID_T *arg)
{
    tbl_lock_log_info("reset fp locked timeout");
    update_fp_match_ok_state();
}

STATIC VOID_T update_fp_match_err_state(INT32_T match_result, UINT16_T ret)
{
    (VOID_T)(match_result);
    (VOID_T)(ret);

    tysl_ekeys_mgt_data.fp_match_err_cnt++;

    /* first match fails and not locked, start clr match err counter timer */
    if ((tysl_ekeys_mgt_data.fp_match_err_cnt == 1) && (tysl_ekeys_mgt_data.fp_locking_stage == LOCKING_STAGE1)) {
        fp_clr_match_err_timer_reset();
    }

    if (tysl_ekeys_mgt_data.fp_match_err_cnt >= locking_fp_time_cfg[tysl_ekeys_mgt_data.fp_locking_stage].locking_count) {
        if (tysl_ekeys_mgt_data.fp_locking_stage < LOCKING_STAGE5) {
            tysl_ekeys_mgt_data.fp_locking_stage++;
        }

        tysl_ekeys_mgt_data.fp_match_err_cnt = 0;
        fp_clr_match_err_timer_stop();
    }

    if ((locking_fp_time_cfg[tysl_ekeys_mgt_data.fp_locking_stage].locking_duration > 0) && (tysl_ekeys_mgt_data.fp_match_err_cnt == 0)) {
        tysl_app_mgt_data.lock_stu.bits1.fp_locked = 1;
        fp_locking_timer_reset(locking_fp_time_cfg[tysl_ekeys_mgt_data.fp_locking_stage].locking_duration);
        tbl_lock_log_info("fp locked, stage=[%d]", tysl_ekeys_mgt_data.fp_locking_stage);

        if (tysl_ekeys_mgt_data.fp_locking_stage < LOCKING_STAGE5) {
            //fp_reset_locking_timer_reset(AUTO_UNLOCKING_DURATION);
            fp_reset_locking_timer_reset(locking_fp_time_cfg[tysl_ekeys_mgt_data.fp_locking_stage].locking_duration);
        }

        tbl_lock_fp_op_limit_hold();
        tbl_lock_record_push_alarm_record(ALARM_FP_RETRY_ERR_LOCKED);

#if (configCOMBINE_AUTH_ENABLE)
        smartlock_evt_param_t event = {
            .evt_class = SMARTLOCK_EVT_CLASS_COMMON,
            .sub_evt = COMMON_SUB_EVT_COMBINE_AUTH_TIMEOUT,
        };
        tuya_smartlock_event_send(&event);
#endif
    } else {

    }
}

STATIC VOID_T update_fp_match_ok_state(VOID_T)
{
    tysl_ekeys_mgt_data.fp_match_err_cnt = 0;
    tysl_ekeys_mgt_data.fp_locking_stage = 0;

    fp_clr_match_err_timer_stop();
    fp_reset_locking_timer_stop();
}

STATIC OPERATE_RET ekeys_reset_fp_locking_state(VOID_T)
{
    tysl_ekeys_mgt_data.fp_match_err_cnt = 0;
    tysl_ekeys_mgt_data.fp_locking_stage = 0;
    tysl_app_mgt_data.lock_stu.bits1.fp_locked = 0;

    fp_clr_match_err_timer_stop();
    fp_locking_timer_stop();
    fp_reset_locking_timer_stop();

    return OPRT_OK;
}

#endif


#if (configUSE_BM_MODULE)

STATIC VOID_T bm_clr_match_err_timer_reset(VOID_T)
{
    INT32_T id = BM_TIMER_ID_CLR_MATCH_ERR;
//    tal_sw_timer_start(xLockingTimerHandle[id], xLockingTimer[id].period, xLockingTimer[id].type);
    ekeys_locking_timer_reset(id);
}

STATIC VOID_T bm_clr_match_err_timer_stop(VOID_T)
{
    INT32_T id = BM_TIMER_ID_CLR_MATCH_ERR;
//    tal_sw_timer_stop(xLockingTimerHandle[id]);
    ekeys_locking_timer_stop(id);
}

STATIC VOID_T bm_locking_timer_reset(UINT32_T ticks)
{
    INT32_T id = BM_TIMER_ID_LOCKING_PERIOD;
//    tal_sw_timer_start(xLockingTimerHandle[id], ticks, xLockingTimer[id].type);
    ekeys_locking_timer_reset(id);
}

STATIC VOID_T bm_locking_timer_stop(VOID_T)
{
    INT32_T id = BM_TIMER_ID_LOCKING_PERIOD;
//    tal_sw_timer_stop(xLockingTimerHandle[id]);
    ekeys_locking_timer_stop(id);
}

STATIC VOID_T bm_reset_locking_timer_reset(UINT32_T ticks)
{
    INT32_T id = BM_TIMER_ID_RESET_LOCKING_PERIOD;
//     tal_sw_timer_start(xLockingTimerHandle[id], ticks, xLockingTimer[id].type);
     ekeys_locking_timer_reset(id);
}

STATIC VOID_T bm_reset_locking_timer_stop(VOID_T)
{
    INT32_T id = BM_TIMER_ID_RESET_LOCKING_PERIOD;
//    tal_sw_timer_stop(xLockingTimerHandle[id]);
    ekeys_locking_timer_stop(id);
}

STATIC VOID_T locking_timer_callback_bm_clr_match_err(TIMER_ID timer_id, VOID_T *arg)
{
    tbl_lock_log_info("clear bm match err cnt");
    tysl_ekeys_mgt_data.bm_match_err_cnt = 0;
}

STATIC VOID_T locking_timer_callback_bm_locked_timeout(TIMER_ID timer_id, VOID_T *arg)
{
    tbl_lock_log_info("bm locked timeout");

#if (configUSE_FACE_MODULE || configUSE_PALM_VEIN_MODULE)
    tysl_app_mgt_data.lock_stu.bits1.bm_locked = 0;
    tbl_lock_bm_op_limit_release();
#endif

#if (configUSE_FINGER_VEIN_MODULE)
    tysl_app_mgt_data.lock_stu.bits1.finger_vein_locked = 0;
    tbl_lock_finger_vein_op_limit_release();
#endif

#if (configUSE_IRIS_MODULE)
    tysl_app_mgt_data.lock_stu.bits1.iris_locked = 0;
    tbl_lock_iris_op_limit_release();
#endif
}

STATIC VOID_T locking_timer_callback_bm_reset_locked_timeout(TIMER_ID timer_id, VOID_T *arg)
{
    tbl_lock_log_info("reset bm locked timeout");
    update_bm_match_ok_state();
}

STATIC VOID_T update_bm_match_err_state(ENUM_OPEN_LOCK_EKEYS_TYPE ekey_type, INT32_T match_result, UINT16_T ret)
{
    (VOID_T)(match_result);
    (VOID_T)(ret);

    tysl_ekeys_mgt_data.bm_match_err_cnt++;

    /* first match fails and not locked, start clr match err counter timer */
    if ((tysl_ekeys_mgt_data.bm_match_err_cnt == 1) && (tysl_ekeys_mgt_data.bm_locking_stage == LOCKING_STAGE1)) {
        bm_clr_match_err_timer_reset();
    }

    if (tysl_ekeys_mgt_data.bm_match_err_cnt >= locking_bm_time_cfg[tysl_ekeys_mgt_data.bm_locking_stage].locking_count) {
        if (tysl_ekeys_mgt_data.bm_locking_stage < LOCKING_STAGE5) {
            tysl_ekeys_mgt_data.bm_locking_stage++;
        }

        tysl_ekeys_mgt_data.bm_match_err_cnt = 0;
        bm_clr_match_err_timer_stop();
    }

    if ((locking_bm_time_cfg[tysl_ekeys_mgt_data.bm_locking_stage].locking_duration > 0) && (tysl_ekeys_mgt_data.bm_match_err_cnt == 0)) {
        tysl_app_mgt_data.lock_stu.bits1.bm_locked = 1;
        bm_locking_timer_reset(locking_bm_time_cfg[tysl_ekeys_mgt_data.bm_locking_stage].locking_duration);
        tbl_lock_log_info("bm locked, stage=[%d]", tysl_ekeys_mgt_data.bm_locking_stage);

        if (tysl_ekeys_mgt_data.bm_locking_stage < LOCKING_STAGE5) {
            //bm_reset_locking_timer_reset(AUTO_UNLOCKING_DURATION);
            bm_reset_locking_timer_reset(locking_bm_time_cfg[tysl_ekeys_mgt_data.bm_locking_stage].locking_duration);
        }

#if (configUSE_FACE_MODULE)
        if (ekey_type == OPEN_LOCK_TYPE_FACE) {
            tysl_app_mgt_data.lock_stu.bits1.face_locked = 1;
            tbl_lock_bm_op_limit_hold();
            tbl_lock_record_push_alarm_record(ALARM_FACE_RETRY_ERR_LOCKED);
        }
#endif

#if (configUSE_PALM_VEIN_MODULE)
        if (ekey_type == OPEN_LOCK_TYPE_PALM_VEIN) {
            tysl_app_mgt_data.lock_stu.bits1.palm_vein_locked = 1;
            tbl_lock_bm_op_limit_hold();
            tbl_lock_record_push_alarm_record(ALARM_BM_RETRY_ERR_LOCKED);
        }
#endif

#if (configUSE_FINGER_VEIN_MODULE)
        if (ekey_type == OPEN_LOCK_TYPE_FINGER_VEIN) {
            tysl_app_mgt_data.lock_stu.bits1.finger_vein_locked = 1;
            tbl_lock_finger_vein_op_limit_hold();
            tbl_lock_record_push_alarm_record(ALARM_BM_RETRY_ERR_LOCKED);
        }
#endif

#if (configUSE_IRIS_MODULE)
        if (ekey_type == OPEN_LOCK_TYPE_IRIS) {
            tysl_app_mgt_data.lock_stu.bits1.iris_locked = 1;
            tbl_lock_iris_op_limit_hold();
            tbl_lock_record_push_alarm_record(ALARM_BM_RETRY_ERR_LOCKED);
        }
#endif

#if (configCOMBINE_AUTH_ENABLE)
        smartlock_evt_param_t event = {
            .evt_class = SMARTLOCK_EVT_CLASS_COMMON,
            .sub_evt = COMMON_SUB_EVT_COMBINE_AUTH_TIMEOUT,
        };
        tuya_smartlock_event_send(&event);
#endif
    } else {

    }
}

STATIC VOID_T update_bm_match_ok_state(VOID_T)
{
    tysl_ekeys_mgt_data.bm_match_err_cnt = 0;
    tysl_ekeys_mgt_data.bm_locking_stage = 0;

    bm_clr_match_err_timer_stop();
    bm_reset_locking_timer_stop();
}

STATIC OPERATE_RET ekeys_reset_bm_locking_state(VOID_T)
{
    tysl_ekeys_mgt_data.bm_match_err_cnt = 0;
    tysl_ekeys_mgt_data.bm_locking_stage = 0;

    tysl_app_mgt_data.lock_stu.bits1.bm_locked = 0;
    tysl_app_mgt_data.lock_stu.bits1.face_locked = 0;
    tysl_app_mgt_data.lock_stu.bits1.palm_vein_locked = 0;
    tysl_app_mgt_data.lock_stu.bits1.finger_vein_locked = 0;
    tysl_app_mgt_data.lock_stu.bits1.iris_locked = 0;
    tbl_lock_log_info("%s", __func__);
    bm_clr_match_err_timer_stop();
    bm_locking_timer_stop();
    bm_reset_locking_timer_stop();

    return OPRT_OK;
}

#endif

#if (configUSE_PHONEKEY_MODULE)
STATIC VOID_T phonekey_clr_match_err_timer_reset(VOID_T)
{
    INT32_T id = PHONEKEY_TIMER_ID_CLR_MATCH_ERR;
//    tal_sw_timer_start(xLockingTimerHandle[id], xLockingTimer[id].period, xLockingTimer[id].type);
    ekeys_locking_timer_reset(id);
}

STATIC VOID_T phonekey_clr_match_err_timer_stop(VOID_T)
{
    INT32_T id = PHONEKEY_TIMER_ID_CLR_MATCH_ERR;
//    tal_sw_timer_stop(xLockingTimerHandle[id]);
    ekeys_locking_timer_stop(id);
}

STATIC VOID_T phonekey_locking_timer_reset(UINT32_T ticks)
{
    INT32_T id = PHONEKEY_TIMER_ID_LOCKING_PERIOD;
//    tal_sw_timer_start(xLockingTimerHandle[id], ticks, xLockingTimer[id].type);
    ekeys_locking_timer_reset(id);
}

STATIC VOID_T phonekey_locking_timer_stop(VOID_T)
{
    INT32_T id = PHONEKEY_TIMER_ID_LOCKING_PERIOD;
//    tal_sw_timer_stop(xLockingTimerHandle[id]);
    ekeys_locking_timer_stop(id);
}

STATIC VOID_T phonekey_reset_locking_timer_reset(UINT32_T ticks)
{
    INT32_T id = PHONEKEY_TIMER_ID_RESET_LOCKING_PERIOD;
//    tal_sw_timer_start(xLockingTimerHandle[id], ticks, xLockingTimer[id].type);
    ekeys_locking_timer_reset(id);
}

STATIC VOID_T phonekey_reset_locking_timer_stop(VOID_T)
{
    INT32_T id = PHONEKEY_TIMER_ID_RESET_LOCKING_PERIOD;
//    tal_sw_timer_stop(xLockingTimerHandle[id]);
    ekeys_locking_timer_stop(id);
}

STATIC VOID_T locking_timer_callback_phonekey_clr_match_err(TIMER_ID timer_id, VOID_T *arg)
{
    tbl_lock_log_info("clear phone key match err cnt");
    tysl_ekeys_mgt_data.phonekey_match_err_cnt = 0;
}

STATIC VOID_T locking_timer_callback_phonekey_locked_timeout(TIMER_ID timer_id, VOID_T *arg)
{
    tbl_lock_log_info("phone key locked timeout");
    tysl_app_mgt_data.lock_stu.bits1.phonekey_locked = 0;
    tbl_lock_phonekey_tag_stu_setting(EKEYS_LOCKED_RELEASE);
}

STATIC VOID_T locking_timer_callback_phonekey_reset_locked_timeout(TIMER_ID timer_id, VOID_T *arg)
{
    tbl_lock_log_info("reset phone key locked timeout");
    update_phonekey_match_ok_state();
}

STATIC VOID_T update_phonekey_match_err_state(INT32_T match_result, UINT16_T ret)
{
    (VOID_T)(match_result);
    (VOID_T)(ret);

    tysl_ekeys_mgt_data.phonekey_match_err_cnt++;

    /* first match fails and not locked, start clr match err counter timer */
    if ((tysl_ekeys_mgt_data.phonekey_match_err_cnt == 1) && (tysl_ekeys_mgt_data.phonekey_locking_stage == LOCKING_STAGE1)) {
        phonekey_clr_match_err_timer_reset();
    }

    if (tysl_ekeys_mgt_data.phonekey_match_err_cnt >= locking_phonekey_time_cfg[tysl_ekeys_mgt_data.phonekey_locking_stage].locking_count) {
        if (tysl_ekeys_mgt_data.phonekey_locking_stage < LOCKING_STAGE5) {
            tysl_ekeys_mgt_data.phonekey_locking_stage++;
        }

        tysl_ekeys_mgt_data.phonekey_match_err_cnt = 0;
        phonekey_clr_match_err_timer_stop();
    }

    if ((locking_phonekey_time_cfg[tysl_ekeys_mgt_data.phonekey_locking_stage].locking_duration > 0) && (tysl_ekeys_mgt_data.phonekey_match_err_cnt == 0)) {
        tysl_app_mgt_data.lock_stu.bits1.phonekey_locked = 1;
        phonekey_locking_timer_reset(locking_phonekey_time_cfg[tysl_ekeys_mgt_data.phonekey_locking_stage].locking_duration);
        tbl_lock_log_info("phone key locked, stage=[%d]", tysl_ekeys_mgt_data.phonekey_locking_stage);

        if (tysl_ekeys_mgt_data.phonekey_locking_stage < LOCKING_STAGE5) {
            //phonekey_reset_locking_timer_reset(AUTO_UNLOCKING_DURATION);
            phonekey_reset_locking_timer_reset(locking_phonekey_time_cfg[tysl_ekeys_mgt_data.phonekey_locking_stage].locking_duration);

        }

        tbl_lock_phonekey_tag_stu_setting(EKEYS_LOCKED);
        tbl_lock_record_push_alarm_record(ALARM_PHONEKEY_RETRY_ERR_LOCKED);

#if (configCOMBINE_AUTH_ENABLE)
        smartlock_evt_param_t event = {
            .evt_class = SMARTLOCK_EVT_CLASS_COMMON,
            .sub_evt = COMMON_SUB_EVT_COMBINE_AUTH_TIMEOUT,
        };
        tuya_smartlock_event_send(&event);
#endif
    } else {

    }
}

STATIC VOID_T update_phonekey_match_ok_state(VOID_T)
{
    tysl_ekeys_mgt_data.phonekey_match_err_cnt = 0;
    tysl_ekeys_mgt_data.phonekey_locking_stage = 0;

    phonekey_clr_match_err_timer_stop();
    phonekey_reset_locking_timer_stop();
}

VOID_T ekeys_reset_phonekey_locking_state(VOID_T)
{
    tysl_ekeys_mgt_data.phonekey_match_err_cnt = 0;
    tysl_ekeys_mgt_data.phonekey_locking_stage = 0;
    tysl_app_mgt_data.lock_stu.bits1.phonekey_locked = 0;

    phonekey_clr_match_err_timer_stop();
    phonekey_locking_timer_stop();
    phonekey_reset_locking_timer_stop();

    tbl_lock_phonekey_tag_stu_setting(EKEYS_LOCKED_RELEASE);
}
#endif

OPERATE_RET tbl_lock_ekeys_update_match_err_state(ENUM_OPEN_LOCK_EKEYS_TYPE ekey_type, INT32_T match_result, UINT16_T ret)
{
#if (configUSE_PWD_MODULE)
    if (ekey_type == OPEN_LOCK_TYPE_PWD) {
        update_pwd_match_err_state(match_result, ret);
    }
#endif

#if (configUSE_NFC_MODULE)
    if (ekey_type == OPEN_LOCK_TYPE_NFC) {
        update_nfc_match_err_state(match_result, ret);
    }
#endif

#if (configUSE_FP_MODULE)
    if (ekey_type == OPEN_LOCK_TYPE_FP) {
        update_fp_match_err_state(match_result, ret);
    }
#endif

#if (configUSE_BM_MODULE)
    if (ekey_type == OPEN_LOCK_TYPE_FACE || \
        ekey_type == OPEN_LOCK_TYPE_PALM_VEIN || \
        ekey_type == OPEN_LOCK_TYPE_FINGER_VEIN || \
        ekey_type == OPEN_LOCK_TYPE_IRIS) {
        update_bm_match_err_state(ekey_type, match_result, ret);
    }
#endif

#if (configUSE_PHONEKEY_MODULE)
    if (ekey_type == OPEN_LOCK_TYPE_PHONEKEY) {
        update_phonekey_match_err_state(match_result, ret);
    }
#endif

    return OPRT_OK;
}

OPERATE_RET tbl_lock_ekeys_unified_clear_locking_info(VOID_T)
{
#if (EKEYS_LOCKING_POLICY_UNIFIED)
    tbl_lock_ekeys_reset_all_locking_state();
#elif (EKEYS_LOCKING_POLICY_INDEPENDENT)

#if (configUSE_PWD_MODULE)
    ekeys_reset_pwd_locking_state();
#endif

#if (configUSE_NFC_MODULE)
    ekeys_reset_nfc_locking_state();
#endif

#if (configUSE_FP_MODULE)
    ekeys_reset_fp_locking_state();
#endif

#if (configUSE_BM_MODULE)
    ekeys_reset_bm_locking_state();
#endif

#if (configUSE_PHONEKEY_MODULE)
    ekeys_reset_phonekey_locking_state();
#endif

#endif // (EKEYS_LOCKING_POLICY_INDEPENDENT)

    interactive_alarm_stop_continue_retry_errs_locking();
    return OPRT_OK;
}

OPERATE_RET tbl_lock_ekeys_independent_clear_locking_info(ENUM_OPEN_LOCK_EKEYS_TYPE ekey_type)
{
#if (EKEYS_LOCKING_POLICY_UNIFIED)
    tbl_lock_ekeys_reset_all_locking_state();
#elif (EKEYS_LOCKING_POLICY_INDEPENDENT)
#if (configUSE_PWD_MODULE)
    if (ekey_type == OPEN_LOCK_TYPE_PWD) {
        ekeys_reset_pwd_locking_state();
    }
#endif

#if (configUSE_NFC_MODULE)
    if (ekey_type == OPEN_LOCK_TYPE_NFC) {
        ekeys_reset_nfc_locking_state();
    }
#endif

#if (configUSE_FP_MODULE)
    if (ekey_type == OPEN_LOCK_TYPE_FP) {
        ekeys_reset_fp_locking_state();
    }
#endif

#if (configUSE_BM_MODULE)
    if (ekey_type == OPEN_LOCK_TYPE_FACE || \
        ekey_type == OPEN_LOCK_TYPE_PALM_VEIN || \
        ekey_type == OPEN_LOCK_TYPE_FINGER_VEIN || \
        ekey_type == OPEN_LOCK_TYPE_IRIS) {
        ekeys_reset_bm_locking_state();
    }
#endif

#if (configUSE_PHONEKEY_MODULE)
    if (ekey_type == OPEN_LOCK_TYPE_PHONEKEY) {
        ekeys_reset_phonekey_locking_state();
    }
#endif
    
#endif // (EKEYS_LOCKING_POLICY_INDEPENDENT)

    return OPRT_OK;
}

#endif

