/**
 * @file tbl_lock_pwd_local_add.h
 * @brief This is tbl_lock_pwd_local_add file
 * @version 1.0
 * @date 2021-09-10
 *
 * @copyright Copyright 2021-2023 Tuya Inc. All Rights Reserved.
 *
 */

#ifndef __TBL_LOCK_PWD_LOCAL_ADD_H__
#define __TBL_LOCK_PWD_LOCAL_ADD_H__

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
 * @brief tbl_lock_pwd_local_add_broken
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_pwd_local_add_broken(VOID_T);

/**
 * @brief tbl_lock_pwd_local_add_pwd
 *
 * @param[in] admin_pending: admin_pending
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_pwd_local_add_pwd(UINT8_T is_admin);

/**
 * @brief pwd_menu_item_local_add_pwd_cb
 *
 * @param[in] key: key
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T pwd_menu_item_local_add_pwd_cb(UINT8_T key);


#ifdef __cplusplus
}
#endif

#endif /* __TBL_LOCK_PWD_LOCAL_ADD_H__ */

