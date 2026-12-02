/**
 * @file tbl_lock_main.h
 * @brief This is tbl_lock_main file
 * @version 1.0
 * @date 2021-09-10
 *
 * @copyright Copyright 2021-2023 Tuya Inc. All Rights Reserved.
 *
 */

#ifndef __TBL_LOCK_MAIN_H__
#define __TBL_LOCK_MAIN_H__

#include "tuya_cloud_types.h"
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
 * @brief tbl_lock_app_mgt_data_init
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_app_mgt_data_init(VOID_T);

/**
 * @brief tuya_smartlock_event_send
 *
 * @param[in] *comm_event: *comm_event
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
INT32_T tuya_smartlock_event_send(smartlock_evt_param_t *comm_event);

/**
 * @brief tuya_smartlock_event_send_with_data
 *
 * @param[in] *comm_event: *comm_event
 * @param[in] *p_data: *p_data
 * @param[in] data_len: data_len
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
INT32_T tuya_smartlock_event_send_with_data(smartlock_evt_param_t *comm_event, UINT8_T *p_data, UINT16_T data_len);

/**
 * @brief tbl_lock_ble_stack_ready_handler
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T tbl_lock_ble_stack_ready_handler(VOID_T);

/**
 * @brief tbl_lock_trace_run_state_timer_start
 *
 * @param[in] param: ticks
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_trace_run_state_timer_start(UINT32_T ticks);


#ifdef __cplusplus
}
#endif

#endif /* __TBL_LOCK_MAIN_H__ */

