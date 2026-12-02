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
#include "tkl_spi.h"
#include "tkl_system.h"
#include "tkl_memory.h"
#include "tal_log.h"

#if (configUSE_SPI_CHANNEL)
/***********************************************************************
 ********************* constant ( macro and enum ) *********************
 **********************************************************************/
#define SPI_BUFSIZE         ( 16 )
#define SPI_DUMMY_DATA        ( 0xFF )

/***********************************************************************
 ********************* struct ******************************************
 **********************************************************************/
typedef struct {
    UINT32_T cs;
    UINT32_T clk;
    UINT32_T sdi;
    UINT32_T sdo;
} TKL_SPI_IO_T;

/***********************************************************************
 ********************* variable ****************************************
 **********************************************************************/
STATIC UINT8_T spi_tx_buf[SPI_BUFSIZE] = {0};
STATIC UINT8_T spi_rx_buf[SPI_BUFSIZE] = {0};

STATIC BOOL_T s_nfc_spi_buzy_stu = FALSE;

/***********************************************************************
 ********************* function ****************************************
 **********************************************************************/
UINT8_T tdd_nfc_get_irq_state(VOID_T);
TUYA_WEAK_ATTRIBUTE OPERATE_RET tkl_spi_ioctl(TUYA_SPI_NUM_E port, UINT32_T cmd,  VOID *args)
{
    return OPRT_OK;
}

STATIC VOID_T ssp_transfer(UINT8_T CONST * p_tx_buffer, uint16_t tx_buffer_length, UINT8_T * p_rx_buffer, uint16_t rx_buffer_length)
{
    if (tx_buffer_length != rx_buffer_length) {
        TDD_NFC_LOGE("spi param err: tx len != rx_len");
        return;
    }

    tkl_spi_transfer(NFC_SPI_CHANNEL, (VOID_T*)p_tx_buffer, p_rx_buffer, tx_buffer_length);
}

STATIC VOID_T nfc_spi_open(VOID_T)
{
    s_nfc_spi_buzy_stu = TRUE;

    /* spi pins config */
    TUYA_SPI_BASE_CFG_T spi_cfg = {
        .mode = TUYA_SPI_MODE0,
        .type = TUYA_SPI_SOFT_TYPE,
        .databits = TUYA_SPI_DATA_BIT8,
        .freq_hz = 1000000
    };

    TKL_SPI_IO_T spi_pin = {
        .cs = NFC_SPI_CS_PIN_ID,
        .clk = NFC_SPI_CLK_PIN_ID,
        .sdi = NFC_SPI_MOSI_PIN_ID,
        .sdo = NFC_SPI_MISO_PIN_ID,
    };

    tkl_spi_ioctl(NFC_SPI_CHANNEL, 0,  &spi_pin);
    tkl_spi_init(NFC_SPI_CHANNEL, &spi_cfg);
//    TDD_NFC_LOGD("nfc spi open");
}

STATIC VOID_T nfc_spi_close(VOID_T)
{
    tkl_spi_deinit(NFC_SPI_CHANNEL);
    s_nfc_spi_buzy_stu = FALSE;
//    TDD_NFC_LOGD("nfc spi close");
}

BOOL_T tdd_nfc_get_busy_stu(VOID_T)
{
    return s_nfc_spi_buzy_stu;
}

OPERATE_RET tdd_nfc_write_byte(UINT8_T reg_addr, UINT8_T data)
{
    spi_tx_buf[0] = (reg_addr << 1) & 0x7E;
    spi_tx_buf[1] = data;

    nfc_spi_open();
    ssp_transfer(spi_tx_buf, 2, spi_rx_buf, 2);
    nfc_spi_close();
    return OPRT_OK;
}

STATIC INT32_T spi_read(UINT8_T reg, UINT8_T *data, UINT16_T len)
{
    if (data == NULL)
        return -1;

    if ((len+1) > sizeof(spi_tx_buf))
        return -2;

    spi_tx_buf[0] = reg;
    memset(&spi_tx_buf[1], SPI_DUMMY_DATA, len);
    ssp_transfer(spi_tx_buf, (len+1), spi_rx_buf, (len+1));
    memcpy(data, &spi_rx_buf[1], len);

    //TDD_NFC_HEXDUMP_LOGD("spi read", spi_rx_buf, len+1);
    return 0;
}

STATIC VOID_T tdd_nfc_irq_interrupt_handler(VOID_T *args)
{
     if (0 == tdd_nfc_get_irq_state()) {
#if (configSUPORT_SLEEP_MODE)
        extern OPERATE_RET tuya_sleep_wakeup_handler(BOOL_T is_irq_context_env);
        tuya_sleep_wakeup_handler(TRUE);
#endif
        //extern void gpio_set(uint8_t gpio, uint8_t val);
        //gpio_set(0x23,TUYA_GPIO_LEVEL_HIGH);
        tdd_nfc_sched_event_send(NFC_CARD_NEAR_IRQ_EVENT);
    }
    TDD_NFC_LOGD("tdd nfc irq interrupt handler, %d", tdd_nfc_get_irq_state());
   
}

STATIC VOID_T __nfc_irq_config(VOID_T)
{
    TUYA_GPIO_IRQ_T gpio_irq_cfg = {
        .mode = TUYA_GPIO_IRQ_FALL,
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

UINT8_T tdd_nfc_read_byte(UINT8_T reg_addr)
{
    UINT8_T addr = ((reg_addr << 1) & 0xFE) | 0x80;
    UINT8_T p_data;

    nfc_spi_open();
    spi_read(addr, &p_data, 1);
    nfc_spi_close();

    return p_data;
}

OPERATE_RET tdd_nfc_drv_init(VOID_T)
{
    INT32_T ret = OPRT_OK;

    /* spi config */
    TKL_SPI_IO_T spi_pin = {
        .cs = NFC_SPI_CS_PIN_ID,
        .clk = NFC_SPI_CLK_PIN_ID,
        .sdi = NFC_SPI_MOSI_PIN_ID,
        .sdo = NFC_SPI_MISO_PIN_ID,
    };

    tkl_spi_ioctl(NFC_SPI_CHANNEL, 0,  &spi_pin);
    tkl_spi_deinit(NFC_SPI_CHANNEL);

    /* Config reset pin */
    TUYA_GPIO_BASE_CFG_T gpio_cfg = {
        .mode = TUYA_GPIO_PUSH_PULL,
        .direct = TUYA_GPIO_OUTPUT,
        .level = TUYA_GPIO_LEVEL_HIGH,
    };
    tkl_gpio_init(NFC_NPD_PIN_ID, &gpio_cfg);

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

