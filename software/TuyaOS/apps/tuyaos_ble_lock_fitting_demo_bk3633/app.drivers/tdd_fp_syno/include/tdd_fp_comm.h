/**
 * @file tdd_fp_comm.h
 * @brief This is tdd_fp_comm file
 * @version 1.0
 * @date 2021-09-10
 *
 * @copyright Copyright 2021-2023 Tuya Inc. All Rights Reserved.
 *
 */

#ifndef __TDD_FP_COMM_H__
#define __TDD_FP_COMM_H__

#include "tuya_cloud_types.h"
#include "tuya_error_code.h"

#ifdef __cplusplus
extern "C" {
#endif

/***********************************************************************
 ********************* constant ( macro and enum ) *********************
 **********************************************************************/
#define FP_COMMUNICATE_BUF_MAXSIZE            ( 128 )

typedef enum {
    FP_FINGER_PRESS_EVENT = 1,
    FP_START_WITHOUT_FINGER_PRESS_EVENT,
    FP_PWR_SUPPLY_ON_EVENT,
    FP_SND_PKT_EVENT,
    FP_RCV_PKT_EVENT,
    FP_UART_COMMUNICATE_TIMEOUT_EVENT,
    FP_OP_FINISH_WITH_PWRDOWN_EVENT,
    FP_FINGER_RAISE_EVENT,
    FP_LONG_PRESS_TRIGGER_EVENT,
    FP_UART_OCCUPIED_RELEASE,
} ENUM_FP_SCHED_EVENTS;

typedef enum {
    FP_OP_CUR_STU_IDLE = 0,
    FP_OP_CUR_STU_FINGER_PRESS,
    FP_OP_CUR_STU_PWR_UP,
    FP_OP_CUR_STU_WAIT_STARTUP,
    FP_OP_CUR_STU_HANDSHARK,
    FP_OP_CUR_STU_COMMUNICATE,
    FP_OP_CUR_STU_WAIT_REPLY,
    FP_OP_CUR_STU_TIMEOUT,
    FP_OP_CUR_STU_PINGER_RAISE,
} EUNM_FP_OP_STU;

typedef enum {
    FP_WKM_MATCH = 0,
    FP_WKM_ENROLL,

    FP_WKM_DEL_ONE,
    FP_WKM_DEL_ALL,
} ENUM_FP_WORK_MODE;

typedef enum {
    FP_NULL = 0,

    FP_ENROLL =1,               //!< enroll
    FP_MATCH1N,                 //!< 1:N match
    FP_ERASE_ONE,               //!< erase one fingerprint
    FP_ERASE_MULTIPLE,          //!< erase batch fingerprints
    FP_ERASE_ALL,               //!< erase all fingerprints
    FP_HANDSHARK,               //!< communication handshark
    FP_CAPTURE_IMAGE,           //!< capture fingerprint iamge
    FP_GENERAL_EXTRACT,         //!< general fingerprint extract
    FP_GENERAL_TEMPLETE,        //!< general fingerprint templete
    FP_STORE_TEMPLETE,          //!< storage fingerprint templete
    FP_CAPTURE_AND_EXTRACT,     //!< capture fingerprint iamge then general extract
    FP_GET_ID_AVAILABILITY,     //!< get available fingerprint id
    FP_GET_VALID_TEMPLETE_NUMS, //!< Get the number of enroll fingerprints
    FP_SET_PARAMS,              //!< setting params

    FP_INTO_SLEEP       = 0xF0, //!< into sleep mode
    FP_BROKEN_OPERATE   = 0xFC, //!< broken current operate
    FP_SUSPEND          = 0xFD, //!< fingerprint suspend(logic state)
    FP_ENROLL_MID       = 0xFE, //!< fingerprint enroll process
    FP_UNSUPPORT_CMD    = 0xFF, //!< unknow cmd
} EUNM_FP_CMD_TYPE;

/***********************************************************************
 ********************* struct ******************************************
 **********************************************************************/
typedef struct {
    EUNM_FP_CMD_TYPE op_cmd;
    UINT8_T op_result;
    UINT8_T err_code;
    UINT16_T user_id;

    union {
        UINT16_T enroll_cnt;
        UINT16_T templete_nums;
        UINT16_T security_level;
    } attach_info;
} fp_msg_t;

#pragma pack(1)
typedef struct {
    UINT8_T fp_cmd_type;
    UINT16_T fp_user_id;

    UINT16_T multiple_erase_counter;
    UINT8_T *multiple_erase_user_id;
} fp_cmd_info_t;
#pragma pack()

typedef VOID_T (*fp_long_press_callback)(VOID_T);
typedef INT32_T (*fp_send_msg_to_app)(fp_msg_t *);

#pragma pack(1)
typedef struct {
    UINT32_T baud;              //!< uart baud rate
    UINT32_T pwrup_wait_period; //!< power on time required
    UINT8_T enroll_counter;     //!< enroll need capture fingerprint image numbers
    UINT8_T security_level;     //!< fingerprint security level
    UINT8_T default_int_level;  //!< default interrupt level
    UINT8_T uart_is_multiplexing;//!< fp uart is occupied by others module or not, 0-free 1-occupied
} fp_common_paras_t;
#pragma pack()

#pragma pack(1)
typedef struct {
    ENUM_FP_WORK_MODE work_mode;
    EUNM_FP_OP_STU cur_stu;

    BOOL_T op_limit;

    UINT32_T op_timeout;

    UINT8_T enroll_id;
    UINT8_T cur_enroll_cnt;
    UINT8_T total_enroll_cnt;

    BOOL_T match_wait_finger_raise;
    BOOL_T enroll_wait_finger_raise;

    UINT8_T light_control_colour;
    BOOL_T light_control_state;

    UINT8_T match_retry;

    fp_common_paras_t common_paras;
    UINT8_T cmd_buf[FP_COMMUNICATE_BUF_MAXSIZE];
    UINT8_T cmd_size;
} fp_op_info_t;
#pragma pack()

#pragma pack(1)
typedef struct {
    UINT16_T sum;
    UINT8_T rcv_fsm_state;
    UINT16_T rcv_pkg_dlen;
    UINT8_T rcv_size;
    UINT8_T rcv_buf[FP_COMMUNICATE_BUF_MAXSIZE];
} fp_rcv_info_t;
#pragma pack()

typedef struct {
    fp_long_press_callback handler;
    UINT32_T period;
} fp_long_press_callback_t;

/***********************************************************************
 ********************* variable ****************************************
 **********************************************************************/
extern fp_op_info_t fp_op_info;
extern fp_rcv_info_t fp_rcv_info;

/***********************************************************************
 ********************* function ****************************************
 **********************************************************************/

/**
 * @brief tdd_fp_uart_input_data_handler
 *
 * @param[in] *data: *data
 * @param[in] len: len
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tdd_fp_uart_input_data_handler(UINT8_T *data, UINT16_T len);

/**
 * @brief tdd_fp_long_press_handler_register
 *
 * @param[in] *cb: *cb
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tdd_fp_long_press_handler_register(fp_long_press_callback_t *cb);

/**
 * @brief tdd_fp_long_press_handler_release
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tdd_fp_long_press_handler_release(VOID_T);

/**
 * @brief tdd_fp_set_enroll_nbs
 *
 * @param[in] capture_nums: capture_nums
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tdd_fp_set_enroll_nbs(UINT8_T capture_nums);

/**
 * @brief tdd_fp_enroll_success_handler
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T tdd_fp_enroll_success_handler(VOID_T);

/**
 * @brief tdd_fp_enroll_failed_handler
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T tdd_fp_enroll_failed_handler(VOID_T);

/**
 * @brief tdd_fp_app_cmd_match
 *
 * @param[in] *cmd_info: *cmd_info
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
VOID_T tdd_fp_app_cmd_match(fp_cmd_info_t *cmd_info);

/**
 * @brief tdd_fp_module_init
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tdd_fp_module_init(fp_common_paras_t *fixed_paras, fp_send_msg_to_app cb);


#ifdef __cplusplus
}
#endif

#endif /* __TDD_FP_COMM_H__ */
