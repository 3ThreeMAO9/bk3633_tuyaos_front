/**
 * @file tbl_lock_pwd.h
 * @brief This is tbl_lock_pwd file
 * @version 1.0
 * @date 2021-09-10
 *
 * @copyright Copyright 2021-2023 Tuya Inc. All Rights Reserved.
 *
 */

#ifndef __TBL_LOCK_PWD_H__
#define __TBL_LOCK_PWD_H__

#include "tuya_cloud_types.h"
#include "tuya_error_code.h"

#include "tbl_lock_comm_def.h"

#ifdef __cplusplus
extern "C" {
#endif

/***********************************************************************
 ********************* constant ( macro and enum ) *********************
 **********************************************************************/
typedef enum {
    APP_KEY0 = 0,
    APP_KEY1,
    APP_KEY2,
    APP_KEY3,
    APP_KEY4,
    APP_KEY5,
    APP_KEY6,
    APP_KEY7,
    APP_KEY8,
    APP_KEY9,
    APP_KEY_CANCEL,         //!< * 0x0A
    APP_KEY_OK,             //!< # 0x0B
    APP_KEY_DBELL,          //!< Dooebell
    APP_KEY_GUARD,          //!< Guard button
    APP_KEY_CLOSE_LOCK,
    APP_KEY_OTHER,
    APP_KEY_NONE,
} ENUM_PRESS_KEY_VAL;

typedef enum {
    PWD_POINT_MATCH = 0,
    PWD_POINT_LOCAL_ADD_PWD,
} ENUM_PWD_POINT;

/***********************************************************************
 ********************* struct ******************************************
 **********************************************************************/
typedef VOID_T (*pwd_menu_callback)(UINT8_T);

/***********************************************************************
 ********************* variable ****************************************
 **********************************************************************/
extern pwd_menu_callback pwd_menu_item_callback;

/***********************************************************************
 ********************* function ****************************************
 **********************************************************************/
/**
 * @brief tbl_lock_pwd_touch_panel_sleep_immediately
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_pwd_touch_panel_sleep_immediately(VOID_T);

/**
 * @brief tbl_lock_pwd_touch_panel_wakeup_immediately
 *
 * @param[in] wakeup_period: wakeup_period
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_pwd_touch_panel_wakeup_immediately(UINT32_T wakeup_period);

/**
 * @brief tbl_lock_pwd_event_handler
 *
 * @param[in] *event: *event
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T tbl_lock_pwd_event_handler(smartlock_evt_param_t *event);

/**
 * @brief tbl_lock_pwd_delay_sleep_timer_reset
 *
 * @param[in] ticks: ticks
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_pwd_delay_sleep_timer_reset(UINT32_T ticks);

/**
 * @brief tbl_lock_pwd_item_callback_repoint
 *
 * @param[in] pwd_point: pwd_point
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_pwd_item_callback_repoint(ENUM_PWD_POINT pwd_point);

/**
 * @brief tbl_lock_pwd_reset_entry_pwd_temporary_cache
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_pwd_reset_entry_pwd_temporary_cache(VOID_T);

/**
 * @brief tbl_lock_pwd_quick_func_with_comfirm
 *
 * @param[in] *input_code: *input_code
 * @param[in] input_len: input_len
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_pwd_quick_func_with_comfirm(UINT8_T *input_code, UINT8_T input_len);

/**
 * @brief tbl_lock_pwd_quick_func_without_comfirm
 *
 * @param[in] *input_code: *input_code
 * @param[in] input_len: input_len
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_pwd_quick_func_without_comfirm(UINT8_T *input_code, UINT8_T input_len);

/**
 * @brief tbl_lock_pwd_quick_func_without_comfirm
 *
 * @param[in] *input_code: *input_code
 * @param[in] input_len: input_len
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T pwd_menu_item_match_callback(UINT8_T key);

/**
 * @brief tbl_lock_pwd_comm_init
 *
 * @param[in] *input_code: *input_code
 * @param[in] input_len: input_len
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_pwd_comm_init(UINT16_T max_pwdsn, UINT8_T max_virtual_num, UINT8_T pwd_max_len);

/**
 * @brief tbl_touch_send_msg_to_application
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_touch_send_msg_to_application(pwd_msg_t *pwd_msg);


#ifdef __cplusplus
}
#endif

#endif /* __TBL_LOCK_PWD_H__ */
