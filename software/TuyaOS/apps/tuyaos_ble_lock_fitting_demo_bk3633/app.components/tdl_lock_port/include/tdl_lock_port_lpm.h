/**
 * @file tdl_lock_port_lpm.h
 * @brief This is tdl_lock_port_lpm file
 * @version 1.0
 * @date 2021-09-10
 *
 * @copyright Copyright 2021-2023 Tuya Inc. All Rights Reserved.
 *
 */

#ifndef __TDL_LOCK_PORT_LPM_H__
#define __TDL_LOCK_PORT_LPM_H__

#include "tuya_cloud_types.h"
#include "tuya_error_code.h"

#ifdef __cplusplus
extern "C" {
#endif

/***********************************************************************
 ********************* constant ( macro and enum ) *********************
 **********************************************************************/
#define LP_MGR_DEFAULT_PARAM    \
    {                           \
        6000,                   \
        3000,                   \
        FALSE,                  \
        2000,                   \
    }

/***********************************************************************
 ********************* struct ******************************************
 **********************************************************************/
typedef struct {
    UINT32_T enter_sleep_default_period;
    UINT32_T not_allowed_wait_period;
    BOOL_T   need_sleep_mode_feed_wdt;
    UINT32_T feed_wdt_period;
} lp_mgr_param_t;

typedef struct {
    //!< The following functions need to be implemented by the user.
    BOOL_T (*sleep_allowed_check)(VOID_T);              // check whether allow to sleep
    OPERATE_RET (*enter_sleep_prepare_handler)(VOID_T); // before system goes to sleep mode, the function will be called.
    OPERATE_RET (*exit_sleep_prepare_handler)(VOID_T);  // after system wakes up from sleep mode, the function will be called.

     //!< The following functions has been implemented by SDK, so you don't need to pay attention to them.
    OPERATE_RET (*set_enter_sleep_ticks)(UINT32_T);
    OPERATE_RET (*stop_enter_sleep_ticks)(VOID_T);
    OPERATE_RET (*force_enter_sleep)(VOID_T);
    BOOL_T (*get_sleep_state)(VOID_T);

    //!< Function to enable or disable sleep mode functionality.
    OPERATE_RET (*set_sleep_enable)(BOOL_T enable);     // enable or disable entering sleep mode

    //!< system wake-up, such as GPIO interrupt. The process is as follows:
        // 1. execute wakeup_handler() function, tal_cpu_force_wakeup() + send event(PM_MGR_WAKEUP_EVENT)
        // 2. execute PM_MGR_WAKEUP_EVENT event, called lp_mgr_exit_sleep_prepare_handler() function to initialize some peripheral resources
    OPERATE_RET (*wakeup_handler)(BOOL_T );
    OPERATE_RET (*init)(lp_mgr_param_t *);
} dev_lp_mgr_ops_t;

/***********************************************************************
 ********************* variable ****************************************
 **********************************************************************/
extern dev_lp_mgr_ops_t dev_lp_mgr_ops;

/***********************************************************************
 ********************* function ****************************************
 **********************************************************************/
/**
 * @brief lp_mgr_wakeup_handler
 *
 * @param[in] is_irq_context_env:
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET lp_mgr_wakeup_handler(BOOL_T is_irq_context_env);

/**
 * @brief tuya_sleep_wakeup_handler
 *
 * @param[in] is_irq_context_env:
 *
 * @note： To keep the original function name, it is equivalent to the lp_mgr_wakeup_handler interface.
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tuya_sleep_wakeup_handler(BOOL_T is_irq_context_env);


#ifdef __cplusplus
}
#endif

#endif /* __TDL_LOCK_PORT_LPM_H__ */

