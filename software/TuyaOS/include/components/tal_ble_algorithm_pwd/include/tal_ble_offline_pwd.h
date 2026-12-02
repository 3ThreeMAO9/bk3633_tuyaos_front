/**
 * @file tbl_lock_offline_pwd.h
 * @brief This is tbl_lock_offline_pwd file
 * @version 1.0
 * @date 2021-09-10
 *
 * @copyright Copyright 2021-2023 Tuya Inc. All Rights Reserved.
 *
 */

#ifndef __TBL_LOCK_OFFLINE_PWD_H__
#define __TBL_LOCK_OFFLINE_PWD_H__

#include "tuya_cloud_types.h"
#include "tuya_error_code.h"
#include "tbl_lib_log.h"

#ifdef __cplusplus
extern "C" {
#endif

/***********************************************************************
 ********************* constant ( macro and enum ) *********************
 **********************************************************************/
#ifndef STORAGE_OFFLINE_PWD_MAX_ITEMS
#define STORAGE_OFFLINE_PWD_MAX_ITEMS   ( 500 )  //!< Storage offline pwd nums, The parameter can't exceed 500
#endif

typedef enum {
    OFFLINE_PWD_VERIFY_SUCCESS          = ( 0 ),  //!< verify success
    OFFLINE_PWD_CLEAR_ONE_SUCCESS       = ( 1 ),  //!< clear once offline pwd success
    OFFLINE_PWD_CLEAR_ALL_SUCCESS       = ( 2 ),  //!< clear all offline pwd success
    OFFLINE_PWD_ERR_PARAS               = ( -1 ), //!< parameter error
    OFFLINE_PWD_ERR_DECRYPT             = ( -2 ), //!< decrypt error
    OFFLINE_PWD_ERR_TYPE                = ( -3 ), //!< offline pwd type error
    OFFLINE_PWD_ERR_UNAVAILABLE         = ( -4 ), //!< offline pwd state unavailable(Invalid or disabled)
    OFFLINE_PWD_ERR_START_TIME          = ( -5 ), //!< current time < effective start time
    OFFLINE_PWD_ERR_END_TIME            = ( -6 ), //!< current time > effective end time
    OFFLINE_PWD_ERR_ACTIVE_TIME         = ( -7 ), //!< not activated in the activation window
    OFFLINE_PWD_ERR_BSS_SN              = ( -8 ), //!< wrong business serial number
    OFFLINE_PWD_ERR_NO_SPACE            = ( -9 ), //!< no storage space
    OFFLINE_PWD_ERR_NO_EXIST            = ( -10 ),//!< offline pwd is not exist
    OFFLINE_PWD_ERR_UNKNOW              = ( -11 ),//!< unknow error
} OFFLINE_PWD_VERIFY_ERR_CODE;

#define CEIL_DIV(A, B)          (((A) + (B) - 1) / (B))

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
 * @brief   tbl_smartlock_offline_pwd_init
 *
 * @param[in] support_offline_pwd_nums: support_offline_pwd_nums
 * @param[in] printf_func: a custom log print function(please use tal_log_print), If log is not needed, you can pass NULL instead.
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_offline_pwd_init(UINT16_T support_offline_pwd_nums, lib_log_printf_t printf_func);

/**
 * @brief   tbl_lock_import_offline_pwd_reference_time_t0
 *
 * @param[in] time: time
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_import_offline_pwd_reference_time_t0(UINT32_T time);

/**
 * @brief   Function for verify input offline pwd token
 *
 * @param[in] key: Secret key used by algorithm
 * @param[in] key_len: The len of key
 * @param[in] cipher_pwd: The point of input keyval array
 * @param[in] cipher_pwd_len: The numbers of cipher_pwd
 * @param[in] timestamp: Dev current timestmp
 * @param[out] raw_pwd: The point of decrypt raw data
 * @param[out] raw_pwd_len: The length of raw data
 *
 * @return  verify result, details can be see the enum OFFLINE_PWD_VERIFY_ERR_CODE
 */
OFFLINE_PWD_VERIFY_ERR_CODE tbl_lock_verify_offline_pwd_token(UINT8_T *key, UINT8_T key_len, \
                    UINT8_T *cipher_pwd, UINT8_T cipher_pwd_len, \
                    UINT32_T timestamp, UINT8_T *raw_pwd, UINT8_T *raw_pwd_len);

/**
 * @brief   Function for general offline pwd record data
 *
 * @param[in] verify_result: see the enum of OFFLINE_PWD_VERIFY_ERR_CODE
 * @param[in] raw_pwd: The point of decrypt raw data
 * @param[in] raw_pwd_len: The length of raw data
 * @param[out] record_data: encrypt record data, the length of data is 16bytes
 *
 * @return  OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_offline_pwd_general_record_data(INT32_T verify_result, UINT8_T *raw_pwd, UINT8_T raw_pwd_len, UINT8_T *record_data);

/**
 * @brief Function for clear all offline pwd data in flash when the dev do reset factory operation
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_storage_offline_pwd_restore_factory_settings(VOID_T);


#ifdef __cplusplus
}
#endif

#endif /* __TBL_LOCK_OFFLINE_PWD_H__ */

