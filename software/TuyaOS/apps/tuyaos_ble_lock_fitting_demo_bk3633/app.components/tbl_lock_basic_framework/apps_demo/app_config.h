/*************************************************************************************/
/* Automatically-generated file. Do not edit! */
/*************************************************************************************/

#ifndef __APP_CONFIG_H__
#define __APP_CONFIG_H__


//
// APP
//
#define BLE_PLATFORM_FR801X 1
// CONFIG_BLE_PLATFORM_GR551X is not set
// CONFIG_BLE_PLATFORM_BK3633 is not set
#define BOARD_HEAP_SIZE 12288
#define STORAGE_DEV_INFO_BASE_ADDR 0x6C000
// CONFIG_TUYA_SDK_DEBUG_MODE is not set
#define BOARD_TIMER_MAX_NUM 48
#define BOARD_GPIO_IRQ_NUM 16
#define TUYA_BLE_AUTO_REQUEST_TIME_CONFIGURE 3
#define BOARD_PWM_PMU_ENABLE 1
#define TUYA_BLE_AUTO_REQUEST_TIME_CONFIGURE 3
#define ENABLE_LOG 1

//
// log config
//
// CONFIG_BOARD_LOG_MULTIPLEXING_ENABLE is not set
// CONFIG_BOARD_ENABLE_LOG is not set
// CONFIG_TUYA_BLE_LOG_ENABLE is not set
#define TUYA_GLOBAL_ERR_LOG_ENABLE 1
#define TAPP_LOCK_LOG_ENABLE 1
#define TBL_LOCK_LOG_ENABLE 1
#define TDD_LOCK_LOG_ENABLE 1
// end of log config

#define configUSE_BLE_MODULE 1

//
// ble config
//
#define TUYA_BLE_APP_DEFAULT_ADV_INTERVAL 1000
#define TUYA_BLE_APP_COMMUNICATE_TIMEOUT_PERIOD 120000
#define configLOCK_BLE_CONTINUE_ADV_MODE 1
#define configLOCK_FACTORY_STU_BLE_ADV 1
#define TUYA_APP_BINDING_TIMEOUT_PERIOD 120000
#define TUYA_BLE_APP_ON_DEMAND_ADV_PERIOD 30000
#define SUPPORT_FITTING_MULTILINK_UNLOCK 1
#define TUYA_BLE_MAX_CONNECTIONS 2
#define BOARD_BLE_MAX_CON_NUM 2
// CONFIG_TUYA_BLE_FEATURE_ATTACH_OTA_ENABLE is not set
// end of ble config

#define configUSE_BUTTON_SENSOR_MODULE 1

//
// sensor config
//
#define LATCH_TYPE_NORMAL 1
// CONFIG_LATCH_TYPE_WITH_BUTTON_SENSOR is not set
// CONFIG_LATCH_TYPE_DEADBOLT is not set
#define POWERON_CHECK_LATCH_STATE 1

//
// sensor channel config
//
#define BUTTON_SENSOR_TAMPER 0
#define BUTTON_SNESOR_FUNCTION 1
#define BUTTON_SENSOR_FRONT_HANDLE 0
#define BUTTON_SENSOR_BACK_HANDLE 0
#define BUTTON_SENSOR_CHILD_LOCK 0
#define BUTTON_SENSOR_DOORBELL 0
#define BUTTON_SENSOR_MACHINE_ANTI_LOCK 0
#define BUTTON_SENSOR_ELECTRIC_ANTI_LOCK 0
#define BUTTON_SENSOR_LOCK_SWITCH 0
// end of sensor channel config
// end of sensor config

#define configUSE_LIGHT_MODULE 1
#define configFTM_ENABLED 1
#define configPDL_SIMULATOR_ENABLE 1
// CONFIG_configSUPORT_SLEEP_MODE is not set
// end of APP

//
// COMP
//

//
// tbl_lock_basic_framework config
//
// CONFIG_DEV_ROLE_AS_FITTING is not set
#define DEV_ROLE_AS_LOCK 1

//
// ekeys config
//
// CONFIG_EKEYS_ALLOCATION_POLICY_UNIFIED is not set
#define EKEYS_ALLOCATION_POLICY_INDEPENDENT 1
#define EKEYS_FP_CAPACITY 50
#define EKEYS_PWD_CAPACITY 50
#define EKEYS_NFC_CAPACITY 50
#define EKEYS_PHONEKEY_CAPACITY 20
#define EKEYS_LOCKING_POLICY_INDEPENDENT 1
// CONFIG_EKEYS_LOCKING_POLICY_UNIFIED is not set
#define EKEYS_LOCKING_FP_TRIALS_NUMS 8
#define EKEYS_LOCKING_PWD_TRIALS_NUMS 5
#define EKEYS_LOCKING_NFC_TRIALS_NUMS 5
#define EKEYS_LOCKING_DURATION 3
#define configEKEYS_SUSPEND_WHEN_ALREADY_UNLOCK 1
// end of ekeys config

//
// reset factory config
//
// CONFIG_RESET_FACTORY_AUTH_ADMIN_EKEYS is not set

//
// If do not select to verify any ekey, the factory Settings
//

//
// will be restored directly when operation is triggered
//
// end of reset factory config

//
// General function config
//
// CONFIG_configSUPPORT_GUARD_MODE is not set
#define configSUPPORT_CLOSE_AUTOMATIC_LOCK 1

//
// automatic lock param config
//
// CONFIG_RESTORE_AUTOMATIC_LOCK_WHEN_CLOSE_LOCK is not set
#define FACTORY_MODE_DEFAULT_AUTOMATIC_LOCK 1
#define WHEN_CLOSE_AUTOMATIC_LOCK_CAN_MANUAL_CLOSE_LOCK_TYPE_PWD 1
// CONFIG_WHEN_CLOSE_AUTOMATIC_LOCK_CAN_MANUAL_CLOSE_LOCK_TYPE_NFC is not set
// CONFIG_WHEN_CLOSE_AUTOMATIC_LOCK_CAN_MANUAL_CLOSE_LOCK_TYPE_FP is not set
#define MANUAL_LOCKED_KEYNUM_ANY 1
// CONFIG_MANUAL_LOCKED_KEYNUM_0 is not set
// CONFIG_MANUAL_LOCKED_KEYNUM_10 is not set
// CONFIG_MANUAL_LOCKED_KEYNUM_11 is not set
// CONFIG_MANUAL_LOCKED_KEYNUM_14 is not set
// end of automatic lock param config

#define configSUPPORT_ELECT_ANTILOCK 1

//
// electronic anti lock config
//
#define ELECT_ANTILOCK_RESTRICTS_LOCAL_REGULAR_USER 1
// CONFIG_ELECT_ANTILOCK_RESTRICTS_ALL_REGULAR_USER is not set
// CONFIG_ELECT_ANTILOCK_RESTRICTS_ALL_LOCAL_USER is not set
// CONFIG_ELECT_ANTILOCK_RESTRICTS_ALL_USER is not set
// CONFIG_ADMIN_AUTH_AUTO_CLEAR_ELECT_ANTILOCK_MODE is not set
// end of electronic anti lock config

#define configSUPPORT_MECHANICAL_ANTILOCK 1
#define configSUPPORT_LANGUAGE_SETTING 1
#define LANGUAGE_ADJUSTABLE_LEVELS 2
#define LANGUAGE_DEFAULT_EMUM_LEVEL 0
#define RESET_FACTORY_KEEP_LANGUAGE_SETTING 1
// CONFIG_configUSE_VOICE_MODULE is not set
#define configSUPPORT_DOORBELL_CALL 1
#define BLOCK_REPEAT_DOORBELL_CALL_PERIOD 8
// CONFIG_VBAT_LOWPOWER_STATE_LIMIT_UNLOCKING_TIMES is not set
// CONFIG_PAIR_NETWORK_LIMIT_ALL_EKEYS_UNUSABLE is not set
// CONFIG_FACTORY_MODE_LIMIT_ALL_EKEYS_UNUSABLE is not set
// end of General function config

//
// General parameter config
//

//
// motor parameter config
//
#define MOTOR_ROTATE_PERIOD 300
#define MOTOR_AUTO_REVERSE_PERIOD 5000
#define MOTOR_ROTATE_SPEED 50
// CONFIG_MOTOR_SUPPORT_JAMMED_DETECT is not set
#define RESET_FACTORY_KEEP_MOTOR_DIRECT_SETTING 1
// CONFIG_MOTOR_DIRECT_CHANGED_NEED_SWITCH_UNLOCK_STATE is not set

//
// battery parameter config
//
#define VBAT_MEASURE_REPORT_PERCENTAGE 1
// CONFIG_VBAT_MEASURE_REPORT_STATE is not set
// CONFIG_VBAT_AUTO_DETERMINE_VOLT_RANGE is not set
#define VBAT_MIN_POWER_VOLT 4800
#define VBAT_MAX_POWER_VOLT 6000
#define VBAT_LOWPOWER_ALARM_PERCENT 20
#define VBAT_EMPTYPOWER_ALARM_PERCENT 10
#define VBAT_MEASURE_AFTER_UNLOCK_PERIOD 8000
#define VBAT_EMPTYPOWER_DISABLE_INTERACTIVE 1
#define SUPPORT_VBAT_REPLACE_RECORD_REPORT 1
#define SUPPORT_ADJUST_MOTOR_SPEED_BY_VBAT 1
// end of General parameter config
// end of tbl_lock_basic_framework config

//
// tbl_lock_ble_gw config
//
#define configSUPPORT_REQUEST_BLE_GW_CONNECT 1
#define TUYA_BLE_APP_REQ_GW_CONN_TIMEOUT_PERIOD 30000
// CONFIG_SUPPORT_ADV_BEACON_LINKED_GW_DOORBELL_CALL is not set
// end of tbl_lock_ble_gw config

//
// tbl_lock_bm config
//
// CONFIG_configUSE_BM_MODULE is not set
// end of tbl_lock_bm config

//
// tbl_lock_iris config
//
// CONFIG_configUSE_IRIS_MODULE is not set
// end of tbl_lock_iris config

//
// tbl_lock_combine_auth config
//
// CONFIG_configCOMBINE_AUTH_ENABLE is not set
// end of tbl_lock_combine_auth config

//
// tbl_lock_fp config
//
#define configUSE_FP_MODULE 1
#define FP_ENROLL_TIMEOUT_DURATION 30000
// end of tbl_lock_fp config

//
// tbl_lock_nfc config
//
#define configUSE_NFC_MODULE 1
#define NFC_BINDING_TIMEOUT_DURATION 30000
// end of tbl_lock_nfc config

//
// tbl_lock_phonekey config
//
#define configUSE_PHONEKEY_MODULE 1
#define BEACON_SCAN_TIMEOUT_PERIOD 5000
#define BEACON_ADV_TIMEOUT_PERIOD 5000
#define TUYA_BLE_FEATURE_LOCK_NFC_TAG_ENABLE 1
#define IS_INTEGRATED_WITH_LOCK_SDK 1
// end of tbl_lock_phonekey config

//
// tbl_lock_pwd config
//
#define configUSE_PWD_MODULE 1
#define KEYPAD_SUPPORT_MIN_NUMS 0
#define KEYPAD_SUPPORT_MAX_NUMS 9
#define KEYPAD_SUPPORT_MULTIPLEX_DOORBELL 1
#define KEYPAD_MULTIPLEX_DOORBELL_KEYNUM 11
#define VIRTUAL_PWD_MAX_VIRTUAL_KEY_NUM 16
#define SUPPORT_ALGORITHM_PWD 1
#define configUSE_OFFLINE_PWD 1
#define configUSE_DYNAMIC_PWD 1
#define DYNAMIC_PWD_PER_WINDOW_USED_NUMS 0
#define KEYPAD_WAKEUP_INDEPENDENT 1
#define KEYPAD_SUPPORT_LONG_PRESS 1
#define KEYPAD_TOUCH_AUTO_SLEEP_PEROID 6000
#define KEYPAD_SLEEP_POLICY_CONTINUE_INPUT_CANCEL 1
// CONFIG_KEYPAD_SLEEP_POLICY_AUTH_FAILED is not set
// CONFIG_KEYPAD_SLEEP_POLICY_CONTINUE_INPUT_AND_AUTH_FAILED is not set
// CONFIG_KEYPAD_SLEEP_POLICY_NONE is not set
// end of tbl_lock_pwd config

//
// tbl_lock_pwd_secure config
//
// end of tbl_lock_pwd_secure config

//
// tbl_lock_voice_file config
//
// CONFIG_TUYA_BLE_FILE_ENABLE is not set
// end of tbl_lock_voice_file config

//
// tbs_digital_menu config
//
// CONFIG_configSUPPORT_DIGITAL_MENU is not set
// end of tbs_digital_menu config

//
// tbs_storage_env config
//
#define TBS_ENV_STORAGE_INTERNAL_FLASH 1
// CONFIG_TBS_ENV_STORAGE_EXTERNAL_FLASH is not set
// end of tbs_storage_env config

//
// tdd_battery_measure config
//
// CONFIG_VBAT_MEASURE_ENABLE is not set
// end of tdd_battery_measure config

//
// tdd_button_sensor config
//
#define configUSE_BUTTON_SENSOR_DRIVER 1
#define BUTTON_SENSOR_COUNTS 1
// end of tdd_button_sensor config

//
// tdd_buzzer_music config
//
// CONFIG_configUSE_BUZZER_DRIVER is not set
// end of tdd_buzzer_music config

//
// tdd_flash_x25x config
//
// CONFIG_configUSE_FLASH_DRIVER is not set
// end of tdd_flash_x25x config

//
// tdd_fp_synochip config
//
// CONFIG_configUSE_FP_DRIVER is not set
// end of tdd_fp_synochip config

//
// tdd_lighting_aw9523b config
//
// CONFIG_configUSE_LIGHTING_DRIVER is not set
// end of tdd_lighting_aw9523b config

//
// tdd_motor_chip config
//
// CONFIG_configUSE_MOTOR_CHIP_DRIVER is not set
// end of tdd_motor_chip config

//
// tdd_nfc_tag_fm11xx config
//
#define configUSE_NFC_TAG_DRIVER 1
#define configUSE_SOFT_IIC 1
// end of tdd_nfc_tag_fm11xx config

//
// tdd_nfc_ws1850s config
//
// CONFIG_configUSE_NFC_DRIVER is not set
// end of tdd_nfc_ws1850s config

//
// tdd_touch_tsm12m config
//
// CONFIG_configUSE_TOUCH_DRIVER is not set
// end of tdd_touch_tsm12m config

//
// tdd_voice_fr801x config
//
// end of tdd_voice_fr801x config
// end of COMP

//
// FW_INFO
//
#define FIRMWARE_NAME           "tuyaos_ble_lock_fr8018h_demo"
#define FIRMWARE_VERSION        "1.0.0"
#define FIRMWARE_VERSION_HEX    0x00010000
#define HARDWARE_VERSION        "0.1.0"
#define HARDWARE_VERSION_HEX    0x00000100


#endif
