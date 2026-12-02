/**
 * @file custom_app_dps_report.c
 * @brief This is custom_app_dps_report file
 * @version 1.0
 * @date 2023-12-21
 *
 * @copyright Copyright 2023-2023 Tuya Inc. All Rights Reserved.
 *
 */

#include "tuya_smartlock_config.h"
#include "tdl_lock_port.h"
#include "tbl_lock_include.h"

/***********************************************************************
 ********************* constant ( macro and enum ) *********************
 **********************************************************************/
#define MAX_DP_DATA_LEN        ( 256 )

/***********************************************************************
 ********************* struct ******************************************
 **********************************************************************/


/***********************************************************************
 ********************* variable ****************************************
 **********************************************************************/


/***********************************************************************
 ********************* function ****************************************
 **********************************************************************/
OPERATE_RET tbl_lock_sync_dps_status_handler(UINT8_T channel, UINT16_T dp_nums, VOID_T *dpid_combine)
{
    /** @note  YOUR JOBS. The following functions need to be implemented by developers
     *
     *  DP Format:
     * ------------------------------------------------------------------
     * |     DP_ID    |    DP_TYPE    |    DP_DATA_LEN      |  DP_DATA  |
     * ------------------------------------------------------------------
     * |     1byte    |     1byte     |      2bytes         |   nbytes  |
     * ------------------------------------------------------------------*/
    (VOID_T)(dpid_combine);
    UINT8_T *dps_buf = NULL;
    UINT16_T len = 0;

    if ((channel != BLE_CHANNEL) && (channel != M2M_CHANNEL)) {
        app_lock_log_info("dps data combine report, unknow channel->[%d]", channel);
        return OPRT_INVALID_PARM;
    }

    dps_buf = (UINT8_T *)tal_malloc(MAX_DP_DATA_LEN);
    TUYA_LOCK_CHECK_NULL_RETURN(dps_buf, OPRT_MALLOC_FAILED);

    if (dp_nums == 0) {
#if (VBAT_MEASURE_REPORT_PERCENTAGE)
        dps_buf[len++] = TUYA_DP_STATUS_BATTERY_PERCENT;
        dps_buf[len++] = DT_VALUE;
        dps_buf[len++] = 0;
        dps_buf[len++] = 4;
        dps_buf[len++] = 0;
        dps_buf[len++] = 0;
        dps_buf[len++] = 0;
        dps_buf[len++] = tysl_app_mgt_data_vbat_paras.reliable_percent;
#endif  // (VBAT_MEASURE_REPORT_PERCENTAGE)

#if (VBAT_MEASURE_REPORT_STATE)
        dps_buf[len++] = TUYA_DP_STATUS_BATTERY_STATE;
        dps_buf[len++] = DT_ENUM;
        dps_buf[len++] = 0;
        dps_buf[len++] = 1;
        dps_buf[len++] = tbl_lock_vbat_percent_mapping_to_state(tysl_app_mgt_data_vbat_paras.reliable_percent);
#endif  // (VBAT_MEASURE_REPORT_STATE)

#ifdef TUYA_DP_STATUS_BATTERY_PERCENT_KIT
        dps_buf[len++] = TUYA_DP_STATUS_BATTERY_PERCENT_KIT;
        dps_buf[len++] = DT_RAW;
        dps_buf[len++] = 0;
        dps_buf[len++] = 2;
        dps_buf[len++] = (uint8_t)tbl_lock_get_vbat_percent(NULL);
        dps_buf[len++] = 0;
#endif

#ifdef TUYA_DP_STATUS_LOCK_STU
        dps_buf[len++] = TUYA_DP_STATUS_LOCK_STU;
        dps_buf[len++] = DT_BOOL;
        dps_buf[len++] = 0;
        dps_buf[len++] = 1;
        dps_buf[len++] = (tysl_app_mgt_data.lock_stu.bits1.already_unlock == 0) ? (FALSE) : (TRUE);
#endif

#ifdef TUYA_DP_STATUS_DOOR_STU
        dps_buf[len++] = TUYA_DP_STATUS_DOOR_STU;
        dps_buf[len++] = DT_ENUM;
        dps_buf[len++] = 0;
        dps_buf[len++] = 1;
        dps_buf[len++] = (tysl_app_mgt_data.lock_stu.bits1.door_unclosed_stu == 0) ? (DOOR_STU_OPENED) : (DOOR_STU_CLOSED);
#endif

#ifdef TUYA_DP_SETTING_ELECTRONIC_ANTI_LOCK
        dps_buf[len++] = TUYA_DP_SETTING_ELECTRONIC_ANTI_LOCK;
        dps_buf[len++] = DT_BOOL;
        dps_buf[len++] = 0;
        dps_buf[len++] = 1;
        dps_buf[len++] = tysl_app_mgt_data.electric_anti_lock_stu;
#endif

#ifdef TUYA_DP_SETTING_LOCAL_NAVIGATION_VOLUME
        dps_buf[len++] = TUYA_DP_SETTING_LOCAL_NAVIGATION_VOLUME;
        dps_buf[len++] = DT_ENUM;
        dps_buf[len++] = 0;
        dps_buf[len++] = 1;
        dps_buf[len++] = tysl_app_mgt_data.audio_volume;
#endif

#ifdef TUYA_DP_SETTING_DISTURB_MODE_STU
        /* disturb mode stu & timeslot */
        dps_buf[len++] = TUYA_DP_SETTING_DISTURB_MODE_STU;
        dps_buf[len++] = DT_BOOL;
        dps_buf[len++] = 0;
        dps_buf[len++] = 1;
        dps_buf[len++] = tysl_app_mgt_data.disturb_mode_stu;
#endif

#ifdef TUYA_DP_SETTING_DISTURB_MODE_TIMESLOT
        dps_buf[len++] = TUYA_DP_SETTING_DISTURB_MODE_TIMESLOT;
        dps_buf[len++] = DT_RAW;
        dps_buf[len++] = 0;
        dps_buf[len++] = 4;
        dps_buf[len++] = (uint8_t)(tysl_app_mgt_data.disturb_mode_start_timeslot / 60);
        dps_buf[len++] = (uint8_t)(tysl_app_mgt_data.disturb_mode_start_timeslot % 60);
        dps_buf[len++] = (uint8_t)(tysl_app_mgt_data.disturb_mode_end_timeslot / 60);
        dps_buf[len++] = (uint8_t)(tysl_app_mgt_data.disturb_mode_end_timeslot % 60);
#endif

#ifdef TUYA_DP_SETTING_LANGUAGE
        dps_buf[len++] = TUYA_DP_SETTING_LANGUAGE;
        dps_buf[len++] = DT_ENUM;
        dps_buf[len++] = 0;
        dps_buf[len++] = 1;
        dps_buf[len++] = tysl_app_mgt_data.lock_language;
#endif

#if (TUYA_M2M_MEDIA_FUNCTION_ENABLE)
        dps_buf[len++] = TUYA_DP_SETTING_PHOTO_MODE;
        dps_buf[len++] = DT_ENUM;
        dps_buf[len++] = 0;
        dps_buf[len++] = 1;
        dps_buf[len++] = tysl_app_mgt_data.photo_mode;
#endif

#if (TUYA_BLE_FILE_ENABLE)
        dps_buf[len++] = TUYA_DP_STATUS_VOICE_FILE;
        dps_buf[len++] = DT_RAW;
        dps_buf[len++] = 0;
        dps_buf[len++] = 7;

        UINT32_T file_ver;
        UINT16_T file_id;
        UINT8_T file_stu;

        file_stu = tbl_lock_get_voice_file_status(&file_id, &file_ver);
        dps_buf[len++] = file_id>>8;
        dps_buf[len++] = file_id;
        dps_buf[len++] = file_ver>>24;
        dps_buf[len++] = file_ver>>16;
        dps_buf[len++] = file_ver>>8;
        dps_buf[len++] = file_ver;
        dps_buf[len++] = file_stu;
#endif

#ifdef TUYA_DP_SETTING_AUTOLOCK_STU
        dps_buf[len++] = TUYA_DP_SETTING_AUTOLOCK_STU;
        dps_buf[len++] = DT_BOOL;
        dps_buf[len++] = 0;
        dps_buf[len++] = 1;
        dps_buf[len++] = tysl_app_mgt_data.autolock_stu;
#endif

#ifdef TUYA_DP_SETTING_AUTOLOCK_DURATION
        dps_buf[len++] = TUYA_DP_SETTING_AUTOLOCK_DURATION;
        dps_buf[len++] = DT_VALUE;
        dps_buf[len++] = 0;
        dps_buf[len++] = 4;
        UINT32_T temp = tysl_app_mgt_data.motor.sleep_duration / 1000;
        dps_buf[len++] = (uint8_t)(temp >> 24);
        dps_buf[len++] = (uint8_t)(temp >> 16);
        dps_buf[len++] = (uint8_t)(temp >> 8);
        dps_buf[len++] = (uint8_t)(temp);
#endif

#if (configCOMBINE_AUTH_ENABLE && TUYA_DP_SETTING_COMBINE_AUTH_TYPE)
        dps_buf[len++] = TUYA_DP_SETTING_COMBINE_AUTH_TYPE;
        dps_buf[len++] = DT_ENUM;
        dps_buf[len++] = 0;
        dps_buf[len++] = 1;
        dps_buf[len++] = tysl_app_mgt_data.combine_auth.mode_type;
#endif

#if (configSUPPORT_GUARD_MODE)
        dps_buf[len++] = TUYA_DP_SETTING_GUARD_MODE;
        dps_buf[len++] = DT_BOOL;
        dps_buf[len++] = 0;
        dps_buf[len++] = 1;
        dps_buf[len++] = tysl_app_mgt_data.guard_mode_stu;
#endif

#if (configSUPPORT_BLE_IBEACON)
        dps_buf[len++] = TUYA_DP_SETTING_NEAR_UNLOCK_MODE;
        dps_buf[len++] = DT_BOOL;
        dps_buf[len++] = 0;
        dps_buf[len++] = 1;
        dps_buf[len++] = tysl_app_mgt_data.ble_near_field_unlock_mode;

        dps_buf[len++] = TUYA_DP_SETTING_NEAR_UNLOCK_AUTOLOCK_DURATION;
        dps_buf[len++] = DT_ENUM;
        dps_buf[len++] = 0;
        dps_buf[len++] = 1;
        dps_buf[len++] = tysl_app_mgt_data.ble_near_field_unlock_autolock_duration;
#endif

#if (configSUPPORT_CHILD_LOCK_MODE && BUTTON_SENSOR_CHILD_LOCK && TUYA_DP_STATUS_CHILD_LOCK_STU)
        dps_buf[len++] = TUYA_DP_STATUS_CHILD_LOCK_STU;
        dps_buf[len++] = DT_BOOL;
        dps_buf[len++] = 0;
        dps_buf[len++] = 1;
        dps_buf[len++] = (tdl_bs_ops.get_state(BUTTON_SENSOR_CHILD_LOCK) == BUTTON_PUSH) ? TRUE : FALSE;
#endif

#if (configUSE_PHONEKEY_MODULE)
        dps_buf[len++] = TUYA_DP_SETTING_PHONEKEY_UNLOCK_MODE;
        dps_buf[len++] = DT_RAW;
        dps_buf[len++] = 0;
        dps_buf[len++] = 1;
        dps_buf[len++] = tysl_app_mgt_data.phonekey_func_stu;
#endif
        if (len > MAX_DP_DATA_LEN) {
            global_err_log_info("memory overflow be cause len > [%d], len: [%d]", MAX_DP_DATA_LEN, len);
        }
    }

    if (len != 0) {
        UINT8_T dps_report_type = (channel == BLE_CHANNEL) ? DP_SEND_TYPE_PASSIVE : DP_SEND_TYPE_ACTIVE;
        tbl_lock_dp_data_combine_report(channel, dps_report_type, dps_buf, len);
    }

    app_lock_log_info("[custom function] combine report dps data defined by developers");
    tal_free(dps_buf);
    return OPRT_OK;
}

