/**
 * @file tdd_button_sensor.h
 * @brief This is tdd_button_sensor file
 * @version 1.0
 * @date 2022-11-28
 *
 * @copyright Copyright 2021-2023 Tuya Inc. All Rights Reserved.
 *
 */

#ifndef __TDD_BUTTON_SENSOR_H__
#define __TDD_BUTTON_SENSOR_H__

#include "tuya_cloud_types.h"
#include "tuya_error_code.h"
#include "board_config.h"

#ifdef __cplusplus
extern "C" {
#endif

/***********************************************************************
 ********************* constant ( macro and enum ) *********************
 **********************************************************************/
#ifndef BUTTON_SENSOR_COUNTS
#define BUTTON_SENSOR_COUNTS              ( 1 )
#endif

/* GR5515
    AON_GPIO0-AON_GPIO7      -->  [TUYA_GPIO_NUM_32 - TUYA_GPIO_NUM_39]
*/

/* FR8018
    PA0-PA7                 -->  [TUYA_GPIO_NUM_0  - TUYA_GPIO_NUM_7]
    PB0-PB7                 -->  [TUYA_GPIO_NUM_8  - TUYA_GPIO_NUM_15]
    PC0-PC7                 -->  [TUYA_GPIO_NUM_16 - TUYA_GPIO_NUM_23]
    PD0-PD7                 -->  [TUYA_GPIO_NUM_24 - TUYA_GPIO_NUM_31]
*/

/* BK3633
    P00-07                  -->  [TUYA_GPIO_NUM_0  - TUYA_GPIO_NUM_7]
    P10-17                  -->  [TUYA_GPIO_NUM_10 - TUYA_GPIO_NUM_17]
    P20-27                  -->  [TUYA_GPIO_NUM_20 - TUYA_GPIO_NUM_27]
    P30-37                  -->  [TUYA_GPIO_NUM_30 - TUYA_GPIO_NUM_37]
*/

#ifndef BS1_PIN_ID
#define BS1_PIN_ID          ( TUYA_GPIO_NUM_33 )
#endif

/**
 * @brief All BS pins are in default TUYA_GPIO_PULLUP mode.
 *        If necessary, specified BS pins can be changed to TUYA_GPIO_FLOATING mode.
 *
 */
#ifndef BS1_GPIO_MODE
#define BS1_GPIO_MODE       ( TUYA_GPIO_PULLUP )
#endif
#ifndef BS2_GPIO_MODE
#define BS2_GPIO_MODE       ( TUYA_GPIO_PULLUP )
#endif
#ifndef BS3_GPIO_MODE
#define BS3_GPIO_MODE       ( TUYA_GPIO_PULLUP )
#endif
#ifndef BS4_GPIO_MODE
#define BS4_GPIO_MODE       ( TUYA_GPIO_PULLUP )
#endif
#ifndef BS5_GPIO_MODE
#define BS5_GPIO_MODE       ( TUYA_GPIO_PULLUP )
#endif
#ifndef BS6_GPIO_MODE
#define BS6_GPIO_MODE       ( TUYA_GPIO_PULLUP )
#endif
#ifndef BS7_GPIO_MODE
#define BS7_GPIO_MODE       ( TUYA_GPIO_PULLUP )
#endif
#ifndef BS8_GPIO_MODE
#define BS8_GPIO_MODE       ( TUYA_GPIO_PULLUP )
#endif

/**@brief     button state */
typedef enum {
    BUTTON_PUSH = 0,
    BUTTON_RELEASE = 1,
} ENUM_BUTTON_SENSOR_STU;

/***********************************************************************
 ********************* struct ******************************************
 **********************************************************************/
typedef struct {
    UINT32_T pin_no;
    ENUM_BUTTON_SENSOR_STU button_action;
} bs_msg_t;

typedef INT32_T (*bs_send_msg_to_app)(bs_msg_t *);

/***********************************************************************
 ********************* variable ****************************************
 **********************************************************************/


/***********************************************************************
 ********************* function ****************************************
 **********************************************************************/

/**
 * @brief tdd_bs_get_button_sensor_state
 *
 * @param[in] bs_id: bs_id
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
INT32_T tdd_bs_get_button_sensor_state(UINT8_T bs_id);

/**
 * @brief tdd_bs_init
 *
 * @param[in] cb: cb
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tdd_bs_init(bs_send_msg_to_app cb);

/**
 * @brief tdd_bs_independent_reinit
 *
 * @param[in] button_number: button_number
 * @param[in] pull_up_stu: pull_up_stu
 * @param[in] irq_stu: irq_stu
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tdd_bs_independent_reinit(UINT8_T button_number, BOOL_T pull_up_stu, BOOL_T irq_stu);


#ifdef __cplusplus
}
#endif

#endif /* __TDD_BUTTON_SENSOR_H__ */

