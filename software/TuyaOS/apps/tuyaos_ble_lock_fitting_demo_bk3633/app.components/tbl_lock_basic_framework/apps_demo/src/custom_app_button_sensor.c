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
#if (configUSE_M2M_MODULE)
#include "tuya_m2m_include.h"
#endif

/***********************************************************************
 ********************* constant ( macro and enum ) *********************
 **********************************************************************/
#define LOCAL_RESET_FACTORY_TIMER_PERIOD        ( 5000 )
#define ELECTRONIC_ANTI_LOCK_TIMER_PERIOD       ( 2000 )

/***********************************************************************
 ********************* struct ******************************************
 **********************************************************************/


/***********************************************************************
 ********************* variable ****************************************
 **********************************************************************/
STATIC VOID_T bs_timer_cb_local_reset_factory(TIMER_ID timer_id, VOID_T *arg);
STATIC TIMER_ID local_reset_factory_timer_handle = NULL;

#if (configSUPPORT_ELECT_ANTILOCK)
STATIC VOID_T bs_timer_cb_electronic_anti_lock(TIMER_ID timer_id, VOID_T *arg);
STATIC TIMER_ID electronic_anti_lock_timer_handle = NULL;
#endif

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
        dev_lp_mgr_ops.wakeup_handler(TRUE);
#endif
        tbl_lock_trigger_enter_local_reset_factory_status();
    }
}

#if (configSUPPORT_ELECT_ANTILOCK)
STATIC VOID_T electronic_anti_lock_timer_reset(VOID_T)
{
    if (electronic_anti_lock_timer_handle == NULL) {
        tal_sw_timer_create(bs_timer_cb_electronic_anti_lock, NULL, &electronic_anti_lock_timer_handle);
    }

    if (electronic_anti_lock_timer_handle == NULL) {
        global_err_log_info("create electronic anti lock timer failed");
        return;
    }

    tal_sw_timer_start(electronic_anti_lock_timer_handle, ELECTRONIC_ANTI_LOCK_TIMER_PERIOD, TAL_TIMER_ONCE);
}

STATIC VOID_T electronic_anti_lock_timer_stop(VOID_T)
{
    if (electronic_anti_lock_timer_handle != NULL) {
        tal_sw_timer_stop(electronic_anti_lock_timer_handle);
        tal_sw_timer_delete(electronic_anti_lock_timer_handle);
        electronic_anti_lock_timer_handle = NULL;
    }
}

STATIC VOID_T bs_timer_cb_electronic_anti_lock(TIMER_ID timer_id, VOID_T *arg)
{
    if (tdl_bs_ops.get_state(BUTTON_SENSOR_ELECTRIC_ANTI_LOCK) == 0) {
        smartlock_evt_param_t event = {
            .evt_class = SMARTLOCK_EVT_CLASS_BUTTON_SENSOR,
            .sub_evt = BS_SUB_EVT_ELECTRIC_ANTI_PRESSED,
        };

        tuya_smartlock_event_send(&event);
    }
}
#endif

VOID_T tbl_lock_button_sensor_event_handler(smartlock_evt_param_t *event)
{
#if (BUTTON_SENSOR_CHILD_LOCK || BUTTON_SENSOR_MACHINE_ANTI_LOCK || LATCH_TYPE_WITH_BUTTON_SENSOR)
    UINT8_T dp_data[4] = {0};
#endif

#if (configSUPORT_SLEEP_MODE)
    dev_lp_mgr_ops.wakeup_handler(TRUE);
#endif

    if (event->sub_evt == BS_SUB_EVT_MSG) {
        bs_msg_t *button_sensor_msg = (bs_msg_t *)&(event->button_sensor_msg);
        app_lock_log_info("rcv button sensor, bs_id->[%d] stu->[%d]", button_sensor_msg->pin_no, button_sensor_msg->button_action);

        switch (button_sensor_msg->pin_no) {
#if (BUTTON_SENSOR_TAMPER)
            case BUTTON_SENSOR_TAMPER: {
                /*if button tamper is pulled(actually released) event */
                if (button_sensor_msg->button_action == BUTTON_RELEASE) {

                } else if (button_sensor_msg->button_action == BUTTON_PUSH) {
                    if ((!tysl_app_mgt_data.lock_stu.bits1.tamper_alarm_stu) && (tysl_app_mgt_data.lock_stu.bits1.tamper_alarm_func)) {
                        app_lock_log_info("button sensor tamper alarm occured");
                        loop_alarm_stu_clear_cb();
                        tysl_app_mgt_data.lock_stu.bits1.tamper_alarm_stu = TRUE;

                        uint8_t alarm_stu = TRUE;
                        tbl_lock_storage_write_cfg_info(CFG_INFO_LOCK_TAMPER_ALARM_STU_ADDR, &alarm_stu, 1);

                        tbl_lock_record_push_alarm_record(ALARM_TAMPER_ALARM);
                        interactive_alarm_tamper_switch_broken();
                    }
                }
            } break;
#endif

#if (BUTTON_SNESOR_FUNCTION)
            case BUTTON_SNESOR_FUNCTION: {
                /* trigger start adv by key */
                if (button_sensor_msg->button_action == BUTTON_PUSH) {
                    local_reset_factory_timer_reset();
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

#if (BUTTON_SENSOR_FRONT_HANDLE)
            case BUTTON_SENSOR_FRONT_HANDLE: {
            } break;
#endif

#if (BUTTON_SENSOR_BACK_HANDLE)
            case BUTTON_SENSOR_BACK_HANDLE: {
                /* For example, push mechanical key unlock record */
                if (button_sensor_msg->button_action == BUTTON_PUSH) {
                    tbl_lock_record_push_auth_record(0xFF, AUTHENTICATION_TYPE_INSIDE_HANDLE, 0);

                    #if (configSUPPORT_GUARD_MODE)
                    if (tysl_app_mgt_data.guard_mode_stu && !tysl_app_mgt_data.lock_stu.bits1.guard_alarm_stu) {
                        /* guard mode enable, indoor unlock alarm and push record */
                        loop_alarm_stu_clear_cb();
                        tysl_app_mgt_data.lock_stu.bits1.guard_alarm_stu = TRUE;
                        tbl_lock_record_push_alarm_record(ALARM_GUARD_MODE_TRIGGER);

                        interactive_alarm_guard_mode();
                    }
                    #endif
                }
            } break;
#endif

#if (BUTTON_SENSOR_CHILD_LOCK)
            case BUTTON_SENSOR_CHILD_LOCK: {
                /* For example, sync latch state to app */
                dp_data[0] = (button_sensor_msg->button_action == BUTTON_RELEASE) ? (TRUE) : (FALSE);
                tbl_lock_dp_object_force_report(TRUE, TUYA_DP_STATUS_CHILD_LOCK_STU, DT_BOOL, dp_data, 1);
            } break;
#endif

#if (BUTTON_SENSOR_DOORBELL)
            case BUTTON_SENSOR_DOORBELL: {
                tbl_lock_doorbell_call_handler();
            } break;
#endif

#if (BUTTON_SENSOR_MACHINE_ANTI_LOCK && configSUPPORT_MECHANICAL_ANTILOCK)
            case BUTTON_SENSOR_MACHINE_ANTI_LOCK: {
                /* For example, sync indoor machine anti lock state to app */
                dp_data[0] = (button_sensor_msg->button_action == BUTTON_PUSH) ? (TRUE) : (FALSE);
                tysl_app_mgt_data.mechanical_anti_lock_stu = dp_data[0];
                tysl_app_mgt_data.lock_stu.bits1.safety_tongue_stu = TRUE;

                tbl_lock_dp_object_force_report(TRUE, TUYA_DP_STATUS_INDOOR_ANTI_LOCK_STU, DT_BOOL, dp_data, 1);
            } break;
#endif

#if (BUTTON_SENSOR_ELECTRIC_ANTI_LOCK && configSUPPORT_ELECT_ANTILOCK)
            case BUTTON_SENSOR_ELECTRIC_ANTI_LOCK: {
                if (button_sensor_msg->button_action == BUTTON_PUSH) {
                    electronic_anti_lock_timer_reset();
                } else if (button_sensor_msg->button_action == BUTTON_RELEASE) {
                    electronic_anti_lock_timer_stop();
                }
            } break;
#endif

#if (LATCH_TYPE_WITH_BUTTON_SENSOR)
#if (BUTTON_SENSOR_MAIN_LATCH_TONGUE)
            case BUTTON_SENSOR_MAIN_LATCH_TONGUE: {
                /* For example, sync main latch state to app */
                dp_data[0] = (button_sensor_msg->button_action == BUTTON_RELEASE) ? (TRUE) : (FALSE);
                tbl_lock_dp_object_force_report(TRUE, TUYA_DP_STATUS_LIFT_LATCH_STU, DT_BOOL, dp_data, 1);
            } break;
#endif

#if (BUTTON_SENSOR_OBLIQUE_TONGUE)
            case BUTTON_SENSOR_OBLIQUE_TONGUE: {
            } break;
#endif

#if (BUTTON_SENSOR_TRIANGLE_TONGUE)
            case BUTTON_SENSOR_TRIANGLE_TONGUE: {
                /* For example, sync latch state to app */
                dp_data[0] = (button_sensor_msg->button_action == BUTTON_PUSH) ? (DOOR_STU_CLOSED): (DOOR_STU_OPENED);
                tbl_lock_dp_object_report(TUYA_DP_STATUS_DOOR_STU, DT_ENUM, dp_data, 1);
            } break;
#endif

#if (BUTTON_SENSOR_SAFETY_TONGUE)
            case BUTTON_SENSOR_SAFETY_TONGUE: {
                /* For example, sync latch state to app */
                dp_data[0] = (button_sensor_msg->button_action == BUTTON_RELEASE) ? (TRUE) : (FALSE);
                tbl_lock_dp_object_force_report(TRUE, TUYA_DP_STATUS_SAFETY_TONGUE_STU, DT_BOOL, dp_data, 1);
            } break;
#endif

#if (BUTTON_SENSOR_MECHANICAL_KEY)
            case BUTTON_SENSOR_MECHANICAL_KEY: {
                /* For example, push mechanical key unlock record */
                if (button_sensor_msg->button_action == BUTTON_PUSH)
                    tbl_lock_record_push_auth_record(0xFF, AUTHENTICATION_TYPE_MECHANICAL_KEY, 0);
            } break;
#endif
#endif // (LATCH_TYPE_WITH_BUTTON_SENSOR)

            default:
                break;
        }
    } else if (event->sub_evt == BS_SUB_EVT_ELECTRIC_ANTI_PRESSED) {
#if (configSUPPORT_ELECT_ANTILOCK)
        UINT8_T anti_lock_stu = !tysl_app_mgt_data.electric_anti_lock_stu;

        tbl_lock_settings_elec_anti_lock_mode(anti_lock_stu);

        if (anti_lock_stu) {
            interactive_electronic_anti_lock_opened();
        } else {
            interactive_electronic_anti_lock_closed();
        }
#endif
    }
}

#if (!configPDL_SIMULATOR_ENABLE)
OPERATE_RET tbl_lock_button_sensor_pwrup_check_state(VOID_T)
{
    /* Tamper switch pending */
#if (BUTTON_SENSOR_TAMPER)
    if (tdl_bs_ops.get_state(BUTTON_SENSOR_TAMPER) == BUTTON_RELEASE) {
        // TODO .. YOUR JOBS
    }
#endif

#if (BUTTON_SENSOR_MACHINE_ANTI_LOCK && configSUPPORT_MECHANICAL_ANTILOCK)
    if (tdl_bs_ops.get_state(BUTTON_SENSOR_MACHINE_ANTI_LOCK) == BUTTON_RELEASE) {
        tysl_app_mgt_data.mechanical_anti_lock_stu = TRUE;
    }
#endif

    /* latch type is signal detection, power-up check all latch signal state */
#if (LATCH_TYPE_WITH_BUTTON_SENSOR)
#if (BUTTON_SENSOR_SAFETY_TONGUE)
    if (tdl_bs_ops.get_state(BUTTON_SENSOR_SAFETY_TONGUE) == BUTTON_RELEASE) {
        tysl_app_mgt_data.lock_stu.bits1.safety_tongue_stu = TRUE;
        // TODO .. YOUR JOBS
    }
#endif

#if (BUTTON_SENSOR_MAIN_LATCH_TONGUE)
    if (tdl_bs_ops.get_state(BUTTON_SENSOR_MAIN_LATCH_TONGUE) == BUTTON_RELEASE) {
        // TODO .. YOUR JOBS
    }
#endif
#endif

#if (LATCH_TYPE_WITH_BUTTON_SENSOR)
    // TODO .. YOUR JOBS
#endif

    return OPRT_OK;
}
#endif

INT32_T tbl_lock_button_sensor_init(VOID_T)
{
    return OPRT_OK;
}

#endif // (configUSE_BUTTON_SENSOR_MODULE)

