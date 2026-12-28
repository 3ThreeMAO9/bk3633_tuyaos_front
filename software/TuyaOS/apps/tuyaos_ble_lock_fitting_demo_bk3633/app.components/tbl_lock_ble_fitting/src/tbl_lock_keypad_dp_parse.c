/**
 * @file tbl_lock_keypad_dp_parse.c
 * @brief This is tbl_lock_keypad_dp_parse file
 * @version 1.0
 * @date 2021-09-10
 *
 * @copyright Copyright 2021-2023 Tuya Inc. All Rights Reserved.
 *
 */

#include "tuya_smartlock_config.h"

#include "tbl_lock_keypad_dp_parse.h"
#include "tbl_lock_fitting_storage.h"
#include "tbl_lock_include.h"

/***********************************************************************
 ********************* constant ( macro and enum ) *********************
 **********************************************************************/


/***********************************************************************
 ********************* struct ******************************************
 **********************************************************************/
typedef struct {
    ENUM_SETTING_ITEM_T setting_type;
    UINT8_T             dp_id;
} setting_dp_mapping_table_t;

/***********************************************************************
 ********************* variable ****************************************
 **********************************************************************/
#if (configUSE_BLE_MODULE || M2M_BLE_MODULE)
extern tuya_add_dp_report add_dp_report;
#endif

STATIC CONST setting_dp_mapping_table_t setting_dp_mapping_table[] = {
    {LOCK_VOICE_VOLUME,                 TUYA_DP_SETTING_VOLUME},
    {LOCK_VOICE_VOLUME,                 TUYA_DP_SETTING_KEY_PRESS_VOLUME},
    {LOCK_VOICE_VOLUME,                 TUYA_DP_SETTING_LOCAL_NAVIGATION_VOLUME},
    {LOCK_LANGUAGE,                     TUYA_DP_SETTING_LANGUAGE},
    {LOCK_COLSE_LOCK_VERIFY,            TUYA_DP_SETTING_LOCK_VERIFY_STU},
    {LOCK_COMBINE_AUTH_TYPE,            TUYA_DP_SETTING_COMBINE_AUTH_TYPE},
    {FITTING_SOUND,                     TUYA_DP_SETTING_FITTING_SOUND},
    {FITTING_OPEN_LOCK_POLICY,          TUYA_DP_SETTING_FITTING_OPEN_LOCK_POLICY},
};

/***********************************************************************
 ********************* function ****************************************
 **********************************************************************/
STATIC OPERATE_RET __dp_mapping_setting_item(UINT8_T dp_id, ENUM_SETTING_ITEM_T* setting_item)
{
    for (UINT8_T i=0; i< SIZEOF(setting_dp_mapping_table)/SIZEOF(setting_dp_mapping_table_t); i++) {
        if (dp_id == setting_dp_mapping_table[i].dp_id) {
            *setting_item = setting_dp_mapping_table[i].setting_type;
            return OPRT_OK;
        }
    }

    return OPRT_NOT_FOUND;
}

STATIC ENUM_CFG_EKEYS_RET tbl_lock_fitting_dp_add_btkey(tuya_add_btkey_type *info)
{   
    tbl_lock_fitting_bluetooth_key_write_data(0, (UINT8_T *)info, SIZEOF(tuya_add_btkey_type));

    return OP_CODE_SUCCESS;
}

STATIC ENUM_CFG_EKEYS_RET tbl_lock_fitting_dp_del_btkey(tuya_del_btkey_type *info)
{
    UINT8_T *pdata = (UINT8_T *)tal_malloc(SIZEOF(tuya_add_btkey_type));
    TUYA_LOCK_CHECK_NULL_RETURN(pdata, OPRT_MALLOC_FAILED);

    memset(pdata, 0, SIZEOF(tuya_add_btkey_type));
    tbl_lock_fitting_bluetooth_key_write_data(0, pdata, SIZEOF(tuya_add_btkey_type));

    tal_free(pdata);
    return OP_CODE_SUCCESS;
}

STATIC ENUM_CFG_EKEYS_RET tbl_lock_fitting_dp_cfg_btkey(tuya_cfg_btkey_type *info)
{
    tbl_lock_fitting_bluetooth_key_write_data(0, (UINT8_T *)info, SIZEOF(tuya_cfg_btkey_type));
    return OP_CODE_SUCCESS;
}

TYSL_EKEYS_ATTR_ERR_CODE tbl_lock_fitting_get_btkey_timeliness_attr(VOID_T)
{   
    tuya_add_btkey_type btkey_info;

    memset(&btkey_info, 0, SIZEOF(tuya_add_btkey_type));
    tbl_lock_fitting_bluetooth_key_read_data(0, (UINT8_T *)&btkey_info, SIZEOF(tuya_add_btkey_type));

    if ((tal_util_buffer_value_is_all_x((UINT8_T *)&btkey_info, SIZEOF(tuya_add_btkey_type), 0x00) == TRUE) || \
        (tal_util_buffer_value_is_all_x((UINT8_T *)&btkey_info, SIZEOF(tuya_add_btkey_type), 0xFF) == TRUE)) {
        return EKEYS_ATTR_IS_NOT_EXIST;
    }

    UINT32_T now_timestamp, period_min, n;
    tal_utc_date_t local_time;
    tal_rtc_time_get(&now_timestamp);
    
    // pending timeliness attr
    ekeys_attr_store_t ekeys_attr;
    tuya_timeliness_attr *attr_info = (tuya_timeliness_attr *)&btkey_info.time_attr;
    
    ekeys_attr.info.start_time      = DWORD_SWAP(attr_info->start_time);
    ekeys_attr.info.end_time        = DWORD_SWAP(attr_info->end_time);
    ekeys_attr.info.cycle_type      = attr_info->cycle_type;
    ekeys_attr.info.cycle_data      = DWORD_SWAP(attr_info->cycle_data);
    ekeys_attr.info.start_timeslot  = ((UINT16_T)(attr_info->start_timeslot[0]) * 60 + attr_info->start_timeslot[1]);
    ekeys_attr.info.end_timeslot    = ((UINT16_T)(attr_info->end_timeslot[0]) * 60 + attr_info->end_timeslot[1]);

    tbl_lock_log_info("btkey timeliness attr ->[%d-%d]-[%x-0x%x]-[%d-%d], ts=[%d]", \
                ekeys_attr.info.start_time, ekeys_attr.info.end_time, \
                ekeys_attr.info.cycle_type, ekeys_attr.info.cycle_data, \
                ekeys_attr.info.start_timeslot, ekeys_attr.info.end_timeslot, \
                now_timestamp);
    
    if (ekeys_attr.info.start_time > 0) {
        if (ekeys_attr.info.start_time > now_timestamp)
            return EKEYS_ATTR_START_TIME_ERR;
    }

    if (ekeys_attr.info.end_time > 0) {
        if (ekeys_attr.info.end_time < now_timestamp)
            return EKEYS_ATTR_END_TIME_ERR;
    }

    if (ekeys_attr.info.cycle_type > 0) {
        tal_utc_timestamp2date((now_timestamp + tysl_app_mgt_data.timezone*36), &local_time, 0);
        tbl_lock_log_info("local_time->[%d-%d-%d %d:%d:%d] [%d]", \
                    local_time.year, local_time.month, local_time.day, \
                    local_time.hour, local_time.min, local_time.sec, local_time.dayIndex);

        period_min = (local_time.hour*60 + local_time.min);
        if (ekeys_attr.info.cycle_type == CYCLE_TYPE_BY_DAY) {
            /* Cycle by every day */

        } else if (ekeys_attr.info.cycle_type == CYCLE_TYPE_BY_WEEK) {
            /* Cycle by specified days of week */
            n = local_time.dayIndex;
            if (((ekeys_attr.info.cycle_data >> n) & 0x01) != 0x01)
                return EKEYS_ATTR_PERIOD_ERR;
        } else if (ekeys_attr.info.cycle_type == CYCLE_TYPE_BY_MONTH) {
            /* Cycle by specified days of each month */
            n = local_time.month - 1;
            if (((ekeys_attr.info.cycle_data >> n) & 0x01) != 0x01)
                return EKEYS_ATTR_PERIOD_ERR;
        } else {
            return EKEYS_ATTR_PERIOD_ERR;
        }

        if (ekeys_attr.info.start_timeslot > period_min)
            return EKEYS_ATTR_PERIOD_START_TIME_ERR;
        else if (ekeys_attr.info.end_timeslot < period_min)
            return EKEYS_ATTR_PERIOD_END_TIME_ERR;
    }

    return EKEYS_ATTR_VERIFY_PASS;
}

OPERATE_RET tbl_lock_public_dp_parse(UINT8_T channel, VOID_T *dp_object)
{
    UINT8_T report[64] = {0};
    INT32_T err_code;
    OPERATE_RET ret = OPRT_OK;

    // tuya_dp_m2m_object_t *pdata = (tuya_dp_m2m_object_t *)(dp_object);
    // tbl_lock_log_info("dp data parse, dp_id->[%d] dp_tp->[%d] dp_len->[%d]", pdata->dp_id, pdata->dp_tp, pdata->dp_len);
    // tbl_lock_log_hexdump_info("dp_data", pdata->dp_data, pdata->dp_len);

//     switch (pdata->dp_id) {
//         case TUYA_DP_ADD_OLT: {
//             tuya_add_dp_type *add_dp_info = (tuya_add_dp_type *)(&pdata->dp_data[0]);

//             if (add_dp_info->step == ADD_STEP_START) {

//                 /* pending current is adding */
// #if (configUSE_FP_MODULE)
//                 if (tysl_app_mgt_data.fp.cur_stu == BM_WORK_MODE_ENROLL) {
//                     tuya_add_dp_report conflict_report;

//                     memcpy(&conflict_report.slave_id, &add_dp_info->slave_id, 7);

//                     conflict_report.step        = ADD_STEP_START;
//                     conflict_report.capture_cnt = 1;
//                     conflict_report.reslut      = ADD_RET_RSV;
//                     tbl_lock_dp_object_report(TUYA_DP_ADD_OLT, DT_RAW, (UINT8_T *)&conflict_report, SIZEOF(tuya_add_dp_report));

//                     conflict_report.step        = ADD_STEP_FAILED;
//                     conflict_report.capture_cnt = ADD_STEP_FINISH;
//                     conflict_report.reslut      = ADD_ERR_FP_BEING_ENROLL;
//                     tbl_lock_dp_object_report(TUYA_DP_ADD_OLT, DT_RAW, (UINT8_T *)&conflict_report, SIZEOF(tuya_add_dp_report));
//                     return ret;
//                 }
// #endif

// #if (configUSE_NFC_MODULE)
//                 if (tysl_app_mgt_data.nfc_cur_stu == NFC_WORK_MODE_BONDING) {
//                     tuya_add_dp_report conflict_report;

//                     memcpy(&conflict_report.slave_id, &add_dp_info->slave_id, 7);

//                     conflict_report.step        = ADD_STEP_START;
//                     conflict_report.capture_cnt = 1;
//                     conflict_report.reslut      = ADD_RET_RSV;
//                     tbl_lock_dp_object_report(TUYA_DP_ADD_OLT, DT_RAW, (UINT8_T *)&conflict_report, SIZEOF(tuya_add_dp_report));

//                     conflict_report.step        = ADD_STEP_FAILED;
//                     conflict_report.capture_cnt = ADD_STEP_FINISH;
//                     conflict_report.reslut      = ADD_ERR_NFC_BEING_BONDING;
//                     tbl_lock_dp_object_report(TUYA_DP_ADD_OLT, DT_RAW, (UINT8_T *)&conflict_report, SIZEOF(tuya_add_dp_report));
//                     return ret;
//                 }
// #endif

//                 /* cache add dp info used for reply */
//                 memcpy(&add_dp_report.slave_id, &add_dp_info->slave_id, 7);
//                 add_dp_report.capture_cnt = 1;
//                 add_dp_report.reslut = 0;

//                 err_code = tbl_lock_common_online_dp_add_ekeys_handler(add_dp_info);
//                 tbl_lock_log_info("add open lock type dp, err code->[%d]", err_code);

//                 if (err_code != ADD_ERR_NULL) {
//                     tbl_lock_dp_response_add_ekeys_stu(ADD_STEP_START, add_dp_report.capture_cnt, ADD_RET_RSV, ADD_RET_RSV);

//                     tbl_lock_dp_response_add_ekeys_stu(ADD_STEP_FAILED, ADD_STEP_FINISH, err_code, ADD_RET_RSV);
//                 } else if (add_dp_info->open_lock_type != OPEN_LOCK_TYPE_PWD) {
//                     tbl_lock_dp_response_add_ekeys_stu(ADD_STEP_START, add_dp_report.capture_cnt, ADD_RET_RSV, ADD_RET_RSV);
//                 } else {
//                     tbl_lock_dp_response_add_ekeys_stu(ADD_STEP_FINISH, 0x00, ADD_RET_RSV, ADD_RET_RSV);
//                 }
//             } else if (add_dp_info->step == ADD_STEP_APP_CANCEL) {
//                 /* cache add dp info used for reply */
//                 memcpy(&add_dp_report.slave_id, &add_dp_info->slave_id, 7);
//                 add_dp_report.capture_cnt = 1;
//                 add_dp_report.reslut = 0;

//                 tbl_lock_common_online_dp_cancel_add_ekeys((ENUM_OPEN_LOCK_EKEYS_TYPE)add_dp_info->open_lock_type);
//                 tbl_lock_dp_response_add_ekeys_stu(ADD_STEP_APP_CANCEL, 0x00, ADD_RET_FAILED, ADD_RET_RSV);
//             }
//         } break;

//         case TUYA_DP_CFG_OLT: {
//             tuya_cfg_dp_type *cfg_dp_info = (tuya_cfg_dp_type *)(&pdata->dp_data[0]);

//             err_code = tbl_lock_common_online_dp_config_ekeys(cfg_dp_info);
//             tbl_lock_log_info("cfg open lock type dp, err code->[%d]", err_code);

//             memcpy(report, &cfg_dp_info->slave_id, 7);
//             report[7] = cfg_dp_info->open_lock_cnt;
//             report[8] = (err_code == OP_CODE_SUCCESS) ? (TY_CFG_SUCCESS) : (TY_CFG_FAILED);
//             tbl_lock_dp_object_report(TUYA_DP_CFG_OLT, DT_RAW, report, 9);
//         } break;

//         case TUYA_DP_DEL_OLT: {
//             tuya_del_dp_type *del_dp_info = (tuya_del_dp_type *)(&pdata->dp_data[0]);
//             err_code = tbl_lock_common_online_dp_delete_ekeys(del_dp_info);
//             tbl_lock_log_info("del open lock type dp, err code->[%d]", err_code);

//             memcpy(report, del_dp_info, 8);
//             report[8] = (err_code == OP_CODE_SUCCESS) ? (TY_DEL_SUCCESS) : (TY_DEL_FAILED);
//             tbl_lock_dp_object_report(TUYA_DP_DEL_OLT, DT_RAW, report, 9);
//         } break;

//         case TUYA_DP_SYNC_ALL_OPEN_LOCK_TYPE_LIST: {
//             tbl_lock_log_info("sync all open lock type", pdata->dp_data, pdata->dp_len);
//             tbl_lock_common_online_dp_sync_all_ekeys_list(pdata->dp_data, pdata->dp_len);
//         } break;

// #if (configUSE_PWD_MODULE)
//         case TUYA_DP_ADD_TEMPORARY_PWD: {
//             UINT16_T malloc_pwd_sn;
//             tuya_add_tmp_pwd_type_with_type *add_tmp_pwd_info = (tuya_add_tmp_pwd_type_with_type *)(&pdata->dp_data[0]);

//             err_code = tbl_lock_common_online_dp_add_temporary_pwd_with_type(add_tmp_pwd_info, &malloc_pwd_sn);
//             tbl_lock_log_info("add temporary pwd, err code->[%d]", err_code);

//             memcpy(report, &pdata->dp_data[0], 2);
//             if (err_code == OP_CODE_SUCCESS) {
//                 report[2] = (UINT8_T)malloc_pwd_sn;
//                 report[3] = TY_OP_TMP_PWD_SUCCESS;
//             } else if (err_code == OP_CODE_ERR_PWDSN_CAPACITY_FULL) {
//                 report[2] = 0xFF;
//                 report[3] = TY_OP_TMP_PWDSN_CAPACITY_FULL;
//             } else {
//                 report[2] = 0xFF;
//                 report[3] = TY_OP_TMP_PWD_FAILED;
//             }

//             tbl_lock_dp_object_report(pdata->dp_id, DT_RAW, report, 4);
//         } break;

//         case TUYA_DP_DEL_TEMPORARY_PWD: {
//             err_code = tbl_lock_common_online_dp_del_temporary_pwd(pdata->dp_data[2]);
//             tbl_lock_log_info("del temporary pwd, err code->[%d]", err_code);

//             memcpy(report, &pdata->dp_data[0], 3);
//             report[3] = (err_code == OP_CODE_SUCCESS) ? (TY_OP_TMP_PWD_SUCCESS) : (TY_OP_TMP_PWD_FAILED);

//             tbl_lock_dp_object_report(pdata->dp_id, DT_RAW, report, 4);
//         } break;

//         case TUYA_DP_CFG_TEMPORARY_PWD: {
//             tuya_cfg_tmp_pwd_type *cfg_tmp_pwd_info = (tuya_cfg_tmp_pwd_type *)(&pdata->dp_data[0]);

//             err_code = tbl_lock_common_online_dp_cfg_temporary_pwd_with_type(cfg_tmp_pwd_info);
//             tbl_lock_log_info("cfg temporary pwd, err code->[%d]", err_code);

//             memcpy(report, &pdata->dp_data[0], 3);
//             report[3] = (err_code == OP_CODE_SUCCESS) ? (TY_OP_TMP_PWD_SUCCESS) : (TY_OP_TMP_PWD_FAILED);

//             tbl_lock_dp_object_report(pdata->dp_id, DT_RAW, report, 4);
//         } break;
// #endif

//         case TUYA_DP_ADD_BLUETOOTH_KEY: {
//             tuya_add_btkey_type *add_info = (tuya_add_btkey_type *)(&pdata->dp_data[0]);
//             err_code = tbl_lock_fitting_dp_add_btkey(add_info);

//             memcpy(report, &pdata->dp_data[0], 21);
//             report[21] = (err_code == OP_CODE_SUCCESS) ? (0x00) : (0x01);
//             tbl_lock_dp_object_report(pdata->dp_id, DT_RAW, report, 22);
//         } break;

//         case TUYA_DP_DEL_BLUETOOTH_KEY: {
//             tuya_del_btkey_type *del_info = (tuya_del_btkey_type *)(&pdata->dp_data[0]);
//             err_code = tbl_lock_fitting_dp_del_btkey(del_info);

//             memcpy(report, &pdata->dp_data[0], 2);
//             report[2] = (err_code == OP_CODE_SUCCESS) ? (0x00) : (0x01);
//             tbl_lock_dp_object_report(pdata->dp_id, DT_RAW, report, 3);
//         } break;

//         case TUYA_DP_CFG_BLUETOOTH_KEY: {
//             tuya_cfg_btkey_type *cfg_info = (tuya_cfg_btkey_type *)(&pdata->dp_data[0]);
//             err_code = tbl_lock_fitting_dp_cfg_btkey(cfg_info);

//             memcpy(report, &pdata->dp_data[0], 21);
//             report[21] = (err_code == OP_CODE_SUCCESS) ? (0x00) : (0x01);
//             tbl_lock_dp_object_report(pdata->dp_id, DT_RAW, report, 22);
//         } break;

// #if (configUSE_OFFLINE_PWD)
//         case TUYA_DP_SETTING_SYNC_OFFLINE_PWD_T0: {
//             if (pdata->dp_len != 10) {
//                 tbl_lock_log_info("sync t0, dp len err");
//                 return  OPRT_INVALID_PARM;
//             }

//             UINT32_T t0 = 0;
//             for (INT32_T i=0; i<10; i++) {
//                 t0 = (t0*10) + (pdata->dp_data[i] - '0');
//             }

//             tbl_lock_log_info("calc t0->[%d]", t0);
//             tbl_lock_import_offline_pwd_reference_time_t0(t0);

//             tbl_lock_dp_object_report(pdata->dp_id, DT_STRING, pdata->dp_data, 10);
//         } break;
// #endif

//         // device setting class
// #if (configCOMBINE_AUTH_ENABLE)
//         case TUYA_DP_SETTING_COMBINE_AUTH_TYPE:
// #endif //(configCOMBINE_AUTH_ENABLE)
//         case TUYA_DP_SETTING_FITTING_SOUND:
//         case TUYA_DP_SETTING_FITTING_OPEN_LOCK_POLICY:
//         case TUYA_DP_SETTING_VOLUME:
//         case TUYA_DP_SETTING_KEY_PRESS_VOLUME:
//         case TUYA_DP_SETTING_LOCAL_NAVIGATION_VOLUME:
//         case TUYA_DP_SETTING_LANGUAGE:
//         case TUYA_DP_SETTING_DISPLAY_WELCOME_SPEECH:
//         case TUYA_DP_SETTING_LOCK_VERIFY_STU: {
//             ENUM_SETTING_ITEM_T setting_item;
//             if (OPRT_OK != __dp_mapping_setting_item(pdata->dp_id, &setting_item))
//                 break;

//             tbl_lock_settings_common_setting(setting_item, pdata->dp_data);
//             tbl_lock_dp_object_report_appoint_channel(channel, pdata->dp_id,  pdata->dp_tp, pdata->dp_data, pdata->dp_len);
//         } break;

//         // custom dps
//         case TUYA_DP_SETTING_GUIDE_FUNCTION:
//         case TUYA_DP_SETTING_CUSTOM_CONTROL:
//         case TUYA_DP_SETTING_CUSTOM_FUNCTION: {
//             tbl_lock_dp_custom_dps_parse(pdata->dp_id, pdata->dp_tp, pdata->dp_data, pdata->dp_len);
//         } break;

//         default: {
//             tbl_lock_log_info("unknow dp = [%d]", pdata->dp_id);
//         } break;
//     }

    return ret;
}

