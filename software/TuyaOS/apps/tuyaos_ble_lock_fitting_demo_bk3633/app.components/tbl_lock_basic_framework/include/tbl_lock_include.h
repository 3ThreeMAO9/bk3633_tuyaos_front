/**
 * @file tbl_lock_include.h
 * @brief This is tbl_lock_include file
 * @version 1.0
 * @date 2021-09-10
 *
 * @copyright Copyright 2021-2023 Tuya Inc. All Rights Reserved.
 *
 */

#ifndef __TBL_LOCK_INCLUDE_H__
#define __TBL_LOCK_INCLUDE_H__

#include "tal_sw_timer.h"
#include "tal_memory.h"

#include "tbl_lock_comm_def.h"
#include "tuya_smartlock_config.h"

#include "tbl_lock_main.h"
#include "tbl_lock_comm.h"
#include "tbl_lock_timer.h"
#include "tbl_lock_storage.h"
#include "tbl_lock_ekeys_mgr.h"
#include "tbl_lock_ekeys_locking_mgr.h"
#include "tbl_lock_dp_parse.h"
#include "tbl_lock_dp_report.h"
#include "tbl_lock_settings.h"
#include "tbl_lock_record_mgr.h"
#include "tbl_lock_interactive.h"
#include "tbl_lock_vbat.h"
#include "tbl_lock_operate_lock.h"
#include "tbl_lock_interactive.h"

#if (configCOMBINE_AUTH_ENABLE)
#include "tbl_lock_combine_auth.h"
#endif
#if (configUSE_BUTTON_SENSOR_MODULE)
#include "tbl_lock_button_sensor.h"
#endif
#if (configSUPPORT_REQUEST_BLE_GW_CONNECT)
#include "tbl_lock_ble_gw.h"
#endif
#if (configSUPPORT_BLE_IBEACON)
#include "tbl_lock_ble_ibeacon.h"
#endif
#if (configUSE_FP_MODULE)
#include "tbl_lock_fp.h"
#endif
#if (configUSE_NFC_MODULE)
#include "tbl_lock_nfc.h"
#endif
#if (configUSE_PALM_VEIN_MODULE||configUSE_FACE_MODULE)
#include "tbl_lock_bm.h"
#endif
#if (configUSE_FINGER_VEIN_MODULE)
#include "tbl_lock_bm_finger_vein.h"
#endif
#if (configUSE_IRIS_MODULE)
#include "tbl_lock_bm_iris.h"
#endif
#if (configUSE_PWD_MODULE)
#include "tbl_lock_pwd.h"
#include "tbl_lock_pwd_matching.h"
#include "tbl_lock_pwd_local_add.h"
#include "tbl_lock_pwd_menu.h"
#include "tal_ble_pwd_base_convert.h"       //tbs_number_base_conversion.h
#endif
#if (configUSE_PHONEKEY_MODULE)
#include "tbl_lock_phonekey_include.h"
#endif
#if (configUSE_DYNAMIC_PWD)
#include "tal_ble_dynamic_pwd.h"            //"tbl_lock_dynamic_pwd.h"
#endif
#if (configUSE_OFFLINE_PWD)
#include "tal_ble_offline_pwd.h"            //"tbl_lock_offline_pwd.h"
#endif
#if (configSUPORT_SLEEP_MODE)
//#include "tbl_lock_sleep_mgr.h"
#endif
#if (TUYA_BLE_FILE_ENABLE)
#include "tbl_lock_voice_file.h"
#endif
#if (configLOCK_SPLIT_FORM_LOCK && SPLIT_CONTROL_VIA_77AA)
#include "tbl_lock_inboard_include.h"
#endif
#if (SPLIT_CONTROL_VIA_PASSTHROUGH)
#include "tbl_lock_split_ctrl_include.h"
#endif
#if (configPDL_SIMULATOR_ENABLE)
#include "tfm_lock_peripheral_simulator.h"
#endif

#include "tbs_storage_env.h"

#if (configSUPPORT_DIGITAL_MENU)
#include "tbs_digital_menu.h"
#endif

#if (DEV_ROLE_AS_FITTING)
#include "tbl_lock_fitting_blec_app.h"
#endif

#if (configSUPPORT_LOCAL_TEST)
#include "tbl_lock_local_factory_test.h"
#endif

#if (HOMEKEY_ACCESS_ENABLE)
#include "tbl_homekey_include.h"
#include "tbl_matter_doorlock_include.h"
#endif

#ifdef __cplusplus
extern "C" {
#endif

/***********************************************************************
 ********************* constant ( macro and enum ) *********************
 **********************************************************************/


/***********************************************************************
 ********************* struct ******************************************
 **********************************************************************/


/***********************************************************************
 ********************* variable ****************************************
 **********************************************************************/


/***********************************************************************
 ********************* function ****************************************
 **********************************************************************/


#ifdef __cplusplus
}
#endif

#endif /* __TBL_LOCK_INCLUDE_H__ */
