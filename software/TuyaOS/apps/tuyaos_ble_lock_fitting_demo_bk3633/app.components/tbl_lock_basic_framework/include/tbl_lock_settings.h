/**
 * @file tbl_lock_settings.h
 * @brief This is tbl_lock_settings file
 * @version 1.0
 * @date 2021-09-10
 *
 * @copyright Copyright 2021-2023 Tuya Inc. All Rights Reserved.
 *
 */

#ifndef __TBL_LOCK_SETTINGS_H__
#define __TBL_LOCK_SETTINGS_H__

#include "tuya_cloud_types.h"
#include "tuya_error_code.h"
#include "tbl_lock_comm_def.h"
#include "tuya_smartlock_config.h"
#if (configCOMBINE_AUTH_ENABLE)
#include "tbl_lock_combine_auth.h"
#endif

#ifdef __cplusplus
extern "C" {
#endif

/***********************************************************************
 ********************* constant ( macro and enum ) *********************
 **********************************************************************/
typedef enum {
    RIGHT_DIRECT = 0,
    LEFT_DIRECT,
    SWITCH_DIRECT,
} ENUM_DOOR_DIRECT_T;

typedef enum {
    LOCK_DOORBELL_SOUND = 0,
    LOCK_VOICE_VOLUME,
    LOCK_LANGUAGE,
    LOCK_DOOR_DIRECT,
    LOCK_AUTOLOCK_MODE,
    LOCK_AUTOLOCK_MODE_DURATION,
    LOCK_COMBINE_AUTH_TYPE,
    LOCK_GUARD_MODE,
    LOCK_TAMPER_ALARM,
    LOCK_ELECTRONIC_ANTILOCK,
    LOCK_COLSE_LOCK_VERIFY,             //!< close lock verify
    LOCK_DISTURB_MODE,                  //!< disturb mode
    LOCK_DISTURB_TIMESLOT,
    LOCK_NEAR_UNLOCK_MODE,              //!< ble near unlock
    LOCK_NEAR_UNLOCK_AUTOLOCK_DURATION,
    LOCK_UNCLOSED_WARNING_MODE,         //!< lock unclosed alarm
    LOCK_UNCLOSED_WARNING_PERIOD,
    LOCK_LOWPOWER_THRESHOLD,
    LOCK_STAY_ALARM_MODE,               //!< Stay alarm
    LOCK_STAY_ALARM_DURATION,
    LOCK_STAY_ALARM_SENSITIVITY,        //!< Stay monitoring sensitivity
    LOCK_STAY_CAPTURE_MEDIA_TYPE,
    LOCK_PHOTO_MODE,                    //!< photo mode(capture media type)

    FITTING_SOUND,                      //!< fitting sound (reuse the doorbell sound variable)
    FITTING_OPEN_LOCK_POLICY,           //!< fitting open doorlock policy, single or multi
} ENUM_SETTING_ITEM_T;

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
 * @brief tbl_lock_settings_set_doorbell_sound
 *
 * @param[in] doorbell_sound: doorbell_sound
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_settings_set_doorbell_sound(UINT8_T doorbell_sound);

/**
 * @brief tbl_lock_settings_set_volume
 *
 * @param[in] volume: volume
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_settings_set_volume(ENUM_AUDIO_VOLUME volume);

/**
 * @brief tbl_lock_settings_set_language
 *
 * @param[in] language: language
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_settings_set_language(ENUM_LOCK_LANGUAGE language);

/**
 * @brief tbl_lock_settings_door_direct
 *
 * @param[in] door_direct: door_direct
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_settings_door_direct(ENUM_DOOR_DIRECT_T door_direct);

/**
 * @brief tbl_lock_settings_keep_open_mode
 *
 * @param[in] keep_open: keep_open
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_settings_keep_open_mode(BOOL_T keep_open);

#if (configCOMBINE_AUTH_ENABLE)
/**
 * @brief tbl_lock_settings_combine_auth_type
 *
 * @param[in] combine_stu: combine_stu
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_settings_combine_auth_type(ENUM_COMBINE_AUTH_TYPE combine_stu);
#endif

#if (configSUPPORT_GUARD_MODE)
/**
 * @brief tbl_lock_settings_guard_mode
 *
 * @param[in] stu:
 * @param[in] is_local_set:
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_settings_guard_mode(BOOL_T stu, BOOL_T is_local_set);

#endif

/**
 * @brief tbl_lock_settings_tamper_alarm_mode
 *
 * @param[in] set_on_stu: set_on_stu
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_settings_tamper_alarm_mode(BOOL_T stu);

/**
 * @brief tbl_lock_settings_clear_tamper_alarm
 *
 * @param[in] set_stu: set_stu
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_settings_clear_tamper_alarm(VOID_T);

/**
 * @brief tbl_lock_settings_clear_guard_alarm
 *
 * @param[in] set_stu: set_stu
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_settings_clear_guard_alarm(VOID_T);

/**
 * @brief tbl_lock_settings_exit_factory_mode
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_settings_exit_factory_mode(VOID_T);

/**
 * @brief tbl_lock_settings_elec_anti_lock_mode
 *
 * @param[in] set_stu: set_stu
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_settings_elec_anti_lock_mode(BOOL_T stu);

/**
 * @brief tbl_lock_settings_closelock_verify_mode
 *
 * @param[in] set_stu: set_stu
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_settings_closelock_verify_mode(UINT8_T paras);

/**
 * @brief tbl_lock_settings_disturb_mode
 *
 * @param[in] set_stu: set_stu
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_settings_disturb_mode(UINT8_T paras);

/**
 * @brief tbl_lock_settings_disturb_timeslot
 *
 * @param[in] set_stu: set_stu
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_settings_disturb_timeslot(UINT8_T* paras);

/**
 * @brief tbl_lock_settings_common_setting
 *
 * @param[in] set_stu: set_stu
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_settings_common_setting(ENUM_SETTING_ITEM_T item, VOID_T* param);


#ifdef __cplusplus
}
#endif

#endif /* __TBL_LOCK_SETTINGS_H__ */

