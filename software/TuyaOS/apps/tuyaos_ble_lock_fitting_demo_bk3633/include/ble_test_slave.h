/**
 * @file ble_test_slave.h
 * @brief 蓝牙收发测试 - 从机侧实现 (依据《蓝牙测试协议》2.25)
 *
 *        本设备作为 BLE 从机, 由工装通过 UART 0x21 命令进入测试模式,
 *        设置广播名称/测试包数/成功率阈值。
 *        蓝牙主机连接后发送 0x01 测试数据帧, 从机原样回包并统计;
 *        主机发送 0x02 结束命令后, 从机回 0x02 应答, 并通过回调上报
 *        统计结果给 PCBA 协议层, 由 PCBA 协议层回复 UART 0xA1。
 *
 *        BLE帧格式(定长 20 字节):
 *          [0]    帧头   0x5A
 *          [1]    数据长度 0x10 (包内容长度 16)
 *          [2]    命令码   0x01=测试数据 / 0x02=结束测试
 *          [3..18] 包内容 16 字节
 *          [19]   校验和   前 19 字节之和
 *
 * @version 1.0
 * @date 2026-12-25
 */

#ifndef __BLE_TEST_SLAVE_H__
#define __BLE_TEST_SLAVE_H__

#include "tuya_cloud_types.h"

#ifdef __cplusplus
extern "C" {
#endif

/***********************************************************************
 ********************* function ******************************************
 **********************************************************************/

/**
 * @brief 测试结果回调 (由 PCBA 协议层注册)
 * @param[in] err        0=pass, 1=fail
 * @param[in] host_tx    主机发包数 (工装设置)
 * @param[in] host_rx    主机收包数 (从0x02帧解析)
 * @param[in] slave_tx   从机发包数 (回包数)
 * @param[in] slave_rx   从机收包数 (0x01帧数)
 */
typedef VOID_T (*BLE_TEST_RESULT_CB)(UCHAR_T err, UINT16_T host_tx, UINT16_T host_rx,
                                      UINT16_T slave_tx, UINT16_T slave_rx);

/**
 * @brief 注册测试结果回调
 */
VOID_T ble_test_slave_register_result_cb(BLE_TEST_RESULT_CB cb);

/**
 * @brief 进入蓝牙测试模式 (由 UART 0x21 命令触发)
 * @param[in] pkt_total      测试包数 (主机应发的0x01帧数)
 * @param[in] success_rate   成功率阈值 (百分比, 如80=80%)
 */
VOID_T ble_test_slave_start(UINT16_T pkt_total, UCHAR_T success_rate);

/**
 * @brief 蓝牙连接建立(作为从机/peripheral)时调用
 */
VOID_T ble_test_slave_on_connect(USHORT_T conn_handle);

/**
 * @brief 蓝牙断开时调用, 清除连接状态
 */
VOID_T ble_test_slave_on_disconnect(VOID_T);

/**
 * @brief 透传: 主机 Write 通道收到的原始数据交给测试模块解析。
 * @return TRUE=已消费; FALSE=未处理
 */
BOOL_T ble_test_slave_on_write_data(UCHAR_T *p_data, USHORT_T len);

#ifdef __cplusplus
}
#endif

#endif /* __BLE_TEST_SLAVE_H__ */
