/**
 * @file tbl_lock_fitting_dp_parse.h
 * @brief This is tbl_lock_fitting_dp_parse file
 * @version 1.0
 * @date 2021-09-10
 *
 * @copyright Copyright 2021-2023 Tuya Inc. All Rights Reserved.
 *
 */

#ifndef __TBL_LOCK_FITTING_DP_PARSE_H__
#define __TBL_LOCK_FITTING_DP_PARSE_H__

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
 *  tuya smartlock ble fitting public dpid
 */
// crud ekeys dps
#define TUYA_DP_ADD_OLT                                 ( 1 )  //!< add electronic key type.
#define TUYA_DP_DEL_OLT                                 ( 2 )  //!< delete electronic key type.
#define TUYA_DP_CFG_OLT                                 ( 3 )  //!< config electronic key type.
#define TUYA_DP_SYNC_ALL_OPEN_LOCK_TYPE_LIST            ( 7 )  //!< synchronous all ekeys list,wifi channel temporary pwd Dispersion

// temporary passowrd
#define TUYA_DP_ADD_TEMPORARY_PWD                       ( 4 )  //!< add temporary passowrd
#define TUYA_DP_DEL_TEMPORARY_PWD                       ( 5 )  //!< delete temporary passowrd
#define TUYA_DP_CFG_TEMPORARY_PWD                       ( 6 )  //!< config/modify temporary passowrd

// bluetooth key
#define TUYA_DP_ADD_BLUETOOTH_KEY                       ( 9 )  //!< add bluetooth key
#define TUYA_DP_DEL_BLUETOOTH_KEY                       ( 10 ) //!< delete bluetooth key
#define TUYA_DP_CFG_BLUETOOTH_KEY                       ( 11 ) //!< config/modify bluetooth key

// record
#define TUYA_DP_RECORD_BLUETOOTH_KEY_LOCK_OPENED        ( 50 )  //!< bluetooth key unlock record.
#define TUYA_DP_RECORD_COMMON_PWD_LOCK_OPENED           ( 51 )  //!< Local normal password unlock record.
#define TUYA_DP_RECORD_NFC_LOCK_OPENED                  ( 52 )  //!< Local door card unlock record.
#define TUYA_DP_RECORD_FP_LOCK_OPENED                   ( 53 )  //!< Local fingerprint unlock record.
#define TUYA_DP_RECORD_FACEID_LOCK_OPENED               ( 54 )  //!< Local face unlock record.
#define TUYA_DP_RECORD_IRIS_LOCK_OPENED                 ( 55 )  //!< Local iris unlock record.
#define TUYA_DP_RECORD_PALM_VEIN_LOCK_OPENED            ( 56 )  //!< Local palm print unlock record.
#define TUYA_DP_RECORD_FINGER_VEIN_LOCK_OPENED          ( 57 )  //!< Local finger vein unlock record.
#define TUYA_DP_RECORD_TEMPORARY_PWD_LOCK_OPENED        ( 58 )  //!< temporary passowrd open lock record
#define TUYA_DP_RECORD_COMBINE_AUTH_LOCK_OPENED         ( 59 )  //!< combine auth unlock record, new dp
#define TUYA_DP_RECORD_ALARM_COMMON                     ( 60 )  //!< alarm record
//#define TUYA_DP_RECORD_FITTING_COMMON                   ( 69 )  //!< fitting common record
#define TUYA_DP_RECORD_CLOSE_LOCK_COMMON                ( 106 )  //!< close door lock record

#define TUYA_DP_RECORD_OFFLINE_PWD_CLEAR_ONE            ( 71 )  //!< clear once offline password record
#define TUYA_DP_RECORD_OFFLINE_PWD_CLEAR_ALL            ( 72 )  //!< clear all offline password record
#define TUYA_DP_RECORD_OFFLINE_PWD_LOCK_OPENED          ( 73 )  //!< offline password open lock record
#define TUYA_DP_RECORD_DYNAMIC_PWD_LOCK_OPENED          ( 74 )  //!< Dynamic password unlock record.

// status dp
#define TUYA_DP_STATUS_BATTERY_PERCENT                  ( 40 )  //!< Remaining battery percent.
#define TUYA_DP_STATUS_BATTERY_STATE                    ( 41 )  //!< Remaining battery status, [high middle low poweroff].

// settings dp
#define TUYA_DP_SETTING_FITTING_SOUND                   ( 20 )  //!< set fitting playback sound
#define TUYA_DP_SETTING_VOLUME                          ( 21 )  //!< dev volume
#define TUYA_DP_SETTING_KEY_PRESS_VOLUME                ( 22 )  //!< key press volume
#define TUYA_DP_SETTING_LOCAL_NAVIGATION_VOLUME         ( 23 )  //!< lock local navigation volume
#define TUYA_DP_SETTING_LANGUAGE                        ( 24 )  //!< set lock language
#define TUYA_DP_SETTING_DISPLAY_WELCOME_SPEECH          ( 25 )  //!< set oled display welcome speech
#define TUYA_DP_SETTING_COMBINE_AUTH_TYPE               ( 26 )  //!< set combine auth type
#define TUYA_DP_SETTING_LOCK_VERIFY_STU                 ( 100 ) //!< set lock verify state
#define TUYA_DP_SETTING_FITTING_OPEN_LOCK_POLICY        ( 28 )  //!< operate to open single or multi locks

#define TUYA_DP_SETTING_GUIDE_FUNCTION                  ( 8 )  //!< set guide function [custom]
#define TUYA_DP_SETTING_CUSTOM_FUNCTION                 ( 29 )  //!< set custom function [custom]
#define TUYA_DP_SETTING_CUSTOM_CONTROL                  ( 30 )  //!< set custom control function [custom]

#define TUYA_DP_SETTING_SYNC_OFFLINE_PWD_T0             ( 70 )  //!< offline password t0

/*
 *  tuya smartlock ble fitting public alarm type
 */
#define ALARM_FP_RETRY_ERR_LOCKED                       ( 0x00 )   //!< Fingerprint trial and error alarm.
#define ALARM_PWD_RETRY_ERR_LOCKED                      ( 0x01 )   //!< Password trial and error alarm.
#define ALARM_NFC_RETRY_ERR_LOCKED                      ( 0x02 )   //!< Cards trial and error alarm.
#define ALARM_FACE_RETRY_ERR_LOCKED                     ( 0x03 )   //!< Face trial and error alarm.
#define ALARM_HIGH_TEMPPERATURE                         ( 0x04 )   //!< High temperature alarm.
#define ALARM_DOOR_UNCLOSED                             ( 0x05 )   //!< Overtime unclosed door alarm.
#define ALARM_TAMPER_ALARM                              ( 0x06 )   //!< Tamper alarm.
#define ALARM_BAT_VOL_LOW                               ( 0x07 )   //!< Low battery alarm.
#define ALARM_BAT_VOL_EMPTY                             ( 0x08 )   //!< Battery exhausted alarm.
#define ALARM_BM_RETRY_ERR_LOCKED                       ( 0x09 )   //!< BM trial and error alarm.

/*
 *  tuya smartlock ble fittig public temporary password type
 */
#define ADD_TMP_PWD_TYPE_WITH_TYPE                      ( 1 )

typedef enum {
    SYNC_ING = 0,
    SYNC_END,

    SYNC_DATA_MAX_COMBINE_NUMS = 50,
} SYNC_ALL_OPEN_LOCK_TYPE_PARAS;

/**@brief   add ekeys type */
typedef enum {
    TY_OPEN_LOCK_TYPE_PWD = 1,
    TY_OPEN_LOCK_TYPE_NFC,
    TY_OPEN_LOCK_TYPE_FP,
    TY_OPEN_LOCK_TYPE_FACE,
} ENUM_TY_OPEN_LOCK_TYPE;

/**@brief   cfg ekeys type  */
typedef enum {
    TY_CFG_TIMELINESS       = 0,
    TY_CFG_PWD,
    TY_CFG_NFC,
    TY_CFG_FP,
    TY_CFG_FACE,

    TY_CFG_TIMELINESS_PWD   = 0x0D,
    TY_CFG_USER_ROLE        = 0xF1,
} ENUM_TY_CFG_TYPE;

typedef enum {
    TY_CFG_FAILED           = 0,    //!< config/modify failed
    TY_CFG_SUCCESS          = 0xFF, //!< config/modify success
} ENUM_TY_CFG_RESULT;

/**@brief   delete ekeys type  */
typedef enum {
    TY_DEL_USER             = 0,
    TY_DEL_PWD,
    TY_DEL_NFC,
    TY_DEL_FP,
    TY_DEL_FACE,
    TY_DEL_TIMELINESS_PWD   = 0x0D,
} ENUM_TY_DEL_TYPE;

typedef enum {
    TY_DEL_FAILED           = 0,    //!< delete failed
    TY_DEL_SUCCESS          = 0xFF, //!< delete success
} ENUM_TY_DEL_RESULT;

/**@brief   temporary password type  */
typedef enum {
    TY_OP_TMP_PWD_SUCCESS   = 0x00,
    TY_OP_TMP_PWD_FAILED    = 0x01,
    TY_OP_TMP_PWDSN_CAPACITY_FULL = 0x02, //!< ekeys capacity full
} ENUM_TY_TMP_PWD_ERR_CODE;

/***********************************************************************
 ********************* struct ******************************************
 **********************************************************************/
#pragma pack(1)
typedef struct _tuya_add_dp_report {
    UINT16_T slave_id; //!< means the door lock slave id

    UINT8_T open_lock_type;
    UINT8_T step;
    UINT8_T admin_pending;
    UINT8_T account_id;
    UINT8_T pwd_sn;
    UINT8_T capture_cnt;
    UINT8_T reslut;
} tuya_add_dp_report;

typedef struct _tuya_add_btkey_type {
    UINT16_T slave_id;
    UINT8_T account_id;
    UINT8_T admin_pending;
    UINT8_T time_attr[17];
} tuya_add_btkey_type;

typedef struct _tuya_cfg_btkey_type {
    UINT16_T slave_id;
    UINT8_T account_id;
    UINT8_T admin_pending;
    UINT8_T time_attr[17];
} tuya_cfg_btkey_type;

typedef struct _tuya_del_btkey_type {
    UINT16_T slave_id;
} tuya_del_btkey_type;
#pragma pack()

/***********************************************************************
 ********************* variable ****************************************
 **********************************************************************/


/***********************************************************************
 ********************* function ****************************************
 **********************************************************************/
/**
 * @brief tbl_lock_public_dp_parse
 *
 * @param[in] channel: channel
 * @param[in] *dp_object: *dp_object
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_public_dp_parse(UINT8_T channel, VOID_T *dp_object);

/**
 * @brief tbl_lock_fitting_get_btkey_timeliness_attr
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
TYSL_EKEYS_ATTR_ERR_CODE tbl_lock_fitting_get_btkey_timeliness_attr(VOID_T);


#ifdef __cplusplus
}
#endif

#endif /* __TBL_LOCK_FITTING_DP_PARSE_H__ */

