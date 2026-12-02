/**
 * @file tkl_spi.c
 * @brief This is tkl_spi file
 * @version 1.0
 * @date 2021-09-10
 *
 * @copyright Copyright 2021-2023 Tuya Inc. All Rights Reserved.
 *
 */

#include "board.h"
#include "gpio.h"
#include "spi.h"
#include "icu.h"
#include "tkl_spi.h"
#include "tkl_memory.h"

/***********************************************************************
 ********************* constant ( macro and enum ) *********************
 **********************************************************************/
#define TKL_SPI_SUPPORT_MIN_FRQ     ( 126000 )   //!< (32MHz / 0xFF) =126KHz
#define TKL_SPI_SUPPORT_MAX_FRQ     ( 32000000 ) //!< 32MHz

/***********************************************************************
 ********************* struct ******************************************
 **********************************************************************/


/***********************************************************************
 ********************* variable ****************************************
 **********************************************************************/


/***********************************************************************
 ********************* function ****************************************
 **********************************************************************/
STATIC BOOL_T tkl_spi_port_check(TUYA_SPI_NUM_E port)
{
    return (port != TUYA_SPI_NUM_0) ? FALSE : TRUE;
}

STATIC OPERATE_RET tkl_spi_mode_transform(TUYA_SPI_MODE_E mode, UINT32_T *cpol, UINT32_T *cpha)
{
    if (mode > TUYA_SPI_MODE3 || \
        cpol == NULL || \
        cpol == NULL) {
        return OPRT_INVALID_PARM;
    }

    switch (mode) {
        case TUYA_SPI_MODE0: // CPOL = 0, CPHA = 0
            *cpol = 0; *cpha = 0;
            break;

        case TUYA_SPI_MODE1: // CPOL = 0, CPHA = 1
            *cpol = 0; *cpha = 1;
            break;

        case TUYA_SPI_MODE2: // CPOL = 1, CPHA = 0
            *cpol = 1; *cpha = 0;
            break;

        case TUYA_SPI_MODE3: // CPOL = 1, CPHA = 1
            *cpol = 1; *cpha = 1;
            break;
    }

    return OPRT_OK;
}

OPERATE_RET tkl_spi_init(TUYA_SPI_NUM_E port, CONST TUYA_SPI_BASE_CFG_T *cfg)
{
    UINT8_T role;
    spi_cfg_param_t spi_cfg_param;

    if (!tkl_spi_port_check(port)) {
        return OPRT_NOT_SUPPORTED;
    }

    if (cfg == NULL || \
        cfg->freq_hz < TKL_SPI_SUPPORT_MIN_FRQ ||
        cfg->freq_hz > TKL_SPI_SUPPORT_MAX_FRQ) {
        return OPRT_INVALID_PARM;
    }

    //!< Digital PLL clock = 64 MHz
    //!< SPI CLK = PLL clk/(freq_div*2) = 64MHZ/(freq_div*2) == 32MHz/freq_div (freq_div is 8bits)
    //!< freq_div-4  = 64/(4*2)  = 8MHz
    //!< freq_div-8  = 64/(8*2)  = 4MHz
    //!< freq_div-16 = 64/(16*2) = 2MHz
    //!< freq_div-32 = 64/(32*2) = 1MHz
    UINT32_T freq_div = 32000000 / cfg->freq_hz;
    spi_cfg_param.freq_div = freq_div;

    if (tkl_spi_mode_transform(cfg->mode, &spi_cfg_param.cpol, &spi_cfg_param.cpha) != OPRT_OK) {
        return OPRT_INVALID_PARM;
    }

    if ((cfg->role != TUYA_SPI_ROLE_MASTER) && (cfg->role != TUYA_SPI_ROLE_SLAVE)) {
        //!< @notice unsupport, set to default role as spi master
        role = (TUYA_SPI_ROLE_E)TUYA_SPI_ROLE_MASTER;
    } else {
        role = cfg->role;
    }

    spi_cfg_param.role = (role == TUYA_SPI_ROLE_MASTER) ? 0 : 1;
    spi_cfg_param.databits = (cfg->databits == TUYA_SPI_DATA_BIT8) ? 0 : 1;
    spi_cfg_param.bitorder = (cfg->bitorder == TUYA_SPI_ORDER_MSB2LSB) ? 0 : 1;

    // TY_PRINTF("spi_init_with_param=%d-%d-%d-%d-%d-%d", \
    //             spi_cfg_param.role, spi_cfg_param.cpol, spi_cfg_param.cpha,
    //             spi_cfg_param.databits, spi_cfg_param.bitorder, spi_cfg_param.freq_div);

    //!< @notice switch clock to 32MHz
    //mcu_clk_switch(MCU_CLK_32M);

    // SCK-P04, MOSI-P05, MISO-P06, NSS-P07
    spi_init_with_param(&spi_cfg_param);
    //TY_PRINTF("%s, role=[%d] mode=[%d] freq=[%d] databits=[%d]", __func__, cfg->role, cfg->mode, cfg->freq_hz, cfg->databits);

    return OPRT_OK;
}

OPERATE_RET tkl_spi_deinit(TUYA_SPI_NUM_E port)
{
    if (!tkl_spi_port_check(port)) {
        return OPRT_NOT_SUPPORTED;
    }

    spi_deinit(0, 8, 0);

    //!< @notice switch clock to default 16MHz
    //mcu_clk_switch(MCU_CLK_16M);

    return OPRT_OK;
}

OPERATE_RET tkl_spi_send(TUYA_SPI_NUM_E port, VOID_T *data, UINT16_T size)
{
    return OPRT_NOT_SUPPORTED;
}

OPERATE_RET tkl_spi_recv(TUYA_SPI_NUM_E port, VOID_T *data, UINT16_T size)
{
    return OPRT_NOT_SUPPORTED;
}

OPERATE_RET tkl_spi_transfer(TUYA_SPI_NUM_E port, VOID_T* send_buf, VOID_T* receive_buf, UINT32_T length)
{
    OPERATE_RET ret = OPRT_OK;

    if (!tkl_spi_port_check(port)) {
        return OPRT_NOT_SUPPORTED;
    }

    if ((send_buf == NULL && receive_buf == NULL) || (length == 0)) {
        return OPRT_INVALID_PARM;
    }

    //!< @notice the transfer length has a 64-byte size limit in the driver.
    spi_write_read(send_buf, length, receive_buf, length);

    return ret;
}

OPERATE_RET tkl_spi_transfer_with_length(TUYA_SPI_NUM_E port, VOID_T* send_buf, UINT32_T send_len, VOID_T* receive_buf, UINT32_T receive_len)
{
    OPERATE_RET ret = OPRT_OK;

    if (!tkl_spi_port_check(port)) {
        return OPRT_NOT_SUPPORTED;
    }

    if (send_buf == NULL || send_len == 0) {
        return OPRT_INVALID_PARM;
    }

    if (receive_buf == NULL || receive_len == 0) {
        return OPRT_INVALID_PARM;
    }

    //!< @notice the transfer length has a 64-byte size limit in the driver.
    spi_write_read(send_buf, send_len, receive_buf, receive_len);

    return ret;
}

OPERATE_RET tkl_spi_abort_transfer(TUYA_SPI_NUM_E port)
{
    return OPRT_NOT_SUPPORTED;
}

OPERATE_RET tkl_spi_get_status(TUYA_SPI_NUM_E port, TUYA_SPI_STATUS_T *status)
{
    return OPRT_NOT_SUPPORTED;
}

OPERATE_RET tkl_spi_irq_init(TUYA_SPI_NUM_E port, TUYA_SPI_IRQ_CB cb)
{
    return OPRT_NOT_SUPPORTED;
}

OPERATE_RET tkl_spi_irq_enable(TUYA_SPI_NUM_E port)
{
    return OPRT_NOT_SUPPORTED;
}

OPERATE_RET tkl_spi_irq_disable(TUYA_SPI_NUM_E port)
{
    return OPRT_NOT_SUPPORTED;
}

