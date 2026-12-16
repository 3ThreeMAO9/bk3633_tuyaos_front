/**
 * @file tdd_touch_matrix_key.h
 * @brief 触摸/按键驱动 — 支持矩阵键盘扫描 和 GTX314L I2C 触摸芯片
 *
 *   通过 app_config.h 中的 configUSE_TOUCH_GTX314L 选择硬件类型:
 *     1 = GTX314L (Si314) I2C 触摸芯片
 *     0 = 原有矩阵键盘扫描
 *
 * @version 1.1
 * @date 2026-12-16
 *
 * @copyright Copyright 2021-2023 Tuya Inc. All Rights Reserved.
 *
 */

#ifndef __TDD_TOUCH_DRV_H__
#define __TDD_TOUCH_DRV_H__

#include "tuya_cloud_types.h"
#include "tuya_error_code.h"
#include "board_config.h"

#ifdef __cplusplus
extern "C" {
#endif

/***********************************************************************
 ********************* constant ( macro and enum ) *********************
 **********************************************************************/

/* -------------------------------------------------------------------
 *           configUSE_TOUCH_GTX314L = 1  —— GTX314L I2C 触摸芯片
 * ------------------------------------------------------------------- */
#if (configUSE_TOUCH_GTX314L)

// ---- 通道配置 ----
// GTX314L 共 14 通道 (SIN1~SIN14), 启用 SIN3~SIN14 (排除 SIN1/SIN2)
#define TOUCH_CHANNEL_NUM               ( 12 )

// SINn 在状态寄存器中的 bit 位 (channel: 1~14)
#define GTX314L_SIN_BIT(channel)        ( 1 << ((channel) - 1) )

// ---- BK3633 硬件引脚 (原理图) ----
// TCH_RST=P30, TCH_SCL=P31, TCH_SDA=P32, TCH_IRQ=P10
#ifndef TOUCH_RST_PIN_ID
#define TOUCH_RST_PIN_ID                ( TUYA_GPIO_NUM_30 )
#endif

#ifndef TOUCH_I2C_SCL_PIN_ID
#define TOUCH_I2C_SCL_PIN_ID            ( TUYA_GPIO_NUM_31 )
#endif

#ifndef TOUCH_I2C_SDA_PIN_ID
#define TOUCH_I2C_SDA_PIN_ID            ( TUYA_GPIO_NUM_32 )
#endif

#ifndef TOUCH_INT_PIN_ID
#define TOUCH_INT_PIN_ID                ( TUYA_GPIO_NUM_10 )
#endif

// ---- GTX314L I2C 地址 ----
#define TOUCH_I2C_ADDR                  ( 0xB6 )   // 官方例程 DEV_SEL_GT14 = 0xB6

// ---- GTX314L 寄存器表 ----
#define TOUCH_REG_CHIP_ID               ( 0x01 )   // R, 固定 0xB0
#define TOUCH_REG_TOUCH_OUT1            ( 0x02 )   // R, SIN1~SIN8 触摸状态 (1=触摸中)
#define TOUCH_REG_TOUCH_OUT2            ( 0x03 )   // R, SIN9~SIN14 触摸状态
#define TOUCH_REG_CH_EN1                ( 0x04 )   // R/W, SIN1~SIN8 使能 (默认 0xFF)
#define TOUCH_REG_CH_EN2                ( 0x05 )   // R/W, SIN9~SIN14 使能 (默认 0x3F)
#define TOUCH_REG_MON_RST               ( 0x0A )   // R/W, 复位监控位
#define TOUCH_REG_SOFT_RST              ( 0x0B )   // R/W, 1=休眠, 0=操作模式
#define TOUCH_REG_I2C_PU_DIS            ( 0x0C )   // R/W, 0=使能内部上拉, 1=禁用
#define TOUCH_REG_WRITE_PROTECT         ( 0x0F )   // R/W, 0x5A=解锁, 其他=锁定
#define TOUCH_REG_INT_MODE              ( 0x10 )   // R/W, INT_MODE+MULTI_MODE
#define TOUCH_REG_CAL_TIME              ( 0x13 )   // R/W, 自动校准时间
#define TOUCH_REG_SEN_IDLE_TIME         ( 0x14 )   // R/W, 空闲时间 (低4bit)
#define TOUCH_REG_SEN_IDLE_TIME_SFX     ( 0x15 )   // R/W, 空闲时间后缀
#define TOUCH_REG_BUSY_TO_IDLE          ( 0x17 )   // R/W, busy→idle 时间 (默认 0x03)
#define TOUCH_REG_I2B_MODE              ( 0x18 )   // R/W, 自动/手动模式
#define TOUCH_REG_SENS_BASE             ( 0x20 )   // R/W, 灵敏度 SIN1~SIN14 (0x20~0x2D)
#define TOUCH_REG_RELOAD_MODE           ( 0x2E )   // R/W, 复位加载模式
#define TOUCH_REG_RELOAD_CMD            ( 0x2F )   // R/W, 保存=0x22, 重加载=0x44

// SIN3~SIN14 使能值
#define GTX314L_CH_EN1_VALUE            ( 0xFC )   // SIN3~SIN8 bit2~7=1
#define GTX314L_CH_EN2_VALUE            ( 0x3F )   // SIN9~SIN14 bit0~5=1 (默认值)

// 灵敏度默认值 (建议 0x0C~0x3F, 越小越灵敏)
#ifndef TOUCH_SENSITIVITY_DEFAULT
#define TOUCH_SENSITIVITY_DEFAULT       ( 0x0C )
#endif

// 长按判定时间 (ms)
#ifndef TOUCH_LONG_PRESS_TIME_MS
#define TOUCH_LONG_PRESS_TIME_MS        ( 2000 )
#endif


/* -------------------------------------------------------------------
 *           configUSE_TOUCH_GTX314L = 0  —— 矩阵键盘扫描 (默认)
 * ------------------------------------------------------------------- */
#else  // configUSE_TOUCH_GTX314L = 0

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
#define TOUCH_UNIFIED_SENSITIVITY       ( 8 )
#endif

#if (INDEPENDENCE_SENSITIVITY)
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

#define TOUCH_I2C_ADDR                      ( 0x68 )

/* TSM12M Register (原触摸芯片寄存器, 保留) */
#define TSM12M_REGISTER_SENS1               ( 0x02 )
#define TSM12M_REGISTER_SENS2               ( 0x03 )
#define TSM12M_REGISTER_SENS3               ( 0x04 )
#define TSM12M_REGISTER_SENS4               ( 0x05 )
#define TSM12M_REGISTER_SENS5               ( 0x06 )
#define TSM12M_REGISTER_SENS6               ( 0x07 )
#if (TOUCH_CHANNEL_NUM > 12)
#define TSM12M_REGISTER_SENS7               ( 0x22 )
#define TSM12M_REGISTER_SENS8               ( 0x23 )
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

// matrix key
typedef enum {
    MATRIX_KEY_ROW0 = 0,
    MATRIX_KEY_ROW1,
    MATRIX_KEY_ROW2,
    MATRIX_KEY_ROW_CNT,
} key_row_t;

typedef enum {
    MATRIX_KEY_COLUMN0 = 0,
    MATRIX_KEY_COLUMN1,
    MATRIX_KEY_COLUMN2,
    MATRIX_KEY_COLUMN3,
    MATRIX_KEY_COLUMN_CNT,
} key_column_t;

#define ROW_PIN                              {0x24, 0x25, 0x02}
#define COLUMN_PIN                          {0x30, 0x31, 0x34, 0x10}

typedef struct{
    TUYA_GPIO_NUM_E row[MATRIX_KEY_ROW_CNT];
    TUYA_GPIO_NUM_E column[MATRIX_KEY_COLUMN_CNT];
} matrix_key_gpio_t;

typedef struct{
    uint8_t init;
    uint8_t row;
    uint8_t flag;
    uint8_t realValue;
    uint8_t value;
} matrix_key_handle_t;

#endif /* #if / #else configUSE_TOUCH_GTX314L */

/* =================================================================
 *                  以下为两分支共用的公共定义
 * ================================================================= */

// 按键值枚举 (两分支通用)
typedef enum{
    KEY_NUM_0 = 0,
    KEY_NUM_1,
    KEY_NUM_2,
    KEY_NUM_3,
    KEY_NUM_4,
    KEY_NUM_5,
    KEY_NUM_6,
    KEY_NUM_7,
    KEY_NUM_8,
    KEY_NUM_9,
    KEY_OK_1,
    KEY_OK_2,

    KEY_CNT,
    KEY_LOCK,
    KEY_NULL = 0xFF,
} key_value_t;

// 默认按键值映射表 (两分支通用)
#ifndef TOUCH_KEY_VALUE_TAB
#define TOUCH_KEY_VALUE_TAB     {KEY_NUM_1, KEY_NUM_2, KEY_NUM_3, KEY_NUM_4, \
                                 KEY_NUM_5, KEY_NUM_6, KEY_NUM_7, KEY_NUM_8, \
                                 KEY_NUM_9, KEY_NUM_0, KEY_OK_1,   KEY_OK_2}
#endif

typedef enum {
    TOUCH_ACTIVE_MODE,
    TOUCH_WAKE_MODE,
    TOUCH_SLEEP_MODE,
} TOUCH_RUNING_MODE;

typedef enum {
    TOUCH_SCANED_KEY_EVENT = 1,
    TOUCH_EXIT_SLEEP_EVENT,
    TOUCH_INTO_SLEEP_EVENT,
    TOUCH_IRQ_EVENT,
    TOUCH_UNIFIED_MODIFY_SENSITIVITY_EVENT,
} ENUM_TOUCH_SCHED_EVENTS;

#pragma pack(1)
typedef struct {
    UINT8_T touch_type;
    UINT8_T channle_nums;
    BOOL_T  independent_sensitivity;
    UINT8_T arg_sensitivity[16];
} touch_common_paras_t;
#pragma pack()

typedef struct {
    UINT8_T key_press_value;
    UINT8_T key_long_press_stu;
} pwd_msg_t;

typedef OPERATE_RET (*touch_send_msg_to_app)(pwd_msg_t *);

/***********************************************************************
 ********************* function ****************************************
 **********************************************************************/
OPERATE_RET tdd_touch_drv_init(touch_send_msg_to_app cb);
OPERATE_RET tdd_touch_drv_init_enhanced(touch_common_paras_t *param, touch_send_msg_to_app cb);
OPERATE_RET tdd_touch_into_sleep_immediately(VOID_T);
OPERATE_RET tdd_touch_exit_sleep_immediately(VOID_T);


#ifdef __cplusplus
}
#endif

#endif /* __TDD_TOUCH_DRV_H__ */
