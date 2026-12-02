/**
 * @file custom_app_product_test.h
 * @brief This is custom_app_product_test file
 * @version 1.0
 * @date 2023-12-21
 *
 * @copyright Copyright 2023-2023 Tuya Inc. All Rights Reserved.
 *
 */

#ifndef __CUSTOM_APP_PRODUCT_TEST_H__
#define __CUSTOM_APP_PRODUCT_TEST_H__

#include "tuya_cloud_types.h"
#include "tuya_error_code.h"

#ifdef __cplusplus
extern "C" {
#endif

/***********************************************************************
 ********************* constant ( macro and enum ) *********************
 **********************************************************************/
/* factory test mode protocol head */
#define TY_FTM_PROTOCOL_FIRST_HEAD           ( 0x66 )
#define TY_FTM_PROTOCOL_SECOND_HEAD          ( 0xAA )
#define TY_FTM_PROTOCOL_VERSION              ( 0x00 )

#define TY_FTM_UART_BAUD_RATE                ( 9600 ) //!< factory test mode uart baud rate

/* factory test mode command set */
#define TY_FTM_PCBA_CMD_SET                  ( 0xF0 ) //!< pcba/product command set
#define TY_FTM_SIMULATION_CMD_SET            ( 0xF1 ) //!< simulation comand set

/* factory test mode pcba/product cmd */
#define TY_FTM_PCBA_CMD_ENTER                ( 0xFF02 )
#define TY_FTM_PCBA_CMD_EXIT                 ( 0xFF03 )
#define TY_FTM_PCBA_CMD_LED                  ( 0x0001 )
#define TY_FTM_PCBA_CMD_RELAY                ( 0x0002 )
#define TY_FTM_PCBA_CMD_KEY                  ( 0x0003 )
#define TY_FTM_PCBA_CMD_BUTTON_SENSOR        ( 0x0004 )
#define TY_FTM_PCBA_CMD_RETAIN               ( 0x0005 )
#define TY_FTM_PCBA_CMD_ANALOG_SENSOR        ( 0x0006 )
#define TY_FTM_PCBA_CMD_MOTOR                ( 0x0007 )
#define TY_FTM_PCBA_CMD_BATTERY_PARAM        ( 0x0008 )
#define TY_FTM_PCBA_CMD_BATTERY_CALIBRATION  ( 0x0009 )
#define TY_FTM_PCBA_CMD_LED_RGBCW            ( 0x000A )
#define TY_FTM_PCBA_CMD_BURNIN               ( 0x000B )
#define TY_FTM_PCBA_CMD_INFRARED_TX          ( 0x000C )
#define TY_FTM_PCBA_CMD_INFRARED_RX_ENTER    ( 0x000D )
#define TY_FTM_PCBA_CMD_INFRARED_RX_EXIT     ( 0x000E )
#define TY_FTM_PCBA_CMD_WRITE_SN             ( 0x000F )
#define TY_FTM_PCBA_CMD_READ_SN              ( 0x0010 )
#define TY_FTM_PCBA_CMD_BLE_RSSI             ( 0x0011 )
#define TY_FTM_PCBA_CMD_WIFI_RSSI            ( 0x0100 )
#define TY_FTM_PCBA_CMD_GSENSOR              ( 0x0012 )
#define TY_FTM_PCBA_CMD_VBAT_ADC             ( 0x0013 )
#define TY_FTM_PCBA_CMD_READ_MAC             ( 0x0014 )
#define TY_FTM_PCBA_CMD_READ_PID             ( 0x0015 )
#define TY_FTM_PCBA_CMD_READ_FW_INFO         ( 0x0016 )
#define TY_FTM_PCBA_CMD_FINGERPRINT          ( 0x0017 )
#define TY_FTM_PCBA_CMD_AUDIO                ( 0x0018 )
#define TY_FTM_PCBA_CMD_SECURITY_CHIP        ( 0x0019 )
#define TY_FTM_PCBA_CMD_COMMOM               ( 0x001A )
#define TY_FTM_PCBA_CMD_READ_MULTI_FW_INFO   ( 0xFF21 )

typedef enum {
    PROTOCOL_TYPE_WIFI  = 1,
    PROTOCOL_TYPE_ZIGBEE,
    PROTOCOL_TYPE_BLE,
    PROTOCOL_TYPE_GATAWAY,
    PROTOCOL_TYPE_IPC,
} ENUM_PROTOCOL_TYPE;

typedef enum {
    FTM_CHANNEL_UART = 0,
    FTM_CHANNEL_BLE,
} ENUM_FTM_CHANNEL;

typedef enum {
    LED_ALL_TURN_ON = 0,
    LED_ALL_TURN_OFF,
    LED_ALL_BLINK,
} ENUM_LED_CTRL_CMD;

typedef enum {
    MOTOR_FORWARD = 0,
    MOTOR_REVERSE,
    MOTOR_SLEEP,
    MOTOR_AUTO,
} ENUM_MOTOR_CTRL_CMD;

/***********************************************************************
 ********************* struct ******************************************
 **********************************************************************/
typedef union {
    UINT8_T stu;
    struct {
        UINT8_T bs     :1;
        UINT8_T fp     :1;
        UINT8_T nfc    :1;
        UINT8_T m2m    :1;
        UINT8_T rsv    :4;
    } bits1;
} tdd_test_stu_type;

typedef struct {
    UINT8_T is_start;                //!< into factory test mode flag
    ENUM_FTM_CHANNEL channel;       //!< into factory test mode communication channel, 0-uart, 1-ble.

    tdd_test_stu_type tdd_item;     //!< pdl test state
    UINT16_T repeat_item;           //!< repeat test item
    UINT16_T repeat_cnts;           //!< repeat test counters
} product_test_info_t;

/***********************************************************************
 ********************* variable ****************************************
 **********************************************************************/


/***********************************************************************
 ********************* function ****************************************
 **********************************************************************/

/**
 * @brief tuya_product_test_init
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tuya_product_test_init(VOID_T);

/**
 * @brief tuya_product_test_entry_status_get
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
BOOL_T tuya_product_test_entry_status_get(VOID_T);


#ifdef __cplusplus
}
#endif

#endif /* __CUSTOM_APP_PRODUCT_TEST_H__ */

