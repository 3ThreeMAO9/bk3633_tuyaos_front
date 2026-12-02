/**
 * @file tbl_blec_def.h
 * @brief This is tbl_blec_def file
 * @version 1.0
 * @date 2021-09-10
 *
 * @copyright Copyright 2021-2023 Tuya Inc. All Rights Reserved.
 *
 */

#ifndef __TBL_BLEC_DEF_H__
#define __TBL_BLEC_DEF_H__

#include "tuya_cloud_types.h"
#include "tuya_error_code.h"

#include "tkl_bluetooth.h"
#include "tal_bluetooth.h"
#include "tal_sw_timer.h"
#include "tal_memory.h"
#include "tal_system.h"
#include "tal_utc.h"
#include "tal_rtc.h"
#include "tal_util.h"
#include "tal_log.h"

#include "tuya_ble_type.h"
#include "tuya_ble_port.h"
#include "tuya_ble_api.h"
#include "tuya_ble_mem.h"
#include "tuya_ble_log.h"
#include "tuya_ble_main.h"
#include "tuya_ble_secure.h"
#include "tuya_ble_data_handler.h"
#include "tuya_ble_mutli_tsf_protocol.h"

#ifdef __cplusplus
extern "C" {
#endif

/***********************************************************************
 ********************* constant ( macro and enum ) *********************
 **********************************************************************/
#define BLEC_LOG_DEBUG(...)                 TUYA_BLE_LOG_DEBUG(__VA_ARGS__)
#define BLEC_LOG_ERR(...)                   TUYA_BLE_LOG_ERROR(__VA_ARGS__)
#define BLEC_LOG_INFO(...)                  TUYA_BLE_LOG_INFO(__VA_ARGS__)

#define BLEC_LOG_HEXDUMP_DEBUG(...)         TUYA_BLE_LOG_HEXDUMP_DEBUG(__VA_ARGS__)
#define BLEC_LOG_HEXDUMP_ERR(...)           TUYA_BLE_LOG_HEXDUMP_ERROR(__VA_ARGS__)
#define BLEC_LOG_HEXDUMP_INFO(...)          TUYA_BLE_LOG_HEXDUMP_INFO(__VA_ARGS__)

/**< Maximum number of connect links role as master. */
#ifndef MASTER_CONN_LINK_MAX_NUM
#define MASTER_CONN_LINK_MAX_NUM            ( 4 )
#endif

/**< Maximum number of connect links role as slave. */
#ifndef SLAVE_CONN_LINK_MAX_NUM
#define SLAVE_CONN_LINK_MAX_NUM             ( 1 )
#endif

/**< Support services discover filter. */
#ifndef BLEC_SUPPORT_SERV_DISC_FILTER
#define BLEC_SUPPORT_SERV_DISC_FILTER       ( 0 )
#endif

/**< Maximum number of bond slave dev. */
#ifndef BLEC_BOND_SLAVE_MAX_NUM
#define BLEC_BOND_SLAVE_MAX_NUM             ( 8 )
#endif

/**< Total number of connect links. */
#define TBL_BLEC_MULTI_LINK_MAX_NUM         ( MASTER_CONN_LINK_MAX_NUM + SLAVE_CONN_LINK_MAX_NUM )

#define TBL_BLEC_DATA_MTU_MAX               ( 247 )   // Include opcode + len
#define TBL_BLEC_DATA_TRANSPORT_MAX         ( TAL_BLEC_DATA_MTU_MAX - 3 )
#define TBL_BLEC_PROTOCOL_VERSION_V3        ( 0x03 )
#define TBL_BLEC_PROTOCOL_VERSION_V4        ( 0x04 )
#define TBL_BLEC_PROTOCOL_VERSION_V5        ( 0x05 )

typedef enum {
    BLEC_DEV_STATUS_NONE = 0x00,
    BLEC_DEV_STATUS_CONNECTING,
    BLEC_DEV_STATUS_GATT_CONNECTED,
    BLEC_DEV_STATUS_GATT_CONNECTED_DISCOVERY,
    BLEC_DEV_STATUS_PAIRING,
    BLEC_DEV_STATUS_BIND_SUCCESS,
    BLEC_DEV_STATUS_BIND_FAIL,

    BLEC_DEV_STATUS_REBIND_SUCCESS,
    BLEC_DEV_STATUS_REBIND_FAIL,

    BLEC_DEV_STATUS_UNBIND_SUCCESS,
    BLEC_DEV_STATUS_UNBIND_FAIL,

    BLEC_DEV_STATUS_GATT_DISCONNECTED,

    BLEC_DEV_STATUS_WRONG,
    BLEC_DEV_STATUS_NO_CHANGE = 0xFF,
} TBL_BLEC_DEVICE_STATUS_E;

typedef enum {
    BLEC_TYPE_UNKNOW = 0,
    BLEC_TYPE_ANDROID,
    BLEC_TYPE_GATAWAY,
    BLEC_TYPE_APPLET,
    BLEC_TYPE_LOCK_FITTING,
    BLEC_TYPE_IOS,
} BLEC_DEV_SRC_TYPE;

#if (BLEC_DEV_TYPE_LOCK_FITTING)
#define TBL_BLEC_DEV_SRC_TYPE   ( BLEC_TYPE_LOCK_FITTING )
#elif (BLEC_DEV_TYPE_GATAWAY)
#define TBL_BLEC_DEV_SRC_TYPE   ( BLEC_TYPE_GATAWAY )
#else
#define TBL_BLEC_DEV_SRC_TYPE   ( BLEC_TYPE_LOCK_FITTING )
#endif

#if (BLEC_SUPPORT_PV3 && BLEC_SUPPORT_PV4)
#define BLEC_SUPPORT_PV         ( (1<<3) + (1<<4) + (1<<5) )
#elif (BLEC_SUPPORT_PV4)
#define BLEC_SUPPORT_PV         ( (0<<3) + (1<<4) + (1<<5) )
#elif (BLEC_SUPPORT_PV3)
#define BLEC_SUPPORT_PV         ( (1<<3) + (0<<4) + (0<<5) )
#else
#define BLEC_SUPPORT_PV         ( (0<<3) + (0<<4) + (0<<5) )
#endif

#define BSWAP_16(x)   \
            (UINT16_T)((((UINT16_T)(x) & 0x00ff) << 8) | \
            (((UINT16_T)(x) & 0xff00) >> 8) )

#define BSWAP_32(x)   \
            (UINT32_T)((((UINT32_T)(x) & 0xff000000) >> 24) | \
            (((UINT32_T)(x) & 0x00ff0000) >> 8) | \
            (((UINT32_T)(x) & 0x0000ff00) << 8) | \
            (((UINT32_T)(x) & 0x000000ff) << 24))

#define CEIL_DIV(A, B)      (((A) + (B) - 1) / (B))

#define TBL_BLEC_CHECK_PARAM(x, y)\
do{\
    if ((x) != (y)) {\
        BLEC_LOG_ERR("%s param err %d %d", __func__, x, y);\
        return;\
    }\
}while (0)

#define TBL_BLEC_CHECK_NULL(x)\
do{\
    if (NULL == (x)) {\
        BLEC_LOG_ERR("%s malloc failed.", __func__);\
        return;\
    }\
}while (0)

#define TBL_BLEC_CHECK_NULL_RETURN(x, y)\
do{\
    if (NULL == (x)) {\
        BLEC_LOG_ERR("%s malloc failed.", __func__);\
        return (y);\
    }\
}while (0)

#define BLEC_INVALID_CONN_HANDLE        ( 0xFFFF )

// custom vendor opcode
#define BLEC_VENDOR_OPCODE_SERV_DISC_FILTER    ( 0x0200 )
#define BLEC_VENDOR_OPCODE_CANCEL_CONNECTING   ( 0x0201 )

#if (TBL_BLEC_MULTI_LINK_MAX_NUM > 5)
#error "TBL_BLEC_MULTI_LINK_MAX_NUM can not exceed 5, restricted by the max number of blec_oprt_timers"
#endif

/***********************************************************************
 ********************* struct ******************************************
 **********************************************************************/
typedef VOID* BLEC_HANDLE;

typedef struct {
    UINT8_T *p_data;
    UINT32_T data_len;
} BLEC_DATA_T;

#pragma pack(1)
typedef struct {
    UINT32_T period;
    TIMER_TYPE type;
    INT32_T id;
    VOID_T (*cb)(VOID_T *, VOID_T *);
} BLEC_TIMER_PARA_T;
#pragma pack()

/***********************************************************************
 ********************* variable ****************************************
 **********************************************************************/


/***********************************************************************
 ********************* function ****************************************
 **********************************************************************/


#ifdef __cplusplus
}
#endif

#endif /* __TBL_BLEC_DEF_H__ */

