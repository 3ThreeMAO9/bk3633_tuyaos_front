/**
 * @file tkl_uart.c
 * @brief This is tkl_uart file
 * @version 1.0
 * @date 2021-09-10
 *
 * @copyright Copyright 2021-2023 Tuya Inc. All Rights Reserved.
 *
 */

#include "board.h"
#include "uart.h"
#include "icu.h"
#include "gpio.h"
#include "tkl_uart.h"
#include "tkl_gpio.h"

/***********************************************************************
 ********************* constant ( macro and enum ) *********************
 **********************************************************************/


/***********************************************************************
 ********************* struct ******************************************
 **********************************************************************/


/***********************************************************************
 ********************* variable ****************************************
 **********************************************************************/
STATIC BOOL_T tkl_uart_is_init = FALSE; //!< used for uart1
STATIC BOOL_T tkl_uart2_is_init = FALSE; //!< used for uart2

STATIC TUYA_UART_IRQ_CB tkl_uart_recv_cb = NULL;
STATIC TUYA_UART_IRQ_CB tkl_uart2_recv_cb = NULL;
STATIC TUYA_UART_IRQ_CB tkl_uart_tx_finish_cb = NULL;
STATIC TUYA_UART_IRQ_CB tkl_uart2_tx_finish_cb = NULL;

STATIC UINT8_T tkl_uart_buff[512];
STATIC UINT16_T tkl_uart_buff_len = 0;

STATIC UINT8_T tkl_uart2_buff[256];
STATIC UINT16_T tkl_uart2_buff_len = 0;

/***********************************************************************
 ********************* function ****************************************
 **********************************************************************/
STATIC BOOL_T uart_baudrate_check(UINT32_T baudrate)
{
    if ((baudrate != 1200) && \
        (baudrate != 2400) && \
        (baudrate != 4800) && \
        (baudrate != 9600) && \
        (baudrate != 14400) && \
        (baudrate != 19200) && \
        (baudrate != 28800) && \
        (baudrate != 31250) && \
        (baudrate != 38400) && \
        (baudrate != 56000) && \
        (baudrate != 57600) && \
        (baudrate != 76800) && \
        (baudrate != 115200) && \
        (baudrate != 230400) && \
        (baudrate != 250000) && \
        (baudrate != 460800) && \
        (baudrate != 921600) && \
        (baudrate != 1000000)) {
        return FALSE;
    }

    return TRUE;
}

STATIC OPERATE_RET uart_port_state_check(TUYA_UART_NUM_E port_id)
{
    if ((port_id != TUYA_UART_NUM_0) && \
        (port_id != TUYA_UART_NUM_1))
        return OPRT_NOT_SUPPORTED;

    if (port_id == TUYA_UART_NUM_0 && (!tkl_uart_is_init)) {
        return OPRT_NOT_SUPPORTED;
    } else if (port_id == TUYA_UART_NUM_1 && (!tkl_uart2_is_init)) {
        return OPRT_NOT_SUPPORTED;
    }

    return OPRT_OK;
}

STATIC VOID_T tkl_uart_rx_handler(UINT8_T *buf, UINT32_T len)
{
    if (!buf || len == 0) {
        return;
    }

    if (tkl_uart_recv_cb != NULL) {
        memcpy(tkl_uart_buff, buf, len);
        tkl_uart_buff_len = len;
        tkl_uart_recv_cb(TUYA_UART_NUM_0);
    }
}

STATIC VOID_T tkl_uart2_rx_handler(UINT8_T *buf, UINT32_T len)
{
    if (!buf || len == 0) {
        return;
    }

    if (tkl_uart2_recv_cb != NULL) {
        memcpy(tkl_uart2_buff, buf, len);
        tkl_uart2_buff_len = len;

        tkl_uart2_recv_cb(TUYA_UART_NUM_1);
    }
}

OPERATE_RET tkl_uart_init(TUYA_UART_NUM_E port_id, TUYA_UART_BASE_CFG_T *cfg)
{
    if ((port_id != TUYA_UART_NUM_0) && \
        (port_id != TUYA_UART_NUM_1)) {
        return OPRT_NOT_SUPPORTED;
    }

    if (cfg == NULL) {
        return OPRT_INVALID_PARM;
    }

    if ((!uart_baudrate_check(cfg->baudrate)) || \
        (cfg->databits != TUYA_UART_DATA_LEN_8BIT) || \
        (cfg->stopbits == TUYA_UART_STOP_LEN_1_5BIT1) || \
        (cfg->flowctrl != TUYA_UART_FLOWCTRL_NONE)) {
        return OPRT_NOT_SUPPORTED;
    }

    if (port_id == TUYA_UART_NUM_0) {
        uart_init(cfg->baudrate);
        tkl_uart_is_init = TRUE;
    } else if (port_id == TUYA_UART_NUM_1) {
        uart2_init(cfg->baudrate);
        tkl_uart2_is_init = TRUE;
    }

    return OPRT_OK;
}

OPERATE_RET tkl_uart_deinit(TUYA_UART_NUM_E port_id)
{
    if (uart_port_state_check(port_id) != OPRT_OK) {
        return OPRT_NOT_SUPPORTED;
    }

    if (port_id == TUYA_UART_NUM_0) {
        tkl_uart_is_init = FALSE;
        uart_cb_clear();

        SET_UART_POWER_DOWN;
        SYS_REG0X10_INT_EN &= ~(0x01 << POS_SYS_REG0X10_INT_EN_UART);

        UART_REG0X0 &= ~(0x3L);
        UART_REG0X5 = 0;

       *((volatile unsigned long *) (BASEADDR_GPIO+4*(0*8+0)))=8;
       *((volatile unsigned long *) (BASEADDR_GPIO+4*(0*8+1)))=8;
    } else if (port_id == TUYA_UART_NUM_1) {
        tkl_uart2_is_init = FALSE;
        uart2_cb_clear();

        SET_UART2_POWER_DOWN;
        SYS_REG0X10_INT_EN &= ~(0x01 << POS_SYS_REG0X10_INT_EN_UART2);

        UART2_REG0X0 &= ~(0x3L);
        UART2_REG0X5 = 0;

        *((volatile unsigned long *) (BASEADDR_GPIO+4*(1*8+6)))=8;
        *((volatile unsigned long *) (BASEADDR_GPIO+4*(1*8+7)))=8;
    }

    return OPRT_OK;
}

INT32_T tkl_uart_write(TUYA_UART_NUM_E port_id, VOID_T *buff, UINT16_T len)
{
    if (uart_port_state_check(port_id) != OPRT_OK) {
        return OPRT_NOT_SUPPORTED;
    }

    if (port_id == TUYA_UART_NUM_0) {
        uart_send(buff, len);
    } else if (port_id == TUYA_UART_NUM_1) {
        uart2_send(buff, len);
    }

    return OPRT_OK;
}

VOID_T tkl_uart_rx_irq_cb_reg(TUYA_UART_NUM_E port_id, TUYA_UART_IRQ_CB rx_cb)
{
    if (uart_port_state_check(port_id) != OPRT_OK) {
        return;
    }

    if (port_id == TUYA_UART_NUM_0) {
        tkl_uart_recv_cb = rx_cb;
        uart_cb_register(tkl_uart_rx_handler);
    } else if (port_id == TUYA_UART_NUM_1) {
        tkl_uart2_recv_cb = rx_cb;
        uart2_cb_register(tkl_uart2_rx_handler);
    }
}

VOID_T tkl_uart_tx_irq_cb_reg(TUYA_UART_NUM_E port_id, TUYA_UART_IRQ_CB tx_cb)
{
    if (uart_port_state_check(port_id) != OPRT_OK) {
        return;
    }

    if (port_id == TUYA_UART_NUM_0) {
        tkl_uart_tx_finish_cb = tx_cb;
    } else if (port_id == TUYA_UART_NUM_1) {
        tkl_uart2_tx_finish_cb = tx_cb;
    }
}

INT32_T tkl_uart_read(TUYA_UART_NUM_E port_id, VOID_T *buff, UINT16_T len)
{
    UINT32_T rx_received_size = 0;

    if (buff == NULL || len == 0) {
        return OPRT_INVALID_PARM;
    } else if (uart_port_state_check(port_id) != OPRT_OK) {
        return OPRT_NOT_SUPPORTED;
    }

    if (port_id == TUYA_UART_NUM_0) {
        rx_received_size = tkl_uart_buff_len;
        memcpy(buff, tkl_uart_buff, tkl_uart_buff_len);
    } else if (port_id == TUYA_UART_NUM_1) {
        rx_received_size = tkl_uart2_buff_len;
        memcpy(buff, tkl_uart2_buff, tkl_uart2_buff_len);
        clear_uart2_buffer();
    }

    return rx_received_size;
}

OPERATE_RET tkl_uart_set_tx_int(TUYA_UART_NUM_E port_id, BOOL_T enable)
{
    return OPRT_NOT_SUPPORTED;
}

OPERATE_RET tkl_uart_set_rx_flowctrl(TUYA_UART_NUM_E port_id, BOOL_T enable)
{
    return OPRT_NOT_SUPPORTED;
}

OPERATE_RET tkl_uart_wait_for_data(TUYA_UART_NUM_E port_id, INT32_T timeout_ms)
{
    return OPRT_NOT_SUPPORTED;
}

OPERATE_RET tkl_uart_ioctl(TUYA_UART_NUM_E port_id, UINT32_T cmd, VOID *arg)
{
    return OPRT_NOT_SUPPORTED;
}

