/**
 * @file tbl_lock_button_sensor.h
 * @brief This is tbl_lock_button_sensor file
 * @version 1.0
 * @date 2021-09-10
 *
 * @copyright Copyright 2021-2023 Tuya Inc. All Rights Reserved.
 *
 */

#ifndef __TBL_LOCK_BUTTON_SENSOR_H__
#define __TBL_LOCK_BUTTON_SENSOR_H__

#include "tuya_cloud_types.h"
#include "tuya_error_code.h"
#include "tbl_lock_comm_def.h"
#include "tuya_smartlock_config.h"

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
 * @brief tbl_lock_button_sensor_event_handler
 *
 * @param[in] *event: *event
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T tbl_lock_button_sensor_event_handler(smartlock_evt_param_t *event);

/**
 * @brief tbl_lock_button_sensor_pwrup_check_state
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_button_sensor_pwrup_check_state(VOID_T);

/**
 * @brief tbl_smartlock_button_sensor_init
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_button_sensor_init(VOID_T);

/**
 * @brief tbl_bs_send_msg_to_application
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_bs_send_msg_to_application(bs_msg_t *msg);


#ifdef __cplusplus
}
#endif

#endif /* __TBL_LOCK_BUTTON_SENSOR_H__ */

