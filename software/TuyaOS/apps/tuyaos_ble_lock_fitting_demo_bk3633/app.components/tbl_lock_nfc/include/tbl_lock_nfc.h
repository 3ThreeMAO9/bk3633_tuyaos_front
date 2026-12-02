/**
 * @file tbl_lock_nfc.h
 * @brief This is tbl_lock_nfc file
 * @version 1.0
 * @date 2021-09-10
 *
 * @copyright Copyright 2021-2023 Tuya Inc. All Rights Reserved.
 *
 */

#ifndef __TBL_LOCK_NFC_H__
#define __TBL_LOCK_NFC_H__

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
#pragma pack(1)
typedef union {
    UINT64_T uid;
    UINT8_T number[8];
} nfc_card_number_type;
#pragma pack()

/***********************************************************************
 ********************* variable ****************************************
 **********************************************************************/


/***********************************************************************
 ********************* function ****************************************
 **********************************************************************/
/**
 * @brief tbl_lock_nfc_init
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_nfc_init(VOID_T);

/**
 * @brief tbl_lock_nfc_binding_start
 *
 * @param[in] malloc_ekeys_sn:
 * @param[in] add_timeout, unit:ms
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_nfc_binding_start(UINT16_T malloc_ekeys_sn, UINT32_T add_timeout);

/**
 * @brief tbl_lock_nfc_binding_broken
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_nfc_binding_broken(VOID_T);

/**
 * @brief tbl_lock_nfc_binding_broken
 *
 * @param[in] param: admin_pending
 * @param[in] add_timeout, unit:ms
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_nfc_local_add_card(UINT8_T admin_pending, UINT32_T add_timeout);

/**
 * @brief tbl_lock_nfc_event_handler
 *
 * @param[in] *event:
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T tbl_lock_nfc_event_handler(VOID_T *event);

/**
 * @brief tbl_nfc_send_msg_to_application
 *
 * @param[in] param: nfc_msg
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_nfc_send_msg_to_application(nfc_msg_t *nfc_msg);


#ifdef __cplusplus
}
#endif

#endif /* __TBL_LOCK_NFC_H__ */

