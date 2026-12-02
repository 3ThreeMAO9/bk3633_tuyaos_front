# 当前文件所在目录
LOCAL_PATH := $(call my-dir)

#---------------------------------------

# 清除 LOCAL_xxx 变量
include $(CLEAR_VARS)

# 当前模块名
LOCAL_MODULE := $(notdir $(LOCAL_PATH))

# 模块对外头文件（只能是目录）
# 加载至CFLAGS中提供给其他组件使用；打包进SDK产物中；
LOCAL_TUYA_SDK_INC := $(LOCAL_PATH)/include
ifneq ($(APP_PACK_FLAG), 1) 
LOCAL_TUYA_SDK_INC += $(LOCAL_PATH)
endif

# 模块对外CFLAGS：其他组件编译时可感知到
LOCAL_TUYA_SDK_CFLAGS := -DUSER_SW_VER=\"$(APP_VER)\" -DAPP_BIN_NAME=\"$(APP_NAME)\"

# 模块源代码
#LOCAL_SRC_FILES := $(shell find $(LOCAL_PATH)/src -name "*.c" -o -name "*.cpp" -o -name "*.cc")
LOCAL_SRC_FILES := $(wildcard $(LOCAL_PATH)/src/*.c)

ifneq ($(CONFIG_configSUPPORT_DIGITAL_MENU), y)
#LOCAL_SRC_FILES := $(subst $(LOCAL_PATH)/src/custom_app_menu_page.c, ,$(LOCAL_SRC_FILESx))
LOCAL_SRC_FILES := $(filter-out $(LOCAL_PATH)/src/custom_app_menu_page.c, $(LOCAL_SRC_FILES))
LOCAL_SRC_FILES := $(filter-out $(LOCAL_PATH)/src/custom_app_menu_port.c, $(LOCAL_SRC_FILES))
endif

ifneq ($(CONFIG_configUSE_PWD_MODULE), y)
LOCAL_SRC_FILES := $(filter-out $(LOCAL_PATH)/src/custom_app_pwd_quick_function.c, $(LOCAL_SRC_FILES))
endif

ifneq ($(CONFIG_configFTM_ENABLED), y)
LOCAL_SRC_FILES := $(filter-out $(LOCAL_PATH)/src/custom_app_product_test.c, $(LOCAL_SRC_FILES))
endif

ifneq ($(CONFIG_configSTM_ENABLED), y)
LOCAL_SRC_FILES := $(filter-out $(LOCAL_PATH)/src/custom_app_smartlock_single_test.c, $(LOCAL_SRC_FILES))
endif

ifneq ($(CONFIG_configUSE_BUTTON_SENSOR_MODULE), y)
LOCAL_SRC_FILES := $(filter-out $(LOCAL_PATH)/src/custom_app_button_sensor.c, $(LOCAL_SRC_FILES))
LOCAL_SRC_FILES := $(filter-out $(LOCAL_PATH)/src/custom_app_smartlock_deadbolt.c, $(LOCAL_SRC_FILES))
endif

ifneq ($(CONFIG_LATCH_TYPE_DEADBOLT), y)
LOCAL_SRC_FILES := $(filter-out $(LOCAL_PATH)/src/custom_app_smartlock_deadbolt.c, $(LOCAL_SRC_FILES))
endif
LOCAL_SRC_FILES += $(LOCAL_PATH)/board_config.h

# 模块内部CFLAGS：仅供本组件使用
LOCAL_CFLAGS :=

# 全局变量赋值
TUYA_SDK_INC += $(LOCAL_TUYA_SDK_INC)  # 此行勿修改
TUYA_SDK_CFLAGS += $(LOCAL_TUYA_SDK_CFLAGS)  # 此行勿修改

# 生成静态库
include $(BUILD_STATIC_LIBRARY)

# 生成动态库
include $(BUILD_SHARED_LIBRARY)

# 导出编译详情
include $(OUT_COMPILE_INFO)

#---------------------------------------

