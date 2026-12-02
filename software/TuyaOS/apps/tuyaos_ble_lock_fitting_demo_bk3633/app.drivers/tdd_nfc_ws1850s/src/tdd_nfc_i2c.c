/**
 * @file tdd_nfc_ws1850s.c
 * @brief This is tdd_nfc_ws1850s file
 * @version 1.0
 * @date 2022-11-28
 *
 * @copyright Copyright 2021-2023 Tuya Inc. All Rights Reserved.
 *
 */

#include "tdd_nfc_ws1850s.h"
#include "tdd_nfc_comm.h"
#include "tkl_i2c.h"
#include "tkl_system.h"
#include "tkl_memory.h"
#include "tal_log.h"

#if (configUSE_I2C_CHANNEL)
/***********************************************************************
 ********************* constant ( macro and enum ) *********************
 **********************************************************************/
#define SPI_BUFSIZE         ( 16 )
#define SPI_DUMMY_DATA      ( 0xFF )
#define NFC_I2C_ADDR        ( 0x28 )

/***********************************************************************
 ********************* struct ******************************************
 **********************************************************************/
typedef struct {
    UINT32_T scl;
    UINT32_T sda;
} TKL_IIC_IO_T;

/***********************************************************************
 ********************* variable ****************************************
 **********************************************************************/
//STATIC UINT8_T spi_tx_buf[SPI_BUFSIZE] = {0};
//STATIC UINT8_T spi_rx_buf[SPI_BUFSIZE] = {0};

STATIC BOOL_T s_nfc_spi_buzy_stu = FALSE;

/***********************************************************************
 ********************* function ****************************************
 **********************************************************************/
UINT8_T tdd_nfc_get_irq_state(VOID_T);

BOOL_T tdd_nfc_get_busy_stu(VOID_T)
{
    return s_nfc_spi_buzy_stu;
}

STATIC VOID_T tdd_nfc_irq_interrupt_handler(VOID_T *args)
{
    if (tdd_nfc_get_lpcd_stu() != 0 && 0 == tdd_nfc_get_irq_state()) {
#if (configSUPORT_SLEEP_MODE)
        extern OPERATE_RET tuya_sleep_wakeup_handler(VOID_T);
        tuya_sleep_wakeup_handler();
#endif
        TDD_NFC_LOGD("tdd nfc irq interrupt handler, %d", tdd_nfc_get_irq_state());
        tdd_nfc_sched_event_send(NFC_CARD_NEAR_IRQ_EVENT);
    }
}

STATIC VOID_T __nfc_irq_config(VOID_T)
{
    TUYA_GPIO_IRQ_T gpio_irq_cfg = {
        .mode = TUYA_GPIO_IRQ_RISE_FALL,
        .cb   = tdd_nfc_irq_interrupt_handler,
        .arg  = NULL,
    };
    TUYA_GPIO_BASE_CFG_T irq_gpio_cfg = {
        .mode = TUYA_GPIO_PULLUP,
        .direct = TUYA_GPIO_INPUT,
        .level = TUYA_GPIO_LEVEL_HIGH,
    };
    tkl_gpio_init(NFC_INT_PIN_ID, &irq_gpio_cfg);
    tkl_gpio_irq_init(NFC_INT_PIN_ID, &gpio_irq_cfg);
    tkl_gpio_irq_enable(NFC_INT_PIN_ID);
}

OPERATE_RET tdd_nfc_set_npd_pin(UINT8_T state)
{
    TUYA_GPIO_LEVEL_E pin_level;

    pin_level = (state == 0)? TUYA_GPIO_LEVEL_LOW: TUYA_GPIO_LEVEL_HIGH;
    tkl_gpio_write(NFC_NPD_PIN_ID, pin_level);

    TDD_NFC_LOGD("nfc set npd pin: %d", pin_level);
    return OPRT_OK;
}

UINT8_T tdd_nfc_get_irq_state(VOID_T)
{
    TUYA_GPIO_LEVEL_E pin_level;

    tkl_gpio_read(NFC_INT_PIN_ID, &pin_level);
    return (UINT8_T) pin_level;
}

OPERATE_RET tdd_nfc_write_byte(UINT8_T reg_addr, UINT8_T data)
{
    UINT8_T i2c_buf[2] = {0};

    i2c_buf[0] = reg_addr;
    i2c_buf[1] = data;

    OPERATE_RET ret = tkl_i2c_master_send(NFC_I2C_CHANNEL, NFC_I2C_ADDR, i2c_buf, 2, FALSE);
    TDD_NFC_LOGD("nfc write byte, addr: 0x%x, dat: 0x%x", reg_addr, data);
    return ret;
}

UINT8_T tdd_nfc_read_byte(UINT8_T reg_addr)
{
    UINT8_T i2c_buf[2] = {0};
    UINT8_T data = 0;
    
    i2c_buf[0] = reg_addr;
    
    OPERATE_RET ret = tkl_i2c_master_receive(NFC_I2C_CHANNEL, NFC_I2C_ADDR, i2c_buf, 2, FALSE);
    
    if(OPRT_OK == ret) {
        data = i2c_buf[1];
    }
    TDD_NFC_LOGD("nfc read byte, addr: 0x%x, dat: 0x%x", reg_addr, data);
    return data;
}

OPERATE_RET tdd_nfc_iic_init(VOID_T)
{
	/* i2c pins config */
    TUYA_IIC_BASE_CFG_T iic_cfg = {
        .role = TUYA_IIC_MODE_MASTER,
        .speed = TUYA_IIC_BUS_SPEED_100K,
        .addr_width = TUYA_IIC_ADDRESS_7BIT,
    };

    TKL_IIC_IO_T iic_pin = {
        .scl = NFC_I2C_SCL_PIN_ID,
        .sda = NFC_I2C_SDA_PIN_ID,
    };
    
    tkl_i2c_ioctl(NFC_I2C_CHANNEL, 0,  &iic_pin);
    tkl_i2c_init(NFC_I2C_CHANNEL, &iic_cfg);
    return OPRT_OK;
}

OPERATE_RET tdd_nfc_iic_deinit(VOID_T)
{
    TUYA_GPIO_BASE_CFG_T iic_gpio_cfg = {
        .mode = TUYA_GPIO_PULLUP,
        .direct = TUYA_GPIO_INPUT,
        .level = TUYA_GPIO_LEVEL_HIGH,
    };

    tkl_i2c_deinit(NFC_I2C_CHANNEL);

    tkl_gpio_init(NFC_I2C_SCL_PIN_ID, &iic_gpio_cfg);
    tkl_gpio_init(NFC_I2C_SDA_PIN_ID, &iic_gpio_cfg);
    return OPRT_OK;
}

OPERATE_RET tdd_nfc_drv_init(VOID_T)
{
    INT32_T ret = OPRT_OK;
    /* Config reset pin */
    TUYA_GPIO_BASE_CFG_T gpio_cfg = {
        .mode = TUYA_GPIO_PUSH_PULL,
        .direct = TUYA_GPIO_OUTPUT,
        .level = TUYA_GPIO_LEVEL_HIGH,
    };

    tkl_gpio_init(NFC_NPD_PIN_ID, &gpio_cfg);
    tdd_nfc_iic_init();
    
    /* hardware reset */
    tkl_gpio_write(NFC_NPD_PIN_ID, TUYA_GPIO_LEVEL_LOW);
    tkl_system_delay(10);
    tkl_gpio_write(NFC_NPD_PIN_ID, TUYA_GPIO_LEVEL_HIGH);
    tkl_system_delay(80);

    __nfc_irq_config();

    /* read chip version */
    UINT8_T chip_id = tdd_nfc_read_byte(0x37);
    TDD_NFC_LOGI("nfc chip id = [0x%02X]", chip_id);

    if (chip_id != NFC_CHIP_ID)
        ret = OPRT_NOT_FOUND;

    return ret;
}
#endif
