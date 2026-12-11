/**
 * @file tbl_lock_storage.h
 * @brief This is tbl_lock_storage file
 * @version 1.0
 * @date 2021-09-10
 *
 * @copyright Copyright 2021-2023 Tuya Inc. All Rights Reserved.
 *
 */

#ifndef __TBL_LOCK_STORAGE_H__
#define __TBL_LOCK_STORAGE_H__

#include "tuya_cloud_types.h"
#include "tuya_error_code.h"
#include "tbs_storage_env.h"
#include "tbl_lock_comm_def.h"
#if (DEV_ROLE_AS_FITTING)
#include "tbl_blec_bond_mgr.h"
#include "tbl_lock_fitting_storage.h"
#endif
#if (HOMEKEY_ACCESS_ENABLE)
#include "tbl_homekey_include.h"
#endif

#ifdef __cplusplus
extern "C" {
#endif

/***********************************************************************
 ********************* constant ( macro and enum ) *********************
 **********************************************************************/
#ifndef MAX_OPERATION_COUNTS
#define MAX_OPERATION_COUNTS            ( 100 )
#endif

#ifndef STORAGE_RECORD_MAX_ITEMS
#define STORAGE_RECORD_MAX_ITEMS        ( 50 )
#endif

#ifndef STORAGE_OFFLINE_PWD_MAX_ITEMS
#define STORAGE_OFFLINE_PWD_MAX_ITEMS   ( 150 )  //!< 离线密码条数: 每条 8B, 150 条 = 1200B, ENV 16KB 剩余约 520B 余量 (上限 215)
#endif

#ifndef STORAGE_MASTER_INFO_MAX_ITEMS
#define STORAGE_MASTER_INFO_MAX_ITEMS   ( 1+20 ) //!< Storage ble parts master info, The parameter can't exceed 21; Noticed the numbers include phone master
#endif

#if (!DEV_ROLE_AS_FITTING)
#define PARTS_INFO_TOTAL_SIZE           ( 64 + SIZEOF(master_info_store_t)*STORAGE_MASTER_INFO_MAX_ITEMS)
#define FITTING_INFO_TOTAL_SIZE         ( 0 )
#else
#define PARTS_INFO_TOTAL_SIZE           ( 0 )
#define FITTING_INFO_TOTAL_SIZE         ( 64 + BOND_INFO_TOTAL_SIZE ) //btkey info + bond_master_info + bond_slave_info
#endif

#if (HOMEKEY_ACCESS_ENABLE)
#define HOMEKEY_INFO_TOTAL_SIZE         ( STORAGE_HOMEKYE_INFO_TOTAL_SIZE )
#else
#define HOMEKEY_INFO_TOTAL_SIZE         ( 0 )
#endif

#if (configUSE_PHONEKEY_MODULE)
#define PHONEKEY_INFO_TOTAL_SIZE        ( 256 )
#else
#define PHONEKEY_INFO_TOTAL_SIZE        ( 0 )
#endif

/**@brief   Storage capacity definition, include ekys/record/offline password and others.
 *
 * @note    For details see the <flash layout.xlsx> under the sdk directory
 * @note    phonekey info: phone key nfc tag ndef info
 *
 * ----------------------------------------------------------------------------------------------
 * |  storage filed   |   per_object_size  |   support_numbers   |   hdr/other size  |   total  |
 * |    config info   |         512        |       1[fix]        |         0         |    512   |
 * |    ftm info      |         128        |       1[fix]        |         0         |    128   |
 * |    ekeys/pwd     |         16         |     200[variable]   |         0         |    ~     |
 * |  ekeys/pwd attr  |         22         |     200[variable]   |         0         |    ~     |
 * |     record       |         20/48      |     250[variable]   |        12         |    ~     |
 * |    offline pwd   |         8          |     500[variable]   |         4         |    ~     |
 * |  ble parts info  |         12         |     100[variable]   |        64         |    ~     |
 * |  home key  info  |                    |        [variable]   |                   |    ~     |
 * |  fitting info    |         96         |       8[variable]   |        64+64      |    ~     |
 * |  phonekey info   |         256        |       1[variable]   |         0         |    ~     |
 * |     custom1      |         0          |         0           |         0         |    ~     |
 * ----------------------------------------------------------------------------------------------
 */
#if (FSTORAGE_USED_TYPE == FSTORAGE_USED_PAGE)
#define STORAGE_CFG_INFO_PAGE                   ( 0 )
#define STORAGE_PWD_PAGE                        ( 1 )
#define STORAGE_PWD_ATTR_PAGE                   ( 2 )
#define STORAGE_RECORD_PAGE                     ( 3 )
#define STORAGE_OFFLINE_PWD_PAGE                ( 4 )
#define STORAGE_MASTER_INFO_PAGE                ( 5 )
#define STORAGE_CUSTOM_INFO_PAGE                ( 6 )

#define ENV_STORAGE_CFG_INFO_START_ADDR         ( (0 * LOGIC_BLOCK_SIZE) )
#define ENV_STORAGE_FTM_INFO_START_ADDR         ( (0 * LOGIC_BLOCK_SIZE) + 2048 )
#define ENV_STORAGE_PWD_START_ADDR              ( (1 * LOGIC_BLOCK_SIZE) )
#define ENV_STORAGE_PWD_ATTR_START_ADDR         ( (2 * LOGIC_BLOCK_SIZE) )
#define ENV_STORAGE_RECORD_HDR_START_ADDR       ( (3 * LOGIC_BLOCK_SIZE) )
#define ENV_STORAGE_RECORD_START_ADDR           ( (3 * LOGIC_BLOCK_SIZE) + SIZEOF(storage_record_hdr_type) )
#define ENV_STORAGE_OFFLINE_PWD_T0_START_ADDR   ( (4 * LOGIC_BLOCK_SIZE) )
#define ENV_STORAGE_OFFLINE_PWD_START_ADDR      ( (4 * LOGIC_BLOCK_SIZE) + 4 )
#define ENV_STORAGE_PARTS_SLAVE_INFO_START_ADDR ( (5 * LOGIC_BLOCK_SIZE) )
#define ENV_STORAGE_PARTS_MASTER_INFO_START_ADDR      ( (5 * LOGIC_BLOCK_SIZE) + 64 )
#define ENV_STORAGE_CUSTOM_INFO_START_ADDR      ( (6 * LOGIC_BLOCK_SIZE) )

#elif (FSTORAGE_USED_TYPE == FSTORAGE_USED_ENV)
#define ENV_STORAGE_START_ADDR                  ( 0 )

#define ENV_STORAGE_CFG_INFO_START_ADDR         ( ENV_STORAGE_START_ADDR )
#define ENV_STORAGE_FTM_INFO_START_ADDR         ( ENV_STORAGE_CFG_INFO_START_ADDR + 512 )
#define ENV_STORAGE_PWD_START_ADDR              ( ENV_STORAGE_FTM_INFO_START_ADDR + 128 )
#define ENV_STORAGE_PWD_ATTR_START_ADDR         ( ENV_STORAGE_PWD_START_ADDR + SIZEOF(ekeys_store_t)*STORAGE_EKEYS_MAX_ITEMS )
#define ENV_STORAGE_RECORD_HDR_START_ADDR       ( ENV_STORAGE_PWD_ATTR_START_ADDR + SIZEOF(ekeys_attr_store_t)*STORAGE_EKEYS_MAX_ITEMS )
#define ENV_STORAGE_RECORD_START_ADDR           ( ENV_STORAGE_RECORD_HDR_START_ADDR + SIZEOF(storage_record_hdr_type) )

#define ENV_STORAGE_OFFLINE_PWD_INFO_START_ADDR ( ENV_STORAGE_RECORD_START_ADDR + SIZEOF(storage_record_type)*STORAGE_RECORD_MAX_ITEMS )
#define ENV_STORAGE_OFFLINE_PWD_T0_START_ADDR   ( ENV_STORAGE_OFFLINE_PWD_INFO_START_ADDR )
#define ENV_STORAGE_OFFLINE_PWD_START_ADDR      ( ENV_STORAGE_OFFLINE_PWD_T0_START_ADDR + 64 )

// as lock [parts]
#define ENV_STORAGE_PARTS_SLAVE_INFO_START_ADDR ( ENV_STORAGE_OFFLINE_PWD_START_ADDR + SIZEOF(offline_pwd_store_t)*STORAGE_OFFLINE_PWD_MAX_ITEMS)
#define ENV_STORAGE_PARTS_MASTER_INFO_START_ADDR ( ENV_STORAGE_PARTS_SLAVE_INFO_START_ADDR + 64 )

// support apple homekey
#define ENV_STORAGE_HOMEKEY_INFO_START_ADDR     ( ENV_STORAGE_PARTS_SLAVE_INFO_START_ADDR + PARTS_INFO_TOTAL_SIZE )

// as fitting
#define ENV_STORAGE_BTKEY_INFO_START_ADDR       ( ENV_STORAGE_HOMEKEY_INFO_START_ADDR + HOMEKEY_INFO_TOTAL_SIZE )
#define ENV_STORAGE_BOND_INFO_START_ADDR        ( ENV_STORAGE_BTKEY_INFO_START_ADDR + 64 )

// support tuya phone key
#define ENV_STORAGE_PHONEKEY_INFO_START_ADDR    ( ENV_STORAGE_BTKEY_INFO_START_ADDR + FITTING_INFO_TOTAL_SIZE )

// custom info
#define ENV_STORAGE_CUSTOM_INFO_START_ADDR      ( ENV_STORAGE_PHONEKEY_INFO_START_ADDR + PHONEKEY_INFO_TOTAL_SIZE )

#endif

/**@brief   lock config parameter storge addr */
#define CFG_INFO_DATA_FLAG_ADDR                     ( 0 )
#define CFG_INFO_LOCK_FACTORY_STU_ADDR              ( CFG_INFO_DATA_FLAG_ADDR + 16 )
#define CFG_INFO_MOTOR_PARAS_ADDR                   ( CFG_INFO_LOCK_FACTORY_STU_ADDR + 1 )
#define CFG_INFO_PWDSN_BITMAP_ADDR                  ( CFG_INFO_MOTOR_PARAS_ADDR + SIZEOF(motor_driving_paras_type) )

#define CFG_INFO_TIMESTAMP_ADDR                     ( CFG_INFO_PWDSN_BITMAP_ADDR + (4*PWDSN_BITMAP_GROUP) )
#define CFG_INFO_TIMEZONE_ADDR                      ( CFG_INFO_TIMESTAMP_ADDR + 4 )
#define CFG_INFO_VOLUME_ADDR                        ( CFG_INFO_TIMEZONE_ADDR + 4 )
#define CFG_INFO_AUTH_COMBINE_TYPE_ADDR             ( CFG_INFO_VOLUME_ADDR + 1 )
#define CFG_INFO_LOCK_OPENED_WARNING_STU_ADDR       ( CFG_INFO_AUTH_COMBINE_TYPE_ADDR +  1)
#define CFG_INFO_LOCK_OPENED_WARNING_PERIOD_ADDR    ( CFG_INFO_LOCK_OPENED_WARNING_STU_ADDR + 1 )
#define CFG_INFO_HOME_DEFENSE_MODE_STU_ADDR         ( CFG_INFO_LOCK_OPENED_WARNING_PERIOD_ADDR + 1 )
#define CFG_INFO_DISTURB_MODE_STU_ADDR              ( CFG_INFO_HOME_DEFENSE_MODE_STU_ADDR + 1 )
#define CFG_INFO_DISTURB_MODE_TIMESLOT_ADDR         ( CFG_INFO_DISTURB_MODE_STU_ADDR + 1 )
#define CFG_INFO_LOCK_TAMPER_ALARM_STU_ADDR         ( CFG_INFO_DISTURB_MODE_TIMESLOT_ADDR + 4 )
#define CFG_INFO_REMOTE_UNLOCK_SECRET_KEY_ADDR      ( CFG_INFO_LOCK_TAMPER_ALARM_STU_ADDR + 1 )

#define CFG_INFO_AUTOLOCK_STU_ADDR                  ( CFG_INFO_REMOTE_UNLOCK_SECRET_KEY_ADDR + SIZEOF(remote_unlock_secret_key_t) )
#define CFG_INFO_AUTOLOCK_DURATION_ADDR             ( CFG_INFO_AUTOLOCK_STU_ADDR + 1 )
#define CFG_INFO_LATCH_OPENED_STU_ADDR              ( CFG_INFO_AUTOLOCK_DURATION_ADDR + 4 )
#define CFG_INFO_LATCH_OPENED_COUNTDOWN_ADDR        ( CFG_INFO_LATCH_OPENED_STU_ADDR + 1 )
#define CFG_INFO_LOCK_LANGUAGE_ADDR                 ( CFG_INFO_LATCH_OPENED_COUNTDOWN_ADDR + 2)
#define CFG_INFO_LOCK_WELCOME_NAME_ADDR             ( CFG_INFO_LOCK_LANGUAGE_ADDR + 1 )

#define CFG_INFO_LOCK_DOORBELL_SOUND_ADDR           ( CFG_INFO_LOCK_WELCOME_NAME_ADDR + 64 )
#define CFG_INFO_LOCK_MOTOR_DIRECT_ADDR             ( CFG_INFO_LOCK_DOORBELL_SOUND_ADDR + 1 )
#define CFG_INFO_LOCK_ELECTRIC_ANTI_LOCK_STU_ADDR   ( CFG_INFO_LOCK_MOTOR_DIRECT_ADDR + 1 )
#define CFG_INFO_LOCK_VERIFY_STU_ADDR               ( CFG_INFO_LOCK_ELECTRIC_ANTI_LOCK_STU_ADDR + 1 )

#define CFG_INFO_BLE_NEAR_FIELD_UNLOCK_STU_ADDR     ( CFG_INFO_LOCK_VERIFY_STU_ADDR + 1)
#define CFG_INFO_BLE_NEAR_FIELD_UNLOCK_AUTOLOCK_DURATION_ADDR     ( CFG_INFO_BLE_NEAR_FIELD_UNLOCK_STU_ADDR + 1)

#define CFG_INFO_LOCK_BINDING_STU_ADDR              ( CFG_INFO_BLE_NEAR_FIELD_UNLOCK_AUTOLOCK_DURATION_ADDR + 4)
#define CFG_INFO_LOCK_TAMPER_ALARM_FUNC_ADDR        ( CFG_INFO_LOCK_BINDING_STU_ADDR + 1)

//stay alarm class
#define CFG_INFO_STAY_ALARM_MODE_ADDR               ( CFG_INFO_LOCK_TAMPER_ALARM_FUNC_ADDR + 1 )
#define CFG_INFO_STAY_HOLD_DURATION_ADDR            ( CFG_INFO_STAY_ALARM_MODE_ADDR + 1 )
#define CFG_INFO_STAY_PIR_SENSITIVITY_ADDR          ( CFG_INFO_STAY_HOLD_DURATION_ADDR + 4 )
#define CFG_INFO_STAY_CAPTURE_MEDIA_TYPE_ADDR       ( CFG_INFO_STAY_PIR_SENSITIVITY_ADDR + 1 )

#define CFG_INFO_PHOTO_MODE                         ( CFG_INFO_STAY_CAPTURE_MEDIA_TYPE_ADDR + 1 )
#define CFG_INFO_BATTERY_PERCENT_ADDR               ( CFG_INFO_PHOTO_MODE + 1 )
#define CFG_INFO_FITTING_OPEN_LOCK_POLICY_ADDR      ( CFG_INFO_BATTERY_PERCENT_ADDR + 1 )

// dst begin-end timestamp
#define CFG_INFO_DST_TIMESTAMP_ADDR                 ( CFG_INFO_FITTING_OPEN_LOCK_POLICY_ADDR + 1)

#define CFG_INFO_PHONEKEY_UNLOCK_STU_ADDR           ( CFG_INFO_DST_TIMESTAMP_ADDR + 8)

/***********************************************************************
 ********************* struct ******************************************
 **********************************************************************/
/**@brief   lock config parameter related definitions. */
#pragma pack(1)
typedef struct _cfg_info_t {
    UINT8_T lock_data_flag[16];                         //!< config data verifie magicnum

    UINT8_T lock_factory_stu;                           //!< lock factory state
    motor_driving_paras_type motor;                     //!< motor control parameters
    UINT32_T pwdsn_bitmap[PWDSN_BITMAP_GROUP];          //!< ekeys bitmap

    UINT32_T timestamp;                                 //!< unix-timestamp
    int32_t timezone;                                   //!< timezone, actual time zone multiply by 100
    UINT8_T audio_volume;                               //!< audio volume
    UINT8_T combine_auth_type;                          //!< auth type, single or combine
    UINT8_T lock_opened_warning_stu;                    //!< the door keep opened warning state
    UINT8_T lock_opened_warning_period;                 //!< the door unclosed after unlocking x period
    UINT8_T  guard_mode_stu;                            //!< guard mode open or close state
    UINT8_T  disturb_mode_stu;                          //!< disturb mode state 0-turn off 1-turn on
    UINT16_T disturb_mode_start_timeslot;               //!< disturb mode start time of day, the format is hh:mm, unified convert to minutes
    UINT16_T disturb_mode_end_timeslot;                 //!< disturb mode end time of day, the format is hh:mm, unified convert to minutes

    UINT8_T tamper_alarm_stu;                           //!< tamper alarm state
    remote_unlock_secret_key_t remote_unlock_secret_key; //!< remote unlock secret key

    UINT8_T autolock_stu;                               //!< autolock state, 1-auto lock, 0-manual lock
    UINT32_T autolock_duration;                         //!< autolock duration, unit:s
    UINT8_T latch_opened_stu;                           //!< keep opened mode state, 1-keep opened
    UINT16_T latch_opened_countdown;                    //!< keep opened mode autolock countdown, unit:minute
    UINT8_T lock_language;                              //!< lock display language
    UINT8_T lock_welcome_name[64];                      //!< lock welcome speech

    UINT8_T doorbell_sound;                             //!< doorbell sound
    UINT8_T motor_direct;                               //!< motor direct, used for left and right door opening
    UINT8_T electric_anti_lock_stu;                     //!< indoor electronic anti lock status
    UINT8_T lock_verify_stu;                            //!< lock verification status

    UINT8_T ble_near_field_unlock_mode;                 //!< ble near field unlock mode
    UINT32_T ble_near_field_unlock_autolock_duration;   //!< ble near field unlock autolock duration, unit:s

    UINT8_T lock_binding_stu;                           //!< lock binding state
    UINT8_T tamper_alarm_func;                          //!< tamper alarm function enable state

    //stay alarm class
    UINT8_T stay_alarm_mode;
    UINT32_T stay_hold_duration;
    UINT8_T stay_pir_sensitivity;
    UINT8_T stay_capture_media_type;

    UINT8_T photo_mode;
    UINT8_T original_battery_percent;

    UINT8_T fitting_open_lock_policy;                   //!< used for fitting dev, 0-multiple 1-single
    // UINT8_T rsv[20];
    UINT32_T dst_start_timestamp;                       //!< if 0, dst Invalid
    UINT32_T dst_end_timestamp;                         //!< if 0, dst Invalid

    UINT8_T phonekey_func_stu;

    UINT8_T rsv[11];
} cfg_info_t;
#pragma pack()

typedef union {
    cfg_info_t  info;
    UINT32_T    padding[CEIL_DIV(SIZEOF(cfg_info_t), 4)];
} cfg_params_store_t;

/**@brief   storage ekeys related definitions. */
#pragma pack(1)
typedef union _ekeys_content_info_t {
    UINT8_T data[16];
    struct {
        UINT64_T pwd        :64; //!< ekeys valid info, such as password, nfc card number, fingerprint id
        UINT32_T pwd_len    :4;  //!< ekeys valid info length, such as password length
        UINT32_T pwd_stu    :4;  //!< ekeys state
        UINT32_T account_id :8;  //!< ekeys associated user
        UINT32_T pwd_type   :4;  //!< ekeys type
        UINT32_T len        :4;  //!< equal to pwd_len
        UINT32_T is_admin   :1;  //!< 0-User 1-Admin
        UINT32_T reserved   :7;  //!< reserved
        UINT32_T cloud_sn   :16; //!< cloud unique serial number, used for temporary password mapping
        UINT32_T slave_id   :16; //!< slave id, used for fitting dev
    } bits1;
} ekeys_content_info_t;
#pragma pack()

typedef union {
    ekeys_content_info_t  info;
    UINT32_T    padding[CEIL_DIV(SIZEOF(ekeys_content_info_t), 4)];
} ekeys_store_t;

/**@brief   storage ekeys attr related definitions. */
#pragma pack(1)
typedef union _permission_ctrl {
    UINT16_T data;
    struct {
        UINT16_T add        :1;
        UINT16_T del        :1;
        UINT16_T change     :1;
        UINT16_T reset      :1;
        UINT16_T reserved   :12;
    } bits1;
} permission_ctrl;
#pragma pack()

#pragma pack(1)
typedef struct _ekeys_attribute_into_t {
    // Total 13+9=22byts
    UINT32_T start_time;            //!< vaild start timestamp-unix
    UINT32_T end_time;              //!< vaild end timestamp-unix
    permission_ctrl permission;     //!< unused
    UINT8_T remote_local_flag   :8; //!< unused
    UINT8_T nTimes              :8; //!< used times
    UINT8_T pwd_stu             :2; //!< unused
    UINT8_T reserved            :6; //!< reserved

    UINT8_T  cycle_type         :8;  //!< cycle type[1-by day; 2-by month; 3-by week]
    UINT32_T cycle_data         :32; //!< cycle data
    UINT16_T start_timeslot     :16; //!< start time of day, the format is hh:mm, unified convert to minutes
    UINT16_T end_timeslot       :16; //!< end time of day, the format is hh:mm, unified convert to minutes
} ekeys_attribute_into_t;
#pragma pack()

typedef union {
    ekeys_attribute_into_t  info;
    UINT32_T    padding[CEIL_DIV(SIZEOF(ekeys_attribute_into_t), 4)];
} ekeys_attr_store_t;

/**@brief   storage record related definitions. */
/********************** storage record related definitions **********************/
#if (configSUPPORT_REAL_BLE_PARTS)
#define RECORD_PAYLOAD_MAXSIZE      ( 36 )  // Notfiy: Per record size equal to 9+36--> 48bytes
#else
#define RECORD_PAYLOAD_MAXSIZE      ( 8 )   // Notfiy: Per record size equal to 9+8 --> 20bytes
#endif

#pragma pack(1)
typedef struct _storage_record_hdr_t {
    UINT32_T magic_num;     //!< reocrd hrd info magic num
    UINT16_T wr_ptr;        //!< reocrd storage write ptr
    UINT16_T rd_ptr;        //!< reocrd storage read ptr
    UINT16_T record_seq;    //!< reocrd storage seq
} storage_record_hdr_t;
#pragma pack()

typedef union {
    storage_record_hdr_t  info;
    UINT32_T    padding[CEIL_DIV(SIZEOF(storage_record_hdr_t), 4)];
} storage_record_hdr_type;

// Notfiy: Per record size equal to 12bytes
#pragma pack(1)
typedef struct _storage_record_t {
    //uint16_t record_seq;  //!< reocrd unique seq
    uint8_t user_id;        //!< operate user id
    uint32_t timestamp;     //!< operate timestamp-unix

    uint8_t dp_id;          //!< operate record dp id
    uint8_t dp_tp;          //!< operate record dp type
    uint16_t dp_len;        //!< operate record dp data length
    uint8_t dp_data[RECORD_PAYLOAD_MAXSIZE]; //!< operate record dp data
} storage_record_t;
#pragma pack()

typedef union {
    storage_record_t  info;
    uint32_t    padding[CEIL_DIV(SIZEOF(storage_record_t), 4)];
} storage_record_type;

/**@brief   storage offline pwd related definitions. */
#pragma pack(1)
typedef union _offline_pwd_info_t {
    UINT8_T data[5];
    struct {
        UINT8_T pwd_stu     :4; //!< offline password state
        UINT8_T pwd_type    :4; //!< offline password type
        UINT32_T pwd        :32; //!< offline password content
    } bits1;
} offline_pwd_info_t;
#pragma pack()

typedef union {
    offline_pwd_info_t  info;
    UINT32_T    padding[CEIL_DIV(SIZEOF(offline_pwd_info_t), 4)];
} offline_pwd_store_t;

/**@brief   storage record related definitions. */
#pragma pack(1)
typedef struct {
    uint16_t id;        //!< master id
    uint8_t  srand[8];  //!< srand nums
} master_info_t;
#pragma pack()

typedef union {
    master_info_t  info;
    uint32_t    padding[CEIL_DIV(SIZEOF(master_info_t), 4)];
} master_info_store_t;

#pragma pack(1)
typedef struct {
    env_desc_info_t env;
    UINT8_T magic_data[16];

    BOOL_T storage_ekeys_data_encryption;           //!< Storage open lock type encryption; 0-No 1-Yes
    BOOL_T custom_data_clear_when_reset_factory;    //!< whether clear custom data when reset factory, 0-No 1-Yes
    UINT32_T custom_data_filed_wanted_size;         //!< storage custom data filed wanted size
} storage_desc_info_t;
#pragma pack()

/***********************************************************************
 ********************* variable ****************************************
 **********************************************************************/
typedef cfg_params_store_t  CfgInfoStoreType;
typedef ekeys_store_t       PwdStoreType;
typedef ekeys_attr_store_t  PwdAttributeType;
typedef offline_pwd_store_t OfflinePwdStoreType;
typedef master_info_store_t MasterInfoStoreType;

/***********************************************************************
 ********************* function ****************************************
 **********************************************************************/

/**
 * @brief tbl_lock_storage_write_cfg_info
 *
 * @param[in] addr: addr
 * @param[in] *buff: *buff
 * @param[in] len: len
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_storage_write_cfg_info(UINT32_T addr, UINT8_T *data, UINT16_T len);

/**
 * @brief tbl_lock_storage_read_cfg_info
 *
 * @param[in] addr: addr
 * @param[in] *buff: *buff
 * @param[in] len: len
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_storage_read_cfg_info(UINT32_T addr, UINT8_T *data, UINT16_T len);

/**
 * @brief tbl_lock_storage_write_ekey_data
 *
 * @param[in] addr: addr
 * @param[in] *buff: *buff
 * @param[in] len: len
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_storage_write_ekey_data(UINT32_T addr, UINT8_T *data, UINT16_T len);

/**
 * @brief tbl_lock_storage_read_ekey_data
 *
 * @param[in] addr: addr
 * @param[in] *buff: *buff
 * @param[in] len: len
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_storage_read_ekey_data(UINT32_T addr, UINT8_T *data, UINT16_T len);

/**
 * @brief tbl_lock_storage_read_ekey_attr_data
 *
 * @param[in] addr: addr
 * @param[in] *buff: *buff
 * @param[in] len: len
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_storage_read_ekey_attr_data(UINT32_T addr, UINT8_T *data, UINT16_T len);

/**
 * @brief tbl_lock_storage_write_ekey_attr_data
 *
 * @param[in] addr: addr
 * @param[in] *buff: *buff
 * @param[in] len: len
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_storage_write_ekey_attr_data(UINT32_T addr, UINT8_T *data, UINT16_T len);

/**
 * @brief tbl_lock_storage_write_record_hdr_data
 *
 * @param[in] addr: addr
 * @param[in] *data: *data
 * @param[in] len: len
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_storage_write_record_hdr_data(UINT32_T addr, UINT8_T *data, UINT16_T len);

/**
 * @brief tbl_lock_storage_read_record_hdr_data
 *
 * @param[in] addr: addr
 * @param[in] *data: *data
 * @param[in] len: len
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_storage_read_record_hdr_data(UINT32_T addr, UINT8_T *data, UINT16_T len);

/**
 * @brief tbl_lock_storage_read_record_data
 *
 * @param[in] addr: addr
 * @param[in] *buff: *buff
 * @param[in] len: len
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_storage_read_record_data(UINT32_T addr, UINT8_T *data, UINT16_T len);

/**
 * @brief tbl_lock_storage_write_record_data
 *
 * @param[in] addr: addr
 * @param[in] *buff: *buff
 * @param[in] len: len
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_storage_write_record_data(UINT32_T addr, UINT8_T *data, UINT16_T len);

/**
 * @brief tbl_lock_storage_offline_pwd_t0_read_data
 *
 * @param[in] addr: addr
 * @param[in] *data: *data
 * @param[in] len: len
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_storage_offline_pwd_t0_read_data(UINT32_T addr, UINT8_T *data, UINT16_T len);

/**
 * @brief tbl_lock_storage_offline_pwd_t0_write_data
 *
 * @param[in] addr: addr
 * @param[in] *data: *data
 * @param[in] len: len
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_storage_offline_pwd_t0_write_data(UINT32_T addr, UINT8_T *data, UINT16_T len);

/**
 * @brief tbl_lock_storage_offline_pwd_read_data
 *
 * @param[in] addr: addr
 * @param[in] *data: *data
 * @param[in] len: len
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_storage_offline_pwd_read_data(UINT32_T addr, UINT8_T *data, UINT16_T len);

/**
 * @brief tbl_lock_storage_offline_pwd_write_data
 *
 * @param[in] addr: addr
 * @param[in] *data: *data
 * @param[in] len: len
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_storage_offline_pwd_write_data(UINT32_T addr, UINT8_T *data, UINT16_T len);

/**
 * @brief tbl_lock_fstorage_custom_info_read_data
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_fstorage_custom_info_read_data(UINT32_T addr, UINT8_T *data, UINT16_T len);

/**
 * @brief tbl_lock_fstorage_custom_info_write_data
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_fstorage_custom_info_write_data(UINT32_T addr, UINT8_T *data, UINT16_T len);

/**
 * @brief tbl_lock_storage_clear_local_user_data
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_storage_clear_local_user_data(VOID_T);

/**
 * @brief tbl_lock_storage_restore_factory_settings
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_storage_restore_factory_settings(VOID_T);

/**
 * @brief tbl_lock_storage_record_restore_factory_settings
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_storage_record_restore_factory_settings(VOID_T);

/**
 * @brief tbl_lock_storage_ekeys_restore_factory_settings
 *
 * @param[in] restore_factory_pwd: restore_factory_pwd
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_storage_ekeys_restore_factory_settings(VOID_T);

/**
 * @brief tbl_lock_storage_offline_pwd_restore_factory_settings
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_storage_offline_pwd_restore_factory_settings(VOID_T);

/**
 * @brief tbl_lock_storage_ble_parts_restore_factory_settings
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_storage_ble_parts_restore_factory_settings(VOID_T);

/**
 * @brief tbl_lock_storage_custom_info_restore_factory_settings
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_storage_custom_info_restore_factory_settings(VOID_T);

/**
 * @brief tbl_lock_storage_init
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_storage_init(storage_desc_info_t *storage_info);


#ifdef __cplusplus
}
#endif

#endif /* __TBL_LOCK_STORAGE_H__ */

