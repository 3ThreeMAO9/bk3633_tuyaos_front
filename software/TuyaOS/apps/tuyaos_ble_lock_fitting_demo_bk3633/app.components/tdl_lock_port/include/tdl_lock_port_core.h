/**
 * @file tdl_lock_port_core.h
 * @brief This is tdl_lock_port_core file
 * @version 1.0
 * @date 2021-09-10
 *
 * @copyright Copyright 2021-2023 Tuya Inc. All Rights Reserved.
 *
 */

#ifndef __TDL_LOCK_PORT_CORE_H__
#define __TDL_LOCK_PORT_CORE_H__

#include "tuya_smartlock_config.h"
#include "tbl_lock_comm_def.h"
#include "tbl_lock_comm.h"
#include "tal_sw_timer.h"
#include "tal_bluetooth.h"
#include "tal_memory.h"
#include "tal_system.h"
#include "tal_utc.h"
#include "tal_rtc.h"
#include "tal_util.h"
#include "tal_log.h"
#include "tal_gpio.h"
#include "tal_uart.h"
#include "tal_adc.h"
#include "tal_pwm.h"
#include "tal_i2c.h"
#include "tal_spi.h"

#include "tuya_ble_type.h"
#include "tuya_ble_port.h"
#include "tuya_ble_log.h"
#include "tuya_ble_api.h"
#include "tuya_ble_main.h"
#include "tuya_ble_type.h"
#include "tuya_ble_mem.h"
#include "tuya_cloud_types.h"
#include "tuya_ble_event.h"
#include "tuya_ble_queue.h"
#include "tuya_ble_secure.h"
#include "tuya_ble_storage.h"
#include "tuya_ble_data_handler.h"
#include "tuya_ble_event_handler.h"
#include "tuya_ble_mutli_tsf_protocol.h"
#include "tuya_ble_product_test.h"
#include "tuya_ble_sdk_version.h"

#ifdef __cplusplus
extern "C" {
#endif

/***********************************************************************
 ********************* constant ( macro and enum ) *********************
 **********************************************************************/
/**@brief Level log config. */
#if (TFM_LOCK_LOG_ENABLE)
    #define tfm_lock_log_info(...)              TAL_PR_INFO(__VA_ARGS__)
    #define tfm_lock_log_hexdump_info(...)      TAL_PR_HEXDUMP_INFO(__VA_ARGS__)
#else
    #define tfm_lock_log_info(...)
    #define tfm_lock_log_hexdump_info(...)
#endif

#if (TBL_LOCK_LOG_ENABLE)
    #define tbl_lock_log_info(...)              TAL_PR_INFO(__VA_ARGS__)
    #define tbl_lock_log_hexdump_info(...)      TAL_PR_HEXDUMP_INFO(__VA_ARGS__)
#else
    #define tbl_lock_log_info(...)
    #define tbl_lock_log_hexdump_info(...)
#endif

#if (TAPP_LOCK_LOG_ENABLE)
    #define app_lock_log_info(...)              TAL_PR_INFO(__VA_ARGS__)
    #define app_lock_log_hexdump_info(...)      TAL_PR_HEXDUMP_INFO(__VA_ARGS__)
#else
    #define app_lock_log_info(...)
    #define app_lock_log_hexdump_info(...)
#endif

#if (TBL_LIB_LOG_ENABLE)
    #define tbl_lib_log_info(...)               TAL_PR_INFO(__VA_ARGS__)
    #define tbl_lib_log_hexdump_info(...)       TAL_PR_HEXDUMP_INFO(__VA_ARGS__)
#else
    #define tbl_lib_log_info(...)
    #define tbl_lib_log_hexdump_info(...)
#endif

#if (TUYA_GLOBAL_ERR_LOG_ENABLE)
    #define global_err_log_info(...)            TAL_PR_ERR(__VA_ARGS__)
    #define global_err_log_hexdump_info(...)    TAL_PR_HEXDUMP_ERR(__VA_ARGS__)
#else
    #define global_err_log_info(...)
    #define global_err_log_hexdump_info(...)
#endif

#define TUYA_LOCK_CHECK_PARAM(x, y)\
do{\
    if ((x) != (y)) {\
        global_err_log_info("%s param err %d %d", __func__, x, y);\
        return;\
    }\
}while (0)

#define TUYA_LOCK_CHECK_NULL(x)\
do{\
    if (NULL == (x)) {\
        global_err_log_info("%s malloc failed.", __func__);\
        return;\
    }\
}while (0)

#define TUYA_LOCK_CHECK_NULL_RETURN(x, y)\
do{\
    if (NULL == (x)) {\
        global_err_log_info("%s malloc failed.", __func__);\
        return (y);\
    }\
}while (0)

/***********************************************************************
 ********************* struct ******************************************
 **********************************************************************/
typedef VOID_T (*app_sched_event_handler_t)(INT32_T evt_id, VOID_T *data);

typedef VOID_T (*app_timer_timeout_handler_t)(VOID_T *p_context);

typedef INT32_T (*fp_send_msg_to_app_func)(bm_msg_t *);
typedef INT32_T (*nfc_send_msg_to_app_func)(nfc_msg_t *);
typedef INT32_T (*touch_send_msg_to_app_func)(pwd_msg_t *);
typedef INT32_T (*bs_send_msg_to_app_func)(bs_msg_t *);

#pragma pack(1)
typedef struct {
    UINT32_T len;
    UINT8_T  data[];
} sched_event_data_t;
#pragma pack()

#pragma pack(1)
typedef struct {
    UINT32_T period;
    TIMER_TYPE type;
    INT32_T id;
    VOID_T (*cb)(VOID_T *, VOID_T *);
} xTimeParas;
#pragma pack()

typedef struct {
    fp_send_msg_to_app_func     fp_send_msg;
    nfc_send_msg_to_app_func    nfc_send_msg;
    touch_send_msg_to_app_func  touch_send_msg;
    bs_send_msg_to_app_func     bs_send_msg;
} tysl_send_msg_to_app_func_t;

/***********************************************************************
 ********************* variable ****************************************
 **********************************************************************/


/***********************************************************************
 ********************* function ****************************************
 **********************************************************************/
/**
 * @brief tuya_smartlock_sched_event_send_only_evt
 *
 * @param[in] sched_event: sched_event
 * @param[in] sched_event_handler: sched_event_handler
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
INT32_T tuya_smartlock_sched_event_send_only_evt(INT32_T sched_event, app_sched_event_handler_t sched_event_handler);

/**
 * @brief tuya_smartlock_sched_event_send_with_data
 *
 * @param[in] sched_event: sched_event
 * @param[in] *p_data: *p_data
 * @param[in] len: len
 * @param[in] sched_event_handler: sched_event_handler
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
INT32_T tuya_smartlock_sched_event_send_with_data(INT32_T sched_event, VOID_T *p_data, UINT16_T len, app_sched_event_handler_t sched_event_handler);


#ifdef __cplusplus
}
#endif

#endif /* __TDL_LOCK_PORT_CORE_H__ */

