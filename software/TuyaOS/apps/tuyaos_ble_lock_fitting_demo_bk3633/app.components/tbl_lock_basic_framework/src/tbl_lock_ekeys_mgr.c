/**
 * @file tbl_lock_ekeys_mgr.c
 * @brief This is tbl_lock_ekeys_mgr file
 * @version 1.0
 * @date 2021-09-10
 *
 * @copyright Copyright 2021-2023 Tuya Inc. All Rights Reserved.
 *
 */

#include "tuya_smartlock_config.h"

#if (configUSE_PWD_MODULE || configUSE_FP_MODULE || configUSE_NFC_MODULE || configUSE_BM_MODULE || DEV_ROLE_AS_FITTING || configUSE_PHONEKEY_MODULE)
#include "tbl_lock_ekeys_mgr.h"
#include "tbl_lock_ekeys_locking_mgr.h"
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
OPERATE_RET tbl_lock_ekeys_type_pending(ENUM_OPEN_LOCK_EKEYS_TYPE ekeys_type)
{
    if (0) {
#if (configUSE_PWD_MODULE)
    } else if (ekeys_type == OPEN_LOCK_TYPE_PWD) {
#endif
#if (configUSE_FP_MODULE)
    } else if (ekeys_type == OPEN_LOCK_TYPE_FP) {
#endif
#if (configUSE_NFC_MODULE)
    } else if (ekeys_type == OPEN_LOCK_TYPE_NFC) {
#endif
#if (configUSE_FACE_MODULE)
    } else if (ekeys_type == OPEN_LOCK_TYPE_FACE) {
#endif
#if (configUSE_PALM_VEIN_MODULE)
    } else if (ekeys_type == OPEN_LOCK_TYPE_PALM_VEIN) {
#endif
#if (configUSE_FINGER_VEIN_MODULE)
    } else if (ekeys_type == OPEN_LOCK_TYPE_FINGER_VEIN) {
#endif
#if (configUSE_IRIS_MODULE)
    } else if (ekeys_type == OPEN_LOCK_TYPE_IRIS) {
#endif
#if (configUSE_PHONEKEY_MODULE)
    } else if (ekeys_type == OPEN_LOCK_TYPE_PHONEKEY) {
#endif
    } else {
        global_err_log_info("unsupport ekeys type: %d", ekeys_type);
        return OPRT_INVALID_PARM;
    }

    return OPRT_OK;
}

STATIC UINT16_T tbl_lock_ekeys_cal_store_sn_offset(ENUM_OPEN_LOCK_EKEYS_TYPE ekey_type)
{
    UINT16_T offset = 0;    //#if (EKEYS_ALLOCATION_POLICY_UNIFIED)

#if (EKEYS_ALLOCATION_POLICY_INDEPENDENT)
    switch (ekey_type) {
        case OPEN_LOCK_TYPE_PWD:
            offset = 0;
            break;

        case OPEN_LOCK_TYPE_FP:
            offset = EKEYS_PWD_CAPACITY;
            break;

        case OPEN_LOCK_TYPE_NFC:
            offset = EKEYS_PWD_CAPACITY + EKEYS_FP_CAPACITY;
            break;

        case OPEN_LOCK_TYPE_FACE:
            offset = EKEYS_PWD_CAPACITY + EKEYS_FP_CAPACITY + EKEYS_NFC_CAPACITY;
            break;

        case OPEN_LOCK_TYPE_PALM_VEIN:
            offset = (EKEYS_PWD_CAPACITY + EKEYS_FP_CAPACITY + EKEYS_NFC_CAPACITY + \
                      EKEYS_FACE_CAPACITY);
            break;

        case OPEN_LOCK_TYPE_FINGER_VEIN:
            offset = (EKEYS_PWD_CAPACITY + EKEYS_FP_CAPACITY + EKEYS_NFC_CAPACITY + \
                      EKEYS_FACE_CAPACITY + EKEYS_PALM_VEIN_CAPACITY);
            break;

        case OPEN_LOCK_TYPE_IRIS:
            offset = (EKEYS_PWD_CAPACITY + EKEYS_FP_CAPACITY + EKEYS_NFC_CAPACITY + \
                      EKEYS_FACE_CAPACITY + EKEYS_PALM_VEIN_CAPACITY + EKEYS_FINGER_VEIN_CAPACITY);
            break;

        case OPEN_LOCK_TYPE_PHONEKEY:
            offset = (EKEYS_PWD_CAPACITY + EKEYS_FP_CAPACITY + EKEYS_NFC_CAPACITY + \
                      EKEYS_FACE_CAPACITY + EKEYS_PALM_VEIN_CAPACITY + EKEYS_FINGER_VEIN_CAPACITY + EKEYS_IRIS_CAPACITY);
            break;

        default:
            tbl_lock_log_info("current ekey not support, type: %d", ekey_type);
            break;
    }
#endif

    return offset;
}

STATIC UINT16_T tbl_lock_ekeys_get_capacity(ENUM_OPEN_LOCK_EKEYS_TYPE ekey_type)
{
    UINT16_T capacity = 0;

#if (EKEYS_ALLOCATION_POLICY_INDEPENDENT)
    if (ekey_type == OPEN_LOCK_TYPE_PWD) {
        capacity = EKEYS_PWD_CAPACITY;
    } else if (ekey_type == OPEN_LOCK_TYPE_FP) {
        capacity = EKEYS_FP_CAPACITY;
    } else if (ekey_type == OPEN_LOCK_TYPE_NFC) {
        capacity = EKEYS_NFC_CAPACITY;
    } else if (ekey_type == OPEN_LOCK_TYPE_FACE) {
        capacity = EKEYS_FACE_CAPACITY;
    } else if (ekey_type == OPEN_LOCK_TYPE_PALM_VEIN) {
        capacity = EKEYS_PALM_VEIN_CAPACITY;
    } else if (ekey_type == OPEN_LOCK_TYPE_FINGER_VEIN) {
        capacity = EKEYS_FINGER_VEIN_CAPACITY;
    } else if (ekey_type == OPEN_LOCK_TYPE_IRIS) {
        capacity = EKEYS_IRIS_CAPACITY;
    } else if (ekey_type == OPEN_LOCK_TYPE_PHONEKEY) {
        capacity = EKEYS_PHONEKEY_CAPACITY;
    } else {
        capacity = 0;
    }
#elif (EKEYS_ALLOCATION_POLICY_UNIFIED)
    capacity = STORAGE_EKEYS_MAX_ITEMS - 1; // ekeys started at 1 not 0
#endif
    return capacity;
}

STATIC OPERATE_RET tbl_lock_ekeys_malloc_pwdsn(ENUM_OPEN_LOCK_EKEYS_TYPE ekeys_type, UINT16_T *pwd_sn)
{
    INT32_T bitmap_ret = -1;
    UINT16_T start_pwdsn, end_pwdsn;
    UINT16_T malloc_pwdsn = STORAGE_EKEYS_MAX_ITEMS;

    if (pwd_sn == NULL) {
        return OPRT_INVALID_PARM;
    }

#if (EKEYS_ALLOCATION_POLICY_INDEPENDENT)
    if (tbl_lock_ekeys_type_pending(ekeys_type) != OPRT_OK) {
        return OPRT_INVALID_PARM;
    }
#endif

    start_pwdsn = 1 + tbl_lock_ekeys_cal_store_sn_offset(ekeys_type);
    end_pwdsn = start_pwdsn + tbl_lock_ekeys_get_capacity(ekeys_type);
    tbl_lock_log_info("add ekeys type:%d, range: [%d~%d]", ekeys_type, start_pwdsn, end_pwdsn);

    for (INT32_T n=start_pwdsn; n<end_pwdsn; n++) {
        if ((tysl_app_mgt_data.pwdsn_bitmap[n/32] & (1 << (n%32))) == 0) {
            bitmap_ret = 0;
            malloc_pwdsn = n;
            break;
        }
    }

    if (bitmap_ret) {
        return OPRT_NOT_FOUND;
    } else if (malloc_pwdsn > (STORAGE_EKEYS_MAX_ITEMS-1)) {
        return OPRT_EXCEED_UPPER_LIMIT;
    } else {
        *pwd_sn = malloc_pwdsn;
        tbl_lock_log_info("malloc pwdsn->[%d]", malloc_pwdsn);
        return OPRT_OK;
    }
}

STATIC OPERATE_RET tbl_lock_free_malloc_pwdsn_async(UINT16_T pwd_sn)
{
    UINT16_T n = pwd_sn;

    tbl_lock_log_info("free pwdsn async->[%d]", pwd_sn);
    tysl_app_mgt_data.pwdsn_bitmap[n/32] &= ~(1 << (n%32));
    return OPRT_OK;
}

STATIC OPERATE_RET tbl_lock_update_free_malloc_pwdsn_async(VOID_T)
{
    tbl_lock_log_info("update free pwdsn async");
    tbl_lock_storage_write_cfg_info(CFG_INFO_PWDSN_BITMAP_ADDR, (UINT8_T *)&(tysl_app_mgt_data.pwdsn_bitmap), PWDSN_BITMAP_SIZE);
    return OPRT_OK;
}

STATIC OPERATE_RET tbl_lock_update_malloc_pwdsn(UINT16_T pwd_sn)
{
    UINT16_T n = pwd_sn;

    tbl_lock_log_info("update pwdsn->[%d]", pwd_sn);
    tysl_app_mgt_data.pwdsn_bitmap[n/32] |= (1 << (n%32));
    tbl_lock_storage_write_cfg_info(CFG_INFO_PWDSN_BITMAP_ADDR, (UINT8_T *)&(tysl_app_mgt_data.pwdsn_bitmap), PWDSN_BITMAP_SIZE);

    return OPRT_OK;
}

STATIC OPERATE_RET tbl_lock_free_malloc_pwdsn(UINT16_T pwd_sn)
{
    tbl_lock_free_malloc_pwdsn_async(pwd_sn);
    tbl_lock_update_free_malloc_pwdsn_async();
    return OPRT_OK;
}

OPERATE_RET tbl_lock_ekeys_free_all_malloc_pwdsn(VOID)
{
    //!< when clear local user data, clear pwdsn_bitmap info in the RAM & Flash
    tbl_lock_log_info("free all malloc ekeys bitmap");

    // for (INT32_T n=1; n<STORAGE_EKEYS_MAX_ITEMS; n++) {
    //     tysl_app_mgt_data.pwdsn_bitmap[n/32] &= ~(1 << (n%32));
    // }

    for (INT32_T i=0; i<PWDSN_BITMAP_GROUP; i++) {
        tysl_app_mgt_data.pwdsn_bitmap[i] = 0;
    }

    return tbl_lock_storage_write_cfg_info(CFG_INFO_PWDSN_BITMAP_ADDR, (UINT8_T *)&(tysl_app_mgt_data.pwdsn_bitmap), PWDSN_BITMAP_SIZE);
}

STATIC OPERATE_RET tbl_lock_find_expire_unused_pwdsn(ENUM_OPEN_LOCK_EKEYS_TYPE ekeys_type, UINT16_T *pwd_sn)
{
    ekeys_store_t ram_ekeys_data;
    ekeys_attr_store_t ram_ekeys_attr_data;
    INT32_T find_expire = OPRT_COM_ERROR;
    traverse_expire_t traverse_expire;

    (VOID_T)(ekeys_type);
    /* current only supports searching for expired temporary password */

    /* 1. One time password, has been used */
    /* 2. Find the earliest expire */
    traverse_expire.matched = FALSE;
    for (INT32_T i=1; i<MAX_EKEYS_COUNT; i++) {
        memset(&ram_ekeys_data, 0x00, SIZEOF(ekeys_store_t));
        tbl_lock_storage_read_ekey_data(SIZEOF(ekeys_store_t)*i, (UINT8_T *)(&ram_ekeys_data), SIZEOF(ekeys_store_t));

        if (ram_ekeys_data.info.bits1.pwd_stu != EKEYS_STATE_EMPTY && \
            ram_ekeys_data.info.bits1.pwd_type == OPEN_LOCK_TYPE_TEMPORARY_PWD) {

            memset(&ram_ekeys_attr_data, 0x00, SIZEOF(ekeys_attr_store_t));
            tbl_lock_storage_read_ekey_attr_data(SIZEOF(ekeys_attr_store_t)*i, (UINT8_T *)(&ram_ekeys_attr_data), SIZEOF(ekeys_attr_store_t));

            /* temporary password */
            if (ram_ekeys_attr_data.info.nTimes == 0xFF) { // previously, 1 means used up,  now 0xFF means it
                find_expire = OPRT_OK;
                traverse_expire.pwdsn = i;
                tbl_lock_log_info("find expire once used temporary pwd, sn=[%d]", i);
                break;
            } else if (!traverse_expire.matched) {
                traverse_expire.matched = TRUE;
                traverse_expire.earliest_t = ram_ekeys_attr_data.info.end_time;
                traverse_expire.pwdsn = i;
            } else if (ram_ekeys_attr_data.info.end_time < traverse_expire.earliest_t) {
                traverse_expire.earliest_t = ram_ekeys_attr_data.info.end_time;
                traverse_expire.pwdsn = i;
            }
        }
    }

    // current no OPEN_LOCK_TYPE_TEMPORARY_PWD type
    if (find_expire != 0 && traverse_expire.matched) {
        tbl_lock_log_info("find earliest expire temporary pwd, sn=[%d]", traverse_expire.pwdsn, traverse_expire.earliest_t);
        UINT32_T now_time;
        tal_rtc_time_get(&now_time);
        if (traverse_expire.earliest_t <= now_time) {
            find_expire = OPRT_OK;
            tbl_lock_free_malloc_pwdsn(traverse_expire.pwdsn);
            tbl_lock_log_info("earliest expire vaild, expire_t->[%d] now_t->[%d]", traverse_expire.earliest_t, now_time);
        }
    }

    if (pwd_sn != NULL) {
        *pwd_sn = traverse_expire.pwdsn;
    }

    return find_expire;
}

ENUM_ADD_EKEYS_ERR_RET tbl_lock_ekeys_find_unused_ekey_sn(ENUM_OPEN_LOCK_EKEYS_TYPE ekeys_type, UINT16_T *addr_pwd_sn, UINT8_T admin_stu)
{
    ekeys_store_t ram_ekeys_data;
    ekeys_attr_store_t ram_ekeys_attr_data;

    if (tbl_lock_ekeys_malloc_pwdsn(ekeys_type, addr_pwd_sn)) {
        if (tbl_lock_find_expire_unused_pwdsn(ekeys_type, addr_pwd_sn)) {
            return ADD_ERR_CAPACITY_FULL;
        }
    }

    memset(&ram_ekeys_data, 0x00, SIZEOF(ekeys_store_t));
    memset(&ram_ekeys_attr_data, 0x00, SIZEOF(ekeys_attr_store_t));

    // Configure non-zero data
    ram_ekeys_data.info.bits1.is_admin   = admin_stu;
    ram_ekeys_data.info.bits1.pwd_type   = ekeys_type;
    ram_ekeys_data.info.bits1.account_id = (admin_stu == 0)? 0xFD: 0xFF;
    ram_ekeys_data.info.bits1.pwd_stu = EKEYS_STATE_UNAVAILABLE;

    ram_ekeys_attr_data.info.remote_local_flag = 1;
    ram_ekeys_attr_data.info.permission.bits1.change = 1;

    tbl_lock_storage_write_ekey_data(SIZEOF(ekeys_store_t)*(*addr_pwd_sn), (UINT8_T *)(&ram_ekeys_data), SIZEOF(ekeys_store_t));
    tbl_lock_storage_write_ekey_attr_data(SIZEOF(ekeys_attr_store_t)*(*addr_pwd_sn), (UINT8_T *)(&ram_ekeys_attr_data), SIZEOF(ekeys_attr_store_t));

#if (EKEYS_ALLOCATION_POLICY_UNIFIED)
    tysl_app_mgt_data.unified_enroll_ekeysn = *addr_pwd_sn;
#endif
    return ADD_ERR_NULL;
}

INT32_T tbl_lock_ekeys_query_whether_register_by_userid(ENUM_OPEN_LOCK_EKEYS_TYPE ekeys_type, UINT16_T user_id)
{
    ekeys_store_t ram_ekeys_data;
    INT32_T ret = -1;

    for (INT32_T i=1; i<MAX_EKEYS_COUNT; i++) {
        memset(&ram_ekeys_data, 0x00, SIZEOF(ekeys_store_t));
        tbl_lock_storage_read_ekey_data(SIZEOF(ekeys_store_t)*i, (UINT8_T *)(&ram_ekeys_data), SIZEOF(ekeys_store_t));

        if (ram_ekeys_data.info.bits1.pwd_stu != EKEYS_STATE_EMPTY && \
            ram_ekeys_data.info.bits1.pwd_type == ekeys_type && \
            ram_ekeys_data.info.bits1.account_id == user_id) {
            ret = i;
            tbl_lock_log_info("%s, ekey_type=%d userid=%d, sn=%d", __func__, ekeys_type, user_id, ret);
            break;
        }
    }

    return ret;
}

ENUM_ADD_EKEYS_ERR_RET tbl_lock_ekeys_add_ekeys_handler(ENUM_OPEN_LOCK_EKEYS_TYPE ekeys_type, UINT16_T *pwd_sn, ekeys_store_t *p_pwd_data, tuya_timeliness_attr *p_pwd_timeness_attr)
{
    ekeys_store_t ram_ekeys_data = {0};
    ekeys_attr_store_t ram_ekeys_attr_data = {0};
    UINT16_T ekeys_sn;
    BOOL_T need_malloc_pwdsn = TRUE;

    tysl_app_mgt_data.ekeys_enroll_update = FALSE;

#if (configUSE_FACE_MODULE && !SUPPORT_MULTIPLE_FACES_PER_USER)
    if (ekeys_type == OPEN_LOCK_TYPE_FACE) {
        INT32_T pre_sn = tbl_lock_ekeys_query_whether_register_by_userid(ekeys_type, p_pwd_data->info.bits1.account_id);
        if (pre_sn >= 0) {
            need_malloc_pwdsn = FALSE;
            ekeys_sn = pre_sn;
        }
    }
#endif

#if (configUSE_IRIS_MODULE)
    if (ekeys_type == OPEN_LOCK_TYPE_IRIS) {
        INT32_T pre_sn = tbl_lock_ekeys_query_whether_register_by_userid(ekeys_type, p_pwd_data->info.bits1.account_id);
        if (pre_sn >= 0) {
            need_malloc_pwdsn = FALSE;
            ekeys_sn = pre_sn;
        }
    }
#endif
    if (!need_malloc_pwdsn) {
        tysl_app_mgt_data.ekeys_enroll_update = TRUE;
        tbl_lock_storage_read_ekey_data(SIZEOF(ekeys_store_t)*(ekeys_sn), (UINT8_T *)(&ram_ekeys_data), SIZEOF(ekeys_store_t));
    } else {
        if (tbl_lock_ekeys_malloc_pwdsn(ekeys_type, &ekeys_sn)) {
            if (tbl_lock_find_expire_unused_pwdsn(ekeys_type, &ekeys_sn)) {
                return ADD_ERR_CAPACITY_FULL;
            }
        }

        memcpy(&ram_ekeys_data, p_pwd_data, SIZEOF(ekeys_store_t));

        // Other ekeys(except pwd) need the enroll process.
        ram_ekeys_data.info.bits1.pwd_stu = (ekeys_type == OPEN_LOCK_TYPE_PWD || ekeys_type == OPEN_LOCK_TYPE_PHONEKEY) ? EKEYS_STATE_AVAILABLE: EKEYS_STATE_UNAVAILABLE;
    }

    // Configure non-zero data
    ram_ekeys_attr_data.info.remote_local_flag = 1;
    ram_ekeys_attr_data.info.permission.bits1.change = 1;

    /* Adjust the time attribute to little endian */
    tuya_timeliness_attr *attr_info = p_pwd_timeness_attr;
    ram_ekeys_attr_data.info.start_time      = DWORD_SWAP(attr_info->start_time);
    ram_ekeys_attr_data.info.end_time        = DWORD_SWAP(attr_info->end_time);
    ram_ekeys_attr_data.info.cycle_type      = attr_info->cycle_type;
    ram_ekeys_attr_data.info.cycle_data      = DWORD_SWAP(attr_info->cycle_data);
    ram_ekeys_attr_data.info.start_timeslot  = ((UINT16_T)(attr_info->start_timeslot[0]) * 60 + attr_info->start_timeslot[1]);
    ram_ekeys_attr_data.info.end_timeslot    = ((UINT16_T)(attr_info->end_timeslot[0]) * 60 + attr_info->end_timeslot[1]);

    tbl_lock_log_info("add open lock type, stu=%d timeliness attr paras-> [%d]-[%d-%d]-[%x-0x%x]-[%d-%d]", \
                ram_ekeys_data.info.bits1.pwd_stu, \
                ram_ekeys_attr_data.info.nTimes, \
                ram_ekeys_attr_data.info.start_time, ram_ekeys_attr_data.info.end_time, \
                ram_ekeys_attr_data.info.cycle_type, ram_ekeys_attr_data.info.cycle_data, \
                ram_ekeys_attr_data.info.start_timeslot, ram_ekeys_attr_data.info.end_timeslot);

    tbl_lock_storage_write_ekey_data(SIZEOF(ekeys_store_t)*ekeys_sn, (UINT8_T *)(&ram_ekeys_data), SIZEOF(ekeys_store_t));
    tbl_lock_storage_write_ekey_attr_data(SIZEOF(ekeys_attr_store_t)*ekeys_sn, (UINT8_T *)(&ram_ekeys_attr_data), SIZEOF(ekeys_attr_store_t));

    tbl_lock_update_malloc_pwdsn(ekeys_sn);

    *pwd_sn = ekeys_sn;
    return ADD_ERR_NULL;
}

ENUM_DEL_EKEYS_RET tbl_lock_ekeys_del_specified_ekey(UINT16_T ekeys_sn, BOOL_T retain_unique_admin_pwd)
{
    ekeys_store_t ram_ekeys_data = {0};
    ekeys_store_t ram_ekeys_data_admin = {0};
    UINT16_T admin_count = 0;

#if (configUSE_FP_MODULE || configUSE_BM_MODULE)
    UINT16_T del_bm_id;
    smartlock_evt_param_t event = {0};
#endif

    tbl_lock_log_info("del specified ekey->[%d]", ekeys_sn);
    tbl_lock_storage_read_ekey_data(SIZEOF(ekeys_store_t)*(ekeys_sn), (UINT8_T *)(&ram_ekeys_data), SIZEOF(ekeys_store_t));

    if ((ram_ekeys_data.info.bits1.pwd_stu == EKEYS_STATE_EMPTY) || (ekeys_sn > MAX_EKEYS_COUNT)) {
        return RET_NOT_EXIST;
    }

    if (retain_unique_admin_pwd) {
        /* if there is one admin pwd only, do not allowed delete the only admin pwd */
        if ((ekeys_sn > 0) && (ram_ekeys_data.info.bits1.is_admin) && ram_ekeys_data.info.bits1.pwd_type == OPEN_LOCK_TYPE_PWD) {
            for (UINT16_T i=1; i<MAX_EKEYS_COUNT; i++) { //only admin pwd
                tbl_lock_storage_read_ekey_data(SIZEOF(ekeys_store_t)*(i), (UINT8_T *)(&ram_ekeys_data_admin), SIZEOF(ekeys_store_t));

                if ((ram_ekeys_data_admin.info.bits1.pwd_type == OPEN_LOCK_TYPE_PWD) && \
                    (ram_ekeys_data_admin.info.bits1.is_admin != 0)) {
                    admin_count++;
                    tbl_lock_log_info("temp_admin->[%d], pwd_sn->[%d]", admin_count, i);
                    //tbl_lock_log_hexdump_info("ram_ekeys_data_admin", (UINT8_T *)(&ram_ekeys_data_admin), SIZEOF(ekeys_store_t));
                }

                if (admin_count >= 2) {
                    break;
                }
            }

            if (admin_count <= 1) {
                return RET_REFUSE_UNIQUE_ADMIN;
            }
        }
    }

    if (0) {
#if (configUSE_FP_MODULE)
    } else if (ram_ekeys_data.info.bits1.pwd_type == OPEN_LOCK_TYPE_FP) {
        del_bm_id = (UINT16_T)(ram_ekeys_data.info.bits1.pwd);
        tysl_app_mgt_data.fp.del_user_cur_cnt = 0;
        tysl_app_mgt_data.fp.del_user_total_cnt = 1;

        event.evt_class = SMARTLOCK_EVT_CLASS_FP,
        event.sub_evt   = BM_SUB_EVT_DEL_USER_TAKE_TURNS,
        tuya_smartlock_event_send_with_data(&event, (uint8_t*)&del_bm_id, tysl_app_mgt_data.fp.del_user_total_cnt*2);
#endif
#if (configUSE_FACE_MODULE)
    } else if (ram_ekeys_data.info.bits1.pwd_type == OPEN_LOCK_TYPE_FACE) {
        del_bm_id = (UINT16_T)(ram_ekeys_data.info.bits1.pwd);
        tysl_app_mgt_data.bm.op_type = BM_TYPE_FACE;
        tysl_app_mgt_data.bm.del_user_cur_cnt = 0;
        tysl_app_mgt_data.bm.del_user_total_cnt = 1;

        event.evt_class = SMARTLOCK_EVT_CLASS_BM,
        event.sub_evt   = BM_SUB_EVT_DEL_USER_TAKE_TURNS,
        tuya_smartlock_event_send_with_data(&event, (uint8_t*)&del_bm_id, tysl_app_mgt_data.bm.del_user_total_cnt*2);
#endif
#if (configUSE_PALM_VEIN_MODULE)
    } else if (ram_ekeys_data.info.bits1.pwd_type == OPEN_LOCK_TYPE_PALM_VEIN) {
        del_bm_id = (UINT16_T)(ram_ekeys_data.info.bits1.pwd);
        tysl_app_mgt_data.bm.op_type = BM_TYPE_PALM_VEIN;
        tysl_app_mgt_data.bm.del_user_cur_cnt = 0;
        tysl_app_mgt_data.bm.del_user_total_cnt = 1;

        event.evt_class = SMARTLOCK_EVT_CLASS_BM,
        event.sub_evt   = BM_SUB_EVT_DEL_USER_TAKE_TURNS,
        tuya_smartlock_event_send_with_data(&event, (UINT8_T *)&del_bm_id, tysl_app_mgt_data.bm.del_user_total_cnt*2);
#endif
#if (configUSE_FINGER_VEIN_MODULE)
    } else if (ram_ekeys_data.info.bits1.pwd_type == OPEN_LOCK_TYPE_FINGER_VEIN) {
        del_bm_id = (UINT16_T)(ram_ekeys_data.info.bits1.pwd);
        tysl_app_mgt_data.finger_vein.del_user_cur_cnt = 0;
        tysl_app_mgt_data.finger_vein.del_user_total_cnt = 1;

        event.evt_class = SMARTLOCK_EVT_CLASS_FINGER_VEIN,
        event.sub_evt   = BM_SUB_EVT_DEL_USER_TAKE_TURNS,
        tuya_smartlock_event_send_with_data(&event, (UINT8_T *)&del_bm_id, tysl_app_mgt_data.finger_vein.del_user_total_cnt*2);
#endif
#if (configUSE_IRIS_MODULE)
    } else if (ram_ekeys_data.info.bits1.pwd_type == OPEN_LOCK_TYPE_IRIS) {
        del_bm_id = (UINT16_T)(ram_ekeys_data.info.bits1.pwd);
        tysl_app_mgt_data.iris.del_user_cur_cnt = 0;
        tysl_app_mgt_data.iris.del_user_total_cnt = 1;

        event.evt_class = SMARTLOCK_EVT_CLASS_IRIS,
        event.sub_evt   = BM_SUB_EVT_DEL_USER_TAKE_TURNS,
        tuya_smartlock_event_send_with_data(&event, (UINT8_T *)&del_bm_id, tysl_app_mgt_data.iris.del_user_total_cnt*2);
#endif
    }

    memset((UINT8_T *)(&ram_ekeys_data), 0x00, SIZEOF(ekeys_store_t));

    /* free pwdsn bitmap */
    tbl_lock_free_malloc_pwdsn(ekeys_sn);
    tbl_lock_storage_write_ekey_data(SIZEOF(ekeys_store_t)*ekeys_sn, (UINT8_T *)(&ram_ekeys_data), SIZEOF(ekeys_store_t));

    return RET_SUCCESS;
}

UINT16_T tbl_lock_ekeys_cal_store_sn_by_index(ENUM_OPEN_LOCK_EKEYS_TYPE ekey_type, UINT16_T sn)
{
    UINT16_T store_ekeys_sn = sn + tbl_lock_ekeys_cal_store_sn_offset(ekey_type);
    tbl_lock_log_info("current ekey index: %d, store sn: %d", sn, store_ekeys_sn);
    return store_ekeys_sn;
}

UINT16_T tbl_lock_ekeys_cal_index_by_store_sn(ENUM_OPEN_LOCK_EKEYS_TYPE ekey_type, UINT16_T store_ekeys_sn)
{
    UINT16_T ekey_idx = store_ekeys_sn - tbl_lock_ekeys_cal_store_sn_offset(ekey_type);
    tbl_lock_log_info("current ekey index: %d, store sn: %d", ekey_idx, store_ekeys_sn);
    return ekey_idx;
}

BOOL_T tbl_lock_ekeys_is_specified_sn_valid(UINT16_T pwd_sn)
{
    UINT16_T n = pwd_sn;

    return (tysl_app_mgt_data.pwdsn_bitmap[n/32] & (1 << (n%32)));
}

ENUM_CFG_EKEYS_RET tbl_lock_ekeys_del_specified_ekeys_with_type(ENUM_OPEN_LOCK_EKEYS_TYPE ekey_type, UINT16_T ekeys_sn)
{
    ekeys_store_t ram_ekeys_data = {0};

    if ((ekeys_sn > (MAX_EKEYS_COUNT-1)) || (ekeys_sn == 0)) {
        return OP_CODE_ERR_PWDSN;
    }

    tbl_lock_storage_read_ekey_data(SIZEOF(ekeys_store_t)*(ekeys_sn), (UINT8_T *)(&ram_ekeys_data), SIZEOF(ekeys_store_t));
//    tbl_lock_log_hexdump_info("ram_ekeys_data", (UINT8_T *)&ram_ekeys_data, SIZEOF(ekeys_store_t));

    if ((ram_ekeys_data.info.bits1.pwd_stu == EKEYS_STATE_EMPTY) && \
        (ram_ekeys_data.info.bits1.pwd_type == OPEN_LOCK_TYPE_NONE)) {
        global_err_log_info("pwd_stu: %d, pwd_type: %d", ram_ekeys_data.info.bits1.pwd_stu, ram_ekeys_data.info.bits1.pwd_type);
        //return OP_CODE_ERR_ACCOUNT_NOT_EXIST;
        return OP_CODE_SUCCESS; //!< return success for scenarios where the ekeys has been deleted or don't exist.
    } else if (ram_ekeys_data.info.bits1.pwd_type != ekey_type) {
        return OP_CODE_ERR_PARAS;
    }

    tbl_lock_ekeys_del_specified_ekey(ekeys_sn, FALSE);
    return OP_CODE_SUCCESS;
}

OPERATE_RET tbl_lock_del_ekeys_under_account(UINT16_T account_id)
{
    ekeys_store_t *ram_ekeys_data = NULL;
    INT32_T match_result = -1;
    UINT16_T n = 0, opt = 0, opc = 0;

#if (configUSE_FP_MODULE)
    UINT16_T *delete_fp_id = NULL;
    UINT16_T del_fp_id_count = 0;

    delete_fp_id = tal_malloc(SIZEOF(UINT16_T)*MAX_EKEYS_COUNT);
    TUYA_LOCK_CHECK_NULL_RETURN(delete_fp_id, OPRT_MALLOC_FAILED);
#endif

#if (configUSE_BM_MODULE)
    UINT16_T *delete_bm_id = NULL;
    UINT16_T del_bm_id_count = 0;

    delete_bm_id = tal_malloc(SIZEOF(UINT16_T)*MAX_EKEYS_COUNT);
    if (delete_bm_id == NULL) {
        #if (configUSE_FP_MODULE)
        tal_free(delete_fp_id);
        #endif

        return OPRT_MALLOC_FAILED;
    }
#endif

    ram_ekeys_data = (ekeys_store_t *)tal_malloc(SIZEOF(ekeys_store_t)*MAX_OPERATION_COUNTS);
    if (ram_ekeys_data == NULL) {
#if (configUSE_FP_MODULE)
        tal_free(delete_fp_id);
#endif
#if (configUSE_BM_MODULE)
        tal_free(delete_bm_id);
#endif
        return OPRT_MALLOC_FAILED;
    }

    while (n < MAX_EKEYS_COUNT) {
        opc = ((opt+MAX_OPERATION_COUNTS) <= MAX_EKEYS_COUNT) ? (MAX_OPERATION_COUNTS) : (MAX_EKEYS_COUNT - opt);

        /* read */
        memset((UINT8_T *)ram_ekeys_data, 0, SIZEOF(ekeys_store_t)*MAX_OPERATION_COUNTS);
        tbl_lock_storage_read_ekey_data(opt*SIZEOF(ekeys_store_t), (UINT8_T *)ram_ekeys_data, opc*SIZEOF(ekeys_store_t));

        /* modify */
        for (INT32_T i = 0; i < opc; i++) {
            if (ram_ekeys_data[i].info.bits1.account_id == account_id && \
                ram_ekeys_data[i].info.bits1.pwd_stu != EKEYS_STATE_EMPTY) {
                tbl_lock_log_info("del ekeys under account [%d]-[%d]-[%d]", account_id, (ENUM_OPEN_LOCK_EKEYS_TYPE)ram_ekeys_data[i].info.bits1.pwd_type, opt+i);
                match_result = 1;

#if (configUSE_FP_MODULE)
                // open lock type is fp, need to delete it
                if (ram_ekeys_data[i].info.bits1.pwd_type == OPEN_LOCK_TYPE_FP) {
                    delete_fp_id[del_fp_id_count++] = (UINT16_T)(ram_ekeys_data[i].info.bits1.pwd);
                    tbl_lock_log_info("del ekeys under account, fp id:[%08d]", ram_ekeys_data[i].info.bits1.pwd);
                }
#endif

#if (configUSE_BM_MODULE)
                // open lock type is bm, need to delete it
                if (ram_ekeys_data[i].info.bits1.pwd_type == OPEN_LOCK_TYPE_PALM_VEIN || \
                    ram_ekeys_data[i].info.bits1.pwd_type == OPEN_LOCK_TYPE_FINGER_VEIN || \
                    ram_ekeys_data[i].info.bits1.pwd_type == OPEN_LOCK_TYPE_IRIS || \
                    ram_ekeys_data[i].info.bits1.pwd_type == OPEN_LOCK_TYPE_FACE) {
                    delete_bm_id[del_bm_id_count++] = (UINT16_T)(ram_ekeys_data[i].info.bits1.pwd);
                    tbl_lock_log_info("del ekeys under account, bm id:[%08d]", ram_ekeys_data[i].info.bits1.pwd);
                }
#endif
                memset(&ram_ekeys_data[i], 0, SIZEOF(ekeys_store_t));

                // free pwdsn bitmap
                //tbl_lock_free_malloc_pwdsn(i);
                tbl_lock_free_malloc_pwdsn_async(opt+i);
            }
        }

        /* write */
        if (match_result != -1) {
            tbl_lock_update_free_malloc_pwdsn_async();
            tbl_lock_storage_write_ekey_data(opt*SIZEOF(ekeys_store_t), (UINT8_T *)ram_ekeys_data, opc*SIZEOF(ekeys_store_t));
        }

        match_result = -1;
        opt += opc;
        n = opt;
    }

#if (configUSE_FP_MODULE)
    if (del_fp_id_count != 0) {
        tysl_app_mgt_data.fp.del_user_cur_cnt   = 0;
        tysl_app_mgt_data.fp.del_user_total_cnt = del_fp_id_count;
        tbl_lock_log_info("total del fp user:[%d]", tysl_app_mgt_data.fp.del_user_total_cnt);

        smartlock_evt_param_t event = {
            .evt_class = SMARTLOCK_EVT_CLASS_FP,
            .sub_evt   = BM_SUB_EVT_DEL_USER_TAKE_TURNS,
        };
        tuya_smartlock_event_send_with_data(&event, (UINT8_T *)delete_fp_id, tysl_app_mgt_data.fp.del_user_total_cnt*2);
        tal_free(delete_fp_id);
    }
#endif

#if (configUSE_BM_MODULE)
    if (del_bm_id_count != 0) {
        tysl_app_mgt_data.bm.del_user_cur_cnt   = 0;
        tysl_app_mgt_data.bm.del_user_total_cnt = del_bm_id_count;
        tbl_lock_log_info("total del bm user:[%d]", tysl_app_mgt_data.bm.del_user_total_cnt);

        smartlock_evt_param_t event = {
            .evt_class = SMARTLOCK_EVT_CLASS_BM,
            .sub_evt   = BM_SUB_EVT_DEL_USER_TAKE_TURNS,
        };
        tuya_smartlock_event_send_with_data(&event, (UINT8_T *)delete_bm_id, tysl_app_mgt_data.bm.del_user_total_cnt*2);
        tal_free(delete_bm_id);
    }
#endif

    tal_free(ram_ekeys_data);
    return OPRT_OK;
}

#if (configUSE_PWD_MODULE)
STATIC ENUM_CFG_EKEYS_RET temporary_pwd_exist_pending(UINT16_T cloud_sn, UINT16_T *exist_pwd_sn)
{
    ENUM_CFG_EKEYS_RET ret = OP_CODE_ERR_NOT_FOUND;

    ekeys_store_t *ram_ekeys_data = (ekeys_store_t *)tal_malloc(SIZEOF(ekeys_store_t)*MAX_EKEYS_COUNT);
    TUYA_LOCK_CHECK_NULL_RETURN(ram_ekeys_data, OP_CODE_ERR_MEM_MALLOC);

    tbl_lock_storage_read_ekey_data(0, (UINT8_T *)ram_ekeys_data, SIZEOF(ekeys_store_t)*MAX_EKEYS_COUNT);
    for (INT32_T i=1; i<MAX_EKEYS_COUNT; i++) {
        if (ram_ekeys_data[i].info.bits1.pwd_type == OPEN_LOCK_TYPE_TEMPORARY_PWD && \
            ram_ekeys_data[i].info.bits1.pwd_stu != EKEYS_STATE_EMPTY && \
            ram_ekeys_data[i].info.bits1.cloud_sn == cloud_sn) {
            if (exist_pwd_sn != NULL) {
                *exist_pwd_sn = i;
            }

            ret = OP_CODE_SUCCESS;
            break;
        }
    }

    tal_free(ram_ekeys_data);
    return ret;
}

ENUM_CFG_EKEYS_RET tbl_lock_ekeys_add_temporary_pwd(tuya_temporary_attr *p_attr, UINT16_T *pwd_sn, UINT8_T stu_type, UINT16_T cloud_sn)
{
    ekeys_store_t ram_ekeys_data = {0};
    ekeys_attr_store_t ram_ekeys_attr_data = {0};
    UINT16_T ekeys_sn;

    // check cloud sn duplicate.
#if ((TUYA_M2M_TYPE == M2M_WIFI_MODULE_TYPE_T31) || \
     (TUYA_M2M_TYPE == M2M_WIFI_MODULE_TYPE_WBRL) || \
     (TUYA_M2M_TYPE == M2M_WIFI_MODULE_TYPE_WXU) || \
     (TUYA_M2M_TYPE == M2M_WIFI_MODULE_TYPE_T3) || \
     (TUYA_M2M_SUPPORT_MATTER && MATTER_OVER_THREAD_WITH_BLE_DUAL_MODE))
    if (temporary_pwd_exist_pending(cloud_sn, pwd_sn) == OP_CODE_SUCCESS) {
        tbl_lock_log_info("temporary pwd is exist, cloud_sn=%x pwd_sn=%d", cloud_sn, *pwd_sn);
        return OP_CODE_SUCCESS;
    }
#endif

    if (tbl_lock_ekeys_malloc_pwdsn(OPEN_LOCK_TYPE_PWD, &ekeys_sn)) {
        if (tbl_lock_find_expire_unused_pwdsn(OPEN_LOCK_TYPE_PWD, &ekeys_sn) != 0) {
            return OP_CODE_ERR_PWDSN_CAPACITY_FULL;
        }
    }

    memset(&ram_ekeys_data, 0x00, SIZEOF(ekeys_store_t));
    memset(&ram_ekeys_attr_data, 0x00, SIZEOF(ekeys_attr_store_t));

    ram_ekeys_data.info.bits1.pwd_len    = p_attr->pwd_len;
    ram_ekeys_data.info.bits1.pwd_type   = OPEN_LOCK_TYPE_TEMPORARY_PWD;
    ram_ekeys_data.info.bits1.len        = p_attr->pwd_len;
    ram_ekeys_data.info.bits1.account_id = 0xFF;
#if (DEV_ROLE_AS_FITTING)
    ram_ekeys_data.info.bits1.slave_id   = cloud_sn;
#endif

    if (p_attr->pwd_len == 0 || p_attr->pwd_len > MAX_PASSWORD_NUMBERS) {
        return OP_CODE_ERR_PWD_LEN;
    }

    for (INT32_T i=0; i<p_attr->pwd_len; i++) {
        if (p_attr->pwd_content[(p_attr->pwd_len)-i-1] > KEYPAD_SUPPORT_MAX_NUMS) {
            return OP_CODE_ERR_PWD_CONTENT;
        }

        ram_ekeys_data.info.bits1.pwd <<= 4;
        ram_ekeys_data.info.bits1.pwd |= p_attr->pwd_content[(p_attr->pwd_len)-i-1];
    }

    tbl_lock_log_info("add temporary pwd is ->[%x%08x], len->[%d]", \
        (UINT32_T)(ram_ekeys_data.info.bits1.pwd>>32), (UINT32_T)(ram_ekeys_data.info.bits1.pwd), \
        ram_ekeys_data.info.bits1.pwd_len);

    if (ram_ekeys_data.info.bits1.pwd == 0x654321) {
        return OP_CODE_ERR_WEAK_PWD;
    }

#if (ADD_TMP_PWD_TYPE_WITH_TYPE)
    ram_ekeys_data.info.bits1.pwd_stu = EKEYS_STATE_AVAILABLE;

    if (stu_type == TMP_PWD_TYPE_CNTS) {
        ram_ekeys_attr_data.info.nTimes          = p_attr->open_lock_cnt;
        ram_ekeys_attr_data.info.start_time      = DWORD_SWAP(p_attr->timeliness.start_time);
        ram_ekeys_attr_data.info.end_time        = DWORD_SWAP(p_attr->timeliness.end_time);
        ram_ekeys_attr_data.info.cycle_type      = 0;
        ram_ekeys_attr_data.info.cycle_data      = 0;
        ram_ekeys_attr_data.info.start_timeslot  = 0;
        ram_ekeys_attr_data.info.end_timeslot    = 0;
    } else {
        ram_ekeys_attr_data.info.nTimes = 0;

        ram_ekeys_attr_data.info.start_time      = DWORD_SWAP(p_attr->timeliness.start_time);
        ram_ekeys_attr_data.info.end_time        = DWORD_SWAP(p_attr->timeliness.end_time);
        ram_ekeys_attr_data.info.cycle_type      = p_attr->timeliness.cycle_type;
        ram_ekeys_attr_data.info.cycle_data      = DWORD_SWAP(p_attr->timeliness.cycle_data);
        ram_ekeys_attr_data.info.start_timeslot  = ((UINT16_T)(p_attr->timeliness.start_timeslot[0]) * 60 + p_attr->timeliness.start_timeslot[1]);
        ram_ekeys_attr_data.info.end_timeslot    = ((UINT16_T)(p_attr->timeliness.end_timeslot[0]) * 60 + p_attr->timeliness.end_timeslot[1]);
    }
#endif

#if (ADD_TMP_PWD_TYPE_WITH_STU)
    ram_ekeys_data.info.bits1.cloud_sn = cloud_sn;

    if (stu_type == 0) {
        ram_ekeys_data.info.bits1.pwd_stu = EKEYS_STATE_UNAVAILABLE;
        ram_ekeys_attr_data.info.pwd_stu  = EKEYS_STATE_UNAVAILABLE;
    } else if (stu_type == 1) {
        ram_ekeys_data.info.bits1.pwd_stu = EKEYS_STATE_AVAILABLE;
        ram_ekeys_attr_data.info.pwd_stu  = EKEYS_STATE_AVAILABLE;
    }

    ram_ekeys_attr_data.info.nTimes          = p_attr->open_lock_cnt;
    ram_ekeys_attr_data.info.start_time      = DWORD_SWAP(p_attr->timeliness.start_time);
    ram_ekeys_attr_data.info.end_time        = DWORD_SWAP(p_attr->timeliness.end_time);
    ram_ekeys_attr_data.info.cycle_type      = p_attr->timeliness.cycle_type;
    ram_ekeys_attr_data.info.cycle_data      = DWORD_SWAP(p_attr->timeliness.cycle_data);
    ram_ekeys_attr_data.info.start_timeslot  = ((UINT16_T)(p_attr->timeliness.start_timeslot[0]) * 60 + p_attr->timeliness.start_timeslot[1]);
    ram_ekeys_attr_data.info.end_timeslot    = ((UINT16_T)(p_attr->timeliness.end_timeslot[0]) * 60 + p_attr->timeliness.end_timeslot[1]);
#endif

    ram_ekeys_attr_data.info.remote_local_flag = 1;
    ram_ekeys_attr_data.info.permission.bits1.reserved = 0;
    ram_ekeys_attr_data.info.permission.bits1.add    = 0;
    ram_ekeys_attr_data.info.permission.bits1.del    = 0;
    ram_ekeys_attr_data.info.permission.bits1.change = 1;
    ram_ekeys_attr_data.info.permission.bits1.reset  = 0;

    tbl_lock_log_info("add temporary timeliness attr paras-> [%d]-[%d-%d]-[%x-0x%x]-[%d-%d]",
                ram_ekeys_attr_data.info.nTimes, \
                ram_ekeys_attr_data.info.start_time, ram_ekeys_attr_data.info.end_time, \
                ram_ekeys_attr_data.info.cycle_type, ram_ekeys_attr_data.info.cycle_data, \
                ram_ekeys_attr_data.info.start_timeslot, ram_ekeys_attr_data.info.end_timeslot);

    tbl_lock_storage_write_ekey_data(SIZEOF(ekeys_store_t)*ekeys_sn, (UINT8_T *)(&ram_ekeys_data), SIZEOF(ekeys_store_t));
    tbl_lock_storage_write_ekey_attr_data(SIZEOF(ekeys_attr_store_t)*ekeys_sn, (UINT8_T *)(&ram_ekeys_attr_data), SIZEOF(ekeys_attr_store_t));

    tbl_lock_update_malloc_pwdsn(ekeys_sn);
    tbl_lock_pwd_matching_update_password_data(PWD_MATCH_UPDATE_ADD, ekeys_sn);
    interactive_add_pwd_success(ekeys_sn, 0);

    if (pwd_sn != NULL) {
        *pwd_sn = ekeys_sn;
    }

    tbl_lock_ekeys_independent_clear_locking_info(OPEN_LOCK_TYPE_PWD);
    return OP_CODE_SUCCESS;
}

#endif

OPERATE_RET tbl_lock_del_ekeys_by_specified_type(ENUM_OPEN_LOCK_EKEYS_TYPE ekeys_type)
{
    ekeys_store_t *ram_ekeys_data = NULL;
    INT32_T match_result = -1;
    UINT16_T n = 0, opt = 0, opc = 0;

#if (configUSE_FP_MODULE)
    if (ekeys_type == OPEN_LOCK_TYPE_FP || ekeys_type == OPEN_LOCK_TYPE_ALL) {
        tbl_lock_log_info("del all fp user");
        /* delete all fp */
        bm_cmd_info_t fp_cmd_info = {0};
        fp_cmd_info.cmd_type = FP_ERASE_ALL;
        tbl_lock_fp_app_cmd_handler(&fp_cmd_info);
    }
#endif

#if (configUSE_BM_MODULE)
    if (ekeys_type == BM_TYPE_FACE || \
        ekeys_type == OPEN_LOCK_TYPE_PALM_VEIN || \
        ekeys_type == BM_TYPE_FINGER_VEIN || \
        ekeys_type == BM_TYPE_IRIS || \
        ekeys_type == OPEN_LOCK_TYPE_ALL) {
        tbl_lock_log_info("del all bm user");
        /* delete all bm */
        bm_cmd_info_t bm_cmd_info = {0};
        bm_cmd_info.cmd_type = BM_ERASE_ALL;
        tbl_lock_bm_app_cmd_handler(&bm_cmd_info);
    }
#endif

    if (ekeys_type == OPEN_LOCK_TYPE_ALL) {
        tbl_lock_storage_ekeys_restore_factory_settings();
        return OPRT_OK;
    }

    ram_ekeys_data = (ekeys_store_t *)tal_malloc(SIZEOF(ekeys_store_t)*MAX_OPERATION_COUNTS);
    TUYA_LOCK_CHECK_NULL_RETURN(ram_ekeys_data, OPRT_MALLOC_FAILED);

    while (n < MAX_EKEYS_COUNT) {
        opc = ((opt+MAX_OPERATION_COUNTS) <= MAX_EKEYS_COUNT) ? (MAX_OPERATION_COUNTS) : (MAX_EKEYS_COUNT - opt);

        /* read */
        memset((UINT8_T *)ram_ekeys_data, 0, SIZEOF(ekeys_store_t)*MAX_OPERATION_COUNTS);
        tbl_lock_storage_read_ekey_data(opt*SIZEOF(ekeys_store_t), (UINT8_T *)ram_ekeys_data, opc*SIZEOF(ekeys_store_t));

        /* modify */
        for (INT32_T i = 0; i < opc; i++) {
            if ((ram_ekeys_data[i].info.bits1.pwd_type == ekeys_type) && \
                (ram_ekeys_data[i].info.bits1.pwd_stu != EKEYS_STATE_EMPTY)) {
                tbl_lock_log_info("del ekeys type:[%d]-[%d]-[%d]", ekeys_type, (ENUM_OPEN_LOCK_EKEYS_TYPE)ram_ekeys_data[i].info.bits1.pwd_type, opt+i);
                match_result = 1;

                memset(&ram_ekeys_data[i], 0, SIZEOF(ekeys_store_t));
                ram_ekeys_data[i].info.bits1.account_id  = 0xFF;

                // free pwdsn bitmap
                //tbl_lock_free_malloc_pwdsn(i);
                tbl_lock_free_malloc_pwdsn_async(opt + i);
            }
        }

        /* write */
        if (match_result != -1) {
            tbl_lock_update_free_malloc_pwdsn_async();
            tbl_lock_storage_write_ekey_data(opt*SIZEOF(ekeys_store_t), (UINT8_T *)ram_ekeys_data, opc*SIZEOF(ekeys_store_t));
        }

        match_result = -1;
        opt += opc;
        n = opt;
    }
    tal_free(ram_ekeys_data);

    return OPRT_OK;
}

OPERATE_RET tbl_lock_ekeys_cfg_timeliness_attr_under_account(UINT8_T account_id, BOOL_T is_admin, tuya_timeliness_attr *attr)
{
    ekeys_store_t ram_ekeys_data = {0};
    ekeys_attr_store_t *ram_ekeys_attr_data = NULL;
    INT32_T match_result = -1;
    UINT16_T n = 0, opt = 0, opc = 0;

    ram_ekeys_attr_data = (ekeys_attr_store_t *)tal_malloc(SIZEOF(ekeys_attr_store_t)*MAX_OPERATION_COUNTS);
    TUYA_LOCK_CHECK_NULL_RETURN(ram_ekeys_attr_data, OPRT_MALLOC_FAILED);

    while (n < MAX_EKEYS_COUNT) {
        opc = ((opt+MAX_OPERATION_COUNTS) <= MAX_EKEYS_COUNT) ? (MAX_OPERATION_COUNTS) : (MAX_EKEYS_COUNT - opt);

        /* read */
        tbl_lock_storage_read_ekey_attr_data(opt*SIZEOF(ekeys_attr_store_t), (UINT8_T *)ram_ekeys_attr_data, opc*SIZEOF(ekeys_attr_store_t));

        /* modify */
        for (INT32_T i = 0; i < opc; i++) {
            memset(&ram_ekeys_data, 0x00, SIZEOF(ekeys_store_t));
            tbl_lock_storage_read_ekey_data(SIZEOF(ekeys_store_t)*(opt+i), (UINT8_T *)(&ram_ekeys_data), SIZEOF(ekeys_store_t));

            if (ram_ekeys_data.info.bits1.account_id == account_id) { //(ram_ekeys_data.info.bits1.is_admin == is_admin)
                match_result = 1;

                ram_ekeys_attr_data[i].info.start_time       = DWORD_SWAP(attr->start_time);
                ram_ekeys_attr_data[i].info.end_time         = DWORD_SWAP(attr->end_time);
                ram_ekeys_attr_data[i].info.cycle_type       = attr->cycle_type;
                ram_ekeys_attr_data[i].info.cycle_data       = DWORD_SWAP(attr->cycle_data);
                ram_ekeys_attr_data[i].info.start_timeslot   = ((UINT16_T)(attr->start_timeslot[0]) * 60 + attr->start_timeslot[1]);
                ram_ekeys_attr_data[i].info.end_timeslot     = ((UINT16_T)(attr->end_timeslot[0]) * 60 + attr->end_timeslot[1]);

                tbl_lock_log_info("modify user timeliness, user_id->[%d], is_admin->[%d]", account_id, is_admin);
                tbl_lock_log_info("timeliness attr paras-> [%d-%d]-[%x-0x%x]-[%d-%d]",
                                ram_ekeys_attr_data[i].info.start_time, ram_ekeys_attr_data[i].info.end_time,
                                ram_ekeys_attr_data[i].info.cycle_type, ram_ekeys_attr_data[i].info.cycle_data,
                                ram_ekeys_attr_data[i].info.start_timeslot, ram_ekeys_attr_data[i].info.end_timeslot);
            }
        }

        /* write */
        if (match_result != -1) {
            tbl_lock_storage_write_ekey_attr_data(opt*SIZEOF(ekeys_attr_store_t), (UINT8_T *)ram_ekeys_attr_data, opc*SIZEOF(ekeys_attr_store_t));
        }

        match_result = -1;
        opt += opc;
        n = opt;
    }

    tal_free(ram_ekeys_attr_data);
    return OPRT_OK;
}

OPERATE_RET tbl_lock_ekeys_config_user_role(UINT8_T account_id, BOOL_T is_admin)
{
    ekeys_store_t *ram_ekeys_data = NULL;
    INT32_T match_result = -1;
    UINT16_T n = 0, opt = 0, opc = 0;

    ram_ekeys_data = (ekeys_store_t *)tal_malloc(SIZEOF(ekeys_store_t)*MAX_OPERATION_COUNTS);
    TUYA_LOCK_CHECK_NULL_RETURN(ram_ekeys_data, OPRT_MALLOC_FAILED);

    while (n < MAX_EKEYS_COUNT) {
        opc = ((opt+MAX_OPERATION_COUNTS) <= MAX_EKEYS_COUNT) ? (MAX_OPERATION_COUNTS) : (MAX_EKEYS_COUNT - opt);

        /* read */
        tbl_lock_storage_read_ekey_data(opt*SIZEOF(ekeys_store_t), (UINT8_T *)ram_ekeys_data, opc*SIZEOF(ekeys_store_t));

        /* modify */
        for (INT32_T i = 0; i < opc; i++) {
            if (ram_ekeys_data[i].info.bits1.account_id == account_id) {
                match_result = 1;
                ram_ekeys_data[i].info.bits1.is_admin = is_admin;
            }
        }
        /* write */
        if (match_result != -1) {
            tbl_lock_storage_write_ekey_data(opt*SIZEOF(ekeys_store_t), (UINT8_T *)ram_ekeys_data, opc*SIZEOF(ekeys_store_t));
        }

        match_result = -1;
        opt += opc;
        n = opt;
    }

    tal_free(ram_ekeys_data);
    return OPRT_OK;
}

OPERATE_RET tbl_lock_config_ekeys_stu(UINT16_T pwd_sn, ENUM_FREEZE_THAW_STATE ekeys_stu)
{
    UINT16_T ekeys_sn = pwd_sn;
    ekeys_store_t ram_ekeys_data;

    if ((ekeys_sn > (MAX_EKEYS_COUNT-1)) || (ekeys_sn == 0)) {
        return OPRT_INVALID_PARM;
    }

    tbl_lock_storage_read_ekey_data(SIZEOF(ekeys_store_t)*ekeys_sn, (UINT8_T *)(&ram_ekeys_data), SIZEOF(ekeys_store_t));
    if (ram_ekeys_data.info.bits1.pwd_stu == EKEYS_STATE_EMPTY) {
        return OPRT_COM_ERROR;
    }

    ram_ekeys_data.info.bits1.pwd_stu = (ekeys_stu == EKEYS_UNFREEZE_STATE) ? EKEYS_STATE_AVAILABLE : EKEYS_STATE_UNAVAILABLE;
    tbl_lock_storage_write_ekey_data(SIZEOF(ekeys_store_t)*ekeys_sn, (UINT8_T *)(&ram_ekeys_data), SIZEOF(ekeys_store_t));
    return OPRT_OK;
}

OPERATE_RET tbl_lock_config_user_stu(UINT32_T user_id, ENUM_FREEZE_THAW_STATE user_stu)
{
    ekeys_store_t *ram_ekeys_data = NULL;
    INT32_T match_result = -1;
    UINT16_T n = 0, opt = 0, opc = 0;

    ram_ekeys_data = (ekeys_store_t *)tal_malloc(SIZEOF(ekeys_store_t)*MAX_OPERATION_COUNTS);
    TUYA_LOCK_CHECK_NULL_RETURN(ram_ekeys_data, OPRT_MALLOC_FAILED);

    while (n < MAX_EKEYS_COUNT) {
        opc = ((opt+MAX_OPERATION_COUNTS) <= MAX_EKEYS_COUNT) ? (MAX_OPERATION_COUNTS) : (MAX_EKEYS_COUNT - opt);

        /* read */
        tbl_lock_storage_read_ekey_data(opt*SIZEOF(ekeys_store_t), (UINT8_T *)ram_ekeys_data, opc*SIZEOF(ekeys_store_t));

        /* modify */
        for (INT32_T i = 0; i < opc; i++) {
            if (ram_ekeys_data[i].info.bits1.account_id == user_id) {
                match_result = 1;
                ram_ekeys_data[i].info.bits1.pwd_stu = (user_stu == USER_UNFREEZE_STATE) ? EKEYS_STATE_AVAILABLE : EKEYS_STATE_UNAVAILABLE;
            }
        }

        /* write */
        if (match_result != -1) {
            tbl_lock_storage_write_ekey_data(opt*SIZEOF(ekeys_store_t), (UINT8_T *)ram_ekeys_data, opc*SIZEOF(ekeys_store_t));
        }

        match_result = -1;
        opt += opc;
        n = opt;
    }

    tal_free(ram_ekeys_data);
    return OPRT_OK;
}

OPERATE_RET tbl_lock_ekeys_cancel_addition_process(ENUM_OPEN_LOCK_EKEYS_TYPE ekey_type, UINT16_T *pwd_sn, UINT16_T *account_id)
{
    ekeys_store_t ram_ekeys_data;
    UINT16_T ekeys_sn = 0;
    BOOL_T need_clr_ekeys_cache = TRUE;

    if (tbl_lock_ekeys_type_pending(ekey_type) != OPRT_OK) {
        return OPRT_NOT_SUPPORTED;
    }

    //tbl_lock_log_info("ekeys add cancel, type=%d", ekey_type);

#if (configUSE_PWD_MODULE)
    if (ekey_type == OPEN_LOCK_TYPE_PWD) {
        ekeys_sn = tysl_app_mgt_data.pwd_add_pwdsn;

        tysl_app_mgt_data.pwd_add_pwdsn = 0;
        tysl_app_mgt_data.pwd_add_cur_stu = PWD_WORK_MODE_MATCH;
    }
#endif

#if (configUSE_NFC_MODULE)
    if (ekey_type == OPEN_LOCK_TYPE_NFC) {
        ekeys_sn = tysl_app_mgt_data.nfc_bonding_pwdsn;

        tysl_app_mgt_data.nfc_bonding_pwdsn = 0;
        tysl_app_mgt_data.nfc_cur_stu = NFC_WORK_MODE_LPCD;
        tdl_nfc_ops.mode_switch(NFC_WORK_MODE_LPCD);
    }
#endif

#if (configUSE_FP_MODULE)
    if (ekey_type == OPEN_LOCK_TYPE_FP) {
        ekeys_sn = tysl_app_mgt_data.fp.enroll_pwdsn;

        tysl_app_mgt_data.fp.enroll_pwdsn = 0;
        tysl_app_mgt_data.fp.cur_stu = BM_WORK_MODE_MATCH;
    }
#endif

#if (configUSE_FACE_MODULE || configUSE_PALM_VEIN_MODULE)
    if (ekey_type == OPEN_LOCK_TYPE_FACE || ekey_type == OPEN_LOCK_TYPE_PALM_VEIN) {
        ekeys_sn = tysl_app_mgt_data.bm.enroll_pwdsn;

        tysl_app_mgt_data.bm.enroll_pwdsn = 0;
        tysl_app_mgt_data.bm.cur_stu = BM_WORK_MODE_MATCH;
    }
#endif

#if (configUSE_FINGER_VEIN_MODULE)
    if (ekey_type == OPEN_LOCK_TYPE_FINGER_VEIN) {
        ekeys_sn = tysl_app_mgt_data.finger_vein.enroll_pwdsn;

        tysl_app_mgt_data.finger_vein.enroll_pwdsn = 0;
        tysl_app_mgt_data.finger_vein.cur_stu = BM_WORK_MODE_MATCH;
    }
#endif

#if (configUSE_IRIS_MODULE)
    if (ekey_type == OPEN_LOCK_TYPE_IRIS) {
        ekeys_sn = tysl_app_mgt_data.iris.enroll_pwdsn;

        tysl_app_mgt_data.iris.enroll_pwdsn = 0;
        tysl_app_mgt_data.iris.cur_stu = BM_WORK_MODE_MATCH;
    }
#endif

    if (tysl_app_mgt_data.ekeys_enroll_update) {
        tysl_app_mgt_data.ekeys_enroll_update = FALSE;
        need_clr_ekeys_cache = FALSE;
    }

#if (EKEYS_ALLOCATION_POLICY_UNIFIED)
    // local addition is centrally synchronized, so clear ekeys info to empty operation cannot be performed
    if (tysl_app_mgt_data.local_add_ekeys_condition == CONDITIONS_LOCAL) {
        tbl_lock_log_info("-------> ekeys uni policy, needn't clear ekeys info");
        need_clr_ekeys_cache = FALSE;
    }
#endif

    if (pwd_sn != NULL) {
        *pwd_sn = ekeys_sn;
    }
    if (account_id != NULL) {
        tbl_lock_storage_read_ekey_data(SIZEOF(ekeys_store_t)*ekeys_sn, (UINT8_T *)(&ram_ekeys_data), SIZEOF(ekeys_store_t));
        *account_id = ram_ekeys_data.info.bits1.account_id;
    }

    /* modify ekeys to empty statues */
    if (need_clr_ekeys_cache) {
        memset((UINT8_T *)(&ram_ekeys_data), 0x00, SIZEOF(ekeys_store_t));

        tbl_lock_storage_write_ekey_data(SIZEOF(ekeys_store_t)*ekeys_sn, (UINT8_T *)(&ram_ekeys_data), SIZEOF(ekeys_store_t));
        tbl_lock_free_malloc_pwdsn(ekeys_sn);
        tbl_lock_log_info("cancel ekeys addition process, sn: %d", ekeys_sn);
    }

    return OPRT_OK;
}

OPERATE_RET tbl_lock_ekeys_success_add_handler(ENUM_OPEN_LOCK_EKEYS_TYPE ekey_type, UINT16_T pwdsn, UINT64_T input_pwd, UINT8_T input_pwd_len)
{
    ekeys_store_t ram_ekeys_data;
    ekeys_attr_store_t ram_ekeys_attr_data;

    if ((ekey_type == OPEN_LOCK_TYPE_NFC) && (input_pwd_len != 8)) {
        global_err_log_info("invalid nfc ekeys len:%d", input_pwd_len);
    }

    if ((ekey_type == OPEN_LOCK_TYPE_FP) && (input_pwd_len != 2)) {
        global_err_log_info("invalid fp ekeys len:%d", input_pwd_len);
    }

    // Updata pwd storage info
    tbl_lock_storage_read_ekey_data(SIZEOF(ekeys_store_t)*pwdsn, (UINT8_T *)(&ram_ekeys_data), SIZEOF(ekeys_store_t));
    tbl_lock_storage_read_ekey_attr_data(SIZEOF(ekeys_attr_store_t)*pwdsn, (UINT8_T *)(&ram_ekeys_attr_data), SIZEOF(ekeys_attr_store_t));

    ram_ekeys_data.info.bits1.pwd_stu     = EKEYS_STATE_AVAILABLE;
    ram_ekeys_attr_data.info.pwd_stu      = EKEYS_STATE_AVAILABLE;
    ram_ekeys_data.info.bits1.pwd_type    = ekey_type;
    ram_ekeys_data.info.bits1.pwd_len     = input_pwd_len;
    ram_ekeys_data.info.bits1.len         = input_pwd_len;
    ram_ekeys_data.info.bits1.pwd         = input_pwd;

    if (tysl_app_mgt_data.local_add_ekeys_condition == CONDITIONS_LOCAL) {
        ram_ekeys_data.info.bits1.account_id = 0xFD;
    }

    tbl_lock_storage_write_ekey_data(SIZEOF(ekeys_store_t)*pwdsn, (UINT8_T *)(&ram_ekeys_data), SIZEOF(ekeys_store_t));
    tbl_lock_storage_write_ekey_attr_data(SIZEOF(ekeys_attr_store_t)*pwdsn, (UINT8_T *)(&ram_ekeys_attr_data), SIZEOF(ekeys_attr_store_t));

    tbl_lock_update_malloc_pwdsn(pwdsn);

#if (configUSE_PWD_MODULE)
    if (ekey_type == OPEN_LOCK_TYPE_PWD) {
        tbl_lock_pwd_matching_update_password_data(PWD_MATCH_UPDATE_ADD, pwdsn);
    }
#endif
    return OPRT_OK;
}

OPERATE_RET tbl_lock_ekeys_whether_repeat_pending(ENUM_OPEN_LOCK_EKEYS_TYPE ekey_type, UINT64_T input_pwd, UINT8_T input_pwd_len, UINT16_T *ekeys_index)
{
    ekeys_store_t ram_ekeys_data;
    INT32_T i, ret = OPRT_COM_ERROR;

    for (i=0; i<MAX_EKEYS_COUNT; i++) {
        memset(&ram_ekeys_data, 0x00, SIZEOF(ekeys_store_t));
        tbl_lock_storage_read_ekey_data(SIZEOF(ekeys_store_t)*i, (UINT8_T *)(&ram_ekeys_data), SIZEOF(ekeys_store_t));

        if (ram_ekeys_data.info.bits1.pwd_stu == EKEYS_STATE_EMPTY) {
            continue;
        }

        if (ram_ekeys_data.info.bits1.pwd_type == ekey_type && \
            ram_ekeys_data.info.bits1.len == input_pwd_len && \
            ram_ekeys_data.info.bits1.pwd == input_pwd) {
            if (ekeys_index != NULL) {
                *ekeys_index = i;
            }

            ret = OPRT_OK;
            break;
        }
    }

    return ret;
}

OPERATE_RET tbl_lock_ekeys_cancel_local_addition_ekeys(VOID_T)
{
#if (EKEYS_ALLOCATION_POLICY_UNIFIED)
    ekeys_store_t ram_ekeys_data;

    UINT16_T ekeys_sn = tysl_app_mgt_data.unified_enroll_ekeysn;
    tbl_lock_log_info("ekyes add cancel all, sn=%d", tysl_app_mgt_data.unified_enroll_ekeysn);
    tbl_lock_log_info("-------> ekeys uni policy, clear ekeys info");

    memset(&ram_ekeys_data, 0, SIZEOF(ekeys_store_t));
    tbl_lock_storage_write_ekey_data(SIZEOF(ekeys_store_t)*ekeys_sn, (UINT8_T *)(&ram_ekeys_data), SIZEOF(ekeys_store_t));
#endif

#if (configUSE_FP_MODULE)
    tbl_lock_fp_enroll_broken();
#endif

#if (configUSE_PWD_MODULE)
    tbl_lock_pwd_local_add_broken();
#endif

#if (configUSE_NFC_MODULE)
    tbl_lock_nfc_binding_broken();
#endif

#if (configUSE_FACE_MODULE)
    tbl_lock_bm_enroll_broken(BM_TYPE_FACE);
#endif

#if (configUSE_PALM_VEIN_MODULE)
    tbl_lock_bm_enroll_broken(BM_TYPE_PALM_VEIN);
#endif

#if (configUSE_FINGER_VEIN_MODULE)
    tbl_lock_finger_vein_enroll_broken();
#endif

#if (configUSE_IRIS_MODULE)
    tbl_lock_iris_enroll_broken();
#endif

    return OPRT_OK;
}

UINT16_T tbl_lock_ekeys_get_enrolled_admin_count(VOID_T)
{
    ekeys_store_t ram_ekeys_data;
    UINT16_T temp_admin = 0;

    for (INT32_T i=1; i<MAX_EKEYS_COUNT; i++) {
        tbl_lock_storage_read_ekey_data(SIZEOF(ekeys_store_t)*(i), (UINT8_T *)(&ram_ekeys_data), SIZEOF(ekeys_store_t));

        if ((ram_ekeys_data.info.bits1.is_admin != 0) && (ram_ekeys_data.info.bits1.pwd_stu == EKEYS_STATE_AVAILABLE)) {
            temp_admin++;
            tbl_lock_log_info("match admin count->[%d], pwd_sn->[%d]", temp_admin, i);
        }
    }

    return temp_admin;
}

ekeys_store_t tbl_lock_get_ekeys_info_by_sn(UINT16_T sn)
{
    ekeys_store_t ekeys_info = {0};

    if (sn < MAX_EKEYS_COUNT) {
        tbl_lock_storage_read_ekey_data(SIZEOF(ekeys_store_t)*sn, (UINT8_T *)(&ekeys_info), SIZEOF(ekeys_store_t));
    }

    return ekeys_info;
}

TYSL_EKEYS_ATTR_ERR_CODE tbl_lock_ekeys_get_attribute_stu(INT32_T index)
{
    ekeys_store_t pwd_data;
    ekeys_attr_store_t ekeys_attr;
    UINT32_T period_min, n;

    tbl_lock_storage_read_ekey_data(index*SIZEOF(ekeys_store_t), (UINT8_T *)&pwd_data, SIZEOF(ekeys_store_t));
    tbl_lock_storage_read_ekey_attr_data(index*SIZEOF(ekeys_attr_store_t), (UINT8_T *)(&ekeys_attr), SIZEOF(ekeys_attr_store_t));
    tbl_lock_log_info("get ekeys attribute, sn->[%02d] stu->[%d] nTimes->[%d] t->[%d-%d] cyc->[%d-%02X] slot->[%d-%d]", \
                    index, pwd_data.info.bits1.pwd_stu, \
                    ekeys_attr.info.nTimes, \
                    ekeys_attr.info.start_time, ekeys_attr.info.end_time, \
                    ekeys_attr.info.cycle_type, ekeys_attr.info.cycle_data, \
                    ekeys_attr.info.start_timeslot, ekeys_attr.info.end_timeslot);

    if (pwd_data.info.bits1.pwd_stu != EKEYS_STATE_AVAILABLE) {
        return EKEYS_ATTR_NOT_AVAILABLE;
    }

    if (ekeys_attr.info.nTimes == 0xFF) {
        return EKEYS_ATTR_AVAILABLE_CNT_ERR;
    } else {
        time_context_t time_ctx = {0};
        tbl_lock_get_time_context(&time_ctx);

        // tbl_lock_log_info("ts=[%d] tz=[%d] local_time(dst=%d)->[%d-%d-%d %d:%d:%d] [%d]", \
        // time_ctx.timestamp, time_ctx.timezone, time_ctx.is_dst_vaild, \
        // time_ctx.local_time.year, time_ctx.local_time.month, time_ctx.local_time.day, \
        // time_ctx.local_time.hour, time_ctx.local_time.min, time_ctx.local_time.sec, time_ctx.local_time.dayIndex);

        if (ekeys_attr.info.start_time > 0 && ekeys_attr.info.start_time > time_ctx.timestamp) {
            return EKEYS_ATTR_START_TIME_ERR;
        }

        if (ekeys_attr.info.end_time > 0 && ekeys_attr.info.end_time < time_ctx.timestamp) {
            return EKEYS_ATTR_END_TIME_ERR;
        }

        if (ekeys_attr.info.cycle_type > 0) {
            period_min = (time_ctx.local_time.hour*60 + time_ctx.local_time.min);

            if (ekeys_attr.info.cycle_type == CYCLE_TYPE_BY_DAY) {
                /* Cycle by every day */
            } else if (ekeys_attr.info.cycle_type == CYCLE_TYPE_BY_WEEK) {
                /* Cycle by specified days of week */
                n = time_ctx.local_time.dayIndex;
                if (((ekeys_attr.info.cycle_data >> n) & 0x01) != 0x01)
                    return EKEYS_ATTR_PERIOD_ERR;
            } else if (ekeys_attr.info.cycle_type == CYCLE_TYPE_BY_MONTH) {
                /* Cycle by specified days of each month */
                n = time_ctx.local_time.month - 1;
                if (((ekeys_attr.info.cycle_data >> n) & 0x01) != 0x01)
                    return EKEYS_ATTR_PERIOD_ERR;
            } else {
                return EKEYS_ATTR_PERIOD_ERR;
            }

            if (ekeys_attr.info.start_timeslot > period_min)
                return EKEYS_ATTR_PERIOD_START_TIME_ERR;
            else if (ekeys_attr.info.end_timeslot < period_min)
                return EKEYS_ATTR_PERIOD_END_TIME_ERR;
        }

        if (ekeys_attr.info.nTimes > 0 && ekeys_attr.info.nTimes < 0xFF) {
            ekeys_attr.info.nTimes--;

            if (ekeys_attr.info.nTimes == 0)
                ekeys_attr.info.nTimes = 0xFF;

            tbl_lock_storage_write_ekey_attr_data(index*SIZEOF(ekeys_attr_store_t), (UINT8_T *)&ekeys_attr, SIZEOF(ekeys_attr_store_t));
        }
    }

    return EKEYS_ATTR_VERIFY_PASS;
}

INT32_T tbl_lock_ekeys_ekeys_match_directly(ENUM_OPEN_LOCK_EKEYS_TYPE ekey_type, UINT64_T ekey_content, UINT8_T ekey_content_len, UINT16_T *ekey_index)
{
    INT32_T ret = -1;
    UINT16_T ekey_sn;

    ret = tbl_lock_ekeys_whether_repeat_pending(ekey_type, ekey_content, ekey_content_len, &ekey_sn);

    if (ret == 0) {
        ret = tbl_lock_ekeys_get_attribute_stu(ekey_sn);
        tbl_lock_log_info("ekeys matched, the attr stu=[%d]", ret);

        if (ekey_index != NULL) {
            *ekey_index = ekey_sn;
        }
    }

    return ret;
}

OPERATE_RET tbl_lock_traverse_expire_unused_ekeys_then_delete(UINT32_T now_timestamp)
{
    ekeys_store_t *ram_ekeys_data = NULL;
    ekeys_attr_store_t ram_ekeys_attr_data;
    INT32_T match_result = -1;
    UINT16_T n = 0, opt = 0, opc = 0;

    ram_ekeys_data = (ekeys_store_t *)tal_malloc(SIZEOF(ekeys_store_t)*MAX_OPERATION_COUNTS);
    TUYA_LOCK_CHECK_NULL_RETURN(ram_ekeys_data, OPRT_MALLOC_FAILED);

    while (n < MAX_EKEYS_COUNT) {
        opc = ((opt+MAX_OPERATION_COUNTS) <= MAX_EKEYS_COUNT) ? (MAX_OPERATION_COUNTS) : (MAX_EKEYS_COUNT - opt);

        /* read */
        tbl_lock_storage_read_ekey_data(opt*SIZEOF(ekeys_store_t), (UINT8_T *)ram_ekeys_data, opc*SIZEOF(ekeys_store_t));

        /* modify */
        for (INT32_T i = 0; i < opc; i++) {
            if (ram_ekeys_data[i].info.bits1.pwd_stu == EKEYS_STATE_EMPTY) {
                continue;
            }

            if ((n == 0) && (i == 0)) {
                //factory pwd
                continue;
            }

            if (ram_ekeys_data[i].info.bits1.pwd_type == OPEN_LOCK_TYPE_TEMPORARY_PWD) {
                memset(&ram_ekeys_attr_data, 0x00, SIZEOF(ekeys_attr_store_t));
                tbl_lock_storage_read_ekey_attr_data(SIZEOF(ekeys_attr_store_t)*(opt+i), (UINT8_T *)(&ram_ekeys_attr_data), SIZEOF(ekeys_attr_store_t));

                /* temporary password, ram_ekeys_attr_data.info.end_time less than current timestamp */
                if (ram_ekeys_attr_data.info.end_time <= now_timestamp) {
                    match_result = 1;
                    tbl_lock_log_info("find expire pwdsn, sn=[%d] t->[%d][%d]", opt+i, ram_ekeys_attr_data.info.end_time, now_timestamp);

                    memset(&ram_ekeys_data[i], 0, SIZEOF(ekeys_store_t));

                    // free pwdsn bitmap
                    tbl_lock_free_malloc_pwdsn_async(opt+i);
                }
            } else if (ram_ekeys_data[i].info.bits1.pwd_type == OPEN_LOCK_TYPE_PWD) {
                /* comm password */
            }
        }

        if (match_result != -1) {
            tbl_lock_update_free_malloc_pwdsn_async();

            /* write */
            tbl_lock_storage_write_ekey_data(opt*SIZEOF(ekeys_store_t), (UINT8_T *)ram_ekeys_data, opc*SIZEOF(ekeys_store_t));
        }

        match_result = -1;
        opt += opc;
        n = opt;
    }

    tal_free(ram_ekeys_data);
    return OPRT_OK;
}

#if (DEV_ROLE_AS_FITTING)

OPERATE_RET tbl_lock_ekeys_get_slave_id(UINT16_T ekeys_sn, UINT16_T *slave_id)
{
    ekeys_store_t pwd_data;

    if ((ekeys_sn > (MAX_EKEYS_COUNT-1)) || (ekeys_sn == 0)) {
        return OPRT_INVALID_PARM;
    }

    tbl_lock_storage_read_ekey_data(ekeys_sn*SIZEOF(ekeys_store_t), (UINT8_T *)&pwd_data, SIZEOF(ekeys_store_t));

    if (pwd_data.info.bits1.pwd_stu == EKEYS_STATE_EMPTY) {
        return OPRT_COM_ERROR;
    }

    if (slave_id != NULL) {
        *slave_id = pwd_data.info.bits1.slave_id;
    }

    return OPRT_OK;
}

OPERATE_RET tbl_lock_del_ekeys_under_slave_id(UINT16_T slave_id)
{
    ekeys_store_t *ram_ekeys_data = NULL;
    INT32_T match_result = -1;
    UINT16_T n = 0, opt = 0, opc = 0;

#if (configUSE_FP_MODULE)
    UINT16_T *delete_fp_id = NULL;
    UINT16_T del_fp_id_count = 0;

    delete_fp_id = tal_malloc(SIZEOF(UINT16_T)*MAX_EKEYS_COUNT);
    TUYA_LOCK_CHECK_NULL_RETURN(delete_fp_id, OPRT_MALLOC_FAILED);
#endif
#if (configUSE_BM_MODULE)
    UINT16_T *delete_bm_id = NULL;
    UINT16_T del_bm_id_count = 0;

    delete_bm_id = tal_malloc(SIZEOF(UINT16_T)*MAX_EKEYS_COUNT);
    if (delete_bm_id == NULL) {
        #if (configUSE_FP_MODULE)
        tal_free(delete_fp_id);
        #endif

        return OPRT_MALLOC_FAILED;
    }
#endif

    ram_ekeys_data = (ekeys_store_t *)tal_malloc(SIZEOF(ekeys_store_t)*MAX_OPERATION_COUNTS);
    if (ram_ekeys_data == NULL) {
#if (configUSE_FP_MODULE)
        tal_free(delete_fp_id);
#endif
#if (configUSE_BM_MODULE)
        tal_free(delete_bm_id);
#endif
        return OPRT_MALLOC_FAILED;
    }

    while (n < MAX_EKEYS_COUNT) {
        opc = ((opt+MAX_OPERATION_COUNTS) <= MAX_EKEYS_COUNT) ? (MAX_OPERATION_COUNTS) : (MAX_EKEYS_COUNT - opt);

        /* read */
        memset((UINT8_T *)ram_ekeys_data, 0, SIZEOF(ekeys_store_t)*MAX_OPERATION_COUNTS);
        tbl_lock_storage_read_ekey_data(opt*SIZEOF(ekeys_store_t), (UINT8_T *)ram_ekeys_data, opc*SIZEOF(ekeys_store_t));

        /* modify */
        for (INT32_T i = 0; i < opc; i++) {
            if (ram_ekeys_data[i].info.bits1.slave_id == slave_id && \
                ram_ekeys_data[i].info.bits1.pwd_stu != EKEYS_STATE_EMPTY) {
                tbl_lock_log_info("del ekeys under slaveid [%d]-[%d]-[%d]", slave_id, (ENUM_OPEN_LOCK_EKEYS_TYPE)ram_ekeys_data[i].info.bits1.pwd_type, opt+i);
                match_result = 1;

#if (configUSE_FP_MODULE)
                // open lock type is fp, need to delete it
                if (ram_ekeys_data[i].info.bits1.pwd_type == OPEN_LOCK_TYPE_FP) {
                    delete_fp_id[del_fp_id_count++] = (UINT16_T)(ram_ekeys_data[i].info.bits1.pwd);
                    tbl_lock_log_info("del ekeys under slaveid, fp id:[%08d]", ram_ekeys_data[i].info.bits1.pwd);
                }
#endif

#if (configUSE_BM_MODULE)
                // open lock type is bm, need to delete it
                if (ram_ekeys_data[i].info.bits1.pwd_type == OPEN_LOCK_TYPE_PALM_VEIN || \
                    ram_ekeys_data[i].info.bits1.pwd_type == OPEN_LOCK_TYPE_FINGER_VEIN || \
                    ram_ekeys_data[i].info.bits1.pwd_type == OPEN_LOCK_TYPE_IRIS || \
                    ram_ekeys_data[i].info.bits1.pwd_type == OPEN_LOCK_TYPE_FACE) {
                    delete_bm_id[del_bm_id_count++] = (UINT16_T)(ram_ekeys_data[i].info.bits1.pwd);
                    tbl_lock_log_info("del ekeys under account, bm id:[%08d]", ram_ekeys_data[i].info.bits1.pwd);
                }
#endif
                memset(&ram_ekeys_data[i], 0, SIZEOF(ekeys_store_t));

                // free pwdsn bitmap
                //tbl_lock_free_malloc_pwdsn(i);
                tbl_lock_free_malloc_pwdsn_async(opt+i);
            }
        }

        /* write */
        if (match_result != -1) {
            tbl_lock_update_free_malloc_pwdsn_async();
            tbl_lock_storage_write_ekey_data(opt*SIZEOF(ekeys_store_t), (UINT8_T *)ram_ekeys_data, opc*SIZEOF(ekeys_store_t));
        }

        match_result = -1;
        opt += opc;
        n = opt;
    }

#if (configUSE_FP_MODULE)
    if (del_fp_id_count != 0) {
		tysl_app_mgt_data.fp.del_user_cur_cnt   = 0;
        tysl_app_mgt_data.fp.del_user_total_cnt = del_fp_id_count;
        tbl_lock_log_info("total del fp user:[%d]", tysl_app_mgt_data.fp.del_user_total_cnt);

        smartlock_evt_param_t event = {
            .evt_class = SMARTLOCK_EVT_CLASS_FP,
            .sub_evt   = BM_SUB_EVT_DEL_USER_TAKE_TURNS,
        };
        tuya_smartlock_event_send_with_data(&event, (UINT8_T *)delete_fp_id, tysl_app_mgt_data.fp.del_user_total_cnt*2);
        tal_free(delete_fp_id);
    }
#endif

#if (configUSE_BM_MODULE)
    if (del_bm_id_count != 0) {
		tysl_app_mgt_data.bm.del_user_cur_cnt   = 0;
        tysl_app_mgt_data.bm.del_user_total_cnt = del_bm_id_count;
        tbl_lock_log_info("total del bm user:[%d]", tysl_app_mgt_data.bm.del_user_total_cnt);

        smartlock_evt_param_t event = {
            .evt_class = SMARTLOCK_EVT_CLASS_BM,
            .sub_evt   = BM_SUB_EVT_DEL_USER_TAKE_TURNS,
        };
        tuya_smartlock_event_send_with_data(&event, (UINT8_T *)delete_bm_id, tysl_app_mgt_data.bm.del_user_total_cnt*2);
        tal_free(delete_bm_id);
    }
#endif

    tal_free(ram_ekeys_data);
    return OPRT_OK;
}

#endif

#if (TUYA_M2M_TEMPORARY_PWD_ENABLE)

STATIC ENUM_CFG_EKEYS_RET cloud_add_temporary_pwd(temporary_pwd_info_t *remote_pwd, UINT8_T *pwd_sn)
{
    ekeys_store_t ram_password_data;
    ekeys_attr_store_t ram_pwd_attribute_data;
    UINT16_T ekeys_sn;

    if (tbl_lock_ekeys_malloc_pwdsn(OPEN_LOCK_TYPE_PWD, &ekeys_sn)) {
        if (tbl_lock_find_expire_unused_pwdsn(OPEN_LOCK_TYPE_PWD, &ekeys_sn) != 0)
            return OP_CODE_ERR_PWDSN_CAPACITY_FULL;
    }

    if (remote_pwd->pwd_len == 0 || remote_pwd->pwd_len > MAX_PASSWORD_NUMBERS)
        return OP_CODE_ERR_PWD_LEN;

    if (remote_pwd->pwd == 0x654321)
        return OP_CODE_ERR_WEAK_PWD;

    memset(&ram_password_data, 0x00, SIZEOF(ekeys_store_t));
    memset(&ram_pwd_attribute_data, 0x00, SIZEOF(ekeys_attr_store_t));
    ram_password_data.info.bits1.pwd        = remote_pwd->pwd;
    ram_password_data.info.bits1.pwd_len    = remote_pwd->pwd_len;
    ram_password_data.info.bits1.pwd_type   = OPEN_LOCK_TYPE_TEMPORARY_PWD;
    ram_password_data.info.bits1.len        = remote_pwd->pwd_len;
    ram_password_data.info.bits1.cloud_sn   = remote_pwd->pwd_sn;
    ram_password_data.info.bits1.is_admin   = 0;
    ram_password_data.info.bits1.account_id = 0xFF;
    tbl_lock_log_info("add temporary pwd is ->[%x%08x], pwd_len->[%d]", \
            (UINT32_T)(ram_password_data.info.bits1.pwd>>32), (UINT32_T)(ram_password_data.info.bits1.pwd), \
            ram_password_data.info.bits1.pwd_len );//[%llx]->[%x%08x]

    ram_password_data.info.bits1.pwd_stu = (remote_pwd->pwd_stu == 0) ? EKEYS_STATE_AVAILABLE : EKEYS_STATE_UNAVAILABLE;
    ram_pwd_attribute_data.info.pwd_stu  = ram_password_data.info.bits1.pwd_stu;

    ram_pwd_attribute_data.info.remote_local_flag = 1;
    ram_pwd_attribute_data.info.permission.bits1.reserved = 0;
    ram_pwd_attribute_data.info.permission.bits1.add    = 0;
    ram_pwd_attribute_data.info.permission.bits1.del    = 0;
    ram_pwd_attribute_data.info.permission.bits1.change = 1;
    ram_pwd_attribute_data.info.permission.bits1.reset  = 0;

    /* pwd attribute */
    ram_pwd_attribute_data.info.nTimes      = remote_pwd->used_nums;
    ram_pwd_attribute_data.info.start_time  = remote_pwd->start_time;
    ram_pwd_attribute_data.info.end_time    = remote_pwd->end_time;

    if (remote_pwd->cycle_type == 1) {
        /* without cycle */
        ram_pwd_attribute_data.info.cycle_type      = CYCLE_TYPE_NULL;
        ram_pwd_attribute_data.info.cycle_data      = 0;
        ram_pwd_attribute_data.info.start_timeslot  = 0;
        ram_pwd_attribute_data.info.end_timeslot    = 0;
    } else {
        /* with cycle */
        ram_pwd_attribute_data.info.cycle_type      = CYCLE_TYPE_BY_WEEK;
        ram_pwd_attribute_data.info.cycle_data      = remote_pwd->cycle_data;
        ram_pwd_attribute_data.info.start_timeslot  = remote_pwd->start_timeslot;
        ram_pwd_attribute_data.info.end_timeslot    = remote_pwd->end_timeslot;
    }

    tbl_lock_log_info("add temporary timeliness attr paras-> [%d]-[%d-%d]-[%x-0x%x]-[%d-%d]\r\n",
                ram_pwd_attribute_data.info.nTimes, \
                ram_pwd_attribute_data.info.start_time, ram_pwd_attribute_data.info.end_time, \
                ram_pwd_attribute_data.info.cycle_type, ram_pwd_attribute_data.info.cycle_data, \
                ram_pwd_attribute_data.info.start_timeslot, ram_pwd_attribute_data.info.end_timeslot);

    tbl_lock_storage_write_ekey_data(SIZEOF(ekeys_store_t)*ekeys_sn, (uint8_t *)(&ram_password_data), SIZEOF(ekeys_store_t));
    tbl_lock_storage_write_ekey_attr_data(SIZEOF(ekeys_attr_store_t)*ekeys_sn, (uint8_t *)(&ram_pwd_attribute_data), SIZEOF(ekeys_attr_store_t));

    tbl_lock_update_malloc_pwdsn(ekeys_sn);
    tbl_lock_pwd_matching_update_password_data(PWD_MATCH_UPDATE_ADD, ekeys_sn);

    if (pwd_sn != NULL)
        *pwd_sn = ekeys_sn;

    tbl_lock_ekeys_independent_clear_locking_info(OPEN_LOCK_TYPE_PWD);

    return OP_CODE_SUCCESS;
}

ENUM_CFG_EKEYS_RET tbl_lock_ekeys_pull_temporary_pwd_from_cloud_handler(temporary_pwd_info_t *remote_pwd)
{
    ENUM_OP_CODE ret = OP_CODE_SUCCESS;
    UINT16_T ekeys_sn = 0;
    BOOL_T is_exist = FALSE;

    /* pending exist */
    ekeys_store_t *pPwd_Data = (ekeys_store_t *)tal_malloc(SIZEOF(ekeys_store_t)*MAX_EKEYS_COUNT);
    if (pPwd_Data == NULL)
        return OP_CODE_ERR_MEM_MALLOC;

    tbl_lock_storage_read_ekey_data(0, (uint8_t *)pPwd_Data, SIZEOF(ekeys_store_t)*MAX_EKEYS_COUNT);
    for (int i=1; i<MAX_EKEYS_COUNT; i++) {
        if (pPwd_Data[i].info.bits1.pwd_stu != EKEYS_STATE_EMPTY && \
            pPwd_Data[i].info.bits1.pwd_type == OPEN_LOCK_TYPE_TEMPORARY_PWD && \
            pPwd_Data[i].info.bits1.cloud_sn == remote_pwd->pwd_sn && \
            pPwd_Data[i].info.bits1.pwd == remote_pwd->pwd) {
            is_exist = TRUE;
            ekeys_sn = i;
            break;
        }
    }

    tal_free(pPwd_Data);

    /* operate add or delete */
    tbl_lock_log_info("sync cloud temporary pwd, exist state->[%d], ekeys sn->[%d], op state(0-add 1-del)->[%d]\r\n", is_exist, ekeys_sn, remote_pwd->pwd_stu);
    if (remote_pwd->pwd_stu == 0) {
        // add
        if (!is_exist) {
            ret = cloud_add_temporary_pwd(remote_pwd, NULL);
        }
    } else if (remote_pwd->pwd_stu == 1) {
        // delete
        if (is_exist)
            ret = tbl_lock_ekeys_del_specified_ekeys_with_type(OPEN_LOCK_TYPE_TEMPORARY_PWD, ekeys_sn);
    } else {
        tbl_lock_log_info("add temporary pwd, unknow op code");
        ret = OP_CODE_ERR_PARAS;
    }

    return ret;
}

#endif

#endif // (configUSE_PWD_MODULE || configUSE_FP_MODULE || configUSE_NFC_MODULE || configUSE_BM_MODULE || configUSE_PHONEKEY_MODULE)

