/*************************************************************************************/
/* Automatically-generated file. Do not edit! */
/*************************************************************************************/

#ifndef __APP_CONFIG_H__
#define __APP_CONFIG_H__


//
// APP
//
// CONFIG_BLE_PLATFORM_FR801X is not set
// CONFIG_BLE_PLATFORM_GR551X is not set
#define BLE_PLATFORM_BK3633 1
#define BOARD_HEAP_SIZE 20480
#define STORAGE_DEV_INFO_BASE_ADDR 0x75000   // 业务存储区: 接 OTA Backup(止于0x75000), 16KB 至 0x79000 供 TUYA_NV
// CONFIG_TUYA_SDK_DEBUG_MODE is not set
#define TUYA_SDK_DEBUG_MODE 1
#define TUYA_SDK_TEST 0   // 关 TUYA SDK 测试函数 (与 configFTM_ENABLED 配合, 授权码读写不受影响)
#define BOARD_TIMER_MAX_NUM 48
#define BOARD_GPIO_IRQ_NUM 16
#define TUYA_BLE_AUTO_REQUEST_TIME_CONFIGURE 3
#define ENABLE_LOG 0   // 关所有日志 (量产/节省 Flash)

//
// log config
//
// CONFIG_BOARD_ENABLE_LOG is not set
// CONFIG_TUYA_BLE_LOG_ENABLE is not set
#define TUYA_GLOBAL_ERR_LOG_ENABLE 0   // ENABLE_LOG=0 后不生效, 显式关省死代码
#define TAPP_LOCK_LOG_ENABLE 0
#define TBL_LOCK_LOG_ENABLE 0
#define TDD_LOCK_LOG_ENABLE 0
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
#define TUYA_BLE_MAX_CONNECTIONS 1
// CONFIG_TUYA_BLE_FEATURE_ATTACH_OTA_ENABLE is not set
#define TUYA_BLE_FEATURE_ATTACH_OTA_ENABLE 0   // 关闭 Attach OTA (SDK_Test 闲置区一起回收)
#define TUYA_BLE_CENTRAL_ENABLE 1
#define BLEC_BOND_SLAVE_MAX_NUM 4
#define MASTER_CONN_LINK_MAX_NUM 1
#define SLAVE_CONN_LINK_MAX_NUM 1
#define BLEC_SUPPORT_SERV_DISC_FILTER 1
#define BLEC_DEV_TYPE_LOCK_FITTING 1
// CONFIG_BLEC_DEV_TYPE_GATAWAY is not set
#define BLEC_PV_SELECT 1
#define BLEC_SUPPORT_PV3 1
#define BLEC_SUPPORT_PV4 1
// end of ble config

#define configUSE_BUTTON_SENSOR_MODULE 1

//
// sensor config
//
#define LATCH_TYPE_NORMAL 1
// CONFIG_LATCH_TYPE_WITH_BUTTON_SENSOR is not set
// CONFIG_LATCH_TYPE_DEADBOLT is not set
// CONFIG_POWERON_CHECK_LATCH_STATE is not set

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
#define configFTM_ENABLED 0   // 关产测 FTM (量产版, 授权码写入读出独立不受影响)
#define configPDL_SIMULATOR_ENABLE 0
#define configSUPORT_SLEEP_MODE 1

//
// lp manage config
//
#define ENTER_SLEEP_DEFAULT_PERIOD 10000
// CONFIG_FEED_WDT_DURING_SLEEP_MODE is not set
// end of lp manage config
// end of APP

//
// COMP
//

//
// tbl_lock_basic_framework config
//
#define DEV_ROLE_AS_FITTING 1
// CONFIG_DEV_ROLE_AS_LOCK is not set

//
// ekeys config
//
// CONFIG_EKEYS_ALLOCATION_POLICY_UNIFIED is not set
#define EKEYS_ALLOCATION_POLICY_INDEPENDENT 1
#define EKEYS_FP_CAPACITY 20
#define EKEYS_PWD_CAPACITY 20
#define EKEYS_NFC_CAPACITY 20
#define EKEYS_LOCKING_POLICY_INDEPENDENT 1
// CONFIG_EKEYS_LOCKING_POLICY_UNIFIED is not set
#define EKEYS_LOCKING_FP_TRIALS_NUMS 8//试错次数
#define EKEYS_LOCKING_PWD_TRIALS_NUMS 5
#define EKEYS_LOCKING_NFC_TRIALS_NUMS 5
#define EKEYS_LOCKING_DURATION 3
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
#define configSUPPORT_LANGUAGE_SETTING 0   // 关语言设置 (只中文, 省 Flash)
#define LANGUAGE_ADJUSTABLE_LEVELS 2
#define LANGUAGE_DEFAULT_EMUM_LEVEL 0
#define RESET_FACTORY_KEEP_LANGUAGE_SETTING 0
#define configUSE_VOICE_MODULE 1
#define VOICE_VOLUME_ADJUSTABLE_LEVELS 4
#define VOICE_VOLUME_DEFAULT_EMUM_LEVEL 2
#define configSUPPORT_DOORBELL_CALL 0   // 关门铃 (没用到, 省 Flash)
#define BLOCK_REPEAT_DOORBELL_CALL_PERIOD 8
// CONFIG_VBAT_LOWPOWER_STATE_LIMIT_UNLOCKING_TIMES is not set
// CONFIG_PAIR_NETWORK_LIMIT_ALL_EKEYS_UNUSABLE is not set
// CONFIG_FACTORY_MODE_LIMIT_ALL_EKEYS_UNUSABLE is not set
// end of General function config

//
// General parameter config
//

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
#define VBAT_EMPTYPOWER_DISABLE_INTERACTIVE 0//低电不要声光提示
#define SUPPORT_VBAT_REPLACE_RECORD_REPORT 1
// end of General parameter config
// end of tbl_lock_basic_framework config

//
// tbl_lock_ble_fitting config
//
// CONFIG_FITTING_SCHEME_AS_FITTING is not set
#define FITTING_SCHEME_AS_KEYPAD 1
// end of tbl_lock_ble_fitting config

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
// tbl_lock_fp config
//
#define configUSE_FP_MODULE 1   // 前板无指纹硬件, 关闭省约 3.9KB (tdd_fp_protocol + tdd_fp_comm + tdd_fp_port)
#define FP_ENROLL_TIMEOUT_DURATION 30000
// end of tbl_lock_fp config

//
// tbl_lock_nfc config
//
#define configUSE_NFC_MODULE 1
#define NFC_BINDING_TIMEOUT_DURATION 30000
#define configUSE_SPI_CHANNEL 1
#define NFC_DETECTION_MODE_LPCD 1
// end of tbl_lock_nfc config

//
// tbl_lock_pwd config
//
#define configUSE_PWD_MODULE 0   // 关键盘/密码模块

//
// touch hardware type (choose one)
//
#define configUSE_TOUCH_GTX314L 1   // 1=I2C 触摸芯片 GTX314L; 0=原矩阵键盘扫描
// CONFIG_configUSE_MATRIX_KEY is not set
#define KEYPAD_SUPPORT_MIN_NUMS 0
#define KEYPAD_SUPPORT_MAX_NUMS 10
#define KEYPAD_SUPPORT_MULTIPLEX_DOORBELL 0//门铃复用键盘按键
#define KEYPAD_MULTIPLEX_DOORBELL_KEYNUM 11
#define VIRTUAL_PWD_MAX_VIRTUAL_KEY_NUM 16
#define SUPPORT_ALGORITHM_PWD 1
#define configUSE_OFFLINE_PWD 1
#define configUSE_DYNAMIC_PWD 0   // 关动态密码: 省 pow/数学库+printfa 约 9KB
#define DYNAMIC_PWD_PER_WINDOW_USED_NUMS 0
#define KEYPAD_WAKEUP_INDEPENDENT 0//触摸唤醒第一个键值丢弃
#define KEYPAD_SUPPORT_LONG_PRESS 1
#define KEYPAD_TOUCH_AUTO_SLEEP_PEROID 6000
#define KEYPAD_SLEEP_POLICY_CONTINUE_INPUT_CANCEL 1
// CONFIG_KEYPAD_SLEEP_POLICY_AUTH_FAILED is not set
// CONFIG_KEYPAD_SLEEP_POLICY_CONTINUE_INPUT_AND_AUTH_FAILED is not set
// CONFIG_KEYPAD_SLEEP_POLICY_NONE is not set
// end of tbl_lock_pwd config

//
// tbs_storage_env config
//
#define TBS_ENV_STORAGE_INTERNAL_FLASH 1
// CONFIG_TBS_ENV_STORAGE_EXTERNAL_FLASH is not set
// end of tbs_storage_env config

//
// tdd_battery_measure config
//
#define VBAT_MEASURE_ENABLE 1
// end of tdd_battery_measure config

//
// tdd_button_sensor config
//
#define configUSE_BUTTON_SENSOR_DRIVER 1
#define BUTTON_SENSOR_COUNTS 1
// end of tdd_button_sensor config

//
// tdd_lighting_gpio config
//
#define configUSE_LIGHTING_DRIVER 1
#define MAX_LIGHTS_COUNT 1
// end of tdd_lighting_gpio config
// end of COMP

//
// FW_INFO
//
#define FIRMWARE_NAME           "tuyaos_ble_lock_fitting_demo_bk3633"
#define FIRMWARE_VERSION        "1.0.3"
#define FIRMWARE_VERSION_HEX    0x00010003
#define HARDWARE_VERSION        "0.1.0"
#define HARDWARE_VERSION_HEX    0x00000100


#endif
