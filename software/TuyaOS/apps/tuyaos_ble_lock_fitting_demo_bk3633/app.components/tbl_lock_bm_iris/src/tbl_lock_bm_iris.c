/**
 * @file tbl_lock_bm_iris.c
 * @brief This is tbl_lock_bm_iris file
 * @version 1.0
 * @date 2021-09-10
 *
 * @copyright Copyright 2021-2023 Tuya Inc. All Rights Reserved.
 *
 */

#include "tuya_smartlock_config.h"

#if (configUSE_IRIS_MODULE)
#include "tbl_lock_bm_iris.h"
#include "tbl_lock_include.h"
#include "tdl_lock_port.h"

/***********************************************************************
 ********************* constant ( macro and enum ) *********************
 **********************************************************************/
/* Timer handles */
#define IRIS_TIMER_USED_NUMS            ( 1 )

#define IRIS_TIMER_ID_ENROLL_TIMEOUT    ( 0 )   //!< iris enroll timeout timer

/***********************************************************************
 ********************* struct ******************************************
 **********************************************************************/


/***********************************************************************
 ********************* variable ****************************************
 **********************************************************************/
STATIC VOID_T bm_timer_callback_enroll_timeout(TIMER_ID timer_id, VOID_T *arg);

STATIC VOID_T *x_iris_timer_handle[IRIS_TIMER_USED_NUMS] = {NULL};
STATIC xTimeParas x_iris_timer[IRIS_TIMER_USED_NUMS] = {
    {(30000),         TAL_TIMER_ONCE,      0,        bm_timer_callback_enroll_timeout},
};

/***********************************************************************
 ********************* function ****************************************
 **********************************************************************/
OPERATE_RET tbl_lock_iris_op_limit_hold(VOID_T)
{
    if (tdl_lock_iris_ops.op_limit_hold != NULL) {
        (*tdl_lock_iris_ops.op_limit_hold)();
    }

    return OPRT_OK;
}

OPERATE_RET tbl_lock_iris_op_limit_release(VOID_T)
{
    if (tdl_lock_iris_ops.op_limit_release != NULL) {
        (*tdl_lock_iris_ops.op_limit_release)();
    }

    return OPRT_OK;
}

STATIC VOID_T tbl_lock_iris_enroll_success(VOID_T)
{
    if (tdl_lock_iris_ops.enroll_success_handler != NULL) {
        (*tdl_lock_iris_ops.enroll_success_handler)();
    }
}

STATIC VOID_T tbl_lock_iris_enroll_failed(VOID_T)
{
    if (tdl_lock_iris_ops.enroll_failed_handler != NULL) {
        (*tdl_lock_iris_ops.enroll_failed_handler)();
    }
}

INT32_T tbl_lock_iris_get_enroll_nbs(VOID_T)
{
    INT32_T enroll_nbs = 0;

    if (tdl_lock_iris_ops.get_enroll_nbs != NULL) {
        enroll_nbs = (*tdl_lock_iris_ops.get_enroll_nbs)();
    }

    return enroll_nbs;
}

OPERATE_RET tbl_lock_iris_app_cmd_handler(bm_cmd_info_t *cmd_info)
{
    if (tdl_lock_iris_ops.app_cmd_handler != NULL) {
        (*tdl_lock_iris_ops.app_cmd_handler)(cmd_info);
    }

    return OPRT_OK;
}

STATIC VOID_T create_bm_related_timer(VOID_T)
{
    for (INT32_T id=0; id<IRIS_TIMER_USED_NUMS; id++) {
        tal_sw_timer_create(x_iris_timer[id].cb, NULL, &x_iris_timer_handle[id]);

        if (x_iris_timer_handle[id] == NULL) {
            global_err_log_info("create iris timer failed, timer id->[%d]\n", id);
        }
    }
}

STATIC VOID_T bm_enroll_timeout_timer_reset(UINT32_T ticks)
{
    INT32_T id = IRIS_TIMER_ID_ENROLL_TIMEOUT;
    tal_sw_timer_start(x_iris_timer_handle[id], ticks, x_iris_timer[id].type);
}

STATIC VOID_T bm_enroll_timeout_timer_stop(VOID_T)
{
    INT32_T id = IRIS_TIMER_ID_ENROLL_TIMEOUT;
    tal_sw_timer_stop(x_iris_timer_handle[id]);
}

STATIC VOID_T bm_timer_callback_enroll_timeout(TIMER_ID timer_id, VOID_T *arg)
{
    smartlock_evt_param_t event;
    event.evt_class = SMARTLOCK_EVT_CLASS_IRIS;
    event.sub_evt = BM_SUB_EVT_ENROLL_TIMEOUT;
    tuya_smartlock_event_send(&event);
}

#if (configUSE_M2M_MODULE && !TUYA_BLE_FEATURE_EXT_MODULE_ENABLE && !TUYA_M2M_LOW_POWER_DEV)

STATIC VOID_T tbl_lock_iris_sync_ekeys_list(UINT16_T pwdsn)
{
    //todo. sync all iris ekeys list by tuya_m2m_dp_data_report port
}

#endif

STATIC VOID_T bm_enroll_timeout_handler(VOID_T)
{
    UINT16_T ekeys_sn, user_id;

    tbl_lock_ekeys_cancel_addition_process(OPEN_LOCK_TYPE_IRIS, &ekeys_sn, &user_id);
    tbl_lock_iris_enroll_failed();

    tbl_lock_dp_response_add_ekeys_stu(ADD_STEP_FAILED, ADD_STEP_FINISH, ADD_RET_TIMEOUT, ADD_RET_RSV);
}

STATIC VOID_T bm_enroll_err_cb(UINT8_T err_code)
{
    (VOID_T)(err_code);
    UINT16_T ekeys_sn, user_id;
    
    bm_enroll_timeout_timer_stop();

    tbl_lock_iris_enroll_failed();
    tbl_lock_ekeys_cancel_addition_process(OPEN_LOCK_TYPE_IRIS, &ekeys_sn, &user_id);

    tbl_lock_dp_response_add_ekeys_stu(ADD_STEP_FAILED, ADD_STEP_FINISH, ADD_RET_FAILED, ADD_RET_RSV);
}

OPERATE_RET tbl_lock_iris_enroll_start(UINT16_T malloc_ekeys_sn, UINT32_T add_timout)
{
    tbl_lock_iris_op_limit_release();

    tbl_lock_ekeys_independent_clear_locking_info(OPEN_LOCK_TYPE_IRIS);

#if (LATCH_TYPE_NORMAL)
    tysl_app_mgt_data.lock_stu.bits1.already_unlock = 0;
    tysl_app_mgt_data.lock_stu.bits1.already_locked = 1;
#endif

    tysl_app_mgt_data.iris.enroll_pwdsn = malloc_ekeys_sn;
    tysl_app_mgt_data.iris.cur_stu = BM_WORK_MODE_ENROLL;

    interactive_bm_enroll_start(BM_TYPE_IRIS);
    bm_enroll_timeout_timer_reset(add_timout);

    bm_cmd_info_t palm_cmd_info;
    palm_cmd_info.cmd_type = BM_ENROLL;
    tbl_lock_iris_app_cmd_handler(&palm_cmd_info);

    return OPRT_OK;
}

OPERATE_RET tbl_lock_iris_enroll_broken(VOID_T)
{
    if (tysl_app_mgt_data.iris.cur_stu == BM_WORK_MODE_ENROLL) {
        bm_enroll_timeout_timer_stop();

        tbl_lock_ekeys_cancel_addition_process(OPEN_LOCK_TYPE_IRIS, NULL, NULL);
        tbl_lock_iris_enroll_failed();

        if (tysl_app_mgt_data.local_add_ekeys_condition != CONDITIONS_LOCAL) {
            interactive_bm_enroll_failed(BM_TYPE_IRIS);
        }

        //tbl_lock_log_info("iris enroll broken, as link lost or app cancel");
    }
    return OPRT_OK;
}

OPERATE_RET tbl_lock_iris_local_add(UINT8_T admin_pending, UINT32_T add_timeout)
{
    UINT16_T ekeys_sn;
    OPERATE_RET ret = OPRT_OK;

    if (ADD_ERR_NULL == tbl_lock_ekeys_find_unused_ekey_sn(OPEN_LOCK_TYPE_IRIS, &ekeys_sn, admin_pending)) {
        tysl_app_mgt_data.iris.add_admin_pending = admin_pending;
        tbl_lock_iris_enroll_start(ekeys_sn, add_timeout);
        tysl_app_mgt_data.local_add_ekeys_condition = CONDITIONS_LOCAL;
    } else {
        ret = OPRT_EXCEED_UPPER_LIMIT;
    }
    
    tbl_lock_log_info("local add iris, admin->[%d] timeout=%d ret=%d", admin_pending, add_timeout, ret);
    return ret;
}

OPERATE_RET tbl_lock_iris_init(VOID_T)
{
    create_bm_related_timer();

    return OPRT_OK;
}

OPERATE_RET tbl_iris_send_msg_to_application(bm_msg_t *bm_msg)
{
    smartlock_evt_param_t event;

    event.evt_class = SMARTLOCK_EVT_CLASS_IRIS;
    event.sub_evt = BM_SUB_EVT_MSG;
    memcpy(&event.iris_msg, bm_msg, SIZEOF(bm_msg_t));
    return tuya_smartlock_event_send(&event);
}

VOID_T tbl_lock_iris_event_handler(VOID_T *event)
{
    smartlock_evt_param_t *bm_evt = (smartlock_evt_param_t *)(event);

    if (bm_evt->sub_evt == BM_SUB_EVT_MSG) {
        bm_msg_t *bm_report = (bm_msg_t *)(&bm_evt->iris_msg);
        INT32_T match_result = -1;
        UINT16_T ekeys_sn;

        switch (bm_report->biometric_op_cmd) {
            case BM_MATCH1N:
                if (tysl_app_mgt_data.lock_stu.bits1.iris_unusable || tysl_app_mgt_data.lock_stu.bits1.ekeys_unusable) {
                    tbl_lock_log_info("iris suspend, unusable");
                    return;
                }

                if (tysl_app_mgt_data.lock_stu.bits1.iris_locked || tysl_app_mgt_data.lock_stu.bits1.ekeys_locked) {
                    tbl_lock_log_info("iris suspend, locked");
                    interactive_alarm_continue_retry_errs_locking(OPEN_LOCK_TYPE_IRIS);
                    return;
                }

                if (OPRT_OK != tbl_lock_already_unlock_pending_handler(OPEN_LOCK_TYPE_IRIS)) {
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
                    match_result = tbl_lock_ekeys_ekeys_match_directly(OPEN_LOCK_TYPE_IRIS, bm_report->user_id, 2, &ekeys_sn);
                    if (match_result >= 0) {
                        tbl_lock_auth_success_open_doorlock_pending(AUTHENTICATION_TYPE_IRIS, ekeys_sn);
                    } else {
                        tbl_lock_log_info("iris match ok, but bll match err [%d]", match_result);

                        if (tysl_app_mgt_data.local_reset_factory_stage == KEY_LONG_PRESSED) {
                            tbl_lock_local_reset_factory_admin_auth_err_handler();
                            return;
                        }

                        tbl_lock_ekeys_update_match_err_state(OPEN_LOCK_TYPE_IRIS, match_result, ekeys_sn);

                        if (!tysl_app_mgt_data.lock_stu.bits1.iris_locked) {
                            interactive_user_auth_failed();
                        } else {
                            interactive_alarm_continue_retry_errs_locking(OPEN_LOCK_TYPE_IRIS);
                        }

#if (KEYPAD_SLEEP_POLICY_AUTH_FAILED || KEYPAD_SLEEP_POLICY_CONTINUE_INPUT_AND_AUTH_FAILED)
                        tbl_lock_pwd_touch_panel_sleep_immediately();
#endif
                    }
                } else {
                    tbl_lock_ekeys_update_match_err_state(OPEN_LOCK_TYPE_IRIS, match_result, ekeys_sn);
                    interactive_user_auth_failed();

#if (KEYPAD_SLEEP_POLICY_AUTH_FAILED || KEYPAD_SLEEP_POLICY_CONTINUE_INPUT_AND_AUTH_FAILED)
                    tbl_lock_pwd_touch_panel_sleep_immediately();
#endif
                }
                break;

            case BM_ENROLL_MID:
                /* refresh enroll timeout tiemr */
                bm_enroll_timeout_timer_reset(IRIS_ENROLL_TIMEOUT_DURATION);

                if (bm_report->op_result == BM_OP_SUCCESS) {
                    //tbl_lock_log_info("iris enroll cnt=[%d]", bm_report->attach_info.enroll_cnt);
                    if (bm_report->attach_info.enroll_cnt != tbl_lock_iris_get_enroll_nbs()) {
                        /* When half of the fingerprint image is collected, prompt for fingerprint edge entry */
//                        if (bm_report->attach_info.enroll_cnt == (tbl_lock_iris_get_enroll_nbs()/2))
//                            interactive_palm_capture_image_warning_edge_entry();
//                        else
                            interactive_bm_capture_image_success(BM_TYPE_IRIS);
                    }

                    tbl_lock_dp_response_add_ekeys_stu(ADD_STEP_IN_PROGRESS, (UINT8_T)(bm_report->attach_info.enroll_cnt), ADD_RET_RSV, ADD_RET_RSV);
                } else {
                    tbl_lock_log_info("palm capture image err=[0x%02X]", bm_report->err_code);

                    interactive_bm_capture_image_failed(BM_TYPE_IRIS);
                    tbl_lock_dp_response_add_ekeys_stu(ADD_STEP_IN_PROGRESS, (UINT8_T)(bm_report->attach_info.enroll_cnt), 0x01, ADD_RET_RSV);
                }
                break;

            case BM_ENROLL:
                if (bm_report->op_result == BM_OP_SUCCESS) {
                    tbl_lock_log_info("iris enroll success, id=[%d]", bm_report->user_id);
                    bm_enroll_timeout_timer_stop();
                    tysl_app_mgt_data.iris.cur_stu = BM_WORK_MODE_MATCH;

                    tbl_lock_ekeys_success_add_handler(OPEN_LOCK_TYPE_IRIS, tysl_app_mgt_data.iris.enroll_pwdsn, bm_report->user_id, 2);

                    tbl_lock_iris_enroll_success();

                    /* modify dev factory stu */
                    tbl_lock_settings_exit_factory_mode();

                    UINT16_T temp_pwdsn = tbl_lock_ekeys_cal_index_by_store_sn(OPEN_LOCK_TYPE_IRIS, tysl_app_mgt_data.iris.enroll_pwdsn);
                    tbl_lock_dp_response_add_ekeys_stu(ADD_STEP_FINISH, 0x00, ADD_RET_RSV, temp_pwdsn);

                    interactive_bm_enroll_success(BM_TYPE_IRIS, temp_pwdsn, tysl_app_mgt_data.iris.add_admin_pending);

#if (configUSE_M2M_MODULE && !TUYA_BLE_FEATURE_EXT_MODULE_ENABLE && !TUYA_M2M_LOW_POWER_DEV)
                    /* sync palm ekeys list */
                    tbl_lock_palm_sync_ekeys_list();
                    tbl_lock_log_info("sync all palm ekeys list");
#endif

                    /* enroll success, reset palm locking state */
                    tbl_lock_ekeys_independent_clear_locking_info(OPEN_LOCK_TYPE_IRIS);
                    tbl_lock_iris_op_limit_release();

                    tysl_app_mgt_data.iris.enroll_pwdsn = 0;
                } else {
                    tbl_lock_log_info("iris enroll failed, err=[0x%02X]", bm_report->err_code);

                    bm_enroll_err_cb(bm_report->err_code);
                    interactive_bm_enroll_failed(BM_TYPE_IRIS);
				}

#if (configSUPPORT_DIGITAL_MENU)
                tbl_lock_menu_enroll_ekeys_finish_handler();
#endif
                break;

            case BM_ERASE_ONE:
                tbl_lock_log_info("iris erase one user, ret=[%d]", bm_report->op_result);
                break;

            case BM_ERASE_ALL:
                tbl_lock_log_info("iris earse all user, ret=[%d]", bm_report->op_result);
                break;

            case BM_GET_VALID_TEMPLETE_NUMS:
                tbl_lock_log_info("iris get user num, ret=[%d] count=[%d]", bm_report->op_result, bm_report->attach_info.templete_nums);
                break;

            case BM_CAPTURE_IMAGE:
                tbl_lock_log_info("iris capture image, ret=[0x%02X]", bm_report->err_code);
                break;

            default:
                break;
        }
    } else if (bm_evt->sub_evt == BM_SUB_EVT_ENROLL_TIMEOUT) {
        tbl_lock_log_info("iris enroll timeout");

        bm_enroll_timeout_handler();
        interactive_bm_enroll_failed(BM_TYPE_IRIS);
    } else if (bm_evt->sub_evt == BM_SUB_EVT_DEL_USER_TAKE_TURNS) {
        bm_cmd_info_t palm_cmd_info;

        tbl_lock_log_info("del iris user counter=[%d]", tysl_app_mgt_data.iris.del_user_total_cnt);
        tbl_lock_log_hexdump_info("del iris user id: ", (UINT8_T *)&bm_evt->sub_evt+1, 2*tysl_app_mgt_data.iris.del_user_total_cnt);

        if (tysl_app_mgt_data.iris.del_user_total_cnt == 1) {
            UINT16_T user_id = 0;
            memcpy(&user_id, (UINT8_T *)&bm_evt->sub_evt+1, 2*tysl_app_mgt_data.iris.del_user_total_cnt);

            palm_cmd_info.cmd_type = BM_ERASE_ONE;
            palm_cmd_info.user_id  = user_id;
            tbl_lock_iris_app_cmd_handler(&palm_cmd_info);
        } else {
            palm_cmd_info.cmd_type = BM_ERASE_MULTIPLE;
            palm_cmd_info.multiple_erase_counter = tysl_app_mgt_data.iris.del_user_total_cnt;
            palm_cmd_info.multiple_erase_user_id = (UINT8_T *)tal_malloc(2*tysl_app_mgt_data.iris.del_user_total_cnt);
            if (palm_cmd_info.multiple_erase_user_id != NULL) {
                memcpy(palm_cmd_info.multiple_erase_user_id, &bm_evt->sub_evt+1, 2*tysl_app_mgt_data.iris.del_user_total_cnt);
                tbl_lock_log_hexdump_info("del iris user id: ", (UINT8_T *)palm_cmd_info.multiple_erase_user_id, 2*tysl_app_mgt_data.iris.del_user_total_cnt);

                tbl_lock_iris_app_cmd_handler(&palm_cmd_info);
            }
        }

        /* clear delete palm temperory info */
        tysl_app_mgt_data.iris.del_user_cur_cnt = 0;
        tysl_app_mgt_data.iris.del_user_total_cnt = 0;
    } else {
        tbl_lock_log_info("unknow iris sub evt");
    }
}

#endif // (configUSE_IRIS_MODULE)

