/**
 * @file tbl_lock_record_mgr.c
 * @brief This is tbl_lock_record_mgr file
 * @version 1.0
 * @date 2021-09-10
 *
 * @copyright Copyright 2021-2023 Tuya Inc. All Rights Reserved.
 *
 */

#include "tbl_lock_record_mgr.h"
#if (configUSE_BLE_MODULE && !DEV_ROLE_AS_FITTING)
#include "tbl_lock_ble_parts.h"
#endif
#include "tdl_lock_port.h"
#include "tbl_lock_include.h"
#include <string.h>
#include <stdio.h>
#if (configUSE_M2M_MODULE)
#include "tuya_m2m_basic_api.h"
#include "tuya_m2m_config.h"
#include "tuya_m2m_protocol.h"
#endif

/***********************************************************************
 ********************* constant ( macro and enum ) *********************
 **********************************************************************/


/***********************************************************************
 ********************* struct ******************************************
 **********************************************************************/
#if (configUSE_M2M_MODULE)
typedef struct {
    ENUM_OFFLINE_PWD_TYPE offline_pwd_type;
    UINT8_T dp_id;
} offline_dp_mapping_table_t;
#endif

/***********************************************************************
 ********************* variable ****************************************
 **********************************************************************/
#if (configUSE_M2M_MODULE)
/*
 * offline password record with dp relationship mapping table
 */
CONST offline_dp_mapping_table_t unlock_record_with_dp_mapping_table[] = {
    {OFFLINE_TYPE_OPENLOCK,     TUYA_DP_RECORD_OFFLINE_PWD_LOCK_OPENED},
    {OFFLINE_TYPE_CLEAR_ONE,    TUYA_DP_RECORD_OFFLINE_PWD_CLEAR_ONE},
    {OFFLINE_TYPE_CLEAR_ALL,    TUYA_DP_RECORD_OFFLINE_PWD_CLEAR_ALL},
};
#endif

STATIC storage_record_hdr_type record_hdr;
STATIC record_transmit_info_type record_transmit_info;

CONST auth_type_with_record_dpid_mapping_table_t mapping_table[] = {
    {AUTHENTICATION_TYPE_NONE,                  0},
    {AUTHENTICATION_TYPE_PWD,                   TUYA_DP_RECORD_COMMON_PWD_LOCK_OPENED},
    {AUTHENTICATION_TYPE_NFC,                   TUYA_DP_RECORD_NFC_LOCK_OPENED},
    {AUTHENTICATION_TYPE_FP,                    TUYA_DP_RECORD_FP_LOCK_OPENED},

#if (configUSE_BLE_MODULE || M2M_BLE_MODULE || M2M_MATTER_OVER_THREAD_MODULE)
    {AUTHENTICATION_TYPE_BLE,                   TUYA_DP_RECORD_BLE_OPEN_LOCK},
#else
    {AUTHENTICATION_TYPE_BLE,                   0},
#endif
    {AUTHENTICATION_TYPE_APP_REMOTE,            TUYA_DP_RECORD_APP_REMOTE_LOCK_OPENED},

#if (configUSE_BLE_MODULE || M2M_BLE_MODULE || M2M_MATTER_OVER_THREAD_MODULE)
    {AUTHENTICATION_TYPE_AUDIO_REMOTE,          TUYA_DP_RECORD_AUDIO_REMOTE_LOCK_OPENED},
#else
    {AUTHENTICATION_TYPE_AUDIO_REMOTE,          TUYA_DP_RECORD_APP_REMOTE_LOCK_OPENED},
#endif
    {AUTHENTICATION_TYPE_DYNAMIC_PWD,           TUYA_DP_RECORD_DYNAMIC_PWD_LOCK_OPENED},
    {AUTHENTICATION_TYPE_OFFLINE_PWD,           TUYA_DP_RECORD_OFFLINE_PWD_LOCK_OPENED},
    {AUTHENTICATION_TYPE_OFFLINE_PWD_CLEAR_ONE, TUYA_DP_RECORD_OFFLINE_PWD_CLEAR_ONE},
    {AUTHENTICATION_TYPE_OFFLINE_PWD_CLEAR_ALL, TUYA_DP_RECORD_OFFLINE_PWD_CLEAR_ALL},
    {AUTHENTICATION_TYPE_TEMPORARY_PWD,         TUYA_DP_RECORD_TEMPORARY_PWD_LOCK_OPENED},
    {AUTHENTICATION_TYPE_MECHANICAL_KEY,        TUYA_DP_RECORD_MECHANICAL_KEY_LOCK_OPENED},
    {AUTHENTICATION_TYPE_COMBINE,               TUYA_DP_RECORD_COMBINE_AUTH_LOCK_OPENED},

    {AUTHENTICATION_TYPE_FACEID,                TUYA_DP_RECORD_FACEID_LOCK_OPENED},
    {AUTHENTICATION_TYPE_IRIS,                  TUYA_DP_RECORD_IRIS_LOCK_OPENED},
    {AUTHENTICATION_TYPE_PALM_VEIN,             TUYA_DP_RECORD_PALM_VEIN_LOCK_OPENED},
    {AUTHENTICATION_TYPE_FINGER_VEIN,           TUYA_DP_RECORD_FINGER_VEIN_LOCK_OPENED},
    {AUTHENTICATION_TYPE_INSIDE_HANDLE,         TUYA_DP_RECORD_LOCK_OPENED_INSIDE},
    {AUTHENTICATION_TYPE_BLE_NEAR_FIELD,        TUYA_DP_BLE_NEAR_FIELD_UNLOCK_RECORD},
    {AUTHENTICATION_TYPE_HOMEKIT,               0},
    {AUTHENTICATION_TYPE_WRC,                   0},
#if (DEV_ROLE_AS_FITTING)
    {AUTHENTICATION_TYPE_BTKEY,                 TUYA_DP_RECORD_BLUETOOTH_KEY_LOCK_OPENED},
#else
    {AUTHENTICATION_TYPE_BTKEY,                 0},
#endif

#if (configUSE_PHONEKEY_MODULE)
    {AUTHENTICATION_TYPE_PHONEKEY,              TUYA_DP_PHONEKEY_UNLOCK_RECORD},
#else
    {AUTHENTICATION_TYPE_PHONEKEY,              0},
#endif

    {AUTHENTICATION_TYPE_FACTORY,               0},
};

/***********************************************************************
 ********************* function ****************************************
 **********************************************************************/
STATIC VOID_T record_mgr_sched_event_post(record_sub_evt_t sub_event)
{
    smartlock_evt_param_t event;

    event.evt_class = SMARTLOCK_EVT_CLASS_RECORD;
    event.sub_evt = sub_event;
    tuya_smartlock_event_send(&event);
}

STATIC INT32_T storage_record(storage_record_type *record)
{
#if (configUSE_M2M_MODULE && TUYA_M2M_OTA_ENABLE && TUYA_M2M_SUPPORT_MATTER)
    if (M2M_OTA_STATUS_NONE != tuya_m2m_ota_get_status()) {
        //!< During write operations by the MSC, the Flash is locked, and the CPU cannot access it.
        // All operations that fetch instructions or read data from the Flash will be suspended.
        // This means that if your UART receive interrupt service routine, DMA descriptors,
        // or even parts of the interrupt vector table execute from the Flash, these operations will be
        // blocked during the Flash write. This could result in UART data not being processed in a timely manner, leading to data loss.
        tbl_lock_log_info("==> no record storage is performed during the upgrade process.");
        return 0;
    }
#endif

    /* OverWrite*/
    if (((record_hdr.info.wr_ptr + 1) % STORAGE_RECORD_QUEUE_MAXSIZE) == record_hdr.info.rd_ptr) {
        record_hdr.info.rd_ptr = (record_hdr.info.rd_ptr + 1) % STORAGE_RECORD_QUEUE_MAXSIZE;
    }

    UINT32_T addr = (SIZEOF(storage_record_type)*record_hdr.info.wr_ptr);
    tbl_lock_storage_write_record_data(addr, (UINT8_T *)record, SIZEOF(storage_record_type));

    record_hdr.info.wr_ptr = (record_hdr.info.wr_ptr + 1) % STORAGE_RECORD_QUEUE_MAXSIZE;
    tbl_lock_storage_write_record_hdr_data(0, (UINT8_T *)(&record_hdr), SIZEOF(storage_record_hdr_type));

    tbl_lock_log_info("wp->wr[%d] rp->[%d] seq->[%d]", record_hdr.info.wr_ptr, record_hdr.info.rd_ptr, record_hdr.info.record_seq);
    return 0;
}

STATIC INT32_T read_record(storage_record_type *record)
{
    if (record_hdr.info.rd_ptr == record_hdr.info.wr_ptr) {
        return -1;
    }

    UINT32_T addr = (SIZEOF(storage_record_type)*record_hdr.info.rd_ptr);
    tbl_lock_storage_read_record_data(addr, (UINT8_T *)record, SIZEOF(storage_record_type));
    return 0;
}

STATIC VOID_T modify_storage_record_hdr(VOID_T)
{
    tbl_lock_storage_write_record_hdr_data(0, (UINT8_T *)(&record_hdr), SIZEOF(storage_record_hdr_type));
}

/* pwd[1..9] 写入 9 位补零十进制, 等价 sprintf(&pwd[1], "%09d", pwd_val), 不引入 printf 库 */
STATIC VOID_T offline_pwd_fill_9digits(CHAR_T *pwd, UINT32_T pwd_val)
{
    UINT32_T v = pwd_val % 1000000000U;
    INT32_T i;

    for (i = 9; i >= 1; i--) {
        pwd[i] = (CHAR_T)('0' + (v % 10));
        v /= 10;
    }
}

STATIC OPERATE_RET general_offline_pwd_record_data(CHAR_T *raw_pwd_ascii, UINT8_T *record_data)
{
    UINT8_T key[16], iv[16];
    UINT8_T input[16], output[16];

    if (raw_pwd_ascii == NULL) {
        return OPRT_INVALID_PARM;
    }

    // iv. default 16bytes 0x00
    memset(iv, 0, 16);

    // key. '0000000000' + 6bytes loginkey
    memset(key, '0', SIZEOF(key));
    memcpy(&key[10], tuya_ble_current_para.sys_settings.login_key, LOGIN_KEY_LEN);

    // input. transfer to ascii '000000xxxxxxxxxx'
    memset(input, '0', SIZEOF(input));
    memcpy(&input[6], raw_pwd_ascii, 10);

    // aes128 cbc encrypt
    tuya_ble_aes128_cbc_encrypt(key, iv, input, 16, output);

    if (record_data != NULL) {
        memcpy(record_data, output, 16);
    }

    return OPRT_OK;
}

STATIC INT32_T transmit_record_pkt(UINT32_T dst_addr, VOID_T *p_data, UINT16_T size)
{
    (VOID_T) (size);
    (VOID_T) (dst_addr);
    UINT8_T channel = OTHERS_CHANNEL;
    UINT8_T *pdata = NULL;
    UINT16_T dp_object_len;

#if (configUSE_M2M_MODULE)
    channel = record_transmit_info.transmit_dst_addr;
#else
    channel = BLE_CHANNEL;
#endif

    storage_record_type *record = (storage_record_type *)(p_data);
    if (record->info.dp_id != TUYA_DP_RECORD_OFFLINE_PWD_LOCK_OPENED && \
        record->info.dp_id != TUYA_DP_RECORD_OFFLINE_PWD_CLEAR_ONE && \
        record->info.dp_id != TUYA_DP_RECORD_OFFLINE_PWD_CLEAR_ALL) {
        dp_object_len = (4 + record->info.dp_len);

        pdata = (UINT8_T *)tal_malloc(dp_object_len);
        TUYA_LOCK_CHECK_NULL_RETURN(pdata, -1);

        pdata[0] = record->info.dp_id;
        pdata[1] = record->info.dp_tp;
        pdata[2] = (UINT8_T)(record->info.dp_len >> 8);
        pdata[3] = (UINT8_T)(record->info.dp_len);
        memcpy(&pdata[4], record->info.dp_data, record->info.dp_len);
        tbl_lock_dp_data_with_time_report(channel, record->info.timestamp, pdata, dp_object_len);
//        tbl_lock_log_info("record final timestamp:%d", record->info.timestamp);
        tal_free(pdata);
    } else {
#if ( (configUSE_BLE_MODULE) || ((TUYA_M2M_SUPPORT_MATTER && MATTER_OVER_THREAD_WITH_BLE_DUAL_MODE)) )
        /* encrypt offline pwd */
        UINT8_T new_record[32] = {0};
        UINT8_T output[16];
        char pwd[16] = {'0'};

        //UINT32_T offline_pwd = *(UINT32_T *)record->info.dp_data;
        UINT32_T offline_pwd;   // Accessing unaligned memory addresses may cause a crash
        memcpy(&offline_pwd, record->info.dp_data, SIZEOF(UINT32_T));

        pwd[0] = record->info.user_id;
        offline_pwd_fill_9digits(pwd, offline_pwd);
        general_offline_pwd_record_data(pwd, output);

        new_record[0] = record->info.dp_id;
        new_record[1] = record->info.dp_tp;
        new_record[2] = 0;
        new_record[3] = 16;
        memcpy(&new_record[4], output, 16);
        return tbl_lock_dp_data_with_time_report(channel, record->info.timestamp, new_record, 20);
#endif
    }

    return 0;
}

STATIC VOID_T push_record_pending(storage_record_type *record)
{
    if (record_transmit_info.condition.bits1.transmit_occupy_stu) {
        /* Current transmit is being on, So we will storage this record into flash */
        tbl_lock_log_info("record, occupy[%d]", record_transmit_info.cur_rd_ptr);
        storage_record(record);
#if (TUYA_BLE_FEATURE_EXT_MODULE_ENABLE)    //priority: ble>wifi>gw
    } else if (record_transmit_info.condition.bits1.ble_connect_stu && tuya_ble_connect_source_type_get() != GATEWAY) {
        /* Bluetooth Online */
        record_transmit_info.need_storage = TRUE;
        record_transmit_info.transmit_dst_addr = BLE_CHANNEL;
        record_transmit_info.condition.bits1.transmit_occupy_stu = TRUE;
        memcpy(&record_transmit_info.record.info, record, SIZEOF(storage_record_type));

        tbl_lock_log_info("record, app ble online");
        record_mgr_sched_event_post(RECORD_SUB_EVT_TRANSMIT_RECORD);
    } else if (record_transmit_info.condition.bits1.major_connect_stu) {
        /* M2M Online */
        record_transmit_info.need_storage = TRUE;
        record_transmit_info.transmit_dst_addr = M2M_CHANNEL;
        //record_transmit_info.condition.bits1.transmit_occupy_stu = true;
        memcpy(&record_transmit_info.record.info, record, SIZEOF(storage_record_type));

        tbl_lock_log_info("record, m2m online");
        record_mgr_sched_event_post(RECORD_SUB_EVT_TRANSMIT_RECORD);
    } else if (record_transmit_info.condition.bits1.ble_connect_stu && tuya_ble_connect_source_type_get() == GATEWAY) {
        /* Bluetooth gw Online */
        record_transmit_info.need_storage = TRUE;
        record_transmit_info.transmit_dst_addr = BLE_CHANNEL;
        record_transmit_info.condition.bits1.transmit_occupy_stu = TRUE;
        memcpy(&record_transmit_info.record.info, record, SIZEOF(storage_record_type));

        tbl_lock_log_info("record, gw ble online");
        record_mgr_sched_event_post(RECORD_SUB_EVT_TRANSMIT_RECORD);
#else
    } else if (record_transmit_info.condition.bits1.ble_connect_stu) {
        /* Bluetooth Online */
        record_transmit_info.need_storage = TRUE;
        record_transmit_info.transmit_dst_addr = BLE_CHANNEL;
        record_transmit_info.condition.bits1.transmit_occupy_stu = TRUE;
        memcpy(&record_transmit_info.record.info, record, SIZEOF(storage_record_type));

        tbl_lock_log_info("record, ble online");
        record_mgr_sched_event_post(RECORD_SUB_EVT_TRANSMIT_RECORD);
    } else if (record_transmit_info.condition.bits1.major_connect_stu) {
        /* M2M Online */
        record_transmit_info.need_storage = TRUE;
        record_transmit_info.transmit_dst_addr = M2M_CHANNEL;
        record_transmit_info.condition.bits1.transmit_occupy_stu = TRUE;
        memcpy(&record_transmit_info.record.info, record, SIZEOF(storage_record_type));

        tbl_lock_log_info("record, m2m online");
        record_mgr_sched_event_post(RECORD_SUB_EVT_TRANSMIT_RECORD);
#endif
    } else {
        tbl_lock_log_info("record, storage");
        storage_record(record);

        BOOL_T need_req_connect_cloud = TRUE;
        #if (SUPPORT_ADV_BEACON_LINKED_GW_DOORBELL_CALL)
        if (record->info.dp_id == TUYA_DP_RECORD_DOORBELL_CALL)
            need_req_connect_cloud = FALSE;
        #endif

        if (need_req_connect_cloud) {
            tbl_lock_request_connect_cloud_pending();
        }
    }
}

STATIC BOOL_T record_push_check_binding_state(VOID_T)
{
    if (tysl_app_mgt_data.lock_stu.bits1.lock_factory_stu || \
        tysl_app_mgt_data.lock_stu.bits1.lock_binding_stu == 0) {
        tbl_lock_log_info("push record, but lock is factory state / not binding");
        return FALSE;
    }

    return TRUE;
}

STATIC BOOL_T record_push_check_dp_format(UINT8_T dp_id, UINT8_T dp_type, UINT8_T *dp_data, UINT8_T dp_dlen)
{
    if (dp_type == DT_VALUE && dp_dlen != 4) {
        global_err_log_info("push reocrd, but param err");
        return FALSE;
    }

    return TRUE;
}

OPERATE_RET tbl_lock_record_push_record_simply(UINT8_T user_id, UINT8_T dp_id, UINT8_T dp_type, UINT8_T *dp_data, UINT8_T dp_dlen)
{
#if (!SPLIT_CTRL_ROLE_AS_COPROCESSOR)
    storage_record_type new_record;
    UINT32_T ts;

    if (!record_push_check_binding_state()) {
        return OPRT_NOT_SUPPORTED;
    } else if (!record_push_check_dp_format(dp_id, dp_type, dp_data, dp_dlen)) {
        dp_dlen = 4;
    }

    tal_rtc_time_get(&ts);
    new_record.info.timestamp   = ts;
    new_record.info.user_id     = user_id;
    new_record.info.dp_id       = dp_id;
    new_record.info.dp_tp       = dp_type;
    new_record.info.dp_len      = dp_dlen;
    memcpy(&new_record.info.dp_data[0], dp_data, dp_dlen);

#if (DEV_ROLE_AS_FITTING)
    fitting_oprt_lock_info_t info = {0};

    info.operation = (dp_id == TUYA_DP_RECORD_CLOSE_LOCK_COMMON) ? 0 : 1;
    info.oprt_meth = dp_id;
    info.oprt_timestamp = ts;

    if (dp_id == TUYA_DP_RECORD_OFFLINE_PWD_LOCK_OPENED || \
        dp_id == TUYA_DP_RECORD_OFFLINE_PWD_CLEAR_ONE || \
        dp_id == TUYA_DP_RECORD_OFFLINE_PWD_CLEAR_ALL) {
        UINT8_T output[16];
        char pwd[16] = {'0'};

        UINT32_T offline_pwd = *(UINT32_T *)dp_data;
        pwd[0] = user_id;
        offline_pwd_fill_9digits(pwd, offline_pwd);
        general_offline_pwd_record_data(pwd, output);

        info.oprt_meth_info_len = 16;
        memcpy(info.oprt_meth_info, output, 16);
    } else {
        info.oprt_meth_info_len = dp_dlen;
        memcpy(info.oprt_meth_info, dp_data, dp_dlen);
    }

    tbl_lock_fitting_blec_app_set_info(FIELD_OPRT_INFO, &info);
#endif

    push_record_pending(&new_record);
    return OPRT_OK;
#else
    tbl_lock_log_info("as coprocessor, need't push record");
    return OPRT_NOT_SUPPORTED;
#endif
}

OPERATE_RET tbl_lock_record_push_record_force_storage(UINT8_T user_id, UINT8_T dp_id, UINT8_T dp_type, UINT8_T *dp_data, UINT8_T dp_dlen)
{
    storage_record_type new_record;
    UINT32_T ts;

    if (!record_push_check_binding_state()) {
        return OPRT_NOT_SUPPORTED;
    } else if (!record_push_check_dp_format(dp_id, dp_type, dp_data, dp_dlen)) {
        dp_dlen = 4;
    }

    new_record.info.user_id     = user_id;
    // invalid access memory way
    tal_rtc_time_get(&ts);
    new_record.info.timestamp   = ts;
    new_record.info.dp_id       = dp_id;
    new_record.info.dp_tp       = dp_type;
    new_record.info.dp_len      = dp_dlen;
    memcpy(new_record.info.dp_data, dp_data, dp_dlen);

    /* force storage */
    storage_record(&new_record);

#if (TUYA_BLE_MAX_CONNECTIONS > 1)
    if (TUYA_BLE_INVALID_CONNECT_IDX != tuya_ble_multi_link_get_up_cloud_conn_idx()) {
        smartlock_evt_param_t post_evt;
        post_evt.evt_class = SMARTLOCK_EVT_CLASS_RECORD;
        post_evt.sub_evt = RECORD_SUB_EVT_NOTFIY_TRANSMIT_HISTORY_RECORD;
        post_evt.connect_msg.target = BLE_CHANNEL;
        post_evt.connect_msg.stu = LINK_CONNECT;
        tuya_smartlock_event_send(&post_evt);
        tbl_lock_log_info("With cloud connectivity, try to report records.");
    } else {
        tbl_lock_request_connect_cloud_pending();
    }
#else
    tbl_lock_request_connect_cloud_pending();
#endif

    return OPRT_OK;
}

OPERATE_RET tbl_lock_record_push_auth_record(UINT8_T user_id, ENUM_OPEN_LOCK_METHOD_TYPE auth_type, UINT32_T assist_data)
{
    UINT8_T dp_data[16] = {0};
    UINT8_T dp_id = 0;

    if (auth_type == AUTHENTICATION_TYPE_FACTORY) {
        return OPRT_NOT_SUPPORTED;
    }

    dp_id = mapping_table[auth_type].record_dpid;
    tbl_lock_log_info("push auth record, user->[%d] auth_type->[%d] dpid->[%d] assist->[%d]", user_id, auth_type, dp_id, (uint32_t)assist_data);

    if (auth_type == AUTHENTICATION_TYPE_COMBINE) {
#if (configCOMBINE_AUTH_ENABLE)
        tbl_lock_combine_auth_record_report();
#endif
    } else if (auth_type == AUTHENTICATION_TYPE_INSIDE_HANDLE) {
        dp_data[0] = 0x00;
        tbl_lock_record_push_record_simply(user_id, dp_id, DT_BOOL, dp_data, 1);
    } else if (auth_type == AUTHENTICATION_TYPE_OFFLINE_PWD || \
        auth_type == AUTHENTICATION_TYPE_OFFLINE_PWD_CLEAR_ONE || \
        auth_type == AUTHENTICATION_TYPE_OFFLINE_PWD_CLEAR_ALL) {

        memcpy(dp_data, (UINT8_T *)&assist_data, SIZEOF(UINT32_T));
        tbl_lock_record_push_record_simply(user_id, dp_id, DT_RAW, dp_data, 4);
    } else if (auth_type == AUTHENTICATION_TYPE_DYNAMIC_PWD) {
        memset(dp_data, 0, SIZEOF(UINT32_T));
        tbl_lock_record_push_record_simply(user_id, dp_id, DT_VALUE, dp_data, 4);
    } else if (auth_type == AUTHENTICATION_TYPE_BLE || \
        auth_type == AUTHENTICATION_TYPE_APP_REMOTE || \
        auth_type == AUTHENTICATION_TYPE_AUDIO_REMOTE) {
        // user_id
        dp_data[0] = (UINT8_T)(assist_data >> 24);
        dp_data[1] = (UINT8_T)(assist_data >> 16);
        dp_data[2] = (UINT8_T)(assist_data >> 8);
        dp_data[3] = (UINT8_T)(assist_data >> 0);
        tbl_lock_record_push_record_simply(user_id, dp_id, DT_VALUE, dp_data, 4);
    } else if (auth_type == AUTHENTICATION_TYPE_BTKEY) {
#if (DEV_ROLE_AS_FITTING)
        memset(dp_data, 0, 4);

        // get the slave_id fromt btkey info
        tuya_add_btkey_type btkey_info = {0};
        tbl_lock_fitting_bluetooth_key_read_data(0, (UINT8_T *)&btkey_info, SIZEOF(tuya_add_btkey_type));
        tbl_lock_log_info("btkey slaveid = %x", btkey_info.slave_id);

        dp_data[4] = (UINT8_T)(btkey_info.slave_id);
        dp_data[5] = (UINT8_T)(btkey_info.slave_id >> 16);

        tbl_lock_record_push_record_simply(user_id, dp_id, DT_RAW, dp_data, 6);
#endif
    } else {
#if (configUSE_PWD_MODULE || configUSE_FP_MODULE || configUSE_NFC_MODULE || configUSE_BM_MODULE || configUSE_PHONEKEY_MODULE)
        ENUM_OPEN_LOCK_EKEYS_TYPE ekeys_type = tbl_lock_auth_type_mapping_to_ekeys_type(auth_type);
        if (ekeys_type != OPEN_LOCK_TYPE_NONE) {
            assist_data = tbl_lock_ekeys_cal_index_by_store_sn(ekeys_type, assist_data);
        }

        #if (!DEV_ROLE_AS_FITTING)
        dp_data[0] = (UINT8_T)(assist_data >> 24);
        dp_data[1] = (UINT8_T)(assist_data >> 16);
        dp_data[2] = (UINT8_T)(assist_data >> 8);
        dp_data[3] = (UINT8_T)(assist_data >> 0);

        //tbl_lock_log_info("report type->[%d] assist->[%d]", auth_type, dp_data[3]);
        tbl_lock_record_push_record_simply(user_id, dp_id, DT_VALUE, dp_data, 4);
        #else
        // get the slave_id based on ekeys_sn
        UINT16_T slave_id = 0xFFFF;
        tbl_lock_ekeys_get_slave_id(assist_data, &slave_id);
        tbl_lock_log_info("report type->[%d] assist->[%d] slave_id->[0x%x]", auth_type, (UINT8_T)(assist_data), slave_id);

        dp_data[0] = (UINT8_T)(assist_data >> 24);
        dp_data[1] = (UINT8_T)(assist_data >> 16);
        dp_data[2] = (UINT8_T)(assist_data >> 8);
        dp_data[3] = (UINT8_T)(assist_data >> 0);
        dp_data[4] = (UINT8_T)(slave_id >> 8);
        dp_data[5] = (UINT8_T)(slave_id >> 0);
        tbl_lock_record_push_record_simply(user_id, dp_id, DT_RAW, dp_data, 6);
        #endif
#endif // (configUSE_PWD_MODULE || configUSE_FP_MODULE || configUSE_NFC_MODULE || configUSE_BM_MODULE || configUSE_PHONEKEY_MODULE)
    }

    return OPRT_OK;
}

OPERATE_RET tbl_lock_record_push_alarm_record(ENUM_ALARM_TYPE alarm_type)
{
    tbl_lock_log_info("push alarm record, alarm_type->[%d]", alarm_type);
    tbl_lock_diagnostic_logs_info("alarm record=[%d]", alarm_type);

    tbl_lock_record_push_record_simply(0xFF, TUYA_DP_RECORD_ALARM_COMMON, DT_ENUM, (UINT8_T *)(&alarm_type), 1);

#if (TUYA_M2M_MEDIA_FUNCTION_ENABLE)
    ENUM_CAPTURE_EVENT_TYPE capture_event_type;

    switch (alarm_type) {
        case ALARM_FP_RETRY_ERR_LOCKED: capture_event_type = CAPTURE_EVENT_TYPE_FP_RETRY_ERR_LOCKED; break;
        case ALARM_PWD_RETRY_ERR_LOCKED: capture_event_type = CAPTURE_EVENT_TYPE_PWD_RETRY_ERR_LOCKED; break;
        case ALARM_NFC_RETRY_ERR_LOCKED: capture_event_type = CAPTURE_EVENT_TYPE_NFC_RETRY_ERR_LOCKED; break;
        case ALARM_FACE_RETRY_ERR_LOCKED: capture_event_type = CAPTURE_EVENT_TYPE_FACEID_RETRY_ERR_LOCKED; break;
        case ALARM_TAMPER_ALARM: capture_event_type = CAPTURE_EVENT_TYPE_TAMPER_ALARM; break;
#if (M2M_WIFI_MODULE_TYPE_T31)
        case ALARM_FV_RETRY_ERR_LOCKED: capture_event_type = CAPTURE_EVENT_TYPE_FINGER_VEIN_RETRY_ERR_LOCKED; break;
        case ALARM_PP_RETRY_ERR_LOCKED: capture_event_type = CAPTURE_EVENT_TYPE_PALM_PRINTS_RETRY_ERR_LOCKED; break;
#endif
#if (configSUPPORT_STAY_ALARM)
        case ALARM_STAY_ALARM_TRIGGER: capture_event_type = CAPTURE_EVENT_TYPE_STAY; break;
#endif
        default:
            capture_event_type = CAPTURE_EVENT_TYPE_STAY;
        break;
    }

    if (CAPTURE_EVENT_TYPE_MAX != capture_event_type && tysl_app_mgt_data.photo_mode != PHOTO_MODE_CLOSE) {
        timestamp_info_t ts;
        ts.type = UNIX_TIMESTAMP;
        tal_rtc_time_get(&ts.timestamp);

        tuya_m2m_startup_capture_stream(capture_event_type, CAPTURE_VIDEO, &ts);
    }
#endif

#if (HOMEKEY_ACCESS_ENABLE)
    // sync operation error event through matter network.
    lock_operation_error_event_t op_err_event = {0};
    op_err_event.op_type = OP_TYPE_UNLATCH;
    op_err_event.user_index          = 1;
    op_err_event.credential_nums     = 0;

    if (alarm_type == ALARM_PWD_RETRY_ERR_LOCKED) {
        op_err_event.op_src = OP_SRC_KEYPAD;
        op_err_event.op_err = OP_ERR_InvalidCredential;
    } else if (alarm_type == ALARM_NFC_RETRY_ERR_LOCKED) {
        op_err_event.op_src = OP_SRC_RFID;
        op_err_event.op_err = OP_ERR_InvalidCredential;
    } else if (alarm_type == ALARM_BAT_VOL_LOW || alarm_type == ALARM_BAT_VOL_EMPTY) {
        op_err_event.op_src = OP_SRC_Unspecified;
        op_err_event.op_err = OP_ERR_InsufficientBattery;
    }

    tbl_matter_sync_doorlock_operate_error_event(&op_err_event);
#endif

    return OPRT_OK;
}

OPERATE_RET tbl_lock_record_push_doorbell_record(VOID_T)
{
    tbl_lock_log_info("push doorbell record");
    tbl_lock_record_push_record_simply(0xFF, TUYA_DP_RECORD_DOORBELL_CALL, DT_BOOL, 0x00, 1);
    return OPRT_OK;
}

OPERATE_RET tbl_lock_record_push_closelock_record(ENUM_CLOSE_LOCK_RECORD_TYPE closed_type, UINT8_T user_id)
{
    UINT8_T data[5] = {0};

#if (DEV_ROLE_AS_FITTING)
    if (closed_type != CLOSE_LOCK_TYPE_BLE_PARTS) {
        return OPRT_INVALID_PARM;
    }
#endif

    data[0] = closed_type;
    data[4] = user_id;
    tbl_lock_log_info("push lock closed record, type->[%d] user_id->[%d]", closed_type, user_id);
    tbl_lock_record_push_record_simply(user_id, TUYA_DP_RECORD_CLOSE_LOCK_COMMON, DT_RAW, data, SIZEOF(data));

    return OPRT_OK;
}

#if (configUSE_M2M_MODULE)

OPERATE_RET tuya_m2m_push_offline_pwd_record(ENUM_OFFLINE_PWD_TYPE offline_pwd_type, UINT8_T *code, UINT16_T code_len)
{
    timestamp_info_t ts;
    uint8_t dp_object[32] = {0};
    uint16_t dp_object_len = 0;

#if (M2M_BLE_MODULE)
    UINT32_T timestamp;
    tal_rtc_time_get(&timestamp);
    ts.type = UNIX_TIMESTAMP;
    ts.timestamp = timestamp;
#else
    ts.type = LOCAL_TIMESTAMP;
    ts.timestamp = tal_utc_get_local_time();
#endif

    if (code == NULL) {
        return TUYA_M2M_ERR_INVALID_PARAM;
    }

    dp_object[0] = (uint8_t)(unlock_record_with_dp_mapping_table[offline_pwd_type].dp_id);
    dp_object[1] = DT_RAW;
    dp_object[2] = 0;
    dp_object[3] = 16;
    memcpy(&dp_object[4], code, code_len);
    dp_object_len = code_len+4;
    tuya_m2m_dp_data_with_time_report(ts, dp_object, dp_object_len);

    return TUYA_M2M_SUCCESS;
}

#endif

OPERATE_RET tbl_lock_record_event_handler(VOID_T *event)
{
    smartlock_evt_param_t *record_evt = (smartlock_evt_param_t *)(event);
    UINT32_T transmit_timeout_period;

    switch (record_evt->sub_evt) {
        case RECORD_SUB_EVT_CONNECT_STU:
            tbl_lock_log_info("record connect stu, target->[%d] stu->[%d]", \
                 record_evt->connect_msg.target, record_evt->connect_msg.stu);

            if (record_evt->connect_msg.target == BLE_CHANNEL) {
                record_transmit_info.condition.bits1.ble_connect_stu = record_evt->connect_msg.stu;
            } else if (record_evt->connect_msg.target == M2M_CHANNEL) {
                record_transmit_info.condition.bits1.major_connect_stu = record_evt->connect_msg.stu;
            }

            if (record_evt->connect_msg.stu == LINK_CONNECT) {
                if ((record_hdr.info.rd_ptr != record_hdr.info.wr_ptr) && \
                    (!record_transmit_info.condition.bits1.transmit_occupy_stu)) {
#if (TUYA_BLE_FEATURE_EXT_MODULE_ENABLE)
                    record_transmit_info.transmit_dst_addr = record_evt->connect_msg.target;
                    record_transmit_info.need_modify_rdptr = FALSE;
                    record_transmit_info.condition.bits1.transmit_occupy_stu = TRUE;
                    record_mgr_sched_event_post(RECORD_SUB_EVT_TRANSMIT_HISTORY_RECORD);
#else

#if ((configUSE_M2M_MODULE) || (TUYA_BLE_FEATURE_EXT_MODULE_ENABLE))
                    if (record_transmit_info.condition.bits1.major_connect_stu) {
                        record_transmit_info.transmit_dst_addr = record_evt->connect_msg.target;
                        record_transmit_info.need_modify_rdptr = FALSE;
                        record_transmit_info.condition.bits1.transmit_occupy_stu = TRUE;
                        record_mgr_sched_event_post(RECORD_SUB_EVT_TRANSMIT_HISTORY_RECORD);
                        return OPRT_OK;
                    }
#endif

#if (configUSE_BLE_MODULE)
                    /* request report records, wait app response */
                    if (record_evt->connect_msg.target == BLE_CHANNEL) {
                        #if (DEV_ROLE_AS_FITTING)
                        // as fitting role
                        record_transmit_info.transmit_dst_addr = BLE_CHANNEL;
                        record_transmit_info.need_modify_rdptr = FALSE;
                        record_transmit_info.condition.bits1.transmit_occupy_stu = TRUE;
                        record_mgr_sched_event_post(RECORD_SUB_EVT_TRANSMIT_HISTORY_RECORD);
                        tbl_lock_log_info("as fitting, active upload records");
                        #else
                        // as doorlock role
                        tbl_lock_parts_request_upload_records();
                        tbl_lock_log_info("request upload records");
                        #endif
                    }
#endif
#endif
                }
            }
            break;

        case RECORD_SUB_EVT_NOTFIY_TRANSMIT_HISTORY_RECORD:
            if (tuya_ble_connect_status_get() == BONDING_CONN) {
                if ((record_hdr.info.rd_ptr != record_hdr.info.wr_ptr) && \
                    (!record_transmit_info.condition.bits1.transmit_occupy_stu)) {
                    record_transmit_info.transmit_dst_addr = record_evt->connect_msg.target;
                    record_transmit_info.need_modify_rdptr = FALSE;
                    record_transmit_info.condition.bits1.transmit_occupy_stu = TRUE;
                    record_mgr_sched_event_post(RECORD_SUB_EVT_TRANSMIT_HISTORY_RECORD);
                }
            }
            break;

        case RECORD_SUB_EVT_TRANSMIT_HISTORY_RECORD: {
            storage_record_type history_record;
            record_transmit_info.need_storage = FALSE;

            if (-1 == read_record(&history_record)) {
                /* record empty */
                record_transmit_info.need_modify_rdptr = FALSE;
                record_transmit_info.cur_transmit_reply = FALSE;
                record_transmit_info.condition.bits1.transmit_occupy_stu = FALSE;
                tbl_lock_log_info("null history record");
            } else {
                record_transmit_info.cur_rd_ptr = record_hdr.info.rd_ptr;
                memcpy(&record_transmit_info.record.info, &history_record, SIZEOF(storage_record_type));

                record_mgr_sched_event_post(RECORD_SUB_EVT_TRANSMIT_RECORD);
                tbl_lock_log_info("have history record");
                tbl_lock_log_info("wr->[%d] rd->[%d]", record_hdr.info.wr_ptr, record_hdr.info.rd_ptr);
            }
        }
            break;

        case RECORD_SUB_EVT_TRANSMIT_RECORD:
            record_transmit_info.cur_transmit_failed_cnt = 0;
            record_transmit_info.cur_transmit_reply = FALSE;
            record_transmit_info.condition.bits1.transmit_occupy_stu = TRUE;

            transmit_record_pkt(record_transmit_info.transmit_dst_addr, &record_transmit_info.record, SIZEOF(storage_record_type));

            transmit_timeout_period = (record_transmit_info.transmit_dst_addr == BLE_CHANNEL) ? 5000 : 10000;
            tbl_lock_transmit_record_timer_reset(transmit_timeout_period);
            break;

        case RECORD_SUB_EVT_RCV_ACK:
            if (record_evt->record_msg.stu == 0) {
                if (record_transmit_info.condition.bits1.transmit_occupy_stu && \
                    record_transmit_info.cur_transmit_reply == FALSE) {
                    record_transmit_info.cur_transmit_reply = TRUE;
                    record_mgr_sched_event_post(RECORD_SUB_EVT_TRANSMIT_RECORD_SUCCESS);
                }
            } else {
                tbl_lock_log_info("peer resp record transmit failed");
                tbl_lock_transmit_record_timer_stop();
                record_mgr_sched_event_post(RECORD_SUB_EVT_TRANSMIT_RECORD_FAILED);
            }
            break;

        case RECORD_SUB_EVT_RETRANSMIT_RECORD:
            tbl_lock_log_info("retransmit record");
            transmit_record_pkt(record_transmit_info.transmit_dst_addr, &record_transmit_info.record, SIZEOF(storage_record_type));

            // transmit_timeout_period = (record_transmit_info.transmit_dst_addr == BLE_CHANNEL) ? 5000 : 10000;
            transmit_timeout_period = 5000;
            tbl_lock_transmit_record_timer_reset(transmit_timeout_period);
            break;

        case RECORD_SUB_EVT_TRANSMIT_RECORD_TIMEOUT:
            if (++record_transmit_info.cur_transmit_failed_cnt >= RETRANSMIT_RECORD_TIMES) {
                record_mgr_sched_event_post(RECORD_SUB_EVT_TRANSMIT_RECORD_FAILED);
            } else {
                record_mgr_sched_event_post(RECORD_SUB_EVT_RETRANSMIT_RECORD);
            }
            break;

        case RECORD_SUB_EVT_TRANSMIT_RECORD_SUCCESS:
            tbl_lock_log_info("transmit record success");
            tbl_lock_transmit_record_timer_stop();
            record_transmit_info.cur_transmit_failed_cnt = 0;
            record_transmit_info.total_transmit_failed_cnt = 0;

            if (!record_transmit_info.need_storage && \
                record_transmit_info.cur_rd_ptr == record_hdr.info.rd_ptr) {
                record_hdr.info.rd_ptr = (record_hdr.info.rd_ptr + 1) % STORAGE_RECORD_QUEUE_MAXSIZE;

                /* modify hdr info */
                record_transmit_info.need_modify_rdptr = TRUE;
                if (record_hdr.info.rd_ptr == record_hdr.info.wr_ptr) {
                    modify_storage_record_hdr();
                    record_transmit_info.need_modify_rdptr = FALSE;
                }
            }

            record_mgr_sched_event_post(RECORD_SUB_EVT_TRANSMIT_HISTORY_RECORD);
            break;

        case RECORD_SUB_EVT_TRANSMIT_RECORD_FAILED:
            tbl_lock_log_info("transmit record failed");
            tbl_lock_transmit_record_timer_stop();

            if (record_transmit_info.need_storage)
                storage_record(&record_transmit_info.record);

            /* modify hdr info */
            if (record_transmit_info.need_modify_rdptr) {
                modify_storage_record_hdr();
                record_transmit_info.need_modify_rdptr = FALSE;
            }

            record_transmit_info.cur_transmit_failed_cnt = 0;
            record_transmit_info.total_transmit_failed_cnt += 1;
            record_transmit_info.condition.bits1.transmit_occupy_stu = FALSE;
            break;

        default:
            break;
    }
    return OPRT_OK;
}

OPERATE_RET tbl_lock_record_mgr_init(VOID_T)
{
    memset((CHAR_T *)&record_transmit_info, 0x00, SIZEOF(record_transmit_info_type));

    tbl_lock_storage_read_record_hdr_data(0, (UINT8_T *)(&record_hdr), SIZEOF(storage_record_hdr_type));
    if (record_hdr.info.magic_num == STORAGE_RECORD_HDR_MAGICNUM) {
        tbl_lock_log_info("record hdr ok, wr=[%d] rd=[%d]", record_hdr.info.wr_ptr, record_hdr.info.rd_ptr);
    } else {
        tbl_lock_log_info("record hdr err, format");
        tbl_lock_storage_record_restore_factory_settings();
    }

    return OPRT_OK;
}

