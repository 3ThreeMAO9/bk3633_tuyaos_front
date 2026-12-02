/**
 * @file tbl_lock_record_mgr.h
 * @brief This is tbl_lock_record_mgr file
 * @version 1.0
 * @date 2021-09-10
 *
 * @copyright Copyright 2021-2023 Tuya Inc. All Rights Reserved.
 *
 */

#ifndef __TBL_LOCK_RECORD_MGR_H__
#define __TBL_LOCK_RECORD_MGR_H__

#include "tuya_cloud_types.h"
#include "tuya_error_code.h"
#include "tbl_lock_storage.h"
#include "tbl_lock_dp_parse.h"

#ifdef __cplusplus
extern "C" {
#endif

/***********************************************************************
 ********************* constant ( macro and enum ) *********************
 **********************************************************************/
#define STORAGE_RECORD_HDR_MAGICNUM         ( 0x11223344 )
#define STORAGE_RECORD_QUEUE_MAXSIZE        ( STORAGE_RECORD_MAX_ITEMS )
#define RETRANSMIT_RECORD_TIMES             ( 3 )

typedef enum {
    CLOSE_LOCK_TYPE_APP_REMOTE = 1,
    CLOSE_LOCK_TYPE_AUDIO,
    CLOSE_LOCK_TYPE_GEOFENCING,
    CLOSE_LOCK_TYPE_APP_LOCAL,
    CLOSE_LOCK_TYPE_BLE_PARTS,
    CLOSE_LOCK_TYPE_AUTO_LOCK,
    CLOSE_LOCK_TYPE_MANUAL_LOCK,

    CLOSE_LOCK_TYPE_MAX,
} ENUM_CLOSE_LOCK_RECORD_TYPE;

/**@brief   all advanced svrvice callback event. */
typedef enum {
    OFFLINE_TYPE_OPENLOCK = 0,
    OFFLINE_TYPE_CLEAR_ONE,
    OFFLINE_TYPE_CLEAR_ALL
} ENUM_OFFLINE_PWD_TYPE;

typedef UINT8_T ENUM_ALARM_TYPE;

/***********************************************************************
 ********************* struct ******************************************
 **********************************************************************/
#pragma pack(1)
typedef union _record_transmit_condition_type {
    UINT8_T data;
    struct {
        UINT8_T transmit_occupy_stu :1;
        UINT8_T major_connect_stu   :1;
        UINT8_T ble_connect_stu     :1;
        UINT8_T bit3                :1;
        UINT8_T bit4                :1;
        UINT8_T bit5                :1;
        UINT8_T bit6                :1;
        UINT8_T bit7                :1;
    } bits1;
} record_transmit_condition_type;
#pragma pack()

#pragma pack(1)
typedef struct _record_transmit_info_type {
    record_transmit_condition_type condition;

    storage_record_type record;
    UINT32_T            transmit_dst_addr;
    UINT8_T             need_storage;
    UINT8_T             need_modify_rdptr;
    UINT16_T            cur_rd_ptr;
    UINT8_T             cur_transmit_reply;
    UINT8_T             cur_transmit_failed_cnt;
    UINT32_T            total_transmit_failed_cnt;
} record_transmit_info_type;
#pragma pack()

#pragma pack(1)
typedef struct {
    UINT8_T auth_type;
    UINT8_T record_dpid;
} auth_type_with_record_dpid_mapping_table_t;
#pragma pack()

/***********************************************************************
 ********************* variable ****************************************
 **********************************************************************/


/***********************************************************************
 ********************* function ****************************************
 **********************************************************************/
/**
 * @brief tbl_lock_record_push_record_simply
 *
 * @param[in] user_id: user_id
 * @param[in] dp_id: dp_id
 * @param[in] dp_type: dp_type
 * @param[in] *dp_data: *dp_data
 * @param[in] dp_dlen: dp_dlen
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_record_push_record_simply(UINT8_T user_id, UINT8_T dp_id, UINT8_T dp_type, UINT8_T *dp_data, UINT8_T dp_dlen);

/**
 * @brief tbl_lock_record_push_record_force_storage
 *
 * @param[in] user_id: user_id
 * @param[in] dp_id: dp_id
 * @param[in] dp_type: dp_type
 * @param[in] *dp_data: *dp_data
 * @param[in] dp_dlen: dp_dlen
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_record_push_record_force_storage(UINT8_T user_id, UINT8_T dp_id, UINT8_T dp_type, UINT8_T *dp_data, UINT8_T dp_dlen);

/**
 * @brief tbl_lock_record_push_auth_record
 *
 * @param[in] user_id: user_id
 * @param[in] auth_type: auth_type
 * @param[in] assist_data: assist_data
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_record_push_auth_record(UINT8_T user_id, ENUM_OPEN_LOCK_METHOD_TYPE auth_type, UINT32_T assist_data);

/**
 * @brief tbl_lock_record_push_closelock_record
 *
 * @param[in] closed_type: closed_type
 * @param[in] user_id: user_id
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_record_push_closelock_record(ENUM_CLOSE_LOCK_RECORD_TYPE closed_type, UINT8_T user_id);

/**
 * @brief tbl_lock_record_push_closelock_record
 *
 * @param[in] closed_type: closed_type
 * @param[in] user_id: user_id
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tuya_m2m_push_offline_pwd_record(ENUM_OFFLINE_PWD_TYPE offline_pwd_type, UINT8_T *code, UINT16_T code_len);

/**
 * @brief tbl_lock_record_push_alarm_record
 *
 * @param[in] alarm_type: alarm_type
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_record_push_alarm_record(ENUM_ALARM_TYPE alarm_type);

/**
 * @brief tbl_lock_record_push_doorbell_record
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_record_push_doorbell_record(VOID_T);

/**
 * @brief tbl_lock_record_event_handler
 *
 * @param[in] *event: *event
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_record_event_handler(VOID_T *event);

/**
 * @brief tbl_lock_record_mgr_init
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_record_mgr_init(VOID_T);


#ifdef __cplusplus
}
#endif

#endif /* __TBL_LOCK_RECORD_MGR_H__ */

