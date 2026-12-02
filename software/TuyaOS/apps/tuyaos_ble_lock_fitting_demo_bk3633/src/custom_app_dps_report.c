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

#ifdef TUYA_DP_SETTING_VOLUME
        dps_buf[len++] = TUYA_DP_SETTING_VOLUME;
        dps_buf[len++] = DT_ENUM;
        dps_buf[len++] = 0;
        dps_buf[len++] = 1;
        dps_buf[len++] = tysl_app_mgt_data.audio_volume;
#endif

#ifdef TUYA_DP_SETTING_LOCAL_NAVIGATION_VOLUME
        dps_buf[len++] = TUYA_DP_SETTING_LOCAL_NAVIGATION_VOLUME;
        dps_buf[len++] = DT_ENUM;
        dps_buf[len++] = 0;
        dps_buf[len++] = 1;
        dps_buf[len++] = tysl_app_mgt_data.audio_volume;
#endif

#ifdef TUYA_DP_SETTING_LANGUAGE
        dps_buf[len++] = TUYA_DP_SETTING_LANGUAGE;
        dps_buf[len++] = DT_ENUM;
        dps_buf[len++] = 0;
        dps_buf[len++] = 1;
        dps_buf[len++] = tysl_app_mgt_data.lock_language;
#endif

#if (configCOMBINE_AUTH_ENABLE && TUYA_DP_SETTING_COMBINE_AUTH_TYPE)
        dps_buf[len++] = TUYA_DP_SETTING_COMBINE_AUTH_TYPE;
        dps_buf[len++] = DT_ENUM;
        dps_buf[len++] = 0;
        dps_buf[len++] = 1;
        dps_buf[len++] = tysl_app_mgt_data.combine_auth.mode_type;
#endif

#if (TUYA_DP_SETTING_FITTING_OPEN_LOCK_POLICY)
        dps_buf[len++] = TUYA_DP_SETTING_FITTING_OPEN_LOCK_POLICY;
        dps_buf[len++] = DT_ENUM;
        dps_buf[len++] = 0;
        dps_buf[len++] = 1;
        dps_buf[len++] = tysl_app_mgt_data.fitting_open_lock_policy;
#endif

        if (len > MAX_DP_DATA_LEN) {
            global_err_log_info("memory overflow be cause len > [%d], len: [%d]", MAX_DP_DATA_LEN, len);
        }
    }

    if (len != 0) {
        tbl_lock_dp_data_combine_report(channel, DP_SEND_TYPE_PASSIVE, dps_buf, len);
    }

    app_lock_log_info("[custom function] combine report dps data defined by developers");
    tal_free(dps_buf);
    return OPRT_OK;
}

