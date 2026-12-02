/**
 ****************************************************************************************
 *
 * @file user_config.h
 *
 * @brief Configuration of the BT function
 *
 * Copyright (C) Beken 2019
 *
 ****************************************************************************************
 */
#ifndef USER_CONFIG_H_
#define USER_CONFIG_H_
#include "board.h"
#include "uart2.h"
#include "uart.h"

#define VIRTUAL_UART_H4TL          0
#define UART_PRINTF_ENABLE         BOARD_ENABLE_LOG///串口打印开关
#define DEBUG_HW                   0///硬件调试
#define DEBUG_HW_DIGITAL           0///数字硬件调试
#define GPIO_DBG_MSG               0///DEBUG信息可以通过DEBUG_MSG函数输出到GPIO
#define DEBUG_RF_REG               0///RF调试，为1可以通过串口读写RF寄存器
#define LDO_MODE                   0///LDO工作模式
#define LDO_MODE_IN_SLEEP          0

#define OPTIMIZE_POWER_CONSUMPTION      1

#if(OPTIMIZE_POWER_CONSUMPTION)
#undef LDO_MODE
#define LDO_MODE                        0
#undef LDO_MODE_IN_SLEEP
#define LDO_MODE_IN_SLEEP               0
#define OPTIMIZE_POWER_CONSUMPTION_TEMP_TEST1 1 
//#define OPTIMIZE_POWER_CONSUMPTION_TEMP 0  // unused
#if(OPTIMIZE_POWER_CONSUMPTION_TEMP)
#define CONFIG_RC32K_CALIBRATION        1
#define ADC_DRIVER                      1
#endif// OPTIMIZE_POWER_CONSUMPTION_TEMP
#endif // OPTIMIZE_POWER_CONSUMPTION

//DRIVER CONFIG
#define UART0_DRIVER                1
#define UART2_DRIVER                1
#define GPIO_DRIVER                 1
#ifndef ADC_DRIVER
#define ADC_DRIVER                  1
#endif
#define I2C_DRIVER                  1
#define PWM_DRIVER                  1
#define USB_DRIVER                  0 
#define SPI_DRIVER                  1 
#define AON_RTC_DRIVER              1
#define I2S_DRIVER                  0

#define ADC_CALIB                   0//////校准ADC需要给芯片一个稳定的供电压，然后算ADC参考电压

#define ENABLE_PHY_2M_LE_CODE       BOARD_BLE_PHY_2M_LE_CODE ////2M支持2M收发

#define ENABLE_EXT_ADV              0 ////支持EXT ADV at  2M/LE_CODE
/******************************************************/

#if (UART_PRINTF_ENABLE)
#define uart_printf                 uart0_printf
#else
#define uart_printf(...)
#endif

/// Default Device Name
#define APP_DFLT_DEVICE_NAME        ("TyOS")
#define APP_DFLT_DEVICE_NAME_LEN    (sizeof(APP_DFLT_DEVICE_NAME))

#define APP_SCNRSP_DATA             "\x09\xFF\x00\x60\x42\x4B\x2D\x42\x4C\x45"
#define APP_SCNRSP_DATA_LEN         (10)


/// Advertising channel map - 37, 38, 39
#define APP_ADV_CHMAP           (0x07)
/// Advertising minimum interval - 40ms (64*0.625ms)
#define APP_ADV_INT_MIN         (160)
/// Advertising maximum interval - 40ms (64*0.625ms)
#define APP_ADV_INT_MAX         (160)
/// Fast advertising interval
#define APP_ADV_FAST_INT        (32)


//最小连接间隔
#define BLE_UAPDATA_MIN_INTVALUE    60
//最大连接间隔 
#define BLE_UAPDATA_MAX_INTVALUE    80
//连接Latency
#define BLE_UAPDATA_LATENCY         0
//连接超时
#define BLE_UAPDATA_TIMEOUT         600

#define APP_MAX_CON_NUM             (BOARD_BLE_MAX_CON_NUM)

#define MULTI_BOND                  (0)

#ifndef CONFIG_RC32K_CALIBRATION
#define CONFIG_RC32K_CALIBRATION    (0)
#endif


//#define __APP_ATTR_ARM __attribute__((section("APP_BLE_FIQ")))
#define __APP_ATTR_ARM 
#endif // USER_CONFIG_H_


