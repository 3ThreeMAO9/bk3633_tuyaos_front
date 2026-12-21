/**
 * @file tdd_nfc_ws1850s.c
 * @brief This is tdd_nfc_ws1850s file
 * @version 1.0
 * @date 2022-11-28
 *
 * @copyright Copyright 2021-2023 Tuya Inc. All Rights Reserved.
 *
 */

#include "tdd_nfc_logic.h"
#include "tdd_nfc_comm.h"
#include "tkl_system.h"
#include "tal_log.h"

/***********************************************************************
 ********************* constant ( macro and enum ) *********************
 **********************************************************************/
#define KEY_A_AUTH 0
#define KEY_B_AUTH 1

/***********************************************************************
 ********************* struct ******************************************
 **********************************************************************/


/***********************************************************************
 ********************* variable ****************************************
 **********************************************************************/
STATIC picc_a_struct picc_a;

/***********************************************************************
 ********************* function ****************************************
 **********************************************************************/
extern OPERATE_RET  tdd_nfc_write_byte(UINT8_T reg_addr, UINT8_T data);
extern UINT8_T      tdd_nfc_read_byte(UINT8_T reg_addr);
extern OPERATE_RET  tdd_nfc_set_npd_pin(UINT8_T state);
extern UINT8_T      tdd_nfc_get_irq_state(VOID_T);
extern VOID_T       tdd_nfc_reinit_timer_start(VOID_T);

STATIC VOID_T nfc_get_register_value(UINT8_T addr, UINT8_T *regdata)
{
    *regdata = tdd_nfc_read_byte(addr);
}

STATIC VOID_T nfc_set_register_value(UINT8_T addr, UINT8_T regdata)
{
    tdd_nfc_write_byte(addr, regdata);
}

STATIC VOID_T nfc_modify_register_value(UINT8_T addr, UINT8_T mask, UINT8_T set)
{
    UINT8_T regdata;

    nfc_get_register_value(addr, &regdata);

    if (set) {
        regdata |= mask;
    } else {
        regdata &= ~mask;
    }

    nfc_set_register_value(addr, regdata);
}

STATIC VOID_T nfc_set_cw_mode(UINT8_T cw_mode)
{
    if (cw_mode == TX1_TX2_CW_DISABLE) {
        nfc_modify_register_value(JREG_TXCONTROL, JBIT_TX1RFEN|JBIT_TX2RFEN, FALSE);
    }
    if (cw_mode == TX1_CW_ENABLE) {
        nfc_modify_register_value(JREG_TXCONTROL, JBIT_TX1RFEN, TRUE);
        nfc_modify_register_value(JREG_TXCONTROL, JBIT_TX2RFEN, FALSE);
    }
    if (cw_mode == TX2_CW_ENABLE) {
        nfc_modify_register_value(JREG_TXCONTROL, JBIT_TX1RFEN, FALSE);
        nfc_modify_register_value(JREG_TXCONTROL, JBIT_TX2RFEN, TRUE);
    }
    if (cw_mode == TX1_TX2_CW_ENABLE) {
        nfc_modify_register_value(JREG_TXCONTROL, JBIT_TX1RFEN|JBIT_TX2RFEN, TRUE);
    }
}

STATIC UINT8_T nfc_chip_soft_reset(VOID_T)
{
    UINT8_T reg_data;
    UINT8_T ret = OPRT_OK;

    nfc_set_register_value(JREG_COMMAND, CMD_SOFT_RESET);
    tkl_system_delay(1);
    nfc_get_register_value(JREG_COMMAND, &reg_data);
    if (reg_data != 0x20)
        ret = OPRT_COM_ERROR;

    return ret;
}

STATIC OPERATE_RET nfc_reader_a_wakeup(VOID_T)
{
    UINT8_T reg_data;
    nfc_set_register_value(JREG_TXMODE, 0); //Disable TxCRC
    nfc_set_register_value(JREG_RXMODE, 0); //Disable RxCRC
    nfc_set_register_value(JREG_COMMAND, CMD_IDLE); //command = Idel
    nfc_set_register_value(JREG_FIFOLEVEL, JBIT_FLUSHFIFO); //Clear FIFO
    nfc_set_register_value(JREG_FIFODATA, CMD_WUPA);
    nfc_set_register_value(JREG_COMMAND, CMD_TRANSCEIVE); //command = Transceive
    nfc_set_register_value(JREG_BITFRAMING, 0x87); //Start Send
    tkl_system_delay(1); //Wait 1ms
    nfc_get_register_value(JREG_FIFOLEVEL, &reg_data);
    if (reg_data == 2) {
        nfc_get_register_value(JREG_FIFODATA, picc_a.atqa);
        nfc_get_register_value(JREG_FIFODATA, picc_a.atqa+1);
        return OPRT_OK;
    }
    return OPRT_COM_ERROR;
}

VOID_T nfc_initial_reader_a(VOID_T)
{
    nfc_set_register_value(JREG_MODWIDTH, MODWIDTH_106);    //MODWIDTH = 106kbps
    nfc_modify_register_value(JREG_TXAUTO, 0x40, TRUE); //Force 100ASK = 1
    nfc_set_register_value(JREG_GSN, 0xf8); //nfc_set_register_value(JREG_GSN, (GSNON_A<<4)); //Config GSN; Config ModGSN     ��
    nfc_set_register_value(JREG_CWGSP, GSP_A); //Config GSP
    nfc_set_register_value(JREG_CONTROL, 0x10); //Initiator = 1
    nfc_set_register_value(JREG_RFCFG, RXGAIN_A<<4); //Config RxGain
    nfc_set_register_value(JREG_RXTRESHOLD, (MINLEVEL_A<<4) | COLLLEVEL_A); //Config MinLevel; Config CollLevel

    nfc_set_register_value(0x37, 0x5E);
    nfc_set_register_value(0x26, 0x48);
    nfc_set_register_value(0x17, 0x88);
    nfc_set_register_value(0x29, 0x12);
    nfc_set_register_value(0x35, 0xED);
    nfc_set_register_value(0x3b, 0xA5);
    nfc_set_register_value(0x37, 0xAE);
    nfc_set_register_value(0x3b, 0x72);
    nfc_set_register_value(0x37, 0x00);

    nfc_set_register_value(0x27, 0x88);
    nfc_set_register_value(0x28, 0x20);

    return;
}

STATIC OPERATE_RET nfc_reader_a_anticoll(VOID_T)
{
    UINT8_T reg_data;
    nfc_set_register_value(JREG_TXMODE, 0); //Disable TxCRC
    nfc_set_register_value(JREG_RXMODE, 0); //Disable RxCRC
    nfc_set_register_value(JREG_COMMAND, CMD_IDLE); //command = Idel
    nfc_set_register_value(JREG_FIFOLEVEL, JBIT_FLUSHFIFO); //Clear FIFO
    nfc_set_register_value(JREG_FIFODATA, CMD_ANTICOL);
    nfc_set_register_value(JREG_FIFODATA, 0x20);
    nfc_set_register_value(JREG_COMMAND, CMD_TRANSCEIVE); //command = Transceive
    nfc_set_register_value(JREG_BITFRAMING, 0x80); //Start Send
    tkl_system_delay(2); //Wait 2ms
    nfc_get_register_value(JREG_FIFOLEVEL, &reg_data);
    if (reg_data == 5) {
        nfc_get_register_value(JREG_FIFODATA, picc_a.uid);
        nfc_get_register_value(JREG_FIFODATA, picc_a.uid+1);
        nfc_get_register_value(JREG_FIFODATA, picc_a.uid+2);
        nfc_get_register_value(JREG_FIFODATA, picc_a.uid+3);
        nfc_get_register_value(JREG_FIFODATA, &picc_a.bcc);
        if ((picc_a.uid[0] ^ picc_a.uid[1] ^ picc_a.uid[2] ^ picc_a.uid[3]) == picc_a.bcc)
            return OPRT_OK;
    }
    return OPRT_COM_ERROR;
}

STATIC OPERATE_RET nfc_reader_a_select(VOID_T)
{
    UINT8_T reg_data;
    nfc_set_register_value(JREG_TXMODE, 0x80); //Enable TxCRC
    nfc_set_register_value(JREG_RXMODE, 0x80); //Enable RxCRC
    nfc_set_register_value(JREG_COMMAND, CMD_IDLE); //command = Idel
    nfc_set_register_value(JREG_FIFOLEVEL, JBIT_FLUSHFIFO); //Clear FIFO
    nfc_set_register_value(JREG_FIFODATA, CMD_ANTICOL);
    nfc_set_register_value(JREG_FIFODATA, 0x70);
    nfc_set_register_value(JREG_FIFODATA, picc_a.uid[0]);
    nfc_set_register_value(JREG_FIFODATA, picc_a.uid[1]);
    nfc_set_register_value(JREG_FIFODATA, picc_a.uid[2]);
    nfc_set_register_value(JREG_FIFODATA, picc_a.uid[3]);
    nfc_set_register_value(JREG_FIFODATA, picc_a.bcc);
    nfc_set_register_value(JREG_COMMAND, CMD_TRANSCEIVE); //command = Transceive
    nfc_set_register_value(JREG_BITFRAMING, 0x80); //Start Send
    tkl_system_delay(2); //Wait 2ms
    nfc_get_register_value(JREG_FIFOLEVEL, &reg_data);
    if (reg_data == 1) {
        nfc_get_register_value(JREG_FIFODATA, &picc_a.sak);
            return OPRT_OK;
    }
    return OPRT_COM_ERROR;
}

OPERATE_RET nfc_activate_read_card_a(VOID_T)
{
    UINT8_T result = nfc_reader_a_wakeup(); //
    if (result != OPRT_OK) {
        return OPRT_COM_ERROR;
    }
    
    result = nfc_reader_a_anticoll(); //
    if (result != OPRT_OK) {
        return OPRT_COM_ERROR;
    }
    
    result = nfc_reader_a_select(); //
    if (result != OPRT_OK) {
        return OPRT_COM_ERROR;
    }

    return result;
}
// 	tdd_nfc_write_byte(0x01,0x0F);	//
// 	tdd_nfc_write_byte(0x14, 0x8b); // Tx2CW = 1 ,continue
// 	tdd_nfc_write_byte(0x37, 0x5e); //	
// 	tdd_nfc_write_byte(0x3c, 0X30 + delta);//Delta[3:0]
// 	//tdd_nfc_write_byte(0x3d, 0x18);
// 	tdd_nfc_write_byte(0x3d, 0x0d);
// 	tdd_nfc_write_byte(0x3e, 0xA0|swingscnt);
// 	tdd_nfc_write_byte(0x37, 0x00);
// #if 1
// 	tdd_nfc_write_byte(0x37, 0x5a);
// 	tdd_nfc_write_byte(0x38, 0x70);
// 	tdd_nfc_write_byte(0x39, 0x1f);
// 	tdd_nfc_write_byte(0x33, 0x60);
//     tdd_nfc_write_byte(0x3b, 0x82);
// 	tdd_nfc_write_byte(0x36, 0x80);
// 	tdd_nfc_write_byte(0x37, 0x00);
// #endif
VOID_T nfc_lpcd_start(UINT8_T delta, UINT8_T swingscnt)
{
	tdd_nfc_write_byte(0x01,0x0F);	//
	tdd_nfc_write_byte(0x14, 0x8b); // Tx2CW = 1 ,continue
	tdd_nfc_write_byte(0x37, 0x5e); //	
	tdd_nfc_write_byte(0x3c, 0X30 + delta);//Delta[3:0]
	//tdd_nfc_write_byte(0x3d, 0x18);
	tdd_nfc_write_byte(0x3d, 0x0d);
	tdd_nfc_write_byte(0x3e, 0xA0|swingscnt);
	tdd_nfc_write_byte(0x37, 0x00);
#if 1
	tdd_nfc_write_byte(0x37, 0x5a);
	tdd_nfc_write_byte(0x38, 0x70);
	tdd_nfc_write_byte(0x39, 0x1f);
	tdd_nfc_write_byte(0x33, 0x60);
    tdd_nfc_write_byte(0x3b, 0x82);
	tdd_nfc_write_byte(0x36, 0x80);
	tdd_nfc_write_byte(0x37, 0x00);
#endif
	//nfc_modify_register_value(0x02, 0x80, FALSE);
    nfc_modify_register_value(0x02, 0x80, TRUE);
	tdd_nfc_write_byte(0X03,0XA0);//IRQ
	tdd_nfc_write_byte(0x01, 0x10); //PCD soft powerdown
}

OPERATE_RET mifare_auth(UINT8_T mode, UINT8_T sector, UINT8_T *mifare_key, UINT8_T *card_uid)
{
    UINT8_T reg_data;
    nfc_set_register_value(JREG_STATUS2, 0);    //clear Crypto1On
    nfc_set_register_value(JREG_TXMODE, 0x80); //Enable TxCRC
    nfc_set_register_value(JREG_RXMODE, 0x80); //Enable RxCRC
    nfc_set_register_value(JREG_COMMAND, CMD_IDLE); //command = Idel
    nfc_set_register_value(JREG_FIFOLEVEL, JBIT_FLUSHFIFO); //Clear FIFO
    if (mode == KEY_A_AUTH)
        nfc_set_register_value(JREG_FIFODATA, 0x60);
    if (mode == KEY_B_AUTH)
        nfc_set_register_value(JREG_FIFODATA, 0x61);
    nfc_set_register_value(JREG_FIFODATA, sector * 4);
    nfc_set_register_value(JREG_FIFODATA, mifare_key[0]);
    nfc_set_register_value(JREG_FIFODATA, mifare_key[1]);
    nfc_set_register_value(JREG_FIFODATA, mifare_key[2]);
    nfc_set_register_value(JREG_FIFODATA, mifare_key[3]);
    nfc_set_register_value(JREG_FIFODATA, mifare_key[4]);
    nfc_set_register_value(JREG_FIFODATA, mifare_key[5]);
    nfc_set_register_value(JREG_FIFODATA, picc_a.uid[0]);
    nfc_set_register_value(JREG_FIFODATA, picc_a.uid[1]);
    nfc_set_register_value(JREG_FIFODATA, picc_a.uid[2]);
    nfc_set_register_value(JREG_FIFODATA, picc_a.uid[3]);

    nfc_set_register_value(JREG_COMMAND, CMD_AUTHENT); //command = Transceive
    nfc_set_register_value(JREG_BITFRAMING, 0x80); //Start Send
    tkl_system_delay(10); //Wait 10ms
    nfc_get_register_value(JREG_STATUS2, &reg_data);
    TDD_NFC_LOGI("reg_data[%x]",reg_data);
    if (reg_data & 0x08) {
        nfc_get_register_value(JREG_FIFODATA, &picc_a.sak);
            return OPRT_OK;
    }
    return OPRT_COM_ERROR;
}

OPERATE_RET mifare_block_read(UINT8_T block_num, UINT8_T *data_buff)
{
    UINT8_T reg_data, i;
    nfc_set_register_value(JREG_TXMODE, 0x80); //Enable TxCRC
    nfc_set_register_value(JREG_RXMODE, 0x80); //Enable RxCRC
    nfc_set_register_value(JREG_COMMAND, CMD_IDLE); //command = Idel
    nfc_set_register_value(JREG_FIFOLEVEL, JBIT_FLUSHFIFO); //Clear FIFO
    nfc_set_register_value(JREG_FIFODATA, 0x30);
    nfc_set_register_value(JREG_FIFODATA, block_num);

    nfc_set_register_value(JREG_COMMAND, CMD_TRANSCEIVE); //command = Transceive
    nfc_set_register_value(JREG_BITFRAMING, 0x80); //Start Send
    tkl_system_delay(10); //Wait 10ms
    nfc_get_register_value(JREG_FIFOLEVEL, &reg_data);
    if (reg_data == 16) {
        for (i=0; i<16; i++)
            nfc_get_register_value(JREG_FIFODATA, &data_buff[i]);
        return OPRT_OK;
    }
    return OPRT_COM_ERROR;
}

OPERATE_RET mifare_block_write(UINT8_T block_num, UINT8_T *data_buff)
{
    UINT8_T reg_data, i;
    nfc_set_register_value(JREG_TXMODE, 0x80); //Enable TxCRC
    nfc_set_register_value(JREG_RXMODE, 0x00); //Disable RxCRC
    nfc_set_register_value(JREG_COMMAND, CMD_IDLE); //command = Idel
    nfc_set_register_value(JREG_FIFOLEVEL, JBIT_FLUSHFIFO); //Clear FIFO
    nfc_set_register_value(JREG_FIFODATA, 0xA0);
    nfc_set_register_value(JREG_FIFODATA, block_num);
    nfc_set_register_value(JREG_COMMAND, CMD_TRANSCEIVE); //command = Transceive
    nfc_set_register_value(JREG_BITFRAMING, 0x80); //Start Send
    tkl_system_delay(10); //Wait 10ms
    nfc_get_register_value(JREG_FIFOLEVEL, &reg_data);
    if (reg_data == 1) {
        nfc_get_register_value(JREG_FIFODATA, &reg_data);
        if (reg_data != 0x0A)
            return OPRT_COM_ERROR;
    }
    nfc_set_register_value(JREG_FIFOLEVEL, JBIT_FLUSHFIFO); //Clear FIFO
    for (i=0; i<16; i++)
        nfc_set_register_value(JREG_FIFODATA, data_buff[i]);
    nfc_set_register_value(JREG_COMMAND, CMD_TRANSCEIVE); //command = Transceive
    nfc_set_register_value(JREG_BITFRAMING, 0x80); //Start Send
    tkl_system_delay(10); //Wait 10ms
    nfc_get_register_value(JREG_FIFOLEVEL, &reg_data);
    if (reg_data == 1) {
        nfc_get_register_value(JREG_FIFODATA, &reg_data);
        if (reg_data == 0x0A)
            return OPRT_OK;
    }
    return OPRT_COM_ERROR;
}

/**
 * @brief Dump the LPCD sampled value read from the chip.
 *
 * WS1850S is register compatible with MFRC522: register 0x3B is TestADCReg,
 * which shows the actual ADC I/Q sample value (high/low nibble). Register
 * 0x3A is also printed as a secondary candidate because the LPCD register
 * map of WS1850S is not public.
 *
 * The LPCD configuration ends with 0x37 = 0x00 (normal page), so the read
 * below returns the last sample taken by the LPCD engine. It MUST be called
 * before nfc_chip_soft_reset(), which clears the value.
 */
STATIC VOID_T lpcd_dump_sample_value(VOID_T)
{
    UINT8_T test_adc  = 0;
    UINT8_T test_dac2 = 0;

    nfc_get_register_value(0x3b, &test_adc);
    nfc_get_register_value(0x3a, &test_dac2);

    TDD_NFC_LOGI("lpcd sample: TestADC(0x3B)=0x%02X hi=0x%X lo=0x%X, TestDAC2(0x3A)=0x%02X",
                 test_adc, (test_adc >> 4) & 0x0F, test_adc & 0x0F, test_dac2);
}

STATIC UINT8_T lpcd_read_card_event(VOID_T)
{
    STATIC BOOL_T card_avoid_repeat = FALSE;
    UINT8_T result;

    /* Read the LPCD sampled value before the soft reset clears it. */
    lpcd_dump_sample_value();

    /* NFC 天线开之前先暂停触摸扫描, 避免射频干扰 I2C 导致误触发/通信错误 */
    extern OPERATE_RET tdd_touch_rf_protect_pause(VOID_T);
    tdd_touch_rf_protect_pause();

    nfc_chip_soft_reset();
    nfc_initial_reader_a();
    nfc_set_cw_mode(TX1_TX2_CW_ENABLE);
    result = nfc_activate_read_card_a();

    if ((result == OPRT_OK) && (card_avoid_repeat == FALSE)) {
        card_avoid_repeat = TRUE;
        TDD_NFC_LOGI("-> TYPE_A Card Detected!");
        TDD_NFC_LOGI("-> atqa = %x %x", picc_a.atqa[0], picc_a.atqa[1]);
        TDD_NFC_LOGI("-> sak  = %x", picc_a.sak);
        TDD_NFC_LOGI("-> uid  = %02X %02X %02X %02X", picc_a.uid[0], picc_a.uid[1], picc_a.uid[2], picc_a.uid[3]);

        nfc_card_basic_info_t basic_info;
        basic_info.sak = picc_a.sak;
        memcpy(&basic_info.atqa, picc_a.atqa, 2);
        memset(&basic_info.uid, 0x00, SIZEOF(basic_info.uid));
        memcpy(&basic_info.uid, picc_a.uid, 4);

        /* mode-2: first auth, if passed then transmit card info to application */
        extern INT32_T tdd_nfc_mifare_card_event_process(UINT8_T sector_id, nfc_card_basic_info_t *info);
        tdd_nfc_mifare_card_event_process(MIFIRE_AUTH_SECTOR_ID, &basic_info);
    } else {
        card_avoid_repeat = FALSE;
//        TDD_NFC_LOGD("CardActivate Fail or avoid repeat!");
    }

    nfc_set_cw_mode(TX1_TX2_CW_DISABLE);

    /* 天线关完后恢复触摸扫描 */
    extern OPERATE_RET tdd_touch_rf_protect_resume(VOID_T);
    tdd_touch_rf_protect_resume();

    return result;
}

INT32_T nfc_lpcd_init(VOID_T)
{
	//hard reset
	tdd_nfc_set_npd_pin(0);
	tkl_system_delay(1);
	tdd_nfc_set_npd_pin(1);
	tkl_system_delay(1);  //delay 500us

    //soft reset
	tdd_nfc_write_byte(JREG_COMMAND, CMD_SOFT_RESET);
	tkl_system_delay(2);

	nfc_lpcd_start(DELAT,SWINGSCNT);
    TDD_NFC_LOGD("nfc lpcd init!!!");
    return 0;
}

INT32_T lpcd_event_process(VOID_T)
{
    ENUM_NFC_OPERATE_RESULT ret = NFC_OPERATE_NO_CARD;
    tdd_nfc_set_npd_pin(1);    //NPD = 1
    tkl_system_delay(1);
    if (lpcd_read_card_event() == OPRT_OK)
        ret = NFC_OPERATE_SUCCESS;
    tdd_nfc_set_npd_pin(0);    //NPD = 0

#if (NFC_DETECTION_MODE_LPCD)
    tdd_nfc_reinit_timer_start();
#endif
    return ret;
}

INT32_T lpcd_reinit_again(VOID_T)
{
    nfc_lpcd_init();
    if (tdd_nfc_get_irq_state() == 0) {
        TDD_NFC_LOGD("nfc lpcd init again");
        tdd_nfc_set_npd_pin(0);    //NPD = 0
        tdd_nfc_reinit_timer_start();
    }
    return 0;
}

INT32_T lpcd_polling_again(VOID_T)
{
    /* TYPE A ʼ + Ѱ    */
    nfc_initial_reader_a();
    return nfc_activate_read_card_a();
}

