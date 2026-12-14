/**
 * @file tdd_battery_measure.c
 * @brief This is tdd_battery_measure file
 * @version 1.0
 * @date 2022-11-28
 *
 * @copyright Copyright 2021-2023 Tuya Inc. All Rights Reserved.
 *
 */

#include "tdd_battery_measure.h"
#include "tkl_adc.h"
#include "tkl_gpio.h"
#include "tal_log.h"
#include "adc.h"
#include "BK3633_RegList.h"
/***********************************************************************
 ********************* constant ( macro and enum ) *********************
 **********************************************************************/
#define TDD_VBAT_LOGI(...)       TAL_PR_INFO(__VA_ARGS__)
#define TDD_VBAT_LOGD(...)       TAL_PR_DEBUG(__VA_ARGS__)
#define TDD_VBAT_LOGE(...)       TAL_PR_ERR(__VA_ARGS__)

/***********************************************************************
 ********************* struct ******************************************
 **********************************************************************/


/***********************************************************************
 ********************* variable ****************************************
 **********************************************************************/
VBAT_CALC_CALLBACK vbat_calculate_callback = NULL;
extern volatile uint32_t XVR_ANALOG_REG_BAK[16];
extern void Delay_us(int num);
INT32_T k = 1;
INT32_T vol_result=0,vol_result1=0,vol_result2=0;
/***********************************************************************
 ********************* function ****************************************
 **********************************************************************/
INT16_T tdd_get_vbat_vol(VOID_T)
{
    INT16_T vol = 0;
    uint8_t i,j;
    uint16_t calib_temp=0;

    for(j=0;j<6;j++){
    calib_temp = 0;
    XVR_ANALOG_REG_BAK[7] |= (1<<19);
    addXVR_Reg0x7 = XVR_ANALOG_REG_BAK[7];
    

    for(i=0;i<6;i++)
    {   
        adc_init(7,1);
        calib_temp += adc_get_value(7,1);
        Delay_us(1000);
    }
    
    vol_result1 = calib_temp/6;
    XVR_ANALOG_REG_BAK[7] &= ~(1<<19);
    addXVR_Reg0x7 = XVR_ANALOG_REG_BAK[7];
    //adc_deinit(7);	
    Delay_us(1000);
	
	calib_temp = 0;
	for(i=0;i<6;i++)
    {
        adc_init(2, 1);
        calib_temp += adc_get_value(2,1);
        Delay_us(1000);
    }
    
    vol_result = calib_temp/6;
	//对地电压使用默认	
    vol_result2 = 15;//calib_temp/6;
		
    if(vol_result1-vol_result2){
        k = 825000/(vol_result1-vol_result2);
        vol = (vol_result-vol_result2) * k * 11 / 1000; /* 等价 *0.011f, 消除浮点库 */
        vol += 200;//补偿二级管0.2V
    }
	//adc_deinit(2);
    //tdd_vbat_adc_drv_deinit();	
    TDD_VBAT_LOGE("result[%d]result1[%d]result2[%d]vol[%d]000000000000000000",vol_result,vol_result1,vol_result2,vol);
    }
    return vol;
}

OPERATE_RET tdd_vbat_adc_drv_init(VBAT_CALC_CALLBACK cb)
{
    OPERATE_RET ret;

    if (cb) {
        vbat_calculate_callback = cb;
    }
    adc_init(2, 1);
    // TUYA_ADC_BASE_CFG_T adc_cfg = {
    //     .ch_list.data = (1<<VBAT_ADC_CHANNEL),
    //     .width = 10,
    //     .type = TUYA_ADC_INNER_SAMPLE_VOL,
    // };
    // ret = tkl_adc_init(TUYA_ADC_NUM_0, &adc_cfg);
    // if (ret != OPRT_OK) {
    //     TDD_VBAT_LOGE("adc init failed");
    //     return ret;
    // }

    // TDD_VBAT_LOGI("adc init ok");
    return OPRT_OK;
}

OPERATE_RET tdd_vbat_adc_drv_deinit(VOID_T)
{
    //!< deinit adc
    // tkl_adc_deinit(TUYA_ADC_NUM_0);
    adc_deinit(2);
    adc_deinit(7);
    //!< config to TUYA_GPIO_HIGH_IMPEDANCE
    // TUYA_GPIO_BASE_CFG_T gpio_cfg = {
    //     .mode = TUYA_GPIO_HIGH_IMPEDANCE,
    //     .direct = TUYA_GPIO_INPUT,
    //     .level = TUYA_GPIO_LEVEL_NONE,
    // };
    //tkl_gpio_init(32, &gpio_cfg);
    // TDD_VBAT_LOGD("adc deinit ok");
    return OPRT_OK;
}

