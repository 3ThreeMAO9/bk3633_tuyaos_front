/**
 * @file custom_app_button_sensor.c
 * @brief This is custom_app_button_sensor file
 * @version 1.0
 * @date 2023-12-21
 *
 * @copyright Copyright 2023-2023 Tuya Inc. All Rights Reserved.
 *
 */

#include "tuya_smartlock_config.h"

#if (configUSE_BUTTON_SENSOR_MODULE)
#include "tdl_lock_port.h"
#include "tbl_lock_include.h"

/***********************************************************************
 ********************* constant ( macro and enum ) *********************
 **********************************************************************/
#define LOCAL_RESET_FACTORY_TIMER_PERIOD        ( 5000 )
#define DOUBLE_CLICK_DETECT_TIMER_PERIOD        ( 800 )

/***********************************************************************
 ********************* struct ******************************************
 **********************************************************************/


/***********************************************************************
 ********************* variable ****************************************
 **********************************************************************/
STATIC VOID_T bs_timer_cb_local_reset_factory(TIMER_ID timer_id, VOID_T *arg);
STATIC TIMER_ID local_reset_factory_timer_handle = NULL;

STATIC VOID_T bs_timer_cb_double_click_detect(TIMER_ID timer_id, VOID_T *arg);
STATIC TIMER_ID double_click_detect_timer_handle = NULL;

STATIC UINT8_T double_click_detect_start_stu = 0;

/***********************************************************************
 ********************* function ****************************************
 **********************************************************************/
STATIC VOID_T local_reset_factory_timer_reset(VOID_T)
{
    if (local_reset_factory_timer_handle == NULL) {
        tal_sw_timer_create(bs_timer_cb_local_reset_factory, NULL, &local_reset_factory_timer_handle);
    }

    if (local_reset_factory_timer_handle == NULL) {
        global_err_log_info("create local reset factory timer failed");
        return;
    }

    tal_sw_timer_start(local_reset_factory_timer_handle, LOCAL_RESET_FACTORY_TIMER_PERIOD, TAL_TIMER_ONCE);
}

STATIC VOID_T local_reset_factory_timer_stop(VOID_T)
{
    if (local_reset_factory_timer_handle != NULL) {
        tal_sw_timer_stop(local_reset_factory_timer_handle);
        tal_sw_timer_delete(local_reset_factory_timer_handle);
        local_reset_factory_timer_handle = NULL;
    }
}

STATIC VOID_T bs_timer_cb_local_reset_factory(TIMER_ID timer_id, VOID_T *arg)
{
    if (tdl_bs_ops.get_state(BUTTON_SNESOR_FUNCTION) == 0) {
        app_lock_log_info("send local reset factory event");
#if (configSUPORT_SLEEP_MODE)
        tuya_sleep_wakeup_handler(TRUE);
#endif
        tbl_lock_trigger_enter_local_reset_factory_status();
    }
}

STATIC VOID_T double_click_detect_timer_reset(VOID_T)
{
    if (double_click_detect_timer_handle == NULL) {
        tal_sw_timer_create(bs_timer_cb_double_click_detect, NULL, &double_click_detect_timer_handle);
    }

    if (double_click_detect_timer_handle == NULL) {
        global_err_log_info("create local reset factory timer failed");
        return;
    }
    
    double_click_detect_start_stu = 1;
    tal_sw_timer_start(double_click_detect_timer_handle, DOUBLE_CLICK_DETECT_TIMER_PERIOD, TAL_TIMER_ONCE);
}

STATIC VOID_T double_click_detect_timer_stop(VOID_T)
{
    if (double_click_detect_timer_handle != NULL) {
        tal_sw_timer_stop(double_click_detect_timer_handle);
        tal_sw_timer_delete(double_click_detect_timer_handle);
        double_click_detect_timer_handle = NULL;
        double_click_detect_start_stu = 0;
    }
}

STATIC VOID_T bs_timer_cb_double_click_detect(TIMER_ID timer_id, VOID_T *arg)
{
    smartlock_evt_param_t event = {
        .evt_class = SMARTLOCK_EVT_CLASS_BUTTON_SENSOR,
        .sub_evt = BS_SUB_EVT_PRESS_BUTTON_LOCK,
    };

    double_click_detect_start_stu = 0;
    tuya_smartlock_event_send(&event);
}

VOID_T tbl_lock_button_sensor_event_handler(smartlock_evt_param_t *event)
{
#if (configSUPORT_SLEEP_MODE)
    dev_lp_mgr_ops.wakeup_handler(FALSE);
#endif

    if (event->sub_evt == BS_SUB_EVT_MSG) {
        bs_msg_t *button_sensor_msg = (bs_msg_t *)&(event->button_sensor_msg);
        app_lock_log_info("rcv button sensor, bs_id->[%d] stu->[%d]", button_sensor_msg->pin_no, button_sensor_msg->button_action);

        /* PCBA产测: 按键按下上报 */
        extern BOOL_T pcba_test_is_active(VOID_T);
        extern BOOL_T pcba_test_button_test_active(VOID_T);
        if (pcba_test_is_active() && pcba_test_button_test_active() && button_sensor_msg->button_action == BUTTON_PUSH) {
            UINT8_T data[1];
            data[0] = 0x00;   /* 等待操作 */
            extern OPERATE_RET pcba_send_response(UINT8_T cmd, UINT8_T *data, UINT8_T len);
            pcba_send_response(0x05, data, 1);
            interactive_normal_voice_playback(SOUND_KEY_PRESS, 1);
            /* 上报完成, 恢复禁止 (外部变量) */
            extern BOOL_T s_button_test_active;
            s_button_test_active = FALSE;
        }
    }
}

#endif // (configUSE_BUTTON_SENSOR_MODULE)

