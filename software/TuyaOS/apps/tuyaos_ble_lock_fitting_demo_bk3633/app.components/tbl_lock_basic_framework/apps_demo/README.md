author: Tuya
summary: tuya ble lock demo
id: tuyaos_ble_lock_xxxxxx_demo
categories: quickstart,markdown
environments: Web
status: Published

# 涂鸦蓝牙门锁开发者文档

## 前言

- 该开发文档旨在为开发者介绍SDK的文件结构和功能，帮助开发者快速了解并掌握涂鸦蓝牙门锁的开发流程。
- 本文档适用于有一定编程基础且希望深入了解嵌入式系统开发流程、技术要点和最佳实践的工程师和技术人员。内容将详细介绍蓝牙门锁的嵌入式软件架构设计、代码编写、调试、测试以及最终的产品化过程。通过本文档，读者将能够系统地掌握蓝牙门锁开发的核心技能，提升项目实施效率，确保产品质量和可靠性。

- 编码规范建议
  - 命名规范
    - 变量/函数来源，即该变量/函数一般以文件名称作为前缀。
    - 变量/函数大致的功能功能或作用的区域
    - 变量/函数以下划线分割，全部小写。
    - 变量/函数命名要符合动宾结构
  - 函数规范
    - 对函数尽量以 OPERATE_RET 作为返回值
    - 如果该函数是为了获取某个数值，以传入指针的方式作为入参
    - 入参尽量小于4，如果大于4则需要考虑传入结构体或拆分函数
    - 单一函数代码最好不要超过100行，当一文件最好不要超过1000行
  - 变量规范
    - 所有变量在定义的时候都要赋默认值
    - 如果无法在定义的时候就赋值，则需要在该变量所在 .c 的文件的  init  函数中进行赋值的初始化

## 开发环境搭建

- 硬件要求
  - windows10 以上的PC
  - FR801X/BK3633/GR551X等蓝牙开发板或门锁板
- 软件安装和配置
  - KEIL5、python 3.8.10、VS Code 以及Tuya Wind IDE插件
- 必备工具介绍
  - UART 串口工具（CH340/CP210x）
  - 串口助手（SSCOM/windTerm）

## IOT平台产品创建

1. 进入[涂鸦IOT平台](iot.tuya.com)，创建产品：标准类目->智能锁->家用门锁pro，智能化方式选择产品开发，通讯协议选择蓝牙。

   ![创建产品](https://images.tuyacn.com/fe-static/docs/img/38c462ac-69d9-4b06-86f9-b9d55d748844.png) 

2. 根据网页提示，分别配置好：01功能定义 02设备交互后，来到03硬件开发。云端接入方式选择tuyaos，云端接入硬件选择目标 Bluetooth芯片。

   ![硬件开发](https://images.tuyacn.com/fe-static/docs/img/148cc6e4-c591-44d9-b8ed-dd737342014a.png) 

3. 点击"免费领取2个授权码"，备用。

## 授权和使用

在研发和量产阶段，本开发包及其固件需要使用涂鸦授权码才能连接云端。开发者可以在IOT平台的产品硬件开发标签页免费领取两个授权码，或购买更多授权码。授权码的交付形式可选择生产凭证或授权码清单。生产凭证可通过涂鸦生产解决方案工具直接进行授权，而授权码清单则以明文形式提供授权码信息，开发者可以自定义协议进行授权。

开发包默认使用串口授权工具进行授权，具体操作请参考《涂鸦产测授权指导文档》。

在研发验证阶段，开发者可以通过授权码清单的方式获取授权，直接将单个授权码信息写入代码中。编译并烧录生成的固件后，即可连接云端使用。请注意，一组授权码只能供一台设备使用。

- tuya_ble_protocol_callback.h：当开发者需要将授权码直接写入代码时，请将领取的授权码信息和IOT平台创建的PID替换以下宏定义，并在功能参数配置中将 [enable] used ext license for debug 选项启用。

  > [ * ] used ext license for debug    // 详见下段功能参数配置教程

```c
#define TY_DEVICE_NAME        "LOCK"                           //!< 广播设备名
#define TY_DEVICE_PID         "xxxxxxxx"                        //!< 设备PID
#define TY_DEVICE_MAC         "XXXXXXXXXXXX"                    //!< 授权码MAC
#define TY_DEVICE_DID         "XXXXXXXXXXXXXXXX"                //!< 授权码UUID
#define TY_DEVICE_AUTH_KEY    "XXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXX"  //!< 授权码AUTH_KEY
```

- 在量产阶段，请使用授权工具进行授权，此时开发包的功能配置应将 used ext license for debug 选项禁用。具体授权流程请参考《涂鸦产测授权指导文档》。

  > [  ] used ext license for debug

## 功能参数配置

涂鸦针对开发者提供了Tuya IoT Configuration 能力，该能力可以通过图形化界面的方式对工程中的关键参数进行配置。入口如下：在目录 apps\tuyaos_ble_lock_xxxxxx_demo 上鼠标右击选择config project

![config project](https://images.tuyacn.com/fe-static/docs/img/c8175d5f-ecfe-46cd-bc3d-a17106b570fb.png) 

输入版本号回车后进入Tuya IoT Configuration界面

![Configuration界面](https://images.tuyacn.com/fe-static/docs/img/302f4ee0-a60f-4f3a-933e-1d5ff6860f02.png)

这里有两个菜单，APP菜单为用户应用代码的配置，COMP为组件配置。

**有些配置项有比较复杂的细节描述，介于显示页面的观感而不在主页面一一展示，如果用户需要了解细节，可以试着在对应的设置项上输入 ？ 来进入详情页查阅说明信息。**

### APP Config：

![APP Config](https://images.tuyacn.com/fe-static/docs/img/75380410-28d4-4d6e-b0c8-f9ad0384419e.png)

下面对每个菜单的重点内容进行介绍：

- used ext license for debug
  - ENABLE： 使用外部（固件写死）授权码
  - DISABLE： 使用授权工具授权

- enable log
  - ENABLE：使能log打印
  - log config ---> 配置打开不同类型的log
- enable on-chio ble function
  - ENABLE：使能板载蓝牙功能
  - ble config ---> 配置蓝牙相关功能参数
    - ble adv interval：蓝牙广播间隔
    - ble communicate timeout period：蓝牙连接超时时长
    - ble continue adv mode：蓝牙持续广播模式
    - support ble file issue：支持蓝牙文件（语音文件）更新
- enable button sensor module
  - ENABLE：使能按键模块
  - sensor config ---> 按键功能配置
    - latch body type ：门闩类型
      - normal-lock body [without signal] ：普通半自动锁体
      - deadbolt body ： deadbolt 锁体
      - electronic-lock body [with signal] ：带电子信号检测的锁体
    - button channal config ---> ：按键通道配置：如门铃键、设置键、电子反锁键、童锁键等
- enable lighting module
  - ENABLE：使能灯光交互模块

- enable product test function
  - ENABLE：支持涂鸦产测功能

- lock peripheral simulator
  - ENABLE：使能涂鸦模拟外设驱动

### COMP Config：

![COMP Config](https://images.tuyacn.com/fe-static/docs/img/096a660e-f94b-462a-b5f1-a9ce7403bff3.png)

COMP config是组件配置，集合了门锁各个组件的配置，如某些功能的开关和配置参数等。此处简要介绍一下tbl_lock_basic_framework的组件配置，其他组件配置项如有疑惑，具体参照各个组件的介绍文档。

进入tbl_lock_basic_framework config的子菜单配置项如下：

![lock basic framework Config](https://images.tuyacn.com/fe-static/docs/img/0a8efd77-86ae-4d59-88da-8c21d517fe97.png)

- ekeys config  ---> ：电子密钥配置

  - ekeys allocation policy --->：电子密钥存储策略

    - independent ：独立分区存储
    - unified ：统一存储

    - ekeys locking policy --->：电子密钥锁定策略
      - independent ：独立锁定
      - unified ：统一锁定

  - 当选中ekeys allocation policy (independent)时，会出现下述配置项，用于分别配置指纹（fp）、密码(pwd)、卡片(nfc)、人脸(face)等开锁方式的最大数量。

    - fp capacity：指纹最大录入个数

    - pwd capacity

    - nfc capacity

    - face capacity

  - 当选中ekeys allocation policy (unified)时，会出现下述配置项，用于配置所有开锁方式的最大总数。
    - ekeys total capacity

  - 当选中ekeys locking policy (independent)时，会出现下述配置项，用于独立配置每种开锁方式的试错锁定的次数。

    - fp trials number：指纹试错锁定的次数，连续验证失败超过该次数时，密钥将被锁定

    - pwd trials number

    - nfc trials number

    - bm trials number[face/ palm vein/ finger vein/ iris]

    - locking duration, unit: minute ： 试错锁定时，密钥锁定时长

  - 当选中ekeys locking policy (unified)时，会出现下述配置项，用于配置试错锁定的次数。

    - ekeys total trials number ：连续验证任意密钥失败总次数超过该次数时，所有密钥都将被锁定

    - locking duration, unit: minute ： 试错锁定时，密钥锁定时长

  - ekeys suspend when already unlock：
    - ENABLE：已开锁未上锁前，电子密钥被挂起，无法重复验证再次解锁

- reset factory config  ---> ： 恢复出厂设置功能配置

  - reset factory need admin ekeys auth：恢复出厂设置需要验证管理员
    - 当ENABLE时，会出现下述配置项，用于配置恢复出厂设置时，验证的管理员密钥的类型和等待验证管理员超时时间。
      - reset factory auth admin nfc
      - reset factory auth admin fp
      - reset factory auth admin bm
      - local reset factory timeout period：等待验证管理员超时时长
      - local reset factory admin auth retry errs：等待验证管理员试错次数

- General function config  ---> ： 通用功能配置

  - support guard mode：支持布防模式
  - support close automatic lock(select DP33)：支持关闭自动落锁
  - support electronic anti lock-indoor：支持电子反锁
  - support mechanical anti lock-indoor：支持机械反锁
  - support doorbell call：支持门铃呼叫
  - ......：其他更多功能

- General parameter config  ---> ：通用参数配置

  * motor parameter config ：电机相关参数

    - motor rotate period：开关锁时，电机转动时长

    - motor auto reverse period：开锁后，自动落锁时长

  - battery parameter config：电量相关参数
    - battery report mode (vbat percentage)  --->：电量上报模式（上报电量百分比或电量状态）
    - vbat auto determine voltage range：自动检测电池电压范围 
      - ENABLE：（场景：当门锁需要同时支持4节干电池（6V）供电，也支持7.4V锂电池供电，干电池电压范围5.8V~6.4V， 锂电池电压范围7.0V~8.4V，根据当前实际读取的电池电压值所处的电压范围，确定电池类型和电量百分比）
      - 当DISABLE时，会出现下述配置项，用于配置电池电压的最大值和最小值
        - Minimum battery voltage
        - Maximum battery voltage
    - Low battery alarm threshold [%] ：低电告警的电量阈值
    - empty battery alarm threshold [%] ：电量耗尽告警的电量阈值
    - How long after unlocking do vbat measure [unit:ms] ：开锁后电量检测延迟时间（避免电机转动、声光播放干扰电量检测）
    - vbat empty power modde disable interactive：电量耗尽时是否关闭声光指示
    - support vbat replace record：是否支持更换电池记录上报
    - support adjust motor speed according to battery：是否支持根据电量调整电机速度

## 固件编译下载

1. 在目录 apps\tuyaos_ble_lock_xxxxxx_demo 上鼠标右击选择build project，随后在弹框处输入自定义固件版本号，等待编译完成。固件通常在..\software\.路径下

2. 请点击[涂鸦子设备开发平台](https://developer.tuya.com/cn/docs/iot-device-dev/bluetooth_platform?id=Kc6fd92l28kkm)，根据您所选的蓝牙板或门锁板的芯片型号，按照相应的芯片平台固件烧录教程进行操作。

3. 烧录成功后，用串口调试助手（SSCOM）打开串口模块2的串口，波特率115200；给开发板复位，可见开发板打印log，即表示固件成功下载并运行。如果配置了打开广播，此时，应该可以使用涂鸦智能APP搜索并绑定该门锁，并进行数据交互。

![log](https://images.tuyacn.com/fe-static/docs/img/801bc0dc-f4d4-40f3-bc5f-e9ad195840ce.png)  

## 门锁开发包框架介绍

![framework](https://images.tuyacn.com/fe-static/docs/img/417b101b-431a-4be7-b55a-a9246a46b864.png) 

### 1. **app.components：业务组件**

- **tbl_lock_basic_framework**：门锁基础框架组件，包含门锁的基础功能。
- **tbl_lock_ble_gw**：蓝牙网关组件。
- **tbl_lock_dp_ble_pro**：蓝牙 DP 交互组件。
- **tbl_lock_fp**：指纹解锁相关逻辑组件。
- **tbl_lock_nfc**：NFC 刷卡解锁相关逻辑组件。
- **tbl_lock_pwd**：密码解锁相关逻辑组件。
- **tbl_lock_pwd_secure**：离线动态密码相关逻辑组件。
- **tbl_lock_bm_face**：人脸解锁相关逻辑组件。
- **tbl_lock_combine_auth**：双重验证解锁相关逻辑组件。
- **tbl_lock_sleep_mgr**：休眠管理组件。
- **tbl_lock_voice_file**：语音文件下发组件。
- **tbs_algorithm_fpe**：FPE 算法组件。
- **tbs_digital_menu**：数字菜单组件。
- **tbs_number_base_conversion**：进制转换组件。
- **tbs_storage_env**：ENV 存储组件。
- **tfm_lock_peripheral_simulator**：虚拟外设上位机交互组件。
- **tdl_lock_port**：外设适配层组件。

### 2. **app.drivers：驱动组件**

- **tdd_button_sensor**：按键驱动组件。
- **tdd_voice_fr801x**：8018 音频播放驱动组件。
- **tdd_nfc_ws1850s**：WS1850S 芯片刷卡驱动组件。
- **tdd_touch_tsm12m**：TSM12M 触摸驱动组件。
- **tdd_fp_synochip**：Synochip 协议指纹模组驱动组件。
- **tdd_flash_x25x**：X25X 系列 Flash 芯片驱动组件。
- **tdd_motor_chip**：电机驱动组件。
- **tdd_buzzer_music**：无源蜂鸣器音乐播放驱动组件。
- **tdd_battery_measure**：电池电压检测驱动组件。
- **tdd_lighting_aw9523b**：AW9523B LED 灯驱动组件。

### 3. **src：应用逻辑**

- **custom_app_button_sensor.c**：按键消息处理逻辑。
- **custom_app_dps_report.c**：蓝牙连接时统一上报门锁 DP 状态逻辑。
- **custom_app_lighting_mgr.c**：指示灯控制逻辑。
- **custom_app_menu_page.c**：菜单设置项定义。
- **custom_app_menu_port.c**：菜单框架结构定义。
- **custom_app_product_test.c**：涂鸦产测逻辑。
- **custom_app_pwd_quick_function.c**：快捷设置功能逻辑。
- **custom_app_sleep_mgr.c**：休眠唤醒管理逻辑。
- **custom_app_smartlock_interactive.c**：门锁交互层逻辑。
- **tuya_ble_protocol_callback.c**：涂鸦蓝牙事件回调逻辑。
- **tuya_sdk_callback.c**：SDK 基础逻辑。
- **tuya_smartlock_system_init.c**：系统初始化逻辑。

### 4. **app_config.h：自动生成的功能配置项**

### 5. **board_config.h：统一配置外设引脚定义**

## 蓝牙基础框架介绍

tuyaos_ble封装了设备与Tuya Smart App之间的的通信协议，并实现了事件调度功能。 开发者无需关心通信协议的实现细节。 可以通过调用<u>tuya_ble_api.h</u>的API和<u>tuya_ble_protocol_callback.c</u>提供的Callback实现其与Tuya Smart App的互连互通。

### 1. 常用API

```
tuya_ble_dp_data_send(...)									//!< dp数据发送
tuya_ble_dp_data_with_time_send(...)						//!< 带时间戳的dp数据发送
tuya_ble_connect_status_get()								//!< 查询蓝牙连接状态
tuya_ble_connect_source_type_get()							//!< 查询蓝牙连接的设备类型
tuya_ble_device_factory_reset()								//!< 重置蓝牙
tuya_ble_time_req(...)										//!< 主动获取时间
tuya_ble_custom_event_send(...)								//!< 发送自定义事件
```

### 2. 常用Callback

```c
case TUYA_BLE_CB_EVT_CONNECT_STATUS:						//!< 收到蓝牙连接状态更新通知
case TUYA_BLE_CB_EVT_DP_DATA_RECEIVED:						//!< 收到dp指令通知
case TUYA_BLE_CB_EVT_TIME_STAMP:							//!< 收到时间戳同步通知
case TUYA_BLE_CB_EVT_DEVICE_RESET:							//!< 收到恢复出厂设置通知
case TUYA_BLE_CB_EVT_DP_QUERY:								//!< 收到指定DP同步的请求
case TUYA_BLE_CB_EVT_OTA_DATA:								//!< 收到OTA数据通知
case TUYA_BLE_CB_EVT_DP_DATA_SEND_RESPONSE:					//!< 收到DP数据上报结果通知
case TUYA_BLE_CB_EVT_DP_DATA_WITH_TIME_SEND_RESPONSE:		//!< 收到带时间戳的DP数据上报结果通知
case TUYA_BLE_CB_EVT_QUERY_EXT_MODULE_DEV_INFO:				//!< 收到查询X模组状态的请求（BLE+X）
case TUYA_BLE_CB_EVT_EXT_MODULE_ACTIVE_INFO_RECEIVED:		//!< 收到X模组激活信息（BLE+X）
```

## app.drivers驱动编写

开发者使用tuyaOS门锁开发包进行蓝牙门锁开发包时，仅需根据实际PCBA设计编写调试app.drivers的外设驱动，根据产品需求修改调试apps/src里的自定义应用代码和配置app.conponents的组件配置项即可。

tuyaos门锁开发包通过函数指针控制门锁外设，所有外设的接口在app.components/tdl_lock_port里定义了虚函数接口，开发者只需重新定义需要使用的函数接口即可。

### 例1：以TSM12M触摸芯片作为密码输入外设。

- 驱动名称：tdd_touch_tsm12m


在tdl_lock_port组件中，定义了触摸驱动外设所需实现的函数接口。在触摸驱动的开发中，`tdd_touch_into_sleep_immediately`、`tdd_touch_exit_sleep_immediately` 和 `tdd_touch_drv_init` 是需要实现的核心接口。这些接口的作用如下：

1. **`tdd_touch_into_sleep_immediately`**: 使触摸芯片立即进入休眠模式。
2. **`tdd_touch_exit_sleep_immediately`**: 使触摸芯片立即退出休眠模式。
3. **`tdd_touch_drv_init`**: 初始化触摸驱动，接收一个回调函数指针 `cb`，用于将按键输入消息传递给应用层组件。

下面是接口的定义示例：

```c
TUYA_WEAK_ATTRIBUTE OPERATE_RET tdd_touch_into_sleep_immediately(VOID_T);
TUYA_WEAK_ATTRIBUTE OPERATE_RET tdd_touch_exit_sleep_immediately(VOID_T);
TUYA_WEAK_ATTRIBUTE OPERATE_RET tdd_touch_drv_init(touch_send_msg_to_app cb);
```

在 `tdl_touch_ops` 结构体中，定义了触摸操作接口的实现函数：

```c
tdl_touch_ops_t tdl_touch_ops = {
    .sleep          = &tdd_touch_into_sleep_immediately,
    .wakup          = &tdd_touch_exit_sleep_immediately,
    .init           = &tdd_touch_drv_init,
};
```

**开发者实现步骤**

1. 实现接口:
   - 在 tdd_touch_tsm12m驱动中，实现触摸芯片的休眠和唤醒接口：
     - `tdd_touch_into_sleep_immediately`: 使触摸芯片立即进入休眠状态。
     - `tdd_touch_exit_sleep_immediately`: 使触摸芯片立即退出休眠状态。
     - `tdd_touch_drv_init`: 实现驱动初始化接口 并传入应用层组件用于接收按键输入消息的回调函数指针 `cb`。
2. 组件初始化:
   - 在组件初始化完成后，触摸驱动将进行按键检测。这可以通过外部中断或持续扫描实现。
   - 当检测到按键输入时，将按键值和长按状态通过回调函数 `cb` 发送给应用层组件。

这种结构确保了触摸芯片能够在需要时快速进入和退出休眠模式，同时有效地将按键输入信息传递到应用层，从而实现高效的触摸控制。

`tdd_touch_tsm12m` 组件已实现相关功能，开发者可以参考和使用。以下是配置和使用该组件的详细说明。

在 `tdd_touch_tsm12m.h` 文件中，定义了 `tsm12m` 芯片外设的 I2C 使能脚、SDA、SCL 和 INT 脚的 IO 口序号、I2C 硬件序号、芯片地址、触摸通道和实际按键值对应序号，以及每个触摸通道的灵敏度等参数。开发者可以根据实际 PCBA 设计进行调试和修改。为了方便配置和组件更新，这些宏定义均使用 `#ifndef` 进行修饰，您可以在 `apps/board_config.h` 中进行统一定义。

```c
#define TOUCH_EN_PIN_ID             	( TUYA_GPIO_NUM_28 )
#define TOUCH_INT_PIN_ID            	( TUYA_GPIO_NUM_26 )
#define TOUCH_I2C_SDA_PIN_ID        	( TUYA_GPIO_NUM_25 )
#define TOUCH_I2C_SCL_PIN_ID        	( TUYA_GPIO_NUM_24 )
#define TOUCH_I2C_CHANNEL           	( TUYA_I2C_NUM_0 )
#define TOUCH_I2C_ADDR              	( 0x68 ) // 0xd0
#define TOUCH_SEQUENCE              	{0,1,2,3,4,5,6,7,8,9,10,11}

#define INDEPENDENCE_SENSITIVITY       ( 1 )
#if (INDEPENDENCE_SENSITIVITY)  // 可根据需要自行调整
#define CH0_SENSITIVITY         ( 5 )    // 0~0x0f
#define CH1_SENSITIVITY         ( 5 )    // 0~0x0f
#define CH2_SENSITIVITY         ( 5 )    // 0~0x0f
#define CH3_SENSITIVITY         ( 5 )    // 0~0x0f
#define CH4_SENSITIVITY         ( 5 )    // 0~0x0f
#define CH5_SENSITIVITY         ( 5 )    // 0~0x0f
#define CH6_SENSITIVITY         ( 5 )    // 0~0x0f
#define CH7_SENSITIVITY         ( 5 )    // 0~0x0f
#define CH8_SENSITIVITY         ( 5 )    // 0~0x0f
#define CH9_SENSITIVITY         ( 5 )    // 0~0x0f
#define CH10_SENSITIVITY        ( 5 )    // 0~0x0f
#define CH11_SENSITIVITY        ( 5 )    // 0~0x0f
#else
#define TOUCH_SENSITIVITY       ( 0xe ) // 0: 最大灵敏度，0xf: 最小灵敏度
#endif
```

**按键检测流程**

1. **外部中断触发**：INT 脚触发外部中断。
2. **读取按键寄存器**：通过 I2C 读取按键寄存器值。
3. **信号分析**：计算信号最强的触摸通道。
4. **按键映射**：根据通道值对应到实际按键值。
5. **消抖处理**：进行按键消抖确认，并判断长按或短按状态。
6. **消息传递**：将处理后的按键输入消息发送到应用层。

### 例2：指示灯驱动编写

1. **查看接口定义**

   打开 `tdl_lock_port_pdl.c` 文件，您将看到灯驱接口的结构体定义如下：

   ```c
   TUYA_WEAK_ATTRIBUTE OPERATE_RET tdd_lighting_set_led_brightness_unified(UINT8_T brightness)
   TUYA_WEAK_ATTRIBUTE OPERATE_RET tdd_lighting_set_led_brightness_independent(UINT8_T ch, UINT8_T brightness)
   TUYA_WEAK_ATTRIBUTE OPERATE_RET tdd_lighting_into_sleep(VOID_T)
   TUYA_WEAK_ATTRIBUTE OPERATE_RET tdd_lighting_exit_sleep(VOID_T)
   TUYA_WEAK_ATTRIBUTE OPERATE_RET tdd_lighting_drv_init(VOID_T)
   
   tdl_lighting_ops_t tdl_lighting_ops = {
       .init       = &tdd_lighting_drv_init,
       .into_sleep = &tdd_lighting_into_sleep,
       .exit_sleep = &tdd_lighting_exit_sleep,
   
       .set_led_brightness_unified     = &tdd_lighting_set_led_brightness_unified,
       .set_led_brightness_independent = &tdd_lighting_set_led_brightness_independent,
       .set_led_brightness_multiple    = &tdd_lighting_set_led_brightness_multiple,
   };
   ```

2. **实现驱动接口**

   自定义创建 `tdd_lighting_xx` 驱动，并实现相关函数。以下是各个接口函数的示例实现：

   ```c
   OPERATE_RET tdd_lighting_set_led_brightness_unified(UINT8_T brightness)
   {
       // TODO: 添加代码实现统一设置所有指示灯的亮灭状态
       return OPRT_OK;
   }
   
   OPERATE_RET tdd_lighting_set_led_brightness_independent(UINT8_T ch, UINT8_T brightness)
   {
       // TODO: 添加代码实现设置指定指示灯的亮灭状态
       return OPRT_OK;
   }
   
   OPERATE_RET tdd_lighting_into_sleep(VOID_T)
   {
       // TODO: 添加代码实现设置指示灯进入低功耗模式
       return OPRT_OK;
   }
   
   OPERATE_RET tdd_lighting_exit_sleep(VOID_T)
   {
       // TODO: 添加代码实现设置指示灯退出低功耗模式
       return OPRT_OK;
   }
   
   OPERATE_RET tdd_lighting_drv_init(VOID_T)
   {
       // TODO: 添加代码实现驱动初始化
       return OPRT_OK;
   }
   ```

   在这些函数中，您可以根据具体需求添加逻辑来实现指示灯的亮灭设置、低功耗模式的切换和驱动的初始化。

## apps/src 代码编写

### 1. [custom_app_smartlock_interactive.c](custom_app_smartlock_interactive.c)

在组件 `tbl_lock_basic_framework` 中的 `tbl_lock_interactive.c` 文件中，通过虚函数统一定义了门锁人机交互可能使用到的接口。开发者可以根据实际项目需求，在 `custom_app_smartlock_interactive.c` 文件中按需重新定义相关接口。例如：

```c
void interactive_open_lock_success(void)
{
    custom_app_lights_openlock_success();        // 流水灯
    interactive_normal_voice_playback(SOUND_OPEN_LOCK_SUCCESS, 1);    // 立即播放开门成功的声音
}
```

### 2.[custom_app_button_sensor.c](custom_app_button_sensor.c)

自定义所有门锁按键消息处理（非密码输入的按键消息）。例如：设置按键，短按进入配网模式，长按恢复出厂设置。

```c
VOID_T tbl_lock_button_sensor_event_handler(smartlock_evt_param_t *event)
{
    if (event->sub_evt == BS_SUB_EVT_MSG) {
        switch (button_sensor_msg->pin_no) {
            case BUTTON_SNESOR_FUNCTION: {
                if (button_sensor_msg->button_action == BUTTON_PUSH) {
                    local_reset_factory_timer_reset();
                } else if (button_sensor_msg->button_action == BUTTON_RELEASE) {
                    local_reset_factory_timer_stop();

                    /* 当前状态为本地恢复出厂设置，绑定操作忽略 */
                    if (tysl_app_mgt_data.local_reset_factory_stage == KEY_LONG_PRESSED || \
                        tysl_app_mgt_data.local_reset_factory_stage == ADMIN_PERMIT_AUTH)
                        return;

                    #if (!configLOCK_FACTORY_STU_BLE_ADV)
                    app_lock_log_info("短按设置键进入绑定状态");
                    tbl_lock_trigger_enter_binding_network_status();
                    #endif
                }
            } break;
            ...
        }
        ...
    }
    ...
}
```

### 3. [custom_app_dps_report.c](custom_app_dps_report.c)

自定义蓝牙连接时向 APP 上报门锁状态信息。

```c
OPERATE_RET tbl_lock_sync_dps_status_handler(UINT8_T channel, UINT16_T dp_nums, VOID_T *dpid_combine)
{
    ......
    if (dp_nums == 0) {    // 查询所有 DP 状态
        // 电池电量 DP
        dps_buf[len++] = TUYA_DP_STATUS_BATTERY_PERCENT;
        dps_buf[len++] = DT_VALUE;
        dps_buf[len++] = 0;
        dps_buf[len++] = 4;
        dps_buf[len++] = 0;
        dps_buf[len++] = 0;
        dps_buf[len++] = 0;
        dps_buf[len++] = tysl_app_mgt_data_vbat_paras.reliable_percent;
    
        // 锁状态 DP
        dps_buf[len++] = TUYA_DP_STATUS_LOCK_STU;
        dps_buf[len++] = DT_BOOL;
        dps_buf[len++] = 0;
        dps_buf[len++] = 1;
        dps_buf[len++] = (tysl_app_mgt_data.lock_stu.bits1.already_unlock == 0) ? (FALSE) : (TRUE);
        
        // 自动锁设置
        dps_buf[len++] = TUYA_DP_SETTING_AUTOLOCK_STU;
        dps_buf[len++] = DT_BOOL;
        dps_buf[len++] = 0;
        dps_buf[len++] = 1;
        dps_buf[len++] = tysl_app_mgt_data.autolock_stu;
        ......
    }
    ......
}
```

## app.components

根据实际项目需求，在目录 apps\tuyaos_ble_lock_fr8018h_demo 上鼠标右击选择config project，在Tuya IoT Configuration界面的COMP菜单中设置应用组件的配置项。应用组件源码一般不建议更改。

## 低功耗逻辑

**注**：建议在所有功能开发和调试完成后，最后进行低功耗调试。

门锁的低功耗逻辑主要在 `tdl_lock_port/tdl_lock_port_lpm` 组件中实现。由于不同门锁项目使用的外设有所不同，因此在进入和退出休眠状态时，对外设的操作也有所区别。组件通过虚函数定义了进入休眠和退出休眠时的外设操作接口。

```c
TUYA_WEAK_ATTRIBUTE OPERATE_RET lp_mgr_exit_sleep_prepare_handler(VOID_T)            // TODO... 在自定义应用层完成实现
TUYA_WEAK_ATTRIBUTE OPERATE_RET lp_mgr_enter_sleep_prepare_handler(VOID_T)           // TODO... 在自定义应用层完成实现
TUYA_WEAK_ATTRIBUTE BOOL_T lp_mgr_sleep_allowed_check(VOID_T)                        // TODO... 在自定义应用层完成实现
```

开发者需要在 `custom_app_sleep_mgr.c` 中重新定义这些接口，以适应具体的应用场景。

### 休眠唤醒的基本逻辑

1. **系统初始化**：在系统启动时，首先设置一个软件定时器，用于控制系统进入休眠状态。当用户操作门锁时，定时器会重新计时。
2. **进入休眠状态**：
   - 定时器超时时，系统将判断当前门锁的状态是否允许进入休眠。
   - 如果允许进入休眠，系统将依次调用各个外设的休眠接口，使其进入休眠状态。
   - 最后，调用蓝牙主控的休眠接口，使主控进入休眠状态。
3. **唤醒**：
   - 在休眠状态下，系统可以通过定时器中断、外部中断或蓝牙连接事件等方式唤醒蓝牙主控。
   - 主控被唤醒后，将依次调用各个外设的唤醒接口，恢复门锁的外设设备。
   - 最后，重新启动用于控制进入休眠状态的软件定时器。

## 附：tbl_lock_basic_framework介绍

`tbl_lock_basic_framework` 是门锁开发包中的核心组件，涵盖智能锁的基础功能模块。

**组件框架**：

- tbl_lock_basic_framework
  - include
    - `tbl_lock_xxxx.h`（各模块的头文件）
  - src
    - `tbl_lock_xxxx.c`（各模块的实现文件）
  - IoTOSconfig
  - `README.md`

**模块详解**：

**tuya_smartlock_config.h**

文件包含智能锁的配置选项，定义了一系列宏和枚举，用于配置BLE模块、M2M模块、密码模块、指纹模块、NFC模块、面部识别模块，以及其他外围设备（如电池电压测量、灯光控制、马达控制等）相关的参数。该文件还包括配置错误检测和设备角色设置。开发者可以通过配置工具（如kconfig）修改这些配置，以适应不同的应用场景。

**tbl_lock_button_sensor**

提供按钮传感器的功能和接口定义，主要用于检测按钮操作、判断门锁状态、处理手动操作等。支持通过宏 `#if (LATCH_TYPE_DEADBOLT)` 控制是否包含与 deadbolt 类型相关的函数。

- 虚函数定义：接口用于不同项目中按钮检测和门锁状态判断，开发者可在 `apps/src` 中的 `custom_app_button_sensor.c` 和 `custom_app_smartlock_deadbolt.c` 重新定义函数。

**tbl_lock_comm_def.h**

定义了智能锁系统中消息和事件的结构体，支持生物识别、NFC、按钮传感器、密码等功能。通过联合体管理不同类型的事件数据。

- 外部变量：用于管理应用数据。

tbl_lock_comm

函数声明:

- `tbl_lock_common_init()`: 初始化智能锁模块。
- `tbl_lock_repeat_unlock_permission_pending()`: 检查重复解锁权限。
- `tbl_lock_is_within_disturb_mode_timeslot()`: 检查是否在干扰模式时间段内。
- `tbl_lock_system_reboot_timer_reset()`: 重置系统重启计时器。
- `tbl_lock_report_lock_status()`: 上报锁的状态。
- `tbl_lock_auth_type_mapping_to_ekeys_type()`: 映射认证类型到钥匙类型。
- `tbl_lock_auth_success_open_doorlock_pending()`: 处理认证成功后的开锁情况。
- `tbl_lock_push_auth_record_policy()`: 推送认证记录策略。
- `tbl_lock_push_unlock_capture_photo()`: 推送解锁捕获的照片。
- `tbl_lock_doorbell_call_handler()`: 处理门铃呼叫。
- `tbl_lock_release_already_unlock_limit()`: 释放已解锁限制。
- `tbl_lock_trigger_synchronize_time()`: 触发时间同步。
- `tbl_lock_get_binding_status()`: 获取绑定状态。
- `tbl_lock_get_factory_status()`: 获取出厂状态。
- `tbl_lock_local_reset_factory_admin_auth_err_handler()`: 处理本地重置出厂设置时的管理员认证错误。
- `tbl_lock_trigger_enter_binding_network_status()`: 触发进入绑定网络状态。
- `tbl_lock_trigger_enter_local_reset_factory_status()`: 触发进入本地重置出厂状态。
- `tbl_lock_send_local_reset_factory_event()`: 发送本地重置出厂事件。
- `tbl_lock_send_reset_factory_failed_event()`: 发送重置出厂失败事件。
- `tbl_lock_already_unlock_pending_handler()`: 处理已解锁待处理情况。
- `tbl_lock_factory_stu_auth_unlock_handler()`: 处理工厂状态认证解锁情况。
- `tbl_lock_common_event_handler()`: 处理智能锁常见事件。

**tbl_lock_dp_parse**

用于定义和处理智能锁的数据点（DP），支持远程解锁、钥匙管理、门锁状态等功能。

函数声明:

- `tbl_lock_dp_cmd_parse_handler`: 处理智能锁的数据点命令。
- `tbl_lock_common_online_dp_add_ekeys_handler`: 处理添加电子钥匙的请求。
- `tbl_lock_common_online_dp_del_ekeys_handler`: 处理删除电子钥匙的请求。
- `tbl_lock_common_online_dp_update_ekeys_handler`: 处理更新电子钥匙的请求。
- `tbl_lock_common_online_dp_sync_ekeys_handler`: 处理同步电子钥匙列表的请求。
- `tbl_lock_common_online_dp_config_user_role_handler`: 处理配置用户角色的请求。
- `tbl_lock_remote_unlock_handler`: 处理远程解锁的请求。
- `tbl_lock_common_online_dp_status_report_handler`: 处理状态报告的请求。

**tbl_lock_dp_report**

定义智能锁数据点（DP）报告相关的接口函数和常量枚举，用于处理数据点的创建、同步、报告等操作。

函数声明:

- `tbl_lock_dp_data_with_time_report`: 带时间戳的数据点报告。
- `tbl_lock_dp_data_combine_report`: 合并数据点报告。
- `tbl_lock_dp_object_report`: 数据点对象报告。
- `tbl_lock_dp_object_report_appoint_ble_panel`: 指定蓝牙面板的数据点对象报告。
- `tbl_lock_dp_object_report_appoint_channel`: 指定通道的数据点对象报告。
- `tbl_lock_dp_object_force_report`: 强制数据点对象报告。
- `tbl_lock_sync_dps_status_handler`: 同步数据点状态处理器。
- `tbl_lock_release_requst_ble_gw_connect_limit`: 释放请求蓝牙网关连接限制。
- `tbl_lock_request_connect_cloud_pending`: 请求连接云服务，进入待处理状态。

**tbl_lock_ekeys_locking_mgr**

管理电子钥匙的锁定策略、试错次数及锁定阶段。

函数声明:

- `tbl_lock_ekeys_update_match_err_state`: 更新电子钥匙的匹配错误状态。
- `tbl_lock_ekeys_unified_clear_locking_info`: 清除统一锁定信息。
- `tbl_lock_ekeys_independent_clear_locking_info`: 清除独立锁定信息。

**tbl_lock_ekeys_mgr**

用于电子钥匙的管理和配置，支持添加、删除、配置及处理临时密码。

函数声明:

- 电子钥匙管理
  - `tbl_lock_ekeys_type_pending`: 处理电子钥匙类型。
  - `tbl_lock_get_ekeys_info_by_sn`: 通过序列号获取电子钥匙信息。
  - `tbl_lock_ekeys_del_specified_ekey`: 删除指定的电子钥匙。
  - `tbl_lock_ekeys_add_ekeys_handler`: 处理添加电子钥匙。
  - `tbl_lock_ekeys_cancel_local_addition_ekeys`: 取消本地添加电子钥匙的过程。
  - `tbl_lock_traverse_expire_unused_ekeys_then_delete`: 遍历过期的未使用电子钥匙并删除。
- 电子钥匙配置
  - `tbl_lock_ekeys_cfg_timeliness_attr_under_account`: 配置账户下电子钥匙的时间属性。
  - `tbl_lock_config_ekeys_stu`: 配置电子钥匙的状态。
  - `tbl_lock_config_user_stu`: 配置用户状态。
- 临时密码处理
  - `tbl_lock_ekeys_add_temporary_pwd`: 添加临时密码。
  - `tbl_lock_ekeys_pull_temporary_pwd_from_cloud_handler`: 从云端拉取临时密码。

**tbl_lock_interactive**

用于处理智能锁的用户交互场景，包括声音提示、绑定操作、恢复出厂设置等。

音效枚举类型 `ENUM_AUDIO_PLAYBACK_SOUND_ORDER`:

- 定义各种音效的常量，例如测试音、按键音、门铃音、警报音等。

函数声明:

- 声音播放相关
  - `interactive_normal_voice_playback`: 播放普通声音。
  - `interactive_alarm_voice_with_disturb_limit_playback`: 播放带干扰限制的警报声音。
  - `interactive_alarm_voice_loop_playback`: 循环播放警报声音。
  - `interactive_alarm_voice_loop_playback_stop`: 停止循环播放警报声音。
- 人机交互接口
  - `interactive_ble_connect`: BLE 连接。
  - `interactive_binding_start`: 开始设备绑定。
  - `interactive_binding_success`: 绑定成功。
  - `interactive_binding_failed`: 绑定失败。

**tbl_lock_main**

包含与智能锁相关的函数声明，用于事件处理、数据发送、蓝牙堆栈准备就绪处理等。

函数声明:

- `tbl_lock_app_mgt_data_init`: 初始化锁应用管理数据。
- `tuya_smartlock_event_send`: 发送智能锁事件。
- `tuya_smartlock_event_send_with_data`: 发送包含数据的智能锁事件。
- `tbl_lock_ble_stack_ready_handler`: 处理蓝牙栈准备完成事件。
- `tbl_lock_trace_run_state_timer_start`: 启动运行状态定时器。

**tbl_lock_operate_lock**

该头文件包含了与锁操作相关的函数声明，涵盖电机参数更新、锁电机控制、定时器创建和事件处理等功能。

- `tbl_lock_motor_drv_param_update`：更新锁电机驱动参数。
- `tbl_lock_lock_motor_reverse_immediately`：立即反转锁电机操作。
- `tbl_lock_motor_control_custom`：自定义控制锁电机的方向和持续时间。
- `tbl_lock_lock_motor_control`：控制锁电机的工作模式。
- `tbl_lock_custom_open_lock_with_close`：自定义开锁并设置自动锁定时间。
- `tbl_lock_brake_lock_immediately`：立即执行刹车锁定操作。
- `tbl_lock_sleep_lock_immediately`：立即进入睡眠锁定状态。
- `tbl_lock_motor_return_original_state`：将电机恢复到初始状态。
- `tbl_lock_operate_lock_create_related_timer`：创建与锁操作相关的定时器。
- `tbl_lock_operate_lock_event_handler`：处理锁操作的相关事件。

---

**tbl_lock_record_mgr**

此头文件包括与锁记录管理相关的函数声明、宏定义、结构体和枚举类型。主要功能包括记录的存储、推送和处理，涵盖认证记录、锁定记录、警报记录和门铃记录。

- 宏定义：
  - `STORAGE_RECORD_HDR_MAGICNUM`：记录头部魔数。
  - `STORAGE_RECORD_QUEUE_MAXSIZE`：记录队列的最大容量。
  - `RETRANSMIT_RECORD_TIMES`：记录的重传次数。

- 枚举：
  - `ENUM_CLOSE_LOCK_RECORD_TYPE`：关闭锁的记录类型。
  - `ENUM_OFFLINE_PWD_TYPE`：离线密码的类型。
  - `ENUM_ALARM_TYPE`：警报的类型。

- 结构体：
  - `record_transmit_condition_type`：记录传输条件类型。
  - `record_transmit_info_type`：记录传输信息类型。
  - `auth_type_with_record_dpid_mapping_table_t`：认证类型与记录DPID映射表。

- 函数：
  - `tbl_lock_record_push_record_simply`：简单推送记录。
  - `tbl_lock_record_push_record_force_storage`：强制存储记录。
  - `tbl_lock_record_push_auth_record`：推送认证记录。
  - `tbl_lock_record_push_closelock_record`：推送锁定记录。
  - `tuya_m2m_push_offline_pwd_record`：推送离线密码记录。
  - `tbl_lock_record_push_alarm_record`：推送警报记录。
  - `tbl_lock_record_push_doorbell_record`：推送门铃记录。
  - `tbl_lock_record_event_handler`：记录事件处理器。
  - `tbl_lock_record_mgr_init`：初始化记录管理器。

---

**tbl_lock_settings**

该头文件包含与智能锁设置相关的函数声明、枚举类型和宏定义，主要用于配置锁的各类设置，如声音、语言、门的方向、自动锁定模式等。

- 枚举：
  - `ENUM_DOOR_DIRECT_T`：门的方向。
  - `ENUM_SETTING_ITEM_T`：设置项，包括门铃声音、语音音量、语言、门的方向、自动锁定模式等。

- 函数：
  - `tbl_lock_settings_set_doorbell_sound`：设置门铃声音。
  - `tbl_lock_settings_set_volume`：设置音量。
  - `tbl_lock_settings_set_language`：设置语言。
  - `tbl_lock_settings_door_direct`：设置门的方向。
  - `tbl_lock_settings_keep_open_mode`：设置保持打开模式。
  - `tbl_lock_settings_combine_auth_type`：设置组合认证类型（当 `configCOMBINE_AUTH_ENABLE` 启用时）。
  - `tbl_lock_settings_guard_mode`：设置守卫模式（当 `configSUPPORT_GUARD_MODE` 启用时）。
  - `tbl_lock_settings_tamper_alarm_mode`：设置防撬警报模式。
  - `tbl_lock_settings_clear_tamper_alarm`：清除防撬警报。
  - `tbl_lock_settings_clear_guard_alarm`：清除守卫警报。
  - `tbl_lock_settings_exit_factory_mode`：退出出厂模式。
  - `tbl_lock_settings_elec_anti_lock_mode`：设置电子反锁模式。
  - `tbl_lock_settings_closelock_verify_mode`：设置关锁验证模式。
  - `tbl_lock_settings_disturb_mode`：设置勿扰模式。
  - `tbl_lock_settings_disturb_timeslot`：设置勿扰时间段。
  - `tbl_lock_settings_common_setting`：设置通用设置项。

**tbl_lock_storage**

该文件主要用于定义和操作锁设备存储相关的数据结构和函数，支持对锁的配置、记录、离线密码等信息的存取。

结构体描述

- `cfg_info_t`: 包含锁配置参数，如工厂状态、电机控制参数、密码位图、时间戳和音量等。
- `ekeys_content_info_t`: 保存加密密钥的信息，包括密码、长度和状态等。
- `ekeys_attribute_into_t`: 保存密钥属性的信息，如有效时间和权限控制等。
- `storage_record_hdr_t`: 记录存储头部信息，包括写指针、读指针和记录序列等。
- `storage_record_t`: 存储操作记录，包含用户ID、时间戳和数据等。
- `offline_pwd_info_t`: 存储离线密码的信息，如密码状态、类型和内容等。
- `master_info_t`: 保存主设备信息，包括主ID和随机数等。
- `storage_desc_info_t`: 包含存储描述信息，如加密状态以及重置工厂时是否清除自定义数据。

函数描述

- `tbl_lock_storage_write_cfg_info`: 写入锁配置参数。
- `tbl_lock_storage_read_cfg_info`: 读取锁配置参数。

---

**tbl_lock_timer**

该文件主要包含用于管理锁定定时器的函数声明，这些函数涉及重置、释放、启动和停止各种与锁操作相关的定时器。

函数描述

1. `tbl_lock_m2m_local_stream_timer_reset`：重置本地流定时器。
2. `tbl_lock_m2m_local_stream_timer_release`：释放本地流定时器。
3. `tbl_lock_binding_timeout_timer_reset`：重置绑定超时定时器。
4. `tbl_lock_binding_timeout_timer_stop`：停止绑定超时定时器。
5. `tbl_lock_limit_doorbell_call_timer_reset`：重置门铃呼叫限制定时器。
6. `tbl_lock_limit_doorbell_call_timer_release`：释放门铃呼叫限制定时器。
7. `tbl_lock_voice_set_back_track_timeout_timer_reset`：重置语音设置回溯超时定时器。
8. `tbl_lock_voice_set_back_track_timeout_timer_stop`：停止语音设置回溯超时定时器。
9. `tbl_lock_factory_binding_timer_start`：启动工厂绑定定时器。
10. `tbl_lock_transmit_record_timer_reset`：重置传输记录定时器。
11. `tbl_lock_transmit_record_timer_stop`：停止传输记录定时器。
12. `tbl_lock_vbat_period_scan_timer_start`：启动电池电压周期扫描定时器。
13. `tbl_lock_vbat_delay_measure_timer_reset`：重置电池电压延迟测量定时器。
14. `tbl_lock_vbat_delay_measure_timer_release`：释放电池电压延迟测量定时器。
15. `tbl_lock_request_ble_gw_connect_timer_reset`：重置蓝牙网关连接请求定时器。
16. `tbl_lock_request_ble_gw_connect_timer_stop`：停止蓝牙网关连接请求定时器。
17. `tbl_lock_bm_enroll_timeout_timer_reset`：重置生物识别注册超时定时器。
18. `tbl_lock_bm_enroll_timeout_timer_stop`：停止生物识别注册超时定时器。
19. `tbl_lock_fp_enroll_timeout_timer_reset`：重置指纹注册超时定时器。
20. `tbl_lock_fp_enroll_timeout_timer_stop`：停止指纹注册超时定时器。
21. `tbl_lock_nfc_binding_timeout_timer_reset`：重置NFC绑定超时定时器。
22. `tbl_lock_nfc_binding_timeout_timer_stop`：停止NFC绑定超时定时器。
23. `tbl_lock_voice_loop_playback_timer_reset`：重置语音循环播放定时器。
24. `tbl_lock_voice_loop_playback_timer_stop`：停止语音循环播放定时器。
25. `tbl_lock_factory_test_timer_reset`：重置工厂测试定时器。
26. `tbl_lock_factory_test_timer_stop`：停止工厂测试定时器。

---

**tbl_lock_vbat**

该文件定义了处理锁设备电池状态的相关常量、类型、结构体、变量和函数，主要用于电池电量监测、电池状态管理以及电池信息的上传。

函数描述

1. `tbl_lock_get_vbat_percent`：获取电池电量百分比。
2. `tbl_lock_vbat_percent_mapping_to_state`：将电池电量百分比映射到相应的电池状态。
3. `tbl_lock_vbat_measure_and_upload`：测量电池电压并上传数据。
4. `tbl_lock_vbat_lowpower_pending`：处理低电量状态。
5. `tbl_lock_vbat_power_on_record_pending`：记录电池开机状态。
6. `tbl_lock_get_vbat_volt_stu`：获取电池电压状态。
7. `tbl_lock_vbat_lowpower_led_indicate`：通过LED指示低电量状态。
8. `tbl_lock_vbat_app_mgt_data_init`：初始化电池管理数据。
9. `tbl_lock_vbat_event_handler`：处理与电池相关的事件。

---

**tuya_smartlock_config.h**

该文件包含智能锁的配置选项，定义了一系列宏和枚举，用于配置BLE模块、M2M模块、密码模块、指纹模块、NFC模块、面部识别模块，以及其他外围设备（如电池电压测量、灯光控制、马达控制等）相关的参数。该文件还包括配置错误检测和设备角色设置。开发者可以通过配置工具（如kconfig）修改这些配置，以适应不同的应用场景。

IoTOSconfig

该配置文件描述了tbl_lock_basic_framework组件的配置选项，涉及蓝牙门锁的基本框架、eKeys配置、恢复出厂配置、常规功能配置以及常规参数配置。以下是各部分的详细描述：

1. eKeys配置

   - eKeys分配策略：可以选择`统一`或`独立`分配策略。如果选择`独立`，可以分别配置不同类型的eKeys容量（如指纹、密码、NFC、面部、掌静脉、指静脉、虹膜等）。每种eKeys类型的容量有一定的范围，且总和不能超过200。
   - eKeys锁定策略：可以选择`独立`或`统一`的锁定策略。如果选择`独立`，每种解锁方式的尝试次数可以单独配置；如果选择`统一`，则所有解锁方式共享一个总的尝试次数。
   - 其他设置：包括锁定持续时间、已解锁时暂停eKeys输入等。

2. 恢复出厂配置

   - 管理员eKeys验证：可以配置在恢复出厂设置时是否需要管理员eKeys验证。如果启用验证，可以选择需要验证的eKeys类型（如密码、NFC、指纹等），并设置验证超时时间和最大重试次数。

3. 常规功能配置

   - 支持守卫模式：启用后，当锁从室内位置被解锁时会触发报警。
   - 支持自动上锁：配置是否支持自动锁定功能及相关参数，如手动锁定键的选择。
   - 电子反锁功能：配置是否支持室内电子反锁功能，并设置在反锁模式下是否允许远程解锁或管理员验证解锁。
   - 语言设置：配置支持语言的设置，如语音或OLED显示语言，并设置语言调整的级别和默认语言。

4. 常规参数配置

   - 电机参数：配置电机旋转周期和自动反转周期。
   - 电池参数：配置电池报告模式（电量百分比或电压状态）、电池电压范围、低电量报警阈值等。

这个配置文件允许开发者根据具体需求定制蓝牙门锁的功能和行为，确保锁的操作符合用户和系统的要求。

## 附：tbl_lock_dp_ble_pro介绍

该组件包含以下三个模块：

- `tbl_lock_ble_parts_storage`
- `tbl_lock_dp_parse_ble_pro`
- `tbl_lock_ble_parts`

`tbl_lock_dp_parse_ble_pro.h` 文件描述

该头文件主要用于定义和解析智能锁蓝牙协议相关的数据点、报警类型、操作结果等，并提供相应的函数接口。

宏定义和枚举

- 定义了用于处理智能锁蓝牙协议的数据点 (DP) ID，包括添加、删除和配置电子钥匙类型、远程查看、手动关锁等操作。

- 包含蓝牙模块相关操作，如远程解锁请求倒计时、实时远程解锁请求等。

- 定义了处理不同解锁记录和状态的 DP ID，例如指纹解锁、密码解锁、机械钥匙解锁等。

- 包括智能锁的报警类型宏定义，如指纹错误报警、密码错误报警、门未关报警等。

- 定义了蓝牙临时密码的类型和错误代码。

- 包含不同枚举类型用于描述电子钥匙操作类型、配置结果、删除结果、蓝牙开锁状态等。

结构体定义

- tuya_report_dp_status_t: 用于报告 DP 状态的结构体，包括重复次数、DP 计数器和数据字段。

- tuya_add_dp_report: 用于添加 DP 报告的结构体，包括解锁类型、步骤、管理员状态、账户 ID、密码序列号等字段。

- tuya_ble_open_lock_dp_type: 用于蓝牙开锁 DP 类型的结构体，包括状态和账户 ID。

- tuay_sync_pwd: 用于同步密码的结构体，包括密码序列号、密码类型和属性 CRC。

- tuya_del_tmp_pwd_type: 用于删除临时密码的结构体。

- tuya_remote_unlock_secret_key_type: 用于远程解锁密钥的结构体。

- req_upload_reocrds_response_type: 定义了上传记录响应的结构体，包括主从 ID、随机数和固定值。

函数定义

- tbl_lock_public_dp_parse: 解析公共 DP 的函数。
- tbl_lock_stop_request_remote_unlock: 停止远程解锁请求的函数。
- tbl_lock_request_remote_unlock_pop_window: 弹出远程解锁请求窗口的函数。

该头文件主要用于定义和解析智能锁蓝牙协议相关的数据点、报警类型、操作结果等，并提供相应的函数接口。

`tbl_lock_ble_parts.h` 文件描述

- 文件描述: `tbl_lock_ble_parts.h` 头文件用于蓝牙锁配件的操作，定义了与蓝牙锁配件相关的操作结果枚举、结构体以及函数接口，涉及蓝牙锁的配对、解锁、远程解锁密钥设置及上传记录处理等功能。

- 宏定义:

  - `MASTER_SRAND_LEN (8)`: 定义主随机数的长度为 8 字节。

- 枚举:

  - `ENUM_BLE_PARTS_OP_RET`: 枚举了蓝牙锁配件操作的返回值，包括操作成功、失败、主从设备 ID 错误、容量已满等。

- 结构体:

  - `tuya_set_master_srand_num_type`: 包含主设备 ID、从设备 ID、随机数、操作码、新主设备 ID、新随机数等字段，主要用于设置主设备的随机数。

  - `tuya_master_open_lock_type`: 包含主设备 ID、从设备 ID、随机数、操作码、时间戳、开锁方式及其信息等字段，主要用于主设备开锁操作。

  - `tuya_master_remote_unlock_secret_key_type`: 包含主设备 ID、从设备 ID、随机数和远程解锁密钥等字段，主要用于设置远程解锁密钥。

- 函数:

  - `tbl_lock_parts_dp_pair_or_unbind()`: 执行配对或解绑操作，返回操作结果。

  - `tbl_lock_parts_dp_master_open_lock()`: 执行主设备开锁操作，返回操作结果。

  - `tbl_lock_parts_dp_set_remote_unlock_secret_key()`: 设置远程解锁密钥，返回操作结果。

  - `tbl_lock_parts_upload_records_response_handler()`: 处理上传记录的响应，返回操作结果。

  - `tbl_lock_parts_request_upload_records()`: 请求上传记录，返回操作结果。

`tbl_lock_ble_parts_storage` 

- 文件描述: `tbl_lock_ble_parts_storage.h` 头文件用于蓝牙锁配件数据的存储操作，定义了与蓝牙锁从设备和主设备信息存储相关的函数接口。

- 函数:

  - `fstorage_ble_parts_slave_info_read_data()`: 从指定地址 `addr` 读取蓝牙锁从设备信息数据到 `data` 缓冲区，长度为 `len`。返回操作结果。
  - `fstorage_ble_parts_slave_info_write_data()`: 将蓝牙锁从设备信息数据 `data` 写入指定地址 `addr`，长度为 `len`。返回操作结果。
  - `fstorage_ble_parts_master_info_read_data()`: 从指定地址 `addr` 读取蓝牙锁主设备信息数据到 `data` 缓冲区，长度为 `len`。返回操作结果。
  - `fstorage_ble_parts_master_info_write_data()`: 将蓝牙锁主设备信息数据 `data` 写入指定地址 `addr`，长度为 `len`。返回操作结果。



