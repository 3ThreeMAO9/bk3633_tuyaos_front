/**
 * @file tdd_touch_matrix_key.c
 * @brief 触摸/按键驱动实现
 *
 *   通过 configUSE_TOUCH_GTX314L 选择:
 *     1 = GTX314L (Si314, GT14) I2C 触摸芯片 —— 参照官方 IIC_touch.c (DEV_SEL_GT14)
 *     0 = 原有矩阵键盘扫描
 *
 * @version 1.5
 * @date 2026-12-18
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
#include "tuya_ble_port.h"   // for tuya_ble_device_delay_us()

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

STATIC touch_send_msg_to_app touch_send_msg_to_app_cb = NULL;

/***********************************************************************
 ********************* 事件调度 (两分支共用) ***************************
 **********************************************************************/
STATIC INT32_T tdd_touch_sched_event_send_only_evt(INT32_T sched_event)
{
    tuya_ble_custom_evt_t custom_evt;
    custom_evt.evt_id = sched_event;
    custom_evt.data = NULL;
    custom_evt.custom_event_handler = NULL;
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
 *  软件 I2C bit-bang
 *  SCL = P31 (0x31),  SDA = P32 (0x32)
 * ------------------------------------------------------------------- */
#define I2C_SCL_GPIO        ( 0x31 )
#define I2C_SDA_GPIO        ( 0x32 )

#define SET_SCL_HIGH()      gpio_set(I2C_SCL_GPIO, TUYA_GPIO_LEVEL_HIGH)
#define SET_SCL_LOW()       gpio_set(I2C_SCL_GPIO, TUYA_GPIO_LEVEL_LOW)
#define SET_SDA_HIGH()      gpio_set(I2C_SDA_GPIO, TUYA_GPIO_LEVEL_HIGH)
#define SET_SDA_LOW()       gpio_set(I2C_SDA_GPIO, TUYA_GPIO_LEVEL_LOW)
#define READ_SDA()          (gpio_get_input(I2C_SDA_GPIO) == TUYA_GPIO_LEVEL_HIGH)
#define I2C_DELAY_US(x)     tuya_ble_device_delay_us(x)

/* I2C 地址: GTX314L (GT14) = 0xB6 (7-bit = 0x5B) */
#define IIC_TOUCH_ADDR      ( 0xB6 )
#define d_WRITE             ( 0 )
#define d_READ              ( 1 )
#define d_ACK               ( 0 )
#define d_NAK               ( 1 )

/* ---- I2C 时序函数 (严格对照官方例程) ---- */
STATIC VOID_T iic_start_touch(VOID_T)
{
    gpio_config(I2C_SCL_GPIO, OUTPUT, PULL_HIGH);
    gpio_config(I2C_SDA_GPIO, OUTPUT, PULL_HIGH);
    SET_SDA_HIGH();
    SET_SCL_HIGH();
    I2C_DELAY_US(5);
    SET_SDA_LOW();
    I2C_DELAY_US(5);
    SET_SCL_LOW();
    I2C_DELAY_US(5);
}

STATIC VOID_T iic_stop_touch(VOID_T)
{
    gpio_config(I2C_SCL_GPIO, OUTPUT, PULL_HIGH);
    gpio_config(I2C_SDA_GPIO, OUTPUT, PULL_HIGH);
    SET_SDA_LOW();
    SET_SCL_LOW();
    I2C_DELAY_US(5);
    SET_SCL_HIGH();
    I2C_DELAY_US(5);
    SET_SDA_HIGH();
    I2C_DELAY_US(5);
}

STATIC UINT8_T iic_get_ack_touch(VOID_T)
{
    // SCL 先 LOW: 从机必须在 SCL LOW 时拉 SDA 低 (I2C 规范)
    SET_SCL_LOW();
    I2C_DELAY_US(5);

    // SDA 切 INPUT, 等从机 ACK
    gpio_config(I2C_SDA_GPIO, INPUT, PULL_HIGH);
    SET_SDA_HIGH();
    I2C_DELAY_US(5);

    // SCL 上升沿采样 ACK
    SET_SCL_HIGH();
    I2C_DELAY_US(10);   // 等从机拉 SDA 稳定

    // 直接读 raw INPUT_VA, 绕过 gpio_get_input
    UINT8_T port = (I2C_SDA_GPIO & 0xf0) >> 4;
    UINT8_T pin  = I2C_SDA_GPIO & 0x0f;
    volatile UINT32_T *reg = (volatile UINT32_T *)(BASEADDR_GPIO + 4 * (port * 8 + pin));
    UINT8_T ack = (*reg & 1) ? d_NAK : d_ACK;

    SET_SCL_LOW();
    I2C_DELAY_US(5);

    return ack;
}

STATIC VOID_T iic_send_ack_touch(UINT8_T ack)
{
    gpio_config(I2C_SDA_GPIO, OUTPUT, PULL_HIGH);
    if (ack == d_ACK)
        SET_SDA_LOW();
    else
        SET_SDA_HIGH();
    I2C_DELAY_US(2);
    SET_SCL_HIGH();
    I2C_DELAY_US(5);
    SET_SCL_LOW();
    I2C_DELAY_US(2);
}

STATIC VOID_T iic_write_byte_touch(UINT8_T dat)
{
    gpio_config(I2C_SCL_GPIO, OUTPUT, PULL_HIGH);
    gpio_config(I2C_SDA_GPIO, OUTPUT, PULL_HIGH);
    for (INT8_T loop = 8; loop > 0; loop--) {
        if (dat & 0x80)
            SET_SDA_HIGH();
        else
            SET_SDA_LOW();
        I2C_DELAY_US(2);
        SET_SCL_HIGH();
        I2C_DELAY_US(5);
        SET_SCL_LOW();
        I2C_DELAY_US(2);
        dat <<= 1;
    }
}

STATIC UINT8_T iic_read_byte_touch(VOID_T)
{
    UINT8_T ret = 0;
    gpio_config(I2C_SCL_GPIO, OUTPUT, PULL_HIGH);
    gpio_config(I2C_SDA_GPIO, INPUT, PULL_HIGH);
    SET_SDA_HIGH();
    for (INT8_T loop = 8; loop > 0; loop--) {
        I2C_DELAY_US(2);
        SET_SCL_HIGH();
        I2C_DELAY_US(2);
        ret <<= 1;
        if (READ_SDA()) ret |= 1;
        SET_SCL_LOW();
        I2C_DELAY_US(5);
    }
    return ret;
}

/** 写寄存器地址的多字节写入 */
STATIC UINT8_T iic_page_write_touch(UINT8_T addr, UINT8_T *p_dat, INT8_T len)
{
    UINT8_T ack;
    iic_start_touch();
    iic_write_byte_touch(IIC_TOUCH_ADDR | d_WRITE);
    ack = iic_get_ack_touch();
    if (ack != d_ACK) { iic_stop_touch(); return 0; }

    iic_write_byte_touch(addr);
    ack = iic_get_ack_touch();
    if (ack != d_ACK) { iic_stop_touch(); return 0; }

    for (INT8_T i = 0; i < len; i++) {
        iic_write_byte_touch(p_dat[i]);
        ack = iic_get_ack_touch();
        if (ack != d_ACK) { iic_stop_touch(); return 0; }
    }
    iic_stop_touch();
    return 1;
}

/** 寄存器随机读 */
STATIC UINT8_T iic_random_read_touch(UINT8_T addr, UINT8_T *p_dat, INT8_T len)
{
    UINT8_T ack;
    iic_start_touch();
    iic_write_byte_touch(IIC_TOUCH_ADDR | d_WRITE);
    ack = iic_get_ack_touch();
    if (ack != d_ACK) { iic_stop_touch(); return 0; }

    iic_write_byte_touch(addr);
    ack = iic_get_ack_touch();
    if (ack != d_ACK) { iic_stop_touch(); return 0; }

    iic_start_touch();   // repeated start
    iic_write_byte_touch(IIC_TOUCH_ADDR | d_READ);
    ack = iic_get_ack_touch();
    if (ack != d_ACK) { iic_stop_touch(); return 0; }

    for (INT8_T i = 0; i < len; i++) {
        p_dat[i] = iic_read_byte_touch();
        if (i < (len - 1))
            iic_send_ack_touch(d_ACK);
        else
            iic_send_ack_touch(d_NAK);
    }
    iic_stop_touch();
    return 1;
}

STATIC INLINE VOID_T s_write_reg8(UINT8_T reg, UINT8_T val)
{
    iic_page_write_touch(reg, &val, 1);
}

/* -------------------------------------------------------------------
 *  GTX314L 初始化 (完全按 2.txt 能通版本)
 * ------------------------------------------------------------------- */
#ifndef TOUCH_DEFAULT_SENS
#define TOUCH_DEFAULT_SENS  ( 0x12 )
#endif
STATIC const UINT8_T s_default_sensity[16] = {
    TOUCH_DEFAULT_SENS, TOUCH_DEFAULT_SENS, TOUCH_DEFAULT_SENS, TOUCH_DEFAULT_SENS,
    TOUCH_DEFAULT_SENS, TOUCH_DEFAULT_SENS, TOUCH_DEFAULT_SENS, TOUCH_DEFAULT_SENS,
    TOUCH_DEFAULT_SENS, TOUCH_DEFAULT_SENS, TOUCH_DEFAULT_SENS, TOUCH_DEFAULT_SENS,
    TOUCH_DEFAULT_SENS, TOUCH_DEFAULT_SENS, TOUCH_DEFAULT_SENS, TOUCH_DEFAULT_SENS,
};

STATIC VOID_T touch_set_sensity(VOID_T)
{
    iic_page_write_touch(0x20, (UINT8_T *)s_default_sensity, 14);
}

STATIC VOID_T touch_set_register(VOID_T)
{
    s_write_reg8(0x0B, 0x01);
    tkl_system_delay(5);
    s_write_reg8(0x0B, 0x00);
    tkl_system_delay(5);

    s_write_reg8(0x10, 0x00);
    s_write_reg8(0x14, 0x00);
    s_write_reg8(0x66, 0x02);
    s_write_reg8(0x19, 0x01);
    s_write_reg8(0x40, 0x01);
    s_write_reg8(0x41, 0x01);
    s_write_reg8(0x42, 0x01);
    s_write_reg8(0x43, 0x00);
    s_write_reg8(0x44, 0x02);
    s_write_reg8(0x45, 0x03);
    s_write_reg8(0x46, 0x00);
    s_write_reg8(0x47, 0x02);
    s_write_reg8(0x13, 0x05);

    touch_set_sensity();
}

STATIC VOID_T touch_set_enable(UINT8_T enable)
{
    UINT8_T dat;
    if (enable) {
        dat = 0xFC; iic_page_write_touch(0x04, &dat, 1);  /* SIN3~SIN8 (bit2~7) */
        dat = 0x3F; iic_page_write_touch(0x05, &dat, 1);  /* SIN9~SIN14 (bit0~5) */
        TDD_TOUCH_LOGI("enable: 0x04=0xFC 0x05=0x3F (SIN3~SIN14)");
    } else {
        dat = 0x00; iic_page_write_touch(0x04, &dat, 1);
        dat = 0x00; iic_page_write_touch(0x05, &dat, 1);
    }
}

STATIC UINT8_T check_touch_sta(VOID_T)
{
    UINT8_T dat[2];
    if (iic_random_read_touch(0x20, dat, 2) == 1) {
        return 1;
    }
    return 0;
}

// I2C 扫描
STATIC VOID_T i2c_scan_bus(VOID_T)
{
    UINT8_T found = 0;
    for (UINT8_T addr7 = 1; addr7 < 127; addr7++) {
        iic_start_touch();
        iic_write_byte_touch(addr7 << 1);
        UINT8_T ack = iic_get_ack_touch();
        iic_stop_touch();
        if (ack == d_ACK) {
            TDD_TOUCH_LOGI("[SCAN] FOUND 0x%02X", addr7);
            found++;
        }
    }
    TDD_TOUCH_LOGI("[SCAN] %u device(s)", found);
}

/* -------------------------------------------------------------------
 *  触摸状态读取
 * ------------------------------------------------------------------- */
STATIC UINT16_T touch_read_channel_bits(VOID_T)
{
    UINT8_T dat[2];
    if (iic_random_read_touch(0x02, dat, 2) == 1) {
        return ((UINT16_T)dat[1] << 8) | dat[0];
    }
    return 0xFFFF;
}

/* -------------------------------------------------------------------
 *  按键读取 (tsm12m 风格 touch_read_press_key + 原始扫描/消抖)
 * ------------------------------------------------------------------- */
#define KEY_SCAN_PERIOD_MS              ( 10 )

STATIC TIMER_ID sg_touch_scan_timer = NULL;
STATIC BOOL_T s_touch_sleep_state = TRUE;

/* IRQ 只设标志, 定时器回调里统一做 I2C (避免中断上下文里 bit-bang 导致总线乱) */
STATIC volatile BOOL_T s_irq_pending = FALSE;

/* I2C 互斥: 防止定时器重入 (tal_sw_timer 在某些平台可能不抢占) */
STATIC volatile BOOL_T s_i2c_busy = FALSE;

/* 唤醒丢弃: touch_wake() 后第一下触摸只用于唤醒, 不应当成按键输入 */
STATIC BOOL_T s_wake_discard_key = FALSE;

STATIC UINT8_T  s_last_key    = 0xFF;
STATIC UINT16_T s_key_count   = 0;
STATIC UINT8_T  s_key_stable  = 0xFF;

/* SIN → 键值 直接查表 (index 0,1,15 保留 0, SIN3~SIN14 有效)
 *
 *   键值   →   SIN
 *   ───────────────
 *    1     →  SIN10
 *    2     →  SIN11
 *    3     →  SIN13
 *    4     →  SIN14
 *    5     →  SIN12
 *    6     →  SIN9
 *    7     →  SIN3
 *    8     →  SIN8
 *    9     →  SIN4
 *    0     →  SIN6
 *   返回   →  SIN5
 *   确认   →  SIN7
 */
STATIC const UINT8_T s_sin_to_key[17] = {
    [0]  = 0xFF, [1]  = 0xFF, [2]  = 0xFF,
    [3]  = KEY_NUM_7,      /* SIN3 → 7 */
    [4]  = KEY_NUM_9,      /* SIN4 → 9 */
    [5]  = KEY_OK_1,       /* SIN5 → 返回 */
    [6]  = KEY_OK_2,       /* SIN6 → 0 */
    [7]  = KEY_NUM_0,       /* SIN7 → 确认 */
    [8]  = KEY_NUM_8,      /* SIN8 → 8 */
    [9]  = KEY_NUM_6,      /* SIN9 → 6 */
    [10] = KEY_NUM_1,      /* SIN10 → 1 */
    [11] = KEY_NUM_2,      /* SIN11 → 2 */
    [12] = KEY_NUM_5,      /* SIN12 → 5 */
    [13] = KEY_NUM_3,      /* SIN13 → 3 */
    [14] = KEY_NUM_4,      /* SIN14 → 4 */
    [15] = 0xFF, [16] = 0xFF,
};

// tsm12m 风格: 读通道 → 找按下的 SIN → 返回按键值
STATIC UINT8_T touch_read_press_key(VOID_T)
{
    UINT16_T channel_bits = touch_read_channel_bits();
    if (channel_bits == 0xFFFF) {
        static UINT32_T s_comm_fail_cnt = 0;
        s_comm_fail_cnt++;
        if ((s_comm_fail_cnt % 100) == 0) {
            TDD_TOUCH_LOGE("I2C comm fail (cnt=%lu)", s_comm_fail_cnt);
        }
        return 0xFF;
    }

    /* 打印所有 16 个 SIN 的按下状态 (bit0=SIN1, bit15=SIN16) */
    static UINT16_T s_last_channel_bits = 0;
    if (channel_bits != s_last_channel_bits) {
        TDD_TOUCH_LOGI("channel_bits=0x%04X", channel_bits);
        for (INT8_T i = 0; i < 16; i++) {
            if (channel_bits & (1 << i)) {
                TDD_TOUCH_LOGI("  [SIN%d] pressed", i + 1);
            }
        }
        s_last_channel_bits = channel_bits;
    }

    /* 找到第一个按下的 SIN */
    UINT8_T pressed_sin = 0;
    for (INT8_T i = 0; i < 16; i++) {
        if (channel_bits & (1 << i)) {
            pressed_sin = i + 1;
            break;
        }
    }
    if (pressed_sin == 0) return 0xFF;

    /* SIN → 键值 直接查表 */
    UINT8_T key_val = s_sin_to_key[pressed_sin];
    if (key_val == 0xFF) {
        TDD_TOUCH_LOGD("SIN%u 未映射 (可能未 enable)", pressed_sin);
        return 0xFF;
    }

    TDD_TOUCH_LOGD("SIN%u -> key=%u", pressed_sin, key_val);
    return key_val;
}

/* -------------------------------------------------------------------
 *  消抖状态 (文件级, 方便 wake/sleep 时 reset)
 * ------------------------------------------------------------------- */
STATIC UINT16_T  s_debounce_normal_cnt = 0;
STATIC UINT16_T  s_debounce_nokey_cnt  = 0;
STATIC UINT8_T   s_debounce_pre_valid  = 0xff;
STATIC UINT8_T   s_debounce_pre_temp   = 0xff;
STATIC UINT8_T   s_debounce_long_stu   = 0;

STATIC VOID_T s_debounce_reset(VOID_T)
{
    s_debounce_normal_cnt = 0;
    s_debounce_nokey_cnt  = 0;
    s_debounce_pre_valid  = 0xff;
    s_debounce_pre_temp   = 0xff;
    s_debounce_long_stu   = 0;
    TDD_TOUCH_LOGD("debounce state reset");
}

// tsm12m 风格 touch_read_key_comfirm 消抖+长按
#define LONG_PRESS_TIME                 ( 2000 )
STATIC UINT8_T touch_read_key_comfirm(UINT8_T temp_key_val)
{
    UINT8_T result = 0xff;

    if (temp_key_val == 0xff) {
        s_debounce_nokey_cnt++;
        if (s_debounce_nokey_cnt > 3) {
            s_debounce_pre_valid = 0xff;
            s_debounce_nokey_cnt = 0;
        }
        s_debounce_pre_temp = 0xff;
        s_debounce_normal_cnt = 0;
        s_debounce_long_stu = 0;
        return 0xff;
    }

    s_debounce_nokey_cnt = 0;
    if (temp_key_val != s_debounce_pre_temp) {
        s_debounce_pre_temp = temp_key_val;
        return 0xff;
    }

    if (s_debounce_normal_cnt < 0xffff)
        s_debounce_normal_cnt ++;

    if ((s_debounce_normal_cnt >= 1) && (s_debounce_pre_valid == 0xff)) {
        s_debounce_pre_valid = temp_key_val;
        TDD_TOUCH_LOGD("key short press: %d", s_debounce_pre_valid);
        return s_debounce_pre_valid;
    }

    if ((s_debounce_normal_cnt >= (LONG_PRESS_TIME / KEY_SCAN_PERIOD_MS)) && (s_debounce_long_stu == 0)) {
        s_debounce_long_stu = 1;
        TDD_TOUCH_LOGD("key long press: %d", s_debounce_pre_valid);
        return (s_debounce_pre_valid | 0x80);
    }

    return result;
}

/* -------------------------------------------------------------------
 *  扫描定时器回调: 读按键 → 消抖 → 发送
 *  所有 I2C 操作都在这里做 (非中断上下文, 安全)
 * ------------------------------------------------------------------- */
STATIC VOID_T s_touch_scan(TIMER_ID timer_id, VOID_T *arg)
{
    (VOID_T)timer_id;
    (VOID_T)arg;

    static UINT32_T s_scan_tick = 0;
    s_scan_tick++;

    /* 每 100 帧 (约 1s) 打心跳, 确认定时器在跑 */
    if ((s_scan_tick % 100) == 0) {
        TDD_TOUCH_LOGD("[scan] tick=%lu sleep=%d i2c_busy=%d irq_pend=%d",
                        s_scan_tick, s_touch_sleep_state, s_i2c_busy, s_irq_pending);
    }

    if (s_touch_sleep_state) return;

    /* I2C 互斥: 防止重入 */
    if (s_i2c_busy) return;
    s_i2c_busy = TRUE;

    /* 清 IRQ 标志 (IRQ 已触发过, 这一帧由定时器来扫) */
    s_irq_pending = FALSE;

    UINT8_T key = touch_read_key_comfirm(touch_read_press_key());

    s_i2c_busy = FALSE;

    /* 唤醒丢弃逻辑:
     * 休眠中触摸只是"敲门唤醒 CPU", 这个按键本身不应当成密码输入
     * 丢弃策略: wake 后设 s_wake_discard_key=TRUE, 直到检测到 channel_bits==0(松手) 才清标志
     * 这样用户必须松手再按, 才是一次真正的按键输入
     */
    if (s_wake_discard_key) {
        UINT16_T cb = touch_read_channel_bits();
        if (cb != 0xFFFF && cb == 0) {
            s_wake_discard_key = FALSE;
            s_debounce_reset();
            TDD_TOUCH_LOGD("wake discard done (user released)");
        } else {
            /* 还没松手, 继续丢弃, 清消抖避免残留 */
            s_debounce_reset();
            return;
        }
    }

    /* 关键: callback 为 NULL 就只能靠日志看按键了 */
    if (key != 0xFF) {
        TDD_TOUCH_LOGI("KEY: val=%u long=%u (cb=%p)",
                       (key & 0x7f), (key >> 7), (void *)touch_send_msg_to_app_cb);
        pwd_msg_t pwd_msg;
        pwd_msg.key_press_value = (key & 0x7f);
        pwd_msg.key_long_press_stu = (key >> 7);
#if (configSUPORT_SLEEP_MODE)
        extern OPERATE_RET tuya_sleep_wakeup_handler(BOOL_T is_irq_context_env);
        tuya_sleep_wakeup_handler(FALSE);
#endif
        if (touch_send_msg_to_app_cb != NULL)
            touch_send_msg_to_app_cb(&pwd_msg);
    }
}

/* -------------------------------------------------------------------
 *  IRQ: 只设标志 + 处理 wakeup, 绝不做 I2C!
 * ------------------------------------------------------------------- */
STATIC VOID_T s_gtx_irq_handler(VOID_T *args)
{
    (VOID_T)args;
    TUYA_GPIO_LEVEL_E level;
    tkl_gpio_read(TOUCH_INT_PIN_ID, &level);
    TDD_TOUCH_LOGD("[IRQ] fire! level=%d", level);
    if (level == TUYA_GPIO_LEVEL_LOW) {
#if (configSUPORT_SLEEP_MODE)
        extern OPERATE_RET tuya_sleep_wakeup_handler(BOOL_T is_irq_context_env);
        if (s_touch_sleep_state) tuya_sleep_wakeup_handler(TRUE);
#endif
        /* 只设标志, 让定时器回调来实际扫按键 */
        s_irq_pending = TRUE;
    }
}

STATIC VOID_T s_gtx_irq_config(VOID_T)
{
    TUYA_GPIO_BASE_CFG_T gpio_cfg = {
        .mode   = TUYA_GPIO_PULLUP,
        .direct = TUYA_GPIO_INPUT,
        .level  = TUYA_GPIO_LEVEL_HIGH,
    };
    TUYA_GPIO_IRQ_T irq_cfg = {
        .mode = TUYA_GPIO_IRQ_FALL,
        .cb   = s_gtx_irq_handler,
        .arg  = NULL,
    };
    tkl_gpio_init(TOUCH_INT_PIN_ID, &gpio_cfg);
    tkl_gpio_irq_init(TOUCH_INT_PIN_ID, &irq_cfg);
    tkl_gpio_irq_enable(TOUCH_INT_PIN_ID);
}

STATIC VOID_T s_scan_timer_start(VOID_T)
{
    OPERATE_RET ret;
    if (sg_touch_scan_timer == NULL) {
        ret = tal_sw_timer_create(s_touch_scan, NULL, &sg_touch_scan_timer);
        TDD_TOUCH_LOGI("timer create ret=%d id=%p", ret, (void *)sg_touch_scan_timer);
    }
    ret = tal_sw_timer_start(sg_touch_scan_timer, KEY_SCAN_PERIOD_MS, TAL_TIMER_CYCLE);
    TDD_TOUCH_LOGI("timer start ret=%d period=%dms", ret, KEY_SCAN_PERIOD_MS);
}

STATIC VOID_T s_scan_timer_stop(VOID_T)
{
    if (sg_touch_scan_timer != NULL) {
        tal_sw_timer_stop(sg_touch_scan_timer);
    }
}

STATIC VOID_T touch_sleep(VOID_T)
{
    s_write_reg8(0x14, 0x02);
    s_write_reg8(0x19, 0x00);
}

STATIC VOID_T touch_wake(VOID_T)
{
    s_write_reg8(0x14, 0x00);
    s_write_reg8(0x19, 0x01);
}

/* -------------------------------------------------------------------
 *  对外 API (完全按 2.txt 能通版本, 不返回错误)
 * ------------------------------------------------------------------- */
OPERATE_RET tdd_touch_drv_init(touch_send_msg_to_app cb)
{
    touch_send_msg_to_app_cb = cb;

    TDD_TOUCH_LOGI("GTX314L init start, cb=%p", (void *)cb);

    /* 解除 GPIO 第二功能映射, 确保纯 GPIO */
    for (UINT8_T i = 0; i < 2; i++) {
        UINT8_T gpio_id = (i == 0) ? I2C_SCL_GPIO : I2C_SDA_GPIO;
        UINT8_T port = (gpio_id & 0xf0) >> 4;
        UINT8_T pin  = gpio_id & 0x0f;
        *((volatile unsigned long *)(BASEADDR_GPIO + 4 * (port * 8 + pin)))
            &= ~(1 << GPIO_2FUN_EN);
    }

    /* 配 OUTPUT+PULL_HIGH */
    gpio_config(I2C_SCL_GPIO, OUTPUT, PULL_HIGH);
    gpio_config(I2C_SDA_GPIO, OUTPUT, PULL_HIGH);
    SET_SCL_HIGH();
    SET_SDA_HIGH();

    // NRST 保持高电平
    gpio_config(TOUCH_RST_PIN_ID, OUTPUT, PULL_HIGH);
    gpio_set(TOUCH_RST_PIN_ID, TUYA_GPIO_LEVEL_HIGH);

    tkl_system_delay(200);

    // 扫总线
    i2c_scan_bus();

    // 寄存器初始化
    touch_set_register();
    touch_set_enable(1);

    // 通讯验证 + dump 原始寄存器
    UINT8_T test_dat[4] = {0};
    if (iic_random_read_touch(0x02, test_dat, 4)) {
        TDD_TOUCH_LOGI("REG dump 0x02~0x05: %02X %02X %02X %02X",
                        test_dat[0], test_dat[1], test_dat[2], test_dat[3]);
    } else {
        TDD_TOUCH_LOGE("GTX314L I2C read fail");
    }

    /* 等硬件 settle: enable 通道后模拟触摸需要时间稳定,
     * 期间 channel_bits 可能有假阳性按下, 必须等读到连续多次 0 才算稳定 */
    UINT8_T settle_zero_cnt = 0;
    for (UINT8_T i = 0; i < 50; i++) {
        UINT16_T cb = touch_read_channel_bits();
        if (cb == 0xFFFF || cb != 0) {
            settle_zero_cnt = 0;
        } else {
            settle_zero_cnt++;
            if (settle_zero_cnt >= 3) break;   /* 连续 3 次读到 0 → 稳定 */
        }
        tkl_system_delay(10);
    }
    TDD_TOUCH_LOGI("settle done, zero_cnt=%u", settle_zero_cnt);

    // IRQ + 定时器
    s_gtx_irq_config();
    s_scan_timer_start();
    s_touch_sleep_state = FALSE;

    TDD_TOUCH_LOGI("GTX314L init ok (timer started, irq enabled)");
    return OPRT_OK;
}

OPERATE_RET tdd_touch_drv_init_enhanced(touch_common_paras_t *param, touch_send_msg_to_app cb)
{
    (void)param;
    return tdd_touch_drv_init(cb);
}

OPERATE_RET tdd_touch_into_sleep_immediately(VOID_T)
{
    TDD_TOUCH_LOGI("touch into sleep (cur_state=%d)", s_touch_sleep_state);
    if (!s_touch_sleep_state) {
        s_scan_timer_stop();
        touch_sleep();
        s_touch_sleep_state = TRUE;
    }
    return OPRT_OK;
}

OPERATE_RET tdd_touch_exit_sleep_immediately(VOID_T)
{
    TDD_TOUCH_LOGI("touch exit sleep (cur_state=%d)", s_touch_sleep_state);
    if (s_touch_sleep_state) {
        touch_wake();
        s_debounce_reset();
        s_wake_discard_key = TRUE;           /* 唤醒后的第一下触摸只用于敲门, 丢弃 */
        tkl_system_delay(50);
        s_touch_sleep_state = FALSE;
        s_scan_timer_start();
    }
    return OPRT_OK;
}

/* -------------------------------------------------------------------
 *  NFC/RF 保护: 开天线时 disable 触摸通道, 关天线后 re-enable
 *  同时关定时器+IRQ, 避免射频期间 I2C 通信被干扰
 * ------------------------------------------------------------------- */
STATIC BOOL_T s_rf_paused = FALSE;

OPERATE_RET tdd_touch_rf_protect_pause(VOID_T)
{
    UINT8_T dat;
    TDD_TOUCH_LOGD("RF protect pause: disable channels + stop timer + IRQ");
    s_scan_timer_stop();
    tkl_gpio_irq_disable(TOUCH_INT_PIN_ID);
    dat = 0x00; iic_page_write_touch(0x04, &dat, 1);
    dat = 0x00; iic_page_write_touch(0x05, &dat, 1);
    s_rf_paused = TRUE;
    return OPRT_OK;
}

OPERATE_RET tdd_touch_rf_protect_resume(VOID_T)
{
    if (s_rf_paused) {
        UINT8_T dat;
        dat = 0xFC; iic_page_write_touch(0x04, &dat, 1);  /* SIN3~SIN8 */
        dat = 0x3F; iic_page_write_touch(0x05, &dat, 1);  /* SIN9~SIN14 */
        tkl_gpio_irq_enable(TOUCH_INT_PIN_ID);
        s_debounce_reset();
        s_scan_timer_start();
        s_rf_paused = FALSE;
        TDD_TOUCH_LOGD("RF protect resume: re-enable channels + IRQ + timer");
    }
    return OPRT_OK;
}


/* =================================================================
 *          configUSE_TOUCH_GTX314L = 0  —— 矩阵键盘扫描
 * ================================================================= */
#else /* 矩阵键盘分支, 保留原实现不动 */

typedef struct {
    TUYA_GPIO_NUM_E     pin_id;
    TUYA_GPIO_MODE_E    pin_mode;
} button_sensor_mapping_t;

#define KEY_VALUE_TAB                {KEY_OK_1, KEY_NUM_7, KEY_NUM_5, KEY_NUM_1, \
                                         KEY_NUM_0, KEY_NUM_9, KEY_NUM_4, KEY_NUM_3, \
                                         KEY_OK_2, KEY_NUM_8, KEY_NUM_6, KEY_NUM_2}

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

STATIC VOID_T matrixKeyConfigSleep(void)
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
}

STATIC UINT8_T  pre_valid_key = 0xff, pre_temp_key = 0xff;

VOID_T touch_exit_sleep_mode(VOID_T)
{
    matrixKeyInit();
    pre_valid_key = 0xff;
}

VOID_T tdd_touch_irq_interrupt_handler(VOID_T *args)
{
    TUYA_GPIO_LEVEL_E gpio_level;
    button_sensor_mapping_t *bs = (button_sensor_mapping_t *)args;
    tkl_system_delay(5);
    tkl_gpio_read(bs->pin_id, &gpio_level);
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
        return pre_valid_key;
    }
    if ((normal_key_count >= (LONG_PRESS_TIME/(KEY_SCAN_PERIOD*MATRIX_KEY_ROW_CNT))) &&(key_long_stu == 0)) {
        key_long_stu = 1;
        return (pre_valid_key|0x80);
    }

    return result;
}

STATIC VOID_T touch_sched_event_handler(INT32_T evt_id, VOID_T *data)
{
    UINT8_T key;
    switch (evt_id) {
        case TOUCH_IRQ_EVENT:
        case TOUCH_EXIT_SLEEP_EVENT: {
            if (touch_sleep_state) {
                touch_exit_sleep_mode();
                touch_scan_key_timer_reset(KEY_SCAN_PERIOD);
                touch_sleep_state = FALSE;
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
            }
        } break;

        case TOUCH_SCANED_KEY_EVENT:
            if (touch_sleep_state) break;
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

        default: break;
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

/* 矩阵键盘分支的 RF protect weak stub — NFC 调不到但需链接通过 */
TUYA_WEAK_ATTRIBUTE OPERATE_RET tdd_touch_rf_protect_pause(VOID_T)  { return OPRT_OK; }
TUYA_WEAK_ATTRIBUTE OPERATE_RET tdd_touch_rf_protect_resume(VOID_T) { return OPRT_OK; }

#endif /* #if (configUSE_TOUCH_GTX314L) / #else */
