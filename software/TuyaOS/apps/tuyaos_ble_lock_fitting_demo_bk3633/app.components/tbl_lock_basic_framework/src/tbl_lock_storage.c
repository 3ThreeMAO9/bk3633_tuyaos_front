/**
 * @file tbl_lock_storage.c
 * @brief This is tbl_lock_storage file
 * @version 1.0
 * @date 2021-09-10
 *
 * @copyright Copyright 2021-2023 Tuya Inc. All Rights Reserved.
 *
 */

#include "tbl_lock_storage.h"
#include "tdl_lock_port_core.h"
#include "tbl_lock_ekeys_mgr.h"

/***********************************************************************
 ********************* constant ( macro and enum ) *********************
 **********************************************************************/


/***********************************************************************
 ********************* struct ******************************************
 **********************************************************************/


/***********************************************************************
 ********************* variable ****************************************
 **********************************************************************/
STATIC UINT16_T custom_info_filed_used_size = 0;
STATIC UINT8_T storage_ekeys_data_encryption = FALSE;
STATIC UINT8_T custom_info_clear_when_restore_factory = FALSE;

/***********************************************************************
 ********************* function ****************************************
 **********************************************************************/
STATIC OPERATE_RET tbl_lock_storage_check_custom_data_filed_size(storage_desc_info_t *storage_info)
{
    custom_info_clear_when_restore_factory = storage_info->custom_data_clear_when_reset_factory;

    if (storage_info->custom_data_filed_wanted_size == 0) {
        custom_info_filed_used_size = 0;
        return OPRT_OK;
    }

    UINT32_T total_size, remain_size = 0;

    total_size = (storage_info->env.env_sector_logic_nums) * (storage_info->env.env_sector_size - SIZEOF(env_page_info_t));
    remain_size = (total_size > ENV_STORAGE_CUSTOM_INFO_START_ADDR) ? (total_size - ENV_STORAGE_CUSTOM_INFO_START_ADDR) : 0;
    tbl_lock_log_info("check custom data filed size, wanted=%d remain=%d", storage_info->custom_data_filed_wanted_size, remain_size);

    if (storage_info->custom_data_filed_wanted_size > remain_size) {
        global_err_log_info("custom data filed size err, wanted[%d] > remain[%d] size", storage_info->custom_data_filed_wanted_size, remain_size);
        custom_info_filed_used_size = 0;
    } else {
        custom_info_filed_used_size = storage_info->custom_data_filed_wanted_size;
    }

    return OPRT_OK;
}

TUYA_WEAK_ATTRIBUTE OPERATE_RET tbl_lock_fstorage_custom_info_read_data(UINT32_T addr, UINT8_T *data, UINT16_T len)
{
    if (0 == custom_info_filed_used_size) {
        return OPRT_NOT_SUPPORTED;
    }

    return tbs_storge_env_read_data((ENV_STORAGE_CUSTOM_INFO_START_ADDR + addr), data, len);
}

TUYA_WEAK_ATTRIBUTE OPERATE_RET tbl_lock_fstorage_custom_info_write_data(UINT32_T addr, UINT8_T *data, UINT16_T len)
{
    if (0 == custom_info_filed_used_size) {
        return OPRT_NOT_SUPPORTED;
    }

    if (len > custom_info_filed_used_size) {
        tbl_lock_log_info("write custom data len err, write_size=%d used_size=%d", len, custom_info_filed_used_size);
        return OPRT_INVALID_PARM;
    }

    return tbs_storge_env_write_data((ENV_STORAGE_CUSTOM_INFO_START_ADDR + addr), data, len, custom_info_filed_used_size);
}

TUYA_WEAK_ATTRIBUTE OPERATE_RET tbl_lock_storage_custom_info_restore_factory_settings(VOID_T)
{
    if (custom_info_filed_used_size == 0 || \
        custom_info_clear_when_restore_factory == 0) {
        return OPRT_OK;
    }

    UINT8_T *pdata = (UINT8_T *)tal_malloc(custom_info_filed_used_size);
    TUYA_LOCK_CHECK_NULL_RETURN(pdata, OPRT_MALLOC_FAILED);

    memset(pdata, 0x00, custom_info_filed_used_size);
    tbl_lock_fstorage_custom_info_write_data(0, (UINT8_T *)pdata, custom_info_filed_used_size);

    tal_free(pdata);
    return OPRT_OK;
}

TUYA_WEAK_ATTRIBUTE OPERATE_RET tbl_lock_storage_ble_parts_restore_factory_settings(VOID_T)
{
    return OPRT_OK;
}

TUYA_WEAK_ATTRIBUTE OPERATE_RET tbl_lock_storage_phonekey_restore_factory_settings(VOID_T)
{
    return OPRT_OK;
}

OPERATE_RET tbl_lock_storage_read_cfg_info(UINT32_T addr, UINT8_T *data, UINT16_T len)
{
    return tbs_storge_env_read_data((ENV_STORAGE_CFG_INFO_START_ADDR + addr), data, len);
}

OPERATE_RET tbl_lock_storage_write_cfg_info(UINT32_T addr, UINT8_T *data, UINT16_T len)
{
    UINT16_T space = SIZEOF(CfgInfoStoreType);
    return tbs_storge_env_write_data((ENV_STORAGE_CFG_INFO_START_ADDR + addr), data, len, space);
}

STATIC OPERATE_RET fstorage_cfg_info_restore_factory_settings(VOID_T)
{
    CfgInfoStoreType *p_cfg = NULL;

    p_cfg = (CfgInfoStoreType *)tal_malloc(SIZEOF(CfgInfoStoreType));
    TUYA_LOCK_CHECK_NULL_RETURN(p_cfg, OPRT_MALLOC_FAILED);

    tbl_lock_storage_read_cfg_info(0, (UINT8_T *)p_cfg, SIZEOF(CfgInfoStoreType));

//    memcpy(&(p_cfg->info.lock_data_flag[0]), magic_data, 16);
    p_cfg->info.lock_factory_stu       = 1;
    p_cfg->info.lock_binding_stu       = 0;

    p_cfg->info.motor.motor_type       = 1;
    p_cfg->info.motor.forward_duration = MOTOR_ROTATE_PERIOD;
    p_cfg->info.motor.reverse_duration = MOTOR_ROTATE_PERIOD;
    p_cfg->info.motor.sleep_duration   = MOTOR_AUTO_REVERSE_PERIOD;

    //memset(&(p_cfg->info.pwdsn_bitmap[0]), 0x00, PWDSN_BITMAP_SIZE);
    for (INT32_T i=0; i<PWDSN_BITMAP_GROUP; i++) {
        p_cfg->info.pwdsn_bitmap[i] = 0;
    }
    p_cfg->info.pwdsn_bitmap[0] |= 0x01; //!< ekeys id = 0 as factory password

    p_cfg->info.timestamp                    = 1735660800; // 2025-1-1 0:0:0
    p_cfg->info.timezone                     = 800;
    p_cfg->info.dst_start_timestamp          = 0;
    p_cfg->info.dst_end_timestamp            = 0;

#if (configUSE_VOICE_MODULE)
    p_cfg->info.audio_volume                 = VOICE_VOLUME_DEFAULT_EMUM_LEVEL;
#else
    p_cfg->info.audio_volume                 = 0;
#endif

    p_cfg->info.combine_auth_type            = 0;
    p_cfg->info.lock_opened_warning_stu      = FALSE;
    p_cfg->info.lock_opened_warning_period   = 0;
    p_cfg->info.guard_mode_stu               = FALSE;
    p_cfg->info.disturb_mode_stu             = FALSE;
    p_cfg->info.disturb_mode_start_timeslot  = 1320; // 22:00
    p_cfg->info.disturb_mode_end_timeslot    = 360; // 06:00

    p_cfg->info.tamper_alarm_stu             = 0;
    p_cfg->info.tamper_alarm_func            = TRUE;
    memset(&(p_cfg->info.remote_unlock_secret_key), 0x00, SIZEOF(remote_unlock_secret_key_t));

    /* setting params */
    p_cfg->info.autolock_stu                 = DEFAULT_AUTOMATIC_LOCK_STU;
    p_cfg->info.autolock_duration            = MOTOR_AUTO_REVERSE_PERIOD;
    p_cfg->info.latch_opened_stu             = 0;
    p_cfg->info.latch_opened_countdown       = 0;
    p_cfg->info.lock_language                = 0;

#if (configSUPPORT_LANGUAGE_SETTING)
#if (RESET_FACTORY_KEEP_LANGUAGE_SETTING)
    p_cfg->info.lock_language                = tysl_app_mgt_data.lock_language;
#else
    p_cfg->info.lock_language                = LANGUAGE_DEFAULT_EMUM_LEVEL;
#endif
#endif

    memcpy(&(p_cfg->info.lock_welcome_name), "tuya smartlock", strlen("tuya smartlock"));
    p_cfg->info.doorbell_sound               = 0;
#if (RESET_FACTORY_KEEP_MOTOR_DIRECT_SETTING)
    p_cfg->info.motor_direct                 = tysl_app_mgt_data.motor_direct;
#else
    p_cfg->info.motor_direct                 = 0;
#endif
    p_cfg->info.electric_anti_lock_stu       = FALSE;
    p_cfg->info.lock_verify_stu              = FALSE;

    p_cfg->info.ble_near_field_unlock_mode   = 0;
    p_cfg->info.ble_near_field_unlock_autolock_duration = 0;

    p_cfg->info.fitting_open_lock_policy     = 1; // 0-multiple 1-single

    p_cfg->info.phonekey_func_stu           = 2;    // nfc ndef not config

    tbl_lock_storage_write_cfg_info(0, (UINT8_T *)p_cfg, SIZEOF(CfgInfoStoreType));

    tal_free(p_cfg);
    return OPRT_OK;
}

OPERATE_RET tbl_lock_storage_read_ekey_data(UINT32_T addr, UINT8_T *data, UINT16_T len)
{
    if (storage_ekeys_data_encryption) {
//        INT32_T ret;
//        UINT8_T key[16] = {0};
//        UINT8_T *output = NULL;

//        output = (UINT8_T *)tal_malloc(len);
//        TUYA_LOCK_CHECK_NULL_RETURN(output, OPRT_MALLOC_FAILED);

//        tuya_ble_factory_id_data_t ty_id_data;

//        tuya_ble_storage_read_id_info(&ty_id_data);
//        memcpy(key, ty_id_data.device_id, 16);
//        //UINT64_T uuid = ty_system_get_uuid();
//        //memset(key, 0x00, 16);
//        //memcpy(key, (UINT8_T *)&uuid, SIZEOF(uuid));

//        ret = tbs_storge_env_read_data((ENV_STORAGE_PWD_START_ADDR + addr), output, len);
//        tuya_ble_aes128_ecb_decrypt(key, output, len, data);

//        tal_free(output);
//        return ret;
    }

    return tbs_storge_env_read_data((ENV_STORAGE_PWD_START_ADDR + addr), data, len);
}

OPERATE_RET tbl_lock_storage_write_ekey_data(UINT32_T addr, UINT8_T *data, UINT16_T len)
{
    UINT16_T space = SIZEOF(ekeys_store_t)*MAX_EKEYS_COUNT;

    if (storage_ekeys_data_encryption) {
//        INT32_T ret;
//        UINT8_T key[16] = {0};
//        UINT8_T *output = NULL;

//        output = (UINT8_T *)tal_malloc(len);
//        TUYA_LOCK_CHECK_NULL_RETURN(output, OPRT_MALLOC_FAILED);

//        tuya_ble_factory_id_data_t ty_id_data;

//        tuya_ble_storage_read_id_info(&ty_id_data);
//        memcpy(key, ty_id_data.device_id, 16);

//        //UINT64_T uuid = ty_system_get_uuid();
//        //memset(key, 0x00, 16);
//        //memcpy(key, (UINT8_T *)&uuid, SIZEOF(uuid));
//        tuya_ble_aes128_ecb_encrypt(key, data, len, output);
//        ret = tbs_storge_env_write_data((ENV_STORAGE_PWD_START_ADDR + addr), output, len, space);

//        tal_free(output);
//        return ret;
    }

    return tbs_storge_env_write_data((ENV_STORAGE_PWD_START_ADDR + addr), data, len, space);
}

STATIC OPERATE_RET fstorage_ekeys_restore_factory_settings(BOOL_T restore_factory_pwd)
{
    ekeys_store_t *ram_ekeys_data = NULL;
    INT32_T opt = 0, opc = 0;
    UINT16_T i = 0;

    ram_ekeys_data = (ekeys_store_t *)tal_malloc(SIZEOF(ekeys_store_t)*MAX_OPERATION_COUNTS);
    TUYA_LOCK_CHECK_NULL_RETURN(ram_ekeys_data, OPRT_MALLOC_FAILED);

    while (i < MAX_EKEYS_COUNT) {
        opc = ((opt+MAX_OPERATION_COUNTS) <= MAX_EKEYS_COUNT) ? (MAX_OPERATION_COUNTS) : (MAX_EKEYS_COUNT - opt);

        /* read */
        tbl_lock_storage_read_ekey_data(opt*SIZEOF(ekeys_store_t), (UINT8_T *)ram_ekeys_data, opc*SIZEOF(ekeys_store_t));

        /* modify */
        memset(ram_ekeys_data, 0, opc*SIZEOF(ekeys_store_t));

#if (configUSE_PWD_MODULE)
        if (restore_factory_pwd != FALSE && i == 0) {
            ram_ekeys_data[0].info.bits1.pwd        = 0x00654321;
            ram_ekeys_data[0].info.bits1.pwd_len    = 6;
            ram_ekeys_data[0].info.bits1.len        = 6;
            ram_ekeys_data[0].info.bits1.pwd_type   = OPEN_LOCK_TYPE_PWD;
            ram_ekeys_data[0].info.bits1.pwd_stu    = EKEYS_STATE_AVAILABLE;
            ram_ekeys_data[0].info.bits1.account_id = 0xFF;
            ram_ekeys_data[0].info.bits1.is_admin   = 1;
        }
#endif // (configUSE_PWD_MODULE)

        /* write */
        tbl_lock_storage_write_ekey_data(opt*SIZEOF(ekeys_store_t), (UINT8_T *)ram_ekeys_data, opc*SIZEOF(ekeys_store_t));

        opt += opc;
        i = opt;
    }

    tal_free(ram_ekeys_data);
    tbl_lock_log_info("fstorage ekeys restore factory settings");
    return OPRT_OK;
}

OPERATE_RET tbl_lock_storage_read_ekey_attr_data(UINT32_T addr, UINT8_T *data, UINT16_T len)
{
    return tbs_storge_env_read_data((ENV_STORAGE_PWD_ATTR_START_ADDR + addr), data, len);
}

OPERATE_RET tbl_lock_storage_write_ekey_attr_data(UINT32_T addr, UINT8_T *data, UINT16_T len)
{
    UINT16_T space = SIZEOF(ekeys_attr_store_t)*MAX_EKEYS_COUNT;
    return tbs_storge_env_write_data((ENV_STORAGE_PWD_ATTR_START_ADDR + addr), data, len, space);
}

STATIC OPERATE_RET fstorage_ekeys_attr_restore_factory_settings(BOOL_T restore_factory_pwd)
{
    ekeys_attr_store_t *ram_ekeys_attr_data = NULL;
    UINT16_T n = 0, opt = 0, opc = 0;

    ram_ekeys_attr_data = (ekeys_attr_store_t *)tal_malloc(SIZEOF(ekeys_attr_store_t)*MAX_OPERATION_COUNTS);
    TUYA_LOCK_CHECK_NULL_RETURN(ram_ekeys_attr_data, OPRT_MALLOC_FAILED);

    while (n < MAX_EKEYS_COUNT) {
        opc = ((opt+MAX_OPERATION_COUNTS) <= MAX_EKEYS_COUNT) ? (MAX_OPERATION_COUNTS) : (MAX_EKEYS_COUNT - opt);

        /* read */
        tbl_lock_storage_read_ekey_attr_data(opt*SIZEOF(ekeys_attr_store_t), (UINT8_T *)ram_ekeys_attr_data, opc*SIZEOF(ekeys_attr_store_t));

        /* modify */
        memset(ram_ekeys_attr_data, 0x00, opc*SIZEOF(ekeys_attr_store_t));

        if (restore_factory_pwd != FALSE && n == 0) {
            // Factory pwd
            ram_ekeys_attr_data[0].info.permission.data = 0x0F;
            ram_ekeys_attr_data[0].info.pwd_stu         = EKEYS_STATE_AVAILABLE;
        }

        /* write */
        tbl_lock_storage_write_ekey_attr_data(opt*SIZEOF(ekeys_attr_store_t), (UINT8_T *)ram_ekeys_attr_data, opc*SIZEOF(ekeys_attr_store_t));

        opt += opc;
        n = opt;
    }

    tal_free(ram_ekeys_attr_data);
    return OPRT_OK;
}

OPERATE_RET tbl_lock_storage_read_record_hdr_data(UINT32_T addr, UINT8_T *data, UINT16_T len)
{
    return tbs_storge_env_read_data((ENV_STORAGE_RECORD_HDR_START_ADDR+addr), data, len);
}

OPERATE_RET tbl_lock_storage_write_record_hdr_data(UINT32_T addr, UINT8_T *data, UINT16_T len)
{
    UINT16_T space = (SIZEOF(storage_record_type) * STORAGE_RECORD_MAX_ITEMS) + SIZEOF(storage_record_hdr_type);
    return tbs_storge_env_write_data((ENV_STORAGE_RECORD_HDR_START_ADDR+addr), data, len, space);
}

OPERATE_RET tbl_lock_storage_read_record_data(UINT32_T addr, UINT8_T *data, UINT16_T len)
{
    return tbs_storge_env_read_data((ENV_STORAGE_RECORD_START_ADDR+addr), data, len);
}

OPERATE_RET tbl_lock_storage_write_record_data(UINT32_T addr, UINT8_T *data, UINT16_T len)
{
    UINT16_T space = (SIZEOF(storage_record_type) * STORAGE_RECORD_MAX_ITEMS) + SIZEOF(storage_record_hdr_type);
    return tbs_storge_env_write_data((ENV_STORAGE_RECORD_START_ADDR+addr), data, len, space);
}

OPERATE_RET tbl_lock_storage_record_restore_factory_settings(VOID_T)
{
    storage_record_hdr_type hdr;

    /* include [magic_num] [wr_ptr] [rd_ptr] [seq] */
    hdr.info.wr_ptr     = 0;
    hdr.info.rd_ptr     = 0;
    hdr.info.record_seq = 0;
    hdr.info.magic_num  = 0x11223344;
    tbl_lock_storage_write_record_hdr_data(0, (UINT8_T *)(&hdr), SIZEOF(storage_record_hdr_type));
    return OPRT_OK;
}

#if (STORAGE_OFFLINE_PWD_MAX_ITEMS > 0)
OPERATE_RET tbl_lock_storage_offline_pwd_t0_read_data(UINT32_T addr, UINT8_T *data, UINT16_T len)
{
    addr = 0;
    return tbs_storge_env_read_data(ENV_STORAGE_OFFLINE_PWD_T0_START_ADDR+addr, data, len);
}

OPERATE_RET tbl_lock_storage_offline_pwd_t0_write_data(UINT32_T addr, UINT8_T *data, UINT16_T len)
{
    addr = 0;
    UINT16_T space = ((SIZEOF(offline_pwd_store_t) * STORAGE_OFFLINE_PWD_MAX_ITEMS) + 4);
    return tbs_storge_env_write_data(ENV_STORAGE_OFFLINE_PWD_T0_START_ADDR+addr, data, len, space);
}

OPERATE_RET tbl_lock_storage_offline_pwd_read_data(UINT32_T addr, UINT8_T *data, UINT16_T len)
{
    return tbs_storge_env_read_data((ENV_STORAGE_OFFLINE_PWD_START_ADDR+addr), data, len);
}

OPERATE_RET tbl_lock_storage_offline_pwd_write_data(UINT32_T addr, UINT8_T *data, UINT16_T len)
{
    UINT16_T space = ((SIZEOF(offline_pwd_store_t) * STORAGE_OFFLINE_PWD_MAX_ITEMS) + 4);
    return tbs_storge_env_write_data((ENV_STORAGE_OFFLINE_PWD_START_ADDR+addr), data, len, space);
}

OPERATE_RET tbl_lock_storage_offline_pwd_restore_factory_settings(VOID_T)
{
    offline_pwd_store_t *ram_offline_pwd_data = NULL;

    ram_offline_pwd_data = (offline_pwd_store_t *)tal_malloc(SIZEOF(offline_pwd_store_t)*STORAGE_OFFLINE_PWD_MAX_ITEMS);
    TUYA_LOCK_CHECK_NULL_RETURN(ram_offline_pwd_data, OPRT_MALLOC_FAILED);

    for (INT32_T i=0; i<STORAGE_OFFLINE_PWD_MAX_ITEMS; i++) {
        memset(&(ram_offline_pwd_data[i].info), 0x00, SIZEOF(offline_pwd_store_t));
    }

    tbl_lock_storage_offline_pwd_write_data(0, (UINT8_T *)ram_offline_pwd_data, SIZEOF(offline_pwd_store_t)*STORAGE_OFFLINE_PWD_MAX_ITEMS);
    tal_free((UINT8_T *)ram_offline_pwd_data);

    UINT32_T t0 = 0;
    tbl_lock_storage_offline_pwd_t0_write_data(0, (UINT8_T *)&t0, 4);
    return OPRT_OK;
}
#endif // (STORAGE_OFFLINE_PWD_MAX_ITEMS > 0)

OPERATE_RET tbl_lock_storage_clear_local_user_data(VOID_T)
{
#if (configUSE_PWD_MODULE || configUSE_FP_MODULE || configUSE_NFC_MODULE || configUSE_BM_MODULE || DEV_ROLE_AS_FITTING || configUSE_PHONEKEY_MODULE)
    // clear ekeys data, include bitmap + ekeys_data + ekeys_attr
    tbl_lock_ekeys_free_all_malloc_pwdsn();
#endif

    fstorage_ekeys_restore_factory_settings(FALSE);
    fstorage_ekeys_attr_restore_factory_settings(FALSE);

    /* clear reocrd data */
    tbl_lock_storage_record_restore_factory_settings();

    /* clear offline pwd data */
#if (STORAGE_OFFLINE_PWD_MAX_ITEMS > 0)
    tbl_lock_storage_offline_pwd_restore_factory_settings();
#endif

    /* clear ble parts master&slave data */
    tbl_lock_storage_ble_parts_restore_factory_settings();

    /* clear custom data */
    tbl_lock_storage_custom_info_restore_factory_settings();

    tbl_lock_log_info("lock restore local user data!!!");
    return OPRT_OK;
}

OPERATE_RET tbl_lock_storage_ekeys_restore_factory_settings(VOID_T)
{
    fstorage_ekeys_restore_factory_settings(TRUE);
    fstorage_ekeys_attr_restore_factory_settings(TRUE);

    return OPRT_OK;
}

OPERATE_RET tbl_lock_storage_restore_factory_settings(VOID_T)
{
    fstorage_cfg_info_restore_factory_settings();

    fstorage_ekeys_restore_factory_settings(TRUE);

    fstorage_ekeys_attr_restore_factory_settings(TRUE);

    tbl_lock_storage_record_restore_factory_settings();

#if (STORAGE_OFFLINE_PWD_MAX_ITEMS > 0)
    tbl_lock_storage_offline_pwd_restore_factory_settings();
#endif

    tbl_lock_storage_ble_parts_restore_factory_settings();

#if (DEV_ROLE_AS_FITTING)
    tbl_lock_fitting_storage_restore_factory_settings();
#endif

#if (HOMEKEY_ACCESS_ENABLE)
    tbl_homekey_credential_mgr_reset_factory();
#endif

#if (configUSE_PHONEKEY_MODULE)
    tbl_lock_storage_phonekey_restore_factory_settings();
#endif

    tbl_lock_storage_custom_info_restore_factory_settings();

    tbl_lock_log_info("lock restore factory setting!!!");
    return OPRT_OK;
}

OPERATE_RET tbl_lock_storage_init(storage_desc_info_t *storage_info)
{
    PCHAR_T p_magic = NULL;
    UINT8_T magic_len = 0;
    UINT8_T lock_magicnum[16];

    /* Used double backup mechanism to ensure data correctness */
    tbs_storge_env_init(&storage_info->env);

    if (storage_info->storage_ekeys_data_encryption != 0) {
        global_err_log_info("encrypt storage ekeys data current not support");
    }

    /* check storage custom data params */
    tbl_lock_storage_check_custom_data_filed_size(storage_info);

    /* Used magic number verify fstorage whether format */
    tbl_lock_storage_read_cfg_info(0, (UINT8_T *)&lock_magicnum, SIZEOF(lock_magicnum));
    p_magic = (PCHAR_T)&(storage_info->magic_data[0]);
    magic_len = (strlen(p_magic) < 16) ? strlen(p_magic): 16;

    if (memcmp(lock_magicnum, (UINT8_T*)p_magic, magic_len) != 0) {
        tbl_lock_log_hexdump_info("lock_magicnum:", lock_magicnum, 16);
        tbl_lock_log_hexdump_info("storage magicnum:", (UINT8_T*)p_magic, strlen(p_magic));
        tbl_lock_log_info("lock storage restore factory setting");

        memcpy(lock_magicnum, &(storage_info->magic_data[0]), 16);
        tbl_lock_storage_restore_factory_settings();
        //!< last update magicnumber, inorder to prevent interruptions, such as a reset (RST) during the flash formatting process.
        tbl_lock_storage_write_cfg_info(CFG_INFO_DATA_FLAG_ADDR, lock_magicnum, SIZEOF(lock_magicnum));
    }

    tbl_lock_log_info("lock application data storage total space=%d(about %dK)", \
                ENV_STORAGE_CUSTOM_INFO_START_ADDR, ENV_STORAGE_CUSTOM_INFO_START_ADDR/1024);
    return OPRT_OK;
}

