/**
 * @file tkl_sleep.c
 * @brief This is tkl_sleep file
 * @version 1.0
 * @date 2021-09-10
 *
 * @copyright Copyright 2021-2023 Tuya Inc. All Rights Reserved.
 *
 */

#include "tkl_sleep.h"
#include "tkl_uart.h"
#include "icu.h"
#include "gpio.h"

extern void uart_printf(const char *fmt, ...);

/***********************************************************************
 ********************* constant ( macro and enum ) *********************
 **********************************************************************/


/***********************************************************************
 ********************* struct ******************************************
 **********************************************************************/


/***********************************************************************
 ********************* variable ****************************************
 **********************************************************************/
volatile BOOL_T bk_system_sleep = FALSE;

/***********************************************************************
 ********************* function ****************************************
 **********************************************************************/
BOOL_T tkl_cpu_get_sleep_state(VOID_T)
{
    return bk_system_sleep;
}

OPERATE_RET tkl_cpu_sleep_callback_register(TUYA_SLEEP_CB_T *sleep_cb)
{
    return OPRT_OK;
}

VOID_T tkl_cpu_allow_sleep(VOID_T)
{
    uart_printf("[tkl_sleep] allow_sleep enter, mode will set MCU_REDUCE_VO_SLEEP\r\n");

#if (ENABLE_LOG != 0)
    // deinit log printf uart
    tkl_uart_deinit(TUYA_UART_NUM_0);
#endif

    bk_system_sleep = TRUE;
    icu_set_sleep_mode(MCU_REDUCE_VO_SLEEP);
    uart_printf("[tkl_sleep] allow_sleep done, bk_system_sleep=TRUE\r\n");
}

VOID_T tkl_cpu_force_wakeup(VOID_T)
{
    bk_system_sleep = FALSE;
    icu_set_sleep_mode(NO_SLEEP);

#if (ENABLE_LOG != 0)
    /* reinit log printf uart */
    TUYA_UART_BASE_CFG_T uart_cfg = {
        .baudrate = 1000000,
        .parity   = TUYA_UART_PARITY_TYPE_NONE,
        .databits = TUYA_UART_DATA_LEN_8BIT,
        .stopbits = TUYA_UART_STOP_LEN_1BIT,
        .flowctrl = TUYA_UART_FLOWCTRL_NONE,
    };

    tkl_uart_init(TUYA_UART_NUM_0, &uart_cfg);
#endif
}

OPERATE_RET tkl_cpu_sleep_mode_set(BOOL_T enable, TUYA_CPU_SLEEP_MODE_E mode)
{
    if (enable) {
        if (mode == TUYA_CPU_DEEP_SLEEP) {
            icu_set_sleep_mode(MCU_DEEP_SLEEP);
        } else if (mode == TUYA_CPU_SLEEP) {
            icu_set_sleep_mode(MCU_REDUCE_VO_SLEEP);
        }

        bk_system_sleep = TRUE;
    } else {
        bk_system_sleep = FALSE;
        icu_set_sleep_mode(NO_SLEEP);
    }

    return OPRT_OK;
}

