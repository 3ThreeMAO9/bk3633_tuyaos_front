/**
 * @file custom_app_pwd_quick_function.c
 * @brief This is custom_app_pwd_quick_function file
 * @version 1.0
 * @date 2023-12-21
 *
 * @copyright Copyright 2023-2023 Tuya Inc. All Rights Reserved.
 *
 */

#include "tuya_smartlock_config.h"

#if (configUSE_PWD_MODULE)
#include "tdl_lock_port.h"
#include "tbl_lock_include.h"

/***********************************************************************
 ********************* constant ( macro and enum ) *********************
 **********************************************************************/


/***********************************************************************
 ********************* struct ******************************************
 **********************************************************************/


/***********************************************************************
 ********************* variable ****************************************
 **********************************************************************/


/***********************************************************************
 ********************* function ****************************************
 **********************************************************************/
OPERATE_RET tbl_lock_pwd_quick_func_with_comfirm(UINT8_T *input_code, UINT8_T input_len)
{
    OPERATE_RET ret = OPRT_NOT_SUPPORTED;

    if (tysl_app_mgt_data.cur_key_len == 1) {
        if (APP_KEY8 == tysl_app_mgt_data.cur_key_buf[0] && tysl_app_mgt_data.lock_stu.bits1.lock_factory_stu != 0) {
            app_lock_log_info("8+#, ble binding");
            tbl_lock_trigger_enter_binding_network_status();
            ret = OPRT_OK;
        }

#if (BLE_IBEACON_MODE_ON_DEMAND)
        if (tysl_app_mgt_data.cur_key_buf[0] == APP_KEY7 && tysl_app_mgt_data.ble_near_field_unlock_mode) {
            app_lock_log_info("7+#, ble on demand ibeacon adv");
            tbl_lock_hold_ble_ibeacon_on_demand_request(TUYA_BLE_APP_ON_DEMAND_ADV_PERIOD, TUYA_BLE_APP_DEFAULT_ADV_INTERVAL/2);
            ret = OPRT_OK;
        }
#endif

#if (M2M_WIFI_MODULE_TYPE_WBRU&& TUYA_BLE_FEATURE_EXT_MODULE_ENABLE == 0)
        if ( tysl_app_mgt_data.cur_key_buf[0] == APP_KEY5) {
            ret = OPRT_OK;
            
            app_lock_log_info("5+#, add open lock type");
            tuya_m2m_query_add_ekeys_type(60000);
        } else if (tysl_app_mgt_data.cur_key_buf[0] == APP_KEY6) {
            ret = OPRT_OK;
            
            app_lock_log_info("6+#, del open lock type");
            tuya_m2m_query_del_ekeys_type(60000);
        }
#endif
    }

    if (tysl_app_mgt_data.cur_key_len == 3) {
        UINT8_T lock_direct_code[3] = {9, 9, 9};
        if (memcmp(tysl_app_mgt_data.cur_key_buf, lock_direct_code, 3) == 0) {
            ret = OPRT_OK;
            app_lock_log_info("999, quick reset factory");
            tbl_lock_pwd_touch_panel_sleep_immediately();

            // Here, direct reset factory. it is only used for convenient debugging purposes
            //tbl_lock_send_local_reset_factory_event();

            // will pending whether need admin auth
            tbl_lock_trigger_enter_local_reset_factory_status();
        }
    }

    return ret;
}

OPERATE_RET tbl_lock_pwd_quick_func_without_comfirm(UINT8_T *input_code, UINT8_T input_len)
{
    OPERATE_RET ret = OPRT_NOT_SUPPORTED;

    return ret;
}

#endif // (configUSE_PWD_MODULE)

