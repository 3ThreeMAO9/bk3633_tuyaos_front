/**
 * @file tbl_lock_operate_lock.c
 * @brief This is tbl_lock_operate_lock file
 * @version 1.0
 * @date 2021-09-10
 *
 * @copyright Copyright 2021-2023 Tuya Inc. All Rights Reserved.
 *
 */

#include "tbl_lock_include.h"

#if (!configLOCK_SPLIT_FORM_LOCK && !DEV_ROLE_AS_FITTING)
/***********************************************************************
 ********************* constant ( macro and enum ) *********************
 **********************************************************************/
#define MOTOR_PAUSE_PERIOD              ( 400 )

#define MOTOR_TIMER_ID_ROTATE_PERIOD    ( 0 )
#define MOTOR_TIMER_ID_AUTO_REVERSE     ( 1 )
#define MOTOR_TIMER_ID_PAUSE_PERIOD     ( 2 )

#if (MOTOR_SUPPORT_JAMMED_DETECT)
#define MEASURE_CURRENT_TIMER_USED_NUMS ( 1 )
#define MOTOR_TIMER_ID_MEASURE_CURRENT  ( 3 )
#else
#define MEASURE_CURRENT_TIMER_USED_NUMS ( 0 )
#endif

#define MOTOR_TIMER_NUMS                ( 3 + MEASURE_CURRENT_TIMER_USED_NUMS)

/***********************************************************************
 ********************* struct ******************************************
 **********************************************************************/


/***********************************************************************
 ********************* variable ****************************************
 **********************************************************************/
motor_driving_paras_type moto_drv_paras;
#if (LATCH_TYPE_DEADBOLT)
STATIC BOOL_T open_pause_stu = FALSE;
#endif
STATIC BOOL_T motor_switch_speed = MOTOR_ROTATE_SPEED;

#if (MOTOR_SUPPORT_JAMMED_DETECT)
measure_current_callback_t measure_current_cb = {
    .period  = 50,
    .handler = NULL,
};
#endif

STATIC VOID_T motor_timer_callback_rotate_timeout(TIMER_ID timer_id, VOID_T *arg);
STATIC VOID_T motor_timer_callback_auto_reverse_timeout(TIMER_ID timer_id, VOID_T *arg);
STATIC VOID_T motor_timer_callback_pause_period_timeout(TIMER_ID timer_id, VOID_T *arg);
#if (MOTOR_SUPPORT_JAMMED_DETECT)
STATIC VOID_T motor_timer_callback_measure_current_timeout(TIMER_ID timer_id, VOID_T *arg);
#endif

VOID_T *xMotorTimerHandle[MOTOR_TIMER_NUMS] = {NULL};
STATIC xTimeParas xMotorTimer[MOTOR_TIMER_NUMS] = {
    {(2000),       TAL_TIMER_ONCE,         0,         motor_timer_callback_rotate_timeout},
    {(60000),      TAL_TIMER_ONCE,         1,         motor_timer_callback_auto_reverse_timeout},
    {(2000),       TAL_TIMER_ONCE,         2,         motor_timer_callback_pause_period_timeout},
#if (MOTOR_SUPPORT_JAMMED_DETECT)
    {(100),        TAL_TIMER_CYCLE,        3,         motor_timer_callback_measure_current_timeout},
#endif
};

/***********************************************************************
 ********************* function ****************************************
 **********************************************************************/
#if (LATCH_TYPE_DEADBOLT)
OPERATE_RET tbl_dbs_send_msg_to_application(dbs_msg_t *msg)
{
    smartlock_evt_param_t event;

    event.evt_class = SMARTLOCK_EVT_CLASS_DBS;
    memcpy(&event.dbs_msg, msg, SIZEOF(dbs_msg_t));
    return tuya_smartlock_event_send(&event);
}

TUYA_WEAK_ATTRIBUTE VOID_T tbl_lock_deadbolt_sensor_event_handler(smartlock_evt_param_t *event)
{
    UINT8_T sensor_stu;
    UINT32_T sensor_no = event->dbs_msg.pin_no;

    sensor_stu = tdl_motor_ops.get_sensor_state(sensor_no);
    app_lock_log_info("dbs msg: %d, state: %d", sensor_no, sensor_stu);
}

TUYA_WEAK_ATTRIBUTE OPERATE_RET tbl_lock_deadbolt_pwrup_check_state(VOID_T)
{
    return OPRT_OK;
}

TUYA_WEAK_ATTRIBUTE BOOL_T tbl_lock_deadbolt_is_allowed_open_lock(VOID_T)
{
    return TRUE;
}

TUYA_WEAK_ATTRIBUTE BOOL_T tbl_lock_deadbolt_is_allowed_close_lock(VOID_T)
{
    return TRUE;
}

TUYA_WEAK_ATTRIBUTE EUNM_LOCK_STATE tbl_lock_deadbolt_get_lock_state(VOID_T)
{
    return LOCK_CLOSED;
}

TUYA_WEAK_ATTRIBUTE ENUM_DOOR_STU tbl_lock_deadbolt_get_door_state(VOID_T)
{
    return DOOR_STU_UNKNOW;
}

TUYA_WEAK_ATTRIBUTE OPERATE_RET tbl_lock_deadbolt_electronic_ctrl_custom_func(BOOL_T on_off)
{
    // For example, enable photoelectric switch power supply for detect.
    return OPRT_OK;
}

TUYA_WEAK_ATTRIBUTE OPERATE_RET tbl_lock_deadbolt_normal_jammed_handler(BOOL_T is_open_jammed)
{
    return OPRT_NOT_SUPPORTED;
}

TUYA_WEAK_ATTRIBUTE OPERATE_RET tbl_lock_deadbolt_self_calibrate_direct(BOOL_T on_off, \
                        UINT8_T rotate_direct, UINT32_T rotate_timeout)
{
    return OPRT_NOT_SUPPORTED;
}

TUYA_WEAK_ATTRIBUTE BOOL_T tbl_lock_deadbolt_get_self_calibrate_state(VOID_T)
{
    return FALSE;
}

TUYA_WEAK_ATTRIBUTE OPERATE_RET tbl_lock_deadbolt_self_calibrate_jammed_handler(VOID_T)
{
    return OPRT_NOT_SUPPORTED;
}

TUYA_WEAK_ATTRIBUTE OPERATE_RET tbl_lock_deadbolt_self_calibrate_timeout_handler(VOID_T)
{
    return OPRT_NOT_SUPPORTED;
}

TUYA_WEAK_ATTRIBUTE BOOL_T tbl_lock_deadbolt_is_need_manual_latchup(VOID_T)
{
    return FALSE;
}

TUYA_WEAK_ATTRIBUTE VOID_T tbl_lock_deadbolt_manual_latchup(VOID_T)
{

}

TUYA_WEAK_ATTRIBUTE VOID_T tbl_lock_deadbolt_manual_operate_handler(ENUM_MANUAL_OPERATE_LOCK_MODE action)
{

}

#endif

OPERATE_RET tbl_lock_operate_lock_create_related_timer(VOID_T)
{
    for (INT32_T id=0; id<MOTOR_TIMER_NUMS; id++) {
        tal_sw_timer_create(xMotorTimer[id].cb, NULL, &xMotorTimerHandle[id]);

        if (xMotorTimerHandle[id] == NULL) {
            tbl_lock_log_info("create common timer failed, timer id->[%d]\n", id);
            return OPRT_COM_ERROR;
        }
    }
    return OPRT_OK;
}

STATIC VOID_T motor_rotate_stop_timer_reset(UINT32_T ticks)
{
    INT32_T id = MOTOR_TIMER_ID_ROTATE_PERIOD;
    tal_sw_timer_start(xMotorTimerHandle[id], ticks, TAL_TIMER_ONCE);
}

STATIC VOID_T motor_rotate_stop_timer_stop(VOID_T)
{
    INT32_T id = MOTOR_TIMER_ID_ROTATE_PERIOD;
    tal_sw_timer_stop(xMotorTimerHandle[id]);
}

STATIC VOID_T motor_auto_reverse_timer_reset(UINT32_T ticks)
{
    INT32_T id = MOTOR_TIMER_ID_AUTO_REVERSE;
    tal_sw_timer_start(xMotorTimerHandle[id], ticks, TAL_TIMER_ONCE);
}

STATIC VOID_T motor_auto_reverse_timer_stop(VOID_T)
{
    INT32_T id = MOTOR_TIMER_ID_AUTO_REVERSE;
    tal_sw_timer_stop(xMotorTimerHandle[id]);
}

#if (LATCH_TYPE_DEADBOLT)
STATIC VOID_T lock_motor_pause_timer_reset(UINT32_T ticks)
{
    INT32_T id = MOTOR_TIMER_ID_PAUSE_PERIOD;
    tal_sw_timer_start(xMotorTimerHandle[id], ticks, TAL_TIMER_ONCE);
}
#endif

#if 0

STATIC VOID_T lock_motor_pause_timer_stop(VOID_T)
{
    INT32_T id = MOTOR_TIMER_ID_PAUSE_PERIOD;
    tal_sw_timer_stop(xMotorTimerHandle[id]);
}

#endif

#if (MOTOR_SUPPORT_JAMMED_DETECT)

OPERATE_RET tbl_lock_motor_measure_current_func_register(measure_current_callback_t *cb)
{
    if (cb != NULL) {
        measure_current_cb.period = (cb->period < 20) ? 20 : cb->period;
        measure_current_cb.handler = cb->handler;
    }

    return OPRT_OK;
}

STATIC VOID_T motor_rotate_measure_current_timer_reset(UINT32_T ticks)
{
    INT32_T id = MOTOR_TIMER_ID_MEASURE_CURRENT;
    tal_sw_timer_start(xMotorTimerHandle[id], ticks, TAL_TIMER_CYCLE);
}

STATIC VOID_T motor_rotate_measure_current_timer_stop(VOID_T)
{
    INT32_T id = MOTOR_TIMER_ID_MEASURE_CURRENT;
    tal_sw_timer_stop(xMotorTimerHandle[id]);
}

STATIC VOID_T motor_timer_callback_measure_current_timeout(TIMER_ID timer_id, VOID_T *arg)
{
    if (measure_current_cb.handler != NULL) {
        measure_current_cb.handler();
    }
}

#endif

STATIC VOID_T motor_timer_callback_rotate_timeout(TIMER_ID timer_id, VOID_T *arg)
{
    (VOID_T)(timer_id);
    tdl_motor_ops.brake();

    smartlock_evt_param_t event;
    event.evt_class = SMARTLOCK_EVT_CLASS_MOTOR;
    event.sub_evt = MOTOR_SUB_EVT_MOTOR_ROTATE_STOP;
    tuya_smartlock_event_send(&event);
}

STATIC VOID_T motor_timer_callback_auto_reverse_timeout(TIMER_ID timer_id, VOID_T *arg)
{
    (VOID_T)(timer_id);
    tbl_lock_log_info("motor_timer_callback_motor_reverse");

#if (LATCH_TYPE_DEADBOLT)
    if (DOOR_STU_OPENED == tbl_lock_deadbolt_get_door_state()) {
        tbl_lock_log_info("deadbolt door state opened, do not auto close lock");
        return;
    }
#endif

    if (tysl_app_mgt_data.autolock_stu != 0) {
#if (configSUPORT_SLEEP_MODE)
        dev_lp_mgr_ops.wakeup_handler(TRUE);
#endif
        smartlock_evt_param_t event;
        event.evt_class = SMARTLOCK_EVT_CLASS_MOTOR;
        event.sub_evt = MOTOR_SUB_EVT_MOTOR_AUTO_REVERSE;
        tuya_smartlock_event_send(&event);
    }
}

STATIC VOID_T motor_timer_callback_pause_period_timeout(TIMER_ID timer_id, VOID_T *arg)
{
    (VOID_T)(timer_id);

    smartlock_evt_param_t event;
    event.evt_class = SMARTLOCK_EVT_CLASS_MOTOR;
    event.sub_evt = MOTOR_SUB_EVT_MOTOR_ROTATE_PAUSE;
    tuya_smartlock_event_send(&event);
}

OPERATE_RET tbl_lock_motor_drv_param_update(motor_driving_paras_type *paras)
{
    moto_drv_paras.motor_type       = paras->motor_type;
    moto_drv_paras.forward_duration = paras->forward_duration;
    moto_drv_paras.reverse_duration = paras->reverse_duration;
    moto_drv_paras.sleep_duration   = paras->sleep_duration;

    tbl_lock_log_info("motor param update->[%d][%d][%d]", \
            moto_drv_paras.forward_duration, \
            moto_drv_paras.reverse_duration, \
            moto_drv_paras.sleep_duration);

    return OPRT_OK;
}

STATIC VOID_T motor_rotate_start(ENUM_ROTATE_DIR rotate_dir, UINT32_T duration, UINT8_T speed)    //dir1:forward dir0:reverse
{
#if (LATCH_TYPE_DEADBOLT)
    tbl_lock_deadbolt_electronic_ctrl_custom_func(TRUE);
#endif

#if (MOTOR_SUPPORT_JAMMED_DETECT)
    motor_rotate_measure_current_timer_reset(measure_current_cb.period);
#endif

    if (rotate_dir == tysl_app_mgt_data.motor_direct) {
        tdl_motor_ops.reverse(speed);
    } else {
        tdl_motor_ops.forward(speed);
    }
    tbl_lock_log_info("motor start, dir: %d, duration: %d, speed: %d", rotate_dir, duration, speed);
    motor_rotate_stop_timer_reset(duration);
}

VOID_T tbl_lock_lock_motor_reverse_immediately(VOID_T)
{
    motor_auto_reverse_timer_stop();
    motor_rotate_start(ROTATE_REVERSE, moto_drv_paras.reverse_duration, motor_switch_speed);

    tysl_app_mgt_data.lock_stu.bits1.close_lock_process = TRUE;
}

OPERATE_RET tbl_lock_set_motor_auto_reverse_duration(UINT32_T ticks)
{
    if (ticks == 0) {
        motor_auto_reverse_timer_stop();
    } else {
        // For example, after manually unlocking, it needs to automatically lock when auto-lock is enabled.
        motor_auto_reverse_timer_reset(ticks);
    }

    return OPRT_OK;
}

#if (SUPPORT_ADJUST_MOTOR_SPEED_BY_VBAT)
TUYA_WEAK_ATTRIBUTE OPERATE_RET tbl_lock_adjust_motor_speed(UINT8_T battery_percent)
{
    if (battery_percent < 25) {
        motor_switch_speed = 100;
    } else if (battery_percent <50) {
        motor_switch_speed = 90;
    } else if (battery_percent < 75) {
        motor_switch_speed = 80;
    } else {
        motor_switch_speed = 70;
    }
    tbl_lock_log_info("[weak] adjust the correlation between battery percent and motor speed according to the actual structure");
    return OPRT_OK;
}
#endif

OPERATE_RET tbl_lock_motor_control_custom(BOOL_T direct, UINT32_T duration)
{
    ENUM_ROTATE_DIR rotate_dir = (direct == 0) ? ROTATE_FOWARD : ROTATE_REVERSE;
    motor_rotate_start(rotate_dir, duration, motor_switch_speed);

    return OPRT_OK;
}

#if (LATCH_TYPE_DEADBOLT)
OPERATE_RET tbl_lock_motor_return_original_state(BOOL_T direct_open)
{
    tysl_app_mgt_data.lock_stu.bits1.return_original_stu = TRUE;
    open_pause_stu = direct_open;
    lock_motor_pause_timer_reset(MOTOR_PAUSE_PERIOD);
    tbl_lock_log_info("motor return original state[open_pause_stu]=%d", direct_open);

    return OPRT_OK;
}
#endif

OPERATE_RET tbl_lock_custom_open_lock_with_close(UINT32_T autolock_duration)
{
    motor_rotate_start(ROTATE_FOWARD, moto_drv_paras.forward_duration, motor_switch_speed);
    tysl_app_mgt_data.lock_stu.bits1.open_lock_process = TRUE;

    motor_auto_reverse_timer_reset(autolock_duration);

    return OPRT_OK;
}

#if (!LATCH_TYPE_DEADBOLT)

OPERATE_RET tbl_lock_lock_motor_control(ENUM_OPEN_LOCK_MODE control_mode)
{
    if (control_mode == CLOSE_LOCK_KEEP) {
        motor_rotate_start(ROTATE_REVERSE, moto_drv_paras.reverse_duration, motor_switch_speed);
        tysl_app_mgt_data.lock_stu.bits1.close_lock_process = TRUE;
    } else {
        motor_rotate_start(ROTATE_FOWARD, moto_drv_paras.forward_duration, motor_switch_speed);
        tysl_app_mgt_data.lock_stu.bits1.open_lock_process = TRUE;

        tbl_lock_log_info("open lock mode: %d[0_open_with_close], autolock stu: %d", control_mode, tysl_app_mgt_data.autolock_stu);
        if ((tysl_app_mgt_data.autolock_stu != 0) && (control_mode == OPEN_LOCK_WITH_CLOSE)) {
            motor_auto_reverse_timer_reset(moto_drv_paras.sleep_duration);
        }
    }

    return OPRT_OK;
}

#else

OPERATE_RET tbl_lock_lock_motor_control(ENUM_OPEN_LOCK_MODE control_mode)
{
    if (control_mode == CLOSE_LOCK_KEEP) {
        if (FALSE == tbl_lock_deadbolt_is_allowed_close_lock()) {
            tbl_lock_log_info("close lock, cur is closed already");

            //!< sync the latest doorlok status to front
#if ((SPLIT_CONTROL_VIA_PASSTHROUGH) && (SPLIT_CTRL_ROLE == SPLIT_CTRL_ROLE_COPROCESSOR))
            tbl_lock_split_ctrl_sync_doorlock_state(STATE_QUERY_SYNC, LOCK_CLOSED);
#endif
            return OPRT_COM_ERROR;
        }

        if (tysl_app_mgt_data.lock_stu.bits1.close_lock_process) {
            tbl_lock_log_info("close_lock_process ing");
            return OPRT_COM_ERROR;
        }

        //!< first stop auto reverse timer.
        // For example, while waiting for the automatic locking process a lock command is received.
        // At this point, it is possible for the automatic locking time to be reached during the locking process,
        // causing the lock to be activated again and resulting in logical confusion
        motor_auto_reverse_timer_stop();

        motor_rotate_start(ROTATE_REVERSE, moto_drv_paras.reverse_duration, motor_switch_speed);
        tysl_app_mgt_data.lock_stu.bits1.close_lock_process = TRUE;
    } else {
        if (tysl_app_mgt_data.lock_stu.bits1.close_lock_process) {
            tbl_lock_log_info("want open, but close_lock_process ing");
            return OPRT_COM_ERROR;
        }

        if (FALSE == tbl_lock_deadbolt_is_allowed_open_lock()) {
            tbl_lock_log_info("open lock, but deadbolt is not allowed open lock");

            //!< sync the latest doorlok status to front
#if ((SPLIT_CONTROL_VIA_PASSTHROUGH) && (SPLIT_CTRL_ROLE == SPLIT_CTRL_ROLE_COPROCESSOR))
            tbl_lock_split_ctrl_sync_doorlock_state(STATE_QUERY_SYNC, LOCK_OPENED);
#endif
            return OPRT_COM_ERROR;
        }

        motor_rotate_start(ROTATE_FOWARD, moto_drv_paras.forward_duration, motor_switch_speed);
        tysl_app_mgt_data.lock_stu.bits1.open_lock_process = TRUE;

        tbl_lock_log_info("open lock mode: %d[0_open_with_close], autolock stu: %d", control_mode, tysl_app_mgt_data.autolock_stu);
        if ((tysl_app_mgt_data.autolock_stu != 0) && (control_mode == OPEN_LOCK_WITH_CLOSE)) {
            motor_auto_reverse_timer_reset(moto_drv_paras.sleep_duration);
        }
    }

    return OPRT_OK;
}

#endif

OPERATE_RET tbl_lock_brake_lock_immediately(VOID_T)
{
    tdl_motor_ops.brake();
    motor_rotate_stop_timer_stop();

#if (MOTOR_SUPPORT_JAMMED_DETECT)
    motor_rotate_measure_current_timer_stop();
#endif

    tbl_lock_log_info("motor_rotate_brake_immediately");
    return OPRT_OK;
}

OPERATE_RET tbl_lock_sleep_lock_immediately(VOID_T)
{
    tdl_motor_ops.sleep();
    motor_rotate_stop_timer_stop();
#if (MOTOR_SUPPORT_JAMMED_DETECT)
    motor_rotate_measure_current_timer_stop();
#endif

    tbl_lock_log_info("motor_rotate_sleep_immediately");
    return OPRT_OK;
}

OPERATE_RET tbl_lock_jammed_protect_immediately(BOOL_T is_self_calibrate_mode)
{
    tbl_lock_brake_lock_immediately();

    smartlock_evt_param_t event;
    event.evt_class = SMARTLOCK_EVT_CLASS_MOTOR;
    event.sub_evt = (is_self_calibrate_mode) ? MOTOR_SUB_EVT_JAMMED_SELF_CALIBRATE : MOTOR_SUB_EVT_JAMMED_NORMAL;
    return tuya_smartlock_event_send(&event);
}

VOID_T tbl_lock_operate_lock_event_handler(smartlock_evt_param_t *event)
{
    smartlock_evt_param_t *common_evt = (smartlock_evt_param_t *)(event);

    switch (common_evt->sub_evt) {
        case MOTOR_SUB_EVT_MOTOR_ROTATE_STOP: {
            tbl_lock_log_info("motor rotate stop");
            tdl_motor_ops.brake();

            //!< if deadbolt, handle it with the same jammed logic.
#if (LATCH_TYPE_DEADBOLT)
            smartlock_evt_param_t pos_evt;
            pos_evt.evt_class = SMARTLOCK_EVT_CLASS_MOTOR;
            pos_evt.sub_evt = MOTOR_SUB_EVT_ROTATE_TIMEOUT;
            tuya_smartlock_event_send(&pos_evt);
#else
            tysl_app_mgt_data.lock_stu.bits1.open_lock_process = FALSE;
            tysl_app_mgt_data.lock_stu.bits1.close_lock_process = FALSE;
#endif
        } break;

        case MOTOR_SUB_EVT_MOTOR_AUTO_REVERSE: {
            tbl_lock_log_info("motor auto reverse");
            tbl_lock_release_already_unlock_limit();

#if (LATCH_TYPE_NORMAL)
            tbl_lock_report_lock_status(STATE_TYPE_LOCK, FALSE);
#endif
            /* push auto locked record */
            tbl_lock_record_push_closelock_record(CLOSE_LOCK_TYPE_AUTO_LOCK, 0xFF);

#if (HOMEKEY_ACCESS_ENABLE)
            lock_operation_event_t auto_lock_op_event = {
                .op_type = OP_TYPE_LOCK,
                .op_src  = OP_SRC_AUTO,
                .user_index = 1,
                .credential_nums = 0,
            };
            tbl_matter_sync_doorlock_operate_event(&auto_lock_op_event);
#endif

            tysl_app_mgt_data.lock_stu.bits1.close_lock_process = TRUE;
            motor_rotate_start(ROTATE_REVERSE, moto_drv_paras.reverse_duration, motor_switch_speed);
        } break;

#if (LATCH_TYPE_DEADBOLT)
        case MOTOR_SUB_EVT_ROTATE_TIMEOUT:
        case MOTOR_SUB_EVT_JAMMED_NORMAL: {
            //!< When a lock/unlock operation is performed and the stop condition
            // is still not met within the set motor rotation timeout period,
            // a corresponding protection mechanism is added.
            tbl_lock_log_info("motor rotate jammed/timeout");

            motor_auto_reverse_timer_stop();

            #if (MOTOR_SUPPORT_JAMMED_DETECT)
            motor_rotate_measure_current_timer_stop();
            #endif

            if (tysl_app_mgt_data.lock_stu.bits1.open_lock_process) {
                tbl_lock_motor_return_original_state(TRUE);
            }

            if (tysl_app_mgt_data.lock_stu.bits1.close_lock_process) {
                tbl_lock_motor_return_original_state(FALSE);
            }

            //!< still timeout during jammed protection.
            if (tysl_app_mgt_data.lock_stu.bits1.motor_jammed_process && \
                !tysl_app_mgt_data.lock_stu.bits1.open_lock_process && \
                !tysl_app_mgt_data.lock_stu.bits1.open_lock_process) {
                tbl_lock_log_info("motor_jammed_process failed");
                tysl_app_mgt_data.lock_stu.bits1.motor_jammed_process = FALSE;

                EUNM_LOCK_STATE doorlock_state = tbl_lock_deadbolt_get_lock_state();
#if ((SPLIT_CONTROL_VIA_PASSTHROUGH) && (SPLIT_CTRL_ROLE == SPLIT_CTRL_ROLE_COPROCESSOR))
                tbl_lock_split_ctrl_sync_doorlock_state(ELECTRONIC_OPERATE, LOCK_JAMMED | doorlock_state);
#endif
            }

            tysl_app_mgt_data.lock_stu.bits1.open_lock_process = FALSE;
            tysl_app_mgt_data.lock_stu.bits1.close_lock_process = FALSE;
        } break;

        case MOTOR_SUB_EVT_MOTOR_ROTATE_PAUSE: {
            tbl_lock_log_info("motor rotate pause time arrived");
            tysl_app_mgt_data.lock_stu.bits1.return_original_stu = FALSE;

//            ENUM_ROTATE_DIR rotate_dir = (open_pause_stu) ? ROTATE_REVERSE : ROTATE_FOWARD;
//            UINT32_T duration = (rotate_dir == ROTATE_REVERSE) ? moto_drv_paras.reverse_duration : moto_drv_paras.forward_duration;
//            motor_rotate_start(rotate_dir, duration, 40);

//            tbl_lock_bs_deadbolt_rotate_timeout_process(open_pause_stu, rotate_dir);

            tysl_app_mgt_data.lock_stu.bits1.motor_jammed_process = TRUE;
            tbl_lock_deadbolt_normal_jammed_handler(open_pause_stu);
        } break;

        case MOTOR_SUB_EVT_JAMMED_SELF_CALIBRATE: {
            tbl_lock_deadbolt_self_calibrate_jammed_handler();
        } break;

        case MOTOR_SUB_EVT_SELF_CALIBRATE_TIMEOUT: {
            tbl_lock_deadbolt_self_calibrate_timeout_handler();
        } break;
#endif
        default: {
        } break;
    }
}

#endif

