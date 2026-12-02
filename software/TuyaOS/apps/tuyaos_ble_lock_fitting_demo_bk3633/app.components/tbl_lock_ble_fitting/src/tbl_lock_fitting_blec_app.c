/**
 * @file tbl_lock_fitting_blec_app.c
 * @brief This is tbl_lock_fitting_blec_app file
 * @version 1.0
 * @date 2021-09-10
 *
 * @copyright Copyright 2021-2023 Tuya Inc. All Rights Reserved.
 *
 */

#include "tbl_lock_fitting_blec_app.h"
#include "tdl_lock_port.h"

/***********************************************************************
 ********************* constant ( macro and enum ) *********************
 **********************************************************************/
#define MASTER_RANDOM_NUM_LEN         ( 8 )

typedef enum {
    BLEC_OPRT_SUCCESS = 0,

    BLEC_OPRT_NO_BOND_DEV,
    BLEC_OPRT_TIMEOUT_SCAN,
    BLEC_OPRT_TIMEOUT_GAP_CONN,
    BLEC_OPRT_TIMEOUT_SESSION,
    BLEC_OPRT_OPEN_LOCK_FAILED, //!< DP71, lock reply state failed.
} blec_app_oprt_result_t;

/***********************************************************************
 ********************* struct ******************************************
 **********************************************************************/
#pragma pack(1)
typedef struct {
    UINT8_T  op_code;
    UINT16_T master_id;
    UINT8_T  random[MASTER_RANDOM_NUM_LEN];
    UINT16_T slave_id;
    UINT8_T  device_id[DEVICE_ID_LEN];
    UINT8_T  login_key[LOGIN_KEY_V2_LEN];
} passthrough_data_t;

typedef struct {
    UINT8_T  op_code;
    UINT16_T master_id;
    UINT8_T  random[MASTER_RANDOM_NUM_LEN];
    UINT16_T slave_id;
    UINT8_T  result;
} passthrough_result_t;
#pragma pack()

/***********************************************************************
 ********************* variable ****************************************
 **********************************************************************/
STATIC UINT8_T ble_scan_state = FALSE;
STATIC TAL_BLE_ADDR_T bypass_peer_addr;
STATIC INT32_T scan_need_match_slaveid = DEFAULT_MATCH_SLAVEID;

STATIC fitting_app_mgt_type fitting_app_mgt_data = {0};

//STATIC dp71_pv3_t dp71_cmd_pv3;
//STATIC dp71_pv4_t dp71_cmd_pv4;
STATIC dp71_pv_t dp71_pv = {0};

STATIC blec_oprt_timeout_period_t blec_oprt_timeout_period = {8000, 8000, 8000, 8000};

/***********************************************************************
 ********************* function ****************************************
 **********************************************************************/

TUYA_WEAK_ATTRIBUTE OPERATE_RET tbl_lock_del_ekeys_under_slave_id(UINT16_T slave_id)
{   
    return OPRT_NOT_SUPPORTED;
}

STATIC UINT8_T lock_fitting_add_handler(BOOL_T is_support_v2, VOID_T *buf, UINT32_T size)
{
    OPERATE_RET ret;
    UINT8_T result;
    passthrough_data_t *cmd = buf;
    UINT8_T key[16] = {0};
    UINT8_T iv[16] = {0};
    UINT8_T decrypt_key[32] = {0};
    blec_bond_slave_info_t slave_node;
    memset(&slave_node, 0, SIZEOF(blec_bond_slave_info_t));

    tal_util_reverse_byte(&cmd->master_id, 2);
    tal_util_reverse_byte(&cmd->slave_id, 2);

    if (!is_support_v2) {
        memcpy(key, tuya_ble_current_para.sys_settings.login_key, LOGIN_KEY_LEN);
        tuya_ble_aes128_cbc_decrypt(key, iv, cmd->login_key, 16, decrypt_key);
        tbl_lock_log_hexdump_info("decrypt_data(v1)", decrypt_key, 16);

        slave_node.info.pv.bits.v2_support = 0;
        slave_node.info.pv.bits.v2_enable = 0;
        slave_node.info.slave_id = cmd->slave_id;
        memcpy(slave_node.info.device_id, cmd->device_id, DEVICE_ID_LEN);
        memcpy(slave_node.info.login_key, decrypt_key, LOGIN_KEY_LEN);
        memset(slave_node.info.secret_key, 0x00, SECRET_KEY_LEN);
    } else {
        memcpy(key, tuya_ble_current_para.sys_settings.login_key_v2, LOGIN_KEY_V2_LEN);
        memcpy(iv, tuya_ble_current_para.sys_settings.secret_key, SIZEOF(iv));
        tuya_ble_aes128_cbc_decrypt(key, iv, cmd->login_key, 32, decrypt_key);
        tbl_lock_log_hexdump_info("decrypt_data(v2)", decrypt_key, 32);

        slave_node.info.pv.bits.v2_support = 1;
        slave_node.info.pv.bits.v2_enable = 1;
        slave_node.info.slave_id = cmd->slave_id;
        memcpy(slave_node.info.device_id, cmd->device_id, DEVICE_ID_LEN);
        memcpy(slave_node.info.login_key, decrypt_key, LOGIN_KEY_V2_LEN);
        memcpy(slave_node.info.secret_key, &decrypt_key[16], SECRET_KEY_LEN);
    }

    // scene: the same device_id, but the slave_id is different, do update operate
    // need to delete the ekeys associated with the original slave_id.
    INT32_T idx = tbl_blec_bond_info_search(SEARCH_BY_DEVICE_ID, slave_node.info.device_id);
    if (idx >= 0) {
        if (bond_slave_info[idx].info.slave_id != slave_node.info.slave_id) {
            tbl_lock_log_info("same device_id, but diff slave_id");
            tbl_lock_del_ekeys_under_slave_id(bond_slave_info[idx].info.slave_id);
        }
    }

    // storage bond node(slave) info
    ret = tbl_blec_bond_info_save(&slave_node);
    if (ret == OPRT_OK) {
        result = 0;
    } else if (ret == OPRT_NOT_FOUND) {
        result = 3;
    } else {
        result = 1;
    }

    // storage bond (master) info
    if (bond_master_info.info.master_id != cmd->master_id || \
        memcmp(bond_master_info.info.master_rand, cmd->random, MASTER_RANDOM_NUM_LEN) != 0) {
        bond_master_info.info.master_id = cmd->master_id;
        memcpy(bond_master_info.info.master_rand, cmd->random, MASTER_RANDOM_NUM_LEN);

        tbl_lock_log_info("update master info");
        ret = tbl_blec_bond_master_info_save(&bond_master_info);
        if (ret != OPRT_OK) {
            result = 1;
        }
    }

    return result;
}

STATIC UINT8_T lock_fitting_del_handler(BOOL_T is_support_v2, VOID_T *buf, UINT32_T size)
{
    passthrough_data_t *cmd = buf;

    tal_util_reverse_byte(&cmd->master_id, 2);
    tal_util_reverse_byte(&cmd->slave_id, 2);

    OPERATE_RET ret = tbl_blec_bond_info_delete(SEARCH_BY_SLAVE_ID, &cmd->slave_id);
    if (ret != OPRT_OK) {
        return 0; //!< not find also means success
    }

    //!< delete ekeys under the salveid.
    tbl_lock_del_ekeys_under_slave_id(cmd->slave_id);

    return 0;
}

OPERATE_RET tbl_lock_fitting_blec_app_passthrough_data_handler(VOID_T *buf, UINT32_T size)
{
    if (!buf || size == 0) {
        return OPRT_INVALID_PARM;
    }

    passthrough_data_t *cmd = buf;
    passthrough_result_t rsp;

    tbl_lock_log_hexdump_info("recv passthrough data", (VOID_T *)cmd, size);
    memcpy(&rsp, cmd, SIZEOF(passthrough_result_t));
    rsp.result = 0x00;

    BOOL_T support_v2 = (size > 45) ? TRUE : FALSE; // v1=45 v2=(45+16)
    UINT16_T slave_id = cmd->slave_id;
    tbl_lock_log_info("operate slave id=[%d], opcode=[%d], support_v2=[%d]", BSWAP_16(slave_id), cmd->op_code, support_v2);

    if (cmd->op_code == 0) {
        rsp.result = lock_fitting_add_handler(support_v2, cmd, size);
    } else if (cmd->op_code == 1) {
        rsp.result = lock_fitting_del_handler(support_v2, cmd, size);
    } else {
        rsp.result = 0x02;
    }

    tbl_lock_log_info("%s, result=%d", __func__, rsp.result);
    tuya_ble_data_passthrough((UINT8_T *)&rsp, SIZEOF(passthrough_result_t));

    return OPRT_OK;
}

STATIC OPERATE_RET tbl_blec_app_transfer_dp71_to_lock(UINT16_T conn_handle, fitting_oprt_lock_info_t *oprt_info)
{
    UINT32_T rsp_len;

    BLEC_CHECK_CONN_HANDLE(conn_handle);
    BLEC_DEV_MANAGE_T *dev_node = BLEC_GET_DEV_MGR_NODE_INFO(conn_handle);
    BLEC_ACCESS_INFO_T *access_info = BLEC_GET_DVE_ACCESS_INFO(conn_handle);

    UINT8_T pv = access_info->crypt_para.major_version;
    UINT16_T slave_id = tbl_blec_bond_info_search(SEARCH_BY_PEER_ADDR_RETURN_SLAVE_ID, &dev_node->peer_info.peer_addr);
    UINT16_T master_id = bond_master_info.info.master_id;
    
    if (pv == TBL_BLEC_PROTOCOL_VERSION_V3) {
        dp71_pv.cmd_pv3.dp_id = 71;
        dp71_pv.cmd_pv3.dp_type = 0;
        dp71_pv.cmd_pv3.dp_data_len = 18 + oprt_info->oprt_meth_info_len;
        dp71_pv.cmd_pv3.cmd.master_id = BSWAP_16(master_id);
        dp71_pv.cmd_pv3.cmd.slave_id = BSWAP_16(slave_id);

        memcpy(dp71_pv.cmd_pv3.cmd.master_srand, bond_master_info.info.master_rand, MASTER_RANDOM_NUM_LEN);
        dp71_pv.cmd_pv3.cmd.operation = oprt_info->operation;
        dp71_pv.cmd_pv3.cmd.timestamp = BSWAP_32(oprt_info->oprt_timestamp);
        dp71_pv.cmd_pv3.cmd.open_meth = oprt_info->oprt_meth;
        memcpy(dp71_pv.cmd_pv3.cmd.open_meth_info, oprt_info->oprt_meth_info, oprt_info->oprt_meth_info_len);

        rsp_len = dp71_pv.cmd_pv3.dp_data_len + 3;

        tbl_lock_log_info("open_meth_info len: %d", oprt_info->oprt_meth_info_len);
        tbl_lock_log_hexdump_info("====> DP71 PV3", (UINT8_T *)&dp71_pv.cmd_pv3, rsp_len);
        return tbl_blec_command_transfer_dp(conn_handle, pv, (UINT8_T *)&dp71_pv.cmd_pv3, rsp_len);
    } else {
        dp71_pv.cmd_pv4.dp_id = 71;
        dp71_pv.cmd_pv4.dp_type = 0;
        dp71_pv.cmd_pv4.dp_data_len = 18 + oprt_info->oprt_meth_info_len;
        dp71_pv.cmd_pv4.cmd.master_id = BSWAP_16(master_id);
        dp71_pv.cmd_pv4.cmd.slave_id = BSWAP_16(slave_id);

        memcpy(dp71_pv.cmd_pv4.cmd.master_srand, bond_master_info.info.master_rand, MASTER_RANDOM_NUM_LEN);
        dp71_pv.cmd_pv4.cmd.operation = oprt_info->operation;
        dp71_pv.cmd_pv4.cmd.timestamp = BSWAP_32(oprt_info->oprt_timestamp);
        dp71_pv.cmd_pv4.cmd.open_meth = oprt_info->oprt_meth;
        memcpy(dp71_pv.cmd_pv4.cmd.open_meth_info, oprt_info->oprt_meth_info, oprt_info->oprt_meth_info_len);

        rsp_len = dp71_pv.cmd_pv4.dp_data_len + 4;
        tal_util_reverse_byte(&dp71_pv.cmd_pv4.dp_data_len, SIZEOF(UINT16_T));

        tbl_lock_log_info("open_meth_info, type: %s, len: %d", ((oprt_info->operation == 0) ? "close": "open"), oprt_info->oprt_meth_info_len);
        tbl_lock_log_hexdump_info("====> DP71 PV4+", (UINT8_T *)&dp71_pv.cmd_pv4, rsp_len);
        return tbl_blec_command_transfer_dp(conn_handle, pv, (UINT8_T *)&dp71_pv.cmd_pv4, rsp_len);
    }
}

STATIC OPERATE_RET tbl_blec_app_oprt_result(blec_app_oprt_result_t result)
{
    tbl_lock_log_info("====> oprt finish, result=[%d]", result);

    if (result == BLEC_OPRT_SUCCESS && fitting_app_mgt_data.multiple_open_flag) {
        // do nothing, continue scan to connect another dev
    } else {
        memset(&bypass_peer_addr, 0, SIZEOF(TAL_BLE_ADDR_T));
    }

    fitting_app_mgt_data.multiple_open_flag = FALSE;
    return OPRT_OK;
}

STATIC OPERATE_RET tbl_blec_app_adv_report(TAL_BLE_ADDR_T peer_addr, UINT8_T *device_id, UINT8_T pv)
{
    INT32_T idx = -1;
    BOOL_T find_match_peer = FALSE;

    if (!ble_scan_state) {
        tbl_lock_log_info("scan already stop, ignore the adv report");
        return OPRT_COM_ERROR;
    }

    if (tal_util_buffer_value_is_all_x((UINT8_T *)&bypass_peer_addr, SIZEOF(TAL_BLE_ADDR_T), 0) != TRUE) {
        if (memcmp(&peer_addr, &bypass_peer_addr, SIZEOF(TAL_BLE_ADDR_T)) == 0) {
            tbl_lock_log_hexdump_info("bypass mac", bypass_peer_addr.addr, 6);
            return OPRT_COM_ERROR;
        }
    }

    //tbl_lock_log_info("adv report, mac=[%02X:%02X:%02X:%02X:%02X:%02X type:%d] pv=%d device_id=[%s]", \
                peer_addr.addr[5], peer_addr.addr[4], peer_addr.addr[3], \
                peer_addr.addr[2], peer_addr.addr[1], peer_addr.addr[0], \
                peer_addr.type, pv, device_id);

    if (device_id == NULL) {
        idx = tbl_blec_bond_info_search(SEARCH_BY_PEER_ADDR, &peer_addr);
        if (idx >= 0) {
            if ((scan_need_match_slaveid < 0) || \
                (scan_need_match_slaveid == 0xFFFF) || \
                (scan_need_match_slaveid == tbl_blec_bond_info_get_slaveid_by_idx(idx))) {
                find_match_peer = TRUE;
            }
        }
    } else {
        idx = tbl_blec_bond_info_search(SEARCH_BY_DEVICE_ID, device_id);
        if (idx >= 0) {
            // update bond slave peer addr info
            tbl_blec_bond_info_update_peer_addr(idx, peer_addr, pv);

            if ((scan_need_match_slaveid < 0) || \
                (scan_need_match_slaveid == 0xFFFF) || \
                (scan_need_match_slaveid == tbl_blec_bond_info_get_slaveid_by_idx(idx))) {
                find_match_peer = TRUE;
            }
        }
    }

    if (find_match_peer) {
        tbl_blec_scan_stop();
        ble_scan_state = FALSE;
        tbl_blec_oprt_scan_timeout_timer_stop();

        tbl_lock_log_info("adv report, mac=[%02X:%02X:%02X:%02X:%02X:%02X type:%d] pv=%d device_id=[%s]", \
                peer_addr.addr[5], peer_addr.addr[4], peer_addr.addr[3], \
                peer_addr.addr[2], peer_addr.addr[1], peer_addr.addr[0], \
                peer_addr.type, pv, device_id);

        // request connect
        TAL_BLE_ADDR_T peer_ble_addr;
        memset(&peer_ble_addr, 0, SIZEOF(TAL_BLE_ADDR_T));
        memcpy(&peer_ble_addr, &peer_addr, SIZEOF(TAL_BLE_ADDR_T));

        TAL_BLE_CONN_PARAMS_T conn_params;
        conn_params.min_conn_interval    = 20*4/5;
        conn_params.max_conn_interval    = 25*4/5;
        conn_params.latency              = 0;
        conn_params.conn_sup_timeout     = 5000/10;
        conn_params.connection_timeout   = blec_oprt_timeout_period.gap_connect_timeout_period/10;
        tbl_blec_evt_ctrl_connect_request(peer_ble_addr, &conn_params);
    }

    return OPRT_OK;
}

STATIC OPERATE_RET tbl_blec_app_oprt_timeout(UINT16_T conn_handle, BLEC_OPRT_TIMEOUT_EVT_T event)
{
    tbl_lock_log_info("blec oprt timeout, conn_handle=%X, evt=%s", conn_handle, (event == 0)? "scan": ((event == 1)? "conn": "session"));

    switch (event) {
        case BLEC_OPRT_TIMEOUT_EVT_SCAN: {
            //!< scan timeout, we control scan stop
            tbl_blec_scan_stop();
            ble_scan_state = FALSE;

            tbl_blec_app_oprt_result(BLEC_OPRT_TIMEOUT_SCAN);
        } break;

        case BLEC_OPRT_TIMEOUT_EVT_GAP_CONNECT: {
            //!< the current connection operation has been canceled, no need to control again
            tal_ble_vendor_command_control(BLEC_VENDOR_OPCODE_CANCEL_CONNECTING, NULL, 0);
            tbl_blec_app_oprt_result(BLEC_OPRT_TIMEOUT_GAP_CONN);
        } break;

        case BLEC_OPRT_TIMEOUT_EVT_SESSION_COMMUNICATE: {
            //!< session communicate timeout
            tbl_blec_evt_ctrl_common(conn_handle, BLEC_EVT_GATT_DISCONNECT_REQ, OPRT_OK);

            fitting_app_mgt_data.pre_conn_status = APP_PRE_CONN_DISCONNECTING;
            tbl_blec_app_oprt_result(BLEC_OPRT_TIMEOUT_SESSION);
        } break;

        default: {

        } break;
    }

    return OPRT_OK;
}

STATIC OPERATE_RET tbl_blec_app_device_status(TAL_BLE_PEER_INFO_T peer_info, TBL_BLEC_DEVICE_STATUS_E status)
{
    //tbl_lock_log_info("%s, conn_handle=%d, state=%d", __func__, peer_info.conn_handle, status);

    switch (status) {
        case BLEC_DEV_STATUS_GATT_CONNECTED: {
            //!< start session communicate timeout timer
            tbl_blec_oprt_session_timeout_timer_reset(peer_info.conn_handle, blec_oprt_timeout_period.session_timeout_period);
        } break;

        case BLEC_DEV_STATUS_GATT_CONNECTED_DISCOVERY: {

        } break;

        case BLEC_DEV_STATUS_REBIND_SUCCESS: {
            if (fitting_app_mgt_data.pre_conn_status == APP_PRE_CONN_CONNECTING) {
                fitting_app_mgt_data.pre_conn_status = APP_PRE_CONN_CONNECTED;
                //!< start session communicate timeout timer
                tbl_lock_log_info("dev status rebind success, conn_handle[0x%x], period[%d]", peer_info.conn_handle, blec_oprt_timeout_period.pre_conn_timeout_period);
                tbl_blec_oprt_session_timeout_timer_reset(peer_info.conn_handle, blec_oprt_timeout_period.pre_conn_timeout_period);
                fitting_app_mgt_data.pre_conn_handle = peer_info.conn_handle;
            } else {
                //!< send open lock dp to peer
                tbl_lock_log_info("====> rebind success, send DP71, conn_handle[0x%x], pre_conn_status[%d]", peer_info.conn_handle, fitting_app_mgt_data.pre_conn_status);
                tbl_blec_app_transfer_dp71_to_lock(peer_info.conn_handle, &fitting_app_mgt_data.oprt_info);
            }
        } break;

        case BLEC_DEV_STATUS_REBIND_FAIL: {

        } break;

        case BLEC_DEV_STATUS_GATT_DISCONNECTED: {
            fitting_app_mgt_data.pre_conn_status = APP_PRE_CONN_IDLE;
        } break;

        default:
            break;
    }

    return OPRT_OK;
}

STATIC OPERATE_RET tbl_blec_app_dp_parse(UINT16_T conn_handle, BLEC_DATA_T *p_notify)
{
    UINT8_T dp_id = p_notify->p_data[0];
    tbl_lock_log_info("recv dp data from conn hdl=[%d], dpid=[%d]", conn_handle, dp_id);

    BLEC_CHECK_CONN_HANDLE(conn_handle);

    if (dp_id == 71) {
        // process slave resp result
        BLEC_ACCESS_INFO_T *access_info = BLEC_GET_DVE_ACCESS_INFO(conn_handle);
        UINT8_T pv = access_info->crypt_para.major_version;
        blec_app_oprt_result_t result;

        if (pv == TBL_BLEC_PROTOCOL_VERSION_V3) {
            result = (p_notify->p_data[21] == 0) ? BLEC_OPRT_SUCCESS : BLEC_OPRT_OPEN_LOCK_FAILED;
        } else {
            result = (p_notify->p_data[22] == 0) ? BLEC_OPRT_SUCCESS : BLEC_OPRT_OPEN_LOCK_FAILED;
        }

        //!< operate finish, stop the session timer then control disconnect.
        tbl_blec_oprt_session_timeout_timer_stop(conn_handle);
        tbl_blec_evt_ctrl_common(conn_handle, BLEC_EVT_GATT_DISCONNECT_REQ, OPRT_OK);

        //!< multiple open lock, remember the MAC address of this operation object
        if (result == BLEC_OPRT_SUCCESS && fitting_app_mgt_data.multiple_open_flag) {
            TAL_BLE_PEER_INFO_T *peer_info = BLEC_GET_DVE_PEER_INFO(conn_handle);
            memset(&bypass_peer_addr, 0, SIZEOF(TAL_BLE_ADDR_T));
            memcpy(&bypass_peer_addr, &peer_info->peer_addr, SIZEOF(TAL_BLE_ADDR_T));
            tbl_lock_log_hexdump_info("bypass mac", bypass_peer_addr.addr, 6);

            tbl_lock_fitting_blec_app_connect_policy(DEFAULT_MATCH_SLAVEID);
        } else {
            memset(&bypass_peer_addr, 0, SIZEOF(TAL_BLE_ADDR_T));
        }

        tbl_blec_app_oprt_result(result);
    }

    return OPRT_OK;
}

STATIC OPERATE_RET tbl_blec_app_dp_with_time_parse(UINT16_T conn_handle, BLEC_DATA_T *p_notify)
{
    return OPRT_OK;
}

OPERATE_RET tbl_lock_fitting_blec_app_set_info(ENUM_FITTING_APP_MGR_FIELD field, VOID_T *data)
{
    switch (field) {
        case FIELD_OPEN_LOCK_POLICY:
            fitting_app_mgt_data.open_lock_policy = *(UINT8_T *)data;
            break;
            
        case FIELD_MULTIPLE_OPEN_FLAG:
            fitting_app_mgt_data.multiple_open_flag = *(UINT8_T *)data;
            break;
            
        case FIELD_OPRT_INFO:
            memcpy(&fitting_app_mgt_data.oprt_info, data, SIZEOF(fitting_oprt_lock_info_t));
            break;
            
        default:
            return OPRT_INVALID_PARM;
    }
    
    return OPRT_OK;
}

OPERATE_RET tbl_lock_fitting_blec_app_connect_policy(INT32_T appoint_slave_id)
{
    blec_bond_slave_info_t slave_info;

    UINT16_T bond_nbs = tbl_blec_bond_info_get_paired_nb(&slave_info);
    if (bond_nbs == 0) {
        tbl_blec_app_oprt_result(BLEC_OPRT_NO_BOND_DEV);
        return OPRT_NOT_FOUND;
    } else if (bond_nbs == 1) {
        // pending whether obtained the real peer addr or not.
        if ((tal_util_buffer_value_is_all_x(slave_info.info.peer_addr.addr, 6, 0x00) != TRUE) && \
            (slave_info.info.pv.bits.pv != 0)) {

            tbl_lock_log_hexdump_info("====> direct connect only one peer:", slave_info.info.peer_addr.addr, 6);

            TAL_BLE_CONN_PARAMS_T conn_params;
            conn_params.min_conn_interval    = 20*4/5;
            conn_params.max_conn_interval    = 25*4/5;
            conn_params.latency              = 0;
            conn_params.conn_sup_timeout     = 5000/10;
            conn_params.connection_timeout   = blec_oprt_timeout_period.gap_connect_timeout_period/10;
            tbl_blec_evt_ctrl_connect_request(slave_info.info.peer_addr, &conn_params);
            return OPRT_OK;
        }
    } else if (bond_nbs == 2 && fitting_app_mgt_data.multiple_open_flag != FALSE) {
        TAL_BLE_ADDR_T peer_addr = {0};

        for (UINT8_T i = 0; i < BLEC_BOND_SLAVE_MAX_NUM; i++) {
            if (0 == tbl_blec_bond_info_get_peer_addr_by_idx(i, &peer_addr) \
            && memcmp(&peer_addr, &bypass_peer_addr, SIZEOF(TAL_BLE_ADDR_T)) != 0) {

                tbl_lock_log_hexdump_info("====> direct multiple connect peer:", peer_addr.addr, 6);

                TAL_BLE_CONN_PARAMS_T conn_params;
                conn_params.min_conn_interval    = 20*4/5;
                conn_params.max_conn_interval    = 25*4/5;
                conn_params.latency              = 0;
                conn_params.conn_sup_timeout     = 5000/10;
                conn_params.connection_timeout   = blec_oprt_timeout_period.gap_connect_timeout_period/10;
                tbl_blec_evt_ctrl_connect_request(peer_addr, &conn_params);

                return OPRT_OK;
            }
        }
    } else if (appoint_slave_id != DEFAULT_MATCH_SLAVEID) {
        TAL_BLE_ADDR_T peer_addr = {0};
        if (0 ==  tbl_blec_bond_info_get_peer_addr_by_slave_id(appoint_slave_id, &peer_addr)) {
            tbl_lock_log_hexdump_info("====> direct connect appoint slave id peer:", peer_addr.addr, 6);

            TAL_BLE_CONN_PARAMS_T conn_params;
            conn_params.min_conn_interval    = 20*4/5;
            conn_params.max_conn_interval    = 25*4/5;
            conn_params.latency              = 0;
            conn_params.conn_sup_timeout     = 5000/10;
            conn_params.connection_timeout   = blec_oprt_timeout_period.gap_connect_timeout_period/10;
            tbl_blec_evt_ctrl_connect_request(peer_addr, &conn_params);

            return OPRT_OK;
        }
    }

    // do scan
    tbl_lock_log_info("====> no direct connect target, bond_nbs:%d, pv=%d, addr_zero=%d, fallback to scan",
                      bond_nbs, slave_info.info.pv.bits.pv,
                      tal_util_buffer_value_is_all_x(slave_info.info.peer_addr.addr, 6, 0x00));
    scan_need_match_slaveid = appoint_slave_id;

    TAL_BLE_SCAN_PARAMS_T tal_scan_param = {
        .type = TAL_BLE_SCAN_TYPE_ACTIVE,
        .scan_interval = 50*8/5,    //!< unit: 0.625 ms
        .scan_window = 50*8/5,      //!< unit: 0.625 ms
        .timeout = 0,               //!< unit: 10 ms
        .filter_dup = 0,
    };

    OPERATE_RET ret = tbl_blec_scan_start(&tal_scan_param);
    if (ret == OPRT_OK) {
        ble_scan_state = TRUE;
        tbl_lock_log_info("====> start scan, need match slaveid=%d", scan_need_match_slaveid);
    }

    tbl_blec_oprt_scan_timeout_timer_reset(blec_oprt_timeout_period.scan_timeout_period);
    return ret;
}

OPERATE_RET tbl_lock_fitting_blec_app_pre_connect_req(VOID_T)
{
    switch (fitting_app_mgt_data.pre_conn_status) {
        case APP_PRE_CONN_IDLE:
            fitting_app_mgt_data.pre_conn_status = APP_PRE_CONN_CONNECTING;
            tbl_lock_fitting_blec_app_connect_policy(DEFAULT_MATCH_SLAVEID);
            break;
        
        case APP_PRE_CONN_CONNECTING:
            //current is req pre_connecting, just waiting
            break;
        
        case APP_PRE_CONN_CONNECTED:
            tbl_blec_oprt_session_timeout_timer_reset(fitting_app_mgt_data.pre_conn_handle, blec_oprt_timeout_period.pre_conn_timeout_period);
            break;

        default:
            break;
    }

    return OPRT_OK;
}

OPERATE_RET tbl_lock_fitting_blec_app_unlock_policy(INT32_T appoint_slave_id)
{
    if (fitting_app_mgt_data.pre_conn_status == APP_PRE_CONN_CONNECTED) {
        //!< send open lock dp to peer
        tbl_lock_log_info("slave device already connected, direct send dp71");
        tbl_blec_app_transfer_dp71_to_lock(fitting_app_mgt_data.pre_conn_handle, &fitting_app_mgt_data.oprt_info);
    } else if (fitting_app_mgt_data.pre_conn_status == APP_PRE_CONN_CONNECTING) {
        //!< need unlock immediately after connected, so cancel pre_conn status
        fitting_app_mgt_data.pre_conn_status = APP_PRE_CONN_IDLE;
    } else {
        tbl_lock_log_info("====> unlock policy: not connected, start connect, pre_conn_status:%d, appoint_slave_id:%d",
                          fitting_app_mgt_data.pre_conn_status, appoint_slave_id);
        tbl_lock_fitting_blec_app_connect_policy(appoint_slave_id);
    }

    return OPRT_OK;
}

OPERATE_RET tbl_lock_fitting_blec_app_init(blec_oprt_timeout_period_t *oprt_timeout_period)
{
    memset(&bypass_peer_addr, 0, SIZEOF(TAL_BLE_ADDR_T));

    tbl_blec_func_manage_init(BLEC_BOND_SLAVE_MAX_NUM, TBL_BLEC_MULTI_LINK_MAX_NUM, BLEC_SUPPORT_SERV_DISC_FILTER);
    
    if (oprt_timeout_period != NULL) {
        memcpy(&blec_oprt_timeout_period, oprt_timeout_period, SIZEOF(blec_oprt_timeout_period_t));
    }

    BLEC_EVENT_CONTROL_CALLBACK_T event_control_cb = {
        .adv_report_cb      = &tbl_blec_app_adv_report,
        .oprt_timeout_cb    = &tbl_blec_app_oprt_timeout,
        .device_status_cb   = &tbl_blec_app_device_status,
        .protocol_data_cb   = NULL,
        .dp_data_cb         = &tbl_blec_app_dp_parse,
        .dp_with_time_cb    = &tbl_blec_app_dp_with_time_parse,
    };

    tal_blec_event_control_init(&event_control_cb);
    return OPRT_OK;
}

