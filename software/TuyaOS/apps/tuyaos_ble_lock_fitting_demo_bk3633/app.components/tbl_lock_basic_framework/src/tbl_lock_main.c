/**
 * @file tbl_lock_main.c
 * @brief This is tbl_lock_main file
 * @version 1.0
 * @date 2021-09-10
 *
 * @copyright Copyright 2021-2023 Tuya Inc. All Rights Reserved.
 *
 */

#include "tuya_smartlock_config.h"
#include "tuya_smartlock_sdk_version.h"
#include "tbl_lock_main.h"
#include "tbl_lock_ekeys_mgr.h"
#include "tbl_lock_ekeys_locking_mgr.h"
#include "tbl_lock_ekeys_mgr.h"
#include "tbl_lock_operate_lock.h"
#include "tdl_lock_port.h"
#include "tbl_lock_include.h"
#if (configUSE_M2M_MODULE)
#include "tuya_m2m_protocol.h"
#endif

/***********************************************************************
 ********************* constant ( macro and enum ) *********************
 **********************************************************************/


/***********************************************************************
 ********************* struct ******************************************
 **********************************************************************/


/***********************************************************************
 ********************* variable ****************************************
 **********************************************************************/
lock_app_mgt_type tysl_app_mgt_data = {0};

/***********************************************************************
 ********************* function ****************************************
 **********************************************************************/
STATIC VOID_T tuya_smartlock_bll_sched_event_handler(INT32_T evt_id, VOID_T *data);

INT32_T tuya_smartlock_event_send(smartlock_evt_param_t *comm_event)
{
    tuya_ble_custom_evt_t event;

    smartlock_evt_param_t *param = tal_malloc(SIZEOF(smartlock_evt_param_t));
    TUYA_LOCK_CHECK_NULL_RETURN(param, -1);

    memcpy(param, comm_event, SIZEOF(smartlock_evt_param_t));
    event.evt_id = 0;
    event.data = param;
    event.custom_event_handler = tuya_smartlock_bll_sched_event_handler;

    UINT8_T ret = tuya_ble_custom_event_send(event);
    if (ret != 0) {
        tal_free(param);
    }

    return ret;
}

INT32_T tuya_smartlock_event_send_with_data(smartlock_evt_param_t *comm_event, UINT8_T *p_data, UINT16_T data_len)
{
    tuya_ble_custom_evt_t event;

    smartlock_evt_param_t *param = tal_malloc(2 + data_len);
    TUYA_LOCK_CHECK_NULL_RETURN(param, -1);

    memcpy(param, comm_event, 2);
    memcpy((&param->sub_evt)+1, p_data, data_len);

    event.evt_id = 0;
    event.data = param;
    event.custom_event_handler = tuya_smartlock_bll_sched_event_handler;

    UINT8_T ret = tuya_ble_custom_event_send(event);
    if (ret != 0) {
        tal_free(param);
    }

    return ret;
}

OPERATE_RET tbl_lock_app_mgt_data_init(VOID_T)
{
    CfgInfoStoreType ram_cfg_data;

    memset(&tysl_app_mgt_data, 0, sizeof(lock_app_mgt_type));

    tbl_lock_storage_read_cfg_info(0, (UINT8_T *)&ram_cfg_data, SIZEOF(CfgInfoStoreType));

#if (TAMPER_ALARM_WITH_PW_CUT_MEMORY)
    tysl_app_mgt_data.lock_stu.bits1.tamper_alarm_stu = ram_cfg_data.info.tamper_alarm_stu;
#endif

    tysl_app_mgt_data.lock_stu.bits1.lock_factory_stu = ram_cfg_data.info.lock_factory_stu;
    tysl_app_mgt_data.lock_stu.bits1.lock_binding_stu = ram_cfg_data.info.lock_binding_stu;
    tysl_app_mgt_data.lock_stu.bits1.tamper_alarm_func = ram_cfg_data.info.tamper_alarm_func;

    /* Vbat paras */
    tbl_lock_vbat_app_mgt_data_init();
    tysl_app_mgt_data_vbat_paras.original_battery_percent = ram_cfg_data.info.original_battery_percent;

#if (!DEV_ROLE_AS_FITTING)
    /* Motor driving paras */
    tysl_app_mgt_data.motor.motor_type = 1;
    tysl_app_mgt_data.motor.forward_duration = ram_cfg_data.info.motor.forward_duration;
    tysl_app_mgt_data.motor.reverse_duration = ram_cfg_data.info.motor.reverse_duration;
    tysl_app_mgt_data.motor.sleep_duration = ram_cfg_data.info.motor.sleep_duration;
    tysl_app_mgt_data.motor_direct = ram_cfg_data.info.motor_direct;
#if (!configLOCK_SPLIT_FORM_LOCK)
    tbl_lock_motor_drv_param_update(&tysl_app_mgt_data.motor);
#endif

    /* autolock param */
#if (configSUPPORT_CLOSE_AUTOMATIC_LOCK)
    tysl_app_mgt_data.autolock_stu = ram_cfg_data.info.autolock_stu;
#else
    tysl_app_mgt_data.autolock_stu = 1;
#endif
    tysl_app_mgt_data.autolock_duration = ram_cfg_data.info.autolock_duration;

#if (LATCH_TYPE_DEADBOLT)
    tbl_lock_log_info("deadbolt[in flash] motor direct=%d, autolock_stu=%d", tysl_app_mgt_data.motor_direct, tysl_app_mgt_data.autolock_stu);
#endif

    /* lock opened warning stu & period */
    tysl_app_mgt_data.lock_opened_warning_stu = ram_cfg_data.info.lock_opened_warning_stu;
    tysl_app_mgt_data.lock_opened_warning_period = ram_cfg_data.info.lock_opened_warning_period;

    /* guard mode stu */
    tysl_app_mgt_data.guard_mode_stu = ram_cfg_data.info.guard_mode_stu;

    /* common settings param */
    tysl_app_mgt_data.electric_anti_lock_stu = ram_cfg_data.info.electric_anti_lock_stu;
    tysl_app_mgt_data.lock_verify_stu = ram_cfg_data.info.lock_verify_stu;
    tysl_app_mgt_data.latch_opened_stu = ram_cfg_data.info.latch_opened_stu;
    tysl_app_mgt_data.latch_opened_countdown = ram_cfg_data.info.latch_opened_countdown;
#endif

    /* pwd sn */
    memcpy(tysl_app_mgt_data.pwdsn_bitmap, ram_cfg_data.info.pwdsn_bitmap, PWDSN_BITMAP_SIZE);

    /* Timestamp & timezone & dst */
    tysl_app_mgt_data.timestamp = ram_cfg_data.info.timestamp;
    tysl_app_mgt_data.timezone  = ram_cfg_data.info.timezone;
    tal_rtc_time_set(tysl_app_mgt_data.timestamp);
    tal_utc_set_time_zone(tysl_app_mgt_data.timezone);

    // dst (Under the Matter protocol, if currently in daylight saving time, the dst start time equal to 0.)
    BOOL_T storage_dst_is_vaild = FALSE;
    if (ram_cfg_data.info.dst_start_timestamp == 0xFFFFFFFF || ram_cfg_data.info.dst_end_timestamp == 0xFFFFFFFF) {
        storage_dst_is_vaild = FALSE;
    } else if (ram_cfg_data.info.dst_start_timestamp == 0 && ram_cfg_data.info.dst_end_timestamp == 0) {
        storage_dst_is_vaild = FALSE;
    } else if (ram_cfg_data.info.dst_start_timestamp >= ram_cfg_data.info.dst_end_timestamp) {
        storage_dst_is_vaild = FALSE;
    } else {
        storage_dst_is_vaild = TRUE;
    }

    if (!storage_dst_is_vaild) {
        tysl_app_mgt_data.is_dst_vaild = FALSE;
        tysl_app_mgt_data.dst_start_timestamp = 0;
        tysl_app_mgt_data.dst_end_timestamp = 0;
        tbl_lock_log_info("storage dst is invaild, [%d %d]", ram_cfg_data.info.dst_start_timestamp, ram_cfg_data.info.dst_end_timestamp);
    } else {
        tysl_app_mgt_data.is_dst_vaild = TRUE;
        tysl_app_mgt_data.dst_start_timestamp = ram_cfg_data.info.dst_start_timestamp;
        tysl_app_mgt_data.dst_end_timestamp = ram_cfg_data.info.dst_end_timestamp;
    }

    tbl_lock_log_info("load time info[in flash], timestamp=[%d] timezone=[%d] dst=[%d, %d~%d]", \
                tysl_app_mgt_data.timestamp, tysl_app_mgt_data.timezone, \
                tysl_app_mgt_data.is_dst_vaild, tysl_app_mgt_data.dst_start_timestamp, tysl_app_mgt_data.dst_end_timestamp);

    /* Audio paras & combine open lock type */
    tysl_app_mgt_data.audio_volume = ram_cfg_data.info.audio_volume;
    tysl_app_mgt_data.lock_language = ram_cfg_data.info.lock_language;
#if (configUSE_VOICE_MODULE)
    tdl_voice_ops.setting_volume(tysl_app_mgt_data.audio_volume);
    tdl_voice_ops.setting_language(tysl_app_mgt_data.lock_language);
#endif

    /* Auth combine type & mark */
#if (configCOMBINE_AUTH_ENABLE)
    tysl_app_mgt_data.combine_auth.mode_type = ram_cfg_data.info.combine_auth_type;
#endif

    /* disturb mode stu & timeslot */
    tysl_app_mgt_data.disturb_mode_stu = ram_cfg_data.info.disturb_mode_stu;
    tysl_app_mgt_data.disturb_mode_start_timeslot = ram_cfg_data.info.disturb_mode_start_timeslot;
    tysl_app_mgt_data.disturb_mode_end_timeslot = ram_cfg_data.info.disturb_mode_end_timeslot;

    /* common settings param */
    tysl_app_mgt_data.doorbell_sound = ram_cfg_data.info.doorbell_sound;

#if (configSUPPORT_MECHANICAL_ANTILOCK)
    if (tysl_app_mgt_data.mechanical_anti_lock_stu) {
        tysl_app_mgt_data.lock_stu.bits1.safety_tongue_stu = TRUE;
    }
#endif

#if (configSUPPORT_ELECT_ANTILOCK)
    if (tysl_app_mgt_data.electric_anti_lock_stu) {
        tysl_app_mgt_data.lock_stu.bits1.safety_tongue_stu = TRUE;
    }
#endif

#if (configSUPPORT_BLE_IBEACON)
    tysl_app_mgt_data.ble_near_field_unlock_mode = ram_cfg_data.info.ble_near_field_unlock_mode;
    tysl_app_mgt_data.ble_near_field_unlock_autolock_duration = ram_cfg_data.info.ble_near_field_unlock_autolock_duration;
    tbl_lock_log_info("ble near field param, stu=[%d] autolock_enum_val=[%d]", tysl_app_mgt_data.ble_near_field_unlock_mode, tysl_app_mgt_data.ble_near_field_unlock_autolock_duration);
#endif

#if (configUSE_PWD_MODULE)
    tysl_app_mgt_data.touch_panel_auto_sleep_period = KEYPAD_TOUCH_AUTO_SLEEP_PEROID;
#endif

#if (configUSE_FP_MODULE)
    tysl_app_mgt_data.fp.cur_stu = BM_WORK_MODE_MATCH;
#endif

#if (configUSE_NFC_MODULE)
    tysl_app_mgt_data.nfc_cur_stu = NFC_WORK_MODE_LPCD;
#endif

#if (configUSE_BM_MODULE)
    #if (configUSE_FACE_MODULE || configUSE_PALM_VEIN_MODULE)
    tysl_app_mgt_data.bm.cur_stu = BM_WORK_MODE_MATCH;
    #endif

    #if (configUSE_FINGER_VEIN_MODULE)
    tysl_app_mgt_data.finger_vein.cur_stu = BM_WORK_MODE_MATCH;
    #endif

    #if (configUSE_IRIS_MODULE)
    tysl_app_mgt_data.iris.cur_stu = BM_WORK_MODE_MATCH;
    #endif
#endif

    //stay alarm class
#if (configSUPPORT_STAY_ALARM)
    tysl_app_mgt_data.stay_alarm_info.stay_alarm_mode = ram_cfg_data.info.stay_alarm_mode;
    tysl_app_mgt_data.stay_alarm_info.stay_hold_duration = ram_cfg_data.info.stay_hold_duration;
    tysl_app_mgt_data.stay_alarm_info.stay_pir_sensitivity = ram_cfg_data.info.stay_pir_sensitivity;
    tysl_app_mgt_data.stay_alarm_info.stay_capture_media_type = ram_cfg_data.info.stay_capture_media_type;
#endif

#if (TUYA_M2M_MEDIA_FUNCTION_ENABLE)
    tysl_app_mgt_data.photo_mode = ram_cfg_data.info.photo_mode;
#endif

#if (DEV_ROLE_AS_FITTING)
    tysl_app_mgt_data.fitting_open_lock_policy = ram_cfg_data.info.fitting_open_lock_policy;
#endif

#if (configUSE_PHONEKEY_MODULE)
    tysl_app_mgt_data.phonekey_func_stu = ram_cfg_data.info.phonekey_func_stu;
#endif

    //ram_cfg_data.info.lock_welcome_name[64];
    //TODO.. Show welcome name if needed
    return OPRT_OK;
}

#if (configUSE_BLE_MODULE)

VOID_T tbl_lock_ble_stack_ready_handler(VOID_T)
{
    tbl_lock_log_info("ble stack & svc init ready, board layer already start ble adv");

#if (configLOCK_BLE_CONTINUE_ADV_MODE == 0)
    tbl_lock_log_info("close ble adv because of on command adv mode");
    tal_ble_advertising_stop();
#elif (configLOCK_FACTORY_STU_BLE_ADV == 0)
    if (!tysl_app_mgt_data.lock_stu.bits1.lock_binding_stu) {
    /* if dev isn't binding, turn off ble advertiserment */
        tbl_lock_log_info("close ble adv because factory mode do not adv");
        tal_ble_advertising_stop();
    }
#else   // configLOCK_FACTORY_STU_BLE_ADV != 0
    if (tysl_app_mgt_data.lock_stu.bits1.lock_binding_stu == 0) {
        if (tysl_app_mgt_data.lock_stu.bits1.lock_factory_stu == 0) {
            tbl_lock_log_info("close ble adv because has local add user but not binding");
            tal_ble_advertising_stop();
        } else {
            // PCBA产测: 取消上电未配网的2分钟配网广播
            // tbl_lock_trigger_enter_binding_network_status();
            tbl_lock_log_info("skip binding adv (pcba mode)");
        }
    }
#endif

#if (BLE_IBEACON_MODE_CONTINUED)
    if (tysl_app_mgt_data.lock_stu.bits1.lock_binding_stu) {
        tbl_lock_ble_ibeacon_continued_start_handler(TUYA_BLE_APP_DEFAULT_ADV_INTERVAL);
    }
#endif
}

#endif // (configUSE_BLE_MODULE)

#if (M2M_BLE_MODULE)

VOID_T tbl_lock_ble_stack_ready_handler(VOID_T)
{
    tbl_lock_log_info("m2m ble stack & svc init ready, board layer already start ble adv");
    //m2m module param init
#if (configLOCK_BLE_CONTINUE_ADV_MODE == 0)     //on demand adv
    tuya_m2m_ble_onoff_adv(FALSE);
    tuya_m2m_ble_onoff_lp(TRUE);
#elif (configLOCK_FACTORY_STU_BLE_ADV == 0)     //do not adv
    tuya_m2m_ble_onoff_lp(TRUE);
    BOOL_T adv_stu = tysl_app_mgt_data.lock_stu.bits1.lock_binding_stu;
    tuya_m2m_ble_onoff_adv(adv_stu);
#else //(configLOCK_FACTORY_STU_BLE_ADV != 0)
    if (tysl_app_mgt_data.lock_stu.bits1.lock_binding_stu == 0) {
        if (tysl_app_mgt_data.lock_stu.bits1.lock_factory_stu == 0) {
            tbl_lock_log_info("close ble adv because has local add user but not binding");
            tuya_m2m_ble_onoff_adv(FALSE);
            tuya_m2m_ble_onoff_lp(TRUE);
        } else {
            tuya_m2m_ble_onoff_lp(FALSE);
            // PCBA产测: 取消M2M上电未配网广播
            // tbl_lock_trigger_enter_binding_network_status();
            tbl_lock_log_info("skip m2m binding adv (pcba mode)");
        }
    }
#endif  //configLOCK_BLE_CONTINUE_ADV_MODE
}

#endif

TUYA_WEAK_ATTRIBUTE INT32_T tbl_lock_sched_event_intercept_in_prod_test_mode(smartlock_evt_param_t *event)
{
    return -1;
}

STATIC VOID_T tuya_smartlock_bll_sched_event_handler(INT32_T evt_id, VOID_T *data)
{
    smartlock_evt_param_t *event = (smartlock_evt_param_t *)data;

    /* PCBA产测: 刷卡成功上报(不依赖configFTM_ENABLED) */
    if (event->evt_class == SMARTLOCK_EVT_CLASS_NFC) {
        if (event->nfc_msg.operate_result == NFC_OPERATE_SUCCESS) {
            extern VOID_T pcba_test_report_rfid(VOID_T);
            pcba_test_report_rfid();
        }
    }

#if (configFTM_ENABLED)
    if (tbl_lock_sched_event_intercept_in_prod_test_mode(event) == 0) {
        if (data != NULL)
            tal_free(data);

        return;
    }
#endif

#if (configSUPPORT_LOCAL_TEST)
    if (tbl_lock_sched_event_intercept_in_factory_test_mode(event) == 0) {
        if (data != NULL)
            tal_free(data);

        return;
    }
#endif

#if (configSUPPORT_DIGITAL_MENU)
    if (tbl_lock_sched_event_intercept_in_digital_menu_mode(event) == 0) {
        if (data != NULL)
            tal_free(data);

        return;
    }
#endif

    switch (event->evt_class) {
        case SMARTLOCK_EVT_CLASS_COMMON:
            tbl_lock_common_event_handler(event);
            break;

        case SMARTLOCK_EVT_CLASS_VBAT:
            tbl_lock_vbat_event_handler(event);
            break;

#if (!configLOCK_SPLIT_FORM_LOCK && !DEV_ROLE_AS_FITTING)
        case SMARTLOCK_EVT_CLASS_MOTOR:
            tbl_lock_operate_lock_event_handler(event);
            break;
#endif

        case SMARTLOCK_EVT_CLASS_RECORD:
            tbl_lock_record_event_handler(event);
            break;

#if (configUSE_BUTTON_SENSOR_MODULE)
        case SMARTLOCK_EVT_CLASS_BUTTON_SENSOR:
            tbl_lock_button_sensor_event_handler(event);
            break;
#endif

#if (LATCH_TYPE_DEADBOLT && !configLOCK_SPLIT_FORM_LOCK && !DEV_ROLE_AS_FITTING)
        case SMARTLOCK_EVT_CLASS_DBS:
            tbl_lock_deadbolt_sensor_event_handler(event);
            break;
#endif

#if (configUSE_FP_MODULE)
        case SMARTLOCK_EVT_CLASS_FP:
            tbl_lock_fp_event_handler(event);
            break;
#endif

#if (configUSE_PWD_MODULE)
        case SMARTLOCK_EVT_CLASS_PWD:
            tbl_lock_pwd_event_handler(event);
            break;
#endif

#if (configUSE_PHONEKEY_MODULE)
        case SMARTLOCK_EVT_CLASS_PHONEKEY:
            tbl_lock_phonekey_event_handler(event);
            break;
#endif
        
#if (configUSE_NFC_MODULE)
        case SMARTLOCK_EVT_CLASS_NFC:
            tbl_lock_nfc_event_handler(event);
            break;
#endif

#if (configUSE_FACE_MODULE || configUSE_PALM_VEIN_MODULE)
        case SMARTLOCK_EVT_CLASS_BM:
            tbl_lock_bm_event_handler(event);
            break;
#endif

#if (configUSE_FINGER_VEIN_MODULE)
        case SMARTLOCK_EVT_CLASS_FINGER_VEIN:
            tbl_lock_finger_vein_event_handler(event);
            break;
#endif

#if (configUSE_IRIS_MODULE)
        case SMARTLOCK_EVT_CLASS_IRIS:
            tbl_lock_iris_event_handler(event);
            break;
#endif

#if (configSUPPORT_BLE_IBEACON)
        case SMARTLOCK_EVT_CLASS_IBEACON:
            tbl_lock_ibeacon_event_handler(event);
            break;
#endif

#if (configSUPPORT_LOCAL_TEST)
        case SMARTLOCK_EVT_CLASS_FACTORY_TEST:
            tbl_lock_factory_test_event_handler(event);
            break;
#endif

#if (TBL_LOCK_LOG_ENABLE)
        case SMARTLOCK_EVT_CLASS_SYSTERM_DEBUG: {
            // YOUR JOBS: developer could add monitor system info here
            // For example: heap size / rtc time
#if 0
            tbl_lock_log_info("heap size->[%d]", tal_system_get_free_heap_size());

            time_context_t time_ctx = {0};
            tbl_lock_get_time_context(&time_ctx);
#else
            UINT32_T ts;
            tal_rtc_time_get(&ts);

            tbl_lock_log_info("heap size->[%d] timestamp->[%d] timezone->[%d]", tal_system_get_free_heap_size(), ts, tysl_app_mgt_data.timezone);
#endif
        } break;
#endif

        default:
            break;
    }

    if (data != NULL) {
        tal_free(data);
    }
}

