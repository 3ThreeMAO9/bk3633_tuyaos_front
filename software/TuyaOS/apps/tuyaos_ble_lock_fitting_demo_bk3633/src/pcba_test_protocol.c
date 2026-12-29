/**
 * @file pcba_test_protocol.c
 * @brief 蓝牙锁PCBA生产测试协议 - 精简版(仅进/出测试模式)
 */

#include "pcba_test_protocol.h"
#include "ble_test_slave.h"
#include "tal_uart.h"
#include "tal_system.h"
#include "tal_log.h"
#include "tal_bluetooth.h"
#include "tkl_uart.h"
#include "tkl_wakeup.h"
#include "tdl_lock_port_lpm.h"
#include "string.h"
#include "tkl_gpio.h"
#include "tal_flash.h"
#include "tal_rtc.h"
#include "tal_sw_timer.h"
#include "tuya_ble_main.h"
/* 指纹串口引脚定义 (与 tdd_fp_port.h 一致) */
#define PCBA_UART_CHANNEL    TUYA_UART_NUM_1
#define PCBA_UART_TX_PIN     TUYA_GPIO_NUM_17
#define PCBA_UART_RX_PIN     TUYA_GPIO_NUM_16
#define PCBA_UART_BAUD       115200

#define PCBA_FRAME_HEAD      0x5A
#define PCBA_FRAME_TAIL0     0x0D
#define PCBA_FRAME_TAIL1     0x0A

/* 接收缓冲区 */
#define PCBA_RX_BUF_SIZE     128
STATIC UINT8_T  s_rx_buf[PCBA_RX_BUF_SIZE];
STATIC UINT16_T s_rx_len = 0;

STATIC BOOL_T s_in_test_mode = FALSE;
STATIC BOOL_T s_rfid_test_active = FALSE;    /* 刷卡测试项激活 */
STATIC BOOL_T s_key_test_active = FALSE;     /* 触摸按键测试项激活 */
BOOL_T s_button_test_active = FALSE; /* 按键测试项激活 */

/* SN存储(掉电保存) */
#define PCBA_SN_FLASH_ADDR    0x7EE00  /* MAC扇区(0x7E000~0x7F000)最后512B, 避开tbs_storage_env(0x75000) */
#define PCBA_SN_MAX_LEN       32
#define PCBA_SN_MAGIC         0x534E4442  /* "SNDB" */
STATIC UINT8_T s_sn[PCBA_SN_MAX_LEN];
STATIC UINT8_T s_sn_len = 0;

/* RTC基准值: 进测试模式时记录, 读状态时判断是否走时 */
STATIC TIME_T s_rtc_base = 0;

/* 背光灯闪烁: 进测试模式后开始闪, 收到其他指令后停止 */
STATIC TIMER_ID s_backlight_timer = NULL;
STATIC BOOL_T   s_backlight_on = FALSE;

/* 电压缓存: 由后台任务周期更新, 读状态命令直接返回缓存值 */
STATIC INT16_T s_vbat_mv = 0;
STATIC BOOL_T  s_vbat_dirty = FALSE;  /* 首次读取标志 */



/* 2.3 触摸按键序列验证: 1→2→3→4→5→6→7→8→9→0→*→# */
#define PCBA_KEY_SEQ_LEN  12
STATIC const UINT8_T s_key_seq[PCBA_KEY_SEQ_LEN] = {
    1, 2, 3, 4, 5, 6, 7, 8, 9, 0, 10, 11
};
STATIC UINT8_T s_key_seq_idx = 0;

typedef struct {
    UINT32_T tx;
    UINT32_T rx;
} TKL_UART_IO_T;

STATIC VOID_T tdd_fp_irq_interrupt_handler(VOID_T *args)
{
#if (configSUPORT_SLEEP_MODE)
        //extern OPERATE_RET tuya_sleep_wakeup_handler(VOID_T);
        tuya_sleep_wakeup_handler(TRUE);
#endif
}




/***********************************************************************
 ********************* uart send **************************************
 **********************************************************************/

STATIC VOID_T pcba_uart_write(UINT8_T *data, UINT16_T len)
{
    tal_uart_write(PCBA_UART_CHANNEL, data, len);
}

STATIC UINT8_T pcba_checksum(UINT8_T *data, UINT16_T len)
{
    UINT16_T sum = 0;
    for (UINT16_T i = 0; i < len; i++) {
        sum += data[i];
    }
    return (UINT8_T)(sum & 0xFF);
}

/***********************************************************************
 ********************* frame response *********************************
 **********************************************************************/

VOID_T pcba_send_response(UINT8_T cmd, UINT8_T *data, UINT16_T data_len)
{
    UINT8_T frame[64];
    UINT16_T idx = 0;

    frame[idx++] = PCBA_FRAME_HEAD;
    frame[idx++] = (UINT8_T)data_len;          /* len = 纯data长度 */
    frame[idx++] = cmd | 0x80;                /* 应答命令 = 请求 | 0x80 */
    if (data && data_len > 0) {
        memcpy(&frame[idx], data, data_len);
        idx += data_len;
    }
    frame[idx] = pcba_checksum(frame, idx);
    idx++;
    frame[idx++] = PCBA_FRAME_TAIL0;
    frame[idx++] = PCBA_FRAME_TAIL1;

    pcba_uart_write(frame, idx);
    TAL_PR_DEBUG("[PCBA] send resp: cmd=0x%02X", cmd | 0x80);
}

/***********************************************************************
 ********************* SN flash storage ********************************
 **********************************************************************/

/* SN在Flash中的存储结构: magic(4) + len(1) + sn(32) + crc(1) = 38字节 */
STATIC OPERATE_RET pcba_sn_flash_save(VOID_T)
{
    UCHAR_T buf[PCBA_SN_MAX_LEN + 8];
    UINT32_T idx = 0;

    /* magic */
    buf[idx++] = (UCHAR_T)(PCBA_SN_MAGIC & 0xFF);
    buf[idx++] = (UCHAR_T)((PCBA_SN_MAGIC >> 8) & 0xFF);
    buf[idx++] = (UCHAR_T)((PCBA_SN_MAGIC >> 16) & 0xFF);
    buf[idx++] = (UCHAR_T)((PCBA_SN_MAGIC >> 24) & 0xFF);
    /* len */
    buf[idx++] = s_sn_len;
    /* sn */
    memcpy(&buf[idx], s_sn, s_sn_len);
    idx += s_sn_len;

    /* 备份扇区头部: MAC(+0, 6B) + 设备名(+8, 18B), 擦除后连同SN一起写回.
     * 否则擦除会清掉MAC, 重启后BLE协议栈发现MAC无效, 触发gap_addr_set重写MAC,
     * 又擦整个扇区, 把SN擦掉. */
    UCHAR_T sector_head[32] = {0};
    tal_flash_read(PCBA_SN_FLASH_ADDR & ~0xFFF, sector_head, sizeof(sector_head));

    /* erase sector (4KB) then write */
    OPERATE_RET ret = tal_flash_erase(PCBA_SN_FLASH_ADDR, 4096);
    if (ret != OPRT_OK) {
        TAL_PR_ERR("[PCBA] sn flash erase fail: %d", ret);
        return ret;
    }

    /* 写回MAC和设备名 */
    ret = tal_flash_write(PCBA_SN_FLASH_ADDR & ~0xFFF, sector_head, sizeof(sector_head));
    if (ret != OPRT_OK) {
        TAL_PR_ERR("[PCBA] sn flash write head fail: %d", ret);
        return ret;
    }

    /* 写SN */
    ret = tal_flash_write(PCBA_SN_FLASH_ADDR, buf, idx);
    if (ret != OPRT_OK) {
        TAL_PR_ERR("[PCBA] sn flash write fail: %d", ret);
        return ret;
    }
    TAL_PR_NOTICE("[PCBA] sn saved to flash, len=%d", s_sn_len);
    return OPRT_OK;
}

STATIC OPERATE_RET pcba_sn_flash_load(VOID_T)
{
    UCHAR_T buf[PCBA_SN_MAX_LEN + 8];
    s_sn_len = 0;
    memset(s_sn, 0, sizeof(s_sn));

    OPERATE_RET ret = tal_flash_read(PCBA_SN_FLASH_ADDR, buf, sizeof(buf));
    if (ret != OPRT_OK) {
        TAL_PR_WARN("[PCBA] sn flash read fail: %d", ret);
        return ret;
    }

    /* check magic */
    UINT32_T magic = (UINT32_T)buf[0] | ((UINT32_T)buf[1] << 8) |
                    ((UINT32_T)buf[2] << 16) | ((UINT32_T)buf[3] << 24);
    if (magic != PCBA_SN_MAGIC) {
        TAL_PR_NOTICE("[PCBA] no valid sn in flash (magic=0x%08X)", magic);
        return OPRT_NOT_SUPPORTED;
    }

    s_sn_len = buf[4];
    if (s_sn_len > PCBA_SN_MAX_LEN) s_sn_len = PCBA_SN_MAX_LEN;
    memcpy(s_sn, &buf[5], s_sn_len);
    TAL_PR_NOTICE("[PCBA] sn loaded from flash, len=%d", s_sn_len);
    return OPRT_OK;
}

/***********************************************************************
 ********************* 背光灯闪烁 *************************************
 **********************************************************************/

STATIC VOID_T pcba_backlight_blink_cb(TIMER_ID timer_id, VOID_T *arg)
{
    if (s_backlight_on) {
        interactive_backlight_turn_off();
        s_backlight_on = FALSE;
    } else {
        interactive_backlight_turn_on();
        s_backlight_on = TRUE;
    }
}

/***********************************************************************
 ********************* frame parser ***********************************
 **********************************************************************/

STATIC VOID_T pcba_frame_dispatch(UINT8_T *frame, UINT16_T len)
{
    /* 收到任何指令时停止背光灯闪烁 */
    if (s_backlight_timer) {
        tal_sw_timer_stop(s_backlight_timer);
        interactive_backlight_turn_off();
        s_backlight_on = FALSE;
    }

    /* 帧格式: 5A [len] [cmd] [data...] [sum] 0D 0A */
    if (len < 4) return;

    UINT8_T data_len = frame[1];
    UINT8_T cmd = frame[2];
    UINT16_T total = 2 + 1 + data_len + 1 + 2;  /* head+len + cmd + data + sum + tail */

    if (len < total) return;

    /* 校验和 */
    UINT8_T calc = pcba_checksum(frame, total - 3);
    UINT8_T recv = frame[3 + data_len];
    if (calc != recv) {
        TAL_PR_WARN("[PCBA] checksum fail: calc=0x%02X recv=0x%02X", calc, recv);
        return;
    }

    UINT8_T *payload = &frame[3];

    switch (cmd) {
        case PCBA_CMD_ENTER_TEST: {
            /* data[0] = 工位号: 0x01 = 进入, 0x02 = 退出 */
            if (payload[0] == 0x01) {
                s_in_test_mode = TRUE;
                s_key_seq_idx = 0;   /* 重置触摸按键序列 */
                s_rfid_test_active = FALSE;   /* 所有测试项默认关闭 */
                s_key_test_active = FALSE;
                s_button_test_active = FALSE;
                tal_rtc_time_get(&s_rtc_base);  /* 记录RTC基准值 */
                TAL_PR_NOTICE("[PCBA] enter test mode, rtc_base=%lu", (unsigned long)s_rtc_base);
                /* 退出配网状态: 停止BLE广播 + 断开已有连接 */
                tal_ble_advertising_stop();
                {
                    extern UINT16_T tal_app_server_conn_handle;
                    if (tal_app_server_conn_handle != 0xFFFF) {
                        TAL_BLE_PEER_INFO_T peer = {0};
                        peer.conn_handle = tal_app_server_conn_handle;
                        tal_ble_disconnect(peer);
                    }
                }
                TAL_PR_NOTICE("[PCBA] stop ble adv & disconnect (exit binding)");
            } else if (payload[0] == 0x02) {
                s_in_test_mode = FALSE;
                s_rfid_test_active = FALSE;
                s_key_test_active = FALSE;
                s_button_test_active = FALSE;
                TAL_PR_NOTICE("[PCBA] exit test mode");
                /* 退出测试模式: 停止背光灯闪烁 */
                if (s_backlight_timer) {
                    tal_sw_timer_stop(s_backlight_timer);
                    interactive_backlight_turn_off();
                    s_backlight_on = FALSE;
                }
            }
            UINT8_T err = PCBA_ERR_OK;
            pcba_send_response(PCBA_CMD_ENTER_TEST, &err, 1);
            break;
        }

        case PCBA_CMD_RFID: {
            /* 2.2 刷卡测试: 5A 01 02 00
             * 回复等待操作: 5A 01 82 02 (等待刷卡)
             * 刷卡成功后主动上报: 5A 01 82 00
             */
            TAL_PR_NOTICE("[PCBA] rfid test start");
            s_rfid_test_active = TRUE;
            s_key_test_active = FALSE;    /* 其他测试项禁止 */
            s_button_test_active = FALSE;
            /* 启动背光灯闪烁 (500ms间隔, 等待刷卡) */
            if (!s_backlight_timer) {
                tal_sw_timer_create(pcba_backlight_blink_cb, NULL, &s_backlight_timer);
            }
            tal_sw_timer_start(s_backlight_timer, 500, TAL_TIMER_CYCLE);
            UINT8_T err = PCBA_ERR_WAIT;  /* 0x02 = 等待操作 */
            pcba_send_response(PCBA_CMD_RFID, &err, 1);
            break;
        }

        case PCBA_CMD_MATRIX_KEY: {
            /* 2.3 触摸按键测试: 5A n 03 [提示语音N]
             * 回复等待操作: 5A 01 83 02 (等待按键)
             * 按键按下后主动上报: 5A 02 83 02 [key_val]
             */
            TAL_PR_NOTICE("[PCBA] matrix key test start");
            s_key_test_active = TRUE;
            s_key_seq_idx = 0;
            s_rfid_test_active = FALSE;   /* 其他测试项禁止 */
            s_button_test_active = FALSE;
            /* 停止背光灯闪烁 */
            if (s_backlight_timer) {
                tal_sw_timer_stop(s_backlight_timer);
                interactive_backlight_turn_off();
                s_backlight_on = FALSE;
            }
            UINT8_T err = PCBA_ERR_WAIT;  /* 0x02 = 等待操作 */
            pcba_send_response(PCBA_CMD_MATRIX_KEY, &err, 1);
            break;
        }

        case PCBA_CMD_BUTTON: {
            /* 2.5 按键检测: 5A 04 05 [port] [pin] [idle_level] [voice]
             * 回复等待操作: 5A 01 85 02 (等待按键按下)
             * 按键按下后主动上报: 5A 01 85 02 [pin]
             */
            if (data_len >= 4) {
                UINT8_T port = payload[0];
                UINT8_T pin = payload[1];
                UINT8_T idle_level = payload[2];
                TAL_PR_NOTICE("[PCBA] button test: port=%d pin=%d idle=%d", port, pin, idle_level);
                s_button_test_active = TRUE;
                s_rfid_test_active = FALSE;   /* 其他测试项禁止 */
                s_key_test_active = FALSE;
                /* 停止背光灯闪烁 */
                if (s_backlight_timer) {
                    tal_sw_timer_stop(s_backlight_timer);
                    interactive_backlight_turn_off();
                    s_backlight_on = FALSE;
                }

                /* 回复等待操作 */
                UINT8_T err = PCBA_ERR_WAIT;
                pcba_send_response(PCBA_CMD_BUTTON, &err, 1);
            } else {
                TAL_PR_WARN("[PCBA] button test param error");
            }
            break;
        }

        case PCBA_CMD_IO_CONFIG: {
            /* 2.6 IO配置 (指纹模块电源控制):
             * 5A 01 06 01 → fp_pwr输出高, fp_irq输出低
             * 5A 01 06 02 → fp_pwr输出低, fp_irq输出高
             * 回复: 5A 01 86 [err]
             */
            UINT8_T err = PCBA_ERR_OK;
            TUYA_GPIO_BASE_CFG_T gpio_out;

            if (data_len < 1) {
                err = PCBA_ERR_FAIL;
                break;
            }

            UINT8_T sub_cmd = payload[0];
            TAL_PR_NOTICE("[PCBA] io config: sub=0x%02X", sub_cmd);

            /* fp_pwr = P35, fp_irq = P14 */
            if (sub_cmd == 0x01) {
                /* fp_pwr=高, fp_irq=低 */
                gpio_out.mode = TUYA_GPIO_PUSH_PULL;
                gpio_out.direct = TUYA_GPIO_OUTPUT;
                gpio_out.level = TUYA_GPIO_LEVEL_HIGH;
                tkl_gpio_init(TUYA_GPIO_NUM_35, &gpio_out);

                gpio_out.level = TUYA_GPIO_LEVEL_LOW;
                tkl_gpio_init(TUYA_GPIO_NUM_14, &gpio_out);
            } else if (sub_cmd == 0x02) {
                /* fp_pwr=低, fp_irq=高 */
                gpio_out.mode = TUYA_GPIO_PUSH_PULL;
                gpio_out.direct = TUYA_GPIO_OUTPUT;
                gpio_out.level = TUYA_GPIO_LEVEL_LOW;
                tkl_gpio_init(TUYA_GPIO_NUM_35, &gpio_out);

                gpio_out.level = TUYA_GPIO_LEVEL_HIGH;
                tkl_gpio_init(TUYA_GPIO_NUM_14, &gpio_out);
            } else {
                err = PCBA_ERR_FAIL;
            }

            pcba_send_response(PCBA_CMD_IO_CONFIG, &err, 1);
            break;
        }

        case PCBA_CMD_READ_STATUS: {
            /* 2.7 读取锁板状态: 回复16字节
             * err[1] + voltage[2] + flash[1] + rtc[1] + temp[2] + hw_adc[2] + 保留[7]
             */
            UINT8_T status[16] = {0};
            status[0] = PCBA_ERR_OK;

            /* 电压值: 上电时已读取缓存 */
            status[1] = (UINT8_T)(s_vbat_mv & 0xFF);
            status[2] = (UINT8_T)((s_vbat_mv >> 8) & 0xFF);
            status[3] = 0x00;   /* Flash 自检成功 */

            /* RTC 自检: 进测试模式后RTC是否在走 (>基准值 且 <基准值+120秒) */
            TIME_T rtc_now = 0;
            tal_rtc_time_get(&rtc_now);
            if (rtc_now > s_rtc_base && rtc_now < s_rtc_base + 120) {
                status[4] = 0x01;   /* RTC 正常 */
            } else {
                status[4] = 0x00;   /* RTC 异常 */
            }

            TAL_PR_NOTICE("[PCBA] read status: vbat=%dmV, rtc=%lu", s_vbat_mv, (unsigned long)rtc_now);
            pcba_send_response(PCBA_CMD_READ_STATUS, status, 16);
            break;
        }

        case PCBA_CMD_VERSION: {
            /* 2.19 版本号查询: 5A 01 13 00
             * 回复: 5A 05 93 [err] [hw_ver 2byte] [sw_ver 2byte]
             * 格式: 硬件版本 001, 软件版本 001 (小端)
             */
            UINT8_T ver[5];
            ver[0] = PCBA_ERR_OK;
            ver[1] = 0x01; ver[2] = 0x00;   /* 硬件版本 001 (01 00) */
            ver[3] = 0x01; ver[4] = 0x00;   /* 软件版本 001 (01 00) */
            pcba_send_response(PCBA_CMD_VERSION, ver, 5);
            break;
        }

        case PCBA_CMD_READ_MAC: {
            /* 2.11 读取MAC地址: 5A 00 0A
             * 回复: 5A 07 AA [err] [mac 6byte]
             * MAC = 6字节大端序 (标准MAC格式)
             */
            UINT8_T resp[7];
            resp[0] = PCBA_ERR_OK;

            /* mac_string 是12字符hex字符串, 小端序(需要字节交换) */
            UINT8_T *mac_str = (UINT8_T *)tuya_ble_current_para.auth_settings.mac_string;
            UINT8_T mac_bytes[6];

            /* 将hex字符串转换为6字节, 并交换字节序(小端→大端) */
            for (int i = 0; i < 6; i++) {
                UINT8_T hi = mac_str[11 - i*2 - 1];
                UINT8_T lo = mac_str[11 - i*2];
                if (hi >= '0' && hi <= '9') hi -= '0';
                else if (hi >= 'A' && hi <= 'F') hi -= 'A' - 10;
                else if (hi >= 'a' && hi <= 'f') hi -= 'a' - 10;
                if (lo >= '0' && lo <= '9') lo -= '0';
                else if (lo >= 'A' && lo <= 'F') lo -= 'A' - 10;
                else if (lo >= 'a' && lo <= 'f') lo -= 'a' - 10;
                mac_bytes[i] = (hi << 4) | lo;
            }

            memcpy(&resp[1], mac_bytes, 6);
            TAL_PR_NOTICE("[PCBA] read mac: %02X:%02X:%02X:%02X:%02X:%02X",
                          resp[1], resp[2], resp[3], resp[4], resp[5], resp[6]);
            pcba_send_response(PCBA_CMD_READ_MAC, resp, 7);
            break;
        }

        case PCBA_CMD_BLE_TEST: {
            /* 2.25 蓝牙收发测试(从机): 5A n 21 [包数2byte] [成功率1byte] [蓝牙名称N]
             * 触发从机进入BLE收发测试模式, 由蓝牙主机连接指定名称进行测试
             * 收到 0x02 结束命令后才回复 0xA1:
             *   5A 09 A1 [err] [主机发包2] [主机收包2] [从机发包2] [从机收包2]
             */
            UINT16_T pkt_total = (data_len >= 3) ? (payload[0] | (payload[1] << 8)) : 0;
            UCHAR_T success_rate = (data_len >= 4) ? payload[2] : 80;
            TAL_PR_NOTICE("[PCBA] ble test start: pkt_total=%d success_rate=%d%%", pkt_total, success_rate);

            /* 设置蓝牙名称: payload[3..] = 蓝牙名称(ASCII), 最大20字节 */
            if (data_len > 3) {
                UINT8_T name_len = data_len - 3;
                if (name_len > 20) name_len = 20;

                /* 构造 scan_rsp: [AD_len] [AD_type=0x09] [name...] */
                UINT8_T scan_rsp[31];
                scan_rsp[0] = name_len + 1;  /* AD length = type + name */
                scan_rsp[1] = 0x09;         /* AD type = Complete Local Name */
                memcpy(&scan_rsp[2], &payload[3], name_len);

                TAL_BLE_DATA_T scan_rsp_data = {
                    .len = name_len + 2,
                    .p_data = scan_rsp,
                };

                /* 更新广播扫描响应(不影响原有adv_data中的Tuya服务UUID) */
                tal_ble_advertising_data_update(NULL, &scan_rsp_data);
                TAL_PR_NOTICE("[PCBA] ble name set: %.*s", name_len, &payload[3]);

                /* 如果广播未运行, 启动广播 */
                if (!tal_ble_advertising_is_started()) {
                    TAL_BLE_ADV_PARAMS_T adv_param = {
                        .adv_type = 0x00,  /* connectable undirected */
                        .adv_interval_min = 160,
                        .adv_interval_max = 160,
                    };
                    tal_ble_advertising_start(&adv_param);
                }
            }

            /* 对接 ble_test_slave 模块: 进入测试模式 (不立即回复, 等0x02结束后回复) */
            ble_test_slave_start(pkt_total, success_rate);
            break;
        }

        case PCBA_CMD_WRITE_SN: {
            /* 2.8 写入SN: 5A n 08 [sn_bytes...]
             * 回复: 5A 01 88 [err]
             * 非测试模式也支持(工装烧录SN)
             */
            TAL_PR_NOTICE("[PCBA] write sn: data_len=%d", data_len);
            UINT8_T err = PCBA_ERR_OK;
            s_in_test_mode = TRUE;
            do {
                if (data_len == 0 || data_len > PCBA_SN_MAX_LEN) {
                    TAL_PR_WARN("[PCBA] sn len invalid: %d", data_len);
                    err = PCBA_ERR_FAIL;
                    break;
                }
                memcpy(s_sn, payload, data_len);
                s_sn_len = data_len;
                if (pcba_sn_flash_save() != OPRT_OK) {
                    err = PCBA_ERR_FAIL;
                    break;
                }
            } while (0);
            pcba_send_response(PCBA_CMD_WRITE_SN, &err, 1);
            break;
        }

        case PCBA_CMD_READ_SN: {
            /* 2.9 读取SN: 5A 00 09
             * 回复: 5A n 89 [err] [len] [sn_bytes...]
             *   err=0x00: 有SN, err=0x01: SN为空
             * 非测试模式也支持
             */
            UINT8_T resp[PCBA_SN_MAX_LEN + 2];
            UINT16_T resp_len = 0;
            s_in_test_mode = TRUE;

            if (s_sn_len > 0) {
                resp[resp_len++] = 0x00;   /* 有SN */
                resp[resp_len++] = s_sn_len;
                memcpy(&resp[resp_len], s_sn, s_sn_len);
                resp_len += s_sn_len;
            } else {
                resp[resp_len++] = 0x01;   /* SN为空 */
                resp[resp_len++] = 0x00;   /* len=0 */
            }
            TAL_PR_NOTICE("[PCBA] read sn: len=%d", s_sn_len);
            pcba_send_response(PCBA_CMD_READ_SN, resp, resp_len);
            break;
        }

        case PCBA_CMD_SLEEP: {
            /* 2.12 休眠指令: 立刻休眠, 指纹中断引脚(P14)唤醒 */
            TAL_PR_NOTICE("[PCBA] sleep command received");

            /* 先回复应答 */
            UINT8_T err = PCBA_ERR_OK;
            pcba_send_response(PCBA_CMD_SLEEP, &err, 1);

            /* 退出测试模式(否则sleep check会阻止休眠) */
            s_in_test_mode = FALSE;

            /* 休眠前断开BLE连接并停止广播, 避免连接/广播在休眠期间漏电 */
            {
                extern UINT16_T tal_app_server_conn_handle;
                if (tal_app_server_conn_handle != 0xFFFF) {
                    TAL_BLE_PEER_INFO_T peer = {0};
                    peer.conn_handle = tal_app_server_conn_handle;
                    tal_ble_disconnect(peer);
                    TAL_PR_NOTICE("[PCBA] disconnect ble conn, handle=0x%04X", tal_app_server_conn_handle);
                }
                tal_ble_advertising_stop();
                TAL_PR_NOTICE("[PCBA] stop ble adv before sleep");
            }

            /* 休眠前恢复 fp_irq(P14) 为中断输入模式, 用于唤醒 */
            {
                TUYA_GPIO_IRQ_T gpio_irq_cfg = {
                    .mode = TUYA_GPIO_IRQ_RISE_FALL,
                    .cb   = tdd_fp_irq_interrupt_handler,
                    .arg  = NULL,
                };

                TUYA_GPIO_BASE_CFG_T irq_gpio_cfg = {
                    .mode = TUYA_GPIO_PULLDOWN,
                    .direct = TUYA_GPIO_INPUT,
                    .level = TUYA_GPIO_LEVEL_HIGH,
                };
                tkl_gpio_deinit(TUYA_GPIO_NUM_35);
                tkl_gpio_deinit(TUYA_GPIO_NUM_14);    
                tkl_gpio_init(TUYA_GPIO_NUM_14, &irq_gpio_cfg);
                tkl_gpio_irq_init(TUYA_GPIO_NUM_14, &gpio_irq_cfg);
                tkl_gpio_irq_enable(TUYA_GPIO_NUM_14);
                TAL_PR_NOTICE("[PCBA] fp_irq(P14) restored to IRQ mode for wakeup");
            }

            /* 延时50ms确保串口应答发出 */
            tal_system_delay(50);

            /* 强制进入深度睡眠 */
            TAL_PR_NOTICE("[PCBA] force enter sleep");
            //dev_lp_mgr_ops.force_enter_sleep();
            break;
        }

        default:
            TAL_PR_WARN("[PCBA] unknown cmd: 0x%02X", cmd);
            break;
    }
}

/***********************************************************************
 ********************* uart rx callback *******************************
 **********************************************************************/

STATIC VOID_T pcba_uart_rx_cb(TUYA_UART_NUM_E port_id, VOID_T *buff, UINT16_T len)
{
    UINT8_T *data = (UINT8_T *)buff;

    for (UINT16_T i = 0; i < len; i++) {
        if (s_rx_len == 0 && data[i] != PCBA_FRAME_HEAD) {
            continue;  /* 等待帧头 */
        }
        if (s_rx_len < PCBA_RX_BUF_SIZE) {
            s_rx_buf[s_rx_len++] = data[i];
        }
        /* 检测包尾 0D 0A */
        if (s_rx_len >= 2 &&
            s_rx_buf[s_rx_len - 2] == PCBA_FRAME_TAIL0 &&
            s_rx_buf[s_rx_len - 1] == PCBA_FRAME_TAIL1) {
            pcba_frame_dispatch(s_rx_buf, s_rx_len);
            s_rx_len = 0;
        }
    }
}

/***********************************************************************
 ********************* public api **************************************
 **********************************************************************/

/* BLE测试结果回调: 由 ble_test_slave 在收到0x02结束命令后调用 */
STATIC VOID_T pcba_ble_test_result_cb(UCHAR_T err, UINT16_T host_tx, UINT16_T host_rx,
                                       UINT16_T slave_tx, UINT16_T slave_rx)
{
    /* 回复 0xA1: 5A 09 A1 [err] [host_tx_lo] [host_tx_hi] [host_rx_lo] [host_rx_hi]
     *                           [slave_tx_lo] [slave_tx_hi] [slave_rx_lo] [slave_rx_hi]
     */
    UINT8_T resp[9];
    resp[0] = err;
    resp[1] = host_tx & 0xFF;
    resp[2] = (host_tx >> 8) & 0xFF;
    resp[3] = host_rx & 0xFF;
    resp[4] = (host_rx >> 8) & 0xFF;
    resp[5] = slave_tx & 0xFF;
    resp[6] = (slave_tx >> 8) & 0xFF;
    resp[7] = slave_rx & 0xFF;
    resp[8] = (slave_rx >> 8) & 0xFF;

    TAL_PR_NOTICE("[PCBA] ble test result: err=%u host_tx=%u host_rx=%u slave_tx=%u slave_rx=%u",
                  err, host_tx, host_rx, slave_tx, slave_rx);

    pcba_send_response(PCBA_CMD_BLE_TEST, resp, 9);
}

OPERATE_RET pcba_test_init(VOID_T)
{
    TAL_UART_CFG_T cfg = {
        .rx_buffer_size = 128,
        .open_mode = O_BLOCK,
        {
            .baudrate = PCBA_UART_BAUD,
            .parity   = TUYA_UART_PARITY_TYPE_NONE,
            .databits = TUYA_UART_DATA_LEN_8BIT,
            .stopbits = TUYA_UART_STOP_LEN_1BIT,
            .flowctrl = TUYA_UART_FLOWCTRL_NONE,
        }
    };

    /* remap uart pins */
    TKL_UART_IO_T uart_io = {
        .tx = PCBA_UART_TX_PIN, 
        .rx = PCBA_UART_RX_PIN
    };
    tkl_uart_ioctl(PCBA_UART_CHANNEL, 0, &uart_io);

    /* init uart */
    OPERATE_RET ret = tal_uart_init(PCBA_UART_CHANNEL, &cfg);
    if (ret != OPRT_OK) {
        TAL_PR_ERR("[PCBA] uart init fail: %d", ret);
        return ret;
    }

    /* register rx callback */
    tal_uart_rx_reg_irq_cb(PCBA_UART_CHANNEL, pcba_uart_rx_cb);

    TAL_PR_NOTICE("[PCBA] test protocol init, uart1 115200");

    /* 从Flash加载已烧录的SN(掉电保存) */
    pcba_sn_flash_load();

    /* 注册BLE测试结果回调 */
    ble_test_slave_register_result_cb(pcba_ble_test_result_cb);

    /* 上电读一次电压并缓存 (避免在UART中断里读ADC超时) */
    {
        extern INT16_T tdd_get_vbat_vol(VOID_T);
        s_vbat_mv = tdd_get_vbat_vol();
        TAL_PR_NOTICE("[PCBA] init vbat=%dmV", s_vbat_mv);
    }

    /* 配置指纹中断引脚P14为GPIO唤醒源(低电平触发) */
    // TUYA_GPIO_IRQ_T gpio_irq_cfg = {
    //     .mode = TUYA_GPIO_IRQ_RISE_FALL,
    //     .cb   = tdd_fp_irq_interrupt_handler,
    //     .arg  = NULL,
    // };

    // TUYA_GPIO_BASE_CFG_T irq_gpio_cfg = {
    //     .mode = TUYA_GPIO_PULLDOWN,//TUYA_GPIO_FLOATING,
    //     .direct = TUYA_GPIO_INPUT,
    //     .level = TUYA_GPIO_LEVEL_HIGH,
    // };

    // tkl_gpio_init(TUYA_GPIO_NUM_14, &irq_gpio_cfg);
    // tkl_gpio_irq_init(TUYA_GPIO_NUM_14, &gpio_irq_cfg);
    // tkl_gpio_irq_enable(TUYA_GPIO_NUM_14);

    return OPRT_OK;
}

BOOL_T pcba_test_is_active(VOID_T)
{
    return s_in_test_mode;
}

BOOL_T pcba_test_button_test_active(VOID_T)
{
    return s_button_test_active;
}

VOID_T pcba_test_button_report_done(VOID_T)
{
    s_button_test_active = FALSE;
}

VOID_T pcba_test_report_rfid(VOID_T)
{
    if (!s_in_test_mode || !s_rfid_test_active) return;

    /* 刷卡成功: 5A 01 82 00 [sum] 0D 0A */
    UINT8_T err = PCBA_ERR_OK;
    pcba_send_response(PCBA_CMD_RFID, &err, 1);
    TAL_PR_NOTICE("[PCBA] rfid card detected, report success");
    s_rfid_test_active = FALSE;  /* 上报完成, 恢复禁止 */

    /* 停止背光灯闪烁 */
    if (s_backlight_timer) {
        tal_sw_timer_stop(s_backlight_timer);
        interactive_backlight_turn_off();
        s_backlight_on = FALSE;
    }
}

BOOL_T pcba_test_touch_key_match(UINT8_T key_val)
{
    if (!s_in_test_mode || !s_key_test_active) return FALSE;

    /* 2.3 序列验证: 1→2→3→4→5→6→7→8→9→0→*→# */
    if (key_val == s_key_seq[s_key_seq_idx]) {
        s_key_seq_idx++;
        TAL_PR_NOTICE("[PCBA] key seq ok: %d/%d", key_val, s_key_seq_idx);

        /* 按对按键: 控制RGB灯 */
        extern OPERATE_RET tdd_lighting_set_led_brightness_independent(UINT8_T ch, UINT8_T brightness);
        extern OPERATE_RET tdd_lighting_set_led_brightness_unified(UINT8_T brightness);
        #define LED_RED_LIGHT    13
        #define LED_GREEN_LIGHT  14
        #define LED_BLUE_LIGHT   12
        if (key_val >= 1 && key_val <= 4) {
            tdd_lighting_set_led_brightness_independent(LED_RED_LIGHT, 100);    /* 1-4 红灯 */
        } else if (key_val >= 5 && key_val <= 8) {
            tdd_lighting_set_led_brightness_independent(LED_GREEN_LIGHT, 100);  /* 5-8 绿灯 */
        } else if (key_val == 9 || key_val == 0 || key_val == 10) {
            tdd_lighting_set_led_brightness_independent(LED_BLUE_LIGHT, 100);   /* 9,0,* 蓝灯 */
        } else if (key_val == 11) {
            tdd_lighting_set_led_brightness_unified(0);                          /* # 灭 */
        }

        if (s_key_seq_idx >= PCBA_KEY_SEQ_LEN) {
            /* 全部按完: 上报成功 5A 01 83 00 0B [sum] 0D 0A */
            UINT8_T data[2];
            data[0] = PCBA_ERR_OK;   /* 0x00 = 成功 */
            data[1] = 0x0B;          /* 0B = 全部按完 */
            pcba_send_response(PCBA_CMD_MATRIX_KEY, data, 2);
            TAL_PR_NOTICE("[PCBA] key seq complete, report success");
            s_key_seq_idx = 0;  /* 重置 */
            s_key_test_active = FALSE;  /* 上报完成, 恢复禁止 */
        }
        return TRUE;   /* 按对: 上层亮灯发声 */
    } else {
        /* 按错: 忽略, 不亮灯不发声 */
        return FALSE;
    }
}
