/**
 * @file tbl_lock_interactive.h
 * @brief This is tbl_lock_interactive file
 * @version 1.0
 * @date 2021-09-10
 *
 * @copyright Copyright 2021-2023 Tuya Inc. All Rights Reserved.
 *
 */

#ifndef __TBL_LOCK_INTERACTIVE_H__
#define __TBL_LOCK_INTERACTIVE_H__

#include "tuya_cloud_types.h"
#include "tuya_error_code.h"
#include "tuya_smartlock_config.h"
#include "tuya_smartlock_voice_def.h"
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
 * @brief interactive_normal_voice_playback
 *
 * @param[in] sound: sound
 * @param[in] pause_flg: pause_flg
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T interactive_alarm_voice_volume_setting_back(VOID_T);

/**
 * @brief interactive_normal_voice_playback
 *
 * @param[in] sound: sound
 * @param[in] pause_flg: pause_flg
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T interactive_normal_voice_playback(ENUM_AUDIO_PLAYBACK_SOUND_ORDER sound, UINT8_T pause_flg);

/**
 * @brief interactive_alarm_voice_with_disturb_limit_playback
 *
 * @param[in] sound: sound
 * @param[in] setback_ticks: setback_ticks
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T interactive_alarm_voice_with_disturb_limit_playback(ENUM_AUDIO_PLAYBACK_SOUND_ORDER sound, UINT32_T setback_ticks);

/**
 * @brief interactive_normal_voice_without_mute_limit_playback
 *
 * @param[in] sound: sound
 * @param[in] setback_ticks: setback_ticks
 * @param[in] pause_flg: pause_flg
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T interactive_normal_voice_without_mute_limit_playback(ENUM_AUDIO_PLAYBACK_SOUND_ORDER sound, UINT32_T setback_ticks, UINT8_T pause_flg);

/**
 * @brief interactive_alarm_voice_loop_playback
 *
 * @param[in] sound: sound
 * @param[in] total_time: total_time
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T interactive_alarm_voice_loop_playback(ENUM_AUDIO_PLAYBACK_SOUND_ORDER sound, UINT32_T total_time);

/**
 * @brief interactive_alarm_voice_loop_playback_stop
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T interactive_alarm_voice_loop_playback_stop(VOID_T);

/**
 * @brief interactive_normal_lighting_pending
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
BOOL_T interactive_normal_lighting_pending(VOID_T);

/**
 * @brief interactive_factory_mode_limit_ekeys_unusable
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T interactive_factory_mode_limit_ekeys_unusable(VOID_T);

/**
 * @brief interactive_ble_connect
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T interactive_ble_connect(VOID_T);

/**
 * @brief interactive_m2m_connect
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T interactive_m2m_connect(VOID_T);

/**
 * @brief interactive_binding_start
 *
 * @param[out] binging_timeout_period: binging_timeout_period
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T interactive_binding_start(UINT32_T binging_timeout_period);

/**
 * @brief interactive_app_binding_start
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T interactive_app_binding_start(VOID_T);

/**
 * @brief interactive_binding_success
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T interactive_binding_success(VOID_T);

/**
 * @brief interactive_binding_failed
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T interactive_binding_failed(VOID_T);

/**
 * @brief interactive_binding_stoped
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T interactive_binding_stoped(VOID_T);

/**
 * @brief interactive_already_binding
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T interactive_already_binding(VOID_T);

/**
 * @brief interactive_local_reset_factory_entering
 *
 * @param[in] param: reset_counts
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T interactive_local_reset_factory_entering(UINT8_T reset_counts);

/**
 * @brief interactive_local_reset_factory_start
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T interactive_local_reset_factory_start(VOID_T);

/**
 * @brief interactive_local_reset_factory_confirm
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T interactive_local_reset_factory_confirm(VOID_T);

/**
 * @brief interactive_reset_factory_success
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T interactive_reset_factory_success(VOID_T);

/**
 * @brief interactive_reset_factory_failed
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T interactive_reset_factory_failed(VOID_T);

/**
 * @brief interactive_user_auth_success
 *
 * @param[in] auth_type: auth_type
 * @param[in] pwd_sn: pwd_sn
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T interactive_user_auth_success(ENUM_OPEN_LOCK_METHOD_TYPE auth_type, UINT16_T pwd_sn);

/**
 * @brief interactive_user_auth_failed
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T interactive_user_auth_failed(VOID_T);

/**
 * @brief interactive_manual_open_lock_success
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T interactive_manual_open_lock_success(VOID_T);

/**
 * @brief interactive_manual_close_lock_success
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T interactive_manual_close_lock_success(VOID_T);

/**
 * @brief interactive_lock_has_already_opened
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T interactive_lock_has_already_opened(VOID_T);

/**
 * @brief interactive_lock_has_already_opened_extension
 *
 * @param[in] param: autolock_state
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T interactive_lock_has_already_opened_extension(BOOL_T autolock_state);

/**
 * @brief interactive_lock_has_already_closed
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T interactive_lock_has_already_closed(VOID_T);

/**
 * @brief interactive_low_power_warning_led
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T interactive_low_power_warning_led(VOID_T);

/**
 * @brief interactive_low_power_warning
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T interactive_low_power_warning(VOID_T);

/**
 * @brief interactive_empty_power_warning
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T interactive_empty_power_warning(VOID_T);

/**
 * @brief interactive_light_guard_mode_led
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T interactive_light_guard_mode_led(VOID_T);

/**
 * @brief interactive_guard_mode_opened
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T interactive_guard_mode_opened(VOID_T);

/**
 * @brief interactive_guard_mode_closed
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T interactive_guard_mode_closed(VOID_T);

/**
 * @brief interactive_alarm_guard_mode
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T interactive_alarm_guard_mode(VOID_T);

/**
 * @brief interactive_alarm_stop_guard_mode
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T interactive_alarm_stop_guard_mode(VOID_T);

/**
 * @brief interactive_turn_on_combine_auth_led
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T interactive_turn_on_combine_auth_led(VOID_T);

/**
 * @brief interactive_turn_off_combine_auth_led
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T interactive_turn_off_combine_auth_led(VOID_T);

/**
 * @brief interactive_combine_auth_opened
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T interactive_combine_auth_opened(VOID_T);

/**
 * @brief interactive_combine_auth_closed
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T interactive_combine_auth_closed(VOID_T);

/**
 * @brief interactive_warning_need_combine_auth
 *
 * @param[in] need_auth: need_auth
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T interactive_warning_need_combine_auth(ENUM_OPEN_LOCK_METHOD_TYPE need_auth);

/**
 * @brief interactive_warning_no_combine_auth_capable
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T interactive_warning_no_combine_auth_capable(VOID_T);

#if (configSUPPORT_CLOSE_AUTOMATIC_LOCK)

/**
 * @brief interactive_automatic_lock_opened
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T interactive_automatic_lock_opened(VOID_T);

/**
 * @brief interactive_automatic_lock_closed
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T interactive_automatic_lock_closed(VOID_T);

/**
 * @brief interactive_automatic_lock_start
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T interactive_automatic_lock_start(VOID_T);

/**
 * @brief interactive_automatic_lock_success
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T interactive_automatic_lock_success(VOID_T);

/**
 * @brief interactive_automatic_lock_failed
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T interactive_automatic_lock_failed(VOID_T);

/**
 * @brief interactive_keep_on_setting_lights_on
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T interactive_keep_on_setting_lights_on(VOID_T);

/**
 * @brief interactive_keep_on_setting_lights_off
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T interactive_keep_on_setting_lights_off(VOID_T);

#endif // (configSUPPORT_CLOSE_AUTOMATIC_LOCK)

#if (configSUPPORT_ELECT_ANTILOCK)

/**
 * @brief interactive_electronic_anti_lock_warning
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T interactive_electronic_anti_lock_warning(VOID_T);

/**
 * @brief interactive_electronic_anti_lock_opened
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T interactive_electronic_anti_lock_opened(VOID_T);

/**
 * @brief interactive_electronic_anti_lock_closed
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T interactive_electronic_anti_lock_closed(VOID_T);

#endif

#if (configSUPPORT_MECHANICAL_ANTILOCK)

/**
 * @brief interactive_mechanical_anti_lock_warning
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T interactive_mechanical_anti_lock_warning(VOID_T);

/**
 * @brief interactive_mechanical_anti_lock_opened
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T interactive_mechanical_anti_lock_opened(VOID_T);

/**
 * @brief interactive_mechanical_anti_lock_closed
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T interactive_mechanical_anti_lock_closed(VOID_T);

#endif

#if (configSUPPORT_STAY_ALARM)

/**
 * @brief interactive_stay_alarm_warning
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T interactive_stay_alarm_warning(VOID_T);

/**
 * @brief interactive_stop_stay_alarm_warning
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T interactive_stop_stay_alarm_warning(VOID_T);

#endif

/**
 * @brief loop_alarm_stu_clear_cb
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T loop_alarm_stu_clear_cb(VOID_T);

/**
 * @brief interactive_alarm_continue_retry_errs_locking
 *
 * @param[in] open_lock_type: open_lock_type
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T interactive_alarm_continue_retry_errs_locking(ENUM_OPEN_LOCK_EKEYS_TYPE open_lock_type);

/**
 * @brief interactive_alarm_stop_continue_retry_errs_locking
 *
 * @param[in] open_lock_type: open_lock_type
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T interactive_alarm_stop_continue_retry_errs_locking(VOID_T);

/**
 * @brief interactive_alarm_lock_motor_jammed
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T interactive_alarm_lock_motor_jammed(VOID_T);

/**
 * @brief interactive_alarm_upcoming_retry_errs_locking
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T interactive_alarm_upcoming_retry_errs_locking(VOID_T);

/**
 * @brief interactive_alarm_tamper_switch_broken
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T interactive_alarm_tamper_switch_broken(VOID_T);

/**
 * @brief interactive_alarm_stop_tamper_switch_broken
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T interactive_alarm_stop_tamper_switch_broken(VOID_T);

/**
 * @brief interactive_alarm_door_unclosed
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T interactive_alarm_door_unclosed(VOID_T);

/**
 * @brief interactive_alarm_stop_door_unclosed
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T interactive_alarm_stop_door_unclosed(VOID_T);

/**
 * @brief interactive_alarm_door_unlatch
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T interactive_alarm_door_unlatch(VOID_T);

/**
 * @brief interactive_alarm_stop_door_unlatch
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T interactive_alarm_stop_door_unlatch(VOID_T);

#if (configUSE_FP_MODULE || configUSE_BM_MODULE)

/**
 * @brief interactive_bm_enroll_start
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T interactive_bm_enroll_start(ENUM_BM_TYPE bm_type);

/**
 * @brief interactive_bm_capture_image_failed
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T interactive_bm_capture_image_failed(ENUM_BM_TYPE bm_type);

/**
 * @brief interactive_bm_capture_image_success
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T interactive_bm_capture_image_success(ENUM_BM_TYPE bm_type);

/**
 * @brief interactive_bm_enroll_success
 *
 * @param[in] ekeys_sn: ekeys_sn
 * @param[in] admin_pending: admin_pending
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T interactive_bm_enroll_success(ENUM_BM_TYPE bm_type, UINT16_T ekeys_sn, UINT8_T admin_pending);

/**
 * @brief interactive_bm_enroll_failed
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T interactive_bm_enroll_failed(ENUM_BM_TYPE bm_type);

/**
 * @brief interactive_bm_retry_prompt
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T interactive_bm_retry_prompt(ENUM_BM_TYPE bm_type);
#endif // (configUSE_BM_MODULE)

#if (configUSE_FP_MODULE)
/**
 * @brief interactive_fp_capture_image_warning_edge_entry
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T interactive_fp_capture_image_warning_edge_entry(VOID_T);
#endif

#if (configUSE_NFC_MODULE)

/**
 * @brief interactive_nfc_binding_start
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T interactive_nfc_binding_start(VOID_T);

/**
 * @brief interactive_nfc_binding_success
 *
 * @param[in] pwd_sn: pwd_sn
 * @param[in] admin_pending: admin_pending
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T interactive_nfc_binding_success(UINT8_T pwd_sn, UINT8_T admin_pending);

/**
 * @brief interactive_nfc_binding_failed
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T interactive_nfc_binding_failed(VOID_T);

/**
 * @brief interactive_nfc_repeat_binding_card
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T interactive_nfc_repeat_binding_card(VOID_T);

/**
 * @brief interactive_nfc_invalid_card
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T interactive_nfc_invalid_card(VOID_T);

#endif // (configUSE_NFC_MODULE)

#if (configUSE_PWD_MODULE)

/**
 * @brief interactive_touch_panel_cancel
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T interactive_touch_panel_cancel(VOID_T);

/**
 * @brief interactive_backlight_turn_on
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T interactive_backlight_turn_on(VOID_T);

/**
 * @brief interactive_backlight_turn_off
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T interactive_backlight_turn_off(VOID_T);

/**
 * @brief interactive_touch_panel_pressed
 *
 * @param[in] key: key
 * @param[in] blink_period: blink_period
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T interactive_touch_panel_pressed(UINT8_T key, UINT32_T blink_period);

/**
 * @brief interactive_touch_panel_pressed_length
 *
 * @param[in] key_len: key_len
 * @param[in] auto_sleep: auto_sleep
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T interactive_touch_panel_pressed_length(UINT8_T key_len, BOOL_T auto_sleep);

/**
 * @brief interactive_local_lock_setting_start
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T interactive_local_lock_setting_start(VOID_T);

/**
 * @brief interactive_please_input_func_code
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T interactive_please_input_func_code(VOID_T);

/**
 * @brief interactive_input_func_code_err
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T interactive_input_func_code_err(VOID_T);

/**
 * @brief interactive_setting_func_code_failed
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T interactive_setting_func_code_failed(VOID_T);

/**
 * @brief interactive_setting_func_code_success
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T interactive_setting_func_code_success(VOID_T);

/**
 * @brief interactive_local_add_pwd_start
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T interactive_local_add_pwd_start(VOID_T);

/**
 * @brief interactive_add_pwd_success
 *
 * @param[in] pwd_sn: pwd_sn
 * @param[in] admin_pending: admin_pending
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T interactive_add_pwd_success(UINT8_T pwd_sn, UINT8_T admin_pending);

/**
 * @brief interactive_add_pwd_failed
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T interactive_add_pwd_failed(VOID_T);

/**
 * @brief interactive_add_pwd_failed_repeat
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T interactive_add_pwd_failed_repeat(VOID_T);

/**
 * @brief interactive_two_pwds_inconsistent
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T interactive_two_pwds_inconsistent(VOID_T);

/**
 * @brief interactive_please_input_pwd_again
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T interactive_please_input_pwd_again(VOID_T);
#endif // (configUSE_PWD_MODULE)

#if (configUSE_PHONEKEY_MODULE)

/**
 * @brief interactive_add_phonekey_success
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T interactive_add_phonekey_success(UINT8_T pwd_sn, UINT8_T admin_pending);

/**
 * @brief interactive_add_phonekey_failed
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T interactive_add_phonekey_failed(VOID_T);
#endif

#if (configUSE_OFFLINE_PWD)
/**
 * @brief interactive_clr_offline_pwd_success
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T interactive_clr_offline_pwd_success(VOID_T);
#endif

/**
 * @brief interactive_setting_success
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T interactive_setting_success(VOID_T);

/**
 * @brief interactive_audio_debug_start
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T interactive_audio_debug_start(VOID_T);

/**
 * @brief interactive_doorbell_pressed
 *
 * @param[in] doorbell_sound: doorbell_sound
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T interactive_doorbell_pressed(UINT8_T doorbell_sound);

/**
 * @brief interactive_system_start
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T interactive_system_start(VOID_T);

/**
 * @brief interactive_exit_local_setting
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T interactive_exit_local_setting(VOID_T);

/**
 * @brief interactive_broadcase_current_menu_msg
 *
 * @param[in] sound: sound
 * @param[in] pause_flg: pause_flg
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T interactive_broadcase_current_menu_msg(ENUM_AUDIO_PLAYBACK_SOUND_ORDER sound, UINT8_T pause_flg);

/**
 * @brief interactive_broadcase_current_menu_item
 *
 * @param[in] index: index
 * @param[in] sound: sound
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T interactive_broadcase_current_menu_item(UINT8_T index, ENUM_AUDIO_PLAYBACK_SOUND_ORDER sound);

/**
 * @brief interactive_cant_del_unique_admin_user
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T interactive_cant_del_unique_admin_user(VOID_T);

/**
 * @brief interactive_
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T interactive_current_user_not_exist(VOID_T);

/**
 * @brief interactive_comn_delete_one_ekey_success
 *
 * @param[in] pwd_sn: pwd_sn
 * @param[in] ekeys_type: ekeys_type
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T interactive_comn_delete_one_ekey_success(UINT8_T pwd_sn, ENUM_OPEN_LOCK_EKEYS_TYPE ekeys_type);

/**
 * @brief tbl_lock_interactive_init
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
INT32_T tbl_lock_interactive_init(VOID_T);

/**
 * @brief interactive_setting_lock_direct
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T interactive_setting_lock_direct(UINT8_T direct);

/**
 * @brief interactive_broadcase_fw_version
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T interactive_broadcase_fw_version(VOID_T);

/**
 * @brief interactive_power_on_lowpower_warning
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T interactive_power_on_lowpower_warning(VOID_T);

#if (configUSE_BLE_MODULE && TUYA_M2M_SUPPORT_MATTER)
/**
 * @brief interactive_matter_binding_start
 *
 * @param[in] param: binging_timeout_period
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T interactive_matter_binding_start(UINT32_T binging_timeout_period);

/**
 * @brief interactive_matter_binding_success
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T interactive_matter_binding_success(VOID_T);

/**
 * @brief interactive_matter_binding_failed
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T interactive_matter_binding_failed(VOID_T);
#endif // (configUSE_BLE_MODULE && TUYA_M2M_SUPPORT_MATTER)

#if (TUYA_M2M_SUPPORT_MATTER)
/**
 * @brief interactive_matter_share_start
 *
 * @param[in] param: share_timeout_period, unit:ms
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T interactive_matter_share_start(UINT32_T share_timeout_period);

/**
 * @brief interactive_matter_share_success
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T interactive_matter_share_success(VOID_T);

/**
 * @brief interactive_matter_share_failed
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T interactive_matter_share_failed(VOID_T);
#endif

/**
 * @brief interactive_self_calibrate_result
 *
 * @param[in] param: result: 1-success 0-failed
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T interactive_self_calibrate_result(BOOL_T result);

/**
 * @brief interactive_add_ekeys_failed_common
 *
 * @param[in] param: ekey_type
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T interactive_add_ekeys_failed_common(ENUM_OPEN_LOCK_EKEYS_TYPE ekey_type);


#ifdef __cplusplus
}
#endif

#endif /* __TBL_LOCK_INTERACTIVE_H__ */

