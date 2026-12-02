/**
 ****************************************************************************************
 *
 * @file   tbs_task.c
 *
 * @brief Tuya Ble Service task.
 *
 * Copyright (C) tuya 2009-2015
 *
 *
 ****************************************************************************************
 */
#include "rwip_config.h"

#if (BLE_TBS_SERVER)
#include "gap.h"
#include "gattc_task.h"
#include "attm.h"
#include "atts.h"
#include "co_utils.h"
#include "tbs.h"
#include "tbs_task.h"
#include "prf_utils.h"
#include "user_config.h"

static int gattc_att_info_req_ind_handler(ke_msg_id_t const msgid,
        struct gattc_att_info_req_ind *param,
        ke_task_id_t const dest_id,
        ke_task_id_t const src_id)
{
    struct gattc_att_info_cfm *cfm;
    uint8_t  att_idx = 0;
    uint8_t conidx = KE_IDX_GET(src_id);
    // retrieve handle information
    uint8_t status = tbs_prf_get_att_idx(param->handle,  &att_idx);
    uart_printf("%s,conidx:%d,status:%d\r\n",__func__,conidx,status);
    //Send write response
    cfm = KE_MSG_ALLOC(GATTC_ATT_INFO_CFM, src_id, dest_id, gattc_att_info_cfm);
    cfm->handle = param->handle;

    if(status == GAP_ERR_NO_ERROR)
    {
        if(att_idx == TBS_IDX_VAL_CHAR2_DESCP)
        {
            cfm->length = 2;
        }
        
        if(att_idx == TBS_IDX_VAL_VAL1)
        {
            cfm->length = 247;
        }
        // not expected request
        else
        {
            cfm->length = 0;
            status = ATT_ERR_WRITE_NOT_PERMITTED;
        }
    }

    cfm->status = status;
    ke_msg_send(cfm);
    return (KE_MSG_CONSUMED);
}

static int gattc_write_req_ind_handler(ke_msg_id_t const msgid, struct gattc_write_req_ind const *param,
                                      ke_task_id_t const dest_id, ke_task_id_t const src_id)
{
    struct gattc_write_cfm * cfm;
    uint8_t att_idx = 0;
    uint8_t conidx = KE_IDX_GET(src_id);
    // retrieve handle information
    uint8_t status = tbs_prf_get_att_idx(param->handle,  &att_idx);
    //uart_printf("%s,conidx:%d,handle:%d,att_idx:%d,status:%d\r\n",__func__,conidx,param->handle,att_idx,status);
    // If the attribute has been found, status is GAP_ERR_NO_ERROR
    if (status == GAP_ERR_NO_ERROR)
    {
        struct tbs_att_env_tag *att_env = PRF_ENV_GET(TBS, tbs_att);
        // Extract value before check
        uint16_t ntf_cfg = co_read16p(&param->value[0]);
        // Only update configuration if value for stop or notification enable
        if ((att_idx == TBS_IDX_VAL_CHAR2_DESCP)
                && ((ntf_cfg == PRF_CLI_STOP_NTFIND) || (ntf_cfg == PRF_CLI_START_NTF)))
        {

            // Conserve information in environment
            if (ntf_cfg == PRF_CLI_START_NTF)
            {
                uart_printf("ntf cfg on\r\n");
                // Ntf cfg bit set to 1
                att_env->ntf_cfg[conidx] = PRF_CLI_START_NTF ;
            }
            else
            {
                uart_printf("ntf cfg off\r\n");
                // Ntf cfg bit set to 0
                att_env->ntf_cfg[conidx] = PRF_CLI_STOP_NTFIND;
            }

            // Inform APP of configuration change
            struct tyatt_chr2_val_ntf_cfg_ind * ind = KE_MSG_ALLOC(TBS_PRF_CHAR2_VALUE_NTF_CFG_IND,
                    prf_dst_task_get(&(att_env->prf_env), conidx), dest_id,
                    tyatt_chr2_val_ntf_cfg_ind);
            ind->conidx = conidx;
            ind->ntf_cfg = att_env->ntf_cfg[conidx];
    
            ke_msg_send(ind);
        } 
        else if (att_idx == TBS_IDX_VAL_VAL1)
        {
            // Allocate the alert value change indication
            struct tbs_att_chr1_writer_ind *ind = KE_MSG_ALLOC(TBS_PRF_CHAR1_WRITER_CMD_IND,
                    prf_dst_task_get(&(att_env->prf_env), conidx),
                    dest_id, tbs_att_chr1_writer_ind);
            // Fill in the parameter structure	
            memcpy(ind->value,&param->value[0],param->length);
            ind->conidx = conidx;
            ind->length = param->length;
//            uart_printf("tuya_val1 recv wrt %d bytes:",param->length);
//            for(int i=0;i<param->length;i++){
//                uart_printf("%02x ",param->value[i]);
//            }
//            uart_printf("\r\n");

            // Send the message
            ke_msg_send(ind);
        }
        else
        {
            status = PRF_APP_ERROR;
        }
    }

    //Send write response
    cfm = KE_MSG_ALLOC(GATTC_WRITE_CFM, src_id, dest_id, gattc_write_cfm);
    cfm->handle = param->handle;
    cfm->status = status;
    //uart_printf("rsp handle:%d status:%d\r\n",cfm->handle,cfm->status);
    ke_msg_send(cfm);
    return (KE_MSG_CONSUMED);
}   

static int gattc_read_req_ind_handler(ke_msg_id_t const msgid, struct gattc_read_req_ind const *param,
                                      ke_task_id_t const dest_id, ke_task_id_t const src_id)
{
    struct gattc_read_cfm *cfm;
    uint8_t  att_idx = 0;
    uint8_t conidx = KE_IDX_GET(src_id);
    // retrieve handle information
    uint8_t status = tbs_prf_get_att_idx(param->handle, &att_idx);
    uint16_t length = 0;
    struct tbs_att_env_tag *att_env = PRF_ENV_GET(TBS, tbs_att);
    uart_printf("%s, conidx:%d, handle:%d, att_idx:%d, status:%d\r\n", __func__, conidx, param->handle, att_idx, status);
    
    // If the attribute has been found, status is GAP_ERR_NO_ERROR
    if (status == GAP_ERR_NO_ERROR)
    {
        // read notification information
        if (att_idx == TBS_IDX_VAL_VAL2) {
            length = 247 * sizeof(uint8_t);
        }
        // read notification information
        else if (att_idx == TBS_IDX_VAL_CHAR2_DESCP) {
            length = sizeof(uint16_t);
        } else {
            status = PRF_APP_ERROR;
        }
    }

    //Send write response
    cfm = KE_MSG_ALLOC_DYN(GATTC_READ_CFM, src_id, dest_id, gattc_read_cfm, length);
    cfm->handle = param->handle;
    cfm->status = status;
    cfm->length = length;
   
    if (status == GAP_ERR_NO_ERROR)
    {
        // read notification information
        if (att_idx == TBS_IDX_VAL_VAL2) {
            cfm->value[0] = att_env->char1_val[0];
        }
        // retrieve notification config
        else if (att_idx == TBS_IDX_VAL_CHAR2_DESCP) {
            uint16_t ntf_cfg = (att_env->ntf_cfg[conidx] & TBS_NTF_SUP) ? PRF_CLI_START_NTF : PRF_CLI_STOP_NTFIND;
            co_write16p(cfm->value, ntf_cfg);
        } else {
            /* Not Possible */
        }
    }
    ke_msg_send(cfm);

    return (KE_MSG_CONSUMED);
} 

static int gattc_cmp_evt_handler(ke_msg_id_t const msgid,  struct gattc_cmp_evt const *param,
                                 ke_task_id_t const dest_id, ke_task_id_t const src_id)
{
    //uart_printf("%s\r\n",__func__);
    struct tbs_att_env_tag *att_env = PRF_ENV_GET(TBS, tbs_att);
    uint8_t conidx = KE_IDX_GET(src_id);
    if(param->operation == GATTC_NOTIFY)
    {
        extern void gatt_send_queue_data_transfer_complete(void);
        gatt_send_queue_data_transfer_complete();
        
        struct tbs_att_chr2_val_upd_rsp *rsp = KE_MSG_ALLOC(TBS_PRF_CHAR2_VALUE_UPD_RSP,
                                             prf_dst_task_get(&(att_env->prf_env), conidx),
                                             dest_id, tbs_att_chr2_val_upd_rsp);
        rsp->conidx = conidx;
        rsp->status = param->status;
        ke_msg_send(rsp);
    }

    // go back in to idle mode
    ke_state_set(dest_id, ke_state_get(dest_id) & ~TBS_PRF_BUSY);
    return (KE_MSG_CONSUMED);
}

static int tbs_prf_char2_val_upd_req_handler(ke_msg_id_t const msgid,
                                            struct tbs_att_chr2_val_upd_req const *param,
                                            ke_task_id_t const dest_id,
                                            ke_task_id_t const src_id)
{
    int msg_status = KE_MSG_SAVED;
    uint8_t state = ke_state_get(dest_id);
    uint8_t conidx = KE_IDX_GET(src_id);
    //uart_printf("%s, conidx:%d\r\n",__func__,conidx);
    // check state of the task
    if(state == TBS_PRF_IDLE)
    {
        struct tbs_att_env_tag *att_env = PRF_ENV_GET(TBS, tbs_att);

        if(att_env->ntf_cfg[conidx] == PRF_CLI_START_NTF)
        {
            // put task in a busy state
            ke_state_set(dest_id, TBS_PRF_BUSY);
            tbs_att_notify_char2_val(conidx, att_env, param);
            ke_state_set(dest_id, TBS_PRF_IDLE);
        }
           
        msg_status = KE_MSG_CONSUMED;
    }

    return (msg_status);
}

KE_MSG_HANDLER_TAB(tbs_att) {
    {TBS_PRF_CHAR2_VALUE_UPD_REQ,   (ke_msg_func_t) tbs_prf_char2_val_upd_req_handler},
    {GATTC_ATT_INFO_REQ_IND,        (ke_msg_func_t) gattc_att_info_req_ind_handler},
    {GATTC_WRITE_REQ_IND,           (ke_msg_func_t) gattc_write_req_ind_handler},
    {GATTC_READ_REQ_IND,            (ke_msg_func_t) gattc_read_req_ind_handler},
    {GATTC_CMP_EVT,                 (ke_msg_func_t) gattc_cmp_evt_handler},
};

void tbs_task_init(struct ke_task_desc *task_desc)
{
    // Get the address of the environment
    struct tbs_att_env_tag *srv_env = PRF_ENV_GET(TBS, tbs_att);

    task_desc->msg_handler_tab = tbs_att_msg_handler_tab;
    task_desc->msg_cnt         = ARRAY_LEN(tbs_att_msg_handler_tab);
    task_desc->state           = srv_env->state;
    task_desc->idx_max         = TBS_TASK_IDX_MAX;
}
#endif 

