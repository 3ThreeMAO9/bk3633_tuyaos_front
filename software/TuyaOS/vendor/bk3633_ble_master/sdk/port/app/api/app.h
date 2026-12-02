/**
 ****************************************************************************************
 *
 * @file app.h
 *
 * @brief Application entry point
 *
 * Copyright (C) RivieraWaves 2009-2015
 *
 *
 ****************************************************************************************
 */

#ifndef APP_H_
#define APP_H_

/**
 ****************************************************************************************
 * @addtogroup APP
 * @ingroup RICOW
 *
 * @brief Application entry point.
 *
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#include "rwip_config.h"     // SW configuration
#include "rwapp_config.h"
#if (BLE_APP_PRESENT)

#include <stdint.h>          // Standard Integer Definition
#include <co_bt.h>           // Common BT Definitions
#include "arch.h"            // Platform Definitions
#include "gapc_task.h"       // GAPC Definitions

#if (NVDS_SUPPORT)
#include "nvds.h"
#endif // (NVDS_SUPPORT)

/*
 * DEFINES
 ****************************************************************************************
 */

/// Maximal length of the Device Name value
#define APP_DEVICE_NAME_MAX_LEN      (18)

/*
 * MACROS
 ****************************************************************************************
 */

#define APP_HANDLERS(subtask)    {&subtask##_msg_handler_list[0], ARRAY_LEN(subtask##_msg_handler_list)}


void apptc_cmd_encode(uint8_t cmd, uint8_t *data, uint8_t len);

/*
 * ENUMERATIONS
 ****************************************************************************************
 */
enum appm_error
{
    APPM_ERROR_NO_ERROR,
    APPM_ERROR_LINK_LOSS,
    APPM_ERROR_STATE,
    APPM_ERROR_NTFIND_DISABLE,
    APPM_ERROR_LINK_MAX
}; 



/// List of service to add in the database
enum appm_svc_list
{
    #if (BLE_APP_FEE0S)
    APPM_SVC_FEE0S,
    #endif //(BLE_APP_FEE0S)
    
    #if (BLE_APP_FCC0S)
    APPM_SVC_FCC0S,
    #endif //(BLE_APP_FCC0S)
    
    #if (BLE_APP_HT)
    APPM_SVC_HTS,
    #endif //(BLE_APP_HT)
    #if (BLE_APP_DIS)
    APPM_SVC_DIS,
    #endif //(BLE_APP_DIS)
    #if (BLE_APP_BATT)
    APPM_SVC_BATT,
    #endif //(BLE_APP_BATT)
    #if (BLE_APP_HID)
    APPM_SVC_HIDS,
    #endif //(BLE_APP_HID)
    #if (BLE_APP_AM0)
    APPM_SVC_AM0_HAS,
    #endif //(BLE_APP_AM0)

    #if(BLE_APP_ANCS)
    APPM_SVC_ANCSC,
    #endif
    #if(BLE_APP_OADS)
    APPM_SVC_OADS,
    #endif
    #if(BLE_APP_FTMPS)
    APPM_SVC_FTMPS,
    #endif
    #if (BLE_APP_TBS)
    APPM_SVC_TUYA,
    #endif //(BLE_APP_TBS)

    APPM_SVC_LIST_STOP,
};



#if (NVDS_SUPPORT)
/// List of Application NVDS TAG identifiers
enum app_nvds_tag //see enum PARAM_ID 
{
    /// BD Address
    NVDS_TAG_BD_ADDRESS                 = PARAM_ID_BD_ADDRESS,
    NVDS_LEN_BD_ADDRESS                 = PARAM_LEN_BD_ADDRESS,

    /// Device Name
    NVDS_TAG_DEVICE_NAME                = PARAM_ID_DEVICE_NAME,
    NVDS_LEN_DEVICE_NAME                = PARAM_LEN_DEVICE_NAME,

    /// BLE Application Advertising data
    NVDS_TAG_APP_BLE_ADV_DATA           = 0x90,
    NVDS_LEN_APP_BLE_ADV_DATA           = 32,

    /// BLE Application Scan response data
    NVDS_TAG_APP_BLE_SCAN_RESP_DATA     = 0x91,
    NVDS_LEN_APP_BLE_SCAN_RESP_DATA     = 32,

    /// Mouse Sample Rate
    NVDS_TAG_MOUSE_SAMPLE_RATE          = 0x92,
    NVDS_LEN_MOUSE_SAMPLE_RATE          = 1,

    /// Peripheral Bonded
    NVDS_TAG_PERIPH_BONDED              = 0x93,
    NVDS_LEN_PERIPH_BONDED              = 1,

    /// Mouse NTF Cfg
    NVDS_TAG_MOUSE_NTF_CFG              = 0x94,
    NVDS_LEN_MOUSE_NTF_CFG              = 2,

    /// Mouse Timeout value
    NVDS_TAG_MOUSE_TIMEOUT              = 0x95,
    NVDS_LEN_MOUSE_TIMEOUT              = 2,

    /// Peer Device BD Address
    NVDS_TAG_PEER_BD_ADDRESS            = 0x96,
    NVDS_LEN_PEER_BD_ADDRESS            = 7,

    /// Mouse Energy Safe
    NVDS_TAG_MOUSE_ENERGY_SAFE          = 0x97,
    NVDS_LEN_MOUSE_SAFE_ENERGY          = 2,

    /// EDIV (2bytes), RAND NB (8bytes),  LTK (16 bytes), Key Size (1 byte)
//#if MULTI_BOND
//    /// EDIV (2bytes), RAND NB (8bytes),  LTK (16 bytes), Key Size (1 byte)
//    NVDS_TAG_LTK0                        = 0x3E,
//    NVDS_TAG_LTK1                        = 0x3F,
//    NVDS_TAG_LTK2                        = 0x40,
//    NVDS_TAG_LTK_NUM,
//#else
	/// EDIV (2bytes), RAND NB (8bytes),  LTK (16 bytes), Key Size (1 byte)
    NVDS_TAG_LTK                        = 0x98,
//#endif	/* MULTI_BOND */
    NVDS_LEN_LTK                        = 28,

    /// PAIRING
    NVDS_TAG_PAIRING                    = 0x99,
    NVDS_LEN_PAIRING                    = 54,
    
//#if MULTI_BOND
//	NVDS_TAG_BOND_INDEX                    = 0x80,
//    NVDS_LEN_BOND_INDEX                    = 1,
//#endif /* MULTI_BOND */

    /// Audio mode 0 task
//    NVDS_TAG_AM0_FIRST                  = 0x90,
//    NVDS_TAG_AM0_LAST                   = 0x9F,

    /// Local device Identity resolving key
    NVDS_TAG_LOC_IRK                    = 0x9A,
    NVDS_LEN_LOC_IRK                    = KEY_LEN,

    /// Peer device Resolving identity key (+identity address)
//#if MULTI_BOND
//    NVDS_TAG_PEER_IRK0                 = 0xA1,
//    NVDS_TAG_PEER_IRK1                 = 0XA2,
//    NVDS_TAG_PEER_IRK2                 = 0XA3,
//#else
    NVDS_TAG_PEER_IRK                   = 0x9B,
//#endif /* MULTI_BOND */
    
    NVDS_LEN_PEER_IRK                   = sizeof(struct gapc_irk),
        
    ///  device SCAN params
    NVDS_TAG_SCAN_INTV                   = 0x9C,
    NVDS_LEN_SCAN_INTV                   = 2,
    
    NVDS_TAG_SCAN_WD                  = 0x9D,
    NVDS_LEN_SCAN_WD                   = 2,
    
    ///  device CONN params
    NVDS_TAG_CONN_INTV                   = 0x9E,
    NVDS_LEN_CONN_INTV                   = 2,
    
    NVDS_TAG_CONN_LAT                  = 0x9F,
    NVDS_LEN_CONN_LAT                   = 2,
    
    NVDS_TAG_CONN_SUP_TO                  = 0xA0,
    NVDS_LEN_CONN_SUP_TO                   = 2,

    NVDS_TAG_LTK2                        = 0xA1,///
    NVDS_LEN_LTK2                        = 34,

    NVDS_TAG_LTK2_IDX                    = 0xA7,///
    NVDS_LEN_LTK2_IDX_LEN                = 1,
    
};
#endif // (NVDS_SUPPORT)

/// Advertising state machine
enum app_adv_state
{
    /// Advertising activity does not exists
    APP_ADV_STATE_IDLE = 0,
    /// Creating advertising activity
    APP_ADV_STATE_CREATING,
    /// Setting advertising data
    APP_ADV_STATE_SETTING_ADV_DATA,
    /// Setting scan response data
    APP_ADV_STATE_SETTING_SCAN_RSP_DATA,
     /// Updata adv data
    APP_ADV_STATE_UPDATA_ADV_DATA_AFTER_CREATED,
    APP_ADV_STATE_UPDATA_ADV_DATA_AFTER_STARTED,
    /// Advertising activity created
    APP_ADV_STATE_CREATED,
    /// Starting advertising activity
    APP_ADV_STATE_STARTING,
    /// Advertising activity started
    APP_ADV_STATE_STARTED,
    /// Stopping advertising activity
    APP_ADV_STATE_STOPPING,
    APP_ADV_STATE_DELETE,
    
};


#if MULTI_BOND
#define MAX_BOND_DEVICE (NVDS_TAG_LTK_NUM-NVDS_TAG_LTK0)
#endif /* MULTI_BOND */

/*
 * TYPE DEFINITIONS
 ****************************************************************************************
 */

/// Structure containing information about the handlers for an application subtask
struct app_subtask_handlers
{
    /// Pointer to the message handler table
    const struct ke_msg_handler *p_msg_handler_tab;
    /// Number of messages handled
    uint16_t msg_cnt;
};

/// Application environment structure
struct app_env_tag
{
    /// Connection handle
    uint16_t conhdl;
    /// Connection Index
    uint8_t  conidx;
	/// Connection state
    uint8_t connected;
	/// Connection numbers
	uint8_t connum;
    /// Advertising activity index
    uint8_t adv_actv_idx;
    /// Current advertising state (@see enum app_adv_state)
    uint8_t adv_state;
    /// Next expected operation completed event
    uint8_t adv_op;

    /// Scaning activity index
    uint8_t scan_actv_idx;
    /// Current scaning state (@see enum app_scan_state)
    uint8_t scan_state;
    /// Init activity index
    uint8_t init_actv_idx;
    /// Current init state (@see enum app_init_state)
    uint8_t init_state;
    /// Last initialized profile
    uint8_t next_svc;

    /// Bonding status
    bool bonded;

    /// Device Name length
    uint8_t dev_name_len;
    /// Device Name
    uint8_t dev_name[APP_DEVICE_NAME_MAX_LEN];

    /// Local device IRK
    uint8_t loc_irk[KEY_LEN];

    /// Secure Connections on current link
    bool sec_con_enabled;

    /// Counter used to generate IRK
    uint8_t rand_cnt;
    uint8_t role[BLE_CONNECTION_MAX];
    uint8_t slave_con_num;
    uint8_t master_con_num;
};

/*
 * GLOBAL VARIABLE DECLARATION
 ****************************************************************************************
 */

/// Application environment
extern struct app_env_tag app_env;

/*
 * FUNCTION DECLARATIONS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Initialize the BLE demo application.
 ****************************************************************************************
 */
void appm_init(void);

/**
 ****************************************************************************************
 * @brief Add a required service in the database
 ****************************************************************************************
 */
bool appm_add_svc(void);


/**
 ****************************************************************************************
 * @brief
 ****************************************************************************************
 */
void appm_adv_fsm_next(void);

/**
 ****************************************************************************************
 * @brief Send to request to update the connection parameters
 ****************************************************************************************
 */
void appm_update_param(struct gapc_conn_param *conn_param);

/**
 ****************************************************************************************
 * @brief Send a disconnection request
 ****************************************************************************************
 */
void appm_disconnect(uint8_t conidx);

/**
 ****************************************************************************************
 * @brief Retrieve device name
 *
 * @param[out] device name
 *
 * @return name length
 ****************************************************************************************
 */
uint8_t appm_get_dev_name(uint8_t* name);


/**
 ****************************************************************************************
 * @brief delete advertising
 *
 * @param[in] none
 ****************************************************************************************
 */

void appm_delete_advertising(void);

 
/**
 ****************************************************************************************
 * @brief create a advertising
 ****************************************************************************************
 */
void appm_create_advertising(void);

void appm_create_ext_advertising(void);
/**
 ****************************************************************************************
 * @brief set  advertising data
 ****************************************************************************************
 */
void appm_set_adv_data(void);

/**
 ****************************************************************************************
 * @brief set scan rsp data
 ****************************************************************************************
 */
void appm_set_scan_rsp_data(void);

/**
 ****************************************************************************************
 * @brief start_advertising
 ****************************************************************************************
 */
void appm_start_advertising(void);


/**
 ****************************************************************************************
 * @brief stop_advertising
 ****************************************************************************************
 */
void appm_stop_advertising(void);


/**
 ****************************************************************************************
 * @brief Return if the device is currently bonded
 ****************************************************************************************
 */
bool app_sec_get_bond_status(void);

void appm_update_phy_param(uint8_t tx_phy,uint8_t rx_phy,uint8_t phy_opt);
/// @} APP

#endif //(BLE_APP_PRESENT)

#endif // APP_H_
