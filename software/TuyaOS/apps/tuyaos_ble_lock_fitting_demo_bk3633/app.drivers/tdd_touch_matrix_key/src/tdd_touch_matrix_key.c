/**
 * @file tdd_touch_matrix_key.c
 * @brief 触摸/按键驱动实现
 *
 *   通过 configUSE_TOUCH_GTX314L 选择:
 *     1 = GTX314L (Si314) I2C 触摸芯片 —— 见下文 "GTX314L I2C 分支"
 *     0 = 原有矩阵键盘扫描            —— 见 "矩阵键盘扫描分支"
 *
 * @version 1.1
 * @date 2026-12-16
 */
#include "uart.h"
#include "tdd_touch_matrix_key.h"
#include "tal_sw_timer.h"
#include "tal_memory.h"
#include "tkl_system.h"
#include "tkl_memory.h"
#include "tkl_gpio.h"
#include "tkl_i2c.h"
#include "tal_log.h"
#include "tuya_ble_api.h"
#include "BK3633_RegList.h"
#include "gpio.h"

/***********************************************************************
 ********************* common ******************************************
 **********************************************************************/
#define TDD_TOUCH_LOG_DEBUG_ENABLE      ( 1 )

#define TDD_TOUCH_LOGI(...)             TAL_PR_INFO(__VA_ARGS__)
#define TDD_TOUCH_LOGE(...)             TAL_PR_ERR(__VA_ARGS__)

#if (TDD_TOUCH_LOG_DEBUG_ENABLE)
#define TDD_TOUCH_LOGD(...)             TAL_PR_DEBUG(__VA_ARGS__)
#else
#define TDD_TOUCH_LOGD(...)
#endif

#ifndef KEY_VALUE_TAB
#define KEY_VALUE_TAB                TOUCH_KEY_VALUE_TAB
#endif

STATIC touch_send_msg_to_app touch_send_msg_to_app_cb = NULL;

/***********************************************************************
 ********************* 事件调度 (两分支共用) ***************************
 **********************************************************************/
STATIC INT32_T tdd_touch_sched_event_send_only_evt(INT32_T sched_event)
{
    tuya_ble_custom_evt_t custom_evt;
    custom_evt.evt_id = sched_event;
    custom_evt.data = NULL;
    custom_evt.custom_event_handler = NULL;   // 由各分支实现
    return tuya_ble_custom_event_send(custom_evt);
}

STATIC INT32_T tdd_touch_sched_event_post_with_data(INT32_T sched_event, UINT8_T *data, UINT16_T len)
{
    tuya_ble_custom_evt_t custom_evt;
    UINT8_T *custom_data = tal_malloc(len);
    if (custom_data == NULL) {
        return OPRT_MALLOC_FAILED;
    }
    memcpy(custom_data, data, len);
    custom_evt.evt_id = sched_event;
    custom_evt.data = custom_data;
    custom_evt.custom_event_handler = NULL;
    return tuya_ble_custom_event_send(custom_evt);
}

/* =================================================================
 *          configUSE_TOUCH_GTX314L = 1  —— GTX314L I2C 触摸芯片
 * ================================================================= */
#if (configUSE_TOUCH_GTX314L)

/* -------------------------------------------------------------------
 *  软件 I2C bit-bang (BK3633 硬件 I2C 驱动不支持动态 GPIO)
 *
 *  注意: beken 原生 gpio_set()/gpio_config()/gpio_get_input()
 *        使用 beken gpio_id (hex 格式, 如 P30 = 0x30),
 *        不是 tuya 的 TUYA_GPIO_NUM 十进制值!
 * ------------------------------------------------------------------- */
// beken gpio_id: P30=0x30, P31=0x31, P32=0x32, P10=0x10
#define I2C_SCL_GPIO        ( 0x31 )   // P31 (TOUCH_I2C_SCL_PIN_ID)
#define I2C_SDA_GPIO        ( 0x32 )   // P32 (TOUCH_I2C_SDA_PIN_ID)
#define I2C_DELAY()         tkl_system_delay(1)

#define I2C_SCL_HIGH()      gpio_set(I2C_SCL_GPIO, TUYA_GPIO_LEVEL_HIGH)
#define I2C_SCL_LOW()       gpio_set(I2C_SCL_GPIO, TUYA_GPIO_LEVEL_LOW)
#define I2C_SDA_HIGH()      gpio_set(I2C_SDA_GPIO, TUYA_GPIO_LEVEL_HIGH)
#define I2C_SDA_LOW()       gpio_set(I2C_SDA_GPIO, TUYA_GPIO_LEVEL_LOW)
#define I2C_SDA_READ()      (gpio_get_input(I2C_SDA_GPIO) == TUYA_GPIO_LEVEL_HIGH)

STATIC VOID_T s_i2c_start(VOID_T)
{
    gpio_config(I2C_SCL_GPIO, OUTPUT, PULL_HIGH);
    gpio_config(I2C_SDA_GPIO, OUTPUT, PULL_HIGH);
    I2C_SDA_HIGH();
    I2C_SCL_HIGH();
    I2C_DELAY();
    I2C_SDA_LOW();
    I2C_DELAY();
    I2C_SCL_LOW();
}

STATIC VOID_T s_i2c_stop(VOID_T)
{
    gpio_config(I2C_SCL_GPIO, OUTPUT, PULL_HIGH);
    gpio_config(I2C_SDA_GPIO, OUTPUT, PULL_HIGH);
    I2C_SDA_LOW();
    I2C_SCL_LOW();
    I2C_DELAY();
    I2C_SCL_HIGH();
    I2C_DELAY();
    I2C_SDA_HIGH();
    I2C_DELAY();
}

STATIC VOID_T s_i2c_send_byte(UINT8_T data)
{
    gpio_config(I2C_SCL_GPIO, OUTPUT, PULL_HIGH);
    gpio_config(I2C_SDA_GPIO, OUTPUT, PULL_HIGH);
    for (INT8_T i = 7; i >= 0; i--) {
        if (data & (1 << i))
            I2C_SDA_HIGH();
        else
            I2C_SDA_LOW();
        I2C_DELAY();
        I2C_SCL_HIGH();
        I2C_DELAY();
        I2C_SCL_LOW();
    }
    // ACK
    gpio_config(I2C_SDA_GPIO, INPUT, PULL_HIGH);
    I2C_SDA_HIGH();
    I2C_DELAY();
    I2C_SCL_HIGH();
    I2C_DELAY();
    I2C_SCL_LOW();
    gpio_config(I2C_SDA_GPIO, OUTPUT, PULL_HIGH);
}

STATIC UINT8_T s_i2c_read_byte(VOID_T)
{
    UINT8_T data = 0;
    gpio_config(I2C_SCL_GPIO, OUTPUT, PULL_HIGH);
    gpio_config(I2C_SDA_GPIO, INPUT, PULL_HIGH);
    I2C_SDA_HIGH();
    for (INT8_T i = 7; i >= 0; i--) {
        I2C_SCL_HIGH();
        I2C_DELAY();
        if (I2C_SDA_READ())
            data |= (1 << i);
        I2C_SCL_LOW();
        I2C_DELAY();
    }
    // NACK
    gpio_config(I2C_SDA_GPIO, OUTPUT, PULL_HIGH);
    I2C_SDA_HIGH();
    I2C_DELAY();
    I2C_SCL_HIGH();
    I2C_DELAY();
    I2C_SCL_LOW();
    return data;
}

/* -------------------------------------------------------------------
 *  GTX314L 寄存器读写
 * ------------------------------------------------------------------- */
STATIC VOID_T s_gtx_write_reg(UINT8_T reg, UINT8_T val)
{
    s_i2c_start();
    s_i2c_send_byte(TOUCH_I2C_ADDR);     // 0xB0
    s_i2c_send_byte(reg);
    s_i2c_send_byte(val);
    s_i2c_stop();
}

STATIC UINT8_T s_gtx_read_reg(UINT8_T reg)
{
    s_i2c_start();
    s_i2c_send_byte(TOUCH_I2C_ADDR);
    s_i2c_send_byte(reg);
    s_i2c_start();                        // repeated start
    s_i2c_send_byte(TOUCH_I2C_ADDR | 1);  // 0xB1
    UINT8_T val = s_i2c_read_byte();
    s_i2c_stop();
    return val;
}

STATIC VOID_T s_gtx_read_multi(UINT8_T reg_start, UINT8_T *buf, UINT8_T len)
{
    s_i2c_start();
    s_i2c_send_byte(TOUCH_I2C_ADDR);
    s_i2c_send_byte(reg_start);
    s_i2c_start();
    s_i2c_send_byte(TOUCH_I2C_ADDR | 1);
    for (UINT8_T i = 0; i < len; i++) {
        buf[i] = s_i2c_read_byte();
    }
    s_i2c_stop();
}

/* -------------------------------------------------------------------
 *  GTX314L 初始化
 * ------------------------------------------------------------------- */
#define KEY_SCAN_PERIOD_MS              ( 20 )
#define TOUCH_DEBOUNCE_COUNT            ( 2 )

STATIC TIMER_ID sg_touch_scan_timer = NULL;
STATIC BOOL_T s_touch_sleep_state = TRUE;

// 按键扫描状态
STATIC UINT8_T  s_last_pressed_idx = KEY_NULL;
STATIC UINT16_T s_press_countdown  = 0;   // 长按倒计时 (循环次数)
STATIC UINT16_T s_long_press_cnt   = 0;
STATIC UINT16_T s_no_key_count     = 0;

STATIC VOID_T s_gtx_irq_handler(VOID_T *args);

STATIC VOID_T s_gtx_hw_reset(VOID_T)
{
    TUYA_GPIO_BASE_CFG_T cfg = {
        .mode   = TUYA_GPIO_PUSH_PULL,
        .direct = TUYA_GPIO_OUTPUT,
        .level  = TUYA_GPIO_LEVEL_HIGH,
    };
    tkl_gpio_init(TOUCH_RST_PIN_ID, &cfg);
    tkl_gpio_write(TOUCH_RST_PIN_ID, TUYA_GPIO_LEVEL_LOW);
    tkl_system_delay(10);
    tkl_gpio_write(TOUCH_RST_PIN_ID, TUYA_GPIO_LEVEL_HIGH);
    tkl_system_delay(600);    // 数据手册: tI2C ≥ 500ms
}

STATIC OPERATE_RET s_gtx_config_chip(VOID_T)
{
    // 解锁写保护
    s_gtx_write_reg(TOUCH_REG_WRITE_PROTECT, 0x5A);
    tkl_system_delay(2);

    // 通道使能: SIN3~SIN14 (排除 SIN1/SIN2)
    s_gtx_write_reg(TOUCH_REG_CH_EN1, GTX314L_CH_EN1_VALUE);   // 0xFC
    s_gtx_write_reg(TOUCH_REG_CH_EN2, GTX314L_CH_EN2_VALUE);   // 0x3F
    tkl_system_delay(2);

    // 灵敏度 SIN3~SIN14 (寄存器 0x22~0x2D, 共 12 个)
    for (UINT8_T i = 0; i < TOUCH_CHANNEL_NUM; i++) {
        s_gtx_write_reg(TOUCH_REG_SENS_BASE + 2 + i, TOUCH_SENSITIVITY_DEFAULT);
    }
    tkl_system_delay(2);

    // INT 模式: 脉冲 + 多点触摸 (默认 0x11, 保持)
    s_gtx_write_reg(TOUCH_REG_INT_MODE, 0x11);
    tkl_system_delay(2);

    // 退出休眠, 进入操作模式
    s_gtx_write_reg(TOUCH_REG_SOFT_RST, 0x00);
    tkl_system_delay(10);

    // 读 ID 验证 (应为 0xB0)
    UINT8_T chip_id = s_gtx_read_reg(TOUCH_REG_CHIP_ID);
    TDD_TOUCH_LOGI("GTX314L chip ID = 0x%02X", chip_id);
    if (chip_id != 0xB0) {
        TDD_TOUCH_LOGE("GTX314L ID mismatch, expect 0xB0");
        return OPRT_NOT_FOUND;
    }
    return OPRT_OK;
}

STATIC VOID_T s_gtx_irq_config(VOID_T)
{
    TUYA_GPIO_BASE_CFG_T gpio_cfg = {
        .mode   = TUYA_GPIO_PULLUP,
        .direct = TUYA_GPIO_INPUT,
        .level  = TUYA_GPIO_LEVEL_HIGH,
    };
    TUYA_GPIO_IRQ_T irq_cfg = {
        .mode = TUYA_GPIO_IRQ_FALL,    // INT 低脉冲触发
        .cb   = s_gtx_irq_handler,
        .arg  = NULL,
    };
    tkl_gpio_init(TOUCH_INT_PIN_ID, &gpio_cfg);
    tkl_gpio_irq_init(TOUCH_INT_PIN_ID, &irq_cfg);
    tkl_gpio_irq_enable(TOUCH_INT_PIN_ID);
}

STATIC VOID_T s_gtx_scan_timer_start(VOID_T)
{
    if (sg_touch_scan_timer == NULL) {
        tal_sw_timer_create(NULL, NULL, &sg_touch_scan_timer);
    }
    tal_sw_timer_start(sg_touch_scan_timer, KEY_SCAN_PERIOD_MS, TAL_TIMER_CYCLE);
}

STATIC VOID_T s_gtx_scan_timer_stop(VOID_T)
{
    if (sg_touch_scan_timer != NULL) {
        tal_sw_timer_stop(sg_touch_scan_timer);
    }
}

/* -------------------------------------------------------------------
 *  触摸状态读取 + 按键判定
 * ------------------------------------------------------------------- */
// 返回 SIN1~SIN14 哪个被按下, 0xFF 表示无
STATIC UINT8_T s_gtx_read_pressed_channel(VOID_T)
{
    UINT8_T out1 = s_gtx_read_reg(TOUCH_REG_TOUCH_OUT1);
    UINT8_T out2 = s_gtx_read_reg(TOUCH_REG_TOUCH_OUT2);

    // SIN1~SIN8 在 out1 bit0~7
    for (UINT8_T i = 0; i < 8; i++) {
        if (out1 & (1 << i)) return (i + 1);   // SIN编号 = bit+1
    }
    // SIN9~SIN14 在 out2 bit0~5
    for (UINT8_T i = 0; i < 6; i++) {
        if (out2 & (1 << i)) return (8 + i + 1);
    }
    return KEY_NULL;
}

// SIN编号 → 逻辑索引 (0~11), SIN1/SIN2 除外
STATIC UINT8_T s_sin_to_idx(UINT8_T sin)
{
    if (sin >= 3 && sin <= 14) return (sin - 3);
    return KEY_NULL;
}

STATIC VOID_T s_gtx_detect_key(VOID_T)
{
    UINT8_T sin = s_gtx_read_pressed_channel();
    UINT8_T idx = s_sin_to_idx(sin);

    tkl_system_delay(2);   // 防止刚进入就反复触发

    if (idx == KEY_NULL) {
        // 没有触摸
        if (s_press_countdown > 0) {
            // 从按下变释放
            if (s_long_press_cnt > 0) {
                // 长按完成, 发送一次短按 (释放)
            } else if (s_no_key_count > TOUCH_DEBOUNCE_COUNT) {
                // 短按释放
            }
            s_press_countdown = 0;
            s_long_press_cnt = 0;
            s_no_key_count = 0;
            s_last_pressed_idx = KEY_NULL;
        }
        return;
    }

    // 有触摸
    if (s_press_countdown == 0) {
        // 首次检测到
        s_last_pressed_idx = idx;
        s_press_countdown  = TOUCH_LONG_PRESS_TIME_MS / KEY_SCAN_PERIOD_MS;
        s_no_key_count     = 0;
        return;
    }

    if (idx == s_last_pressed_idx) {
        // 持续按压, 计时
        s_no_key_count++;
        if (s_press_countdown > 0) s_press_countdown--;

        // 连续消抖确认, 发送短按
        if (s_no_key_count == TOUCH_DEBOUNCE_COUNT) {
            // 立即确认一次按键
            const UINT8_T key_tab[] = TOUCH_KEY_VALUE_TAB;
            if (idx < TOUCH_CHANNEL_NUM && touch_send_msg_to_app_cb != NULL) {
                pwd_msg_t msg = {0};
                msg.key_press_value = key_tab[idx];
                touch_send_msg_to_app_cb(&msg);
                TDD_TOUCH_LOGD("GTX314L short press idx=%d key=%d", idx, msg.key_press_value);
            }
        }

        // 长按判定
        if (s_press_countdown == 0 && s_long_press_cnt == 0) {
            s_long_press_cnt = 1;
            const UINT8_T key_tab[] = TOUCH_KEY_VALUE_TAB;
            if (idx < TOUCH_CHANNEL_NUM && touch_send_msg_to_app_cb != NULL) {
                pwd_msg_t msg = {0};
                msg.key_press_value = key_tab[idx] | 0x80;
                msg.key_long_press_stu = 1;
                touch_send_msg_to_app_cb(&msg);
                TDD_TOUCH_LOGD("GTX314L long press idx=%d key=%d", idx, msg.key_press_value);
            }
        }
    }
}

/* -------------------------------------------------------------------
 *  IRQ / 扫描定时器
 * ------------------------------------------------------------------- */
STATIC VOID_T s_gtx_irq_handler(VOID_T *args)
{
    TUYA_GPIO_LEVEL_E level;
    tkl_gpio_read(TOUCH_INT_PIN_ID, &level);
    if (level == 0) {
        TDD_TOUCH_LOGD("GTX314L IRQ fired");
#if (configSUPORT_SLEEP_MODE)
        extern OPERATE_RET tuya_sleep_wakeup_handler(BOOL_T is_irq_context_env);
        if (s_touch_sleep_state) tuya_sleep_wakeup_handler(TRUE);
#endif
        s_gtx_detect_key();
    }
}

/* -------------------------------------------------------------------
 *  休眠 / 唤醒
 * ------------------------------------------------------------------- */
STATIC VOID_T s_gtx_enter_sleep(VOID_T)
{
    // 配置 INT 为电平中断 (低电平保持, 用于 MCU 唤醒)
    s_gtx_write_reg(TOUCH_REG_WRITE_PROTECT, 0x5A);
    tkl_system_delay(1);
    s_gtx_write_reg(TOUCH_REG_INT_MODE, 0x10);   // INT_MODE=1 电平模式
    tkl_system_delay(1);

    // 进入软件休眠
    s_gtx_write_reg(TOUCH_REG_SOFT_RST, 0x01);
    tkl_system_delay(2);

    s_gtx_scan_timer_stop();
    s_touch_sleep_state = TRUE;
    TDD_TOUCH_LOGI("GTX314L enter sleep");
}

STATIC VOID_T s_gtx_exit_sleep(VOID_T)
{
    // 退出软件休眠
    s_gtx_write_reg(TOUCH_REG_SOFT_RST, 0x00);
    tkl_system_delay(10);

    // INT 改回脉冲模式
    s_gtx_write_reg(TOUCH_REG_WRITE_PROTECT, 0x5A);
    tkl_system_delay(1);
    s_gtx_write_reg(TOUCH_REG_INT_MODE, 0x11);
    tkl_system_delay(1);

    // 重新校准
    s_gtx_write_reg(TOUCH_REG_MON_RST, 0x00);   // 清除复位标志
    tkl_system_delay(10);

    // 重置按键状态
    s_last_pressed_idx = KEY_NULL;
    s_press_countdown = 0;
    s_long_press_cnt = 0;
    s_no_key_count = 0;

    s_gtx_scan_timer_start();
    s_touch_sleep_state = FALSE;
    TDD_TOUCH_LOGI("GTX314L exit sleep");
}

/* -------------------------------------------------------------------
 *  对外 API
 * ------------------------------------------------------------------- */
OPERATE_RET tdd_touch_drv_init(touch_send_msg_to_app cb)
{
    OPERATE_RET ret;
    touch_send_msg_to_app_cb = cb;

    s_gtx_hw_reset();
    tkl_system_delay(50);

    ret = s_gtx_config_chip();
    if (ret != OPRT_OK) {
        TDD_TOUCH_LOGE("GTX314L config failed: %d", ret);
        return ret;
    }

    s_gtx_irq_config();
    s_gtx_scan_timer_start();
    s_touch_sleep_state = FALSE;

    TDD_TOUCH_LOGI("GTX314L init ok (12 ch: SIN3~SIN14)");
    return OPRT_OK;
}

OPERATE_RET tdd_touch_drv_init_enhanced(touch_common_paras_t *param, touch_send_msg_to_app cb)
{
    (void)param;
    return tdd_touch_drv_init(cb);
}

OPERATE_RET tdd_touch_into_sleep_immediately(VOID_T)
{
    if (!s_touch_sleep_state) s_gtx_enter_sleep();
    return OPRT_OK;
}

OPERATE_RET tdd_touch_exit_sleep_immediately(VOID_T)
{
    if (s_touch_sleep_state) s_gtx_exit_sleep();
    return OPRT_OK;
}


/* =================================================================
 *          configUSE_TOUCH_GTX314L = 0  —— 矩阵键盘扫描
 * ================================================================= */
#else  /* #elif 保留原矩阵键盘代码, 未做改动 */

typedef struct {
    TUYA_GPIO_NUM_E     pin_id;
    TUYA_GPIO_MODE_E    pin_mode;
} button_sensor_mapping_t;

#define KEY_VALUE_TAB                {KEY_OK_1, KEY_NUM_7, KEY_NUM_5, KEY_NUM_1, \
                                         KEY_NUM_0, KEY_NUM_9, KEY_NUM_4, KEY_NUM_3, \
                                         KEY_OK_2, KEY_NUM_8, KEY_NUM_6, KEY_NUM_2}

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

}key_value_t;

static const matrix_key_gpio_t matrix_key_gpio = {ROW_PIN, COLUMN_PIN};
static const uint8_t keyValueTab[] = KEY_VALUE_TAB;
static matrix_key_handle_t matrixKeyHandle;
VOID_T tdd_touch_irq_interrupt_handler(VOID_T *args);
TUYA_GPIO_IRQ_T bs_irq_cfg = {
        .mode = TUYA_GPIO_IRQ_FALL,
        .cb = tdd_touch_irq_interrupt_handler,
        .arg = NULL,
    };
button_sensor_mapping_t keyboard_pins_mapping[MATRIX_KEY_COLUMN_CNT] = {
    {TUYA_GPIO_NUM_30, TUYA_GPIO_PULLUP},
    {TUYA_GPIO_NUM_31, TUYA_GPIO_PULLUP},
    {TUYA_GPIO_NUM_34, TUYA_GPIO_PULLUP},
    {TUYA_GPIO_NUM_10, TUYA_GPIO_PULLUP},
};

#define SET_ROW_HIGH(X)         		        {gpio_set(matrix_key_gpio.row[X], TUYA_GPIO_LEVEL_HIGH);}
#define CLR_ROW_LOW(X)          		        {gpio_set(matrix_key_gpio.row[X], TUYA_GPIO_LEVEL_LOW);}

#define SET_COLUMN_HIGH(Y)         		        {gpio_set(matrix_key_gpio.column[Y], TUYA_GPIO_LEVEL_HIGH);}
#define CLR_COLUMN_LOW(Y)          		        {gpio_set(matrix_key_gpio.column[Y], TUYA_GPIO_LEVEL_LOW);}

#define ROW_PIN_INIT(X)                        {gpio_config(matrix_key_gpio.row[X], OUTPUT, PULL_HIGH);SET_ROW_HIGH(X);}

#define COLUMN_PIN_INIT(X)                      {gpio_config(matrix_key_gpio.column[X], INPUT, PULL_HIGH);}

#define MATRIX_KEY_COLUMN_INT_ENABLE(Y)         {bs_irq_cfg.arg = &keyboard_pins_mapping[Y];\
                                                    tkl_gpio_irq_init(keyboard_pins_mapping[Y].pin_id, &bs_irq_cfg);\
                                                    tkl_gpio_irq_enable(keyboard_pins_mapping[Y].pin_id);}

#define MATRIX_KEY_COLUMN_INT_DISABLE(Y)        {tkl_gpio_irq_disable(keyboard_pins_mapping[Y].pin_id);}

#define KEY_SCAN_PERIOD                 ( 15 )
#define LONG_PRESS_TIME                 ( 2000 )

STATIC TIMER_ID sg_touch_period_scan_timer_id = NULL;
STATIC BOOL_T touch_sleep_state = TRUE;

STATIC VOID_T __touch_period_scan_timeout_handler(TIMER_ID timer_id, VOID_T *arg);

STATIC INT32_T tdd_touch_sched_event_send_only_evt(INT32_T sched_event)
{
    tuya_ble_custom_evt_t custom_evt;

    custom_evt.evt_id = sched_event;
    custom_evt.data = NULL;
    custom_evt.custom_event_handler = touch_sched_event_handler;

    return tuya_ble_custom_event_send(custom_evt);
}

STATIC INT32_T tdd_touch_sched_event_post_with_data(INT32_T sched_event, UINT8_T *data, UINT16_T len)
{
    tuya_ble_custom_evt_t custom_evt;

    UINT8_T *custom_data = tal_malloc(len);
    if (custom_data == NULL) {
        return OPRT_MALLOC_FAILED;
    }

    memcpy(custom_data, data, len);

    custom_evt.evt_id = sched_event;
    custom_evt.data = custom_data;
    custom_evt.custom_event_handler = touch_sched_event_handler;

    return tuya_ble_custom_event_send(custom_evt);
}

STATIC VOID_T __touch_period_scan_timeout_handler(TIMER_ID timer_id, VOID_T *arg)
{
    tdd_touch_sched_event_send_only_evt(TOUCH_SCANED_KEY_EVENT);
}

STATIC VOID_T touch_scan_key_timer_reset(UINT32_T ticks)
{
    if (sg_touch_period_scan_timer_id == NULL) {
        tal_sw_timer_create(__touch_period_scan_timeout_handler, NULL, &sg_touch_period_scan_timer_id);
    }

    if (sg_touch_period_scan_timer_id != NULL) {
        tal_sw_timer_start(sg_touch_period_scan_timer_id, ticks, TAL_TIMER_CYCLE);
    }
}

STATIC VOID_T touch_scan_key_timer_stop(VOID_T)
{
    if (sg_touch_period_scan_timer_id != NULL) {
        tal_sw_timer_stop(sg_touch_period_scan_timer_id);
    }
}

STATIC UINT8_T touch_read_press_key(VOID_T)
{
    uint8_t col;
    uint8_t id;

    for (col = 0; col < MATRIX_KEY_COLUMN_CNT; col++)
    {
        if ((gpio_get_input(matrix_key_gpio.column[col]) == 0))
        {
            id = (matrixKeyHandle.row * MATRIX_KEY_COLUMN_CNT) + col;
            if(id < KEY_CNT)
            {
                matrixKeyHandle.realValue = keyValueTab[id];
                matrixKeyHandle.flag = true;
            }
            TDD_TOUCH_LOGD("matrixKeyHandle.realValue:%d",matrixKeyHandle.realValue);
        }
    }

    SET_ROW_HIGH(matrixKeyHandle.row);
    matrixKeyHandle.row++;
    if (matrixKeyHandle.row >= MATRIX_KEY_ROW_CNT)
    {
        if (matrixKeyHandle.flag)
        {
            matrixKeyHandle.value = matrixKeyHandle.realValue;
        }
        else
        {
            matrixKeyHandle.value = KEY_NULL;
        }

        matrixKeyHandle.row = 0;
        matrixKeyHandle.flag = false;
    }
    CLR_ROW_LOW(matrixKeyHandle.row);
    return matrixKeyHandle.value;
}

static void matrixKeyGpioInit(void)
{
    uint8_t i;
    for (i = 0; i < MATRIX_KEY_ROW_CNT; i++)
    {
        ROW_PIN_INIT(i);
    }
    for (i = 0; i < MATRIX_KEY_COLUMN_CNT; i++)
    {
        COLUMN_PIN_INIT(i);
        MATRIX_KEY_COLUMN_INT_DISABLE(i);
    }
    CLR_ROW_LOW(MATRIX_KEY_ROW0);
}

static void matrixKeyInit(void)
{
    matrixKeyGpioInit();
    matrixKeyHandle.row = MATRIX_KEY_ROW0;
    matrixKeyHandle.flag = false;
    matrixKeyHandle.realValue = KEY_NULL;
    matrixKeyHandle.value = KEY_NULL;
    matrixKeyHandle.init = false;
}

static void matrixKeyConfigSleep(void)
{
    uint8_t i;

    matrixKeyHandle.init = 0xFF;

    for (i = 0; i < MATRIX_KEY_ROW_CNT; i++)
    {
        CLR_ROW_LOW(i);
    }

    for (i = 0; i < MATRIX_KEY_COLUMN_CNT; i++)
    {
        MATRIX_KEY_COLUMN_INT_ENABLE(i);
    }
}

VOID_T touch_into_sleep_mode(VOID_T)
{
    matrixKeyConfigSleep();
    TDD_TOUCH_LOGD("touch sleep down");
}

STATIC UINT8_T  pre_valid_key = 0xff, pre_temp_key = 0xff;

VOID_T touch_exit_sleep_mode(VOID_T)
{
    matrixKeyInit();
    pre_valid_key = 0xff;
    TDD_TOUCH_LOGD("touch wake up");
}

VOID_T tdd_touch_irq_interrupt_handler(VOID_T *args)
{
    TUYA_GPIO_LEVEL_E gpio_level;
    button_sensor_mapping_t *bs = (button_sensor_mapping_t *)args;
    tkl_system_delay(5);
    tkl_gpio_read(bs->pin_id, &gpio_level);
    TDD_TOUCH_LOGD("touch irq, sleep state: %d ,gpio[%d]", touch_sleep_state, gpio_level);
    if (touch_sleep_state != FALSE && gpio_level == 0) {
#if (configSUPORT_SLEEP_MODE)
        extern OPERATE_RET tuya_sleep_wakeup_handler(BOOL_T is_irq_context_env);
        tuya_sleep_wakeup_handler(TRUE);
#endif
        tdd_touch_sched_event_send_only_evt(TOUCH_IRQ_EVENT);
    }
}

STATIC UINT8_T touch_read_key_comfirm(UINT8_T temp_key_val)
{
    STATIC UINT16_T  normal_key_count = 0;
    STATIC UINT16_T  no_key_count = 0;

    STATIC UINT8_T key_long_stu = 0;
    UINT8_T result = 0xff;
    if(matrixKeyHandle.row)return result;

    if (temp_key_val == 0xff) {
        no_key_count++;
        if (no_key_count > 3) {
            pre_valid_key = 0xff;
            no_key_count = 0;
        }
        pre_temp_key = 0xff;
        normal_key_count = 0;
        key_long_stu = 0;
        return 0xff;
    }

    no_key_count = 0;
    if (temp_key_val != pre_temp_key) {
        pre_temp_key = temp_key_val;
        return 0xff;
    }

    if (normal_key_count < 0xffff)
        normal_key_count ++;

    if ((normal_key_count >= 1) && (pre_valid_key == 0xff)) {
        pre_valid_key = temp_key_val;
        TDD_TOUCH_LOGD("key short press: %d", pre_valid_key);
        return pre_valid_key;
    }
    if ((normal_key_count >= (LONG_PRESS_TIME/(KEY_SCAN_PERIOD*MATRIX_KEY_ROW_CNT))) &&(key_long_stu == 0)) {
        key_long_stu = 1;
        TDD_TOUCH_LOGD("key long press: %d", pre_valid_key);
        return (pre_valid_key|0x80);
    }

    return result;
}

STATIC VOID_T touch_sched_event_handler(INT32_T evt_id, VOID_T *data)
{
    UINT8_T key;
    if(evt_id != TOUCH_SCANED_KEY_EVENT)
        TDD_TOUCH_LOGD("touch sched event handler: %d", evt_id);
    switch (evt_id) {
        case TOUCH_IRQ_EVENT:
        case TOUCH_EXIT_SLEEP_EVENT: {
            if (touch_sleep_state) {
                touch_exit_sleep_mode();
                touch_scan_key_timer_reset(KEY_SCAN_PERIOD);
                touch_sleep_state = FALSE;
                TDD_TOUCH_LOGI("touch exit sleep");
            }

            if (evt_id == TOUCH_IRQ_EVENT) {
                key = touch_read_key_comfirm(touch_read_press_key());
                if (key != 0xFF) {
                    pwd_msg_t pwd_msg = {0};
                    pwd_msg.key_press_value = key;
                    if (touch_send_msg_to_app_cb != NULL)
                        touch_send_msg_to_app_cb(&pwd_msg);
                }
            }
        } break;

        case TOUCH_INTO_SLEEP_EVENT: {
            if (!touch_sleep_state) {
                touch_scan_key_timer_stop();
                touch_sleep_state = TRUE;
                touch_into_sleep_mode();
                TDD_TOUCH_LOGI("touch into sleep");
            }
        } break;

        case TOUCH_SCANED_KEY_EVENT:
            if (touch_sleep_state) {
                TDD_TOUCH_LOGE("touch scan event, but touch sleep!");
                break;
            }
            key = touch_read_key_comfirm(touch_read_press_key());

            if (key != 0xFF) {
                pwd_msg_t pwd_msg;
                pwd_msg.key_press_value = (key&0x7f);
                pwd_msg.key_long_press_stu = (key>>7);
#if (configSUPORT_SLEEP_MODE)
                extern OPERATE_RET tuya_sleep_wakeup_handler(BOOL_T is_irq_context_env);
                tuya_sleep_wakeup_handler(FALSE);
#endif
                if (touch_send_msg_to_app_cb != NULL)
                    touch_send_msg_to_app_cb(&pwd_msg);
            }
            break;

        default: {
        } break;
    }

    if (data != NULL) {
        tal_free((VOID_T*)data);
    }
}

OPERATE_RET tdd_touch_drv_init(touch_send_msg_to_app cb)
{
    matrixKeyInit();
    gpio_config(0x23, OUTPUT, PULL_HIGH);
    gpio_set(0x23,TUYA_GPIO_LEVEL_HIGH);
    touch_send_msg_to_app_cb = cb;
    tkl_system_delay(500);
    gpio_set(0x23,TUYA_GPIO_LEVEL_LOW);
    touch_into_sleep_mode();
    touch_sleep_state = TRUE;
    TDD_TOUCH_LOGI("touch chip init ok");
    return OPRT_OK;
}

OPERATE_RET tdd_touch_drv_init_enhanced(touch_common_paras_t *param, touch_send_msg_to_app cb)
{
    return OPRT_OK;
}

OPERATE_RET tdd_touch_into_sleep_immediately(VOID_T)
{
    touch_sched_event_handler(TOUCH_INTO_SLEEP_EVENT, NULL);
    return OPRT_OK;
}

OPERATE_RET tdd_touch_exit_sleep_immediately(VOID_T)
{
    return tdd_touch_sched_event_send_only_evt(TOUCH_EXIT_SLEEP_EVENT);
}

#endif /* #if (configUSE_TOUCH_GTX314L) / #else */
