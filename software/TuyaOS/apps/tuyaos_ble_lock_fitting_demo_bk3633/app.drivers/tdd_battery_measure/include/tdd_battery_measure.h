/**
 * @file tdd_battery_measure.h
 * @brief This is tdd_battery_measure file
 * @version 1.0
 * @date 2022-11-28
 *
 * @copyright Copyright 2021-2023 Tuya Inc. All Rights Reserved.
 *
 */

#ifndef __TDD_BATTERY_MEASURE_H__
#define __TDD_BATTERY_MEASURE_H__

#include "tuya_cloud_types.h"
#include "tuya_error_code.h"
#include "board_config.h"

#ifdef __cplusplus
extern "C" {
#endif

/***********************************************************************
 ********************* constant ( macro and enum ) *********************
 **********************************************************************/
/*  GR551x
    MSIO_0      -->  [TUYA_GPIO_NUM_40, 0(ADC_INPUT_SRC_IO0)]
    MSIO_1      -->  [TUYA_GPIO_NUM_41, 1(ADC_INPUT_SRC_IO0)]
    MSIO_2      -->  [TUYA_GPIO_NUM_42, 2(ADC_INPUT_SRC_IO0)]
    MSIO_3      -->  [TUYA_GPIO_NUM_43, 3(ADC_INPUT_SRC_IO0)]
    MSIO_4      -->  [TUYA_GPIO_NUM_44, 4(ADC_INPUT_SRC_IO0)]
*/

/* FR801x
    PD4         -->  [TUYA_GPIO_NUM_28, 0(ADC0)]
    PD5         -->  [TUYA_GPIO_NUM_29, 1(ADC1)]
    PD6         -->  [TUYA_GPIO_NUM_30, 2(ADC2)]
    PD7         -->  [TUYA_GPIO_NUM_31, 3(ADC3)]
*/

/* BK3633
    GPIO31      -->  [TUYA_GPIO_NUM_31, 1(ADC1)]
    GPIO32      -->  [TUYA_GPIO_NUM_32, 2(ADC2)]
    GPIO33      -->  [TUYA_GPIO_NUM_33, 3(ADC3)]
    GPIO34      -->  [TUYA_GPIO_NUM_34, 4(ADC4)]
    GPIO35      -->  [TUYA_GPIO_NUM_35, 5(ADC5)]
*/
#ifndef VBAT_ADC_PIN_ID
#define VBAT_ADC_PIN_ID            ( TUYA_GPIO_NUM_28 )
#endif

#ifndef VBAT_ADC_CHANNEL
#define VBAT_ADC_CHANNEL            ( 0 )
#endif

/***********************************************************************
 ********************* struct ******************************************
 **********************************************************************/
typedef INT16_T (*VBAT_CALC_CALLBACK)(INT32_T adv_val);

/***********************************************************************
 ********************* variable ****************************************
 **********************************************************************/


/***********************************************************************
 ********************* function ****************************************
 **********************************************************************/

/**
 * @brief tdd_get_vbat_vol
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
INT16_T tdd_get_vbat_vol(VOID_T);

/**
 * @brief tdd_vbat_adc_drv_init
 *
 * @param[in] cb: user register function, used to convert adc to voltage.
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tdd_vbat_adc_drv_init(VBAT_CALC_CALLBACK cb);

/**
 * @brief tdd_vbat_adc_drv_deinit
 *
 * @param[in] none:
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tdd_vbat_adc_drv_deinit(VOID_T);


#ifdef __cplusplus
}
#endif

#endif /* __TDD_BATTERY_MEASURE_H__ */

