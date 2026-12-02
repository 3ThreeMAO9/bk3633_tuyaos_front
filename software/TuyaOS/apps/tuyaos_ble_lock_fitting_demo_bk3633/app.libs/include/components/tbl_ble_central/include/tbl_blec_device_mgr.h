/**
 * @file tbl_blec_device_mgr.h
 * @brief This is tbl_blec_device_mgr file
 * @version 1.0
 * @date 2021-09-10
 *
 * @copyright Copyright 2021-2023 Tuya Inc. All Rights Reserved.
 *
 */

#ifndef __TBL_BLEC_DEVICE_MGR_H__
#define __TBL_BLEC_DEVICE_MGR_H__

#include "tuya_cloud_types.h"
#include "tuya_error_code.h"

#include "tbl_blec_def.h"
#include "tbl_blec_access_layer.h"

#ifdef __cplusplus
extern "C" {
#endif

/***********************************************************************
 ********************* constant ( macro and enum ) *********************
 **********************************************************************/
#define BLEC_CHECK_CONN_HANDLE(x)\
do{\
    if (x >= tbl_blec_multi_link_max_num) {\
        BLEC_LOG_ERR("%s conn handle=[%d] illegal", __func__, x);\
        return OPRT_INVALID_PARM;\
    }\
}while (0)

#define BLEC_CHECK_CONN_HANDLE_NO_RETURN(x)\
do{\
    if (x >= tbl_blec_multi_link_max_num) {\
        BLEC_LOG_ERR("%s conn handle=[%d] illegal", __func__, x);\
        return;\
    }\
}while (0)

#define BLEC_GET_DEV_MGR_NODE_INFO(x)   (&blec_dev_mgr_node[x])
#define BLEC_GET_DVE_STATUS(x)          (&blec_dev_mgr_node[x].status)
#define BLEC_GET_DVE_ROLE(x)            (&blec_dev_mgr_node[x].role)
#define BLEC_GET_DVE_PEER_INFO(x)       (&blec_dev_mgr_node[x].peer_info)
#define BLEC_GET_DVE_ACCESS_INFO(x)     (&blec_dev_mgr_node[x].access_info)
#define BLEC_GET_DVE_ATTACH_INFO(x)     (&blec_dev_mgr_node[x].attach_info)

#define BELC_CHAR_HANDLE_NBS            ( 4 ) //!< include WRITE_CHAR + NOTIFY_CHAR + READ_CHAR + CCCD_CHAR
#define BLEC_CHAR_HANDLE_SIZE           ( SIZEOF(UINT16_T) * BELC_CHAR_HANDLE_NBS )

/***********************************************************************
 ********************* struct ******************************************
 **********************************************************************/
typedef struct {
    UINT8_T    firmware_version[3];
    UINT8_T    hardware_version[3];
} BLEC_ATTACH_INFO_T;

typedef struct {
    TBL_BLEC_DEVICE_STATUS_E    status;         //!< device status
    // peer info
    TAL_BLE_PEER_INFO_T         peer_info;      //!< device peer info, include gap & gatt params
    //UINT8_T                   role;           //!< 1-Gatt Server Role 2-Gatt Client Role
    UINT8_T                     bonding_connect; //!< 1-means reconnect and pair success
    // access info
    BLEC_ACCESS_INFO_T          access_info;    //!< access info, used for session communication
    // attach info
    BLEC_ATTACH_INFO_T          attach_info;    //!< device attach info
} BLEC_DEV_MANAGE_T;

/**@brief    Table of the relationship between Device Address Information and Characteristic Handles. */
typedef struct {
    TAL_BLE_ADDR_T  peer_addr;
    UINT16_T        char_handle[BELC_CHAR_HANDLE_NBS];
} BLEC_DEV_CHAR_HANDLE_T;

/***********************************************************************
 ********************* variable ****************************************
 **********************************************************************/
extern BLEC_DEV_MANAGE_T *blec_dev_mgr_node;
extern UINT8_T tbl_blec_multi_link_max_num;

/***********************************************************************
 ********************* function ****************************************
 **********************************************************************/

/**
 * @brief tbl_blec_device_mgr_update_char_handle
 *
 * @param[in] peer_addr: peer_addr
 * @param[in] *p_char_handle: *p_char_handle
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_blec_device_mgr_update_char_handle(TAL_BLE_ADDR_T peer_addr, UINT16_T *p_char_handle);

/**
 * @brief tbl_blec_device_mgr_load_char_handle
 *
 * @param[in] peer_addr: peer_addr
 * @param[in] *p_char_handle: *p_char_handle
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_blec_device_mgr_load_char_handle(TAL_BLE_ADDR_T peer_addr, UINT16_T *p_char_handle);

/**
 * @brief tbl_blec_device_mgr_delete_char_handle
 *
 * @param[in] peer_addr: peer_addr
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_blec_device_mgr_delete_char_handle(TAL_BLE_ADDR_T peer_addr);

/**
 * @brief tbl_blec_device_mgr_get_connected_nb
 *
 * @param[in] 
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
UINT16_T tbl_blec_device_mgr_get_connected_nb(VOID_T);

/**
 * @brief tbl_blec_func_manage_init
 *
 * @param[in] bond_slave_max_num: bond_slave_max_num
 * @param[in] multi_link_max_num: multi_link_max_num
 * @param[in] serv_disc_filter: serv_disc_filter
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_blec_func_manage_init(UINT8_T bond_slave_max_num, UINT8_T multi_link_max_num, BOOL_T serv_disc_filter);


#ifdef __cplusplus
}
#endif

#endif /* __TBL_BLEC_DEVICE_MGR_H__ */

