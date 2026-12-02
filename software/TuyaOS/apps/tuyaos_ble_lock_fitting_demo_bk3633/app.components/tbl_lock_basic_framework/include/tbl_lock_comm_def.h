/**
 * @file tbl_lock_comm_def.h
 * @brief This is tbl_lock_comm_def file
 * @version 1.0
 * @date 2021-09-10
 *
 * @copyright Copyright 2021-2023 Tuya Inc. All Rights Reserved.
 *
 */

#ifndef __TBL_LOCK_COMM_DEF_H__
#define __TBL_LOCK_COMM_DEF_H__

#if defined ( __CC_ARM   )
    #pragma anon_unions
#endif

#include "tuya_cloud_types.h"
#include "tuya_error_code.h"
#include "tal_utc.h"
#include "tuya_smartlock_config.h"

#ifdef __cplusplus
extern "C" {
#endif

/***********************************************************************
 ********************* constant ( macro and enum ) *********************
 **********************************************************************/
#define MAX_EKEYS_COUNT             ( STORAGE_EKEYS_MAX_ITEMS )

#if ((MAX_OPERATION_COUNTS > MAX_EKEYS_COUNT) && (MAX_EKEYS_COUNT != 0))
#undef MAX_OPERATION_COUNTS
#define MAX_OPERATION_COUNTS        ( MAX_EKEYS_COUNT )
#endif

#define PWDSN_BITMAP_GROUP          ((MAX_EKEYS_COUNT/32) + 1)
#define PWDSN_BITMAP_SIZE           ( PWDSN_BITMAP_GROUP << 2)

#define MAX_PASSWORD_NUMBERS        ( 10 )  //!< Maximum number of passwords allowed
#define MAX_INPUT_KEY_COUNT         ( 32 )  //!< The maximum number of keys allowed to be entered at one time

typedef enum {
    EKEYS_ATTR_VERIFY_PASS          = ( 0 ),    //!< ekeys attr ok
    EKEYS_ATTR_NOT_AVAILABLE        = ( -1 ),   //!< ekeys attr err, current is unavailable
    EKEYS_ATTR_AVAILABLE_CNT_ERR    = ( -2 ),   //!< ekeys attr err, effective times used up
    EKEYS_ATTR_TIME_SYNC_ERR        = ( -3 ),   //!< ekeys attr err, time is not sync
    EKEYS_ATTR_START_TIME_ERR       = ( -4 ),   //!< ekeys attr err, current time(timestamp) < ekeys effective start timestamp
    EKEYS_ATTR_END_TIME_ERR         = ( -5 ),   //!< ekeys attr err, current time(timestamp) > ekeys effective ending timestamp
    EKEYS_ATTR_PERIOD_ERR           = ( -6 ),   //!< ekeys attr err, not within repeated days
    EKEYS_ATTR_PERIOD_START_TIME_ERR= ( -7 ),   //!< ekeys attr err, current time(hh:mm) < ekeys effective start timeslot(hh:mm)
    EKEYS_ATTR_PERIOD_END_TIME_ERR  = ( -8 ),   //!< ekeys attr err, current time(hh:mm) > ekeys effective ending timeslot(hh:mm)
    EKEYS_ATTR_IS_NOT_EXIST         = ( -9 ),   //!< not exist ekeys
} TYSL_EKEYS_ATTR_ERR_CODE;

/**@brief Macro for performing integer division, making sure the result is rounded up.
 *
 * @details One typical use for this is to compute the number of objects with size B is needed to
 *          hold A number of bytes.
 *
 * @param[in]   A   Numerator.
 * @param[in]   B   Denominator.
 *
 * @return      Integer result of dividing A by B, rounded up.
 */
#define CEIL_DIV(A, B)      (((A) + (B) - 1) / (B))

#define ABS_DIFF(a, b)  ((a) > (b) ? ((a) - (b)) : ((b) - (a)))

/**@brief    control open doorlock mode */
typedef enum {
    OPEN_LOCK_WITH_CLOSE=0,
    OPEN_LOCK_KEEP,
    CLOSE_LOCK_KEEP,
} ENUM_OPEN_LOCK_MODE;

/**@brief    manual operate doorlock mode */
typedef enum {
    MANUAL_CLOSE_DOORLOCK = 0,
    MANUAL_OPEN_DOORLOCK,
} ENUM_MANUAL_OPERATE_LOCK_MODE;

/**@brief    open doorlock authentication type */
typedef enum {
    AUTHENTICATION_TYPE_NONE = 0,
    AUTHENTICATION_TYPE_PWD,                    //!< user/common password auth
    AUTHENTICATION_TYPE_NFC,                    //!< nfc auth
    AUTHENTICATION_TYPE_FP,                     //!< fingerprint auth
    AUTHENTICATION_TYPE_BLE,                    //!< local ble auth, unlock via ble near field
    AUTHENTICATION_TYPE_APP_REMOTE,             //!< remote ble auth, unlock via ble gataway
    AUTHENTICATION_TYPE_AUDIO_REMOTE,           //!< remote audio auth, unlock via alexa/google audio dev
    AUTHENTICATION_TYPE_DYNAMIC_PWD,            //!< dynamic password
    AUTHENTICATION_TYPE_OFFLINE_PWD,            //!< offline password
    AUTHENTICATION_TYPE_OFFLINE_PWD_CLEAR_ONE,  //!< clear single offline password
    AUTHENTICATION_TYPE_OFFLINE_PWD_CLEAR_ALL,  //!< clear all offline passwords
    AUTHENTICATION_TYPE_TEMPORARY_PWD,          //!< temporary password
    AUTHENTICATION_TYPE_MECHANICAL_KEY,         //!< mechanical key
    AUTHENTICATION_TYPE_COMBINE,                //!< Combined auth, such as password+fingerprint

    AUTHENTICATION_TYPE_FACEID,                 //!< Face recognition auth
    AUTHENTICATION_TYPE_IRIS,                   //!< iris recognition auth
    AUTHENTICATION_TYPE_PALM_VEIN,              //!< palm vein / palm print auth
    AUTHENTICATION_TYPE_FINGER_VEIN,            //!< Finger vein auth
    AUTHENTICATION_TYPE_INSIDE_HANDLE,          //!< Inner handle
    AUTHENTICATION_TYPE_BLE_NEAR_FIELD,         //!< ble near field unlock
    AUTHENTICATION_TYPE_HOMEKIT,                //!< via homekit unlock
    AUTHENTICATION_TYPE_WRC,                    //!< wireless remote controller unlock
    AUTHENTICATION_TYPE_BTKEY,                  //!< fitting-bluetooth key

    AUTHENTICATION_TYPE_PHONEKEY,              //!< phone key

    AUTHENTICATION_TYPE_FACTORY = 0xFE,         //!< in factory state unlock auth
} ENUM_OPEN_LOCK_METHOD_TYPE;

/********************** ekeys related definitions **********************/
/**@brief     ekyes state typedef */
typedef enum {
    EKEYS_STATE_EMPTY=0x00,
    EKEYS_STATE_UNAVAILABLE,
    EKEYS_STATE_AVAILABLE,
} ENUM_EKEYS_STATE;

/**@brief     ekyes type */
typedef enum {
    OPEN_LOCK_TYPE_NONE = 0,
    OPEN_LOCK_TYPE_PWD,
    OPEN_LOCK_TYPE_NFC,
    OPEN_LOCK_TYPE_FP,
    OPEN_LOCK_TYPE_FACE,
    OPEN_LOCK_TYPE_PALM_VEIN,                   //!< palm vein or palm print
    OPEN_LOCK_TYPE_FINGER_VEIN,                 //!< finger print
    OPEN_LOCK_TYPE_WRC,                         //!< wireless remote controller
    OPEN_LOCK_TYPE_IRIS = 0x09,                 //!< iris
    OPEN_LOCK_TYPE_PHONEKEY = 0x0A,            //!< phone key

    OPEN_LOCK_TYPE_TIMELINESS_PWD = 0x0D,       //!< timeliness password
    OPEN_LOCK_TYPE_TEMPORARY_PWD  = 0x0F,       //!< temporary password(virtual type, used storage)
    OPEN_LOCK_TYPE_REAL_TEMPORARY_PWD = 0xF0,   //!< temporary password(real type)
    OPEN_LOCK_TYPE_ALL = 0xFF,
} ENUM_OPEN_LOCK_EKEYS_TYPE;

/**@brief     ekyes or user freeze/unfreeze type */
typedef enum {
    EKEYS_UNFREEZE_STATE = 0x00,
    EKEYS_FREEZE_STATE,

    USER_UNFREEZE_STATE = 0x00,
    USER_FREEZE_STATE,
} ENUM_FREEZE_THAW_STATE;

/**@brief     password work mode */
typedef enum {
    PWD_WORK_MODE_MATCH = 1,
    PWD_WORK_MODE_ADD,
    PWD_WORK_MODE_ADD_CONFIRM,
} ENUM_PWD_WMODE;

/**@brief     password matching state */
typedef enum {
    PWD_MATCH_STATE_EMPTY       = 0x0F,
    PWD_MATCH_STATE_UNAVAILABLE = 0x0E,
    PWD_MATCH_STATE_OK          = 0x0D,
} ENUM_PWD_MATCH_STATE;

/**@brief     password matching update operate type */
typedef enum {
    PWD_MATCH_UPDATE_ADD = 1,
    PWD_MATCH_UPDATE_MODFIY,
    PWD_MATCH_UPDATE_DEL,
} ENUM_PWD_MATCH_UPDATE;

typedef enum {
    LOCK_CLOSED = 0,
    LOCK_OPENED,
    LOCK_STATE_UNKNOWN,

    LOCK_JAMMED = 0x80, //!< bit7=1, means jammed
} EUNM_LOCK_STATE;

/********************** fingerprint related definitions **********************/
/**@brief     fingerprint operate commands */
typedef enum {
    FP_NULL = 0,

    FP_ENROLL =1,               //!< enroll
    FP_MATCH1N,                 //!< 1:N match
    FP_ERASE_ONE,               //!< erase one fingerprint
    FP_ERASE_MULTIPLE,          //!< erase batch fingerprints
    FP_ERASE_ALL,               //!< erase all fingerprints
    FP_HANDSHARK,               //!< communication handshark
    FP_CAPTURE_IMAGE,           //!< capture fingerprint iamge
    FP_GENERAL_EXTRACT,         //!< general fingerprint extract
    FP_GENERAL_TEMPLETE,        //!< general fingerprint templete
    FP_STORE_TEMPLETE,          //!< storage fingerprint templete
    FP_CAPTURE_AND_EXTRACT,     //!< capture fingerprint iamge then general extract
    FP_GET_ID_AVAILABILITY,     //!< get available fingerprint id
    FP_GET_VALID_TEMPLETE_NUMS, //!< Get the number of enroll fingerprints
    FP_SET_PARAMS,              //!< setting params

    FP_INTO_SLEEP       = 0xF0, //!< into sleep mode
    FP_BROKEN_OPERATE   = 0xFC, //!< broken current operate
    FP_SUSPEND          = 0xFD, //!< fingerprint suspend(logic state)
    FP_ENROLL_MID       = 0xFE, //!< fingerprint enroll process
    FP_UNSUPPORT_CMD    = 0xFF, //!< unknow cmd
} EUNM_FP_CMD_TYPE;

/**@brief     bm: face/palm vein operate commands */
typedef enum {
    BM_NULL = 0,

    BM_ENROLL =1,               //!< enroll
    BM_MATCH1N,                 //!< 1:N match
    BM_ERASE_ONE,               //!< erase one biometric
    BM_ERASE_MULTIPLE,          //!< erase batch biometric
    BM_ERASE_ALL,               //!< erase all biometric
    BM_HANDSHARK,               //!< communication handshark
    BM_CAPTURE_IMAGE,           //!< capture biometric iamge
    BM_GENERAL_EXTRACT,         //!< general biometric extract
    BM_GENERAL_TEMPLETE,        //!< general biometric templete
    BM_STORE_TEMPLETE,          //!< storage biometric templete
    BM_CAPTURE_AND_EXTRACT,     //!< capture biometric iamge then general extract
    BM_GET_ID_AVAILABILITY,     //!< get available biometric id
    BM_GET_VALID_TEMPLETE_NUMS, //!< Get the number of enroll biometric
    BM_SET_PARAMS,              //!< setting params

    BM_ENROLL_SPECIFY_FACE,     //!< Specifily enroll face
    BM_ENROLL_SPECIFY_PALM,     //!< Specifily enroll palm vien

    BM_QRCODE_SCAN      = 0xEF, //!< qrcode scan

    BM_INTO_SLEEP       = 0xF0, //!< into sleep mode
    BM_BROKEN_OPERATE   = 0xFC, //!< broken current operate
    BM_SUSPEND          = 0xFD, //!< biometric suspend(logic state)
    BM_ENROLL_MID       = 0xFE, //!< biometric enroll process
    BM_UNSUPPORT_CMD    = 0xFF, //!< unknow cmd
} EUNM_BIOMETRIC_CMD_TYPE;

/**@brief     fingerprint/face/palm work mode */
typedef enum {
    BM_WORK_MODE_MATCH = 1,
    BM_WORK_MODE_ENROLL,
} ENUM_BM_WMODE;

/**@brief     operate fingerprint/face/palm result typedef */
typedef enum {
    BM_OP_SUCCESS = 0,
    BM_OP_FAILED,
    BM_OP_RETRY_PROMPT,
} ENUM_BM_OP_CODE;

/**@brief     bm fingerprint/face/palm type typedef */
typedef enum {
    BM_TYPE_FP = 0,
    BM_TYPE_FACE,
    BM_TYPE_PALM_VEIN,
    BM_TYPE_FINGER_VEIN,
    BM_TYPE_IRIS,
} ENUM_BM_TYPE;

/**@brief     define cache erase fp ids bufsize  */
#if (MAX_EKEYS_COUNT == 0)
#define FP_ERASE_BUF_MAX_SIZE        ( 2 )
#else
#define FP_ERASE_BUF_MAX_SIZE        ( 2*MAX_EKEYS_COUNT )
#endif

/********************** nfc related definitions **********************/
/**@brief     nfc work mode */
typedef enum {
    NFC_WORK_MODE_LPCD = 1,
    NFC_WORK_MODE_BONDING,
} ENUM_NFC_WMODE;

typedef enum {
    // nfc operate result enum
    NFC_OPERATE_SUCCESS         = 0,  //!< operate success

    NFC_OPERATE_PARAM_ERR       = -1, //!< operate parameter error
    NFC_OPERATE_NO_CARD         = -2, //!< card not recognized
    NFC_OPERATE_CARD_TYPE_ERR   = -3, //!< nfc card type erro or unsupport
    NFC_OPERATE_ANTICOLL_FAILED = -4, //!< nfc anticoll failed
    NFC_OPERATE_SELECT_FAILED   = -5, //!< nfc select card failed
    NFC_OPERATE_HALT_FAILED     = -6, //!< nfc halt failed
    NFC_OPERATE_AUTH_FAILED     = -7, //!< nfc sector auth failed
    NFC_OPERATE_WRITE_FAILED    = -8, //!< nfc write sector data failed
    NFC_OPERATE_READ_FAILED     = -9, //!< nfc read sector data failed
    NFC_OPERATE_MATCH_FAILED    = -10,//!< nfc cardid match failed
} ENUM_NFC_OPERATE_RESULT;

/********************** touch related definitions **********************/
/**@brief     touch key value. */
typedef enum {
    TOUCH_KEY0 = 0,
    TOUCH_KEY1,
    TOUCH_KEY2,
    TOUCH_KEY3,
    TOUCH_KEY4,
    TOUCH_KEY5,
    TOUCH_KEY6,
    TOUCH_KEY7,
    TOUCH_KEY8,
    TOUCH_KEY9,
    TOUCH_KEY_CANCEL,   //!< *
    TOUCH_KEY_OK,       //!< #
    TOUCH_KEY_DBELL,    //!< doorbell
    TOUCH_KEY_GUARD,    //!<Guard or defense
    TOUCH_KEY_GUARD_LONG_PRESS,
    TOUCH_KEY_CLOSE_LOCK,
    TOUCH_KEY_OTHER,    //!< others
    TOUCH_KEY_NONE,

    TOUCH_KEY_ANY = 0xFF,
} ENUM_PRESS_KEYVAL;

/**@brief     touchpad state */
typedef enum {
    TOUCH_PANEL_STATE_SLEEP = 0,
    TOUCH_PANEL_STATE_ACTIVE,
} ENUM_TOUCH_PANEL_STATE;

/********************** button sensor related definitions **********************/
/**@brief     button sensor order */
typedef enum {
    BUTTON_SENSOR_NULL = 0,
    BUTTON_SENSOR_1 = 1,
    BUTTON_SENSOR_2,
    BUTTON_SENSOR_3,
    BUTTON_SENSOR_4,
    BUTTON_SENSOR_5,
    BUTTON_SENSOR_6,
    BUTTON_SENSOR_7,
    BUTTON_SENSOR_8,
    BUTTON_SENSOR_9,
    BUTTON_SENSOR_10,
    BUTTON_SENSOR_11,
    BUTTON_SENSOR_12,
} ENUM_BUTTON_SENSOR_ORDER;

/**@brief     button state */
typedef enum {
    BUTTON_RELEASE = 1,
    BUTTON_PUSH = 0,
} ENUM_BUTTON_SENSOR_STU;

/********************** phone key related definitions **********************/
typedef enum {
    // phone key operate result enum
    PHONEKEY_OPERATE_SUCCESS           = 0,  //!< operate success

    PHONEKEY_OPERATE_ERROR             = -1, //!< operate error
} ENUM_PHONEKEY_OPERATE_RESULT;

/********************** audio related definitions **********************/
typedef enum {
    MUTE_VOLUME = 0,    //!< mute
    LOW_VOLUME,         //!< low volume
    MIDDLE_VOLUME,      //!< middle volume
    HIGH_VOLUME,        //!< high volume
} ENUM_AUDIO_VOLUME;

#define CONTINUE_PLAYBACK_MAX_ORDER     ( 8 )

//!< lock language type
typedef enum {
    LANGUAGE_CHINESE  = 0,
    LANGUAGE_ENGLISH  = 1,

    LANGUAGE_TYPE_MAX,
} ENUM_LOCK_LANGUAGE;

//!< Configure Unlock record storage time policy
#define WAIT_OPERATE_DOORLOCK_FINISH    ( 1 )   //!< push record after unlocking
#define ALONG_WITH_OPERATE_DOORLOCK     ( 2 )   //!< push record along with unlocking

/********************** local operate related definitions **********************/
/**@brief     local reset factory stage  */
typedef enum {
    IDLE = 0,
    KEY_LONG_PRESSED,
    ADMIN_PERMIT_RETRY_ERRS,
    ADMIN_PERMIT_AUTH,
} EUNM_LOCAL_RESET_FACTORY_STAGE;

/**@brief     local setting stage  */
typedef enum {
    LOCAL_SETTING_STAGE_IDLE = 0,
    LOCAL_SETTING_STAGE_ENTRY,
    LOCAL_SETTING_STAGE_ADMIN_AUTH,
    LOCAL_SETTING_STAGE_ADMIN_AUTH_RETRY_ERRS,
    LOCAL_SETTING_STAGE_FUNC_CODE_RETRY_ERRS,
    LOCAL_SETTING_STAGE_SUCCESS,
} EUNM_LOCAL_SETTING_STAGE;

typedef enum {
    CONDITIONS_NULL = 0,
    CONDITIONS_LOCAL,
    CONDITIONS_REMOTE,
} EUNM_LOCAL_ADD_EKEYS_CONDITION;

/********************** remote unlock related definitions **********************/
#define REMOTE_UNLOCK_SECRET_KEY_SIZE       ( 8 )

/********************** m2m related definitions **********************/
#define M2M_REGISTER_INFO_MAX_LEN           ( 128 )

/********************** lock event related definitions **********************/
typedef enum {
    SMARTLOCK_EVT_CLASS_COMMON = 1,
    SMARTLOCK_EVT_CLASS_FP,
    SMARTLOCK_EVT_CLASS_BM, //current integrated FACE and palm vein
//    SMARTLOCK_EVT_CLASS_FACE,
//    SMARTLOCK_EVT_CLASS_PALM_VEIN,
    SMARTLOCK_EVT_CLASS_FINGER_VEIN,
    SMARTLOCK_EVT_CLASS_IRIS,
    SMARTLOCK_EVT_CLASS_FRONT,
    SMARTLOCK_EVT_CLASS_PWD,
    SMARTLOCK_EVT_CLASS_NFC,
    SMARTLOCK_EVT_CLASS_RECORD,
    SMARTLOCK_EVT_CLASS_BUTTON_SENSOR,
    SMARTLOCK_EVT_CLASS_DBS,    // deadbolt sensor
    SMARTLOCK_EVT_CLASS_IBEACON,
    SMARTLOCK_EVT_CLASS_VBAT,
    SMARTLOCK_EVT_CLASS_MOTOR,
    SMARTLOCK_EVT_CLASS_PHONEKEY,

    SMARTLOCK_EVT_CLASS_SYSTERM_DEBUG,
    SMARTLOCK_EVT_CLASS_FACTORY_TEST,
} smartlock_evt_class_t;

typedef enum {
    BLE_SUB_EVT_BLE_START_ADV = 1,
    BLE_SUB_EVT_BLE_STOP_ADV,
    BLE_SUB_EVT_BINDING_SUCCESS,
    BLE_SUB_EVT_BINDING_FAILED,
} ble_sub_evt_t;

typedef enum {
    MOTOR_SUB_EVT_MOTOR_ROTATE_STOP,
    MOTOR_SUB_EVT_MOTOR_AUTO_REVERSE,

    // deadbolt
    MOTOR_SUB_EVT_ROTATE_TIMEOUT,       //!< deadbolt rotate timeout, as jammed process
    MOTOR_SUB_EVT_MOTOR_ROTATE_PAUSE,
    MOTOR_SUB_EVT_JAMMED_NORMAL,        //!< deadbolt normal use jammed
    MOTOR_SUB_EVT_JAMMED_SELF_CALIBRATE,//!< deadbolt self calibrate jammed
    MOTOR_SUB_EVT_SELF_CALIBRATE_TIMEOUT,
} motor_sub_evt_t;

typedef enum {
    COMMON_SUB_EVT_CONNECT_STU = 1,
    COMMON_SUB_EVT_VBAT_MEASURE,
    COMMON_SUB_EVT_DOOR_LOCK_STATUS_REPORT,
    COMMON_SUB_EVT_STORAGE_AUTH_REOCRD,
    COMMON_SUB_EVT_SYNC_TIMESTAMP,
    COMMON_SUB_EVT_RESET_FACTORY,
    COMMON_SUB_EVT_LOCAL_RESET_FACTORY,
    COMMON_SUB_EVT_REBOOT,
    COMMON_SUB_EVT_COMBINE_AUTH_TIMEOUT,
    COMMON_SUB_EVT_REQUEST_BLE_GW_CONN_TIMEOUT,
    COMMON_SUB_EVT_DOORBELL_BEACON_TIMEOUT,
    COMMON_SUB_EVT_PHONEKEY_BEACON_TIMEOUT,

    COMMON_SUB_EVT_START_BINDING_PROCESS,
    COMMON_SUB_EVT_LOCAL_RESET_FACTORY_ENTRY,
    COMMON_SUB_EVT_LOCAL_RESET_FACTORY_FAILED,

    COMMON_SUB_EVT_BINDING_START,
    COMMON_SUB_EVT_BINDING_SUCCESS,
    COMMON_SUB_EVT_BINDING_FAILED,
    COMMON_SUB_EVT_BINDING_STOP,

    COMMON_SUB_EVT_ON_DEMAND_ADV_START,
    COMMON_SUB_EVT_ON_DEMAND_ADV_STOP,

    COMMON_SUB_EVT_FINISH_LOCAL_STRAM,
    COMMON_SUB_EVT_RELEASE_DOORBELL_CALL,

    COMMON_SUB_EVT_REMOVE_TUYA_FABRIC,
} common_sub_evt_t;

typedef enum {
    BLE_CHANNEL = 1,
    M2M_CHANNEL,
    OTHERS_CHANNEL,
} ENUM_CONNECT_CHANNEL;

typedef enum {
    LOST_CONNECT = 0,
    LINK_CONNECT = 1,
    INTO_SLEEP,
} ENUM_CONNECT_STU;

typedef enum {
    ONCE_MEASURE = 0,
    PERIOD_MEASURE,
} ENUM_VBAT_MEASURE_POLICY;

typedef enum {
    BM_SUB_EVT_MSG = 1,
    BM_SUB_EVT_ENROLL_TIMEOUT,
    BM_SUB_EVT_DEL_USER_TAKE_TURNS,
} bm_sub_evt_t;

typedef enum {
    NFC_SUB_EVT_MSG = 1,
    NFC_SUB_EVT_BINDING_TIMEOUT,
    NFC_SUB_EVT_HOMEKEY_TAP_UNLOCK,
} nfc_sub_evt_t;

typedef enum {
    PWD_SUB_EVT_MSG = 1,
    PWD_SUB_EVT_TOUCH_SLEEP,

    PWD_SUB_EVT_LOCAL_SETTING_ENTRY,
    PWD_SUB_EVT_LOCAL_SETTING_FINISH,
} pwd_sub_evt_t;

typedef enum {
    PHONEKEY_SUB_EVT_MSG = 1,
    PHONEKEY_SUB_EVT_UNLOCK_MSG,

    PHONEKEY_SUB_EVT_BEACON_SCAN_TIMEOUT,
    PHONEKEY_SUB_EVT_BEACON_SCAN_FINISH,

    PHONEKEY_SUB_EVT_FINISH_SILENT_CARD,
    PHONEKEY_SUB_EVT_CARD_READ_TIMEOUT,
} phonekey_sub_evt_t;

typedef enum {
    RECORD_SUB_EVT_RCV_ACK = 1,
    RECORD_SUB_EVT_CONNECT_STU,
    RECORD_SUB_EVT_NOTFIY_TRANSMIT_HISTORY_RECORD,
    RECORD_SUB_EVT_TRANSMIT_HISTORY_RECORD,
    RECORD_SUB_EVT_TRANSMIT_RECORD,
    RECORD_SUB_EVT_RETRANSMIT_RECORD,
    RECORD_SUB_EVT_TRANSMIT_RECORD_FAILED,
    RECORD_SUB_EVT_TRANSMIT_RECORD_SUCCESS,
    RECORD_SUB_EVT_TRANSMIT_RECORD_TIMEOUT,
} record_sub_evt_t;

typedef enum {
    BS_SUB_EVT_MSG = 1,
    BS_SUB_EVT_DOOR_UNCLOSED_WARNING,
    BS_SUB_EVT_DOOR_UNLATCH_WARNING,
    BS_SUB_EVT_ELECTRIC_ANTI_PRESSED,
    BS_SUB_EVT_PRESS_BUTTON_CONNECT,
    BS_SUB_EVT_PRESS_BUTTON_UNLOCK,
    BS_SUB_EVT_PRESS_BUTTON_LOCK,
} bs_sub_evt_t;

typedef enum {
    IBEACON_SUB_EVT_ON_DEMAND_TIMEOUT,
    IBEACON_SUB_EVT_CONTINUED_SWITCH,
} ibeacon_sub_evt_t;

/*
 * lock state enum typedef
 */
typedef enum {
    STATE_TYPE_VBAT_STATE = 0,      //!< vbat state, the state type is BOOL_T. The value rag form [0-3], see the struct of ENUM_VBAT_STATE
    STATE_TYPE_VBAT_PERCENT,        //!< vbat percent, the state type is value. the value rang from [0-100]
    STATE_TYPE_VBAT_PERCENT_KIT,    //!< vbat percent with li_battery charge state, the state type is value. the value rang from [0-100]
    STATE_TYPE_INDOOR_ANTI_LOCK,    //!< doorlock reverse state, the state type is BOOL_T.
    STATE_TYPE_CHILD_LOCK,          //!< doorlock child-lock state, the state type is BOOL_T.
    STATE_TYPE_ELEC_ANTI_LOCK,      //!< doorlock anti lock state, the state type is BOOL_T.
    STATE_TYPE_DOOR,                //!< door state, the state type is enum. the value rang from [0-2, see ENUM_DOOR_STU].
    STATE_TYPE_OPENED_INSIDE,       //!< doorlock inside opened state, the state type is BOOL_T.
    STATE_TYPE_LOCK,                //!< doorlock open or close state, such as clutch state.
    // PARAM_TYPE_LANGUAGE,         //!< doorlock language
    // PARAM_TYPE_AUDIO,            //!< doorlock audio

    STATE_TYPE_MAX,
} ENUM_LOCK_STATE_TYPE;

typedef enum {
    PHOTO_MODE_CLOSE = 0,
    PHOTO_MODE_PWR_SAVE,
    PHOTO_MODE_STANDARD,
    PHOTO_MODE_SECURITY,
} m2m_photo_mode_t;

typedef enum {
    ADV_ON_DEMAND = 0,
    ADV_ON_DEMAND_TIMEOUT,
    ADV_BINDING_START,
    ADV_HOLD_DOORBELL_BEACON,
    ADV_RELEASE_DOORBELL_BEACON,
    ADV_HOLD_GW_CONN_REQ,
    ADV_RELEASE_GW_CONN_REQ,
    ADV_ENTER_SLEEP,
    ADV_EXIT_SLEEP,
    ADV_BLE_EVT_CONNECT,
    ADV_BLE_EVT_DISCONNECT,
    ADV_HOLD_PHONEKEY_BEACON,
    ADV_RELEASE_PHONEKEY_BEACON,

    ADV_EVENT_NULL = 0xFF,
} lock_adv_evt_t;

/***********************************************************************
 ********************* struct ******************************************
 **********************************************************************/
/**@brief     time struct */
#pragma pack(1)
typedef struct {
    UINT32_T        timestamp;              //!< unix timestamp
    INT32_T         timezone;               //!< actual time zone Multiply by 100
    BOOL_T          is_dst_vaild;           //!< is dst vaild, 1-vaild
    UINT32_T        dst_start_timestamp;    //!< dst begin unix timestamp
    UINT32_T        dst_end_timestamp;      //!< dst end unix timestamp
    tal_utc_date_t  local_time;             //!< local time with dst
} time_context_t;
#pragma pack()

/**@brief     traverse expire ekeys struct */
#pragma pack(1)
typedef struct {
    int matched;
    UINT32_T earliest_t;
    UINT16_T pwdsn;
} traverse_expire_t;
#pragma pack()

/**@brief     biometric module, such as fp\face\palm cmd info struct */
#pragma pack(1)
typedef struct {
    UINT8_T cmd_type;
    UINT16_T user_id;

    UINT16_T multiple_erase_counter;
    UINT8_T *multiple_erase_user_id;

    ENUM_BM_TYPE bm_type;
} bm_cmd_info_t;
#pragma pack()

/**@brief     local setting struct  */
#pragma pack(1)
typedef struct {
    EUNM_LOCAL_SETTING_STAGE stage; //!< current stage
    UINT8_T admin_auth_retry_errs;  //!< admin auth trial and error times
    UINT8_T func_code_retry_errs;   //!< input func code trial and error times

    UINT8_T identify_del_stu;       //!< identify delete state
    UINT8_T temp_low_volume;        //!< When mute, enter the setting page temporary adjust to low volume status

    UINT8_T set_fp_stu;
    UINT8_T set_nfc_stu;

    union {
        UINT32_T menu_id;           //!< menu id
        UINT32_T func_code;         //!< function code
    };
} local_setting_def_t;
#pragma pack()

/**@brief   doorlock all state  */
#pragma pack(1)
typedef union _LockStuBitType {
    UINT64_T data;
    struct {
        UINT32_T lock_factory_stu           :1; //!< dev leave the factory state, 1 means factory
        UINT32_T already_unlock             :1; //!< doorlock already unlock
        UINT32_T already_locked             :1; //!< doorlock already locked
        UINT32_T tamper_alarm_stu           :1; //!< tamper switch pops up alarm state
        UINT32_T guard_alarm_stu            :1; //!< guard alarm state
        UINT32_T door_unclosed_stu          :1; //!< door unclosed state
        UINT32_T door_unlatch_stu           :1; //!< door unlatch satte

        UINT32_T ekeys_unusable             :1; //!< ekeys unusable state
        UINT32_T ekeys_locked               :1; //!< ekeys locked state

        UINT32_T pwd_unusable               :1; //!< password unusable state
        UINT32_T pwd_locked                 :1; //!< password locked
        UINT32_T fp_unusable                :1; //!< fingerprint unusable state
        UINT32_T fp_locked                  :1; //!< fingerprint locked
        UINT32_T nfc_unusable               :1; //!< nfc unusable
        UINT32_T nfc_locked                 :1; //!< nfc locked
        UINT32_T face_unusable              :1; //!< face unusable state
        UINT32_T face_locked                :1; //!< face locked
        UINT32_T palm_vein_unusable         :1; //!< palm vein unusable
        UINT32_T palm_vein_locked           :1; //!< palm vein locked
        UINT32_T finger_vein_unusable       :1; //!< finger vein unusable
        UINT32_T finger_vein_locked         :1; //!< finger vein locked
        UINT32_T iris_unusable              :1; //!< iris unusable
        UINT32_T iris_locked                :1; //!< iris locked
        UINT32_T bm_unusable                :1; //!< bm unusable, common used
        UINT32_T bm_locked                  :1; //!< bm locked, common used
        UINT32_T phonekey_unusable          :1; //!< phone key unusable, common used
        UINT32_T phonekey_locked            :1; //!< phone key locked, common used

        UINT32_T motor_keep_opened          :1; //!< motor keep opened state
        UINT32_T motor_stu_opened           :1; //!<
        UINT32_T motor_locked               :1; //!< motor can't operate state
        UINT32_T key_stu_locked             :1; //!< locking tongue state
        UINT32_T lock_tongue_stu_pressed    :1; //!< locking tongue state
        UINT32_T safety_tongue_stu          :1; //!< doorlock safety tongue / anti-lock state, 0 means retract, 1 means reach
        UINT32_T door_closed_check_stu      :1; //!< Check whether the door is closed flag
        UINT32_T binding_start              :1; //!< start binding state

        UINT32_T open_lock_process          :1; //!< (deadbolt) opened state
        UINT32_T close_lock_process         :1; //!< (deadbolt) closeed state
        UINT32_T lock_binding_stu           :1; //!< the doorlock binding state, In the factory state, the door lock is definitely unbound,
                                                //   but in the non factory state, the door lock is also allowed in unbound state
        UINT32_T tamper_alarm_func          :1; //!< tamper alarm enable state
        UINT32_T return_original_stu        :1; //!< (deadbolt) waiting return original_state
        UINT32_T motor_jammed_process       :1; //!< (deadbolt) motor rotate jammed
        UINT32_T recv_manual_close_lock_dp  :1; //!< received manual close doorlock dp. used to differentiate whether to report automatic locked record.
        UINT32_T reset_factory_wait_reboot  :1; //!< dev reset factory, and wair reboot ing
    } bits1;
} LockStuBitType;
#pragma pack()

/**@brief   doorlock alarm state  */
#pragma pack(1)
typedef union _lock_alarm_stu {
    UINT8_T data;

    struct {
        UINT8_T tamper_alarm_stu    :1; //!< tamper alarm state
        UINT8_T guard_alarm_stu     :1; //!< guard alarm state
        UINT8_T door_unclosed_stu   :1; //!< door unclosed alarm state
        UINT8_T door_unlatch_stu    :1; //!< door unlatch alarm state
    } bits1;
} lock_alarm_stu_t;
#pragma pack()

/********************** motor driver related definitions **********************/
#pragma pack(1)
typedef struct {
    UINT8_T motor_type;         //!< motor type

    UINT16_T forward_duration;  //!< motor forward rotation duration
    UINT16_T reverse_duration;  //!< motor reverse rotation duration
    UINT32_T sleep_duration;    //!< motor automatic reverse time interval
} motor_driving_paras_type;
#pragma pack()

#pragma pack(1)
typedef struct {
    UINT8_T is_available;
    union {
        UINT16_T user_id;
        UINT16_T key_id;
    };
    UINT32_T start_time;
    UINT32_T end_time;
    UINT16_T used_nums;
    UINT8_T key[REMOTE_UNLOCK_SECRET_KEY_SIZE];
} remote_unlock_secret_key_t;
#pragma pack()

/********************** auth record related definitions **********************/
#pragma pack(1)
typedef struct {
    BOOL_T storage_stu;

    ENUM_OPEN_LOCK_METHOD_TYPE  auth_type;
    UINT8_T auth_userid;
    UINT32_T assist_data;
} storage_auth_reocrd_info_t;
#pragma pack()

typedef struct {
//    UINT8_T register_already_reset;
//    UINT16_T register_info_len;
//    UINT8_T register_info[M2M_REGISTER_INFO_MAX_LEN];

//    UINT8_T request_conn_stu;
    UINT8_T request_remote_view_stu;
//    UINT8_T reset_factory_mark;
//    UINT8_T pwron_query_mark;

//    UINT8_T request_mcu_ota_stu;
//    UINT8_T request_offline_stu;
//    UINT16_T request_offline_retry_count;
//    UINT8_T m2m_wake_stu;
} tuya_m2m_app_mgt_info_t;

#if (configSUPPORT_STAY_ALARM)
#pragma pack(1)
typedef struct {
    UINT8_T stay_alarm_mode;
    UINT32_T stay_hold_duration;
    UINT8_T stay_pir_sensitivity;
    UINT8_T stay_capture_media_type;
} stay_alarm_mgt_info_t;
#pragma pack()
#endif

#pragma pack(1)
typedef struct {
    UINT8_T  mode_type;         //!< combine auth mode type 0:single 1:fp+pwd 2:fp+card...
    UINT32_T already_mark_type; //!< mark already auth type
    UINT16_T mark_userid;       //!< mark already auth userid
    UINT16_T mark_userid2;      //!< mark already auth userid2 [not used now]
    UINT8_T  mark_info_type1;   //!< mark auth type1
    UINT16_T mark_info_pwdsn1;  //!< mark auth ekeys id1
    UINT8_T  mark_info_type2;   //!< mark auth type2
    UINT16_T mark_info_pwdsn2;  //!< mark auth ekeys id2
} combine_auth_info_t;
#pragma pack()

#pragma pack(1)
typedef struct {
    ENUM_BM_TYPE op_type;                //!< bm type, such as face, palm vein...
    UINT16_T enroll_pwdsn;               //!< add ekeys id
    UINT8_T cur_stu;                     //!< current work mode state, match or add
    UINT8_T add_admin_pending;           //!< add is admin flag

    UINT8_T del_user_total_cnt;          //!< delete fp total numbers
    UINT8_T del_user_cur_cnt;            //!< delete fp current order
} biometric_module_info_t;               //!< Biometric module info, such as finger/face/palm and so on.
#pragma pack()

/********************** lock application manage data related definitions **********************/
#pragma pack(1)
typedef struct {
    LockStuBitType lock_stu;
//    vbat_paras_type vbat_paras;
#if (!DEV_ROLE_AS_FITTING)
    motor_driving_paras_type motor;

    UINT8_T  lock_opened_warning_stu;       //!< lock opened(unclose) warning state
    UINT8_T  lock_opened_warning_period;    //!< lock opened(unclose) warning duration
    UINT8_T  guard_mode_stu;                //!< guard mode open or close state

    UINT8_T  autolock_stu;                  //!< autolock state, 1-auto lock, 0-manual lock
    UINT32_T autolock_duration;             //!< autolock duration, unit:s
    UINT16_T latch_opened_stu;              //!< keep opened mode state, 1-keep opened
    UINT16_T latch_opened_countdown;        //!< keep opened mode autolock countdown, unit:minute

    UINT8_T  motor_direct;                  //!< motor direct, used for left and right door opening
    UINT8_T  mechanical_anti_lock_stu;      //!< indoor mechanical anti lock status
    UINT8_T  electric_anti_lock_stu;        //!< indoor electronic anti lock status
    UINT8_T  lock_verify_stu;               //!< lock verification status
#endif
    local_setting_def_t local_setting_stu;  //!< local setting state

    UINT32_T pwdsn_bitmap[PWDSN_BITMAP_GROUP];

    UINT32_T timestamp;                     //!< unix timestamp
    INT32_T  timezone;                      //!< actual time zone Multiply by 100
    BOOL_T is_dst_vaild;                    //!< is dst vaild, 1-vaild
    UINT32_T dst_start_timestamp;           //!< dst begin unix timestamp
    UINT32_T dst_end_timestamp;             //!< dst end unix timestamp
    UINT8_T  audio_volume;                  //!< audio volume

#if (configCOMBINE_AUTH_ENABLE)
    combine_auth_info_t combine_auth;       //!< combine auth info
#endif

    UINT8_T  disturb_mode_stu;              //!< disturb mode state 0-turn off 1-turn on
    UINT16_T disturb_mode_start_timeslot;   //!< disturb mode start time of day, the format is hh:mm, unified convert to minutes
    UINT16_T disturb_mode_end_timeslot;     //!< disturb mode end time of day, the format is hh:mm, unified convert to minutes

    UINT8_T  lock_language;                 //!< lock display language
    UINT8_T  doorbell_sound;                //!< doorbell sound
    UINT8_T  req_doorbell_call_stu;         //!< request doorbell call state

    UINT8_T poweron_selftest_stu;           //!< power on self test mode
    UINT8_T cyclic_switch_lock_stu;         //!< cyclic switch lock mode
    EUNM_LOCAL_RESET_FACTORY_STAGE local_reset_factory_stage;
    UINT8_T local_reset_factory_retry_errs; //!< local reset factory retry error times

    UINT8_T ekeys_enroll_update;            //!< used for ekeys enroll update, such as face and iris.

#if (configUSE_PWD_MODULE)
    UINT8_T touch_panel_state;              //!<
    UINT32_T touch_panel_auto_sleep_period; //!<
    UINT8_T cur_key_len;                    //!<
    UINT8_T cur_key_buf[MAX_INPUT_KEY_COUNT]; //!<

    UINT8_T cancel_key_pressed_nums;        //!<
    UINT8_T last_key_pressed_value;

    /* password multi base */
    UINT8_T keypad_support_min_num;         //!< 0/1
    UINT8_T keypad_support_max_num;         //!<

    UINT16_T pwd_add_pwdsn;                 //!< add password ekeys id
    UINT8_T pwd_add_cur_stu;                //!< password current work mode state, match or add
    UINT8_T pwd_add_admin_pending;          //!< add password is admin flag

    #if (LOCAL_ADD_PWD_NEED_INPUT_TWICE)
    uint64_t pwd_add_calc_pwd;              //!< local add password
    UINT8_T pwd_add_key_len;                //!< local add password length
    #endif
#endif // ( configUSE_PWD_MODULE)

#if (configUSE_FP_MODULE)
    biometric_module_info_t fp;
#endif

#if (configUSE_BM_MODULE)
    biometric_module_info_t bm; //!< face, Palm print and palm vein are commonly used together.
#endif

#if (configUSE_FINGER_VEIN_MODULE)
    biometric_module_info_t finger_vein;
#endif

#if (configUSE_IRIS_MODULE)
    biometric_module_info_t iris;
#endif

#if (configUSE_NFC_MODULE)
    UINT16_T nfc_bonding_pwdsn;             //!< add nfc ekeys id
    UINT8_T nfc_cur_stu;                    //!< nfc current work mode state, match or add
    UINT8_T nfc_add_admin_pending;          //!< add nfc is admin flag
#endif // ( configUSE_NFC_MODULE)

#if (EKEYS_ALLOCATION_POLICY_UNIFIED)
    UINT16_T unified_enroll_ekeysn;
#endif

#if (STORAGE_AUTH_RECORD_POLICY == WAIT_OPERATE_DOORLOCK_FINISH)
    storage_auth_reocrd_info_t storage_auth_reocrd_info;
#endif // ( STORAGE_AUTH_RECORD_POLICY == WAIT_OPERATE_DOORLOCK_FINISH)

#if (configSUPPORT_REQUEST_BLE_GW_CONNECT)
    UINT8_T request_ble_gw_conn_stu;        //!< request ble gataway connect state
#endif

#if (SUPPORT_ADV_BEACON_LINKED_GW_DOORBELL_CALL)
    UINT8_T request_doorbell_beacon_stu;    //!< request ble adv beacon state
#endif

#if (TUYA_M2M_REQUEST_REMOTE_UNLOCK_ENABLE)
    UINT8_T m2m_already_connect_cloud;
    UINT8_T request_remote_unlock_stu;
    UINT8_T already_remote_unlock;
    UINT16_T request_remote_unlock_countdown;
#endif

#if (configSUPPORT_BLE_IBEACON)
    UINT8_T ble_near_field_unlock_mode;      //!< ble near field unlock mode
    UINT32_T ble_near_field_unlock_autolock_duration; //!< ble near field unlock autolock duration, unit:s
#endif

#if (configUSE_M2M_MODULE)
    tuya_m2m_app_mgt_info_t m2m_mgt_info;    //!< m2m application manage info struct
#endif

    EUNM_LOCAL_ADD_EKEYS_CONDITION local_add_ekeys_condition;    //!< local add ekeys mod: 0-null 1-local mune 2-m2m remote

    //stay alarm class
#if (configSUPPORT_STAY_ALARM)
    stay_alarm_mgt_info_t stay_alarm_info;
#endif

    UINT8_T photo_mode;

#if (DEV_ROLE_AS_FITTING)
    UINT8_T fitting_open_lock_policy;   //!< used for fitting dev, 0-multiple 1-single
#endif

    BOOL_T request_matter_pair_nwk_stu;
    BOOL_T is_manual_ctrl_matter_pair_nwk;
    UINT8_T specific_adv_period_stu;    //!< Specific adv phase: do not change adv state when enter/exit sleep
    UINT8_T specific_adv_timer_stu;     //!< do not perform adv timeout event operation when timer is in restart state

#if (configUSE_PHONEKEY_MODULE)
    UINT8_T phonekey_func_stu;                 //!< 0:turn off 1:turn on 2:nfc msg not config
    UINT8_T request_phonekey_beacon_stu;       //!< response phone key unlock adv stu
#endif

} lock_app_mgt_type;
#pragma pack()

typedef struct {
    union {
        EUNM_FP_CMD_TYPE        fp_op_cmd;
        EUNM_BIOMETRIC_CMD_TYPE biometric_op_cmd; //!< applicable to face / palm vein / palm print / finger vein
    };
    UINT8_T op_result;
    UINT8_T err_code;
    UINT16_T user_id;

    union {
        UINT16_T enroll_cnt;
        UINT16_T templete_nums;
        UINT16_T security_level;
    } attach_info;

    ENUM_BM_TYPE bm_type;
    UINT8_T qrcode_len;
    UINT8_T qrcode[16];
} bm_msg_t;

typedef struct {
    UINT8_T sak;
    UINT8_T atqa[2];
    UINT8_T uid[8];
} nfc_card_basic_info_t;

typedef struct {
    ENUM_NFC_OPERATE_RESULT operate_result;

    nfc_card_basic_info_t card_basic_info;
} nfc_msg_t;

typedef struct {
    UINT32_T pin_no;
    ENUM_BUTTON_SENSOR_STU button_action;
} bs_msg_t;

typedef struct {
    UINT32_T pin_no;
} dbs_msg_t;    // deadbolt sensor message

typedef struct {
    UINT8_T key_val;
    UINT8_T key_action;
} pwd_msg_t;

typedef struct {
    ENUM_PHONEKEY_OPERATE_RESULT operate_result;

    UINT8_T admin_stu;
    UINT16_T user_id;
    UINT32_T phonekey_value;
} phonekey_msg_t;

typedef struct {
    UINT8_T target; //!< [1-ble    2-m2m]
    UINT8_T stu;    //!< [0-lost   1-link]
#if (TUYA_BLE_MAX_CONNECTIONS > 1)
    UINT8_T conn_idx;
#endif
} connect_msg_t;

typedef struct {
    UINT16_T seq;
    UINT8_T stu;
} record_msg_t;

typedef struct {
    UINT32_T timestamp; //!< unix timestmap
    int32_t timezone;

    BOOL_T set_rtc;

    BOOL_T is_dst_vaild;
    UINT32_T dst_start_timestamp;
    UINT32_T dst_end_timestamp;
} sync_ts_msg_t;

typedef struct {
    UINT8_T measure_type;
} vbat_measure_msg_t;

typedef struct {
    ENUM_LOCK_STATE_TYPE type;
    UINT8_T state;
} door_lock_msg_t;

typedef struct {
    UINT8_T channel;
} reset_factory_msg_t;

typedef enum {
    AGING_BY_DURATION = 0,
    AGING_BY_COUNT    = 1,
} aging_param_type_t;

typedef struct {
    aging_param_type_t param_type;
    union {
        UINT32_T duration;      //!< unit: s
        UINT32_T count;         //!< total aging counts
    } aging_param;
} factory_test_msg_t;

/*
 * smartlcok evt parameters union
 * */
typedef struct {
    smartlock_evt_class_t evt_class;
    UINT8_T sub_evt;

    union {
        bm_msg_t            fp_msg;             //!< fingerprint message
//        bm_msg_t            face_msg;           //!< face message
//        bm_msg_t            palm_vein_msg;      //!< palm vein message
        bm_msg_t            bm_msg;             //!< current integerate face and palm vein message
        bm_msg_t            finger_vein_msg;    //!< finger vein message
        bm_msg_t            iris_msg;           //!< iris message
        pwd_msg_t           pwd_msg;            //!< password message
        nfc_msg_t           nfc_msg;            //!< nfc message
        phonekey_msg_t      phonekey_msg;      //!< phone key message
        connect_msg_t       connect_msg;        //!< connect(include ble or m2m) message
        record_msg_t        record_msg;         //!< record transmit message
        sync_ts_msg_t       sync_ts_msg;        //!< sync timestamp message
        vbat_measure_msg_t  vbat_measure_msg;   //!< vbat measure message
        bs_msg_t            button_sensor_msg;  //!< button sensor/key message
        dbs_msg_t           dbs_msg;            //!< deadbolt sensor message
        ibeacon_sub_evt_t   ibeacon_msg;        //!< ble ibeacon message
        door_lock_msg_t     door_lock_msg;      //!< door lock message
        reset_factory_msg_t reset_factory_msg;  //!< reset factory message
        factory_test_msg_t  factory_test_msg;   //!< product factory test message, such as aging test
    };
} smartlock_evt_param_t;

/***********************************************************************
 ********************* variable ****************************************
 **********************************************************************/
extern lock_app_mgt_type tysl_app_mgt_data;

/***********************************************************************
 ********************* function ****************************************
 **********************************************************************/


#ifdef __cplusplus
}
#endif

#endif /* __TBL_LOCK_COMM_DEF_H__ */

