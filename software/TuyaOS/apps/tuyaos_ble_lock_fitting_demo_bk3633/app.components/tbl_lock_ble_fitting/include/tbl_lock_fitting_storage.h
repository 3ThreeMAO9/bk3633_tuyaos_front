/**
 * @file tbl_lock_fitting_storage.h
 * @brief This is tbl_lock_fitting_storage file
 * @version 1.0
 * @date 2021-09-10
 *
 * @copyright Copyright 2021-2023 Tuya Inc. All Rights Reserved.
 *
 */

#ifndef __TBL_LOCK_FITTING_STORAGE_H__
#define __TBL_LOCK_FITTING_STORAGE_H__

#include "tuya_cloud_types.h"
#include "tuya_error_code.h"

#ifdef __cplusplus
extern "C" {
#endif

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

/**
 * @brief tbl_lock_fitting_bluetooth_key_read_data
 *
 * @param[in] addr: addr
 * @param[in] *data: *data
 * @param[in] len: len
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_fitting_bluetooth_key_read_data(UINT32_T addr, UINT8_T *data, UINT16_T len);

/**
 * @brief tbl_lock_fitting_bluetooth_key_write_data
 *
 * @param[in] addr: addr
 * @param[in] *data: *data
 * @param[in] len: len
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_fitting_bluetooth_key_write_data(UINT32_T addr, UINT8_T *data, UINT16_T len);

/**
 * @brief tbl_lock_fitting_storage_restore_factory_settings
 *
 * @param[in] none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_fitting_storage_restore_factory_settings(VOID_T);


#ifdef __cplusplus
}
#endif

#endif /* __TBL_LOCK_FITTING_STORAGE_H__ */

