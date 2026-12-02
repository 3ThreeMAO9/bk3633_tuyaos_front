#ifndef __TBS_TASK_H__
#define __TBS_TASK_H__

#include "rwprf_config.h"
#include <stdint.h>
#include "rwip_task.h" // Task definitions
/*
 * DEFINES
 ****************************************************************************************
 */

#define TBS_TASK_IDX_MAX     0x01

/// Possible states of the TBS task
enum tbs_prf_task_state {
    /// Idle state
    TBS_PRF_IDLE,
    /// busy state
    TBS_PRF_BUSY,
    /// Number of defined states.
    TBS_PRF_STATE_MAX
};

enum tbs_prf_msg_id {
    TBS_PRF_CREATE_DB_REQ = TASK_FIRST_MSG(TASK_ID_TBS),

    TBS_PRF_CHAR1_WRITER_CMD_IND,

    TBS_PRF_CHAR2_VALUE_UPD_REQ,

    TBS_PRF_CHAR2_VALUE_UPD_RSP,
    
    TBS_PRF_CHAR2_VALUE_NTF_CFG_IND,
};

struct tyatt_chr2_val_ntf_cfg_ind
{
    /// connection index
    uint8_t  conidx;
    ///Notification Configuration
    uint16_t  ntf_cfg;
};

struct tbs_att_chr1_writer_ind {
  /// Connection index
    uint8_t conidx;
    uint16_t length;
    ///  value
    uint8_t value[247];
};

struct tbs_att_chr2_val_upd_req {
    ///  instance
    uint8_t conidx;

    uint16_t length;
    /// char value
    uint8_t value[247];
};

/// Features Flag Masks
enum tbs_features
{
    /// Characteristic doesn't support notifications
    TBS_NTF_NOT_SUP,
    /// Characteristic support notifications
    TBS_NTF_SUP,
};

struct tbs_att_chr2_val_upd_rsp {
    uint8_t conidx;
    uint8_t status;
};

struct tbs_db_cfg {
    uint8_t tuya_nb;
    uint8_t features;
};

void tbs_task_init(struct ke_task_desc *task_desc);

#endif // __TBS_TASK_H__

