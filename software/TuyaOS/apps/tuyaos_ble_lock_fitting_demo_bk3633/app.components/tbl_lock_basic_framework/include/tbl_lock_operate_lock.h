/**
 * @file tbl_lock_operate_lock.h
 * @brief This is tbl_lock_operate_lock file
 * @version 1.0
 * @date 2021-09-10
 *
 * @copyright Copyright 2021-2023 Tuya Inc. All Rights Reserved.
 *
 */

#ifndef __TBL_LOCK_OPERATE_LOCK_H__
#define __TBL_LOCK_OPERATE_LOCK_H__

#include "tuya_cloud_types.h"
#include "tuya_error_code.h"
#include "tbl_lock_comm_def.h"
#include "tbl_lock_dp_parse.h"

#ifdef __cplusplus
extern "C" {
#endif

/***********************************************************************
 ********************* constant ( macro and enum ) *********************
 **********************************************************************/
typedef enum {
    ROTATE_REVERSE = 0,
    ROTATE_FOWARD,
} ENUM_ROTATE_DIR;

/***********************************************************************
 ********************* struct ******************************************
 **********************************************************************/
#if (MOTOR_SUPPORT_JAMMED_DETECT)
typedef INT16_T (*MEASURE_CURRENT_CB)(VOID_T);

typedef struct {
    UINT32_T period;            //!< sample current period, unit: ms
    MEASURE_CURRENT_CB handler; //!< period timer is arrived, execute function
} measure_current_callback_t;
#endif

/***********************************************************************
 ********************* variable ****************************************
 **********************************************************************/


/***********************************************************************
 ********************* function ****************************************
 **********************************************************************/

#if (LATCH_TYPE_DEADBOLT)

/**
 * @brief tbl_lock_deadbolt_pwrup_check_state
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_deadbolt_pwrup_check_state(VOID_T);

/**
 * @brief tbl_lock_deadbolt_is_allowed_close_lock
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
BOOL_T tbl_lock_deadbolt_is_allowed_close_lock(VOID_T);

/**
 * @brief tbl_lock_deadbolt_is_allowed_open_lock
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
BOOL_T tbl_lock_deadbolt_is_allowed_open_lock(VOID_T);

/**
 * @brief tbl_lock_deadbolt_get_lock_state
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
EUNM_LOCK_STATE tbl_lock_deadbolt_get_lock_state(VOID_T);

/**
 * @brief tbl_lock_deadbolt_get_door_state
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
ENUM_DOOR_STU tbl_lock_deadbolt_get_door_state(VOID_T);

/**
 * @brief tbl_lock_deadbolt_electronic_ctrl_custom_func
 *
 * @param[in] param: on_off
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_deadbolt_electronic_ctrl_custom_func(BOOL_T on_off);

/**
 * @brief tbl_lock_deadbolt_normal_jammed_handler
 *
 * @param[in] param: is_open_jammed
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_deadbolt_normal_jammed_handler(BOOL_T is_open_jammed);

/**
 * @brief tbl_lock_deadbolt_self_calibrate_direct
 *
 * @param[in] param: on_off. 1-start 0-stop
 * @param[in] rotate_direct: 0-FOWARD 1-REVERSE
 * @param[in] rotate_timeout: unit: ms
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_deadbolt_self_calibrate_direct(BOOL_T on_off, UINT8_T rotate_direct, UINT32_T rotate_timeout);

/**
 * @brief tbl_lock_deadbolt_get_self_calibrate_state
 *
 * @param[in] param: none
 *
 * @return 1-self calibrate ing.
 */
BOOL_T tbl_lock_deadbolt_get_self_calibrate_state(VOID_T);

/**
 * @brief tbl_lock_deadbolt_self_calibrate_jammed_handler
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_deadbolt_self_calibrate_jammed_handler(VOID_T);

/**
 * @brief tbl_lock_deadbolt_self_calibrate_timeout_handler
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_deadbolt_self_calibrate_timeout_handler(VOID_T);

/**
 * @brief tbl_lock_deadbolt_is_need_manual_latchup
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
BOOL_T tbl_lock_deadbolt_is_need_manual_latchup(VOID_T);

/**
 * @brief tbl_lock_deadbolt_manual_latchup
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T tbl_lock_deadbolt_manual_latchup(VOID_T);

/**
 * @brief tbl_lock_deadbolt_manual_operate_handler
 *
 * @param[in] action: action
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T tbl_lock_deadbolt_manual_operate_handler(ENUM_MANUAL_OPERATE_LOCK_MODE action);

/**
 * @brief tbl_bs_send_msg_to_application
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_dbs_send_msg_to_application(dbs_msg_t *msg);

/**
 * @brief tbl_lock_deadbolt_sensor_event_handler
 *
 * @param[in] smartlock_evt_param_t: *event
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T tbl_lock_deadbolt_sensor_event_handler(smartlock_evt_param_t *event);

#endif

/**
 * @brief tbl_lock_motor_drv_param_update
 *
 * @param[in] *paras: *paras
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_motor_drv_param_update(motor_driving_paras_type *paras);

/**
 * @brief tbl_lock_lock_motor_reverse_immediately
 *
 * @param[in] *paras: *paras
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T tbl_lock_lock_motor_reverse_immediately(VOID_T);

/**
 * @brief tbl_lock_set_motor_auto_reverse_duration
 *
 * @param[in] ticks:
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_set_motor_auto_reverse_duration(UINT32_T ticks);

/**
 * @brief tbl_lock_motor_control_custom
 *
 * @param[in] direct: direct
 * @param[in] duration: duration
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_motor_control_custom(BOOL_T direct, UINT32_T duration);

/**
 * @brief tbl_lock_lock_motor_control
 *
 * @param[in] control_mode: control_mode
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_lock_motor_control(ENUM_OPEN_LOCK_MODE control_mode);

/**
 * @brief tbl_lock_custom_open_lock_with_close
 *
 * @param[in] control_mode: control_mode
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_custom_open_lock_with_close(UINT32_T autolock_duration);

/**
 * @brief tbl_lock_brake_lock_immediately
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_brake_lock_immediately(VOID_T);

/**
 * @brief tbl_lock_sleep_lock_immediately
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_sleep_lock_immediately(VOID_T);

/**
 * @brief tbl_lock_jammed_protect_immediately
 *
 * @param[in] param: is_self_calibrate_mode
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_jammed_protect_immediately(BOOL_T is_self_calibrate_mode);

/**
 * @brief tbl_lock_motor_return_original_state
 *
 * @param[in] direct_open: direct_open
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_motor_return_original_state(BOOL_T direct_open);

/**
 * @brief tbl_lock_operate_lock_create_related_timer
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_operate_lock_create_related_timer(VOID_T);

/**
 * @brief tbl_lock_operate_lock_event_handler
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T tbl_lock_operate_lock_event_handler(smartlock_evt_param_t *event);

#if (SUPPORT_ADJUST_MOTOR_SPEED_BY_VBAT)
/**
 * @brief tbl_lock_adjust_motor_speed
 *
 * @param[in] battery_percent: battery_percent
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_adjust_motor_speed(UINT8_T battery_percent);
#endif

#if (MOTOR_SUPPORT_JAMMED_DETECT)
/**
 * @brief tbl_lock_motor_measure_current_func_register
 *
 * @param[in] measure_current_callback_t:
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_motor_measure_current_func_register(measure_current_callback_t *cb);
#endif


#ifdef __cplusplus
}
#endif

#endif /* __TBL_LOCK_OPERATE_LOCK_H__ */

