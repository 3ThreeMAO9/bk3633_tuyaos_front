/**
 * @file tbl_lock_dp_parse.c
 * @brief This is tbl_lock_dp_parse file
 * @version 1.0
 * @date 2021-09-10
 *
 * @copyright Copyright 2021-2023 Tuya Inc. All Rights Reserved.
 *
 */

#include "tuya_smartlock_config.h"
#include "tbl_lock_dp_parse.h"
#include "tdl_lock_port.h"
#include "tbl_lock_include.h"
#include "tbl_lock_ekeys_mgr.h"
#include "tbl_lock_ekeys_locking_mgr.h"

#if (!SPLIT_CTRL_ROLE_AS_COPROCESSOR)

/***********************************************************************
 ********************* constant ( macro and enum ) *********************
 **********************************************************************/
#ifndef ADD_TMP_PWD_TYPE_WITH_TYPE
#define ADD_TMP_PWD_TYPE_WITH_TYPE              ( 0 )
#endif

#ifndef ADD_TMP_PWD_TYPE_WITH_STU
#define ADD_TMP_PWD_TYPE_WITH_STU               ( 0 )
#endif

/***********************************************************************
 ********************* struct ******************************************
 **********************************************************************/


/***********************************************************************
 ********************* variable ****************************************
 **********************************************************************/
#if (configUSE_BLE_MODULE || TUYA_M2M_LOW_POWER_DEV)
tuya_add_dp_report add_dp_report;
#endif

/***********************************************************************
 ********************* function ****************************************
 **********************************************************************/
TUYA_WEAK_ATTRIBUTE OPERATE_RET tbl_lock_dp_custom_dps_parse(UINT8_T dp_id, UINT8_T dp_type, UINT8_T *dp_data, UINT16_T dp_dlen)
{
    app_lock_log_info("TODO... custom dp, dp_id->[%d] dp_tp->[%d]", dp_id, dp_type);
    app_lock_log_hexdump_info("custom dp data ", dp_data, dp_dlen);
    return OPRT_OK;
}

#if (TUYA_BLE_MAX_CONNECTIONS > 1)
TUYA_WEAK_ATTRIBUTE OPERATE_RET tbl_lock_public_dp_parse_with_connidx(UINT8_T channel, UINT8_T conn_idx, VOID_T *dp_object)
{
    global_err_log_info("specified dp parse file is needed");
    return OPRT_OK;
}

VOID_T tbl_lock_dp_cmd_parse_handler_with_connidx(UINT8_T channel, UINT8_T conn_idx, UINT8_T *dps, UINT16_T dps_len)
{
    UINT16_T dps_index = 0;

    for (;;) {
        tuya_dp_ble_object_t *pdata = (tuya_dp_ble_object_t *)(dps + dps_index);
        pdata->dp_len = WORD_SWAP(pdata->dp_len);

        if (pdata->dp_len >= DP_DATA_SUPPORT_MAX_LEN) {
            tbl_lock_log_info("rcv lock dp, dp len err=[%d]", pdata->dp_len);
            return;
        }

        tbl_lock_public_dp_parse_with_connidx(channel, conn_idx, pdata);
        dps_index += (pdata->dp_len + 4);
        if (dps_index >= dps_len) {
            break;
        }
    }
}
#else
TUYA_WEAK_ATTRIBUTE OPERATE_RET tbl_lock_public_dp_parse(UINT8_T channel, VOID_T *dp_object)
{
    global_err_log_info("specified dp parse file is needed");
    return OPRT_OK;
}

VOID_T tbl_lock_dp_cmd_parse_handler(UINT8_T channel, UINT8_T *dps, UINT16_T dps_len)
{
    UINT16_T dps_index = 0;

    for (;;) {
        tuya_dp_ble_object_t *pdata = (tuya_dp_ble_object_t *)(dps + dps_index);
        pdata->dp_len = WORD_SWAP(pdata->dp_len);

        if (pdata->dp_len >= DP_DATA_SUPPORT_MAX_LEN) {
            tbl_lock_log_info("rcv lock dp, dp len err=[%d]", pdata->dp_len);
            return;
        }

        tbl_lock_public_dp_parse(channel, pdata);
        dps_index += (pdata->dp_len + 4);
        if (dps_index >= dps_len) {
            break;
        }
    }
}
#endif

OPERATE_RET tbl_lock_dp_response_add_ekeys_stu(UINT8_T step, UINT8_T cnt, UINT8_T ret, UINT16_T pwd_sn)
{
#if (configUSE_BLE_MODULE || TUYA_M2M_LOW_POWER_DEV || M2M_BLE_MODULE)
    OPERATE_RET report_ret;

    (VOID_T) pwd_sn;

    add_dp_report.step          = step;
    add_dp_report.capture_cnt   = cnt;
    add_dp_report.reslut        = ret;
    report_ret = tbl_lock_dp_object_report(TUYA_DP_ADD_OLT, DT_RAW, (UINT8_T *)&add_dp_report, SIZEOF(tuya_add_dp_report));

    /* 添加钥匙成功后主动上报一次全量列表, 避免云端直到网关开锁时才发现列表不一致 */
    if ((ADD_STEP_FINISH == step) && ((ADD_RET_RSV == ret) || (ADD_RET_SUCCESS == ret))) {
        (VOID_T)tbl_lock_common_online_dp_sync_all_ekeys_list(NULL, 0);
    }

    return report_ret;
#else
    return OPRT_NOT_SUPPORTED;
#endif
}

OPERATE_RET tbl_lock_common_clear_add_ekeys_filter_sn(VOID_T)
{
    //!< this sn is used for match with cloud sn
#if (TUYA_M2M_TYPE == TUYA_M2M_MATTER_OVER_THREAD && MATTER_OVER_THREAD_WITH_BLE_DUAL_MODE)
    extern VOID_T dp_parse_clear_add_ekey_comm_pwd_sn(VOID_T);
    dp_parse_clear_add_ekey_comm_pwd_sn();
#elif (configUSE_BLE_MODULE || TUYA_BLE_FEATURE_EXT_MODULE_ENABLE || M2M_BLE_MODULE)

#elif (M2M_WIFI_MODULE_TYPE_WBRU || M2M_WIFI_MODULE_TYPE_AC7916)

#elif (M2M_WIFI_MODULE_TYPE_RS9116)

#elif (M2M_WIFI_MODULE_TYPE_T31 || M2M_WIFI_MODULE_TYPE_WBRL || M2M_WIFI_MODULE_TYPE_WXU)

#endif

    return OPRT_OK;
}

#if (configUSE_BLE_MODULE || TUYA_M2M_LOW_POWER_DEV)

ENUM_ADD_EKEYS_ERR_RET tbl_lock_common_online_dp_add_ekeys_handler(tuya_add_dp_type *remote_pwd)
{
    ekeys_store_t ram_ekeys_data = {0};
    tuya_timeliness_attr ram_pwd_timeliness_attr;

    ENUM_ADD_EKEYS_ERR_RET add_ret;
    UINT16_T ekeys_sn;
    ENUM_OPEN_LOCK_EKEYS_TYPE ekeys_type = (ENUM_OPEN_LOCK_EKEYS_TYPE)remote_pwd->open_lock_type;

    if (tbl_lock_ekeys_type_pending(ekeys_type) != OPRT_OK) {
        return ADD_ERR_UNSUPPORT_TYPE;
    }

#if (configUSE_PWD_MODULE)
    if (ekeys_type == OPEN_LOCK_TYPE_PWD) {
        if (remote_pwd->pwd_len == 0 || remote_pwd->pwd_len > MAX_PASSWORD_NUMBERS)
            return ADD_ERR_PWD_LEN;

        ram_ekeys_data.info.bits1.pwd = 0;
        for (INT32_T i=0; i<remote_pwd->pwd_len; i++) {
            if (remote_pwd->pwd_content[(remote_pwd->pwd_len)-i-1] > 9) {
                return ADD_ERR_PWD_CONTENT;
            } else {
                ram_ekeys_data.info.bits1.pwd <<= 4;
                ram_ekeys_data.info.bits1.pwd |= remote_pwd->pwd_content[(remote_pwd->pwd_len)-i-1];
            }
        }
        if (ram_ekeys_data.info.bits1.pwd == 0x654321) {
            return ADD_ERR_WEAK_PWD;
        }
        tbl_lock_log_info("add comm pwd is ->[%x%08x], len->[%d]", \
                (UINT32_T)(ram_ekeys_data.info.bits1.pwd>>32), (UINT32_T)(ram_ekeys_data.info.bits1.pwd), \
                remote_pwd->pwd_len);
    }
#endif

#if (configUSE_PHONEKEY_MODULE)
    if (ekeys_type == OPEN_LOCK_TYPE_PHONEKEY) {
        UINT32_T phonekey = 0;

        if (remote_pwd->pwd_len != 4)
            return ADD_ERR_PWD_LEN;

        ram_ekeys_data.info.bits1.pwd = 0;
        memcpy(&phonekey, remote_pwd->pwd_content, remote_pwd->pwd_len);
        ram_ekeys_data.info.bits1.pwd = phonekey;

        if (ram_ekeys_data.info.bits1.pwd == 0) {
            return ADD_ERR_PWD_CONTENT;
        }
        tbl_lock_log_info("add comm pwd is ->[%x%08x], len->[%d]", \
                ram_ekeys_data.info.bits1.pwd, remote_pwd->pwd_len);
    }
#endif

    ram_ekeys_data.info.bits1.pwd_len    = remote_pwd->pwd_len;
    ram_ekeys_data.info.bits1.is_admin   = remote_pwd->admin_pending;
    ram_ekeys_data.info.bits1.account_id = remote_pwd->account_id;
    ram_ekeys_data.info.bits1.pwd_type   = remote_pwd->open_lock_type;
    ram_ekeys_data.info.bits1.len        = remote_pwd->pwd_len;
    ram_ekeys_data.info.bits1.slave_id   = 0;
#if (DEV_ROLE_AS_FITTING)
    UINT16_T slave_id = remote_pwd->slave_id;
    slave_id = WORD_SWAP(slave_id);
    ram_ekeys_data.info.bits1.slave_id = slave_id;
#endif

    memcpy(&ram_pwd_timeliness_attr, remote_pwd->time_attr, TIMELINESS_SIZE);
    add_ret = tbl_lock_ekeys_add_ekeys_handler(ekeys_type, &ekeys_sn, &ram_ekeys_data, &ram_pwd_timeliness_attr);
    if (add_ret != ADD_ERR_NULL) {
        return add_ret;
    }

    tysl_app_mgt_data.local_add_ekeys_condition = CONDITIONS_REMOTE;
    add_dp_report.pwd_sn = tbl_lock_ekeys_cal_index_by_store_sn(ekeys_type, ekeys_sn);
    add_dp_report.capture_cnt = 1;

    switch (ekeys_type) {
#if (configUSE_PWD_MODULE)
        case OPEN_LOCK_TYPE_PWD:
            tbl_lock_pwd_matching_update_password_data(PWD_MATCH_UPDATE_ADD, ekeys_sn);
            tbl_lock_ekeys_independent_clear_locking_info(OPEN_LOCK_TYPE_PWD);
            interactive_add_pwd_success(add_dp_report.pwd_sn, remote_pwd->admin_pending);
            break;
#endif
#if (configUSE_PHONEKEY_MODULE)
        case OPEN_LOCK_TYPE_PHONEKEY:
            tbl_lock_ekeys_independent_clear_locking_info(OPEN_LOCK_TYPE_PHONEKEY);
            interactive_add_phonekey_success(add_dp_report.pwd_sn, remote_pwd->admin_pending);
            break;
#endif
#if (configUSE_FP_MODULE)
        case OPEN_LOCK_TYPE_FP://录入次数
            add_dp_report.capture_cnt = tbl_lock_fp_get_enroll_nbs();
            tbl_lock_fp_enroll_start(ekeys_sn, FP_ENROLL_TIMEOUT_DURATION);
            break;
#endif
#if (configUSE_NFC_MODULE)
        case OPEN_LOCK_TYPE_NFC:
            tbl_lock_nfc_binding_start(ekeys_sn, NFC_BINDING_TIMEOUT_DURATION);
            break;
#endif
#if (configUSE_FACE_MODULE)
        case OPEN_LOCK_TYPE_FACE:
            add_dp_report.capture_cnt = tbl_lock_bm_get_enroll_nbs();
            tbl_lock_bm_enroll_start(BM_TYPE_FACE, ekeys_sn, FACE_ENROLL_TIMEOUT_DURATION);
            break;
#endif
#if (configUSE_PALM_VEIN_MODULE)
        case OPEN_LOCK_TYPE_PALM_VEIN:
            add_dp_report.capture_cnt = tbl_lock_bm_get_enroll_nbs();
            tbl_lock_bm_enroll_start(BM_TYPE_PALM_VEIN, ekeys_sn, PALM_VEIN_ENROLL_TIMEOUT_DURATION);
            break;
#endif
#if (configUSE_FINGER_VEIN_MODULE)
        case OPEN_LOCK_TYPE_FINGER_VEIN:
            add_dp_report.capture_cnt = tbl_lock_finger_vein_get_enroll_nbs();
            tbl_lock_finger_vein_enroll_start(ekeys_sn, FINGER_VEIN_ENROLL_TIMEOUT_DURATION);
            break;
#endif
#if (configUSE_IRIS_MODULE)
        case OPEN_LOCK_TYPE_IRIS:
            add_dp_report.capture_cnt = tbl_lock_iris_get_enroll_nbs();
            tbl_lock_iris_enroll_start(ekeys_sn, IRIS_ENROLL_TIMEOUT_DURATION);
            break;
#endif
        default:
            break;
    }

    return ADD_ERR_NULL;
}

OPERATE_RET tbl_lock_common_online_dp_cancel_add_ekeys(ENUM_OPEN_LOCK_EKEYS_TYPE cancel_open_lock_type)
{
    INT32_T ret = OPRT_OK;

#if (configUSE_FP_MODULE)
    if (cancel_open_lock_type == OPEN_LOCK_TYPE_FP) {
        tbl_lock_fp_enroll_broken();
    }
#endif

#if (configUSE_NFC_MODULE)
    if (cancel_open_lock_type == OPEN_LOCK_TYPE_NFC) {
        tbl_lock_nfc_binding_broken();
    }
#endif

#if (configUSE_FACE_MODULE)
    if (cancel_open_lock_type == OPEN_LOCK_TYPE_FACE) {
        tbl_lock_bm_enroll_broken(BM_TYPE_FACE);
    }
#endif

#if (configUSE_PALM_VEIN_MODULE)
    if (cancel_open_lock_type == OPEN_LOCK_TYPE_PALM_VEIN) {
        tbl_lock_bm_enroll_broken(BM_TYPE_PALM_VEIN);
    }
#endif

#if (configUSE_FINGER_VEIN_MODULE)
    if (cancel_open_lock_type == OPEN_LOCK_TYPE_FINGER_VEIN) {
        tbl_lock_finger_vein_enroll_broken();
    }
#endif

#if (configUSE_IRIS_MODULE)
    if (cancel_open_lock_type == OPEN_LOCK_TYPE_IRIS) {
        tbl_lock_iris_enroll_broken();
    }
#endif

    tbl_lock_log_info("ekeys_type=[%d] enroll broken, as link lost or app cancel", cancel_open_lock_type);
    return ret;
}

OPERATE_RET tbl_lock_common_online_dp_delete_ekeys(tuya_del_dp_type *info)
{
    OPERATE_RET ret = OPRT_OK;
    UINT16_T ekeys_sn = info->pwd_sn;
    UINT8_T ekeys_type = info->del_type;

    tbl_lock_log_info("del open lock type, ekeys type->[%d], user id->[%d], ekeys_sn->[%d]", ekeys_type, info->account_id, ekeys_sn);
    if (ekeys_type == TY_DEL_USER) {
        /* delete user */
        tbl_lock_del_ekeys_under_account(info->account_id);
    } else {
        /* delete a open lock type under user */
        if (ekeys_sn == 0x00) {
            return OPRT_INVALID_PARM;
        }

        ekeys_sn = tbl_lock_ekeys_cal_store_sn_by_index(ekeys_type, ekeys_sn);
        ENUM_CFG_EKEYS_RET ret_del = tbl_lock_ekeys_del_specified_ekeys_with_type(ekeys_type, ekeys_sn);

        if (ret_del == OP_CODE_SUCCESS) {
            interactive_comn_delete_one_ekey_success(ekeys_sn, ekeys_type);
        } else {
            global_err_log_info("delete_ekeys fail->[%d]", ret_del);
            ret = OPRT_COM_ERROR;
        }
    }

    if (OPRT_OK == ret) {
        /* 删除钥匙成功后主动上报一次全量列表 */
        (VOID_T)tbl_lock_common_online_dp_sync_all_ekeys_list(NULL, 0);
    }

    return ret;
}

OPERATE_RET tbl_lock_common_online_dp_config_user_role(UINT8_T account_id, BOOL_T is_admin)
{
    return tbl_lock_ekeys_config_user_role(account_id, is_admin);
}

ENUM_CFG_EKEYS_RET tbl_lock_common_online_dp_config_ekeys(tuya_cfg_dp_type *info)
{
    ENUM_CFG_EKEYS_RET ret = OP_CODE_SUCCESS;
    UINT16_T ekeys_sn = info->pwd_sn;
    UINT8_T ekeys_type = info->cfg_type;
    UINT64_T modify_pwd = 0;
    ekeys_store_t ram_ekeys_data;

    if (info->cfg_type == TY_CFG_TIMELINESS) {
        /* config user timeliness attribute */
        if (tbl_lock_ekeys_cfg_timeliness_attr_under_account(info->account_id, info->is_admin, (tuya_timeliness_attr *)(&info->time_attr[0])) != OPRT_OK) {
            return OP_CODE_ERR_INTERNAL;
        }
    } else if (info->cfg_type == TY_CFG_USER_ROLE) {
        /* config user role */
        if (tbl_lock_common_online_dp_config_user_role(info->account_id, info->is_admin)) {
            return OP_CODE_ERR_INTERNAL;
        }
    } else if (info->cfg_type == TY_CFG_PWD) {
        /* only config password content */
        if ((ekeys_sn > (MAX_EKEYS_COUNT-1)) || (ekeys_sn == 0)) {
            return OP_CODE_ERR_PWDSN;
        }

        ekeys_sn = tbl_lock_ekeys_cal_store_sn_by_index(ekeys_type, ekeys_sn);
        tbl_lock_storage_read_ekey_data(SIZEOF(ekeys_store_t)*(ekeys_sn), (UINT8_T *)(&ram_ekeys_data), SIZEOF(ekeys_store_t));
        if (ram_ekeys_data.info.bits1.pwd_type != info->cfg_type)
            return OP_CODE_ERR_PARAS;
//        else if (ram_ekeys_data.info.bits1.is_admin != info->is_admin)
//            return OP_CODE_ERR_PARAS;
        else if (ram_ekeys_data.info.bits1.account_id != info->account_id)
            return OP_CODE_ERR_PARAS;
        else if (info->pwd_len == 0 || info->pwd_len > MAX_PASSWORD_NUMBERS)
            return OP_CODE_ERR_PWD_LEN;

        for (INT32_T i=0; i<info->pwd_len; i++) {
            if (info->pwd_content[(info->pwd_len)-i-1] > 9) {
                return OP_CODE_ERR_PWD_CONTENT;
            } else {
                modify_pwd <<= 4;
                modify_pwd |= info->pwd_content[(info->pwd_len)-i-1];
            }
        }

        tbl_lock_log_info("modify comm pwd is ->[%x]", modify_pwd);
        ram_ekeys_data.info.bits1.pwd_len = info->pwd_len;
        ram_ekeys_data.info.bits1.len = info->pwd_len;
        ram_ekeys_data.info.bits1.pwd = modify_pwd;
        tbl_lock_storage_write_ekey_data(SIZEOF(ekeys_store_t)*ekeys_sn, (UINT8_T *)(&ram_ekeys_data), SIZEOF(ekeys_store_t));
    } else {
        global_err_log_info("unsupport ekey type: %d", info->cfg_type);
        ret = OP_CODE_ERR_PARAS;
    }

    if (OP_CODE_SUCCESS == ret) {
        /* 修改钥匙成功后主动上报一次全量列表 */
        (VOID_T)tbl_lock_common_online_dp_sync_all_ekeys_list(NULL, 0);
    }
    return ret;
}

STATIC BOOL_T is_open_lock_type_within_query_rang(ENUM_OPEN_LOCK_EKEYS_TYPE type, UINT8_T *data, UINT16_T dlen)
{
    BOOL_T pending = FALSE;

    /* dlen 为 0 表示查询全部类型, 供钥匙变更后主动上报全量列表使用 */
    if ((data == NULL) || (dlen == 0)) {
        return TRUE;
    }

    for (INT32_T i=0; i<dlen; i++) {
        if (type == data[i]) {
            pending = TRUE;
            //tbl_lock_log_info("ekeys type matched ->[%d], idx: %d", type, i);
            break;
        }
    }

    return pending;
}

OPERATE_RET tbl_lock_common_online_dp_sync_all_ekeys_list(UINT8_T *data, UINT16_T dlen)
{
    OPERATE_RET err_code = OPRT_OK;
    ekeys_store_t ram_ekeys_data;
    UINT8_T *sync_buf = NULL;
    UINT8_T sync_counter = 0, pkg_seq = 0;
    UINT16_T offset = 0;    //!< fitting 形态每条 6 字节, 50 条时 294 会溢出 UINT8_T
    UINT8_T ekeys_type;
    UINT8_T pwd_sn = 0;
    UINT8_T per_sync_data_size = 4;

#if (DEV_ROLE_AS_FITTING)
    per_sync_data_size += 2;
#endif

    sync_buf = (UINT8_T *)tal_malloc((MAX_EKEYS_COUNT*per_sync_data_size) + 2);
    TUYA_LOCK_CHECK_NULL_RETURN(sync_buf, OPRT_MALLOC_FAILED);

    sync_counter = 0;
    sync_buf[0] = SYNC_ING;
    sync_buf[1] = pkg_seq;

    tbl_lock_log_hexdump_info("pwdsn_bitmap:", (UINT8_T*)&tysl_app_mgt_data.pwdsn_bitmap[0], PWDSN_BITMAP_GROUP);
    for (INT32_T i=1; i<MAX_EKEYS_COUNT; i++) {
        if (FALSE != tbl_lock_ekeys_is_specified_sn_valid(i)) {
            tbl_lock_storage_read_ekey_data(SIZEOF(ekeys_store_t)*i, (UINT8_T *)(&ram_ekeys_data), SIZEOF(ekeys_store_t));

            ekeys_type = (ram_ekeys_data.info.bits1.pwd_type == OPEN_LOCK_TYPE_TEMPORARY_PWD) ? \
					(OPEN_LOCK_TYPE_REAL_TEMPORARY_PWD) : (ram_ekeys_data.info.bits1.pwd_type);

            if (is_open_lock_type_within_query_rang((ENUM_OPEN_LOCK_EKEYS_TYPE)ekeys_type, data, dlen) == FALSE) {
                continue;
            }

            /* 4 bytes as a gpoup, means open lock type property
             * [pwdsn]          1byte
             * [open lock type] 1byte
             * [user_id]        1byte
             * [ekeys_state]    1byte
            */
            pwd_sn = tbl_lock_ekeys_cal_index_by_store_sn(ekeys_type, i);

            offset = sync_counter * per_sync_data_size;
            sync_buf[2 + offset] = pwd_sn;
            sync_buf[3 + offset] = ekeys_type;
            sync_buf[4 + offset] = ram_ekeys_data.info.bits1.account_id;
            sync_buf[5 + offset] = (ram_ekeys_data.info.bits1.pwd_stu == EKEYS_STATE_AVAILABLE) ? (1) : (0);
#if (DEV_ROLE_AS_FITTING)
            sync_buf[6 + offset] = (UINT8_T)(ram_ekeys_data.info.bits1.slave_id >> 8);
            sync_buf[7 + offset] = (UINT8_T)(ram_ekeys_data.info.bits1.slave_id);
#endif

            sync_counter += 1;
        }

        if (sync_counter >= SYNC_DATA_MAX_COMBINE_NUMS) {
            tbl_lock_dp_object_report(TUYA_DP_SYNC_ALL_OPEN_LOCK_TYPE_LIST, DT_RAW, sync_buf, (2 + sync_counter*per_sync_data_size));

            sync_counter = 0;
            pkg_seq += 1;
            sync_buf[0] = SYNC_ING;
            sync_buf[1] = pkg_seq;
        }
    }

    if (sync_counter != 0) {
        pkg_seq += 1;
        tbl_lock_dp_object_report(TUYA_DP_SYNC_ALL_OPEN_LOCK_TYPE_LIST, DT_RAW, sync_buf, (2 + sync_counter*per_sync_data_size));
    }

    /* sync finish pkg */
    sync_buf[0] = SYNC_END;
    sync_buf[1] = pkg_seq;
    tbl_lock_dp_object_report(TUYA_DP_SYNC_ALL_OPEN_LOCK_TYPE_LIST, DT_RAW, sync_buf, 2);

    tal_free(sync_buf);
    return err_code;
}

#if (configUSE_PWD_MODULE)

#if (ADD_TMP_PWD_TYPE_WITH_STU)

ENUM_CFG_EKEYS_RET tbl_lock_common_online_dp_add_temporary_pwd_with_stu(tuya_add_tmp_pwd_type_with_stu *remote_pwd, UINT16_T *pwd_sn)
{
    if (remote_pwd->stu != 0 && remote_pwd->stu != 1) {
        return OP_CODE_ERR_PARAS;
    }

    remote_pwd->msg_uuid = WORD_SWAP(remote_pwd->msg_uuid);
    return tbl_lock_ekeys_add_temporary_pwd(&remote_pwd->attr, pwd_sn, remote_pwd->stu, remote_pwd->msg_uuid);
}

ENUM_CFG_EKEYS_RET tbl_lock_common_online_dp_cfg_temporary_pwd_with_stu(tuya_cfg_tmp_pwd_type *remote_pwd)
{
    ekeys_store_t ram_ekeys_data;
    ekeys_attr_store_t ram_ekeys_attr_data;
    UINT16_T ekeys_sn = remote_pwd->pwd_sn;
    UINT64_T modify_pwd = 0;

    //if (remote_pwd->type != TMP_PWD_TYPE_CNTS && remote_pwd->type != TMP_PWD_TYPE_CYCLE)
    if (remote_pwd->stu != 0 && remote_pwd->stu != 1)
        return OP_CODE_ERR_PARAS;
    else if ((ekeys_sn > (MAX_EKEYS_COUNT-1)) || (ekeys_sn == 0))
        return OP_CODE_ERR_PARAS;

    tbl_lock_storage_read_ekey_data(SIZEOF(ekeys_store_t)*(ekeys_sn), (UINT8_T *)(&ram_ekeys_data), SIZEOF(ekeys_store_t));
    tbl_lock_storage_read_ekey_attr_data(SIZEOF(ekeys_attr_store_t)*(ekeys_sn), (UINT8_T *)&ram_ekeys_attr_data, SIZEOF(ekeys_attr_store_t));
    if (ram_ekeys_data.info.bits1.pwd_type != OPEN_LOCK_TYPE_TEMPORARY_PWD)
        return OP_CODE_ERR_PARAS;

    ram_ekeys_data.info.bits1.pwd_stu = (remote_pwd->stu == 0) ? (EKEYS_STATE_UNAVAILABLE) : (EKEYS_STATE_AVAILABLE);
    if (remote_pwd->attr.pwd_len) {
        if (remote_pwd->attr.pwd_len > MAX_PASSWORD_NUMBERS)
            return OP_CODE_ERR_PWD_LEN;

        for (INT32_T i=0; i<remote_pwd->attr.pwd_len; i++) {
            if (remote_pwd->attr.pwd_content[(remote_pwd->attr.pwd_len)-i-1] > KEYPAD_SUPPORT_MAX_NUMS) {
                return OP_CODE_ERR_PWD_CONTENT;
            } else {
                modify_pwd <<= 4;
                modify_pwd |= remote_pwd->attr.pwd_content[(remote_pwd->attr.pwd_len)-i-1];
            }
        }
        tbl_lock_log_info("modify temporary pwd is ->[%x]", modify_pwd);

        ram_ekeys_data.info.bits1.pwd_len = remote_pwd->attr.pwd_len;
        ram_ekeys_data.info.bits1.len = remote_pwd->attr.pwd_len;
        ram_ekeys_data.info.bits1.pwd = modify_pwd;
    }

    tuya_timeliness_attr *attr_info = (tuya_timeliness_attr *)(&remote_pwd->attr.timeliness);
    ram_ekeys_attr_data.info.nTimes          = (remote_pwd->type == TMP_PWD_TYPE_CNTS) ? (remote_pwd->attr.open_lock_cnt) : (0);
    ram_ekeys_attr_data.info.start_time      = DWORD_SWAP(attr_info->start_time);
    ram_ekeys_attr_data.info.end_time        = DWORD_SWAP(attr_info->end_time);
    ram_ekeys_attr_data.info.cycle_type      = attr_info->cycle_type;
    ram_ekeys_attr_data.info.cycle_data      = DWORD_SWAP(attr_info->cycle_data);
    ram_ekeys_attr_data.info.start_timeslot  = ((UINT16_T)(attr_info->start_timeslot[0]) * 60 + attr_info->start_timeslot[1]);
    ram_ekeys_attr_data.info.end_timeslot    = ((UINT16_T)(attr_info->end_timeslot[0]) * 60 + attr_info->end_timeslot[1]);

    tbl_lock_log_info("modify temporary timeliness attr paras-> [%d]-[%d-%d]-[%x-0x%x]-[%d-%d]",
                ram_ekeys_attr_data.info.nTimes, \
                ram_ekeys_attr_data.info.start_time, ram_ekeys_attr_data.info.end_time, \
                ram_ekeys_attr_data.info.cycle_type, ram_ekeys_attr_data.info.cycle_data, \
                ram_ekeys_attr_data.info.start_timeslot, ram_ekeys_attr_data.info.end_timeslot);

    tbl_lock_storage_write_ekey_data(SIZEOF(ekeys_store_t)*ekeys_sn, (UINT8_T *)(&ram_ekeys_data), SIZEOF(ekeys_store_t));
    tbl_lock_storage_write_ekey_attr_data(SIZEOF(ekeys_attr_store_t)*ekeys_sn, (UINT8_T *)(&ram_ekeys_attr_data), SIZEOF(ekeys_attr_store_t));
    return OP_CODE_SUCCESS;
}

#endif //ADD_TMP_PWD_TYPE_WITH_STU

#if (ADD_TMP_PWD_TYPE_WITH_TYPE)

ENUM_CFG_EKEYS_RET tbl_lock_common_online_dp_add_temporary_pwd_with_type(tuya_add_tmp_pwd_type_with_type *remote_pwd, UINT16_T *pwd_sn)
{
    if (remote_pwd->type != TMP_PWD_TYPE_CNTS && remote_pwd->type != TMP_PWD_TYPE_CYCLE) {
        return OP_CODE_ERR_PARAS;
    }

#if (!DEV_ROLE_AS_FITTING)
    return tbl_lock_ekeys_add_temporary_pwd(&remote_pwd->attr, pwd_sn, remote_pwd->type, 0);
#else
    UINT16_T slave_id = remote_pwd->slave_id;
    slave_id = WORD_SWAP(slave_id);
    return tbl_lock_ekeys_add_temporary_pwd(&remote_pwd->attr, pwd_sn, remote_pwd->type, slave_id);
#endif
}

ENUM_CFG_EKEYS_RET tbl_lock_common_online_dp_cfg_temporary_pwd_with_type(tuya_cfg_tmp_pwd_type *remote_pwd)
{
    ekeys_store_t ram_ekeys_data;
    ekeys_attr_store_t ram_ekeys_attr_data;
    UINT16_T ekeys_sn = remote_pwd->pwd_sn;
    UINT64_T modify_pwd = 0;

    if (remote_pwd->type != TMP_PWD_TYPE_CNTS && remote_pwd->type != TMP_PWD_TYPE_CYCLE)
        return OP_CODE_ERR_PARAS;
    else if ((ekeys_sn > (MAX_EKEYS_COUNT-1)) || (ekeys_sn == 0))
        return OP_CODE_ERR_PARAS;

    tbl_lock_storage_read_ekey_data(SIZEOF(ekeys_store_t)*(ekeys_sn), (UINT8_T *)(&ram_ekeys_data), SIZEOF(ekeys_store_t));
    tbl_lock_storage_read_ekey_attr_data(SIZEOF(ekeys_attr_store_t)*(ekeys_sn), (UINT8_T *)&ram_ekeys_attr_data, SIZEOF(ekeys_attr_store_t));
    if (ram_ekeys_data.info.bits1.pwd_type != OPEN_LOCK_TYPE_TEMPORARY_PWD) {
        return OP_CODE_ERR_PARAS;
    }

    /* if param's pwd length is zero, it means not modify password content */
    if (remote_pwd->attr.pwd_len) {
        if (remote_pwd->attr.pwd_len > MAX_PASSWORD_NUMBERS)
            return OP_CODE_ERR_PWD_LEN;

        for (INT32_T i=0; i<remote_pwd->attr.pwd_len; i++) {
            if (remote_pwd->attr.pwd_content[(remote_pwd->attr.pwd_len)-i-1] > KEYPAD_SUPPORT_MAX_NUMS) {
                return OP_CODE_ERR_PWD_CONTENT;
            } else {
                modify_pwd <<= 4;
                modify_pwd |= remote_pwd->attr.pwd_content[(remote_pwd->attr.pwd_len)-i-1];
            }
        }
        tbl_lock_log_info("modify temporary pwd is ->[%x]", modify_pwd);

        ram_ekeys_data.info.bits1.pwd_len = remote_pwd->attr.pwd_len;
        ram_ekeys_data.info.bits1.len = remote_pwd->attr.pwd_len;
        ram_ekeys_data.info.bits1.pwd = modify_pwd;
    }

    tuya_timeliness_attr *attr_info = (tuya_timeliness_attr *)(&remote_pwd->attr.timeliness);
    if (remote_pwd->type == TMP_PWD_TYPE_CNTS) {
        ram_ekeys_attr_data.info.nTimes          = remote_pwd->attr.open_lock_cnt;
        ram_ekeys_attr_data.info.start_time      = DWORD_SWAP(attr_info->start_time);
        ram_ekeys_attr_data.info.end_time        = DWORD_SWAP(attr_info->end_time);
    } else {
        ram_ekeys_attr_data.info.nTimes          = 0;
        ram_ekeys_attr_data.info.start_time      = DWORD_SWAP(attr_info->start_time);
        ram_ekeys_attr_data.info.end_time        = DWORD_SWAP(attr_info->end_time);
        ram_ekeys_attr_data.info.cycle_type      = attr_info->cycle_type;
        ram_ekeys_attr_data.info.cycle_data      = DWORD_SWAP(attr_info->cycle_data);
        ram_ekeys_attr_data.info.start_timeslot  = ((UINT16_T)(attr_info->start_timeslot[0]) * 60 + attr_info->start_timeslot[1]);
        ram_ekeys_attr_data.info.end_timeslot    = ((UINT16_T)(attr_info->end_timeslot[0]) * 60 + attr_info->end_timeslot[1]);
    }

    tbl_lock_log_info("modfiy temporary timeliness attr paras-> [%d]-[%d-%d]-[%x-0x%x]-[%d-%d]",
                ram_ekeys_attr_data.info.nTimes, \
                ram_ekeys_attr_data.info.start_time, ram_ekeys_attr_data.info.end_time, \
                ram_ekeys_attr_data.info.cycle_type, ram_ekeys_attr_data.info.cycle_data, \
                ram_ekeys_attr_data.info.start_timeslot, ram_ekeys_attr_data.info.end_timeslot);

    tbl_lock_storage_write_ekey_data(SIZEOF(ekeys_store_t)*ekeys_sn, (UINT8_T *)(&ram_ekeys_data), SIZEOF(ekeys_store_t));
    tbl_lock_storage_write_ekey_attr_data(SIZEOF(ekeys_attr_store_t)*ekeys_sn, (UINT8_T *)(&ram_ekeys_attr_data), SIZEOF(ekeys_attr_store_t));
    return OP_CODE_SUCCESS;
}

#endif //( ADD_TMP_PWD_TYPE_WITH_TYPE)

ENUM_CFG_EKEYS_RET tbl_lock_common_online_dp_del_temporary_pwd(UINT8_T pwd_sn)
{
    return tbl_lock_ekeys_del_specified_ekeys_with_type(OPEN_LOCK_TYPE_TEMPORARY_PWD, pwd_sn);
}

#endif // (configUSE_PWD_MODULE)

ENUM_REMOTE_UNLOCK_RET tbl_lock_common_online_dp_remote_unlock(tuya_remote_unlock_type *info, UINT16_T dp_data_len)
{
    ENUM_REMOTE_UNLOCK_RET err_code = REMOTE_UNLOCK_SUCCESS;
    ENUM_OPEN_LOCK_METHOD_TYPE auth_type;
    remote_unlock_secret_key_t match_key;

    CfgInfoStoreType ram_cfg_data;
    tbl_lock_storage_read_cfg_info(0, (UINT8_T *)&ram_cfg_data, SIZEOF(CfgInfoStoreType));
    memcpy(&match_key, &ram_cfg_data.info.remote_unlock_secret_key, SIZEOF(remote_unlock_secret_key_t));

    if (info->stu != 0 && info->stu != 1)
        return REMOTE_UNLOCK_FAILED;
    else if (strncmp((CHAR_T *)match_key.key, (CHAR_T *)(info->key), REMOTE_UNLOCK_SECRET_KEY_SIZE) != 0)
        return REMOTE_UNLOCK_ERR_SECRET_KEY;
    else if (info->type > BLE_UNLOCK)
        return REMOTE_UNLOCK_FAILED;

    tbl_lock_log_info("remote unlock type->[%d]", info->type);
    if (info->stu == 0) {
        /* push locked record */
        ENUM_CLOSE_LOCK_RECORD_TYPE closed_type = (info->type == AUDIO_REMOTE_UNLOCK) ? (CLOSE_LOCK_TYPE_AUDIO) : (CLOSE_LOCK_TYPE_APP_REMOTE);
        tbl_lock_record_push_closelock_record(closed_type, info->user_id);

        tbl_lock_close_lock_immediately();
    } else {
        /* open doorlock */
#if (TUYA_M2M_REQUEST_REMOTE_UNLOCK_ENABLE)
        if (tysl_app_mgt_data.request_remote_unlock_stu) {
            tysl_app_mgt_data.request_remote_unlock_countdown = 0;
            tbl_lock_stop_request_remote_unlock();
        }
#endif

#if (configSUPPORT_MECHANICAL_ANTILOCK || ELECT_ANTILOCK_RESTRICTS_ALL_REGULAR_USER || ELECT_ANTILOCK_RESTRICTS_ALL_USER)
        UINT8_T admin_stu = 1;  //previously panel can not differentiate regular user, directly allow unlock
        if (dp_data_len > 13) {
            // ble_lock_2.0 add admin stu
            admin_stu = info->admin_stu;
        }

        if (FALSE != tbl_lock_anti_lock_mode_restricts_unlocking_pending(admin_stu)) {
            return REMOTE_UNLOCK_FAILED;
        }
#endif

        if (FALSE == tbl_lock_repeat_unlock_permission_pending())
            return REMOTE_UNLOCK_SUCCESS;

        err_code = REMOTE_UNLOCK_SUCCESS;

        if (info->type == UNKNOW_REMOTE_UNLOCK || info->type == APP_REMOTE_UNLOCK)
            auth_type = AUTHENTICATION_TYPE_APP_REMOTE;
        else if (info->type == AUDIO_REMOTE_UNLOCK)
            auth_type = AUTHENTICATION_TYPE_AUDIO_REMOTE;
        else if (info->type == BLE_UNLOCK)
            auth_type = AUTHENTICATION_TYPE_BLE;

        tuya_smartlock_operate_doorlock(TRUE, OPEN_LOCK_WITH_CLOSE, auth_type, info->user_id);

        tbl_lock_push_auth_record_policy(info->user_id, auth_type, info->user_id);
    }

    return err_code;
}

#endif

OPERATE_RET tbl_lock_common_online_dp_config_ekeys_stu(tuya_cfg_pwd_stu *info)
{
    return tbl_lock_config_ekeys_stu((UINT16_T)(info->pwd_sn), info->para);
}

OPERATE_RET tbl_lock_common_online_dp_config_user_stu(tuya_cfg_account_stu *info)
{
    return tbl_lock_config_user_stu(info->user_id, info->para);
}

#endif

