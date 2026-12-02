/**
 * @file custom_app_menu_page.h
 * @brief This is custom_app_menu_page file
 * @version 1.0
 * @date 2021-09-10
 *
 * @copyright Copyright 2021-2023 Tuya Inc. All Rights Reserved.
 *
 */

#ifndef __CUSTOM_APP_MENU_PAGE_H__
#define __CUSTOM_APP_MENU_PAGE_H__

#include "tuya_cloud_types.h"
#include "tuya_error_code.h"
#include "tbs_digital_menu.h"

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
 * @brief page_local_add_ekeys
 *
 * @param[in] menu_run_info: menu_run_info
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T page_local_add_ekeys(VOID_T* menu_run_info);

/**
 * @brief page_delete_open_type_by_number
 *
 * @param[in] menu_run_info: menu_run_info
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T page_delete_open_type_by_number(VOID_T* menu_run_info);

/**
 * @brief page_delete_open_type_by_identify
 *
 * @param[in] menu_run_info: menu_run_info
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T page_delete_open_type_by_identify(VOID_T* menu_run_info);

/**
 * @brief page_set_transform_direction
 *
 * @param[in] menu_run_info: menu_run_info
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T page_set_transform_direction(VOID_T* menu_run_info);

/**
 * @brief page_set_open_keep_on
 *
 * @param[in] menu_run_info: menu_run_info
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T page_set_open_keep_on(VOID_T* menu_run_info);

/**
 * @brief page_set_close_keep_on
 *
 * @param[in] menu_run_info: menu_run_info
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T page_set_close_keep_on(VOID_T* menu_run_info);

/**
 * @brief page_set_volume
 *
 * @param[in] menu_run_info: menu_run_info
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T page_set_volume(VOID_T* menu_run_info);

/**
 * @brief page_set_language
 *
 * @param[in] menu_run_info: menu_run_info
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T page_set_language(VOID_T* menu_run_info);

/**
 * @brief page_set_verify_mode
 *
 * @param[in] menu_run_info: menu_run_info
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T page_set_verify_mode(VOID_T* menu_run_info);

/**
 * @brief page_set_tamper_alarm
 *
 * @param[in] menu_run_info: menu_run_info
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T page_set_tamper_alarm(VOID_T* menu_run_info);

/**
 * @brief page_device_reset_factory
 *
 * @param[in] menu_run_info: menu_run_info
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T page_device_reset_factory(VOID_T* menu_run_info);

/**
 * @brief page_device_pair_network
 *
 * @param[in] menu_run_info: menu_run_info
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T page_device_pair_network(VOID_T* menu_run_info);


#ifdef __cplusplus
}
#endif

#endif /* __CUSTOM_APP_MENU_PAGE_H__ */

