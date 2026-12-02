#include "rwip_config.h"        // SW configuration

#include <string.h>
#include "ke_task.h"            // Kernel
#include "app.h"                // Application Definitions
#include "app_task.h"           // application task definitions
#include "tbs.h"
#include "tbs_task.h"
#include "app_tbs.h"            // Tuya Ble Service Task
#include "co_bt.h"
#include "co_utils.h"
#include "prf_types.h"          // Profile common types definition
#include "arch.h"               // Platform Definitions
#include "prf.h"
#include "ke_timer.h"
#include "prf_utils.h"


struct app_tbs_env_tag app_tbs_env;

void app_tbs_init()
{
    memset(&app_tbs_env, 0, sizeof(struct app_tbs_env_tag));
}

void app_tbs_add_profile(void)
{
    struct tbs_db_cfg *db_cfg;
    struct gapm_profile_task_add_cmd *req = KE_MSG_ALLOC_DYN(GAPM_PROFILE_TASK_ADD_CMD,
                                        TASK_GAPM, TASK_APP,
                                        gapm_profile_task_add_cmd, sizeof(struct tbs_db_cfg));

    req->operation = GAPM_PROFILE_TASK_ADD;
    req->sec_lvl = 0;
    req->prf_task_id = TASK_ID_TBS;
    req->app_task = TASK_APP;
    req->start_hdl = 0; 

    db_cfg = (struct tbs_db_cfg* ) req->param;
    db_cfg->tuya_nb=1;

    ke_msg_send(req);
}

void app_tbs_send_ntf(uint8_t conidx, uint16_t len, uint8_t* buf)
{
    if( ke_state_get(prf_get_task_from_id(TASK_ID_TBS)) == TBS_PRF_IDLE )
    {
        struct tbs_att_env_tag *att_env = PRF_ENV_GET(TBS, tbs_att);

        if(att_env->ntf_cfg[conidx] == PRF_CLI_START_NTF)
        {
            // Allocate the message
            struct tbs_att_chr2_val_upd_req * req = KE_MSG_ALLOC(TBS_PRF_CHAR2_VALUE_UPD_REQ,
                                                                prf_get_task_from_id(TASK_ID_TBS),
                                                                KE_BUILD_ID(TASK_APP, conidx),
                                                                tbs_att_chr2_val_upd_req);
            // Fill in the parameter structure
            req->length = len;
            memcpy(req->value, buf, len);
            
            // Send the message
            ke_msg_send(req);
        } else {
            uart_printf("%s conidx:%d now:%d\r\n", __func__, conidx, att_env->ntf_cfg[conidx]);
        }
    }else{
        uart_printf("%s tbs profile is busy\r\n",__func__);
    }
}

static int app_tbs_msg_dflt_handler(ke_msg_id_t const msgid,
                                     void const *param,
                                     ke_task_id_t const dest_id,
                                     ke_task_id_t const src_id)
{
    uart_printf("%s\r\n", __func__);
    
    // Drop the message
    return (KE_MSG_CONSUMED);
}

static int app_tbs_val2_ntf_cfg_ind_handler(ke_msg_id_t const msgid,
                                           struct tyatt_chr2_val_ntf_cfg_ind const *param,
                                           ke_task_id_t const dest_id,
                                           ke_task_id_t const src_id)
{
    switch(param->ntf_cfg){
        case PRF_CLI_STOP_NTFIND:{
            uart_printf("tbs char2 val sub cancel\r\n");
            break;
        }
        case PRF_CLI_START_NTF:{
            uart_printf("tbs char2 val ntf start\r\n");
            break;
        }
        case PRF_CLI_START_IND:{
            uart_printf("tbs char2 val ind start\r\n");
            break;
        }
        default :{
            uart_printf("tbs val2 ntf changed, unkonw operation\r\n");
            break;
        }
    }

    return (KE_MSG_CONSUMED);
}

static int app_tbs_writer_cmd_handler(ke_msg_id_t const msgid,
                                     struct tbs_att_chr1_writer_ind *param,
                                     ke_task_id_t const dest_id,
                                     ke_task_id_t const src_id)
{
    //uart_printf("%s, recv %d bytes\r\n", __func__, param->length);
    
    if (app_cbs.gatts_callback.gatts_write_cmd_cb != NULL) {
        (*app_cbs.gatts_callback.gatts_write_cmd_cb)(param->conidx, param->value, param->length);
    }

    return 0;
}

static int app_tbs_val2_upd_rsp_handler(ke_msg_id_t const msgid,
                                      struct tbs_att_chr2_val_upd_rsp const *param,
                                      ke_task_id_t const dest_id,
                                      ke_task_id_t const src_id)
{
    //uart_printf("%s,status:%x\r\n", __func__, param->status);
    
    if(param->status == GAP_ERR_NO_ERROR)
    {
        ke_state_set(dest_id, TBS_PRF_IDLE);
    }
    return (KE_MSG_CONSUMED);
}

const struct ke_msg_handler app_tuya_msg_handler_list[] =
{
    // Note: first message is latest message checked by kernel so default is put on top.
    {KE_MSG_DEFAULT_HANDLER,            (ke_msg_func_t)app_tbs_msg_dflt_handler},
    {TBS_PRF_CHAR2_VALUE_NTF_CFG_IND,   (ke_msg_func_t)app_tbs_val2_ntf_cfg_ind_handler},
    {TBS_PRF_CHAR2_VALUE_UPD_RSP,       (ke_msg_func_t)app_tbs_val2_upd_rsp_handler},
    {TBS_PRF_CHAR1_WRITER_CMD_IND,      (ke_msg_func_t)app_tbs_writer_cmd_handler},
};

const struct app_subtask_handlers app_tbs_handlers = APP_HANDLERS(app_tuya);

