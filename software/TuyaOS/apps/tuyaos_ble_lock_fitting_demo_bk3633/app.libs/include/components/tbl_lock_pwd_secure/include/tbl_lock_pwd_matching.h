/**
 * @file tbl_lock_pwd_matching.h
 * @brief This is tbl_lock_pwd_matching file
 * @version 1.0
 * @date 2021-09-10
 *
 * @copyright Copyright 2021-2023 Tuya Inc. All Rights Reserved.
 *
 */

#ifndef __TBL_LOCK_PWD_MATCHING_H__
#define __TBL_LOCK_PWD_MATCHING_H__

#include "tuya_cloud_types.h"
#include "tuya_error_code.h"
#include "tbl_lock_comm_def.h"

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
 * @brief tbl_lock_import_pwd_matching_param
 *
 * @param[in] max_pwdsn: max_pwdsn
 * @param[in] max_virtual_num: max_virtual_num
 * @param[in] pwd_max_len: pwd_max_len
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
INT32_T tbl_lock_import_pwd_matching_param(UINT16_T max_pwdsn, UINT8_T max_virtual_num, UINT8_T pwd_max_len);

/**
 * @brief tbl_lock_pwd_matching_load_password_data
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
INT32_T tbl_lock_pwd_matching_load_password_data(VOID_T);

/**
 * @brief tbl_lock_pwd_matching_update_password_data
 *
 * @param[in] operate: operate
 * @param[in] pwd_sn: pwd_sn
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
INT32_T tbl_lock_pwd_matching_update_password_data(ENUM_PWD_MATCH_UPDATE operate, UINT16_T pwd_sn);

/**
 * @brief tbl_lock_pwd_matching_free_password_data
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T tbl_lock_pwd_matching_free_password_data(VOID_T);

/**
 * @brief tbl_lock_pwd_matching_reset_match_state
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
INT32_T tbl_lock_pwd_matching_reset_match_state(VOID_T);

/**
 * @brief tbl_lock_pwd_matching_update_match_state
 *
 * @param[in] val: val
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
INT32_T tbl_lock_pwd_matching_update_match_state(UINT8_T val);

/**
 * @brief tbl_lock_pwd_matching_get_match_result
 *
 * @param[in] *pwd_sn: *pwd_sn
 *
 * @return matched pwd/ekeys attribute stu, For details see enum TYSL_EKEYS_ATTR_ERR_CODE
        // ret >= 0                                 // valid   -return ekeys/pwd unique serial number
        // ret -1 EKEYS_ATTR_NOT_AVAILABLE          // invalid -state err
        // ret -2 EKEYS_ATTR_AVAILABLE_CNT_ERR      // invalid -the number of available times err
        // ret -3 EKEYS_ATTR_TIME_SYNC_ERR          // invalid -time is not sync err
        // ret -4 EKEYS_ATTR_START_TIME_ERR         // invalid -start timestamp err
        // ret -5 EKEYS_ATTR_END_TIME_ERR           // invalid -end timestamp err
        // ret -6 EKEYS_ATTR_PERIOD_ERR             // invalid -period err
        // ret -7 EKEYS_ATTR_PERIOD_START_TIME_ERR  // invalid -start timeslot err
        // ret -8 EKEYS_ATTR_PERIOD_END_TIME_ERR    // invalid -end timeslot err
 */
INT32_T tbl_lock_pwd_matching_get_match_result(UINT16_T *pwd_sn);


#ifdef __cplusplus
}
#endif

#endif /* __TBL_LOCK_PWD_MATCHING_H__ */

