/**
 * @file tuya_smartlock_config.h
 * @brief This is tuya_smartlock_config file
 * @version 1.0
 * @date 2023-10-10
 *
 * @copyright Copyright 2023-2023 Tuya Inc. All Rights Reserved.
 *
 */

#ifndef __TUYA_SMARTLOCK_CONFIG_H__
#define __TUYA_SMARTLOCK_CONFIG_H__

#include "app_config.h"

#ifdef __cplusplus
extern "C" {
#endif

/***********************************************************************
 ********************* constant ( macro and enum ) *********************
 **********************************************************************/
/**
 * @brief ble relevant configuration.
 *
 * @note please use the kconfig tool to configure these items, see app_config.h
 */
#if (configUSE_BLE_MODULE)

#ifndef TUYA_BLE_MAX_CONNECTIONS
#define TUYA_BLE_MAX_CONNECTIONS                                ( 1 )
#endif

#ifndef TUYA_BLE_APP_DEFAULT_ADV_INTERVAL
#define TUYA_BLE_APP_DEFAULT_ADV_INTERVAL                       ( 1000 )
#endif

#ifndef TUYA_BLE_APP_FAST_ADV_INTERVAL
#define TUYA_BLE_APP_FAST_ADV_INTERVAL                          ( 100 )
#endif

#ifndef TUYA_BLE_APP_CONTINUES_ADV_PERIOD
#define TUYA_BLE_APP_CONTINUES_ADV_PERIOD                       ( 0 )
#endif

// if (configLOCK_BLE_ADV_MODE == 0)
#ifndef TUYA_BLE_APP_ON_DEMAND_ADV_PERIOD
#define TUYA_BLE_APP_ON_DEMAND_ADV_PERIOD                       ( 30000 )
#endif

#ifndef TUYA_BLE_APP_CONTINUE_ADV_PERIOD_AFTER_DISCONNECT
#define TUYA_BLE_APP_CONTINUE_ADV_PERIOD_AFTER_DISCONNECT       ( 30000 )
#endif

// if (configSUPPORT_REQUEST_BLE_GW_CONNECT)
#ifndef TUYA_BLE_APP_REQ_GW_CONN_ADV_INTERVAL
#define TUYA_BLE_APP_REQ_GW_CONN_ADV_INTERVAL                   ( 100 )
#endif

#ifndef TUYA_BLE_APP_REQ_GW_CONN_TIMEOUT_PERIOD
#define TUYA_BLE_APP_REQ_GW_CONN_TIMEOUT_PERIOD                 ( 30000 )
#endif

#ifndef TUYA_APP_BINDING_TIMEOUT_PERIOD
#define TUYA_APP_BINDING_TIMEOUT_PERIOD                         ( 60000 )
#endif

#ifndef TUYA_BLE_APP_COMMUNICATE_TIMEOUT_PERIOD
#define TUYA_BLE_APP_COMMUNICATE_TIMEOUT_PERIOD                 ( 2*60000 )
#endif

#endif  // (configUSE_BLE_MODULE)

/**
 * @brief m2m relevant configuration.
 *
 * @note please use the kconfig tool to configure these items, see app_config.h
 *       Currently not supported
 */
#if (configUSE_M2M_MODULE)

#ifndef M2M_PAIR_NETWORK_MODE
#define M2M_PAIR_NETWORK_MODE                                   ( PAIR_NETWORK_MODE_EZ )
#endif

#ifndef M2M_REQUEST_CONN_TIMEOUT_PERIOD
#define M2M_REQUEST_CONN_TIMEOUT_PERIOD                         ( 15000 )
#endif

#ifndef M2M_REQUEST_REMOTE_UNLOCK_TIMEOUT_PERIOD
#define M2M_REQUEST_REMOTE_UNLOCK_TIMEOUT_PERIOD                ( 60 )
#endif

#ifndef M2M_REQUEST_MCU_OTA_TIMEOUT_PERIOD
#define M2M_REQUEST_MCU_OTA_TIMEOUT_PERIOD                      ( 60000 )
#endif

#ifndef TUYA_APP_BINDING_TIMEOUT_PERIOD
#define TUYA_APP_BINDING_TIMEOUT_PERIOD                         ( 3*60000 )
#endif

#ifndef REMOTE_UNLOCK_COUNTDOWN_TIME
#define REMOTE_UNLOCK_COUNTDOWN_TIME                            ( 90 )
#endif

#ifndef ALARM_CAPTURE_COUNTDOWN_TIME
#define ALARM_CAPTURE_COUNTDOWN_TIME                            ( 90 )
#endif

#endif // ( configUSE_M2M_MODULE)

//!< configUSE_BLE_MODULE == 0 && configUSE_M2M_MODULE == 0
#ifndef TUYA_BLE_APP_COMMUNICATE_TIMEOUT_PERIOD
#define TUYA_BLE_APP_COMMUNICATE_TIMEOUT_PERIOD                 ( 2*60000 )
#endif

#ifndef TUYA_APP_BINDING_TIMEOUT_PERIOD
#define TUYA_APP_BINDING_TIMEOUT_PERIOD                         ( 3*60000 )
#endif

/**
 * @brief password relevant configuration.
 *
 * @note please use the kconfig tool to configure these items, see app_config.h
 *
 */
#if (configUSE_PWD_MODULE)

//!< Keypad Numeric key range, used to verify user settings password
#ifndef KEYPAD_SUPPORT_MIN_NUMS
#define KEYPAD_SUPPORT_MIN_NUMS                                 ( 0 )
#endif

#ifndef KEYPAD_SUPPORT_MAX_NUMS
#define KEYPAD_SUPPORT_MAX_NUMS                                 ( 9 )
#endif

//!< keypad support doorbell function and the corresponding doorbell key
// if ( KEYPAD_SUPPORT_MULTIPLEX_DOORBELL)
#ifndef KEYPAD_MULTIPLEX_DOORBELL_KEYNUM
#define KEYPAD_MULTIPLEX_DOORBELL_KEYNUM                        ( TOUCH_KEY_OK )
#endif

#ifndef KEYPAD_TOUCH_AUTO_SLEEP_PEROID
#define KEYPAD_TOUCH_AUTO_SLEEP_PEROID                          ( 6000 )  //!< Means if there is no touch key input in this period will enter sleep mode automatically, unit:ms
#endif

#ifndef VIRTUAL_PWD_MAX_VIRTUAL_KEY_NUM
#define VIRTUAL_PWD_MAX_VIRTUAL_KEY_NUM                         ( 16 )    //!< Virtual password max length.
#endif

#ifndef MANUAL_LOCKED_KEYNUM_ANY
#define MANUAL_LOCKED_KEYNUM_ANY                                ( 0 )
#endif

// if (configSUPPORT_CLOSE_AUTOMATIC_LOCK)
#if MANUAL_LOCKED_KEYNUM_0
#define MANUAL_LOCKED_KEYNUM                                    ( APP_KEY0 )
#elif MANUAL_LOCKED_KEYNUM_10
#define MANUAL_LOCKED_KEYNUM                                    ( APP_KEY_CANCEL )
#elif MANUAL_LOCKED_KEYNUM_11
#define MANUAL_LOCKED_KEYNUM                                    ( APP_KEY_OK )
#elif MANUAL_LOCKED_KEYNUM_14
#define MANUAL_LOCKED_KEYNUM                                    ( APP_KEY_CLOSE_LOCK )
#else
#define MANUAL_LOCKED_KEYNUM                                    ( TOUCH_KEY0 )  //!< default manual locked keynum
#endif

#endif // ( configUSE_PWD_MODULE)

#if (configUSE_FP_MODULE)
#ifndef FP_ENROLL_TIMEOUT_DURATION
#define FP_ENROLL_TIMEOUT_DURATION                              ( 30000 )
#endif
#endif

#if (configUSE_NFC_MODULE)
#ifndef NFC_BINDING_TIMEOUT_DURATION
#define NFC_BINDING_TIMEOUT_DURATION                            ( 30000 )
#endif
#endif

#if (configUSE_FACE_MODULE || configUSE_PALM_VEIN_MODULE || configUSE_FINGER_VEIN_MODULE || configUSE_IRIS_MODULE)
#ifndef configUSE_BM_MODULE
#define configUSE_BM_MODULE                                     ( 1 )
#endif
#ifndef BM_ENROLL_TIMEOUT_DURATION
#define BM_ENROLL_TIMEOUT_DURATION                              ( 30000 )
#endif
#endif

#if (configUSE_FACE_MODULE)
#ifndef FACE_ENROLL_TIMEOUT_DURATION
#define FACE_ENROLL_TIMEOUT_DURATION                            ( 30000 )
#endif
#endif

#if (configUSE_PALM_VEIN_MODULE)
#ifndef PALM_VEIN_ENROLL_TIMEOUT_DURATION
#define PALM_VEIN_ENROLL_TIMEOUT_DURATION                       ( 30000 )
#endif
#endif

#if (configUSE_FINGER_VEIN_MODULE)
#ifndef FINGER_VEIN_ENROLL_TIMEOUT_DURATION
#define FINGER_VEIN_ENROLL_TIMEOUT_DURATION                     ( 30000 )
#endif
#endif

#if (configUSE_IRIS_MODULE)
#ifndef IRIS_ENROLL_TIMEOUT_DURATION
#define IRIS_ENROLL_TIMEOUT_DURATION                            ( 30000 )
#endif
#endif

//!< Config local reset factory params
// if (RESET_FACTORY_AUTH_ADMIN_EKEYS)
#ifndef LOCAL_RESET_FACTORY_TIMEOUT_PERIOD
#define LOCAL_RESET_FACTORY_TIMEOUT_PERIOD                      ( 30000 )
#endif

#ifndef LOCAL_RESET_FACTORY_ADMIN_AUTH_RETRY_ERRS
#define LOCAL_RESET_FACTORY_ADMIN_AUTH_RETRY_ERRS               ( 5 )
#endif

#if (FACTORY_MODE_DEFAULT_AUTOMATIC_LOCK)
#define DEFAULT_AUTOMATIC_LOCK_STU                              ( 1 )
#else
#define DEFAULT_AUTOMATIC_LOCK_STU                              ( 0 )
#endif

/**@brief   Electronic keys Allocation policy.
 *
 * @note    The graph of relationship, Recommended used EKEYS_ALLOCATION_POLICY_INDEPENDENT parameter
 *  ------------- STORAGE_EKEYS_MAX_ITEMS-1    ------------- EKEYS_PWD_CAPACITY + EKEYS_FP_CAPACITY + EKEYS_NFC_CAPACITY
 *  |           |                           |           |
 *  |           |                           |    NFC    |
 *  |           |                           |           |
 *  |           |                           ------------- EKEYS_PWD_CAPACITY + EKEYS_FP_CAPACITY
 *  |    PWD+   |                           |           |
 *  |    FP+    |                           |    FP     |
 *  |    NFC    |                           |           |
 *  |           |                           ------------- EKEYS_PWD_CAPACITY
 *  |           |                           |           |
 *  |           |                           |    PWD    |
 *  |           |                           |           |
 *  ------------- 1                         ------------- 1
 *  |           |                           |           |
 *  |FACTORY_PWD|                           |FACTORY_PWD|
 *  |           |                           |           |
 *  ------------- 0                         ------------- 0
 */

//!< Config passwaord capacity, include temporary and common pwd
#define EKEYS_FACTORY_PWD                       ( 1 )

#ifndef EKEYS_PWD_CAPACITY
#define EKEYS_PWD_CAPACITY                      ( 0 )
#endif

//!< Config fingerprint capacity
#ifndef EKEYS_FP_CAPACITY
#define EKEYS_FP_CAPACITY                       ( 0 )
#endif

//!< Config nfc card capacity
#ifndef EKEYS_NFC_CAPACITY
#define EKEYS_NFC_CAPACITY                      ( 0 )
#endif

//!< Config face card capacity
#ifndef EKEYS_FACE_CAPACITY
#define EKEYS_FACE_CAPACITY                     ( 0 )
#endif

//!< Config palm vein capacity
#ifndef EKEYS_PALM_VEIN_CAPACITY
#define EKEYS_PALM_VEIN_CAPACITY                ( 0 )
#endif

//!< Config finger vein print capacity
#ifndef EKEYS_FINGER_VEIN_CAPACITY
#define EKEYS_FINGER_VEIN_CAPACITY              ( 0 )
#endif

//!< Config palm print capacity
#ifndef EKEYS_PALM_PRINT_CAPACITY
#define EKEYS_PALM_PRINT_CAPACITY               ( 0 )
#endif

//!< Config iris print capacity
#ifndef EKEYS_IRIS_CAPACITY
#define EKEYS_IRIS_CAPACITY                     ( 0 )
#endif

//!< Config iris print capacity
#ifndef EKEYS_PHONEKEY_CAPACITY
#define EKEYS_PHONEKEY_CAPACITY                ( 0 )
#endif


#if (EKEYS_ALLOCATION_POLICY_UNIFIED)
#ifndef STORAGE_EKEYS_MAX_ITEMS
#define STORAGE_EKEYS_MAX_ITEMS                 ( EKEYS_TOTAL_CAPACITY ) //!< Noticed, include factory pwd, so real quantity is STORAGE_EKEYS_MAX_ITEMS-1
#endif
#elif (EKEYS_ALLOCATION_POLICY_INDEPENDENT)
#ifndef STORAGE_EKEYS_MAX_ITEMS
#define STORAGE_EKEYS_MAX_ITEMS                 ( EKEYS_FACTORY_PWD + \
                                                  EKEYS_PWD_CAPACITY + EKEYS_FP_CAPACITY + EKEYS_NFC_CAPACITY + \
                                                  EKEYS_FACE_CAPACITY + EKEYS_PALM_VEIN_CAPACITY + EKEYS_FINGER_VEIN_CAPACITY + \
                                                  EKEYS_PALM_PRINT_CAPACITY + EKEYS_IRIS_CAPACITY + EKEYS_PHONEKEY_CAPACITY)
#endif
#endif  // (EKEYS_ALLOCATION_POLICY_INDEPENDENT)

//!< Config storage record
#ifndef configSUPPORT_REAL_BLE_PARTS
#define configSUPPORT_REAL_BLE_PARTS            ( 1 )
#endif

/**@brief   Configure Unlock record storage time policy
 *
 * @note    Some chip platforms take a long time to operate flash, It will cause the unlocking action/interactive to be jammed
 *
 */
/** STORAGE_AUTH_RECORD_POLICY : (Please choose one)
 * @param WAIT_OPERATE_DOORLOCK_FINISH  //!< After unlocking
 * @param ALONG_WITH_OPERATE_DOORLOCK   //!< Along with unlocking
**/

#define STORAGE_AUTH_RECORD_POLICY      ( ALONG_WITH_OPERATE_DOORLOCK )

//!< language default params config
#ifndef LANGUAGE_ADJUSTABLE_LEVELS
#define LANGUAGE_ADJUSTABLE_LEVELS      ( 2 ) //!< language adjustable levels
#endif

#ifndef LANGUAGE_DEFAULT_EMUM_LEVEL
#define LANGUAGE_DEFAULT_EMUM_LEVEL     ( 0 ) //!< language default levels enum val
#endif

/**@brief   Configure peripheral nfc type and related parameters.
 *
 * @note    Provides a framework that adapts to different peripheral drivers, The SDK doesn't care about the implementation of PDL
 *
 */
#if (configUSE_VOICE_MODULE)

#ifndef VOICE_VOLUME_ADJUSTABLE_LEVELS
#define VOICE_VOLUME_ADJUSTABLE_LEVELS      ( 4 ) //!< Voice volume adjustable levels, include mute.
#endif

#ifndef VOICE_VOLUME_DEFAULT_EMUM_LEVEL
#define VOICE_VOLUME_DEFAULT_EMUM_LEVEL     ( MIDDLE_VOLUME ) //!< The default volume enum
#endif

#define VOICE_LANGUAGE_ADJUSTABLE_LEVELS    ( LANGUAGE_ADJUSTABLE_LEVELS )
#define VOICE_LANGUAGE_DEFAULT_EMUM_LEVEL   ( LANGUAGE_DEFAULT_EMUM_LEVEL )

#endif // (configUSE_VOICE_MODULE)

/**
 * @brief lock parameter relevant configuration.
 *
 * @note please use the kconfig tool to configure these items, see app_config.h
 */

// Configure motor control related parameters.
#ifndef MOTOR_ROTATE_PERIOD
#define MOTOR_ROTATE_PERIOD                     ( 300 )     //!< Default period of motor forward/reverse rotate, unit:ms
#endif

#ifndef MOTOR_AUTO_REVERSE_PERIOD
#define MOTOR_AUTO_REVERSE_PERIOD               ( 5000 )    //!< Default period of motor automatic reverse, unit:ms
#endif

#ifndef MOTOR_ROTATE_SPEED
#define MOTOR_ROTATE_SPEED                      ( 100 )
#endif

#ifndef MOTOR_SUPPORT_JAMMED_DETECT
#define MOTOR_SUPPORT_JAMMED_DETECT              ( 0 )
#endif

// Configure VBAT measurement related parameters.
#if (VBAT_AUTO_DETERMINE_VOLT_RANGE)

#define VBAT_TYPE_JUDGMENT_THRESHOLD            ( 7000 )
#define VBAT_MIN_POWER_VOLT_LIT                 ( 7200 )//!< 7.4v lithium battery
#define VBAT_MAX_POWER_VOLT_LIT                 ( 8400 )//!< 7.4v lithium battery
#define VBAT_MIN_POWER_VOLT_DRY                 ( 4600 )//!< 6.0v dry battery
#define VBAT_MAX_POWER_VOLT_DRY                 ( 6000 )//!< 6.0v dry battery

#else

#ifndef VBAT_MIN_POWER_VOLT
#define VBAT_MIN_POWER_VOLT                     ( 4500 )    //!< Battery min available voltage
#endif

#ifndef VBAT_MAX_POWER_VOLT
#define VBAT_MAX_POWER_VOLT                     ( 6000 )    //!< Battery max available voltage
#endif

#ifndef VBAT_LOWPOWER_VOL_LV1
#define VBAT_LOWPOWER_VOL_LV1                   ( 4800 )    //!< Low power voltage, Generally 20% is used as the low voltage value
#endif

#ifndef VBAT_LOWPOWER_VOL_LV2
#define VBAT_LOWPOWER_VOL_LV2                   ( 4820 )    //!< Low power voltage level2
#endif
#endif

#ifndef VBAT_LOWPOWER_ALARM_PERCENT
#define VBAT_LOWPOWER_ALARM_PERCENT             ( 20 )
#endif

#ifndef VBAT_EMPTYPOWER_ALARM_PERCENT
#define VBAT_EMPTYPOWER_ALARM_PERCENT           ( 10 )
#endif

#ifndef VBAT_MEASURE_AFTER_UNLOCK_PERIOD
#define VBAT_MEASURE_AFTER_UNLOCK_PERIOD        ( 8000 )    //!< If the parameter is 0, Vbat measure before unlocking; Otherwise measure N milliseconds after unlocking.
#endif

#define VBAT_LP_VOL_FAIL                        ( 3700 )    //!< Extreme low voltage, currently unused.
#define MAX_PERCENTAGE_DIFF                     ( 5 )       //!< The difference between the current collected battery percentage and the last time
#define MAX_VOL_CHECK_CNT                       ( 5 )       //!< Continue five cnt

// Configure peripheral lighting type and related parameters.
#ifndef LIGHTING_BACKLIGHT_NUMS
#define LIGHTING_BACKLIGHT_NUMS                 ( 12 )      //!< The numbers of backlight, such as touch backlight
#endif

#ifndef BLOCK_REPEAT_DOORBELL_CALL_PERIOD
#define BLOCK_REPEAT_DOORBELL_CALL_PERIOD       ( 8 )       //!< block repeat doorbell call period, unit: second
#endif

/************************ error message ***************************/
#if (STORAGE_EKEYS_MAX_ITEMS > 200)
#error("STORAGE_EKEYS_MAX_ITEMS parameter can't exceed 200")
#endif

#if (STORAGE_OFFLINE_PWD_MAX_ITEMS > 500)
#error("STORAGE_OFFLINE_PWD_MAX_ITEMS parameter can't exceed 500")
#endif

#if (STORAGE_MASTER_INFO_MAX_ITEMS > 21)
#error("STORAGE_MASTER_INFO_MAX_ITEMS parameter can't exceed 21")
#endif

#if (configUSE_PWD_MODULE)
#if ((KEYPAD_SUPPORT_MIN_NUMS) && (KEYPAD_SUPPORT_MIN_NUMS != 1))
#error("KEYPAD_SUPPORT_MIN_NUMS only support config to 0/1")
#endif
#if (KEYPAD_SUPPORT_MIN_NUMS >= KEYPAD_SUPPORT_MAX_NUMS)
#error("KEYPAD_SUPPORT_MAX_NUMS must be greater than KEYPAD_SUPPORT_MIN_NUMS")
#endif

#if (VIRTUAL_PWD_MAX_VIRTUAL_KEY_NUM > 32)
#error "VIRTUAL_PWD_MAX_VIRTUAL_KEY_NUM val can't over 32!!!"
#endif

#endif

#if (configUSE_BLE_MODULE == 0 && configUSE_M2M_MODULE == 0 && TUYA_BLE_FEATURE_EXT_MODULE_ENABLE)
#error "if enable ble x module, must config BLE MODULE or M2M MODULE!!!"
#endif

#if (configLOCK_BLE_CONTINUE_ADV_MODE == 0 && BLE_IBEACON_MODE_CONTINUED)
#error "adv on command mode can not support continue ibeacon mode, please set continue adv mode at first"
#endif

#if (KEYPAD_MULTIPLEX_DOORBELL_KEYNUM == 10)
#error "multiplex doorbell keynum can not be 10(*/cancel key)"
#endif

/***********************************************************************
 ********************* struct ******************************************
 **********************************************************************/


/***********************************************************************
 ********************* variable ****************************************
 **********************************************************************/


/***********************************************************************
 ********************* function ****************************************
 **********************************************************************/


#ifdef __cplusplus
}
#endif

#endif /* __TUYA_SMARTLOCK_CONFIG_H__ */

