/**
 * @file ble_test_slave.h
 * @brief 蓝牙收发测试 - 从机侧实现 (依据《蓝牙测试协议》2.22)
 *
 *        本设备作为 BLE 从机, 通过按键1(BUTTON_SNESOR_FUNCTION)按下进入测试模式,
 *        并打印日志。主机(工装/OB_BLE)连接后向 Write 通道下发 20 字节定长帧,
 *        从机收到 0x01 测试数据命令后原样回包(Notify), 收到 0x02 结束命令后
 *        回 0x02 应答并统计收发包数。不经过串口协议触发。
 *
 *        帧格式(定长 20 字节):
 *          [0]    帧头   0x5A
 *          [1]    数据长度 0x10 (包内容长度 16)
 *          [2]    命令码   0x01=测试数据 / 0x02=结束测试
 *          [3..18] 包内容 16 字节
 *          [19]   校验和   前 19 字节之和
 *
 * @version 1.0
 * @date 2026-12-23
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
 * @brief 按键1 触发进入蓝牙测试模式 (打印日志, 等待主机连接发包)
 *        重复按下可重置测试统计。
 */
VOID_T ble_test_slave_start(VOID_T);

/**
 * @brief 蓝牙连接建立(作为从机/peripheral)时调用, 记录连接句柄并打印
 * @param[in] conn_handle 连接句柄
 */
VOID_T ble_test_slave_on_connect(USHORT_T conn_handle);

/**
 * @brief 蓝牙断开时调用, 清除连接状态并退出测试模式
 */
VOID_T ble_test_slave_on_disconnect(VOID_T);

/**
 * @brief 透传: 主机 Write 通道收到的原始数据交给测试模块解析。
 *        非测试模式或非 0x5A 帧时返回 FALSE, 交由上层(Tuya 协议)处理。
 *
 * @param[in] p_data 收到的数据
 * @param[in] len    数据长度
 * @return TRUE=已被本模块消费; FALSE=未处理, 需上层继续分发
 */
BOOL_T ble_test_slave_on_write_data(UCHAR_T *p_data, USHORT_T len);

#ifdef __cplusplus
}
#endif

#endif /* __BLE_TEST_SLAVE_H__ */
