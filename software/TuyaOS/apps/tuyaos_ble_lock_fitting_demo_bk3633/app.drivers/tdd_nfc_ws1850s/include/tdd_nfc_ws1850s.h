/**
 * @file tdd_nfc_ws1850s.h
 * @brief This is tdd_nfc_ws1850s file
 * @version 1.0
 * @date 2022-11-28
 *
 * @copyright Copyright 2021-2023 Tuya Inc. All Rights Reserved.
 *
 */

#ifndef __TDD_NFC_WS1850S_H__
#define __TDD_NFC_WS1850S_H__

#include "tuya_cloud_types.h"
#include "tuya_error_code.h"
#include "board_config.h"

#ifdef __cplusplus
extern "C" {
#endif

/***********************************************************************
 ********************* constant ( macro and enum ) *********************
 **********************************************************************/
#define NFC_CHIP_ID                     ( 0x1A )    //0x18:ws1850t 0x15:ws1850s 0x1A:ws1850G

#ifndef LPCD_SENSITIVITY
#define LPCD_SENSITIVITY                ( 0x05 )
#endif

#ifndef NFC_NPD_PIN_ID
#define NFC_NPD_PIN_ID                  ( TUYA_GPIO_NUM_13 )
#endif

#ifndef NFC_INT_PIN_ID
#define NFC_INT_PIN_ID                  ( TUYA_GPIO_NUM_3 )
#endif

#if (configUSE_I2C_CHANNEL)
#ifndef NFC_I2C_SDA_PIN_ID
#define NFC_I2C_SDA_PIN_ID              ( TUYA_GPIO_NUM_11 )
#endif

#ifndef NFC_I2C_SCL_PIN_ID
#define NFC_I2C_SCL_PIN_ID              ( TUYA_GPIO_NUM_11 )
#endif

#ifndef NFC_I2C_CHANNEL
#define NFC_I2C_CHANNEL                 ( TUYA_I2C_NUM_0 )
#endif
#endif

#if (configUSE_SPI_CHANNEL)
#ifndef NFC_SPI_CLK_PIN_ID
#define NFC_SPI_CLK_PIN_ID              ( TUYA_GPIO_NUM_4 )
#endif

#ifndef NFC_SPI_CS_PIN_ID
#define NFC_SPI_CS_PIN_ID               ( TUYA_GPIO_NUM_7 )
#endif

#ifndef NFC_SPI_MOSI_PIN_ID
#define NFC_SPI_MOSI_PIN_ID             ( TUYA_GPIO_NUM_5 )
#endif

#ifndef NFC_SPI_MISO_PIN_ID
#define NFC_SPI_MISO_PIN_ID             ( TUYA_GPIO_NUM_6 )
#endif

#ifndef NFC_SPI_CHANNEL
#define NFC_SPI_CHANNEL                 ( TUYA_SPI_NUM_0 )
#endif
#endif

/***********************************************************************
 ********************* struct ******************************************
 **********************************************************************/


/***********************************************************************
 ********************* variable ****************************************
 **********************************************************************/


/***********************************************************************
 ********************* function ****************************************
 **********************************************************************/


#ifdef __cplusplus
}
#endif

#endif /* __TDD_NFC_WS1850S_H__ */

