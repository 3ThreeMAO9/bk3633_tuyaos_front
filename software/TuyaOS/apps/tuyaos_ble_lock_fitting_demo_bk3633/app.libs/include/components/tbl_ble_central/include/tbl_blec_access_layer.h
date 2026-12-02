/**
 * @file tbl_blec_access_layer.h
 * @brief This is tbl_blec_access_layer file
 * @version 1.0
 * @date 2021-09-10
 *
 * @copyright Copyright 2021-2023 Tuya Inc. All Rights Reserved.
 *
 */

#ifndef __TBL_BLEC_ACCESS_LAYER_H__
#define __TBL_BLEC_ACCESS_LAYER_H__

#include "tuya_cloud_types.h"
#include "tuya_error_code.h"

#include "tbl_blec_def.h"
#include "tbl_blec_cryption_layer.h"

#ifdef __cplusplus
extern "C" {
#endif

/***********************************************************************
 ********************* constant ( macro and enum ) *********************
 **********************************************************************/


/***********************************************************************
 ********************* struct ******************************************
 **********************************************************************/
typedef struct {
    frm_trsmitr_proc_s  frame_proc;

    UINT32_T            offset;
    UINT32_T            data_len;
    UINT32_T            total_len;
    UINT8_T             *p_data;
} BLEC_PKG_UNPACK_T;

typedef struct {
    UINT8_T             bind_flag;
    UINT16_T            mtu_size;

    UINT32_T            ble_send_sn;
    UINT32_T            ble_recv_sn;

    BLEC_PKG_UNPACK_T   unpack;
    BLEC_CRYPT_KEY_T    crypt_para;
} BLEC_ACCESS_INFO_T;

/***********************************************************************
 ********************* variable ****************************************
 **********************************************************************/


/***********************************************************************
 ********************* function ****************************************
 **********************************************************************/

/**
 * @brief tbl_blec_access_receive
 *
 * @param[in] conn_handle: conn_handle
 * @param[in] *data: *data
 * @param[in] len: len
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_blec_access_receive(UINT16_T conn_handle, UINT8_T *data, UINT16_T len);

/**
 * @brief tbl_blec_access_send
 *
 * @param[in] conn_handle: conn_handle
 * @param[in] cmd: cmd
 * @param[in] ack_sn: ack_sn
 * @param[in] *data: *data
 * @param[in] len: len
 * @param[in] encryption_mode: encryption_mode
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_blec_access_send(UINT16_T conn_handle, UINT16_T cmd, UINT32_T ack_sn, UINT8_T *data, UINT16_T len, UINT8_T encryption_mode);


#ifdef __cplusplus
}
#endif

#endif /* __TBL_BLEC_ACCESS_LAYER_H__ */

