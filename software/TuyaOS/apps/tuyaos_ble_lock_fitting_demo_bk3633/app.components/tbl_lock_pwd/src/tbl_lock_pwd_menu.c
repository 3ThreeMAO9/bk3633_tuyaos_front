/**
 * @file tbl_lock_pwd_menu.c
 * @brief This is tbl_lock_pwd_menu file
 * @version 1.0
 * @date 2021-09-10
 *
 * @copyright Copyright 2021-2023 Tuya Inc. All Rights Reserved.
 *
 */

#include "tuya_smartlock_config.h"

#if (configSUPPORT_DIGITAL_MENU)
#include "tdl_lock_port.h"
#include "tbl_lock_include.h"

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
BOOL_T tbl_lock_pwd_enter_menu_auth_pending(ENUM_OPEN_LOCK_METHOD_TYPE auth_type, UINT8_T admin_stu)
{
    if (tysl_app_mgt_data.local_setting_stu.stage == 0) {
        return FALSE;
    }

    if (auth_type != AUTHENTICATION_TYPE_PWD && auth_type != AUTHENTICATION_TYPE_FP && auth_type != AUTHENTICATION_TYPE_NFC) {
        return FALSE;
    }

    if (tysl_app_mgt_data.lock_stu.bits1.lock_factory_stu) {
        /* directly enter adding the administrator password mode */
        tbs_menu_enter_menu(MENU_ID_ADD_ADMIN_USER);
        return TRUE;
    }

    if (!admin_stu) {
        interactive_user_auth_failed();
        return FALSE;
    }

    tbl_lock_ekeys_unified_clear_locking_info();

    tbl_lock_log_info("enter menu list");
    tbs_menu_enter_menu(ROOT_MENU);

    return TRUE;
}

VOID_T tbl_lock_menu_enroll_ekeys_finish_handler(VOID_T)
{
    if (tysl_app_mgt_data.local_add_ekeys_condition == CONDITIONS_LOCAL) {
        tbl_lock_ekeys_cancel_local_addition_ekeys();

        tbs_menu_esc_current_menu(MENU_RETURN_PRE);
    }
}

INT32_T tbl_lock_sched_event_intercept_in_digital_menu_mode(smartlock_evt_param_t *event)
{
    INT32_T intercept = 0;

    if (tbs_menu_get_menu_stu() == 0)
        return -1;

    if (event->evt_class == SMARTLOCK_EVT_CLASS_PWD) {
        if (event->sub_evt == PWD_SUB_EVT_MSG) {
            tbs_menu_input_refresh(event->pwd_msg.key_val);
        }
    } else if (event->evt_class == SMARTLOCK_EVT_CLASS_FP) {
        if (tysl_app_mgt_data.local_setting_stu.set_fp_stu) {
            tbs_menu_exit_menu_timer_reset(MENU_EXIT_DEFAULT_DURATION);
            return -1;
        }
    } else if (event->evt_class == SMARTLOCK_EVT_CLASS_NFC) {
        if (tysl_app_mgt_data.local_setting_stu.set_nfc_stu) {
            tbs_menu_exit_menu_timer_reset(MENU_EXIT_DEFAULT_DURATION);
            return -1;
        }
    } else {
        intercept = -1;
    }

    return intercept;
}

#endif // (configSUPPORT_DIGITAL_MENU)

