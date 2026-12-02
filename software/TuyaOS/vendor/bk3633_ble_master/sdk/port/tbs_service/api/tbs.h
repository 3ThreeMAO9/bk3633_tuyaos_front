#ifndef __TBS_H__
#define __TBS_H__

#include "rwip_config.h"
#include "rwprf_config.h"

#include "tbs_task.h"
#include "atts.h"
#include "prf_types.h"
#include "prf.h"

enum {
    TBS_IDX_SVC,

    TBS_IDX_VAL_CHAR1,
    TBS_IDX_VAL_VAL1,

    TBS_IDX_VAL_CHAR2,
    TBS_IDX_VAL_VAL2,
    TBS_IDX_VAL_CHAR2_DESCP,
    
    TUYA_SVC_IDX_NB,
};

struct tbs_att_env_tag
{
    /// profile environment
    prf_env_t prf_env;
   
    /// On-going operation
    struct ke_msg * operation;   
    /// List of values set by application
    struct co_list values;
    /// FFF0 Services Start Handle
    uint16_t start_hdl;

    uint8_t char1_val[247];
    uint8_t char2_val[247];
   
    ke_state_t state[TUYA_SVC_IDX_NB];
    /// Notification configuration of peer devices.
    uint16_t ntf_cfg[BLE_CONNECTION_MAX];
    /// Database features
    uint8_t features;
};

const struct prf_task_cbs* tbs_prf_itf_get(void);
uint8_t tbs_prf_get_att_idx(uint16_t handle, uint8_t *att_idx);
void tbs_att_notify_char2_val(uint8_t conidx, struct tbs_att_env_tag *att_env, struct tbs_att_chr2_val_upd_req const *param);

#endif // __TBS_H__

