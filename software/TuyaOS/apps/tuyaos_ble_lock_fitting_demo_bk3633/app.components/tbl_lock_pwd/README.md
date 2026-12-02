# [tbl_lock_pwd](https://registry.code.tuya-inc.top/embtuyaoscategory/bt/components/tbl_smartlock_pwd)

[CDE](https://cde.tuya-inc.com:7799/projects/200846/summary?projectId=200846) 

## 文件列表

| 名称     | 是否必须 | 说明      |
| -------- | ------- | --------- |
| include  | 必选  | 头文件目录，存放对外头文件，可以有子文件夹 |
| src      | 可选    | 源文件目录，存放源文件和对内头文件，可以有子文件夹 |
| config.json | 必选 | 组件依赖描述文件（保留，暂不使用） |
| IoTOSconfig | 可选 | 组件能力配置文件，通过宏定义配置组件的能力 |
| local.mk | 必选  | 组件编译描述文件（选择编译的源文件/头文件时依赖IoTOSconfig文件） |
| README.md | 必选 | 描述文档 |
| .git/.gitignore | 可选 | 忽略 |

## 功能描述

门锁密码输入及分配处理逻辑

### 依赖条件

实现上述功能所依赖的软硬件

## 设计细节

tbl_lock_pwd_basic：密码开锁的基础逻辑

tbl_lock_pwd_local_add：本地添加密码功能

tbl_lock_pwd_matching：虚位密码比对功能

tbl_lock_pwd_menu：借助密码盘进行菜单操作功能

tbl_lock_pwd_smudge_clear：开锁痕迹清理，一种开锁前输入随机数值混淆正确密码输入，避免被人根据密码盘上的开锁痕迹推测出密码的逻辑

## 使用场景

### 场景1

描述具体的使用步骤

### 场景2

描述具体的使用步骤

