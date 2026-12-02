/**
 * @file tuya_ble_protocol_callback.c
 * @brief This is tuya_ble_protocol_callback file
 * @version 1.0
 * @date 2021-09-10
 *
 * @copyright Copyright 2021-2023 Tuya Inc. All Rights Reserved.
 *
 */


#include "string.h"

#include "tal_memory.h"
#include "tal_log.h"
#include "tal_rtc.h"
#include "tal_utc.h"
#include "tal_bluetooth.h"
#include "tal_util.h"
#include "tal_sdk_test.h"

#include "tuya_ble_api.h"
#include "tuya_ble_main.h"
#include "tuya_ble_ota.h"
#include "tuya_ble_attach_ota.h"
#include "tuya_ble_bulkdata_demo.h"
#include "tuya_ble_protocol_callback.h"
#include "tuya_ble_main.h"
#include "tuya_sdk_callback.h"
#include "tbl_lock_include.h"

#if (TUYA_BLE_CENTRAL_ENABLE)
#include "tbl_lock_fitting_blec_app.h"
#endif
#if (TUYA_BLE_FEATURE_EXT_MODULE_ENABLE)
#include "app_lock_ble_x_wifi.h"
#include "tuya_m2m_basic_api.h"
#endif
#if (configFTM_ENABLED)
#include "custom_app_product_test.h"
#endif

/***********************************************************************
 ********************* constant ( macro and enum ) *********************
 **********************************************************************/


/***********************************************************************
 ********************* struct ******************************************
 **********************************************************************/


/***********************************************************************
 ********************* variable ****************************************
 **********************************************************************/
STATIC tuya_ble_device_param_t tuya_ble_protocol_param = {
#if (TUYA_SDK_DEBUG_MODE)
    .use_ext_license_key = 1, //1-info in tuya_ble_protocol_callback.h, 0-auth info
    .device_id_len       = DEVICE_ID_LEN,
#else
    .use_ext_license_key = 0,
    .device_id_len       = 0,
#endif
    .p_type              = TUYA_BLE_PRODUCT_ID_TYPE_PID,
#if (TUYA_BLE_PROD_SUPPORT_OEM_TYPE == TUYA_BLE_PROD_OEM_TYPE_NONE)
    .product_id_len      = 8,
#else
    .product_id_len      = 0,
#endif
    .adv_local_name_len  = 4,
};

STATIC tuya_ble_timer_t disconnect_timer;
STATIC tuya_ble_timer_t update_conn_param_timer;
STATIC tuya_ble_timer_t communicate_timeout_timer;

/***********************************************************************
 ********************* function ****************************************
 **********************************************************************/
STATIC VOID_T tuya_ble_app_communicate_timeout_callback(TIMER_ID timer_id, VOID_T *arg)
{
    app_lock_log_info("ble disconncet, because communicate timer timeout.");
    tuya_ble_gap_disconnect();
}

STATIC VOID_T tuya_ble_app_communicate_timeout_timer_start(VOID_T)
{
    if (communicate_timeout_timer == NULL) {
        tal_sw_timer_create(tuya_ble_app_communicate_timeout_callback, NULL, &communicate_timeout_timer);
    }

    if (communicate_timeout_timer == NULL) {
        TUYA_BLE_LOG_ERROR("create ble app communicate timeout timer failed");
        return;
    }

    tal_sw_timer_start(communicate_timeout_timer, TUYA_BLE_APP_COMMUNICATE_TIMEOUT_PERIOD, TAL_TIMER_ONCE);
}

//STATIC VOID_T tuya_ble_app_communicate_timeout_timer_stop(VOID_T)
//{
//    if (communicate_timeout_timer != NULL) {
//        tal_sw_timer_stop(communicate_timeout_timer);
//        tal_sw_timer_delete(communicate_timeout_timer);
//        communicate_timeout_timer[id] = NULL;
//    }
//}

STATIC VOID_T tuya_ble_protocol_callback(tuya_ble_cb_evt_param_t* event)
{
    smartlock_evt_param_t smartlock_event;

    switch (event->evt) {
        case TUYA_BLE_CB_EVT_CONNECT_STATUS: {
            if (event->connect_status == BONDING_CONN) {
                TAL_PR_INFO("bonding and connecting");
                tuya_ble_update_conn_param_timer_start();

                tuya_ble_app_communicate_timeout_timer_start();
#if (TUYA_BLE_MAX_CONNECTIONS > 1)
                tbl_lock_ble_advertising_pending_start(ADV_BLE_EVT_CONNECT, TUYA_BLE_APP_CONTINUES_ADV_PERIOD);
#endif
#if (configSUPORT_SLEEP_MODE)
                dev_lp_mgr_ops.wakeup_handler(FALSE);
#endif
#if (configPDL_SIMULATOR_ENABLE)
                tfm_lock_simulator_sync_ble_connect_state(TRUE);
#endif
            } else if (event->connect_status == BONDING_UNCONN) {
#if (TUYA_BLE_MAX_CONNECTIONS > 1)
                tuya_ble_multi_link_connect_monitor_timer_stop(event->conn_idx);
#else
                tuya_ble_connect_monitor_timer_stop();
#endif
#if (configPDL_SIMULATOR_ENABLE)
                tfm_lock_simulator_sync_ble_connect_state(FALSE);
#endif
            } else if (event->connect_status == BONDING_UNAUTH_CONN) {
#if (configSUPORT_SLEEP_MODE)
                dev_lp_mgr_ops.wakeup_handler(FALSE);
#endif
            }

            app_lock_log_info("received tuya ble conncet status update = %d", event->connect_status);

            // connect status:       BONDING_CONN / UNBONDING_CONN
            // disconnect status:    UNBONDING_UNCONN / BONDING_UNCONN
            smartlock_event.evt_class = SMARTLOCK_EVT_CLASS_COMMON;
            smartlock_event.sub_evt = COMMON_SUB_EVT_CONNECT_STU;
            smartlock_event.connect_msg.target = BLE_CHANNEL;
#if (TUYA_BLE_MAX_CONNECTIONS > 1)
            smartlock_event.connect_msg.conn_idx = event->conn_idx;
#endif
            if (event->connect_status == UNBONDING_UNCONN || \
                event->connect_status == BONDING_UNCONN) {
                smartlock_event.connect_msg.stu = LOST_CONNECT;
                tuya_smartlock_event_send(&smartlock_event);
            } else if (event->connect_status == UNBONDING_CONN || \
                event->connect_status == UNBONDING_UNAUTH_CONN || \
                event->connect_status == BONDING_UNAUTH_CONN || \
                event->connect_status == BONDING_CONN) {
                smartlock_event.connect_msg.stu = LINK_CONNECT;
                tuya_smartlock_event_send(&smartlock_event);
            }
        } break;

        case TUYA_BLE_CB_EVT_DP_DATA_RECEIVED: {
#if (configSUPORT_SLEEP_MODE)
            dev_lp_mgr_ops.wakeup_handler(FALSE);
#endif
            //TAL_PR_INFO("received dp write sn = %d", event->dp_received_data.sn);
            //TAL_PR_HEXDUMP_INFO("received dp write data :", event->dp_received_data.p_data, event->dp_received_data.data_len);
            tuya_ble_app_communicate_timeout_timer_start();
#if (TUYA_BLE_MAX_CONNECTIONS > 1)
            TAL_PR_INFO("received dp write from conn_idx=%d, link cloud cap=%d, peed_dev_type=%d", \
                        event->conn_idx, event->link_info.up_cloud_cap, event->link_info.peer_dev_type);
            TAL_PR_HEXDUMP_INFO("peer addr", event->link_info.peer_addr.addr, 6); 
            tbl_lock_dp_cmd_parse_handler_with_connidx(BLE_CHANNEL, event->conn_idx, event->dp_received_data.p_data, event->dp_received_data.data_len);
#else
//            TAL_PR_INFO("received dp write sn = %d", event->dp_received_data.sn);
//            TAL_PR_HEXDUMP_INFO("received dp write data :", event->dp_received_data.p_data, event->dp_received_data.data_len);

            tbl_lock_dp_cmd_parse_handler(BLE_CHANNEL, event->dp_received_data.p_data, event->dp_received_data.data_len);
#endif
        } break;

#if (TUYA_BLE_AUTO_REQUEST_TIME_CONFIGURE == 1)
        case TUYA_BLE_CB_EVT_TIME_STAMP: {
            TAL_PR_INFO("received unix timestamp string: %s ,time_zone : %d", event->timestamp_data.timestamp_string, event->timestamp_data.time_zone);
#if (configSUPORT_SLEEP_MODE)
            dev_lp_mgr_ops.wakeup_handler(FALSE);
#endif
            UINT32_T timestamp_s = 0;
            UINT32_T timestamp_ms = 0;
            tal_util_str_intstr2int((VOID_T*)event->timestamp_data.timestamp_string, 10, &timestamp_s);
            tal_util_str_intstr2int((VOID_T*)(event->timestamp_data.timestamp_string+10), 3, &timestamp_ms);
            if (timestamp_ms >= 500)
               timestamp_s += 1;

            tbl_lock_trigger_synchronize_time(timestamp_s, event->timestamp_data.time_zone);

        } break;
#endif

#if (TUYA_BLE_AUTO_REQUEST_TIME_CONFIGURE == 3)
        case TUYA_BLE_CB_EVT_TIME_STAMP_WITH_DST: {
            UINT32_T dst_start = 0, dst_end = 0;

            if (event->timestamp_with_dst_data.n_years_dst != 0) {
                TAL_PR_HEXDUMP_INFO("dst context", event->timestamp_with_dst_data.p_data, event->timestamp_with_dst_data.data_len);
            }

            smartlock_event.evt_class = SMARTLOCK_EVT_CLASS_COMMON;
            smartlock_event.sub_evt = COMMON_SUB_EVT_SYNC_TIMESTAMP;
            smartlock_event.sync_ts_msg.set_rtc = TRUE;
            smartlock_event.sync_ts_msg.timestamp = event->timestamp_with_dst_data.timestamp;
            smartlock_event.sync_ts_msg.timezone = event->timestamp_with_dst_data.time_zone;
            if (event->timestamp_with_dst_data.n_years_dst != 0) {
                tal_util_str_intstr2int(&event->timestamp_with_dst_data.p_data[0], 10, &dst_start);
                tal_util_str_intstr2int(&event->timestamp_with_dst_data.p_data[10], 10, &dst_end);
            }

            smartlock_event.sync_ts_msg.is_dst_vaild = (event->timestamp_with_dst_data.n_years_dst != 0) ? TRUE : FALSE;
            smartlock_event.sync_ts_msg.dst_start_timestamp = dst_start;
            smartlock_event.sync_ts_msg.dst_end_timestamp = dst_end;
            tuya_smartlock_event_send(&smartlock_event);

            TAL_PR_INFO("received timestamp with dst, timestamp=%d timezone=%d dst=[is_vaild:%d %d-%d]", \
                event->timestamp_with_dst_data.timestamp, event->timestamp_with_dst_data.time_zone, \
                smartlock_event.sync_ts_msg.is_dst_vaild, dst_start, dst_end);
        } break;
#endif

        case TUYA_BLE_CB_EVT_UNBOUND: {
            TAL_PR_INFO("TUYA_BLE_CB_EVT_UNBOUND");
#if (configSUPORT_SLEEP_MODE)
            dev_lp_mgr_ops.wakeup_handler(FALSE);
#endif
#if (TUYA_BLE_FEATURE_EXT_MODULE_ENABLE)
            if (FALSE != tuya_m2m_binding_status_get()) {
                tuya_m2m_device_factory_reset();
            }
#endif

            smartlock_event.evt_class = SMARTLOCK_EVT_CLASS_COMMON;
            smartlock_event.sub_evt = COMMON_SUB_EVT_RESET_FACTORY;
            smartlock_event.reset_factory_msg.channel = BLE_CHANNEL;
            tuya_smartlock_event_send(&smartlock_event);
        } break;

        case TUYA_BLE_CB_EVT_ANOMALY_UNBOUND: {
            TAL_PR_INFO("TUYA_BLE_CB_EVT_ANOMALY_UNBOUND");
#if (configSUPORT_SLEEP_MODE)
            dev_lp_mgr_ops.wakeup_handler(FALSE);
#endif
#if (TUYA_BLE_FEATURE_EXT_MODULE_ENABLE)
            if (FALSE != tuya_m2m_binding_status_get()) {
                tuya_m2m_device_factory_reset();
            }
#endif
            smartlock_event.evt_class = SMARTLOCK_EVT_CLASS_COMMON;
            smartlock_event.sub_evt = COMMON_SUB_EVT_RESET_FACTORY;
            smartlock_event.reset_factory_msg.channel = BLE_CHANNEL;
            tuya_smartlock_event_send(&smartlock_event);
        } break;

        case TUYA_BLE_CB_EVT_DEVICE_RESET: {
            TAL_PR_INFO("TUYA_BLE_CB_EVT_DEVICE_RESET");
#if (configSUPORT_SLEEP_MODE)
            dev_lp_mgr_ops.wakeup_handler(FALSE);
#endif
#if (TUYA_BLE_FEATURE_EXT_MODULE_ENABLE)
            if (FALSE != tuya_m2m_binding_status_get()) {
                tuya_m2m_device_factory_reset();
            }
#endif
            app_lock_log_info("received device reset req\n");
            smartlock_event.evt_class = SMARTLOCK_EVT_CLASS_COMMON;
            smartlock_event.sub_evt = COMMON_SUB_EVT_RESET_FACTORY;
            smartlock_event.reset_factory_msg.channel = BLE_CHANNEL;
            tuya_smartlock_event_send(&smartlock_event);
        } break;

        case TUYA_BLE_CB_EVT_UNBIND_RESET_RESPONSE: {
            TAL_PR_INFO("TUYA_BLE_CB_EVT_UNBIND_RESET_RESPONSE");
        } break;

        case TUYA_BLE_CB_EVT_DP_QUERY: {
#if (configSUPORT_SLEEP_MODE)
            dev_lp_mgr_ops.wakeup_handler(FALSE);
#endif
            //TAL_PR_HEXDUMP_INFO("TUYA_BLE_CB_EVT_DP_QUERY", event->dp_query_data.p_data, event->dp_query_data.data_len);
            tbl_lock_sync_dps_status_handler(BLE_CHANNEL, event->dp_query_data.data_len, event->dp_query_data.p_data);
        } break;

        case TUYA_BLE_CB_EVT_OTA_DATA: {
#if (configSUPORT_SLEEP_MODE)
            dev_lp_mgr_ops.wakeup_handler(FALSE);
#endif
            if (event->ota_data.p_data[0] == 0) {
#if defined(TUYA_BLE_FEATURE_OTA_ENABLE) && (TUYA_BLE_FEATURE_OTA_ENABLE == 1)
                tuya_ble_ota_handler(&event->ota_data);
#endif
            } else {
#if defined(TUYA_BLE_FEATURE_ATTACH_OTA_ENABLE) && (TUYA_BLE_FEATURE_ATTACH_OTA_ENABLE == 1)
                tuya_ble_attach_ota_handler(&event->ota_data);
#endif
            }

            tuya_ble_app_communicate_timeout_timer_start();
        } break;

#if defined(TUYA_BLE_FEATURE_BULKDATA_ENABLE) && (TUYA_BLE_FEATURE_BULKDATA_ENABLE == 1)
        case TUYA_BLE_CB_EVT_BULK_DATA: {
            TAL_PR_INFO("TUYA_BLE_CB_EVT_BULK_DATA");
            tuya_ble_bulk_data_demo_handler(&event->bulk_req_data);
        } break;
#endif

        case TUYA_BLE_CB_EVT_UPDATE_LOGIN_KEY_VID: {
        } break;

        case TUYA_BLE_CB_EVT_DP_DATA_SEND_RESPONSE: {
            //app_lock_log_info("received dp data report response result code =%d\n", event->dp_send_response_data.status);
            tuya_ble_app_communicate_timeout_timer_start();
        } break;

        case TUYA_BLE_CB_EVT_DP_DATA_WITH_TIME_SEND_RESPONSE: {
            //app_lock_log_info("received dp data with time report response result code =%d\n", event->dp_with_time_send_response_data.status);
            tuya_ble_app_communicate_timeout_timer_start();

            smartlock_event.evt_class = SMARTLOCK_EVT_CLASS_RECORD;
            smartlock_event.sub_evt = RECORD_SUB_EVT_RCV_ACK;
            smartlock_event.record_msg.seq = 0;
            smartlock_event.record_msg.stu = event->dp_with_time_send_response_data.status;
            tuya_smartlock_event_send(&smartlock_event);
        } break;

#if (TUYA_BLE_FILE_ENABLE)
        case TUYA_BLE_CB_EVT_FILE_DATA: {
            tuya_ble_app_communicate_timeout_timer_start();
            tbl_lock_voice_file_data_handler(event->file_data.type, event->file_data.p_data, event->file_data.data_len);
        } break;
#endif

#if (TUYA_BLE_FEATURE_EXT_MODULE_ENABLE)
        case TUYA_BLE_CB_EVT_QUERY_EXT_MODULE_DEV_INFO: {
            app_lock_log_info("received query ext module dev info");
            app_lock_ble_query_dev_info_handler();
        } break;

        case TUYA_BLE_CB_EVT_EXT_MODULE_ACTIVE_INFO_RECEIVED: {
#if (configSUPORT_SLEEP_MODE)
            dev_lp_mgr_ops.wakeup_handler(FALSE);
#endif
            app_lock_log_hexdump_info("received ext module active info", event->ext_module_active_data.p_data, event->ext_module_active_data.data_len);
            app_lock_ble_recv_active_info_handler(event->ext_module_active_data.p_data, event->ext_module_active_data.data_len);
        } break;
#endif

#if (TUYA_BLE_CENTRAL_ENABLE)
        case TUYA_BLE_CB_EVT_DATA_PASSTHROUGH:
            tbl_lock_fitting_blec_app_passthrough_data_handler(event->ble_passthrough_data.p_data, event->ble_passthrough_data.data_len);
            break;
#endif

#if (TUYA_BLE_FEATURE_APP_PASSTHROUGH_ENABLE)
        case TUYA_BLE_CB_EVT_APP_PASSTHROUGH_DATA: {
            if (event->app_passthrough_data.type == 0x2001) {   //!< lock fitting msg
#if (TUYA_BLE_CENTRAL_ENABLE)
                tbl_lock_fitting_blec_app_passthrough_data_handler(event->app_passthrough_data.p_data, event->app_passthrough_data.data_len);
#endif
            } else if (event->app_passthrough_data.type == 0x2002) {    //!< lock nfc tag msg
#if (configUSE_PHONEKEY_MODULE)
                tbl_lock_phonekey_app_passthrough_data_handler(event->app_passthrough_data.p_data, event->app_passthrough_data.data_len);
                UINT8_T phonekey_func_stu = tysl_app_mgt_data.phonekey_func_stu;
                tbl_lock_dp_object_report(TUYA_DP_SETTING_PHONEKEY_UNLOCK_MODE, DT_RAW, &phonekey_func_stu, 1);
#endif
            } else {
                app_lock_log_info("unsupport passthrough data type: 0x%x", event->app_passthrough_data.type);
            }
        } break;
#endif

        default: {
            TAL_PR_INFO("tuya_ble_protocol_callback Unprocessed event type 0x%04x", event->evt);
        } break;
    }

#if defined(TUYA_SDK_TEST) && (TUYA_SDK_TEST == 1)
    tal_sdk_test_ble_protocol_callback(event);
#endif

#if TUYA_BLE_USE_OS
    tuya_ble_event_response(event);
#endif
}

VOID_T tuya_ble_protocol_init(VOID_T)
{
    tuya_ble_protocol_param.firmware_version = tal_common_info.firmware_version,
    tuya_ble_protocol_param.hardware_version = tal_common_info.hardware_version,
    memcpy(tuya_ble_protocol_param.device_id,       TY_DEVICE_DID, DEVICE_ID_LEN);
    memcpy(tuya_ble_protocol_param.auth_key,        TY_DEVICE_AUTH_KEY,  AUTH_KEY_LEN);
    memcpy(tuya_ble_protocol_param.mac_addr_string, TY_DEVICE_MAC,  MAC_STRING_LEN);
    memcpy(tuya_ble_protocol_param.product_id,      TY_DEVICE_PID,  tuya_ble_protocol_param.product_id_len);
    memcpy(tuya_ble_protocol_param.adv_local_name,  TY_DEVICE_NAME, tuya_ble_protocol_param.adv_local_name_len);
    tuya_ble_sdk_init(&tuya_ble_protocol_param);

    tuya_ble_callback_queue_register(tuya_ble_protocol_callback);

#if defined(TUYA_BLE_FEATURE_OTA_ENABLE) && (TUYA_BLE_FEATURE_OTA_ENABLE == 1)
    tuya_ble_ota_init();
#endif
#if defined(TUYA_BLE_FEATURE_ATTACH_OTA_ENABLE) && (TUYA_BLE_FEATURE_ATTACH_OTA_ENABLE == 1)
    tuya_ble_attach_ota_init();
#endif

#if (configUSE_BLE_MODULE)
    TAL_PR_INFO("ble binding flag: %d", tuya_ble_current_para.sys_settings.bound_flag);
    TAL_PR_HEXDUMP_INFO("product id", tuya_ble_current_para.pid, tuya_ble_current_para.pid_len);
    TAL_PR_HEXDUMP_INFO("auth key", tuya_ble_current_para.auth_settings.auth_key, 8);    // AUTH_KEY_LEN
    TAL_PR_HEXDUMP_INFO("device id", tuya_ble_current_para.auth_settings.device_id, 8); // DEVICE_ID_LEN
#endif
}

STATIC VOID_T tuya_ble_disconnect_and_reset_timer_cb(TIMER_ID timer_id, VOID_T *arg)
{
    tuya_ble_gap_disconnect();
    tuya_ble_device_delay_ms(100);
    tuya_ble_device_reset();
}

STATIC VOID_T tuya_ble_update_conn_param_timer_cb(TIMER_ID timer_id, VOID_T *arg)
{
    if (tuya_ble_connect_status_get() == BONDING_CONN) {
        TAL_BLE_PEER_INFO_T peer_info = {0};
        peer_info.conn_handle = tuya_app_get_conn_handle();
        TAL_BLE_CONN_PARAMS_T conn_param = {0};
        conn_param.min_conn_interval = TY_CONN_INTERVAL_MIN*4/5;
        conn_param.max_conn_interval = TY_CONN_INTERVAL_MAX*4/5;
        conn_param.latency = 0;
        conn_param.conn_sup_timeout = 6000/10;
        conn_param.connection_timeout = 0;
#if (TUYA_BLE_FEATURE_OTA_ENABLE == 1) && (TUYA_BLE_FEATURE_ATTACH_OTA_ENABLE == 1)
            if (tuya_ble_ota_get_status() == -1 && tuya_ble_attach_ota_get_status() == -1) {
                tal_ble_conn_param_update(peer_info, &conn_param);
            }
#elif (TUYA_BLE_FEATURE_OTA_ENABLE == 1) && (TUYA_BLE_FEATURE_ATTACH_OTA_ENABLE==0)
            if (tuya_ble_ota_get_status() == -1) {
                tal_ble_conn_param_update(peer_info, &conn_param);
            }
#elif (TUYA_BLE_FEATURE_OTA_ENABLE == 0) && (TUYA_BLE_FEATURE_ATTACH_OTA_ENABLE == 1)
            if (tuya_ble_attach_ota_get_status() == -1) {
                tal_ble_conn_param_update(peer_info, &conn_param);
            }
#else
            tal_ble_conn_param_update(peer_info, &conn_param);
#endif
    }
}

VOID_T tuya_ble_disconnect_and_reset_timer_start(VOID_T)
{
    if (disconnect_timer == NULL) {
        tal_sw_timer_create(tuya_ble_disconnect_and_reset_timer_cb, NULL, &disconnect_timer);
    }

    if (disconnect_timer == NULL) {
        TUYA_BLE_LOG_ERROR("create ble prod beacon scan timer failed");
        return;
    }

    tal_sw_timer_start(disconnect_timer, 1000, TAL_TIMER_ONCE);
}

VOID_T tuya_ble_update_conn_param_timer_start(VOID_T)
{
    if (update_conn_param_timer == NULL) {
        tal_sw_timer_create(tuya_ble_update_conn_param_timer_cb, NULL, &update_conn_param_timer);
    }

    if (update_conn_param_timer == NULL) {
        TUYA_BLE_LOG_ERROR("create ble prod beacon scan timer failed");
        return;
    }

    tal_sw_timer_start(update_conn_param_timer, 1000, TAL_TIMER_ONCE);
}

STATIC VOID_T tuya_ble_app_data_process(INT32_T evt_id, VOID_T *data)
{
    custom_evt_data_t* custom_data = data;

    switch (evt_id) {
        case APP_EVT_0: {
        } break;

        case APP_EVT_1: {
        } break;

        case APP_EVT_2: {
        } break;

        case APP_EVT_3: {
        } break;

        case APP_EVT_4: {
        } break;

        default: {
        } break;
    }

    if (custom_data != NULL) {
        tal_free((VOID_T*)custom_data);
    }
}

VOID_T tuya_ble_custom_evt_send(custom_evtid_t evtid)
{
    tuya_ble_custom_evt_t custom_evt;

    custom_evt.evt_id = evtid;
    custom_evt.data = NULL;
    custom_evt.custom_event_handler = tuya_ble_app_data_process;

    tuya_ble_custom_event_send(custom_evt);
}

VOID_T tuya_ble_custom_evt_send_with_data(custom_evtid_t evtid, VOID_T* buf, UINT32_T size)
{
    custom_evt_data_t* custom_data = tal_malloc(SIZEOF(custom_evt_data_t) + size);
    if (custom_data) {
        tuya_ble_custom_evt_t custom_evt;

        custom_data->len = size;
        memcpy(custom_data->value, buf, size);

        custom_evt.evt_id = evtid;
        custom_evt.data = custom_data;
        custom_evt.custom_event_handler = tuya_ble_app_data_process;

        tuya_ble_custom_event_send(custom_evt);
    } else {
        TAL_PR_ERR("tuya_ble_custom_evt_send_with_data: malloc failed");
    }
}

