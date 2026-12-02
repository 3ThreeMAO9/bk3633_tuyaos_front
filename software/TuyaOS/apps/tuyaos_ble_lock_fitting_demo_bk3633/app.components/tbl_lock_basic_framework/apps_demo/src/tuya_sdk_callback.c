/**
 * @file tuya_sdk_callback.c
 * @brief This is tuya_sdk_callback file
 * @version 1.0
 * @date 2021-09-10
 *
 * @copyright Copyright 2021-2023 Tuya Inc. All Rights Reserved.
 *
 */


#include "string.h"
#include "board.h"

#include "tkl_wakeup.h"

#include "tal_log.h"
#include "tal_sleep.h"
#include "tal_sw_timer.h"
#include "tal_rtc.h"
#include "tal_watchdog.h"
#include "tal_gpio.h"
#include "tal_i2c.h"
#include "tal_bluetooth.h"
#include "tal_oled.h"
#include "tal_sdk_test.h"

#include "tuya_ble_api.h"
#include "tuya_ble_ota.h"
#include "tuya_ble_attach_ota.h"
#include "tuya_ble_main.h"
#include "tuya_ble_product_test.h"
#include "tuya_sdk_callback.h"
#include "tuya_ble_protocol_callback.h"
#if defined(TUYA_SDK_TEST) && (TUYA_SDK_TEST == 1)
#include "tuya_ble_bulkdata_demo.h"
#endif

#include "tdl_lock_port.h"
#include "tbl_lock_include.h"
#include "tuya_smartlock_system_init.h"

#if (TUYA_BLE_CENTRAL_ENABLE)
#include "tbl_blec_include.h"
#include "tbl_lock_fitting_blec_app.h"
#endif
#if (configUSE_M2M_MODULE)
#include "tuya_m2m_include.h"
#include "tuya_m2m_protocol_callback.h"
#endif

/***********************************************************************
 ********************* constant ( macro and enum ) *********************
 **********************************************************************/
#if defined(TUYA_SDK_TEST) && (TUYA_SDK_TEST == 1)
#define  TUYA_BLE_BULKDATA_BLOCK_SIZE 512
#endif

/***********************************************************************
 ********************* struct ******************************************
 **********************************************************************/


/***********************************************************************
 ********************* variable ****************************************
 **********************************************************************/
UINT16_T tal_app_server_conn_handle = 0xFFFF;

TAL_UART_CFG_T tal_uart_cfg = {
    .rx_buffer_size = 256,//32
    .open_mode = O_BLOCK,
    {
        .baudrate = 9600,
        .parity = TUYA_UART_PARITY_TYPE_NONE,
        .databits = TUYA_UART_DATA_LEN_8BIT,
        .stopbits = TUYA_UART_STOP_LEN_1BIT,
        .flowctrl = TUYA_UART_FLOWCTRL_NONE,
    }
};

TAL_BLE_ADV_PARAMS_T tal_adv_param = {
    .adv_interval_min = TY_ADV_INTERVAL*8/5,
    .adv_interval_max = TY_ADV_INTERVAL*8/5,
    .adv_type = TAL_BLE_ADV_TYPE_CS_UNDIR,
};

#if defined(TUYA_SDK_TEST) && (TUYA_SDK_TEST == 1)
STATIC VOID_T tuya_pre_sleep_cb(VOID_T);
STATIC VOID_T tuya_post_wakeup_cb(VOID_T);
STATIC TUYA_SLEEP_CB_T tal_sleep_cb = {
    .pre_sleep_cb = tuya_pre_sleep_cb,
    .post_wakeup_cb = tuya_post_wakeup_cb,
};

STATIC TUYA_BLE_BULKDATA_EXTERNAL_PARAM_T tuya_ble_external_param = {
    .type = 1,
    .flag = NEED_PARSING_BY_APP,
};
STATIC TUYA_BLE_BULKDATA_CB_T tuya_ble_bulkdata_cb = {0};
#endif

/***********************************************************************
 ********************* function ****************************************
 **********************************************************************/




STATIC VOID_T tuya_ble_evt_callback(TAL_BLE_EVT_PARAMS_T *p_event)
{
    switch (p_event->type) {
        case TAL_BLE_STACK_INIT: {
            TAL_PR_INFO("TAL_BLE_STACK_INIT_SUCCESS");
        } break;

        case TAL_BLE_EVT_PERIPHERAL_CONNECT: {
            TAL_PR_INFO("connected");

            tal_app_server_conn_handle = p_event->ble_event.connect.peer.conn_handle;
#if (TUYA_BLE_MAX_CONNECTIONS > 1)
            tuya_ble_peer_gap_addr_t peer_addr;
            peer_addr.addr_type = p_event->ble_event.connect.peer.peer_addr.type;
            memcpy(peer_addr.addr, p_event->ble_event.connect.peer.peer_addr.addr, 6);

//            BOOL_T is_allow_adversting = tuya_ble_multi_link_is_allow_start_advertising();
//            if (is_allow_adversting == TRUE) {
//                tal_ble_advertising_start(&tal_adv_param);
//            }

            tuya_ble_multi_link_connected_handler(tal_app_server_conn_handle, peer_addr);
#else
            tuya_ble_connected_handler();
#endif
        } break;

#if (TUYA_BLE_CENTRAL_ENABLE)
        case TAL_BLE_EVT_CONN_GATT: {
            TAL_PR_INFO("blec connect, status=%d", p_event->ble_event.connect.result);
            if (p_event->ble_event.connect.result == OPRT_OK) {
                tbl_blec_evt_ctrl_connect_states(p_event->ble_event.connect.peer, BLEC_EVT_GATT_CONNECTED, OPRT_OK);
            }
        } break;

        case TAL_BLE_EVT_CENTRAL_CONNECT_DISCOVERY: {
            TAL_PR_INFO("blec connect discovery, status=%d", p_event->ble_event.connect.result);

            if (p_event->ble_event.connect.result == OPRT_OK) {
                TAL_PR_INFO("peer info, mac=[%02X:%02X:%02X:%02X:%02X:%02X type:%d] char hdl=[0x%x 0x%x 0x%x 0x%x]", \
                        p_event->ble_event.connect.peer.peer_addr.addr[5], \
                        p_event->ble_event.connect.peer.peer_addr.addr[4], \
                        p_event->ble_event.connect.peer.peer_addr.addr[3], \
                        p_event->ble_event.connect.peer.peer_addr.addr[2], \
                        p_event->ble_event.connect.peer.peer_addr.addr[1], \
                        p_event->ble_event.connect.peer.peer_addr.addr[0], \
                        p_event->ble_event.connect.peer.peer_addr.type, \
                        p_event->ble_event.connect.peer.char_handle[0], \
                        p_event->ble_event.connect.peer.char_handle[1], \
                        p_event->ble_event.connect.peer.char_handle[2], \
                        p_event->ble_event.connect.peer.char_handle[3]);
                tbl_blec_evt_ctrl_connect_states(p_event->ble_event.connect.peer, BLEC_EVT_GATT_CONNECTED_DISCOVERY, OPRT_OK);
            }
        } break;
#endif

        case TAL_BLE_EVT_DISCONNECT: {
            UINT16_T conn_handle = p_event->ble_event.disconnect.peer.conn_handle;

#if (TUYA_BLE_CENTRAL_ENABLE)
            if (conn_handle != tuya_app_get_conn_handle()) {
                TAL_PR_INFO("disconnect(as client role): handle=%d, reason=0x%02X", conn_handle, p_event->ble_event.disconnect.reason);

                tbl_blec_evt_ctrl_connect_states(p_event->ble_event.disconnect.peer, BLEC_EVT_GATT_DISCONNECTED, p_event->ble_event.disconnect.reason);
                return;
            }
#endif

            TAL_PR_INFO("disconnect(as server role): handle=%d, reason=0x%02X", conn_handle, p_event->ble_event.disconnect.reason);
#if (TUYA_BLE_MAX_CONNECTIONS > 1)
            tuya_ble_multi_link_disconnected_handler(p_event->ble_event.disconnect.peer.conn_handle);
#else
            tuya_ble_disconnected_handler();
#endif

#if defined(TUYA_BLE_FEATURE_ATTACH_OTA_ENABLE) && (TUYA_BLE_FEATURE_ATTACH_OTA_ENABLE == 1)
            tuya_ble_attach_ota_disconn_handler();
#endif

#if defined(TUYA_BLE_FEATURE_OTA_ENABLE) && (TUYA_BLE_FEATURE_OTA_ENABLE == 1)
            if (tuya_ble_ota_disconn_handler() == 1) {
                tbl_lock_ble_advertising_pending_start(ADV_BLE_EVT_DISCONNECT, TUYA_BLE_APP_CONTINUE_ADV_PERIOD_AFTER_DISCONNECT);
            }
#else
            tbl_lock_ble_advertising_pending_start(ADV_BLE_EVT_DISCONNECT, TUYA_BLE_APP_CONTINUE_ADV_PERIOD_AFTER_DISCONNECT);
#endif
            tal_app_server_conn_handle = 0xFFFF;
        } break;

        case TAL_BLE_EVT_ADV_REPORT: {
//            TAL_PR_HEXDUMP_INFO("ADV_REPORT", (UINT8_T*)&p_event->ble_event.adv_report, 31);
#if defined(TUYA_BLE_FEATURE_PRODUCT_TEST_ENABLE) && (TUYA_BLE_FEATURE_PRODUCT_TEST_ENABLE == 1)
            extern VOID_T tuya_ble_prod_beacon_handler(VOID_T* buf);
            tuya_ble_prod_beacon_handler(&p_event->ble_event.adv_report);
#endif

#if (TUYA_BLE_CENTRAL_ENABLE)
            tbl_blec_adv_report_handle(&p_event->ble_event.adv_report);
#endif
#if (configUSE_PHONEKEY_MODULE)
            tbl_lock_phonekey_beacon_report_handler(&p_event->ble_event.adv_report);
#endif
        } break;

        case TAL_BLE_EVT_CONN_PARAM_REQ: {
            TAL_PR_INFO("TAL_BLE_EVT_CONN_PARAM_REQ");
            // Accepting parameters requested by peer.
            TAL_BLE_PEER_INFO_T peer_info = {0};
            peer_info.conn_handle = p_event->ble_event.conn_param.conn_handle;
            tal_ble_conn_param_update(peer_info, &p_event->ble_event.conn_param.conn);
        } break;

        case TAL_BLE_EVT_CONN_PARAM_UPDATE: {
            TAL_PR_INFO("conn param update: min-%dms, max-%dms, latency-%d, timeout-%dms", \
                (UINT16_T)(p_event->ble_event.conn_param.conn.min_conn_interval*1.25),     \
                (UINT16_T)(p_event->ble_event.conn_param.conn.max_conn_interval*1.25),     \
                (UINT16_T)(p_event->ble_event.conn_param.conn.latency),              \
                (UINT16_T)(p_event->ble_event.conn_param.conn.conn_sup_timeout*10) );
        } break;

        case TAL_BLE_EVT_CONN_RSSI: {
            TAL_PR_INFO("TAL_BLE_EVT_CONN_RSSI");
        } break;

        case TAL_BLE_EVT_MTU_REQUEST: {
            TAL_PR_INFO("mtu request, mtu is set to 0x%X(%d)", p_event->ble_event.exchange_mtu.mtu, p_event->ble_event.exchange_mtu.mtu);
        } break;

        case TAL_BLE_EVT_MTU_RSP: {
            TAL_PR_INFO("mtu rsp, mtu is set to 0x%X(%d)", p_event->ble_event.exchange_mtu.mtu, p_event->ble_event.exchange_mtu.mtu);
#if (TUYA_BLE_CENTRAL_ENABLE)
            tbl_blec_evt_ctrl_mtu_exchange_rsp(p_event->ble_event.exchange_mtu.conn_handle, p_event->ble_event.exchange_mtu.mtu);
#endif
        } break;

        case TAL_BLE_EVT_NOTIFY_TX: {
//            TAL_PR_INFO("TAL_BLE_EVT_NOTIFY_TX");
        } break;

        case TAL_BLE_EVT_NOTIFY_RX: {
#if (TUYA_BLE_CENTRAL_ENABLE)
            tbl_blec_evt_ctrl_gatt_receive_data(p_event->ble_event.data_report.peer.conn_handle, \
                                p_event->ble_event.data_report.report.p_data, \
                                p_event->ble_event.data_report.report.len);
#endif
        } break;

        case TAL_BLE_EVT_WRITE_REQ: {
#if(TUYA_BLE_MAX_CONNECTIONS > 1)
            tuya_ble_multi_link_gatt_receive_data(p_event->ble_event.data_report.peer.conn_handle,\
                    p_event->ble_event.data_report.report.p_data, \
                    p_event->ble_event.data_report.report.len);
#else
            tuya_ble_gatt_receive_data(p_event->ble_event.data_report.report.p_data, p_event->ble_event.data_report.report.len);
#endif
//            TAL_BLE_DATA_T tal_data = {0};
//            tal_data.len = p_event->ble_event.data_report.report.len;
//            tal_data.p_data = p_event->ble_event.data_report.report.p_data;
//            tal_ble_server_common_send(&tal_data);
//            TAL_PR_HEXDUMP_INFO("RX", p_event->ble_event.data_report.report.p_data, p_event->ble_event.data_report.report.len);
        } break;

        case TAL_BLE_EVT_READ_RX: {
            TAL_PR_INFO("TAL_BLE_EVT_READ_RX");
        } break;

        default: {
        } break;
    }

#if defined(TUYA_SDK_TEST) && (TUYA_SDK_TEST == 1)
    tal_sdk_test_ble_evt_callback(p_event);
#endif
}

#if defined(ENABLE_LOG) && (ENABLE_LOG == 1)

STATIC VOID_T tuya_log_output_cb(IN CONST CHAR_T *str)
{
    VOID_T tkl_system_log_output(CONST UINT8_T *buf, UINT32_T size);
    tkl_system_log_output((VOID_T*)str, strlen((VOID_T*)str));
}

#endif

VOID_T tuya_uart_irq_rx_cb(TUYA_UART_NUM_E port_id, VOID_T *buff, UINT16_T len)
{
    if (port_id == TUYA_UART_NUM_0) {
        tuya_ble_common_uart_receive_data(buff, len);

#if (configPDL_SIMULATOR_ENABLE)
        #if defined(TUYA_BLE_FEATURE_PRODUCT_TEST_ENABLE) && (TUYA_BLE_FEATURE_PRODUCT_TEST_ENABLE == 1)
        if (tuya_ble_internal_production_test_with_ble_flag_get() == 0) {
            tfm_lock_simulator_receive_uart_data(buff, len);
        }
        #endif
#endif
    } else {
#if defined(TUYA_SDK_TEST) && (TUYA_SDK_TEST == 1)
        test_cmd_send(TEST_ID_GET(TEST_GID_UART, TEST_CID_RX_UART_PORT), (VOID_T*)&port_id, SIZEOF(UINT32_T));
        test_cmd_send(TEST_ID_GET(TEST_GID_UART, TEST_CID_RX_UART_DATA), buff, len);
#endif
    }
}

#if defined(TUYA_SDK_TEST) && (TUYA_SDK_TEST == 1)

STATIC VOID_T tuya_pre_sleep_cb(VOID_T)
{
}

STATIC VOID_T tuya_post_wakeup_cb(VOID_T)
{
}

VOID_T tuya_ble_bulkdata_info_cb(TUYA_BLE_BULKDATA_INFO_T* info)
{
//    info->total_length = 0;
//    info->total_crc32 = 0;
    info->block_length = TUYA_BLE_BULKDATA_BLOCK_SIZE;
}

VOID_T tuya_ble_bulkdata_report_cb(UINT8_T* p_block_buf, UINT32_T block_length, UINT32_T block_number)
{
    UINT32_T read_addr = BOARD_FLASH_SDK_TEST_START_ADDR + block_number*TUYA_BLE_BULKDATA_BLOCK_SIZE;
    tuya_ble_nv_read(read_addr, p_block_buf, block_length);
}

#endif

OPERATE_RET app_config_info_set(VOID_T)
{
    tal_common_info_t tal_common_info   = {0};
    tal_common_info.p_firmware_name     = (UINT8_T*)FIRMWARE_NAME;
    tal_common_info.p_firmware_version  = (UINT8_T*)FIRMWARE_VERSION;
    tal_common_info.firmware_version    = FIRMWARE_VERSION_HEX;
    tal_common_info.p_hardware_version  = (UINT8_T*)HARDWARE_VERSION;
    tal_common_info.hardware_version    = HARDWARE_VERSION_HEX;
    tal_common_info.p_sdk_version       = (UINT8_T*)"0.2.0";
    tal_common_info.p_kernel_version    = (UINT8_T*)"0.0.1";
    return tal_common_info_init(&tal_common_info);
}

OPERATE_RET tuya_init_first(VOID_T)
{
#if defined(TUYA_SDK_TEST) && (TUYA_SDK_TEST == 1)
    TUYA_GPIO_BASE_CFG_T gpio_cfg = {
        .mode = TUYA_GPIO_PUSH_PULL,
        .direct = TUYA_GPIO_OUTPUT,
        .level = TUYA_GPIO_LEVEL_LOW,
    };
    tal_gpio_init(BOARD_POWER_ON_PIN, &gpio_cfg);
    tal_gpio_write(BOARD_POWER_ON_PIN, TUYA_GPIO_LEVEL_HIGH);
#endif

    extern VOID_T tuya_memory_init(VOID_T);
    tuya_memory_init();

    app_config_info_set();

    tal_rtc_init();

    return OPRT_OK;
}

OPERATE_RET tuya_init_second(VOID_T)
{
#if defined(ENABLE_LOG) && (ENABLE_LOG == 1)
    tal_log_create_manage_and_init(TAL_LOG_LEVEL_DEBUG, 1024, tuya_log_output_cb);
#endif

    tal_sw_timer_init();

#if (!TUYA_BLE_CENTRAL_ENABLE)
    tal_ble_bt_init(TAL_BLE_ROLE_PERIPERAL, tuya_ble_evt_callback);
#else
    tal_ble_bt_init(TAL_BLE_ROLE_PERIPERAL|TAL_BLE_ROLE_CENTRAL, tuya_ble_evt_callback);
#endif

    return OPRT_OK;
}

OPERATE_RET tuya_init_third(VOID_T)
{
#if defined(TUYA_SDK_TEST) && (TUYA_SDK_TEST == 1)
    app_key_init();

    TUYA_WAKEUP_SOURCE_BASE_CFG_T wakeup_cfg = {
        .source = TUYA_WAKEUP_SOURCE_GPIO,
        .wakeup_para.gpio_param.gpio_num = BOARD_KEY_PIN,
        .wakeup_para.gpio_param.level = TUYA_GPIO_LEVEL_LOW,
    };
    tkl_wakeup_source_set(&wakeup_cfg);

    TUYA_IIC_BASE_CFG_T iic_cfg = {
        .role = TUYA_IIC_MODE_MASTER,
        .speed = TUYA_IIC_BUS_SPEED_400K,
        .addr_width = TUYA_IIC_ADDRESS_7BIT,
    };
    tal_i2c_init(TUYA_I2C_NUM_0, &iic_cfg);
#endif

    return OPRT_OK;
}

STATIC OPERATE_RET tuya_app_init(VOID_T)
{
    TUYA_WDOG_BASE_CFG_T wdog_cfg = {
        .interval_ms = 4000,
    };

    TAL_BLE_ADV_PARAMS_T adv_param = {
        .adv_interval_min = TY_ADV_INTERVAL*8/5,
        .adv_interval_max = TY_ADV_INTERVAL*8/5,
        .adv_type = TAL_BLE_ADV_TYPE_CS_UNDIR,
    };

    // application init
    tuya_smartlock_device_driver_init();
    tuya_smartlock_business_logic_init();

#if (configUSE_BLE_MODULE)
    tal_ble_advertising_start(&adv_param);
    tbl_lock_ble_stack_ready_handler();
#endif

#if (TUYA_BLE_CENTRAL_ENABLE)
    blec_oprt_timeout_period_t oprt_period = {
        .scan_timeout_period            = 8000, //!< scan timeout
        .gap_connect_timeout_period     = 8000, //!< gap connect timeout
        .session_timeout_period         = 8000, //!< session communicate timeout
    };

    tbl_lock_fitting_blec_app_init(&oprt_period);
#endif

#if (configUSE_M2M_MODULE)
    tdl_m2m_ctrl_ops.init();

    tuya_m2m_protocol_init();
    if (tdl_m2m_ctrl_ops.gpio.get_insert_detect_pin_stu() == TRUE && \
        tuya_m2m_current_para.sys_settings.binding_flag == TRUE && \
        tuya_m2m_current_para.sys_settings.already_ota_stu == TRUE) {

        TAL_PR_INFO("detect m2m insert and binding, request connect wifi to sync basic info");
        tuya_m2m_hold_conn_request(TUYA_M2M_CONNECT_TIMEOUT_PERIOD);    // pwr on for ota check

        tuya_m2m_current_para.sys_settings.already_ota_stu = FALSE;
        tuya_m2m_storage_write_sys_settings();

    }
#endif

#if (configSUPORT_SLEEP_MODE)
    lp_mgr_param_t lp_mgr_param = {
        .enter_sleep_default_period = ENTER_SLEEP_DEFAULT_PERIOD,
        .not_allowed_wait_period    = 3000,
        #if (FEED_WDT_DURING_SLEEP_MODE)
        .need_sleep_mode_feed_wdt   = TRUE,
        .feed_wdt_period            = FEED_WDT_DURATION,
        #else
        .need_sleep_mode_feed_wdt   = FALSE,
        .feed_wdt_period            = 0,
        #endif
    };

    dev_lp_mgr_ops.init(&lp_mgr_param);
    dev_lp_mgr_ops.set_enter_sleep_ticks(lp_mgr_param.enter_sleep_default_period);

    if (lp_mgr_param.need_sleep_mode_feed_wdt) {
        wdog_cfg.interval_ms = lp_mgr_param.feed_wdt_period + 2000;
    }
#endif

    // start watchdog
    tal_watchdog_start(&wdog_cfg);

    return OPRT_OK;
}

OPERATE_RET tuya_init_last(VOID_T)
{
    tal_uart_init(TUYA_UART_NUM_0, &tal_uart_cfg);
    tal_uart_rx_reg_irq_cb(TUYA_UART_NUM_0, tuya_uart_irq_rx_cb);

    tuya_ble_protocol_init();

#if defined(TUYA_SDK_TEST) && (TUYA_SDK_TEST == 1)
    tal_sdk_test_init();
#endif

    // application init
    tuya_app_init();

#if defined(TUYA_SDK_TEST) && (TUYA_SDK_TEST == 1)
    if (tal_oled_init() == OPRT_OK) {
        tal_oled_show_string(12, 1, (VOID_T*)"TuyaOS Demo", 16);
    }

    tal_cpu_sleep_callback_register(&tal_sleep_cb);

    tuya_ble_bulkdata_cb.info_cb = tuya_ble_bulkdata_info_cb;
    tuya_ble_bulkdata_cb.report_cb = tuya_ble_bulkdata_report_cb;
    tuya_ble_bulk_data_init(&tuya_ble_external_param, &tuya_ble_bulkdata_cb);

#if defined(APP_PRODUCT_TEST) && (APP_PRODUCT_TEST == 1)
    app_product_test_init();
#endif // APP_PRODUCT_TEST
#endif

    return OPRT_OK;
}

OPERATE_RET tuya_main_loop(VOID_T)
{
#if !TUYA_BLE_USE_OS
    tuya_ble_main_tasks_exec();
#endif

    tal_watchdog_refresh();

    return (tuya_ble_sleep_allowed_check() == TRUE);
}

UINT16_T tuya_app_get_conn_handle(VOID_T)
{
    return tal_app_server_conn_handle;
}

