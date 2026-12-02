/**
 * @file tfm_lock_peripheral_simulator.h
 * @brief This is tfm_lock_peripheral_simulator file
 * @version 1.0
 * @date 2021-09-10
 *
 * @copyright Copyright 2021-2023 Tuya Inc. All Rights Reserved.
 *
 */

#ifndef __TFM_LOCK_PERIPHERAL_SIMULATOR_H__
#define __TFM_LOCK_PERIPHERAL_SIMULATOR_H__

#include "tuya_cloud_types.h"
#include "tuya_error_code.h"
#include "app_config.h"

#ifdef __cplusplus
extern "C" {
#endif

/***********************************************************************
 ********************* constant ( macro and enum ) *********************
 **********************************************************************/
// TFM_SIMULATOR_PROTOCOL ==> PSP
#define PSP_FIRST_HEAD              ( 0x66 )
#define PSP_SECOND_HEAD             ( 0xAA )
#define PSP_PVER                    ( 0x00 )
#define PSP_BUF_MAXSIZE             ( 255 )

/* tfm simulator cmd */
#define TFM_SIMULATION_CMD_SET      ( 0xF1 )

/* tfm simulator sub cmd */
#define TFM_CMD_SET_PWD             ( 0x01 )
#define TFM_CMD_SET_FP              ( 0x02 )
#define TFM_CMD_SET_NFC             ( 0x03 )
#define TFM_CMD_SET_BS              ( 0x05 )
#define TFM_CMD_SET_FACEID          ( 0x06 )
#define TFM_CMD_SET_FINGER_VEIN     ( 0x07 )
#define TFM_CMD_SET_PALM_PRINT      ( 0x08 ) //!< no use
#define TFM_CMD_SET_PALM_VEIN       ( 0x0A ) //!< same as palm vein
#define TFM_CMD_SET_WRC             ( 0x09 )
#define TFM_CMD_SET_IRIS            ( 0x0B )
#define TFM_CMD_SET_DP_REPORT       ( 0x10 )
#define TFM_CMD_SET_SETTING         ( 0x11 )
#define TFM_CMD_MSG_NOTFIY          ( 0x12 )

/* tfm simulator protocol parse fsm state */
typedef enum {
    PSP_RCV_FIRST_HEAD = 0x01,
    PSP_RCV_SECOND_HEAD,
    PSP_RCV_PKG_SIZE,
    PSP_RCV_DATAS,
    PSP_FRAME_CHECK,
} ENUM_PSP_RCV_FSM_STATE;

/* TFM_CMD_SET_PWD */
typedef enum {
    PWD_INPUT = 1,
    PWD_KEYPAD_STATE,
    PWD_SET_DIGITALBASE,
    PWD_SET_LIGHT,
} ENUM_TFM_CMD_SET_PWD;

/* TFM_CMD_SET_FP */
typedef enum {
    FP_SUBCMD_ENROLL = 1,
    FP_SUBCMD_MATCH,
    FP_SUBCMD_DEL_ONE,
    FP_SUBCMD_DEL_ALL,
    FP_SUBCMD_SET_ENROLL_CAPTURE_NUMS,
} ENUM_TFM_CMD_SET_FP;

/* TFM_CMD_SET_BM */
typedef enum {
    BM_SUBCMD_ENROLL = 1,
    BM_SUBCMD_MATCH,
    BM_SUBCMD_DEL_ONE,
    BM_SUBCMD_DEL_ALL,
    BM_SUBCMD_SET_ENROLL_CAPTURE_NUMS,
} ENUM_TFM_CMD_SET_BM;

/* TFM_CMD_SET_NFC */
typedef enum {
    NFC_SUBCMD_BINDING = 1,
    NFC_SUBCMD_MATCH,
} ENUM_TFM_CMD_SET_NFC;

/* TFM_CMD_SET_FACEID */
typedef enum {
    FACEID_ENROLL= 1,
    FACEID_MATCH,
} ENUM_TFM_CMD_SET_FACEID;

/* TFM_CMD_SET_WRC */
typedef enum {
    WRC_SUBCMD_BINDING = 1,
    WRC_SUBCMD_MATCH,
} ENUM_TFM_CMD_SET_WRC;

/* TFM_CMD_SET_FACEID */
typedef enum {
    SETTING_PID = 1,
    SETTING_TOKEN,
    SETTING_ADV_INV,
    SETTING_VBAT_VAL,
    SETTING_LP_MODE,
    SETTING_CHANNEL_ID,
    SETTING_RESET_FACTORY = 0xFF,
} ENUM_TFM_CMD_SET_SETTINGS;

/***********************************************************************
 ********************* struct ******************************************
 **********************************************************************/
typedef OPERATE_RET (*simulator_uart_send_func_t)(UINT8_T*, UINT16_T);

#pragma pack(1)
/* tfm simulator protocol parse struct */
typedef struct {
    UINT8_T sum;
    ENUM_PSP_RCV_FSM_STATE rcv_fsm_state;
    UINT8_T rcv_size;
    UINT16_T rcv_pkg_dlen;
    UINT8_T rcv_buf[PSP_BUF_MAXSIZE];
} psp_rcv_info_t;
#pragma pack()

#pragma pack(1)
/* tfm simulator protocol pkg struct */
typedef struct {
    UINT16_T header;
    UINT8_T pver;
    UINT8_T cmd;
    UINT16_T data_size;
    UINT8_T data[];
} psp_pkg_list_t;
#pragma pack()

#pragma pack(1)
/* tfm simulator usrt cmd struct */
typedef struct {
    UINT16_T data_len;
    UINT8_T *p_data;
} tfm_lock_simulator_uart_cmd_t;
#pragma pack()

#pragma pack(1)
/* TFM_CMD_DP_REPORT */
typedef struct {
    UINT8_T report_type;        //!< 1-realtime data. 2-record data with timestamp
    UINT16_T sn;                //!< seq
    UINT8_T report_mode;        //!< 0-REPORT_FOR_CLOUD_PANEL 1-REPORT_FOR_CLOUD 2-REPORT_FOR_PANEL 3-REPORT_FOR_NONE
    UINT16_T len;               //!< data length
    UINT8_T data[];             //!< data[]
} simulation_cmd_t;

typedef struct {
    UINT8_T report_type;        //!< 3
    UINT8_T timestamp[4];       //!< unix timestamp
    UINT16_T sn;                //!< seq
    UINT8_T report_mode;        //!< 0-REPORT_FOR_CLOUD_PANEL 1-REPORT_FOR_CLOUD 2-REPORT_FOR_PANEL 3-REPORT_FOR_NONE
    UINT16_T len;               //!< data length
    UINT8_T data[];             //!< data[]
} dp_report_with_ts_info_t;

typedef struct {
    UINT8_T report_type;
    UINT8_T cloud_msgid[2];

    // UINT8_T pwd_sn;
    // UINT8_T ekeys_type;
    // UINT16_T user_id;
    // UINT8_T state;
    UINT8_T sync_data[6];
} dp_report_sync_ekeys_info_t;
#pragma pack()

/***********************************************************************
 ********************* variable ****************************************
 **********************************************************************/


/***********************************************************************
 ********************* function ****************************************
 **********************************************************************/

/**
 * @brief tfm_lock_simulator_sync_bll_keypad_state
 *
 * @param[in] is_wakup: is_wakup
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T tfm_lock_simulator_sync_bll_keypad_state(BOOL_T is_wakup);

/**
 * @brief tfm_lock_simulator_control_keypad_light
 *
 * @param[in] idx:
 * @param[in] stu: 0-turn off, 1-turn on
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T tfm_lock_simulator_control_keypad_light(UINT8_T idx, BOOL_T stu);

/**
 * @brief tfm_lock_simulator_sync_ble_connect_state
 *
 * @param[in] state: state
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T tfm_lock_simulator_sync_ble_connect_state(BOOL_T state);

/**
 * @brief tfm_lock_simulator_sync_doorlock_state
 *
 * @param[in] state: state
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T tfm_lock_simulator_sync_doorlock_state(BOOL_T state);

/**
 * @brief tfm_lock_simulator_sync_vital_information
 *
 * @param[in] state: state
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T tfm_lock_simulator_sync_vital_information(CHAR_T* strs);

/**
 * @brief tfm_lock_simulator_receive_uart_data
 *
 * @param[in] *p_data: *p_data
 * @param[in] len: len
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tfm_lock_simulator_receive_uart_data(UINT8_T *p_data, UINT16_T len);

/**
 * @brief tfm_lock_peripheral_simulator_init
 *
 * @param[in] *func: func
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tfm_lock_peripheral_simulator_init(simulator_uart_send_func_t func);


#ifdef __cplusplus
}
#endif

#endif /* __TFM_LOCK_PERIPHERAL_SIMULATOR_H__ */

