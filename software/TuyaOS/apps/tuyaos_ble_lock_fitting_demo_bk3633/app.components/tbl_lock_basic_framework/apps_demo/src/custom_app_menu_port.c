/**
 * @file custom_app_menu_port.c
 * @brief This is custom_app_menu_port file
 * @version 1.0
 * @date 2021-09-10
 *
 * @copyright Copyright 2021-2023 Tuya Inc. All Rights Reserved.
 *
 */

#include "tuya_smartlock_config.h"

#if (configUSE_PWD_MODULE && configSUPPORT_DIGITAL_MENU)
#include "custom_app_menu_port.h"
#include "custom_app_menu_page.h"
#include "tbl_lock_include.h"

/***********************************************************************
 ********************* constant ( macro and enum ) *********************
 **********************************************************************/
#if (configPDL_SIMULATOR_ENABLE)
#define MENU_SIMULATOR_INFO(...)              tfm_lock_simulator_sync_vital_information(__VA_ARGS__)
#else
#define MENU_SIMULATOR_INFO(...)
#endif

/***********************************************************************
 ********************* struct ******************************************
 **********************************************************************/
typedef struct __voice_explain_t {
    ENUM_AUDIO_PLAYBACK_SOUND_ORDER voice;
    CHAR_T* strs;
} voice_explain_t;

/***********************************************************************
 ********************* variable ****************************************
 **********************************************************************/
CONST menu_node_t MenuNodes[APP_MENU_NODES_COUNT] = {
    {MENU_ID_ADD_USER,                  MENU_LIST_ID_ADD_USER,                  SOUND_ADD_USER,         NULL},
    {MENU_ID_ADD_ADMIN_USER,            MENU_LIST_ID_ADD_ADMIN_USER,            SOUND_ADD_ADMIN_USER,   &page_local_add_ekeys},
    {MENU_ID_ADD_NORMAL_USER,           MENU_LIST_ID_ADD_NORMAL_USER,           SOUND_ADD_NORMAL_USER,  &page_local_add_ekeys},

    {MENU_ID_DEL_USER,                  MENU_LIST_ID_DEL_USER,                  SOUND_DEL_USER,         NULL},

    {MENU_ID_DELETE_BY_NUMBER,          MENU_LIST_ID_DELETE_BY_NUMBER,          SOUND_DELETE_BY_NUMBER, NULL},
    {MENU_ID_DELETE_PWD_BY_NUMBER,      MENU_LIST_ID_DELETE_PWD_BY_NUMBER,      SOUND_DELETE_PWD,       &page_delete_open_type_by_number},
    {MENU_ID_DELETE_FP_BY_NUMBER,       MENU_LIST_ID_DELETE_FP_BY_NUMBER,       SOUND_DELETE_FP,        &page_delete_open_type_by_number},
    {MENU_ID_DELETE_CARD_BY_NUMBER,     MENU_LIST_ID_DELETE_CARD_BY_NUMBER,     SOUND_DELETE_CARD,      &page_delete_open_type_by_number},

    {MENU_ID_DELETE_BY_IDENTIFY,        MENU_LIST_ID_DELETE_BY_IDENTIFY,        SOUND_DELETE_BY_IDENTIFY, &page_delete_open_type_by_identify},

    {MENU_ID_SYSTEM_SETTING,            MENU_LIST_ID_SYSTEM_SETTING,            SOUND_SYSTEM_SETTING,       NULL},
    {MENU_ID_DOOR_SETTING,              MENU_LIST_ID_DOOR_SETTING,              SOUND_FUNCTION_SETTING,    NULL},
    {MENU_ID_KEEP_OPEN,                 MENU_LIST_ID_KEEP_OPEN,                 SOUND_KEEP_OPEN_MODE,     NULL},
    {MENU_ID_KEEP_OPEN_ON,              MENU_LIST_ID_KEEP_OPEN_ON,              SOUND_KEEP_OPEN_MODE_ON,         &page_set_open_keep_on},
    {MENU_ID_KEEP_OPEN_OFF,             MENU_LIST_ID_KEEP_OPEN_OFF,             SOUND_KEEP_OPEN_MODE_OFF,        &page_set_close_keep_on},
    {MENU_ID_COMBINE_AUTH_MODE,         MENU_LIST_ID_COMBINE_AUTH_MODE,         SOUND_COMBINE_AUTH_MODE,    NULL},
    {MENU_ID_COMBINE_AUTH_MODE_OFF,     MENU_LIST_ID_COMBINE_AUTH_MODE_OFF,     SOUND_SINGLE_AUTH_MODE,     &page_set_verify_mode},
    {MENU_ID_COMBINE_AUTH_MODE_FP_PWD,  MENU_LIST_ID_COMBINE_AUTH_MODE_FP_PWD,  SOUND_COMBINE_FP_PWD,       &page_set_verify_mode},
    {MENU_ID_COMBINE_AUTH_MODE_FP_NFC,  MENU_LIST_ID_COMBINE_AUTH_MODE_FP_NFC,  SOUND_COMBINE_FP_CARD,      &page_set_verify_mode},
    {MENU_ID_COMBINE_AUTH_MODE_PWD_NFC, MENU_LIST_ID_COMBINE_AUTH_MODE_PWD_NFC, SOUND_COMBINE_PWD_CARD,     &page_set_verify_mode},
    {MENU_ID_TAMPER_ALARM,              MENU_LIST_ID_TAMPER_ALARM,              SOUND_TAMPER_ALARM_MODE,    NULL},
    {MENU_ID_TAMPER_ALARM_ON,           MENU_LIST_ID_TAMPER_ALARM_ON,           SOUND_TAMPER_ALARM_MODE_ON,     &page_set_tamper_alarm},
    {MENU_ID_TAMPER_ALARM_OFF,          MENU_LIST_ID_TAMPER_ALARM_OFF,          SOUND_TAMPER_ALARM_MODE_OFF,       &page_set_tamper_alarm},
    {MENU_ID_SET_VOLUME,                MENU_LIST_ID_SET_VOLUME,                SOUND_VOLUME_SETTING,       NULL},
    {MENU_ID_SET_VOLUME_HIGH,           MENU_LIST_ID_SET_VOLUME_HIGH,           SOUND_VOLUME_SETTING_HIGH,          &page_set_volume},
    {MENU_ID_SET_VOLUME_MEDIUM,         MENU_LIST_ID_SET_VOLUME_MEDIUM,         SOUND_VOLUME_SETTING_MEDIUM,        &page_set_volume},
    {MENU_ID_SET_VOLUME_LOW,            MENU_LIST_ID_SET_VOLUME_LOW,            SOUND_VOLUME_SETTING_LOW,           &page_set_volume},
    {MENU_ID_SET_VOLUME_MUTE,           MENU_LIST_ID_SET_VOLUME_MUTE,           SOUND_VOLUME_SETTING_MUTE,          &page_set_volume},
    {MENU_ID_SET_LANGUAGE,              MENU_LIST_ID_SET_LANGUAGE,              SOUND_LANGUAGE_SETTING, NULL},
    {MENU_ID_SET_LANGUAGE_CHN,          MENU_LIST_ID_SET_LANGUAGE_CHN,          SOUND_LANGUAGE_SETTING_CHN,         &page_set_language},
    {MENU_ID_SET_LANGUAGE_ENG,          MENU_LIST_ID_SET_LANGUAGE_ENG,          SOUND_LANGUAGE_SETTING_ENG,         &page_set_language},

    {MENU_ID_RESET_FACTORY,             MENU_LIST_ID_RESET_FACTORY,             SOUND_RESET_FACTORY_SETTING, &page_device_reset_factory},

    {MENU_ID_NETWORK_PAIR,              MENU_LIST_ID_NETWORK_PAIR,              SOUND_NETWORK_PAIR,         &page_device_pair_network},
};

#if (configPDL_SIMULATOR_ENABLE || TAPP_LOCK_LOG_ENABLE)
CONST voice_explain_t menu_item_mapping[APP_MENU_NODES_COUNT] = {
    {SOUND_ADD_USER,         "1.add user"},
    {SOUND_ADD_ADMIN_USER,   "1.add admin user"},
    {SOUND_ADD_NORMAL_USER,  "2.add normal user"},

    {SOUND_DEL_USER,         "2.del user"},

    {SOUND_DELETE_BY_NUMBER, "1.del by user"},
    {SOUND_DELETE_PWD,       "1.del pwd"},
    {SOUND_DELETE_FP,        "2.del fp"},
    {SOUND_DELETE_CARD,      "3.del card"},

    {SOUND_DELETE_BY_IDENTIFY, "2.del by identify"},

    {SOUND_SYSTEM_SETTING,       "3.system setting"},
    {SOUND_FUNCTION_SETTING,    "1.function setting"},
    {SOUND_KEEP_OPEN_MODE,     "1.keep open mode"},
    {SOUND_KEEP_OPEN_MODE_ON,    "1.keep open on"},
    {SOUND_KEEP_OPEN_MODE_OFF,   "2.keep open off"},
    {SOUND_COMBINE_AUTH_MODE,    "2.combine auth mode"},
    {SOUND_SINGLE_AUTH_MODE,     "1.single auth mode"},
    {SOUND_COMBINE_FP_PWD,       "2.combine fp and pwd"},
    {SOUND_COMBINE_FP_CARD,      "3.combine fp and card"},
    {SOUND_COMBINE_PWD_CARD,     "4.combine pwd and card"},
    {SOUND_TAMPER_ALARM_MODE,    "3.tamper alarm mode"},
    {SOUND_TAMPER_ALARM_MODE_ON, "1.tamper alarm mode on"},
    {SOUND_TAMPER_ALARM_MODE_OFF,"2.tamper alarm mode off"},
    {SOUND_VOLUME_SETTING,       "2.volume setting"},
    {SOUND_VOLUME_SETTING_HIGH,  "1.volume high"},
    {SOUND_VOLUME_SETTING_MEDIUM,"2.volume medium"},
    {SOUND_VOLUME_SETTING_LOW,   "3.volume low"},
    {SOUND_VOLUME_SETTING_MUTE,  "4.volume mute"},
    {SOUND_LANGUAGE_SETTING,     "3.language setting"},
    {SOUND_LANGUAGE_SETTING_CHN, "1.language chinese"},
    {SOUND_LANGUAGE_SETTING_ENG, "2.langguage english"},

    {SOUND_RESET_FACTORY_SETTING, "4.reset factory setting"},

    {SOUND_NETWORK_PAIR,         "4.network pair"},
};
#endif

/***********************************************************************
 ********************* function ****************************************
 **********************************************************************/
#if (configPDL_SIMULATOR_ENABLE || TAPP_LOCK_LOG_ENABLE)

STATIC CHAR_T* voice_id_expain_remapping(ENUM_AUDIO_PLAYBACK_SOUND_ORDER voice_id)
{
    for (UINT8_T i=0; i<APP_MENU_NODES_COUNT; i++) {
        if (voice_id == menu_item_mapping[i].voice) {
            return menu_item_mapping[i].strs;
        }
    }
    return "[err: null voice]";
}

#endif

OPERATE_RET tbs_menu_exit_menu_app_handler(BOOL_T broadcast)
{
    app_lock_log_info("tbs_menu_exit_menu_app_handler");
    tbl_lock_pwd_touch_panel_sleep_immediately();

    if (broadcast) {
        MENU_SIMULATOR_INFO("exit menu");
        interactive_exit_local_setting();
    }

#if (configUSE_VOICE_MODULE)
    if (tysl_app_mgt_data.local_setting_stu.temp_low_volume) {
        app_lock_log_info("Restore silent mode");
        tysl_app_mgt_data.audio_volume = MUTE_VOLUME;
        tdl_voice_ops.setting_volume(MUTE_VOLUME);
    }
#endif

    memset(&tysl_app_mgt_data.local_setting_stu, 0, sizeof(local_setting_def_t));
    tysl_app_mgt_data.pwd_add_cur_stu = PWD_WORK_MODE_MATCH;
    return OPRT_OK;
}

OPERATE_RET tbs_menu_enter_menu_app_handler(UINT32_T page_id)
{
    app_lock_log_info("tbs_menu_enter_menu_app_handler");
    tysl_app_mgt_data.local_setting_stu.set_fp_stu = 0;
    tysl_app_mgt_data.local_setting_stu.set_nfc_stu = 0;
    interactive_backlight_turn_on();
#if (configUSE_VOICE_MODULE)
    if (tysl_app_mgt_data.audio_volume == MUTE_VOLUME) {
        tysl_app_mgt_data.local_setting_stu.temp_low_volume = 1;
        tysl_app_mgt_data.audio_volume = LOW_VOLUME;
        tdl_voice_ops.setting_volume(LOW_VOLUME);
    }
#endif
    return OPRT_OK;
}

OPERATE_RET tbs_menu_fresh_menu_app_handler(VOID_T)
{
    app_lock_log_info("tbs_menu_fresh_menu_app_handler");
    interactive_backlight_turn_on();
    return OPRT_OK;
}

OPERATE_RET tbs_menu_err_comm_app_handler(VOID_T)
{
    app_lock_log_info("tbs_menu_err_comm_app_handler");
#if (configUSE_VOICE_MODULE)
    tdl_voice_ops.playback_sound(SOUND_FAILED_COMMON, 1);
#endif
    return OPRT_OK;
}

BOOL_T tbs_menu_app_handler_get_voice_stu(VOID_T)
{
    BOOL_T ret = FALSE;
    app_lock_log_info("tbs_menu_app_handler_get_voice_stu");
#if (configUSE_VOICE_MODULE)
    ret = tdl_voice_ops.get_current_status(NULL);
#endif
    return ret;
}

OPERATE_RET tbs_menu_app_handler_menu_item_display(UINT8_T idx, UINT32_T voice_id)
{
    app_lock_log_info("menu list,index: %d, voice id: %03d, %s", idx, voice_id, voice_id_expain_remapping(voice_id));
    MENU_SIMULATOR_INFO(voice_id_expain_remapping(voice_id));

#if (configUSE_VOICE_MODULE)
    if (idx == 1) {
        tdl_voice_ops.playback_sound(SOUND_OPERATE_SUCCESS, 1);
    }

    tdl_voice_ops.playback_sound(voice_id, 0);
    tdl_voice_ops.playback_sound(SOUND_PRESS_KEY_0 + idx, 0);
#endif
    return OPRT_OK;
}

#endif // (configUSE_PWD_MODULE && configSUPPORT_DIGITAL_MENU)

