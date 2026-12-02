/**
 * @file tkl_system.c
 * @brief This is tkl_system file
 * @version 1.0
 * @date 2021-09-10
 *
 * @copyright Copyright 2021-2023 Tuya Inc. All Rights Reserved.
 *
 */

#include "board.h"
#include "uart.h"
#include "app_task.h"
#include "ke_timer.h"
#include "rf.h"
#include "ll.h"
#include "rwip.h"
#include "co_math.h"
#include "tkl_uart.h"
#include "tkl_system.h"
#include "tkl_memory.h"
#include "tal_sw_timer.h"

/***********************************************************************
 ********************* constant ( macro and enum ) *********************
 **********************************************************************/
#define TKL_SW_TIMER_LOG_ENBALE     ( 0 )

#if ( TKL_SW_TIMER_LOG_ENBALE != 0)
#define TKL_SW_TIMER_PRINTF(...)    TY_PRINTF( __VA_ARGS__)
#else
#define TKL_SW_TIMER_PRINTF(...)
#endif

//!< Timer
#define TKL_SW_TIMER_MAX_NUM        ( BOARD_TIMER_MAX_NUM )

#define NUMBER_OF_PINS              ( 5 )

/***********************************************************************
 ********************* struct ******************************************
 **********************************************************************/
typedef struct {
    UINT32_T        count;
    UINT32_T        delay;
} bk_timer_t;

typedef struct {
    UINT8_T         is_occupy;
    UINT32_T        count;
    UINT32_T        ms;
    TAL_TIMER_CB    handler;
    VOID_T          *arg;
    ke_msg_id_t     timer_id;
} tkl_sw_timer_item_t;

/***********************************************************************
 ********************* variable ****************************************
 **********************************************************************/
extern TUYA_WAKEUP_SOURCE_BASE_CFG_T *g_wakeup_cfg;

STATIC bk_timer_t bk_timer[BK_TIMERX_MAX-BK_TIMER0] = {0};
STATIC tkl_sw_timer_item_t tkl_sw_timer_pool[TKL_SW_TIMER_MAX_NUM];

/***********************************************************************
 ********************* function ****************************************
 **********************************************************************/
// TKL
extern OPERATE_RET tal_init_first(VOID_T);
extern OPERATE_RET tal_init_second(VOID_T);
extern OPERATE_RET tal_init_third(VOID_T);
extern OPERATE_RET tal_init_last(VOID_T);
extern OPERATE_RET tal_main_loop(VOID_T);

UINT32_T tkl_system_enter_critical(VOID_T)
{
    UINT8_T irq_mask = 0;
    UINT32_T fiq_tmp, irq_tmp;

    fiq_tmp = __disable_fiq();
    irq_tmp = __disable_irq();

    if (fiq_tmp) {
        irq_mask |= 0x01;
    }

    if (irq_tmp) {
        irq_mask |= 0x02;
    }

    return irq_mask;
}

VOID_T tkl_system_exit_critical(UINT32_T irq_mask)
{
    if (!(irq_mask & 0x01)) {
        __enable_fiq();
    }

    if (!(irq_mask & 0x02)) {
        __enable_irq();
    }
}

VOID_T tkl_system_reset(VOID_T)
{
    platform_reset(0);
}

SYS_TICK_T tkl_system_get_tick_count(VOID_T)
{
    return 0;
}

SYS_TIME_T tkl_system_get_millisecond(VOID_T)
{
    rwip_time_t curr_time;
    curr_time = rwip_time_get();

    return curr_time.hs*1000/3200;
}

INT32_T tkl_system_get_random(UINT32_T range)
{
    return co_rand_word();
}

TUYA_RESET_REASON_E tkl_system_get_reset_reason(CHAR_T** describe)
{
    return TUYA_RESET_REASON_UNKNOWN;
}

VOID_T tkl_system_sleep(UINT32_T num_ms)
{
    Delay_ms(num_ms);
}

VOID_T tkl_system_delay(UINT32_T num_ms)
{
    Delay_ms(num_ms);
}

VOID_T tkl_system_log_output(CONST UINT8_T *buf, UINT32_T size)
{
#if (ENABLE_LOG != 0)
    //uart2_send((UINT8_T *)buf, size);

    // uart2_send function internally uses a loop indefinitely.
    // when entering low power mode will close the uart, then call this function may crash.
    tkl_uart_write(TUYA_UART_NUM_0, (UINT8_T *)buf, size);
#endif
}

OPERATE_RET tkl_init_first(VOID_T)
{
    return tal_init_first();
}

OPERATE_RET tkl_init_second(VOID_T)
{
    g_wakeup_cfg = tkl_system_malloc(NUMBER_OF_PINS*SIZEOF(TUYA_WAKEUP_SOURCE_BASE_CFG_T));
    if (g_wakeup_cfg) {
        for (UINT32_T idx=0; idx<NUMBER_OF_PINS; idx++) {
            g_wakeup_cfg[idx].source = 0xFF;
        }
    }

    return tal_init_second();
}

OPERATE_RET tkl_init_third(VOID_T)
{
    return tal_init_third();
}

OPERATE_RET tkl_init_last(VOID_T)
{
    return tal_init_last();
}

OPERATE_RET tkl_main_loop(VOID_T)
{
    return tal_main_loop();
}

STATIC VOID_T tal_sw_timer_timeout_handler(UINT32_T timer_id)
{
    for (INT32_T idx=0; idx<TKL_SW_TIMER_MAX_NUM; idx++) {
        if (timer_id == tkl_sw_timer_pool[idx].timer_id) {
            if (tkl_sw_timer_pool[idx].handler != NULL) {
                tkl_sw_timer_pool[idx].handler(&tkl_sw_timer_pool[idx], tkl_sw_timer_pool[idx].arg);
            }
            break;
        }
    }
}

STATIC VOID_T bk_timer_continue(ke_msg_id_t CONST timer_id)
{
    if ((timer_id < BK_TIMER0) || (timer_id >= BK_TIMERX_MAX)) {
        return;
    }

    UINT32_T idx = timer_id-BK_TIMER0;

    //!< cycle
    if ((bk_timer[idx].count != BK_TIMER_COUNT_ENDLESS) && (bk_timer[idx].count > 0)) {
        bk_timer[idx].count--;
    }

    if (bk_timer[idx].count > 0) {
        ke_timer_set(timer_id, TASK_APP, bk_timer[idx].delay);
    }
}

VOID_T bk_timer_handler(ke_msg_id_t timer_id)
{
    if ((timer_id >= BK_TIMER0) && (timer_id < BK_TIMER100)) {
        // BK_TIMER0 ~ BK_TIMER99, used for common sw timer
        TKL_SW_TIMER_PRINTF("%s, timer=[BK_TIMER%d]", __func__, (timer_id-BK_TIMER0));
        tal_sw_timer_timeout_handler(timer_id);
    } else if (timer_id == BK_TIMER100) {
        // BK_TIMER100, used for rtc second ticks
        extern OPERATE_RET tkl_rtc_tick_handler(VOID_T);
        tkl_rtc_tick_handler();
    } else if (timer_id == BK_TIMER101) {

    } else if (timer_id == BK_TIMER102) {

    } else if (timer_id == BK_TIMER103) {

    } else if (timer_id == BK_TIMER104) {

    } else {

    }

    bk_timer_continue(timer_id);
}

VOID_T bk_timer_start(ke_msg_id_t CONST timer_id, UINT32_T ms, UINT32_T count)
{
    if ((timer_id < BK_TIMER0) || (timer_id >= BK_TIMERX_MAX)) {
        return;
    }

    UINT32_T idx = (timer_id - BK_TIMER0);
    bk_timer[idx].delay = ms/10;
    bk_timer[idx].count = count;
    ke_timer_set(timer_id, TASK_APP, bk_timer[idx].delay);
}

VOID_T bk_timer_stop(ke_msg_id_t CONST timer_id)
{
    if ((timer_id < BK_TIMER0) || (timer_id >= BK_TIMERX_MAX)) {
        return;
    }

    UINT32_T idx = (timer_id - BK_TIMER0);
    bk_timer[idx].count = 0;
    bk_timer[idx].delay = 0;
    ke_timer_clear(timer_id, TASK_APP);
}

OPERATE_RET tal_sw_timer_init(VOID_T)
{
    // init tkl_sw_timer_pool
    for (INT32_T i=0; i<TKL_SW_TIMER_MAX_NUM; i++) {
        memset(&tkl_sw_timer_pool[i], 0, SIZEOF(tkl_sw_timer_item_t));
        tkl_sw_timer_pool[i].timer_id = BK_TIMER0 + i;
    }

    return OPRT_OK;
}

OPERATE_RET tal_sw_timer_create(TAL_TIMER_CB func, VOID_T *arg, TIMER_ID *timer_id)
{
    for (INT32_T idx=0; idx<TKL_SW_TIMER_MAX_NUM; idx++) {
        if (tkl_sw_timer_pool[idx].is_occupy == 0) {
            tkl_sw_timer_pool[idx].is_occupy    = 1;
            tkl_sw_timer_pool[idx].count        = 0;
            tkl_sw_timer_pool[idx].ms           = 0;
            tkl_sw_timer_pool[idx].handler      = func;
            tkl_sw_timer_pool[idx].arg          = arg;

            *timer_id = &tkl_sw_timer_pool[idx];
            TKL_SW_TIMER_PRINTF("%s, idx=[%d]", __func__, idx);
            return OPRT_OK;
        }
    }

    return OPRT_EXCEED_UPPER_LIMIT;
}

OPERATE_RET tal_sw_timer_delete(TIMER_ID timer_id)
{
    tkl_sw_timer_item_t *timer_item = timer_id;
    for (INT32_T idx=0; idx<TKL_SW_TIMER_MAX_NUM; idx++) {
        if (timer_item == &tkl_sw_timer_pool[idx]) {
            tkl_sw_timer_pool[idx].is_occupy = 0;

            bk_timer_stop(timer_item->timer_id);
            TKL_SW_TIMER_PRINTF("%s, idx=[%d]", __func__, idx);
            return OPRT_OK;
        }
    }

    return OPRT_NOT_FOUND;
}

OPERATE_RET tal_sw_timer_start(TIMER_ID timer_id, TIME_MS time_ms, TIMER_TYPE timer_type)
{
    if ((time_ms == 0) || \
        ((timer_type != TAL_TIMER_ONCE) && (timer_type != TAL_TIMER_CYCLE))) {
        return OPRT_INVALID_PARM;
    }

    tkl_sw_timer_item_t *timer_item = timer_id;
    for (INT32_T idx=0; idx<TKL_SW_TIMER_MAX_NUM; idx++) {
        if (timer_item == &tkl_sw_timer_pool[idx]) {
            UINT32_T count = (timer_type == TAL_TIMER_ONCE) ? 1 : BK_TIMER_COUNT_ENDLESS;
            bk_timer_start(timer_item->timer_id, time_ms, count);
            TKL_SW_TIMER_PRINTF("%s, idx=[%d] mode=[%d] time_ms=[%d]", __func__, idx, timer_type, time_ms);

            return OPRT_OK;
        }
    }

    return OPRT_NOT_FOUND;
}

OPERATE_RET tal_sw_timer_stop(TIMER_ID timer_id)
{
    tkl_sw_timer_item_t *timer_item = timer_id;
    for (INT32_T idx=0; idx<TKL_SW_TIMER_MAX_NUM; idx++) {
        if (timer_item == &tkl_sw_timer_pool[idx]) {
            bk_timer_stop(timer_item->timer_id);
            TKL_SW_TIMER_PRINTF("%s, idx=[%d]", __func__, idx);
            return OPRT_OK;
        }
    }

    return OPRT_NOT_FOUND;
}

BOOL_T tal_sw_timer_is_running(TIMER_ID timer_id)
{
    return OPRT_NOT_SUPPORTED;
}

OPERATE_RET tal_sw_timer_trigger(TIMER_ID timer_id)
{
    return tal_sw_timer_start(timer_id, 0, TAL_TIMER_ONCE);
}

OPERATE_RET tal_sw_timer_release(VOID_T)
{
    return OPRT_NOT_SUPPORTED;
}

INT32_T tal_sw_timer_get_num(VOID_T)
{
    return OPRT_NOT_SUPPORTED;
}

