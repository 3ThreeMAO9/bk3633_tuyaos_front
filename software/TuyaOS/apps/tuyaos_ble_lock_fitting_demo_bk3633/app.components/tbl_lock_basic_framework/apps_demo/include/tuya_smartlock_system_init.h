/**
 * @file tuya_smartlock_system_init.h
 * @brief This is tuya_smartlock_system_init file
 * @version 1.0
 * @date 2021-09-10
 *
 * @copyright Copyright 2021-2023 Tuya Inc. All Rights Reserved.
 *
 */

#ifndef __TUYA_SMARTLOCK_SYSTEM_INIT_H__
#define __TUYA_SMARTLOCK_SYSTEM_INIT_H__

#include "tuya_cloud_types.h"
#include "tuya_error_code.h"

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
/**
 * @brief tuya_smartlock_business_logic_init
 *
 * @param[in] param1: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tuya_smartlock_business_logic_init(VOID_T);

/**
 * @brief tuya_smartlock_device_driver_init
 *
 * @param[in] param1: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tuya_smartlock_device_driver_init(VOID_T);


#ifdef __cplusplus
}
#endif

#endif /* __TUYA_SMARTLOCK_SYSTEM_INIT_H__ */

