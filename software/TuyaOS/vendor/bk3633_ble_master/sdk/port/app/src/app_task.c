/**
 ****************************************************************************************
 *
 * @file appm_task.c
 *
 * @brief RW APP Task implementation
 *
 * Copyright (C) RivieraWaves 2009-2015
 *
 *
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @addtogroup APPTASK
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#include "rwip_config.h"          // SW configuration


#if (BLE_APP_PRESENT)

#include "rwapp_config.h"
#include "app_task.h"             // Application Manager Task API
#include "app.h"                  // Application Manager Definition
#include "gapc_task.h"            // GAP Controller Task API
#include "gapm_task.h"            // GAP Manager Task API
#include "arch.h"                 // Platform Definitions
#include <string.h>
#include "co_utils.h"
#include "ke_timer.h"             // Kernel timer
#include "gpio.h"
#include "app.h"  
#include "app_scan.h"  
//#include "app_adv.h"
#include "app_sec.h"
//#include "app_mesh_adv.h"
#include "app_init.h"
#include "gap.h"
#if (BLE_APP_TBS)
#include "app_tbs.h"
#endif //(BLE_APP_TBS)

#if (BLE_APP_FEE0S)
#include "app_fee0.h"              //  Module Definition
#endif //(BLE_APP_FEE0S)

#if (BLE_APP_FCC0S)
#include "app_fcc0.h"              //  Module Definition
#endif //(BLE_APP_FCC0S)

#if (BLE_APP_OADS)
#include "app_oads.h"             
#include "oads_task.h"   
#endif 

#if (BLE_APP_FTMPS)
#include "app_ftmp.h"
#include "ftmps_task.h"
#endif

#if (BLE_APP_ANCS)
#include "app_ancsc.h"
#include "ancsc_task.h"
#endif 

#if (BLE_APP_SEC)
#include "app_sec.h"              // Security Module Definition
#endif //(BLE_APP_SEC)

#if (BLE_APP_HT)
#include "app_ht.h"               // Health Thermometer Module Definition
#include "htpt_task.h"
#endif //(BLE_APP_HT)

#if (BLE_APP_DIS)
#include "app_dis.h"              // Device Information Module Definition
#include "diss_task.h"
#endif //(BLE_APP_DIS)

#if (BLE_APP_BATT)
#include "app_batt.h"             // Battery Module Definition
#include "bass_task.h"
#endif //(BLE_APP_BATT)

#if (BLE_APP_HID)
#include "app_hid.h"              // HID Module Definition
#include "hogpd_task.h"
#endif //(BLE_APP_HID)

#if (BLE_APP_AM0)
#include "app_am0.h"             // Audio Mode 0 Application
#endif //(BLE_APP_AM0)

#if (DISPLAY_SUPPORT)
#include "app_display.h"          // Application Display Definition
#endif //(DISPLAY_SUPPORT)

#include "gattc_task.h"
#include "user_config.h"
#include "gattm_int.h"
#include "tuya_cloud_types.h"
#include "board.h"

static uint8_t phy_change_state=0;

//!< stack events cb to application
app_callback_t app_cbs;

void ble_stack_event_callback_register(app_callback_t *p_app_callback)
{
    if (!p_app_callback) {
        uart_printf("%s, is null\r\n", __func__);
        return;
    }
    
    memcpy(&app_cbs, p_app_callback, sizeof(app_callback_t));
}

/*
 * LOCAL FUNCTION DEFINITIONS
 ****************************************************************************************
 */

static uint8_t app_get_handler(const struct app_subtask_handlers *handler_list_desc,
                               ke_msg_id_t msgid,
                               void *param,
                               ke_task_id_t src_id)
{
    // Counter
    uint8_t counter;

    // Get the message handler function by parsing the message table
    for (counter = handler_list_desc->msg_cnt; 0 < counter; counter--)
    {
        struct ke_msg_handler handler
                = /*(struct ke_msg_handler)*/(*(handler_list_desc->p_msg_handler_tab + counter - 1));

        if ((handler.id == msgid) ||
            (handler.id == KE_MSG_DEFAULT_HANDLER))
        {
            // If handler is NULL, message should not have been received in this state
            ASSERT_ERR(handler.func);

            return (uint8_t)(handler.func(msgid, param, TASK_APP, src_id));
        }
    }

    // If we are here no handler has been found, drop the message
    return (KE_MSG_CONSUMED);
}

#if MULTI_BOND
void appm_find_ltk(bd_addr_t addr)
{
    uint8_t length;
    struct gapc_irk irk;

    length = NVDS_LEN_PEER_IRK;
    for(uint8_t i=0;i<app_sec_env.bond_num;i++)
    {
        if (nvds_get(NVDS_TAG_PEER_IRK0+i, &length, (uint8_t *)&irk) == NVDS_OK)
        {
            if(!memcmp(addr.addr,&irk.addr.addr,GAP_BD_ADDR_LEN))
            {
                uart_printf("get ltk ok\r\n",i);
                nvds_get(NVDS_TAG_LTK0+i, &length,app_sec_env.ltk_buff) ;
                app_sec_env.ltk_buff_statu = true;
                break;    
            }
        }
    }  


}
void appm_gapm_resolv_dev_addr(bd_addr_t addr)
{
    uint8_t length;
    struct gapc_irk irk;

    uart_printf("%s,%d\r\n",__func__,app_sec_env.bond_num);
    struct gapm_resolv_addr_cmd* cmd = KE_MSG_ALLOC_DYN(GAPM_RESOLV_ADDR_CMD,
            TASK_GAPM, TASK_APP, gapm_resolv_addr_cmd,sizeof(struct gap_sec_key)*app_sec_env.bond_num);

    cmd->operation = GAPM_RESOLV_ADDR;
    cmd->nb_key = 0;

    memcpy(cmd->addr.addr,addr.addr,sizeof(bd_addr_t));

    length = NVDS_LEN_PEER_IRK;
    for(uint8_t i=0;i<app_sec_env.bond_num;i++)
    {
        if (nvds_get(NVDS_TAG_PEER_IRK0+i, &length, (uint8_t *)&irk) == NVDS_OK)
        {
            uart_printf("get irk%d ok\r\n",i);
            memcpy(cmd->irk[cmd->nb_key++].key,irk.irk.key,sizeof(struct gap_sec_key));         
        }
    }  
     
    ke_msg_send(cmd);
}
static int gapm_addr_solved_ind_handler(ke_msg_id_t const msgid,
                                 struct gapm_addr_solved_ind const *p_ind,
                                 ke_task_id_t const dest_id,
                                 ke_task_id_t const src_id)
{

    uint8_t length;

    uart_printf("%s\r\n",__func__);

    uart_printf("index:%d,addr ",p_ind->index);
    for(int i = 0;i < 6;i++)
    {
        uart_printf(":%02x ",p_ind->addr.addr[i]);

    }uart_printf("\r\n");

    length = NVDS_LEN_LTK;

    if (nvds_get(NVDS_TAG_LTK0+p_ind->index, &length,app_sec_env.ltk_buff) == NVDS_OK)  
    {
        uart_printf("get ltk ok\r\n");
        app_sec_env.ltk_buff_statu = true;
    }      

    return (KE_MSG_CONSUMED);  
}
#endif /* MULTI_BOND */
/*
 * MESSAGE HANDLERS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Handles GAPM_ACTIVITY_CREATED_IND event
 *
 * @param[in] msgid     Id of the message received.
 * @param[in] param     Pointer to the parameters of the message.
 * @param[in] dest_id   ID of the receiving task instance.
 * @param[in] src_id    ID of the sending task instance.
 *
 * @return If the message was consumed or not.
 ****************************************************************************************
 */
static int gapm_activity_created_ind_handler(ke_msg_id_t const msgid,
                                             struct gapm_activity_created_ind const *p_param,
                                             ke_task_id_t const dest_id,
                                             ke_task_id_t const src_id)
{
    uart_printf("%s, p_param->actv_type=%x,p_param->actv_idx=%x\r\n",__func__,p_param->actv_type,p_param->actv_idx);
    if ((app_env.adv_state == APP_ADV_STATE_CREATING) && (p_param->actv_type == GAPM_ACTV_TYPE_ADV) && (p_param->actv_idx==0) )
    {
        // Store the advertising activity index
        app_env.adv_actv_idx = p_param->actv_idx;
        
    }

    if((app_env.scan_state == APP_SCAN_STATE_CREATING) && (p_param->actv_type == GAPM_ACTV_TYPE_SCAN))
    {
        // Store the scaning activity index
        app_env.scan_actv_idx = p_param->actv_idx;
        app_env.scan_state = APP_SCAN_STATE_CREATED;
    }   
    else if((app_env.init_state == APP_INIT_STATE_CREATING) && (p_param->actv_type == GAPM_ACTV_TYPE_INIT))
    {
        // Store the scaning activity index
        app_env.init_actv_idx = p_param->actv_idx;
        app_env.init_state = APP_INIT_STATE_CREATED;
        
    }

    return (KE_MSG_CONSUMED);
}

/**
 ****************************************************************************************
 * @brief Handles GAPM_ACTIVITY_STOPPED_IND event.
 *
 * @param[in] msgid     Id of the message received.
 * @param[in] param     Pointer to the parameters of the message.
 * @param[in] dest_id   ID of the receiving task instance.
 * @param[in] src_id    ID of the sending task instance.
 *
 * @return If the message was consumed or not.
 ****************************************************************************************
 */
static int gapm_activity_stopped_ind_handler(ke_msg_id_t const msgid,
                                             struct gapm_activity_stopped_ind const *p_param,
                                             ke_task_id_t const dest_id,
                                             ke_task_id_t const src_id)
{
    uart_printf("%s,type=%x, adv_stop=%d\r\n",__func__,p_param->actv_type, p_param->per_adv_stop);

    if ((app_env.adv_state == APP_ADV_STATE_STARTED) && (p_param->actv_type == GAPM_ACTV_TYPE_ADV))
    {
        // Act as if activity had been stopped by the application
        // Perform next operation
        // Go created state
//        app_env.adv_state = APP_ADV_STATE_CREATED;   
        
//        app_env.adv_state = APP_ADV_STATE_STOPPING;
        if (p_param->per_adv_stop) {
            uart_printf("adv stop because connect\r\n");
            app_env.adv_state = APP_ADV_STATE_CREATED;
        } else {
            uart_printf("adv stop \r\n");
            appm_stop_advertising();
        }
//        if(app_env.slave_con_num<SLAVE_CON_NUM)
//        {
//            appm_start_advertising();
//        }


    }
    else if((app_env.scan_state == APP_SCAN_STATE_STARTED) && (p_param->actv_type == GAPM_ACTV_TYPE_SCAN))
    {        
        // Act as if activity had been stopped by the application
//         app_env.scan_state = APP_SCAN_STATE_CREATED;
        appm_stop_scaning();
    }
    else if(p_param->actv_type == GAPM_ACTV_TYPE_INIT)
    {
        /*
         * The init activity can be stopped by the controller at any time
         * (connection failure, cancel, timeout...). Always return to CREATED
         * so the next connect request is not silently dropped.
         * The old code only handled CONECTED/STOPPING, so a failed connection
         * left init_state stuck in CONECTTING forever.
         */
        uart_printf("init activity stopped, init_state:%d -> CREATED\r\n", app_env.init_state);
        if (app_env.init_state != APP_INIT_STATE_IDLE) {
            app_env.init_state = APP_INIT_STATE_CREATED;
        }
    }

    return (KE_MSG_CONSUMED);
}

/**
 ****************************************************************************************
 * @brief Handles GAPM_PROFILE_ADDED_IND event
 *
 * @param[in] msgid     Id of the message received.
 * @param[in] param     Pointer to the parameters of the message.
 * @param[in] dest_id   ID of the receiving task instance.
 * @param[in] src_id    ID of the sending task instance.
 *
 * @return If the message was consumed or not.
 ****************************************************************************************
 */
static int gapm_profile_added_ind_handler(ke_msg_id_t const msgid,
                                          struct gapm_profile_added_ind *param,
                                          ke_task_id_t const dest_id,
                                          ke_task_id_t const src_id)
{ 
    // Current State
    ke_state_t state = ke_state_get(dest_id);
    uart_printf("%s prf_task_id:%d,prf_task_nb:%d,start_hdl:%d\r\n",__func__,param->prf_task_id, param->prf_task_nb,param->start_hdl);
    if (state == APPM_CREATE_DB)
    {
        switch (param->prf_task_id)
        {
            #if (BLE_APP_AM0)
            case (TASK_ID_AM0_HAS):
            {
                app_am0_set_prf_task(param->prf_task_nb);
            } break;
            #endif //(BLE_APP_AM0)

            default: /* Nothing to do */ break;
        }
    }
    else
    {
        ASSERT_INFO(0, state, src_id);
    }

    return KE_MSG_CONSUMED;
}

/**
 ****************************************************************************************
 * @brief Handles GAP manager command complete events.
 *
 * @param[in] msgid     Id of the message received.
 * @param[in] param     Pointer to the parameters of the message.
 * @param[in] dest_id   ID of the receiving task instance (TASK_GAP).
 * @param[in] src_id    ID of the sending task instance.
 *
 * @return If the message was consumed or not.
 ****************************************************************************************
 */
static int gapm_cmp_evt_handler(ke_msg_id_t const msgid,
                                struct gapm_cmp_evt const *param,
                                ke_task_id_t const dest_id,
                                ke_task_id_t const src_id)
{
    #if (NVDS_SUPPORT)
    uint8_t key_len = KEY_LEN;
    #endif //(NVDS_SUPPORT)
    uart_printf("%s operation:0x%x,status:0x%x\r\n", __func__, param->operation, param->status);
    switch(param->operation)
    {
        // Reset completed
        case (GAPM_RESET)://0x01
        {
            if(param->status == GAP_ERR_NO_ERROR)
            {
                #if (NVDS_SUPPORT)
                nvds_tag_len_t len;
                #endif //(NVDS_SUPPORT)
                #if (BLE_APP_HID)
                app_hid_start_mouse();
                #endif //(BLE_APP_HID)

                // Set Device configuration
                struct gapm_set_dev_config_cmd* cmd = KE_MSG_ALLOC(GAPM_SET_DEV_CONFIG_CMD,
                                                                   TASK_GAPM, TASK_APP,
                                                                   gapm_set_dev_config_cmd);
                // Set the operation
                cmd->operation = GAPM_SET_DEV_CONFIG;
                // Set the device role - Peripheral / central
                cmd->role      = GAP_ROLE_ALL;//GAP_ROLE_PERIPHERAL;
                
                #if (BLE_APP_SEC_CON)
                // The Max MTU is increased to support the Public Key exchange
                // HOWEVER, with secure connections enabled you cannot sniff the 
                // LEAP and LEAS protocols
                cmd->max_mtu = 160;
                cmd->pairing_mode = GAPM_PAIRING_SEC_CON | GAPM_PAIRING_LEGACY;
                #else // !(BLE_APP_SEC_CON)
                // Do not support secure connections
                cmd->pairing_mode = GAPM_PAIRING_LEGACY;
                #endif //(BLE_APP_SEC_CON)
                
                // Set Data length parameters
                cmd->sugg_max_tx_octets = LE_MAX_OCTETS;
                cmd->sugg_max_tx_time   = LE_MAX_TIME;
                
                //cmd->max_mtu = 527;
                cmd->max_mtu = 247;
                
                #if (BLE_APP_HID)
                // Enable Slave Preferred Connection Parameters present 
                cmd->att_cfg = GAPM_MASK_ATT_SLV_PREF_CON_PAR_EN;
                #endif //(BLE_APP_HID)

                // Host privacy enabled by default
                cmd->privacy_cfg = 0;
                

                #if (NVDS_SUPPORT)
                if (nvds_get(NVDS_TAG_BD_ADDRESS, &len, &cmd->addr.addr[0]) == NVDS_OK)
                {
                    // Check if address is a static random address
                    if ((cmd->addr.addr[5] & 0xc0) == 0xc0)
                    {
                        // Host privacy enabled by default
                        cmd->privacy_cfg |= GAPM_PRIV_CFG_PRIV_ADDR_BIT;
                    }
                }
                else
                {
                    memcpy(&cmd->addr.addr[0],&co_default_bdaddr.addr[0],BD_ADDR_LEN);
                    if ((cmd->addr.addr[5] & 0xc0) == 0xc0)
                    {
                        // Host privacy enabled by default
                        cmd->privacy_cfg |= GAPM_PRIV_CFG_PRIV_ADDR_BIT;
                    }
                }
                #endif //(NVDS_SUPPORT)

                #if (BLE_APP_AM0)
                cmd->audio_cfg   = GAPM_MASK_AUDIO_AM0_SUP;
                #endif //(BLE_APP_AM0)


                #if (NVDS_SUPPORT)
//                if ((app_sec_get_bond_status()==true) &&
//                    (nvds_get(NVDS_TAG_LOC_IRK, &key_len, app_env.loc_irk) == NVDS_OK))
//                {
//                    memcpy(cmd->irk.key, app_env.loc_irk, 16);
//                }
//                else
                #endif //(NVDS_SUPPORT)
                {
                    memset((void *)&cmd->irk.key[0], 0x00, KEY_LEN);
                }
                // Send message
                ke_msg_send(cmd);
            }
            else
            {
                ASSERT_ERR(0);
            }
        }
        break;

        case (GAPM_PROFILE_TASK_ADD)://0x1b
        {
            // Add the next requested service
            if (!appm_add_svc())
            {
                // Go to the ready state
//                ke_state_set(TASK_APP, APPM_READY);

                // No more service to add, start advertising
                #if (BLE_PERIPHERAL)               
                 // No more service to add, create advertising                
                if(app_env.adv_state == APP_ADV_STATE_IDLE)
                {
                    #if ENABLE_EXT_ADV
                    appm_create_ext_advertising();
                    #else
                    appm_create_advertising();
                    #endif
                }
                #endif

                #if (BLE_OBSERVER || BLE_CENTRAL)
                // No more service to add, start scaning
                if(app_env.scan_state==APP_SCAN_STATE_IDLE)
                {
                    appm_create_scaning();
                }
                #endif
                
                #if (BLE_CENTRAL)
                if(app_env.init_state == APP_INIT_STATE_IDLE)
                {
                    appm_create_init();
                }
                #endif
                
                //!< here the bk ble stack init complete
                if (app_cbs.ble_init_cmp_callback != NULL) {
                    (*app_cbs.ble_init_cmp_callback)();
                }

#if ( 0 )
//                ke_timer_set(APP_PERIOD_TIMER,TASK_APP,100);
#endif
            }
        }
        break;

        case (GAPM_GEN_RAND_NB) ://0x1a
        {
            if (app_env.rand_cnt == 1)
            {
                // Generate a second random number
                app_env.rand_cnt++;
                struct gapm_gen_rand_nb_cmd *cmd = KE_MSG_ALLOC(GAPM_GEN_RAND_NB_CMD,
                                                                TASK_GAPM, TASK_APP,
                                                                gapm_gen_rand_nb_cmd);
                cmd->operation = GAPM_GEN_RAND_NB;
                ke_msg_send(cmd);
            }
            else
            {
                struct gapm_set_irk_cmd *cmd = KE_MSG_ALLOC(GAPM_SET_IRK_CMD,
                                                        TASK_GAPM, TASK_APP,
                                                        gapm_set_irk_cmd);
                app_env.rand_cnt=0;
                ///  - GAPM_SET_IRK
                cmd->operation = GAPM_SET_IRK;
                memcpy(&cmd->irk.key[0], &app_env.loc_irk[0], KEY_LEN);
                ke_msg_send(cmd);
            }
        }
        break;

        case (GAPM_SET_IRK):
        {
            // ASSERT_INFO(param->status == GAP_ERR_NO_ERROR, param->operation, param->status);

            #if (BLE_APP_SEC)
            #if (NVDS_SUPPORT)
            //if (app_sec_get_bond_status()==false)
            if (nvds_get(NVDS_TAG_LOC_IRK, &key_len, app_env.loc_irk) != NVDS_OK)
            {               
                if (nvds_put(NVDS_TAG_LOC_IRK, KEY_LEN, (uint8_t *)&app_env.loc_irk) != NVDS_OK)
                {
                    ASSERT_INFO(0, 0, 0);
                }
            }
            #endif 
            #endif //(BLE_APP_SEC)
            app_env.rand_cnt = 0;


             // Go to the create db state
            ke_state_set(TASK_APP, APPC_CREATE_DB);//ke_state_set(TASK_APP, APPM_CREATE_DB);

            // Add the first required service in the database
            // and wait for the PROFILE_ADDED_IND
            appm_add_svc();
                #if (BLE_OBSERVER || BLE_CENTRAL)
                // No more service to add, start scaning
               // appm_update_scan_state(true);
                #endif
                
                #if (BLE_CENTRAL)
               // appm_update_init_state(true);
                #endif

        }
        break;

        // Device Configuration updated
        case (GAPM_SET_DEV_CONFIG):
        {
            ASSERT_INFO(param->status == GAP_ERR_NO_ERROR, param->operation, param->status);

            #if (BLE_APP_SEC)
            if (app_sec_get_bond_status()==true) 
            {
                #if (NVDS_SUPPORT)
                // If Bonded retrieve the local IRK from NVDS
                if (nvds_get(NVDS_TAG_LOC_IRK, &key_len, app_env.loc_irk) == NVDS_OK)
                {
                    // Set the IRK in the GAP
                    struct gapm_set_irk_cmd *cmd = KE_MSG_ALLOC(GAPM_SET_IRK_CMD,
                                                                TASK_GAPM, TASK_APP,
                                                                gapm_set_irk_cmd);
                    ///  - GAPM_SET_IRK: 
                    cmd->operation = GAPM_SET_IRK;
                    memcpy(&cmd->irk.key[0], &app_env.loc_irk[0], KEY_LEN);
                    ke_msg_send(cmd);
                }
                else
                #endif //(NVDS_SUPPORT)
               
                {
                     // If cannot read IRK from NVDS ASSERT
                     ASSERT_ERR(0);
                }
            }
            else // Need to start the generation of new IRK
            #endif //(BLE_APP_SEC)
            {
                struct gapm_gen_rand_nb_cmd *cmd = KE_MSG_ALLOC(GAPM_GEN_RAND_NB_CMD,
                                                                TASK_GAPM, TASK_APP,
                                                                gapm_gen_rand_nb_cmd);
                cmd->operation   = GAPM_GEN_RAND_NB;
                app_env.rand_cnt = 1;
                ke_msg_send(cmd);
            }
           
        }
        break;
    #if (BLE_OBSERVER || BLE_CENTRAL)
        case (GAPM_CREATE_SCAN_ACTIVITY)://0xA1           
        {
//            #if (BLE_OBSERVER || BLE_CENTRAL) //241025 do not start scaning when created scan
//             if(param->status == GAP_ERR_NO_ERROR)
//             {
//                 appm_start_scaning();
//             }           
//            #endif
            if(param->status != GAP_ERR_NO_ERROR && app_env.scan_state == APP_SCAN_STATE_CREATING)
            {
                /* Creation failed: fall back to IDLE so the next request retries. */
                uart_printf("create scan activity failed(%d), back to IDLE\r\n", param->status);
                app_env.scan_state = APP_SCAN_STATE_IDLE;
            }
        }break;
    #endif
        
    #if (BLE_CENTRAL )
        case (GAPM_CREATE_INIT_ACTIVITY)://0xA2
        {
            if(param->status == GAP_ERR_NO_ERROR)
            {
                 //appm_init_fsm_next();
            }
            else if(app_env.init_state == APP_INIT_STATE_CREATING)
            {
                /* Creation failed: fall back to IDLE so the next request retries. */
                uart_printf("create init activity failed(%d), back to IDLE\r\n", param->status);
                app_env.init_state = APP_INIT_STATE_IDLE;
            }
        }break;
    #endif
     
        case (GAPM_CREATE_ADV_ACTIVITY): // 0xA0
        {   
            if(param->status == GAP_ERR_NO_ERROR)
            {
                if(app_env.adv_state == APP_ADV_STATE_CREATING)
                {
                    // appm_adv_fsm_next(); 
		            if (app_cbs.gap_callbacks.gap_adv_create_evt_cb != NULL) {
		                (*app_cbs.gap_callbacks.gap_adv_create_evt_cb)(param->status);
		            }
                     appm_set_adv_data();                    
                }
                   
               // else if(app_env.mesh_adv_state == APP_ADV_STATE_CREATING)
               //     appm_mesh_adv_fsm_next();  
            }
            else if(app_env.adv_state == APP_ADV_STATE_CREATING)
            {
                /* Creation failed: fall back to IDLE so the next request retries. */
                uart_printf("create adv activity failed(%d), back to IDLE\r\n", param->status);
                app_env.adv_state = APP_ADV_STATE_IDLE;
            }
        }break;
        case (GAPM_SET_ADV_DATA): // 0xA9
        {
            if(param->status == GAP_ERR_NO_ERROR)
            {
                if(app_env.adv_state == APP_ADV_STATE_SETTING_ADV_DATA)
                {
           
                    appm_set_scan_rsp_data();
                }
                else if(app_env.adv_state == APP_ADV_STATE_UPDATA_ADV_DATA_AFTER_CREATED)
                {
                    app_env.adv_state = APP_ADV_STATE_CREATED;
                }
                else if(app_env.adv_state == APP_ADV_STATE_UPDATA_ADV_DATA_AFTER_STARTED)
                {

                    app_env.adv_state = APP_ADV_STATE_STARTED;
                }
                
                
            }
        }break;
        case (GAPM_SET_SCAN_RSP_DATA): // 0xAA
        {
            // Perform next operation
            if(param->status == GAP_ERR_NO_ERROR)
            {
                if(app_env.adv_state == APP_ADV_STATE_SETTING_SCAN_RSP_DATA)
                {
                    app_env.adv_state = APP_ADV_STATE_CREATED;
                    // Start advertising activity
                    appm_start_advertising();
                }
            }  
  
        } break;

        case (GAPM_START_ACTIVITY): // 0xA4
        {
            if(param->status == GAP_ERR_NO_ERROR)
            {
                if(app_env.adv_state == APP_ADV_STATE_STARTING)
                {
           
                    // Go to started state
                    app_env.adv_state = APP_ADV_STATE_STARTED;
                	if (app_cbs.gap_callbacks.gap_adv_started_evt_cb != NULL) {
                    	(*app_cbs.gap_callbacks.gap_adv_started_evt_cb)(param->status);
                    }
                }
               
                #if (BLE_OBSERVER || BLE_CENTRAL)
                if(app_env.scan_state == APP_SCAN_STATE_STARTING)
                {
                    app_env.scan_state = APP_SCAN_STATE_STARTED;
                }
                if(app_env.init_state == APP_INIT_STATE_CONECTTING)
                {
//                    app_env.init_state = APP_INIT_STATE_CONECTED;
                }
                #endif  
//                extern void sw_timer_test(void);
//                sw_timer_test();
            }else
            {
                if(app_env.adv_state == APP_ADV_STATE_STARTING)
                {
           
                    // Go to started state
                    app_env.adv_state = APP_ADV_STATE_CREATED;
                   
                }
               
                #if (BLE_OBSERVER || BLE_CENTRAL)
                if(app_env.scan_state == APP_SCAN_STATE_STARTING)
                {
                    app_env.scan_state = APP_SCAN_STATE_CREATED;
                }
                if(app_env.init_state == APP_INIT_STATE_CONECTTING)
                {
                    app_env.init_state = APP_INIT_STATE_CREATED;
//                    if( app_env.scan_state == APP_SCAN_STATE_CREATED ) 
//                    {   
//                        ke_timer_set(APP_START_SCAN_TIMER,TASK_APP,20);
//                    }
                }
                #endif   
            }
            
        }break;
        case (GAPM_STOP_ACTIVITY)://0xA5
        {
            uart_printf("GAPM_STOP_ACTIVITY, status:%d, init_state:%d\r\n", param->status, app_env.init_state);
            if(param->status == GAP_ERR_NO_ERROR)
            {
                if(app_env.adv_state == APP_ADV_STATE_STOPPING)
                {
       
                    // Go created state
                    app_env.adv_state = APP_ADV_STATE_CREATED;

	                if (app_cbs.gap_callbacks.gap_adv_stop_evt_cb != NULL) {
	                    (*app_cbs.gap_callbacks.gap_adv_stop_evt_cb)(param->status);
                    }
                }
               
                #if (BLE_OBSERVER || BLE_CENTRAL)
                if(app_env.scan_state == APP_SCAN_STATE_STOPPING)
                {
                    app_env.scan_state = APP_SCAN_STATE_CREATED;
                }
                #endif
            }

            #if (BLE_CENTRAL)
            /*
             * The stop may fail because the controller already stopped the
             * activity (e.g. connection failure). In either case it cannot be
             * used anymore, so leave STOPPING instead of staying there forever.
             */
            if (app_env.init_state == APP_INIT_STATE_STOPPING) {
                app_env.init_state = APP_INIT_STATE_CREATED;
            }
            #endif
        }break;
        case (GAPM_DELETE_ACTIVITY)://0xA7
        {
            if(app_env.adv_state == APP_ADV_STATE_DELETE)
            {
                app_env.adv_state = APP_ADV_STATE_IDLE;
                if (app_cbs.gap_callbacks.gap_adv_delete_evt_cb != NULL) {
                    (*app_cbs.gap_callbacks.gap_adv_delete_evt_cb)(param->status);
                }
            }
        }break;


        case (GAPM_DELETE_ALL_ACTIVITIES) :
        {
            // Re-Invoke activty
            app_env.adv_state = APP_ADV_STATE_IDLE;

            if (app_cbs.gap_callbacks.gap_adv_delete_evt_cb != NULL) {
                (*app_cbs.gap_callbacks.gap_adv_delete_evt_cb)(param->status);
            }
            #if (BLE_OBSERVER || BLE_CENTRAL )
            app_env.scan_state = APP_SCAN_STATE_IDLE;
            #endif
            
            #if (BLE_CENTRAL)
            app_env.init_state = APP_INIT_STATE_IDLE;
            #endif            

        } break;


        default:
        {
            // Drop the message
        }
        break;
    }
    
    return (KE_MSG_CONSUMED);
}

static int gapc_get_dev_info_req_ind_handler(ke_msg_id_t const msgid,
        struct gapc_get_dev_info_req_ind const *param,
        ke_task_id_t const dest_id,
        ke_task_id_t const src_id)
{
    switch(param->req)
    {
        case GAPC_DEV_NAME:
        {
            struct gapc_get_dev_info_cfm * cfm = KE_MSG_ALLOC_DYN(GAPC_GET_DEV_INFO_CFM,
                                                    src_id, dest_id,
                                                    gapc_get_dev_info_cfm, APP_DEVICE_NAME_MAX_LEN);
            cfm->req = param->req;
            cfm->info.name.length = appm_get_dev_name(cfm->info.name.value);

            // Send message
            ke_msg_send(cfm);
        } break;

        case GAPC_DEV_APPEARANCE:
        {
            // Allocate message
            struct gapc_get_dev_info_cfm *cfm = KE_MSG_ALLOC(GAPC_GET_DEV_INFO_CFM,
                                                             src_id, dest_id,
                                                             gapc_get_dev_info_cfm);
            cfm->req = param->req;
            // Set the device appearance
            #if (BLE_APP_HT)
            // Generic Thermometer - TODO: Use a flag
            cfm->info.appearance = 728;
            #elif (BLE_APP_HID)
            // HID Mouse
            cfm->info.appearance = 962;
            #else
            // No appearance
            cfm->info.appearance = 0;
            #endif

            // Send message
            ke_msg_send(cfm);
        } break;

        case GAPC_DEV_SLV_PREF_PARAMS:
        {
            // Allocate message
            struct gapc_get_dev_info_cfm *cfm = KE_MSG_ALLOC(GAPC_GET_DEV_INFO_CFM,
                    src_id, dest_id,
                                                            gapc_get_dev_info_cfm);
            cfm->req = param->req;
            // Slave preferred Connection interval Min
            cfm->info.slv_pref_params.con_intv_min = BLE_UAPDATA_MIN_INTVALUE;
            // Slave preferred Connection interval Max
            cfm->info.slv_pref_params.con_intv_max = BLE_UAPDATA_MAX_INTVALUE;
            // Slave preferred Connection latency
            cfm->info.slv_pref_params.slave_latency  = BLE_UAPDATA_LATENCY;
            // Slave preferred Link supervision timeout
            cfm->info.slv_pref_params.conn_timeout    = BLE_UAPDATA_TIMEOUT;  // 2s (500*10ms)

            // Send message
            ke_msg_send(cfm);
        } break;

        default: /* Do Nothing */ break;
    }


    return (KE_MSG_CONSUMED);
}
/**
 ****************************************************************************************
 * @brief Handles GAPC_SET_DEV_INFO_REQ_IND message.
 *
 * @param[in] msgid     Id of the message received.
 * @param[in] param     Pointer to the parameters of the message.
 * @param[in] dest_id   ID of the receiving task instance (TASK_GAP).
 * @param[in] src_id    ID of the sending task instance.
 *
 * @return If the message was consumed or not.
 ****************************************************************************************
 */
static int gapc_set_dev_info_req_ind_handler(ke_msg_id_t const msgid,
        struct gapc_set_dev_info_req_ind const *param,
        ke_task_id_t const dest_id,
        ke_task_id_t const src_id)
{
    // Set Device configuration
    struct gapc_set_dev_info_cfm* cfm = KE_MSG_ALLOC(GAPC_SET_DEV_INFO_CFM, src_id, dest_id,
                                                     gapc_set_dev_info_cfm);
    // Reject to change parameters
    cfm->status = GAP_ERR_REJECTED;
    cfm->req = param->req;
    // Send message
    ke_msg_send(cfm);

    return (KE_MSG_CONSUMED);
}

static int app_mtu_exchange_req(void)
{
    uart_printf("%s \r\n", __func__);

    struct gattc_exc_mtu_cmd *cmd = KE_MSG_ALLOC(GATTC_EXC_MTU_CMD,
                                    KE_BUILD_ID(TASK_GATTC, app_env.conidx),
                                    TASK_APP,gattc_exc_mtu_cmd);
    cmd->operation = GATTC_MTU_EXCH;
    cmd->seq_num = 0;
    ke_msg_send(cmd);

    return (KE_MSG_CONSUMED);
}

/**
 ****************************************************************************************
 * @brief Handles connection complete event from the GAP. Enable all required profiles
 *
 * @param[in] msgid     Id of the message received.
 * @param[in] param     Pointer to the parameters of the message.
 * @param[in] dest_id   ID of the receiving task instance (TASK_GAP).
 * @param[in] src_id    ID of the sending task instance.
 *
 * @return If the message was consumed or not.
 ****************************************************************************************
 */
static int gapc_connection_req_ind_handler(ke_msg_id_t const msgid,
                                           struct gapc_connection_req_ind const *param,
                                           ke_task_id_t const dest_id,
                                           ke_task_id_t const src_id)
{
    app_env.conidx = KE_IDX_GET(src_id);
    uart_printf("%s \r\n",__func__);

    // Check if the received Connection Handle was valid
    if (app_env.conidx != GAP_INVALID_CONIDX)
    {
        // Retrieve the connection info from the parameters
        app_env.conhdl = param->conhdl;
        
        #if (APP_MAX_CON_NUM > 1)
        app_env.connum++;
        #endif
        
        /// Connection handle
        uart_printf(" \r\n",param->conhdl);
//        uart_printf("con_interval:%d \r\n",param->con_interval);
//        uart_printf("con_latency:%d \r\n",param->con_latency );
//        uart_printf("sup_to:%d \r\n",param->sup_to );
        uart_printf("conhdl:0x%x, peer_addr_type:%d, addr:0x",param->conhdl, param->peer_addr_type);
        for(uint8_t i = 0;i < GAP_BD_ADDR_LEN;i++)
        {
            uart_printf("%02x",param->peer_addr.addr[i]);
        }uart_printf("\r\n");

        uart_printf("role:%s \r\n",param->role ? "Slave" : "Master");
        
        // Send connection confirmation
        struct gapc_connection_cfm *cfm = KE_MSG_ALLOC(GAPC_CONNECTION_CFM,
                KE_BUILD_ID(TASK_GAPC, app_env.conidx), KE_BUILD_ID(TASK_APP,app_env.conidx),
                gapc_connection_cfm);

        #if(BLE_APP_SEC)
        cfm->auth      = app_sec_get_bond_status() ? GAP_AUTH_REQ_NO_MITM_BOND : GAP_AUTH_REQ_NO_MITM_NO_BOND; // TODO [FBE] restore valid data
        #else // !(BLE_APP_SEC)
        cfm->auth      = GAP_AUTH_REQ_NO_MITM_NO_BOND;
        #endif // (BLE_APP_SEC)
        // Send the message
        ke_msg_send(cfm);

        // We are now in connected State
        ke_state_set(KE_BUILD_ID(TASK_APP,app_env.conidx), APPC_LINK_CONNECTED);
        
        /*--------------------------------------------------------------
         * ENABLE REQUIRED PROFILES
         *--------------------------------------------------------------*/
        if(param->role==ROLE_SLAVE)
        {
            #if (BLE_APP_BATT)
            // Enable Battery Service
            app_batt_enable_prf(app_env.conidx);
            #endif //(BLE_APP_BATT)

            #if (BLE_APP_HID)
            // Enable HID Service
            app_hid_enable_prf(app_env.conhdl);
            #endif //(BLE_APP_HID)
//            ke_timer_set(APP_PARAM_UPDATE_REQ_IND,TASK_APP,250);
//            app_sec_env.bonded = false;
//            app_sec_env.peer_pairing = false;
//            app_sec_env.peer_encrypt = false;
            app_env.slave_con_num++;

	        #if 0//(SLAVE_CON_NUM > 1)
	        if (app_env.connum < SLAVE_CON_NUM) {
	            appm_start_advertising(); 
	        }
	        #endif

            app_mtu_exchange_req();
        }else
        {
            app_env.init_state = APP_INIT_STATE_CONECTED;
            app_env.master_con_num++;
//            ke_timer_set(APP_GATTC_SDP_TIMER,KE_BUILD_ID(TASK_APP, app_env.conidx),30);
        }

        app_env.role[app_env.conidx]=param->role;

        if (app_cbs.gap_callbacks.gap_connect_cb != NULL) {
            (*app_cbs.gap_callbacks.gap_connect_cb)(app_env.conidx, param);
        }
        
//        ke_timer_set(APP_GATTC_EXC_MTU_CMD,TASK_APP,20);
        
        #if (BLE_APP_ANCS)
//        ke_timer_set(APP_ANCS_REQ_IND,TASK_APP,30); 
        #endif
        
//        ke_timer_set(APP_PARAM_UPDATE_REQ_IND,TASK_APP,350);
        app_env.connected = 1;
        
    }
    else
    {
        // No connection has been established, restart advertising
//        appm_start_advertising();
    }

    return (KE_MSG_CONSUMED);
}

/**
 ****************************************************************************************
 * @brief Handles connection complete event from the GAP. Enable all required profiles
 *
 * @param[in] msgid     Id of the message received.
 * @param[in] param     Pointer to the parameters of the message.
 * @param[in] dest_id   ID of the receiving task instance (TASK_GAP).
 * @param[in] src_id    ID of the sending task instance.
 *
 * @return If the message was consumed or not.
 ****************************************************************************************
 */
static int gapc_param_update_req_ind_handler(ke_msg_id_t const msgid,
                                           struct gapc_param_update_req_ind const *param,
                                           ke_task_id_t const dest_id,
                                           ke_task_id_t const src_id)
{
    app_env.conidx = KE_IDX_GET(src_id);
    uart_printf("gapc_param_update_req_ind_handler, conidx:%d (global app_env.conidx overwritten), intv_min:%d, intv_max:%d\r\n", app_env.conidx, param->intv_min, param->intv_max);

    // Check if the received Connection Handle was valid
    if (app_env.conidx != GAP_INVALID_CONIDX)
    {

        // Send connection confirmation
        struct gapc_param_update_cfm *cfm = KE_MSG_ALLOC(GAPC_PARAM_UPDATE_CFM,
                KE_BUILD_ID(TASK_GAPC, app_env.conidx), TASK_APP,
                gapc_param_update_cfm);

        cfm->accept = (param->intv_min < 15)? false: true;

        cfm->ce_len_min = 2; //0x10;
        cfm->ce_len_max = 4; //0x20;

        // Send message
        ke_msg_send(cfm);

    }
    else
    {
        // No connection has been established, restart advertising
        appm_start_advertising();
    }

    return (KE_MSG_CONSUMED);
}

static int gattc_cmp_evt_handler(ke_msg_id_t const msgid,  struct gattc_cmp_evt const *param,
                                 ke_task_id_t const dest_id, ke_task_id_t const src_id)
{
    uart_printf("appc %s ,dest_id:%x,src_id:%x,operation = 0x%x,status = 0x%x,param->seq_num = 0x%x\r\n",__func__,dest_id,src_id,param->operation,param->status,param->seq_num);

    uint8_t find;  
    uint8_t conidx = KE_IDX_GET(src_id);
    switch(param->operation)
    {
        case GATTC_MTU_EXCH:
        {      
            uart_printf("GATTC_MTU_EXCH\r\n");
        }
        break;
        
        case GATTC_WRITE:
        {
    		uart_printf("GATTC_WRITE stu:0x%x, seq_num:0x%x\r\n",param->status, param->seq_num);
            if(param->seq_num == 0xaa)
            {
        		find = sdp_enable_all_server_ntf_ind(conidx,0);
        		
        	    ke_state_set(KE_BUILD_ID(TASK_APP,conidx), APPC_SERVICE_CONNECTED);
        		
        		uart_printf("find2= %d\r\n",find);
        		
            }
        }
        break;
        
        case GATTC_SDP_DISC_SVC:
        {
            if(param->status == ATT_ERR_NO_ERROR)
            {
                uart_printf("GATTC_SDP_DISC_SVC !!!role %d \r\n",gapc_get_role(conidx));
                
                ke_state_set(KE_BUILD_ID(TASK_APP,conidx), APPC_SERVICE_CONNECTED);
    					          
            }
        }
        break;
    	case GATTC_SDP_DISC_SVC_ALL:
        {
            if(param->status == ATT_ERR_NO_ERROR)
            {
    			ke_state_set(KE_BUILD_ID(TASK_APP,conidx), APPC_SERVICE_CONNECTED);
                
//                if(app_env.master_con_num < MASTER_CON_NUM)
//                    appm_start_scaning();

    			uart_printf("all service discovered !!!\r\n");
            }

        }
        break;
        case GATTC_REGISTER:
        {
            uart_printf("GATTC_REGISTER !!!\r\n");
            if(gapc_get_role(conidx) == ROLE_SLAVE)
            {
                
            }
            else
            {
                ke_state_set(KE_BUILD_ID(TASK_APP,conidx), APPC_SERVICE_CONNECTED); 
//                ke_timer_set(APP_PERIOD_TIMER,TASK_APP,2000);
            }
        }
        break;
        
        case GATTC_UNREGISTER:
        {
            uart_printf("GATTC_UNREGISTER !!!\r\n");
                   
        }
        break;
        case GATTC_WRITE_NO_RESPONSE:
        {

        }
        break;
        case GATTC_READ:
        {
            uart_printf("GATTC_READ !!!\r\n");
        }
        break;
        default:
            uart_printf("unsupport gattc oprt: 0x%x !!!\r\n", param->operation);
        break;
    }
    return (KE_MSG_CONSUMED);
}



/**
 ****************************************************************************************
 * @brief Handles GAP controller command complete events.
 *
 * @param[in] msgid     Id of the message received.
 * @param[in] param     Pointer to the parameters of the message.
 * @param[in] dest_id   ID of the receiving task instance (TASK_GAP).
 * @param[in] src_id    ID of the sending task instance.
 *
 * @return If the message was consumed or not.
 ****************************************************************************************
 */
static int gapc_cmp_evt_handler(ke_msg_id_t const msgid,
                                struct gapc_cmp_evt const *param,
                                ke_task_id_t const dest_id,
                                ke_task_id_t const src_id)
{
   
    uart_printf("gapc_cmp_evt_handler operation = %x\r\n",param->operation);
    uint8_t conidx = KE_IDX_GET(src_id);
    switch(param->operation)
    {
        case (GAPC_UPDATE_PARAMS):  //0x09
        {
            if (param->status != GAP_ERR_NO_ERROR)
            {
                uart_printf("gapc update params fail !\r\n");
            }
            else
            {
                uart_printf("gapc update params ok !\r\n");
            }
            
        } break;
        case (GAPC_DISCONNECT): //0x01
        {
            if(param->status == GAP_ERR_NO_ERROR)
            {
//                uart_printf("pairing_fail = 0x%x\r\n",app_sec_env.pairing_fail);
                //bonding info lost and pairing fail
//                if(app_sec_env.pairing_fail)
//                {
//                    app_sec_env.pairing_fail = false;
//                    
//                    uart_printf("restart advertising\r\n");
//                    
//                    //ke_state_set(TASK_APP, APPM_READY);
//                    
//                    //restart advertising
//                    //appm_start_advertising();
//                }
            }
        }break;
        case (GAPC_SECURITY_REQ): //0x0c
        {
            if (param->status != GAP_ERR_NO_ERROR)
            {
                uart_printf("gapc security req fail !\r\n");
            }
            else
            {
                uart_printf("gapc security req ok !\r\n");
            }
        }break;
        case (GAPC_BOND): // 0xa
        {
            if (param->status != GAP_ERR_NO_ERROR)
            {
                uart_printf("gapc bond fail !\r\n");
            }
            else
            {
                uart_printf("gapc bond ok !\r\n");
                ke_state_set(KE_BUILD_ID(TASK_APP,conidx), APPC_SDP_DISCOVERING);
              	sdp_discover_all_service(conidx); 
            }
        }break;
        
        case (GAPC_ENCRYPT): // 0xb
        {
            if (param->status != GAP_ERR_NO_ERROR)
            {
                uart_printf("gapc encrypt start fail !\r\n");
            }
            else
            {
                uart_printf("gapc encrypt start ok !\r\n");
                //app_ancsc_enable_prf(app_env.conhdl); ///190917
				sdp_prf_register_all_atthdl2gatt(conidx); 
            }
        }
        break;
        
        case (GAPC_SET_PHY): // 0x17
        {
            if (param->status != GAP_ERR_NO_ERROR)
            {
                uart_printf("gapc update phy fail !\r\n");
            }
            else
            {
                uart_printf("gapc update phy ok !\r\n");
            }
        }
        break;
        
        default:
          break;
    }

    return (KE_MSG_CONSUMED);
}

/**
 ****************************************************************************************
 * @brief Handles disconnection complete event from the GAP.
 *
 * @param[in] msgid     Id of the message received.
 * @param[in] param     Pointer to the parameters of the message.
 * @param[in] dest_id   ID of the receiving task instance (TASK_GAP).
 * @param[in] src_id    ID of the sending task instance.
 *
 * @return If the message was consumed or not.
 ****************************************************************************************
 */
static int gapc_disconnect_ind_handler(ke_msg_id_t const msgid,
                                      struct gapc_disconnect_ind const *param,
                                      ke_task_id_t const dest_id,
                                      ke_task_id_t const src_id)
{
    
    uint8_t conidx = KE_IDX_GET(src_id);
    uart_printf("gapc_disconnect_ind_handler,role:%s,reason=%x,conidx=%d\r\n",app_env.role[conidx]?"slave":"master",param->reason,conidx);
    // Go to the ready state
    ke_state_set(KE_BUILD_ID(TASK_APP, conidx), APPC_LINK_IDLE);

    #if (BLE_APP_HT)
    // Stop interval timer
    app_stop_timer();
    #endif //(BLE_APP_HT)

    #if (DISPLAY_SUPPORT)
    // Update Connection State screen
    app_display_set_con(false);
    #endif //(DISPLAY_SUPPORT)

    #if (BLE_ISO_MODE_0_PROTOCOL)
    //app_env.adv_state = APP_ADV_STATE_CREATING;
    #endif //(BLE_ISO_MODE_0_PROTOCOL)
    
    #if (APP_MAX_CON_NUM > 1)
    if (app_env.connum > 0) {
        app_env.connum--;
    }
    #endif
    
    #if (!BLE_APP_HID)
    //!< tuya sdk will control restart advertising.
    // Restart Advertising
    //uart_printf("disconn Restart Advertising, app_env.adv_state=%d\r\n", app_env.adv_state);
    //appm_start_advertising();
    #endif //(!BLE_APP_HID)
    if(app_env.role[conidx]==ROLE_SLAVE)
    {
        if(app_env.slave_con_num >0 )
        {
            app_env.slave_con_num--;
        }
        
//        if(app_env.adv_state == APP_ADV_STATE_CREATED)
//        {
//            appm_start_advertising();
//        }

    }
    else
    {
        if(app_env.master_con_num >0 )
        {
            app_env.master_con_num--;
        }

        // Go to the ready state
    	if( app_env.scan_state == APP_SCAN_STATE_CREATED ) 
        {   
//            ke_timer_set(APP_START_SCAN_TIMER,TASK_APP,20);
        }
    
        /*
         * A master link has gone away. If the init activity was not reset by
         * GAPM_ACTIVITY_STOPPED_IND (e.g. the indication was missed), make
         * sure the next connect request can be accepted.
         */
        if (app_env.init_state == APP_INIT_STATE_CONECTED ||
            app_env.init_state == APP_INIT_STATE_CONECTTING ||
            app_env.init_state == APP_INIT_STATE_STOPPING) {
            uart_printf("master disconnected, init_state:%d -> CREATED\r\n", app_env.init_state);
            app_env.init_state = APP_INIT_STATE_CREATED;
        }
    }

    app_env.connected = 0;

    if (app_cbs.gap_callbacks.gap_disconnect_cb != NULL) {
        (*app_cbs.gap_callbacks.gap_disconnect_cb)(conidx, param);
    }
        
    return (KE_MSG_CONSUMED);
}

/**
 ****************************************************************************************
 * @brief Handles reception of all messages sent from the lower layers to the application
 * @param[in] msgid     Id of the message received.
 * @param[in] param     Pointer to the parameters of the message.
 * @param[in] dest_id   ID of the receiving task instance
 * @param[in] src_id    ID of the sending task instance.
 *
 * @return If the message was consumed or not.
 ****************************************************************************************
 */
static int appm_msg_handler(ke_msg_id_t const msgid,
                            void *param,
                            ke_task_id_t const dest_id,
                            ke_task_id_t const src_id)
{
    // Retrieve identifier of the task from received message
    ke_task_id_t src_task_id = MSG_T(msgid);
    // Message policy
    uint8_t msg_pol = KE_MSG_CONSUMED;

    switch (src_task_id)
    {
        case (TASK_ID_GAPC):
        {
            #if (BLE_APP_SEC)
            if ((msgid >= GAPC_BOND_CMD) &&
                (msgid <= GAPC_SECURITY_IND))
            {
                // Call the Security Module
                msg_pol = app_get_handler(&app_sec_handlers, msgid, param, src_id);
            }
            #endif //(BLE_APP_SEC)
            // else drop the message
        } break;

        case (TASK_ID_GATTC):
        {
            // Service Changed - Drop
        } break;
    
        #if (BLE_APP_TBS)
        case (TASK_ID_TBS):{
            msg_pol = app_get_handler(&app_tbs_handlers, msgid, param, src_id);
        } break;
        #endif //(BLE_APP_TBS)
        
        #if (BLE_APP_FEE0S)
        case (TASK_ID_FEE0S):
        {
            // Call the app fee0s Module
            msg_pol = app_get_handler(&app_fee0_handler, msgid, param, src_id);
        } break;
        #endif //(BLE_APP_FEE0S)
        
        #if (BLE_APP_FCC0S)
        case (TASK_ID_FCC0S):
        {
            // Call the app fee0s Module
            msg_pol = app_get_handler(&app_fcc0_handler, msgid, param, src_id);
        } break;
        #endif //(BLE_APP_FCC0S)
        
        #if (BLE_APP_HT)
        case (TASK_ID_HTPT):
        {
            // Call the Health Thermometer Module
            msg_pol = app_get_handler(&app_ht_handlers, msgid, param, src_id);
        } break;
        #endif //(BLE_APP_HT)

        #if (BLE_APP_DIS)
        case (TASK_ID_DISS):
        {
            // Call the Device Information Module
            msg_pol = app_get_handler(&app_dis_handlers, msgid, param, src_id);
        } break;
        #endif //(BLE_APP_DIS)

        #if (BLE_APP_HID)
        case (TASK_ID_HOGPD):
        {
            // Call the HID Module
            msg_pol = app_get_handler(&app_hid_handlers, msgid, param, src_id);
        } break;
        #endif //(BLE_APP_HID)

        #if (BLE_APP_BATT)
        case (TASK_ID_BASS):
        {
            // Call the Battery Module
            msg_pol = app_get_handler(&app_batt_handlers, msgid, param, src_id);
        } break;
        #endif //(BLE_APP_BATT)

        #if (BLE_APP_AM0)
        case (TASK_ID_AM0):
        {
            // Call the Audio Mode 0 Module
            msg_pol = app_get_handler(&app_am0_handlers, msgid, param, src_id);
        } break;

        case (TASK_ID_AM0_HAS):
        {
            // Call the Audio Mode 0 Module
            msg_pol = app_get_handler(&app_am0_has_handlers, msgid, param, src_id);
        } break;
        #endif //(BLE_APP_AM0)
        #if(BLE_APP_ANCS)
        case (TASK_ID_ANCSC):
        {
            // Call the Health Thermometer Module
            msg_pol = app_get_handler(&app_ancsc_handler, msgid, param, src_id);
        } break;
        #endif
        #if(BLE_APP_OADS)
        case (TASK_ID_OADS):
        {
            // Call the Health Thermometer Module
            msg_pol = app_get_handler(&app_oads_handler, msgid, param, src_id);
        } break;
        #endif
        #if(BLE_APP_FTMPS)
        case (TASK_ID_FTMPS):
        {
            msg_pol = app_get_handler(&app_ftmp_table_handler, msgid, param, src_id);
        }break;
        #endif
        default:
        {
            #if (BLE_APP_HT)
            if (msgid == APP_HT_MEAS_INTV_TIMER)
            {
                msg_pol = app_get_handler(&app_ht_handlers, msgid, param, src_id);
            }
            #endif //(BLE_APP_HT)

            #if (BLE_APP_HID)
            if (msgid == APP_HID_MOUSE_TIMEOUT_TIMER)
            {
                msg_pol = app_get_handler(&app_hid_handlers, msgid, param, src_id);
            }
            #endif //(BLE_APP_HID)
        } break;
    }

    return (msg_pol);
}

/**
 ****************************************************************************************
 * @brief Handles reception of random number generated message
 *
 * @param[in] msgid     Id of the message received.
 * @param[in] param     Pointer to the parameters of the message.
 * @param[in] dest_id   ID of the receiving task instance
 * @param[in] src_id    ID of the sending task instance.
 *
 * @return If the message was consumed or not.
 ****************************************************************************************
 */
static int gapm_gen_rand_nb_ind_handler(ke_msg_id_t const msgid, struct gapm_gen_rand_nb_ind *param,
                                        ke_task_id_t const dest_id, ke_task_id_t const src_id)
{
    if (app_env.rand_cnt==1)      // First part of IRK
    {
        memcpy(&app_env.loc_irk[0], &param->randnb.nb[0], 8);
    }
    else if (app_env.rand_cnt==2) // Second part of IRK
    {
        memcpy(&app_env.loc_irk[8], &param->randnb.nb[0], 8);
    }

    return KE_MSG_CONSUMED;
}

/**
 ****************************************************************************************
 * @brief  GAPC_PARAM_UPDATED_IND
 * @param[in] msgid     Id of the message received.
 * @param[in] param     Pointer to the parameters of the message.
 * @param[in] dest_id   ID of the receiving task instance
 * @param[in] src_id    ID of the sending task instance.
 *
 * @return If the message was consumed or not.
 ****************************************************************************************
 */
static int gapc_param_updated_ind_handler (ke_msg_id_t const msgid, 
                                        const struct gapc_param_updated_ind  *param,
                                        ke_task_id_t const dest_id, 
                                        ke_task_id_t const src_id)
{
    uart_printf("%s \r\n", __func__);
    uart_printf("con_interval = %d\r\n",param->con_interval);
    uart_printf("con_latency = %d\r\n",param->con_latency);
    uart_printf("sup_to = %d\r\n",param->sup_to);
    
    uint8_t conidx = KE_IDX_GET(src_id);
    if (app_cbs.gap_callbacks.gap_connection_update_cb != NULL) {
        (*app_cbs.gap_callbacks.gap_connection_update_cb)(conidx, param);
    } 
        
    return KE_MSG_CONSUMED;
}

#if (BLE_OBSERVER || BLE_CENTRAL )

static int gapm_ext_adv_report_ind_handler(ke_msg_id_t const msgid, struct gapm_ext_adv_report_ind *param,
                                        ke_task_id_t const dest_id, ke_task_id_t const src_id)
{
    uint8_t con_dev_str_name1[] ="YYYKQ";
    uint8_t con_dev_str_name2[] ="BK3633_BLE789";
    uint8_t find1 = 0 ;
	uint8_t find2 = 0;
//    uint8_t length = NVDS_LEN_LTK2;
//    uart_printf("rssi:%d\r\n",param->rssi); 

/*    
    uart_printf("%s\r\n",__func__);
    uart_printf("actv_idx:0x%x\r\n",param->actv_idx);
    uart_printf("info:0x%x\r\n",param->info);
    uart_printf("ch:%d\r\n",param->channel_idx);
    uart_printf("rssi:%d\r\n",param->rssi);
    uart_printf("addr_type:0x%x\r\n",param->trans_addr.addr_type);
    uart_printf("addr");
    for(int i = 0;i < 6;i++)
    {
        uart_printf(":%02x",param->trans_addr.addr.addr[i]);
    }uart_printf("\r\n");
    
    uart_printf("data len:%d\r\n",param->length);
    
    uart_printf("data");
    for(int i = 0;i < param->length;i++)
    {
        uart_printf(":%02x",param->data[i]);
    }uart_printf("\r\n");
*/
    if(app_env.scan_state != APP_SCAN_STATE_STARTED) {
        uart_printf("scan not started, state: %d\r\n", app_env.scan_state);
        return 0;
    }

    if (app_cbs.gap_callbacks.gap_adv_report_cb != NULL) {
        (*app_cbs.gap_callbacks.gap_adv_report_cb)(param);
    }

    return KE_MSG_CONSUMED;
/*
    uint8_t target_addr1[6] = {0xDC, 0x23, 0x51, 0x47, 0x14, 0x4A};
    uint8_t target_addr2[6] = {0x4A, 0x14, 0x47, 0x51, 0x23, 0xDC}; 

    if(memcmp(target_addr1,param->trans_addr.addr.addr,6) == 0 || \
       memcmp(target_addr2,param->trans_addr.addr.addr,6) == 0) {
        uart_printf("find target addr");
        for(int i = 0;i < 6;i++) {
            uart_printf(":%02x",param->trans_addr.addr.addr[i]);
        }
        uart_printf("\r\n"); 
        
        uart_printf("actv_idx:0x%x\r\n",param->actv_idx);
        uart_printf("info:0x%x\r\n",param->info);
        uart_printf("ch:%d\r\n",param->channel_idx);
        uart_printf("rssi:%d\r\n",param->rssi);
        uart_printf("addr_type:0x%x\r\n",param->trans_addr.addr_type);
        uart_printf("addr");
        for(int i = 0;i < 6;i++)
        {
            uart_printf(":%02x",param->trans_addr.addr.addr[i]);
        }uart_printf("\r\n");
        
        uart_printf("data len:%d\r\n",param->length);
        
        uart_printf("data");
        for(int i = 0;i < param->length;i++)
        {
            uart_printf(":%02x",param->data[i]);
        }uart_printf("\r\n");

#if 0
        memcpy(&con_bdaddr,&param->trans_addr,sizeof(struct gap_bdaddr));
        //appm_set_connect_dev_addr(param->trans_addr);

        appm_stop_scaning();
        appm_start_connecting(con_bdaddr);
#endif
        // app_sec_env.bond_state=1;
        return KE_MSG_CONSUMED;
    }
#if 0
    app_sec_env.bond_state=0;
    for(uint8_t index=0;index<BLE_CONNECTION_MAX;index++)
    {
        if (nvds_get(NVDS_TAG_LTK2+index, &length,app_sec_env.ltk_buff) == NVDS_OK)  
    	{
            struct gap_bdaddr  bond_addr;
    	    memcpy(bond_addr.addr.addr,app_sec_env.ltk_buff,6);
            
    		if(memcmp(bond_addr.addr.addr,param->trans_addr.addr.addr,6) == 0)
        	{
    	    	memcpy(&con_bdaddr,&param->trans_addr,sizeof(struct gap_bdaddr));
                //appm_set_connect_dev_addr(param->trans_addr);
                
                appm_stop_scaning();
                appm_start_connecting(con_bdaddr);
                
        		
               // app_sec_env.bond_state=1;
    			uart_printf("!!~ltk_buff=%x,%x,%x,%x,%x,%x\r\n",app_sec_env.ltk_buff[0],app_sec_env.ltk_buff[1],app_sec_env.ltk_buff[2],app_sec_env.ltk_buff[3],app_sec_env.ltk_buff[4],app_sec_env.ltk_buff[5]);
                return KE_MSG_CONSUMED;
        	}          
    	}       
    }        
    find1 = appm_adv_data_decode(param->length, param->data,con_dev_str_name1,sizeof(con_dev_str_name1)-1,param->trans_addr);
    find2 = appm_adv_data_decode(param->length, param->data,con_dev_str_name2,sizeof(con_dev_str_name2)-1,param->trans_addr);
    
    if(find1 == 1 || find2 == 1)
	{
        uart_printf("app_sec_env.bond_device=%x\n",app_sec_env.bond_device);
	     
	    memcpy(&con_bdaddr,&param->trans_addr,sizeof(struct gap_bdaddr));
        //appm_set_connect_dev_addr(param->trans_addr);
        appm_stop_scaning();
        appm_start_connecting(con_bdaddr);


	}
#endif

    return KE_MSG_CONSUMED;
*/
}
#endif
#if (BLE_SDP_CLIENT)
static int gattc_sdp_svc_ind_handler(ke_msg_id_t const msgid,
                                     struct gattc_sdp_svc_ind const *ind,
                                     ke_task_id_t const dest_id,
                                     ke_task_id_t const src_id)
{
    uint8_t conidx = KE_IDX_GET(src_id);
    #if 1
    uart_printf("appc %s msgid:0x%x,dest_id:0x%x,src_id:0x%x\r\n",__func__,msgid,dest_id,src_id);
   // struct prf_sdp_db_env *prf_db_env = NULL;
     
    uart_printf("ind uuid len:%d,uuid:",ind->uuid_len);
    for(int i = 0;i < ind->uuid_len;i++)
    {
        uart_printf("%02x ",ind->uuid[ind->uuid_len - i - 1]);
    }
    uart_printf(" \r\n");
    
    //app_add_sdp_fee0_srv(conidx,2,ind);
    sdp_extract_svc_info(conidx,ind);
    #endif
    return (KE_MSG_CONSUMED);
}
static int app_gattc_event_ind_handler(ke_msg_id_t const msgid,
                                   struct gattc_event_ind const *param,
                                   ke_task_id_t const dest_id,
                                   ke_task_id_t const src_id)
{
    //uint8_t state = ke_state_get(dest_id);
    uint8_t conidx = KE_IDX_GET(src_id);
    uart_printf("gattc_event_ind conidx:%d\r\n",conidx);
    uart_printf("NOTIF RECIVE length:%d,value = \r\n",param->length);
    for(int i = 0; i< param->length; i++)
    {
        uart_printf("%02x ",param->value[i]);
    }uart_printf("\r\n");

   return (KE_MSG_CONSUMED);  
}

static int app_gattc_event_req_ind_handler(ke_msg_id_t const msgid,
                                       struct gattc_event_ind const *param,
                                       ke_task_id_t const dest_id,
                                       ke_task_id_t const src_id)
{
    //uint8_t state = ke_state_get(dest_id);

    uart_printf("RECIVE value =  \r\n");
    for(int i = 0; i< param->length; i++)
    {
        uart_printf("%02x ",param->value[i]);
    }
    uart_printf("\r\n");
   return (KE_MSG_CONSUMED);  
}
#endif

/**
 ****************************************************************************************
 * @brief  GATTC_MTU_CHANGED_IND
 * @param[in] msgid     Id of the message received.
 * @param[in] param     Pointer to the parameters of the message.
 * @param[in] dest_id   ID of the receiving task instance
 * @param[in] src_id    ID of the sending task instance.
 *
 * @return If the message was consumed or not.
 ****************************************************************************************
 */
static int gattc_mtu_changed_ind_handler(ke_msg_id_t const msgid,
                                     struct gattc_mtu_changed_ind const *ind,
                                     ke_task_id_t const dest_id,
                                     ke_task_id_t const src_id)
{
    uart_printf("%s \r\n",__func__);
    uart_printf("ind->mtu = %d,seq = %d\r\n",ind->mtu,ind->seq_num);
//    ke_timer_clear(APP_GATTC_EXC_MTU_CMD,TASK_APP);

    uint8_t conidx = KE_IDX_GET(src_id);

    if (app_cbs.gatt_common_callback.gatt_mtu_exchange_cb != NULL) {
        (*app_cbs.gatt_common_callback.gatt_mtu_exchange_cb)(conidx, ind);
    }
    
//    if(phy_change_state==0)
//    {
//        appm_update_phy_param(GAP_PHY_LE_2MBPS,GAP_PHY_LE_2MBPS,GAP_PHY_LE_2MBPS);
//    }

    return (KE_MSG_CONSUMED);
}
static int gapm_scan_request_ind_handler(ke_msg_id_t const msgid,
                                 struct gapm_scan_request_ind const *p_ind,
                                 ke_task_id_t const dest_id,
                                 ke_task_id_t const src_id)
{
    uart_printf("%s\r\n",__func__);
    uart_printf("actv_idx:%d,addr_type:%d\r\n",p_ind->actv_idx,p_ind->trans_addr.addr_type);
    uart_printf("addr ");
    for(int i = 0;i < 6;i++)
    {
        uart_printf(":%02x ",p_ind->trans_addr.addr.addr[i]);
    }uart_printf("\r\n");
    return (KE_MSG_CONSUMED);  
}

/*******************************************************************************
 * Function: gapc_update_conn_param_req_ind_handler
 * Description: Update request command processing from slaver connection parameters
 * Input: msgid   -Id of the message received.
 *		  param   -Pointer to the parameters of the message.
 *		  dest_id -ID of the receiving task instance
 *		  src_id  -ID of the sending task instance.
 * Return: If the message was consumed or not.
 * Others: void
*******************************************************************************/
static int app_update_conn_param_req_ind_handler (ke_msg_id_t const msgid, 
                                    const struct gapc_param_update_req_ind  *param,
                                    ke_task_id_t const dest_id, 
                                    ke_task_id_t const src_id)
{
    uart_printf("slave send param_update_req\r\n");
    struct gapc_conn_param  up_param;

    up_param.intv_min   = BLE_UAPDATA_MIN_INTVALUE;
    up_param.intv_max   = BLE_UAPDATA_MAX_INTVALUE; 
    up_param.latency    = BLE_UAPDATA_LATENCY;  
    up_param.time_out   = BLE_UAPDATA_TIMEOUT; 

    appm_update_param(&up_param);

    return KE_MSG_CONSUMED;
}

/**
 ****************************************************************************************
 * @brief  APP_SEND_SECURITY_REQ
 * @param[in] msgid     Id of the message received.
 * @param[in] param     Pointer to the parameters of the message.
 * @param[in] dest_id   ID of the receiving task instance
 * @param[in] src_id    ID of the sending task instance.
 *
 * @return If the message was consumed or not.
 ****************************************************************************************
 */
extern unsigned char ancs_flag;
static int app_send_security_req_handler(ke_msg_id_t const msgid, 
                                        void const *param,
                                        ke_task_id_t const dest_id, 
                                        ke_task_id_t const src_id)
{   
//    app_sec_send_security_req(app_env.conidx);
    
    return KE_MSG_CONSUMED;
}

static int app_ancs_req_handler(ke_msg_id_t const msgid, void const *param,
        ke_task_id_t const dest_id, ke_task_id_t const src_id)
{
    #if (BLE_APP_ANCS)
    app_ancsc_enable_prf(app_env.conhdl);
    #endif
    return KE_MSG_CONSUMED;
}
/*******************************************************************************
 * Function: app_period_timer_handler
 * Description: app period timer process
 * Input: msgid -Id of the message received.
 *		  param -Pointer to the parameters of the message.
 *		  dest_id -ID of the receiving task instance (TASK_GAP).
 *		  ID of the sending task instance.
 * Return: If the message was consumed or not.
 * Others: void
*******************************************************************************/
static int app_period_timer_handler(ke_msg_id_t const msgid,
                                          void *param,
                                          ke_task_id_t const dest_id,
                                          ke_task_id_t const src_id)
{
    uart_printf("app_period_timer_handler\r\n");
    return KE_MSG_CONSUMED;
}

/** 
*******************************************************************************

 * @brief  GATTC_EXC_MTU_CMD
 * @param[in] msgid     Id of the message received.
 * @param[in] param     Pointer to the parameters of the message.
 * @param[in] dest_id   ID of the receiving task instance
 * @param[in] src_id    ID of the sending task instance.
 *
 * @return If the message was consumed or not.
 
*******************************************************************************
**/
static int app_mtu_exchange_req_handler(ke_msg_id_t const msgid,
        struct gattc_exc_mtu_cmd const *req,
        ke_task_id_t const dest_id,
        ke_task_id_t const src_id)
{
    uart_printf("%s \r\n", __func__);

    struct gattc_exc_mtu_cmd *cmd = KE_MSG_ALLOC(GATTC_EXC_MTU_CMD,
                                    KE_BUILD_ID(TASK_GATTC, app_env.conidx),
                                    TASK_APP,gattc_exc_mtu_cmd);
    cmd->operation = GATTC_MTU_EXCH;
    cmd->seq_num = 0;
    ke_msg_send(cmd);

    return (KE_MSG_CONSUMED);
}

//static int app_gattc_sdp_timer_handler(ke_msg_id_t const msgid,
//                                        struct gattc_exc_mtu_cmd const *req,
//                                        ke_task_id_t const dest_id,
//                                        ke_task_id_t const src_id)
//{
//            
//			uint8_t conidx = KE_IDX_GET(dest_id);
//            
//            uart_printf("%s,%d \r\n", __func__,conidx);
//            
// 			if(app_env.role[conidx]==ROLE_MASTER)
//            {
//                sdp_service_status_reset(conidx);
//                ke_state_set(KE_BUILD_ID(TASK_APP,conidx), APPC_SDP_DISCOVERING);
//                sdp_discover_all_service(conidx);
//            }
//			return (KE_MSG_CONSUMED);
//}

static int gapc_le_phy_ind_handler(ke_msg_id_t const msgid,
                                     struct gapc_le_phy_ind const *ind,
                                     ke_task_id_t const dest_id,
                                     ke_task_id_t const src_id)
{   
    uart_printf("%s\r\n",__func__); 

    uart_printf("tx_phy:%x,rx_phy:%x\r\n",ind->tx_phy,ind->rx_phy);     
    phy_change_state=1;                         
    return (KE_MSG_CONSUMED);
}
//static int app_start_scan_handler(ke_msg_id_t const msgid,struct gapm_profile_added_ind *param,
//                                    ke_task_id_t const dest_id,ke_task_id_t const src_id)
//{
//	uart_printf("%s\r\n", __func__);

//    if( app_env.scan_state == APP_SCAN_STATE_CREATED )
//	    appm_start_scaning();

//	return (KE_MSG_CONSUMED);
//}

//static int app_sw_test_handler(ke_msg_id_t const msgid,struct gapm_profile_added_ind *param,
//                                    ke_task_id_t const dest_id,ke_task_id_t const src_id)
//{
//	uart_printf("%s\r\n", __func__);

//	return (KE_MSG_CONSUMED);
//}

//void sw_timer_test(void)
//{
//    ke_task_id_t ret1=0;
//    
//    ke_timer_set(APP_START_SCAN_TIMER,TASK_APP,500);
//    ke_timer_set(APP_SW_TEST_TIMER,TASK_APP,500);
//    ret1 = ke_task_check(TASK_APP);
//    uart_printf("sw_timer_test, TASK_APP: 0x%x, timer_id0: 0x%x, timer_id1: 0x%x, ret:%d\r\n", TASK_APP, APP_SW_TEST_TIMER, APP_START_SCAN_TIMER, ret1);

//}
//!< timer handles
BK_TIMERX_HANDLER(0);
BK_TIMERX_HANDLER(1);
BK_TIMERX_HANDLER(2);
BK_TIMERX_HANDLER(3);
BK_TIMERX_HANDLER(4);
BK_TIMERX_HANDLER(5);
BK_TIMERX_HANDLER(6);
BK_TIMERX_HANDLER(7);
BK_TIMERX_HANDLER(8);
BK_TIMERX_HANDLER(9);

#if (BOARD_TIMER_MAX_NUM > 10) 
BK_TIMERX_HANDLER(10);
BK_TIMERX_HANDLER(11);
BK_TIMERX_HANDLER(12);
BK_TIMERX_HANDLER(13);
BK_TIMERX_HANDLER(14);
BK_TIMERX_HANDLER(15);
BK_TIMERX_HANDLER(16);
BK_TIMERX_HANDLER(17);
BK_TIMERX_HANDLER(18);
BK_TIMERX_HANDLER(19);
#endif

#if (BOARD_TIMER_MAX_NUM > 20) 
BK_TIMERX_HANDLER(20);
BK_TIMERX_HANDLER(21);
BK_TIMERX_HANDLER(22);
BK_TIMERX_HANDLER(23);
BK_TIMERX_HANDLER(24);
BK_TIMERX_HANDLER(25);
BK_TIMERX_HANDLER(26);
BK_TIMERX_HANDLER(27);
BK_TIMERX_HANDLER(28);
BK_TIMERX_HANDLER(29);
#endif

#if (BOARD_TIMER_MAX_NUM > 30) 
BK_TIMERX_HANDLER(30);
BK_TIMERX_HANDLER(31);
BK_TIMERX_HANDLER(32);
BK_TIMERX_HANDLER(33);
BK_TIMERX_HANDLER(34);
BK_TIMERX_HANDLER(35);
BK_TIMERX_HANDLER(36);
BK_TIMERX_HANDLER(37);
BK_TIMERX_HANDLER(38);
BK_TIMERX_HANDLER(39);
#endif

#if (BOARD_TIMER_MAX_NUM > 40) 
BK_TIMERX_HANDLER(40);
BK_TIMERX_HANDLER(41);
BK_TIMERX_HANDLER(42);
BK_TIMERX_HANDLER(43);
BK_TIMERX_HANDLER(44);
BK_TIMERX_HANDLER(45);
BK_TIMERX_HANDLER(46);
BK_TIMERX_HANDLER(47);
BK_TIMERX_HANDLER(48);
BK_TIMERX_HANDLER(49);
#endif

#if (BOARD_TIMER_MAX_NUM > 50) 
BK_TIMERX_HANDLER(50);
BK_TIMERX_HANDLER(51);
BK_TIMERX_HANDLER(52);
BK_TIMERX_HANDLER(53);
BK_TIMERX_HANDLER(54);
BK_TIMERX_HANDLER(55);
BK_TIMERX_HANDLER(56);
BK_TIMERX_HANDLER(57);
BK_TIMERX_HANDLER(58);
BK_TIMERX_HANDLER(59);
#endif

#if (BOARD_TIMER_MAX_NUM > 60) 
BK_TIMERX_HANDLER(60);
BK_TIMERX_HANDLER(61);
BK_TIMERX_HANDLER(62);
BK_TIMERX_HANDLER(63);
#endif

BK_TIMERX_HANDLER(100);
BK_TIMERX_HANDLER(101);
BK_TIMERX_HANDLER(102);
BK_TIMERX_HANDLER(103);
BK_TIMERX_HANDLER(104);
BK_TIMERX_HANDLER(105);
BK_TIMERX_HANDLER(106);
BK_TIMERX_HANDLER(107);
BK_TIMERX_HANDLER(108);
BK_TIMERX_HANDLER(109);


/*
 * GLOBAL VARIABLES DEFINITION
 ****************************************************************************************
 */

/* Default State handlers definition. */
KE_MSG_HANDLER_TAB(appm)
{
    // Note: first message is latest message checked by kernel so default is put on top.
    {KE_MSG_DEFAULT_HANDLER,    (ke_msg_func_t)appm_msg_handler},

//    {APP_START_SCAN_TIMER,      (ke_msg_func_t)app_start_scan_handler},    
//    {APP_SW_TEST_TIMER,         (ke_msg_func_t)app_sw_test_handler},
    
    // GAPM messages
    {GAPM_PROFILE_ADDED_IND,    (ke_msg_func_t)gapm_profile_added_ind_handler},
    {GAPM_ACTIVITY_CREATED_IND, (ke_msg_func_t)gapm_activity_created_ind_handler},
    {GAPM_ACTIVITY_STOPPED_IND, (ke_msg_func_t)gapm_activity_stopped_ind_handler},
    {GAPM_CMP_EVT,              (ke_msg_func_t)gapm_cmp_evt_handler},
    {GAPM_GEN_RAND_NB_IND,      (ke_msg_func_t)gapm_gen_rand_nb_ind_handler},
 #if MULTI_BOND
    {GAPM_ADDR_SOLVED_IND,      (ke_msg_func_t)gapm_addr_solved_ind_handler},
 #endif /* MULTI_BOND */
    #if (BLE_OBSERVER || BLE_CENTRAL )
    {GAPM_EXT_ADV_REPORT_IND,   (ke_msg_func_t)gapm_ext_adv_report_ind_handler},
    #endif 
    // GAPC messages
    {GAPC_GET_DEV_INFO_REQ_IND, (ke_msg_func_t)gapc_get_dev_info_req_ind_handler},
    {GAPC_SET_DEV_INFO_REQ_IND, (ke_msg_func_t)gapc_set_dev_info_req_ind_handler},
    {GAPC_CONNECTION_REQ_IND,   (ke_msg_func_t)gapc_connection_req_ind_handler},
    {GAPC_PARAM_UPDATE_REQ_IND, (ke_msg_func_t)gapc_param_update_req_ind_handler},
    {GAPC_CMP_EVT,              (ke_msg_func_t)gapc_cmp_evt_handler},
    {GAPC_DISCONNECT_IND,       (ke_msg_func_t)gapc_disconnect_ind_handler},
    {GAPC_PARAM_UPDATED_IND,    (ke_msg_func_t)gapc_param_updated_ind_handler}, 
    
    {GATTC_MTU_CHANGED_IND,		(ke_msg_func_t)gattc_mtu_changed_ind_handler},

     // GATTC messages
    #if (BLE_SDP_CLIENT)
    {GATTC_SDP_SVC_IND,         (ke_msg_func_t)gattc_sdp_svc_ind_handler},
    {GATTC_EVENT_IND,           (ke_msg_func_t)app_gattc_event_ind_handler},
    {GATTC_EVENT_REQ_IND,       (ke_msg_func_t)app_gattc_event_req_ind_handler},
    {GATTC_CMP_EVT,             (ke_msg_func_t)gattc_cmp_evt_handler},
    #endif

#if 0
    {APP_PARAM_UPDATE_REQ_IND,  (ke_msg_func_t)app_update_conn_param_req_ind_handler},
    {APP_SEND_SECURITY_REQ,     (ke_msg_func_t)app_send_security_req_handler},
    {APP_ANCS_REQ_IND,          (ke_msg_func_t)app_ancs_req_handler},
    {APP_PERIOD_TIMER,          (ke_msg_func_t)app_period_timer_handler},
    {APP_GATTC_EXC_MTU_CMD,     (ke_msg_func_t)app_mtu_exchange_req_handler},
	{APP_GATTC_SDP_TIMER,       (ke_msg_func_t)app_gattc_sdp_timer_handler},
    {GAPC_LE_PHY_IND,           (ke_msg_func_t)gapc_le_phy_ind_handler},
#endif

    //!< tal sw timer
    {BK_TIMER0,                 (ke_msg_func_t)bk_timer0_handler},
    {BK_TIMER1,                 (ke_msg_func_t)bk_timer1_handler},
    {BK_TIMER2,                 (ke_msg_func_t)bk_timer2_handler},
    {BK_TIMER3,                 (ke_msg_func_t)bk_timer3_handler},
    {BK_TIMER4,                 (ke_msg_func_t)bk_timer4_handler},
    {BK_TIMER5,                 (ke_msg_func_t)bk_timer5_handler},
    {BK_TIMER6,                 (ke_msg_func_t)bk_timer6_handler},
    {BK_TIMER7,                 (ke_msg_func_t)bk_timer7_handler},
    {BK_TIMER8,                 (ke_msg_func_t)bk_timer8_handler},
    {BK_TIMER9,                 (ke_msg_func_t)bk_timer9_handler},

#if (BOARD_TIMER_MAX_NUM > 10)
    {BK_TIMER10,                 (ke_msg_func_t)bk_timer10_handler},
    {BK_TIMER11,                 (ke_msg_func_t)bk_timer11_handler},
    {BK_TIMER12,                 (ke_msg_func_t)bk_timer12_handler},
    {BK_TIMER13,                 (ke_msg_func_t)bk_timer13_handler},
    {BK_TIMER14,                 (ke_msg_func_t)bk_timer14_handler},
    {BK_TIMER15,                 (ke_msg_func_t)bk_timer15_handler},
    {BK_TIMER16,                 (ke_msg_func_t)bk_timer16_handler},
    {BK_TIMER17,                 (ke_msg_func_t)bk_timer17_handler},
    {BK_TIMER18,                 (ke_msg_func_t)bk_timer18_handler},
    {BK_TIMER19,                 (ke_msg_func_t)bk_timer19_handler},
#endif
    
#if (BOARD_TIMER_MAX_NUM > 20)
    {BK_TIMER20,                 (ke_msg_func_t)bk_timer20_handler},
    {BK_TIMER21,                 (ke_msg_func_t)bk_timer21_handler},
    {BK_TIMER22,                 (ke_msg_func_t)bk_timer22_handler},
    {BK_TIMER23,                 (ke_msg_func_t)bk_timer23_handler},
    {BK_TIMER24,                 (ke_msg_func_t)bk_timer24_handler},
    {BK_TIMER25,                 (ke_msg_func_t)bk_timer25_handler},
    {BK_TIMER26,                 (ke_msg_func_t)bk_timer26_handler},
    {BK_TIMER27,                 (ke_msg_func_t)bk_timer27_handler},
    {BK_TIMER28,                 (ke_msg_func_t)bk_timer28_handler},
    {BK_TIMER29,                 (ke_msg_func_t)bk_timer29_handler},
#endif
    
#if (BOARD_TIMER_MAX_NUM > 30)
    {BK_TIMER30,                 (ke_msg_func_t)bk_timer30_handler},
    {BK_TIMER31,                 (ke_msg_func_t)bk_timer31_handler},
    {BK_TIMER32,                 (ke_msg_func_t)bk_timer32_handler},
    {BK_TIMER33,                 (ke_msg_func_t)bk_timer33_handler},
    {BK_TIMER34,                 (ke_msg_func_t)bk_timer34_handler},
    {BK_TIMER35,                 (ke_msg_func_t)bk_timer35_handler},
    {BK_TIMER36,                 (ke_msg_func_t)bk_timer36_handler},
    {BK_TIMER37,                 (ke_msg_func_t)bk_timer37_handler},
    {BK_TIMER38,                 (ke_msg_func_t)bk_timer38_handler},
    {BK_TIMER39,                 (ke_msg_func_t)bk_timer39_handler},
#endif
    
#if (BOARD_TIMER_MAX_NUM > 40)
    {BK_TIMER40,                 (ke_msg_func_t)bk_timer40_handler},
    {BK_TIMER41,                 (ke_msg_func_t)bk_timer41_handler},
    {BK_TIMER42,                 (ke_msg_func_t)bk_timer42_handler},
    {BK_TIMER43,                 (ke_msg_func_t)bk_timer43_handler},
    {BK_TIMER44,                 (ke_msg_func_t)bk_timer44_handler},
    {BK_TIMER45,                 (ke_msg_func_t)bk_timer45_handler},
    {BK_TIMER46,                 (ke_msg_func_t)bk_timer46_handler},
    {BK_TIMER47,                 (ke_msg_func_t)bk_timer47_handler},
    {BK_TIMER48,                 (ke_msg_func_t)bk_timer48_handler},
    {BK_TIMER49,                 (ke_msg_func_t)bk_timer49_handler},
#endif
    
#if (BOARD_TIMER_MAX_NUM > 50)
    {BK_TIMER50,                 (ke_msg_func_t)bk_timer50_handler},
    {BK_TIMER51,                 (ke_msg_func_t)bk_timer51_handler},
    {BK_TIMER52,                 (ke_msg_func_t)bk_timer52_handler},
    {BK_TIMER53,                 (ke_msg_func_t)bk_timer53_handler},
    {BK_TIMER54,                 (ke_msg_func_t)bk_timer54_handler},
    {BK_TIMER55,                 (ke_msg_func_t)bk_timer55_handler},
    {BK_TIMER56,                 (ke_msg_func_t)bk_timer56_handler},
    {BK_TIMER57,                 (ke_msg_func_t)bk_timer57_handler},
    {BK_TIMER58,                 (ke_msg_func_t)bk_timer58_handler},
    {BK_TIMER59,                 (ke_msg_func_t)bk_timer59_handler},
#endif
    
#if (BOARD_TIMER_MAX_NUM > 60)
    {BK_TIMER60,                 (ke_msg_func_t)bk_timer60_handler},
    {BK_TIMER61,                 (ke_msg_func_t)bk_timer61_handler},
    {BK_TIMER62,                 (ke_msg_func_t)bk_timer62_handler},
    {BK_TIMER63,                 (ke_msg_func_t)bk_timer63_handler},
#endif
    
    {BK_TIMER100,               (ke_msg_func_t)bk_timer100_handler},
    {BK_TIMER101,               (ke_msg_func_t)bk_timer101_handler},
    {BK_TIMER102,               (ke_msg_func_t)bk_timer102_handler},
    {BK_TIMER103,               (ke_msg_func_t)bk_timer103_handler},
    {BK_TIMER104,               (ke_msg_func_t)bk_timer104_handler},
    {BK_TIMER105,               (ke_msg_func_t)bk_timer105_handler},
    {BK_TIMER106,               (ke_msg_func_t)bk_timer106_handler},
    {BK_TIMER107,               (ke_msg_func_t)bk_timer107_handler},
    {BK_TIMER108,               (ke_msg_func_t)bk_timer108_handler},
    {BK_TIMER109,               (ke_msg_func_t)bk_timer109_handler},
};

/* Defines the place holder for the states of all the task instances. */
ke_state_t appm_state[APP_IDX_MAX];

// Application task descriptor
const struct ke_task_desc TASK_DESC_APP = {appm_msg_handler_tab, appm_state, APP_IDX_MAX, ARRAY_LEN(appm_msg_handler_tab)};

#endif //(BLE_APP_PRESENT)

/// @} APPTASK
