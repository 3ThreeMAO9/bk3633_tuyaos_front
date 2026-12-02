/**
 * @file tbl_lock_dp_report.c
 * @brief This is tbl_lock_dp_report file
 * @version 1.0
 * @date 2021-09-10
 *
 * @copyright Copyright 2021-2023 Tuya Inc. All Rights Reserved.
 *
 */

#include "tuya_smartlock_config.h"
#include "tdl_lock_port.h"
#include "tbl_lock_include.h"
#if (configUSE_M2M_MODULE)
#include "tuya_m2m_basic_api.h"
#include "tuya_m2m_config.h"
#include "tuya_m2m_conn_mgr.h"
#endif

#if (!SPLIT_CTRL_ROLE_AS_COPROCESSOR)

/***********************************************************************
 ********************* constant ( macro and enum ) *********************
 **********************************************************************/
#define DP_DATA_OFFSET      4

/***********************************************************************
 ********************* struct ******************************************
 **********************************************************************/


/***********************************************************************
 ********************* variable ****************************************
 **********************************************************************/
STATIC volatile UINT32_T dp_report_sn = 0;

#if (configSUPPORT_REQUEST_BLE_GW_CONNECT && configUSE_M2M_MODULE)
STATIC UINT8_T request_gw_connect_retry_cnt = 0;
#endif

/***********************************************************************
 ********************* function ****************************************
 **********************************************************************/
STATIC UINT8_T get_current_active_channel(VOID_T)
{
    UINT8_T active_channel = OTHERS_CHANNEL;

#if (TUYA_BLE_MAX_CONNECTIONS > 1)
    for (UINT8_T conn_idx=0; conn_idx<TUYA_BLE_MAX_CONNECTIONS; conn_idx++) {
        if (tuya_ble_multi_link_connect_status_get(conn_idx) == BONDING_CONN) {
            active_channel = BLE_CHANNEL;
            break;
        }
    }
#else
    // Default Data Reporting Priority: Bluetooth Direct Connection > Wi-Fi > Bluetooth Gateway
    if ((tuya_ble_connect_status_get() == BONDING_CONN) && (GATEWAY != tuya_ble_connect_source_type_get())) {
        active_channel = BLE_CHANNEL;
#if (configUSE_M2M_MODULE)
    } else if (tuya_m2m_connect_with_cloud_status_get()) {
        active_channel = M2M_CHANNEL;
#endif
    } else if ((tuya_ble_connect_status_get() == BONDING_CONN) && (GATEWAY == tuya_ble_connect_source_type_get())) {
        active_channel = BLE_CHANNEL;
    }
#endif

//    tbl_lock_log_info("upload active channel->[%d (1-ble 2-m2m)]", active_channel);
    return active_channel;
}

#if (configSUPPORT_REQUEST_BLE_GW_CONNECT && configUSE_M2M_MODULE)

OPERATE_RET tbl_lock_release_requst_ble_gw_connect_limit(VOID_T)
{
    request_gw_connect_retry_cnt = 0;
    return OPRT_OK;
}

#endif

OPERATE_RET tbl_lock_request_connect_cloud_pending(VOID_T)
{
    //request cloud connect priority: gw > wifi,
    //but if there are requesting wifi connect already, do not request gw connect

// #if (configUSE_M2M_MODULE)
#if (configUSE_M2M_MODULE && !TUYA_M2M_SUPPORT_MATTER)
    if (TRUE == tuya_m2m_get_request_conn_state()) {
        tuya_m2m_hold_conn_request(TUYA_M2M_CONNECT_TIMEOUT_PERIOD);
        tbl_lock_log_info("request connect cloud pending: M2M, because has already request m2m");
        return OPRT_OK;
    }

#if (configSUPPORT_REQUEST_BLE_GW_CONNECT)
    if (request_gw_connect_retry_cnt <= 3) {
        /* request ble gataway connect */
        if (tbl_lock_hold_ble_gw_conn_request(TUYA_BLE_APP_REQ_GW_CONN_TIMEOUT_PERIOD, TUYA_BLE_APP_REQ_GW_CONN_ADV_INTERVAL) == OPRT_OK) {
            request_gw_connect_retry_cnt++;
            tbl_lock_log_info("request connect cloud pending: GW, retry count: %d", request_gw_connect_retry_cnt);
            return OPRT_OK;
        }
    } else {
        tbl_lock_log_info("req gw conn continuously fails, not trying anymore");
    }
#endif

    if (FALSE != tuya_m2m_binding_status_get()) {
        tuya_m2m_hold_conn_request(TUYA_M2M_CONNECT_TIMEOUT_PERIOD);    /* request m2m connect cloud */
        tbl_lock_log_info("request connect cloud pending: M2M");
    }
#elif (configSUPPORT_REQUEST_BLE_GW_CONNECT)
    tbl_lock_hold_ble_gw_conn_request(TUYA_BLE_APP_REQ_GW_CONN_TIMEOUT_PERIOD, TUYA_BLE_APP_REQ_GW_CONN_ADV_INTERVAL);
#endif

    return OPRT_OK;
}

OPERATE_RET tbl_lock_dp_data_with_time_report(UINT8_T channel, UINT32_T timestamp, UINT8_T *p_data, UINT16_T len)
{
    OPERATE_RET ret = OPRT_COM_ERROR;

    if (channel == BLE_CHANNEL) {
#if (configUSE_BLE_MODULE)
        UINT8_T ts[4] = {0};

        ts[0] = (uint8_t)(timestamp >> 24);
        ts[1] = (uint8_t)(timestamp >> 16);
        ts[2] = (uint8_t)(timestamp >> 8);
        ts[3] = (uint8_t)(timestamp);

        tuya_ble_dp_data_with_time_send(dp_report_sn++, DP_SEND_FOR_CLOUD_PANEL, DP_TIME_TYPE_UNIX_TIMESTAMP, ts, p_data, len);

        tbl_lock_log_info("ble dp with time report, timestamp->[%d] id->[%d] tp->[%d]", timestamp, p_data[0], p_data[1]);
        tbl_lock_log_hexdump_info("dp_data", &p_data[DP_DATA_OFFSET], len-DP_DATA_OFFSET);

        ret = OPRT_OK;
#endif
    } else if (channel == M2M_CHANNEL) {
#if (configUSE_M2M_MODULE)
        timestamp_info_t ts;
        tuya_m2m_status_t result;
#if (M2M_BLE_MODULE || TUYA_M2M_SUPPORT_MATTER)
        ts.type = UNIX_TIMESTAMP;
        ts.timestamp = timestamp;
#else
        ts.type = LOCAL_TIMESTAMP;
        ts.timestamp = (timestamp + tysl_app_mgt_data.timezone*36);
#endif

        result = tuya_m2m_dp_data_with_time_report(ts, p_data, len);
        // tbl_lock_log_hexdump_info("tuya_m2m_dp_data_with_time_report", p_data, len);
        if (result == TUYA_M2M_SUCCESS)
            ret = OPRT_OK;
        else {
            global_err_log_info("tuya_m2m_dp_data_with_time_report fail:%d", result);
        }
#endif

        //!< Matter solution, the data sent will be printed in the dp engine. tbl_dp_engine_convert_dp_record_2_matter
        #if (!TUYA_M2M_SUPPORT_MATTER)
        tbl_lock_log_info("m2m dp with time report, timestamp->[%d], id->[%d] tp->[%d]", timestamp, p_data[0], p_data[1]);
        tbl_lock_log_hexdump_info("dp_data", &p_data[DP_DATA_OFFSET], len-DP_DATA_OFFSET);
        #endif
    } else {
        ret = OPRT_NOT_SUPPORTED;
        tbl_lock_log_info("dp report, unknow channel->[%d]", channel);
    }

    return ret;
}

OPERATE_RET tbl_lock_dp_data_combine_report(UINT8_T channel, UINT8_T dps_report_type, UINT8_T *p_data, UINT16_T len)
{
    OPERATE_RET ret = OPRT_COM_ERROR;

    if (channel == BLE_CHANNEL) {
#if (configUSE_BLE_MODULE)
        tuya_ble_dp_data_send(dp_report_sn++, (tuya_ble_dp_data_send_type_t)dps_report_type, DP_SEND_FOR_CLOUD_PANEL, DP_SEND_WITH_RESPONSE, p_data, len);

        tbl_lock_log_hexdump_info("combine dps report", p_data, len);
        ret = OPRT_OK;
#endif
    } else if (channel == M2M_CHANNEL) {
#if (configUSE_M2M_MODULE)
        tuya_m2m_status_t result = tuya_m2m_dp_data_report(p_data, len);

        global_err_log_info("m2m dp report result->[%d]", result);
        tbl_lock_log_hexdump_info("combine dps report", p_data, len);
#endif

        ret = OPRT_OK;
    } else {
        ret = OPRT_NOT_SUPPORTED;
        tbl_lock_log_info("dp report, unknow channel->[%d]", channel);
    }

    return ret;
}

#if (TUYA_BLE_MAX_CONNECTIONS > 1)
OPERATE_RET tbl_lock_dp_object_report_appoint_connidx(UINT8_T conn_idx, UINT8_T dp_id, UINT8_T dp_type, UINT8_T *dp_data, UINT16_T dp_dlen)
{
    OPERATE_RET ret = OPRT_COM_ERROR;
    UINT8_T channel;

    UINT8_T *pdata = (UINT8_T *)tal_malloc(dp_dlen+4);
    TUYA_LOCK_CHECK_NULL_RETURN(pdata, OPRT_MALLOC_FAILED);

    pdata[0] = dp_id;
    pdata[1] = dp_type;
    pdata[2] = (uint8_t)(dp_dlen >> 8);
    pdata[3] = (uint8_t)(dp_dlen);
    if (dp_data != NULL && dp_dlen) {
        memcpy(&pdata[4], dp_data, dp_dlen);
    }

    channel = get_current_active_channel();

    if (channel == BLE_CHANNEL) {
#if (configUSE_BLE_MODULE)
        tuya_ble_multi_link_dp_data_send(dp_report_sn++, DP_SEND_TYPE_ACTIVE, DP_SEND_FOR_CLOUD_PANEL, DP_SEND_WITH_RESPONSE, pdata, (dp_dlen+4), conn_idx);

        tbl_lock_log_info("ble dp data report, conn_idx->[%d], id->[%d] tp->[%d]", conn_idx, pdata[0], pdata[1]);
        tbl_lock_log_hexdump_info("dp_data", &pdata[DP_DATA_OFFSET], dp_dlen);

        ret = OPRT_OK;
#endif
    } else if (channel == M2M_CHANNEL) {
#if (configUSE_M2M_MODULE)
        if (tuya_m2m_dp_data_report(pdata, dp_dlen+4) == TUYA_M2M_SUCCESS)
             ret = OPRT_OK;

        tbl_lock_log_info("m2m dp data report, id->[%d] tp->[%d]", pdata[0], pdata[1]);
        tbl_lock_log_hexdump_info("dp_data", &pdata[DP_DATA_OFFSET], dp_dlen);
#endif
    } else {
        ret = OPRT_NOT_SUPPORTED;
    }

    tal_free(pdata);
    return ret;
}
#endif

OPERATE_RET tbl_lock_dp_object_report(UINT8_T dp_id, UINT8_T dp_type, UINT8_T *dp_data, UINT16_T dp_dlen)
{
    OPERATE_RET ret = OPRT_COM_ERROR;
    UINT8_T channel;

    UINT8_T *pdata = (UINT8_T *)tal_malloc(dp_dlen+4);
    TUYA_LOCK_CHECK_NULL_RETURN(pdata, OPRT_MALLOC_FAILED);

    pdata[0] = dp_id;
    pdata[1] = dp_type;
    pdata[2] = (uint8_t)(dp_dlen >> 8);
    pdata[3] = (uint8_t)(dp_dlen);
    if (dp_data != NULL && dp_dlen) {
        memcpy(&pdata[4], dp_data, dp_dlen);
    }

    channel = get_current_active_channel();

    if (channel == BLE_CHANNEL) {
#if (configUSE_BLE_MODULE)
        tuya_ble_dp_data_send(dp_report_sn++, DP_SEND_TYPE_ACTIVE, DP_SEND_FOR_CLOUD_PANEL, DP_SEND_WITH_RESPONSE, pdata, (dp_dlen+4));
        tbl_lock_log_info("ble dp data report, id->[%d] tp->[%d]", pdata[0], pdata[1]);
        tbl_lock_log_hexdump_info("dp_data", &pdata[DP_DATA_OFFSET], dp_dlen);

        ret = OPRT_OK;
#endif
    } else if (channel == M2M_CHANNEL) {
#if (configUSE_M2M_MODULE)
        if (tuya_m2m_dp_data_report(pdata, dp_dlen+4) == TUYA_M2M_SUCCESS)
             ret = OPRT_OK;

        //!< Matter solution, the data sent will be printed in the dp engine. tbl_dp_engine_convert_dp_data_2_matter
        #if (!TUYA_M2M_SUPPORT_MATTER)
        tbl_lock_log_info("m2m dp data report, id->[%d] tp->[%d]", pdata[0], pdata[1]);
        tbl_lock_log_hexdump_info("dp_data", &pdata[DP_DATA_OFFSET], dp_dlen);
        #endif
#endif
    } else {
        ret = OPRT_NOT_SUPPORTED;
    }

    tal_free(pdata);
    return ret;
}

OPERATE_RET tbl_lock_dp_object_report_appoint_channel(UINT8_T channel, UINT8_T dp_id, UINT8_T dp_type, UINT8_T *dp_data, UINT16_T dp_dlen)
{
    OPERATE_RET ret = OPRT_COM_ERROR;

    if (channel != BLE_CHANNEL && \
        channel != M2M_CHANNEL) {
        tbl_lock_log_info("dp object report appoint channel param err");
        return OPRT_NOT_SUPPORTED;
    }

    UINT8_T *pdata = (UINT8_T *)tal_malloc(dp_dlen+4);
    TUYA_LOCK_CHECK_NULL_RETURN(pdata, OPRT_MALLOC_FAILED);

    pdata[0] = dp_id;
    pdata[1] = dp_type;
    pdata[2] = (uint8_t)(dp_dlen >> 8);
    pdata[3] = (uint8_t)(dp_dlen);
    if (dp_data != NULL && dp_dlen) {
        memcpy(&pdata[4], dp_data, dp_dlen);
    }

    if (channel == BLE_CHANNEL) {
#if (configUSE_BLE_MODULE)

        tuya_ble_dp_data_send(dp_report_sn++, DP_SEND_TYPE_ACTIVE, DP_SEND_FOR_CLOUD_PANEL, DP_SEND_WITH_RESPONSE, pdata, (dp_dlen+4));

        tbl_lock_log_info("ble channel dp report, id->[%d] tp->[%d]", pdata[0], pdata[1]);
        tbl_lock_log_hexdump_info("dp_data", &pdata[DP_DATA_OFFSET], dp_dlen);
        ret = OPRT_OK;
#endif
    } else if (channel == M2M_CHANNEL) {
#if (configUSE_M2M_MODULE)
        if (tuya_m2m_dp_data_report(pdata, dp_dlen+4) == TUYA_M2M_SUCCESS)
             ret = OPRT_OK;

        tbl_lock_log_info("m2m channel dp report, id->[%d] tp->[%d], ret->[%d]", pdata[0], pdata[1], ret);
        tbl_lock_log_hexdump_info("dp_data", &pdata[DP_DATA_OFFSET], dp_dlen);
#endif
    }

    tal_free(pdata);
    return ret;
}

OPERATE_RET tbl_lock_dp_object_report_appoint_ble_panel(UINT8_T dp_id, UINT8_T dp_type, UINT8_T *dp_data, UINT16_T dp_dlen)
{
    OPERATE_RET ret = OPRT_COM_ERROR;

    UINT8_T *pdata = (UINT8_T *)tal_malloc(dp_dlen+4);
    TUYA_LOCK_CHECK_NULL_RETURN(pdata, OPRT_MALLOC_FAILED);

#if (configUSE_BLE_MODULE)
    pdata[0] = dp_id;
    pdata[1] = dp_type;
    pdata[2] = (uint8_t)(dp_dlen >> 8);
    pdata[3] = (uint8_t)(dp_dlen);
    if (dp_data != NULL && dp_dlen) {
        memcpy(&pdata[4], dp_data, dp_dlen);
    }

    tuya_ble_dp_data_send(dp_report_sn++, DP_SEND_TYPE_ACTIVE, DP_SEND_FOR_PANEL, DP_SEND_WITH_RESPONSE, pdata, (dp_dlen+4));

    tbl_lock_log_info("ble channel appoint ble panel dp report, id->[%d] tp->[%d]", pdata[0], pdata[1]);
    tbl_lock_log_hexdump_info("dp_data", &pdata[DP_DATA_OFFSET], dp_dlen);
    ret = OPRT_OK;
#endif

    tal_free(pdata);
    return ret;
}

OPERATE_RET tbl_lock_dp_object_force_report(BOOL_T is_force, UINT8_T dp_id, UINT8_T dp_type, UINT8_T *dp_data, UINT16_T dp_dlen)
{
    if (tysl_app_mgt_data.lock_stu.bits1.lock_factory_stu) {
        tbl_lock_log_info("dp object force report, but lock factory stu");
        return OPRT_COM_ERROR;
    }

    if (!tysl_app_mgt_data.lock_stu.bits1.lock_binding_stu) {
        tbl_lock_log_info("dp object force report, but lock is not binding");
        return OPRT_COM_ERROR;
    }

    INT32_T report_stu = tbl_lock_dp_object_report(dp_id, dp_type, dp_data, dp_dlen);
    if (is_force && (report_stu == OPRT_NOT_SUPPORTED)) {
        tbl_lock_request_connect_cloud_pending();
        tbl_lock_log_info("dp object force report request connect cloud");
    }

    return OPRT_OK;
}

TUYA_WEAK_ATTRIBUTE OPERATE_RET tbl_lock_sync_dps_status_handler(UINT8_T channel, UINT16_T dp_nums, VOID_T *dpid_combine)
{
    (VOID_T)(channel);
    (VOID_T)(dp_nums);
    (VOID_T)(dpid_combine);

    return OPRT_OK;
}

#else // SPLIT_CTRL_ROLE_AS_COPROCESSOR

OPERATE_RET tbl_lock_dp_data_with_time_report(UINT8_T channel, UINT32_T timestamp, UINT8_T *p_data, UINT16_T len)
{
    return OPRT_NOT_SUPPORTED;
}

OPERATE_RET tbl_lock_dp_data_combine_report(UINT8_T channel, UINT8_T dps_report_type, UINT8_T *p_data, UINT16_T len)
{
    return OPRT_NOT_SUPPORTED;
}

OPERATE_RET tbl_lock_dp_object_report(UINT8_T dp_id, UINT8_T dp_type, UINT8_T *dp_data, UINT16_T dp_dlen)
{
    return OPRT_NOT_SUPPORTED;
}

OPERATE_RET tbl_lock_dp_object_report_appoint_ble_panel(UINT8_T dp_id, UINT8_T dp_type, UINT8_T *dp_data, UINT16_T dp_dlen)
{
    return OPRT_NOT_SUPPORTED;
}

OPERATE_RET tbl_lock_dp_object_report_appoint_channel(UINT8_T channel, UINT8_T dp_id, UINT8_T dp_type, UINT8_T *dp_data, UINT16_T dp_dlen)
{
    return OPRT_NOT_SUPPORTED;
}

OPERATE_RET tbl_lock_dp_object_force_report(BOOL_T is_force, UINT8_T dp_id, UINT8_T dp_type, UINT8_T *dp_data, UINT16_T dp_dlen)
{
    return OPRT_NOT_SUPPORTED;
}

TUYA_WEAK_ATTRIBUTE OPERATE_RET tbl_lock_sync_dps_status_handler(UINT8_T channel, UINT16_T dp_nums, VOID_T *dpid_combine)
{
    (VOID_T)(channel);
    (VOID_T)(dp_nums);
    (VOID_T)(dpid_combine);

    return OPRT_NOT_SUPPORTED;
}

OPERATE_RET tbl_lock_release_requst_ble_gw_connect_limit(VOID_T)
{
    return OPRT_NOT_SUPPORTED;
}

OPERATE_RET tbl_lock_request_connect_cloud_pending(VOID_T)
{
    return OPRT_NOT_SUPPORTED;
}

#endif // #if (!SPLIT_CTRL_ROLE_AS_COPROCESSOR)

