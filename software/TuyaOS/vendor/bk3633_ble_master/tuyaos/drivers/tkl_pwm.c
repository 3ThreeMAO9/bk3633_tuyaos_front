/**
 * @file tkl_pwm.c
 * @brief This is tkl_pwm file
 * @version 1.0
 * @date 2021-09-10
 *
 * @copyright Copyright 2021-2023 Tuya Inc. All Rights Reserved.
 *
 */

#include <string.h>
#include "pwm.h"
#include "gpio.h"
#include "board.h"
#include "tkl_pwm.h"

/***********************************************************************
 ********************* constant ( macro and enum ) *********************
 **********************************************************************/
#define TKL_PWM_CLOCK   ( 16000000 ) //!< 16MHz

#define PWM_CLK_MIN     ( 1 )    //!< (TKL_PWM_CLOCK/0xFFFFFFFF + 1) = 1Hz
#define PWM_CLK_MAX     ( TKL_PWM_CLOCK/2 ) //!< TKL_PWM_CLOCK/2 = 8MHz

/***********************************************************************
 ********************* struct ******************************************
 **********************************************************************/


/***********************************************************************
 ********************* variable ****************************************
 **********************************************************************/
STATIC BOOL_T pwm_starting_stu = FALSE;
STATIC TUYA_PWM_BASE_CFG_T tkl_pwm_cfg = {
    .polarity = TUYA_PWM_POSITIVE,
    .duty = 1000,
    .frequency = 1000,
};


/***********************************************************************
 ********************* function ****************************************
 **********************************************************************/
STATIC BOOL_T tkl_pwm_channel_check(TUYA_PWM_NUM_E ch_id)
{
    return (ch_id > TUYA_PWM_NUM_5) ? FALSE : TRUE;
}

STATIC OPERATE_RET tkl_pwm_config(TUYA_PWM_NUM_E ch_id, CONST TUYA_PWM_BASE_CFG_T *cfg)
{
    // P10 PWM[0]
    // P11 PWM[1]
    // P12 PWM[2]
    // P13 PWM[3]
    // P14 PWM[4]
    // P15 PWM[5]
    PWM_DRV_DESC pwm_params;
    pwm_params.channel         = ch_id;
    pwm_params.clk_src         = PWM_CLK_XTAL16M;
    pwm_params.contiu_mode     = 0;
    pwm_params.cpedg_sel       = (tkl_pwm_cfg.polarity == TUYA_PWM_POSITIVE) ? 1 : 2;
    pwm_params.end_value       = (unsigned int)(TKL_PWM_CLOCK/tkl_pwm_cfg.frequency);
    pwm_params.duty_cycle      = (unsigned int)(((unsigned long long)pwm_params.end_value * tkl_pwm_cfg.duty) / tkl_pwm_cfg.cycle);
    pwm_params.int_en          = 0;
    pwm_params.en              = 1;
    pwm_params.mode            = PWM_MODE_PWM;
    pwm_params.pre_divid       = 0;
    pwm_params.p_Int_Handler   = NULL;

    TY_PRINTF("%s, chl=[%d], freq=[%d] duty=[%d] cycle=[%d], reg=[%d/%d]", __func__, ch_id, \
            tkl_pwm_cfg.frequency, tkl_pwm_cfg.duty, tkl_pwm_cfg.cycle, pwm_params.duty_cycle, pwm_params.end_value);

    if (ch_id <= TUYA_PWM_NUM_2) {
        pwm0_init(&pwm_params);
    } else {
        pwm_params.channel -= 3;
        pwm1_init(&pwm_params);
    }

    return OPRT_OK;
}

OPERATE_RET tkl_pwm_init(TUYA_PWM_NUM_E ch_id, CONST TUYA_PWM_BASE_CFG_T *cfg)
{
    if (!tkl_pwm_channel_check(ch_id)) {
        return OPRT_NOT_SUPPORTED;
    }

    if (cfg == NULL) {
        return OPRT_INVALID_PARM;
    }

    if (cfg->polarity != TUYA_PWM_POSITIVE || \
        cfg->count_mode != TUYA_PWM_CNT_UP || \
        cfg->frequency > PWM_CLK_MAX || cfg->frequency < PWM_CLK_MIN) {
        return OPRT_NOT_SUPPORTED;
    }

    memcpy(&tkl_pwm_cfg, cfg, SIZEOF(TUYA_PWM_BASE_CFG_T));

//    return tkl_pwm_config(ch_id, &tkl_pwm_cfg);
    tkl_pwm_config(ch_id, &tkl_pwm_cfg);
    pwm_disable(ch_id);
    return OPRT_OK;
}

OPERATE_RET tkl_pwm_deinit(TUYA_PWM_NUM_E ch_id)
{
    if (!tkl_pwm_channel_check(ch_id)) {
        return OPRT_NOT_SUPPORTED;
    }

    pwm_disable(ch_id);
    pwm_starting_stu = FALSE;
    //pwm1_deinit(&pwm_params);

    return OPRT_OK;
}

OPERATE_RET tkl_pwm_start(TUYA_PWM_NUM_E ch_id)
{
    if (!tkl_pwm_channel_check(ch_id)) {
        return OPRT_NOT_SUPPORTED;
    }

    pwm_enable(ch_id);
    pwm_starting_stu = TRUE;
    return OPRT_OK;
}

OPERATE_RET tkl_pwm_stop(TUYA_PWM_NUM_E ch_id)
{
    if (!tkl_pwm_channel_check(ch_id)) {
        return OPRT_NOT_SUPPORTED;
    }

    pwm_disable(ch_id);
    pwm_starting_stu = FALSE;
    return OPRT_OK;
}

OPERATE_RET tkl_pwm_duty_set(TUYA_PWM_NUM_E ch_id, UINT32_T duty)
{
    if (!tkl_pwm_channel_check(ch_id)) {
        return OPRT_NOT_SUPPORTED;
    }

    if (duty > tkl_pwm_cfg.cycle) {
        return OPRT_INVALID_PARM;
    }

    pwm_disable(ch_id);

    tkl_pwm_cfg.duty = duty;
    tkl_pwm_config(ch_id, &tkl_pwm_cfg);

    if (pwm_starting_stu != FALSE) {
        pwm_enable(ch_id);
    }
    return OPRT_OK;
}

OPERATE_RET tkl_pwm_frequency_set(TUYA_PWM_NUM_E ch_id, UINT32_T frequency)
{
    if (!tkl_pwm_channel_check(ch_id)) {
        return OPRT_NOT_SUPPORTED;
    }

    if (frequency > PWM_CLK_MAX || frequency < PWM_CLK_MIN) {
        return OPRT_NOT_SUPPORTED;
    }

    pwm_disable(ch_id);

    tkl_pwm_cfg.frequency = frequency;
    tkl_pwm_config(ch_id, &tkl_pwm_cfg);

    if (pwm_starting_stu != FALSE) {
        pwm_enable(ch_id);
    }
    return OPRT_OK;
}

OPERATE_RET tkl_pwm_polarity_set(TUYA_PWM_NUM_E ch_id, TUYA_PWM_POLARITY_E polarity)
{
    if (!tkl_pwm_channel_check(ch_id)) {
        return OPRT_NOT_SUPPORTED;
    }

    if (polarity != TUYA_PWM_POSITIVE) {
        return OPRT_NOT_SUPPORTED;
    }

    pwm_disable(ch_id);

    tkl_pwm_cfg.polarity = polarity;
    tkl_pwm_config(ch_id, &tkl_pwm_cfg);

    if (pwm_starting_stu != FALSE) {
        pwm_enable(ch_id);
    }
    return OPRT_OK;
}

OPERATE_RET tkl_pwm_info_set(TUYA_PWM_NUM_E ch_id, CONST TUYA_PWM_BASE_CFG_T *info)
{
    if (!tkl_pwm_channel_check(ch_id)) {
        return OPRT_NOT_SUPPORTED;
    }

    if (info == NULL) {
        return OPRT_INVALID_PARM;
    }

    pwm_disable(ch_id);

    return tkl_pwm_init(ch_id, info);
}

OPERATE_RET tkl_pwm_info_get(TUYA_PWM_NUM_E ch_id, TUYA_PWM_BASE_CFG_T *info)
{
    if (!tkl_pwm_channel_check(ch_id)) {
        return OPRT_NOT_SUPPORTED;
    }

    if (info == NULL) {
        return OPRT_INVALID_PARM;
    }

    info->polarity  = tkl_pwm_cfg.polarity;
    info->duty      = tkl_pwm_cfg.duty;
    info->frequency = tkl_pwm_cfg.frequency;

    return OPRT_OK;
}

OPERATE_RET tkl_pwm_ioctl(TUYA_PWM_NUM_E port, UINT32_T cmd, VOID *args)
{
    return OPRT_NOT_SUPPORTED;
}

