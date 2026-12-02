/**
 * @file tbl_lock_settings.c
 * @brief This is tbl_lock_settings file
 * @version 1.0
 * @date 2021-09-10
 *
 * @copyright Copyright 2021-2023 Tuya Inc. All Rights Reserved.
 *
 */

#include "tbl_lock_settings.h"
#include "tbl_lock_include.h"
#include "tbl_lock_storage.h"
#include "tbl_lock_interactive.h"
#include "tbl_lock_comm.h"
#include "tbl_lock_record_mgr.h"
#include "tbl_lock_dp_report.h"
#include "tbl_lock_operate_lock.h"
#if (TUYA_BLE_FILE_ENABLE)
#include "tbl_lock_voice_file.h"
#endif
#if (configSUPPORT_BLE_IBEACON)
#include "tbl_lock_ble_ibeacon.h"
#endif
#if (configLOCK_SPLIT_FORM_LOCK && SPLIT_CONTROL_VIA_77AA)
#include "tbl_lock_inboard_api.h"
#endif
#if (configLOCK_SPLIT_FORM_LOCK && SPLIT_CONTROL_VIA_PASSTHROUGH)
#include "tbl_lock_split_ctrl_include.h"
#endif

/***********************************************************************
 ********************* constant ( macro and enum ) *********************
 **********************************************************************/
#define tbl_setting_log_info(...)       tbl_lock_log_info(__VA_ARGS__)
#define tbl_setting_log_err(...)        tbl_lock_log_info(__VA_ARGS__)

/***********************************************************************
 ********************* struct ******************************************
 **********************************************************************/


/***********************************************************************
 ********************* variable ****************************************
 **********************************************************************/


/***********************************************************************
 ********************* function ****************************************
 **********************************************************************/
STATIC BOOL_T tbl_lock_settings_bool_param_check(UINT8_T paras)
{
    return ((paras != TRUE) && (paras != FALSE)) ? FALSE : TRUE;
}

OPERATE_RET tbl_lock_settings_set_doorbell_sound(UINT8_T doorbell_sound)
{
    if (doorbell_sound != tysl_app_mgt_data.doorbell_sound) {
        tysl_app_mgt_data.doorbell_sound = doorbell_sound;
        tbl_lock_storage_write_cfg_info(CFG_INFO_LOCK_DOORBELL_SOUND_ADDR, (UINT8_T *)&tysl_app_mgt_data.doorbell_sound, 1);
        tbl_setting_log_info("setting doorbell_sound = [%d]", tysl_app_mgt_data.doorbell_sound);
    }

    return OPRT_OK;
}

OPERATE_RET tbl_lock_settings_set_volume(ENUM_AUDIO_VOLUME volume)
{
    if (volume != tysl_app_mgt_data.audio_volume) {
        tysl_app_mgt_data.audio_volume = volume;
        tbl_lock_storage_write_cfg_info(CFG_INFO_VOLUME_ADDR, (UINT8_T *)&tysl_app_mgt_data.audio_volume, 1);
        tbl_setting_log_info("local set audio_volume = [%d]", tysl_app_mgt_data.audio_volume);
    }

#if (configUSE_VOICE_MODULE)
    tdl_voice_ops.setting_volume(tysl_app_mgt_data.audio_volume);
#endif

    return OPRT_OK;
}

OPERATE_RET tbl_lock_settings_set_language(ENUM_LOCK_LANGUAGE language)
{
#if (TUYA_BLE_FILE_ENABLE)
    tbl_lock_voice_file_set_language(language);
#endif
    
    if (language != tysl_app_mgt_data.lock_language) {
        tysl_app_mgt_data.lock_language = language;
        tbl_lock_storage_write_cfg_info(CFG_INFO_LOCK_LANGUAGE_ADDR, (UINT8_T *)&tysl_app_mgt_data.lock_language, 1);
        tbl_setting_log_info("local set lock language = [%d]", tysl_app_mgt_data.lock_language);
    }

#if (configUSE_VOICE_MODULE)
    tdl_voice_ops.setting_language(tysl_app_mgt_data.lock_language);
#endif

    return OPRT_OK;
}

#if (!DEV_ROLE_AS_FITTING)
OPERATE_RET tbl_lock_settings_door_direct(ENUM_DOOR_DIRECT_T door_direct)
{
    if (door_direct != RIGHT_DIRECT && door_direct != LEFT_DIRECT && door_direct != SWITCH_DIRECT) {
        return OPRT_INVALID_PARM;
    }

    if (door_direct == SWITCH_DIRECT) {
        tysl_app_mgt_data.motor_direct = !(BOOL_T)tysl_app_mgt_data.motor_direct;
    } else {
        if (tysl_app_mgt_data.motor_direct != door_direct) {
            tysl_app_mgt_data.motor_direct = door_direct;

#if (MOTOR_DIRECT_CHANGED_NEED_SWITCH_UNLOCK_STATE)
            tbl_setting_log_info("current lock stu: open:%d, close:%d", \
                        tysl_app_mgt_data.lock_stu.bits1.already_unlock, tysl_app_mgt_data.lock_stu.bits1.already_locked);

            if (tysl_app_mgt_data.lock_stu.bits1.already_unlock != tysl_app_mgt_data.lock_stu.bits1.already_locked) {
                tysl_app_mgt_data.lock_stu.bits1.already_unlock = !tysl_app_mgt_data.lock_stu.bits1.already_unlock;
                tysl_app_mgt_data.lock_stu.bits1.already_locked = !tysl_app_mgt_data.lock_stu.bits1.already_locked;
            }
#endif
        }
    }

    // must be perform a storage update operation. before called tbl_lock_settings_door_direct() api,
    // it is possible that the value of 'tysl_app_mgt_data.motor_direct' has changed.
    UINT8_T temp = tysl_app_mgt_data.motor_direct;
    tbl_lock_storage_write_cfg_info(CFG_INFO_LOCK_MOTOR_DIRECT_ADDR, (UINT8_T *)&temp, 1);

    // sync modify doorlock direct to app panel.
#if (configUSE_BLE_MODULE || configUSE_M2M_MODULE)
    #ifdef TUYA_DP_SETTING_DOORLOCK_DIRECTION
    tbl_lock_dp_object_report(TUYA_DP_SETTING_DOORLOCK_DIRECTION, DT_ENUM, &temp, 1);
    #endif
#endif

    tbl_setting_log_info("storage set door_direct: %d [1:left, 0:right]", tysl_app_mgt_data.motor_direct);
    return OPRT_OK;
}

OPERATE_RET tbl_lock_settings_keep_open_mode(BOOL_T keep_open)
{
    UINT8_T autolock_stu;

    tbl_setting_log_info("tbl_lock_settings_keep_open_mode:%d", keep_open);
    if (keep_open != tysl_app_mgt_data.autolock_stu) {
        return OPRT_OK;
    }

    tysl_app_mgt_data.autolock_stu = !keep_open;
    autolock_stu = tysl_app_mgt_data.autolock_stu;

    tbl_lock_storage_write_cfg_info(CFG_INFO_AUTOLOCK_STU_ADDR, (UINT8_T *)&autolock_stu, 1);
    tbl_setting_log_info("storage autolock_stu:%d [1:autolock 0:keep open]", tysl_app_mgt_data.autolock_stu);

    return OPRT_OK;
}
#endif

#if (configCOMBINE_AUTH_ENABLE)

OPERATE_RET tbl_lock_settings_combine_auth_type(ENUM_COMBINE_AUTH_TYPE combine_stu)
{
    if (combine_stu == tysl_app_mgt_data.combine_auth.mode_type) {
        return OPRT_OK;
    }

    tysl_app_mgt_data.combine_auth.mode_type = combine_stu;
    tbl_lock_storage_write_cfg_info(CFG_INFO_AUTH_COMBINE_TYPE_ADDR, (UINT8_T *)&combine_stu, 1);

    if (tysl_app_mgt_data.combine_auth.mode_type == COMBINE_AUTH_NULL) {
        tbl_lock_combine_auth_clear_mark_stu();
        interactive_turn_off_combine_auth_led();
    }

    return OPRT_OK;
}

#endif

#if (configSUPPORT_GUARD_MODE)

OPERATE_RET tbl_lock_settings_guard_mode(BOOL_T stu, BOOL_T is_local_set)
{
    if (stu != tysl_app_mgt_data.guard_mode_stu) {
        tysl_app_mgt_data.guard_mode_stu = stu;
        tbl_setting_log_info("setting guard mode=[%d]", tysl_app_mgt_data.guard_mode_stu);
        tbl_lock_storage_write_cfg_info(CFG_INFO_HOME_DEFENSE_MODE_STU_ADDR, (UINT8_T *)&tysl_app_mgt_data.guard_mode_stu, 1);

        /* sync guard mode state to APP */
        if (is_local_set) {
            tbl_lock_dp_object_force_report(TRUE, TUYA_DP_SETTING_GUARD_MODE, DT_BOOL, &tysl_app_mgt_data.guard_mode_stu, 1);
        }
    }

    if (!tysl_app_mgt_data.guard_mode_stu) {
        if (tysl_app_mgt_data.lock_stu.bits1.guard_alarm_stu) {
            tysl_app_mgt_data.lock_stu.bits1.guard_alarm_stu = false;
            interactive_alarm_stop_guard_mode();
        }

        interactive_guard_mode_closed();
    } else {
        interactive_guard_mode_opened();
    }

    return OPRT_OK;
}

#endif

OPERATE_RET tbl_lock_settings_tamper_alarm_mode(BOOL_T stu)
{
    tbl_setting_log_info("tbl_lock_settings_tamper_alarm_mode:%d", stu);
    if (stu != tysl_app_mgt_data.lock_stu.bits1.tamper_alarm_func) {
        tysl_app_mgt_data.lock_stu.bits1.tamper_alarm_func = stu;
        tbl_lock_storage_write_cfg_info(CFG_INFO_LOCK_TAMPER_ALARM_FUNC_ADDR, (UINT8_T*)&stu, 1);
    }

    if (stu == FALSE) {
        tbl_lock_settings_clear_tamper_alarm();
    }

    return OPRT_OK;
}

OPERATE_RET tbl_lock_settings_clear_tamper_alarm(VOID_T)
{
    if (tysl_app_mgt_data.lock_stu.bits1.tamper_alarm_stu) {
        tysl_app_mgt_data.lock_stu.bits1.tamper_alarm_stu = FALSE;

        UINT8_T alarm_stu = 0;
        tbl_lock_storage_write_cfg_info(CFG_INFO_LOCK_TAMPER_ALARM_STU_ADDR, &alarm_stu, 1);

        interactive_alarm_stop_tamper_switch_broken();
    }

    return OPRT_OK;
}

#if (configSUPPORT_GUARD_MODE)

OPERATE_RET tbl_lock_settings_clear_guard_alarm(VOID_T)
{
    if (!tysl_app_mgt_data.guard_mode_stu)
        return OPRT_OK;

    if (tysl_app_mgt_data.lock_stu.bits1.guard_alarm_stu) {
        tysl_app_mgt_data.lock_stu.bits1.guard_alarm_stu = FALSE;
        interactive_alarm_stop_guard_mode();
    }

    tbl_setting_log_info("clear guard mode");
    tysl_app_mgt_data.guard_mode_stu = FALSE;
    tbl_lock_storage_write_cfg_info(CFG_INFO_HOME_DEFENSE_MODE_STU_ADDR, (UINT8_T *)&tysl_app_mgt_data.guard_mode_stu, 1);

    /* sync guard mode state to app */
    tbl_lock_dp_object_force_report(TRUE, TUYA_DP_SETTING_GUARD_MODE, DT_BOOL, &tysl_app_mgt_data.guard_mode_stu, 1);

    return OPRT_OK;
}

#endif

OPERATE_RET tbl_lock_settings_exit_factory_mode(VOID_T)
{
    UINT8_T stu;

    if (!tysl_app_mgt_data.lock_stu.bits1.lock_factory_stu) {
        return OPRT_COM_ERROR;
    }

    /* modify dev factory stu */
    tysl_app_mgt_data.lock_stu.bits1.lock_factory_stu = FALSE;
    stu = tysl_app_mgt_data.lock_stu.bits1.lock_factory_stu;
    tbl_lock_storage_write_cfg_info(CFG_INFO_LOCK_FACTORY_STU_ADDR, &stu, 1);

#if (configUSE_PHONEKEY_MODULE)
    tbl_lock_phonekey_clear_nfc_msg();
#endif

    tbl_setting_log_info("exit factory mode");

    /* delete factory password */
    tbl_lock_del_factory_password();

    return OPRT_OK;
}

#if (!DEV_ROLE_AS_FITTING)
OPERATE_RET tbl_lock_settings_elec_anti_lock_mode(BOOL_T stu)
{
    if (stu == tysl_app_mgt_data.electric_anti_lock_stu) {
        return OPRT_OK;
    }

    UINT8_T anti_lock_stu = stu;
    tysl_app_mgt_data.electric_anti_lock_stu = stu;
    tbl_setting_log_info("set electric anti lock: %d", anti_lock_stu);
    tbl_lock_storage_write_cfg_info(CFG_INFO_LOCK_ELECTRIC_ANTI_LOCK_STU_ADDR, (UINT8_T *)&anti_lock_stu, 1);

    tbl_lock_dp_object_force_report(TRUE, TUYA_DP_SETTING_ELECTRONIC_ANTI_LOCK, DT_BOOL, &anti_lock_stu, 1);
    tbl_lock_dp_object_force_report(TRUE, TUYA_DP_STATUS_INDOOR_ANTI_LOCK_STU, DT_BOOL, &anti_lock_stu, 1);
    return OPRT_OK;
}

OPERATE_RET tbl_lock_settings_closelock_verify_mode(UINT8_T paras)
{
    if (!tbl_lock_settings_bool_param_check(paras)) {
        return OPRT_INVALID_PARM;
    }

    if (paras != tysl_app_mgt_data.lock_verify_stu) {
        tysl_app_mgt_data.lock_verify_stu = paras;
        tbl_lock_storage_write_cfg_info(CFG_INFO_LOCK_VERIFY_STU_ADDR, &paras, 1);
    }

    return OPRT_OK;
}
#endif

OPERATE_RET tbl_lock_settings_disturb_mode(UINT8_T paras)
{
    if (!tbl_lock_settings_bool_param_check(paras)) {
        return OPRT_INVALID_PARM;
    }

    if (paras != tysl_app_mgt_data.disturb_mode_stu) {
        tysl_app_mgt_data.disturb_mode_stu = paras;
        tbl_lock_storage_write_cfg_info(CFG_INFO_DISTURB_MODE_STU_ADDR, (UINT8_T *)&tysl_app_mgt_data.disturb_mode_stu, 1);
    }

    tbl_setting_log_info("tysl dp setting disturb mode:%d", tysl_app_mgt_data.disturb_mode_stu);
    return OPRT_OK;
}

OPERATE_RET tbl_lock_settings_disturb_timeslot(UINT8_T* paras)
{
    UINT8_T* dp_data = (UINT8_T*)paras;
    UINT16_T start_timeslot, end_timeslot;

    start_timeslot = dp_data[0]*60 + dp_data[1];
    end_timeslot   = dp_data[2]*60 + dp_data[3];
    if (start_timeslot > 1439 || end_timeslot > 1439) {
        return OPRT_INVALID_PARM;
    }

    if (start_timeslot != tysl_app_mgt_data.disturb_mode_start_timeslot || \
        end_timeslot != tysl_app_mgt_data.disturb_mode_end_timeslot) {
        tysl_app_mgt_data.disturb_mode_start_timeslot = start_timeslot;
        tysl_app_mgt_data.disturb_mode_end_timeslot = end_timeslot;

        tbl_lock_storage_write_cfg_info(CFG_INFO_DISTURB_MODE_TIMESLOT_ADDR, (UINT8_T *)&start_timeslot, 2);
        tbl_lock_storage_write_cfg_info(CFG_INFO_DISTURB_MODE_TIMESLOT_ADDR + 2, (UINT8_T *)&end_timeslot, 2);
        //invalid access memory way
        // tbl_lock_storage_write_cfg_info(CFG_INFO_DISTURB_MODE_TIMESLOT_ADDR, (UINT8_T *)&tysl_app_mgt_data.disturb_mode_start_timeslot, 4);
    }

    return OPRT_OK;
}

OPERATE_RET tbl_lock_settings_near_unlock_mode(UINT8_T paras)
{
    if (!tbl_lock_settings_bool_param_check(paras)) {
        return OPRT_INVALID_PARM;
    }

#if (configSUPPORT_BLE_IBEACON)
    if (paras == tysl_app_mgt_data.ble_near_field_unlock_mode) {
        tbl_setting_log_err("settings near unlock mode failed");
        return OPRT_COM_ERROR;
    }

    tysl_app_mgt_data.ble_near_field_unlock_mode = paras;
    tbl_lock_storage_write_cfg_info(CFG_INFO_BLE_NEAR_FIELD_UNLOCK_STU_ADDR, (UINT8_T *)&tysl_app_mgt_data.ble_near_field_unlock_mode, 1);
    tbl_setting_log_info("settings near unlock mode=[%d]", tysl_app_mgt_data.ble_near_field_unlock_mode);

#if (BLE_IBEACON_MODE_CONTINUED)
    if (tysl_app_mgt_data.ble_near_field_unlock_mode) {
        tbl_lock_ble_ibeacon_continued_start_handler(TUYA_BLE_APP_DEFAULT_ADV_INTERVAL);
    } else {
        tbl_lock_ble_ibeacon_continued_stop_handler();
    }
#elif (BLE_IBEACON_MODE_ON_DEMAND)
    if (tysl_app_mgt_data.ble_near_field_unlock_mode) {
        tbl_lock_hold_ble_ibeacon_on_demand_request(TUYA_BLE_APP_ON_DEMAND_ADV_PERIOD, TUYA_BLE_APP_DEFAULT_ADV_INTERVAL/2);
    } else {
        tbl_lock_release_ble_ibeacon_on_demand_request();
    }
#endif
#endif // (configSUPPORT_BLE_IBEACON)

    return OPRT_OK;
}

OPERATE_RET tbl_lock_settings_near_unlock_autolock_duration(UINT8_T paras)
{
#if (configSUPPORT_BLE_IBEACON)
    if (paras != tysl_app_mgt_data.ble_near_field_unlock_autolock_duration) {
        tysl_app_mgt_data.ble_near_field_unlock_autolock_duration = paras;

        UINT32_T ble_near_field_unlock_duration_temp;
        ble_near_field_unlock_duration_temp = tysl_app_mgt_data.ble_near_field_unlock_autolock_duration;
        tbl_lock_storage_write_cfg_info(CFG_INFO_BLE_NEAR_FIELD_UNLOCK_AUTOLOCK_DURATION_ADDR, (UINT8_T *)&ble_near_field_unlock_duration_temp, 4);
        // invalid access memory way
        // tbl_lock_storage_write_cfg_info(CFG_INFO_BLE_NEAR_FIELD_UNLOCK_AUTOLOCK_DURATION_ADDR, (UINT8_T *)&tysl_app_mgt_data.ble_near_field_unlock_autolock_duration, 4);
    }
#endif

    return OPRT_OK;
}

#if (!DEV_ROLE_AS_FITTING)
OPERATE_RET tbl_lock_settings_unclosed_warning_mode(UINT8_T paras)
{
    if (!tbl_lock_settings_bool_param_check(paras)) {
        return OPRT_INVALID_PARM;
    }

    if (paras != tysl_app_mgt_data.lock_opened_warning_stu) {
        tysl_app_mgt_data.lock_opened_warning_stu = paras;
        tbl_lock_storage_write_cfg_info(CFG_INFO_LOCK_OPENED_WARNING_STU_ADDR, (UINT8_T *)&tysl_app_mgt_data.lock_opened_warning_stu, 1);
    }

    return OPRT_OK;
}

OPERATE_RET tbl_lock_settings_unclosed_warning_duration(UINT8_T paras)
{
    if (paras != tysl_app_mgt_data.lock_opened_warning_period) {
        tysl_app_mgt_data.lock_opened_warning_period = paras;
        tbl_lock_storage_write_cfg_info(CFG_INFO_LOCK_OPENED_WARNING_PERIOD_ADDR, (UINT8_T *)&tysl_app_mgt_data.lock_opened_warning_period, 1);
    }

    return OPRT_OK;
}
#endif

OPERATE_RET tbl_lock_settings_stay_alarm_mode(UINT8_T paras)
{
    if (!tbl_lock_settings_bool_param_check(paras)) {
        return OPRT_INVALID_PARM;
    }

#if (configSUPPORT_STAY_ALARM)
    if (paras != tysl_app_mgt_data.stay_alarm_info.stay_alarm_mode) {
        tysl_app_mgt_data.stay_alarm_info.stay_alarm_mode = paras;
        tbl_lock_storage_write_cfg_info(CFG_INFO_STAY_ALARM_MODE_ADDR, (UINT8_T *)&paras, 1);
    }
#endif

    return OPRT_OK;
}

OPERATE_RET tbl_lock_settings_stay_alarm_duration(UINT8_T paras)
{
#if (configSUPPORT_STAY_ALARM)
    if (paras != tysl_app_mgt_data.stay_alarm_info.stay_hold_duration) {
        tysl_app_mgt_data.stay_alarm_info.stay_hold_duration = paras;
        tbl_lock_storage_write_cfg_info(CFG_INFO_STAY_HOLD_DURATION_ADDR, (UINT8_T *)&paras, 4);
    }
#endif

    return OPRT_OK;
}

OPERATE_RET tbl_lock_settings_stay_alarm_sensitivity(UINT8_T paras)
{
    if (!tbl_lock_settings_bool_param_check(paras)) {
        return OPRT_INVALID_PARM;
    }

#if (configSUPPORT_STAY_ALARM)
    if (paras != tysl_app_mgt_data.stay_alarm_info.stay_pir_sensitivity) {
        tysl_app_mgt_data.stay_alarm_info.stay_pir_sensitivity = paras;
        tbl_lock_storage_write_cfg_info(CFG_INFO_STAY_PIR_SENSITIVITY_ADDR, (UINT8_T *)&paras, 1);
    }
#endif

    return OPRT_OK;
}

OPERATE_RET tbl_lock_settings_stay_alarm_capture_media_type(UINT8_T paras)
{
#if (configSUPPORT_STAY_ALARM)
    if (paras != tysl_app_mgt_data.stay_alarm_info.stay_capture_media_type) {
        tysl_app_mgt_data.stay_alarm_info.stay_capture_media_type = paras;
        tbl_lock_storage_write_cfg_info(CFG_INFO_STAY_CAPTURE_MEDIA_TYPE_ADDR, (UINT8_T *)&paras, 1);
    }
#endif

    return OPRT_OK;
}

#if (TUYA_M2M_MEDIA_FUNCTION_ENABLE)
OPERATE_RET tbl_lock_settings_photo_mode(UINT8_T paras)
{
    tbl_setting_log_info("set photo mode: %d[0_close 1_pwr_save 2:standard 3_security]", paras);
    if (paras != tysl_app_mgt_data.photo_mode) {
        tysl_app_mgt_data.photo_mode = paras;
        tbl_lock_storage_write_cfg_info(CFG_INFO_PHOTO_MODE, (UINT8_T *)&paras, 1);
    }
    return OPRT_OK;
}
#endif

OPERATE_RET tbl_lock_settings_fitting_open_lock_policy(UINT8_T paras)
{
#if (DEV_ROLE_AS_FITTING)
    if (paras != tysl_app_mgt_data.fitting_open_lock_policy) {
        tysl_app_mgt_data.fitting_open_lock_policy = paras;
        tbl_lock_storage_write_cfg_info(CFG_INFO_FITTING_OPEN_LOCK_POLICY_ADDR, (UINT8_T *)&paras, 1);
    }
#endif

    return OPRT_OK;
}

OPERATE_RET tbl_lock_settings_common_setting(ENUM_SETTING_ITEM_T item, VOID_T* param)
{
    OPERATE_RET ret = OP_CODE_SUCCESS;
    UINT8_T paras;

    switch (item) {
        case LOCK_DOORBELL_SOUND:
        case FITTING_SOUND:
            paras = *((UINT8_T*)param);
            tbl_lock_settings_set_doorbell_sound(paras);
            interactive_doorbell_pressed(tysl_app_mgt_data.doorbell_sound);
            break;

        case LOCK_VOICE_VOLUME:
            paras = *((UINT8_T*)param);
            tbl_lock_settings_set_volume(paras);

            interactive_setting_success();
            break;

        case LOCK_LANGUAGE:
            paras = *((UINT8_T*)param);
            tbl_lock_settings_set_language(paras);

            interactive_setting_success();
            break;

        case LOCK_DISTURB_MODE:
            paras = *((UINT8_T*)param);
            tbl_lock_settings_disturb_mode(paras);

            interactive_setting_success();
            break;

        case LOCK_DISTURB_TIMESLOT:
            tbl_lock_settings_disturb_timeslot((UINT8_T*)param);

            interactive_setting_success();
            break;

#if (!DEV_ROLE_AS_FITTING)
        case LOCK_DOOR_DIRECT:
#if (LATCH_TYPE_DEADBOLT)
            // just latch type is deadbolt could setting direct
            paras = *((UINT8_T*)param);
            tbl_lock_settings_door_direct(paras);

            #if (configLOCK_SPLIT_FORM_LOCK && SPLIT_CONTROL_VIA_77AA)
            // TODO..
            #elif (configLOCK_SPLIT_FORM_LOCK && SPLIT_CONTROL_VIA_PASSTHROUGH)
            // tbl_lock_split_ctrl_sync_motor_direct(tysl_app_mgt_data.motor_direct);
            tbl_lock_split_ctrl_sync_all_motor_drving_params(NULL);
            #endif

            interactive_setting_success();
#endif
            break;

        case LOCK_AUTOLOCK_MODE: {
            BOOL_T need_close_lock_immediately = FALSE;
            paras = *((UINT8_T*)param);
            /* if the current status is unlock and the setting param is true */
            if (paras != FALSE && tysl_app_mgt_data.lock_stu.bits1.already_locked == 0)
                need_close_lock_immediately = TRUE;

            /* locked immediately */
            if (need_close_lock_immediately) {
                /* push autolock locked record */
                tbl_lock_record_push_closelock_record(CLOSE_LOCK_TYPE_AUTO_LOCK, 0xFF);
                tbl_lock_close_lock_immediately();
            }

            if (!tbl_lock_settings_bool_param_check(paras)) {
                ret = OPRT_INVALID_PARM;
                break;
            }

            tbl_lock_settings_keep_open_mode(!paras); //autolock_stu = !keep_open_stu
            interactive_setting_success();

#if (configLOCK_SPLIT_FORM_LOCK && SPLIT_CONTROL_VIA_77AA)
            tbl_lock_inboard_autolock_mode_setting(paras);
#elif (configLOCK_SPLIT_FORM_LOCK && SPLIT_CONTROL_VIA_PASSTHROUGH)
            tbl_lock_split_ctrl_sync_autolock_setting(tysl_app_mgt_data.autolock_stu, tysl_app_mgt_data.motor.sleep_duration);
#endif

// #if (HOMEKEY_ACCESS_ENABLE)
//             if (paras == FALSE) {
//                 tbl_matter_sync_doorlock_attribute(AUTO_RELOCK_TIME_ATTR_ID, 0);
//             } else {
//                 tbl_matter_sync_doorlock_attribute(AUTO_RELOCK_TIME_ATTR_ID, tysl_app_mgt_data.motor.sleep_duration/1000);
//             }
// #endif

#if (configSUPPORT_CLOSE_AUTOMATIC_LOCK)
            if (tysl_app_mgt_data.autolock_stu != 0)
                interactive_automatic_lock_opened();
            else
                interactive_automatic_lock_closed();
#endif
        } break;

        case LOCK_AUTOLOCK_MODE_DURATION: {
            UINT32_T duration;
            duration = *((UINT32_T*)param);
            duration = DWORD_SWAP(duration);
            interactive_setting_success();

            if (duration*1000 != tysl_app_mgt_data.motor.sleep_duration) {
                tysl_app_mgt_data.motor.sleep_duration = duration*1000;

                tbl_lock_storage_write_cfg_info(CFG_INFO_MOTOR_PARAS_ADDR, (UINT8_T *)&tysl_app_mgt_data.motor, SIZEOF(motor_driving_paras_type));
                tbl_setting_log_info("storage autolock duration=[%d]ms", tysl_app_mgt_data.motor.sleep_duration);

#if (!configLOCK_SPLIT_FORM_LOCK)
                tbl_lock_motor_drv_param_update(&tysl_app_mgt_data.motor);
#elif (SPLIT_CONTROL_VIA_77AA)
                tbl_lock_inboard_autolock_period_setting(tysl_app_mgt_data.motor.sleep_duration);
#elif (SPLIT_CONTROL_VIA_PASSTHROUGH)
                tbl_lock_split_ctrl_sync_autolock_setting(tysl_app_mgt_data.autolock_stu, tysl_app_mgt_data.motor.sleep_duration);
#endif

// #if (HOMEKEY_ACCESS_ENABLE)
//                 tbl_matter_sync_doorlock_attribute(AUTO_RELOCK_TIME_ATTR_ID, tysl_app_mgt_data.motor.sleep_duration/1000);
// #endif
            }
        } break;

        case LOCK_UNCLOSED_WARNING_MODE:
            paras = *((UINT8_T*)param);
            tbl_lock_settings_unclosed_warning_mode(paras);

            interactive_setting_success();
            break;

        case LOCK_UNCLOSED_WARNING_PERIOD:
            paras = *((UINT8_T*)param);
            tbl_lock_settings_unclosed_warning_duration(paras);

            interactive_setting_success();
            break;

        case LOCK_COLSE_LOCK_VERIFY:
            paras = *((UINT8_T*)param);
            tbl_lock_settings_closelock_verify_mode(paras);

            interactive_setting_success();
            break;
#endif

        case LOCK_COMBINE_AUTH_TYPE:
#if (configCOMBINE_AUTH_ENABLE)
            paras = *((UINT8_T*)param);
            tbl_lock_settings_combine_auth_type(paras);

            if (tysl_app_mgt_data.combine_auth.mode_type != COMBINE_AUTH_NULL) {
                interactive_combine_auth_opened();
            } else {
                interactive_combine_auth_closed();
            }
#endif
            break;

        case LOCK_GUARD_MODE:
            paras = *((UINT8_T*)param);
            if (!tbl_lock_settings_bool_param_check(paras)) {
                ret = OPRT_INVALID_PARM;
                break;
            }
#if (configSUPPORT_GUARD_MODE)
            tbl_lock_settings_guard_mode(paras, FALSE);
#endif
            break;

        case LOCK_TAMPER_ALARM:
            paras = *((UINT8_T*)param);
            tbl_lock_settings_tamper_alarm_mode(paras);

            interactive_setting_success();
            break;

#if (configSUPPORT_ELECT_ANTILOCK)
        case LOCK_ELECTRONIC_ANTILOCK:
            paras = *((UINT8_T*)param);
            if (!tbl_lock_settings_bool_param_check(paras)) {
                ret = OPRT_INVALID_PARM;
                break;
            }

            tbl_lock_settings_elec_anti_lock_mode(paras);

            if (paras)
                interactive_electronic_anti_lock_opened();
            else
                interactive_electronic_anti_lock_closed();
            break;
#endif

        case LOCK_NEAR_UNLOCK_MODE:
            paras = *((UINT8_T*)param);
            tbl_lock_settings_near_unlock_mode(paras);

            interactive_setting_success();
            break;

        case LOCK_NEAR_UNLOCK_AUTOLOCK_DURATION:
            paras = *((UINT8_T*)param);
            tbl_lock_settings_near_unlock_autolock_duration(paras);

            interactive_setting_success();
            break;

        case LOCK_STAY_ALARM_MODE:
            paras = *((UINT8_T*)param);
            tbl_lock_settings_stay_alarm_mode(paras);
            interactive_setting_success();
            break;

        case LOCK_STAY_ALARM_DURATION:
            paras = *((UINT8_T*)param);
            tbl_lock_settings_stay_alarm_duration(paras);
            interactive_setting_success();
            break;

        case LOCK_STAY_ALARM_SENSITIVITY:
            paras = *((UINT8_T*)param);
            tbl_lock_settings_stay_alarm_sensitivity(paras);
            interactive_setting_success();
            break;

        case LOCK_STAY_CAPTURE_MEDIA_TYPE:
            paras = *((UINT8_T*)param);
            tbl_lock_settings_stay_alarm_capture_media_type(paras);
            interactive_setting_success();
            break;

#if (TUYA_M2M_MEDIA_FUNCTION_ENABLE)
        case LOCK_PHOTO_MODE:
            paras = *((UINT8_T*)param);
            tbl_lock_settings_photo_mode(paras);
            break;
#endif

        case FITTING_OPEN_LOCK_POLICY:
            paras = *((UINT8_T*)param);
            tbl_lock_settings_fitting_open_lock_policy(paras);
            interactive_setting_success();
            break;

        default:
            tbl_setting_log_err("unsupport setting item: %d", item);
            break;
    }

    return ret;
}

