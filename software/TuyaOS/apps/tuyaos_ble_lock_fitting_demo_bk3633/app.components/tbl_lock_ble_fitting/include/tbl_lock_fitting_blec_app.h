/**
 * @file tbl_lock_fitting_blec_app.h
 * @brief This is tbl_lock_fitting_blec_app file
 * @version 1.0
 * @date 2021-09-10
 *
 * @copyright Copyright 2021-2023 Tuya Inc. All Rights Reserved.
 *
 */

#ifndef __TBL_LOCK_FITTING_BLEC_APP_H__
#define __TBL_LOCK_FITTING_BLEC_APP_H__

#include "tbl_blec_include.h"

#ifdef __cplusplus
extern "C" {
#endif

/***********************************************************************
 ********************* constant ( macro and enum ) *********************
 **********************************************************************/
#define DEFAULT_MATCH_SLAVEID        ( -1 )

typedef enum {
    FIELD_OPEN_LOCK_POLICY,
    FIELD_MULTIPLE_OPEN_FLAG,
    FIELD_OPRT_INFO,
} ENUM_FITTING_APP_MGR_FIELD;

typedef enum {
    APP_PRE_CONN_IDLE = 0,
    APP_PRE_CONN_CONNECTING,
    APP_PRE_CONN_CONNECTED,
    APP_PRE_CONN_DISCONNECTING,
} ENUM_FITTING_APP_PRE_CONN_STATUS;

/***********************************************************************
 ********************* struct ******************************************
 **********************************************************************/
#pragma pack(1)
typedef struct {
    UINT8_T  operation;         //!< operate action. 0-lock, 1-unlock
    UINT8_T  oprt_meth;         //!< operate method, the value is equal to the accessory record dp_id value.
    UINT32_T oprt_timestamp;    //!< operate unix timestamp
    UINT8_T  oprt_meth_info_len;//!< operate detail info date length
    UINT8_T  oprt_meth_info[64];//!< operate detail info, the value is equal to the accessory record dp_data value.
} fitting_oprt_lock_info_t;
#pragma pack()

#pragma pack(1)
typedef struct {
    UINT8_T open_lock_policy;   //!< used for fitting dev, 0-multiple 1-single
    UINT8_T multiple_open_flag;
    
    ENUM_FITTING_APP_PRE_CONN_STATUS pre_conn_status;
    UINT16_T pre_conn_handle;
    fitting_oprt_lock_info_t oprt_info;
} fitting_app_mgt_type;
#pragma pack()

#pragma pack(1)
typedef struct {
    UINT8_T dp_id;
    UINT8_T dp_type;
    UINT8_T dp_data_len;
    UINT8_T dp_data[];
} dp_data_type_t;

typedef struct {
    UINT16_T master_id;
    UINT16_T slave_id;
    UINT8_T  master_srand[8];
    UINT8_T  operation;
    UINT32_T timestamp;
    UINT8_T  open_meth;
//    UINT8_T  open_meth_info[256];// current max: 16(offline_pwd)
    UINT8_T  open_meth_info[52];// current max: 16, union dp_data 64
} dp71_cmd_t;

typedef struct {
    UINT16_T master_id;
    UINT16_T slave_id;
    UINT8_T  master_srand[8];
    UINT8_T  operation;
    UINT32_T timestamp;
    UINT8_T  open_meth;
    UINT8_T  result;
} dp71_rsp_t;

typedef struct {
    UINT8_T  dp_id;
    UINT8_T  dp_type;
    UINT8_T  dp_data_len;

    union {
        UINT8_T     dp_data[64];
        dp71_cmd_t  cmd;
        dp71_rsp_t  rsp;
    };
} dp71_pv3_t;

typedef struct {
    UINT8_T  dp_id;
    UINT8_T  dp_type;
    UINT16_T dp_data_len;

    union {
        UINT8_T     dp_data[64];
        dp71_cmd_t  cmd;
        dp71_rsp_t  rsp;
    };
} dp71_pv4_t;

typedef union {
    dp71_pv3_t cmd_pv3;
    dp71_pv4_t cmd_pv4;
} dp71_pv_t;

#pragma pack()

/***********************************************************************
 ********************* variable ****************************************
 **********************************************************************/


/***********************************************************************
 ********************* function ****************************************
 **********************************************************************/

/**
 * @brief tbl_lock_fitting_blec_app_passthrough_data_handler
 *
 * @param[in] *buf: *buf
 * @param[in] size: size
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_fitting_blec_app_passthrough_data_handler(VOID_T *buf, UINT32_T size);

/**
 * @brief tbl_lock_fitting_blec_app_set_info
 *
 * @param[in] field:
 * @param[in] *data:
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_fitting_blec_app_set_info(ENUM_FITTING_APP_MGR_FIELD field, VOID_T *data);

/**
 * @brief tbl_lock_fitting_blec_app_connect_policy
 *
 * @param[in] appoint_slave_id:
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_fitting_blec_app_connect_policy(INT32_T appoint_slave_id);

/**
 * @brief tbl_lock_fitting_blec_app_pre_connect_req
 *
 * @param[in] param: void
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_fitting_blec_app_pre_connect_req(VOID_T);

/**
 * @brief tbl_lock_fitting_blec_app_unlock_policy
 *
 * @param[in] param: appoint_slave_id
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_fitting_blec_app_unlock_policy(INT32_T appoint_slave_id);

/**
 * @brief tbl_lock_fitting_blec_app_init
 *
 * @param[in] param: oprt_timeout_period
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_fitting_blec_app_init(blec_oprt_timeout_period_t *oprt_timeout_period);

#ifdef __cplusplus
}
#endif

#endif /* __TBL_LOCK_FITTING_BLEC_APP_H__ */

