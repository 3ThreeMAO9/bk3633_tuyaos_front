/**
 * @file tbl_blec_oprt_timeout_mgr.h
 * @brief This is tbl_blec_oprt_timeout_mgr file
 * @version 1.0
 * @date 2021-09-10
 *
 * @copyright Copyright 2021-2023 Tuya Inc. All Rights Reserved.
 *
 */

#ifndef __TBL_BLEC_OPRT_TIMEOUT_MGR_H__
#define __TBL_BLEC_OPRT_TIMEOUT_MGR_H__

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
typedef struct {
    UINT32_T scan_timeout_period;          //!< scan timeout
    UINT32_T gap_connect_timeout_period;   //!< gap connect timeout
    UINT32_T session_timeout_period;       //!< session communicate timeout
    UINT32_T pre_conn_timeout_period;      //!< pre-connection timeout
} blec_oprt_timeout_period_t;

/***********************************************************************
 ********************* variable ****************************************
 **********************************************************************/


/***********************************************************************
 ********************* function ****************************************
 **********************************************************************/

/**
 * @brief tbl_blec_oprt_scan_timeout_timer_reset
 *
 * @param[in] ticks: ticks
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_blec_oprt_scan_timeout_timer_reset(UINT32_T ticks);

/**
 * @brief tbl_blec_oprt_scan_timeout_timer_stop
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_blec_oprt_scan_timeout_timer_stop(VOID_T);

/**
 * @brief tbl_blec_oprt_gap_connect_timeout_timer_reset
 *
 * @param[in] ticks: ticks
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_blec_oprt_gap_connect_timeout_timer_reset(UINT32_T ticks);

/**
 * @brief tbl_blec_oprt_gap_connect_timeout_timer_stop
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_blec_oprt_gap_connect_timeout_timer_stop(VOID_T);

/**
 * @brief tbl_blec_oprt_session_timeout_timer_reset
 *
 * @param[in] conn_handle: conn_handle
 * @param[in] ticks: ticks
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_blec_oprt_session_timeout_timer_reset(UINT16_T conn_handle, UINT32_T ticks);

/**
 * @brief tbl_blec_oprt_session_timeout_timer_stop
 *
 * @param[in] conn_handle: conn_handle
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_blec_oprt_session_timeout_timer_stop(UINT16_T conn_handle);


#ifdef __cplusplus
}
#endif

#endif /* __TBL_BLEC_OPRT_TIMEOUT_MGR_H__ */

