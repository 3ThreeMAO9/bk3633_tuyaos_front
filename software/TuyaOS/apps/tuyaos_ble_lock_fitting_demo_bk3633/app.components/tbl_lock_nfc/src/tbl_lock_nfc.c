/**
 * @file tbl_lock_nfc.c
 * @brief This is tbl_lock_nfc file
 * @version 1.0
 * @date 2021-09-10
 *
 * @copyright Copyright 2021-2023 Tuya Inc. All Rights Reserved.
 *
 */

#include "tuya_smartlock_config.h"

#if (configUSE_NFC_MODULE)
#include "tbl_lock_nfc.h"
#include "tbl_lock_include.h"
#include "tdl_lock_port.h"

/***********************************************************************
 ********************* constant ( macro and enum ) *********************
 **********************************************************************/


/***********************************************************************
 ********************* struct ******************************************
 **********************************************************************/


/***********************************************************************
 ********************* variable ****************************************
 **********************************************************************/


/***********************************************************************
 ********************* function ****************************************
 **********************************************************************/
OPERATE_RET tbl_lock_nfc_init(VOID_T)
{
    return OPRT_OK;
}

#if (configUSE_M2M_MODULE && !TUYA_BLE_FEATURE_EXT_MODULE_ENABLE && !TUYA_M2M_LOW_POWER_DEV)

STATIC VOID_T tbl_lock_nfc_sync_ekeys_list(VOID_T)
{
    //TODO...
}

#endif

STATIC VOID_T nfc_binding_timeout_handler(VOID_T)
{
    UINT16_T ekeys_sn, user_id;

    tbl_lock_ekeys_cancel_addition_process(OPEN_LOCK_TYPE_NFC, &ekeys_sn, &user_id);
    tbl_lock_dp_response_add_ekeys_stu(ADD_STEP_FAILED, ADD_STEP_FINISH, ADD_RET_TIMEOUT, ADD_RET_RSV);
}

OPERATE_RET tbl_lock_nfc_binding_start(UINT16_T malloc_ekeys_sn, UINT32_T add_timeout)
{
//     tbl_lock_ekeys_independent_clear_locking_info(OPEN_LOCK_TYPE_NFC);

// #if (LATCH_TYPE_NORMAL)
//     tysl_app_mgt_data.lock_stu.bits1.already_unlock = 0;
//     tysl_app_mgt_data.lock_stu.bits1.already_locked = 1;
// #endif

//     tysl_app_mgt_data.nfc_bonding_pwdsn = malloc_ekeys_sn;
//     tysl_app_mgt_data.nfc_cur_stu = NFC_WORK_MODE_BONDING;
//     tdl_nfc_ops.mode_switch(NFC_WORK_MODE_BONDING);

//     interactive_nfc_binding_start();
//     tbl_lock_nfc_binding_timeout_timer_reset(add_timeout);

    return OPRT_OK;
}

OPERATE_RET tbl_lock_nfc_binding_broken(VOID_T)
{
    // if (tysl_app_mgt_data.nfc_cur_stu == NFC_WORK_MODE_BONDING) {
    //     tbl_lock_nfc_binding_timeout_timer_stop();
    //     tbl_lock_ekeys_cancel_addition_process(OPEN_LOCK_TYPE_NFC, NULL, NULL);

    //     if (tysl_app_mgt_data.local_add_ekeys_condition != CONDITIONS_LOCAL) {
    //         interactive_nfc_binding_failed();
    //     }

    //     tbl_lock_log_info("nfc binding broken, as link lost or app cancel");
    // }
    return OPRT_OK;
}

OPERATE_RET tbl_lock_nfc_local_add_card(UINT8_T admin_pending, UINT32_T add_timeout)
{
    UINT16_T ekeys_sn;
    OPERATE_RET ret = OPRT_OK;

    if (ADD_ERR_NULL == tbl_lock_ekeys_find_unused_ekey_sn(OPEN_LOCK_TYPE_NFC, &ekeys_sn, admin_pending)) {
        tysl_app_mgt_data.nfc_add_admin_pending = admin_pending;
        tbl_lock_nfc_binding_start(ekeys_sn, add_timeout);
        tysl_app_mgt_data.local_add_ekeys_condition = CONDITIONS_LOCAL;
        tysl_app_mgt_data.local_setting_stu.set_nfc_stu = 1;
    } else {
        ret = OPRT_EXCEED_UPPER_LIMIT;
    }

    tbl_lock_log_info("local add nfc, admin->[%d] timeout=%d ret=%d", admin_pending, add_timeout, ret);
    return ret;
}

OPERATE_RET tbl_nfc_send_msg_to_application(nfc_msg_t *nfc_msg)
{
    smartlock_evt_param_t event;

    event.evt_class = SMARTLOCK_EVT_CLASS_NFC;
    event.sub_evt = NFC_SUB_EVT_MSG;
    memcpy(&event.nfc_msg, nfc_msg, SIZEOF(nfc_msg_t));
    return tuya_smartlock_event_send(&event);
}

VOID_T tbl_lock_nfc_event_handler(VOID_T *event)
{
    smartlock_evt_param_t *nfc_evt = (smartlock_evt_param_t *)(event);

    if (nfc_evt->sub_evt == NFC_SUB_EVT_MSG) {
        nfc_msg_t *nfc_report = (nfc_msg_t *)(&nfc_evt->nfc_msg);
        INT32_T nfc_match_result = -1;
        UINT16_T ekeys_sn, user_id;
        nfc_card_number_type nfc_card_number;

        if (nfc_report->operate_result == NFC_OPERATE_CARD_TYPE_ERR) {
            interactive_nfc_invalid_card();
            tbl_lock_log_info("nfc card type err");
            return;
        }

        memcpy(&nfc_card_number.number[0], &(nfc_report->card_basic_info.uid[0]), 8);
        tbl_lock_log_hexdump_info("nfc card id", &(nfc_report->card_basic_info.uid[0]), 8);

        if (tysl_app_mgt_data.nfc_cur_stu == NFC_WORK_MODE_LPCD) {
            // if (tysl_app_mgt_data.lock_stu.bits1.nfc_unusable || tysl_app_mgt_data.lock_stu.bits1.ekeys_unusable) {
            //     tbl_lock_log_info("nfc unusable");
            //     return;
            // }

            // if (tysl_app_mgt_data.lock_stu.bits1.nfc_locked || tysl_app_mgt_data.lock_stu.bits1.ekeys_locked) {
            //     tbl_lock_log_info("nfc locked");
            //     interactive_alarm_continue_retry_errs_locking(OPEN_LOCK_TYPE_NFC);
            //     return;
            // }

            // if (OPRT_OK != tbl_lock_already_unlock_pending_handler(OPEN_LOCK_TYPE_NFC)) {
            //     return;
            // }

            //if (tysl_app_mgt_data.lock_stu.bits1.lock_factory_stu) {
                /* PCBA产测: 刷卡授权成功上报(触发开锁声光) */
                extern BOOL_T pcba_test_is_active(VOID_T);
                if (pcba_test_is_active()) {
_                    /* 测试模式: 只有刷卡测试项激活才上报并开锁, 否则拦截 */
                    extern VOID_T pcba_test_report_rfid(VOID_T);
                    pcba_test_report_rfid();
                    tbl_lock_factory_stu_auth_unlock_handler();
                    return;
                }
            //}
        }
    }
//             /* doorlock wakup. low power reminder interactive */
//             tbl_lock_vbat_lowpower_led_indicate();

// #if (configCOMBINE_AUTH_ENABLE)
//             /* doorlock wakup. combine auth interactive */
//             if (tysl_app_mgt_data.combine_auth.mode_type != COMBINE_AUTH_NULL)
//                 interactive_turn_on_combine_auth_led();
// #endif

//             nfc_match_result = tbl_lock_ekeys_ekeys_match_directly(OPEN_LOCK_TYPE_NFC, nfc_card_number.uid, 8, &ekeys_sn);
//             if ((nfc_report->operate_result == NFC_OPERATE_SUCCESS) && \
//                 (nfc_match_result >= 0)) {

//                 tbl_lock_auth_success_open_doorlock_pending(AUTHENTICATION_TYPE_NFC, ekeys_sn);
//             } else {
//                 tbl_lock_log_info("nfc match failed, result=%d", nfc_match_result);

//                 tbl_lock_ekeys_update_match_err_state(OPEN_LOCK_TYPE_NFC, nfc_match_result, ekeys_sn);

//                 if (!tysl_app_mgt_data.lock_stu.bits1.nfc_locked)
//                     interactive_user_auth_failed();
//                 else {
//                     interactive_alarm_continue_retry_errs_locking(OPEN_LOCK_TYPE_NFC);
//                 }

// #if (KEYPAD_SLEEP_POLICY_AUTH_FAILED || KEYPAD_SLEEP_POLICY_CONTINUE_INPUT_AND_AUTH_FAILED)
//                 tbl_lock_pwd_touch_panel_sleep_immediately();
// #endif
//             }
//         } else if (tysl_app_mgt_data.nfc_cur_stu == NFC_WORK_MODE_BONDING) {
//             tbl_lock_nfc_binding_timeout_timer_stop();
//             tysl_app_mgt_data.nfc_cur_stu = NFC_WORK_MODE_LPCD;
//             tdl_nfc_ops.mode_switch(NFC_WORK_MODE_LPCD);

//             if (nfc_report->operate_result != NFC_OPERATE_SUCCESS) {
//                 /* operate result failed */
//                 tbl_lock_log_info("nfc bonding failed=[%d]", nfc_report->operate_result);
//                 tbl_lock_ekeys_cancel_addition_process(OPEN_LOCK_TYPE_NFC, NULL, &user_id);
//                 interactive_nfc_binding_failed();

//                 if (tysl_app_mgt_data.local_add_ekeys_condition != CONDITIONS_LOCAL)
//                     tbl_lock_dp_response_add_ekeys_stu(ADD_STEP_FAILED, ADD_STEP_FINISH, ADD_RET_FAILED, ADD_RET_RSV);

//             } else if (tbl_lock_ekeys_whether_repeat_pending(OPEN_LOCK_TYPE_NFC, nfc_card_number.uid, 8, &ekeys_sn) == OPRT_OK) {
//                 /* Modfiy pwd to empty statues */
//                 tbl_lock_log_info("nfc card id repeat");
//                 tbl_lock_ekeys_cancel_addition_process(OPEN_LOCK_TYPE_NFC, NULL, &user_id);
//                 interactive_nfc_repeat_binding_card();

//                 if (tysl_app_mgt_data.local_add_ekeys_condition != CONDITIONS_LOCAL)
//                     tbl_lock_dp_response_add_ekeys_stu(ADD_STEP_FAILED, ADD_STEP_FINISH, ADD_RET_REPEAT, ADD_RET_RSV);
//             } else {
//                 tbl_lock_log_info("nfc bonding success");
//                 tbl_lock_ekeys_success_add_handler(OPEN_LOCK_TYPE_NFC, tysl_app_mgt_data.nfc_bonding_pwdsn, nfc_card_number.uid, 8);

//                 /* modify dev factory stu */
//                 tbl_lock_settings_exit_factory_mode();

//                 UINT16_T temp_pwdsn = tbl_lock_ekeys_cal_index_by_store_sn(OPEN_LOCK_TYPE_NFC, tysl_app_mgt_data.nfc_bonding_pwdsn);

//                 if (tysl_app_mgt_data.local_add_ekeys_condition != CONDITIONS_LOCAL)
//                     tbl_lock_dp_response_add_ekeys_stu(ADD_STEP_FINISH, 0x00, ADD_RET_RSV, temp_pwdsn);

//                 interactive_nfc_binding_success(temp_pwdsn, tysl_app_mgt_data.nfc_add_admin_pending);

// #if (configUSE_M2M_MODULE && !TUYA_BLE_FEATURE_EXT_MODULE_ENABLE && !TUYA_M2M_LOW_POWER_DEV)
//                 /* sync nfc ekeys list */
//                 tbl_lock_nfc_sync_ekeys_list();
//                 tbl_lock_log_info("nfc ekeys changed, sync all nfc ekeys");
// #endif

//                 /* Binding success, reset nfc locking state */
//                 tbl_lock_ekeys_independent_clear_locking_info(OPEN_LOCK_TYPE_NFC);
//             }

// #if (configSUPPORT_DIGITAL_MENU)
//             tbl_lock_menu_enroll_ekeys_finish_handler();
// #endif
//         }
//     } else if (nfc_evt->sub_evt == NFC_SUB_EVT_BINDING_TIMEOUT) {
//         tbl_lock_log_info("nfc binding timeout");

//         tbl_lock_nfc_binding_timeout_timer_stop();
//         nfc_binding_timeout_handler();
//         interactive_nfc_binding_failed();
//     }
// #if (HOMEKEY_ACCESS_ENABLE)
//     else if (nfc_evt->sub_evt == NFC_SUB_EVT_HOMEKEY_TAP_UNLOCK) {
//         nfc_msg_t *nfc_report = (nfc_msg_t *)(&nfc_evt->nfc_msg);

//         if (tysl_app_mgt_data.lock_stu.bits1.nfc_unusable || tysl_app_mgt_data.lock_stu.bits1.ekeys_unusable) {
//             tbl_lock_log_info("nfc unusable");
//             return;
//         }

//         if (tysl_app_mgt_data.lock_stu.bits1.nfc_locked || tysl_app_mgt_data.lock_stu.bits1.ekeys_locked) {
//             tbl_lock_log_info("nfc locked");
//             interactive_alarm_continue_retry_errs_locking(OPEN_LOCK_TYPE_NFC);
//             return;
//         }

//         if (OPRT_OK != tbl_lock_already_unlock_pending_handler(OPEN_LOCK_TYPE_NFC)) {
//             return;
//         }

//         if (tysl_app_mgt_data.lock_stu.bits1.lock_factory_stu) {
//             tbl_lock_factory_stu_auth_unlock_handler();
//             return;
//         }

//         /* doorlock wakup. low power reminder interactive */
//         tbl_lock_vbat_lowpower_led_indicate();

// #if (configCOMBINE_AUTH_ENABLE)
//         /* doorlock wakup. combine auth interactive */
//         if (tysl_app_mgt_data.combine_auth.mode_type != COMBINE_AUTH_NULL)
//             interactive_turn_on_combine_auth_led();
// #endif

//         tbl_lock_log_info("homekey tap to unlock, result=%d", nfc_evt->nfc_msg.operate_result);
//         if (nfc_report->operate_result == TRUE) {
//             tuya_smartlock_operate_doorlock(TRUE, OPEN_LOCK_WITH_CLOSE, AUTHENTICATION_TYPE_HOMEKIT, 0xFFFF);
//         } else {
//             // tbl_lock_ekeys_update_match_err_state(OPEN_LOCK_TYPE_NFC, nfc_match_result, ekeys_sn);

//             // if (!tysl_app_mgt_data.lock_stu.bits1.nfc_locked)
//             //     interactive_user_auth_failed();
//             // else {
//             //     interactive_alarm_continue_retry_errs_locking(OPEN_LOCK_TYPE_NFC);
//             // }

//             interactive_user_auth_failed();

// #if (KEYPAD_SLEEP_POLICY_AUTH_FAILED || KEYPAD_SLEEP_POLICY_CONTINUE_INPUT_AND_AUTH_FAILED)
//             tbl_lock_pwd_touch_panel_sleep_immediately();
// #endif
//         }
//     }
// #endif
//     else {
//         tbl_lock_log_info("unknow nfc sub evt");
//     }
}

#endif // (configUSE_NFC_MODULE)

