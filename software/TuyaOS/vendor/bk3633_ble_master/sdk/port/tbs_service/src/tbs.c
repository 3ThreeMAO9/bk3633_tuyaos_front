/**
 ****************************************************************************************
 *
 * @file tbs.c
 *
 * @brief Tuya Ble Service.
 *
 * Copyright (C) tuya 2009-2015
 *
 *
 ****************************************************************************************
 */
#include "rwip_config.h"

#if (BLE_TBS_SERVER)
#include "attm.h"
#include "tbs.h" //!< tuya ble service
#include "prf_utils.h"
#include "prf.h"
#include "ke_mem.h"

#include "uart.h"

#define ATT_DECL_PRIMARY_SERVICE_ARRAY  {0x00, 0x28} //!< ATT_DECL_PRIMARY_SERVICE
#define ATT_DECL_CHARACTERISTIC_ARRAY   {0x03, 0x28} //!< ATT_DECL_CHARACTERISTIC
#define ATT_DESC_CLIENT_CHAR_CFG_ARRAY  {0x02, 0x29} //!< ATT_DESC_CLIENT_CHAR_CFG 

const uint8_t TBS_SVC_UUID[] =  {0x54, 0x43};   /* Service = 0x4354 (小端: 低字节在前) */
#define TBS_SVC_CHAR1_UUID_128  {0x55, 0x43, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00}   /* Write char = 0x4355 */
#define TBS_SVC_CHAR2_UUID_128  {0x56, 0x43, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00}   /* Notify char = 0x4356 */

enum {
    TBS_CHARW_UUID   = ATT_UUID_16(0x4355),
    TBS_CHARN_UUID   = ATT_UUID_16(0x4356),
    TBS_CHARR_UUID   = ATT_UUID_16(0x4357),
};

const struct attm_desc_128 tbs_svc_att_db_128[TUYA_SVC_IDX_NB] =
{
    [TBS_IDX_SVC]       = {ATT_DECL_PRIMARY_SERVICE_ARRAY, PERM(RD, ENABLE), 0, 0},
 
    [TBS_IDX_VAL_CHAR1] = {ATT_DECL_CHARACTERISTIC_ARRAY, PERM(RD, ENABLE), 0, 0}, 
    [TBS_IDX_VAL_VAL1]  = {TBS_SVC_CHAR1_UUID_128, PERM(WRITE_REQ, ENABLE)|PERM(WRITE_COMMAND, ENABLE), PERM(RI, ENABLE), 247 *sizeof(uint8_t)},

    [TBS_IDX_VAL_CHAR2] = {ATT_DECL_CHARACTERISTIC_ARRAY, PERM(RD, ENABLE), 0, 0},
    [TBS_IDX_VAL_VAL2]  = {TBS_SVC_CHAR2_UUID_128, PERM(NTF, ENABLE), PERM(RI, ENABLE), 247 * sizeof(uint8_t)},
    [TBS_IDX_VAL_CHAR2_DESCP]  = {ATT_DESC_CLIENT_CHAR_CFG_ARRAY, PERM(RD, ENABLE)|PERM(WRITE_REQ, ENABLE)|PERM(WRITE_COMMAND, ENABLE), 0, 0},
};/// Macro used to retrieve permission value from access and rights on attribute.

const struct attm_desc tbs_svc_att_db[TUYA_SVC_IDX_NB] =
{
    [TBS_IDX_SVC]       = {ATT_DECL_PRIMARY_SERVICE, PERM(RD, ENABLE), 0, 0},

    [TBS_IDX_VAL_CHAR1] = {ATT_DECL_CHARACTERISTIC, PERM(RD, ENABLE), 0, 0},
    [TBS_IDX_VAL_VAL1]  = {TBS_CHARW_UUID, PERM(WRITE_COMMAND, ENABLE)|PERM(WRITE_REQ, ENABLE), PERM(RI, ENABLE), 247 *sizeof(uint8_t)},

    [TBS_IDX_VAL_CHAR2] = {ATT_DECL_CHARACTERISTIC, PERM(RD, ENABLE), 0, 0},
    [TBS_IDX_VAL_VAL2]  = {TBS_CHARN_UUID, PERM(NTF, ENABLE), PERM(RI, ENABLE), 247 * sizeof(uint8_t)},
    [TBS_IDX_VAL_CHAR2_DESCP]  = {ATT_DESC_CLIENT_CHAR_CFG, PERM(RD, ENABLE)|PERM(WRITE_REQ, ENABLE)|PERM(WRITE_COMMAND, ENABLE), 0, 0},
};

static uint8_t tbs_att_init(struct prf_task_env* env, uint16_t* start_hdl, uint16_t app_task, uint8_t sec_lvl, struct tbs_db_cfg* params)
{
    uint16_t shdl;
    struct tbs_att_env_tag* att_env = NULL;
    
    // Status
    uint8_t status = GAP_ERR_NO_ERROR;
    uart_printf("%s\r\n",__func__);
    //-------------------- allocate memory required for the profile  ---------------------
    att_env = (struct tbs_att_env_tag* ) ke_malloc(sizeof(struct tbs_att_env_tag), KE_MEM_ATT_DB);
    memset(att_env, 0 , sizeof(struct tbs_att_env_tag));

    // Service content flag
    uint16_t cfg_flag = 0xff;

    // Save database configuration
    att_env->features |= (params->features) ;

    shdl = *start_hdl;

    //------------------ create the attribute database for the profile -------------------
    status = attm_svc_create_db_128(&(shdl), TBS_SVC_UUID, (uint8_t *)&cfg_flag,
             TUYA_SVC_IDX_NB, NULL, env->task, &tbs_svc_att_db_128[0],
             (sec_lvl & (PERM_MASK_SVC_DIS | PERM_MASK_SVC_AUTH | PERM_MASK_SVC_EKS)));
             
    //-------------------- Update profile task information  ---------------------
    if (status == ATT_ERR_NO_ERROR)
    {
        // allocate  required environment variable
        env->env = (prf_env_t*) att_env;
        *start_hdl = shdl;
        att_env->start_hdl = *start_hdl;
        /* 调试: 打印实际 GATT handle 布局, 确认 Notify(VAL2) 的真实 handle */
        uart_printf("[TBS] start_hdl=0x%04X VAL1(Write)=0x%04X VAL2(Notify)=0x%04X CCCD=0x%04X\r\n",
                     att_env->start_hdl,
                     tbs_prf_get_att_handle(TBS_IDX_VAL_VAL1),
                     tbs_prf_get_att_handle(TBS_IDX_VAL_VAL2),
                     tbs_prf_get_att_handle(TBS_IDX_VAL_CHAR2_DESCP));
        att_env->prf_env.app_task = app_task
        | (PERM_GET(sec_lvl, SVC_MI) ? PERM(PRF_MI, ENABLE) : PERM(PRF_MI, DISABLE));
        
        att_env->prf_env.prf_task = env->task | PERM(PRF_MI, DISABLE);

        // initialize environment variable
        env->id             = TASK_ID_TBS;
        env->desc.idx_max   = TBS_TASK_IDX_MAX;
        env->desc.state     = att_env->state;
        
        tbs_task_init(&(env->desc));
        co_list_init(&(att_env->values));

        // service is ready, go into an Idle state
        ke_state_set(env->task, TBS_PRF_IDLE);
    }
    else 
    {
        uart_printf("%s failed\r\n",__func__);
        if(att_env != NULL)
            ke_free(att_env);
    }
     
    return (status);
}

static void tbs_att_destroy(struct prf_task_env* env)
{
    struct tbs_att_env_tag* att_env = (struct tbs_att_env_tag*) env->env;
    uart_printf("%s\r\n",__func__);
    // clear on-going operation
    if(att_env->operation != NULL)
    {
        ke_free(att_env->operation);
    }

    // free profile environment variables
    env->env = NULL;
    ke_free(att_env);
}

static void tbs_att_create(struct prf_task_env* env, uint8_t conidx)
{
    struct tbs_att_env_tag* att_env = (struct tbs_att_env_tag*) env->env;
    ASSERT_ERR(conidx < BLE_CONNECTION_MAX);
    uart_printf("%s\r\n",__func__);
    // force notification config to zero when peer device is connected
    att_env->ntf_cfg[conidx] = 0;
}

static void tbs_att_cleanup(struct prf_task_env* env, uint8_t conidx, uint8_t reason)
{
    struct tbs_att_env_tag* att_env = (struct tbs_att_env_tag*) env->env;
    uart_printf("%s\r\n",__func__);
    ASSERT_ERR(conidx < BLE_CONNECTION_MAX);
    // force notification config to zero when peer device is disconnected
    att_env->ntf_cfg[conidx] = 0;
}

const struct prf_task_cbs tbs_att_itf =
{
    (prf_init_fnct)tbs_att_init,
    tbs_att_destroy,
    tbs_att_create,
    tbs_att_cleanup,
};

const struct prf_task_cbs* tbs_prf_itf_get(void)
{
   return &tbs_att_itf;
}

uint16_t tbs_prf_get_att_handle(uint8_t att_idx){
    struct tbs_att_env_tag *att_env = PRF_ENV_GET(TBS, tbs_att);
    uint16_t handle = ATT_INVALID_HDL;
   
    handle = att_env->start_hdl;
    if(att_idx < TUYA_SVC_IDX_NB)
    {
        handle += att_idx;
    }
    else
    {
        handle = ATT_INVALID_HDL;
    }
    return handle;
}

uint8_t tbs_prf_get_att_idx(uint16_t handle, uint8_t *att_idx)
{
    struct tbs_att_env_tag *att_env = PRF_ENV_GET(TBS, tbs_att);
    uint16_t hdl_cursor1 = att_env->start_hdl;

    uint8_t status = PRF_APP_ERROR;

    // Browse list of services
    // handle must be greater than current index 
    // check if it's a mandatory index
    if(handle < (hdl_cursor1 + TUYA_SVC_IDX_NB))
    {
        *att_idx = handle -hdl_cursor1;
        status = GAP_ERR_NO_ERROR;
    }
    
    return (status);
}

void tbs_att_notify_char2_val(uint8_t conidx, struct tbs_att_env_tag *att_env, struct tbs_att_chr2_val_upd_req const *param)
{
    //uart_printf("%s:", __func__);
    struct gattc_send_evt_cmd *val = KE_MSG_ALLOC_DYN(GATTC_SEND_EVT_CMD,
            KE_BUILD_ID(TASK_GATTC, conidx), prf_src_task_get(&(att_env->prf_env),0),
            gattc_send_evt_cmd, sizeof(uint8_t)* (param->length));

    val->operation = GATTC_NOTIFY;
    val->handle = tbs_prf_get_att_handle(TBS_IDX_VAL_VAL2);
    val->length = param->length;
    memcpy(&val->value[0],&param->value[0],param->length);
    ke_msg_send(val);
    
//    for (int i=0; i<param->length; i++){
//        uart_printf("%02x",param->value[i]);
//    }
//    uart_printf("\r\n");
}
#endif // BLE_TBS_SERVER
