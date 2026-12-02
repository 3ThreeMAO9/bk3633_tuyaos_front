/**
 * @file custom_app_sleep_mgr.c
 * @brief This is custom_app_sleep_mgr file
 * @version 1.0
 * @date 2021-09-10
 *
 * @copyright Copyright 2021-2023 Tuya Inc. All Rights Reserved.
 *
 */

#include "app_config.h"
#include "board_config.h"
#include "tuya_cloud_types.h"
#include "tuya_error_code.h"
//tal system
#include "tal_sleep.h"
#include "tal_ota.h"
#include "tal_system.h"
#include "tal_log.h"
#include "tal_sw_timer.h"
//tal driver
#include "tal_rtc.h"
#include "tal_uart.h"
#include "tal_flash.h"
#include "tal_adc.h"
#include "tal_gpio.h"
#include "tal_pwm.h"
#include "tal_spi.h"
#include "tal_i2c.h"
#include "tal_watchdog.h"
//tal bluetooth
#include "tal_bluetooth.h"

#include "tdl_lock_port.h"
#include "tbl_lock_button_sensor.h"
#include "custom_app_product_test.h"
#include "custom_app_lighting_mgr.h"
#if (configUSE_M2M_MODULE)
#include "tuya_m2m_include.h"
#endif

#if (configSUPORT_SLEEP_MODE)

/***********************************************************************
 ********************* constant ( macro and enum ) *********************
 **********************************************************************/
#define TUYA_PM_LOG_ENABLE      ( 1 )

#if (TUYA_PM_LOG_ENABLE)
#define tuya_pm_log(...)                TAL_PR_INFO(__VA_ARGS__)
#define tuya_pm_log_hexdump(...)        TAL_PR_HEXDUMP_INFO(__VA_ARGS__)
#else
#define tuya_pm_log(...)
#define tuya_pm_log_hexdump(...)
#endif

/***********************************************************************
 ********************* struct ******************************************
 **********************************************************************/


/***********************************************************************
 ********************* variable ****************************************
 **********************************************************************/
extern BOOL_T ctrl_allow_enter_lp_mode;

/***********************************************************************
 ********************* function ****************************************
 **********************************************************************/
#if (configPDL_SIMULATOR_ENABLE)
extern OPERATE_RET simulator_uart_init(VOID_T); // the fr801x auto closes the uart when sleep
extern OPERATE_RET simulator_uart_deinit(VOID_T);
#endif

BOOL_T lp_mgr_sleep_allowed_check(VOID_T)
{
#if (HOMEKEY_ACCESS_ENABLE && HOMEKEY_TRANSACTION_DEBUG_MODE)
    if (!ctrl_allow_enter_lp_mode) {
        tuya_pm_log("human ctrl not allowed");
        return FALSE;
    }
#endif

    if (FALSE == tuya_ble_sleep_allowed_check()) {
        tuya_pm_log("sleep not allowed: scheduler");
        return FALSE;
    }

#if (configUSE_M2M_MODULE && TUYA_M2M_OTA_ENABLE)
    if (M2M_OTA_STATUS_NONE != tuya_m2m_ota_get_status()) {
        tuya_pm_log("sleep not allowed: ota");
        return FALSE;
    }
#endif

#if (configUSE_VOICE_MODULE)
    if (0 != tdl_voice_ops.get_current_status(NULL)) {
        tuya_pm_log("sleep not allowed: voice");
        return FALSE;
    }
#endif

#if (configUSE_LIGHT_MODULE)
    if (FALSE != custom_app_light_get_light_stu()) {
        tuya_pm_log("sleep not allowed: lighting");
        return FALSE;
    }
#endif

#if (configFTM_ENABLED)
    if (FALSE != tuya_product_test_entry_status_get()) {
        tuya_pm_log("sleep not allowed: ftm");
        return FALSE;
    }
#endif

#if (configUSE_FP_MODULE)
    if (FALSE != tdl_lock_fp_ops.get_uart_stu()) {
        tuya_pm_log("sleep not allowed: fp");
        return FALSE;
    }
#endif

#if (configUSE_M2M_MODULE)
#if (!TUYA_M2M_LOW_POWER_DEV && !TUYA_M2M_PWR_SUPPLY_ALWAYS_ON)
    if (FALSE != tdl_m2m_ctrl_ops.uart.get_stu()) {
        tuya_pm_log("sleep not allowed: m2m");
        return FALSE;
    }
#endif

#if (TUYA_M2M_LOW_POWER_DEV && TUYA_M2M_WAKEUP_MODE == TUYA_M2M_WAKEUP_PEER_BY_GPIO)
    if (FALSE != tdl_m2m_ctrl_ops.gpio.get_wakeup_mcu_pin_stu()) {
        tuya_pm_log("sleep not allowed: m2m");
        return FALSE;
    }
#endif

    #if (M2M_MATTER_OVER_THREAD_MODULE)
    if (FALSE != tdd_m2m_get_uart_communicate_stu()) {
        tuya_pm_log("sleep not allowed: m2m");
        return FALSE;
    }
    #endif
#endif

#if (configSUPPORT_LOCAL_TEST)
    if (FALSE != tbl_lock_get_factory_test_stu()) {
        tuya_pm_log("sleep not allowed: local ftm");
        return FALSE;
    }
#endif

    return TRUE;
}

OPERATE_RET lp_mgr_enter_sleep_prepare_handler(VOID_T)
{
    // tdd_nfc_exit_lpcd_mode();

    // !< The system will enter sleep mode after this function called.
    // !< user needs to shut down peripherals to reduce power consumption.
#if (configPDL_SIMULATOR_ENABLE)
    simulator_uart_deinit();
#endif

#if (!DEV_ROLE_AS_FITTING)
    tdl_motor_ops.sleep();
#endif

#if (configUSE_BUTTON_SENSOR_MODULE)
    tdl_bs_ops.into_sleep();
#endif
#if (configUSE_PWD_MODULE)
    tdl_touch_ops.sleep();
#endif
    tdl_lighting_ops.into_sleep();
    tdl_vbat_adc_ops.deinit();
#if (configUSE_VOICE_MODULE)
    tdl_voice_ops.deinit();
#endif
#if (configUSE_NFC_MODULE)
    tdl_nfc_ops.into_sleep();
#endif
    tuya_pm_log("==> lp mgr into sleep");
    return OPRT_OK;
}

OPERATE_RET lp_mgr_exit_sleep_prepare_handler(VOID_T)
{
#if (configPDL_SIMULATOR_ENABLE)
    simulator_uart_init(); // the fr801x auto closes the uart when sleep
#endif

    tdl_lighting_ops.exit_sleep();
#if (configUSE_PWD_MODULE)
    tdl_touch_ops.wakup();
#endif
#if (configUSE_NFC_MODULE)
    tdl_nfc_ops.exit_sleep();
#endif
#if (configUSE_BUTTON_SENSOR_MODULE)
    tdl_bs_ops.exit_sleep();
    tbl_lock_button_sensor_pwrup_check_state();
#endif

    // add other driver wakeup port ...
    tuya_pm_log("==> lp mgr exit sleep");
    return OPRT_OK;
}

#endif

