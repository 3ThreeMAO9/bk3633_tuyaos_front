/**
 * @file tbl_lock_dp_report.h
 * @brief This is tbl_lock_dp_report file
 * @version 1.0
 * @date 2021-09-10
 *
 * @copyright Copyright 2021-2023 Tuya Inc. All Rights Reserved.
 *
 */

#ifndef __TBL_LOCK_DP_REPORT_H__
#define __TBL_LOCK_DP_REPORT_H__

#include "tuya_cloud_types.h"
#include "tuya_error_code.h"
#include "tbl_lock_comm_def.h"

#ifdef __cplusplus
extern "C" {
#endif

/***********************************************************************
 ********************* constant ( macro and enum ) *********************
 **********************************************************************/
/*
 * Create ekeys result enum value
 */
typedef enum {
    ADD_EKEYS_SUCCESS  = 0,
    ADD_EKEYS_ERR_FP_CAPACITY_FULL,
    ADD_EKEYS_ERR_PWD_CAPACITY_FULL,
    ADD_EKEYS_ERR_NFC_CAPACITY_FULL,
    ADD_EKEYS_ERR_FACE_CAPACITY_FULL,
    ADD_EKEYS_ERR_TIMEOUT,
    ADD_EKEYS_ERR_REPORT,
    ADD_EKEYS_ERR_NON_LIVING_BODY,
    ADD_EKEYS_ERR_COVERAGE_SMALL,
    ADD_EKEYS_ERR_DRY_FINGERS,
    ADD_EKEYS_ERR_WET_FINGERS,
    ADD_EKEYS_ERR_COMMON,
} ENUM_ADD_EKEYS_RESULT;

/***********************************************************************
 ********************* struct ******************************************
 **********************************************************************/


/***********************************************************************
 ********************* variable ****************************************
 **********************************************************************/


/***********************************************************************
 ********************* function ****************************************
 **********************************************************************/
/**
 * @brief tbl_lock_dp_data_with_time_report
 *
 * @param[in] channel: channel
 * @param[in] timestamp: timestamp
 * @param[in] *p_data: *p_data
 * @param[in] len: len
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_dp_data_with_time_report(UINT8_T channel, UINT32_T timestamp, UINT8_T *p_data, UINT16_T len);

/**
 * @brief tbl_lock_dp_data_combine_report
 *
 * @param[in] channel: channel
 * @param[in] dps_report_type: dps_report_type
 * @param[in] *p_data: *p_data
 * @param[in] len: len
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_dp_data_combine_report(UINT8_T channel, UINT8_T dps_report_type, UINT8_T *p_data, UINT16_T len);

/**
 * @brief tbl_lock_dp_object_report
 *
 * @param[in] dp_id: dp_id
 * @param[in] dp_type: dp_type
 * @param[in] *dp_data: *dp_data
 * @param[in] dp_dlen: dp_dlen
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_dp_object_report(UINT8_T dp_id, UINT8_T dp_type, UINT8_T *dp_data, UINT16_T dp_dlen);

/**
 * @brief tbl_lock_dp_object_report_appoint_ble_panel
 *
 * @param[in] dp_id: dp_id
 * @param[in] dp_type: dp_type
 * @param[in] *dp_data: *dp_data
 * @param[in] dp_dlen: dp_dlen
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_dp_object_report_appoint_ble_panel(UINT8_T dp_id, UINT8_T dp_type, UINT8_T *dp_data, UINT16_T dp_dlen);

/**
 * @brief tbl_lock_dp_object_report_appoint_channel
 *
 * @param[in] channel: channel
 * @param[in] dp_id: dp_id
 * @param[in] dp_type: dp_type
 * @param[in] *dp_data: *dp_data
 * @param[in] dp_dlen: dp_dlen
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_dp_object_report_appoint_channel(UINT8_T channel, UINT8_T dp_id, UINT8_T dp_type, UINT8_T *dp_data, UINT16_T dp_dlen);

/**
 * @brief tbl_lock_dp_object_report_appoint_channel
 *
 * @param[in] conn_id: ble connect idx
 * @param[in] dp_id: dp_id
 * @param[in] dp_type: dp_type
 * @param[in] *dp_data: *dp_data
 * @param[in] dp_dlen: dp_dlen
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_dp_object_report_appoint_connidx(UINT8_T conn_idx, UINT8_T dp_id, UINT8_T dp_type, UINT8_T *dp_data, UINT16_T dp_dlen);

/**
 * @brief tbl_lock_dp_object_force_report
 *
 * @param[in] is_force: is_force
 * @param[in] dp_id: dp_id
 * @param[in] dp_type: dp_type
 * @param[in] *dp_data: *dp_data
 * @param[in] dp_dlen: dp_dlen
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_dp_object_force_report(BOOL_T is_force, UINT8_T dp_id, UINT8_T dp_type, UINT8_T *dp_data, UINT16_T dp_dlen);

/**
 * @brief tbl_lock_sync_dps_status_handler
 *
 * @param[in] channel: channel
 * @param[in] dp_nums: dp_nums
 * @param[in] *dpid_combine: *dpid_combine
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_sync_dps_status_handler(UINT8_T channel, UINT16_T dp_nums, VOID_T *dpid_combine);

/**
 * @brief tbl_lock_release_requst_ble_gw_connect_limit
 *
 * @param[in] NULL
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_release_requst_ble_gw_connect_limit(VOID_T);

/**
 * @brief tbl_lock_request_connect_cloud_pending
 *
 * @param[in] NULL
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_request_connect_cloud_pending(VOID_T);


#ifdef __cplusplus
}
#endif

#endif /* __TBL_LOCK_DP_REPORT_H__ */

