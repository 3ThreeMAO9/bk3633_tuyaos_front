/**
 * @file tbl_lock_bm_iris.h
 * @brief This is tbl_lock_bm_iris file
 * @version 1.0
 * @date 2021-09-10
 *
 * @copyright Copyright 2021-2023 Tuya Inc. All Rights Reserved.
 *
 */

#ifndef __TBL_LOCK_BM_IRIS_H__
#define __TBL_LOCK_BM_IRIS_H__

#include "tuya_cloud_types.h"
#include "tuya_error_code.h"

#include "tbl_lock_comm_def.h"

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
 * @brief tbl_lock_iris_op_limit_hold
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_iris_op_limit_hold(VOID_T);

/**
 * @brief tbl_lock_iris_op_limit_release
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_iris_op_limit_release(VOID_T);

/**
 * @brief tbl_lock_iris_get_enroll_nbs
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
INT32_T tbl_lock_iris_get_enroll_nbs(VOID_T);

/**
 * @brief tbl_lock_iris_app_cmd_handler
 *
 * @param[in] *cmd_info: *cmd_info
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_iris_app_cmd_handler(bm_cmd_info_t *cmd_info);

/**
 * @brief tbl_lock_iris_enroll_start
 *
 * @param[in] malloc_pwdsn:
 * @param[in] add_timeout: unit:ms
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_iris_enroll_start(UINT16_T malloc_ekeys_sn, UINT32_T add_timeout);

/**
 * @brief tbl_lock_iris_enroll_broken
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_iris_enroll_broken(VOID_T);

/**
 * @brief tbl_lock_iris_init
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_iris_init(VOID_T);

/**
 * @brief tbl_lock_iris_event_handler
 *
 * @param[in] event: *event
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T tbl_lock_iris_event_handler(VOID_T *event);

/**
 * @brief tbl_lock_iris_local_add
 *
 * @param[in] param: admin_pending
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_iris_local_add(UINT8_T admin_pending, UINT32_T add_timeout);

/**
 * @brief tbl_iris_send_msg_to_application
 *
 * @param[in] param: palm_msg
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_iris_send_msg_to_application(bm_msg_t *palm_msg);


#ifdef __cplusplus
}
#endif

#endif /* __TBL_LOCK_BM_IRIS_H__ */

