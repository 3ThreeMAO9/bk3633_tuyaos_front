/**
 * @file tkl_rtc.c
 * @brief This is tkl_rtc file
 * @version 1.0
 * @date 2021-09-10
 *
 * @copyright Copyright 2021-2023 Tuya Inc. All Rights Reserved.
 *
 */

#include "board.h"
#include "aon_rtc.h"
#include "app_task.h"
#include "tkl_rtc.h"
#include "tkl_system.h"
#include "user_config.h"
#include "BK3633_RegList.h"

/***********************************************************************
 ********************* constant ( macro and enum ) *********************
 **********************************************************************/
#define TKL_RTC_USED_AON_RTC        ( AON_RTC_DRIVER )
#define TKL_AON_RTC_PERIOD          ( 60 ) //!< Generate an interrupt per 60 seconds.

/***********************************************************************
 ********************* struct ******************************************
 **********************************************************************/


/***********************************************************************
 ********************* variable ****************************************
 **********************************************************************/
STATIC BOOL_T tkl_rtc_is_init = FALSE;
STATIC TIME_T tkl_local_timestamp = 0;      //!< used for sw timer ticks
STATIC TIME_T tkl_aon_local_timestamp = 0;  //!< used for aon-rtc ticks

/***********************************************************************
 ********************* function ****************************************
 **********************************************************************/
#if (TKL_RTC_USED_AON_RTC)

VOID_T tkl_aon_rtc_init(UINT32_T period)
{
    setf_rtc_aon_Reg0x0_rtc_clk_en;         // enable rtc clk

    addrtc_aon_Reg0x1 = period*AON_RTC_1000MS;  // set up_val
    addrtc_aon_Reg0x2 = period*AON_RTC_1000MS;  // set tick_val

    setf_rtc_aon_Reg0x0_rtc_aon_int;        // clear aon int
    setf_rtc_aon_Reg0x0_rtc_tick_int;       // clear tick int
    setf_rtc_aon_Reg0x0_rtc_tick_int_en;    // rtc tick_int_enable
    setf_rtc_aon_Reg0x0_rtc_aon_int_en;     // rtc aon_int_enable

    setf_SYS_Reg0x10_int_aon_rtc_en;        // rtc int enable
}

VOID_T aon_rtc_isr(VOID_T)
{
    setf_rtc_aon_Reg0x0_rtc_tick_int;

    tkl_aon_local_timestamp += TKL_AON_RTC_PERIOD;
}

#endif

OPERATE_RET tkl_rtc_tick_handler(VOID_T)
{
    tkl_local_timestamp++;
    return OPRT_OK;
}

OPERATE_RET tkl_rtc_init(VOID_T)
{
#if (TKL_RTC_USED_AON_RTC)
    tkl_aon_rtc_init(TKL_AON_RTC_PERIOD);

    tkl_rtc_is_init = TRUE;
#endif

    return OPRT_OK;
}

OPERATE_RET tkl_rtc_deinit(VOID_T)
{
#if (!TKL_RTC_USED_AON_RTC)
    extern VOID_T bk_timer_stop(ke_msg_id_t CONST timer_id);
    bk_timer_stop(BK_TIMER100);
#else
    setf_rtc_aon_Reg0x0_rtc_tick_int;
    clrf_rtc_aon_Reg0x0_rtc_clk_en;
#endif

    return OPRT_NOT_SUPPORTED;
}

OPERATE_RET tkl_rtc_time_set(TIME_T time_sec)
{
    OPERATE_RET ret = OPRT_OK;

#if (!TKL_RTC_USED_AON_RTC)
    if (FALSE == tkl_rtc_is_init) {
        tkl_rtc_is_init = TRUE;

        extern VOID_T bk_timer_start(ke_msg_id_t CONST timer_id, UINT32_T ms, UINT32_T count);
        bk_timer_start(BK_TIMER100, 1000, BK_TIMER_COUNT_ENDLESS);
    }

    tkl_local_timestamp = time_sec;
#else
    UINT32_T aon_reg_count;

    GLOBAL_INT_DISABLE();
    aon_reg_count = (AON_RTC_REG0X3/AON_RTC_1000MS);
    TY_PRINTF("%s, time_sec=%d aon_reg=%d\r\n", __func__, time_sec, aon_reg_count);

    if (time_sec >= aon_reg_count) {
        tkl_aon_local_timestamp = (time_sec - aon_reg_count);
    } else {
        TY_PRINTF("set time_sec is less than aon reg count\r\n");
        ret = OPRT_INVALID_PARM;
    }
    GLOBAL_INT_RESTORE();
#endif

    return ret;
}

OPERATE_RET tkl_rtc_time_get(TIME_T *time_sec)
{
    if (!tkl_rtc_is_init) {
        return OPRT_RESOURCE_NOT_READY;
    }

    if (!time_sec) {
        return OPRT_INVALID_PARM;
    }

#if (!TKL_RTC_USED_AON_RTC)
    *time_sec = tkl_local_timestamp;
#else
    GLOBAL_INT_DISABLE();
    *time_sec = tkl_aon_local_timestamp + (AON_RTC_REG0X3/AON_RTC_1000MS);
    GLOBAL_INT_RESTORE();
#endif

    return OPRT_OK;
}

