/**
 * @file custom_app_smartlock_deadbolt.c
 * @brief This is custom_app_smartlock_deadbolt file
 * @version 1.0
 * @date 2023-12-21
 *
 * @copyright Copyright 2023-2023 Tuya Inc. All Rights Reserved.
 *
 */

#include "tuya_smartlock_config.h"

// Different deadbolt lock solutions have different control and detection logic, so we extract the public interface,
// you can improve it according to the specific project plan
// [DBS]->[DEADBOLT_SENSOR]
// [DBSN]->[DEADBOLT_SENSOR_NUMBER]
// [DBSS]->[DEADBOLT_SENSOR_STATE]

#if (LATCH_TYPE_DEADBOLT && !SPLIT_LOCK_TYPE_MAIN_BOARD)
#include "tdl_lock_port.h"
#include "tbl_lock_include.h"

/***********************************************************************
 ********************* constant ( macro and enum ) *********************
 **********************************************************************/
#define DBSN_MOTOR_IDLE     ( 0 )   // deadbolt motor idle position sensor
#define DBSN_MOTOR_OPEN     ( 1 )
#define DBSN_MOTOR_CLOSE    ( 2 )

#define DBSS_APPROACH       ( 0 )   // detected approaching sensor
#define DBSS_RECEDE         ( 1 )

/***********************************************************************
 ********************* struct ******************************************
 **********************************************************************/


/***********************************************************************
 ********************* variable ****************************************
 **********************************************************************/


/***********************************************************************
 ********************* function ****************************************
 **********************************************************************/
VOID_T tbl_lock_deadbolt_sensor_event_handler(smartlock_evt_param_t *event)
{
    UINT8_T sensor_stu;
    UINT32_T sensor_no = event->dbs_msg.pin_no;

    sensor_stu = tdl_motor_ops.get_sensor_state(sensor_no);
    app_lock_log_info("dbs msg: %d, state: %d", sensor_no, sensor_stu);

    if (tysl_app_mgt_data.motor_direct) { // when the lock direction changes, swap the sensor signals for the lock position
        sensor_no = (sensor_no == DBSN_MOTOR_OPEN)? DBSN_MOTOR_CLOSE: (sensor_no == DBSN_MOTOR_CLOSE)? DBSN_MOTOR_OPEN: sensor_no;
        app_lock_log_info("motor direct changed, swap motor state");
    }

    if (sensor_no == DBSN_MOTOR_IDLE && sensor_stu == DBSS_RECEDE) { //motor return to the initial position
        if ((tysl_app_mgt_data.lock_stu.bits1.open_lock_process) || (tysl_app_mgt_data.lock_stu.bits1.close_lock_process)) {
            return;
        }

        if (tdl_motor_ops.get_speed()) {
            tbl_lock_brake_lock_immediately();
        }
        app_lock_log_info("motor state :idle");
    } else if (sensor_no == DBSN_MOTOR_OPEN && sensor_stu == DBSS_APPROACH) {
        app_lock_log_info("motor state :open");

        tysl_app_mgt_data.lock_stu.bits1.already_unlock = TRUE;
        tysl_app_mgt_data.lock_stu.bits1.already_locked = FALSE;
        if (!tysl_app_mgt_data.lock_stu.bits1.open_lock_process) {  // manully open lock
            interactive_manual_open_lock_success();

            if (tysl_app_mgt_data.autolock_stu) {
                app_lock_log_info("Manual mechanical lock opening, will auto close lock");
                extern motor_driving_paras_type moto_drv_paras;
                tbl_lock_set_motor_auto_reverse_duration(moto_drv_paras.sleep_duration);
            }
            return;
        }

        tbl_lock_sleep_lock_immediately();
        tbl_lock_motor_return_original_state(TRUE);
        tysl_app_mgt_data.lock_stu.bits1.open_lock_process = FALSE;
        tbl_lock_report_lock_status(STATE_TYPE_LOCK, tysl_app_mgt_data.lock_stu.bits1.already_unlock);
    } else if (sensor_no == DBSN_MOTOR_CLOSE && sensor_stu == DBSS_APPROACH) {
        app_lock_log_info("motor state :close");

        tysl_app_mgt_data.lock_stu.bits1.already_unlock = FALSE;
        tysl_app_mgt_data.lock_stu.bits1.already_locked = TRUE;
        tbl_lock_release_already_unlock_limit();
        if (!tysl_app_mgt_data.lock_stu.bits1.close_lock_process && tysl_app_mgt_data.autolock_stu) { //manully close lock
            app_lock_log_info("Manual mechanical close lock ");
            interactive_manual_close_lock_success();
            tbl_lock_set_motor_auto_reverse_duration(0);
            return;
        }

        interactive_automatic_lock_success();
        tbl_lock_sleep_lock_immediately();
        tbl_lock_motor_return_original_state(FALSE);
        tysl_app_mgt_data.lock_stu.bits1.close_lock_process = FALSE;
        tbl_lock_report_lock_status(STATE_TYPE_LOCK, tysl_app_mgt_data.lock_stu.bits1.already_unlock);
    }
    return;
}

BOOL_T tbl_lock_bs_deadbolt_is_allowed_close_lock(VOID_T)
{
    UINT8_T close_lock_stu;

    close_lock_stu = (tysl_app_mgt_data.motor_direct == 0)? \
                    tdl_motor_ops.get_sensor_state(DBSN_MOTOR_CLOSE): \
                    tdl_motor_ops.get_sensor_state(DBSN_MOTOR_OPEN);

    tbl_lock_log_info("close_lock_stu: %d", close_lock_stu);

    return (close_lock_stu == 0) ? FALSE : TRUE;
}

BOOL_T tbl_lock_bs_deadbolt_is_allowed_open_lock(VOID_T)
{
    UINT8_T open_lock_stu;

    open_lock_stu = (tysl_app_mgt_data.motor_direct != 0)? \
                    tdl_motor_ops.get_sensor_state(DBSN_MOTOR_CLOSE): \
                    tdl_motor_ops.get_sensor_state(DBSN_MOTOR_OPEN);

    tbl_lock_log_info("open_lock_stu: %d", open_lock_stu);
    return (open_lock_stu == 0)? FALSE: TRUE;
}

EUNM_LOCK_STATE tbl_lock_bs_deadbolt_get_lock_state(VOID_T)
{
    BOOL_T lock_stu;

    lock_stu = (tysl_app_mgt_data.motor_direct != 0)? \
                tdl_motor_ops.get_sensor_state(DBSN_MOTOR_OPEN): \
                tdl_motor_ops.get_sensor_state(DBSN_MOTOR_CLOSE);

    tbl_lock_log_info("current lock state:%d", lock_stu); //!< 0:close !0:open
    return !lock_stu;
}

#endif // (LATCH_TYPE_DEADBOLT)

