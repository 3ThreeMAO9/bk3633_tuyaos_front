/**
 * @file tbl_lock_fp.c
 * @brief This is tbl_lock_fp file
 * @version 1.0
 * @date 2021-09-10
 *
 * @copyright Copyright 2021-2023 Tuya Inc. All Rights Reserved.
 *
 */

#include "tuya_smartlock_config.h"

#if (configUSE_FP_MODULE)
#include "tbl_lock_fp.h"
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
OPERATE_RET tbl_lock_fp_op_limit_hold(VOID_T)
{
    if (tdl_lock_fp_ops.op_limit_hold != NULL) {
        (*tdl_lock_fp_ops.op_limit_hold)();
    }

    return OPRT_OK;
}

OPERATE_RET tbl_lock_fp_op_limit_release(VOID_T)
{
    if (tdl_lock_fp_ops.op_limit_release != NULL) {
        (*tdl_lock_fp_ops.op_limit_release)();
    }

    return OPRT_OK;
}

STATIC VOID_T tbl_lock_fp_enroll_success(VOID_T)
{
    if (tdl_lock_fp_ops.enroll_success_handler != NULL) {
        (*tdl_lock_fp_ops.enroll_success_handler)();
    }
}

STATIC VOID_T tbl_lock_fp_enroll_failed(VOID_T)
{
    if (tdl_lock_fp_ops.enroll_failed_handler != NULL) {
        (*tdl_lock_fp_ops.enroll_failed_handler)();
    }
}

INT32_T tbl_lock_fp_get_enroll_nbs(VOID_T)
{
    INT32_T enroll_nbs = 0;

    if (tdl_lock_fp_ops.get_enroll_nbs != NULL) {
        enroll_nbs = (*tdl_lock_fp_ops.get_enroll_nbs)();
    }

    return enroll_nbs;
}

OPERATE_RET tbl_lock_fp_app_cmd_handler(bm_cmd_info_t *cmd_info)
{
    if (tdl_lock_fp_ops.app_cmd_handler != NULL) {
        (*tdl_lock_fp_ops.app_cmd_handler)(cmd_info);
    }

    return OPRT_OK;
}

#if (configUSE_M2M_MODULE && !TUYA_BLE_FEATURE_EXT_MODULE_ENABLE && !TUYA_M2M_LOW_POWER_DEV)

STATIC VOID_T tbl_lock_fp_sync_ekeys_list(VOID_T)
{
    //todo. sync all fp ekey list by tuya_m2m_dp_data_report port
}

#endif

STATIC VOID_T fp_enroll_timeout_handler(VOID_T)
{
    UINT16_T ekeys_sn, user_id;

    tbl_lock_ekeys_cancel_addition_process(OPEN_LOCK_TYPE_FP, &ekeys_sn, &user_id);
    tbl_lock_fp_enroll_failed();

    tbl_lock_dp_response_add_ekeys_stu(ADD_STEP_FAILED, ADD_STEP_FINISH, ADD_RET_TIMEOUT, ADD_RET_RSV);
}

STATIC VOID_T fp_enroll_err_cb(UINT8_T err_code)
{
    (VOID_T)(err_code);
    UINT16_T ekeys_sn, user_id;

    tbl_lock_fp_enroll_timeout_timer_stop();

    tbl_lock_fp_enroll_failed();
    tbl_lock_ekeys_cancel_addition_process(OPEN_LOCK_TYPE_FP, &ekeys_sn, &user_id);

    tbl_lock_dp_response_add_ekeys_stu(ADD_STEP_FAILED, ADD_STEP_FINISH, ADD_RET_FAILED, ADD_RET_RSV);
}

OPERATE_RET tbl_lock_fp_enroll_start(UINT16_T malloc_ekeys_sn, UINT32_T add_timeout)
{
    tbl_lock_fp_op_limit_release();

    tbl_lock_ekeys_independent_clear_locking_info(OPEN_LOCK_TYPE_FP);

#if (LATCH_TYPE_NORMAL)
    tysl_app_mgt_data.lock_stu.bits1.already_unlock = 0;
    tysl_app_mgt_data.lock_stu.bits1.already_locked = 1;
#endif

    tysl_app_mgt_data.fp.enroll_pwdsn = malloc_ekeys_sn;
    tysl_app_mgt_data.fp.cur_stu = BM_WORK_MODE_ENROLL;

    interactive_bm_enroll_start(BM_TYPE_FP);
    tbl_lock_fp_enroll_timeout_timer_reset(add_timeout);

    bm_cmd_info_t fp_cmd_info;
    fp_cmd_info.cmd_type = FP_ENROLL;
    tbl_lock_fp_app_cmd_handler(&fp_cmd_info);

    return OPRT_OK;
}

OPERATE_RET tbl_lock_fp_enroll_broken(VOID_T)
{
    if (tysl_app_mgt_data.fp.cur_stu == BM_WORK_MODE_ENROLL) {
        tbl_lock_fp_enroll_timeout_timer_stop();

        tbl_lock_ekeys_cancel_addition_process(OPEN_LOCK_TYPE_FP, NULL, NULL);
        tbl_lock_fp_enroll_failed();

        if (tysl_app_mgt_data.local_add_ekeys_condition != CONDITIONS_LOCAL) {
            interactive_bm_enroll_failed(BM_TYPE_FP);
        }

        tbl_lock_log_info("fp enroll broken, as link lost or app cancel");
    }
    return OPRT_OK;
}

OPERATE_RET tbl_lock_fp_local_add_fp(UINT8_T admin_pending, UINT32_T add_timeout)
{
    UINT16_T ekeys_sn;
    OPERATE_RET ret = OPRT_OK;

    if (ADD_ERR_NULL == tbl_lock_ekeys_find_unused_ekey_sn(OPEN_LOCK_TYPE_FP, &ekeys_sn, admin_pending)) {
        tysl_app_mgt_data.fp.add_admin_pending = admin_pending;
        tbl_lock_fp_enroll_start(ekeys_sn, add_timeout);
        tysl_app_mgt_data.local_add_ekeys_condition = CONDITIONS_LOCAL;
        tysl_app_mgt_data.local_setting_stu.set_fp_stu = 1;
    } else {
        ret = OPRT_EXCEED_UPPER_LIMIT;
    }

    tbl_lock_log_info("local add fp, admin->[%d] timeout=%d ret=%d", admin_pending, add_timeout, ret);
    return ret;
}

OPERATE_RET tbl_lock_fp_init(VOID_T)
{
    return OPRT_OK;
}

OPERATE_RET tbl_fp_send_msg_to_application(bm_msg_t *fp_msg)
{
    smartlock_evt_param_t event;

    event.evt_class = SMARTLOCK_EVT_CLASS_FP;
    event.sub_evt = BM_SUB_EVT_MSG;
    memcpy(&event.fp_msg, fp_msg, SIZEOF(bm_msg_t));
    return tuya_smartlock_event_send(&event);
}

VOID_T tbl_lock_fp_event_handler(VOID_T *event)
{
    smartlock_evt_param_t *fp_evt = (smartlock_evt_param_t *)(event);

    if (fp_evt->sub_evt == BM_SUB_EVT_MSG) {
        bm_msg_t *fp_report = (bm_msg_t *)(&fp_evt->fp_msg);
        INT32_T fp_match_result = -1;
        UINT16_T ekeys_sn;

        switch (fp_report->fp_op_cmd) {
            case FP_MATCH1N:
                if (tysl_app_mgt_data.lock_stu.bits1.fp_unusable || tysl_app_mgt_data.lock_stu.bits1.ekeys_unusable) {
                    tbl_lock_log_info("fp suspend, unusable");
                    return;
                }

                if (tysl_app_mgt_data.lock_stu.bits1.fp_locked || tysl_app_mgt_data.lock_stu.bits1.ekeys_locked) {
                    tbl_lock_log_info("fp suspend, locked");
                    interactive_alarm_continue_retry_errs_locking(OPEN_LOCK_TYPE_FP);
                    return;
                }

                if (OPRT_OK != tbl_lock_already_unlock_pending_handler(OPEN_LOCK_TYPE_FP)) {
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

                if (fp_report->op_result == BM_OP_SUCCESS) {
                    fp_match_result = tbl_lock_ekeys_ekeys_match_directly(OPEN_LOCK_TYPE_FP, fp_report->user_id, 2, &ekeys_sn);
                    if (fp_match_result >= 0) {
                        tbl_lock_auth_success_open_doorlock_pending(AUTHENTICATION_TYPE_FP, ekeys_sn);
                    } else {
                        tbl_lock_log_info("fp [%d] match ok, but bll match err [%d]", fp_report->user_id, fp_match_result);

                        tbl_lock_ekeys_update_match_err_state(OPEN_LOCK_TYPE_FP, fp_match_result, ekeys_sn);

                        if (!tysl_app_mgt_data.lock_stu.bits1.fp_locked) {
                            interactive_user_auth_failed();
                        } else {
                            interactive_alarm_continue_retry_errs_locking(OPEN_LOCK_TYPE_FP);
                        }

#if (KEYPAD_SLEEP_POLICY_AUTH_FAILED || KEYPAD_SLEEP_POLICY_CONTINUE_INPUT_AND_AUTH_FAILED)
                        tbl_lock_pwd_touch_panel_sleep_immediately();
#endif
                    }
                } else {
                    tbl_lock_ekeys_update_match_err_state(OPEN_LOCK_TYPE_FP, fp_match_result, ekeys_sn);

                    if (!tysl_app_mgt_data.lock_stu.bits1.fp_locked)
                        interactive_user_auth_failed();
                    else {
                        interactive_alarm_continue_retry_errs_locking(OPEN_LOCK_TYPE_FP);
                    }

#if (KEYPAD_SLEEP_POLICY_AUTH_FAILED || KEYPAD_SLEEP_POLICY_CONTINUE_INPUT_AND_AUTH_FAILED)
                    tbl_lock_pwd_touch_panel_sleep_immediately();
#endif
                }
                break;

            case FP_ENROLL_MID:
                /* refresh enroll timeout tiemr */
                tbl_lock_fp_enroll_timeout_timer_reset(FP_ENROLL_TIMEOUT_DURATION);

                if (fp_report->op_result == BM_OP_SUCCESS) {
                    //tbl_lock_log_info("fp enroll cnt=[%d]", fp_report->attach_info.enroll_cnt);
                    if (fp_report->attach_info.enroll_cnt != tbl_lock_fp_get_enroll_nbs()) {
                        /* When half of the fingerprint image is collected, prompt for fingerprint edge entry */
                        if (fp_report->attach_info.enroll_cnt == (tbl_lock_fp_get_enroll_nbs()/2))
                            interactive_fp_capture_image_warning_edge_entry();
                        else
                            interactive_bm_capture_image_success(BM_TYPE_FP);
                    }

                    if (tysl_app_mgt_data.local_add_ekeys_condition != CONDITIONS_LOCAL)
                        tbl_lock_dp_response_add_ekeys_stu(ADD_STEP_IN_PROGRESS, (uint8_t)(fp_report->attach_info.enroll_cnt), ADD_RET_RSV, ADD_RET_RSV);
                } else {
                    tbl_lock_log_info("fp capture image err=[0x%02X]", fp_report->err_code);

                    interactive_bm_capture_image_failed(BM_TYPE_FP);

                    if (tysl_app_mgt_data.local_add_ekeys_condition != CONDITIONS_LOCAL)
                        tbl_lock_dp_response_add_ekeys_stu(ADD_STEP_IN_PROGRESS, (uint8_t)(fp_report->attach_info.enroll_cnt), 0x01, ADD_RET_RSV);
                }
                break;

            case FP_ENROLL:
                if (fp_report->op_result == BM_OP_SUCCESS) {
                    tbl_lock_log_info("fp enroll success, id=[%d]", fp_report->user_id);
                    tbl_lock_fp_enroll_timeout_timer_stop();
                    tysl_app_mgt_data.fp.cur_stu = BM_WORK_MODE_MATCH;

                    tbl_lock_ekeys_success_add_handler(OPEN_LOCK_TYPE_FP, tysl_app_mgt_data.fp.enroll_pwdsn, fp_report->user_id, 2);

                    tbl_lock_fp_enroll_success();

                    /* modify dev factory stu */
                    tbl_lock_settings_exit_factory_mode();

                    UINT16_T temp_pwdsn = tbl_lock_ekeys_cal_index_by_store_sn(OPEN_LOCK_TYPE_FP, tysl_app_mgt_data.fp.enroll_pwdsn);

                    if (tysl_app_mgt_data.local_add_ekeys_condition != CONDITIONS_LOCAL)
                        tbl_lock_dp_response_add_ekeys_stu(ADD_STEP_FINISH, 0x00, ADD_RET_RSV, temp_pwdsn);

                    interactive_bm_enroll_success(BM_TYPE_FP, temp_pwdsn, tysl_app_mgt_data.fp.add_admin_pending);

#if (configUSE_M2M_MODULE && !TUYA_BLE_FEATURE_EXT_MODULE_ENABLE && !TUYA_M2M_LOW_POWER_DEV)
                    /* sync fp ekeys list */
                    tbl_lock_fp_sync_ekeys_list();
                    tbl_lock_log_info("sync all fp ekeys list");
#endif

                    /* enroll success, reset fp locking state */
                    tbl_lock_ekeys_independent_clear_locking_info(OPEN_LOCK_TYPE_FP);
                    tbl_lock_fp_op_limit_release();

                    tysl_app_mgt_data.fp.enroll_pwdsn = 0;
                } else {
                    tbl_lock_log_info("fp enroll failed, err=[0x%02X]", fp_report->err_code);

                    fp_enroll_err_cb(fp_report->err_code);
                    interactive_bm_enroll_failed(BM_TYPE_FP);
                }

#if (configSUPPORT_DIGITAL_MENU)
                tbl_lock_menu_enroll_ekeys_finish_handler();
#endif
                break;

            case FP_ERASE_ONE:
                tbl_lock_log_info("fp erase one user, ret=[%d]", fp_report->op_result);
                break;

            case FP_ERASE_ALL:
                tbl_lock_log_info("fp earse all user, ret=[%d]", fp_report->op_result);
                break;

            case FP_GET_VALID_TEMPLETE_NUMS:
                tbl_lock_log_info("fp get user num, ret=[%d] count=[%d]", fp_report->op_result, fp_report->attach_info.templete_nums);
                break;

            case FP_CAPTURE_IMAGE:
                tbl_lock_log_info("fp capture image, ret=[0x%02X]", fp_report->err_code);
                break;

            default:
                break;
        }
    } else if (fp_evt->sub_evt == BM_SUB_EVT_ENROLL_TIMEOUT) {
        tbl_lock_log_info("fp enroll timeout");

        tbl_lock_fp_enroll_timeout_timer_stop();
        fp_enroll_timeout_handler();
        interactive_bm_enroll_failed(BM_TYPE_FP);
    } else if (fp_evt->sub_evt == BM_SUB_EVT_DEL_USER_TAKE_TURNS) {
        bm_cmd_info_t fp_cmd_info;

        tbl_lock_log_info("del fp user counter=[%d]", tysl_app_mgt_data.fp.del_user_total_cnt);
        tbl_lock_log_hexdump_info("del fp user id: ", (UINT8_T *)&fp_evt->sub_evt+1, 2*tysl_app_mgt_data.fp.del_user_total_cnt);

        if (tysl_app_mgt_data.fp.del_user_total_cnt == 1) {
            UINT16_T user_id = 0;
            memcpy(&user_id, (UINT8_T *)&fp_evt->sub_evt+1, 2*tysl_app_mgt_data.fp.del_user_total_cnt);

            fp_cmd_info.cmd_type = FP_ERASE_ONE;
            fp_cmd_info.user_id  = user_id;
            tbl_lock_fp_app_cmd_handler(&fp_cmd_info);
        } else {
            fp_cmd_info.cmd_type = FP_ERASE_MULTIPLE;
            fp_cmd_info.multiple_erase_counter = tysl_app_mgt_data.fp.del_user_total_cnt;
            fp_cmd_info.multiple_erase_user_id = (UINT8_T *)tal_malloc(2*tysl_app_mgt_data.fp.del_user_total_cnt);
            if (fp_cmd_info.multiple_erase_user_id != NULL) {
                memcpy(fp_cmd_info.multiple_erase_user_id, &fp_evt->sub_evt+1, 2*tysl_app_mgt_data.fp.del_user_total_cnt);
                tbl_lock_log_hexdump_info("del fp user id: ", (UINT8_T *)fp_cmd_info.multiple_erase_user_id, 2*tysl_app_mgt_data.fp.del_user_total_cnt);

                tbl_lock_fp_app_cmd_handler(&fp_cmd_info);
            }
        }

        /* clear delete fp temperory info */
        tysl_app_mgt_data.fp.del_user_cur_cnt = 0;
        tysl_app_mgt_data.fp.del_user_total_cnt = 0;
    } else {
        tbl_lock_log_info("unknow fp sub evt");
    }
}

#endif // (configUSE_FP_MODULE)

