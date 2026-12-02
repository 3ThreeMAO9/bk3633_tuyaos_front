/**
 * @file tkl_watchdog.c
 * @brief This is tkl_watchdog file
 * @version 1.0
 * @date 2021-09-10
 *
 * @copyright Copyright 2021-2023 Tuya Inc. All Rights Reserved.
 *
 */

#include "board.h"
#include "wdt.h"
#include "tkl_watchdog.h"

/***********************************************************************
 ********************* constant ( macro and enum ) *********************
 **********************************************************************/


/***********************************************************************
 ********************* struct ******************************************
 **********************************************************************/


/***********************************************************************
 ********************* variable ****************************************
 **********************************************************************/


/***********************************************************************
 ********************* function ****************************************
 **********************************************************************/
UINT32_T tkl_watchdog_init(TUYA_WDOG_BASE_CFG_T *cfg)
{
    if (cfg == NULL || cfg->interval_ms > 60000) {
        TY_PRINTF("wdt config interval_ms is to large, max=60000ms");
        return OPRT_INVALID_PARM;
    }

    // unit tick = 31.25us
    // total_ticks = 4*interval_ms*1000 / 125
    UINT32_T wdt_intv = (UINT32_T)cfg->interval_ms * 4 * 1000 / 125;
    wdt_enable(wdt_intv);

    TY_PRINTF("wdt interval_ms=%d, ticks=%d(unit:31.25us)", cfg->interval_ms, wdt_intv);
    return OPRT_OK;
}

OPERATE_RET tkl_watchdog_deinit(VOID_T)
{
    wdt_disable();
    return OPRT_OK;
}

OPERATE_RET tkl_watchdog_refresh(VOID_T)
{
    wdt_feed();
    return OPRT_OK;
}

