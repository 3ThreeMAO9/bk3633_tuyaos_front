/**
 * @file tbs_number_base_conversion.c
 * @brief This is tbs_number_base_conversion file
 * @version 1.0
 * @date 2021-09-10
 *
 * @copyright Copyright 2021-2023 Tuya Inc. All Rights Reserved.
 *
 */

#include "tbs_number_base_conversion.h"
#include "tal_util.h"
#include "tal_log.h"

/***********************************************************************
 ********************* constant ( macro and enum ) *********************
 **********************************************************************/
#if (TBS_LOCK_LOG_ENABLE)
#define nbc_log_info(...)               TAL_PR_INFO(__VA_ARGS__)
#define nbc_log_hexdump_info(...)       TAL_PR_HEXDUMP_INFO(__VA_ARGS__)
#else
#define nbc_log_info(...)
#define nbc_log_hexdump_info(...)
#endif

/***********************************************************************
 ********************* struct ******************************************
 **********************************************************************/


/***********************************************************************
 ********************* variable ****************************************
 **********************************************************************/
STATIC UINT8_T keypad_support_min_num = 0;
STATIC UINT8_T keypad_support_max_num = 9;
CONST UINT8_T object_number_notation = 10;

/***********************************************************************
 ********************* function ****************************************
 **********************************************************************/
UINT64_T tbs_array_convert_to_number(UINT8_T source_notation, UINT8_T source_array[], UINT8_T source_array_len)
{
    UINT64_T object_num = 0;

    for (INT32_T idx=0; idx<source_array_len; idx++) {
        object_num = (object_num*source_notation) + source_array[idx];
    }

    return object_num;
}

UINT8_T tbs_number_convert_to_array(UINT64_T source_num, UINT8_T object_notation, UINT8_T object_array[])
{
    UINT8_T object_array_len = 0;

    while (source_num) {
        object_array[object_array_len] = source_num % object_notation;
        source_num = source_num / object_notation;
        object_array_len++;
    }
    return object_array_len;
}

OPERATE_RET tbs_fill_array_with_zero(UINT8_T source_array[], UINT8_T source_array_len, UINT8_T object_array[], UINT8_T object_array_len)
{
    if (source_array_len >= object_array_len) {
        memcpy(object_array, source_array, object_array_len);
        return OPRT_OK;
    }

    nbc_log_info("tbs_fill_array_with_zero0:");
    for (INT32_T i=source_array_len-1; i>=0; i--) {
        nbc_log_info("i: %d", i);
        object_array[i+object_array_len-source_array_len] = source_array[i];
    }

    nbc_log_info("tbs_fill_array_with_zero1:");
    for (INT32_T i=0; i<(object_array_len-source_array_len); i++) {
        nbc_log_info("i: %d", i);
        object_array[i] = 0;
    }
    return OPRT_OK;
}

OPERATE_RET tbs_number_base_convert_array2array(UINT8_T source_array[], UINT8_T source_array_len, UINT8_T object_array_len, UINT8_T object_array[])
{
    UINT64_T decimal_num = 0;
    UINT8_T tmp_middle_array_len = 0;

    UINT8_T tmp_source_array[32];
    UINT8_T tmp_source_array_len = 0;
    UINT8_T src_number_notation_offset = 1;

    if (source_array_len > 32) {
        nbc_log_info("error: invalid source_array_len:%d", source_array_len);
        return OPRT_INVALID_PARM;
    }

    tmp_source_array_len = source_array_len;
    memcpy(tmp_source_array, source_array, tmp_source_array_len);

    if (keypad_support_min_num == 0 && keypad_support_max_num == 9) {
//        nbc_log_info("tbs number base convent is not required, because of default bunber base 0~9");
        tbs_fill_array_with_zero(tmp_source_array, tmp_source_array_len, object_array, object_array_len);
        return OPRT_OK;
    }

    /* digital base conver */
    if (keypad_support_min_num == 1) {
        for (INT32_T i=0; i<tmp_source_array_len; i++) {
            tmp_source_array[i]--;
        }
        src_number_notation_offset = 0;
    }

    decimal_num = tbs_array_convert_to_number(keypad_support_max_num + src_number_notation_offset, tmp_source_array, tmp_source_array_len);
    tmp_middle_array_len = tbs_number_convert_to_array(decimal_num, object_number_notation, object_array);
    tal_util_reverse_byte(object_array, tmp_middle_array_len);
    tbs_fill_array_with_zero(object_array, tmp_middle_array_len, object_array, object_array_len);
    return OPRT_OK;
}

VOID_T tbs_number_base_convert_notation_init(UINT8_T min_num, UINT8_T max_num)
{
    if (min_num >= max_num || min_num > 1 || max_num > 9 || max_num < 3) {
        nbc_log_info("setting pwd digital_base err, min=%d max=%d", min_num, max_num);
        nbc_log_info("pwd digital_base auto switch to default: 0-9");

        keypad_support_min_num = 0;
        keypad_support_max_num = 9;
        return;
    }

    keypad_support_min_num = min_num;
    keypad_support_max_num = max_num;
    nbc_log_info("setting pwd digital_base, min=%d max=%d", min_num, max_num);
}

