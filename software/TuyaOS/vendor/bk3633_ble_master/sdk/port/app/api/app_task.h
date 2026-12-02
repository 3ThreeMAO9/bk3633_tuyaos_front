/**
 ****************************************************************************************
 *
 * @file app_task.h
 *
 * @brief Header file - APPTASK.
 *
 * Copyright (C) RivieraWaves 2009-2015
 *
 *
 ****************************************************************************************
 */

#ifndef APP_TASK_H_
#define APP_TASK_H_

/**
 ****************************************************************************************
 * @addtogroup APPTASK Task
 * @ingroup APP
 * @brief Routes ALL messages to/from APP block.
 *
 * The APPTASK is the block responsible for bridging the final application with the
 * RWBLE software host stack. It communicates with the different modules of the BLE host,
 * i.e. @ref SMP, @ref GAP and @ref GATT.
 *
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#include "rwip_config.h"             // SW configuration

#if (BLE_APP_PRESENT)

#include <stdint.h>         // Standard Integer
#include "rwip_task.h"      // Task definitions
#include "ke_task.h"        // Kernel Task

#include "board.h"

/*
 * DEFINES
 ****************************************************************************************
 */

/// Number of APP Task Instances
#define APP_IDX_MAX                 (BLE_CONNECTION_MAX)

/*
 * ENUMERATIONS
 ****************************************************************************************
 */
enum appc_state
{
    APPC_LINK_IDLE,
    
    APPC_CREATE_DB = 1, // 1
    
    APPC_LINK_CONNECTED,

    APPC_SDP_DISCOVERING, 

    APPC_SERVICE_CONNECTED,
    /// Number of defined states.
    APPC_STATE_MAX
    
};
/// States of APP task
enum appm_state
{

       /// Initialization state
    APPM_INIT = 0, // 0
    /// Database create state
    APPM_CREATE_DB = 1, // 1
    /// Ready State
    APPM_READY,
    /// Connected state
    APPM_CONNECTED,

    /// Number of defined states.
    APPM_STATE_MAX
};


/// APP Task messages
/*@TRACE*/
enum app_msg_id
{
    APPM_DUMMY_MSG = TASK_FIRST_MSG(TASK_ID_APP),

    #if (BLE_APP_HT)
    /// Timer used to refresh the temperature measurement value
    APP_HT_MEAS_INTV_TIMER,
    #endif //(BLE_APP_HT)

    #if (BLE_APP_HID)
    /// Timer used to disconnect the moue if no activity is detecter
    APP_HID_MOUSE_TIMEOUT_TIMER,
    #endif //(BLE_APP_HID)

#if 0 
    APP_PARAM_UPDATE_REQ_IND,
    APP_SEND_SECURITY_REQ,
    APP_ANCS_REQ_IND,
    APP_PERIOD_TIMER,
    APP_GATTC_EXC_MTU_CMD,
	APP_GATTC_SDP_TIMER,
#endif

    APP_CLI32K_TIMER,
};

enum bk_timer_msg_id
{
    BK_TIMER0 = APP_CLI32K_TIMER + 1,
    BK_TIMER1,
    BK_TIMER2,
    BK_TIMER3,
    BK_TIMER4,
    BK_TIMER5,
    BK_TIMER6,
    BK_TIMER7,
    BK_TIMER8,
    BK_TIMER9,
    
#if (BOARD_TIMER_MAX_NUM > 10)    
// sw timer10-19
    BK_TIMER10,
    BK_TIMER11,
    BK_TIMER12,
    BK_TIMER13,
    BK_TIMER14,
    BK_TIMER15,
    BK_TIMER16,
    BK_TIMER17,
    BK_TIMER18,
    BK_TIMER19,
#endif

#if (BOARD_TIMER_MAX_NUM > 20) 
// sw timer20-29
    BK_TIMER20,
    BK_TIMER21,
    BK_TIMER22,
    BK_TIMER23,
    BK_TIMER24,
    BK_TIMER25,
    BK_TIMER26,
    BK_TIMER27,
    BK_TIMER28,
    BK_TIMER29,
#endif

#if (BOARD_TIMER_MAX_NUM > 30) 
// sw timer30-39
    BK_TIMER30,
    BK_TIMER31,
    BK_TIMER32,
    BK_TIMER33,
    BK_TIMER34,
    BK_TIMER35,
    BK_TIMER36,
    BK_TIMER37,
    BK_TIMER38,
    BK_TIMER39,
#endif

#if (BOARD_TIMER_MAX_NUM > 40) 
// sw timer40-49
    BK_TIMER40,
    BK_TIMER41,
    BK_TIMER42,
    BK_TIMER43,
    BK_TIMER44,
    BK_TIMER45,
    BK_TIMER46,
    BK_TIMER47,
    BK_TIMER48,
    BK_TIMER49,
#endif

#if (BOARD_TIMER_MAX_NUM > 50) 
// sw timer50-59
    BK_TIMER50,
    BK_TIMER51,
    BK_TIMER52,
    BK_TIMER53,
    BK_TIMER54,
    BK_TIMER55,
    BK_TIMER56,
    BK_TIMER57,
    BK_TIMER58,
    BK_TIMER59,
#endif

#if (BOARD_TIMER_MAX_NUM > 60) 
// sw timer60-63
    BK_TIMER60,
    BK_TIMER61,
    BK_TIMER62,
    BK_TIMER63,
#endif

// sw timer100-109
    BK_TIMER100,
    BK_TIMER101,
    BK_TIMER102,
    BK_TIMER103,
    BK_TIMER104,
    BK_TIMER105,
    BK_TIMER106,
    BK_TIMER107,
    BK_TIMER108,
    BK_TIMER109,
    BK_TIMERX_MAX,
};

#define BK_TIMER_COUNT_ENDLESS      ( 0xFFFFFFFF )

extern void bk_timer_handler(ke_msg_id_t timer_id);

#define BK_TIMERX_HANDLER(x) \
    static int bk_timer##x##_handler(ke_msg_id_t const msgid, void *param, ke_task_id_t const dest_id, ke_task_id_t const src_id) { \
        bk_timer_handler(BK_TIMER##x); \
        return KE_MSG_CONSUMED; \
    }
    
#include "gattc_task.h"
#include "gapm_task.h"
#include "gapc_task.h"

/** @brief BLE initialization completed callback function for application. */
typedef void (*app_ble_init_cmp_cb_t)(void);

/** @brief The gap callback function struct. */
typedef struct {
    void (*gap_appm_build_adv_data_cb)(uint16_t *p_length, uint8_t *p_adv);
    void (*gap_appm_build_scan_rsp_data_cb)(uint16_t *p_length, uint8_t *p_scan_rsp);
    void (*gap_appm_get_adv_param_cb)(struct gapm_adv_create_param *p_adv_param);
    
    void (*gap_adv_stop_evt_cb)(uint8_t status);
    void (*gap_adv_delete_evt_cb)(uint8_t status);
    void (*gap_adv_create_evt_cb)(uint8_t status);
    void (*gap_adv_started_evt_cb)(uint8_t status);
    
    void (*gap_connect_cb)(uint8_t conn_idx, struct gapc_connection_req_ind const *params);
    void (*gap_connection_update_cb)(uint8_t conn_idx, const struct gapc_param_updated_ind *param);
    void (*gap_disconnect_cb)(uint8_t conn_idx, struct gapc_disconnect_ind const *params);
    
    void (*gap_adv_report_cb)(struct gapm_ext_adv_report_ind const *params);
} gap_cb_fun_t;

/** @brief GATT common callback function description. */
typedef struct {
    void (*gatt_mtu_exchange_cb)(uint8_t conn_idx, struct gattc_mtu_changed_ind const *ind);
} gatt_common_cb_fun_t;

/**@brief GATTS Event callback Structures. */
typedef struct {
    void (*gatts_write_cmd_cb)(uint8_t conn_idx, uint8_t *p_data, uint16_t length);                 /**< Handle Value Notification/Indication Event callback. */
} gatts_cb_fun_t;

/**@brief GATTC Event callback Structures. */
typedef struct {
    void (*gattc_srvc_disc_cb)(uint8_t conn_idx, uint8_t status, const void *p_prim_srvc_disc);       /**< Primary Service Discovery Response callback. */
    void (*gattc_inc_srvc_disc_cb)(uint8_t conn_idx, uint8_t status, const void *p_inc_srvc_disc);    /**< Relationship Discovery Response callback. */
    void (*gattc_char_disc_cb)(uint8_t conn_idx, uint8_t status, uint8_t count, const void *p_char_disc);            /**< Characteristic Discovery Response callback. */
    void (*gattc_char_desc_disc_cb)(uint8_t conn_idx, uint8_t status, uint8_t count, const void *p_char_desc_disc);  /**< Descriptor Discovery Response callback. */
    void (*gattc_read_cb)(uint8_t conn_idx, uint8_t status, const void *p_read_rsp);                  /**< Read Response callback. */
    void (*gattc_write_cb)(uint8_t conn_idx, uint8_t status, uint16_t handle);                        /**< Write complete callback. */
    void (*gattc_ntf_ind_cb)(uint8_t conn_idx, const void *p_ntf_ind);                                /**< Handle Value Notification/Indication Event callback. */
    void (*gattc_srvc_browse_cb)(uint8_t conn_idx, uint8_t status, const void *p_browse_srvc);        /**< Service found callback during browsing procedure. */
} gattc_cb_fun_t;

/**@brief SEC register call back. */
typedef struct {
    void (*app_sec_enc_req_cb)(uint8_t conn_idx, void *p_enc_req);                     /**< Security manager module receives encryption request callback. */
    void (*app_sec_enc_ind_cb)(uint8_t conn_idx, uint8_t enc_ind, uint8_t auth);          /**< Security manager module receives encryption indication callback, see @ref SEC_AUTH_FLAG. */
    void (*app_sec_keypress_notify_cb)(uint8_t conn_idx, uint8_t notify_type);    /**< Security manager module receives key press notify callback. */
    void (*app_sec_key_missing_cb)(uint8_t conn_idx, uint8_t reason);          /**< Security manager module receives key missing callback, see @ref sec_key_missing_reason_t. */
} sec_cb_fun_t;

typedef struct {
    app_ble_init_cmp_cb_t   ble_init_cmp_callback;  /**< Callback function for BLE initialization completed */
    gap_cb_fun_t            gap_callbacks;          /**< Callback function for GAP */
    gatt_common_cb_fun_t    gatt_common_callback;   /**< Callback function for GATT common */
    gatts_cb_fun_t          gatts_callback;         /**< Callback function for GATT Server */
    gattc_cb_fun_t          gattc_callback;         /**< Callback function for GATT Client */
    sec_cb_fun_t            sec_callback;           /**< Callback function for SM*/
} app_callback_t;    

extern app_callback_t app_cbs;    
void ble_stack_event_callback_register(app_callback_t *p_app_callback);

/*
 * GLOBAL VARIABLE DECLARATIONS
 ****************************************************************************************
 */

/// @} APPTASK

#endif //(BLE_APP_PRESENT)

#endif // APP_TASK_H_
