/**
 * @file pcba_test_protocol.h
 * @brief 蓝牙锁PCBA生产测试协议 - 精简版(仅进/出测试模式)
 *
 * 串口: 指纹串口 UART1 (P16=RX, P17=TX), 115200
 * 帧格式: 5A [len] [cmd] [data...] [sum] 0D 0A
 *   len = 纯数据长度(不含cmd)
 *   sum = 全部字节(含帧头)之和 mod 256
 */

#ifndef __PCBA_TEST_PROTOCOL_H__
#define __PCBA_TEST_PROTOCOL_H__

#include "tuya_cloud_types.h"

/* 命令码 */
#define PCBA_CMD_ENTER_TEST    0x01   /* 进入/退出测试模式 */
#define PCBA_CMD_RFID          0x02   /* 2.2 刷卡测试 */
#define PCBA_CMD_MATRIX_KEY    0x03   /* 2.3 触摸按键测试 */
#define PCBA_CMD_BUTTON        0x05   /* 2.5 按键检测 */
#define PCBA_CMD_IO_CONFIG     0x06   /* 2.6 IO配置 */
#define PCBA_CMD_READ_STATUS   0x07   /* 2.7 读取锁板状态 */
#define PCBA_CMD_WRITE_SN      0x08   /* 2.8 写入SN */
#define PCBA_CMD_READ_SN      0x09   /* 2.9 读取SN */
#define PCBA_CMD_VERSION       0x13   /* 2.19 版本号查询 */
#define PCBA_CMD_SLEEP          0x0C   /* 2.12 休眠指令 */
#define PCBA_CMD_READ_MAC      0x0B   /* 2.11 读取MAC地址 */
#define PCBA_CMD_BLE_TEST       0x21   /* 2.25 蓝牙收发测试(从机) */

/* 错误码 */
#define PCBA_ERR_OK            0x00
#define PCBA_ERR_FAIL          0x01
#define PCBA_ERR_WAIT          0x02

/**
 * @brief 初始化PCBA测试协议模块(串口115200 + 注册接收回调)
 */
OPERATE_RET pcba_test_init(VOID_T);

/**
 * @brief 检查是否在PCBA产测模式
 */
BOOL_T pcba_test_is_active(VOID_T);

/**
 * @brief 刷卡成功上报(由NFC事件拦截调用)
 *        主动发送 5A 01 82 00 [sum] 0D 0A
 */
VOID_T pcba_test_report_rfid(VOID_T);

/**
 * @brief 触摸按键序列验证(由pwd事件rcv_key_val处调用)
 *        按对当前期望按键才返回TRUE(上层亮灯发声), 按错返回FALSE
 *        按完12个键(1→2→3→4→5→6→7→8→9→0→*→#)后上报 5A 01 83 00 0B
 * @return TRUE=按对, FALSE=按错
 */
BOOL_T pcba_test_touch_key_match(UINT8_T key_val);

/**
 * @brief 发送PCBA应答帧(cmd | 0x80)
 */
VOID_T pcba_send_response(UINT8_T cmd, UINT8_T *data, UINT16_T data_len);

/**
 * @brief UART接收数据处理(由fp_uart_irq_rx_cb调用)
 */
VOID_T pcba_test_uart_rx(UINT8_T *data, UINT16_T len);

#endif
