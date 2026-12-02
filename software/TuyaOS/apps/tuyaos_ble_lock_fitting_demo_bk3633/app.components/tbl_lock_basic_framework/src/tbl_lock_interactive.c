/**
 * @file tbl_lock_interactive.c
 * @brief This is tbl_lock_interactive file
 * @version 1.0
 * @date 2021-09-10
 *
 * @copyright Copyright 2021-2023 Tuya Inc. All Rights Reserved.
 *
 */

#include "tbl_lock_include.h"
#include "tdl_lock_port.h"
#include "tbl_lock_vbat.h"

/***********************************************************************
 ********************* constant ( macro and enum ) *********************
 **********************************************************************/
#define FOREVRE_LOOPS                                   ( 0xFFFFFFFF )
#define tbl_lock_interactive_log_info(...)              tbl_lock_log_info("[weak]" __VA_ARGS__)

/***********************************************************************
 ********************* struct ******************************************
 **********************************************************************/


/***********************************************************************
 ********************* variable ****************************************
 **********************************************************************/
#if (configUSE_VOICE_MODULE)
STATIC UINT32_T voice_set_back_pre_ticks = 0;
STATIC UINT8_T voice_set_high_stu = FALSE;

#endif

/***********************************************************************
 ********************* function ****************************************
 **********************************************************************/
#if (configUSE_VOICE_MODULE)
STATIC VOID_T voice_volume_temporary_setting_high(UINT32_T setback_ticks)
{
    tbl_lock_log_info("voice set high period->[%u], now_period->[%u]", setback_ticks, voice_set_back_pre_ticks);

    if (!voice_set_high_stu) {
        tdl_voice_ops.setting_volume(HIGH_VOLUME);
    }

    voice_set_high_stu = TRUE;
    if (setback_ticks == FOREVRE_LOOPS) {
        voice_set_back_pre_ticks = FOREVRE_LOOPS;
        tbl_lock_voice_set_back_track_timeout_timer_stop();
    } else if (setback_ticks >= voice_set_back_pre_ticks) {
        voice_set_back_pre_ticks = setback_ticks;
        tbl_lock_voice_set_back_track_timeout_timer_reset(setback_ticks);
    }
}

VOID_T interactive_alarm_voice_volume_setting_back(VOID_T)
{
    if (voice_set_back_pre_ticks == FOREVRE_LOOPS) {
        return;
    }

    tbl_lock_voice_set_back_track_timeout_timer_stop();

    voice_set_high_stu = FALSE;
    voice_set_back_pre_ticks = 0;
    tdl_voice_ops.setting_volume(tysl_app_mgt_data.audio_volume);

    tbl_lock_log_info("voice set back->[%d]", tysl_app_mgt_data.audio_volume);
}

VOID_T interactive_alarm_voice_with_disturb_limit_playback(ENUM_AUDIO_PLAYBACK_SOUND_ORDER sound, UINT32_T setback_ticks)
{
    if (tbl_lock_is_within_disturb_mode_timeslot() != FALSE) {
        return;
    }

    if (tysl_app_mgt_data.audio_volume != HIGH_VOLUME) {
        voice_volume_temporary_setting_high(setback_ticks);
    }

    tdl_voice_ops.playback_sound(sound, 1);
}

VOID_T interactive_normal_voice_without_mute_limit_playback(ENUM_AUDIO_PLAYBACK_SOUND_ORDER sound, UINT32_T setback_ticks, UINT8_T pause_flg)
{
    if (tbl_lock_is_within_disturb_mode_timeslot()) {
        return;
#if (VBAT_EMPTYPOWER_DISABLE_INTERACTIVE)
    } else if (tbl_lock_get_vbat_volt_stu() == VBAT_VOLT_EMPTY) {
        return;
#endif
    }

    if (tysl_app_mgt_data.audio_volume != HIGH_VOLUME) {
        voice_volume_temporary_setting_high(setback_ticks);
    }

    tdl_voice_ops.playback_sound(sound, pause_flg);
}

VOID_T interactive_normal_voice_playback(ENUM_AUDIO_PLAYBACK_SOUND_ORDER sound, UINT8_T pause_flg)
{
    if (tysl_app_mgt_data.audio_volume == MUTE_VOLUME) {
        global_err_log_info("audio volume mute!!!");
        return;
#if (VBAT_EMPTYPOWER_DISABLE_INTERACTIVE)
    } else if (tbl_lock_get_vbat_volt_stu() == VBAT_VOLT_EMPTY) {
        global_err_log_info("vbat volt empty!!!");
        return;
#endif
    } else if (tbl_lock_is_within_disturb_mode_timeslot() != FALSE) {
        global_err_log_info("disturb mode timeselot!!!");
        return;
    }

    tdl_voice_ops.playback_sound(sound, pause_flg);
}

VOID_T interactive_alarm_voice_loop_playback(ENUM_AUDIO_PLAYBACK_SOUND_ORDER sound, UINT32_T total_time)
{
    voice_volume_temporary_setting_high(total_time);

    tdl_voice_ops.chip_loop_playback_sound(sound, 1000);
    tbl_lock_voice_loop_playback_timer_reset(total_time);
}

VOID_T interactive_alarm_voice_loop_playback_stop(VOID_T)
{
    interactive_alarm_voice_volume_setting_back();
    tbl_lock_voice_loop_playback_timer_stop();
    tdl_voice_ops.chip_loop_playback_sound_stop();
    tbl_lock_log_info("voice logic loop playback stop");

    loop_alarm_stu_clear_cb();

}

VOID_T voice_loop_timerout_handler(VOID_T)
{
    tdl_voice_ops.chip_loop_playback_sound_stop();
    loop_alarm_stu_clear_cb();
}

#else

VOID_T interactive_alarm_voice_with_disturb_limit_playback(ENUM_AUDIO_PLAYBACK_SOUND_ORDER sound, UINT32_T setback_ticks)
{
    tbl_lock_log_info("voice module is not enble");
}

VOID_T interactive_normal_voice_without_mute_limit_playback(ENUM_AUDIO_PLAYBACK_SOUND_ORDER sound, UINT32_T setback_ticks, UINT8_T pause_flg)
{
    tbl_lock_log_info("voice module is not enble");
}

VOID_T interactive_normal_voice_playback(ENUM_AUDIO_PLAYBACK_SOUND_ORDER sound, UINT8_T pause_flg)
{
    tbl_lock_log_info("voice module is not enble");
}

VOID_T interactive_alarm_voice_loop_playback(ENUM_AUDIO_PLAYBACK_SOUND_ORDER sound, UINT32_T total_time)
{
    tbl_lock_log_info("voice module is not enble");
}

VOID_T interactive_alarm_voice_loop_playback_stop(VOID_T)
{
    tbl_lock_log_info("voice module is not enble");
}

#endif

BOOL_T interactive_normal_lighting_pending(VOID_T)
{
#if (VBAT_EMPTYPOWER_DISABLE_INTERACTIVE)
    return (tbl_lock_get_vbat_volt_stu() == VBAT_VOLT_EMPTY) ? (FALSE) : (TRUE);
#else
    return TRUE;
#endif
}

TUYA_WEAK_ATTRIBUTE VOID_T interactive_factory_mode_limit_ekeys_unusable(VOID_T)
{
    // 【交互 - 出厂模式限时电子钥匙不能使用】
    // tbl_lock_interactive_log_info("%s", __func__);
}

TUYA_WEAK_ATTRIBUTE VOID_T interactive_binding_start(UINT32_T binging_timeout_period)
{
// 【配网开始】
    tbl_lock_interactive_log_info("%s", __func__);
}

TUYA_WEAK_ATTRIBUTE VOID_T interactive_app_binding_start(VOID_T)
{
// 【APP开始配网】
    tbl_lock_interactive_log_info("%s", __func__);
}

TUYA_WEAK_ATTRIBUTE VOID_T interactive_binding_success(VOID_T)
{
// 【配网成功】
    tbl_lock_interactive_log_info("%s", __func__);
}

TUYA_WEAK_ATTRIBUTE VOID_T interactive_binding_failed(VOID_T)
{
// 【配网失败】
    tbl_lock_interactive_log_info("%s", __func__);
}

TUYA_WEAK_ATTRIBUTE VOID_T interactive_binding_stoped(VOID_T)
{
// 【配网失败】
    tbl_lock_interactive_log_info("%s", __func__);
}

TUYA_WEAK_ATTRIBUTE VOID_T interactive_already_binding(VOID_T)
{
// 【已配网】
    tbl_lock_interactive_log_info("%s", __func__);
}

TUYA_WEAK_ATTRIBUTE VOID_T interactive_local_reset_factory_start(VOID_T)
{
// 【进入重置模式】
    tbl_lock_interactive_log_info("%s", __func__);
}

TUYA_WEAK_ATTRIBUTE VOID_T interactive_local_reset_factory_entering(UINT8_T reset_counts)
{
// 【进入重置模式的中间状态提示】
    tbl_lock_interactive_log_info("%s", __func__);
}

TUYA_WEAK_ATTRIBUTE VOID_T interactive_local_reset_factory_confirm(VOID_T)
{
// 【进入重置模式, 按确认键确认】
    tbl_lock_interactive_log_info("%s", __func__);
}

TUYA_WEAK_ATTRIBUTE VOID_T interactive_reset_factory_success(VOID_T)
{
// 【重置成功】
    tbl_lock_interactive_log_info("%s", __func__);
}

TUYA_WEAK_ATTRIBUTE VOID_T interactive_reset_factory_failed(VOID_T)
{
// 【重置失败】
    tbl_lock_interactive_log_info("%s", __func__);
}

TUYA_WEAK_ATTRIBUTE VOID_T interactive_user_auth_success(ENUM_OPEN_LOCK_METHOD_TYPE auth_type, UINT16_T pwd_sn)
{
// 【用户验证成功】
    tbl_lock_interactive_log_info("%s", __func__);
}

TUYA_WEAK_ATTRIBUTE VOID_T interactive_user_auth_failed(VOID_T)
{
// 【用户验证失败】
    tbl_lock_interactive_log_info("%s", __func__);
}

TUYA_WEAK_ATTRIBUTE VOID_T interactive_manual_open_lock_success(VOID_T)
{
// 【手动开锁成功】
    tbl_lock_interactive_log_info("%s", __func__);
}

TUYA_WEAK_ATTRIBUTE VOID_T interactive_manual_close_lock_success(VOID_T)
{
// 【手动关锁成功】
    tbl_lock_interactive_log_info("%s", __func__);
}

TUYA_WEAK_ATTRIBUTE VOID_T interactive_lock_has_already_opened(VOID_T)
{
// 【锁已经被打开了，拒绝再次开门】
    tbl_lock_interactive_log_info("%s", __func__);
}

TUYA_WEAK_ATTRIBUTE VOID_T interactive_lock_has_already_opened_extension(BOOL_T autolock_state)
{
// 【锁已经被打开了，拒绝再次开门，支持入参当前的自动落锁状态】
}

TUYA_WEAK_ATTRIBUTE VOID_T interactive_lock_has_already_closed(VOID_T)
{
// 【锁已经被关闭了，拒绝再次关门】
    tbl_lock_interactive_log_info("%s", __func__);
}

TUYA_WEAK_ATTRIBUTE VOID_T interactive_low_power_warning(VOID_T)
{
// 【低电告警提示】
    tbl_lock_interactive_log_info("%s", __func__);
}

TUYA_WEAK_ATTRIBUTE VOID_T interactive_empty_power_warning(VOID_T)
{
// 【电量耗尽告警提示】
    tbl_lock_interactive_log_info("%s", __func__);
}

TUYA_WEAK_ATTRIBUTE VOID_T interactive_setting_success(VOID_T)
{
// 【交互 - 设置成功】
    tbl_lock_interactive_log_info("%s", __func__);
}

TUYA_WEAK_ATTRIBUTE VOID_T interactive_low_power_warning_led(VOID_T)
{
// 【交互 - 低电指示灯提醒, 适用于设备唤醒时点亮低电指示灯】
    tbl_lock_interactive_log_info("%s", __func__);
}

TUYA_WEAK_ATTRIBUTE VOID_T interactive_light_guard_mode_led(VOID_T)
{
// 【交互 - 布防模式指示】
    tbl_lock_interactive_log_info("%s", __func__);
}

#if (configSUPPORT_GUARD_MODE)

TUYA_WEAK_ATTRIBUTE VOID_T interactive_guard_mode_opened(VOID_T)
{
// 【交互 - 布防模式开启】
    tbl_lock_interactive_log_info("%s", __func__);
}

TUYA_WEAK_ATTRIBUTE VOID_T interactive_guard_mode_closed(VOID_T)
{
// 【交互 - 布防模式关闭】
    tbl_lock_interactive_log_info("%s", __func__);
}

TUYA_WEAK_ATTRIBUTE VOID_T interactive_alarm_guard_mode(VOID_T)
{
// 【交互 - 触发布防报警】
// 【声 - 报警提示音】
    tbl_lock_interactive_log_info("%s", __func__);
}

TUYA_WEAK_ATTRIBUTE VOID_T interactive_alarm_stop_guard_mode(VOID_T)
{
// 【交互 - 关闭触发布防报警】
// 【声 - 关闭报警提示音】
    tbl_lock_interactive_log_info("%s", __func__);
}

#endif

#if (configCOMBINE_AUTH_ENABLE)

TUYA_WEAK_ATTRIBUTE VOID_T interactive_turn_on_combine_auth_led(VOID_T)
{
// 【交互 - 双重验证指示灯打开】
    tbl_lock_interactive_log_info("%s", __func__);
}

TUYA_WEAK_ATTRIBUTE VOID_T interactive_turn_off_combine_auth_led(VOID_T)
{
// 【交互 - 双重验证指示灯关闭】
    tbl_lock_interactive_log_info("%s", __func__);
}

TUYA_WEAK_ATTRIBUTE VOID_T interactive_combine_auth_opened(VOID_T)
{
// 【交互 - 双重验证模式开启】
    tbl_lock_interactive_log_info("%s", __func__);
}

TUYA_WEAK_ATTRIBUTE VOID_T interactive_combine_auth_closed(VOID_T)
{
// 【交互 - 双重验证模式关闭】
    tbl_lock_interactive_log_info("%s", __func__);
}

TUYA_WEAK_ATTRIBUTE VOID_T interactive_warning_need_combine_auth(ENUM_OPEN_LOCK_METHOD_TYPE need_auth)
{
// 【交互 - 需双重验证提醒】
    tbl_lock_interactive_log_info("%s", __func__);
}

TUYA_WEAK_ATTRIBUTE VOID_T interactive_warning_no_combine_auth_capable(VOID_T)
{
// 【交互 - 无双重验证能力提醒】
    tbl_lock_interactive_log_info("%s", __func__);
}

#endif // (configCOMBINE_AUTH_ENABLE)

#if (configSUPPORT_CLOSE_AUTOMATIC_LOCK)

TUYA_WEAK_ATTRIBUTE VOID_T interactive_automatic_lock_opened(VOID_T)
{
// 【交互 - 自动上锁功能开启】
    tbl_lock_interactive_log_info("%s", __func__);
}

TUYA_WEAK_ATTRIBUTE VOID_T interactive_automatic_lock_closed(VOID_T)
{
// 【交互 - 自动上锁功能关闭】
    tbl_lock_interactive_log_info("%s", __func__);
}

TUYA_WEAK_ATTRIBUTE VOID_T interactive_automatic_lock_start(VOID_T)
{
// 【交互 - 自动上锁开始】
    tbl_lock_interactive_log_info("%s", __func__);
}

TUYA_WEAK_ATTRIBUTE VOID_T interactive_automatic_lock_success(VOID_T)
{
// 【交互 - 自动上锁成功】
    tbl_lock_interactive_log_info("%s", __func__);
}

TUYA_WEAK_ATTRIBUTE VOID_T interactive_automatic_lock_failed(VOID_T)
{
// 【交互 - 自动上锁失败】
    tbl_lock_interactive_log_info("%s", __func__);
}

#endif // (configSUPPORT_CLOSE_AUTOMATIC_LOCK)

TUYA_WEAK_ATTRIBUTE VOID_T loop_alarm_stu_clear_cb(VOID_T)
{
// 报警+告警类
    tbl_lock_interactive_log_info("%s", __func__);
}

TUYA_WEAK_ATTRIBUTE VOID_T interactive_alarm_continue_retry_errs_locking(ENUM_OPEN_LOCK_EKEYS_TYPE open_lock_type)
{
// 【交互 - 试错锁定】
    tbl_lock_interactive_log_info("%s", __func__);
}

TUYA_WEAK_ATTRIBUTE VOID_T interactive_alarm_upcoming_retry_errs_locking(VOID_T)
{
// 【交互 - 试错告警】
    tbl_lock_interactive_log_info("%s", __func__);
}

TUYA_WEAK_ATTRIBUTE VOID_T interactive_alarm_stop_continue_retry_errs_locking(VOID_T)
{
// 【交互 - 停止试错锁定告警】
    tbl_lock_interactive_log_info("%s", __func__);
}

TUYA_WEAK_ATTRIBUTE VOID_T interactive_alarm_tamper_switch_broken(VOID_T)
{
// 【交互 -防撬报警】
// 【声 - 报警提示音】
    tbl_lock_interactive_log_info("%s", __func__);
}

TUYA_WEAK_ATTRIBUTE VOID_T interactive_alarm_lock_motor_jammed(VOID_T)
{
// 【交互 - 锁具操作卡死或开关锁未到位】
    tbl_lock_interactive_log_info("%s", __func__);
}

TUYA_WEAK_ATTRIBUTE VOID_T interactive_alarm_stop_tamper_switch_broken(VOID_T)
{
// 【交互 -关闭防撬报警】
// 【声 - 关闭报警提示音】
    tbl_lock_interactive_log_info("%s", __func__);
}

TUYA_WEAK_ATTRIBUTE VOID_T interactive_audio_debug_start(VOID_T)
{
// 【声 - 1khz的音频声音，用于功放放大倍数调试】
    tbl_lock_interactive_log_info("%s", __func__);
}

TUYA_WEAK_ATTRIBUTE VOID_T interactive_alarm_door_unclosed(VOID_T)
{
// 【交互 -门未关报警】
    tbl_lock_interactive_log_info("%s", __func__);
}

TUYA_WEAK_ATTRIBUTE VOID_T interactive_alarm_stop_door_unclosed(VOID_T)
{
// 【交互 -停止门未关报警】
    tbl_lock_interactive_log_info("%s", __func__);
}

TUYA_WEAK_ATTRIBUTE VOID_T interactive_alarm_door_unlatch(VOID_T)
{
// 【交互 -门虚掩报警】
    tbl_lock_interactive_log_info("%s", __func__);
}

TUYA_WEAK_ATTRIBUTE VOID_T interactive_alarm_stop_door_unlatch(VOID_T)
{
// 【交互 -停止门虚掩报警】
    tbl_lock_interactive_log_info("%s", __func__);
}

#if (configUSE_FP_MODULE || configUSE_BM_MODULE)
TUYA_WEAK_ATTRIBUTE VOID_T interactive_bm_enroll_start(ENUM_BM_TYPE bm_type)
{
// 【交互-指纹录入开始】
    tbl_lock_interactive_log_info("%s", __func__);
}

TUYA_WEAK_ATTRIBUTE VOID_T interactive_bm_capture_image_failed(ENUM_BM_TYPE bm_type)
{
// 【交互-指纹录入采集图像失败】
    tbl_lock_interactive_log_info("%s", __func__);
}

TUYA_WEAK_ATTRIBUTE VOID_T interactive_bm_capture_image_success(ENUM_BM_TYPE bm_type)
{
// 【交互-指纹录入采集图像成功】
    tbl_lock_interactive_log_info("%s", __func__);
}

TUYA_WEAK_ATTRIBUTE VOID_T interactive_bm_enroll_success(ENUM_BM_TYPE bm_type, UINT16_T ekeys_sn, UINT8_T admin_pending)
{
// 【交互-指纹录入成功】
    tbl_lock_interactive_log_info("%s", __func__);
}

TUYA_WEAK_ATTRIBUTE VOID_T interactive_bm_enroll_failed(ENUM_BM_TYPE bm_type)
{
// 【交互-指纹录入失败】
    tbl_lock_interactive_log_info("%s", __func__);
}

TUYA_WEAK_ATTRIBUTE VOID_T interactive_bm_retry_prompt(ENUM_BM_TYPE bm_type)
{
//  【交互-如人脸请正视摄像头， 如掌静脉请正确方式手掌】
    tbl_lock_interactive_log_info("%s", __func__);
}
#endif // (configUSE_BM_MODULE)

#if (configUSE_FP_MODULE)
TUYA_WEAK_ATTRIBUTE VOID_T interactive_fp_capture_image_warning_edge_entry(VOID_T)
{
// 【交互-指纹录入 录入边缘区域提醒】
    tbl_lock_interactive_log_info("%s", __func__);
}
#endif // (configUSE_FP_MODULE)

#if (configUSE_PWD_MODULE)

TUYA_WEAK_ATTRIBUTE VOID_T interactive_backlight_turn_on(VOID_T)
{
// 【交互-点亮键盘背光】
    tbl_lock_interactive_log_info("%s", __func__);
}

TUYA_WEAK_ATTRIBUTE VOID_T interactive_backlight_turn_off(VOID_T)
{
// 【交互-熄灭键盘背光】
    tbl_lock_interactive_log_info("%s", __func__);
}

TUYA_WEAK_ATTRIBUTE VOID_T interactive_backlight_turn_random_clearing_code(UINT8_T digit, UINT8_T *gen_clr_code)
{
// 【交互 -清空码提示灯】
    tbl_lock_interactive_log_info("%s", __func__);
}

TUYA_WEAK_ATTRIBUTE VOID_T interactive_backlight_ctrl_independent(UINT8_T key /*key_val*/, UINT8_T stu)
{
// 【交互 -清空码提示灯】
    tbl_lock_interactive_log_info("%s", __func__);
}

TUYA_WEAK_ATTRIBUTE VOID_T interactive_touch_panel_pressed(UINT8_T key, UINT32_T blink_period)
{
// 【交互-触摸按键按下 独立背光熄灭后亮起】
    tbl_lock_interactive_log_info("%s", __func__);
}

TUYA_WEAK_ATTRIBUTE VOID_T interactive_touch_panel_cancel(VOID_T)
{
// 【交互-快捷关闭触摸键盘】
    tbl_lock_interactive_log_info("%s", __func__);
}

TUYA_WEAK_ATTRIBUTE VOID_T interactive_please_input_func_code(VOID_T)
{
// 【请输入-功能设置码】
    tbl_lock_interactive_log_info("%s", __func__);
}

TUYA_WEAK_ATTRIBUTE VOID_T interactive_input_func_code_err(VOID_T)
{
// 【功能输入错误/不支持】
    tbl_lock_interactive_log_info("%s", __func__);
}

TUYA_WEAK_ATTRIBUTE VOID_T interactive_setting_func_code_failed(VOID_T)
{
// 【功能设置码, 设置失败】
    tbl_lock_interactive_log_info("%s", __func__);
}

TUYA_WEAK_ATTRIBUTE VOID_T interactive_setting_func_code_success(VOID_T)
{
// 【功能设置码, 设置成功】
    tbl_lock_interactive_log_info("%s", __func__);
}

TUYA_WEAK_ATTRIBUTE VOID_T interactive_local_add_pwd_start(VOID_T)
{
// 【开始录入密码】
    tbl_lock_interactive_log_info("%s", __func__);
}

TUYA_WEAK_ATTRIBUTE VOID_T interactive_add_pwd_success(UINT8_T pwd_sn, UINT8_T admin_pending)
{
// 【录入密码成功】
    tbl_lock_interactive_log_info("%s", __func__);
}

TUYA_WEAK_ATTRIBUTE VOID_T interactive_add_pwd_failed(VOID_T)
{
// 【录入密码失败】
    tbl_lock_interactive_log_info("%s", __func__);
}

TUYA_WEAK_ATTRIBUTE VOID_T interactive_add_pwd_failed_repeat(VOID_T)
{
// 【录入密码重复】
    tbl_lock_interactive_log_info("%s", __func__);
}
#endif // (configUSE_PWD_MODULE)

#if (configUSE_OFFLINE_PWD)
TUYA_WEAK_ATTRIBUTE VOID_T interactive_clr_offline_pwd_success(VOID_T)
{
// 【交互- 清除离线密码成功】
    tbl_lock_interactive_log_info("%s", __func__);
}
#endif

#if (configUSE_PHONEKEY_MODULE)
TUYA_WEAK_ATTRIBUTE VOID_T interactive_add_phonekey_success(UINT8_T pwd_sn, UINT8_T admin_pending)
{
// [交互-Phone key添加成功]
    tbl_lock_interactive_log_info("%s", __func__);
}

TUYA_WEAK_ATTRIBUTE VOID_T interactive_add_phonekey_failed(VOID_T)
{
// [交互-Phone key添加失败]
    tbl_lock_interactive_log_info("%s", __func__);
}
#endif

TUYA_WEAK_ATTRIBUTE VOID_T interactive_local_lock_setting_start(VOID_T)
{
// 【请验证管理员密码】
    tbl_lock_interactive_log_info("%s", __func__);
}

#if (configUSE_NFC_MODULE)

TUYA_WEAK_ATTRIBUTE VOID_T interactive_nfc_binding_start(VOID_T)
{
// 【门卡绑定开启】
    tbl_lock_interactive_log_info("%s", __func__);
}

TUYA_WEAK_ATTRIBUTE VOID_T interactive_nfc_binding_success(UINT8_T pwd_sn, UINT8_T admin_pending)
{
// 【门卡绑定成功】
    tbl_lock_interactive_log_info("%s", __func__);
}

TUYA_WEAK_ATTRIBUTE VOID_T interactive_nfc_binding_failed(VOID_T)
{
// 【门卡绑定失败】
    tbl_lock_interactive_log_info("%s", __func__);
}

TUYA_WEAK_ATTRIBUTE VOID_T interactive_nfc_repeat_binding_card(VOID_T)
{
// 【门卡重复绑定】
    tbl_lock_interactive_log_info("%s", __func__);
}

TUYA_WEAK_ATTRIBUTE VOID_T interactive_nfc_invalid_card(VOID_T)
{
// 【门卡无效】
    tbl_lock_interactive_log_info("%s", __func__);
}

#endif // (configUSE_NFC_MODULE)

TUYA_WEAK_ATTRIBUTE VOID_T interactive_touch_panel_pressed_length(UINT8_T key_len, BOOL_T auto_sleep)
{
// 【交互-触摸按键按下 显示屏显示输入密码的操作 】
    tbl_lock_interactive_log_info("%s", __func__);
}

TUYA_WEAK_ATTRIBUTE VOID_T interactive_ble_connect(VOID_T)
{
// 【蓝牙连接】
    tbl_lock_interactive_log_info("%s", __func__);
}

TUYA_WEAK_ATTRIBUTE VOID_T interactive_m2m_connect(VOID_T)
{
// 【模组网络连接】
    tbl_lock_interactive_log_info("%s", __func__);
}

TUYA_WEAK_ATTRIBUTE VOID_T interactive_doorbell_pressed(UINT8_T doorbell_sound)
{
// 【交互-门铃按下】
    tbl_lock_interactive_log_info("%s", __func__);
}

TUYA_WEAK_ATTRIBUTE VOID_T interactive_system_start(VOID_T)
{
// 【设备启动完成】
    tbl_lock_interactive_log_info("%s", __func__);
}

TUYA_WEAK_ATTRIBUTE INT32_T tbl_lock_interactive_init(VOID_T)
{
    //【交互类资源初始化】
    return 0;
}

TUYA_WEAK_ATTRIBUTE VOID_T interactive_exit_local_setting(VOID_T)
{
// 【退出本地设置菜单】
    tbl_lock_interactive_log_info("%s", __func__);
}

TUYA_WEAK_ATTRIBUTE VOID_T interactive_broadcase_current_menu_msg(ENUM_AUDIO_PLAYBACK_SOUND_ORDER sound, UINT8_T pause_flg)
{
// 【播报菜单消息】
    tbl_lock_interactive_log_info("%s", __func__);
}

TUYA_WEAK_ATTRIBUTE VOID_T interactive_broadcase_current_menu_item(UINT8_T index, ENUM_AUDIO_PLAYBACK_SOUND_ORDER sound)
{
// 【播报菜单列表(菜单组件使用)】
    tbl_lock_interactive_log_info("%s", __func__);
}

TUYA_WEAK_ATTRIBUTE VOID_T interactive_cant_del_unique_admin_user(VOID_T)
{
// 【本地删除失败, 不能删除唯一管理员】
    tbl_lock_interactive_log_info("%s", __func__);
}

TUYA_WEAK_ATTRIBUTE VOID_T interactive_current_user_not_exist(VOID_T)
{
// 【本地删除失败, 当前用户不存在】
    tbl_lock_interactive_log_info("%s", __func__);
}

TUYA_WEAK_ATTRIBUTE VOID_T interactive_comn_delete_one_ekey_success(UINT8_T pwd_sn, ENUM_OPEN_LOCK_EKEYS_TYPE ekeys_type)
{
// 【通用删除一个电子密钥成功】
    tbl_lock_interactive_log_info("%s", __func__);
}

TUYA_WEAK_ATTRIBUTE VOID_T interactive_two_pwds_inconsistent(VOID_T)
{
// 【两次密码输入重复】
    tbl_lock_interactive_log_info("%s", __func__);
}

TUYA_WEAK_ATTRIBUTE VOID_T interactive_please_input_pwd_again(VOID_T)
{
// 【请再次输入密码】
    tbl_lock_interactive_log_info("%s", __func__);
}

TUYA_WEAK_ATTRIBUTE VOID_T interactive_stay_alarm_warning(VOID_T)
{
//【逗留告警】
    tbl_lock_interactive_log_info("%s", __func__);
}

TUYA_WEAK_ATTRIBUTE VOID_T interactive_stop_stay_alarm_warning(VOID_T)
{
//【停止逗留告警】
    tbl_lock_interactive_log_info("%s", __func__);
}

TUYA_WEAK_ATTRIBUTE VOID_T interactive_keep_on_setting_lights_on(VOID_T)
{
// 【常开模式设置允许提示灯打开】
    tbl_lock_interactive_log_info("%s", __func__);
}

TUYA_WEAK_ATTRIBUTE VOID_T interactive_keep_on_setting_lights_off(VOID_T)
{
// 【常开模式设置允许提示灯关闭】
    tbl_lock_interactive_log_info("%s", __func__);
}

#if (configSUPPORT_ELECT_ANTILOCK)

TUYA_WEAK_ATTRIBUTE VOID_T interactive_electronic_anti_lock_warning(VOID_T)
{
// 【电子反锁告警】
    tbl_lock_interactive_log_info("%s", __func__);
}

TUYA_WEAK_ATTRIBUTE VOID_T interactive_electronic_anti_lock_opened(VOID_T)
{
// 【电子反锁打开】
    tbl_lock_interactive_log_info("%s", __func__);
}

TUYA_WEAK_ATTRIBUTE VOID_T interactive_electronic_anti_lock_closed(VOID_T)
{
// 【电子反锁关闭】
    tbl_lock_interactive_log_info("%s", __func__);
}

#endif

#if (configSUPPORT_MECHANICAL_ANTILOCK)

TUYA_WEAK_ATTRIBUTE VOID_T interactive_mechanical_anti_lock_warning(VOID_T)
{
// 【交互 - 室内机械反锁提醒】
    tbl_lock_interactive_log_info("%s", __func__);
}

TUYA_WEAK_ATTRIBUTE VOID_T interactive_mechanical_anti_lock_opened(VOID_T)
{
// 【交互 - 室内机械反锁功能打开】
    tbl_lock_interactive_log_info("%s", __func__);
}

TUYA_WEAK_ATTRIBUTE VOID_T interactive_mechanical_anti_lock_closed(VOID_T)
{
// 【交互 - 室内机械反锁功能关闭】
    tbl_lock_interactive_log_info("%s", __func__);
}

#endif

TUYA_WEAK_ATTRIBUTE VOID_T interactive_setting_lock_direct(UINT8_T direct)
{
// 【设置开门方向】
    tbl_lock_interactive_log_info("%s", __func__);
}

TUYA_WEAK_ATTRIBUTE VOID_T interactive_broadcase_fw_version(VOID_T)
{
// [交互-播报当前程序版本]
    tbl_lock_interactive_log_info("%s", __func__);
}

TUYA_WEAK_ATTRIBUTE VOID_T interactive_power_on_lowpower_warning(VOID_T)
{
// [交互 - 上电低电提示]
    tbl_lock_interactive_log_info("%s", __func__);
}

#if (configUSE_BLE_MODULE && TUYA_M2M_SUPPORT_MATTER)

// 【配网开始】
TUYA_WEAK_ATTRIBUTE VOID_T interactive_matter_binding_start(UINT32_T binging_timeout_period)
{
    tbl_lock_interactive_log_info("%s", __func__);
}

// 【配网成功】
TUYA_WEAK_ATTRIBUTE VOID_T interactive_matter_binding_success(VOID_T)
{
    tbl_lock_interactive_log_info("%s", __func__);
}

// 【配网失败】
TUYA_WEAK_ATTRIBUTE VOID_T interactive_matter_binding_failed(VOID_T)
{
    tbl_lock_interactive_log_info("%s", __func__);
}

#endif

#if (TUYA_M2M_SUPPORT_MATTER)
TUYA_WEAK_ATTRIBUTE VOID_T interactive_matter_share_start(UINT32_T share_timeout_period)
{

}

TUYA_WEAK_ATTRIBUTE VOID_T interactive_matter_share_success(VOID_T)
{

}

TUYA_WEAK_ATTRIBUTE VOID_T interactive_matter_share_failed(VOID_T)
{

}
#endif

// 【开门方向自校准】
TUYA_WEAK_ATTRIBUTE VOID_T interactive_self_calibrate_result(BOOL_T result)
{
    tbl_lock_interactive_log_info("%s", __func__);
}

// 【交互-添加ekeys失败，如没空间等】
TUYA_WEAK_ATTRIBUTE VOID_T interactive_add_ekeys_failed_common(ENUM_OPEN_LOCK_EKEYS_TYPE ekey_type)
{
    if (ekey_type == OPEN_LOCK_TYPE_PWD) {
#if (configUSE_PWD_MODULE)
        interactive_add_pwd_failed();
#endif
    } else if (ekey_type == OPEN_LOCK_TYPE_NFC) {
#if (configUSE_NFC_MODULE)
        interactive_nfc_binding_failed();
#endif
    } else if (ekey_type == OPEN_LOCK_TYPE_FP) {
#if (configUSE_FP_MODULE)
        interactive_bm_enroll_failed(BM_TYPE_FP);
#endif
    } else if (ekey_type == OPEN_LOCK_TYPE_FACE) {
#if (configUSE_FACE_MODULE)
        interactive_bm_enroll_failed(BM_TYPE_FACE);
#endif
    } else if (ekey_type == OPEN_LOCK_TYPE_PALM_VEIN) {
#if (configUSE_PALM_VEIN_MODULE)
        interactive_bm_enroll_failed(BM_TYPE_PALM_VEIN);
#endif
    } else if (ekey_type == OPEN_LOCK_TYPE_FINGER_VEIN) {
#if (configUSE_FINGER_VEIN_MODULE)
        interactive_bm_enroll_failed(BM_TYPE_FINGER_VEIN);
#endif
    } else if (ekey_type == OPEN_LOCK_TYPE_IRIS) {
#if (configUSE_IRIS_MODULE)
        interactive_bm_enroll_failed(BM_TYPE_IRIS);
#endif
    } else if (ekey_type == OPEN_LOCK_TYPE_PHONEKEY) {
#if (configUSE_PHONEKEY_MODULE)
        interactive_add_phonekey_failed();
#endif
    } else {
        tbl_lock_interactive_log_info("%s", __func__);
    }
}

