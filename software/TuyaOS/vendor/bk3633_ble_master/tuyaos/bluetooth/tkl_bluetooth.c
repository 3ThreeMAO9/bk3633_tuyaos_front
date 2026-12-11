/**
 * @file tkl_bluetooth.c
 * @brief This is tkl_bluetooth file
 * @version 1.0
 * @date 2020-08-15
 *
 * @copyright Copyright 2020-2023 Tuya Inc. All Rights Reserved.
 *
 */

#include "board.h"
#include "app.h"
#include "tkl_rtc.h"
#include "tkl_memory.h"
#include "tkl_bluetooth.h"
#include "tuya_ble_api.h"
#include "tuya_ble_ota.h"
#include "app_task.h"
#include "co_utils.h"
#include "gapm_task.h"
#include "flash.h"
#include "gapm_task.h"
#include "gapc_task.h"
#include "gattc_task.h"
#include "ke_timer.h"
#include "tkl_flash.h"
#include "tkl_uart.h"
#define TKL_BLUETOOTH_SUPPORT_SCAN      ( 1 )
#if (TKL_BLUETOOTH_SUPPORT_SCAN)
#include "app_scan.h"
#include "app_init.h"
#include "gattc.h"
#include "sdp_service.h"
#include "tal_sw_timer.h"
#endif

/***********************************************************************
 ********************* constant ( macro and enum ) *********************
 **********************************************************************/
#if ( TUYA_BLE_LOG_ENABLE != 0)
#define TKL_BLE_PRINTF(...)                   TY_PRINTF( __VA_ARGS__)
#define TKL_BLE_HEXDUMP(title, buf, size)     TY_HEXDUMP(title, buf, size)
#else
#define TKL_BLE_PRINTF(...)
#define TKL_BLE_HEXDUMP(title, buf, size)
#endif

#define     DEFAULT_ADV_DATA    \
            {                   \
                3,              \
                {               \
                    0x02,       \
                    0x01,       \
                    0x06,       \
                },              \
            }

#define     DEFAULT_SCAN_RSP    \
            {                   \
                13,             \
                {               \
                    0x0C,       \
                    0x09,       \
                    'T', 'u', 'y', 'a', 'O', 'S', '_', 'D', 'e', 'm', 'o', \
                },              \
            }

#define     DEFAULT_ADV_PARAM                \
            {                                \
                .adv_type         = 0x01,    \
                .direct_addr      = {0,{0}}, \
                .adv_interval_min = 50, \
                .adv_interval_max = 50, \
                .adv_channel_map  = 7,    \
            }

#define     DEFAULT_SCAN_PARAM              \
            {                               \
                .extended         = 0,      \
                .active           = 1,      \
                .scan_phys        = 1,      \
                .interval         = 160,    \
                .window           = 80,     \
                .timeout          = 0,   \
                .scan_channel_map = 7,      \
            }

#define     TKL_BLE_CONN_CFG_TAG            ( 1 )

#define     TKL_GATT_NTF_QUEUE_MAX_NUM      ( 32 )

/***********************************************************************
 ********************* struct ******************************************
 **********************************************************************/
#pragma pack(1)
typedef struct {
    UINT32_T len;
    UINT8_T  value[31];
} tkl_ble_data_t;

typedef struct {
    UINT8_T conn_handle;
    UINT32_T len;
    UINT8_T  data[247];
} gatt_notify_data_t;

#if (TKL_BLUETOOTH_SUPPORT_SCAN)
typedef struct {
    UINT8_T size;               //!< Length of UUID (2 or 16 bytes UUIDs: UUID_SIZE_2 or UUID_SIZE_16). 
    UINT8_T p_uuid[16];         //!< Pointer to uuid, could be 2 or 16 bytes array. 
} gatt_uuid_t;

typedef struct {
    UINT16_T handle;
    UINT8_T role;               //!< TKL_BLE_ROLE_SERVER/TKL_BLE_ROLE_CLIENT
    UINT8_T connect_stu;
} gatt_conn_info_t;
#endif
#pragma pack()

typedef struct {
    // bit flag
    UINT32_T ble_stack_init_cmp                 :1;
    UINT32_T is_advertising                     :1;
    UINT32_T is_adv_restart_after_stop_cb       :1;
    UINT32_T is_adv_restart_need_update_param   :1;
    UINT32_T is_scanning                        :1;
    UINT32_T is_slave_connected                 :1;
#if (TKL_BLUETOOTH_SUPPORT_SCAN)
    UINT32_T is_master_connected                :1;
    UINT32_T is_master_reconn_after_disconn_cb  :1;
#endif
    UINT32_T wanted_to_stop_adv                 :1;
#if (TKL_BLUETOOTH_SUPPORT_SCAN)
    UINT32_T rsv                                :23;
#else
    UINT32_T rsv                                :25;
#endif

    UINT8_T adv_state;
} tkl_ble_mgr_info_t;

/***********************************************************************
 ********************* variable ****************************************
 **********************************************************************/
STATIC tkl_ble_data_t               tkl_adv_data          = DEFAULT_ADV_DATA;
STATIC tkl_ble_data_t               tkl_scan_rsp          = DEFAULT_SCAN_RSP;
STATIC TKL_BLE_GAP_ADV_PARAMS_T     tkl_adv_param         = DEFAULT_ADV_PARAM;

STATIC struct gapm_adv_create_param tkl_gap_adv_param     = {0};

STATIC TKL_BLE_GAP_EVT_FUNC_CB      tkl_ble_gap_evt_func  = NULL;
STATIC TKL_BLE_GATT_EVT_FUNC_CB     tkl_ble_gatt_evt_func = NULL;
STATIC tkl_ble_mgr_info_t           tkl_ble_mgr_info      = {0};

STATIC app_callback_t               tkl_ble_app_callback;

STATIC gatt_notify_data_t tkl_gatt_ntf_data[TKL_GATT_NTF_QUEUE_MAX_NUM];
STATIC volatile UINT32_T s_notify_finish    = 0;
STATIC volatile UINT32_T s_notify_write     = 0;
STATIC volatile UINT32_T s_notify_running   = 0;

#if (TKL_BLUETOOTH_SUPPORT_SCAN)
#define MASTER_CLIENT_ATT_NUM       2
static gatt_uuid_t s_master_client_att_tb[MASTER_CLIENT_ATT_NUM] = {0};
static uint16_t s_master_client_att_handle[MASTER_CLIENT_ATT_NUM] = {0};

STATIC TKL_BLE_GATT_SVC_DISC_TYPE_T    tkl_svc_disc     = {0};
STATIC TKL_BLE_GATT_CHAR_DISC_TYPE_T   tkl_char_disc    = {0};
STATIC TKL_BLE_GATT_DESC_DISC_TYPE_T   tkl_desc_disc    = {0};
STATIC gatt_conn_info_t tkl_conn_info[BOARD_BLE_MAX_CON_NUM] = {0};

STATIC struct gap_bdaddr s_con_req_bdaddr = {0};
STATIC struct gapc_conn_param s_conn_req_param = {0};
#endif

/***********************************************************************
 ********************* function ****************************************
 **********************************************************************/
VOID_T gatt_send_queue_clear(VOID_T);
#if (TKL_BLUETOOTH_SUPPORT_SCAN)
STATIC INT8_T tkl_ble_get_conn_idx_by_conhdl(UINT8_T conhdl)
{
    for (UINT8_T idx=0; idx<BOARD_BLE_MAX_CON_NUM; idx++) {
        if (tkl_conn_info[idx].handle == conhdl) {
            return idx;
        }
    }
    return OPRT_NOT_FOUND;
}
#endif

VOID_T tkl_ble_stack_init_cmp_cb(VOID_T)
{
    if (tkl_ble_mgr_info.ble_stack_init_cmp) {
        return;
    }

    tkl_ble_mgr_info.ble_stack_init_cmp = TRUE;

    // the rtc counter is used ke_timer, need stack init ready.
    // here we start rtc tick counter, default timestamp=2024-1-1 00:00:00UTC
    tkl_rtc_time_set(1704067200);

    extern OPERATE_RET tkl_init_last(VOID_T);
    tkl_init_last();

    if (tkl_ble_gap_evt_func != NULL) {
        TKL_BLE_GAP_PARAMS_EVT_T gap_param = {0};

        gap_param.type = TKL_BLE_EVT_STACK_INIT;
        gap_param.conn_handle = 0;
        gap_param.result = 0;
        tkl_ble_gap_evt_func(&gap_param);
    }
}

VOID_T tkl_ble_gap_build_adv_data(uint16_t *p_length, uint8_t *p_adv)
{
    if (!p_length || !p_adv) {
        return;
    }

    *p_length = tkl_adv_data.len;
    memcpy(p_adv, tkl_adv_data.value, tkl_adv_data.len);
}

VOID_T tkl_ble_gap_build_scan_rsp_data(uint16_t *p_length, uint8_t *p_scan_rsp)
{
    if (!p_length || !p_scan_rsp) {
        return;
    }

    *p_length = tkl_scan_rsp.len;
    memcpy(p_scan_rsp, tkl_scan_rsp.value, tkl_scan_rsp.len);
}

VOID_T tkl_ble_gap_get_adv_param(struct gapm_adv_create_param *p_adv_param)
{
    if (!p_adv_param) {
        return;
    }

    memcpy(p_adv_param, &tkl_gap_adv_param, SIZEOF(tkl_gap_adv_param));
}

VOID_T tkl_ble_gap_adv_stop_evt_handle(UINT8_T status)
{
    TKL_BLE_PRINTF("~~~ adv stop ~~~");

    appm_delete_advertising();
}

VOID_T tkl_ble_gap_adv_delete_evt_handle(UINT8_T status)
{
    TKL_BLE_PRINTF("~~~ adv del ~~~");

    if (tkl_ble_mgr_info.is_adv_restart_after_stop_cb) {
        tkl_ble_mgr_info.is_adv_restart_after_stop_cb = FALSE;

        appm_create_advertising();
    }
}

VOID_T tkl_ble_gap_adv_create_evt_handle(UINT8_T status)
{
    TKL_BLE_PRINTF("~~~ adv create ~~~");
}

VOID_T tkl_ble_gap_adv_started_evt_handle(UINT8_T status)
{
    TKL_BLE_PRINTF("~~~ adv started ~~~");
    
    // Request not allowed in current state.
    if (status == GAP_ERR_COMMAND_DISALLOWED) {
        TKL_BLE_PRINTF("adv started request not allowed in current state");
        tkl_system_reset();
        return;
    }
    
    if (tkl_ble_mgr_info.wanted_to_stop_adv) {
        tkl_ble_mgr_info.wanted_to_stop_adv = FALSE;
        TKL_BLE_PRINTF("~~~adv started, but wanted_to_stop_adv ~~~");
        tkl_ble_gap_adv_stop();
        return;
    }

    if (tkl_ble_mgr_info.is_adv_restart_need_update_param) {
        tkl_ble_mgr_info.is_adv_restart_need_update_param = FALSE;

        // restart adv, update adv param
        tkl_ble_gap_adv_start(NULL);
    } else {
        tkl_ble_mgr_info.is_advertising = TRUE;
    }
}

VOID_T tkl_ble_gap_connect_cb(uint8_t conn_idx, struct gapc_connection_req_ind const *params)
{
    // clear gatt send queue
    gatt_send_queue_clear();
    TKL_BLE_PRINTF("tkl_ble_gap_connect_cb. role: %s, conn_handle: 0x%x", ((params->role)? "slave": "master"), params->conhdl);
    
    tkl_conn_info[conn_idx].handle = params->conhdl;
    tkl_conn_info[conn_idx].role = (params->role == ROLE_MASTER)? TKL_BLE_ROLE_CLIENT: TKL_BLE_ROLE_SERVER;
    tkl_conn_info[conn_idx].connect_stu = TRUE;

    if (tkl_conn_info[conn_idx].role == TKL_BLE_ROLE_CLIENT) {
        tkl_ble_mgr_info.is_master_connected = TRUE;
    } else {
        tkl_ble_mgr_info.is_slave_connected = TRUE;
    }
    
    if (tkl_ble_gap_evt_func != NULL) {
        TKL_BLE_GAP_PARAMS_EVT_T gap_param = {0};

        gap_param.type = TKL_BLE_GAP_EVT_CONNECT;
        gap_param.conn_handle = conn_idx;//params->conhdl;
        gap_param.result = OPRT_OK;
        gap_param.gap_event.connect.role = tkl_conn_info[conn_idx].role;
        gap_param.gap_event.connect.peer_addr.type = params->peer_addr_type;
        memcpy(&gap_param.gap_event.connect.peer_addr.addr, &params->peer_addr.addr, GAP_BD_ADDR_LEN);
        gap_param.gap_event.connect.conn_params.conn_interval_min = params->con_interval;
        gap_param.gap_event.connect.conn_params.conn_interval_max = params->con_interval;
        gap_param.gap_event.connect.conn_params.conn_latency = params->con_latency;
        gap_param.gap_event.connect.conn_params.conn_sup_timeout = params->sup_to;
        gap_param.gap_event.connect.conn_params.connection_timeout = 0;
        tkl_ble_gap_evt_func(&gap_param);
    }
}

VOID_T tkl_ble_gap_disconnect_cb(uint8_t conn_idx, struct gapc_disconnect_ind const *params)
{
    TKL_BLE_PRINTF("Disconnected (0x%02X), conn_idx: %d.", params->reason, conn_idx);

    tkl_conn_info[conn_idx].connect_stu = FALSE;
    if (tkl_conn_info[conn_idx].role == TKL_BLE_ROLE_CLIENT) {
        tkl_ble_mgr_info.is_master_connected = FALSE;
        if (tkl_ble_mgr_info.is_master_reconn_after_disconn_cb == TRUE) {
            tkl_ble_mgr_info.is_master_reconn_after_disconn_cb = FALSE;

            TKL_BLE_PRINTF("tkl_ble_gap_connect retry, adv type:%d", s_con_req_bdaddr.addr_type);
            TKL_BLE_HEXDUMP("adv addr:", s_con_req_bdaddr.addr.addr, 6);
            appm_start_connecting_with_param(s_con_req_bdaddr, s_conn_req_param);
        }
    } else {
        tkl_ble_mgr_info.is_slave_connected = FALSE;
    }

    // clear gatt send queue
    // Otherwise the next transmission can't be obtained because s_notify_running != s_notify_finish.
    gatt_send_queue_clear();

    if (tkl_ble_gap_evt_func != NULL) {
        TKL_BLE_GAP_PARAMS_EVT_T gap_param = {0};

        gap_param.type = TKL_BLE_GAP_EVT_DISCONNECT;
        gap_param.conn_handle = conn_idx; //params->conhdl;
        gap_param.result = OPRT_OK;
        gap_param.gap_event.disconnect.reason = params->reason;
        tkl_ble_gap_evt_func(&gap_param);
    }
}

VOID_T tkl_ble_gap_connection_update_cb(uint8_t conn_idx, const struct gapc_param_updated_ind *param)
{
    TKL_BLE_PRINTF("%s, conn_idx: %d", __func__, conn_idx);
    if (tkl_ble_gap_evt_func != NULL) {
        TKL_BLE_GAP_PARAMS_EVT_T gap_param = {0};

        gap_param.type = TKL_BLE_GAP_EVT_CONN_PARAM_UPDATE;
        gap_param.conn_handle = conn_idx; //tkl_conn_info[conn_idx].handle;
        gap_param.result = OPRT_OK;
        gap_param.gap_event.conn_param.conn_interval_min = param->con_interval;
        gap_param.gap_event.conn_param.conn_interval_max = param->con_interval;
        gap_param.gap_event.conn_param.conn_latency = param->con_latency;
        gap_param.gap_event.conn_param.conn_sup_timeout = param->sup_to;
        gap_param.gap_event.conn_param.connection_timeout = 0;
        tkl_ble_gap_evt_func(&gap_param);
    }
}

VOID_T tkl_ble_gap_adv_report_cb(const struct gapm_ext_adv_report_ind *param)
{
        TKL_BLE_PRINTF("adv rpt");

    if (tkl_ble_gap_evt_func != NULL) {
        TKL_BLE_GAP_PARAMS_EVT_T gap_param = {0};
        gap_param.type = TKL_BLE_GAP_EVT_ADV_REPORT;
        gap_param.conn_handle = 0;
        gap_param.result = 0;
        gap_param.gap_event.adv_report.adv_type =
        ((param->info&0x07) == 1) ? TKL_BLE_ADV_DATA : \
        ((param->info&0x07) == 3) ? TKL_BLE_RSP_DATA : TKL_BLE_ADV_RSP_DATA;

        gap_param.gap_event.adv_report.peer_addr.type = param->trans_addr.addr_type;
        memcpy(gap_param.gap_event.adv_report.peer_addr.addr, param->trans_addr.addr.addr, 6);
        gap_param.gap_event.adv_report.rssi = param->rssi;
        gap_param.gap_event.adv_report.channel_index = 0x07;
        gap_param.gap_event.adv_report.data.length = param->length;
        gap_param.gap_event.adv_report.data.p_data = (UINT8_T*)param->data;
        tkl_ble_gap_evt_func(&gap_param);
    }
}

VOID_T tkl_ble_gatt_mtu_exchange_cb(uint8_t conn_idx, struct gattc_mtu_changed_ind const *ind)
{
    TKL_BLE_PRINTF("tkl_ble_gatt_mtu_exchange_cb, req:%d, act0:%d", ind->mtu, gattc_get_mtu(0));
//    if (tkl_ble_gatt_evt_func != NULL) {
//        TKL_BLE_GATT_PARAMS_EVT_T gatt_param = {0};

//        gatt_param.type = TKL_BLE_GATT_EVT_MTU_REQUEST;
//        gatt_param.conn_handle = conn_idx; //!< notice, the chip manufacturer's SDK does not provide it
//        gatt_param.result = OPRT_OK;
//        gatt_param.gatt_event.exchange_mtu = ind->mtu;
//        tkl_ble_gatt_evt_func(&gatt_param);
//    }
    if (tkl_ble_gatt_evt_func != NULL) {
        TKL_BLE_GATT_PARAMS_EVT_T gatt_param = {0};
        gatt_param.type = TKL_BLE_GATT_EVT_MTU_RSP;
        gatt_param.conn_handle = conn_idx; //tkl_conn_info[conn_idx].handle;
        gatt_param.result = 0;
        gatt_param.gatt_event.exchange_mtu = ind->mtu;;
        tkl_ble_gatt_evt_func(&gatt_param);
    }
}

VOID_T tkl_ble_gatts_receive_data_cb(uint8_t conn_idx, uint8_t *p_data, uint16_t length)
{
    if (tkl_ble_gatt_evt_func != NULL) {
        TKL_BLE_GATT_PARAMS_EVT_T gatt_param = {0};

        gatt_param.type = TKL_BLE_GATT_EVT_WRITE_REQ;
        gatt_param.conn_handle = conn_idx; //tkl_conn_info[conn_idx].handle;
        gatt_param.result = OPRT_OK;
        gatt_param.gatt_event.data_report.char_handle = 0x0011;
        gatt_param.gatt_event.data_report.report.length = length;
        gatt_param.gatt_event.data_report.report.p_data = tkl_system_malloc(length);
        if (gatt_param.gatt_event.data_report.report.p_data) {
            memcpy(gatt_param.gatt_event.data_report.report.p_data, p_data, length);

            tkl_ble_gatt_evt_func(&gatt_param);
            tkl_system_free(gatt_param.gatt_event.data_report.report.p_data);
        }
    }
}

STATIC VOID_T tkl_ble_gattc_srvc_disc_cb(uint8_t conn_idx, uint8_t status, const void *p_prim_srvc_disc)
{
    struct gattc_sdp_svc_ind *svc_rpt = (struct gattc_sdp_svc_ind*)p_prim_srvc_disc;
    TKL_BLE_PRINTF("tkl_ble_gattc_srvc_disc_cb");

    for (int idx=0; idx<svc_rpt->end_hdl - svc_rpt->start_hdl; idx++) {
        if (svc_rpt->info[idx].att_type == GATTC_SDP_ATT_VAL) {
//         TY_PRINTF("8888888888888 idx: %d", idx);
//         TY_PRINTF("8888888888888 att_type: %d", svc_rpt->info[idx-1].att_type);
//         TY_PRINTF("8888888888888 char_decl.handle: %04x", svc_rpt->info[idx-1].char_decl.handle);
//         TY_PRINTF("8888888888888 att_type: %d", svc_rpt->info[idx].att_type);
//         TY_HEXDUMP("8888888888888 inc_svc.uuid", svc_rpt->info[idx].inc_svc.uuid, svc_rpt->info[idx].inc_svc.uuid_len);
            uint8_t* p_uuid = svc_rpt->info[idx].inc_svc.uuid;
            if ((p_uuid[12] == 0x01 && p_uuid[13] == 0x00) || (p_uuid[0] == 0x11 && p_uuid[1] == 0x2b)) {
                if (idx >= 1) {
                    s_master_client_att_handle[0] = svc_rpt->info[idx-1].att_char.handle;
                }
                s_master_client_att_tb[0].size = svc_rpt->info[idx].inc_svc.uuid_len;
                memcpy(s_master_client_att_tb[0].p_uuid, svc_rpt->info[idx].inc_svc.uuid, svc_rpt->info[idx].inc_svc.uuid_len);
            }
            if ((p_uuid[12] == 0x02 && p_uuid[13] == 0x00) || (p_uuid[0] == 0x10 && p_uuid[1] == 0x2b)) {
                if (idx >= 1) {
                    s_master_client_att_handle[1] = svc_rpt->info[idx-1].att_char.handle;
                }
                s_master_client_att_tb[1].size = svc_rpt->info[idx].inc_svc.uuid_len;
                memcpy(s_master_client_att_tb[1].p_uuid, svc_rpt->info[idx].inc_svc.uuid, svc_rpt->info[idx].inc_svc.uuid_len);
            }
        }

        if (svc_rpt->info[idx].att_type == GATTC_SDP_ATT_DESC) {
//          TY_PRINTF("8888888888888 idx: %d", idx);
//          TY_PRINTF("8888888888888 att_type: %d", svc_rpt->info[idx].att_type);
//          TY_HEXDUMP("8888888888888 inc_svc.uuid", svc_rpt->info[idx].inc_svc.uuid, svc_rpt->info[idx].inc_svc.uuid_len);
        }
    }
    if (svc_rpt->uuid_len == 2) {
        tkl_svc_disc.services[0].uuid.uuid_type = TKL_BLE_UUID_TYPE_16;
        tkl_svc_disc.services[0].uuid.uuid.uuid16 = (svc_rpt->uuid[1]<<8) + svc_rpt->uuid[0];
    } else {
        tkl_svc_disc.services[0].uuid.uuid_type = TKL_BLE_UUID_TYPE_128;
        tkl_svc_disc.services[0].uuid.uuid.uuid16 = (svc_rpt->uuid[3]<<8) + svc_rpt->uuid[2];
    }
    tkl_svc_disc.svc_num = 1;

    if (tkl_ble_gatt_evt_func != NULL) {
        TKL_BLE_GATT_PARAMS_EVT_T gatt_param = {0};
        gatt_param.type = TKL_BLE_GATT_EVT_PRIM_SEV_DISCOVERY;
        gatt_param.conn_handle = conn_idx; //tkl_conn_info[conn_idx].handle;;
        gatt_param.result = 0;
        memcpy(&gatt_param.gatt_event.svc_disc, &tkl_svc_disc, SIZEOF(TKL_BLE_GATT_SVC_DISC_TYPE_T));
        tkl_ble_gatt_evt_func(&gatt_param);
    }
}

STATIC VOID_T tkl_ble_gattc_char_disc_cb(uint8_t conn_idx, uint8_t status, uint8_t count, const void *p_char_disc)
{
    TKL_BLE_PRINTF("tkl_ble_gattc_char_disc_cb, con_idx: %d, count: %d", conn_idx, count);

    //!< get discovery characteristics handles on peer device
    uint16_t uuid_disc;
    //!< characteristics numbers
    tkl_char_disc.char_num = count;

    for (UINT8_T i=0; i<count; i++) {
        //!< 0: write characteristics uuid + handle
        //!< 1: notify characteristics uuid + handle
        //!< 2: read characteristics uuid + handle
//        struct prf_char_inf *chars = (struct prf_char_inf *)((struct prf_char_inf *)p_char_disc+sizeof(struct prf_char_inf)*i);
        struct prf_char_inf *chars = (struct prf_char_inf *)((UINT8_T*)p_char_disc+sizeof(struct prf_char_inf)*i);
        
//        TY_HEXDUMP("uuid_disc dump", chars->uuid, chars->uuid_len);
        
        uuid_disc = (chars->uuid[0]<<13)|chars->uuid[12];
        TY_PRINTF("uuid_disc value: 0x%04x", uuid_disc);
        /**@notice when filter service discovery, check the validity of the characteristic uuid */
        if ((uuid_disc != (0x2B11-i)) && (uuid_disc != (0x0001+i))) {
            uuid_disc = 0x0001+i;
            TY_PRINTF("warning, write char uuid abnormal, used defualt");
        }

        tkl_char_disc.characteristics[i].uuid.uuid_type = TKL_BLE_UUID_TYPE_16;
        tkl_char_disc.characteristics[i].uuid.uuid.uuid16 = uuid_disc;
        tkl_char_disc.characteristics[i].handle = chars->char_hdl; //s_master_client_att_handle[0];
    }

    if (tkl_ble_gatt_evt_func != NULL) {
        TKL_BLE_GATT_PARAMS_EVT_T gatt_param = {0};
        gatt_param.type = TKL_BLE_GATT_EVT_CHAR_DISCOVERY;
        gatt_param.conn_handle = conn_idx; //tkl_conn_info[conn_idx].handle;;
        gatt_param.result = 0;
        memcpy(&gatt_param.gatt_event.char_disc, &tkl_char_disc, SIZEOF(TKL_BLE_GATT_CHAR_DISC_TYPE_T));
        tkl_ble_gatt_evt_func(&gatt_param);
    }
}

STATIC VOID_T tkl_ble_gattc_char_desc_disc_cb(uint8_t conn_idx, uint8_t status, uint8_t count, const void *p_char_desc_disc)
{
    struct prf_char_desc_inf *descs = (struct prf_char_desc_inf*)p_char_desc_disc;

    //!< set cccd handle = notify handle + 1
    tkl_desc_disc.cccd_handle = descs->desc_hdl;

    TKL_BLE_PRINTF("tkl_ble_gattc_char_desc_disc_cb, len: %d, code: 0x%x, hdl:0x%x", \
                    descs->uuid_len, descs->char_code, descs->desc_hdl);    
    TKL_BLE_HEXDUMP("descs uuid:", descs->uuid, descs->uuid_len);

    if (tkl_ble_gatt_evt_func != NULL) {
        TKL_BLE_GATT_PARAMS_EVT_T gatt_param = {0};
        gatt_param.type = TKL_BLE_GATT_EVT_CHAR_DESC_DISCOVERY;
        gatt_param.conn_handle = conn_idx; //tkl_conn_info[conn_idx].handle;;
        gatt_param.result = 0;
        memcpy(&gatt_param.gatt_event.desc_disc, &tkl_desc_disc, SIZEOF(TKL_BLE_GATT_DESC_DISC_TYPE_T));
        tkl_ble_gatt_evt_func(&gatt_param);
    }
}

STATIC VOID_T tkl_ble_gattc_ntf_ind_cb(uint8_t conn_idx, const void *p_ntf_ind)
{
    struct gattc_event_ind *notify_ind = (struct gattc_event_ind *)p_ntf_ind;

    if (tkl_ble_gatt_evt_func != NULL) {
        TKL_BLE_GATT_PARAMS_EVT_T gatt_param = {0};
        gatt_param.type = TKL_BLE_GATT_EVT_NOTIFY_INDICATE_RX;
        gatt_param.conn_handle = conn_idx; //tkl_conn_info[conn_idx].handle;;
        gatt_param.result = 0;
        if (notify_ind->length > 244) {
            TKL_BLE_PRINTF("INVALID LENGTH: %d", notify_ind->length);
            return;
        }

        gatt_param.gatt_event.data_report.report.length = notify_ind->length;
        gatt_param.gatt_event.data_report.report.p_data = (UCHAR_T *)notify_ind->value;
        tkl_ble_gatt_evt_func(&gatt_param);
    }
}

STATIC UINT8_T gatt_send_queue_next_index(UINT8_T index)
{
    return (index < TKL_GATT_NTF_QUEUE_MAX_NUM-1) ? (index + 1) : 0;
}

STATIC UINT8_T gatt_send_queue_full(VOID_T)
{
    UINT8_T tmp = s_notify_finish;
    return gatt_send_queue_next_index(s_notify_write) == tmp;
}

STATIC UINT8_T gatt_send_queue_empty(VOID_T)
{
    UINT8_T tmp = s_notify_finish;
    return s_notify_write == tmp;
}

VOID_T gatt_send_queue_data_transfer_complete(VOID_T)
{
    s_notify_finish = gatt_send_queue_next_index(s_notify_finish);
}

VOID_T gatt_send_queue_clear(VOID_T)
{
    s_notify_finish     = 0;
    s_notify_write      = 0;
    s_notify_running    = 0;
    TKL_BLE_PRINTF("%s", __func__);
}

VOID_T bk_ble_gatt_notify_handler(VOID_T)
{
    if (gatt_send_queue_empty()) {
        return;
    }

    if (s_notify_running == s_notify_finish) {
        s_notify_running = gatt_send_queue_next_index(s_notify_running);
        //TKL_BLE_PRINTF("gatt notify, %d %d", s_notify_running, s_notify_finish);

        extern void app_tbs_send_ntf(uint8_t conidx, uint16_t len, uint8_t *buf);
        app_tbs_send_ntf(tkl_gatt_ntf_data[s_notify_finish].conn_handle, tkl_gatt_ntf_data[s_notify_finish].len, tkl_gatt_ntf_data[s_notify_finish].data);
    }
}

STATIC VOID_T tkl_ble_init_mac(VOID_T)
{
    TKL_BLE_GAP_ADDR_T mac;

    tkl_ble_gap_address_get(&mac);
    memcpy(co_default_bdaddr.addr, mac.addr, 6);

    TKL_BLE_PRINTF("tkl ble init mac=[%02X-%02X-%02X-%02X-%02X-%02X]", \
                    mac.addr[5], mac.addr[4], mac.addr[3], \
                    mac.addr[2], mac.addr[1], mac.addr[0]);
}

STATIC VOID_T tkl_ble_adv_init(VOID_T)
{
    //!< set default gap adv params
    tkl_gap_adv_param.peer_addr.addr_type   = GAPM_STATIC_ADDR;
    tkl_gap_adv_param.type                  = GAPM_ADV_TYPE_LEGACY;
    tkl_gap_adv_param.disc_mode             = GAPM_ADV_MODE_GEN_DISC;
    tkl_gap_adv_param.filter_pol            = ADV_ALLOW_SCAN_ANY_CON_ANY;
    tkl_gap_adv_param.prim_cfg.adv_intv_min = tkl_adv_param.adv_interval_max*8/5;
    tkl_gap_adv_param.prim_cfg.adv_intv_max = tkl_adv_param.adv_interval_min*8/5;
    tkl_gap_adv_param.prim_cfg.chnl_map     = tkl_adv_param.adv_channel_map;
    tkl_gap_adv_param.prim_cfg.phy          = GAP_PHY_LE_1MBPS;
    tkl_gap_adv_param.prop                  = GAPM_ADV_PROP_UNDIR_CONN_MASK;

    //!< set default adv & scan rsp data
}

STATIC VOID_T tkl_ble_set_default_conn_param(VOID_T)
{
    struct gapc_conn_param  conn_param = {
        .intv_min   = 60*4/5,  //!< 60ms
        .intv_max   = 80*4/5,  //!< 80ms
        .latency    = 0,       //!< 0
        .time_out   = 5000/10, //!< 5000ms
    };

    appm_update_param(&conn_param);
}

STATIC VOID_T tkl_ble_scan_init(VOID_T)
{

}

STATIC VOID_T tkl_ble_stack_cb_event_init(VOID_T)
{
    /**< Callback function for BLE initialization completed */
    tkl_ble_app_callback.ble_init_cmp_callback                         = tkl_ble_stack_init_cmp_cb;

    /**< Callback function for GAP */
    tkl_ble_app_callback.gap_callbacks.gap_appm_build_adv_data_cb      = &tkl_ble_gap_build_adv_data;
    tkl_ble_app_callback.gap_callbacks.gap_appm_build_scan_rsp_data_cb = &tkl_ble_gap_build_scan_rsp_data;
    tkl_ble_app_callback.gap_callbacks.gap_appm_get_adv_param_cb       = &tkl_ble_gap_get_adv_param;

    tkl_ble_app_callback.gap_callbacks.gap_adv_stop_evt_cb             = &tkl_ble_gap_adv_stop_evt_handle;
    tkl_ble_app_callback.gap_callbacks.gap_adv_delete_evt_cb           = &tkl_ble_gap_adv_delete_evt_handle;
    tkl_ble_app_callback.gap_callbacks.gap_adv_create_evt_cb           = &tkl_ble_gap_adv_create_evt_handle;
    tkl_ble_app_callback.gap_callbacks.gap_adv_started_evt_cb          = &tkl_ble_gap_adv_started_evt_handle;

    tkl_ble_app_callback.gap_callbacks.gap_connect_cb                  = &tkl_ble_gap_connect_cb;
    tkl_ble_app_callback.gap_callbacks.gap_connection_update_cb        = &tkl_ble_gap_connection_update_cb;
    tkl_ble_app_callback.gap_callbacks.gap_disconnect_cb               = &tkl_ble_gap_disconnect_cb;

    tkl_ble_app_callback.gap_callbacks.gap_adv_report_cb               = &tkl_ble_gap_adv_report_cb;

    /**< Callback function for GATT common */
    tkl_ble_app_callback.gatt_common_callback.gatt_mtu_exchange_cb     = &tkl_ble_gatt_mtu_exchange_cb;

    /**< Callback function for GATT Server */
    tkl_ble_app_callback.gatts_callback.gatts_write_cmd_cb             = &tkl_ble_gatts_receive_data_cb;

    /**< Callback function for GATT Client */
    tkl_ble_app_callback.gattc_callback.gattc_srvc_disc_cb             = &tkl_ble_gattc_srvc_disc_cb;
    tkl_ble_app_callback.gattc_callback.gattc_char_disc_cb             = &tkl_ble_gattc_char_disc_cb;
    tkl_ble_app_callback.gattc_callback.gattc_char_desc_disc_cb        = &tkl_ble_gattc_char_desc_disc_cb;
    tkl_ble_app_callback.gattc_callback.gattc_ntf_ind_cb               = &tkl_ble_gattc_ntf_ind_cb;

    /**< Callback function for SM*/

    ble_stack_event_callback_register(&tkl_ble_app_callback);
}

OPERATE_RET tkl_ble_stack_init(UCHAR_T role)
{
    if ((role & TKL_BLE_ROLE_SERVER) == TKL_BLE_ROLE_SERVER) {
        memset(&tkl_ble_mgr_info, 0, SIZEOF(tkl_ble_mgr_info_t));

        tkl_ble_stack_cb_event_init();

        tkl_ble_init_mac();
        tkl_ble_adv_init();
        tkl_ble_set_default_conn_param();

#if TKL_BLUETOOTH_SUPPORT_SCAN
        tkl_ble_scan_init();
#endif
    } else if ((role & TKL_BLE_ROLE_CLIENT) == TKL_BLE_ROLE_CLIENT) {
        return OPRT_NOT_SUPPORTED;
    }
    return OPRT_OK;
}

OPERATE_RET tkl_ble_stack_deinit(UCHAR_T role)
{
    return OPRT_NOT_SUPPORTED;
}

OPERATE_RET tkl_ble_stack_gatt_link(USHORT_T *p_link)
{
    return OPRT_NOT_SUPPORTED;
}

OPERATE_RET tkl_ble_gap_callback_register(TKL_BLE_GAP_EVT_FUNC_CB p_gap_evt)
{
    tkl_ble_gap_evt_func = p_gap_evt;
    return OPRT_OK;
}

OPERATE_RET tkl_ble_gatt_callback_register(TKL_BLE_GATT_EVT_FUNC_CB p_gatt_evt)
{
    tkl_ble_gatt_evt_func = p_gatt_evt;
    return OPRT_OK;
}

/* 临时排查用: ENABLE_LOG=0 时 main.c 不会初始化调试串口, 这里自己初始化一次 */
STATIC VOID_T tkl_bd_dbg_uart_init(VOID_T)
{
    static UINT8_T inited = 0;

    if (inited == 0) {
        TUYA_UART_BASE_CFG_T uart_cfg = {
            .baudrate = 1000000,
            .parity   = TUYA_UART_PARITY_TYPE_NONE,
            .databits = TUYA_UART_DATA_LEN_8BIT,
            .stopbits = TUYA_UART_STOP_LEN_1BIT,
            .flowctrl = TUYA_UART_FLOWCTRL_NONE,
        };
        tkl_uart_init(TUYA_UART_NUM_0, &uart_cfg);
        inited = 1;
    }
}

/* 临时排查用: 拼字符串后直接写 UART, 不依赖 printf / 日志宏 */
STATIC CHAR_T s_bd_dbg_buf[64];

STATIC VOID_T tkl_bd_dbg_hex_byte(UINT8_T v, UINT32_T *p_pos)
{
    CONST CHAR_T *p_hex = "0123456789ABCDEF";

    s_bd_dbg_buf[(*p_pos)++] = p_hex[(v >> 4) & 0x0F];
    s_bd_dbg_buf[(*p_pos)++] = p_hex[v & 0x0F];
}

STATIC VOID_T tkl_bd_dbg_mac(CONST CHAR_T *p_tag, UINT8_T CONST *p_mac)
{
    UINT32_T pos = 0;
    UINT8_T  i;

    tkl_bd_dbg_uart_init();

    while ((*p_tag != '\0') && (pos < 20)) {
        s_bd_dbg_buf[pos++] = *p_tag++;
    }
    for (i = 0; i < 6; i++) {
        if (i != 0) {
            s_bd_dbg_buf[pos++] = ':';
        }
        tkl_bd_dbg_hex_byte(p_mac[i], &pos);
    }
    s_bd_dbg_buf[pos++] = '\r';
    s_bd_dbg_buf[pos++] = '\n';

    tkl_uart_write(TUYA_UART_NUM_0, s_bd_dbg_buf, (UINT16_T)pos);
}

STATIC VOID_T tkl_bd_dbg_val(CONST CHAR_T *p_tag, UINT8_T v)
{
    UINT32_T pos = 0;

    tkl_bd_dbg_uart_init();

    while ((*p_tag != '\0') && (pos < 20)) {
        s_bd_dbg_buf[pos++] = *p_tag++;
    }
    s_bd_dbg_buf[pos++] = '0';
    s_bd_dbg_buf[pos++] = 'x';
    tkl_bd_dbg_hex_byte(v, &pos);
    s_bd_dbg_buf[pos++] = '\r';
    s_bd_dbg_buf[pos++] = '\n';

    tkl_uart_write(TUYA_UART_NUM_0, s_bd_dbg_buf, (UINT16_T)pos);
}

OPERATE_RET tkl_ble_gap_addr_set(TKL_BLE_GAP_ADDR_T CONST *p_addr)
{
    OPERATE_RET er_ret;
    OPERATE_RET wr_ret;
    UINT8_T rb[6] = {0};

    tkl_bd_dbg_mac("[BD] set in=", p_addr->addr);

    er_ret = tkl_flash_erase(flash_env.bdaddr_def_addr_abs, FLASH_ERASE_SECTOR_SIZE);
    wr_ret = tkl_flash_write(flash_env.bdaddr_def_addr_abs, p_addr->addr, 6);

    tkl_flash_read(flash_env.bdaddr_def_addr_abs, rb, 6);
    tkl_bd_dbg_val("[BD] er=", (UINT8_T)er_ret);
    tkl_bd_dbg_val("[BD] wr=", (UINT8_T)wr_ret);
    tkl_bd_dbg_mac("[BD] rd=", rb);

    memcpy(co_default_bdaddr.addr, p_addr->addr, 6);

    TKL_BLE_PRINTF("%s, type=%d mac=[%02X-%02X-%02X-%02X-%02X-%02X]", __func__, p_addr->type, \
                    p_addr->addr[5], p_addr->addr[4], p_addr->addr[3], \
                    p_addr->addr[2], p_addr->addr[1], p_addr->addr[0]);
    return OPRT_OK;
}

OPERATE_RET tkl_ble_gap_address_get(TKL_BLE_GAP_ADDR_T *p_addr)
{
    if (!p_addr) {
        return OPRT_INVALID_PARM;
    }

    // read the bdaddr from flash
    UINT8_T mac_addr[6];
    tkl_flash_read(flash_env.bdaddr_def_addr_abs, mac_addr, 6);

    {
        /* 临时排查用: 上电时 BD 扇区的原始内容 */
        tkl_bd_dbg_mac("[BD] get raw=", mac_addr);
    }

    p_addr->type = 0;
    //memcpy(p_addr->addr, co_default_bdaddr.addr, 6);
    memcpy(p_addr->addr, mac_addr, 6);
    //TKL_BLE_PRINTF("%s, type=%d mac=[%02X-%02X-%02X-%02X-%02X-%02X]", __func__,  p_addr->type, \
                    mac_addr[5], mac_addr[4], mac_addr[3], \
                    mac_addr[2], mac_addr[1], mac_addr[0]);
    return OPRT_OK;
}

OPERATE_RET tkl_ble_gap_adv_start(TKL_BLE_GAP_ADV_PARAMS_T CONST *p_adv_params)
{
    if (p_adv_params != NULL) {
        tkl_gap_adv_param.peer_addr.addr_type   = GAPM_STATIC_ADDR;
        tkl_gap_adv_param.type                  = GAPM_ADV_TYPE_LEGACY;
        tkl_gap_adv_param.disc_mode             = GAPM_ADV_MODE_GEN_DISC;
        tkl_gap_adv_param.filter_pol            = ADV_ALLOW_SCAN_ANY_CON_ANY;
        tkl_gap_adv_param.prim_cfg.adv_intv_min = p_adv_params->adv_interval_min;
        tkl_gap_adv_param.prim_cfg.adv_intv_max = p_adv_params->adv_interval_max;
        tkl_gap_adv_param.prim_cfg.chnl_map     = p_adv_params->adv_channel_map;
        tkl_gap_adv_param.prim_cfg.phy          = GAP_PHY_LE_1MBPS;
        tkl_gap_adv_param.prop                  = GAPM_ADV_PROP_UNDIR_CONN_MASK;
    }

    if (!tkl_ble_mgr_info.ble_stack_init_cmp) {
        // waiting beken ble stack init finish
        return OPRT_OK;
    }

#if (BOARD_BLE_MAX_CON_NUM == 1)
    if (tkl_ble_mgr_info.is_slave_connected) {
        tkl_ble_mgr_info.wanted_to_stop_adv = FALSE;
        TKL_BLE_PRINTF("device has already connected, after disconnect will restart adv");
        return OPRT_OK;
    }
#endif

    TKL_BLE_PRINTF("app_env.adv_state=%d", app_env.adv_state);
    if (app_env.adv_state == APP_ADV_STATE_STARTED) {
        // current is advertising, stop first.
        appm_stop_advertising();
        tkl_ble_mgr_info.is_adv_restart_after_stop_cb = TRUE;

        TKL_BLE_PRINTF("adv started, stop first");
    } else if (app_env.adv_state == APP_ADV_STATE_STARTING) {
        // when disonnect stack will restart adv, wait start ready, when started will call this function again.
        tkl_ble_mgr_info.is_adv_restart_need_update_param = TRUE;
        tkl_ble_mgr_info.is_adv_restart_after_stop_cb = TRUE;

        TKL_BLE_PRINTF("adv starting, waiting");
    } else if (app_env.adv_state == APP_ADV_STATE_IDLE) {
        // current adv is stop state
        if (!tkl_ble_mgr_info.is_advertising) {
            appm_create_advertising();
        } else {
            appm_stop_advertising();
        }

        tkl_ble_mgr_info.is_adv_restart_after_stop_cb = TRUE;
    } else if (app_env.adv_state == APP_ADV_STATE_CREATED) {
        // current is created state
        // disonnect, stack will control restart, so the state switch to APP_ADV_STATE_STARTING
        appm_delete_advertising();
        tkl_ble_mgr_info.is_adv_restart_after_stop_cb = TRUE;

        TKL_BLE_PRINTF("adv created, del first");
    } else if (app_env.adv_state == APP_ADV_STATE_STOPPING) {
        // current is stopping
    } else if (app_env.adv_state == APP_ADV_STATE_DELETE) {
        tkl_ble_mgr_info.is_adv_restart_after_stop_cb = TRUE;
    } else {
        // others adv state process.

        //appm_start_advertising();
        //TKL_BLE_PRINTF("~~~ start adv ~~~");
    }

    TKL_BLE_PRINTF("%s, intv=[%d-%d] chnl_map=[%d] adv_state=[%d]", __func__, \
                    tkl_gap_adv_param.prim_cfg.adv_intv_min, \
                    tkl_gap_adv_param.prim_cfg.adv_intv_max, \
                    tkl_gap_adv_param.prim_cfg.chnl_map, \
                    app_env.adv_state);
    return OPRT_OK;
}

OPERATE_RET tkl_ble_gap_adv_stop(VOID)
{
    TKL_BLE_PRINTF("%s, adv_state=%d", __func__, app_env.adv_state);

//    if (tkl_ble_mgr_info.is_slave_connected) {
//        for (UINT8_T idx=0; idx<BOARD_BLE_MAX_CON_NUM; idx++) {
//            if (tkl_conn_info[idx].role == TKL_BLE_ROLE_SERVER) {
//                appm_disconnect(idx);
//            }
//        }
//    }

    if (app_env.adv_state == APP_ADV_STATE_STARTED) {
        appm_stop_advertising();
        tkl_ble_mgr_info.is_adv_restart_after_stop_cb = FALSE;
    } else if (app_env.adv_state != APP_ADV_STATE_CREATED){
        tkl_ble_mgr_info.wanted_to_stop_adv = TRUE;
    }

    tkl_ble_mgr_info.is_advertising = FALSE;
    return OPRT_OK;
}

OPERATE_RET tkl_ble_gap_adv_force_restart(VOID)
{
    TKL_BLE_PRINTF("%s, adv_state=%d", __func__, app_env.adv_state);

    // 强制重建广播：清掉所有等待/中间标志，绕过 STOPPING/STARTING 等可能已经卡死的状态，
    // 直接走"删除所有 activity -> 重新创建广播"的路径。
    tkl_ble_mgr_info.is_adv_restart_need_update_param = FALSE;
    tkl_ble_mgr_info.wanted_to_stop_adv              = FALSE;
    tkl_ble_mgr_info.is_adv_restart_after_stop_cb    = TRUE;

    if (app_env.adv_state == APP_ADV_STATE_STARTED) {
        // 广播仍在运行(周期性重建会走到这里)：先正常停止，stop 完成回调里会自动
        // delete + create，不要对已启动的 activity 直接下发删除命令。
        appm_stop_advertising();
        return OPRT_OK;
    }

    tkl_ble_mgr_info.is_advertising                  = FALSE;

    // 先置 IDLE，保证 delete 完成回调(adv_del_evt)里的 create 能执行
    app_env.adv_state = APP_ADV_STATE_IDLE;
    appm_delete_advertising();

    return OPRT_OK;
}

BOOL_T tkl_ble_gap_adv_is_started(VOID)
{
    return (app_env.adv_state == APP_ADV_STATE_STARTED) ? TRUE : FALSE;
}

UINT8_T tkl_ble_gap_conn_num_get(VOID)
{
    return (UINT8_T)app_env.connum;
}

OPERATE_RET tkl_ble_gap_adv_rsp_data_set(TKL_BLE_DATA_T CONST *p_adv, TKL_BLE_DATA_T CONST *p_scan_rsp)
{
    // set adv data
    if ((p_adv != NULL) && (p_adv->length != 0)) {
        tkl_adv_data.len = p_adv->length;
        memcpy(tkl_adv_data.value, p_adv->p_data, p_adv->length);
    }

    // set scan resp data
    if ((p_scan_rsp != NULL) && (p_scan_rsp->length != 0)) {
        tkl_scan_rsp.len = p_scan_rsp->length;
        memcpy(tkl_scan_rsp.value, p_scan_rsp->p_data, tkl_scan_rsp.len);
    }

    if (tkl_ble_mgr_info.is_slave_connected) {
        TKL_BLE_PRINTF("adv data will be update next adv");
        return OPRT_OK;
    }

    //TKL_BLE_PRINTF("%s, adv_state=%d", __func__, app_env.adv_state);
    if (app_env.adv_state == APP_ADV_STATE_STARTED) {
        // current is advertising, stop first.
        appm_stop_advertising();
        tkl_ble_mgr_info.is_adv_restart_after_stop_cb = TRUE;

        TKL_BLE_PRINTF("adv started, stop first");
    } else if (app_env.adv_state == APP_ADV_STATE_SETTING_ADV_DATA || \
        app_env.adv_state == APP_ADV_STATE_SETTING_SCAN_RSP_DATA) {
        // set adv&rsp ing, waiting
    } else if (app_env.adv_state == APP_ADV_STATE_IDLE) {
        // current adv is stopped
    } else if (app_env.adv_state == APP_ADV_STATE_CREATED) {

    } else if (app_env.adv_state == APP_ADV_STATE_STOPPING) {
        // current is stopping
    }

    return OPRT_OK;
}

OPERATE_RET tkl_ble_gap_adv_rsp_data_update(TKL_BLE_DATA_T CONST *p_adv, TKL_BLE_DATA_T CONST *p_scan_rsp)
{
    tkl_ble_gap_adv_rsp_data_set(p_adv, p_scan_rsp);
    return OPRT_OK;
}

OPERATE_RET tkl_ble_gap_scan_start(TKL_BLE_GAP_SCAN_PARAMS_T CONST *p_scan_params)
{
#if TKL_BLUETOOTH_SUPPORT_SCAN
    if (p_scan_params == NULL) {
        TKL_BLE_PRINTF("scan params error");
        return OPRT_INVALID_PARM;
    }

    if (!tkl_ble_mgr_info.ble_stack_init_cmp) {
        // waiting beken ble stack init finish
        return OPRT_OK;
    }

//    if (tkl_ble_mgr_info.is_master_connected) {
//        TKL_BLE_PRINTF("scan param will be update next scan");
//        return OPRT_OK;
//    }

    TKL_BLE_PRINTF("app_env.scan_state=%d", app_env.scan_state);

    if (app_env.scan_state == APP_SCAN_STATE_STARTED) {
        // current is scanning.
        TKL_BLE_PRINTF("scan has started, continue");
    } else if (app_env.scan_state == APP_SCAN_STATE_STARTING || app_env.scan_state == APP_SCAN_STATE_CREATING) {
        TKL_BLE_PRINTF("scan starting, waiting");
    } else if (app_env.scan_state == APP_SCAN_STATE_IDLE) {
        TKL_BLE_PRINTF("create scanning");
        appm_create_scaning();
    } else if (app_env.scan_state == APP_SCAN_STATE_CREATED) {
        TKL_BLE_PRINTF("start scanning, inv: %d, wd: %d", p_scan_params->interval, p_scan_params->window);
        appm_start_scaning_with_param(p_scan_params->interval, p_scan_params->window);
    } else if (app_env.scan_state == APP_SCAN_STATE_STOPPING) {
        // current is stopping
        TKL_BLE_PRINTF("scan is stopping");
    } else {

        //appm_start_advertising();
        TKL_BLE_PRINTF("~~~ start scan ~~~");
    }

    return OPRT_OK;
#else
    return OPRT_NOT_SUPPORTED;
#endif
}

OPERATE_RET tkl_ble_gap_scan_stop(VOID)
{
#if TKL_BLUETOOTH_SUPPORT_SCAN
    appm_stop_scaning();
    TKL_BLE_PRINTF("~~~ stop scan ~~~");
    return OPRT_OK;
#else
    return OPRT_NOT_SUPPORTED;
#endif
}

OPERATE_RET tkl_ble_gap_connect(TKL_BLE_GAP_ADDR_T CONST *p_peer_addr, TKL_BLE_GAP_SCAN_PARAMS_T CONST *p_scan_params, TKL_BLE_GAP_CONN_PARAMS_T CONST *p_conn_params)
{
    if (p_peer_addr == NULL) {
        return OPRT_INVALID_PARM;
    }

    if (p_conn_params == NULL) {
        return OPRT_INVALID_PARM;
    }

    s_con_req_bdaddr.addr_type = p_peer_addr->type;
    memcpy(s_con_req_bdaddr.addr.addr, p_peer_addr->addr, 6);

    s_conn_req_param.intv_min   = p_conn_params->conn_interval_min;
    s_conn_req_param.intv_max   = p_conn_params->conn_interval_max;
    s_conn_req_param.latency    = p_conn_params->conn_latency;
    s_conn_req_param.time_out   = p_conn_params->conn_sup_timeout;

    TKL_BLE_PRINTF("tkl_ble_gap_connect, adv type:%d", s_con_req_bdaddr.addr_type);
    TKL_BLE_HEXDUMP("adv addr:", s_con_req_bdaddr.addr.addr, 6);

    if (tkl_ble_mgr_info.is_master_connected) {
        TKL_BLE_PRINTF("master is connected, can not start a new connect");
        tkl_ble_mgr_info.is_master_reconn_after_disconn_cb = TRUE;
        return OPRT_COM_ERROR;
    }

    appm_start_connecting_with_param(s_con_req_bdaddr, s_conn_req_param);
    return OPRT_OK;
}

OPERATE_RET tkl_ble_gap_disconnect(USHORT_T conn_handle, UCHAR_T hci_reason)
{
    INT8_T conn_idx = conn_handle; //the conn_handle is actually conn_idx
//    conn_idx = tkl_ble_get_conn_idx_by_conhdl(conn_handle);
//    if (conn_idx < 0) {
//        TKL_BLE_PRINTF("tkl_ble_gap_disconnect, invalid handle:%d", conn_handle);
//        return OPRT_INVALID_PARM;
//    }

    if (tkl_conn_info[conn_idx].connect_stu) {
        TKL_BLE_PRINTF("tkl_ble_gap_disconnect, connect idx: %d, handle:0x%x", conn_idx, conn_handle);
        appm_disconnect(conn_idx);
    } else {
        TKL_BLE_PRINTF("tkl_ble_gap_disconnect, invalid handle:%d, role:%d", conn_handle, tkl_conn_info[conn_idx].role);
    }
    return OPRT_OK;
}

OPERATE_RET tkl_ble_gap_conn_param_update(USHORT_T conn_handle, TKL_BLE_GAP_CONN_PARAMS_T CONST *p_conn_params)
{
    if (conn_handle == 0xFFFF || !p_conn_params) {
        return OPRT_INVALID_PARM;
    }

    // Check if the link layer has established connection.
    if (!tkl_ble_mgr_info.is_master_connected && !tkl_ble_mgr_info.is_slave_connected) {
        return OPRT_NOT_SUPPORTED;
    }

    struct gapc_conn_param conn_param = {
        .intv_min   = p_conn_params->conn_interval_min,
        .intv_max   = p_conn_params->conn_interval_max,
        .latency    = p_conn_params->conn_latency,
        .time_out   = p_conn_params->conn_sup_timeout,
    };

    appm_update_param(&conn_param);
    return OPRT_OK;
}

OPERATE_RET tkl_ble_gap_tx_power_set(UCHAR_T role, INT32_T tx_power)
{
    return OPRT_NOT_SUPPORTED;
}

OPERATE_RET tkl_ble_gap_rssi_get(USHORT_T conn_handle)
{
    return OPRT_NOT_SUPPORTED;
}

OPERATE_RET tkl_ble_gatts_service_add(TKL_BLE_GATTS_PARAMS_T *p_service)
{
    if (p_service == NULL || \
        p_service->p_service == NULL || \
        p_service->p_service->p_char == NULL) {
        return OPRT_INVALID_PARM;
    }

    // noticed. The adding of the Tuya BLE service has been implemented at the lower level,
    // so there is no need to interface or implement it here.
    for (UINT32_T idx=0; idx<p_service->svc_num; idx++) {
        // Add the service.
        p_service->p_service->handle = 0x0011;

        // Add Characteristic.
        TKL_BLE_CHAR_PARAMS_T *p_char = p_service->p_service->p_char;
        for (UINT32_T idx=0; idx<p_service->p_service->char_num; idx++) {
            if (idx == 0) {
                p_char->handle = 0x0015;
            } else {
                p_char->handle = 0x0019;
            }
            p_char++;
        }
    }

    return OPRT_OK;
}

OPERATE_RET tkl_ble_gatts_value_set(USHORT_T conn_handle, USHORT_T char_handle, UCHAR_T *p_data, USHORT_T length)
{
    return OPRT_NOT_SUPPORTED;
}

OPERATE_RET tkl_ble_gatts_value_get(USHORT_T conn_handle, USHORT_T char_handle, UCHAR_T *p_data, USHORT_T length)
{
    return OPRT_NOT_SUPPORTED;
}

OPERATE_RET tkl_ble_gatts_value_notify(USHORT_T conn_handle, USHORT_T char_handle, UCHAR_T *p_data, USHORT_T length)
{
    if (NULL == p_data || 0 == length) {
        return OPRT_INVALID_PARM;
    }

    if (gatt_send_queue_full()) {
        return OPRT_EXCEED_UPPER_LIMIT;
    }

    // gatt notify data inqueue
    tkl_gatt_ntf_data[s_notify_write].conn_handle = conn_handle;
    tkl_gatt_ntf_data[s_notify_write].len = length;
    memcpy(tkl_gatt_ntf_data[s_notify_write].data, p_data, length);
    s_notify_write = gatt_send_queue_next_index(s_notify_write);
    //TKL_BLE_PRINTF("%s, write=%d finish=%d", __func__, s_notify_write, s_notify_finish);

    if (tkl_ble_gatt_evt_func != NULL) {
        TKL_BLE_GATT_PARAMS_EVT_T gatt_param = {0};

        gatt_param.type = TKL_BLE_GATT_EVT_NOTIFY_TX;
        gatt_param.conn_handle = conn_handle;
        gatt_param.result = OPRT_OK;
        gatt_param.gatt_event.notify_result.char_handle = char_handle;
        gatt_param.gatt_event.notify_result.result = OPRT_OK;
        tkl_ble_gatt_evt_func(&gatt_param);
    }

    return OPRT_OK;
}

OPERATE_RET tkl_ble_gatts_value_indicate(USHORT_T conn_handle, USHORT_T char_handle, UCHAR_T *p_data, USHORT_T length)
{
    return OPRT_NOT_SUPPORTED;
}

OPERATE_RET tkl_ble_gatts_exchange_mtu_reply(USHORT_T conn_handle, USHORT_T server_rx_mtu)
{
    TKL_BLE_PRINTF("%s: not supported", __func__);
    return OPRT_NOT_SUPPORTED;
}

OPERATE_RET tkl_ble_gattc_all_service_discovery(USHORT_T conn_handle)
{
    TKL_BLE_PRINTF("%s, conidx: %d", __func__, conn_handle);
    sdp_service_status_reset(0);
    sdp_service_status_reset(1);
    ke_state_set(KE_BUILD_ID(TASK_APP,conn_handle), APPC_SDP_DISCOVERING);
//    sdp_discover_all_service(app_env.conidx);

    uint8_t tuya_svc_uuid_3[2] = {0x10, 0x19};
    sdp_discover_service(conn_handle, tuya_svc_uuid_3, sizeof(tuya_svc_uuid_3));
    uint8_t tuya_svc_uuid[2] = {0x50, 0xFD};
    sdp_discover_service(conn_handle, tuya_svc_uuid, sizeof(tuya_svc_uuid));

    return OPRT_OK;
}

OPERATE_RET tkl_ble_gattc_all_char_discovery(USHORT_T conn_handle, USHORT_T start_handle, USHORT_T end_handle)
{
    TKL_BLE_PRINTF("%s", __func__);
    return OPRT_OK;
}

OPERATE_RET tkl_ble_gattc_char_desc_discovery(USHORT_T conn_handle, USHORT_T start_handle, USHORT_T end_handle)
{
    TKL_BLE_PRINTF("%s", __func__);
    return OPRT_OK;
}

OPERATE_RET tkl_ble_gattc_write_without_rsp(USHORT_T conn_handle, USHORT_T char_handle, UCHAR_T *p_data, USHORT_T length)
{
//    TKL_BLE_PRINTF("%s, conn_handle:0x%x, char_handle:0x%x", __func__, conn_handle, char_handle);
//    TKL_BLE_HEXDUMP("gattc data:", p_data, length);

    appc_write_service_data_req(conn_handle,char_handle,length,p_data);
    return OPRT_OK;
}

OPERATE_RET tkl_ble_gattc_write(USHORT_T conn_handle, USHORT_T char_handle, UCHAR_T *p_data, USHORT_T length)
{
    TKL_BLE_PRINTF("%s: not supported", __func__);
    return OPRT_NOT_SUPPORTED;
}

OPERATE_RET tkl_ble_gattc_read(USHORT_T conn_handle, USHORT_T char_handle)
{
    TKL_BLE_PRINTF("%s: not supported", __func__);
    return OPRT_NOT_SUPPORTED;
}

OPERATE_RET tkl_ble_gattc_exchange_mtu_request(USHORT_T conn_handle, USHORT_T client_rx_mtu)
{
    TKL_BLE_PRINTF("%s: not supported", __func__);
    return OPRT_NOT_SUPPORTED;
}

OPERATE_RET tkl_ble_vendor_command_control(USHORT_T opcode, VOID_T *user_data, USHORT_T data_len)
{
    TKL_BLE_PRINTF("%s, opcode: 0x%x", __func__, opcode);
    TKL_BLE_HEXDUMP("opr data:", user_data, data_len);
    if (opcode == 0x200) {
        UINT8_T *data_ptr = (UINT8_T *)user_data;
        UINT16_T conn_idx = 0;

        if (data_ptr == NULL || data_len < (2 + sizeof(struct gatt_client_handle_info))) {
            TKL_BLE_PRINTF("serv disc filter: invalid data, len:%d", data_len);
            return OPRT_INVALID_PARM;
        }

        /*
         * First two bytes are the connection index carried by the central
         * library. Do NOT use the global app_env.conidx: with two links
         * (gateway + lock) it can be overwritten by the gateway connection or
         * by a connection parameter update, which registers the lock service
         * handles on the wrong link.
         */
        conn_idx = (UINT16_T)(data_ptr[0] | (data_ptr[1] << 8));
        TKL_BLE_PRINTF("serv disc filter, payload conn_idx:%d, app_env.conidx:%d", conn_idx, app_env.conidx);
        sdp_info_direct_register((UINT8_T)conn_idx, (struct gatt_client_handle_info*)(data_ptr+2));
        return OPRT_OK;
    } else if (opcode == 0x201) {
        appm_stop_connencting();
        tkl_ble_mgr_info.is_master_reconn_after_disconn_cb = FALSE;
        return OPRT_OK;
    }

    return OPRT_NOT_SUPPORTED;
}

OPERATE_RET tkl_ble_gap_ext_adv_create(TKL_BLE_GAP_EXT_ADV_T *p_ext_adv)
{
    TKL_BLE_PRINTF("%s: not supported", __func__);
    return OPRT_NOT_SUPPORTED;
}

OPERATE_RET tkl_ble_gap_ext_adv_config(TKL_BLE_GAP_EXT_ADV_T ext_adv, TKL_BLE_GAP_EXT_ADV_PARAMS_T CONST *p_adv_params, 
                                       TKL_BLE_DATA_T CONST *p_adv_data, TKL_BLE_DATA_T CONST *p_scan_rsp)
{
    return OPRT_NOT_SUPPORTED;
}

OPERATE_RET tkl_ble_gap_ext_adv_start(TKL_BLE_GAP_EXT_ADV_T ext_adv)
{
    return OPRT_NOT_SUPPORTED;
}

OPERATE_RET tkl_ble_gap_ext_adv_stop(TKL_BLE_GAP_EXT_ADV_T ext_adv)
{
    return OPRT_NOT_SUPPORTED;
}

OPERATE_RET tkl_ble_gap_ext_adv_delete(TKL_BLE_GAP_EXT_ADV_T ext_adv)
{
    return OPRT_NOT_SUPPORTED;
}

OPERATE_RET tkl_ble_gap_ext_adv_clear(void)
{
    return OPRT_NOT_SUPPORTED;
}

uint16_t tkl_ble_gap_ext_adv_get_max_data_length(void)
{
    return OPRT_NOT_SUPPORTED;
}

uint8_t tkl_ble_gap_ext_adv_get_support_number(void)
{
    return OPRT_NOT_SUPPORTED;
}

