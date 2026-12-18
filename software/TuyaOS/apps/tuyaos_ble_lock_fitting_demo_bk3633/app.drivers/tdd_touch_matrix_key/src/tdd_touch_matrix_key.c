/**
 * @file tdd_touch_matrix_key.c
 * @brief 触摸/按键驱动实现
 *
 *   通过 configUSE_TOUCH_GTX314L 选择:
 *     1 = GTX314L (Si314, GT14) I2C 触摸芯片 —— 参照官方 IIC_touch.c (DEV_SEL_GT14)
 *     0 = 原有矩阵键盘扫描
 *
 * @version 1.2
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
 *          严格参照官方例程 IIC_touch.c 的 DEV_SEL_GT14 分支
 * ================================================================= */
#if (configUSE_TOUCH_GTX314L)

/* -------------------------------------------------------------------
 *  软件 I2C bit-bang (beken 原生 gpio_id = Pxx)
 *  SCL = P31 (0x31),  SDA = P32 (0x32)
 *  延时用 tuya_ble_device_delay_us(), 微秒级!
 * ------------------------------------------------------------------- */
#define I2C_SCL_GPIO        ( 0x31 )
#define I2C_SDA_GPIO        ( 0x32 )

#define SET_SCL_HIGH()      gpio_set(I2C_SCL_GPIO, TUYA_GPIO_LEVEL_HIGH)
#define SET_SCL_LOW()       gpio_set(I2C_SCL_GPIO, TUYA_GPIO_LEVEL_LOW)
#define SET_SDA_HIGH()      gpio_set(I2C_SDA_GPIO, TUYA_GPIO_LEVEL_HIGH)
#define SET_SDA_LOW()       gpio_set(I2C_SDA_GPIO, TUYA_GPIO_LEVEL_LOW)
#define READ_SDA()          (gpio_get_input(I2C_SDA_GPIO) == TUYA_GPIO_LEVEL_HIGH)
#define I2C_DELAY_US(x)     tuya_ble_device_delay_us(x)

/* I2C 地址: 官方例程 GT14 (GTX314L) = 0xB6 */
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
    UINT8_T ack_wait = 10;
    gpio_config(I2C_SDA_GPIO, INPUT, PULL_HIGH);
    SET_SDA_HIGH();
    I2C_DELAY_US(2);
    SET_SCL_HIGH();
    do {
        I2C_DELAY_US(2);
        ack_wait--;
    } while (READ_SDA() && ack_wait);
    SET_SCL_LOW();
    I2C_DELAY_US(5);
    return READ_SDA() ? 1 : 0;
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

/** 写寄存器地址的多字节写入 (对照 IIC_Page_Write_Touch) */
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

/** 寄存器随机读 (对照 IIC_Random_Read_Touch) */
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
 *  GTX314L 初始化 (对照官方 touch_set_register + touch_init)
 * ------------------------------------------------------------------- */
// 默认灵敏度: 官方用 TOUCH_IC_CHx = 18 (0x12)
#ifndef TOUCH_DEFAULT_SENS
#define TOUCH_DEFAULT_SENS  ( 0x12 )
#endif
STATIC const UINT8_T s_default_sensity[16] = {
    TOUCH_DEFAULT_SENS, TOUCH_DEFAULT_SENS, TOUCH_DEFAULT_SENS, TOUCH_DEFAULT_SENS,
    TOUCH_DEFAULT_SENS, TOUCH_DEFAULT_SENS, TOUCH_DEFAULT_SENS, TOUCH_DEFAULT_SENS,
    TOUCH_DEFAULT_SENS, TOUCH_DEFAULT_SENS, TOUCH_DEFAULT_SENS, TOUCH_DEFAULT_SENS,
    TOUCH_DEFAULT_SENS, TOUCH_DEFAULT_SENS, TOUCH_DEFAULT_SENS, TOUCH_DEFAULT_SENS,
};

// 配置灵敏度 (对照 touch_set_sensity, GT14 分支, 从 0x20 连续写 14 字节)
STATIC VOID_T touch_set_sensity(VOID_T)
{
    iic_page_write_touch(0x20, (UINT8_T *)s_default_sensity, 14);
}

// 寄存器完整配置 (对照官方 touch_set_register, GT14 分支)
STATIC VOID_T touch_set_register(VOID_T)
{
    // 先软复位到睡眠模式
    s_write_reg8(0x0B, 0x01);   // Soft_Mode = 睡眠
    tkl_system_delay(5);
    s_write_reg8(0x0B, 0x00);   // Soft_Mode = 操作模式
    tkl_system_delay(5);

    s_write_reg8(0x10, 0x00);   // Int_Mode=脉冲, Multi_Mode=单点触摸
    s_write_reg8(0x14, 0x00);   // SEN_IDLE_TIME = 1ms
    s_write_reg8(0x66, 0x02);
    s_write_reg8(0x19, 0x01);   // SLIDE_MODE = 开启
    s_write_reg8(0x40, 0x01);
    s_write_reg8(0x41, 0x01);
    s_write_reg8(0x42, 0x01);
    s_write_reg8(0x43, 0x00);
    s_write_reg8(0x44, 0x02);
    s_write_reg8(0x45, 0x03);
    s_write_reg8(0x46, 0x00);
    s_write_reg8(0x47, 0x02);
    s_write_reg8(0x13, 0x05);   // CAL_TIME = 校准时间

    touch_set_sensity();
}

// 写寄存器地址 0x04/0x05 启用通道 (默认全启用: 0xFF / 0x7F)
STATIC VOID_T touch_set_enable(UINT8_T enable)
{
    UINT8_T dat;
    if (enable) {
        dat = 0xFF; iic_page_write_touch(0x04, &dat, 1);
        dat = 0x7F; iic_page_write_touch(0x05, &dat, 1);
    } else {
        dat = 0x00; iic_page_write_touch(0x04, &dat, 1);
        dat = 0x00; iic_page_write_touch(0x05, &dat, 1);
    }
}

// 检查通讯是否正常 (对照 Check_Touch_Sta)
STATIC UINT8_T check_touch_sta(VOID_T)
{
    UINT8_T dat[2];
    if (iic_random_read_touch(0x20, dat, 2) == 1) {
        return 1;
    }
    return 0;
}

/* -------------------------------------------------------------------
 *  触摸状态读取 (对照 touch_read / convert_newBoard)
 * ------------------------------------------------------------------- */
// 读 0x02/0x03 两个寄存器, 返回 14bit 通道状态 (bit0=SIN1, bit13=SIN14)
STATIC UINT16_T touch_read_channel_bits(VOID_T)
{
    UINT8_T dat[2];
    if (iic_random_read_touch(0x02, dat, 2) == 1) {
        // dat[0]=0x02(SIN1~SIN8), dat[1]=0x03(SIN9~SIN14)
        return ((UINT16_T)dat[1] << 8) | dat[0];
    }
    return 0xFFFF;   // 返回全 1 表示通讯失败
}

/* -------------------------------------------------------------------
 *  扫描 + 按键判定
 * ------------------------------------------------------------------- */
#define KEY_SCAN_PERIOD_MS              ( 10 )   // 官方 10ms
#define TOUCH_OUT_TH                   ( 2 )    // 官方 "消抖次数", 可设 1-3

STATIC TIMER_ID sg_touch_scan_timer = NULL;
STATIC BOOL_T s_touch_sleep_state = TRUE;

STATIC UINT8_T  s_last_key    = 0xFF;
STATIC UINT16_T s_key_count   = 0;
STATIC UINT8_T  s_key_stable  = 0xFF;   // 稳定后的有效键

// 默认按键值映射: SINn → 按键值 (按 PCB 丝印调整)
static const UINT8_T s_key_value_tab[] = TOUCH_KEY_VALUE_TAB;

// SIN 编号 (1~14) → TOUCH_KEY_VALUE_TAB 的索引 (0~11), 对应 SIN3~SIN14
// SIN1/SIN2 虽然 enable 了但不映射按键
STATIC UINT8_T s_sin_to_key_idx(UINT8_T sin)
{
    if (sin >= 3 && sin <= 14) return (sin - 3);
    return 0xFF;
}

STATIC VOID_T s_send_key_msg(UINT8_T key, UINT8_T long_press)
{
    if (touch_send_msg_to_app_cb != NULL) {
        pwd_msg_t msg = {0};
        msg.key_press_value = (key & 0x7F);
        msg.key_long_press_stu = long_press;
        touch_send_msg_to_app_cb(&msg);
        TDD_TOUCH_LOGD("GTX314L key=%d long=%d", msg.key_press_value, long_press);
    }
}

STATIC VOID_T s_touch_scan(VOID_T *arg)
{
    (VOID_T)arg;
    UINT16_T channel_bits = touch_read_channel_bits();

    if (channel_bits == 0xFFFF) {
        // 通讯失败, 等待下一轮
        TDD_TOUCH_LOGE("GTX314L I2C comm fail");
        return;
    }

    // 找第一个被按下的通道 bit
    UINT8_T pressed_sin = 0;
    for (INT8_T i = 0; i < 14; i++) {
        if (channel_bits & (1 << i)) {
            pressed_sin = i + 1;     // bit 0 = SIN1
            break;
        }
    }

    UINT8_T pressed_key_idx = 0xFF;
    if (pressed_sin != 0) {
        pressed_key_idx = s_sin_to_key_idx(pressed_sin);
    }

    if (pressed_key_idx == 0xFF) {
        // 无按键 (或按下 SIN1/SIN2)
        if (s_key_stable != 0xFF) {
            // 之前有稳定按键, 现在释放
            TDD_TOUCH_LOGD("key release");
        }
        s_last_key   = 0xFF;
        s_key_count  = 0;
        s_key_stable = 0xFF;
        return;
    }

    UINT8_T pressed_val = s_key_value_tab[pressed_key_idx];

    if (pressed_val == s_last_key) {
        // 同一个键持续按下
        s_key_count++;
        if (s_key_count >= TOUCH_OUT_TH && s_key_stable == 0xFF) {
            // 消抖通过, 确认稳定按键
            s_key_stable = pressed_val;
            s_send_key_msg(pressed_val, 0);   // 短按
        }
    } else {
        // 新按键
        s_last_key  = pressed_val;
        s_key_count = 1;
        // 如果之前有其他稳定按键, 认为已释放
        s_key_stable = 0xFF;
    }
}

/* -------------------------------------------------------------------
 *  IRQ + 定时器 + 休眠
 * ------------------------------------------------------------------- */
STATIC VOID_T s_gtx_irq_handler(VOID_T *args)
{
    (VOID_T)args;
    TUYA_GPIO_LEVEL_E level;
    tkl_gpio_read(TOUCH_INT_PIN_ID, &level);
    if (level == TUYA_GPIO_LEVEL_LOW) {
#if (configSUPORT_SLEEP_MODE)
        extern OPERATE_RET tuya_sleep_wakeup_handler(BOOL_T is_irq_context_env);
        if (s_touch_sleep_state) tuya_sleep_wakeup_handler(TRUE);
#endif
        TDD_TOUCH_LOGD("GTX314L IRQ");
        // 立即读一次, 不等定时器
        s_touch_scan(NULL);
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
    if (sg_touch_scan_timer == NULL) {
        tal_sw_timer_create(NULL, NULL, &sg_touch_scan_timer);
    }
    tal_sw_timer_start(sg_touch_scan_timer, KEY_SCAN_PERIOD_MS, TAL_TIMER_CYCLE);
}

STATIC VOID_T s_scan_timer_stop(VOID_T)
{
    if (sg_touch_scan_timer != NULL) {
        tal_sw_timer_stop(sg_touch_scan_timer);
    }
}

STATIC VOID_T touch_sleep(VOID_T)
{
    s_write_reg8(0x14, 0x02);   // SEN_IDLE_TIME
    s_write_reg8(0x19, 0x00);   // SLIDE_MODE 关闭
    TDD_TOUCH_LOGI("GTX314L enter sleep");
}

STATIC VOID_T touch_wake(VOID_T)
{
    s_write_reg8(0x14, 0x00);   // SEN_IDLE_TIME = 1ms
    s_write_reg8(0x19, 0x01);   // SLIDE_MODE 开启
    TDD_TOUCH_LOGI("GTX314L wake");
}

/* -------------------------------------------------------------------
 *  对外 API
 * ------------------------------------------------------------------- */
OPERATE_RET tdd_touch_drv_init(touch_send_msg_to_app cb)
{
    touch_send_msg_to_app_cb = cb;

    /* ========== 先 unmap: 清 GPIO_2FUN_EN (bit6), 确保之前没有绑过其他外设 ========== */
    // P31 = 0x31: port=3, pin=1;  P32 = 0x32: port=3, pin=2
    for (UINT8_T i = 0; i < 2; i++) {
        UINT8_T gpio_id = (i == 0) ? I2C_SCL_GPIO : I2C_SDA_GPIO;
        UINT8_T port = (gpio_id & 0xf0) >> 4;
        UINT8_T pin  = gpio_id & 0x0f;
        *((volatile unsigned long *)(BASEADDR_GPIO + 4 * (port * 8 + pin)))
            &= ~(1 << GPIO_2FUN_EN);    // 强制解除第二功能映射
    }

    /* ========== 再配成 INPUT+PULL_HIGH (开漏+上拉模拟: 输出写0拉低, 写1浮空) ========== */
    gpio_config(I2C_SCL_GPIO, INPUT, PULL_HIGH);
    gpio_config(I2C_SDA_GPIO, INPUT, PULL_HIGH);
    SET_SCL_HIGH();
    SET_SDA_HIGH();

    // NRST 引脚保持高 (官方 GT14 分支不做硬件复位!)
    gpio_config(TOUCH_RST_PIN_ID, OUTPUT, PULL_HIGH);
    gpio_set(TOUCH_RST_PIN_ID, TUYA_GPIO_LEVEL_HIGH);

    // 上电至少延时 200ms (官方 touch_init)
    tkl_system_delay(200);

    // 完整寄存器配置
    touch_set_register();
    touch_set_enable(1);   // 全通道 enable

    // 测试通讯
    if (!check_touch_sta()) {
        TDD_TOUCH_LOGE("GTX314L I2C init fail, check wiring");
        // 即使失败也继续, 让用户看日志
    } else {
        TDD_TOUCH_LOGI("GTX314L I2C ok (addr=0xB6, GT14)");
    }

    // 配中断
    s_gtx_irq_config();
    s_scan_timer_start();
    s_touch_sleep_state = FALSE;

    TDD_TOUCH_LOGI("GTX314L init ok");
    return OPRT_OK;
}

OPERATE_RET tdd_touch_drv_init_enhanced(touch_common_paras_t *param, touch_send_msg_to_app cb)
{
    (void)param;
    return tdd_touch_drv_init(cb);
}

OPERATE_RET tdd_touch_into_sleep_immediately(VOID_T)
{
    if (!s_touch_sleep_state) {
        s_scan_timer_stop();
        touch_sleep();
        s_touch_sleep_state = TRUE;
    }
    return OPRT_OK;
}

OPERATE_RET tdd_touch_exit_sleep_immediately(VOID_T)
{
    if (s_touch_sleep_state) {
        touch_wake();
        s_touch_sleep_state = FALSE;
        s_scan_timer_start();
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

#endif /* #if (configUSE_TOUCH_GTX314L) / #else */
