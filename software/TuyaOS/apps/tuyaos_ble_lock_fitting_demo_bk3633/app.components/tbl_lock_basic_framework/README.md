# [tbl_lock_basic_framework](https://cde.tuya-inc.com:7799/projects/207674/summary)

## 文件列表

| 名称        | 是否必须 | 说明                                                         |
| ----------- | -------- | ------------------------------------------------------------ |
| include     | 必选     | 头文件目录，存放对外头文件，可以有子文件夹                   |
| src         | 必选     | 源文件目录，存放源文件和对内头文件，可以有子文件夹           |
| apps_demo   | 可选     | apps产品demo目录，不参与工程编译，适配门锁框架组件更改，使用时复制或同步到/apps文件夹 |
| IoTOSconfig | 可选     | 组件能力配置文件，通过宏定义配置组件的能力                   |
| local.mk    | 必选     | 组件编译描述文件（选择编译的源文件/头文件时依赖IoTOSconfig文件） |
| README.md   | 必选     | 描述文档                                                     |
| .git        | 可选     | 忽略                                                         |

## 功能描述

门锁基础框架，实现门锁常用功能和事件调度

### 依赖条件

实现上述功能所依赖的软硬件

## 设计细节

[tuya_smartlock_sdk_version.h](tuya_smartlock_sdk_version.h):宏定义SDK版本号

[tuya_smartlock_config.h](tuya_smartlock_config.h)：门锁默认配置项

[tbl_lock_comm_def.h](tbl_lock_comm_def.h)：门锁枚举/类型/结构体等定义

[tbl_lock_include.h](tbl_lock_interactive.h)：应用组件头文件包含

[tbl_lock_vbat](tbl_lock_vbat.h)：门锁电量相关的逻辑

[tbl_lock_storage](tbl_lock_storage.h)：门锁存储相关的逻辑

[tbl_lock_settings](tbl_lock_settings.h)：门锁设置相关的逻辑

[tbl_lock_record_mgr](tbl_lock_settings.h)：门锁记录管理相关的逻辑

[tbl_lock_operate_lock](tbl_lock_operate_lock.h)：门锁开关控制的逻辑

[tbl_lock_main](tbl_lock_main.h)：门锁事件调度和初始化的逻辑

[tbl_lock_interactive](tbl_lock_interactive.h)：门锁人机交互相关的逻辑

[tbl_lock_ekeys_mgr](tbl_lock_ekeys_mgr.h)：门锁电子密钥相关的逻辑

[tbl_lock_ekeys_locking_mgr](tbl_lock_ekeys_locking_mgr.h)：门锁电子密钥锁定相关的逻辑

[tbl_lock_dp_report](tbl_lock_dp_report.h)：dp数据上报相关的逻辑

[tbl_lock_dp_parse](tbl_lock_dp_parse.h)：dp指令解析相关的逻辑

[tbl_lock_button_sensor](tbl_lock_comm_def.h)：按键检测相关的逻辑

[tbl_lock_comm](tbl_lock_comm_def.h)：其他通用功能相关的逻辑

## 使用场景

### 场景1

描述具体的使用步骤

### 场景2

描述具体的使用步骤

