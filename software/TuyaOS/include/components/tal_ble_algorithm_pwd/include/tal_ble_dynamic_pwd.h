/**
 * @file tbl_lock_dynamic_pwd.h
 * @brief This is tbl_lock_dynamic_pwd file
 * @version 1.0
 * @date 2021-09-10
 *
 * @copyright Copyright 2021-2023 Tuya Inc. All Rights Reserved.
 *
 */

#ifndef __TBL_LOCK_DYNAMIC_PWD_H__
#define __TBL_LOCK_DYNAMIC_PWD_H__

#include "tuya_cloud_types.h"
#include "tuya_error_code.h"
#include "tbl_lib_log.h"

#ifdef __cplusplus
extern "C" {
#endif

/***********************************************************************
 ********************* constant ( macro and enum ) *********************
 **********************************************************************/
#define DYNAMIC_PWD_TOKEN_SIZE              ( 8 )         //!< dynamic password length
#define DYNAMIC_PWD_TIME_WINDOW             ( 5 * 60 )    //!< dynamic password verify valid time window

typedef enum {
    DYNAMIC_PWD_VERIFY_SUCCESS  = ( 0 ),
    DYNAMIC_PWD_ERR_PARAS       = ( -1 ),
    DYNAMIC_PWD_ERR_USED        = ( -2 ),
    DYNAMIC_PWD_ERR_TIMESEQ     = ( -3 ),
} DYNAMIC_PWD_VERIFY_RET;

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
 * @brief tbl_lock_dynamic_pwd_init
 *
 * @param[in] token_len: token_len
 * @param[in] window_period: window_period
 * @param[in] per_window_used_nums: per_window_used_nums
 * @param[in] printf_func: a custom log print function(please use tal_log_print), If log is not needed, you can pass NULL instead.
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_dynamic_pwd_init(UINT8_T token_len, UINT32_T window_period, UINT32_T per_window_used_nums, lib_log_printf_t printf_func);

/**
 * @brief tbl_lock_dynamic_pwd_verify_token
 *
 * @param[in] key: *key
 * @param[in] key_len: key_len
 * @param[in] pwd: *pwd
 * @param[in] pwd_len: pwd_len
 * @param[in] ts: timestamp
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
DYNAMIC_PWD_VERIFY_RET tbl_lock_dynamic_pwd_verify_token(UINT8_T *key, UINT32_T key_len, UINT8_T *pwd, UINT8_T pwd_len, UINT32_T ts);


#ifdef __cplusplus
}
#endif

#endif /* __TBL_LOCK_DYNAMIC_PWD_H__ */

