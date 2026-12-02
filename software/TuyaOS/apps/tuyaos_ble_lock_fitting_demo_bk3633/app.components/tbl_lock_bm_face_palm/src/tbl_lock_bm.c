/**
 * @file tbl_lock_bm.c
 * @brief This is tbl_lock_bm file
 * @version 1.0
 * @date 2021-09-10
 *
 * @copyright Copyright 2021-2023 Tuya Inc. All Rights Reserved.
 *
 */

#include "tuya_smartlock_config.h"

#if (configUSE_BM_MODULE)
#include "tbl_lock_bm.h"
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
STATIC ENUM_OPEN_LOCK_EKEYS_TYPE tbl_lock_bm_ekeys_type_mapping(ENUM_BM_TYPE bm_type)
{
    ENUM_OPEN_LOCK_EKEYS_TYPE ekeys_type = OPEN_LOCK_TYPE_NONE;

    if (0) {
#if (configUSE_FACE_MODULE)
    } else if (bm_type == BM_TYPE_FACE) {
        ekeys_type = OPEN_LOCK_TYPE_FACE;
#endif
#if (configUSE_PALM_VEIN_MODULE)
    } else if (bm_type == BM_TYPE_PALM_VEIN) {
        ekeys_type = OPEN_LOCK_TYPE_PALM_VEIN;
#endif
#if (configUSE_FINGER_VEIN_MODULE)
    } else if (bm_type == BM_TYPE_FINGER_VEIN) {
        ekeys_type = OPEN_LOCK_TYPE_FINGER_VEIN;
#endif
#if (configUSE_IRIS_MODULE)
    } else if (bm_type == BM_TYPE_IRIS) {
        ekeys_type = OPEN_LOCK_TYPE_IRIS;
#endif
    }

    tbl_lock_log_info("bm type [%d] mapping ekeys type[%d]", bm_type, ekeys_type);
    return ekeys_type;
}

OPERATE_RET tbl_lock_bm_op_limit_hold(VOID_T)
{
    if (tdl_lock_bm_ops.op_limit_hold != NULL) {
        (*tdl_lock_bm_ops.op_limit_hold)();
    }

    return OPRT_OK;
}

OPERATE_RET tbl_lock_bm_op_limit_release(VOID_T)
{
    if (tdl_lock_bm_ops.op_limit_release != NULL) {
        (*tdl_lock_bm_ops.op_limit_release)();
    }

    return OPRT_OK;
}

STATIC VOID_T tbl_lock_bm_enroll_success(VOID_T)
{
    if (tdl_lock_bm_ops.enroll_success_handler != NULL) {
        (*tdl_lock_bm_ops.enroll_success_handler)();
    }
}

STATIC VOID_T tbl_lock_bm_enroll_failed(VOID_T)
{
    if (tdl_lock_bm_ops.enroll_failed_handler != NULL) {
        (*tdl_lock_bm_ops.enroll_failed_handler)();
    }
}

INT32_T tbl_lock_bm_get_enroll_nbs(VOID_T)
{
    INT32_T enroll_nbs = 0;

    if (tdl_lock_bm_ops.get_enroll_nbs != NULL) {
        enroll_nbs = (*tdl_lock_bm_ops.get_enroll_nbs)();
    }

    return enroll_nbs;
}

OPERATE_RET tbl_lock_bm_app_cmd_handler(bm_cmd_info_t *cmd_info)
{
    if (tdl_lock_bm_ops.app_cmd_handler != NULL) {
        (*tdl_lock_bm_ops.app_cmd_handler)(cmd_info);
    }

    return OPRT_OK;
}

#if (configUSE_M2M_MODULE && !TUYA_BLE_FEATURE_EXT_MODULE_ENABLE && !TUYA_M2M_LOW_POWER_DEV)

STATIC VOID_T tbl_lock_bm_sync_ekeys_list(UINT16_T pwdsn)
{
    //todo. sync all palm vein ekeys list by tuya_m2m_dp_data_report port
}

#endif

STATIC VOID_T bm_enroll_timeout_handler(VOID_T)
{
    UINT16_T ekeys_sn, user_id;
    ENUM_OPEN_LOCK_EKEYS_TYPE ekeys_type;

    ekeys_type = tbl_lock_bm_ekeys_type_mapping(tysl_app_mgt_data.bm.op_type);
    tbl_lock_ekeys_cancel_addition_process(ekeys_type, &ekeys_sn, &user_id);
    tbl_lock_bm_enroll_failed();

    tbl_lock_dp_response_add_ekeys_stu(ADD_STEP_FAILED, ADD_STEP_FINISH, ADD_RET_TIMEOUT, ADD_RET_RSV);
}

STATIC VOID_T bm_enroll_err_handler(UINT8_T err_code, ENUM_BM_TYPE bm_type)
{
    UINT16_T ekeys_sn, user_id;

    tbl_lock_bm_enroll_timeout_timer_stop();

    tbl_lock_bm_enroll_failed();
    ENUM_OPEN_LOCK_EKEYS_TYPE ekeys_type = tbl_lock_bm_ekeys_type_mapping(bm_type);
    tbl_lock_ekeys_cancel_addition_process(ekeys_type, &ekeys_sn, &user_id);

    tbl_lock_dp_response_add_ekeys_stu(ADD_STEP_FAILED, ADD_STEP_FINISH, err_code, ADD_RET_RSV);
    interactive_bm_enroll_failed(bm_type);
}

OPERATE_RET tbl_lock_bm_enroll_start(ENUM_BM_TYPE bm_type, UINT16_T malloc_ekeys_sn, UINT32_T add_timeout)
{
    bm_cmd_info_t bm_cmd_info;

    tbl_lock_bm_op_limit_release();
    tbl_lock_ekeys_unified_clear_locking_info();

#if (LATCH_TYPE_NORMAL)
    tysl_app_mgt_data.lock_stu.bits1.already_unlock = 0;
    tysl_app_mgt_data.lock_stu.bits1.already_locked = 1;
#endif

    tysl_app_mgt_data.bm.op_type = bm_type;
    tysl_app_mgt_data.bm.enroll_pwdsn = malloc_ekeys_sn;
    tysl_app_mgt_data.bm.cur_stu = BM_WORK_MODE_ENROLL;

    tbl_lock_bm_enroll_timeout_timer_reset(add_timeout);
    interactive_bm_enroll_start(bm_type);

    if (bm_type == BM_TYPE_PALM_VEIN) {
        bm_cmd_info.cmd_type = BM_ENROLL_SPECIFY_PALM;
    } else { //if (bm_type == BM_TYPE_FACE) {
        bm_cmd_info.cmd_type = BM_ENROLL_SPECIFY_FACE;
    }

    tbl_lock_bm_app_cmd_handler(&bm_cmd_info);
    return OPRT_OK;
}

OPERATE_RET tbl_lock_bm_enroll_broken(ENUM_BM_TYPE bm_type)
{
    if (tysl_app_mgt_data.bm.cur_stu == BM_WORK_MODE_ENROLL) {
        tbl_lock_bm_enroll_timeout_timer_stop();

        ENUM_OPEN_LOCK_EKEYS_TYPE ekeys_type = tbl_lock_bm_ekeys_type_mapping(bm_type);
        tbl_lock_ekeys_cancel_addition_process(ekeys_type, NULL, NULL);    //face equivalent palm vein
        tbl_lock_bm_enroll_failed();

        if (tysl_app_mgt_data.local_add_ekeys_condition != CONDITIONS_LOCAL) {
            interactive_bm_enroll_failed(bm_type);
        }

        //tbl_lock_log_info("bm enroll broken, as link lost or app cancel");
    }
    return OPRT_OK;
}

OPERATE_RET tbl_lock_bm_local_add(ENUM_BM_TYPE bm_type, UINT8_T admin_pending, UINT32_T add_timeout)
{
    UINT16_T ekeys_sn;
    OPERATE_RET ret = OPRT_OK;
    ENUM_OPEN_LOCK_EKEYS_TYPE ekeys_type;

    ekeys_type = tbl_lock_bm_ekeys_type_mapping(bm_type);
    if (ADD_ERR_NULL == tbl_lock_ekeys_find_unused_ekey_sn(ekeys_type, &ekeys_sn, admin_pending)) {
        tysl_app_mgt_data.bm.add_admin_pending = admin_pending;
        tbl_lock_bm_enroll_start(bm_type, ekeys_sn, add_timeout);

        tysl_app_mgt_data.local_add_ekeys_condition = CONDITIONS_LOCAL;
    } else {
        ret = OPRT_EXCEED_UPPER_LIMIT;
    }

    tbl_lock_log_info("local add bm face/palm vein, admin->[%d] timeout=%d ret=%d", admin_pending, add_timeout, ret);
    return ret;
}

OPERATE_RET tbl_lock_bm_init(VOID_T)
{
    return OPRT_OK;
}

OPERATE_RET tbl_bm_send_msg_to_application(bm_msg_t *bm_msg)
{
    smartlock_evt_param_t event;

    event.evt_class = SMARTLOCK_EVT_CLASS_BM;
    event.sub_evt = BM_SUB_EVT_MSG;
    memcpy(&event.bm_msg, bm_msg, SIZEOF(bm_msg_t));
    return tuya_smartlock_event_send(&event);
}

VOID_T tbl_lock_bm_event_handler(VOID_T *event)
{
    smartlock_evt_param_t *bm_evt = (smartlock_evt_param_t *)(event);

    if (bm_evt->sub_evt == BM_SUB_EVT_MSG) {
        bm_msg_t *bm_report = (bm_msg_t *)(&bm_evt->bm_msg);
        INT32_T match_result = -1;
        UINT16_T ekeys_sn;
        ENUM_OPEN_LOCK_EKEYS_TYPE ekey_type;
        ENUM_OPEN_LOCK_METHOD_TYPE auth_type;

        switch (bm_report->biometric_op_cmd) {
            case BM_MATCH1N:
                ekey_type = tbl_lock_bm_ekeys_type_mapping(bm_report->bm_type);
                auth_type = (bm_report->bm_type == BM_TYPE_FACE) ? AUTHENTICATION_TYPE_FACEID: AUTHENTICATION_TYPE_PALM_VEIN;

                if (tysl_app_mgt_data.lock_stu.bits1.bm_unusable || tysl_app_mgt_data.lock_stu.bits1.ekeys_unusable) {
                    tbl_lock_log_info("bm suspend, unusable");
                    return;
                }

                if (tysl_app_mgt_data.lock_stu.bits1.bm_locked || tysl_app_mgt_data.lock_stu.bits1.ekeys_locked) {
                    tbl_lock_log_info("bm suspend, locked");
                    interactive_alarm_continue_retry_errs_locking(ekey_type);
                    return;
                }

                if (OPRT_OK != tbl_lock_already_unlock_pending_handler(OPEN_LOCK_TYPE_PALM_VEIN)) {
                    return;
                }

                if (tysl_app_mgt_data.lock_stu.bits1.lock_factory_stu) {
                    tbl_lock_factory_stu_auth_unlock_handler();
                    return;
                }

                /* doorlock wakup. low power reminder interactive */
                tbl_lock_vbat_lowpower_led_indicate();

#if (configCOMBINE_AUTH_ENABLE)
                /* doorlock wakup. combine auth interactive */
                if (tysl_app_mgt_data.combine_auth.mode_type != COMBINE_AUTH_NULL)
                    interactive_turn_on_combine_auth_led();
#endif

                if (bm_report->op_result == BM_OP_SUCCESS) {
                    match_result = tbl_lock_ekeys_ekeys_match_directly(ekey_type, bm_report->user_id, 2, &ekeys_sn);
                    if (match_result >= 0) {
                        tbl_lock_auth_success_open_doorlock_pending(auth_type, ekeys_sn);
                    } else {
                        tbl_lock_log_info("bm[%d] match ok, but bll match err [%d]", bm_report->user_id, match_result);

                        tbl_lock_ekeys_update_match_err_state(ekey_type, match_result, ekeys_sn);

                        if (!tysl_app_mgt_data.lock_stu.bits1.bm_locked) {
                            interactive_user_auth_failed();
                        } else {
                            interactive_alarm_continue_retry_errs_locking(ekey_type);
                        }

#if (KEYPAD_SLEEP_POLICY_AUTH_FAILED || KEYPAD_SLEEP_POLICY_CONTINUE_INPUT_AND_AUTH_FAILED)
                        tbl_lock_pwd_touch_panel_sleep_immediately();
#endif
                    }
                } else if (bm_report->op_result == BM_OP_RETRY_PROMPT) {
                    interactive_bm_retry_prompt(bm_report->bm_type );  // promit retry
                } else {
                    tbl_lock_ekeys_update_match_err_state(ekey_type, match_result, ekeys_sn);
                    interactive_user_auth_failed();

#if (KEYPAD_SLEEP_POLICY_AUTH_FAILED || KEYPAD_SLEEP_POLICY_CONTINUE_INPUT_AND_AUTH_FAILED)
                    tbl_lock_pwd_touch_panel_sleep_immediately();
#endif
                }
                break;

            case BM_ENROLL_MID:
                /* refresh enroll timeout tiemr */
                tbl_lock_bm_enroll_timeout_timer_reset(BM_ENROLL_TIMEOUT_DURATION);

                if (bm_report->op_result == BM_OP_SUCCESS) {
                    //tbl_lock_log_info("palm vein enroll cnt=[%d]", bm_report->attach_info.enroll_cnt);
                    if (bm_report->attach_info.enroll_cnt != tbl_lock_bm_get_enroll_nbs()) {
                        interactive_bm_capture_image_success(bm_report->bm_type);
                    }

                    tbl_lock_dp_response_add_ekeys_stu(ADD_STEP_IN_PROGRESS, (UINT8_T)(bm_report->attach_info.enroll_cnt), ADD_RET_RSV, ADD_RET_RSV);
                } else {
                    tbl_lock_log_info("palm vein capture image err=[0x%02X]", bm_report->err_code);

                    interactive_bm_capture_image_failed(bm_report->bm_type);
                    tbl_lock_dp_response_add_ekeys_stu(ADD_STEP_IN_PROGRESS, (UINT8_T)(bm_report->attach_info.enroll_cnt), 0x01, ADD_RET_RSV);
                }
                break;

            case BM_ENROLL:
            case BM_ENROLL_SPECIFY_FACE:
            case BM_ENROLL_SPECIFY_PALM:
                if (bm_report->op_result == BM_OP_SUCCESS) {
                    tbl_lock_log_info("bm enroll success, id=[%d]", bm_report->user_id);
                    ekey_type = tbl_lock_bm_ekeys_type_mapping(bm_report->bm_type);
                    auth_type = (bm_report->bm_type == BM_TYPE_FACE)? AUTHENTICATION_TYPE_FACEID: AUTHENTICATION_TYPE_PALM_VEIN;

                    tbl_lock_bm_enroll_timeout_timer_stop();
                    tysl_app_mgt_data.bm.cur_stu = BM_WORK_MODE_MATCH;

                    tbl_lock_ekeys_success_add_handler(ekey_type, tysl_app_mgt_data.bm.enroll_pwdsn, bm_report->user_id, 2);

                    tbl_lock_bm_enroll_success();

                    /* modify dev factory stu */
                    tbl_lock_settings_exit_factory_mode();

                    UINT16_T temp_pwdsn = tbl_lock_ekeys_cal_index_by_store_sn(ekey_type, tysl_app_mgt_data.bm.enroll_pwdsn);
                    tbl_lock_dp_response_add_ekeys_stu(ADD_STEP_FINISH, 0x00, ADD_RET_RSV, temp_pwdsn);

                    interactive_bm_enroll_success(bm_report->bm_type, temp_pwdsn, tysl_app_mgt_data.bm.add_admin_pending);

#if (configUSE_M2M_MODULE && !TUYA_BLE_FEATURE_EXT_MODULE_ENABLE && !TUYA_M2M_LOW_POWER_DEV)
                    /* sync face/palm ekeys list */
                    tbl_lock_bm_sync_ekeys_list(0xFFFF);
                    tbl_lock_log_info("sync all bm ekeys list");
#endif

                    /* enroll success, reset face/palm locking state */
                    tbl_lock_ekeys_independent_clear_locking_info(ekey_type);
                    tbl_lock_bm_op_limit_release();

                    tysl_app_mgt_data.bm.enroll_pwdsn = 0;
                } else {
                    tbl_lock_log_info("bm enroll failed, err=[0x%02X]", bm_report->err_code);

                    bm_enroll_err_handler(bm_report->err_code, bm_report->bm_type);
                }

#if (configSUPPORT_DIGITAL_MENU)
                tbl_lock_menu_enroll_ekeys_finish_handler();
#endif
                break;

            case BM_ERASE_ONE:
                tbl_lock_log_info("bm erase one user, ret=[%d]", bm_report->op_result);
                break;

            case BM_ERASE_ALL:
                tbl_lock_log_info("bm earse all user, ret=[%d]", bm_report->op_result);
                break;

            case BM_GET_VALID_TEMPLETE_NUMS:
                tbl_lock_log_info("bm get user num, ret=[%d] count=[%d]", bm_report->op_result, bm_report->attach_info.templete_nums);
                break;

            case BM_CAPTURE_IMAGE:
                tbl_lock_log_info("bm capture image, ret=[0x%02X]", bm_report->err_code);
                break;

#if (SUPPORT_QRCODE_SCANNING)
            case BM_QRCODE_SCAN: {
                tbl_lock_log_info("bm scaned qrcode msg, ret=[0x%02X]", bm_report->op_result);
                tbl_lock_log_hexdump_info("qrcode:", bm_report->qrcode, bm_report->qrcode_len);
                UINT32_T timestamp;
                tal_rtc_time_get(&timestamp);

                if (bm_report->qrcode_len == 10) { //offline pwd
#if (configUSE_OFFLINE_PWD)
                    UINT8_T raw_offline_pwd[32] = {0}, raw_offline_pwd_size = 0;
                    UINT8_T decrypt_key[16];
                    UINT32_T input_pwd = 0;
                    UINT16_T user_id;

                    memset(decrypt_key, '0', SIZEOF(decrypt_key));
                    memcpy(&decrypt_key[10], tuya_ble_current_para.sys_settings.login_key, LOGIN_KEY_LEN);

                    tbl_lock_log_hexdump_info("offline pwd input finally:", bm_report->qrcode, 10);

                    match_result = tbl_lock_verify_offline_pwd_token(\
                                        decrypt_key, SIZEOF(decrypt_key), bm_report->qrcode, 10, timestamp, raw_offline_pwd, &raw_offline_pwd_size);
                    tbl_lock_log_info("offline_pwd match result=[%d]", match_result);

                    if (match_result >= 0) {
                        /* offline pwd, total 10bytes
                        * first byte put in user_id position
                        * other bytes transfer to integer put in dp_data position
                        */
                        user_id = (raw_offline_pwd[0] + '0');

                        for (INT32_T pos=1; pos<raw_offline_pwd_size; pos++) {
                            input_pwd = (input_pwd*10) + raw_offline_pwd[pos];
                        }

                        if (match_result == OFFLINE_PWD_VERIFY_SUCCESS) {
                            if (FALSE != tbl_lock_repeat_unlock_permission_pending()) {
                                tuya_smartlock_operate_doorlock(TRUE, OPEN_LOCK_WITH_CLOSE, AUTHENTICATION_TYPE_OFFLINE_PWD, input_pwd);
                                tbl_lock_push_auth_record_policy(user_id, AUTHENTICATION_TYPE_OFFLINE_PWD, input_pwd);
                            }
                        } else if (match_result == OFFLINE_PWD_CLEAR_ONE_SUCCESS) {
                            tbl_lock_push_auth_record_policy(user_id, AUTHENTICATION_TYPE_OFFLINE_PWD_CLEAR_ONE, input_pwd);
                            interactive_clr_offline_pwd_success();
                        } else if (match_result == OFFLINE_PWD_CLEAR_ALL_SUCCESS) {
                            tbl_lock_push_auth_record_policy(user_id, AUTHENTICATION_TYPE_OFFLINE_PWD_CLEAR_ALL, input_pwd);
                            interactive_clr_offline_pwd_success();
                        }
                        return;
                    }
#endif // (configUSE_OFFLINE_PWD)
                } else if (bm_report->qrcode_len == 8) { //dynamic pwd
#if (configUSE_DYNAMIC_PWD)
                    tbl_lock_log_hexdump_info("dynamic pwd input finally:", bm_report->qrcode, 8);

                    match_result = tbl_lock_dynamic_pwd_verify_token(\
                                    tuya_ble_current_para.sys_settings.login_key, LOGIN_KEY_LEN, bm_report->qrcode, 8, timestamp);
                    if (DYNAMIC_PWD_VERIFY_SUCCESS == match_result) {
                        tbl_lock_log_info("dynamic pwd match success");

                        tuya_smartlock_operate_doorlock(TRUE, OPEN_LOCK_WITH_CLOSE, AUTHENTICATION_TYPE_DYNAMIC_PWD, 0);
                        tbl_lock_push_auth_record_policy(0xFF, AUTHENTICATION_TYPE_DYNAMIC_PWD, 0);
                        return;
                    } else {
                        tbl_lock_log_info("dynamic pwd match fail: %d", match_result);
                    }
#endif
                } else {
                    //unsupport qrcode len
                }
            } break;
#endif

            default:
                break;
        }
    } else if (bm_evt->sub_evt == BM_SUB_EVT_ENROLL_TIMEOUT) {
        tbl_lock_log_info("bm enroll timeout");

        tbl_lock_bm_enroll_timeout_timer_stop();
        bm_enroll_timeout_handler();
        interactive_bm_enroll_failed(BM_TYPE_FACE);
    } else if (bm_evt->sub_evt == BM_SUB_EVT_DEL_USER_TAKE_TURNS) {
        bm_cmd_info_t bm_cmd_info;
        tbl_lock_log_info("del bm user counter=[%d], type=[%d]", tysl_app_mgt_data.bm.del_user_total_cnt, tysl_app_mgt_data.bm.op_type);
        tbl_lock_log_hexdump_info("del bm user id: ", (UINT8_T *)&bm_evt->sub_evt+1, 2*tysl_app_mgt_data.bm.del_user_total_cnt);

        if (tysl_app_mgt_data.bm.del_user_total_cnt == 1) {
            UINT16_T user_id = 0;
            memcpy(&user_id, (UINT8_T *)&bm_evt->sub_evt+1, 2*tysl_app_mgt_data.bm.del_user_total_cnt);

            bm_cmd_info.cmd_type = BM_ERASE_ONE;
            bm_cmd_info.bm_type  = tysl_app_mgt_data.bm.op_type;
            bm_cmd_info.user_id  = user_id;
            tbl_lock_bm_app_cmd_handler(&bm_cmd_info);
        } else {
            bm_cmd_info.cmd_type = BM_ERASE_MULTIPLE;
            bm_cmd_info.bm_type  = tysl_app_mgt_data.bm.op_type;
            bm_cmd_info.multiple_erase_counter = tysl_app_mgt_data.bm.del_user_total_cnt;
            bm_cmd_info.multiple_erase_user_id = (UINT8_T *)tal_malloc(2*tysl_app_mgt_data.bm.del_user_total_cnt);

            if (bm_cmd_info.multiple_erase_user_id != NULL) {
                memcpy(bm_cmd_info.multiple_erase_user_id, &bm_evt->sub_evt+1, 2*tysl_app_mgt_data.bm.del_user_total_cnt);
                tbl_lock_log_hexdump_info("multiple del bm user id: ", (UINT8_T *)bm_cmd_info.multiple_erase_user_id, 2*tysl_app_mgt_data.bm.del_user_total_cnt);

                tbl_lock_bm_app_cmd_handler(&bm_cmd_info);
            }
        }

        /* clear delete palm temperory info */
        tysl_app_mgt_data.bm.del_user_cur_cnt = 0;
        tysl_app_mgt_data.bm.del_user_total_cnt = 0;
    } else {
        tbl_lock_log_info("unknow bm sub evt");
    }
}

#endif // (configUSE_BM_MODULE)

