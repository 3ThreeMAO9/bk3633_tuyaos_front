/**
 * @file tbl_blec_advertising_layer.h
 * @brief This is tbl_blec_advertising_layer file
 * @version 1.0
 * @date 2021-09-10
 *
 * @copyright Copyright 2021-2023 Tuya Inc. All Rights Reserved.
 *
 */

#ifndef __TBL_BLEC_ADVERTISING_LAYER_H__
#define __TBL_BLEC_ADVERTISING_LAYER_H__

#include "tuya_cloud_types.h"
#include "tuya_error_code.h"

#include "tbl_blec_def.h"

#ifdef __cplusplus
extern "C" {
#endif

/***********************************************************************
 ********************* constant ( macro and enum ) *********************
 **********************************************************************/
typedef enum {
    BLEC_AD_TYPE_FLAGS                 = 0x01, //!< Flags for discoverability
    BLEC_AD_TYPE_16BIT_MORE            = 0x02, //!< Service: More 16-bit UUIDs available
    BLEC_AD_TYPE_SERVICE_DATA          = 0x16, //!< Service Data
    BLEC_AD_TYPE_SHORT_LOCAL_NAME      = 0x08, //!< Short local device name
    BLEC_AD_TYPE_COMPLETE_LOCAL_NAME   = 0x09, //!< Complete local device name
    BLEC_AD_TYPE_MANUFACTURER_SPECIFIC = 0xFF, //!< Manufacturer Specific Data
    BLEC_AD_TYPE_MESH_PB_ADV           = 0x29, //!< Mesh Pb-Adv
    BLEC_AD_TYPE_MESH_PACKET           = 0x2A, //!< Mesh Packet
    BLEC_AD_TYPE_MESH_BEACON           = 0x2B, //!< Mesh Beacon
} BLEC_AD_TYPE_T;

/***********************************************************************
 ********************* struct ******************************************
 **********************************************************************/
typedef BLEC_DATA_T ADV_DATA_T;

/***********************************************************************
 ********************* variable ****************************************
 **********************************************************************/


/***********************************************************************
 ********************* function ****************************************
 **********************************************************************/

/**
 * @brief tbl_blec_adv_report_handle
 *
 * @param[in] *p_adv_info: *p_adv_info
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_blec_adv_report_handle(TAL_BLE_ADV_REPORT_T *p_adv_info);

/**
 * @brief   Start scanning
 * @param :
 *          [in] scan_param:    scan parameters including interval, windows
 * and timeout
 * @return  SUCCESS             Successfully initiated scanning procedure.
 *
 * @note    Other default scanning parameters : public address, no
 * whitelist.
 *          The scan response and adv data are given through TAL_BLE_EVT_ADV_REPORT event !!!!!!
 */
OPERATE_RET tbl_blec_scan_start(TAL_BLE_SCAN_PARAMS_T CONST *p_scan_param);

/**
 * @brief tbl_blec_scan_stop
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_blec_scan_stop(VOID_T);


#ifdef __cplusplus
}
#endif

#endif /* __TBL_BLEC_ADVERTISING_LAYER_H__ */

