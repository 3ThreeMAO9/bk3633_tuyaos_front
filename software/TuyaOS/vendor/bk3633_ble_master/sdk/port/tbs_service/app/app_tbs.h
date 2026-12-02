#ifndef __APP_TBS_H__
#define __APP_TBS_H__

#include <stdint.h>

struct app_tbs_env_tag {
    /// Connection handle
    uint8_t conidx;
    /// Current Battery Level
    uint8_t fee1_lvl;
    uint8_t fee3_lvl;
};

extern struct app_tbs_env_tag app_tbs_env;
extern const struct app_subtask_handlers app_tbs_handlers;

void app_tbs_init(void);
void app_tbs_add_profile(void);
void app_tbs_send_ntf(uint8_t conidx, uint16_t len, uint8_t* buf);

#endif // __APP_TBS_H__

