/**
 * @file tdl_lock_port_core.c
 * @brief This is tdl_lock_port_core file
 * @version 1.0
 * @date 2021-09-10
 *
 * @copyright Copyright 2021-2023 Tuya Inc. All Rights Reserved.
 *
 */

#include "tdl_lock_port_core.h"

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
INT32_T tuya_smartlock_sched_event_send_only_evt(INT32_T sched_event, app_sched_event_handler_t sched_event_handler)
{
    tuya_ble_custom_evt_t custom_evt;

    custom_evt.evt_id = sched_event;
    custom_evt.data = NULL;
    custom_evt.custom_event_handler = sched_event_handler;

    return tuya_ble_custom_event_send(custom_evt);
}

INT32_T tuya_smartlock_sched_event_send_with_data(INT32_T sched_event, VOID_T *p_data, UINT16_T len, app_sched_event_handler_t sched_event_handler)
{
    tuya_ble_custom_evt_t custom_evt;

    sched_event_data_t *sched_data = tal_malloc(SIZEOF(sched_event_data_t) + len);
    TUYA_LOCK_CHECK_NULL_RETURN(sched_data, -1);

    sched_data->len = len;
    memcpy(sched_data->data, p_data, len);

    custom_evt.evt_id = sched_event;
    custom_evt.data = sched_data;
    custom_evt.custom_event_handler = sched_event_handler;

    if (tuya_ble_custom_event_send(custom_evt) != 0) {
        tal_free((UINT8_T *)sched_data);
        return -1;
    }

    return 0;
}

