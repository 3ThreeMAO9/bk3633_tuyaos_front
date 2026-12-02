/**
 * @file tbl_blec_bond_mgr.h
 * @brief This is tbl_blec_bond_mgr file
 * @version 1.0
 * @date 2021-09-10
 *
 * @copyright Copyright 2021-2023 Tuya Inc. All Rights Reserved.
 *
 */

#ifndef __TBL_BLEC_BOND_MGR_H__
#define __TBL_BLEC_BOND_MGR_H__

#include "tuya_cloud_types.h"
#include "tuya_error_code.h"

#include "tbl_blec_def.h"
#include "tbl_blec_device_mgr.h"

#ifdef __cplusplus
extern "C" {
#endif

/***********************************************************************
 ********************* constant ( macro and enum ) *********************
 **********************************************************************/
#define BLEC_MASTER_INFO_BASE_ADDR      ( 0 ) //!< the offset of storage master info
#define BLEC_SLAVE_INFO_BASE_ADDR       ( SIZEOF(blec_bond_master_info_t) ) //!< the offset of storage slave info

#define SLAVE_INFO_MAX_ITEMS            ( 8 )// ( BLEC_BOND_SLAVE_MAX_NUM )

#define SIZEOF_MASTER_INFO              ( SIZEOF(blec_bond_master_info_t) )
#define SIZEOF_SLAVE_INFO               ( SIZEOF(blec_bond_slave_info_t) )
#define BOND_INFO_TOTAL_SIZE            ( SIZEOF_MASTER_INFO + (SIZEOF_SLAVE_INFO * SLAVE_INFO_MAX_ITEMS) )

typedef enum {
    SEARCH_BY_DEVICE_ID = 0,
    SEARCH_BY_PEER_ADDR,
    SEARCH_BY_PEER_ADDR_RETURN_SLAVE_ID,
    SEARCH_BY_SLAVE_ID,
    SEARCH_BY_BLE_VERIFY_KEY,
    SEARCH_BY_BLE_AUTH_MAC,
    SEARCH_BY_DEVICE_ID_AND_VERIFY_KEY,

    SEARCH_ITEM_MAX,
} ENUM_BOND_INFO_SEARCH_ITEM;

/***********************************************************************
 ********************* struct ******************************************
 **********************************************************************/
#pragma pack(1)
typedef union _ble_pv_info {
    UINT8_T data;
    struct {
        UINT8_T pv          :4; //!< ble protocol version
        UINT8_T v2_support  :1; //!< subdev support v2, 0-no 1-yes
        UINT8_T v2_enable   :1; //!< subdev enable v2,  0-no 1-yes
        UINT8_T res         :2;
    } bits;
} BLE_PV_INFO_T;

typedef struct {
    TAL_BLE_ADDR_T      peer_addr;
    BLE_PV_INFO_T       pv;

    UINT8_T             device_id[DEVICE_ID_LEN];   //!< 16-byte
    UINT8_T             login_key[LOGIN_KEY_V2_LEN]; //!< 16-byte
    UINT8_T             secret_key[SECRET_KEY_LEN]; //!< 16-byte
    UINT8_T             prod_auth_mac[MAC_LEN];     //!< 6-byte
    UINT8_T             verify_key[4];              //!< 4-byte

    UINT16_T            slave_id;
//  UINT16_T            char_handle[8];
    UINT8_T             reserved[28];
} blec_slave_info_t;

typedef struct {
    UINT16_T            master_id;
    UINT8_T             master_rand[8];
    UINT8_T             reserved[54];
} blec_master_info_t;
#pragma pack()

/**@brief   storage slave node related definitions. */
typedef union {
    blec_slave_info_t   info;
    UINT32_T            padding[CEIL_DIV(SIZEOF(blec_slave_info_t), 4)];
} blec_bond_slave_info_t;

typedef union {
    blec_master_info_t  info;
    UINT32_T            padding[CEIL_DIV(SIZEOF(blec_master_info_t), 4)];
} blec_bond_master_info_t;

/***********************************************************************
 ********************* variable ****************************************
 **********************************************************************/
extern blec_bond_master_info_t  bond_master_info;
extern blec_bond_slave_info_t   *bond_slave_info;

/***********************************************************************
 ********************* function ****************************************
 **********************************************************************/

/**
 * @brief tbl_blec_bond_info_save
 *
 * @param[in] *p_slave: *p_slave
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_blec_bond_info_save(blec_bond_slave_info_t *p_slave);

/**
 * @brief tbl_blec_bond_info_load
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_blec_bond_info_load(VOID_T);

/**
 * @brief tbl_blec_bond_info_reset
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_blec_bond_info_reset(VOID_T);

/**
 * @brief tbl_blec_bond_info_search
 *
 * @param[in] search_item: search_item
 * @param[in] *match_info: *match_info
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_blec_bond_info_delete(ENUM_BOND_INFO_SEARCH_ITEM search_item, VOID_T *match_info);

/**
 * @brief tbl_blec_bond_info_search
 *
 * @param[in] search_item: search_item
 * @param[in] *match_info: *match_info
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
INT32_T tbl_blec_bond_info_search(ENUM_BOND_INFO_SEARCH_ITEM search_item, VOID_T *match_info);

/**
 * @brief tbl_blec_bond_info_get_slaveid_by_idx
 *
 * @param[in] idx: 
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
INT32_T tbl_blec_bond_info_get_slaveid_by_idx(INT32_T idx);

/**
 * @brief tbl_blec_bond_info_get_slaveid_by_idx
 *
 * @param[in] idx: 
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
INT32_T tbl_blec_bond_info_get_peer_addr_by_slave_id(INT32_T slave_id, TAL_BLE_ADDR_T *p_peer_addr);

/**
 * @brief tbl_blec_bond_info_get_peer_addr_by_idx
 *
 * @param[in] idx: 
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
INT32_T tbl_blec_bond_info_get_peer_addr_by_idx(INT32_T idx, TAL_BLE_ADDR_T *p_peer_addr);

/**
 * @brief tbl_blec_bond_info_update_peer_addr
 *
 * @param[in] idx: idx
 * @param[in] peer_addr: peer_addr
 * @param[in] pv: pv
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_blec_bond_info_update_peer_addr(INT32_T idx, TAL_BLE_ADDR_T peer_addr, UINT8_T pv);

/**
 * @brief tbl_blec_bond_load_access_info
 *
 * @param[in] peer_addr: peer_addr
 * @param[in] *access_info: *access_info
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_blec_bond_load_access_info(TAL_BLE_ADDR_T peer_addr, BLEC_ACCESS_INFO_T *access_info);

/**
 * @brief tbl_blec_bond_info_get_paired_nb
 *
 * @param[in] *bond_info: *bond_info
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
UINT16_T tbl_blec_bond_info_get_paired_nb(blec_bond_slave_info_t *bond_info);

/**
 * @brief tbl_blec_bond_master_info_save
 *
 * @param[in] *p_master: *p_master
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_blec_bond_master_info_save(blec_bond_master_info_t *p_master);


#ifdef __cplusplus
}
#endif

#endif /* __TBL_BLEC_BOND_MGR_H__ */

