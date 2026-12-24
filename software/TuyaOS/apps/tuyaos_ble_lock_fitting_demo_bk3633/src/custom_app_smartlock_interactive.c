/**
 * @file custom_app_smartlock_interactive.c
 * @brief This is custom_app_smartlock_interactive file
 * @version 1.0
 * @date 2023-12-21
 *
 * @copyright Copyright 2023-2023 Tuya Inc. All Rights Reserved.
 *
 */

#include "tbl_lock_interactive.h"
#include "tdl_lock_port.h"
#include "tbl_lock_include.h"
#include "custom_app_lighting_mgr.h"

/***********************************************************************
 ********************* constant ( macro and enum ) *********************
 **********************************************************************/
#define VOICE_VOLUME_DEFAULT_KEEP_PERIOD        ( 2000 )

/***********************************************************************
 ********************* struct ******************************************
 **********************************************************************/


/***********************************************************************
 ********************* variable ****************************************
 **********************************************************************/


/***********************************************************************
 ********************* function ****************************************
 **********************************************************************/
VOID_T interactive_binding_start(UINT32_T binging_timeout_period)
{
// [配网开始]
    custom_app_lights_binding_start(binging_timeout_period);
    interactive_normal_voice_playback(SOUND_OPERATE_SUCCESS, 1);
}

VOID_T interactive_binding_success(VOID_T)
{
// [配网成功]
    custom_app_lights_binding_stop();
    interactive_normal_voice_playback(SOUND_LOCK_CONNECT_SUCCESS, 1);
}

VOID_T interactive_binding_failed(VOID_T)
{
// [配网失败]
    custom_app_lights_binding_stop();
    interactive_normal_voice_playback(SOUND_FAILED_COMMON, 1);
}

VOID_T interactive_binding_stoped(VOID_T)
{
// [配网停止]
    custom_app_lights_binding_stop();
}

VOID_T interactive_already_binding(VOID_T)
{
// [已配网]
    interactive_normal_voice_playback(SOUND_FAILED_COMMON, 1);
}

VOID_T interactive_local_reset_factory_entering(UINT8_T reset_counts)
{
// [进入重置模式的中间状态提示]
    interactive_normal_voice_playback(SOUND_OPERATE_SUCCESS, 1);
}

VOID_T interactive_local_reset_factory_start(VOID_T)
{
// [进入重置模式 验证管理员]
//    interactive_normal_voice_playback(SOUND_RESET_FACTORY_SETTING, 1);
//    interactive_normal_voice_playback(SOUND_VERIFY_ADMIN_IDENTITY, 0);
}

VOID_T interactive_reset_factory_success(VOID_T)
{
// [重置成功]
//    custom_app_lock_backlight_turn_off();
    extern void gpio_set(uint8_t gpio, uint8_t val);
    gpio_set(0x23,TUYA_GPIO_LEVEL_LOW);
    interactive_normal_voice_without_mute_limit_playback(SOUND_RESET_FACTORY_SETTING, VOICE_VOLUME_DEFAULT_KEEP_PERIOD, 1);
    interactive_normal_voice_without_mute_limit_playback(SOUND_SUCCESS_VOICE, 500, 0);
}

VOID_T interactive_reset_factory_failed(VOID_T)
{
// [重置失败]
    //custom_app_lock_backlight_turn_off();
    extern void gpio_set(uint8_t gpio, uint8_t val);
    gpio_set(0x23,TUYA_GPIO_LEVEL_LOW);
    interactive_normal_voice_without_mute_limit_playback(SOUND_RESET_FACTORY_SETTING, VOICE_VOLUME_DEFAULT_KEEP_PERIOD, 1);
    interactive_normal_voice_without_mute_limit_playback(SOUND_FAILED_VOICE, 500, 1);
}

VOID_T interactive_user_auth_success(ENUM_OPEN_LOCK_METHOD_TYPE auth_type, UINT16_T pwd_sn)
{
// [用户验证成功]
    custom_app_lights_openlock_success();
    interactive_normal_voice_playback(SOUND_OPEN_LOCK_SUCCESS, 1);
}

VOID_T interactive_close_lock_success(VOID_T)
{
// [关锁成功]
    custom_app_lights_closelock_success();
    interactive_normal_voice_playback(SOUND_CLOSE_LOCK_SUCCESS, 1);
}

VOID_T interactive_user_auth_failed(VOID_T)
{
// [用户验证失败]
    custom_app_lights_openlock_failed();
    interactive_normal_voice_playback(SOUND_OPEN_LOCK_FAILED, 1);
}

VOID_T interactive_low_power_warning(VOID_T)
{
// [低电告警提示]
    if (tysl_app_mgt_data.audio_volume == MUTE_VOLUME)
        return;

    if (tbl_lock_is_within_disturb_mode_timeslot() == TRUE)
        return;

    interactive_normal_voice_playback(SOUND_ALARM_LOWPOWER, 0);
}

VOID_T interactive_empty_power_warning(VOID_T)
{
// [电量耗尽告警提示]
    interactive_normal_voice_playback(SOUND_ALARM_VOLT_EMPTY, 0);
}

VOID_T interactive_lowpower_warning_led(VOID_T)
{
// [交互 - 低电指示灯提醒, 适用于设备唤醒时点亮低电指示灯]
}

VOID_T interactive_setting_success(VOID_T)
{
// [交互 - 设置成功]
    interactive_normal_voice_playback(SOUND_OPERATE_SUCCESS, 1);
}

#if (configSUPPORT_GUARD_MODE)

VOID_T interactive_guard_mode_opened(VOID_T)
{
// 【交互 - 布防模式开启】
}

VOID_T interactive_guard_mode_closed(VOID_T)
{
// 【交互 - 布防模式关闭】
}

VOID_T interactive_alarm_guard_mode(VOID_T)
{
// 【交互 - 触发布防报警】
// 【声 - 报警提示音】
}

VOID_T interactive_alarm_stop_guard_mode(VOID_T)
{
// 【交互 - 关闭触发布防报警】
// 【声 - 关闭报警提示音】
}

#endif

#if (configCOMBINE_AUTH_ENABLE)

VOID_T interactive_turn_on_combine_auth_led(VOID_T)
{
// [交互 - 点亮需双重验证指示灯]
}

VOID_T interactive_turn_off_combine_auth_led(VOID_T)
{
// [交互 - 关闭需双重验证指示灯]
}

VOID_T interactive_combine_auth_opened(VOID_T)
{
// [交互 - 双重验证模式开启]
}

VOID_T interactive_combine_auth_closed(VOID_T)
{
// [交互 - 双重验证模式关闭]
}

VOID_T interactive_warning_need_combine_auth(ENUM_OPEN_LOCK_METHOD_TYPE need_auth)
{
// [交互 - 需双重验证提醒]
//    interactive_normal_voice_playback(SOUND_OPERATE_SUCCESS, 1);

    if (need_auth == AUTHENTICATION_TYPE_PWD) {
//    interactive_normal_voice_playback(SOUND_PLEASE_VERIFY_PWD, 0);
    } else if (need_auth == AUTHENTICATION_TYPE_NFC) {
//    interactive_normal_voice_playback(SOUND_PLEASE_VERIFY_CARD, 0);
    } else if (need_auth == AUTHENTICATION_TYPE_FP) {
//    interactive_normal_voice_playback(SOUND_PLEASE_VERIFY_FP, 0);
    }
}

VOID_T interactive_warning_no_combine_auth_capable(VOID_T)
{
// [交互 - 无双重验证能力提醒]
}

#endif // (configCOMBINE_AUTH_ENABLE)

#if (configSUPPORT_CLOSE_AUTOMATIC_LOCK)

VOID_T interactive_automatic_lock_opened(VOID_T)
{
// [交互 - 自动上锁功能开启]
}

VOID_T interactive_automatic_lock_closed(VOID_T)
{
// [交互 - 自动上锁功能关闭]
}

VOID_T interactive_automatic_lock_start(VOID_T)
{
// [交互 - 自动上锁开始]
}

VOID_T interactive_automatic_lock_success(VOID_T)
{
// [交互 - 自动上锁成功]
}

VOID_T interactive_automatic_lock_failed(VOID_T)
{
// [交互 - 自动上锁失败]
}

#endif // (configSUPPORT_CLOSE_AUTOMATIC_LOCK)

VOID_T loop_alarm_stu_clear_cb(VOID_T)
{
    tysl_app_mgt_data.lock_stu.bits1.guard_alarm_stu    = FALSE;
    tysl_app_mgt_data.lock_stu.bits1.door_unclosed_stu  = FALSE;
    tysl_app_mgt_data.lock_stu.bits1.door_unlatch_stu   = FALSE;
}

VOID_T interactive_alarm_continue_retry_errs_locking(ENUM_OPEN_LOCK_EKEYS_TYPE open_lock_type)
{
// [交互 - 试错锁定]
/* if retry_errs_locking alarm is different */
// if (open_lock_type == OPEN_LOCK_TYPE_PWD)
//     interactive_normal_voice_without_mute_limit_playback(SOUND_ALARM_CONTINUE_RETRY_ERRS_LOCKING, 1000, 1);
// else if (open_lock_type == OPEN_LOCK_TYPE_NFC)
//     interactive_normal_voice_without_mute_limit_playback(SOUND_ALARM_CONTINUE_RETRY_ERRS_LOCKING, 1000, 1);
// else if (open_lock_type == OPEN_LOCK_TYPE_FP)
//     interactive_normal_voice_without_mute_limit_playback(SOUND_ALARM_CONTINUE_RETRY_ERRS_LOCKING, 1000, 1);

/* if retry_errs_locking alarm is common */
// interactive_normal_voice_without_mute_limit_playback(SOUND_FAILED_COMMON, 1000, 1);
}

VOID_T interactive_alarm_upcoming_retry_errs_locking(VOID_T)
{
// [交互 - 试错告警]
}

VOID_T interactive_alarm_tamper_switch_broken(VOID_T)
{
// [交互 -防撬报警]
// [声 - 报警提示音]
//    interactive_alarm_voice_loop_playback(SOUND_ALARM_COMMON , 300000);
}

VOID_T interactive_audio_debug_start(VOID_T)
{
// [声 - 功放调试专用]
//    interactive_alarm_voice_loop_playback(SOUND_TEST_AUDIO , 300000);
}

VOID_T interactive_alarm_stop_tamper_switch_broken(VOID_T)
{
//    interactive_alarm_voice_loop_playback_stop();
}

#if (configUSE_FP_MODULE)

VOID_T interactive_bm_enroll_start(ENUM_BM_TYPE bm_type)
{
// [交互-指纹录入开始]
    interactive_normal_voice_playback(SOUND_OPERATE_SUCCESS, 1);
}

VOID_T interactive_bm_capture_image_failed(ENUM_BM_TYPE bm_type)
{
// [交互-指纹录入采集图像失败]
    interactive_normal_voice_playback(SOUND_FAILED_COMMON, 1);
}

VOID_T interactive_bm_capture_image_success(ENUM_BM_TYPE bm_type)
{
// [交互-指纹录入采集图像成功]
    interactive_normal_voice_playback(SOUND_OPERATE_SUCCESS, 1);
}

VOID_T interactive_fp_capture_image_warning_edge_entry(VOID_T)
{
// [交互-指纹录入 录入边缘区域提醒]
    interactive_normal_voice_playback(SOUND_OPERATE_SUCCESS, 1);
}

VOID_T interactive_bm_enroll_success(ENUM_BM_TYPE bm_type, UINT16_T ekeys_sn, UINT8_T admin_pending)
{
// [交互-指纹录入成功]
   custom_app_lights_openlock_success();
   if (admin_pending != 0) {
   interactive_normal_voice_playback(SOUND_OPEN_LOCK_SUCCESS, 1);
   } else {
   interactive_normal_voice_playback(SOUND_OPEN_LOCK_SUCCESS, 1);
   }
//    interactive_normal_voice_playback(SOUND_NUMBER_0 + pwd_sn%10, 0);
}

VOID_T interactive_bm_enroll_failed(ENUM_BM_TYPE bm_type)
{
// [交互-指纹录入失败]
    custom_app_lights_openlock_failed();
    interactive_normal_voice_playback(SOUND_FAILED_COMMON, 1);
}

#endif // (configUSE_FP_MODULE)

#if (configUSE_PWD_MODULE)

VOID_T interactive_backlight_turn_on(VOID_T)
{
// [交互-点亮键盘背光]
    // if (!interactive_normal_lighting_pending()) {
    //     return;
    // }

//    custom_app_lock_backlight_turn_on();
    extern void gpio_set(uint8_t gpio, uint8_t val);
    gpio_set(0x23,TUYA_GPIO_LEVEL_HIGH);
}

VOID_T interactive_backlight_turn_off(VOID_T)
{
// [交互-熄灭键盘背光]
//    custom_app_lock_backlight_turn_off();
    extern void gpio_set(uint8_t gpio, uint8_t val);
    gpio_set(0x23,TUYA_GPIO_LEVEL_LOW);
}

VOID_T interactive_touch_panel_pressed(uint8_t key, uint32_t blink_period)
{
// [交互-触摸按键按下 独立背光熄灭后亮起]
    //if ((blink_period == 0) || (key == APP_KEY_NONE))
    //    return;

    //if (!interactive_normal_lighting_pending())
    //    return;

//    custom_app_lock_backlight_blink(key, blink_period);

    if (key != APP_KEY_OK) interactive_backlight_turn_off();
    interactive_normal_voice_playback(SOUND_KEY_PRESS, 1);
}

VOID_T interactive_touch_panel_cancel(VOID_T)
{
// [交互-关闭触控板]
}

VOID_T interactive_clr_offline_pwd_success(VOID_T)
{
// [交互- 清除离线密码成功]
//    interactive_normal_voice_playback(SOUND_OPERATE_SUCCESS, 1);
//    custom_app_lock_backlight_turn_off();
}

VOID_T interactive_local_add_pwd_start(VOID_T)
{
// [交互-密码添加开始]
//    custom_app_lock_backlight_turn_on();
    interactive_backlight_turn_on();
}

VOID_T interactive_add_pwd_success(UINT8_T pwd_sn, UINT8_T admin_pending)
{
// [交互-密码添加成功]
//    custom_app_lock_backlight_turn_off();
   interactive_backlight_turn_off();
   custom_app_lights_openlock_success();
   if (admin_pending != 0) {
   interactive_normal_voice_playback(SOUND_OPEN_LOCK_SUCCESS, 1);
   } else {
   interactive_normal_voice_playback(SOUND_OPEN_LOCK_SUCCESS, 1);
   }
//    interactive_normal_voice_playback(SOUND_NUMBER_0 + pwd_sn%10, 0);
}

VOID_T interactive_add_pwd_failed(VOID_T)
{
// [交互-密码添加失败]
    interactive_normal_voice_playback(SOUND_COMMON_ADD_FAIL, 1);
//    custom_app_lock_backlight_turn_off();
    interactive_backlight_turn_off();
}

VOID_T interactive_add_pwd_failed_repeat(VOID_T)
{
// [交互-密码添加失败：重复添加]
    interactive_add_pwd_failed();
}

#if (LOCAL_ADD_PWD_NEED_INPUT_TWICE)

VOID_T interactive_two_pwds_inconsistent(VOID_T)
{
// [交互-两次密码输入不一致]
//    interactive_normal_voice_playback(SOUND_TWO_PWDS_INCONSISTENT, 1);
}

VOID_T interactive_please_input_pwd_again(VOID_T)
{
// [交互-请再次输入新密码]
//    interactive_normal_voice_playback(SOUND_INPUT_NEW_PWD_AGAIN, 1);
}

#endif

#endif // (configUSE_PWD_MODULE)

VOID_T interactive_local_lock_setting_start(VOID_T)
{
// [本地设置，验证管理员密码/指纹/卡]
#if (configPDL_SIMULATOR_ENABLE)
    tfm_lock_simulator_sync_vital_information("please verify admin ekeys!");
#endif

//    interactive_normal_voice_without_mute_limit_playback(SOUND_VERIFY_ADMIN_IDENTITY, 2000, 1);

    if (interactive_normal_lighting_pending()) {
//    custom_app_lock_backlight_turn_on();
    }
}

#if (configUSE_NFC_MODULE)

VOID_T interactive_light_nfc_backlight(VOID_T)
{
    extern void gpio_set(uint8_t gpio, uint8_t val);
    gpio_set(0x23,TUYA_GPIO_LEVEL_HIGH);
// [点亮刷卡背光灯]
}

VOID_T interactive_turn_off_nfc_backlight(VOID_T)
{
    extern void gpio_set(uint8_t gpio, uint8_t val);
    gpio_set(0x23,TUYA_GPIO_LEVEL_LOW);
// [熄灭刷卡背光灯]
}

VOID_T interactive_nfc_binding_start(VOID_T)
{
// [门卡绑定开启]
    extern void gpio_set(uint8_t gpio, uint8_t val);
    gpio_set(0x23,TUYA_GPIO_LEVEL_HIGH);
    interactive_normal_voice_playback(SOUND_OPERATE_SUCCESS, 1);
}

VOID_T interactive_nfc_binding_success(UINT8_T pwd_sn, UINT8_T admin_pending)
{
// [门卡绑定成功]
//    custom_app_lock_backlight_turn_off();
    extern void gpio_set(uint8_t gpio, uint8_t val);
    gpio_set(0x23,TUYA_GPIO_LEVEL_LOW);
    custom_app_lights_openlock_success();
    if (admin_pending != 0) {
     interactive_normal_voice_playback(SOUND_OPEN_LOCK_SUCCESS, 1);
    } else {
     interactive_normal_voice_playback(SOUND_OPEN_LOCK_SUCCESS, 1);
    }

//    interactive_normal_voice_playback(SOUND_NUMBER_0 + pwd_sn%10, 0);
}

VOID_T interactive_nfc_binding_failed(VOID_T)
{
// [门卡绑定失败]
    extern void gpio_set(uint8_t gpio, uint8_t val);
    gpio_set(0x23,TUYA_GPIO_LEVEL_LOW);
    interactive_normal_voice_playback(SOUND_COMMON_ADD_FAIL, 1);
}

VOID_T interactive_nfc_repeat_binding_card(VOID_T)
{
// [门卡重复绑定]
    extern void gpio_set(uint8_t gpio, uint8_t val);
    gpio_set(0x23,TUYA_GPIO_LEVEL_LOW);
    interactive_normal_voice_playback(SOUND_COMMON_ADD_FAIL, 1);
}

VOID_T interactive_nfc_invalid_card(VOID_T)
{
// [门卡无效]
    extern void gpio_set(uint8_t gpio, uint8_t val);
    gpio_set(0x23,TUYA_GPIO_LEVEL_LOW);
    interactive_normal_voice_playback(SOUND_COMMON_ADD_FAIL, 1);
}

#endif // (configUSE_NFC_MODULE)

#if (configSUPPORT_ELECT_ANTILOCK)

VOID_T interactive_electronic_anti_lock_warning(VOID_T)
{
// [交互-电子反锁告警]
//    interactive_normal_voice_playback(SOUND_ELEC_ANTI_LOCK_WARNING, 1);
}

VOID_T interactive_electronic_anti_lock_opened(VOID_T)
{
// [交互-电子反锁功能开启]
//    interactive_normal_voice_playback(SOUND_ELEC_ANTI_LOCK_OPENED, 1);
}

VOID_T interactive_electronic_anti_lock_closed(VOID_T)
{
// [交互-电子反锁功能关闭]
    // interactive_normal_voice_playback(SOUND_ELEC_ANTI_LOCK_CLOSED, 1);
}

#endif

#if (configSUPPORT_MECHANICAL_ANTILOCK)

VOID_T interactive_mechanical_anti_lock_warning(VOID_T)
{
// [交互 - 室内反锁提醒(开门时拒绝操作)]
// app_lock_log_info("indoor mechanical anti lock mode warning");
}

VOID_T interactive_mechanical_anti_lock_opened(VOID_T)
{

}

VOID_T interactive_mechanical_anti_lock_closed(VOID_T)
{

}

#endif

VOID_T interactive_ble_connect(VOID_T)
{
// [蓝牙连接 + 鉴权通过]
}

VOID_T interactive_doorbell_pressed(UINT8_T doorbell_sound)
{
// [交互-门铃按下]
//    interactive_alarm_voice_with_disturb_limit_playback(SOUND_DOORBELL, 2000);
}

VOID_T interactive_system_start(VOID_T)
{
// [设备启动完成]
}

INT32_T tbl_lock_interactive_init(VOID_T)
{
// [交互类资源初始化]
    return 0;
}

#if (configSUPPORT_DIGITAL_MENU)

VOID_T interactive_exit_local_setting(VOID_T)
{
//    interactive_normal_voice_playback(SOUND_EXIT_MENU, 1);
}

VOID_T interactive_broadcase_current_menu_msg(ENUM_AUDIO_PLAYBACK_SOUND_ORDER sound, uint8_t pause_flg)
{
    if (pause_flg) {
 //    interactive_normal_voice_playback(sound, 1);
    } else {
 //    interactive_normal_voice_playback(sound, 0);
    }
}

VOID_T interactive_cant_del_unique_admin_user(VOID_T)
{
//    interactive_broadcase_current_menu_msg(SOUND_OPERATE_SUCCESS, 1);
//    interactive_broadcase_current_menu_msg(SOUND_CANT_DEL_UNIQUE_ADMIN_USER, 0);
}

VOID_T interactive_current_user_not_exist(VOID_T)
{
//    interactive_broadcase_current_menu_msg(SOUND_OPERATE_SUCCESS, 1);
//    interactive_broadcase_current_menu_msg(SOUND_CURRENT_USER_NOT_EXIST, 0);
}

VOID_T interactive_comn_delete_one_ekey_success(UINT8_T pwd_sn, ENUM_OPEN_LOCK_EKEYS_TYPE ekeys_type)
{
// [交互-通用本地删除开锁方式成功]
    if ((ekeys_type != OPEN_LOCK_TYPE_PWD) && (ekeys_type != OPEN_LOCK_TYPE_NFC) && (ekeys_type != OPEN_LOCK_TYPE_FP)) {
        global_err_log_info("delete type error, file:%s, line:%d", __FILE__, __LINE__);
        return;
    }

    if (ekeys_type == OPEN_LOCK_TYPE_PWD) {
//    interactive_normal_voice_playback(SOUND_DELETE_PWD, 1);
    } else if (ekeys_type == OPEN_LOCK_TYPE_NFC) {
//    interactive_normal_voice_playback(SOUND_DELETE_CARD, 1);
    } else if (ekeys_type == OPEN_LOCK_TYPE_FP) {
 //    interactive_normal_voice_playback(SOUND_DELETE_FP, 1);
    }

//    interactive_normal_voice_playback(SOUND_SUCCESS_VOICE, 0);
}

#endif

