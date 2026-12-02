/**
 * @file tbs_number_base_conversion.h
 * @brief This is tbs_number_base_conversion file
 * @version 1.0
 * @date 2021-09-10
 *
 * @copyright Copyright 2021-2023 Tuya Inc. All Rights Reserved.
 *
 */

#ifndef __TBS_NUMBER_BASE_CONVERSION_H__
#define __TBS_NUMBER_BASE_CONVERSION_H__

#include "tuya_cloud_types.h"
#include "tuya_error_code.h"
#include "tbl_lib_log.h"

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
 * @brief tbs_array_convert_to_number
 *
 * @param[in] param1: param1
 * @param[in] param2: param2
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
UINT64_T tbs_array_convert_to_number(UINT8_T source_notation, UINT8_T source_array[], UINT8_T source_array_len);

/**
 * @brief tbs_number_convert_to_array
 *
 * @param[in] param1: param1
 * @param[in] param2: param2
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
UINT8_T tbs_number_convert_to_array(UINT64_T source_num, UINT8_T object_notation, UINT8_T object_array[]);

/**
 * @brief tbs_number_base_convert_array2array
 *
 * @param[in] param1: param1
 * @param[in] param2: param2
 *
 * @return object_array_len  Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbs_number_base_convert_array2array(UINT8_T source_array[], UINT8_T source_array_len, UINT8_T object_array_len, UINT8_T object_array[]);

/**
 * @brief tbs_fill_array_with_zero
 *
 * @param[in] param1: param1
 * @param[in] param2: param2
 *
 * @return object_array_len  Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbs_fill_array_with_zero(UINT8_T source_array[], UINT8_T source_array_len, UINT8_T object_array[], UINT8_T object_array_len);

/**
 * @brief tbs_number_base_convert_notation_init, Function for setting password multi base, include is_hide_zero and digital_base
 *
 * @param[in] min_num: min_num 0-with zero, 1-without zero
 * @param[in] max_num: max_num
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T tbs_number_base_convert_notation_init(UINT8_T min_num, UINT8_T max_num);


#ifdef __cplusplus
}
#endif

#endif /* __TBS_NUMBER_BASE_CONVERSION_H__ */

