/**
 * @file tbl_lock_timer.h
 * @brief This is tbl_lock_timer file
 * @version 1.0
 * @date 2021-09-10
 *
 * @copyright Copyright 2021-2023 Tuya Inc. All Rights Reserved.
 *
 */

#ifndef __TBL_LOCK_TIMER_H__
#define __TBL_LOCK_TIMER_H__

#include "tuya_cloud_types.h"
#include "tuya_error_code.h"

#ifdef __cplusplus
extern "C" {
#endif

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

/**
 * @brief tbl_lock_m2m_local_stream_timer_reset
 *
 * @param[in] param1: param1
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_m2m_local_stream_timer_reset(UINT32_T ticks);

/**
 * @brief tbl_lock_m2m_local_stream_timer_release
 *
 * @param[in] param1: param1
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T tbl_lock_m2m_local_stream_timer_release(VOID_T);

/**
 * @brief tbl_lock_specific_adv_timeout_timer_reset
 *
 * @param[in] param1: param1
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_specific_adv_timeout_timer_reset(UINT32_T ticks);

/**
 * @brief tbl_lock_specific_adv_timeout_timer_stop
 *
 * @param[in] param1: param1
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T tbl_lock_specific_adv_timeout_timer_stop(VOID_T);

/**
 * @brief tbl_lock_limit_doorbell_call_timer_reset
 *
 * @param[in] param1: param1
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_limit_doorbell_call_timer_reset(UINT32_T ticks);

/**
 * @brief tbl_lock_limit_doorbell_call_timer_release
 *
 * @param[in] param1: param1
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T tbl_lock_limit_doorbell_call_timer_release(VOID_T);

/**
 * @brief tbl_lock_voice_set_back_track_timeout_timer_reset
 *
 * @param[in] param1: param1
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_voice_set_back_track_timeout_timer_reset(UINT32_T ticks);

/**
 * @brief tbl_lock_voice_set_back_track_timeout_timer_stop
 *
 * @param[in] param1: param1
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T tbl_lock_voice_set_back_track_timeout_timer_stop(VOID_T);

/**
 * @brief tbl_lock_transmit_record_timer_reset
 *
 * @param[in] param1: param1
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_transmit_record_timer_reset(UINT32_T ticks);

/**
 * @brief tbl_lock_transmit_record_timer_stop
 *
 * @param[in] param1: param1
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T tbl_lock_transmit_record_timer_stop(VOID_T);

/**
 * @brief tbl_lock_vbat_period_scan_timer_start
 *
 * @param[in] param1: param1
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_vbat_period_scan_timer_start(UINT32_T ticks);

/**
 * @brief tbl_lock_vbat_delay_measure_timer_reset
 *
 * @param[in] param1: param1
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_vbat_delay_measure_timer_reset(UINT32_T ticks);

/**
 * @brief tbl_lock_vbat_delay_measure_timer_release
 *
 * @param[in] param1: param1
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T tbl_lock_vbat_delay_measure_timer_release(VOID_T);

/**
 * @brief tbl_lock_bm_enroll_timeout_timer_reset
 *
 * @param[in] param1: param1
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_bm_enroll_timeout_timer_reset(UINT32_T ticks);

/**
 * @brief tbl_lock_bm_enroll_timeout_timer_stop
 *
 * @param[in] param1: param1
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T tbl_lock_bm_enroll_timeout_timer_stop(VOID_T);

/**
 * @brief tbl_lock_fp_enroll_timeout_timer_reset
 *
 * @param[in] param1: param1
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_fp_enroll_timeout_timer_reset(UINT32_T ticks);

/**
 * @brief tbl_lock_fp_enroll_timeout_timer_stop
 *
 * @param[in] param1: param1
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T tbl_lock_fp_enroll_timeout_timer_stop(VOID_T);

/**
 * @brief tbl_lock_nfc_binding_timeout_timer_reset
 *
 * @param[in] param1: param1
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_nfc_binding_timeout_timer_reset(UINT32_T ticks);

/**
 * @brief tbl_lock_nfc_binding_timeout_timer_stop
 *
 * @param[in] param1: param1
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T tbl_lock_nfc_binding_timeout_timer_stop(VOID_T);

/**
 * @brief tbl_lock_voice_loop_playback_timer_reset
 *
 * @param[in] param1: param1
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_voice_loop_playback_timer_reset(UINT32_T ticks);

/**
 * @brief tbl_lock_voice_loop_playback_timer_stop
 *
 * @param[in] param1: param1
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T tbl_lock_voice_loop_playback_timer_stop(VOID_T);

/**
 * @brief tbl_lock_factory_test_timer_reset
 *
 * @param[in] param1: param1
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_factory_test_timer_reset(UINT32_T ticks);

/**
 * @brief tbl_lock_factory_test_timer_stop
 *
 * @param[in] param1: param1
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T tbl_lock_factory_test_timer_stop(VOID_T);


#ifdef __cplusplus
}
#endif

#endif /* __TBL_LOCK_TIMER_H__ */

