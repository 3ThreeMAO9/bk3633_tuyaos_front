/**
 * @file tkl_i2c.c
 * @brief This is tkl_i2c file
 * @version 1.0
 * @date 2021-09-10
 *
 * @copyright Copyright 2021-2023 Tuya Inc. All Rights Reserved.
 *
 */

#include "board.h"
#include "tkl_i2c.h"
#include "i2c.h"
#include "icu.h"
#include "gpio.h"

/***********************************************************************
 ********************* constant ( macro and enum ) *********************
 **********************************************************************/
#define SLAVE_ADDRE     ( 0x3C )

/***********************************************************************
 ********************* struct ******************************************
 **********************************************************************/


/***********************************************************************
 ********************* variable ****************************************
 **********************************************************************/


/***********************************************************************
 ********************* function ****************************************
 **********************************************************************/
STATIC OPERATE_RET tkl_i2c_port_state_check(TUYA_I2C_NUM_E port)
{
    if (port != TUYA_I2C_NUM_0)
        return OPRT_NOT_SUPPORTED;

    return OPRT_OK;
}

OPERATE_RET tkl_i2c_init(TUYA_I2C_NUM_E port, CONST TUYA_IIC_BASE_CFG_T *cfg)
{
    OPERATE_RET ret = OPRT_OK;

    if (tkl_i2c_port_state_check(port) != OPRT_OK) {
        return OPRT_NOT_SUPPORTED;
    }

    if (cfg == NULL) {
        return OPRT_INVALID_PARM;
    }

    if ((cfg->role != TUYA_IIC_MODE_MASTER) || \
        (cfg->addr_width != TUYA_IIC_ADDRESS_7BIT)) {
        return OPRT_NOT_SUPPORTED;
    }

    i2c_init(SLAVE_ADDRE, 0);

    return ret;
}

OPERATE_RET tkl_i2c_deinit(TUYA_I2C_NUM_E port)
{
    if (tkl_i2c_port_state_check(port) != OPRT_OK) {
        return OPRT_NOT_SUPPORTED;
    }

    // config GPIO P0.2, P0.3 peripheral function for gpio
    // if there are pull-up resistors on the external power supply, pulling up will not cause leakage current.
    gpio_config(0x02, OUTPUT, PULL_NONE);
    gpio_config(0x03, OUTPUT, PULL_NONE);

    gpio_set(0x02, 1);
    gpio_set(0x03, 1);

    REG_APB4_I2C_CN = 0;
    SET_I2C_POWER_DOWN;

    return OPRT_OK;
}

OPERATE_RET tkl_i2c_irq_init(TUYA_I2C_NUM_E port, TUYA_I2C_IRQ_CB cb)
{
    return OPRT_NOT_SUPPORTED;
}

OPERATE_RET tkl_i2c_irq_enable(TUYA_I2C_NUM_E port)
{
    return OPRT_NOT_SUPPORTED;
}

OPERATE_RET tkl_i2c_irq_disable(TUYA_I2C_NUM_E port)
{
    return OPRT_NOT_SUPPORTED;
}

OPERATE_RET tkl_i2c_master_send(TUYA_I2C_NUM_E port, UINT16_T dev_addr, CONST VOID_T *data, UINT32_T size, BOOL_T xfer_pending)
{
    if (tkl_i2c_port_state_check(port) != OPRT_OK) {
        return OPRT_NOT_SUPPORTED;
    }

    if (data == NULL || size == 0) {
        return OPRT_INVALID_PARM;
    }

    STATUS ret = i2c_write((UINT8_T)dev_addr, ((UINT8_T *)data)[0], &((UINT8_T *)data)[1], size-1);
    return (ret == OK) ? OPRT_OK : OPRT_COM_ERROR;
}

OPERATE_RET tkl_i2c_master_receive(TUYA_I2C_NUM_E port, UINT16_T dev_addr, VOID *data, UINT32_T size, BOOL_T xfer_pending)
{
    if (tkl_i2c_port_state_check(port) != OPRT_OK) {
        return OPRT_NOT_SUPPORTED;
    }

    if (data == NULL || size == 0) {
        return OPRT_INVALID_PARM;
    }

    STATUS ret = i2c_read((UINT8_T)dev_addr, ((UINT8_T *)data)[0], &((UINT8_T *)data)[1], size-1);
    return (ret == OK) ? OPRT_OK : OPRT_COM_ERROR;
}

OPERATE_RET tkl_i2c_set_slave_addr(TUYA_I2C_NUM_E port, UINT16_T dev_addr)
{
    return OPRT_NOT_SUPPORTED;
}

OPERATE_RET tkl_i2c_slave_send(TUYA_I2C_NUM_E port, CONST VOID *data, UINT32_T size)
{
    return OPRT_NOT_SUPPORTED;
}

OPERATE_RET tkl_i2c_slave_receive(TUYA_I2C_NUM_E port, VOID *data, UINT32_T size)
{
    return OPRT_NOT_SUPPORTED;
}

OPERATE_RET tkl_i2c_get_status(TUYA_I2C_NUM_E port, TUYA_IIC_STATUS_T *status)
{
    return OPRT_NOT_SUPPORTED;
}

OPERATE_RET tkl_i2c_reset(TUYA_I2C_NUM_E port)
{
    return OPRT_NOT_SUPPORTED;
}

OPERATE_RET tkl_i2c_ioctl(TUYA_I2C_NUM_E port, UINT32_T cmd, VOID *args)
{
    return OPRT_NOT_SUPPORTED;
}

