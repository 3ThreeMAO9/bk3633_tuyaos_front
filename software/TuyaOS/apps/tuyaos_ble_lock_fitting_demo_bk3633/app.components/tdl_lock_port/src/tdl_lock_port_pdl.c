/**
 * @file tdl_lock_port_pdl.c
 * @brief This is tdl_lock_port_pdl file
 * @version 1.0
 * @date 2021-09-10
 *
 * @copyright Copyright 2021-2023 Tuya Inc. All Rights Reserved.
 *
 */

#include "tdl_lock_port_pdl.h"
#if (configPDL_SIMULATOR_ENABLE)
#include "tfm_lock_peripheral_simulator.h"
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
tdl_simulator_params_t tdl_simulator_params = {
#if (!VBAT_AUTO_DETERMINE_VOLT_RANGE)
    .vbat_vol = VBAT_MAX_POWER_VOLT,
#else
    .vbat_vol = VBAT_MAX_POWER_VOLT_LIT,
#endif
    .m2m_insert_stu = TRUE,
    .auto_dp_process = TRUE,
    .fp_enroll_counter = 8,
    .bm_enroll_counter = 8,
};

/***********************************************************************
 ********************* function ****************************************
 **********************************************************************/
TUYA_WEAK_ATTRIBUTE INT16_T tdd_get_vbat_vol(VOID_T)
{
    return tdl_simulator_params.vbat_vol;
}

TUYA_WEAK_ATTRIBUTE OPERATE_RET tdd_vbat_adc_drv_init(vbat_calc_callback cb)
{
    return OPRT_OK;
}

TUYA_WEAK_ATTRIBUTE OPERATE_RET tdd_vbat_adc_drv_deinit(VOID_T)
{
    return OPRT_OK;
}

TUYA_WEAK_ATTRIBUTE OPERATE_RET tdd_motor_forward(UINT8_T speed)
{
    return OPRT_OK;
}

TUYA_WEAK_ATTRIBUTE OPERATE_RET tdd_motor_reverse(UINT8_T speed)
{
    return OPRT_OK;
}

TUYA_WEAK_ATTRIBUTE OPERATE_RET tdd_motor_brake(VOID_T)
{
    return OPRT_OK;
}

TUYA_WEAK_ATTRIBUTE OPERATE_RET tdd_motor_sleep(VOID_T)
{
    return OPRT_OK;
}

TUYA_WEAK_ATTRIBUTE OPERATE_RET tdd_motor_drv_init(dbs_send_msg_to_app cb)
{
    return OPRT_OK;
}

TUYA_WEAK_ATTRIBUTE UINT8_T tdd_motor_get_speed(VOID_T)
{
    return 0;       //range:0~100
}

TUYA_WEAK_ATTRIBUTE INT16_T tdd_motor_measure_current(current_calc_callback cb)
{
    return 0;
}

#if (LATCH_TYPE_DEADBOLT)
TUYA_WEAK_ATTRIBUTE INT16_T tdd_motor_get_sensor_state(UINT8_T sensor_id)
{
    return 0;
}
#endif

#if (configUSE_BUTTON_SENSOR_MODULE)

TUYA_WEAK_ATTRIBUTE INT32_T tdd_bs_get_button_sensor_state(UINT8_T bs_id)
{
    return 0;
}

TUYA_WEAK_ATTRIBUTE OPERATE_RET tdd_bs_init(bs_send_msg_to_app cb)
{
    return OPRT_OK;
}

TUYA_WEAK_ATTRIBUTE OPERATE_RET tdd_bs_independent_reinit(UINT8_T button_number, BOOL_T pull_up_stu, BOOL_T irq_stu)
{
    return OPRT_OK;
}

TUYA_WEAK_ATTRIBUTE OPERATE_RET tdd_bs_into_sleep(VOID_T)
{
    return OPRT_OK;
}

TUYA_WEAK_ATTRIBUTE OPERATE_RET tdd_bs_exit_sleep(VOID_T)
{
    return OPRT_OK;
}

#endif

#if (configUSE_RADAR_DRIVER)

TUYA_WEAK_ATTRIBUTE OPERATE_RET tdd_radar_drv_init(bs_send_msg_to_app cb)
{
    return OPRT_OK;
}

TUYA_WEAK_ATTRIBUTE OPERATE_RET tdd_radar_irq_init(VOID_T)
{
    return OPRT_OK;
}

#endif

#if (configUSE_VOICE_MODULE)

TUYA_WEAK_ATTRIBUTE OPERATE_RET tdd_voice_playback_sound(UINT8_T voice_order, UINT8_T pause_flg)
{
    return OPRT_OK;
}

TUYA_WEAK_ATTRIBUTE OPERATE_RET tdd_voice_chip_loop_playback_sound(UINT8_T voice_order, UINT16_T ticks)
{
    return OPRT_OK;
}

TUYA_WEAK_ATTRIBUTE OPERATE_RET tdd_voice_chip_loop_playback_sound_stop(VOID_T)
{
    return OPRT_OK;
}

TUYA_WEAK_ATTRIBUTE OPERATE_RET tdd_voice_setting_volume(UINT8_T volume)
{
    return OPRT_OK;
}

TUYA_WEAK_ATTRIBUTE OPERATE_RET tdd_voice_setting_language(UINT8_T language)
{
    return OPRT_OK;
}

TUYA_WEAK_ATTRIBUTE OPERATE_RET tdd_voice_drv_init(VOID_T)
{
    return OPRT_OK;
}

TUYA_WEAK_ATTRIBUTE OPERATE_RET tdd_voice_drv_init_enhanced(voice_cfg_paras_t *param)
{
    return OPRT_OK;
}

TUYA_WEAK_ATTRIBUTE OPERATE_RET tdd_voice_drv_deinit(VOID_T)
{
    return OPRT_OK;
}

TUYA_WEAK_ATTRIBUTE INT32_T tdd_voice_get_current_status(UINT8_T* voice_order)
{
    return 0;
}

#endif

#if (configUSE_FP_MODULE)

TUYA_WEAK_ATTRIBUTE OPERATE_RET tdd_fp_op_limit_hold(VOID_T)
{
    return OPRT_OK;
}

TUYA_WEAK_ATTRIBUTE OPERATE_RET tdd_fp_op_limit_release(VOID_T)
{
    return OPRT_OK;
}

TUYA_WEAK_ATTRIBUTE OPERATE_RET tdd_fp_enroll_success_handler(VOID_T)
{
    return OPRT_OK;
}

TUYA_WEAK_ATTRIBUTE OPERATE_RET tdd_fp_enroll_failed_handler(VOID_T)
{
    return OPRT_OK;
}

TUYA_WEAK_ATTRIBUTE INT32_T tdd_fp_get_enroll_nbs(VOID_T)
{
    return tdl_simulator_params.fp_enroll_counter;
}

TUYA_WEAK_ATTRIBUTE OPERATE_RET tdd_fp_set_enroll_nbs(UINT8_T capture_nums)
{
    tdl_simulator_params.fp_enroll_counter = capture_nums;
    return OPRT_OK;
}

TUYA_WEAK_ATTRIBUTE OPERATE_RET tdd_fp_app_cmd_match(bm_cmd_info_t *cmd_info)
{
    return OPRT_OK;
}

TUYA_WEAK_ATTRIBUTE OPERATE_RET tdd_fp_uart_input_data_handler(UINT8_T *data, UINT16_T len)
{
    return OPRT_OK;
}

TUYA_WEAK_ATTRIBUTE OPERATE_RET tdd_fp_module_init(fp_cfg_paras_t *param, fp_send_msg_to_app cb)
{
    tdl_simulator_params.fp_enroll_counter = param->enroll_counter;
    return OPRT_OK;
}

TUYA_WEAK_ATTRIBUTE BOOL_T tdd_fp_get_uart_stu(VOID_T)
{
    return FALSE;
}

#endif

#if (configUSE_BM_MODULE)

TUYA_WEAK_ATTRIBUTE OPERATE_RET tdd_bm_op_limit_hold(VOID_T)
{
    return OPRT_OK;
}

TUYA_WEAK_ATTRIBUTE OPERATE_RET tdd_bm_op_limit_release(VOID_T)
{
    return OPRT_OK;
}

TUYA_WEAK_ATTRIBUTE OPERATE_RET tdd_bm_enroll_success_handler(VOID_T)
{
    return OPRT_OK;
}

TUYA_WEAK_ATTRIBUTE OPERATE_RET tdd_bm_enroll_failed_handler(VOID_T)
{
    return OPRT_OK;
}

TUYA_WEAK_ATTRIBUTE INT32_T tdd_bm_get_enroll_nbs(VOID_T)
{
    return tdl_simulator_params.bm_enroll_counter;
}

TUYA_WEAK_ATTRIBUTE OPERATE_RET tdd_bm_set_enroll_nbs(UINT8_T capture_nums)
{
    tdl_simulator_params.bm_enroll_counter = capture_nums;
    return OPRT_OK;
}

TUYA_WEAK_ATTRIBUTE OPERATE_RET tdd_bm_app_cmd_match(bm_cmd_info_t *cmd_info)
{
    return OPRT_OK;
}

TUYA_WEAK_ATTRIBUTE OPERATE_RET tdd_bm_uart_input_data_handler(UINT8_T *data, UINT16_T len)
{
    return OPRT_OK;
}

TUYA_WEAK_ATTRIBUTE OPERATE_RET tdd_bm_module_init(bm_cfg_paras_t *param, bm_send_msg_to_app cb)
{
    tdl_simulator_params.bm_enroll_counter = param->enroll_counter;
    return OPRT_OK;
}

TUYA_WEAK_ATTRIBUTE BOOL_T tdd_bm_get_uart_stu(VOID_T)
{
    return FALSE;
}

#endif

#if (configUSE_PWD_MODULE)

TUYA_WEAK_ATTRIBUTE OPERATE_RET tdd_touch_into_sleep_immediately(VOID_T)
{
#if (configPDL_SIMULATOR_ENABLE)
    tfm_lock_simulator_sync_bll_keypad_state(FALSE);
#endif
    return OPRT_OK;
}

TUYA_WEAK_ATTRIBUTE OPERATE_RET tdd_touch_exit_sleep_immediately(VOID_T)
{
#if (configPDL_SIMULATOR_ENABLE)
    tfm_lock_simulator_sync_bll_keypad_state(TRUE);
#endif
    return OPRT_OK;
}

TUYA_WEAK_ATTRIBUTE BOOL_T tdd_touch_tickless_idle_readiness(VOID_T)
{
    return FALSE;
}

TUYA_WEAK_ATTRIBUTE OPERATE_RET tdd_touch_drv_init(touch_send_msg_to_app cb)
{
    return OPRT_OK;
}

TUYA_WEAK_ATTRIBUTE OPERATE_RET tdd_touch_drv_init_enhanced(touch_cfg_paras_t *param, touch_send_msg_to_app cb)
{
    return OPRT_OK;
}

TUYA_WEAK_ATTRIBUTE OPERATE_RET tdd_touch_set_unified_sensitivity(UINT8_T sensitivity)
{
    return OPRT_OK;
}

#endif

#if (configUSE_PHONEKEY_MODULE)
TUYA_WEAK_ATTRIBUTE OPERATE_RET tdd_phonekey_ndef_write_partial(UINT32_T addr, UINT8_T *p_buffer, UINT16_T len)
{
    return OPRT_OK;
}

TUYA_WEAK_ATTRIBUTE OPERATE_RET tdd_phonekey_ndef_read_all(UINT8_T *p_buffer, UINT16_T len)
{
    return OPRT_OK;
}

TUYA_WEAK_ATTRIBUTE OPERATE_RET tdd_phonekey_ndef_write_all(UINT8_T *p_buffer, UINT16_T len)
{
    return OPRT_OK;
}

TUYA_WEAK_ATTRIBUTE OPERATE_RET tdd_phonekey_silent_state_setting(BOOL_T state)
{
    return OPRT_OK;
}

TUYA_WEAK_ATTRIBUTE OPERATE_RET tdd_phonekey_drv_init(phonekey_send_msg_to_app cb)
{
    return OPRT_OK;
}

#endif

#if (configUSE_LIGHT_MODULE)

TUYA_WEAK_ATTRIBUTE OPERATE_RET tdd_lighting_set_led_brightness_unified(UINT8_T brightness)
{
#if (configPDL_SIMULATOR_ENABLE)
    BOOL_T light_stu = (brightness == 0) ? FALSE: TRUE;
    tfm_lock_simulator_sync_bll_keypad_state(light_stu);
#endif

    return OPRT_OK;
}

TUYA_WEAK_ATTRIBUTE OPERATE_RET tdd_lighting_set_led_brightness_unified_with_channels(UINT8_T channels, UINT8_T brightness)
{
#if (configPDL_SIMULATOR_ENABLE)
    BOOL_T light_stu = (brightness == 0) ? FALSE: TRUE;
    tfm_lock_simulator_sync_bll_keypad_state(light_stu);
#endif

    return OPRT_OK;
}


TUYA_WEAK_ATTRIBUTE OPERATE_RET tdd_lighting_set_led_brightness_independent(UINT8_T ch, UINT8_T brightness)
{
#if (configPDL_SIMULATOR_ENABLE)
    tfm_lock_simulator_control_keypad_light(ch, brightness);
#endif
    return OPRT_OK;
}

TUYA_WEAK_ATTRIBUTE OPERATE_RET tdd_lighting_set_led_brightness_multiple(UINT16_T chs_bits, UINT8_T brightness)
{
    return OPRT_OK;
}

TUYA_WEAK_ATTRIBUTE OPERATE_RET tdd_lighting_into_sleep(VOID_T)
{
    return OPRT_OK;
}

TUYA_WEAK_ATTRIBUTE OPERATE_RET tdd_lighting_exit_sleep(VOID_T)
{
    return OPRT_OK;
}

TUYA_WEAK_ATTRIBUTE OPERATE_RET tdd_lighting_drv_init(VOID_T)
{
    return OPRT_OK;
}

#endif

#if (configUSE_NFC_MODULE)

TUYA_WEAK_ATTRIBUTE OPERATE_RET tdd_nfc_work_mode_switch(UINT8_T mode)
{
    return OPRT_OK;
}

TUYA_WEAK_ATTRIBUTE BOOL_T tdd_nfc_is_module_exist(VOID_T)
{
    return FALSE;
}

TUYA_WEAK_ATTRIBUTE OPERATE_RET tdd_nfc_module_init(nfc_send_msg_to_app cb)
{
    return OPRT_OK;
}

TUYA_WEAK_ATTRIBUTE OPERATE_RET tdd_nfc_into_sleep(VOID_T)
{
    return OPRT_OK;
}

TUYA_WEAK_ATTRIBUTE OPERATE_RET tdd_nfc_exit_sleep(VOID_T)
{
    return OPRT_OK;
}

TUYA_WEAK_ATTRIBUTE OPERATE_RET tdd_nfc_module_init_enhanced(nfc_cfg_paras_t *param, nfc_register_user_callback_t *callback)
{
    return OPRT_OK;
}

TUYA_WEAK_ATTRIBUTE OPERATE_RET tdd_nfc_stop_discloop_then_resume(UINT32_T ticks)
{
    return OPRT_OK;
}

TUYA_WEAK_ATTRIBUTE OPERATE_RET tdd_nfc_set_discloop_param(nfc_cfg_paras_t *param)
{
    return OPRT_OK;
}

TUYA_WEAK_ATTRIBUTE OPERATE_RET tdd_nfc_into_deep_power_down_mode(VOID_T)
{
    return OPRT_OK;
}

#endif

#if (configUSE_OLED_MODULE)

TUYA_WEAK_ATTRIBUTE VOID_T tdd_oled_power_en(BOOL_T status)
{

}

TUYA_WEAK_ATTRIBUTE VOID_T tdd_oled_show_char(UINT8_T x, UINT8_T y, UINT8_T chr, UINT8_T char_size)
{

}

TUYA_WEAK_ATTRIBUTE VOID_T tdd_oled_draw_element(UINT8_T x0, UINT8_T y0, UINT8_T xlen, UINT8_T ylen, CONST UINT8_T *BMP)
{

}

TUYA_WEAK_ATTRIBUTE VOID_T tdd_oled_clear(VOID_T)
{

}

TUYA_WEAK_ATTRIBUTE INT32_T tdd_oled_drv_init(VOID_T)
{
    return 0;
}

TUYA_WEAK_ATTRIBUTE OPERATE_RET tdd_oled_sleep(VOID_T)
{
    return OPRT_OK;
}

TUYA_WEAK_ATTRIBUTE OPERATE_RET tdd_oled_wakup(VOID_T)
{
    return OPRT_OK;
}

TUYA_WEAK_ATTRIBUTE OPERATE_RET tdd_oled_iic_init(VOID_T)
{
    return OPRT_OK;
}

TUYA_WEAK_ATTRIBUTE OPERATE_RET tdd_oled_drv_init(VOID_T)
{
    return OPRT_OK;
}

#endif

#if (configUSE_FLASH_DRIVER)

TUYA_WEAK_ATTRIBUTE BOOL_T tdd_sflash_get_busy_stu(VOID_T)
{
    return false;
}

TUYA_WEAK_ATTRIBUTE OPERATE_RET tdd_sflash_sector_erase(UINT32_T sector_addr, UINT32_T size)
{
    return OPRT_OK;
}

TUYA_WEAK_ATTRIBUTE OPERATE_RET tdd_sflash_buffer_write(UINT32_T addr, UINT8_T* p_buffer, UINT16_T len)
{
    return OPRT_OK;
}

TUYA_WEAK_ATTRIBUTE OPERATE_RET tdd_sflash_buffer_read(UINT32_T addr, UINT8_T *p_buffer, UINT16_T len)
{
    return OPRT_OK;
}

TUYA_WEAK_ATTRIBUTE OPERATE_RET tdd_sflash_into_sleep(VOID_T)
{
    return OPRT_OK;
}

TUYA_WEAK_ATTRIBUTE OPERATE_RET tdd_sflash_exit_sleep(VOID_T)
{
    return OPRT_OK;
}

TUYA_WEAK_ATTRIBUTE OPERATE_RET tdd_sflash_drv_init(VOID_T)
{
    return OPRT_OK;
}

#endif

tdl_vbat_adc_ops_t tdl_vbat_adc_ops = {
    .get_vbat_vol   = &tdd_get_vbat_vol,
    .init           = &tdd_vbat_adc_drv_init,
    .deinit         = &tdd_vbat_adc_drv_deinit,
};

#if (!DEV_ROLE_AS_FITTING)
tdl_motor_ops_t tdl_motor_ops = {
    .forward            = &tdd_motor_forward,
    .reverse            = &tdd_motor_reverse,
    .brake              = &tdd_motor_brake,
    .sleep              = &tdd_motor_sleep,
    .init               = &tdd_motor_drv_init,
    .get_speed          = &tdd_motor_get_speed,

    // with current measure, adc
    .measure_current    = &tdd_motor_measure_current,

#if (LATCH_TYPE_DEADBOLT)
    // with deadbolt sensor, such as Hall element, travel switch, photoelectric gate...
    .get_sensor_state   = &tdd_motor_get_sensor_state,
#endif
};
#endif

#if (configUSE_BUTTON_SENSOR_MODULE)
tdl_bs_ops_t tdl_bs_ops = {
    .get_state              = &tdd_bs_get_button_sensor_state,
    .init                   = &tdd_bs_init,
    .independent_reinit     = &tdd_bs_independent_reinit,
    .into_sleep             = &tdd_bs_into_sleep,
    .exit_sleep             = &tdd_bs_exit_sleep,
};
#endif

#if (configUSE_RADAR_DRIVER)
tdl_rd_ops_t tdl_rd_ops = {
    .init                   = &tdd_radar_drv_init,
    .irq_anable             = &tdd_radar_irq_init,
};
#endif

#if (configUSE_VOICE_MODULE)
tdl_voice_ops_t tdl_voice_ops = {
    .playback_sound                 = &tdd_voice_playback_sound,
    .chip_loop_playback_sound       = &tdd_voice_chip_loop_playback_sound,
    .chip_loop_playback_sound_stop  = &tdd_voice_chip_loop_playback_sound_stop,
    .setting_volume                 = &tdd_voice_setting_volume,
    .setting_language               = &tdd_voice_setting_language,
    .init                           = &tdd_voice_drv_init,
    .init_enhanced                  = &tdd_voice_drv_init_enhanced,
    .deinit                         = &tdd_voice_drv_deinit,
    .get_current_status             = &tdd_voice_get_current_status,
};
#endif

#if (configUSE_FP_MODULE)
tdl_fp_ops_t tdl_lock_fp_ops = {
    .op_limit_hold              = &tdd_fp_op_limit_hold,
    .op_limit_release           = &tdd_fp_op_limit_release,
    .enroll_success_handler     = &tdd_fp_enroll_success_handler,
    .enroll_failed_handler      = &tdd_fp_enroll_failed_handler,

    .set_enroll_nbs             = &tdd_fp_set_enroll_nbs,
    .get_enroll_nbs             = &tdd_fp_get_enroll_nbs,
    .app_cmd_handler            = &tdd_fp_app_cmd_match,
    .uart_data_handler          = &tdd_fp_uart_input_data_handler,
    .init                       = &tdd_fp_module_init,
    .get_uart_stu               = &tdd_fp_get_uart_stu,
};
#endif

#if (configUSE_FACE_MODULE || configUSE_PALM_VEIN_MODULE)
tdl_bm_ops_t tdl_lock_bm_ops = {
    .op_limit_hold              = &tdd_bm_op_limit_hold,
    .op_limit_release           = &tdd_bm_op_limit_release,
    .enroll_success_handler     = &tdd_bm_enroll_success_handler,
    .enroll_failed_handler      = &tdd_bm_enroll_failed_handler,

    .set_enroll_nbs             = &tdd_bm_set_enroll_nbs,
    .get_enroll_nbs             = &tdd_bm_get_enroll_nbs,
    .app_cmd_handler            = &tdd_bm_app_cmd_match,
    .uart_data_handler          = &tdd_bm_uart_input_data_handler,
    .init                       = &tdd_bm_module_init,
    .get_uart_stu               = &tdd_bm_get_uart_stu,
};
#endif

#if (configUSE_FINGER_VEIN_MODULE)
tdl_bm_ops_t tdl_lock_finger_vein_ops = {
    .op_limit_hold              = &tdd_bm_op_limit_hold,
    .op_limit_release           = &tdd_bm_op_limit_release,
    .enroll_success_handler     = &tdd_bm_enroll_success_handler,
    .enroll_failed_handler      = &tdd_bm_enroll_failed_handler,

    .set_enroll_nbs             = &tdd_bm_set_enroll_nbs,
    .get_enroll_nbs             = &tdd_bm_get_enroll_nbs,
    .app_cmd_handler            = &tdd_bm_app_cmd_match,
    .uart_data_handler          = &tdd_bm_uart_input_data_handler,
    .init                       = &tdd_bm_module_init,
    .get_uart_stu               = &tdd_bm_get_uart_stu,
};
#endif

#if (configUSE_IRIS_MODULE)
tdl_bm_ops_t tdl_lock_iris_ops = {
    .op_limit_hold              = &tdd_bm_op_limit_hold,
    .op_limit_release           = &tdd_bm_op_limit_release,
    .enroll_success_handler     = &tdd_bm_enroll_success_handler,
    .enroll_failed_handler      = &tdd_bm_enroll_failed_handler,

    .set_enroll_nbs             = &tdd_bm_set_enroll_nbs,
    .get_enroll_nbs             = &tdd_bm_get_enroll_nbs,
    .app_cmd_handler            = &tdd_bm_app_cmd_match,
    .uart_data_handler          = &tdd_bm_uart_input_data_handler,
    .init                       = &tdd_bm_module_init,
    .get_uart_stu               = &tdd_bm_get_uart_stu,
};
#endif

#if (configUSE_PWD_MODULE || configUSE_TOUCH_GTX314L)
tdl_touch_ops_t tdl_touch_ops = {
    .sleep          = &tdd_touch_into_sleep_immediately,
    .wakup          = &tdd_touch_exit_sleep_immediately,
    .set_unified_sensitivity = &tdd_touch_set_unified_sensitivity,
    .init           = &tdd_touch_drv_init,
    .init_enhanced  = &tdd_touch_drv_init_enhanced,
};
#endif

#if (configUSE_PHONEKEY_MODULE)
tdl_phonekey_ops_t tdl_phonekey_ops = {
    .ndef_write_partial     = &tdd_phonekey_ndef_write_partial,
    .ndef_read_all          = &tdd_phonekey_ndef_read_all,
    .ndef_write_all         = &tdd_phonekey_ndef_write_all,
    .silent_state_setting   = &tdd_phonekey_silent_state_setting,
    .init                   = &tdd_phonekey_drv_init,
};
#endif

#if (configUSE_LIGHT_MODULE)
tdl_lighting_ops_t tdl_lighting_ops = {
    .init       = &tdd_lighting_drv_init,
    .into_sleep = &tdd_lighting_into_sleep,
    .exit_sleep = &tdd_lighting_exit_sleep,

    .set_led_brightness_unified     = &tdd_lighting_set_led_brightness_unified,
    .set_led_brightness_unified_with_channles = &tdd_lighting_set_led_brightness_unified_with_channels,
    .set_led_brightness_independent = &tdd_lighting_set_led_brightness_independent,
    .set_led_brightness_multiple    = &tdd_lighting_set_led_brightness_multiple,
};
#endif

#if (configUSE_NFC_MODULE)
tdl_nfc_ops_t tdl_nfc_ops = {
    .mode_switch                = &tdd_nfc_work_mode_switch,
    .is_module_exist            = &tdd_nfc_is_module_exist,
    .init                       = &tdd_nfc_module_init,
    .into_sleep                 = &tdd_nfc_into_sleep,
    .exit_sleep                 = &tdd_nfc_exit_sleep,

    .init_enhanced              = &tdd_nfc_module_init_enhanced,
    .set_discloop_param         = &tdd_nfc_set_discloop_param,
    .stop_discloop_then_resume  = &tdd_nfc_stop_discloop_then_resume,
    .into_deep_power_down_mode  = &tdd_nfc_into_deep_power_down_mode,
};
#endif

#if (configUSE_FLASH_DRIVER)
tdl_sflash_ops_t tdl_sflash_ops = {
    .sector_erase        = &tdd_sflash_sector_erase,
    .buffer_read         = &tdd_sflash_buffer_read,
    .buffer_write        = &tdd_sflash_buffer_write,
    .get_busy_stu        = &tdd_sflash_get_busy_stu,    //When different threads share the communication bus with other peripherals

    .wake_up             = &tdd_sflash_exit_sleep,
    .sleep_down          = &tdd_sflash_into_sleep,
    .init                = &tdd_sflash_drv_init,
};
#endif

#if (configUSE_OLED_MODULE)
tdl_oled_ops_t tdl_oled_ops = {
    .power_en       = &tdd_oled_power_en,
    .show_char      = &tdd_oled_show_char,
    .draw_element   = &tdd_oled_draw_element,
    .clear          = &tdd_oled_clear,
    .init           = &tdd_oled_drv_init,

};
#endif

