/**
 * @file tkl_adc.c
 * @brief This is tkl_adc file
 * @version 1.0
 * @date 2021-09-10
 *
 * @note The BK3633 ADC includes five external channels, from Channel 1 to Channel 5. 
 *       Please note that the sampling voltage range is 0 to 1.05V, corresponding 
 *       to ADC sampling values from 0 to 255-16. In practical applications, it is 
 *       recommended to use appropriate voltage divider resistors in conjunction with 
 *       external circuitry to ensure the voltage is within the sampling range.
 *
 * @copyright Copyright 2021-2023 Tuya Inc. All Rights Reserved.
 *
 */

#include "adc.h"
#include "rf.h"
#include "board.h"
#include "gpio.h"
#include "BK3633_RegList.h"
#include "tkl_adc.h"

/***********************************************************************
 ********************* constant ( macro and enum ) *********************
 **********************************************************************/
//!< please replace it with the actual measured values from the hardware.
#define ADC_CALIC_VAL_0V            ( 16 )  //!< ADC measurement value when connected adc pin(eg. P31)to GND.
#define ADC_CALIC_VAL_0_75V         ( 179 ) //!< Connect a standard 3V voltage to VCCBAT, and measure the ADC value at the VCCBAT pin.
#define ADC_SAMPLE_COUNT            ( 8 )

/***********************************************************************
 ********************* struct ******************************************
 **********************************************************************/


/***********************************************************************
 ********************* variable ****************************************
 **********************************************************************/
STATIC UINT8_T tkl_adc_used_channel = 0;

extern volatile uint32_t XVR_ANALOG_REG_BAK[16];

/***********************************************************************
 ********************* function ****************************************
 **********************************************************************/
STATIC BOOL_T tkl_adc_port_check(TUYA_ADC_NUM_E port)
{
    return (port != TUYA_ADC_NUM_0) ? FALSE : TRUE;
}

STATIC UINT8_T get_channel_num(UINT32_T num)
{
    UINT32_T tmp = num;
    for (UINT8_T idx=0; idx<32; idx++) {
        if ((tmp & 0x01) == 1) {
            return idx;
        }
        tmp = tmp>>1;
    }
    return 0;
}

STATIC OPERATE_RET adc_value_filter(UINT16_T *p_adc_val, UINT16_T *p_adc_max, UINT16_T *p_adc_min, UINT16_T *p_average)
{
    UINT32_T average = 0, adc_max, adc_min;

    if (p_adc_val == NULL || p_adc_max == NULL || p_adc_min == NULL || p_average == NULL) {
        return OPRT_INVALID_PARM;
    }

    adc_max = p_adc_val[0];
    adc_min = adc_max;
    for (INT32_T i=0; i<ADC_SAMPLE_COUNT; i++) {
        average += p_adc_val[i];

        if (p_adc_val[i] > adc_max)
            adc_max = p_adc_val[i];

        if (p_adc_val[i] < adc_min)
            adc_min = p_adc_val[i];
    }

    average = (average / ADC_SAMPLE_COUNT);
    TY_PRINTF("adc val, avg:%d, max:%d, min:%d", average, adc_max, adc_min);

    *p_adc_max = adc_max;
    *p_adc_min = adc_min;
    *p_average = (UINT16_T)average;
    return OPRT_OK;
}

STATIC INT32_T adc_get_sample_value(UINT8_T ch_id)
{
    UINT16_T adc_val[ADC_SAMPLE_COUNT] = {0};
    UINT16_T adc_max, adc_min, adc_average = 0;

    // channel7 - reg config
    if (ch_id == 7) {
        XVR_ANALOG_REG_BAK[7] |= (1<<19);
        addXVR_Reg0x7 = XVR_ANALOG_REG_BAK[7];
    }

    for (INT32_T i=0; i<ADC_SAMPLE_COUNT; i++) {
        adc_val[i] = adc_get_value(ch_id, 2);

        Delay_us(1000);
    }

    // channel7 - reg config
    if (ch_id == 7) {
        XVR_ANALOG_REG_BAK[7] &= ~(1<<19);
        addXVR_Reg0x7 = XVR_ANALOG_REG_BAK[7];
    }

    // calc the average value after remove the maximum and minimum value
    adc_value_filter(adc_val, &adc_max, &adc_min, &adc_average);

    return (INT32_T)adc_average;
}

STATIC INT32_T tkl_adc_vccbat_get(VOID_T)
{
    UINT16_T adc_average = 0;
    UINT32_T vccbat_volt_mv;

    // channel7 - reg config
    XVR_ANALOG_REG_BAK[7] |= (1<<19);
    addXVR_Reg0x7 = XVR_ANALOG_REG_BAK[7];

    adc_init(7, 2);

    adc_average = adc_get_sample_value(7);
    vccbat_volt_mv = (uint16_t)(((float)adc_average * 1050 * 4) / 256);
    TY_PRINTF("vccbat volt=%d mV", vccbat_volt_mv);

    // channel7 - reg config
    XVR_ANALOG_REG_BAK[7] &= ~(1<<19);
    addXVR_Reg0x7 = XVR_ANALOG_REG_BAK[7];

    return vccbat_volt_mv;
}

OPERATE_RET tkl_adc_init(TUYA_ADC_NUM_E port_num, TUYA_ADC_BASE_CFG_T *cfg)
{
    UINT8_T channel;

    if (!tkl_adc_port_check(port_num)) {
        return OPRT_NOT_SUPPORTED;
    }

    if (cfg == NULL || cfg->ch_list.data == 0) {
        return OPRT_INVALID_PARM;
    }

    if (cfg->ch_nums > 1 || cfg->width != 10) {
        return OPRT_NOT_SUPPORTED;
    }

    // Channel0 - Temperature Sensor
    // Channel1 - GPIO31
    // Channel2 - GPIO32
    // Channel3 - GPIO33
    // Channel4 - GPIO34
    // Channel5 - GPIO35
    // Channel6 - VBAT1V-pin
    // Channel7 - VCCBAT-pin
    channel = get_channel_num(cfg->ch_list.data);
    TY_PRINTF("cfg->ch_list.data: %d, adc channel: %d", cfg->ch_list.data, channel);

    //!< @notice  Channel0(Temperature Sensor) do not recommend for use.
    if (channel > 7 || channel == 0) {
        return OPRT_NOT_SUPPORTED;
    }

    adc_init(channel, 2);
    tkl_adc_used_channel = channel;

    return OPRT_OK;
}

OPERATE_RET tkl_adc_deinit(TUYA_ADC_NUM_E port_num)
{
    if (!tkl_adc_port_check(port_num)) {
        return OPRT_NOT_SUPPORTED;
    }

    adc_deinit(tkl_adc_used_channel);
    return OPRT_OK;
}

UINT8_T tkl_adc_width_get(TUYA_ADC_NUM_E port_num)
{
    return 10;
}

UINT32_T tkl_adc_ref_voltage_get(TUYA_ADC_NUM_E port_num)
{
    return OPRT_NOT_SUPPORTED;
}

INT32_T tkl_adc_temperature_get(VOID_T)
{
    return OPRT_NOT_SUPPORTED;
}

OPERATE_RET tkl_adc_read_data(TUYA_ADC_NUM_E port_num, INT32_T *buff, UINT16_T len)
{
    return OPRT_NOT_SUPPORTED;
}

OPERATE_RET tkl_adc_read_single_channel(TUYA_ADC_NUM_E port_num, UINT8_T ch_id, INT32_T *data)
{
    if (!tkl_adc_port_check(port_num)) {
        return OPRT_NOT_SUPPORTED;
    }

    if (ch_id > 7 || ch_id == 0) {
        return OPRT_NOT_SUPPORTED;
    }

    if (data == NULL) {
        return OPRT_INVALID_PARM;
    }

#if defined(TUYA_SDK_TEST) && (TUYA_SDK_TEST == 1)
    return OPRT_NOT_SUPPORTED;
#else
    INT32_T src_adc_val = adc_get_sample_value(ch_id);

    // Ensure that src_adc_val is within a valid range
    if (src_adc_val < ADC_CALIC_VAL_0V)
        src_adc_val = ADC_CALIC_VAL_0V;

    INT32_T dest_adc_val = src_adc_val - ADC_CALIC_VAL_0V;

    // The coefficient 1.356 corresponds to the ADC value returned by a 3.3V reference.
    *data = (INT32_T)((float)dest_adc_val*1.356);

    //The conversion of the default sampling value and voltage value
    INT32_T cal_voltage = (dest_adc_val * 1050)/240;
    //Conversion of ADC values and voltage values based on a 3.3V reference.
    INT32_T cal_voltage1 = (*data * 3300)/1023;
    TY_PRINTF("%s, dest_adv_val=%d, src_adv_val=%d, cal_voltage=%d(mv), cal_voltage1=%d(mv)", __func__, dest_adc_val, src_adc_val, cal_voltage, cal_voltage1);
    return OPRT_OK;
#endif
}

OPERATE_RET tkl_adc_read_voltage(TUYA_ADC_NUM_E port_num, INT32_T *buff, UINT16_T len)
{
    UINT16_T adc_average;
    UINT32_T adc_volt_mv;

    if (!tkl_adc_port_check(port_num)) {
        return OPRT_NOT_SUPPORTED;
    }

    if (buff == NULL) {
        return OPRT_INVALID_PARM;
    }

    // calc the average value after remove the maximum and minimum value
    adc_average = adc_get_sample_value(tkl_adc_used_channel);

    if (tkl_adc_used_channel == 7) {
        adc_volt_mv = (uint16_t)(((float)adc_average * 1050 * 4) / 256);
        TY_PRINTF("vccbat, adv_val=%d volt=%d mV", adc_average, adc_volt_mv);
    } else {
        //adc_volt_mv = ((float)adc_average * 1050 * 4) / 0x3FF;
        //TY_PRINTF("%s, adv_val=%d adc_voltage=[%dmV]", __func__, adc_average, adc_volt_mv);

        adc_volt_mv = (float)750*(adc_average - ADC_CALIC_VAL_0V)/(ADC_CALIC_VAL_0_75V - ADC_CALIC_VAL_0V);
        TY_PRINTF("%s, adv_val=%d adc_voltage=[%dmV]", __func__, adc_average, adc_volt_mv);
    }

    *buff = (INT32_T)adc_volt_mv;
    return OPRT_OK;
}

