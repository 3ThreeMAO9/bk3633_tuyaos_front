/**
 * @file tbl_blec_event_control.h
 * @brief This is tbl_blec_event_control file
 * @version 1.0
 * @date 2021-09-10
 *
 * @copyright Copyright 2021-2023 Tuya Inc. All Rights Reserved.
 *
 */

#ifndef __TBL_BLEC_EVENT_CONTROL_H__
#define __TBL_BLEC_EVENT_CONTROL_H__

#include "tuya_cloud_types.h"
#include "tuya_error_code.h"

#include "tbl_blec_def.h"

#ifdef __cplusplus
extern "C" {
#endif

/***********************************************************************
 ********************* constant ( macro and enum ) *********************
 **********************************************************************/
#define tbl_blec_event_send_assert(event, evt_id)\
do{\
    if (tbl_blec_event_send(event) != 0)\
        BLEC_LOG_ERR("tbl blec send event err, evtid=%d.", evt_id);\
}while (0)

typedef enum {
    BLEC_EVT_GATT_CONNECT_REQ = 0,
    BLEC_EVT_GATT_RECONNECT,
    BLEC_EVT_GATT_CONNECTED,
    BLEC_EVT_DISCOVERY_COMPLETE,
    BLEC_EVT_GATT_CONNECTED_DISCOVERY,
    BLEC_EVT_GATT_DISCONNECT_REQ,
    BLEC_EVT_GATT_DISCONNECTED,
    BLEC_EVT_GATT_MTU_EXCHANGE_RSP,
    BLEC_EVT_GATT_NOTIFY_RX,
    BLEC_EVT_PROTOCOL_CMD_RX,

    BLEC_EVT_SCAN_UPDATE_PEER_INFO,

    // 配网逻辑
    BLEC_EVT_GET_INFO,
    BLEC_EVT_PAIR_REQ,

    // 业务逻辑
    BLEC_EVT_GATT_WRITE_TRANSFER,
    BLEC_EVT_RECV_DP_DATA_FROM_SLAVE,
} BLEC_EVT_T;

typedef enum {
    BLEC_OPRT_TIMEOUT_EVT_SCAN = 0,
    BLEC_OPRT_TIMEOUT_EVT_GAP_CONNECT,
    BLEC_OPRT_TIMEOUT_EVT_SESSION_COMMUNICATE,
} BLEC_OPRT_TIMEOUT_EVT_T;

/***********************************************************************
 ********************* struct ******************************************
 **********************************************************************/
typedef struct {
    BLEC_EVT_T event;
    void (*event_handler)(void *evt);
} blec_evt_hdr_t;

typedef struct {
    TAL_BLE_ADDR_T peer_addr;
    TAL_BLE_CONN_PARAMS_T conn_param;
} tbl_blec_connect_req_t;

typedef struct {
    TAL_BLE_PEER_INFO_T peer_info;

    UINT8_T status;
} tbl_blec_connect_status_t;

typedef struct {
    UINT16_T conn_handle;

    UINT16_T mtu_size;
} tbl_blec_mtu_rsp_t;

typedef struct {
    UINT16_T conn_handle;

    UINT16_T data_len;
    UINT8_T *p_data;
} tbl_blec_notify_rx_t;

typedef struct {
    UINT16_T conn_handle;

    UINT16_T encrypt_mode;
    UINT32_T cmd;
    UINT16_T data_len;
    UINT8_T *p_data;
} tbl_blec_protocol_cmd_t;

typedef struct {
    UINT16_T  conn_handle;

    UINT32_T sn;
    UINT8_T *p_data;
    UINT16_T data_len;
} tbl_blec_dp_data_t;

typedef struct {
    UINT8_T *p_data;
    UINT16_T data_len;

    UINT16_T command;
} tbl_blec_write_tx_t;

typedef struct {
    BLEC_EVT_T          event;
    TAL_BLE_PEER_INFO_T peer_info;
    INT_T               result;

    union {
        tbl_blec_connect_req_t      connect_req;
        tbl_blec_connect_status_t   connect_status;
        tbl_blec_mtu_rsp_t          mtu_rsp;
        tbl_blec_notify_rx_t        gatt_recv_data; //!< received gatt data
        tbl_blec_write_tx_t         write_transfer; //!< write tuya ble protocol cmd

        tbl_blec_protocol_cmd_t     protocol_cmd;   //!< received tuya ble protocol cmd
        tbl_blec_dp_data_t          recv_dp_data;   //!< received dp data from slave
    };
} tbl_blec_evt_param_t;

typedef OPERATE_RET (*ADV_REPORT_CALLBACK)(TAL_BLE_ADDR_T peer_addr, UINT8_T *device_id, UINT8_T pv);
typedef OPERATE_RET (*DEVICE_STATUS_CALLBACK)(TAL_BLE_PEER_INFO_T peer_info, TBL_BLEC_DEVICE_STATUS_E status);
typedef OPERATE_RET (*OPRT_TIMEOUT_CALLBACK)(UINT16_T conn_handle, BLEC_OPRT_TIMEOUT_EVT_T event);

typedef OPERATE_RET (*PROTOCOL_DATA_CALLBACK)(UINT16_T conn_handle, USHORT_T command, BLEC_DATA_T *p_notify);
typedef OPERATE_RET (*DP_DATA_CALLBACK)(UINT16_T conn_handle, BLEC_DATA_T *p_notify);
typedef OPERATE_RET (*DP_WITH_TIME_DATA_CALLBACK)(UINT16_T conn_handle, BLEC_DATA_T *p_notify);

typedef struct {
    OPRT_TIMEOUT_CALLBACK       oprt_timeout_cb;
    DEVICE_STATUS_CALLBACK      device_status_cb;
    PROTOCOL_DATA_CALLBACK      protocol_data_cb;

    ADV_REPORT_CALLBACK         adv_report_cb;
    DP_DATA_CALLBACK            dp_data_cb;
    DP_WITH_TIME_DATA_CALLBACK  dp_with_time_cb;
} BLEC_EVENT_CONTROL_CALLBACK_T;

/***********************************************************************
 ********************* variable ****************************************
 **********************************************************************/


/***********************************************************************
 ********************* function ****************************************
 **********************************************************************/

/**
 * @brief tal_blec_event_control_init
 *
 * @param[in] *p_callback: *p_callback
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tal_blec_event_control_init(BLEC_EVENT_CONTROL_CALLBACK_T *p_callback);

/**
 * @brief tbl_blec_event_send
 *
 * @param[in] *event: *event
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_blec_event_send(tbl_blec_evt_param_t *event);

/**
 * @brief tbl_blec_evt_ctrl_connect_request
 *
 * @param[in] peer_addr: peer_addr
 * @param[in] *p_conn_params: *p_conn_params
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_blec_evt_ctrl_connect_request(TAL_BLE_ADDR_T peer_addr, TAL_BLE_CONN_PARAMS_T CONST *p_conn_params);

/**
 * @brief tbl_blec_evt_ctrl_connect_states
 *
 * @param[in] peer_info: peer_info
 * @param[in] event: event
 * @param[in] result: result
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_blec_evt_ctrl_connect_states(TAL_BLE_PEER_INFO_T peer_info, BLEC_EVT_T event, INT_T result);

/**
 * @brief tbl_blec_evt_ctrl_mtu_exchange_rsp
 *
 * @param[in] connect_handle: connect_handle
 * @param[in] mtu_size: mtu_size
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_blec_evt_ctrl_mtu_exchange_rsp(UINT16_T connect_handle, UINT16_T mtu_size);

/**
 * @brief tbl_blec_evt_ctrl_gatt_receive_data
 *
 * @param[in] conn_handle: conn_handle
 * @param[in] *buf: *buf
 * @param[in] len: len
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_blec_evt_ctrl_gatt_receive_data(UINT16_T conn_handle, CONST UINT8_T *buf, UINT16_T len);

/**
 * @brief tbl_blec_evt_ctrl_write_transfer
 *
 * @param[in] conn_handle: conn_handle
 * @param[in] command: command
 * @param[in] *p_write: *p_write
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_blec_evt_ctrl_write_transfer(UINT16_T conn_handle, UINT16_T command, BLEC_DATA_T *p_write);

/**
 * @brief tbl_blec_evt_ctrl_common
 *
 * @param[in] conn_handle: conn_handle
 * @param[in] event: event
 * @param[in] result: result
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_blec_evt_ctrl_common(UINT16_T conn_handle, BLEC_EVT_T event, INT_T result);


#ifdef __cplusplus
}
#endif

#endif /* __TBL_BLEC_EVENT_CONTROL_H__ */

