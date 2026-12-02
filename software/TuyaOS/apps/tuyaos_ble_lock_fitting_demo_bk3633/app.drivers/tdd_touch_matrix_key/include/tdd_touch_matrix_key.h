/**
 * @file tdd_touch_tsm12m.h
 * @brief This is tdd_touch_tsm12m file
 * @version 1.0
 * @date 2022-11-28
 *
 * @copyright Copyright 2021-2023 Tuya Inc. All Rights Reserved.
 *
 */

#ifndef __TDD_TOUCH_TSM12M_H__
#define __TDD_TOUCH_TSM12M_H__

#include "tuya_cloud_types.h"
#include "tuya_error_code.h"
#include "board_config.h"

#ifdef __cplusplus
extern "C" {
#endif

/***********************************************************************
 ********************* constant ( macro and enum ) *********************
 **********************************************************************/
#ifndef TOUCH_CHANNEL_NUM
#define TOUCH_CHANNEL_NUM               ( 12 )
#endif

#if (TOUCH_CHANNEL_NUM > 16)
#error "max support 16 touch channels"
#endif

#if (TOUCH_CHANNEL_NUM > 12)
#ifndef TOUCH_SEQUENCE
#define TOUCH_SEQUENCE                  {0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15}
#endif
#else
#ifndef TOUCH_SEQUENCE
#define TOUCH_SEQUENCE                  {0,1,2,3,4,5,6,7,8,9,10,11}
#endif
#endif

#ifndef TOUCH_EN_PIN_ID
#define TOUCH_EN_PIN_ID                 ( TUYA_GPIO_NUM_28 )
#endif

#ifndef TOUCH_INT_PIN_ID
#define TOUCH_INT_PIN_ID                ( TUYA_GPIO_NUM_26 )
#endif

#ifndef TOUCH_I2C_SDA_PIN_ID
#define TOUCH_I2C_SDA_PIN_ID            ( TUYA_GPIO_NUM_11 )
#endif

#ifndef TOUCH_I2C_SCL_PIN_ID
#define TOUCH_I2C_SCL_PIN_ID            ( TUYA_GPIO_NUM_11 )
#endif

#ifndef TOUCH_I2C_CHANNEL
#define TOUCH_I2C_CHANNEL               ( TUYA_I2C_NUM_0 )
#endif

#ifndef INDEPENDENCE_SENSITIVITY
#define INDEPENDENCE_SENSITIVITY        ( 1 )
#endif

#ifndef TOUCH_UNIFIED_SENSITIVITY
#define TOUCH_UNIFIED_SENSITIVITY       ( 8 ) //0:max f:min
#endif

// define each channel default sensitivity, develop can redefine in an external configuration file.
#if (INDEPENDENCE_SENSITIVITY)  //change it by yourself
#ifndef CH0_SENSITIVITY
#define CH0_SENSITIVITY     ( 8 )
#endif

#ifndef CH1_SENSITIVITY
#define CH1_SENSITIVITY     ( 8 )
#endif

#ifndef CH2_SENSITIVITY
#define CH2_SENSITIVITY     ( 8 )
#endif

#ifndef CH3_SENSITIVITY
#define CH3_SENSITIVITY     ( 8 )
#endif

#ifndef CH4_SENSITIVITY
#define CH4_SENSITIVITY     ( 8 )
#endif

#ifndef CH5_SENSITIVITY
#define CH5_SENSITIVITY     ( 8 )
#endif

#ifndef CH6_SENSITIVITY
#define CH6_SENSITIVITY     ( 8 )
#endif

#ifndef CH7_SENSITIVITY
#define CH7_SENSITIVITY     ( 8 )
#endif

#ifndef CH8_SENSITIVITY
#define CH8_SENSITIVITY     ( 8 )
#endif

#ifndef CH9_SENSITIVITY
#define CH9_SENSITIVITY     ( 8 )
#endif

#ifndef CH10_SENSITIVITY
#define CH10_SENSITIVITY    ( 8 )
#endif

#ifndef CH11_SENSITIVITY
#define CH11_SENSITIVITY    ( 8 )
#endif

#if (TOUCH_CHANNEL_NUM > 12)
#ifndef CH12_SENSITIVITY
#define CH12_SENSITIVITY    ( 8 )
#endif

#ifndef CH13_SENSITIVITY
#define CH13_SENSITIVITY    ( 8 )
#endif

#ifndef CH14_SENSITIVITY
#define CH14_SENSITIVITY    ( 8 )
#endif

#ifndef CH15_SENSITIVITY
#define CH15_SENSITIVITY    ( 8 )
#endif
#endif
#else
#define CH0_SENSITIVITY     ( TOUCH_UNIFIED_SENSITIVITY )
#define CH1_SENSITIVITY     ( TOUCH_UNIFIED_SENSITIVITY )
#define CH2_SENSITIVITY     ( TOUCH_UNIFIED_SENSITIVITY )
#define CH3_SENSITIVITY     ( TOUCH_UNIFIED_SENSITIVITY )
#define CH4_SENSITIVITY     ( TOUCH_UNIFIED_SENSITIVITY )
#define CH5_SENSITIVITY     ( TOUCH_UNIFIED_SENSITIVITY )
#define CH6_SENSITIVITY     ( TOUCH_UNIFIED_SENSITIVITY )
#define CH7_SENSITIVITY     ( TOUCH_UNIFIED_SENSITIVITY )
#define CH8_SENSITIVITY     ( TOUCH_UNIFIED_SENSITIVITY )
#define CH9_SENSITIVITY     ( TOUCH_UNIFIED_SENSITIVITY )
#define CH10_SENSITIVITY    ( TOUCH_UNIFIED_SENSITIVITY )
#define CH11_SENSITIVITY    ( TOUCH_UNIFIED_SENSITIVITY )
#if (TOUCH_CHANNEL_NUM > 12)
#define CH12_SENSITIVITY    ( TOUCH_UNIFIED_SENSITIVITY )
#define CH13_SENSITIVITY    ( TOUCH_UNIFIED_SENSITIVITY )
#define CH14_SENSITIVITY    ( TOUCH_UNIFIED_SENSITIVITY )
#define CH15_SENSITIVITY    ( TOUCH_UNIFIED_SENSITIVITY )
#endif
#endif

#define TOUCH_I2C_ADDR                      ( 0x68 ) //!< 0xd0

/* TSM12M Register const Map  Do not change*/
#define TSM12M_REGISTER_SENS1               ( 0x02 ) //!< Sensitivity, Channel 2 and 1
#define TSM12M_REGISTER_SENS2               ( 0x03 )  //!< Channel 4 and 3
#define TSM12M_REGISTER_SENS3               ( 0x04 ) //!< Channel 6 and 5
#define TSM12M_REGISTER_SENS4               ( 0x05 ) //!< Channel 8 and 7
#define TSM12M_REGISTER_SENS5               ( 0x06 ) //!< Channel 10 and 9
#define TSM12M_REGISTER_SENS6               ( 0x07 ) //!< Channel 12 and 11
#if (TOUCH_CHANNEL_NUM > 12)
#define TSM12M_REGISTER_SENS7               ( 0x22 ) //!< Channel 14 and 13
#define TSM12M_REGISTER_SENS8               ( 0x23 ) //!< Channel 16 and 15
#endif
#define TSM12M_REGISTER_CTRL1               ( 0x08 )
#define TSM12M_REGISTER_CTRL2               ( 0x09 )
#define TSM12M_REGISTER_REF_RST1            ( 0x0A )
#define TSM12M_REGISTER_REF_RST2            ( 0x0B )
#define TSM12M_REGISTER_CH_HOLD1            ( 0x0C )
#define TSM12M_REGISTER_CH_HOLD2            ( 0x0D )
#define TSM12M_REGISTER_CAL_HOLD1           ( 0x0E )
#define TSM12M_REGISTER_CAL_HOLD2           ( 0x0F )
#define TSM12M_REGISTER_OUTPUT1             ( 0x10 )
#define TSM12M_REGISTER_OUTPUT2             ( 0x11 )
#define TSM12M_REGISTER_OUTPUT3             ( 0x12 )
#if (TOUCH_CHANNEL_NUM > 12)
#define TSM12M_REGISTER_OUTPUT4             ( 0x13 )
#endif

typedef enum{
    MATRIX_KEY_ROW0 = 0,
    MATRIX_KEY_ROW1,
    MATRIX_KEY_ROW2,

    MATRIX_KEY_ROW_CNT,

}key_row_t;

typedef enum{
    MATRIX_KEY_COLUMN0 = 0,
    MATRIX_KEY_COLUMN1,
    MATRIX_KEY_COLUMN2,
    MATRIX_KEY_COLUMN3,

    MATRIX_KEY_COLUMN_CNT,

}key_column_t;


// matrix key
#define ROW_PIN  {0x24,0x25,0x02}

#define COLUMN_PIN {0x30,0x31,0x34,0x10}

typedef struct{
    TUYA_GPIO_NUM_E row[MATRIX_KEY_ROW_CNT];
    TUYA_GPIO_NUM_E column[MATRIX_KEY_COLUMN_CNT];

}matrix_key_gpio_t;

typedef struct{
    uint8_t init;

    uint8_t row;
    uint8_t flag;

    uint8_t realValue;
    uint8_t value;

}matrix_key_handle_t;





typedef enum {
    TOUCH_ACTIVE_MODE,  //!< init/default mode
    TOUCH_WAKE_MODE,    //!< wake up mode
    TOUCH_SLEEP_MODE,   //!< sleep mode
} TOUCH_RUNING_MODE;

typedef enum {
    TOUCH_SCANED_KEY_EVENT = 1,
    TOUCH_EXIT_SLEEP_EVENT,
    TOUCH_INTO_SLEEP_EVENT,
    TOUCH_IRQ_EVENT,
    TOUCH_UNIFIED_MODIFY_SENSITIVITY_EVENT,
} ENUM_TOUCH_SCHED_EVENTS;

/***********************************************************************
 ********************* struct ******************************************
 **********************************************************************/
#pragma pack(1)
typedef struct {
    UINT8_T touch_type;

    UINT8_T channle_nums;           //!< touch channel numbers, default is 12
    BOOL_T  independent_sensitivity;//!< touch sensitivity is unified or independent.
    UINT8_T arg_sensitivity[16];    //!< touch all channels sensitivity.
} touch_common_paras_t;
#pragma pack()

typedef struct {
    UINT8_T key_press_value;
    UINT8_T key_long_press_stu;
} pwd_msg_t;

typedef OPERATE_RET (*touch_send_msg_to_app)(pwd_msg_t *);

/***********************************************************************
 ********************* variable ****************************************
 **********************************************************************/


/***********************************************************************
 ********************* function ****************************************
 **********************************************************************/
/**
 * @brief tdd_touch_drv_init
 *
 * @param[in] cb: cb
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tdd_touch_drv_init(touch_send_msg_to_app cb);

/**
 * @brief tdd_touch_into_sleep_immediately
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tdd_touch_into_sleep_immediately(VOID_T);

/**
 * @brief tdd_touch_exit_sleep_immediately
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tdd_touch_exit_sleep_immediately(VOID_T);


#ifdef __cplusplus
}
#endif

#endif /* __TDD_TOUCH_TSM12M_H__ */

