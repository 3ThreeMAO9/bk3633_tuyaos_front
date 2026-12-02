/**
 * @file tbl_lock_vbat.h
 * @brief This is tbl_lock_vbat file
 * @version 1.0
 * @date 2021-09-10
 *
 * @copyright Copyright 2021-2023 Tuya Inc. All Rights Reserved.
 *
 */

#ifndef __TBL_LOCK_VBAT_H__
#define __TBL_LOCK_VBAT_H__

#include "tuya_cloud_types.h"
#include "tuya_error_code.h"
#include "tbl_lock_comm_def.h"

#ifdef __cplusplus
extern "C" {
#endif

/***********************************************************************
 ********************* constant ( macro and enum ) *********************
 **********************************************************************/
#ifndef VBAT_LOWPOWER_STATE_LIMIT_UNLOCKING_TIMES
#define VBAT_LOWPOWER_STATE_LIMIT_UNLOCKING_TIMES         ( 0 ) //!< Low battery state limit unlocking times
#endif

typedef enum {
    VBAT_STATE_HIGH = 0,
    VBAT_STATE_MIDDLE,
    VBAT_STATE_LOW,
    VBAT_STATE_EMPTY,

    VBAT_STATE_MAX,
} ENUM_VBAT_STATE;

typedef enum {
    DRY_BATTERY = 1,
    LITHIUM_BATTERY,
} ENUM_VBAT_TYPE;

typedef enum {
    VBAT_VOLT_NORAML = 1,
    VBAT_VOLT_LOW,
    VBAT_VOLT_EMPTY,
} VBAT_VOLT_STU;

typedef enum {
    REPEAT_POWER_ON = 0,
    REPLACE_BATTERY,
    BATTERY_CHARGE,
} ENUM_POWER_ON_BATTERY_STATE;

/***********************************************************************
 ********************* struct ******************************************
 **********************************************************************/
#pragma pack(1)
typedef struct {
    ENUM_VBAT_TYPE vbat_type;    //!< power supply battery type

    uint16_t lp_volt;            //!< low battery voltage value
    uint8_t lp_remained_tims;    //!< usable times under low power state
    uint8_t last_percent;        //!< last vbat percentage
    uint16_t reliable_volt;      //!< trusted voltage value, unit:mV
    uint8_t reliable_percent;    //!< Trusted voltage percent
    VBAT_VOLT_STU vbat_volt_stu; //!< vbat voltage state
    uint8_t original_battery_percent; //!< original vbat percentage, before system start up

    UINT32_T period_update_lp_event_count; //!< duration = count*6, unit:hour; default 3 days.
} vbat_paras_type;
#pragma pack()

/***********************************************************************
 ********************* variable ****************************************
 **********************************************************************/
extern vbat_paras_type tysl_app_mgt_data_vbat_paras;

/***********************************************************************
 ********************* function ****************************************
 **********************************************************************/
/**
 * @brief tbl_lock_get_vbat_percent
 *
 * @param[in] *sample_vol: *sample_vol
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
UINT8_T tbl_lock_get_vbat_percent(UINT16_T *sample_vol);

/**
 * @brief tbl_lock_vbat_percent_mapping_to_state
 *
 * @param[in] percent: percent
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
ENUM_VBAT_STATE tbl_lock_vbat_percent_mapping_to_state(UINT8_T percent);

/**
 * @brief tbl_lock_vbat_measure_and_upload
 *
 * @param[in] force_report: force_report
 * @param[in] delay_ticks: delay_ticks
 * @param[in] need_force_update: need_force_update
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_vbat_measure_and_upload(BOOL_T force_report, UINT32_T delay_ticks, BOOL_T need_force_update);

/**
 * @brief tbl_lock_vbat_lowpower_pending
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_vbat_lowpower_pending(VOID_T);

/**
 * @brief tbl_lock_vbat_power_on_record_pending
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_vbat_power_on_record_pending(UINT8_T last_percent);

/**
 * @brief tbl_lock_get_vbat_volt_stu
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VBAT_VOLT_STU tbl_lock_get_vbat_volt_stu(VOID_T);

/**
 * @brief tbl_lock_vbat_lowpower_led_indicate
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_vbat_lowpower_led_indicate(VOID_T);

/**
 * @brief tbl_lock_vbat_app_mgt_data_init
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_vbat_app_mgt_data_init(VOID_T);

/**
 * @brief tbl_lock_vbat_app_mgt_data_init
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T tbl_lock_vbat_event_handler(smartlock_evt_param_t *event);


#ifdef __cplusplus
}
#endif

#endif /* __TBL_LOCK_VBAT_H__ */

