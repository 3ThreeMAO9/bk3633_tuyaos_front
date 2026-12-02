/**
 * @file tbl_blec_protocol_cmd_proc.h
 * @brief This is tbl_blec_protocol_cmd_proc file
 * @version 1.0
 * @date 2021-09-10
 *
 * @copyright Copyright 2021-2023 Tuya Inc. All Rights Reserved.
 *
 */

#ifndef __TBL_BLEC_PROTOCOL_CMD_PROC_H__
#define __TBL_BLEC_PROTOCOL_CMD_PROC_H__

#include "tuya_cloud_types.h"
#include "tuya_error_code.h"

#include "tbl_blec_def.h"
#include "tbl_blec_event_control.h"

#ifdef __cplusplus
extern "C" {
#endif

/***********************************************************************
 ********************* constant ( macro and enum ) *********************
 **********************************************************************/


/***********************************************************************
 ********************* struct ******************************************
 **********************************************************************/
#pragma pack(1)
// 0x0000
typedef struct {
    UINT16_T    firmware_version1;
    UINT16_T    protocol_version;
    UINT8_T     flag;
    UINT8_T     bind;
    UINT8_T     dev_rand[6];
    UINT16_T    hardware_version1;
    UINT8_T     register_key[16];
    UINT8_T     reserved1[16];

    UINT8_T     firmware_version2[3];
    UINT8_T     hardware_version2[3];
    UINT16_T    com_ability;
    UINT8_T     flag2;

    UINT8_T     virtual_id[22];
    UINT8_T     mcu_fw_version[3];
    UINT8_T     mcu_hw_version[3];
    UINT8_T     wifi_flag;
    UINT8_T     reserved3;
    UINT8_T     device_ability[3];
    UINT8_T     device_addr_type;
    UINT8_T     device_addr[6];

    UINT8_T     fw_key_len;
    UINT8_T     fw_key[16];

    UINT8_T     reserved[];
} protocol_cmd_0001_rsp_dev_info_t;

// 0x0001
typedef struct {
    UINT8_T device_id[DEVICE_ID_LEN];
    UINT8_T login_key[LOGIN_KEY_LEN];
    UINT8_T device_virtual_id[DEVICE_VIRTUAL_ID_LEN];
    UINT8_T beacon_key_len;
    //UINT8_T beacon_key[];
    UINT8_T src_type;
    UINT8_T login_key_v2[LOGIN_KEY_V2_LEN];
    UINT8_T secret_key[SECRET_KEY_LEN];
    UINT8_T verify_key[4];
} blec_pair_request_data_t;

// 0x0002
typedef struct {
    UINT8_T state;
} protocol_cmd_0002_rsp_t;

// 0x0027
typedef struct {
    UINT8_T version;
    UINT32_T r_sn;
    UINT8_T state;
} protocol_cmd_0027_rsp_t;
#pragma pack()

/***********************************************************************
 ********************* variable ****************************************
 **********************************************************************/


/***********************************************************************
 ********************* function ****************************************
 **********************************************************************/

/**
 * @brief tbl_blec_protocol_command_process
 *
 * @param[in] *p_evt: *p_evt
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T tbl_blec_protocol_command_process(tbl_blec_protocol_cmd_t *p_evt);

/**
 * @brief tbl_blec_command_transfer_dp
 *
 * @param[in] conn_handle: conn_handle
 * @param[in] pv: pv
 * @param[in] *p_data: *p_data
 * @param[in] data_len: data_len
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_blec_command_transfer_dp(UINT16_T conn_handle, UINT8_T pv, UINT8_T *p_data, UINT32_T data_len);

/**
 * @brief tbl_blec_command_dps_query
 *
 * @param[in] conn_handle: conn_handle
 * @param[in] *p_data: *p_data
 * @param[in] data_len: data_len
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_blec_command_dps_query(UINT16_T conn_handle, UINT8_T *p_data, UINT32_T data_len);

/**
 * @brief tbl_blec_command_device_unbind
 *
 * @param[in] conn_handle: conn_handle
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_blec_command_device_unbind(UINT16_T conn_handle);

/**
 * @brief tbl_blec_command_device_reset
 *
 * @param[in] conn_handle: conn_handle
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_blec_command_device_reset(UINT16_T conn_handle);


#ifdef __cplusplus
}
#endif

#endif /* __TBL_BLEC_PROTOCOL_CMD_PROC_H__ */

