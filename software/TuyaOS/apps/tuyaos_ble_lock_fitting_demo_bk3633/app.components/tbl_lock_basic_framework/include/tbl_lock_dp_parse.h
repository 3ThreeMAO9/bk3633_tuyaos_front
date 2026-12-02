/**
 * @file tbl_lock_dp_parse.h
 * @brief This is tbl_lock_dp_parse file
 * @version 1.0
 * @date 2021-09-10
 *
 * @copyright Copyright 2021-2023 Tuya Inc. All Rights Reserved.
 *
 */

#ifndef __TBL_LOCK_DP_PARSE_H__
#define __TBL_LOCK_DP_PARSE_H__

#include "tuya_cloud_types.h"
#include "tuya_error_code.h"
#include "tbl_lock_comm_def.h"
#include "tdl_lock_port.h"
#include "tbl_lock_ekeys_mgr.h"

//!< include tuya smartlock public dp parse header files
#if (configUSE_BLE_MODULE || TUYA_BLE_FEATURE_EXT_MODULE_ENABLE || M2M_BLE_MODULE)
#if (!DEV_ROLE_AS_FITTING)
#include "tbl_lock_dp_parse_ble_pro.h"
#elif(FITTING_SCHEME_AS_KEYPAD)
#include "tbl_lock_keypad_dp_parse.h"
#else
#include "tbl_lock_fitting_dp_parse.h"
#endif
#elif (M2M_WIFI_MODULE_TYPE_WBRU || M2M_WIFI_MODULE_TYPE_AC7916)
#include "tbl_lock_dp_parse_wifi_pro.h"
#elif (M2M_WIFI_MODULE_TYPE_RS9116)
#include "tbl_lock_dp_parse_wifi_keep_alive_rs9116.h"
#elif (M2M_WIFI_MODULE_TYPE_WBRL || M2M_WIFI_MODULE_TYPE_WXU)
#include "tbl_lock_dp_parse_wifi_keep_alive_wbrl.h"
#elif (M2M_WIFI_MODULE_TYPE_T31)
#include "tbl_lock_dp_parse_wifi_keep_alive_t31.h"
#elif (M2M_MATTER_OVER_THREAD_MODULE && SPLIT_CTRL_ROLE_AS_MAIN)
// #include "tbl_lock_dp_parse_matter_over_thread.h"
#include "tbl_matter_doorlock_dp_parse.h"
#elif (M2M_MATTER_OVER_WIFI_MODULE && SPLIT_CTRL_ROLE_AS_MAIN)
// coming soon
#elif (SPLIT_CTRL_ROLE_AS_COPROCESSOR)
// It is merely a coprocessor of the main board, responsible for controlling electromechanical functions,
// and does not require DP parsing.
#else
#include "tbl_lock_dp_parse_ble_pro.h" //!< default include ble pro
#endif

#ifdef __cplusplus
extern "C" {
#endif

/***********************************************************************
 ********************* constant ( macro and enum ) *********************
 **********************************************************************/
#define DP_DATA_SUPPORT_MAX_LEN                         ( 255 )

/*
 *  some dp_id sdk used, define it at the specified dp_parse file
 */
#define REMOTE_UNLOCK_SECRET_KEY_SIZE                   ( 8 )

#ifndef TUYA_DP_STATUS_BATTERY_PERCENT
#define TUYA_DP_STATUS_BATTERY_PERCENT                  ( 0 )
#endif

#ifndef TUYA_DP_STATUS_BATTERY_STATE
#define TUYA_DP_STATUS_BATTERY_STATE                    ( 0 )
#endif

#ifndef TUYA_DP_STATUS_BATTERY_PERCENT_KIT
#define TUYA_DP_STATUS_BATTERY_PERCENT_KIT              ( 0 )
#endif

#ifndef TUYA_DP_STATUS_LIFT_LATCH_STU
#define TUYA_DP_STATUS_LIFT_LATCH_STU                   ( 0 )
#endif

#ifndef TUYA_DP_STATUS_INDOOR_ANTI_LOCK_STU
#define TUYA_DP_STATUS_INDOOR_ANTI_LOCK_STU             ( 0 )
#endif

#ifndef TUYA_DP_RECORD_COMMON_PWD_LOCK_OPENED
#define TUYA_DP_RECORD_COMMON_PWD_LOCK_OPENED           ( 0 )
#endif

#ifndef TUYA_DP_RECORD_NFC_LOCK_OPENED
#define TUYA_DP_RECORD_NFC_LOCK_OPENED                  ( 0 )
#endif

#ifndef TUYA_DP_RECORD_FP_LOCK_OPENED
#define TUYA_DP_RECORD_FP_LOCK_OPENED                   ( 0 )
#endif

#ifndef TUYA_DP_RECORD_BLE_OPEN_LOCK
#define TUYA_DP_RECORD_BLE_OPEN_LOCK                    ( 0 )
#endif

#ifndef TUYA_DP_RECORD_APP_REMOTE_LOCK_OPENED
#define TUYA_DP_RECORD_APP_REMOTE_LOCK_OPENED           ( 0 )
#endif

#ifndef TUYA_DP_RECORD_AUDIO_REMOTE_LOCK_OPENED
#define TUYA_DP_RECORD_AUDIO_REMOTE_LOCK_OPENED         ( 0 )
#endif

#ifndef TUYA_DP_RECORD_APP_REMOTE_LOCK_OPENED
#define TUYA_DP_RECORD_APP_REMOTE_LOCK_OPENED           ( 0 )
#endif

#ifndef TUYA_DP_RECORD_DYNAMIC_PWD_LOCK_OPENED
#define TUYA_DP_RECORD_DYNAMIC_PWD_LOCK_OPENED          ( 0 )
#endif

#ifndef TUYA_DP_RECORD_OFFLINE_PWD_LOCK_OPENED
#define TUYA_DP_RECORD_OFFLINE_PWD_LOCK_OPENED          ( 0 )
#endif

#ifndef TUYA_DP_RECORD_OFFLINE_PWD_CLEAR_ONE
#define TUYA_DP_RECORD_OFFLINE_PWD_CLEAR_ONE            ( 0 )
#endif

#ifndef TUYA_DP_RECORD_OFFLINE_PWD_CLEAR_ALL
#define TUYA_DP_RECORD_OFFLINE_PWD_CLEAR_ALL            ( 0 )
#endif

#ifndef TUYA_DP_RECORD_TEMPORARY_PWD_LOCK_OPENED
#define TUYA_DP_RECORD_TEMPORARY_PWD_LOCK_OPENED        ( 0 )
#endif

#ifndef TUYA_DP_RECORD_MECHANICAL_KEY_LOCK_OPENED
#define TUYA_DP_RECORD_MECHANICAL_KEY_LOCK_OPENED       ( 0 )
#endif

#ifndef TUYA_DP_RECORD_COMBINE_AUTH_LOCK_OPENED
#define TUYA_DP_RECORD_COMBINE_AUTH_LOCK_OPENED         ( 0 )
#endif

#ifndef TUYA_DP_RECORD_FACEID_LOCK_OPENED
#define TUYA_DP_RECORD_FACEID_LOCK_OPENED               ( 0 )
#endif

#ifndef TUYA_DP_RECORD_IRIS_LOCK_OPENED
#define TUYA_DP_RECORD_IRIS_LOCK_OPENED                 ( 0 )
#endif

#ifndef TUYA_DP_RECORD_PALM_VEIN_LOCK_OPENED
#define TUYA_DP_RECORD_PALM_VEIN_LOCK_OPENED            ( 0 )
#endif

#ifndef TUYA_DP_RECORD_FINGER_VEIN_LOCK_OPENED
#define TUYA_DP_RECORD_FINGER_VEIN_LOCK_OPENED          ( 0 )
#endif

#ifndef TUYA_DP_RECORD_LOCK_OPENED_INSIDE
#define TUYA_DP_RECORD_LOCK_OPENED_INSIDE               ( 0 )
#endif

#ifndef TUYA_DP_BLE_NEAR_FIELD_UNLOCK_RECORD
#define TUYA_DP_BLE_NEAR_FIELD_UNLOCK_RECORD            ( 0 )
#endif

#ifndef TUYA_DP_STATUS_CHILD_LOCK_STU
#define TUYA_DP_STATUS_CHILD_LOCK_STU                   ( 0 )
#endif

#ifndef TUYA_DP_SETTING_ELECTRONIC_ANTI_LOCK
#define TUYA_DP_SETTING_ELECTRONIC_ANTI_LOCK            ( 0 )
#endif

#ifndef TUYA_DP_STATUS_DOOR_STU
#define TUYA_DP_STATUS_DOOR_STU                         ( 0 )
#endif

#ifndef TUYA_DP_STATUS_LOCK_STU
#define TUYA_DP_STATUS_LOCK_STU                         ( 0 )
#endif

#ifndef TUYA_DP_RECORD_ALARM_COMMON
#define TUYA_DP_RECORD_ALARM_COMMON                     ( 0 )
#endif

#ifndef TUYA_DP_RECORD_DOORBELL_CALL
#define TUYA_DP_RECORD_DOORBELL_CALL                    ( 0 )
#endif

#ifndef TUYA_DP_RECORD_CLOSE_LOCK_COMMON
#define TUYA_DP_RECORD_CLOSE_LOCK_COMMON                ( 0 )
#endif

#ifndef TUYA_DP_PHONEKEY_UNLOCK_RECORD
#define TUYA_DP_PHONEKEY_UNLOCK_RECORD                  ( 0 )
#endif

/*
 *  some alarm event type sdk used, define it at the specified dp_parse file
 */
#ifndef ALARM_BAT_VOL_LOW
#define ALARM_BAT_VOL_LOW                               ( 0 )
#endif

#ifndef ALARM_BAT_VOL_EMPTY
#define ALARM_BAT_VOL_EMPTY                             ( 0 )
#endif

#ifndef ALARM_PWD_RETRY_ERR_LOCKED
#define ALARM_PWD_RETRY_ERR_LOCKED                      ( 0 )
#endif

typedef enum {
    UNKNOW_REMOTE_UNLOCK = 0,   //!< unknow.
    APP_REMOTE_UNLOCK,          //!< app panel.
    AUDIO_REMOTE_UNLOCK,        //!< audio,such as google/alexa.
    BLE_UNLOCK,                 //!< matter or wifi-t3 dual-mode, ble connect control.
} ENUM_REMOTE_UNLOCK_TYPE;

typedef enum {
    REMOTE_UNLOCK_SUCCESS = 0,
    REMOTE_UNLOCK_FAILED,
    REMOTE_UNLOCK_ERR_PERIOD,
    REMOTE_UNLOCK_ERR_CNTS,
    REMOTE_UNLOCK_ERR_PERIOD1,
    REMOTE_UNLOCK_ERR_SECRET_KEY,
} ENUM_REMOTE_UNLOCK_RET;

typedef enum {
    //!< door state enum
    DOOR_STU_UNKNOW  = 0,
    DOOR_STU_OPENED  = 1,
    DOOR_STU_CLOSED  = 2,

    DOOR_STU_MAX,
} ENUM_DOOR_STU;

typedef enum {
    //!< voice enum
    VOICE_MUTE = 0,
    VOICE_LOW,
    VOICE_MIDDLE,
    VOICE_HIGH,
} ENUM_LOCK_VOICE;

typedef enum {
    //!< combine auth enum
    COMBINE_NULL = 0,
    COMBINE_FP_PWD,
    COMBINE_FP_NFC,
    COMBINE_FP_FACE,
    COMBINE_PWD_NFC,
    COMBINE_PWD_FACE,
    COMBINE_NFC_FACE,
} ENUM_UNLOCK_COMBINE_TYPE;

typedef enum {
    //!< add ekeys step enum
    ADD_STEP_START          = 0x00, //!< start adding
    ADD_STEP_MID_BASE       = 0x80, //!< 0x81-0x8n [1-N entry processes]
    ADD_STEP_TIEMOUT        = 0xFC, //!< timeout
    ADD_STEP_DEV_CANCEL     = 0xFD, //!< dev cancel
    ADD_STEP_APP_CANCEL     = 0xFE, //!< rn panel cancel
    ADD_STEP_FINISH         = 0xFF, //!< add finish

    ADD_STEP_IN_PROGRESS    = 0xFC, //!< in the process of adding
    ADD_STEP_FAILED         = 0xFD, //!< add failed
} ENUM_ADD_EKEYS_STEP;

typedef enum {
    //!< add ekeys result enum
    ADD_RET_START           = 0x00, //!< result- start adding
    ADD_RET_FAILED          = 0x01, //!< result- add failed
    ADD_RET_REPEAT          = 0x02, //!< result- repeat add, such as nfc card
    ADD_RET_FORMAT          = 0xFE, //!< result- params error
    ADD_RET_SUCCESS         = 0xFF, //!< result- success

    ADD_RET_RSV             = 0x00, //!< result- reserve
    ADD_RET_TIMEOUT         = 0x00, //!< result- timeout
} ENUM_ADD_EKEYS_RET;

typedef enum {
    //!< uesr role enum typedef
    TY_ROLE_USER = 0,
    TY_ROLE_ADMIN,
} ENUM_TY_ADMIN_PENDING;

/**@brief   timeliness attr data size. */
#define TIMELINESS_SIZE     ( 17 )

/***********************************************************************
 ********************* struct ******************************************
 **********************************************************************/
typedef UINT8_T dp_unique_id;
typedef UINT8_T dp_type;
typedef INT32_T ENUM_OP_CODE;

/**@brief   tuya dp ble object struct. */
#pragma pack(1)
typedef struct _tuya_dp_ble_object_t {
    dp_unique_id    dp_id;
    dp_type         dp_tp;
    UINT16_T        dp_len;
    UINT8_T         dp_data[];
} tuya_dp_ble_object_t;
#pragma pack()

/**@brief   tuya dp m2m object struct. */
#pragma pack(1)
typedef struct _tuya_dp_m2m_object_t {
    dp_unique_id    dp_id;
    dp_type         dp_tp;
    UINT16_T        dp_len;
    UINT8_T         dp_data[];
} tuya_dp_m2m_object_t;
#pragma pack()

#pragma pack(1)
typedef struct _tuya_add_dp_type {
#if (DEV_ROLE_AS_FITTING)
    UINT16_T slave_id;
#endif

    UINT8_T open_lock_type;
    UINT8_T step;
    UINT8_T admin_pending;
#if (USER_AND_EKEY_ID_LENTH_DOUBLE == 0)
    UINT8_T account_id;
    UINT8_T pwd_sn;
#else
    UINT16_T account_id;
    UINT16_T pwd_sn;
#endif
    UINT8_T time_attr[TIMELINESS_SIZE];
    UINT8_T open_lock_cnt;
    UINT8_T pwd_len;
    UINT8_T pwd_content[10];
    UINT8_T cloud_msg_uuid[2];
} tuya_add_dp_type;
#pragma pack()

#pragma pack(1)
typedef struct _tuya_cfg_dp_type {
#if (DEV_ROLE_AS_FITTING)
    UINT16_T slave_id;
#endif

    UINT8_T cfg_type;
    UINT8_T step;
    UINT8_T is_admin;
#if (USER_AND_EKEY_ID_LENTH_DOUBLE == 0)
    UINT8_T account_id;
    UINT8_T pwd_sn;
#else
    UINT16_T account_id;
    UINT16_T pwd_sn;
#endif
    UINT8_T time_attr[TIMELINESS_SIZE];
    UINT8_T open_lock_cnt;
    UINT8_T pwd_len;
    UINT8_T pwd_content[10];
} tuya_cfg_dp_type;
#pragma pack()

#pragma pack(1)
typedef struct _tuya_del_dp_type {
#if (DEV_ROLE_AS_FITTING)
    UINT16_T slave_id;
#endif

    UINT8_T del_type;
    UINT8_T step;
    UINT8_T admin_pending;
#if (USER_AND_EKEY_ID_LENTH_DOUBLE == 0)
    UINT8_T account_id;
    UINT8_T pwd_sn;
#else
    UINT16_T account_id;
    UINT16_T pwd_sn;
#endif
    UINT8_T del_mode;
} tuya_del_dp_type;
#pragma pack()

#pragma pack(1)
typedef struct _tuya_remote_unlock_type {
    UINT8_T     stu;
    UINT16_T    user_id;
    UINT8_T     key[REMOTE_UNLOCK_SECRET_KEY_SIZE];
    UINT16_T    type;
    UINT8_T     admin_stu;
} tuya_remote_unlock_type;
#pragma pack()

#pragma pack(1)
typedef struct _tuya_add_tmp_pwd_type_with_stu {
    UINT16_T msg_uuid;
    UINT8_T stu;
    tuya_temporary_attr attr;
} tuya_add_tmp_pwd_type_with_stu;
#pragma pack()

#pragma pack(1)
typedef struct _tuya_add_tmp_pwd_type_with_type {
#if (DEV_ROLE_AS_FITTING)
    UINT16_T slave_id;
#endif
    UINT8_T type;
    tuya_temporary_attr attr;
} tuya_add_tmp_pwd_type_with_type;
#pragma pack()

#pragma pack(1)
typedef struct _tuya_cfg_tmp_pwd_type {
#if (DEV_ROLE_AS_FITTING)
    UINT16_T slave_id;
#endif

#if (USER_AND_EKEY_ID_LENTH_DOUBLE == 0)
    UINT8_T pwd_sn;
#else
    UINT16_T pwd_sn;
#endif

    union {
        UINT8_T type;
        UINT8_T stu;
    };
    tuya_temporary_attr attr;
} tuya_cfg_tmp_pwd_type;
#pragma pack()

#pragma pack(1)
typedef struct _tuay_cfg_pwd_stu {
    UINT32_T pwd_sn;    //!< ekeys id
    UINT8_T para;       //!< 0-unfreeze  1-freeze
} tuya_cfg_pwd_stu;
#pragma pack()

#pragma pack(1)
typedef struct _tuya_cfg_account_stu {
    UINT32_T user_id;   //!< user id
    UINT8_T para;       //!< 0-unfreeze  1-freeze
} tuya_cfg_account_stu;
#pragma pack()

/***********************************************************************
 ********************* variable ****************************************
 **********************************************************************/


/***********************************************************************
 ********************* function ****************************************
 **********************************************************************/
/**
 * @brief tbl_lock_dp_cmd_parse_handler
 *
 * @param[in] channel: channel
 * @param[in] *dps: *dps
 * @param[in] dps_len: dps_len
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T tbl_lock_dp_cmd_parse_handler(UINT8_T channel, UINT8_T *dps, UINT16_T dps_len);

/**
 * @brief tbl_lock_dp_cmd_parse_handler
 *
 * @param[in] channel: channel
 * @param[in] conn_idx: ble conn_idx
 * @param[in] *dps: *dps
 * @param[in] dps_len: dps_len
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T tbl_lock_dp_cmd_parse_handler_with_connidx(UINT8_T channel, UINT8_T conn_idx, UINT8_T *dps, UINT16_T dps_len);

/**
 * @brief tbl_lock_dp_response_add_ekeys_stu
 *
 * @param[in] step: step
 * @param[in] cnt: cnt
 * @param[in] ret: ret
 * @param[in] pwd_sn: pwd_sn
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_dp_custom_dps_parse(UINT8_T dp_id, UINT8_T dp_type, UINT8_T *dp_data, UINT16_T dp_dlen);

/**
 * @brief tbl_lock_dp_response_add_ekeys_stu
 *
 * @param[in] step: step
 * @param[in] cnt: cnt
 * @param[in] ret: ret
 * @param[in] pwd_sn: pwd_sn
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_dp_response_add_ekeys_stu(UINT8_T step, UINT8_T cnt, UINT8_T ret, UINT16_T pwd_sn);

/**
 * @brief tbl_lock_common_clear_add_ekeys_filter_sn
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_common_clear_add_ekeys_filter_sn(VOID_T);

/**
 * @brief tbl_lock_common_online_dp_add_ekeys_handler
 *
 * @param[in] *remote_pwd: *remote_pwd
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
ENUM_ADD_EKEYS_ERR_RET tbl_lock_common_online_dp_add_ekeys_handler(tuya_add_dp_type *remote_pwd);

/**
 * @brief tbl_lock_common_online_dp_cancel_add_ekeys
 *
 * @param[in] cancel_open_lock_type: cancel_open_lock_type
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_common_online_dp_cancel_add_ekeys(ENUM_OPEN_LOCK_EKEYS_TYPE cancel_open_lock_type);

/**
 * @brief tbl_lock_common_online_dp_config_ekeys
 *
 * @param[in] *info: *info
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
ENUM_CFG_EKEYS_RET tbl_lock_common_online_dp_config_ekeys(tuya_cfg_dp_type *info);

/**
 * @brief tbl_lock_common_online_dp_delete_ekeys
 *
 * @param[in] *info: *info
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_common_online_dp_delete_ekeys(tuya_del_dp_type *info);

/**
 * @brief tbl_lock_common_online_dp_config_user_role
 *
 * @param[in] account_id: account_id
 * @param[in] is_admin: is_admin
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_common_online_dp_config_user_role(UINT8_T account_id, BOOL_T is_admin);

/**
 * @brief tbl_lock_common_online_dp_sync_all_ekeys_list
 *
 * @param[in] *data: *data
 * @param[in] dlen: dlen
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_common_online_dp_sync_all_ekeys_list(UINT8_T *data, UINT16_T dlen);

/**
 * @brief tbl_lock_common_online_dp_remote_unlock
 *
 * @param[in] *info: *info
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
ENUM_REMOTE_UNLOCK_RET tbl_lock_common_online_dp_remote_unlock(tuya_remote_unlock_type *info, UINT16_T dp_data_len);

/**
 * @brief tbl_lock_common_online_dp_config_ekeys_stu
 *
 * @param[in] *info: *info
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_common_online_dp_config_ekeys_stu(tuya_cfg_pwd_stu *info);

/**
 * @brief tbl_lock_common_online_dp_config_user_stu
 *
 * @param[in] *info: *info
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_common_online_dp_config_user_stu(tuya_cfg_account_stu *info);

#if (configUSE_PWD_MODULE)

/**
 * @brief tbl_lock_common_online_dp_add_temporary_pwd_with_type
 *
 * @param[in] *remote_pwd: *remote_pwd
 * @param[in] *pwd_sn: *pwd_sn
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
ENUM_CFG_EKEYS_RET tbl_lock_common_online_dp_add_temporary_pwd_with_type(tuya_add_tmp_pwd_type_with_type *remote_pwd, UINT16_T *pwd_sn);

/**
 * @brief tbl_lock_common_online_dp_add_temporary_pwd_with_stu
 *
 * @param[in] *remote_pwd: *remote_pwd
 * @param[in] *pwd_sn: *pwd_sn
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
ENUM_CFG_EKEYS_RET tbl_lock_common_online_dp_add_temporary_pwd_with_stu(tuya_add_tmp_pwd_type_with_stu *remote_pwd, UINT16_T *pwd_sn);

/**
 * @brief tbl_lock_common_online_dp_cfg_temporary_pwd_with_type
 *
 * @param[in] *remote_pwd: *remote_pwd
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
ENUM_CFG_EKEYS_RET tbl_lock_common_online_dp_cfg_temporary_pwd_with_type(tuya_cfg_tmp_pwd_type *remote_pwd);

/**
 * @brief tbl_lock_common_online_dp_cfg_temporary_pwd_with_stu
 *
 * @param[in] *remote_pwd: *remote_pwd
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
ENUM_CFG_EKEYS_RET tbl_lock_common_online_dp_cfg_temporary_pwd_with_stu(tuya_cfg_tmp_pwd_type *remote_pwd);

/**
 * @brief tbl_lock_common_online_dp_del_temporary_pwd
 *
 * @param[in] pwd_sn: pwd_sn
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
ENUM_CFG_EKEYS_RET tbl_lock_common_online_dp_del_temporary_pwd(UINT8_T pwd_sn);

#endif


#ifdef __cplusplus
}
#endif

#endif /* __TBL_LOCK_DP_PARSE_H__ */

