/**
 * @file tkl_flash.c
 * @brief This is tkl_flash file
 * @version 1.0
 * @date 2021-09-10
 *
 * @copyright Copyright 2021-2023 Tuya Inc. All Rights Reserved.
 *
 */

#include "board.h"
#include "ll.h"
#include "flash.h"
#include "tkl_flash.h"
#include "tkl_watchdog.h"

/***********************************************************************
 ********************* constant ( macro and enum ) *********************
 **********************************************************************/


/***********************************************************************
 ********************* struct ******************************************
 **********************************************************************/


/***********************************************************************
 ********************* variable ****************************************
 **********************************************************************/
STATIC UINT32_T tkl_flash_storage_max_addr = 0;
STATIC BOOL_T tkl_flash_max_addr_get_flag = FALSE;

/***********************************************************************
 ********************* function ****************************************
 **********************************************************************/
STATIC UINT32_T flash_storage_capacity_get(VOID_T)
{
    UINT32_T flash_mid = get_flash_ID();
    UINT32_T max_addr;

    if ((flash_mid & 0xFF) == 0x14) {
        max_addr = 0x100000; //!< 8Mbit
    } else {
        max_addr = 0x80000;  //!< 4Mbit
    }

    TY_PRINTF("%s=[0x%x], flash_mid=[0x%x]", __func__, max_addr, flash_mid);
    return max_addr;
}

STATIC BOOL_T flash_operate_addr_check(UINT32_T addr)
{
    if (!tkl_flash_max_addr_get_flag) {
        tkl_flash_max_addr_get_flag = TRUE;
        tkl_flash_storage_max_addr = flash_storage_capacity_get();
    }

    return (addr >= tkl_flash_storage_max_addr) ? FALSE : TRUE;
}

OPERATE_RET tkl_flash_read(UINT32_T addr, UCHAR_T *dst, UINT32_T size)
{
    OPERATE_RET ret;

    if (!flash_operate_addr_check(addr) || dst == NULL || size == 0) {
        return OPRT_INVALID_PARM;
    }

    tkl_watchdog_refresh();

    GLOBAL_INT_DISABLE();
    ret = flash_read(0, addr, size, dst, NULL);
    GLOBAL_INT_RESTORE();
    if (ret != 0) {
        TY_PRINTF("%s, ret=%d addr=0x%x size=%d", __func__, ret, addr, size);
    }
    return (ret == 0) ? OPRT_OK : OPRT_COM_ERROR;
}

OPERATE_RET tkl_flash_write(UINT32_T addr, CONST UCHAR_T *src, UINT32_T size)
{
    OPERATE_RET ret;

    if (!flash_operate_addr_check(addr) || src == NULL || size == 0) {
        return OPRT_INVALID_PARM;
    }

    tkl_watchdog_refresh();

    GLOBAL_INT_DISABLE();
    //ret = flash_write(0, addr, size, (UINT8_T *)src, NULL);
	ret = flash_write_page(0, addr, size, (UINT8_T *)src, NULL);
    GLOBAL_INT_RESTORE();

    if (ret != 0) {
       TY_PRINTF("%s, ret=%d addr=0x%x size=%d", __func__, ret, addr, size);
    }
    return (ret == 0) ? OPRT_OK : OPRT_COM_ERROR;
}

OPERATE_RET tkl_flash_erase(UINT32_T addr, UINT32_T size)
{
    OPERATE_RET ret;

    if (!flash_operate_addr_check(addr) || size == 0) {
        return OPRT_INVALID_PARM;
    }

    tkl_watchdog_refresh();

    GLOBAL_INT_DISABLE();
    ret = flash_erase(0, addr, size, NULL);
    GLOBAL_INT_RESTORE();

    if (ret != 0) {
        TY_PRINTF("%s, ret=%d addr=0x%x size=%d", __func__, ret, addr, size);
    }
    return (ret == 0) ? OPRT_OK : OPRT_COM_ERROR;
}

OPERATE_RET tkl_flash_lock(UINT32_T addr, UINT32_T size)
{
    return OPRT_NOT_SUPPORTED;
}

OPERATE_RET tkl_flash_unlock(UINT32_T addr, UINT32_T size)
{
    return OPRT_NOT_SUPPORTED;
}

OPERATE_RET tkl_flash_get_one_type_info(TUYA_FLASH_TYPE_E type, TUYA_FLASH_BASE_INFO_T* info)
{
    return OPRT_NOT_SUPPORTED;
}

