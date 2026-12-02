/**
 * @file board.h
 * @brief This is board file
 * @version 1.0
 * @date 2021-09-10
 *
 * @copyright Copyright 2021-2023 Tuya Inc. All Rights Reserved.
 *
 */

#ifndef __BOARD_H__
#define __BOARD_H__

#ifdef __cplusplus
extern "C"
{
#endif

#include "app_config.h"
#include "tal_log.h"

/***********************************************************************
 ********************* constant ( macro and enum ) *********************
 **********************************************************************/
#ifndef BOARD_ENABLE_LOG
#define BOARD_ENABLE_LOG                        (1)
#endif

#if (BOARD_ENABLE_LOG)
    #define TY_PRINTF(fmt, ...)                 TAL_PR_INFO(fmt, ##__VA_ARGS__)
    #define TY_HEXDUMP(title, buf, size)        TAL_PR_HEXDUMP_INFO(title, buf, size)
#else
    #define TY_PRINTF(fmt, ...)
    #define TY_HEXDUMP(title, buf, size)
#endif

//RAM
#ifndef BOARD_HEAP_SIZE
#define BOARD_HEAP_SIZE                         (1024*8)
#endif

#ifndef BOARD_UART_TX_BUF_SIZE
#define BOARD_UART_TX_BUF_SIZE                  (512)
#endif

// Flash
//<0=> 512K flash
//<1=> 1M flash
#ifndef BOARD_CHIP_TYPE
#define BOARD_CHIP_TYPE                         ( 0 )
#endif

#if (BOARD_CHIP_TYPE == 0)
#ifndef BOARD_FLASH_TUYA_INFO_START_ADDR
#define BOARD_FLASH_TUYA_INFO_START_ADDR        (0x79000)
#endif

#ifndef BOARD_FLASH_SDK_TEST_START_ADDR
#define BOARD_FLASH_SDK_TEST_START_ADDR         (0x75000)
#endif

#ifndef BOARD_FLASH_OTA_START_ADDR
#define BOARD_FLASH_OTA_START_ADDR              (0x4E000)//修改这个还需要修改boot
#endif

#ifndef BOARD_FLASH_OTA_END_ADDR
#define BOARD_FLASH_OTA_END_ADDR                (0x6D000)
#endif

#ifndef BOARD_FLASH_OTA_SETTING_ADDR
#define BOARD_FLASH_OTA_SETTING_ADDR            (0x7D000)
#endif

#ifndef BOARD_FLASH_OTA_SIZE
#define BOARD_FLASH_OTA_SIZE                    (BOARD_FLASH_OTA_END_ADDR - BOARD_FLASH_OTA_START_ADDR)
#endif

#else // 1M flash

#ifndef BOARD_FLASH_TUYA_INFO_START_ADDR
#define BOARD_FLASH_TUYA_INFO_START_ADDR        (0xF9000)
#endif

#ifndef BOARD_FLASH_SDK_TEST_START_ADDR
#define BOARD_FLASH_SDK_TEST_START_ADDR         (0xF5000)
#endif

#ifndef BOARD_FLASH_OTA_START_ADDR
#define BOARD_FLASH_OTA_START_ADDR              (0x79000)
#endif

#ifndef BOARD_FLASH_OTA_END_ADDR
#define BOARD_FLASH_OTA_END_ADDR                (0xC3000)
#endif

#ifndef BOARD_FLASH_OTA_SETTING_ADDR
#define BOARD_FLASH_OTA_SETTING_ADDR            (0xFD000)
#endif

#ifndef BOARD_FLASH_OTA_SIZE
#define BOARD_FLASH_OTA_SIZE                    (BOARD_FLASH_OTA_END_ADDR - BOARD_FLASH_OTA_START_ADDR)
#endif

#endif

// OTA PKG LEN
#ifndef BOARD_BLE_OTA_PKG_LEN
#define BOARD_BLE_OTA_PKG_LEN                   (2048)
#endif

// 32K clock select, used inter RC32K set to 1, otherwise used external 32.768K crystal.
//<0=> external 32.768K crystal
//<1=> internal RC32K
#ifndef BOARD_USED_INTER_RC32K
#define BOARD_USED_INTER_RC32K                  (1)
#endif

// BLE PHY
#ifndef BOARD_BLE_PHY_2M_LE_CODE
#define BOARD_BLE_PHY_2M_LE_CODE                (0)
#endif

// MAX CONNECT NUM (1 -- 2)
#ifndef BOARD_BLE_MAX_CON_NUM
#define BOARD_BLE_MAX_CON_NUM                   (2)
#endif


#ifndef BOARD_BLE_MASTER_MAX_CON_NUM
#define BOARD_BLE_MASTER_MAX_CON_NUM            (1)
#endif

#ifndef BOARD_BLE_SLAVE_MAX_CON_NUM
#define BOARD_BLE_SLAVE_MAX_CON_NUM             (1)
#endif

// The chip manufacturer's SDK ble log
#ifndef BOARD_ENABLE_LOG
#define BOARD_ENABLE_LOG                        (0)
#endif

// PIN
#ifndef BOARD_POWER_ON_PIN
#define BOARD_POWER_ON_PIN                      (TUYA_GPIO_NUM_31)
#endif

#ifndef BOARD_KEY_PIN
#define BOARD_KEY_PIN                           (TUYA_GPIO_NUM_32)
#endif

// Timer
#ifndef BOARD_TIMER_MAX_NUM
#define BOARD_TIMER_MAX_NUM                     (32) //!< The maximum number of supported sw timers is 64.
#endif

#if (BOARD_BLE_MAX_CON_NUM > 7)
#error "BOARD_BLE_MAX_CON_NUM, current sdk only supports a single connection, please stay tuned"
#endif

#if (BOARD_TIMER_MAX_NUM > 64)
#error "BOARD_TIMER_MAX_NUM rang from 1-64"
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

#endif /* __BOARD_H__ */
