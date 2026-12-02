/**
 * @file tuya_lock_voice_def.h
 * @brief This is tuya_lock_voice_def file
 * @version 1.0
 * @date 2021-09-10
 *
 * @copyright Copyright 2021-2023 Tuya Inc. All Rights Reserved.
 *
 */

#ifndef __TUYA_LOCK_VOICE_DEF_H__
#define __TUYA_LOCK_VOICE_DEF_H__

#include "tuya_cloud_types.h"
#include "tuya_error_code.h"

#ifdef __cplusplus
extern "C" {
#endif

/***********************************************************************
 ********************* constant ( macro and enum ) *********************
 **********************************************************************/
/**
 *@brief     audio playback sound order
 */
typedef enum {
    // common class sound
    SOUND_TEST_AUDIO = 0,                       //!< #0 standard test audio for debugg power amplifier circuit
    SOUND_KEY_PRESS,                            //!< #1 touch key
    SOUND_DOORBELL,                             //!< #2 doorbell
    SOUND_COMBINE_AUTH_VERIFY_OTHER_EKEY,       //!< #3 Please verify the second unlocking method, used for combine auth
    SOUND_PLEASE_VERIFY_FP,                     //!< #4 Please verify the fingerprint
    SOUND_PLEASE_VERIFY_PWD,                    //!< #5 Please verify the password
    SOUND_PLEASE_VERIFY_CARD,                   //!< #6 Please verify the nfc card

    // alarm class sound
    SOUND_ALARM_COMMON,                             //!< #7 common alarm sound
    SOUND_ALARM_CONTINUE_RETRY_ERRS_LOCKING,        //!< #8 trial and error locking[unified]
    SOUND_ALARM_FP_CONTINUE_RETRY_ERRS_LOCKING,     //!< #9 fingerprint trial and error locking
    SOUND_ALARM_PWD_CONTINUE_RETRY_ERRS_LOCKING,    //!< #10 password trial and error locking
    SOUND_ALARM_NFC_CONTINUE_RETRY_ERRS_LOCKING,    //!< #11 nfc trial and error locking
    SOUND_ALARM_LOWPOWER,                           //!< #12 low power
    SOUND_ALARM_VOLT_EMPTY,                         //!< #13 runs out of power
    SOUND_ALARM_DOOR_UNCLOSED,                      //!< #14 door unclosed alarm
    SOUND_ALARM_DOOR_UNLATCH,                       //!< #15 door unlatch alarm
    SOUND_ALARM_SAFETY_TONGUE_LOCKED,               //!< #16 the door has been anti locked
    SOUND_ALARM_GUARD_MODE,                         //!< #17 gusrd alarm
    SOUND_M2M_EXCEPTION_NOTFIY,                     //!< #18 abnormal of networking module

    // General successful prompt class sound
    SOUND_OPEN_LOCK_SUCCESS,        //!< #19 open lock success
    SOUND_CLOSE_LOCK_SUCCESS,       //!< #20 close lock success
    SOUND_LOCK_BINDING_SUCCESS,     //!< #21 dev binding success
    SOUND_RESET_FACTORY_SUCCESS,    //!< #22 reset factory success
    SOUND_SUCCESS_VOICE,            //!< #23 successfully (voice)
    SOUND_SUCCESS_COMMON,           //!< #24 common successfully voice
    SOUND_SETTING_SUCCESS,          //!< #25 setting success
    SOUND_SETTING_SUCCESS_VOICE,    //!< #26 setting success(voice)
    SOUND_LOCK_CONNECT_SUCCESS,     //!< #27 connect success
    SOUND_OPERATE_SUCCESS,          //!< #28 operate success(sound effect)

    // General failed prompt class sound
    SOUND_OPEN_LOCK_FAILED,         //!< #29 unlocking failed
    SOUND_FAILED_COMMON,            //!< #30 common failed voice
    SOUND_VERIFY_ADMIN_FAIL,        //!< #31 failed to verify administrator
    SOUND_LOCK_BINDING_FAILED,      //!< #32 dev binding failed
    SOUND_RESET_FACTORY_FAILED,     //!< #33 reset factory failed
    SOUND_FAILED_VOICE,             //!< #34 failed (voice)
    SOUND_OPERATE_FAIL,             //!< #35 operate failed(sound effect)
    SOUND_SETTING_FAILED_VOICE,     //!< #36 setting failed(voice)
    SOUND_OPERATE_TIMEOUT,          //!< #37 operate timeout
    SOUND_ADD_ADMIN_FAIL,           //!< #38 failed to add admin
    SOUND_COMMON_ADD_FAIL,          //!< #39 failed to add user

    // Menu/setting prompt class sound
    SOUND_VERIFY_ADMIN_IDENTITY,    //!< #40 Please verify the admin identity
    SOUND_COMBINE_NEED_PWD,         //!< #41 combine auth need input password
    SOUND_COMBINE_NEED_FP,          //!< #42 combine auth need input fingerprint
    SOUND_COMBINE_NEED_NFC,         //!< #43 combine auth need input nfc
    SOUND_COMBINE_NEED_ANY,         //!< #44 combine auth need input another open lock type
    SOUND_LOCK_BINDING_START,       //!< #45 dev binding start

    // NFC related sound
    SOUND_NFC_BINDING_START,        //!< #46 nfc binding start, please put the card close to the card swiping area
    SOUND_NFC_BINDING_FAILED,       //!< #47 nfc binding failed
    SOUND_NFC_BINDING_SUCCESS,      //!< #48 nfc binding success
    SOUND_NFC_REPEAT_BINDING_CARD,  //!< #49 the nfc card already binded
    SOUND_NFC_INVALID_CARD,         //!< #50 the nfc card is invalid

    // fingerprint related sound
    SOUND_FP_ENROLL_START,                  //!< #51 fp binding start, please place your finger in the identification area
    SOUND_FP_CAPTURE_FAILED,                //!< #52 capture fingerprint image failed
    SOUND_FP_CAPTURE_SUCCESS,               //!< #53 capture fingerprint image success
    SOUND_FP_CAPTURE_WARNING_EDGE_ENTRY,    //!< #54 capture fingerprint edge reminder
    SOUND_FP_ENROLL_FAILED,                 //!< #55 fingerprint enroll failed
    SOUND_FP_ENROLL_SUCCESS,                //!< #56 fingerprint enroll success
    SOUND_FP_REPRESS_FINGER,                //!< #57 fingerprint press finger again

    // Digital sound effect
    SOUND_NUMBER_0,                 //!< #58 digital 0 sound effect
    SOUND_NUMBER_1,                 //!< #59 digital 1 sound effect
    SOUND_NUMBER_2,                 //!< #60 digital 2 sound effect
    SOUND_NUMBER_3,                 //!< #61 digital 3 sound effect
    SOUND_NUMBER_4,                 //!< #62 digital 4 sound effect
    SOUND_NUMBER_5,                 //!< #63 digital 5 sound effect
    SOUND_NUMBER_6,                 //!< #64 digital 6 sound effect
    SOUND_NUMBER_7,                 //!< #65 digital 7 sound effect
    SOUND_NUMBER_8,                 //!< #66 digital 8 sound effect
    SOUND_NUMBER_9,                 //!< #67 digital 9 sound effect

    // key input related sound
    SOUND_PRESS_KEY_0 ,             //!< #68 please press digital 0
    SOUND_PRESS_KEY_1 ,             //!< #69 please press digital 1
    SOUND_PRESS_KEY_2 ,             //!< #70 please press digital 2
    SOUND_PRESS_KEY_3 ,             //!< #71 please press digital 3
    SOUND_PRESS_KEY_4 ,             //!< #72 please press digital 4
    SOUND_PRESS_KEY_5 ,             //!< #73 please press digital 5
    SOUND_PRESS_KEY_6 ,             //!< #74 please press digital 6
    SOUND_PRESS_KEY_7 ,             //!< #75 please press digital 7
    SOUND_PRESS_KEY_8 ,             //!< #76 please press digital 8
    SOUND_PRESS_KEY_9 ,             //!< #77 please press digital 9
    SOUND_PRESS_KEY,                //!< #78 please press any digital number
    SOUND_PRESS_KEY_1_FIXED_CHN,    //!< #79 please press digital 1(fixed chinese)
    SOUND_PRESS_KEY_2_FIXED_ENG,    //!< #80 please press digital 2(fixed english)

    // menu setting related sound
    SOUND_SYSTEM_SETTING,           //!< #81 system settings
    SOUND_RESET_FACTORY_SETTING,    //!< #82 reset factory settings
    SOUND_NETWORK_PAIR,             //!< #83 pair network
    SOUND_EXIT_MENU,                //!< #84 exit menu
    SOUND_PRESS_KEY_COMFIRM,        //!< #85 press the # key to confirm
    SOUND_PRESS_KEY_CANCEL,         //!< #86 Press the * key to exit
    SOUND_INPUT_ERROR_VOICE,        //!< #87 Input error voice

    // setting related sound
    //volume setting class
    SOUND_VOLUME_SETTING,           //!< #88 volume setting
    SOUND_VOLUME_SETTING_HIGH,      //!< #89 set the volume to high
    SOUND_VOLUME_SETTING_MEDIUM,    //!< #90 set the volume to middle
    SOUND_VOLUME_SETTING_LOW,       //!< #91 set the volume to low
    SOUND_VOLUME_SETTING_MUTE,      //!< #92 set the volume to mute

    //language setting class
    SOUND_LANGUAGE_SETTING,         //!< #93 language setting
    SOUND_LANGUAGE_SETTING_CHN,     //!< #94 set the language to chinese
    SOUND_LANGUAGE_SETTING_ENG,     //!< #95 set the language to english

    //function setting class
    SOUND_FUNCTION_SETTING,         //!< #96 function setting

    SOUND_GUARD_MODE,               //!< #97 guard mode
    SOUND_GUARD_MODE_ON,            //!< #98 turn on guard mode
    SOUND_GUARD_MODE_OFF,           //!< #99 turn off guard mode
    SOUND_GUARD_MODE_OPENED,        //!< #100 guard mode is opened warning
    SOUND_GUARD_MODE_CLOSED,        //!< #101 guard mode is closed warning

    SOUND_TAMPER_ALARM_MODE,        //!< #102  tamper alarm mode
    SOUND_TAMPER_ALARM_MODE_ON,     //!< #103 turn on tamper alarm mode
    SOUND_TAMPER_ALARM_MODE_OFF,    //!< #104 turn off tamper alarm mode

    SOUND_KEEP_OPEN_MODE,           //!< #105 keep opened mode
    SOUND_KEEP_OPEN_MODE_ON,        //!< #106 turn on keep opened mode
    SOUND_KEEP_OPEN_MODE_OFF,       //!< #107 turn off keep opened mode

    SOUND_DOOR_DIRECTION_SETTING,   //!< #108 the door opening direction setting
    SOUND_DOOR_DIRECTION_SWITCH,    //!< #109 the door opening direction switch
    SOUND_DOOR_DIRECTION_LEFT,      //!< #110 the door opening direction setting to left
    SOUND_DOOR_DIRECTION_RIGHT,     //!< #111 the door opening direction setting to right

    SOUND_TORQUE_SETTING,           //!< #112 setting motor torque
    SOUND_TORQUE_SETTING_HIGH,      //!< #113 motor torque setting to high
    SOUND_TORQUE_SETTING_MEDIUM,    //!< #114 motor torque setting to middle
    SOUND_TORQUE_SETTING_LOW,       //!< #115 motor torque setting to low

    SOUND_LOCK_TYPE_SETTING,        //!< #116 setting lock body type
    SOUND_LOCK_TYPE_AUTO_POPUP,     //!< #117 auto popup lock body
    SOUND_LOCK_TYPE_UN_AUOTO_POPUP, //!< #118 un auto popup lock body

    //COMBINE AUTH MODE SETTING CLASS
    SOUND_COMBINE_AUTH_MODE,                    //!< #119 setting combine auth
    SOUND_COMBINE_AUTH_MODE_ON,                 //!< #120 turn on combine auth mode
    SOUND_COMBINE_AUTH_MODE_OFF,                //!< #121 turn off combine auth mode
    SOUND_SINGLE_AUTH_MODE,                     //!< #122 single auth mode
    SOUND_COMBINE_FP_PWD,                       //!< #123 fp + pwd combine auth
    SOUND_COMBINE_FP_CARD,                      //!< #124 fp + nfc combine auth
    SOUND_COMBINE_PWD_CARD,                     //!< #125 pwd + nfc combine auth

    SOUND_OPEN_LOCK_SETTING,                    //!< #126 open doorlock setting
    SOUND_MOTOR_PARAM_SETTING,                  //!< #127 motor parameters setting
    SOUND_AUTO_REVERSE_SETTING,                 //!< #128 automatic lock state setting
    SOUND_AUTO_REVERSE_PERIOD_SETTING,          //!< #129 automatic lock duration setting

    SOUND_MECHANICAL_ANTI_LOCK_OPENED,          //!< #130 indoor mechanical anti lock has been opened
    SOUND_MECHANICAL_ANTI_LOCK_CLOSED,          //!< #131 indoor mechanical anti lock has been closed
    SOUND_MECHANICAL_ANTI_LOCK_WARNING,         //!< #132 indoor mechanical anti lock warning

    SOUND_ELEC_ANTI_LOCK_OPENED,                //!< #133 Electronic anti lock has been opened
    SOUND_ELEC_ANTI_LOCK_CLOSED,                //!< #134 Electronic anti lock has been closed
    SOUND_ELEC_ANTI_LOCK_WARNING,               //!< #135 Electronic anti lock has been closed

    SOUND_LOCAL_SETTING_PLEASE_INPUT_FUNC_CODE, //!< #136 local setting - please enter the function setting code
    SOUND_LOCAL_SETTING_INPUT_FUNC_CODE_ERR,    //!< #137 local setting - input function code error/unsupport

    // user management class sound
    SOUND_ADD_USER,                 //!< #138 add user
    SOUND_ADD_ADMIN_USER,           //!< #139 add admin user
    SOUND_ADD_ADMIN_PWD_PLEASE,     //!< #140 please add admin password first

    SOUND_ADD_ADMIN_FP,             //!< #141 add admin fingerprint
    SOUND_ADD_ADMIN_PWD,            //!< #142 add admin password
    SOUND_ADD_ADMIN_CARD,           //!< #143 add admin nfc
    SOUND_ADD_REMOTE_KEY,           //!< #144 add admin wireless remote controller
    SOUND_ADD_NORMAL_USER,          //!< #145 add ordinary user
    SOUND_ADD_NORMAL_FP,            //!< #146 add ordinary user fingerprint
    SOUND_ADD_NORMAL_PWD,           //!< #147 add ordinary user password
    SOUND_ADD_NORMAL_CARD,          //!< #148 add ordinary user nfc
    SOUND_ADD_CARD,                 //!< #149 add nfc
    SOUND_ADD_FP,                   //!< #150 add fingerprint
    SOUND_ADD_PWD,                  //!< #151 add  password

    SOUND_DEL_USER,                 //!< #152 delete user
    SOUND_DELETE_BY_NUMBER,         //!< #153 delete user by ekeys id
    SOUND_DELETE_BY_TYPE,           //!< #154 delete user by ekeys type
    SOUND_DELETE_PWD,               //!< #155 delete password
    SOUND_DELETE_CARD,              //!< #156 delete nfc card
    SOUND_DELETE_FP,                //!< #157 delete fingerprint
    SOUND_DELETE_REMOTE_KEY,        //!< #158 delete wireless remote controller
    SOUND_DELETE_BY_IDENTIFY,       //!< #159 delete user by current auth ekeys
    SOUND_PLEASE_INPUT_NUMBER,      //!< #160 please enter the ekeys id number

    SOUND_CANT_DEL_UNIQUE_ADMIN_USER,   //!< #161 cannot delete unique administrator
    SOUND_CURRENT_USER_NOT_EXIST,       //!< #162 current user does not exist
    SOUND_CURRENT_USER_ALREADY_EXIST,   //!< #163 current user already exists
    SOUND_ADMIN_USER_ALREADY_FULL,      //!< #164 administrator capacity is full
    SOUND_USER_ALREADY_FULL,            //!< #165 capacity is full

    SOUND_ADD_FP_PWD_CARD,              //!< #166 add finger/password/card
    SOUND_INPUT_ADMIN_PWD,              //!< #167 please enter admin password
    SOUND_INPUT_NEW_PWD_AGAIN,          //!< #168 please enter the new password again
    SOUND_TWO_PWDS_INCONSISTENT,        //!< #169 the password entered twice are inconsistent

    SOUND_IDLE_NULL,                    //!< #170

//  Newly added waiting for classification
    SOUND_COMBINE_NEED_SECOND_OLT,  //!< #171 combine auth need other ekeys
    SOUND_MENU_ENTRY_PROMPT,        //!< #172 enter menu prompt:"press *#123456#"
    SOUND_ADMIN_SETTING,            //!< #173 admin setting
    SOUND_USER_SETTING,             //!< #174 user setting
    SOUND_DEL_ALL,                  //!< #175 delete all
    SOUND_DEL_ADMIN_USER,           //!< #176 delete admin user
    SOUND_CFG_ADMIN_PWD,            //!< #177 config admin password
    SOUND_KEEP_OPEN_MODE_HAS_ON,    //!< #178 system has enter keep open mode
    SOUND_KEEP_OPEN_MODE_HAS_OFF,   //!< #179 system has out off keep open mode
    SOUND_OPEN_LOCK_MODE,           //!< #180 open lock mode

    SOUND_FACE_RETRY_PROMPT,        //!< #181 face retry prompt
    SOUND_FUNCTION_BUTTON_TEST,     //!< #182 function button test
    SOUND_ENTER_SLEEP_TEST,         //!< #183 enter sleep mode

    SOUND_AUDIO_IDX_MAX = 0xFF,     //!< the actual voice max index should not exceeed 255
} ENUM_AUDIO_PLAYBACK_SOUND_ORDER;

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

#endif /* __TUYA_LOCK_VOICE_DEF_H__ */

