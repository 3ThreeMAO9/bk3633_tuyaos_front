/**
 * @file tbl_lock_pwd_local_add.c
 * @brief This is tbl_lock_pwd_local_add file
 * @version 1.0
 * @date 2021-09-10
 *
 * @copyright Copyright 2021-2023 Tuya Inc. All Rights Reserved.
 *
 */

#include "tbl_lock_pwd_local_add.h"
#include "tbl_lock_include.h"

#if (configUSE_PWD_MODULE)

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
OPERATE_RET tbl_lock_pwd_local_add_pwd(UINT8_T is_admin)
{
    UINT16_T ekeys_sn;

    tbl_lock_log_info("local add pwd, admin[%d]", is_admin);

    if (ADD_ERR_CAPACITY_FULL == tbl_lock_ekeys_find_unused_ekey_sn(OPEN_LOCK_TYPE_PWD, &ekeys_sn, is_admin)) {
        global_err_log_info("add pwd fail, ekeys capacity full");
        return OPRT_EXCEED_UPPER_LIMIT;
    }

#if (LATCH_TYPE_NORMAL)
    tysl_app_mgt_data.lock_stu.bits1.already_unlock = 0;
    tysl_app_mgt_data.lock_stu.bits1.already_locked = 1;
#endif

    tysl_app_mgt_data.pwd_add_admin_pending = is_admin;
    tysl_app_mgt_data.pwd_add_pwdsn = ekeys_sn;
    tysl_app_mgt_data.pwd_add_cur_stu = PWD_WORK_MODE_ADD;
    tysl_app_mgt_data.local_add_ekeys_condition = CONDITIONS_LOCAL;

    /* touch panel wakeup */
    tbl_lock_pwd_touch_panel_wakeup_immediately(30000);
    pwd_menu_item_callback = pwd_menu_item_local_add_pwd_cb;

    interactive_local_add_pwd_start();
    tbl_lock_log_info("please input pwd to add");

    return OPRT_OK;
}

OPERATE_RET tbl_lock_pwd_local_add_broken(VOID_T)
{
    if (tysl_app_mgt_data.pwd_add_cur_stu == PWD_WORK_MODE_ADD) {
        tbl_lock_ekeys_cancel_addition_process(OPEN_LOCK_TYPE_PWD, NULL, NULL);
        pwd_menu_item_callback = pwd_menu_item_match_callback;
        tbl_lock_pwd_reset_entry_pwd_temporary_cache();

        tbl_lock_log_info("pwd add broken, As link lost or app cancel");
    }
    return OPRT_OK;
}

VOID_T pwd_menu_item_local_add_pwd_cb(UINT8_T key)
{
    ENUM_ADD_EKEYS_ERR_RET err_code = ADD_ERR_NULL;
    UINT64_T calc_pwd = 0;

    if ((tysl_app_mgt_data.cur_key_len < MAX_INPUT_KEY_COUNT) && (key <= KEYPAD_SUPPORT_MAX_NUMS)) {
        tysl_app_mgt_data.cur_key_buf[tysl_app_mgt_data.cur_key_len] = key;
        tysl_app_mgt_data.cur_key_len++;

        interactive_touch_panel_pressed(key, 200);
        interactive_touch_panel_pressed_length(tysl_app_mgt_data.cur_key_len, FALSE);
        return;
    }

    if (key == APP_KEY_CANCEL) {
        if (tysl_app_mgt_data.cur_key_len) {
            interactive_touch_panel_pressed(key, 200);
            tbl_lock_pwd_reset_entry_pwd_temporary_cache();
            return;
        }

        tbl_lock_pwd_local_add_broken();
#if (configSUPPORT_DIGITAL_MENU)
        tbl_lock_menu_enroll_ekeys_finish_handler();
#endif
    } else if (key == APP_KEY_OK) {
        interactive_touch_panel_pressed(key, 200);

        if (tysl_app_mgt_data.cur_key_len == 0) //continue add, prevent link pressing
            return;

        /* storage password */
        if (tysl_app_mgt_data.cur_key_len < 4 || tysl_app_mgt_data.cur_key_len > MAX_PASSWORD_NUMBERS) {
            err_code = ADD_ERR_PWD_LEN;
        } else {
            for (INT32_T i=0; i<tysl_app_mgt_data.cur_key_len; i++) {
                calc_pwd <<= 4;
                calc_pwd |= tysl_app_mgt_data.cur_key_buf[(tysl_app_mgt_data.cur_key_len)-i-1];
            }

            if (calc_pwd == 0x654321) {
                err_code = ADD_ERR_WEAK_PWD;
            }

            tbl_lock_log_info("local add password: err_code=%d, pwd=[%x%08x] len=[%d]", err_code, (UINT32_T)(calc_pwd>>32), (UINT32_T)calc_pwd, tysl_app_mgt_data.cur_key_len);
        }

        if (err_code == ADD_ERR_NULL) {
#if (LOCAL_ADD_PWD_NEED_INPUT_TWICE)
            if (tysl_app_mgt_data.pwd_add_cur_stu != PWD_WORK_MODE_ADD_CONFIRM) {
                tysl_app_mgt_data.pwd_add_cur_stu = PWD_WORK_MODE_ADD_CONFIRM;
                tysl_app_mgt_data.pwd_add_calc_pwd = calc_pwd;
                tysl_app_mgt_data.pwd_add_key_len = tysl_app_mgt_data.cur_key_len;
                interactive_please_input_pwd_again();

                tbl_lock_pwd_reset_entry_pwd_temporary_cache();
                return;
            }

            if ((tysl_app_mgt_data.pwd_add_key_len != tysl_app_mgt_data.cur_key_len) ||\
                (tysl_app_mgt_data.pwd_add_calc_pwd != calc_pwd)) {
                interactive_two_pwds_inconsistent();
#if (configSUPPORT_DIGITAL_MENU)
                tbl_lock_menu_enroll_ekeys_finish_handler();
#endif

                tbl_lock_pwd_reset_entry_pwd_temporary_cache();
                return;
            }
#endif

            if (OPRT_OK == tbl_lock_ekeys_whether_repeat_pending(OPEN_LOCK_TYPE_PWD, calc_pwd, tysl_app_mgt_data.cur_key_len, NULL)) {
                err_code = ADD_ERR_REPEAT;

                interactive_add_pwd_failed_repeat();
#if (configSUPPORT_DIGITAL_MENU)
                tbl_lock_menu_enroll_ekeys_finish_handler();
#endif
                tbl_lock_dp_response_add_ekeys_stu(ADD_STEP_FAILED, ADD_STEP_FINISH, ADD_RET_REPEAT, ADD_RET_RSV);
                tbl_lock_log_info("local add pwd repeat!");
            } else {
                tbl_lock_ekeys_success_add_handler(OPEN_LOCK_TYPE_PWD, tysl_app_mgt_data.pwd_add_pwdsn, calc_pwd, tysl_app_mgt_data.cur_key_len);

                /* modify dev factory stu */
                tbl_lock_settings_exit_factory_mode();

                /* add success, reset pwd locking state */
                /* reset locking & unusable state */
                tbl_lock_ekeys_independent_clear_locking_info(OPEN_LOCK_TYPE_PWD);

                interactive_add_pwd_success(tysl_app_mgt_data.pwd_add_pwdsn,  tysl_app_mgt_data.pwd_add_admin_pending);

                tysl_app_mgt_data.pwd_add_cur_stu = PWD_WORK_MODE_MATCH;

                tbl_lock_log_info("local add ekeys condition: %d [0:null 1:local 2:remote]", tysl_app_mgt_data.local_add_ekeys_condition);
                if (tysl_app_mgt_data.local_add_ekeys_condition != CONDITIONS_LOCAL) {
                    tbl_lock_dp_response_add_ekeys_stu(ADD_STEP_FINISH, 0x00, ADD_RET_RSV, tysl_app_mgt_data.pwd_add_pwdsn);
                    pwd_menu_item_callback = pwd_menu_item_match_callback;
                    tbl_lock_pwd_touch_panel_sleep_immediately();
#if (configSUPPORT_DIGITAL_MENU)
                } else {
                    if (tysl_app_mgt_data.pwd_add_admin_pending && tysl_app_mgt_data.pwd_add_pwdsn == 1) {
                        tbs_menu_esc_current_menu(MENU_RETURN_ROOT);
                    } else {
                        tbl_lock_menu_enroll_ekeys_finish_handler();
                    }
#endif
                }
            }
        } else {
            interactive_add_pwd_failed();
            tbl_lock_dp_response_add_ekeys_stu(ADD_STEP_FAILED, ADD_STEP_FINISH, ADD_RET_FAILED, ADD_RET_RSV);

#if (configSUPPORT_DIGITAL_MENU)
            tbl_lock_menu_enroll_ekeys_finish_handler();
#endif
        }

        tbl_lock_pwd_reset_entry_pwd_temporary_cache();
    } else {
        global_err_log_info("input pwd num error");
    }

}

#endif

