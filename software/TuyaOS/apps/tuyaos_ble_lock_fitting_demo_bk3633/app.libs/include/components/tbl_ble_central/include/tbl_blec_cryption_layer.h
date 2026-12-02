/**
 * @file tbl_blec_cryption_layer.h
 * @brief This is tbl_blec_cryption_layer file
 * @version 1.0
 * @date 2021-09-10
 *
 * @copyright Copyright 2021-2023 Tuya Inc. All Rights Reserved.
 *
 */

#ifndef __TBL_BLEC_CRYPTION_LAYER_H__
#define __TBL_BLEC_CRYPTION_LAYER_H__

#include "tuya_cloud_types.h"
#include "tuya_error_code.h"

#include "tbl_blec_def.h"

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
    USHORT_T    major_version;              // Major tuya ble protocol version

    UCHAR_T     device_id[DEVICE_ID_LEN];
    UCHAR_T     login_key[LOGIN_KEY_V2_LEN];
    UCHAR_T     secret_key[16];
    UCHAR_T     v2_support;
    UCHAR_T     v2_enable;

    UCHAR_T     dev_rand[PAIR_RANDOM_LEN];

//  UCHAR_T     user_rand[PAIR_RANDOM_LEN];
//  UCHAR_T     server_rand[16];
//  UCHAR_T     register_key[16];
    UCHAR_T     virtual_id[22];
//  UCHAR_T     beacon_key[16];
} BLEC_CRYPT_KEY_T;

/***********************************************************************
 ********************* variable ****************************************
 **********************************************************************/


/***********************************************************************
 ********************* function ****************************************
 **********************************************************************/

/**
 * @brief tbl_blec_encryption
 *
 * @param[in] encryption_mode: encryption_mode
 * @param[in] *iv: *iv
 * @param[in] *in_buf: *in_buf
 * @param[in] in_len: in_len
 * @param[out] *out_len: *out_len
 * @param[out] *out_buf: *out_buf
 * @param[in] *cryption_key_para: *cryption_key_para
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_blec_encryption(UINT8_T encryption_mode, UINT8_T *iv, UINT8_T *in_buf, UINT32_T in_len, UINT32_T *out_len, UINT8_T *out_buf, BLEC_CRYPT_KEY_T *cryption_key_para);

/**
 * @brief tbl_blec_decryption
 *
 * @param[in] *in_buf: *in_buf
 * @param[in] in_len: in_len
 * @param[out] *out_len: *out_len
 * @param[out] *out_buf: *out_buf
 * @param[in] *cryption_key_para: *cryption_key_para
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_blec_decryption(UINT8_T CONST *in_buf, UINT32_T in_len, UINT32_T *out_len, UINT8_T *out_buf, BLEC_CRYPT_KEY_T *cryption_key_para);

/**
 * @brief tbl_blec_device_id_decrypt
 *
 * @param[in] pv: pv
 * @param[in] *adv_data: *adv_data
 * @param[in] *rsp_data: *rsp_data
 * @param[in] *device_id: *device_id
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_blec_device_id_decrypt(UINT8_T pv, UINT8_T *adv_data, UINT8_T *rsp_data, UINT8_T *device_id);


#ifdef __cplusplus
}
#endif

#endif /* __TBL_BLEC_CRYPTION_LAYER_H__ */

