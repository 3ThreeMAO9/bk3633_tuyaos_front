/**
 * @file tysl_pdl_buzzer_music.h
 * @brief This is tysl_pdl_buzzer_music file
 * @version 1.0
 * @date 2022-11-28
 *
 * @copyright Copyright 2021-2031 Tuya Inc. All Rights Reserved.
 *
 */

#ifndef __TDD_BUZZER_MUSIC_H__
#define __TDD_BUZZER_MUSIC_H__

#include "tuya_cloud_types.h"
#include "tuya_error_code.h"
#include "board_config.h"

#ifdef __cplusplus
extern "C" {
#endif

/***********************************************************************
 ********************* constant ( macro and enum ) *********************
 **********************************************************************/
#ifndef BUZZER_PIN_ID
#define BUZZER_PIN_ID 			            ( TUYA_GPIO_NUM_12 )
#endif

#ifndef BUZZER_PWM_MUM
#define BUZZER_PWM_MUM                      ( TUYA_PWM_NUM_2 )
#endif

//SELECT DEPENDENCY, DO NOT CHANGE
#define TONALITY_BASS_C                     ( 0 )
#define TONALITY_BASS_D                     ( 1 )
#define TONALITY_MIDDLE_C                   ( 2 )
#define TONALITY_MIDDLE_D                   ( 3 )
#define TONALITY_TREBLE_C                   ( 4 )
#define TONALITY_TREBLE_D                   ( 5 )

#ifndef DRIVER_MUSIC_TONALITY_TYPE
#define DRIVER_MUSIC_TONALITY_TYPE          ( TONALITY_MIDDLE_C )
#endif

#if (DRIVER_MUSIC_TONALITY_TYPE == TONALITY_BASS_C)
#define NTD0 100
#define NTD1 131
#define NTD2 147
#define NTD3 165
#define NTD4 175
#define NTD5 196
#define NTD6 221
#define NTD7 248
#elif (DRIVER_MUSIC_TONALITY_TYPE == TONALITY_BASS_D)
#define NTD0 100
#define NTD1 147
#define NTD2 165
#define NTD3 175
#define NTD4 196
#define NTD5 221
#define NTD6 248
#define NTD7 278
#elif (DRIVER_MUSIC_TONALITY_TYPE == TONALITY_MIDDLE_C)
#define NTD0 100
#define NTD1 262
#define NTD2 294
#define NTD3 330
#define NTD4 350
#define NTD5 393
#define NTD6 441
#define NTD7 495
#elif (DRIVER_MUSIC_TONALITY_TYPE == TONALITY_MIDDLE_D)
#define NTD0_D 100
#define NTD1_D 294
#define NTD2_D 330
#define NTD3_D 350
#define NTD4_D 393
#define NTD5_D 441
#define NTD6_D 495
#define NTD7_D 556
#elif (DRIVER_MUSIC_TONALITY_TYPE == TONALITY_TREBLE_C)
#define NTD0 100
#define NTD1 525
#define NTD2 589
#define NTD3 661
#define NTD4 700
#define NTD5 786
#define NTD6 882
#define NTD7 990
#elif (DRIVER_MUSIC_TONALITY_TYPE == TONALITY_TREBLE_D)
#define NTD0 100
#define NTD1 589
#define NTD2 661
#define NTD3 700
#define NTD4 786
#define NTD5 882
#define NTD6 990
#define NTD7 1112
#endif

typedef enum
{
    TY_MUSIC_MODE_ONCE = 0,
    TY_MUSIC_MODE_REPEAT,
} ty_music_mode_t;

/***********************************************************************
 ********************* struct ******************************************
 **********************************************************************/
#pragma pack(1)
typedef struct {
    UINT32_T mode;
    UINT32_T music_idx;
    UINT32_T tune_factor;
    UINT32_T durt_factor;
    UINT32_T pause_ms;
    UINT16_T out_durt;      //!< 节拍, 单位 0.1 拍 (存整数以省浮点库)
} ty_music_param_t;
#pragma pack()

#pragma pack(1)
typedef struct {
    UINT8_T voice_type;
    union {
        TUYA_PWM_BASE_CFG_T pwm_cfg;
    } dev;
} voice_common_paras_t;
#pragma pack()

/***********************************************************************
 ********************* variable ****************************************
 **********************************************************************/


/***********************************************************************
 ********************* function ****************************************
 **********************************************************************/
OPERATE_RET tdd_buzzer_music_play(UINT8_T music_count);
OPERATE_RET tdd_buzzer_music_brake_immediately(VOID_T);
OPERATE_RET tdd_buzzer_music_volume_setting(BOOL_T volume);
OPERATE_RET tdd_buzzer_music_drv_init(VOID_T);
BOOL_T tdd_buzzer_music_get_status(VOID_T);


#ifdef __cplusplus
}
#endif

#endif /* __TDD_BUZZER_MUSIC_H__ */
