/**
 * @file tdd_nfc_logic.h
 * @brief This is tdd_nfc_logic file
 * @version 1.0
 * @date 2021-09-10
 *
 * @copyright Copyright 2021-2023 Tuya Inc. All Rights Reserved.
 *
 */

#ifndef __TDD_NFC_LOGIC_H__
#define __TDD_NFC_LOGIC_H__

#include "tuya_cloud_types.h"
#include "tuya_error_code.h"

#ifdef __cplusplus
extern "C" {
#endif

/***********************************************************************
 ********************* constant ( macro and enum ) *********************
 **********************************************************************/  
#define JREG_COMMAND         0x01    //Contains Command bits, PowerDown bit and bit to switch receiver off.
#define JREG_STATUS2         0x08    //Contains information about internal states (Modemstate), Mifare states and possibility to switch Temperature sensor off.
#define JREG_FIFODATA        0x09    //Gives access to FIFO. Writing to register increments theFIFO level (register 0x0A), reading decrements it.
#define JREG_FIFOLEVEL       0x0A    //Contains the actual level of the FIFO.
#define JREG_CONTROL         0x0C    //Contains information about last received bits, Initiator mode bit, bit to copy NFCID to FIFO and to Start and stopthe Timer unit.
#define JREG_BITFRAMING      0x0D    //Contains information of last bits to send, to align received bits in FIFO and activate sending in Transceive*/
#define JREG_TXMODE          0x12    //Contains Transmit Framing, Speed, CRC enable, bit for inverse mode and TXMix bit.
#define JREG_RXMODE          0x13    //Contains Transmit Framing, Speed, CRC enable, bit for multiple receive and to filter errors.
#define JREG_TXCONTROL       0x14    //Contains bits to activate and configure Tx1 and Tx2 and bit to activate 100% modulation.
#define JREG_TXAUTO          0x15    //Contains bits to automatically switch on/off the Rf and to do the collission avoidance and the initial rf-on.
#define JREG_RXTRESHOLD      0x18    //Contains MinLevel and CollLevel for detection.
#define JREG_MODWIDTH        0x24    //Contains modulation width setting.
#define JREG_RFCFG           0x26    //Contains sensitivity of Rf Level detector, the receiver gain factor and the RfLevelAmp.
#define JREG_GSN             0x27    //Contains the conductance and the modulation settings for the N-MOS transistor during active modulation (no load modulation setting!).
#define JREG_CWGSP           0x28    //Contains the conductance for the P-Mos transistor.
#define JREG_MODGSP          0x29    //Contains the modulation index for the PMos transistor.

#define CMD_IDLE             0x00
#define CMD_TRANSCEIVE       0x0C
#define CMD_AUTHENT          0x0E
#define CMD_SOFT_RESET       0x0F
#define CMD_WUPA             0x52
#define CMD_ANTICOL          0x93

#define JBIT_FLUSHFIFO       0x80   /*Clears FIFO buffer if set to 1 */
#define JBIT_TX2RFEN         0x02   /*Switches the driver for Tx2 pin on. */
#define JBIT_TX1RFEN         0x01   /*Switches the driver for Tx1 pin on. */

#define MODWIDTH_106         0x26    //106Kbps is 0x26

//TYPE A
#define RXGAIN_A             4       //range 0~7
#define GSP_A                0x3f    //range 0~63
#define COLLLEVEL_A          4       //range 0~7
#define MINLEVEL_A           5       //range 0~15

#define TX1_TX2_CW_DISABLE      0
#define TX1_CW_ENABLE           1
#define TX2_CW_ENABLE           2
#define TX1_TX2_CW_ENABLE       3

/***********************************************************************
 ********************* struct ******************************************
 **********************************************************************/
typedef struct {
    UINT8_T atqa[2];
    UINT8_T uid[4];
    UINT8_T bcc;
    UINT8_T sak;
} picc_a_struct;

/***********************************************************************
 ********************* variable ****************************************
 **********************************************************************/


/***********************************************************************
 ********************* function ****************************************
 **********************************************************************/

/**
 * @brief mifare_auth
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET mifare_auth(UINT8_T mode, UINT8_T sector, UINT8_T *mifare_key, UINT8_T *card_uid);

/**
 * @brief mifare_block_read
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET mifare_block_read(UINT8_T block_num, UINT8_T *data_buff);

/**
 * @brief mifare_block_write
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET mifare_block_write(UINT8_T block_num, UINT8_T *data_buff);

/**
 * @brief nfc_lpcd_init
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
INT32_T nfc_lpcd_init(VOID_T);

/**
 * @brief lpcd_event_process
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
INT32_T lpcd_event_process(VOID_T);

/**
 * @brief lpcd_reinit_again
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
INT32_T lpcd_reinit_again(VOID_T);

/**
 * @brief lpcd_polling_again
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
INT32_T lpcd_polling_again(VOID_T);


#ifdef __cplusplus
}
#endif

#endif /* __TDD_NFC_LOGIC_H__ */
