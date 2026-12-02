/**
 * @file tbl_lock_fitting_storage.c
 * @brief This is tbl_lock_fitting_storage file
 * @version 1.0
 * @date 2021-09-10
 *
 * @copyright Copyright 2021-2023 Tuya Inc. All Rights Reserved.
 *
 */

#include "tbl_lock_fitting_storage.h"
#include "tbl_blec_bond_mgr.h"
#include "tbl_lock_storage.h"

/***********************************************************************
 ********************* constant ( macro and enum ) *********************
 **********************************************************************/
#define BLEC_STORAGE_BOND_INFO_PHY_ADDR ( ENV_STORAGE_BOND_INFO_START_ADDR ) //!< the physical address of flash storage.

/***********************************************************************
 ********************* struct ******************************************
 **********************************************************************/


/***********************************************************************
 ********************* variable ****************************************
 **********************************************************************/


/***********************************************************************
 ********************* function ****************************************
 **********************************************************************/
OPERATE_RET tbl_blec_nv_write(UINT32_T addr, UINT8_T *data, UINT32_T len)
{
    // storage pairing/binding master-slave information
    //!< addr
    // if addr equal to BLEC_MASTER_INFO_BASE_ADDR, means operate master info or total info.
    // if addr equal to BLEC_SLAVE_INFO_BASE_ADDR + n*SIZEOF(blec_bond_slave_info_t), means operate slave info

    //!< data
    // - slave info, For detail refer to the struct of blec_bond_slave_info_t.
    // - master info, For detail refer to the struct of blec_bond_master_info_t.
    UINT32_T phy_addr = BLEC_STORAGE_BOND_INFO_PHY_ADDR;
    return tbs_storge_env_write_data(phy_addr+addr, data, len, BOND_INFO_TOTAL_SIZE);
}

OPERATE_RET tbl_blec_nv_read(UINT32_T addr, UINT8_T *data, UINT32_T len)
{
    // readback master/slave information
    //!< addr
    // if addr equal to BLEC_MASTER_INFO_BASE_ADDR, means operate master info or total info.
    // if addr equal to BLEC_SLAVE_INFO_BASE_ADDR + n*SIZEOF(blec_bond_slave_info_t), means operate slave info

    //!< data
    // - slave info, For detail refer to the struct of blec_bond_slave_info_t.
    // - master info, For detail refer to the struct of blec_bond_master_info_t.

    UINT32_T phy_addr = BLEC_STORAGE_BOND_INFO_PHY_ADDR;
    return tbs_storge_env_read_data(phy_addr+addr, data, len);
}

OPERATE_RET tbl_blec_nv_delete(UINT32_T addr)
{
    //!< this interface need't to be adapted, as the component does not call it.
    return OPRT_NOT_SUPPORTED;
}

OPERATE_RET tbl_lock_fitting_bluetooth_key_write_data(UINT32_T addr, UINT8_T *data, UINT16_T len)
{
    //!< If the accessory is in the form of a Bluetooth key, it needs to store relevant information. 
    // Please refer to DP9 for details.
    addr = 0;
    return tbs_storge_env_write_data(ENV_STORAGE_BTKEY_INFO_START_ADDR+addr, data, len, 64);
}

OPERATE_RET tbl_lock_fitting_bluetooth_key_read_data(UINT32_T addr, UINT8_T *data, UINT16_T len)
{
 	//!< readback bluetooth key info
    addr = 0;
    return tbs_storge_env_read_data(ENV_STORAGE_BTKEY_INFO_START_ADDR+addr, data, len);
}

OPERATE_RET tbl_lock_fitting_storage_restore_factory_settings(VOID_T)
{
    /* clear bond info */
    tbl_blec_bond_info_reset();

    /* clear bluetooth key info */
    UINT8_T bt_key_buf[64] = {0};
    tbl_lock_fitting_bluetooth_key_write_data(0, bt_key_buf, 64);

    return OPRT_OK;
}

