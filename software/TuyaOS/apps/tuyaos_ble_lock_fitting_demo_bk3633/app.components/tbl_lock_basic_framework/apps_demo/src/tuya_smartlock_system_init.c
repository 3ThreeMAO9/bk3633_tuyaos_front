/**
 * @file tuya_smartlock_system_init.c
 * @brief This is tuya_smartlock_system_init file
 * @version 1.0
 * @date 2021-09-10
 *
 * @copyright Copyright 2021-2023 Tuya Inc. All Rights Reserved.
 *
 */

#include "tuya_smartlock_system_init.h"
#include "tuya_smartlock_sdk_version.h"
#include "tuya_smartlock_config.h"

#include "tdl_lock_port_pdl.h"
#include "tbl_lock_include.h"
#if (configSUPPORT_DIGITAL_MENU)
#include "custom_app_menu_port.h"
#endif
#if (configFTM_ENABLED)
#include "custom_app_product_test.h"
#endif
#if (configUSE_LIGHT_MODULE)
#include "custom_app_lighting_mgr.h"
#endif
#if (configSIMULATE_OTA_ENABLE)
#include "tal_simulate_ota.h"
#endif

/***********************************************************************
 ********************* constant ( macro and enum ) *********************
 **********************************************************************/
#define VBAT_AMPLIFICATION  2

/***********************************************************************
 ********************* struct ******************************************
 **********************************************************************/


/***********************************************************************
 ********************* variable ****************************************
 **********************************************************************/


/***********************************************************************
 ********************* function ****************************************
 **********************************************************************/
TUYA_WEAK_ATTRIBUTE OPERATE_RET tbl_lock_power_on_self_test(VOID_T)
{
    return OPRT_OK;
}

#if (configPDL_SIMULATOR_ENABLE)
STATIC OPERATE_RET simulator_uart_send(UINT8_T* p_data, UINT16_T len)
{
    return tal_uart_write(TUYA_UART_NUM_0, (VOID_T*)p_data, len);
}

OPERATE_RET simulator_uart_init(VOID_T) // the fr801x auto closes the uart when sleep
{
    extern VOID_T tuya_uart_irq_rx_cb(TUYA_UART_NUM_E port_id, VOID_T *buff, UINT16_T len);
    extern TAL_UART_CFG_T tal_uart_cfg;

    tal_uart_init(TUYA_UART_NUM_0, &tal_uart_cfg);
    tal_uart_rx_reg_irq_cb(TUYA_UART_NUM_0, tuya_uart_irq_rx_cb);
    return OPRT_OK;
}

OPERATE_RET simulator_uart_deinit(VOID_T)
{
    return tal_uart_deinit(TUYA_UART_NUM_0);
}
#endif

#if (configUSE_FP_MODULE)

STATIC VOID_T tdl_lock_fp_module_param_init(VOID_T)
{
    fp_cfg_paras_t fp_paras = {
        .baud               = 57600,
        .pwrup_wait_period  = 80,
        .enroll_counter     = 8,
        .security_level     = 0,
        .default_int_level  = 0,
    };

    tdl_lock_fp_ops.init(&fp_paras, tbl_fp_send_msg_to_application);
}

#endif

STATIC VOID_T tbl_lock_storage_param_init(VOID_T)
{
    storage_desc_info_t storage_info = {0};

    //!< Dev info storage magicnum.
    #define LOCK_STORAGE_DATA_MAGICNUM  ("tysl_os_v1")
    memcpy(storage_info.magic_data, LOCK_STORAGE_DATA_MAGICNUM, strlen(LOCK_STORAGE_DATA_MAGICNUM));
    storage_info.storage_ekeys_data_encryption = FALSE;
    storage_info.custom_data_filed_wanted_size = 0;
    storage_info.custom_data_clear_when_reset_factory = TRUE;

    tbl_lock_log_info("tbl_lock_storage_init, magic: %s, encrypt_ekeys=%d, custom_data_param=%d %d", LOCK_STORAGE_DATA_MAGICNUM, \
            storage_info.storage_ekeys_data_encryption, \
            storage_info.custom_data_filed_wanted_size, \
            storage_info.custom_data_clear_when_reset_factory);

    storage_info.env.env_flash_base_addr        = STORAGE_DEV_INFO_BASE_ADDR; //!< Needed tobe modify by chip platform
    storage_info.env.env_sector_logic_nums      = DEFAULT_STORAGE_LOGIC_BLOCK_NUMS;
    storage_info.env.env_sector_size            = 4096;
    storage_info.env.env_sector_size_power_of_2 = 12;

    tbl_lock_storage_init(&storage_info);
}

#if (configSUPPORT_DIGITAL_MENU)

STATIC VOID_T custom_lock_menu_init(VOID_T)
{
    tbs_menu_app_hander_ops_t menu_func = {NULL};
    tbs_menu_app_param_ops_t memu_param = {0};

    menu_func.get_voice_stu     = &tbs_menu_app_handler_get_voice_stu;
    menu_func.menu_enter        = &tbs_menu_enter_menu_app_handler;
    menu_func.menu_exit         = &tbs_menu_exit_menu_app_handler;
    menu_func.menu_fresh        = &tbs_menu_fresh_menu_app_handler;
    menu_func.menu_item_display = &tbs_menu_app_handler_menu_item_display;
    menu_func.menu_err_comm     = &tbs_menu_err_comm_app_handler;

    memu_param.menu_nodes_count = APP_MENU_NODES_COUNT;
    extern CONST menu_node_t MenuNodes[APP_MENU_NODES_COUNT];
    memu_param.p_menu_nodes = (menu_node_t*)&MenuNodes[0];

    tbs_digital_menu_init(&memu_param, &menu_func);
}

#endif

STATIC INT16_T custom_vbat_calc_callback(INT32_T adc_val)
{
    INT16_T vol;
    /* vbat = result * 3.3 * divider_ratio *1000 / 1023, unit:mV
     * 纯整数运算, 3.3*1000=3300, 消去 float 依赖省 ~5-7KB 浮点库 ROM */
    vol = (INT16_T)(((UINT32_T)adc_val * 3300U * (UINT32_T)VBAT_AMPLIFICATION) / 1023U);
    return vol;
}

OPERATE_RET tuya_smartlock_device_driver_init(VOID_T)
{
    // Motor device driver init
#if (LATCH_TYPE_DEADBOLT && !configLOCK_SPLIT_FORM_LOCK && !DEV_ROLE_AS_FITTING)
    tdl_motor_ops.init(tbl_dbs_send_msg_to_application);
#else
    tdl_motor_ops.init(NULL);
#endif

    // Battery voltage acquisition driver init
    tdl_vbat_adc_ops.init(custom_vbat_calc_callback);

    // button sensor device init
#if (configUSE_BUTTON_SENSOR_MODULE)
    tdl_bs_ops.init(tbl_bs_send_msg_to_application);
#endif

#if (configUSE_RADAR_MODULE)
    tdl_rd_ops.init(tbl_bs_send_msg_to_application);
#endif

    // Touch device init, used as a password input device
#if (configUSE_PWD_MODULE)
    tdl_touch_ops.init(tbl_touch_send_msg_to_application);
#endif

#if (configUSE_PHONEKEY_MODULE)
    tdl_phonekey_ops.init(tbl_phonekey_send_msg_to_application);
#endif

    // fingerprint device init
#if (configUSE_FP_MODULE)
    tdl_lock_fp_module_param_init();
#endif

    // nfc device init
#if (configUSE_NFC_MODULE)
    tdl_nfc_ops.init(tbl_nfc_send_msg_to_application);
#endif

#if (configUSE_FACE_MODULE || configUSE_PALM_VEIN_MODULE)
    tdl_lock_bm_ops.init(NULL, tbl_bm_send_msg_to_application);
#endif

#if (configUSE_FINGER_VEIN_MODULE)
    tdl_lock_finger_vein_ops.init(NULL, tbl_finger_vein_send_msg_to_application);
#endif

#if (configUSE_IRIS_MODULE)
    tdl_lock_iris_ops.init(NULL, tbl_iris_send_msg_to_application);
#endif

    // external flash chip device init
#if (configUSE_FLASH_DRIVER)
    tdl_sflash_ops.init();
#endif

    // voice function module init, unified support ISD/OTP/BUZZER module and so on
#if (configUSE_VOICE_MODULE)
    tdl_voice_ops.init();
#endif

    // Lighting mddule init
#if (configUSE_LIGHT_MODULE)
    tdl_lighting_ops.init();
#endif

    // oled display screen module init
#if (configUSE_OLED_MODULE)
    tdl_oled_ops.init();
    tfm_lock_oled_module_init();
#endif

#if (SPLIT_LOCK_TYPE_MAIN_BOARD)
    tbl_lock_inboard_control_init();
#endif

    // lock peripheral simulator init, support experience through simulator.
#if (configPDL_SIMULATOR_ENABLE)
    tfm_lock_peripheral_simulator_init(simulator_uart_send);
#endif

    return OPRT_OK;
}

OPERATE_RET tuya_smartlock_business_logic_init(VOID_T)
{
    tbl_lock_log_info("tuya smartlock sdk version:%s  build_time:%s %s", TUYA_SMARTLOCK_SDK_VERSION_STR, __DATE__, __TIME__);

    /* tbl lock storage init */
    tbl_lock_storage_param_init();

    /* tbl lock mgt data init */
    tbl_lock_app_mgt_data_init();

    /* tbl lock record mgr init */
    tbl_lock_record_mgr_init();

    /* tbl lock common init */
    tbl_lock_common_init();

    /* tbl lock interactive init */
    tbl_lock_interactive_init();

#if (TUYA_BLE_FILE_ENABLE)
    tbl_lock_voice_file_init();
#endif

#if (configUSE_FP_MODULE)
    tbl_lock_fp_init();
#endif

#if (configUSE_PWD_MODULE)
    tbs_number_base_convert_notation_init(KEYPAD_SUPPORT_MIN_NUMS, KEYPAD_SUPPORT_MAX_NUMS);

#if (EKEYS_ALLOCATION_POLICY_INDEPENDENT)
    tbl_lock_pwd_comm_init(EKEYS_FACTORY_PWD + EKEYS_PWD_CAPACITY, VIRTUAL_PWD_MAX_VIRTUAL_KEY_NUM, MAX_PASSWORD_NUMBERS);
#else
    tbl_lock_pwd_comm_init(MAX_EKEYS_COUNT, VIRTUAL_PWD_MAX_VIRTUAL_KEY_NUM, MAX_PASSWORD_NUMBERS);
#endif
#endif // (configUSE_PWD_MODULE)

#if (configUSE_DYNAMIC_PWD)
    tbl_lock_dynamic_pwd_init(DYNAMIC_PWD_TOKEN_SIZE, DYNAMIC_PWD_TIME_WINDOW, DYNAMIC_PWD_PER_WINDOW_USED_NUMS, NULL);
#endif

#if (configUSE_OFFLINE_PWD)
    tbl_lock_offline_pwd_init(STORAGE_OFFLINE_PWD_MAX_ITEMS, NULL);
#endif

#if (configUSE_PHONEKEY_MODULE)
    tbl_lock_phonekey_init();
#endif

#if (configUSE_NFC_MODULE)
    tbl_lock_nfc_init();
#endif

#if (configUSE_FACE_MODULE || configUSE_PALM_VEIN_MODULE || configUSE_PALM_PRINT_MODULE)
    tbl_lock_bm_init();
#endif

#if (configUSE_FINGER_VEIN_MODULE)
    tbl_lock_finger_vein_init();
#endif

#if (configUSE_IRIS_MODULE)
    tbl_lock_iris_init();
#endif

#if (!configLOCK_SPLIT_FORM_LOCK)
    /* confirm keep lock losed */
    tbl_lock_lock_motor_control(CLOSE_LOCK_KEEP);
#endif

#if (configUSE_BUTTON_SENSOR_MODULE)
    tbl_lock_button_sensor_init();

    /* power-up check all button sensor status */
    tbl_lock_button_sensor_pwrup_check_state();
#endif // (configUSE_BUTTON_SENSOR_MODULE)

#if (configSUPPORT_DIGITAL_MENU)
    custom_lock_menu_init();
#endif

    if (tysl_app_mgt_data.lock_stu.bits1.tamper_alarm_stu) {
        interactive_alarm_tamper_switch_broken();
    }

    interactive_system_start();

#if (configSTM_ENABLED)
    tbl_lock_power_on_self_test();
#endif

#if (TBL_LOCK_LOG_ENABLE)
    // periodic print system runing information
    tbl_lock_trace_run_state_timer_start(120000);
#endif

    tbl_lock_vbat_power_on_record_pending(tysl_app_mgt_data_vbat_paras.original_battery_percent);
    tbl_lock_vbat_lowpower_led_indicate();

    if (tbl_lock_get_vbat_volt_stu() == VBAT_VOLT_EMPTY) {
        interactive_power_on_lowpower_warning();
    }

    tbl_lock_log_info("lock factory stu->[%d], binding stu->[%d]", tysl_app_mgt_data.lock_stu.bits1.lock_factory_stu, tysl_app_mgt_data.lock_stu.bits1.lock_binding_stu);
    return OPRT_OK;
}


