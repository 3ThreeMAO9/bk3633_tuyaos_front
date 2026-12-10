/**
 * @file tbl_lock_comm.h
 * @brief This is tbl_lock_comm file
 * @version 1.0
 * @date 2021-09-10
 *
 * @copyright Copyright 2021-2023 Tuya Inc. All Rights Reserved.
 *
 */

#ifndef __TBL_LOCK_COMM_H__
#define __TBL_LOCK_COMM_H__

#include "tuya_cloud_types.h"
#include "tuya_error_code.h"
#include "tal_utc.h"
#include "tbl_lock_comm_def.h"

#ifdef __cplusplus
extern "C" {
#endif

/***********************************************************************
 ********************* constant ( macro and enum ) *********************
 **********************************************************************/
//!< Diagnostic logs, also known as log sequence, are used for recording
// long-term system information (such as system details, exceptions, statistics, alerts, etc.).
#if (M2M_MATTER_OVER_THREAD_MODULE)
    #define tbl_lock_diagnostic_logs_info(...)      TBL_MATTER_DIAGNOSTIC_LOGS_INFO(__VA_ARGS__)
#else
    #define tbl_lock_diagnostic_logs_info(...)      //TAL_PR_INFO(__VA_ARGS__)
#endif

/***********************************************************************
 ********************* struct ******************************************
 **********************************************************************/
/*
 * Doorlock state with dp relationship mapping table
 */
typedef struct {
    ENUM_LOCK_STATE_TYPE state_type;

    UINT8_T     dp_id;
    UINT8_T     dp_tp;
    UINT16_T    dp_len;
} fixed_lock_state_with_dp_mapping_table_t;

/***********************************************************************
 ********************* variable ****************************************
 **********************************************************************/


/***********************************************************************
 ********************* function ****************************************
 **********************************************************************/
/**
 * @brief tbl_lock_unified_limit_ekeys_unusable_stu
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T tbl_lock_unified_limit_ekeys_unusable_stu(VOID_T);


/**
 * @brief tbl_lock_unified_release_ekeys_unusable_stu
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T tbl_lock_unified_release_ekeys_unusable_stu(VOID_T);

/**
 * @brief tbl_lock_get_local_time_with_dst
 *
 * @param[out] param: *p_local_time
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_get_local_time_with_dst(tal_utc_date_t *p_local_time);

/**
 * @brief tbl_lock_get_time_context
 *
 * @param[out] param: *p_time_ctx
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_get_time_context(time_context_t *p_time_ctx);

/**
 * @brief tbl_lock_common_init
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_common_init(VOID_T);

/**
 * @brief tbl_lock_repeat_unlock_permission_pending
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
BOOL_T tbl_lock_repeat_unlock_permission_pending(VOID_T);

/**
 * @brief tbl_lock_is_within_disturb_mode_timeslot
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
BOOL_T tbl_lock_is_within_disturb_mode_timeslot(VOID_T);

/**
 * @brief tbl_lock_ble_advertising_pending_start
 *
 * @param[in] adv_scenario: adv_scenario
 * @param[in] period: Advertising period (in unit of 1ms). 0 means that advertising continues
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_ble_advertising_pending_start(lock_adv_evt_t adv_evt, UINT32_T period);

/**
 * @brief tbl_lock_ble_sleep_adv_prepare
 *
 * @param[in] none: none
 *
 * @return TRUE if allow to sleep; FALSE to delay sleep (advertising is being started)
 */
BOOL_T tbl_lock_ble_sleep_adv_prepare(VOID_T);

/**
 * @brief tbl_lock_ble_advertising_stop
 *
 * @param[in] none: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_ble_advertising_stop(VOID_T);

/**
 * @brief tbl_lock_system_reboot_timer_reset
 *
 * @param[in] ticks: ticks
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_system_reboot_timer_reset(UINT32_T ticks);

/**
 * @brief tbl_lock_report_lock_status
 *
 * @param[in] lock_state_type: lock_state_type
 * @param[in] lock_state_status: lock_state_status
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_report_lock_status(ENUM_LOCK_STATE_TYPE lock_state_type, UINT32_T lock_state_status);

/**
 * @brief tbl_lock_auth_type_mapping_to_ekeys_type
 *
 * @param[in] auth_type: auth_type
 *
 * @return ENUM_OPEN_LOCK_EKEYS_TYPE
 */
ENUM_OPEN_LOCK_EKEYS_TYPE tbl_lock_auth_type_mapping_to_ekeys_type(ENUM_OPEN_LOCK_METHOD_TYPE auth_type);

/**
 * @brief tbl_lock_auth_success_open_doorlock_pending
 *
 * @param[in] auth_type: auth_type
 * @param[in] ekeys_sn: ekeys_sn
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_auth_success_open_doorlock_pending(ENUM_OPEN_LOCK_METHOD_TYPE auth_type, UINT16_T ekeys_sn);

/**
 * @brief tbl_lock_push_auth_record_policy
 *
 * @param[in] user_id: user_id
 * @param[in] auth_type: auth_type
 * @param[in] assist_data: assist_data
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_push_auth_record_policy(UINT8_T user_id, ENUM_OPEN_LOCK_METHOD_TYPE auth_type, UINT32_T assist_data);

/**
 * @brief tbl_lock_push_unlock_capture_photo
 *
 * @param[in] auth_type: auth_type
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_push_unlock_capture_photo(ENUM_OPEN_LOCK_METHOD_TYPE auth_type);

/**
 * @brief tbl_lock_doorbell_call_handler
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_doorbell_call_handler(VOID_T);

/**
 * @brief tbl_lock_hold_already_unlock_limit
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_hold_already_unlock_limit(VOID_T);

/**
 * @brief tbl_lock_release_already_unlock_limit
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_release_already_unlock_limit(VOID_T);

/**
 * @brief tuya_smartlock_operate_doorlock
 *
 * @param[in] ignore_battery_level: ignore_battery_level
 * @param[in] open_lock_mode: open_lock_mode
 * @param[in] auth_type: auth_type
 * @param[in] ekeys_sn: ekeys_sn
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
BOOL_T tuya_smartlock_operate_doorlock(BOOL_T ignore_battery_level, ENUM_OPEN_LOCK_MODE open_lock_mode, ENUM_OPEN_LOCK_METHOD_TYPE auth_type, UINT16_T ekeys_sn);

/**
 * @brief tbl_lock_close_lock_immediately
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_close_lock_immediately(VOID_T);

/**
 * @brief tbl_lock_anti_lock_mode_restricts_unlocking_pending
 *
 * @param[in] admin_stu: admin_stu
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
BOOL_T tbl_lock_anti_lock_mode_restricts_unlocking_pending(UINT8_T admin_stu);

/**
 * @brief tbl_lock_get_binding_status
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_trigger_synchronize_time(UINT32_T timestamp_s, INT16_T time_zone);

/**
 * @brief tbl_lock_get_binding_status
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
BOOL_T tbl_lock_get_binding_status(VOID_T);

/**
 * @brief tbl_lock_get_binding_status
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
BOOL_T tbl_lock_get_factory_status(VOID_T);

/**
 * @brief tbl_lock_local_reset_factory_admin_auth_err_handler
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_local_reset_factory_admin_auth_err_handler(VOID_T);

/**
 * @brief tbl_lock_trigger_enter_binding_network_status
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_trigger_enter_binding_network_status(VOID_T);

/**
 * @brief tbl_lock_trigger_enter_local_reset_factory_status
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_trigger_enter_local_reset_factory_status(VOID_T);

/**
 * @brief tbl_lock_send_local_reset_factory_event
 *
 * @param[in] clr_tuya_ble_sdk_data: clr_tuya_ble_sdk_data
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_send_local_reset_factory_event(VOID_T);

/**
 * @brief tbl_lock_send_reset_factory_failed_event
 *
 * @param[in] clr_tuya_ble_sdk_data: clr_tuya_ble_sdk_data
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_send_reset_factory_failed_event(VOID_T);

/**
 * @brief tbl_lock_already_unlock_pending_handler
 *
 * @param[in] ekey_type:
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_already_unlock_pending_handler(ENUM_OPEN_LOCK_EKEYS_TYPE ekey_type);

/**
 * @brief tbl_lock_factory_stu_auth_unlock_handler
 *
 * @param[in] clr_tuya_ble_sdk_data: clr_tuya_ble_sdk_data
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_factory_stu_auth_unlock_handler(VOID_T);

/**
 * @brief tbl_lock_del_factory_password
 *
 * @param[in] none:
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_del_factory_password(VOID_T);

/**
 * @brief tbl_lock_common_event_handler
 *
 * @param[in] *event: *event
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T tbl_lock_common_event_handler(smartlock_evt_param_t *event);


#ifdef __cplusplus
}
#endif

#endif /* __TBL_LOCK_COMM_H__ */

