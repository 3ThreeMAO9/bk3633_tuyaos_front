/**
 * @file tfm_lock_peripheral_simulator.c
 * @brief This is tfm_lock_peripheral_simulator file
 * @version 1.0
 * @date 2021-09-10
 *
 * @copyright Copyright 2021-2023 Tuya Inc. All Rights Reserved.
 *
 */

#include "tfm_lock_peripheral_simulator.h"
#include "tdl_lock_port_pdl.h"
#include "tbl_lock_include.h"

#if (configPDL_SIMULATOR_ENABLE)

/***********************************************************************
 ********************* constant ( macro and enum ) *********************
 **********************************************************************/


/***********************************************************************
 ********************* struct ******************************************
 **********************************************************************/


/***********************************************************************
 ********************* variable ****************************************
 **********************************************************************/
STATIC simulator_uart_send_func_t   __simulator_uart_send;

STATIC psp_rcv_info_t psp_rcv_info = {
    .rcv_fsm_state = PSP_RCV_FIRST_HEAD,
    .sum = 0,
    .rcv_pkg_dlen = 0,
    .rcv_size = 0,
};

/***********************************************************************
 ********************* function ****************************************
 **********************************************************************/
STATIC UINT8_T __cal_sum(UINT8_T *data, UINT16_T size)
{
    UINT8_T sum = 0;

    for (INT32_T pos=0; pos<size; pos++) {
        sum += data[pos];
    }

    return sum;
}

STATIC VOID_T __reset_simulator_uart_protocol_parse_cache(VOID_T)
{
    psp_rcv_info.sum            = 0;
    psp_rcv_info.rcv_pkg_dlen   = 0;
    psp_rcv_info.rcv_size       = 0;
    psp_rcv_info.rcv_fsm_state = PSP_RCV_FIRST_HEAD;
}

STATIC BOOL_T simulator_uart_protocol_parse(UINT8_T data)
{
    BOOL_T ret = FALSE;
    UINT8_T recv_data = data;

    switch (psp_rcv_info.rcv_fsm_state) {
        case PSP_RCV_FIRST_HEAD:
            if (recv_data == PSP_FIRST_HEAD) {
                psp_rcv_info.sum = 0;
                psp_rcv_info.rcv_size = 0;
                psp_rcv_info.rcv_buf[psp_rcv_info.rcv_size++] = recv_data;
                psp_rcv_info.rcv_fsm_state = PSP_RCV_SECOND_HEAD;
            }
            break;

        case PSP_RCV_SECOND_HEAD:
            if (recv_data == PSP_SECOND_HEAD) {
                psp_rcv_info.rcv_buf[psp_rcv_info.rcv_size++] = recv_data;
                psp_rcv_info.rcv_fsm_state = PSP_RCV_PKG_SIZE;
            } else {
                psp_rcv_info.rcv_size = 0;
                psp_rcv_info.rcv_fsm_state = PSP_RCV_FIRST_HEAD;
            }
            break;

        case PSP_RCV_PKG_SIZE:
            psp_rcv_info.rcv_buf[psp_rcv_info.rcv_size++] = recv_data;

            if (psp_rcv_info.rcv_size >= 6) {
                psp_rcv_info.rcv_pkg_dlen = ((psp_rcv_info.rcv_buf[4] << 8) + psp_rcv_info.rcv_buf[5]);

                if (psp_rcv_info.rcv_pkg_dlen < PSP_BUF_MAXSIZE)
                    psp_rcv_info.rcv_fsm_state = PSP_RCV_DATAS;
                else {
                    global_err_log_info("received frame data len err, len->[%d]", psp_rcv_info.rcv_pkg_dlen);
                    __reset_simulator_uart_protocol_parse_cache();
                }
            }
            break;

        case PSP_RCV_DATAS:
            psp_rcv_info.rcv_buf[psp_rcv_info.rcv_size++] = recv_data;

            if (psp_rcv_info.rcv_size >= (7 + psp_rcv_info.rcv_pkg_dlen)) {
                psp_rcv_info.rcv_pkg_dlen = 0;
                ret = TRUE;
            }
            break;

        default:
            psp_rcv_info.rcv_fsm_state = PSP_RCV_FIRST_HEAD;
            break;
    }

    if (psp_rcv_info.rcv_size >= PSP_BUF_MAXSIZE) {
        __reset_simulator_uart_protocol_parse_cache();
    }

    return ret;
}

#if (configUSE_PWD_MODULE)

STATIC VOID_T __simulator_cmd_set_pwd_process(UINT8_T *p_data, UINT16_T len)
{
    (VOID_T)(len);

    if (p_data[0] == PWD_INPUT) {
        pwd_msg_t pwd_msg;
        pwd_msg.key_val = p_data[1];
        tbl_touch_send_msg_to_application(&pwd_msg);
    } else if (p_data[0] == PWD_SET_DIGITALBASE) {
        tbs_number_base_convert_notation_init(p_data[1], p_data[2]);
    }
}

#endif

#if (configUSE_FP_MODULE)

STATIC VOID_T __simulator_cmd_set_fp_process(UINT8_T *p_data, UINT16_T len)
{
    (VOID_T)(len);
    bm_msg_t fp_msg;
    UINT16_T templete_id = 0;

    if (p_data[0] == FP_SUBCMD_ENROLL) {
        if (p_data[1] == 0x01) {
            // enroll ing
            fp_msg.fp_op_cmd = FP_ENROLL_MID;
            fp_msg.op_result = (p_data[3] == 0) ? (BM_OP_SUCCESS) : (BM_OP_FAILED);
            fp_msg.attach_info.enroll_cnt = (p_data[2]);
            tbl_fp_send_msg_to_application(&fp_msg);
        } else if (p_data[1] == 0x02) {
            // enroll success
            templete_id += p_data[2];
            fp_msg.fp_op_cmd = FP_ENROLL;
            fp_msg.op_result = BM_OP_SUCCESS;
            fp_msg.user_id = templete_id;
            tbl_fp_send_msg_to_application(&fp_msg);
        } else if (p_data[1] == 0x03) {
            // enroll failed
            fp_msg.fp_op_cmd = FP_ENROLL;
            fp_msg.op_result = BM_OP_FAILED;
            fp_msg.err_code = p_data[2];
            tbl_fp_send_msg_to_application(&fp_msg);
        }
    } else if (p_data[0] == FP_SUBCMD_MATCH) {
        templete_id += p_data[1];

        fp_msg.fp_op_cmd = FP_MATCH1N;
        fp_msg.op_result = BM_OP_SUCCESS;
        fp_msg.user_id = templete_id;
        tbl_fp_send_msg_to_application(&fp_msg);
    } else if (p_data[0] == FP_SUBCMD_DEL_ONE) {
        templete_id += p_data[1];

        fp_msg.fp_op_cmd = FP_ERASE_ONE;
        fp_msg.op_result = BM_OP_SUCCESS;
        tbl_fp_send_msg_to_application(&fp_msg);
    } else if (p_data[0] == FP_SUBCMD_DEL_ALL) {
        fp_msg.fp_op_cmd = FP_ERASE_ALL;
        fp_msg.op_result = BM_OP_SUCCESS;
        tbl_fp_send_msg_to_application(&fp_msg);
    } else if (p_data[0] == FP_SUBCMD_SET_ENROLL_CAPTURE_NUMS) {
        tdl_lock_fp_ops.set_enroll_nbs(p_data[1]);
    }
}

#endif

#if (configUSE_NFC_MODULE)

STATIC VOID_T __simulator_cmd_set_nfc_process(UINT8_T *p_data, UINT16_T len)
{
    (VOID_T)(len);
    nfc_msg_t nfc_msg;

    if (p_data[0] == NFC_SUBCMD_BINDING) {
        nfc_msg.operate_result = p_data[1];
        memcpy(&nfc_msg.card_basic_info.uid, &p_data[6], 8);
        tbl_nfc_send_msg_to_application(&nfc_msg);
    } else if (p_data[0] == NFC_SUBCMD_MATCH) {
        nfc_msg.operate_result = p_data[1];
        memcpy(&nfc_msg.card_basic_info.uid, &p_data[6], 8);
        tbl_nfc_send_msg_to_application(&nfc_msg);
    }
}

#endif

#if (configUSE_FACE_MODULE)

STATIC VOID_T __simulator_cmd_set_faceid_process(UINT8_T *p_data, UINT16_T len)
{
    (VOID_T)(len);
    bm_msg_t face_msg;
    memset(&face_msg, 0x00, SIZEOF(bm_msg_t));

    if (p_data[0] == FACEID_ENROLL) {
        face_msg.biometric_op_cmd = BM_ENROLL;
    } else if (p_data[0] == FACEID_MATCH) {
        face_msg.biometric_op_cmd = BM_MATCH1N;
    } else {
        return;
    }

    face_msg.op_result = p_data[1];
    face_msg.bm_type = BM_TYPE_FACE;
    memcpy(&face_msg.user_id, &p_data[2], 1); //!< user_id equal to faceid.
    tbl_bm_send_msg_to_application(&face_msg);
}

#endif

#if (configUSE_BM_MODULE)

STATIC VOID_T __simulator_cmd_set_biometric_process(UINT8_T biometric_type, UINT8_T *p_data, UINT16_T len)
{
    (VOID_T)(len);
    bm_msg_t bm_msg;
    UINT16_T templete_id = 0;
    BOOL_T need_send_msg = TRUE;

    if (p_data[0] == BM_SUBCMD_ENROLL) {
        if (p_data[1] == 0x01) {
            // enroll ing
            bm_msg.biometric_op_cmd = BM_ENROLL_MID;
            bm_msg.op_result = (p_data[3] == 0) ? (BM_OP_SUCCESS) : (BM_OP_FAILED);
            bm_msg.attach_info.enroll_cnt = (p_data[2]);
        } else if (p_data[1] == 0x02) {
            // enroll success
            templete_id += p_data[2];
            bm_msg.biometric_op_cmd = BM_ENROLL;
            bm_msg.op_result = BM_OP_SUCCESS;
            bm_msg.user_id = templete_id;
        } else if (p_data[1] == 0x03) {
            // enroll failed
            bm_msg.biometric_op_cmd = BM_ENROLL;
            bm_msg.op_result = BM_OP_FAILED;
            bm_msg.err_code = p_data[2];
        } else {
             need_send_msg = FALSE;
        }
    } else if (p_data[0] == BM_SUBCMD_MATCH) {
        templete_id += p_data[1];

        bm_msg.biometric_op_cmd = BM_MATCH1N;
        bm_msg.op_result = BM_OP_SUCCESS;
        bm_msg.user_id = templete_id;
    } else if (p_data[0] == BM_SUBCMD_DEL_ONE) {
        templete_id += p_data[1];

        bm_msg.biometric_op_cmd = BM_ERASE_ONE;
        bm_msg.op_result = BM_OP_SUCCESS;
    } else if (p_data[0] == BM_SUBCMD_DEL_ALL) {
        bm_msg.biometric_op_cmd = BM_ERASE_ALL;
        bm_msg.op_result = BM_OP_SUCCESS;
    } else if (p_data[0] == BM_SUBCMD_SET_ENROLL_CAPTURE_NUMS) {
#if (configUSE_FACE_MODULE || configUSE_PALM_VEIN_MODULE)
        tdl_lock_bm_ops.set_enroll_nbs(p_data[1]);
#elif (configUSE_FINGER_VEIN_MODULE)
        tdl_lock_finger_vein_ops.set_enroll_nbs(p_data[1]);
#elif (configUSE_IRIS_MODULE)
        tdl_lock_iris_ops.set_enroll_nbs(p_data[1]);
#endif

        need_send_msg = FALSE;
    } else {
        need_send_msg = FALSE;
    }

    if (!need_send_msg) {
        return;
    }

    if (biometric_type == TFM_CMD_SET_FINGER_VEIN) {
        #if (configUSE_FINGER_VEIN_MODULE)
        tbl_finger_vein_send_msg_to_application(&bm_msg);
        #endif
    } else if (biometric_type == TFM_CMD_SET_PALM_VEIN || biometric_type == TFM_CMD_SET_PALM_PRINT) {
        #if (configUSE_PALM_VEIN_MODULE)
        tbl_bm_send_msg_to_application(&bm_msg);
        #endif
    } else if (biometric_type == TFM_CMD_SET_IRIS) {
        #if (configUSE_IRIS_MODULE)
        tbl_iris_send_msg_to_application(&bm_msg);
        #endif
    }
}

#endif

#if (configUSE_WRC_MODULE)

STATIC VOID_T __simulator_cmd_set_wrc_process(UINT8_T *p_data, UINT16_T len)
{
    (VOID_T)(len);
    wrc_msg_t wrc_msg;

    if (p_data[0] == WRC_SUBCMD_BINDING) {
        wrc_msg.operate_result = p_data[1];
        memcpy(&wrc_msg.wrc_id, &p_data[2], 8);
        tysl_wrc_send_msg_to_application(&wrc_msg);
    } else if (p_data[0] == WRC_SUBCMD_MATCH) {
        wrc_msg.operate_result = p_data[1];
        memcpy(&wrc_msg.wrc_id, &p_data[2], 8);
        tysl_wrc_send_msg_to_application(&wrc_msg);
    }
}

#endif



#if (configUSE_BUTTON_SENSOR_MODULE)

STATIC VOID_T __simulator_cmd_set_button_sensor_process(UINT8_T *p_data, UINT16_T len)
{
    (VOID_T)(len);

    bs_msg_t bs_msg;
    bs_msg.pin_no = p_data[0];
    bs_msg.button_action = p_data[1];
    tbl_bs_send_msg_to_application(&bs_msg);
}

#endif

STATIC VOID_T __simulator_cmd_set_dp_report_process(UINT8_T *p_data, UINT16_T len)
{
    (VOID_T)(len);
    UINT32_T timestamp;
    UINT8_T ts_buf[4] = {0};
#if (configUSE_M2M_MODULE)
    timestamp_info_t ts;
#endif

     /* type = 1/2 */
    if (p_data[0] == 1 || p_data[0] == 2) {
        simulation_cmd_t *pkg = (simulation_cmd_t *)p_data;

        pkg->sn = WORD_SWAP(pkg->sn);
        pkg->len = WORD_SWAP(pkg->len);
        tfm_lock_log_info("simulation cmd, type->[%d] sn->[%d] mode->[%d] len->[%d]", pkg->report_type, pkg->sn, pkg->report_mode, pkg->len);

        if (pkg->len > 512) {
            tfm_lock_log_info("simulation cmd data len err, can't > 512bytes");
            return;
        }

        if (pkg->report_type == 1) {
            /* dp data report */
#if (configUSE_BLE_MODULE)
            tuya_ble_dp_data_send(pkg->sn, DP_SEND_TYPE_ACTIVE, pkg->report_mode, DP_SEND_WITH_RESPONSE, pkg->data, pkg->len);
#elif (configUSE_M2M_MODULE)
            tuya_m2m_dp_data_report(pkg->data, pkg->len);
#endif
        } else if (pkg->report_type == 2) {
            /* dp data with time report */
#if (configUSE_BLE_MODULE)
            tal_rtc_time_get(&timestamp);
            ts_buf[0] = (UINT8_T)(timestamp >> 24);
            ts_buf[1] = (UINT8_T)(timestamp >> 16);
            ts_buf[2] = (UINT8_T)(timestamp >> 8);
            ts_buf[3] = (UINT8_T)(timestamp);

            tuya_ble_dp_data_with_time_send(pkg->sn, pkg->report_mode, DP_TIME_TYPE_UNIX_TIMESTAMP, ts_buf, pkg->data, pkg->len);
#elif (configUSE_M2M_MODULE)
            ts.type = UNIX_TIMESTAMP;
            tal_rtc_time_get(&ts.timestamp);

            tuya_m2m_dp_data_with_time_report(ts, pkg->data, pkg->len);
#endif
        }
    } else if (p_data[0] == 3) {
        /* dp report with custom timestamp */
        dp_report_with_ts_info_t *pkg = (dp_report_with_ts_info_t *)p_data;

        pkg->sn = WORD_SWAP(pkg->sn);
        pkg->len = WORD_SWAP(pkg->len);
        tfm_lock_log_info("simulation cmd, type->[%d] sn->[%d] mode->[%d] len->[%d]", pkg->report_type, pkg->sn, pkg->report_mode, pkg->len);

        if (pkg->len > 512) {
            tfm_lock_log_info("simulation cmd data len err, can't > 512bytes");
            return;
        }

#if (configUSE_BLE_MODULE)
        tuya_ble_dp_data_with_time_send(pkg->sn, pkg->report_mode, DP_TIME_TYPE_UNIX_TIMESTAMP, pkg->timestamp, pkg->data, pkg->len);
#elif (configUSE_M2M_MODULE)
        ts.type = UNIX_TIMESTAMP;
        ts.timestamp  = pkg->timestamp[0]<<24;
        ts.timestamp += pkg->timestamp[1]<<16;
        ts.timestamp += pkg->timestamp[2]<<8;
        ts.timestamp += pkg->timestamp[3];

        tuya_m2m_dp_data_with_time_report(ts, pkg->data, pkg->len);
#endif
    }
}

STATIC VOID_T __simulator_cmd_set_paras_setting_process(UINT8_T *p_data, UINT16_T len)
{
    (VOID_T)(len);

    if (p_data[0] == SETTING_PID) {
#if (configUSE_BLE_MODULE)
        if (tuya_ble_storage_write_pid(TUYA_BLE_PRODUCT_ID_TYPE_PID, p_data[1], &p_data[2]) != TUYA_BLE_SUCCESS) {
            tfm_lock_log_info("write pid failed");
        } else {
            app_lock_log_hexdump_info("pid=", &p_data[2], p_data[1]);
            tfm_lock_log_info("write pid success");

            /* reboot system */
            tbl_lock_system_reboot_timer_reset(1000);
        }
#endif
    } else if (p_data[0] == SETTING_TOKEN) {
#if (configUSE_BLE_MODULE)
        UINT8_T mac_temp[6];
        UINT8_T mac_char[13];

        memcpy(mac_char, &p_data[49], 12);
        tal_util_str_hexstr2hexarray(mac_char, 12, mac_temp);

        if (tuya_ble_storage_write_auth_key_device_id_mac( \
                    &p_data[17], AUTH_KEY_LEN, &p_data[1], DEVICE_ID_LEN, mac_temp, MAC_LEN, mac_char, MAC_LEN*2, NULL, 0) == TUYA_BLE_SUCCESS) {
            app_lock_log_hexdump_info("uuid      =", &p_data[1], DEVICE_ID_LEN);
            app_lock_log_hexdump_info("authkey   =", &p_data[17], AUTH_KEY_LEN);
            app_lock_log_hexdump_info("mac       =", mac_temp, MAC_LEN);
            tfm_lock_log_info("write license success!");

            /* reboot system */
            tbl_lock_system_reboot_timer_reset(1000);
        } else {
            tfm_lock_log_info("write license failed!");
        }
#endif
    } else if (p_data[0] == SETTING_ADV_INV) {
#if (configUSE_BLE_MODULE)
        /* setting ble adv inv */
        UINT16_T adv_interval = 0;

        adv_interval = ((p_data[1] << 8) | p_data[2]);
        if (adv_interval > 2000) {
            tfm_lock_log_info("setting adv interval param err, sdk enforcement can't exceed 2000!");
            return;
        }

        TAL_BLE_ADV_PARAMS_T tal_adv_param = {
            .adv_interval_min = adv_interval*8/5,
            .adv_interval_max = adv_interval*8/5,
            .adv_type = TAL_BLE_ADV_TYPE_CS_UNDIR,
        };

        tal_ble_advertising_start(&tal_adv_param);
#endif
    } else if (p_data[0] == SETTING_VBAT_VAL) {
        /* setting vbat voltage val */
        tdl_simulator_params.vbat_vol = ((p_data[1] << 8) | p_data[2]);
        tysl_app_mgt_data_vbat_paras.reliable_percent = tbl_lock_get_vbat_percent(NULL);
        tfm_lock_log_info("setting vbat vol=[%d]", tdl_simulator_params.vbat_vol);

#if (configUSE_M2M_MODULE)
    #if (VBAT_MEASURE_REPORT_PERCENTAGE)
        tbl_lock_report_lock_status(STATE_TYPE_VBAT_PERCENT, tysl_app_mgt_data_vbat_paras.reliable_percent);
    #elif (VBAT_MEASURE_REPORT_STATE)
        tbl_lock_report_lock_status(STATE_TYPE_VBAT_STATE, tbl_lock_vbat_percent_mapping_to_state(tysl_app_mgt_data_vbat_paras.reliable_percent));
    #endif
#endif
    } else if (p_data[0] == SETTING_RESET_FACTORY) {
        tbl_lock_send_local_reset_factory_event();
    }
}

STATIC INT32_T __lock_simulator_snd_uart_pkg(UINT8_T cmd, UINT8_T *data, UINT16_T len)
{
    UINT8_T *pkt = NULL;
    UINT16_T buf_i = 0;

    pkt = (UINT8_T *)tal_malloc(len+16);
    if (pkt == NULL)
        return -1;

    pkt[buf_i++] = PSP_FIRST_HEAD;
    pkt[buf_i++] = PSP_SECOND_HEAD;
    pkt[buf_i++] = PSP_PVER;
    pkt[buf_i++] = (UINT8_T)(cmd);
    pkt[buf_i++] = (UINT8_T)(len >> 8);
    pkt[buf_i++] = (UINT8_T)(len);
    if ((data != NULL) && (len != 0)) {
        memcpy(&pkt[buf_i], data, len);
        buf_i += len;
    }
    pkt[buf_i++] = __cal_sum(pkt, (6+len));

    __simulator_uart_send(pkt, (7+len));

//    tfm_lock_log_hexdump_info("simulator snd pkt", pkt, (7+len));
    tal_free(pkt);
    return 0;
}

VOID_T tfm_lock_simulator_sync_bll_keypad_state(BOOL_T is_wakup)
{
    UINT8_T data[3] = {0};

    data[0] = TFM_CMD_SET_PWD;
    data[1] = PWD_KEYPAD_STATE;
    data[2] = is_wakup;
    __lock_simulator_snd_uart_pkg(TFM_SIMULATION_CMD_SET, data, SIZEOF(data));
}

VOID_T tfm_lock_simulator_control_keypad_light(UINT8_T idx, BOOL_T stu)
{
    UINT8_T data[4] = {0};

    data[0] = TFM_CMD_SET_PWD;
    data[1] = PWD_SET_LIGHT;
    data[2] = idx;
    data[3] = stu;
    __lock_simulator_snd_uart_pkg(TFM_SIMULATION_CMD_SET, data, SIZEOF(data));
}

VOID_T tfm_lock_simulator_sync_ble_connect_state(BOOL_T state)
{
    UINT8_T data[3] = {0};

    data[0] = TFM_CMD_MSG_NOTFIY;
    data[1] = 0x01;
    data[2] = state;
    __lock_simulator_snd_uart_pkg(TFM_SIMULATION_CMD_SET, data, SIZEOF(data));
}

VOID_T tfm_lock_simulator_sync_doorlock_state(BOOL_T state)
{
    UINT8_T data[3] = {0};

    data[0] = TFM_CMD_MSG_NOTFIY;
    data[1] = 0x02;
    data[2] = state;
    __lock_simulator_snd_uart_pkg(TFM_SIMULATION_CMD_SET, data, SIZEOF(data));
}

VOID_T tfm_lock_simulator_sync_vital_information(CHAR_T* strs)
{
    UINT8_T *data = NULL;

    data = (UINT8_T *)tal_malloc(strlen(strs)+2);
    if (data == NULL)
        return;

    data[0] = TFM_CMD_MSG_NOTFIY;
    data[1] = 0x03;
    memcpy(data+2, strs, strlen(strs));
    __lock_simulator_snd_uart_pkg(TFM_SIMULATION_CMD_SET, data, strlen(strs)+2);
    tal_free(data);
}

STATIC VOID_T __tfm_lock_simulator_cmd_process(UINT8_T *p_data, UINT16_T len)
{
    psp_pkg_list_t *pkg = (psp_pkg_list_t *)p_data;

    if (pkg->pver != PSP_PVER || pkg->cmd != TFM_SIMULATION_CMD_SET)
        return;

    UINT8_T simulator_cmd = pkg->data[0];
    UINT16_T simulator_data_len = (len - 7 - 1);
    UINT8_T *simulator_data = p_data+7;

    switch (simulator_cmd) {
#if (configUSE_PWD_MODULE)
        case TFM_CMD_SET_PWD:
            __simulator_cmd_set_pwd_process(simulator_data, simulator_data_len);
            break;
#endif

#if (configUSE_FP_MODULE)
        case TFM_CMD_SET_FP:
            __simulator_cmd_set_fp_process(simulator_data, simulator_data_len);
            break;
#endif

#if (configUSE_NFC_MODULE)
        case TFM_CMD_SET_NFC:
            __simulator_cmd_set_nfc_process(simulator_data, simulator_data_len);
            break;
#endif

#if (configUSE_FACE_MODULE)
        case TFM_CMD_SET_FACEID:
            __simulator_cmd_set_faceid_process(simulator_data, simulator_data_len);
            break;
#endif

#if (configUSE_BM_MODULE)
        case TFM_CMD_SET_FINGER_VEIN:
        case TFM_CMD_SET_PALM_VEIN:
        case TFM_CMD_SET_PALM_PRINT:
        case TFM_CMD_SET_IRIS:
            __simulator_cmd_set_biometric_process(simulator_cmd, simulator_data, simulator_data_len);
            break;
#endif

#if (configUSE_WRC_MODULE)
        case TFM_CMD_SET_WRC:
            __simulator_cmd_set_wrc_process(simulator_data, simulator_data_len);
            break;
#endif

#if (configUSE_BUTTON_SENSOR_MODULE)
        case TFM_CMD_SET_BS:
            __simulator_cmd_set_button_sensor_process(simulator_data, simulator_data_len);
            break;
#endif

        case TFM_CMD_SET_DP_REPORT:
            __simulator_cmd_set_dp_report_process(simulator_data, simulator_data_len);
            break;

        case TFM_CMD_SET_SETTING:
            __simulator_cmd_set_paras_setting_process(simulator_data, simulator_data_len);
            break;

        default:
            tfm_lock_log_info("unknow simulator cmd: %d", simulator_cmd);
            break;
    }
}

STATIC VOID_T __tfm_lock_simulator_handle_uart_cmd_evt(int32_t evt_id, VOID_T *data)
{
    tfm_lock_simulator_uart_cmd_t *evt = (tfm_lock_simulator_uart_cmd_t *)data;

    __tfm_lock_simulator_cmd_process(evt->p_data, evt->data_len);

    if (data != NULL)
        tal_free(data);
}

OPERATE_RET tfm_lock_simulator_receive_uart_data(UINT8_T *p_data, UINT16_T len)
{
    int ret = -1;
    UINT8_T *p_buffer = NULL;
    tfm_lock_simulator_uart_cmd_t *p_sched_data = NULL;
    tuya_ble_custom_evt_t custom_evt;

    for (INT32_T i=0; i<len; i++) {
        if (simulator_uart_protocol_parse(p_data[i])) {
            //tfm_lock_log_hexdump_info("rcv cmd", psp_rcv_info.rcv_buf, psp_rcv_info.rcv_size);

            psp_rcv_info.sum = __cal_sum(&psp_rcv_info.rcv_buf[0], (psp_rcv_info.rcv_size-1));
            if (psp_rcv_info.rcv_buf[psp_rcv_info.rcv_size-1] != (UINT8_T)(psp_rcv_info.sum)) {
                __reset_simulator_uart_protocol_parse_cache();
                tfm_lock_log_info("[simulator uart] psp calc sum =[%02X]", psp_rcv_info.sum);
                return -2;
            }

            /* send event */
            p_buffer = tal_malloc(SIZEOF(tfm_lock_simulator_uart_cmd_t) + psp_rcv_info.rcv_size);
            if (p_buffer == NULL) {
                global_err_log_info("[simulator uart] malloc uart evt buffer fail.");
                ret = -3;
            } else {
                p_sched_data = (tfm_lock_simulator_uart_cmd_t *)p_buffer;
                p_sched_data->data_len = psp_rcv_info.rcv_size;
                p_sched_data->p_data = p_buffer + SIZEOF(tfm_lock_simulator_uart_cmd_t);

                memcpy(p_sched_data->p_data, psp_rcv_info.rcv_buf, psp_rcv_info.rcv_size);
                custom_evt.evt_id = 1;
                custom_evt.data = p_sched_data;
                custom_evt.custom_event_handler = __tfm_lock_simulator_handle_uart_cmd_evt;

                if (tuya_ble_custom_event_send(custom_evt) != 0) {
                    tfm_lock_log_info("tuya_ble_custom_event_send req error");

                    tal_free((UINT8_T *)p_buffer);
                    ret = -4;
                } else {
                    ret = 0;
                }
            }

            __reset_simulator_uart_protocol_parse_cache();
        }
    }

    return ret;
}

OPERATE_RET tfm_lock_peripheral_simulator_init(simulator_uart_send_func_t func)
{
    __simulator_uart_send = func;
    return OPRT_OK;
}

#endif // (configPDL_SIMULATOR_ENABLE != 0)

