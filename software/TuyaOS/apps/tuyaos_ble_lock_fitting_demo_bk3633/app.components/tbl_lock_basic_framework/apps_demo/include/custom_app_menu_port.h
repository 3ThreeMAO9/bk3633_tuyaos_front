/**
 * @file custom_app_menu_port.h
 * @brief This is custom_app_menu_port file
 * @version 1.0
 * @date 2021-09-10
 *
 * @copyright Copyright 2021-2023 Tuya Inc. All Rights Reserved.
 *
 */

#ifndef __CUSTOM_APP_MENU_PORT_H__
#define __CUSTOM_APP_MENU_PORT_H__

#include "tuya_cloud_types.h"
#include "tuya_error_code.h"

#ifdef __cplusplus
extern "C" {
#endif

/***********************************************************************
 ********************* constant ( macro and enum ) *********************
 **********************************************************************/
/********************************************************
1.ADD_USER          1.ADD_ADMIN_USER
                    2.ADD_NORMAL_USER

2.DEL_USER          1.DELETE_BY_NUMBER
                    2.DELETE_BY_IDENTIFY

3.SYSTEM_SETTING    1.DOOR_SETTING          1.KEEP_OPEN                     1.KEEP_OPEN_ON
                                                                            2.KEEP_OPEN_OFF

                                            2.COMBINE_AUTH_MODE             1.COMBINE_AUTH_MODE_OFF
                                                                            2.COMBINE_AUTH_MODE_FP_PWD
                                                                            3.COMBINE_AUTH_MODE_FP_NFC
                                                                            4.COMBINE_AUTH_MODE_PWD_NFC

                                            3.TAMPER_ALARM                  1.TAMPER_ALARM_ON
                                                                            2.TAMPER_ALARM_OFF
                    2.SET_VOLUME            1.SET_VOLUME_HIGH
                                            2.SET_VOLUME_MEDIUM
                                            3.SET_VOLUME_LOW
                                            4.SET_VOLUME_MUTE

                    3.SET_LANGUAGE          1.SET_LANGUAGE_CHN
                                            2.SET_LANGUAGE_ENG

                    4.RESET_FACTORY
4.NETWORK_PAIR
****************************************************/
#define MENU_LIST_ID_ADD_USER                    0x1                //!<
#define MENU_LIST_ID_ADD_ADMIN_USER              0x11               //!<
#define MENU_LIST_ID_ADD_NORMAL_USER             0x12               //!<
#define MENU_LIST_ID_DEL_USER                    0x2                //!<
#define MENU_LIST_ID_DELETE_BY_NUMBER            0x21               //!<
#define MENU_LIST_ID_DELETE_PWD_BY_NUMBER        0x211              //!<
#define MENU_LIST_ID_DELETE_FP_BY_NUMBER         0x212              //!<
#define MENU_LIST_ID_DELETE_CARD_BY_NUMBER       0x213              //!<
#define MENU_LIST_ID_DELETE_BY_IDENTIFY          0x22               //!<
#define MENU_LIST_ID_SYSTEM_SETTING              0x3                //!<
#define MENU_LIST_ID_DOOR_SETTING                0x31               //!<
#define MENU_LIST_ID_KEEP_OPEN                   0x311              //!<
#define MENU_LIST_ID_KEEP_OPEN_ON                0x3111             //!<
#define MENU_LIST_ID_KEEP_OPEN_OFF               0x3112             //!<
#define MENU_LIST_ID_COMBINE_AUTH_MODE           0x312              //!<
#define MENU_LIST_ID_COMBINE_AUTH_MODE_OFF       0x3121             //!<
#define MENU_LIST_ID_COMBINE_AUTH_MODE_FP_PWD    0x3122             //!<
#define MENU_LIST_ID_COMBINE_AUTH_MODE_FP_NFC    0x3123             //!<
#define MENU_LIST_ID_COMBINE_AUTH_MODE_PWD_NFC   0x3124             //!<
#define MENU_LIST_ID_TAMPER_ALARM                0x313               //!<
#define MENU_LIST_ID_TAMPER_ALARM_ON             0x3131              //!<
#define MENU_LIST_ID_TAMPER_ALARM_OFF            0x3132              //!<
#define MENU_LIST_ID_SET_VOLUME                  0x32               //!<
#define MENU_LIST_ID_SET_VOLUME_HIGH             0x321              //!<
#define MENU_LIST_ID_SET_VOLUME_MEDIUM           0x322              //!<
#define MENU_LIST_ID_SET_VOLUME_LOW              0x323              //!<
#define MENU_LIST_ID_SET_VOLUME_MUTE             0x324              //!<
#define MENU_LIST_ID_SET_LANGUAGE                0x33               //!<
#define MENU_LIST_ID_SET_LANGUAGE_CHN            0x331              //!<
#define MENU_LIST_ID_SET_LANGUAGE_ENG            0x332              //!<
#define MENU_LIST_ID_RESET_FACTORY               0x34               //!<
#define MENU_LIST_ID_NETWORK_PAIR                0x4                //!<

#define APP_MENU_NODES_COUNT                    ( 32 )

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
 * @brief tbs_menu_exit_menu_app_handler
 *
 * @param[in] broadcast: broadcast
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbs_menu_exit_menu_app_handler(BOOL_T broadcast);

/**
 * @brief tbs_menu_enter_menu_app_handler
 *
 * @param[in] page_id: page_id
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbs_menu_enter_menu_app_handler(UINT32_T page_id);

/**
 * @brief tbs_menu_fresh_menu_app_handler
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbs_menu_fresh_menu_app_handler(VOID_T);

/**
 * @brief tbs_menu_app_handler_get_voice_stu
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
BOOL_T tbs_menu_app_handler_get_voice_stu(VOID_T);

/**
 * @brief tbs_menu_app_handler_menu_item_display
 *
 * @param[in] idx: idx
 * @param[in] voice_id: voice_id
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbs_menu_app_handler_menu_item_display(UINT8_T idx, UINT32_T voice_id);

/**
 * @brief tbs_menu_app_handler_menu_err_comm
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbs_menu_err_comm_app_handler(VOID_T);


#ifdef __cplusplus
}
#endif

#endif /* __CUSTOM_APP_MENU_PORT_H__ */

