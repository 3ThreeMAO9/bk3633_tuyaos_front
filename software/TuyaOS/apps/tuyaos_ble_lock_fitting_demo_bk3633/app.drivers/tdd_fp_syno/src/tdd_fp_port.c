/**
 * @file tdd_fp_port.c
 * @brief This is tdd_fp_port file
 * @version 1.0
 * @date 2022-11-28
 *
 * @copyright Copyright 2021-2023 Tuya Inc. All Rights Reserved.
 *
 */

#include "tdd_fp_port.h"
#include "tkl_gpio.h"
#include "tal_uart.h"
#include "tal_log.h"
#include "tal_system.h"
#include "tkl_uart.h"

/***********************************************************************
 ********************* constant ( macro and enum ) *********************
 **********************************************************************/
#define TDD_FP_LOGI(...)                    TAL_PR_INFO(__VA_ARGS__)
#define TDD_FP_LOGE(...)                    TAL_PR_ERR(__VA_ARGS__)

#if (TDD_FP_LOG_ENABLE)
#define TDD_FP_LOGD(...)                    TAL_PR_DEBUG(__VA_ARGS__)
#define TDD_FP_HEXDUMP_LOGD(...)            TAL_PR_HEXDUMP_DEBUG(__VA_ARGS__)
#else
#define TDD_FP_LOGD(...)
#define TDD_FP_HEXDUMP_LOGD(...)
#endif

/***********************************************************************
 ********************* struct ******************************************
 **********************************************************************/
typedef struct {
    UINT32_T tx;
    UINT32_T rx;
} TKL_UART_IO_T;

/***********************************************************************
 ********************* variable ****************************************
 **********************************************************************/
STATIC BOOL_T fp_uart_is_init = FALSE;

/***********************************************************************
 ********************* function ****************************************
 **********************************************************************/
UINT32_T tdd_fp_get_irq_pin_stu(VOID_T);

STATIC VOID_T tdd_fp_irq_interrupt_handler(VOID_T *args)
{
    UINT32_T pin_level = tdd_fp_get_irq_pin_stu();

    extern OPERATE_RET tdd_fp_press_event_handle(UINT32_T int_pin_level);
    tdd_fp_press_event_handle(pin_level);
}

STATIC VOID_T fp_uart_irq_rx_cb(TUYA_UART_NUM_E port_id, VOID_T *buff, UINT16_T len)
{
    extern OPERATE_RET tdd_fp_uart_input_data_handler(UINT8_T *data, UINT16_T len);
    tdd_fp_uart_input_data_handler(buff, len);
}

STATIC VOID_T __fp_irq_config(VOID_T)
{
    TUYA_GPIO_IRQ_T gpio_irq_cfg = {
        .mode = TUYA_GPIO_IRQ_RISE_FALL,
        .cb   = tdd_fp_irq_interrupt_handler,
        .arg  = NULL,
    };

    TUYA_GPIO_BASE_CFG_T irq_gpio_cfg = {
        .mode = TUYA_GPIO_PULLDOWN,//TUYA_GPIO_FLOATING,
        .direct = TUYA_GPIO_INPUT,
        .level = TUYA_GPIO_LEVEL_HIGH,
    };

    tkl_gpio_init(FP_INT_PIN_ID, &irq_gpio_cfg);
    tkl_gpio_irq_init(FP_INT_PIN_ID, &gpio_irq_cfg);
    tkl_gpio_irq_enable(FP_INT_PIN_ID);
}

OPERATE_RET tdd_fp_pwr_supply_on(VOID_T)
{
    tkl_gpio_write(FP_PWR_PIN_ID, TUYA_GPIO_LEVEL_LOW);
    //!< Some fingerprint modules power on need delay awhile to stabilize.
    tal_system_delay(10);

    TDD_FP_LOGD("fp power on");
    return OPRT_OK;
}

OPERATE_RET tdd_fp_pwr_supply_off(VOID_T)
{
    tkl_gpio_write(FP_PWR_PIN_ID, TUYA_GPIO_LEVEL_HIGH);
    TDD_FP_LOGD("fp power off");
    return OPRT_OK;
}

OPERATE_RET tdd_fp_uart_open(UINT32_T baud_rate)
{
    TAL_UART_CFG_T tal_uart_cfg = {
        .rx_buffer_size = 128,   //chip uart fifo size
        .open_mode = O_BLOCK,
        {
            .baudrate = baud_rate,
            .parity   = TUYA_UART_PARITY_TYPE_NONE,//TUYA_UART_PARITY_TYPE_ODD,
            .databits = TUYA_UART_DATA_LEN_8BIT,
            .stopbits = TUYA_UART_STOP_LEN_1BIT,
            .flowctrl = TUYA_UART_FLOWCTRL_NONE,
        }
    };

    // // remap uart pins
    // tal_uart_deinit(FP_UART_CHANNEL);

    TKL_UART_IO_T uart_io = {FP_UART_TX_PIN_ID, FP_UART_RX_PIN_ID};
    tkl_uart_ioctl(FP_UART_CHANNEL, 0, &uart_io);

    // init uart and rx irq callback
    OPERATE_RET ret = tal_uart_init(FP_UART_CHANNEL, &tal_uart_cfg);
    tal_uart_rx_reg_irq_cb(FP_UART_CHANNEL, fp_uart_irq_rx_cb);

    fp_uart_is_init = TRUE;
    TDD_FP_LOGD("fp uart open, baud=%d", baud_rate);
    return OPRT_OK;
}

OPERATE_RET tdd_fp_uart_close(VOID_T)
{
    tal_uart_deinit(FP_UART_CHANNEL);

    fp_uart_is_init = FALSE;
    TDD_FP_LOGD("fp uart close");
    return OPRT_OK;
}

OPERATE_RET tdd_fp_uart_send(UINT8_T *data, UINT16_T size)
{
    if (fp_uart_is_init) {
        TDD_FP_HEXDUMP_LOGD("fp uart send", data, size); //if uart blocked, close this log
        tal_uart_write(FP_UART_CHANNEL, data, size);
    }
    return OPRT_OK;
}

BOOL_T tdd_fp_get_uart_stu(VOID_T)
{
    return fp_uart_is_init;
}

UINT32_T tdd_fp_get_irq_pin_stu(VOID_T)
{
    TUYA_GPIO_LEVEL_E io_level;

    tkl_gpio_read(FP_INT_PIN_ID, &io_level);

    return io_level;
}

OPERATE_RET tdd_fp_port_init(VOID_T)
{
    TKL_UART_IO_T uart_io = {
        .tx = FP_UART_TX_PIN_ID,
        .rx = FP_UART_RX_PIN_ID,
    };

    tkl_uart_ioctl(FP_UART_CHANNEL, 0, &uart_io);

    /* power pin config */
    TUYA_GPIO_BASE_CFG_T gpio_cfg = {
        .mode = TUYA_GPIO_PUSH_PULL,
        .direct = TUYA_GPIO_OUTPUT,
        .level = TUYA_GPIO_LEVEL_HIGH,
    };
    tkl_gpio_init(FP_PWR_PIN_ID, &gpio_cfg);
    tkl_gpio_write(FP_PWR_PIN_ID, TUYA_GPIO_LEVEL_HIGH);

    /* irq config */
    __fp_irq_config();

    TDD_FP_LOGI("fp port init");
    return OPRT_OK;
}

