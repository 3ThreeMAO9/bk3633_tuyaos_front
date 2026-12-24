/**
 * @file tbl_lock_pwd_basic.c
 * @brief This is tbl_lock_pwd_basic file
 * @version 1.0
 * @date 2021-09-10
 *
 * @copyright Copyright 2021-2023 Tuya Inc. All Rights Reserved.
 *
 */

#include "tuya_smartlock_config.h"

#if (configUSE_PWD_MODULE)
#include "tdl_lock_port.h"
#include "tbl_lock_include.h"
#if (configUSE_M2M_MODULE)
#include "tuya_m2m_protocol.h"
#include "tuya_m2m_basic_api.h"
#endif

/***********************************************************************
 ********************* constant ( macro and enum ) *********************
 **********************************************************************/
/* Timer handles */
#define PWD_TIMER_USED_NUMS         ( 1 )

#define PWD_TIMER_ID_DELAY_SLEEP    ( 0 )  //!< pwd delay sleep timer

/***********************************************************************
 ********************* struct ******************************************
 **********************************************************************/


/***********************************************************************
 ********************* variable ****************************************
 **********************************************************************/
STATIC VOID_T pwd_timer_callback_touch_sleep(TIMER_ID timer_id, VOID_T *arg);

pwd_menu_callback pwd_menu_item_callback = NULL;

STATIC VOID_T *xPwdTimerHandle[PWD_TIMER_USED_NUMS] = {NULL};
STATIC CONST xTimeParas xPwdTimer[PWD_TIMER_USED_NUMS] = {
    {(6000),          TAL_TIMER_ONCE,      0,        pwd_timer_callback_touch_sleep},
};

/***********************************************************************
 ********************* function ****************************************
 **********************************************************************/
#if (TUYA_M2M_TEMPORARY_PWD_ENABLE)
extern tuya_m2m_status_t tuya_m2m_pull_temporary_pwd(VOID_T);
#endif

OPERATE_RET tbl_lock_pwd_item_callback_repoint(ENUM_PWD_POINT pwd_point)
{
    tbl_lock_log_info("tbl_lock_pwd_item_callback_repoint:[%d] [0:match 1:setting 2:mgr ekeys]", pwd_point);
    switch (pwd_point) {
        case PWD_POINT_MATCH:
            pwd_menu_item_callback = pwd_menu_item_match_callback;
            tysl_app_mgt_data.local_add_ekeys_condition = CONDITIONS_NULL;
            break;

        case PWD_POINT_LOCAL_ADD_PWD:
            pwd_menu_item_callback = pwd_menu_item_local_add_pwd_cb;
            break;

        default:
            pwd_menu_item_callback = pwd_menu_item_match_callback;
            tysl_app_mgt_data.local_add_ekeys_condition = CONDITIONS_NULL;
            break;
    }

    return OPRT_OK;
}

TUYA_WEAK_ATTRIBUTE OPERATE_RET tbl_lock_pwd_quick_func_with_comfirm(UINT8_T *input_code, UINT8_T input_len)
{
    return OPRT_NOT_SUPPORTED;
}

TUYA_WEAK_ATTRIBUTE OPERATE_RET tbl_lock_pwd_quick_func_without_comfirm(UINT8_T *input_code, UINT8_T input_len)
{
    return OPRT_NOT_SUPPORTED;
}

STATIC VOID_T tbl_lock_pwd_create_pwd_related_timer(VOID_T)
{
    for (INT32_T id=0; id<PWD_TIMER_USED_NUMS; id++) {
        tal_sw_timer_create(xPwdTimer[id].cb, NULL, &xPwdTimerHandle[id]);

        if (xPwdTimerHandle[id] == NULL) {
            tbl_lock_log_info("create pwd timer failed, id->[%d]\n", id);
        }
    }
}

OPERATE_RET tbl_lock_pwd_delay_sleep_timer_reset(UINT32_T ticks)
{
    INT32_T id = PWD_TIMER_ID_DELAY_SLEEP;
    tal_sw_timer_start(xPwdTimerHandle[id], ticks, xPwdTimer[id].type);
    return OPRT_OK;
}

STATIC VOID_T pwd_delay_sleep_timer_stop(VOID_T)
{
    INT32_T id = PWD_TIMER_ID_DELAY_SLEEP;
    tal_sw_timer_stop(xPwdTimerHandle[id]);
}

STATIC VOID_T pwd_timer_callback_touch_sleep(TIMER_ID timer_id, VOID_T *arg)
{
    tysl_app_mgt_data.lock_stu.bits1.pwd_unusable = 1;
    tbl_lock_pwd_matching_free_password_data();

    smartlock_evt_param_t event;
    event.evt_class = SMARTLOCK_EVT_CLASS_PWD;
    event.sub_evt = PWD_SUB_EVT_TOUCH_SLEEP;
    tuya_smartlock_event_send(&event);
}

STATIC INT32_T pwd_matching_shifted_retry(UINT8_T* cur_key_buf, UINT8_T cur_key_len, UINT16_T *pwd_sn)
{
    INT32_T match_result = -1;
    UINT8_T tmp_key_buf[MAX_INPUT_KEY_COUNT];
    UINT8_T tmp_key_len = cur_key_len;

   //fix password 1123xxx, input 11123xxx, match error bug
    memcpy(tmp_key_buf, cur_key_buf, cur_key_len);
//    tbl_lock_log_hexdump_info("pwd input tmp:", tmp_key_buf, tmp_key_len);

    for (UINT8_T n=1; n<tmp_key_len-1;n++) {
//        tbl_lock_log_info("n = %d", n);
        tbl_lock_pwd_matching_reset_match_state();
        for (UINT8_T i=n; i<tmp_key_len;i++) {
            tbl_lock_pwd_matching_update_match_state(tmp_key_buf[i]);
//            tbl_lock_log_info("___match key: %d", tmp_key_buf[i]);
        }
        match_result = tbl_lock_pwd_matching_get_match_result(pwd_sn);
        if (match_result >= 0 /*|| tmp_key_buf[n] != tmp_key_buf[n+1]*/) {
//            tbl_lock_log_info("___match finish: %d, n: %d", match_result, n);
            break;
        }
    }
    tbl_lock_log_info("pwd shifted retry match result :%d", match_result);
    return match_result;
}

OPERATE_RET tbl_lock_pwd_reset_entry_pwd_temporary_cache(VOID_T)
{
    tysl_app_mgt_data.cur_key_len = 0;
    memset(&tysl_app_mgt_data.cur_key_buf[0], 0x00, MAX_INPUT_KEY_COUNT);

    return OPRT_OK;
}

VOID_T pwd_menu_item_match_callback(UINT8_T key)
{
#if (FACTORY_MODE_LIMIT_ALL_EKEYS_UNUSABLE)
        if (tysl_app_mgt_data.lock_stu.bits1.lock_factory_stu) {
            tbl_lock_log_info("factory stu, limit pwd");
            interactive_factory_mode_limit_ekeys_unusable();
            return;
        }
#endif

    if (key != APP_KEY_CANCEL) {
        tysl_app_mgt_data.cancel_key_pressed_nums = 0;
    } else {
        tysl_app_mgt_data.cancel_key_pressed_nums++;
        interactive_touch_panel_pressed(key, 200);//

#if (KEYPAD_SLEEP_POLICY_CONTINUE_INPUT_CANCEL || KEYPAD_SLEEP_POLICY_CONTINUE_INPUT_AND_AUTH_FAILED)
        if (tysl_app_mgt_data.cancel_key_pressed_nums >= 2) {
            tysl_app_mgt_data.cancel_key_pressed_nums = 0;
            interactive_touch_panel_cancel();
            tbl_lock_pwd_touch_panel_sleep_immediately();
            return;
        }
#endif

        tbl_lock_pwd_reset_entry_pwd_temporary_cache();
        tbl_lock_pwd_matching_reset_match_state();
        return;
    }

#if (KEYPAD_SUPPORT_MULTIPLEX_DOORBELL == 1)
    if (tysl_app_mgt_data.cur_key_len == 0 && key == KEYPAD_MULTIPLEX_DOORBELL_KEYNUM \
        && tysl_app_mgt_data.local_setting_stu.stage == LOCAL_SETTING_STAGE_IDLE) {
        tbl_lock_doorbell_call_handler();
        return;
    }
#endif

    if (key <= KEYPAD_SUPPORT_MAX_NUMS) {
//        if (key < KEYPAD_SUPPORT_MIN_NUMS) {
//            tbl_lock_log_info("invalid input key: %d", key);
//            return;
//        }
        interactive_touch_panel_pressed(key, 200);//无独立背光

        if (tysl_app_mgt_data.cur_key_len < MAX_INPUT_KEY_COUNT) {
            tysl_app_mgt_data.cur_key_buf[tysl_app_mgt_data.cur_key_len++] = key;

            if (OPRT_OK == tbl_lock_pwd_quick_func_without_comfirm(tysl_app_mgt_data.cur_key_buf, tysl_app_mgt_data.cur_key_len)) {
                tbl_lock_pwd_reset_entry_pwd_temporary_cache();
                tbl_lock_pwd_matching_reset_match_state();
                return;
            }
        }
        tbl_lock_pwd_matching_update_match_state(key);

#if (TUYA_M2M_TEMPORARY_PWD_ENABLE)
        if (tysl_app_mgt_data.cur_key_len == 7) {
            /* pull temperory pwd */
            tbl_lock_log_info("pull temporary pwd");
//            tuya_m2m_pull_temporary_pwd();
        }
#endif
        return;
    }

    if (key == APP_KEY_OK) {
        INT32_T match_result;
        UINT32_T timestamp;
        UINT16_T pwd_sn;
#if (configUSE_DYNAMIC_PWD || configUSE_OFFLINE_PWD)
        UINT8_T algory_key_buf[16] = {0};
#endif
#if (configUSE_OFFLINE_PWD)
        UINT32_T input_pwd = 0;
        UINT16_T user_id;
        UINT8_T raw_offline_pwd[32] = {0}, raw_offline_pwd_size = 0;
        UINT8_T decrypt_key[16] = {'0'};
#endif

        if (tysl_app_mgt_data.cur_key_len == 0) {
            interactive_touch_panel_pressed(key, 200);
            return;
        }

        if (OPRT_OK == tbl_lock_pwd_quick_func_with_comfirm(tysl_app_mgt_data.cur_key_buf, tysl_app_mgt_data.cur_key_len)) {
            interactive_setting_success();
            tbl_lock_pwd_reset_entry_pwd_temporary_cache();
            tbl_lock_pwd_matching_reset_match_state();
            return;
        }

        match_result = tbl_lock_pwd_matching_get_match_result(&pwd_sn);

        if (match_result < 0) {
            match_result = pwd_matching_shifted_retry(tysl_app_mgt_data.cur_key_buf, tysl_app_mgt_data.cur_key_len, &pwd_sn);
        }

        tbl_lock_log_hexdump_info("pwd input finally:", tysl_app_mgt_data.cur_key_buf, tysl_app_mgt_data.cur_key_len);
        tbl_lock_log_info("pwd match [attr-> %d] [sn-> %d]", match_result, pwd_sn);

        tbl_lock_pwd_matching_reset_match_state();

        if (match_result >= 0) {
            // passwords match succsess
            tbl_lock_pwd_reset_entry_pwd_temporary_cache();
            tbl_lock_auth_success_open_doorlock_pending(AUTHENTICATION_TYPE_PWD, pwd_sn);
            return;
        }

#if (HOMEKEY_ACCESS_ENABLE)
        credential_info_store_t credential_info;
        if (tbl_homekey_credential_mgr_lookup_pincode(tysl_app_mgt_data.cur_key_buf, tysl_app_mgt_data.cur_key_len, &credential_info) == OPRT_OK) {
            BOOL_T result = TRUE;
            tbl_lock_log_info("pincode match success, user_index=0x%x", credential_info.info.user_index);

#if (DOORLOCK_FEATURE_SUPPORT_SCHEDULE)
            //!< pending schedule
            result = tbl_homekey_user_schedule_pending_effective(credential_info.info.user_index);
            tbl_lock_log_info("user shchedule pending result=%d", result);
#endif

            if (!result) {
                // user schedule is not matched.
                interactive_user_auth_failed();
            } else if (FALSE != tbl_lock_repeat_unlock_permission_pending()) {
                tuya_smartlock_operate_doorlock(TRUE, OPEN_LOCK_WITH_CLOSE, AUTHENTICATION_TYPE_PWD, 0);
                tbl_lock_push_auth_record_policy(0xFF, AUTHENTICATION_TYPE_PWD, 0);

                // sync pincode unlock operate event through matter network.
                lock_operation_event_t pincode_op_event = {
                    .op_type            = OP_TYPE_UNLOCK,
                    .op_src             = OP_SRC_KEYPAD,
                    .user_index         = credential_info.info.user_index,
                    .credential_nums    = 1,
                    .credential_type    = CREDENTIAL_TYPE_PIN,
                    .credential_index   = credential_info.info.credential_index,
                };
                tbl_matter_sync_doorlock_operate_event(&pincode_op_event);
            }

            tbl_lock_pwd_reset_entry_pwd_temporary_cache();
            return;
        } else {
            tbl_lock_log_info("homekey pincode match fail");
        }
#endif

#if (SUPPORT_ALGORITHM_PWD)
        if (tysl_app_mgt_data.lock_stu.bits1.lock_binding_stu != 0 && \
            tysl_app_mgt_data.local_reset_factory_stage != KEY_LONG_PRESSED && \
            tysl_app_mgt_data.local_setting_stu.stage == 0) {

            tal_rtc_time_get(&timestamp);

#if (TUYA_M2M_SUPPORT_MATTER && MATTER_OVER_THREAD_WITH_BLE_DUAL_MODE)
            tbl_lock_log_hexdump_info("algorithm key:", (UINT8_T *)&tuya_ble_current_para.sys_settings.login_key, LOGIN_KEY_LEN);
#endif

#if (configUSE_DYNAMIC_PWD)
            tbs_number_base_convert_array2array(tysl_app_mgt_data.cur_key_buf, tysl_app_mgt_data.cur_key_len, 8, algory_key_buf);
            tbl_lock_log_hexdump_info("dynamic pwd input finally:", algory_key_buf, 8);

            match_result = tbl_lock_dynamic_pwd_verify_token(\
                            tuya_ble_current_para.sys_settings.login_key, LOGIN_KEY_LEN, algory_key_buf, 8, timestamp);
            if (DYNAMIC_PWD_VERIFY_SUCCESS == match_result) {
                tbl_lock_log_info("dynamic pwd match success");
                tbl_lock_pwd_reset_entry_pwd_temporary_cache();

                if (FALSE != tbl_lock_repeat_unlock_permission_pending()) {
                    tuya_smartlock_operate_doorlock(TRUE, OPEN_LOCK_WITH_CLOSE, AUTHENTICATION_TYPE_DYNAMIC_PWD, 0);
                    tbl_lock_push_auth_record_policy(0xFF, AUTHENTICATION_TYPE_DYNAMIC_PWD, 0);
                }
                return;
            } else {
                tbl_lock_log_info("dynamic pwd match fail: %d", match_result);
            }
#endif

#if (configUSE_OFFLINE_PWD)
            memset(decrypt_key, '0', SIZEOF(decrypt_key));
            memcpy(&decrypt_key[10], tuya_ble_current_para.sys_settings.login_key, LOGIN_KEY_LEN);

            tbs_number_base_convert_array2array(tysl_app_mgt_data.cur_key_buf, tysl_app_mgt_data.cur_key_len, 10, algory_key_buf);
            tbl_lock_log_hexdump_info("offline pwd input finally:", algory_key_buf, 10);

            match_result = tbl_lock_verify_offline_pwd_token(\
                                decrypt_key, SIZEOF(decrypt_key), algory_key_buf, 10, timestamp, raw_offline_pwd, &raw_offline_pwd_size);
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
                tbl_lock_pwd_reset_entry_pwd_temporary_cache();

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

#if (TUYA_M2M_PWD_FUNCTION_ENABLE && !TUYA_BLE_FEATURE_EXT_MODULE_ENABLE)
            tbl_lock_log_hexdump_info("special pwd input finally:", tysl_app_mgt_data.cur_key_buf, tysl_app_mgt_data.cur_key_len);

            if (tysl_app_mgt_data.cur_key_len >= 8) {
                tuya_m2m_verify_algorithm_pwd_token(tysl_app_mgt_data.cur_key_buf,  tysl_app_mgt_data.cur_key_len);
                tbl_lock_pwd_reset_entry_pwd_temporary_cache();
                tbl_lock_ekeys_update_match_err_state(OPEN_LOCK_TYPE_PWD, match_result, pwd_sn); //after recieve pwd auth success, update match ok state
                return;
            }
#endif
        }
#endif // (SUPPORT_ALGORITHM_PWD)

        /* All password type verify failed */
        tbl_lock_ekeys_update_match_err_state(OPEN_LOCK_TYPE_PWD, match_result, pwd_sn);
        tbl_lock_pwd_reset_entry_pwd_temporary_cache();

        if (!tysl_app_mgt_data.lock_stu.bits1.pwd_locked) {
            interactive_user_auth_failed();
        } else {
            interactive_alarm_continue_retry_errs_locking(OPEN_LOCK_TYPE_PWD);
        }

#if (KEYPAD_SLEEP_POLICY_AUTH_FAILED || KEYPAD_SLEEP_POLICY_CONTINUE_INPUT_AND_AUTH_FAILED)
        tbl_lock_pwd_touch_panel_sleep_immediately();
#endif
    }
    return;
}

OPERATE_RET tbl_lock_pwd_touch_panel_sleep_immediately(VOID_T)
{
    tbl_lock_log_info("pwd touch panel sleep immediately");
    if (tysl_app_mgt_data.touch_panel_state != TOUCH_PANEL_STATE_SLEEP) {
        pwd_delay_sleep_timer_stop();
        tysl_app_mgt_data.lock_stu.bits1.pwd_unusable = 1; //avoid brake touch sleep progress
        tbl_lock_pwd_matching_free_password_data();

        smartlock_evt_param_t event = {
            .evt_class = SMARTLOCK_EVT_CLASS_PWD,
            .sub_evt = PWD_SUB_EVT_TOUCH_SLEEP,
        };
        tuya_smartlock_event_send(&event);
    }

    return OPRT_OK;
}

OPERATE_RET tbl_lock_pwd_touch_panel_wakeup_immediately(UINT32_T wakeup_period)
{
    pwd_delay_sleep_timer_stop();

    tysl_app_mgt_data.touch_panel_auto_sleep_period = wakeup_period;
    tbl_lock_pwd_delay_sleep_timer_reset(tysl_app_mgt_data.touch_panel_auto_sleep_period);

    if (tysl_app_mgt_data.touch_panel_state != TOUCH_PANEL_STATE_ACTIVE) {
        if (tbl_lock_pwd_matching_load_password_data() < 0) {
            tbl_lock_pwd_matching_free_password_data();
            global_err_log_info("load pwd data failed");
        }

        tysl_app_mgt_data.touch_panel_state = TOUCH_PANEL_STATE_ACTIVE;
        interactive_backlight_turn_on();
    }

    /* pwd menu & cache reset */
    pwd_menu_item_callback = pwd_menu_item_match_callback;
    tbl_lock_pwd_reset_entry_pwd_temporary_cache();

    /* reset locking & unusable state */
    tbl_lock_ekeys_independent_clear_locking_info(OPEN_LOCK_TYPE_PWD);

    /* touch chip exit sleep or fast scan mode */
    tdl_touch_ops.wakup();

    return OPRT_OK;
}

OPERATE_RET tbl_lock_pwd_comm_init(UINT16_T max_pwdsn, UINT8_T max_virtual_num, UINT8_T pwd_max_len)
{
    tbl_lock_import_pwd_matching_param(max_pwdsn, max_virtual_num, pwd_max_len);
    pwd_menu_item_callback = pwd_menu_item_match_callback;
    tbl_lock_pwd_create_pwd_related_timer();
    return OPRT_OK;
}

OPERATE_RET tbl_touch_send_msg_to_application(pwd_msg_t *pwd_msg)
{
    smartlock_evt_param_t event;

    event.evt_class = SMARTLOCK_EVT_CLASS_PWD;
    event.sub_evt = PWD_SUB_EVT_MSG;
    memcpy(&event.pwd_msg, pwd_msg, SIZEOF(pwd_msg_t));
    return tuya_smartlock_event_send(&event);
}

VOID_T tbl_lock_pwd_event_handler(smartlock_evt_param_t *event)
{
    smartlock_evt_param_t *pwd_evt = (smartlock_evt_param_t *)(event);

    if (pwd_evt->sub_evt == PWD_SUB_EVT_MSG) {
        tbl_lock_log_info("rcv key_val = [%d], long press:%d", pwd_evt->pwd_msg.key_val, pwd_evt->pwd_msg.key_action);

        /* PCBA产测: 触摸按键上报 + 测试模式下拦截密码验证 */
        extern BOOL_T pcba_test_is_active(VOID_T);
        if (pcba_test_is_active()) {
            extern BOOL_T pcba_test_touch_key_match(UINT8_T key_val);
            if (pcba_test_touch_key_match((UINT8_T)pwd_evt->pwd_msg.key_val)) {
                /* 按对当前期望按键: 保留键盘灯和按键音 */
                interactive_backlight_turn_on();
                interactive_touch_panel_pressed(pwd_evt->pwd_msg.key_val, 200);
            }else{
                interactive_backlight_turn_off();
            }
            return;  /* 测试模式: 不做密码验证, 直接拦截 */
        }

#if (KEYPAD_SUPPORT_LONG_PRESS)
        if (pwd_evt->pwd_msg.key_action) {  //touch key long press
            if (pwd_evt->pwd_msg.key_val == TOUCH_KEY_CANCEL) {
                tbl_lock_log_info("Lock by long-pressing the * key");
                //tbl_lock_close_lock_immediately();
                tbl_lock_record_push_closelock_record(CLOSE_LOCK_TYPE_BLE_PARTS, 0xFF);
                tuya_smartlock_operate_doorlock(TRUE, CLOSE_LOCK_KEEP, AUTHENTICATION_TYPE_BTKEY, 0);
                tbl_lock_pwd_touch_panel_sleep_immediately();
                //to do add record
                return;
            }
        }
#endif

#if (configSUPPORT_GUARD_MODE)
        /* process home guard key logic */
        if (pwd_evt->pwd_msg.key_val == APP_KEY_GUARD) { //&& pwd_evt->pwd_msg.key_action == 1
            tbl_lock_settings_guard_mode(TRUE, TRUE);
            return;
        }
#endif

        if (pwd_evt->pwd_msg.key_val == TOUCH_KEY_DBELL) {
            tbl_lock_doorbell_call_handler();
            return;
        }

        if (tysl_app_mgt_data.lock_stu.bits1.pwd_unusable || tysl_app_mgt_data.lock_stu.bits1.ekeys_unusable) {
            tbl_lock_log_info("pwd_unusable:%d, ekeys_unusable:%d", tysl_app_mgt_data.lock_stu.bits1.pwd_unusable, \
                                tysl_app_mgt_data.lock_stu.bits1.ekeys_unusable);

            //Doorbell aways effective
#if (KEYPAD_SUPPORT_MULTIPLEX_DOORBELL == 1)
            if (pwd_evt->pwd_msg.key_val == KEYPAD_MULTIPLEX_DOORBELL_KEYNUM)
                tbl_lock_doorbell_call_handler();
#endif
            return;
        }

        // if (MANUAL_LOCKED_KEYNUM_ANY || pwd_evt->pwd_msg.key_val == MANUAL_LOCKED_KEYNUM) {//手动关锁
        //     if (OPRT_OK != tbl_lock_already_unlock_pending_handler(OPEN_LOCK_TYPE_PWD)) {
        //         return;
        //     }
        // }

        if (tysl_app_mgt_data.lock_stu.bits1.pwd_locked || tysl_app_mgt_data.lock_stu.bits1.ekeys_locked) {
            tbl_lock_log_info("pwd locked");
            interactive_alarm_continue_retry_errs_locking(OPEN_LOCK_TYPE_PWD);
            return;
        }

#if (RESET_FACTORY_AUTH_ADMIN_EKEYS == 0)
        if (tysl_app_mgt_data.local_reset_factory_stage == KEY_LONG_PRESSED) {
            if (pwd_evt->pwd_msg.key_val == TOUCH_KEY_CANCEL) {
                tbl_lock_send_reset_factory_failed_event();

            } else if (pwd_evt->pwd_msg.key_val == TOUCH_KEY_OK) {
                tbl_lock_log_info("directly press key_ok to reset factory");
                tbl_lock_pwd_touch_panel_sleep_immediately();

                tbl_lock_send_local_reset_factory_event();
            } else {
                global_err_log_info("invalid key press, file:%s, line:%d", __FILE__, __LINE__);
            }
            return;
        }
#endif

#if (configSUPPORT_DIGITAL_MENU)
        /*  continue press *#, notify verify admin into menu*/
        if (tysl_app_mgt_data.last_key_pressed_value == TOUCH_KEY_CANCEL && pwd_evt->pwd_msg.key_val == TOUCH_KEY_OK) {
            smartlock_evt_param_t event;

            event.evt_class = SMARTLOCK_EVT_CLASS_PWD;
            event.sub_evt = PWD_SUB_EVT_LOCAL_SETTING_ENTRY;
            tuya_smartlock_event_send(&event);
            return;
        }
#endif

        if (tysl_app_mgt_data.touch_panel_state == TOUCH_PANEL_STATE_SLEEP) {
#if (KEYPAD_SUPPORT_MULTIPLEX_DOORBELL == 1)
            if (pwd_evt->pwd_msg.key_val == KEYPAD_MULTIPLEX_DOORBELL_KEYNUM) {
                tbl_lock_doorbell_call_handler();
                return;
            }
#endif

            if (tbl_lock_pwd_matching_load_password_data() < 0) {
                tbl_lock_pwd_matching_free_password_data();
                return;
            }

            tysl_app_mgt_data.cancel_key_pressed_nums = 0;

            tysl_app_mgt_data.touch_panel_state = TOUCH_PANEL_STATE_ACTIVE;
            tbl_lock_pwd_delay_sleep_timer_reset(tysl_app_mgt_data.touch_panel_auto_sleep_period);

            /* touch chip exit sleep or fast scan mode */
            tdl_touch_ops.wakup();
            tbl_lock_log_info("pwd touch wakeup");

#if (configCOMBINE_AUTH_ENABLE)
            /* doorlock wakup. combine auth interactive */
            if (tysl_app_mgt_data.combine_auth.mode_type != COMBINE_AUTH_NULL)
                interactive_turn_on_combine_auth_led();
#endif

            /* doorlock wakup. low power reminder interactive */
            tbl_lock_vbat_lowpower_led_indicate();

            interactive_backlight_turn_on();

#if (KEYPAD_WAKEUP_INDEPENDENT)
            return;
#endif
        }
        tbl_lock_pwd_delay_sleep_timer_reset(tysl_app_mgt_data.touch_panel_auto_sleep_period);

        if (pwd_menu_item_callback && (pwd_evt->pwd_msg.key_val != APP_KEY_NONE)) {
            pwd_menu_item_callback(pwd_evt->pwd_msg.key_val);
            tysl_app_mgt_data.last_key_pressed_value = pwd_evt->pwd_msg.key_val;
        }
    } else if (pwd_evt->sub_evt == PWD_SUB_EVT_TOUCH_SLEEP) {
        tbl_lock_log_info("pwd touch sleep");

        if (tysl_app_mgt_data.pwd_add_cur_stu == PWD_WORK_MODE_ADD) { //pwd add progress do not let touch panel into sleep
            tysl_app_mgt_data.lock_stu.bits1.pwd_unusable = 0;
            return;
        }

        /* exit local reset factory mode */
        if (tysl_app_mgt_data.local_reset_factory_stage == KEY_LONG_PRESSED || \
            tysl_app_mgt_data.local_reset_factory_stage == ADMIN_PERMIT_RETRY_ERRS) {

            tysl_app_mgt_data.local_reset_factory_retry_errs = 0;
            tbl_lock_send_reset_factory_failed_event();
        }

#if (configSUPPORT_DIGITAL_MENU)
        /* exit local func code setting mode */
        if (tysl_app_mgt_data.local_setting_stu.stage != LOCAL_SETTING_STAGE_IDLE) {
            tysl_app_mgt_data.local_setting_stu.stage = LOCAL_SETTING_STAGE_IDLE;
        }
#endif

        if (tysl_app_mgt_data.touch_panel_state != TOUCH_PANEL_STATE_SLEEP) {
            tysl_app_mgt_data.touch_panel_state = TOUCH_PANEL_STATE_SLEEP;

            pwd_menu_item_callback = pwd_menu_item_match_callback;
            tbl_lock_pwd_reset_entry_pwd_temporary_cache();
            tbl_lock_pwd_matching_free_password_data();

#if (!KEYPAD_SUPPORT_LONG_PRESS)
            /* touch chip exit sleep or fast scan mode */
            tdl_touch_ops.sleep();
#endif
            interactive_backlight_turn_off();
        }
        tysl_app_mgt_data.cancel_key_pressed_nums = 0;
        tysl_app_mgt_data.last_key_pressed_value = APP_KEY_NONE;
        tysl_app_mgt_data.lock_stu.bits1.pwd_unusable = FALSE;
        tysl_app_mgt_data.touch_panel_auto_sleep_period = KEYPAD_TOUCH_AUTO_SLEEP_PEROID;
#if (configSUPPORT_DIGITAL_MENU)
    } else if (pwd_evt->sub_evt == PWD_SUB_EVT_LOCAL_SETTING_ENTRY) {
        tbl_lock_log_info("please verify admin user to enter menu");

        tysl_app_mgt_data.local_setting_stu.stage = LOCAL_SETTING_STAGE_ENTRY;

        /* touch panel wakeup */
        tbl_lock_pwd_touch_panel_wakeup_immediately(30000);

        tysl_app_mgt_data.lock_stu.bits1.fp_unusable = TRUE;
        tysl_app_mgt_data.lock_stu.bits1.nfc_unusable = TRUE;

#if (LOCAL_SETTING_SUPPORT_AUTH_ADMIN_FP)
        tysl_app_mgt_data.lock_stu.bits1.fp_unusable = FALSE;                /* others open lock type unusable */
#endif

#if (LOCAL_SETTING_SUPPORT_AUTH_ADMIN_NFC)
        tysl_app_mgt_data.lock_stu.bits1.nfc_unusable = FALSE;
#endif
        interactive_local_lock_setting_start();
#endif
    } else {
        tbl_lock_log_info("unknow pwd sub evt");
    }
}

#endif // configUSE_PWD_MODULE

