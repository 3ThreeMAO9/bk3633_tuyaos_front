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
        if (pcba_test_is_active() && button_sensor_msg->button_action == BUTTON_PUSH) {
            UINT8_t data[2];
            data[0] = 0x02;   /* 等待操作 */
            data[1] = button_sensor_msg->pin_no;
            extern OPERATE_RET pcba_send_response(UINT8_T cmd, UINT8_T *data, UINT8_T len);
            extern UINT8_T PCBA_CMD_BUTTON;
            pcba_send_response(PCBA_CMD_BUTTON, data, 2);
        }

        switch (button_sensor_msg->pin_no) {
#if (BUTTON_SNESOR_FUNCTION)
            case BUTTON_SNESOR_FUNCTION: {
                /* trigger start adv by key */
                if (button_sensor_msg->button_action == BUTTON_PUSH) {
                    local_reset_factory_timer_reset();
                    // smartlock_evt_param_t event;
                    // event.evt_class = SMARTLOCK_EVT_CLASS_BUTTON_SENSOR;
                    
                    // if (double_click_detect_start_stu == 0) {
                    //     double_click_detect_timer_reset();
                    //     event.sub_evt = BS_SUB_EVT_PRESS_BUTTON_CONNECT;
                    // } else {
                    //     event.sub_evt = BS_SUB_EVT_PRESS_BUTTON_UNLOCK;

                    //     double_click_detect_timer_stop();
                    //     double_click_detect_start_stu = 0;
                    // }
                    // tuya_smartlock_event_send(&event);
                } else if (button_sensor_msg->button_action == BUTTON_RELEASE) {
                    local_reset_factory_timer_stop();

                    /* current status is local reset factory, so binding ignore */
                    if (tysl_app_mgt_data.local_reset_factory_stage == KEY_LONG_PRESSED || \
                        tysl_app_mgt_data.local_reset_factory_stage == ADMIN_PERMIT_AUTH) {
                        app_lock_log_info("local reset factory stage: %d", tysl_app_mgt_data.local_reset_factory_stage);
                        return;
                    }

                    tbl_lock_trigger_enter_binding_network_status();
                }
            } break;
#endif

#if (BUTTON_SENSOR_DOORBELL)
            case BUTTON_SENSOR_DOORBELL:
                // used this button sensor as bluetooth key.
                if (button_sensor_msg->button_action == BUTTON_PUSH) {
                    #if (TUYA_BLE_CENTRAL_ENABLE)
                    // pending permission
                    TYSL_EKEYS_ATTR_ERR_CODE ret = tbl_lock_fitting_get_btkey_timeliness_attr();
                    app_lock_log_info("btkey attr permission = %d", ret);
                    if (ret == EKEYS_ATTR_VERIFY_PASS) {
                        if (tysl_app_mgt_data.fitting_open_lock_policy == 0 && \
                            tbl_blec_bond_info_get_paired_nb(NULL) >= 2) {
                            UINT8_T need_multiple_open = TRUE;
                            tbl_lock_fitting_blec_app_set_info(FIELD_MULTIPLE_OPEN_FLAG, &need_multiple_open);
                        }
                        
                        tuya_smartlock_operate_doorlock(TRUE, OPEN_LOCK_WITH_CLOSE, AUTHENTICATION_TYPE_BTKEY, 0);
                        tbl_lock_push_auth_record_policy(0xFF, AUTHENTICATION_TYPE_BTKEY, 0);
                    }
                    #endif
                } else if (button_sensor_msg->button_action == BUTTON_RELEASE) {

                }
                break;
#endif
            
            default:
                break;
        }
    } else if (event->sub_evt == BS_SUB_EVT_PRESS_BUTTON_CONNECT || \
               event->sub_evt == BS_SUB_EVT_PRESS_BUTTON_UNLOCK || \
               event->sub_evt == BS_SUB_EVT_PRESS_BUTTON_LOCK) {
#if (configSUPORT_SLEEP_MODE)
        dev_lp_mgr_ops.wakeup_handler(FALSE);
#endif

#if (TUYA_BLE_CENTRAL_ENABLE)
        // pending permission
        TYSL_EKEYS_ATTR_ERR_CODE ret = tbl_lock_fitting_get_btkey_timeliness_attr();
        app_lock_log_info("btkey attr permission = %d", ret);
        if (ret == EKEYS_ATTR_VERIFY_PASS) {
            if (tysl_app_mgt_data.fitting_open_lock_policy == 0 && \
                tbl_blec_bond_info_get_paired_nb(NULL) >= 2) {
                UINT8_T need_multiple_open = TRUE;
                tbl_lock_fitting_blec_app_set_info(FIELD_MULTIPLE_OPEN_FLAG, &need_multiple_open);
                app_lock_log_info("btkey multiple open mode");
            }

            if (event->sub_evt == BS_SUB_EVT_PRESS_BUTTON_CONNECT) {
                app_lock_log_info("press button connect");
                tbl_lock_fitting_blec_app_pre_connect_req();
            } else if (event->sub_evt == BS_SUB_EVT_PRESS_BUTTON_UNLOCK) {
                app_lock_log_info("press button unlock");
                tbl_lock_push_auth_record_policy(0xFF, AUTHENTICATION_TYPE_BTKEY, 0);
                tuya_smartlock_operate_doorlock(TRUE, OPEN_LOCK_WITH_CLOSE, AUTHENTICATION_TYPE_BTKEY, 0);
            } else if (event->sub_evt == BS_SUB_EVT_PRESS_BUTTON_LOCK) {
                app_lock_log_info("press button lock");
                tbl_lock_record_push_closelock_record(CLOSE_LOCK_TYPE_BLE_PARTS, 0xFF);
                tuya_smartlock_operate_doorlock(TRUE, CLOSE_LOCK_KEEP, AUTHENTICATION_TYPE_BTKEY, 0);
            } else {
                // do nothing
            }
        }
#endif
    }
}

#endif // (configUSE_BUTTON_SENSOR_MODULE)

