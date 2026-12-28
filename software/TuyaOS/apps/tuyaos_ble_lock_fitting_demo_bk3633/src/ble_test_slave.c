/**
 * @file ble_test_slave.c
 * @brief 蓝牙收发测试 - 从机侧实现 (依据《蓝牙测试协议》2.25)
 * @version 1.0
 * @date 2026-12-25
 */

#include "ble_test_slave.h"

#include <string.h>

#include "tal_log.h"
#include "tal_bluetooth.h"
#include "tal_sw_timer.h"

/***********************************************************************
 ********************* constant ( macro and enum ) *********************
 **********************************************************************/

#define BLE_TEST_FRAME_HEAD        0x5A
#define BLE_TEST_FRAME_LEN          20      /* 定长 20 字节 */
#define BLE_TEST_PAYLOAD_LEN        16      /* [3..18] */
#define BLE_TEST_FRAME_CMD_DATA     0x01    /* 测试数据命令 */
#define BLE_TEST_FRAME_CMD_END      0x02    /* 结束测试命令 */
#define BLE_TEST_PATTERN            0xAA    /* 包内容填充 */
#define BLE_TEST_RESP_TIMEOUT_MS    5000    /* 协议指令超时 5 秒 */

/***********************************************************************
 ********************* struct ******************************************
 **********************************************************************/

typedef struct {
    BOOL_T   in_test;            /* 是否处于测试模式 */
    USHORT_T conn_handle;       /* 当前 peripheral 连接句柄 */
    BOOL_T   connected;         /* 是否处于连接状态 */

    /* 工装下发参数 */
    UINT16_T pkt_total;         /* 工装设置的测试包数 */
    UCHAR_T  success_rate;      /* 工装设置的成功率阈值(%) */

    /* 统计 */
    UINT16_T rx_from_host;      /* 从机收到主机0x01帧数 */
    UINT16_T tx_to_host;        /* 从机发回主机0x01回包数 */
    UINT16_T host_total;        /* 主机声称发送包数(来自0x02帧) */
    UINT16_T host_reply;        /* 主机收到回包数(来自0x02帧) */

    /* 结果回调 */
    BLE_TEST_RESULT_CB result_cb;

    TIMER_ID timeout_timer;
} ble_test_slave_t;

/***********************************************************************
 ********************* variable ****************************************
 **********************************************************************/

STATIC ble_test_slave_t s_test = {0};

/***********************************************************************
 ********************* function ******************************************
 **********************************************************************/

/* 计算前 len 字节之和(校验和) */
STATIC UINT8_T ble_test_checksum(UCHAR_T *buf, USHORT_T len)
{
    UINT16_T sum = 0;
    for (UINT16_T i = 0; i < len; i++) {
        sum += buf[i];
    }
    return (UINT8_T)(sum & 0xFF);
}

/* 构造一帧并通过 Notify 发回主机 */
STATIC VOID_T ble_test_send_frame(UCHAR_T cmd, UCHAR_T *payload, USHORT_T payload_len, BOOL_T count_tx)
{
    UCHAR_T frame[BLE_TEST_FRAME_LEN] = {0};

    frame[0] = BLE_TEST_FRAME_HEAD;
    frame[1] = BLE_TEST_PAYLOAD_LEN;
    frame[2] = cmd;
    if (payload && payload_len > 0) {
        USHORT_T copy_len = (payload_len > BLE_TEST_PAYLOAD_LEN) ? BLE_TEST_PAYLOAD_LEN : payload_len;
        memcpy(&frame[3], payload, copy_len);
    }
    /* 包内容剩余部分填充 0xAA */
    for (USHORT_T i = 3; i < 3 + BLE_TEST_PAYLOAD_LEN; i++) {
        if (frame[i] == 0) {
            frame[i] = BLE_TEST_PATTERN;
        }
    }
    frame[19] = ble_test_checksum(frame, 19);

    TAL_BLE_DATA_T tx_data = {
        .len    = BLE_TEST_FRAME_LEN,
        .p_data = frame,
    };
    OPERATE_RET ret = tal_ble_server_common_send_with_conn_handle(s_test.conn_handle, &tx_data);
    if (ret == OPRT_OK && count_tx) {
        s_test.tx_to_host++;
    }
    TAL_PR_HEXDUMP_INFO("[BLE_TEST] TX frame:", frame, BLE_TEST_FRAME_LEN);
}

/* 5 秒超时 */
STATIC VOID_T ble_test_timeout_cb(TIMER_ID timer_id, VOID_T *arg)
{
    TAL_PR_WARN("[BLE_TEST] timeout 5s, no end-command. rx=%u tx=%u",
                s_test.rx_from_host, s_test.tx_to_host);
    if (s_test.timeout_timer) {
        tal_sw_timer_stop(s_test.timeout_timer);
        tal_sw_timer_delete(s_test.timeout_timer);
        s_test.timeout_timer = NULL;
    }
    s_test.in_test = FALSE;
}

STATIC VOID_T ble_test_timeout_start(VOID_T)
{
    if (s_test.timeout_timer == NULL) {
        tal_sw_timer_create(ble_test_timeout_cb, NULL, &s_test.timeout_timer);
    }
    if (s_test.timeout_timer) {
        tal_sw_timer_start(s_test.timeout_timer, BLE_TEST_RESP_TIMEOUT_MS, TAL_TIMER_ONCE);
    }
}

STATIC VOID_T ble_test_timeout_stop(VOID_T)
{
    if (s_test.timeout_timer) {
        tal_sw_timer_stop(s_test.timeout_timer);
        tal_sw_timer_delete(s_test.timeout_timer);
        s_test.timeout_timer = NULL;
    }
}

VOID_T ble_test_slave_register_result_cb(BLE_TEST_RESULT_CB cb)
{
    s_test.result_cb = cb;
}

VOID_T ble_test_slave_start(UINT16_T pkt_total, UCHAR_T success_rate)
{
    /* 重置统计 */
    s_test.in_test     = TRUE;
    s_test.pkt_total   = pkt_total;
    s_test.success_rate = success_rate;
    s_test.rx_from_host = 0;
    s_test.tx_to_host   = 0;
    s_test.host_total   = 0;
    s_test.host_reply   = 0;

    TAL_PR_INFO("[BLE_TEST] enter test mode: pkt_total=%u success_rate=%u%% connected=%d handle=0x%04X",
                pkt_total, success_rate, s_test.connected, s_test.conn_handle);
    if (!s_test.connected) {
        TAL_PR_INFO("[BLE_TEST] waiting for host connect...");
    }
}

VOID_T ble_test_slave_on_connect(USHORT_T conn_handle)
{
    s_test.conn_handle = conn_handle;
    s_test.connected   = TRUE;
    TAL_PR_INFO("[BLE_TEST] peripheral connected, handle=0x%04X, in_test=%d",
                conn_handle, s_test.in_test);
    if (s_test.in_test) {
        TAL_PR_INFO("[BLE_TEST] ready: waiting for host 0x01 test frames...");
    }
}

VOID_T ble_test_slave_on_disconnect(VOID_T)
{
    TAL_PR_INFO("[BLE_TEST] peripheral disconnected, rx=%u tx=%u",
                s_test.rx_from_host, s_test.tx_to_host);
    s_test.connected   = FALSE;
    s_test.conn_handle = 0xFFFF;
    ble_test_timeout_stop();
    s_test.in_test = FALSE;
}

BOOL_T ble_test_slave_on_write_data(UCHAR_T *p_data, USHORT_T len)
{
    if (p_data == NULL || len == 0) {
        return FALSE;
    }
    if (!s_test.connected) {
        return FALSE;
    }

    /* 收到任何写数据都打印, 便于调试 */
    TAL_PR_HEXDUMP_INFO("[BLE_TEST] RX raw:", p_data, len);

    /* 未进入测试模式: 回显收到的原始数据 */
    if (!s_test.in_test) {
        TAL_PR_INFO("[BLE_TEST] not in test mode, echo back raw (%u bytes)", len);
        TAL_BLE_DATA_T echo = {
            .len    = len,
            .p_data = p_data,
        };
        OPERATE_RET ret = tal_ble_server_common_send_with_conn_handle(s_test.conn_handle, &echo);
        TAL_PR_INFO("[BLE_TEST] echo notify ret=0x%04X conn=0x%04X", ret, s_test.conn_handle);
        if (ret == OPRT_OK) {
            s_test.tx_to_host++;
        }
        return TRUE;
    }

    /* ===== 测试模式: 严格按协议解析 ===== */
    /* 定长 20 字节帧 */
    if (len < BLE_TEST_FRAME_LEN) {
        TAL_PR_WARN("[BLE_TEST] short frame len=%u (<20), echo only", len);
        TAL_BLE_DATA_T echo = { .len = len, .p_data = p_data };
        tal_ble_server_common_send_with_conn_handle(s_test.conn_handle, &echo);
        s_test.tx_to_host++;
        return TRUE;
    }

    /* 只认 0x5A 帧头 */
    if (p_data[0] != BLE_TEST_FRAME_HEAD) {
        TAL_PR_WARN("[BLE_TEST] bad head 0x%02X (expect 0x5A), echo", p_data[0]);
        TAL_BLE_DATA_T echo = { .len = len, .p_data = p_data };
        tal_ble_server_common_send_with_conn_handle(s_test.conn_handle, &echo);
        s_test.tx_to_host++;
        return TRUE;
    }

    /* 校验和: 前 19 字节之和 与 第 20 字节比对 */
    UINT8_T cksum_calc = ble_test_checksum(p_data, 19);
    if (cksum_calc != p_data[19]) {
        TAL_PR_WARN("[BLE_TEST] checksum mismatch: calc=0x%02X recv=0x%02X",
                    cksum_calc, p_data[19]);
        return TRUE;
    }

    UCHAR_T cmd = p_data[2];
    TAL_PR_HEXDUMP_INFO("[BLE_TEST] RX frame:", p_data, BLE_TEST_FRAME_LEN);

    if (cmd == BLE_TEST_FRAME_CMD_DATA) {
        /* 0x01: 测试数据命令 -> 原样回包 */
        s_test.rx_from_host++;
        ble_test_timeout_start();
        UCHAR_T echo_payload[BLE_TEST_PAYLOAD_LEN];
        memcpy(echo_payload, &p_data[3], BLE_TEST_PAYLOAD_LEN);
        ble_test_send_frame(BLE_TEST_FRAME_CMD_DATA, echo_payload, BLE_TEST_PAYLOAD_LEN, TRUE);
        TAL_PR_INFO("[BLE_TEST] 0x01 echo: rx=%u tx=%u", s_test.rx_from_host, s_test.tx_to_host);
    } else if (cmd == BLE_TEST_FRAME_CMD_END) {
        /* 0x02: 结束测试命令
         * 帧格式: 5A 10 02 [host_tx_lo] [host_tx_hi] [host_rx_lo] [host_rx_hi] [success_rate] AA..AA [cksum]
         *   [3..4] 主机发送包数(小端)
         *   [5..6] 主机收到回复包数(小端)
         *   [7]   成功率(1byte)
         */
        s_test.host_total = p_data[3] | (p_data[4] << 8);
        s_test.host_reply  = p_data[5] | (p_data[6] << 8);
        UCHAR_T host_success_rate = p_data[7];
        ble_test_timeout_stop();

        /* 回 0x02 应答: 16字节全0xAA (协议应答, 不计入测试包数) */
        UCHAR_T ack_payload[BLE_TEST_PAYLOAD_LEN];
        memset(ack_payload, BLE_TEST_PATTERN, BLE_TEST_PAYLOAD_LEN);
        ble_test_send_frame(BLE_TEST_FRAME_CMD_END, ack_payload, BLE_TEST_PAYLOAD_LEN, FALSE);

        /* ===== 计算通过率并判定 ===== */
        /* Step2: 从机收到的0x01包数 vs 工装设置的pkt_total, 计算实际成功率 */
        UCHAR_T err = 0x00; /* 0=pass */

        if (s_test.pkt_total > 0) {
            UINT16_T slave_rate = (s_test.rx_from_host * 100) / s_test.pkt_total;
            TAL_PR_INFO("[BLE_TEST] slave success rate: %u/%u = %u%% (threshold=%u%%)",
                        s_test.rx_from_host, s_test.pkt_total, slave_rate, s_test.success_rate);
            if (slave_rate < s_test.success_rate) {
                err = 0x01;
                TAL_PR_WARN("[BLE_TEST] FAIL: slave_rate=%u%% < threshold=%u%%",
                            slave_rate, s_test.success_rate);
            }
        } else {
            err = 0x01;
            TAL_PR_WARN("[BLE_TEST] FAIL: pkt_total=0");
        }

        /* Step3: 计算主机实际成功率 */
        if (s_test.host_total > 0) {
            UINT16_T actual_rate = (s_test.host_reply * 100) / s_test.host_total;
            TAL_PR_INFO("[BLE_TEST] host success rate: %u/%u = %u%% (threshold=%u%%)",
                        s_test.host_reply, s_test.host_total, actual_rate, s_test.success_rate);
            if (actual_rate < s_test.success_rate) {
                err = 0x01;
                TAL_PR_WARN("[BLE_TEST] FAIL: actual_rate=%u%% < threshold=%u%%",
                            actual_rate, s_test.success_rate);
            }
        } else {
            err = 0x01;
            TAL_PR_WARN("[BLE_TEST] FAIL: host_total=0");
        }

        TAL_PR_INFO("[BLE_TEST] ===== summary =====");
        TAL_PR_INFO("[BLE_TEST] pkt_total=%u success_rate=%u%%", s_test.pkt_total, s_test.success_rate);
        TAL_PR_INFO("[BLE_TEST] slave_rx=%u slave_tx=%u", s_test.rx_from_host, s_test.tx_to_host);
        TAL_PR_INFO("[BLE_TEST] host_tx=%u host_rx=%u", s_test.host_total, s_test.host_reply);
        TAL_PR_INFO("[BLE_TEST] err=%u (%s)", err, err ? "FAIL" : "PASS");
        TAL_PR_INFO("[BLE_TEST] =======================");

        /* 通过回调上报结果给 PCBA 协议层 */
        if (s_test.result_cb) {
            s_test.result_cb(err, s_test.host_total, s_test.host_reply,
                             s_test.tx_to_host, s_test.rx_from_host);
        }

        /* 结束后退出测试模式 */
        s_test.in_test = FALSE;
    } else {
        TAL_PR_WARN("[BLE_TEST] unknown cmd 0x%02X", cmd);
    }

    return TRUE;
}
