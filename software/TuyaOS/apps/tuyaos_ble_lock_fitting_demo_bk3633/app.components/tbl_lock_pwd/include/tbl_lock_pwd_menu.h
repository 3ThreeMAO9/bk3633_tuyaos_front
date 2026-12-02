/**
 * @file tbl_lock_pwd_menu.h
 * @brief This is tbl_lock_pwd_menu file
 * @version 1.0
 * @date 2021-09-10
 *
 * @copyright Copyright 2021-2023 Tuya Inc. All Rights Reserved.
 *
 */

#ifndef __TBL_LOCK_PWD_MENU_H__
#define __TBL_LOCK_PWD_MENU_H__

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
    FUNC_CODE_DEFAULT = 0,

    FUNC_CODE_SETTING_MOTOR_RIGHT   = 1,    //!< Open the door on the right
    FUNC_CODE_SETTING_MOTOR_LEFT    = 2,    //!< Open the door on the left
    FUNC_CODE_RST_FACTORY           = 999,  //!< Only used for debug
} ENUM_FUNC_CODE;

/***********************************************************************
 ********************* struct ******************************************
 **********************************************************************/


/***********************************************************************
 ********************* variable ****************************************
 **********************************************************************/


/***********************************************************************
 ********************* function ****************************************
 **********************************************************************/

/**
 * @brief tbl_lock_sched_event_intercept_in_digital_menu_mode
 *
 * @param[in] key: key
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
INT32_T tbl_lock_sched_event_intercept_in_digital_menu_mode(smartlock_evt_param_t *event);

/**
 * @brief tbl_lock_menu_enroll_ekeys_finish_handler
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T tbl_lock_menu_enroll_ekeys_finish_handler(VOID_T);

/**
 * @brief tbl_lock_pwd_enter_menu_auth_pending
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
BOOL_T tbl_lock_pwd_enter_menu_auth_pending(ENUM_OPEN_LOCK_METHOD_TYPE auth_type, UINT8_T admin_stu);


#ifdef __cplusplus
}
#endif

#endif /* __TBL_LOCK_PWD_MENU_H__ */

