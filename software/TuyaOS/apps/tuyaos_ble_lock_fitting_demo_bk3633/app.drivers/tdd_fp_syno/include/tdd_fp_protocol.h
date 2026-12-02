/**
 * @file tdd_fp_protocol.h
 * @brief This is tdd_fp_protocol file
 * @version 1.0
 * @date 2021-09-10
 *
 * @copyright Copyright 2021-2023 Tuya Inc. All Rights Reserved.
 *
 */

#ifndef __TDD_FP_PROTOCOL_H__
#define __TDD_FP_PROTOCOL_H__

#include "tuya_cloud_types.h"
#include "tuya_error_code.h"
#include "tdd_fp_comm.h"

#ifdef __cplusplus
extern "C" {
#endif

/***********************************************************************
 ********************* constant ( macro and enum ) *********************
 **********************************************************************/
#ifndef FP_MODULE_lIGHTS_CONTROL
#define FP_MODULE_lIGHTS_CONTROL                ( 0 )
#endif

#define FP_SUPPORT_ENROLL_NUMS                  ( 120 )     //!< Number of supported fingerprints
#define FP_ENROLL_COUNTER                       ( 6 )       //!< Fingerprint entry times

#define FP_COMMON_TIMEOUT                       ( 1000 )    //!< Common communication timeout unit: msS

#define FP_SYNC_CAPTURE_IMAGE_DEFAULT_RETRYS    ( 1 )       //!< Some models of fingerprint modules will misjudge that the finger has left when the finger presses the fingerprint sensor,
                                                            //!< so it needs to be judged several times

#define FP_FIRST_HEAD                           ( 0xEF )    // packet header 0xEF01
#define FP_SECOND_HEAD                          ( 0x01 )    // packet header 0xEF01

#define FP_CMD_PKG                              ( 0x01 )    // Command package
#define FP_DATA_PKG                             ( 0x02 )    // data package
#define FP_EOF_PKG                              ( 0x08 )    // finish package

#define CALC_SUM_START_POS                      ( 6 )
#define CMD_CODE_START_POS                      ( 9 )
#define VARIABLE_FILED_START_POS                ( 10 )

typedef enum {
    // common command
    FP_CMD_MATCH_GETIMAGE             = 0x01, // Obtain images for verification
    FP_CMD_ENROLL_GETIMAGE            = 0x29, // Obtain images for register
    FP_CMD_GEN_EXTRACT                = 0x02, // Generative feature
    FP_CMD_SEARCH_TEMPLETE            = 0x04, // Search for fingerprints
    FP_CMD_GEN_TEMPLETE               = 0x05, // Merge/generate templates
    FP_CMD_STORE_TEMPLETE             = 0x06, // Storage template
    FP_CMD_DEL_TEMPLETE               = 0x0C, // Delete template
    FP_CMD_EMPTY_TEMPLETE             = 0x0D, // Clear template

    FP_CMD_READ_VALID_TEMPLETE_NUMS   = 0x1D, // Read valid templates number
    FP_CMD_READ_TEMPLETE_INDEX_TABLE  = 0x1F, // Read index table

    FP_CMD_INTO_SLEEP                 = 0x33, // enter sleep mode

#if (FP_MODULE_lIGHTS_CONTROL)
    FP_CMD_LED_CONTROL                = 0x3C, //light control
#endif

} FP_CMD;

typedef enum {
    FP_ACK_SUCCESS                = 0x00,
    FP_ACK_ERR_PKG_RCV            = 0x01,
    FP_ACK_ERR_NO_FINGER          = 0x02,
} FP_ACK;

typedef enum {
    FP_RCV_FIRST_HEAD = 0x01,
    FP_RCV_SECOND_HEAD,
    FP_RCV_PKG_SIZE,
    FP_RCV_DATAS,
    FP_FRAME_CHECK,
} ENUM_FP_FRAME_RCV_FSM_STATE;

#if (FP_MODULE_lIGHTS_CONTROL)
typedef enum {
    LED_MODE_BREATHING          = 0x01,
    LED_MODE_BLINK              = 0x02,
    LED_MODE_KEEP_ON            = 0x03,
    LED_MODE_KEEP_OFF           = 0x04,
    LED_MODE_SLOWLY_ON          = 0x05,
    LED_MODE_SLOWLY_OFF         = 0x06,

    LED_MODE_CLOSE_AUTO_LIGHT   = 0xF5,
    LED_MODE_OPEN_AUTO_LIGHT    = 0xF6,
} ENUM_FP_LED_FUNC;

typedef enum {
    LED_COLOR_RED          = 0x01,
    LED_COLOR_GREEN        = 0x02,
    LED_COLOR_YELLOW       = 0x03,
    LED_COLOR_BLUE         = 0x04,
    LED_COLOR_PINK         = 0x05,
    LED_COLOR_SKY_BLUE     = 0x06,
    LED_COLOR_WHITE        = 0xF5,

} ENUM_FP_LED_COLOR;

#define FP_LIGHTS_CONTROL_PERIOD                ( 120 )     //!< lights speed, range 0~255, minimum 4 seconds per cycle color

#endif

/***********************************************************************
 ********************* struct ******************************************
 **********************************************************************/
#pragma pack(1)
typedef struct {
    UINT16_T header;
    uint32_t dev_addr;
    UINT8_T pkg_identification;
    UINT16_T data_size;
    UINT8_T data[];
} fp_pkg_list_t;
#pragma pack()

/***********************************************************************
 ********************* variable ****************************************
 **********************************************************************/


/***********************************************************************
 ********************* function ****************************************
 **********************************************************************/


#ifdef __cplusplus
}
#endif

#endif /* __TDD_FP_PROTOCOL_H__ */
