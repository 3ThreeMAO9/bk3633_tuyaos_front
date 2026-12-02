/**
 * @file tbl_lock_button_sensor.c
 * @brief This is tbl_lock_button_sensor file
 * @version 1.0
 * @date 2021-09-10
 *
 * @copyright Copyright 2021-2023 Tuya Inc. All Rights Reserved.
 *
 */

#include "tuya_smartlock_config.h"

#if (configUSE_BUTTON_SENSOR_MODULE)

#include "tbl_lock_button_sensor.h"
#include "tbl_lock_operate_lock.h"
#include "tbl_lock_main.h"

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
OPERATE_RET tbl_bs_send_msg_to_application(bs_msg_t *msg)
{
    smartlock_evt_param_t event;

    event.evt_class = SMARTLOCK_EVT_CLASS_BUTTON_SENSOR;
    event.sub_evt = BS_SUB_EVT_MSG;
    memcpy(&event.button_sensor_msg, msg, SIZEOF(bs_msg_t));
    return tuya_smartlock_event_send(&event);
}

TUYA_WEAK_ATTRIBUTE VOID_T tbl_lock_button_sensor_event_handler(smartlock_evt_param_t *event)
{
    if (event->sub_evt == BS_SUB_EVT_MSG) {
        bs_msg_t *button_sensor_msg = (bs_msg_t *)&(event->button_sensor_msg);
        tbl_lock_log_info("rcv button sensor, bs_id->[%d] stu->[%d]", button_sensor_msg->pin_no, button_sensor_msg->button_action);

        switch (button_sensor_msg->pin_no) {
            // ...

            default:
                break;
        }
    } else {

    }
}

TUYA_WEAK_ATTRIBUTE OPERATE_RET tbl_lock_button_sensor_pwrup_check_state(VOID_T)
{
    return OPRT_OK;
}

TUYA_WEAK_ATTRIBUTE OPERATE_RET tbl_lock_button_sensor_init(VOID_T)
{
    return OPRT_OK;
}

#endif // (configUSE_BUTTON_SENSOR_MODULE)

