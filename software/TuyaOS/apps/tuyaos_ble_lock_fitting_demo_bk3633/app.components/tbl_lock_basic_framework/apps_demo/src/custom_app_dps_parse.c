/**
 * @file custom_app_dps_parse.c
 * @brief This is custom_app_dps_parse file
 * @version 1.0
 * @date 2023-12-21
 *
 * @copyright Copyright 2023-2023 Tuya Inc. All Rights Reserved.
 *
 */

#include "tuya_smartlock_config.h"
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
OPERATE_RET tbl_lock_dp_custom_dps_parse(uint8_t dp_id, dp_type dp_tp, uint8_t *dp_data, uint16_t dp_len)
{
    /**
     * @note  YOUR JOBS. The following functions need to be implemented by developers
     */

    OPERATE_RET op_code = OPRT_OK;
    UINT8_T report[64] = {0};

    app_lock_log_info("custom dp, dp_id->[%d] dp_tp->[%d]", dp_id, dp_tp);
    app_lock_log_hexdump_info("custom dp data ", dp_data, dp_len);

    switch (dp_id) {
#if (configUSE_BLE_MODULE || M2M_BLE_MODULE)
        case TUYA_DP_SETTING_GUIDE_FUNCTION:
            /* Guidance function DP59 */
            report[0] = dp_data[0];
            report[1] = 0;  // operate state 0-success 1-failed
            tbl_lock_dp_object_report(dp_id, dp_tp, report, 2);
            break;

        case TUYA_DP_SETTING_CUSTOM_FUNCTION:
            /* Special functions DP68 */
            tbl_lock_dp_object_report(dp_id, dp_tp, dp_data, dp_len);
            break;

        case TUYA_DP_SETTING_CUSTOM_CONTROL:
            /* Custom control DP78 */
            tbl_lock_dp_object_report(dp_id, dp_tp, dp_data, dp_len);
            break;
#endif

        default:
            break;
    }

    return op_code;
}

