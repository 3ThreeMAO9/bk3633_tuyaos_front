/**
 * @file tkl_ota.c
 * @brief This is tkl_ota file
 * @version 1.0
 * @date 2021-09-10
 *
 * @copyright Copyright 2021-2023 Tuya Inc. All Rights Reserved.
 *
 */

#include "board.h"
#include "tkl_flash.h"
#include "tkl_bluetooth.h"
#include "tkl_system.h"
#include "tkl_memory.h"
#include "tkl_ota.h"
#include "tuya_ble_port.h"

/***********************************************************************
 ********************* constant ( macro and enum ) *********************
 **********************************************************************/
#define TKL_OTA_PKG_LEN                 ( BOARD_BLE_OTA_PKG_LEN )
#define TKL_OTA_ERASE_MIN_SIZE          ( 0x1000 )
#define TKL_OTA_FILE_MD5_LEN            ( 16 )

#define TKL_OTA_START_ADDR              ( BOARD_FLASH_OTA_START_ADDR )
#define TKL_OTA_END_ADDR                ( BOARD_FLASH_OTA_END_ADDR )
#define TKL_OTA_FILE_MAX_LEN            ( TKL_OTA_END_ADDR - TKL_OTA_START_ADDR )

#define TKL_OTA_SETTING_ADDR            ( BOARD_FLASH_OTA_SETTING_ADDR )

typedef enum {
    FW_VERIFY_NONE = 0,
    FW_VERIFY_CRC32,
    FW_VERIFY_MD5,
} ENUM_FW_VERIFY_TYPE;

/***********************************************************************
 ********************* struct ******************************************
 **********************************************************************/
typedef TUYA_OTA_FIRMWARE_INFO_T tkl_ota_fw_info_t;

typedef struct {
    UINT32_T *p_firmware_crc32;
    UINT8_T  *p_firmware_md5;
    UINT8_T  *p_firmware_verify_type; //!< firmware verify type, 1-CRC32 2-MD5
} tkl_ota_pri_param_t;

// The Image Header will not be encrypted, but it will be included in a Signature.
typedef struct {
    // Secure OAD uses the Signature for image validation instead of calculating a CRC, but the use
    // of CRC==CRC-Shadow for quick boot-up determination of a validated image is still used.
    uint32_t crc;           // CRC must not be 0x0000 or 0xFFFF.
    uint16_t ver;           // User-defined Image Version Number - default logic uses simple a '!=' comparison to start an OAD.
    uint16_t len;           // Image length in 4-byte blocks (i.e. HAL_FLASH_WORD_SIZE blocks).
    uint32_t uid;           // User-defined Image Identification bytes.
    uint8_t  crc_status;    // cur image crc status
    uint8_t  sec_status;    // cur image sec status
    uint16_t rom_ver;       // Reserved space for future use.
} fw_img_hdr_info_t;

typedef struct {
    uint32_t            crc;
    uint32_t            setting_version;
    tkl_ota_fw_info_t   saved_fw_info;      /**< incomplete firmware info. */
    tkl_ota_fw_info_t   complete_fw_info;   /**< complete firmware info. */

    fw_img_hdr_info_t   img_hdr_info;       /**< fw image info, defined by the chip manufacturer. */
} tkl_ota_setting_t;

/***********************************************************************
 ********************* variable ****************************************
 **********************************************************************/
STATIC UINT32_T sg_firmware_len = 0;
STATIC UINT32_T sg_data_crc32   = 0;
STATIC UINT8_T  sg_data_md5[TKL_OTA_FILE_MD5_LEN] = {0};
STATIC UINT8_T  sg_firmware_verify_type = FW_VERIFY_CRC32;
STATIC BOOL_T   sg_breakpoint_transfer_page_need_erase = TRUE;

STATIC TUYA_OTA_FIRMWARE_INFO_T* sg_incomplete_firmware_info = NULL;
STATIC tkl_ota_pri_param_t *tkl_ota_pri_param = NULL;
STATIC tkl_ota_setting_t ota_setting;

STATIC mbedtls_md5_context ctx_storage;

/***********************************************************************
 ********************* function ****************************************
 **********************************************************************/
STATIC UINT32_T calculate_crc32(UINT8_T *buf, UINT32_T size, UINT32_T *p_crc);
STATIC OPERATE_RET calculate_md5(BOOL_T is_need_init, UINT8_T *buf, UINT32_T size, UINT8_T *p_md5);
STATIC UINT32_T tkl_ota_get_fw_verify_in_flash(UINT32_T len, UINT8_T *p_md5);

STATIC BOOL_T tkl_ble_ota_setting_load(tkl_ota_setting_t *p_setting)
{
    OPERATE_RET ret = tkl_flash_read(TKL_OTA_SETTING_ADDR, (UINT8_T *)p_setting, SIZEOF(tkl_ota_setting_t));

    if (ret != OPRT_OK) {
        TY_PRINTF("%s, failed.", __func__);
        return FALSE;
    }

    // check crc
    UINT32_T crc_cal = calculate_crc32((UINT8_T *)(p_setting)+4, (SIZEOF(tkl_ota_setting_t)-4), NULL);
    if (crc_cal != p_setting->crc) {
        TY_PRINTF("ota setting load crc check failed.");
        return FALSE;
    }

    return TRUE;
}

STATIC BOOL_T tkl_ble_ota_setting_save(tkl_ota_setting_t *p_setting)
{
    OPERATE_RET ret;

    p_setting->crc = calculate_crc32((UINT8_T *)(p_setting) + 4, (SIZEOF(tkl_ota_setting_t) - 4), NULL);

    ret = tkl_flash_erase(TKL_OTA_SETTING_ADDR, TKL_OTA_ERASE_MIN_SIZE);
    ret += tkl_flash_write(TKL_OTA_SETTING_ADDR, (UINT8_T *)p_setting, SIZEOF(tkl_ota_setting_t));

    return (ret == OPRT_OK) ? TRUE : FALSE;
}

OPERATE_RET tkl_ota_get_ability(UINT32_T *image_size, TUYA_OTA_TYPE_E *type)
{
    return OPRT_NOT_SUPPORTED;
}

OPERATE_RET tkl_ota_start_notify(UINT_T image_size, TUYA_OTA_TYPE_E type, TUYA_OTA_PATH_E path)
{
    // unlock flash protection if needed.

    /* When the OTA file exceeds the maximum permissible size, issues may occur.
    * If flash erasing operations are executed, It leads to the deletion of the
    * application program, making the firmware unable to operate.
    */

    sg_breakpoint_transfer_page_need_erase = TRUE;

    return OPRT_OK;
}

OPERATE_RET tkl_ota_data_process(TUYA_OTA_DATA_T *pack, UINT32_T* remain_len)
{
    OPERATE_RET ret = OPRT_OK;
    BOOL_T flag_4k = FALSE;
    BOOL_T first_flag = FALSE;
    UINT32_T erase_addr;

    tkl_ota_pri_param = pack->pri_data;
    sg_firmware_verify_type = *(tkl_ota_pri_param->p_firmware_verify_type);
    sg_firmware_len = pack->total_len;

    // resume breakpoint transfer, it is possible that the current page has been written previously, so erase is necessary first
    if (sg_breakpoint_transfer_page_need_erase) {
        sg_breakpoint_transfer_page_need_erase = FALSE;

        if ((sg_incomplete_firmware_info->len % TKL_OTA_ERASE_MIN_SIZE) == 0) {
            tkl_flash_erase(TKL_OTA_START_ADDR + sg_incomplete_firmware_info->len, TKL_OTA_ERASE_MIN_SIZE);
            TY_PRINTF("%s, need erase breakpoint transfer page addr_offset=0x%x", __func__, sg_incomplete_firmware_info->len);
        }
    }

    if ((pack->offset == 0) || ((pack->offset + pack->len) >= (((pack->offset/TKL_OTA_ERASE_MIN_SIZE) + 1)*TKL_OTA_ERASE_MIN_SIZE))) {
        // need page erase
        if (pack->offset == 0) {
            erase_addr = TKL_OTA_START_ADDR;
            first_flag = TRUE;
            // Considering the case where the Gateway does not support OTA resumable transfer
            sg_data_crc32 = 0;
        } else {
            erase_addr = TKL_OTA_START_ADDR + (((pack->offset/TKL_OTA_ERASE_MIN_SIZE) + 1)*TKL_OTA_ERASE_MIN_SIZE);
            first_flag = FALSE;
        }

        tkl_flash_erase(erase_addr, TKL_OTA_ERASE_MIN_SIZE);
        flag_4k = TRUE;
    }

    // first page, special handling logic during OTA upgrades.
    if (first_flag) {
        // The firmware image info area is initially written as 0xFF, and the correct
        // value is written back when the OTA upgrade is successful.
        // 1. storage the orig image hdr info
        memcpy(&ota_setting.img_hdr_info, pack->data, SIZEOF(fw_img_hdr_info_t));

        fw_img_hdr_info_t *p_img_hdr = &ota_setting.img_hdr_info;
        TY_PRINTF("====== Beken Image Header INFO ======");
        TY_PRINTF("crc          = 0x%X", p_img_hdr->crc);
        TY_PRINTF("ver          = 0x%X", p_img_hdr->ver);
        TY_PRINTF("len          = 0x%X", p_img_hdr->len);
        TY_PRINTF("uid          = 0x%X", p_img_hdr->uid);
        TY_PRINTF("crc_status   = 0x%X", p_img_hdr->crc_status);
        TY_PRINTF("sec_status   = 0x%X", p_img_hdr->sec_status);
        TY_PRINTF("rom_ver      = 0x%X", p_img_hdr->rom_ver);
        TY_PRINTF("=====================================");

        // 2. Set the data written into the flash region to all 0xFF.
        memset(pack->data, 0xFF, SIZEOF(fw_img_hdr_info_t));
    }

    if (0 != tkl_flash_write(TKL_OTA_START_ADDR + pack->offset, pack->data, pack->len)) {
        ret = OPRT_COM_ERROR; //write error
    } else {
        if (first_flag) {
            // 3. copy back the correct image hdr info
            memcpy(pack->data, &ota_setting.img_hdr_info, SIZEOF(fw_img_hdr_info_t));
        }

        if (sg_firmware_verify_type == FW_VERIFY_MD5) {
            calculate_md5(first_flag, pack->data, pack->len, sg_data_md5);
        } else {
            sg_data_crc32 = calculate_crc32(pack->data, pack->len, &sg_data_crc32);
        }

        // per 16K save firmware info
        if ((pack->offset + pack->len) % 0x4000 == 0) {
            memcpy(sg_incomplete_firmware_info->md5, tkl_ota_pri_param->p_firmware_md5, TKL_OTA_FILE_MD5_LEN);
            sg_incomplete_firmware_info->len    = pack->offset + pack->len;
            sg_incomplete_firmware_info->crc32  = sg_data_crc32;
            tkl_ble_ota_setting_save(&ota_setting);
        }
    }

    return ret;
}

OPERATE_RET tkl_ota_end_notify(BOOL_T reset)
{
    OPERATE_RET ret = OPRT_OK;

    if (sg_firmware_len > TKL_OTA_FILE_MAX_LEN) {
        return 1; // total len error
    }

    //TY_PRINTF("sg_firmware_verify_type=%d image_len=%d", sg_firmware_verify_type, sg_firmware_len);
    //TY_PRINTF("calc crc32=0x%08x image_crc32=0x%08x", sg_data_crc32, *(tkl_ota_pri_param->p_firmware_crc32));

    if (sg_firmware_verify_type == FW_VERIFY_CRC32) {
        // crc32
        if ((sg_data_crc32 != tkl_ota_get_fw_verify_in_flash(sg_firmware_len, NULL)) || \
            (sg_data_crc32 != *(tkl_ota_pri_param->p_firmware_crc32))) {
            return 2;
        }
    } else if (sg_firmware_verify_type == FW_VERIFY_MD5) {
        // md5
        UINT8_T md5[TKL_OTA_FILE_MD5_LEN] = {0};
        tkl_ota_get_fw_verify_in_flash(sg_firmware_len, md5);
        if ((memcmp(md5, sg_data_md5, TKL_OTA_FILE_MD5_LEN) != 0) || \
            (memcmp(md5, tkl_ota_pri_param->p_firmware_md5, TKL_OTA_FILE_MD5_LEN) != 0)) {
            return 2;
        }
    } else if (sg_firmware_verify_type == FW_VERIFY_NONE) {
        // none
        return 2;
    }

    if (reset == TRUE) {
        //process in tuya_ble_ota_make_oa_firmware_valid
    }

    return OPRT_OK;
}

OPERATE_RET tkl_ota_get_old_firmware_info(TUYA_OTA_FIRMWARE_INFO_T **info)
{
    sg_incomplete_firmware_info = (TUYA_OTA_FIRMWARE_INFO_T *)&ota_setting.saved_fw_info;
    *info = sg_incomplete_firmware_info;

    if (!tkl_ble_ota_setting_load(&ota_setting)) {
        memset(&ota_setting, 0, SIZEOF(tkl_ota_setting_t));
        tkl_ble_ota_setting_save(&ota_setting);
    }

    TY_PRINTF("%s, len=0x%x crc32=0x%x", __func__, sg_incomplete_firmware_info->len, sg_incomplete_firmware_info->crc32);
    if (sg_incomplete_firmware_info->len == 0) {
        return OPRT_OK;
    }

    fw_img_hdr_info_t *p_img_hdr = &ota_setting.img_hdr_info;
    TY_PRINTF("===== Load Beken Image Header INFO =====");
    TY_PRINTF("crc          = 0x%X", p_img_hdr->crc);
    TY_PRINTF("ver          = 0x%X", p_img_hdr->ver);
    TY_PRINTF("len          = 0x%X", p_img_hdr->len);
    TY_PRINTF("uid          = 0x%X", p_img_hdr->uid);
    TY_PRINTF("crc_status   = 0x%X", p_img_hdr->crc_status);
    TY_PRINTF("sec_status   = 0x%X", p_img_hdr->sec_status);
    TY_PRINTF("rom_ver      = 0x%X", p_img_hdr->rom_ver);
    TY_PRINTF("========================================");

    if (sg_incomplete_firmware_info->len > TKL_OTA_FILE_MAX_LEN) {
        memset(sg_incomplete_firmware_info, 0, SIZEOF(TUYA_OTA_FIRMWARE_INFO_T));
        tkl_ble_ota_setting_save(&ota_setting);
        return OPRT_OK;
    }

    if (sg_incomplete_firmware_info->crc32 == tkl_ota_get_fw_verify_in_flash(sg_incomplete_firmware_info->len, NULL)) {
        sg_data_crc32 = sg_incomplete_firmware_info->crc32;

        //!< @notice. will erase the page(addr=TKL_OTA_START_ADDR + sg_incomplete_firmware_info->len) when next ota start.
    } else {
        memset(sg_incomplete_firmware_info, 0x00, SIZEOF(TUYA_OTA_FIRMWARE_INFO_T));
        tkl_ble_ota_setting_save(&ota_setting);
    }

    return OPRT_OK;
}

STATIC UINT32_T calculate_crc32(UINT8_T *buf, UINT32_T size, UINT32_T *p_crc)
{
    UINT32_T crc = (p_crc == NULL) ? 0xFFFFFFFF : ~(*p_crc);
    for (UINT32_T i = 0; i < size; i++) {
        crc = crc ^ buf[i];
        for (UINT32_T j = 8; j > 0; j--) {
            crc = (crc >> 1) ^ (0xEDB88320U & ((crc & 1) ? 0xFFFFFFFF : 0));
        }
    }
    return ~crc;
}

STATIC OPERATE_RET calculate_md5(BOOL_T is_need_init, UINT8_T *buf, UINT32_T size, UINT8_T *p_md5)
{
    UINT8_T cal_md5[TUYA_OTA_FILE_MD5_LEN];
    mbedtls_md5_context ctx_tmp;

    if (is_need_init) {
        tuya_ble_md5_crypt_loop(&ctx_storage, MD5_CRYPT_LOOP_STEP_INIT, buf, size, cal_md5);
    }

    tuya_ble_md5_crypt_loop(&ctx_storage, MD5_CRYPT_LOOP_STEP_UPDATE, buf, size, cal_md5);
    memcpy(&ctx_tmp, &ctx_storage, SIZEOF(mbedtls_md5_context));
    tuya_ble_md5_crypt_loop(&ctx_tmp, MD5_CRYPT_LOOP_STEP_FINISH, buf, size, cal_md5);

    if (p_md5 != NULL) {
        memcpy(p_md5, cal_md5, TUYA_OTA_FILE_MD5_LEN);
    }

    return OPRT_OK;
}

STATIC UINT32_T tkl_ota_get_fw_verify_in_flash(UINT32_T len, UINT8_T *p_md5)
{
    if (len == 0) {
        return 0;
    }

    UINT8_T *buf = tkl_system_malloc(TKL_OTA_PKG_LEN);
    if (buf == NULL) {
        TY_PRINTF("%s, malloc failed!", __func__);
        return 0;
    }

    UINT32_T firmware_crc32 = 0;
    UINT8_T  firmware_md5[TKL_OTA_FILE_MD5_LEN] = {0};
    UINT32_T read_addr      = TKL_OTA_START_ADDR;
    UINT32_T cnt            = (len/TKL_OTA_PKG_LEN);
    UINT32_T remainder      = (len%TKL_OTA_PKG_LEN);
    BOOL_T first_flag = FALSE;

    for (UINT32_T idx=0; idx<cnt; idx++) {
        tkl_flash_read(read_addr, buf, TKL_OTA_PKG_LEN);

        if (idx == 0) {
            // 4. copy back the correct image hdr info
            memcpy(buf, &ota_setting.img_hdr_info, SIZEOF(fw_img_hdr_info_t));
        }

        if (sg_firmware_verify_type == FW_VERIFY_MD5) {
            first_flag = (idx == 0) ? TRUE : FALSE;
            calculate_md5(first_flag, buf, TKL_OTA_PKG_LEN, firmware_md5);
        } else {
            firmware_crc32 = calculate_crc32(buf, TKL_OTA_PKG_LEN, &firmware_crc32);
        }

        read_addr += TKL_OTA_PKG_LEN;
    }

    if (remainder > 0) {
        tkl_flash_read(read_addr, buf, TKL_OTA_PKG_LEN);

        if (sg_firmware_verify_type == FW_VERIFY_MD5) {
            calculate_md5(FALSE, buf, remainder, firmware_md5);
        } else {
            firmware_crc32 = calculate_crc32(buf, remainder, &firmware_crc32);
        }

        read_addr += remainder;
    }

    if ((sg_firmware_verify_type == FW_VERIFY_MD5) && (p_md5 != NULL)) {
        memcpy(p_md5, firmware_md5, TKL_OTA_FILE_MD5_LEN);
    }

    if (buf != NULL) {
        tkl_system_free(buf);
    }

    return firmware_crc32;
}

uint32_t tuya_ble_ota_get_first_page(UINT8_T** pp_buf)
{
    if (pp_buf == NULL) {
        return 0;
    }

    *pp_buf = (UINT8_T*)&ota_setting.img_hdr_info;
    return SIZEOF(fw_img_hdr_info_t);
}

OPERATE_RET tuya_ble_ota_make_ota_firmware_valid(void)
{
    // write back the correct image hdr info
    tkl_flash_write(TKL_OTA_START_ADDR, (UINT8_T *)&ota_setting.img_hdr_info, SIZEOF(fw_img_hdr_info_t));

    memset((UINT8_T *)&ota_setting, 0x00, SIZEOF(tkl_ota_setting_t));
    tkl_ble_ota_setting_save(&ota_setting);
    return OPRT_OK;
}

OPERATE_RET tuya_ble_ota_make_ota_firmware_invalid(void)
{
    // do nothing...
    return OPRT_OK;
}

