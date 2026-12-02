/**
 * @file custom_app_menu_page.c
 * @brief This is custom_app_menu_page file
 * @version 1.0
 * @date 2021-09-10
 *
 * @copyright Copyright 2021-2023 Tuya Inc. All Rights Reserved.
 *
 */

#include "tuya_smartlock_config.h"

#if (configUSE_PWD_MODULE && configSUPPORT_DIGITAL_MENU)
#include "tbl_lock_include.h"
#include "custom_app_menu_port.h"

/***********************************************************************
 ********************* constant ( macro and enum ) *********************
 **********************************************************************/
#if (configPDL_SIMULATOR_ENABLE)
#define MENU_SIMULATOR_INFO(...)              tfm_lock_simulator_sync_vital_information(__VA_ARGS__)
#else
#define MENU_SIMULATOR_INFO(...)
#endif

/***********************************************************************
 ********************* struct ******************************************
 **********************************************************************/


/***********************************************************************
 ********************* variable ****************************************
 **********************************************************************/
#if (configCOMBINE_AUTH_ENABLE)
STATIC UINT8_T combine_auth_voice_mapping[4] = {SOUND_IDLE_NULL, SOUND_COMBINE_NEED_PWD, SOUND_COMBINE_NEED_FP, SOUND_COMBINE_NEED_NFC};
#endif
STATIC UINT8_T cancel_key_continue_stu = 1;

/***********************************************************************
 ********************* function ****************************************
 **********************************************************************/
VOID_T page_local_add_ekeys(VOID_T* menu_run_info)
{
    menu_run_info_t* menu_run_infos = (menu_run_info_t*) menu_run_info;

    if (menu_run_infos->set_start_stu == 0) {
        menu_run_infos->set_start_stu = 1;
        app_lock_log_info("%s", __FUNCTION__);
        UINT8_T admin_stu = 0;
        UINT8_T admin_count = tbl_lock_ekeys_get_enrolled_admin_count();

        if (admin_count == 0) {
            MENU_SIMULATOR_INFO("enroll admin pwd");
            admin_stu = 1;
            tbl_lock_pwd_local_add_pwd(admin_stu);             // only enroll admin pwd when admin count = 0
        } else {
            if (menu_run_infos->cursor_menu->target_id == MENU_ID_ADD_ADMIN_USER) {
                MENU_SIMULATOR_INFO("enroll admin ekey");
                admin_stu = 1;
            } else { // if (menu_run_infos->cursor_menu->target_id == MENU_ID_ADD_NORMAL_USER)
                MENU_SIMULATOR_INFO("enroll normal ekey");
                admin_stu = 0;
            }

            /* TODO... add supported ekeys type*/
            tbl_lock_pwd_local_add_pwd(admin_stu);
            tbl_lock_nfc_local_add_card(admin_stu, 30000);
            tbl_lock_fp_local_add_fp(admin_stu, 30000);
        }

        interactive_broadcase_current_menu_msg(SOUND_OPERATE_SUCCESS, 1);
        if (admin_stu != 0 && admin_count == 0) {
            interactive_broadcase_current_menu_msg(SOUND_ADD_ADMIN_PWD_PLEASE, 0);
        } else {
            interactive_broadcase_current_menu_msg(SOUND_ADD_FP_PWD_CARD, 0);
        }

        tbs_menu_exit_menu_timer_reset(MENU_EXIT_DEFAULT_DURATION * 3);
        return;
    }

    if (menu_run_infos->key_code == KEYCODE_MENU_CANCEL) {
        if (cancel_key_continue_stu == 0) {  //twice input cancel key will exit current menu
            cancel_key_continue_stu = 1;
        } else {
            app_lock_log_info("input cancel key");
            //out of set page derectly, reback to previous list page
            tbl_lock_ekeys_cancel_local_addition_ekeys();
            if (menu_run_infos->quick_set_stu) {
                tbs_menu_exit_menu(TRUE);
            } else {
                tbs_menu_return_previous_menu(menu_run_infos);
            }
            return;
        }
    } else {
        app_lock_log_info("input normal key: %d", menu_run_infos->key_code);
        cancel_key_continue_stu = 0;
    }

    pwd_menu_item_local_add_pwd_cb(menu_run_infos->key_code);
}

VOID_T page_delete_open_type_by_number(VOID_T* menu_run_info)
{
    STATIC UINT16_T temp_del_num = 0;
    menu_run_info_t* menu_run_infos = (menu_run_info_t*) menu_run_info;

    if (menu_run_infos->set_start_stu == 0) {
        app_lock_log_info("delete ekeys by number");
        menu_run_infos->set_start_stu = 1;
        temp_del_num = 0;

        interactive_broadcase_current_menu_msg(SOUND_OPERATE_SUCCESS, 1);
        interactive_broadcase_current_menu_msg(SOUND_DELETE_BY_NUMBER, 0);
        interactive_broadcase_current_menu_msg(SOUND_PLEASE_INPUT_NUMBER, 0);
        interactive_broadcase_current_menu_msg(SOUND_PRESS_KEY_COMFIRM, 0);
        return;
    }

    if (menu_run_infos->key_code <= KEYCODE_MENU_NUM_9) {
        interactive_broadcase_current_menu_msg(SOUND_KEY_PRESS, 1);
        temp_del_num = temp_del_num*10 + menu_run_infos->key_code;
        app_lock_log_info("temp_del_num: %d", temp_del_num);
    } else if (menu_run_infos->key_code == KEYCODE_MENU_OK) {
        app_lock_log_info("delete sn :%d", temp_del_num);
        ENUM_OPEN_LOCK_EKEYS_TYPE ekey_type = OPEN_LOCK_TYPE_NONE;

        if (menu_run_infos->node_id == MENU_LIST_ID_DELETE_FP_BY_NUMBER) {
            ekey_type = OPEN_LOCK_TYPE_FP;
        } else if (menu_run_infos->node_id == MENU_LIST_ID_DELETE_CARD_BY_NUMBER) {
            ekey_type = OPEN_LOCK_TYPE_NFC;
        } else if (menu_run_infos->node_id == MENU_LIST_ID_DELETE_PWD_BY_NUMBER) {
            ekey_type = OPEN_LOCK_TYPE_PWD;
        } else {
            app_lock_log_info("invalid node_id: 0x%x", menu_run_infos->node_id);
            temp_del_num = 0;
            return;
        }
        app_lock_log_info("menu del specified ekey, type: %d[1:pwd 2:card 3:fp], sn: %d", ekey_type, temp_del_num);

        temp_del_num = tbl_lock_ekeys_cal_store_sn_by_index(ekey_type, temp_del_num);
        ENUM_DEL_EKEYS_RET ret = tbl_lock_ekeys_del_specified_ekey(temp_del_num, TRUE);

        if (ret == RET_REFUSE_UNIQUE_ADMIN) {
            app_lock_log_info("refuse to delete the unique admin user");

            interactive_broadcase_current_menu_msg(SOUND_OPERATE_SUCCESS, 1);
            interactive_broadcase_current_menu_msg(SOUND_CANT_DEL_UNIQUE_ADMIN_USER, 0);
        } else if (ret == RET_NOT_EXIST) {
            app_lock_log_info("the ekeyid is not enroll");

            interactive_broadcase_current_menu_msg(SOUND_OPERATE_SUCCESS, 1);
            interactive_broadcase_current_menu_msg(SOUND_CURRENT_USER_NOT_EXIST, 0);
        } else { //RET_SUCCESS
            temp_del_num =  tbl_lock_ekeys_cal_index_by_store_sn(ekey_type, temp_del_num);
            interactive_comn_delete_one_ekey_success(temp_del_num, ekey_type);
        }
        temp_del_num = 0;
        tbs_menu_esc_current_menu(MENU_RETURN_PRE);
    } else if (menu_run_infos->key_code == KEYCODE_MENU_CANCEL) {
        menu_run_infos->set_start_stu = 0;
        temp_del_num = 0;

        tbs_menu_return_previous_menu(menu_run_infos);
    } else {
        app_lock_log_info("invalid key");
    }
}

VOID_T page_delete_open_type_by_identify(VOID_T* menu_run_info)
{
    menu_run_info_t* menu_run_infos = (menu_run_info_t*) menu_run_info;

    if (menu_run_infos->set_start_stu == 0) {
        app_lock_log_info("delete open lock type by identify");
        menu_run_infos->set_start_stu = 1;

        interactive_broadcase_current_menu_msg(SOUND_OPERATE_SUCCESS, 1);
        interactive_broadcase_current_menu_msg(SOUND_DELETE_BY_IDENTIFY, 0);

        tysl_app_mgt_data.local_setting_stu.identify_del_stu = 1;
        tysl_app_mgt_data.local_setting_stu.set_fp_stu = 1;
        tysl_app_mgt_data.local_setting_stu.set_nfc_stu = 1;
        return;
    }

    if (menu_run_infos->key_code == KEYCODE_MENU_CANCEL) {
        interactive_broadcase_current_menu_msg(SOUND_FAILED_COMMON, 1);

        tbs_menu_return_previous_menu(menu_run_infos);
    }

    if (menu_run_infos->key_code == KEYCODE_MENU_CANCEL) {
        if (cancel_key_continue_stu == 0) {  //twice input cancel key will exit current menu
            cancel_key_continue_stu = 1;
        } else {
            app_lock_log_info("input cancel key");
            //out of set page derectly, reback to previous list page
            tbl_lock_ekeys_cancel_local_addition_ekeys();
            if (menu_run_infos->quick_set_stu) {
                tbs_menu_exit_menu(TRUE);
            } else {
                tbs_menu_return_previous_menu(menu_run_infos);
            }
            return;
        }
    } else {
        app_lock_log_info("input normal key: %d", menu_run_infos->key_code);
        cancel_key_continue_stu = 0;
    }

    pwd_menu_item_match_callback(menu_run_infos->key_code);
}

#if 0
VOID_T page_set_transform_direction(VOID_T* menu_run_info)
{
    menu_run_info_t* menu_run_infos = (menu_run_info_t*) menu_run_info;
    if (menu_run_infos->set_start_stu == 0) {
        app_lock_log_info("page_set_transform_direction");

        menu_run_infos->set_start_stu = 1;

        tbl_lock_settings_door_direct(SWITCH_DIRECT);

        interactive_broadcase_current_menu_msg(SOUND_OPERATE_SUCCESS, 1);
        interactive_broadcase_current_menu_msg(SOUND_SETTING_SUCCESS_VOICE, 0);
        tbs_menu_esc_current_menu(MENU_RETURN_PRE);
        return;
    }

    if (menu_run_infos->key_code == KEYCODE_MENU_CANCEL) {
        tbs_menu_return_previous_menu(menu_run_infos);
    }
}
#endif

VOID_T page_set_open_keep_on(VOID_T* menu_run_info)
{
    menu_run_info_t* menu_run_infos = (menu_run_info_t*) menu_run_info;
    if (menu_run_infos->set_start_stu == 0) {
        app_lock_log_info("page_set_open_keep_on");

        menu_run_infos->set_start_stu = 1;

        tbl_lock_settings_keep_open_mode(TRUE);

        interactive_broadcase_current_menu_msg(SOUND_OPERATE_SUCCESS, 1);
        interactive_broadcase_current_menu_msg(SOUND_SETTING_SUCCESS_VOICE, 0);
        tbs_menu_esc_current_menu(MENU_RETURN_PRE);
        return;
    }

    if (menu_run_infos->key_code == KEYCODE_MENU_CANCEL) {
        tbs_menu_return_previous_menu(menu_run_infos);
    }
}

VOID_T page_set_close_keep_on(VOID_T* menu_run_info)
{
    menu_run_info_t* menu_run_infos = (menu_run_info_t*) menu_run_info;
    if (menu_run_infos->set_start_stu == 0) {
        app_lock_log_info("page_set_close_keep_on");

        menu_run_infos->set_start_stu = 1;

        tbl_lock_settings_keep_open_mode(FALSE);

        interactive_broadcase_current_menu_msg(SOUND_OPERATE_SUCCESS, 1);
        interactive_broadcase_current_menu_msg(SOUND_SETTING_SUCCESS_VOICE, 0);
        tbs_menu_esc_current_menu(MENU_RETURN_PRE);
        return;
    }

    if (menu_run_infos->key_code == KEYCODE_MENU_CANCEL) {
        tbs_menu_return_previous_menu(menu_run_infos);
    }
}

VOID_T page_set_volume(VOID_T* menu_run_info)
{
    menu_run_info_t* menu_run_infos = (menu_run_info_t*) menu_run_info;
    if (menu_run_infos->set_start_stu == 0) {
        app_lock_log_info("page_set_volume:");

        menu_run_infos->set_start_stu = 1;
        tysl_app_mgt_data.local_setting_stu.temp_low_volume = 0;

        switch (menu_run_infos->node_id) {
            case MENU_LIST_ID_SET_VOLUME_HIGH:
                app_lock_log_info("high");
                tbl_lock_settings_set_volume(HIGH_VOLUME);
                break;

            case MENU_LIST_ID_SET_VOLUME_MEDIUM:
                app_lock_log_info("medium");
                tbl_lock_settings_set_volume(MIDDLE_VOLUME);
                break;

            case MENU_LIST_ID_SET_VOLUME_LOW:
                app_lock_log_info("low");
                tysl_app_mgt_data.audio_volume = MUTE_VOLUME;   //fix mute mode set low volume fail bug
                tbl_lock_settings_set_volume(LOW_VOLUME);
                break;

            case MENU_LIST_ID_SET_VOLUME_MUTE:
                app_lock_log_info("mute");
                tbl_lock_settings_set_volume(MUTE_VOLUME);

                tysl_app_mgt_data.local_setting_stu.temp_low_volume = 1; //静音模式下，菜单仍使用低音量播放
                tysl_app_mgt_data.audio_volume = LOW_VOLUME;

#if (configUSE_VOICE_MODULE)
                tdl_voice_ops.setting_volume(LOW_VOLUME);
#endif
                break;

            default:
                interactive_broadcase_current_menu_msg(SOUND_FAILED_VOICE, 1);
                tbs_menu_esc_current_menu(MENU_RETURN_PRE);
                return;
        }

        interactive_broadcase_current_menu_msg(SOUND_OPERATE_SUCCESS, 1);
        interactive_broadcase_current_menu_msg(SOUND_SETTING_SUCCESS_VOICE, 0);
        tbs_menu_esc_current_menu(MENU_RETURN_PRE);
        return;
    }

    if (menu_run_infos->key_code == KEYCODE_MENU_CANCEL) {
        tbs_menu_return_previous_menu(menu_run_infos);
    }
}

VOID_T page_set_language(VOID_T* menu_run_info)
{
    menu_run_info_t* menu_run_infos = (menu_run_info_t*) menu_run_info;
    if (menu_run_infos->set_start_stu == 0) {
        app_lock_log_info("page_set_language");

        menu_run_infos->set_start_stu = 1;
        switch (menu_run_infos->node_id) {
            case MENU_LIST_ID_SET_LANGUAGE_CHN:
                app_lock_log_info("chinese");
                tbl_lock_settings_set_language(LANGUAGE_CHINESE);
                break;

            case MENU_LIST_ID_SET_LANGUAGE_ENG:
                app_lock_log_info("english");
                tbl_lock_settings_set_language(LANGUAGE_ENGLISH);
                break;

            default:
                interactive_broadcase_current_menu_msg(SOUND_FAILED_VOICE, 1);
                tbs_menu_esc_current_menu(MENU_RETURN_PRE);
                return;
        }

        interactive_broadcase_current_menu_msg(SOUND_OPERATE_SUCCESS, 1);
        interactive_broadcase_current_menu_msg(SOUND_SETTING_SUCCESS_VOICE, 0);
        tbs_menu_esc_current_menu(MENU_RETURN_PRE);
        return;
    }

    if (menu_run_infos->key_code == KEYCODE_MENU_CANCEL) {
        tbs_menu_return_previous_menu(menu_run_infos);
    }
}

VOID_T page_set_verify_mode(VOID_T* menu_run_info)
{
#if (configCOMBINE_AUTH_ENABLE)
    menu_run_info_t* menu_run_infos = (menu_run_info_t*) menu_run_info;
    ENUM_COMBINE_AUTH_STATE combine_reval;
    if (menu_run_infos->set_start_stu == 0) {
        app_lock_log_info("page_set_verify_mode, node id: 0x%x", menu_run_infos->node_id);

        menu_run_infos->set_start_stu = 1;
        switch (menu_run_infos->node_id) {
            case MENU_LIST_ID_COMBINE_AUTH_MODE_OFF:
                app_lock_log_info("normal auth mode");
                tbl_lock_settings_combine_auth_type(COMBINE_AUTH_NULL);
                tbl_lock_dp_object_force_report(TRUE, TUYA_DP_SETTING_COMBINE_AUTH_TYPE, DT_ENUM, &tysl_app_mgt_data.combine_auth.mode_type, 1);
            break;

            case MENU_LIST_ID_COMBINE_AUTH_MODE_FP_PWD:
                app_lock_log_info("combine auth mode fp and pwd");
                combine_reval = tbl_lock_combine_auth_check_ekeys_whether_available(COMBINE_AUTH_FP_PWD);
                if (COMBINE_SUCCESS == combine_reval) {
                    tbl_lock_settings_combine_auth_type(COMBINE_AUTH_FP_PWD);
                    tbl_lock_dp_object_force_report(TRUE, TUYA_DP_SETTING_COMBINE_AUTH_TYPE, DT_ENUM, &tysl_app_mgt_data.combine_auth.mode_type, 1);
                } else {

                    if (combine_reval == COMBINE_NEED_PWD) {

                    } else if (combine_reval == COMBINE_NEED_FP) {

                    } else if (combine_reval == COMBINE_NEED_NFC) {

                    }

                    interactive_broadcase_current_menu_msg(SOUND_FAILED_VOICE, 1);
                    interactive_broadcase_current_menu_msg(combine_auth_voice_mapping[combine_reval], 0);
                    tbs_menu_esc_current_menu(MENU_RETURN_PRE);
                    return;
                }
            break;

            case MENU_LIST_ID_COMBINE_AUTH_MODE_FP_NFC:
                app_lock_log_info("combine auth mode fp and nfc");
                combine_reval = tbl_lock_combine_auth_check_ekeys_whether_available(COMBINE_AUTH_FP_NFC);
                if (COMBINE_SUCCESS == combine_reval) {
                    tbl_lock_settings_combine_auth_type(COMBINE_AUTH_FP_NFC);
                    tbl_lock_dp_object_force_report(TRUE, TUYA_DP_SETTING_COMBINE_AUTH_TYPE, DT_ENUM, &tysl_app_mgt_data.combine_auth.mode_type, 1);
                } else {

                    if (combine_reval == COMBINE_NEED_PWD) {

                    } else if (combine_reval == COMBINE_NEED_FP) {

                    } else if (combine_reval == COMBINE_NEED_NFC) {

                    }
                    interactive_broadcase_current_menu_msg(SOUND_FAILED_VOICE, 1);
                    interactive_broadcase_current_menu_msg(combine_auth_voice_mapping[combine_reval], 0);
                    tbs_menu_esc_current_menu(MENU_RETURN_PRE);
                    return;
                }
            break;

            case MENU_LIST_ID_COMBINE_AUTH_MODE_PWD_NFC:
                app_lock_log_info("combine auth mode pwd and nfc");
                combine_reval = tbl_lock_combine_auth_check_ekeys_whether_available(COMBINE_AUTH_PWD_NFC);
                if (COMBINE_SUCCESS == combine_reval) {
                    tbl_lock_settings_combine_auth_type(COMBINE_AUTH_PWD_NFC);
                    tbl_lock_dp_object_force_report(TRUE, TUYA_DP_SETTING_COMBINE_AUTH_TYPE, DT_ENUM, &tysl_app_mgt_data.combine_auth.mode_type, 1);
                } else {

                    if (combine_reval == COMBINE_NEED_PWD) {

                    } else if (combine_reval == COMBINE_NEED_FP) {

                    } else if (combine_reval == COMBINE_NEED_NFC) {

                    }
                    interactive_broadcase_current_menu_msg(SOUND_FAILED_VOICE, 1);
                    interactive_broadcase_current_menu_msg(combine_auth_voice_mapping[combine_reval], 0);
                    tbs_menu_esc_current_menu(MENU_RETURN_PRE);
                    return;
                }
            break;

            default:
                interactive_broadcase_current_menu_msg(SOUND_FAILED_VOICE, 1);
                interactive_broadcase_current_menu_msg(SOUND_PRESS_KEY_CANCEL, 0);
                return;
        }

        interactive_broadcase_current_menu_msg(SOUND_OPERATE_SUCCESS, 1);
        interactive_broadcase_current_menu_msg(SOUND_SETTING_SUCCESS_VOICE, 0);
        tbs_menu_esc_current_menu(MENU_RETURN_PRE);
        return;
    }

    if (menu_run_infos->key_code == KEYCODE_MENU_CANCEL) {

        tbs_menu_return_previous_menu(menu_run_infos);
    }
#endif
}

VOID_T page_set_tamper_alarm(VOID_T* menu_run_info)
{
    menu_run_info_t* menu_run_infos = (menu_run_info_t*) menu_run_info;
    if (menu_run_infos->set_start_stu == 0) {

        app_lock_log_info("page_set_tamper_alarm");
        menu_run_infos->set_start_stu = 1;

        if (menu_run_infos->cursor_menu->target_id == MENU_ID_TAMPER_ALARM_ON) {
            tbl_lock_settings_tamper_alarm_mode(TRUE);
        } else if (menu_run_infos->cursor_menu->target_id == MENU_ID_TAMPER_ALARM_OFF) {
            tbl_lock_settings_tamper_alarm_mode(FALSE);
        }

        interactive_broadcase_current_menu_msg(SOUND_OPERATE_SUCCESS, 1);
        interactive_broadcase_current_menu_msg(SOUND_SETTING_SUCCESS_VOICE, 0);
        tbs_menu_esc_current_menu(MENU_RETURN_PRE);
        return;
    }

    if (menu_run_infos->key_code == KEYCODE_MENU_CANCEL) {
        tbs_menu_return_previous_menu(menu_run_infos);
    }
}

VOID_T page_device_reset_factory(VOID_T* menu_run_info)
{
    menu_run_info_t* menu_run_infos = (menu_run_info_t*) menu_run_info;
    if (menu_run_infos->set_start_stu == 0) {
        app_lock_log_info("page_device_reset_factory");
        menu_run_infos->set_start_stu = 1;

        if (menu_run_infos->quick_set_stu) {
            interactive_backlight_turn_on();
        }

        interactive_broadcase_current_menu_msg(SOUND_OPERATE_SUCCESS, 1);
        interactive_broadcase_current_menu_msg(SOUND_RESET_FACTORY_SETTING, 0);
        interactive_broadcase_current_menu_msg(SOUND_PRESS_KEY_COMFIRM, 0);
        interactive_broadcase_current_menu_msg(SOUND_PRESS_KEY_CANCEL, 0);
        return;
    }

    if (menu_run_infos->key_code == KEYCODE_MENU_CANCEL) {
        tbs_menu_return_previous_menu(menu_run_infos);
    } else if (menu_run_infos->key_code == KEYCODE_MENU_OK) {
        tbl_lock_pwd_touch_panel_sleep_immediately();
        tbl_lock_send_local_reset_factory_event();
    }
}

VOID_T page_device_pair_network(VOID_T* menu_run_info)
{
    UINT32_T binding_time_period;

    menu_run_info_t* menu_run_infos = (menu_run_info_t*) menu_run_info;
    if (menu_run_infos->set_start_stu == 0) {
        app_lock_log_info("page_device_pair_network");

        menu_run_infos->set_start_stu = 1;
        interactive_broadcase_current_menu_msg(SOUND_OPERATE_SUCCESS, 1);
        interactive_broadcase_current_menu_msg(SOUND_NETWORK_PAIR, 0);
        interactive_broadcase_current_menu_msg(SOUND_PRESS_KEY_CANCEL, 0);
        if (0 != tbl_lock_trigger_enter_binding_network_status()) {
            tbs_menu_esc_current_menu(MENU_RETURN_PRE);
            return;
        }

#if (configUSE_BLE_MODULE)
        binding_time_period = TUYA_APP_BINDING_TIMEOUT_PERIOD + 2000;
#elif (configUSE_M2M_MODULE)
        binding_time_period = TUYA_APP_BINDING_TIMEOUT_PERIOD + 2000;
#else
        binding_time_period = 3*60000;
#endif

        tbl_lock_pwd_delay_sleep_timer_reset(binding_time_period);
        tbs_menu_exit_menu_timer_reset(binding_time_period);
        return;
    }

    if (menu_run_infos->key_code == KEYCODE_MENU_CANCEL) {
        smartlock_evt_param_t post_evt;
        post_evt.evt_class = SMARTLOCK_EVT_CLASS_COMMON;
        post_evt.sub_evt = COMMON_SUB_EVT_BINDING_STOP;
        tuya_smartlock_event_send(&post_evt);

        tbs_menu_return_previous_menu(menu_run_infos);
    }
}

#endif // (configUSE_PWD_MODULE && configSUPPORT_DIGITAL_MENU)

