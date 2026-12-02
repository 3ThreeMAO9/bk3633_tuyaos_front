/**
 * @file tdd_nfc_comm.h
 * @brief This is tdd_nfc_comm file
 * @version 1.0
 * @date 2021-09-10
 *
 * @copyright Copyright 2021-2023 Tuya Inc. All Rights Reserved.
 *
 */

#ifndef __TDD_NFC_COMM_H__
#define __TDD_NFC_COMM_H__

#include "tuya_cloud_types.h"
#include "tuya_error_code.h"

#ifdef __cplusplus
extern "C" {
#endif

/***********************************************************************
 ********************* constant ( macro and enum ) *********************
 **********************************************************************/
#define TDD_NFC_LOGD_ENABLE             ( 1 )

#define TDD_NFC_LOGI(...)               TAL_PR_INFO(__VA_ARGS__)
#define TDD_NFC_LOGE(...)               TAL_PR_ERR(__VA_ARGS__)

#if (TDD_NFC_LOGD_ENABLE)
#define TDD_NFC_LOGD(...)               TAL_PR_DEBUG(__VA_ARGS__)
#define TDD_NFC_HEXDUMP_LOGD(...)       TAL_PR_HEXDUMP_DEBUG(__VA_ARGS__)
#else
#define TDD_NFC_LOGD(...)
#define TDD_NFC_HEXDUMP_LOGD(...)
#endif

#define DELAT 7     //Sensitivity
#define SWINGSCNT 7  //During the probe test, the duration of the emitted waveform, 1 = 2锟斤拷s

#define MIFIRE_AUTH_SECTOR_ID   ( 15 )

typedef enum {
    NFC_OPERATE_SUCCESS         = 0,  //!< operate success

    NFC_OPERATE_PARAM_ERR       = -1, //!< operate parameter error
    NFC_OPERATE_NO_CARD         = -2, //!< card not recognized
    NFC_OPERATE_CARD_TYPE_ERR   = -3, //!< nfc card type erro or unsupport
    NFC_OPERATE_ANTICOLL_FAILED = -4, //!< nfc anticoll failed
    NFC_OPERATE_SELECT_FAILED   = -5, //!< nfc select card failed
    NFC_OPERATE_HALT_FAILED     = -6, //!< nfc halt failed
    NFC_OPERATE_AUTH_FAILED     = -7, //!< nfc sector auth failed
    NFC_OPERATE_WRITE_FAILED    = -8, //!< nfc write sector data failed
    NFC_OPERATE_READ_FAILED     = -9, //!< nfc read sector data failed
    NFC_OPERATE_MATCH_FAILED    = -10,//!< nfc cardid match failed
} ENUM_NFC_OPERATE_RESULT;

#define DATA_BLOCK0(sector_id)      (( sector_id*4) + 0 )
#define DATA_BLOCK1(sector_id)      (( sector_id*4) + 1 )
#define DATA_BLOCK2(sector_id)      (( sector_id*4) + 2 )
#define CTRL_BLOCK3(sector_id)      (( sector_id*4) + 3 )

typedef enum {
    NFC_WORK_MODE_MATCH = 1,
    NFC_WORK_MODE_BONDING,
} ENUM_NFC_WMODE;

typedef enum {
    NFC_CARD_NEAR_IRQ_EVENT = 1,
    NFC_CARD_PRRIOD_SCAN_EVENT,
} ENUM_NFC_SCHED_EVENTS;

/***********************************************************************
 ********************* struct ******************************************
 **********************************************************************/
typedef struct {
    ENUM_NFC_SCHED_EVENTS evt;
    UINT8_T data;
} nfc_evt_param_t;

typedef struct {
    UINT8_T sak;
    UINT8_T atqa[2];
    UINT8_T uid[8];
} nfc_card_basic_info_t;

typedef struct {
    ENUM_NFC_OPERATE_RESULT operate_result;

    nfc_card_basic_info_t card_basic_info;
} nfc_msg_t;

typedef OPERATE_RET (*nfc_send_msg_to_app)(nfc_msg_t *);

/***********************************************************************
 ********************* variable ****************************************
 **********************************************************************/


/***********************************************************************
 ********************* function ****************************************
 **********************************************************************/

/**
 * @brief tdd_nfc_work_mode_switch
 *
 * @param[in] state: state
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tdd_nfc_work_mode_switch(UINT8_T state);

/**
 * @brief tdd_nfc_module_init
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tdd_nfc_module_init(nfc_send_msg_to_app cb);

/**
 * @brief tdd_nfc_get_lpcd_stu
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
BOOL_T tdd_nfc_get_lpcd_stu(VOID_T);

/**
 * @brief tdd_nfc_sched_event_send
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tdd_nfc_sched_event_send(ENUM_NFC_SCHED_EVENTS sched_event);


#ifdef __cplusplus
}
#endif

#endif /* __TDD_NFC_COMM_H__ */
