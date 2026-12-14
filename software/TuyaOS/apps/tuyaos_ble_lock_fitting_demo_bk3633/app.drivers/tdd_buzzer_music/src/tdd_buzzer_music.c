/**
 * @file tysl_pdl_buzzer_music.c
 * @brief This is tysl_pdl_buzzer_music file
 * @version 1.0
 * @date 2022-11-28
 *
 * @copyright Copyright 2021-2031 Tuya Inc. All Rights Reserved.
 *
 */

#include "tdd_buzzer_music.h"
#include "tkl_system.h"
#include "tal_sw_timer.h"
#include "tal_pwm.h"
#include "tkl_pwm.h"
#include "tkl_gpio.h"
#include "tal_log.h"
#include "tbl_lock_interactive.h"

/***********************************************************************
 ********************* constant ( macro and enum ) *********************
 **********************************************************************/
#define TDD_BUZZER_TEST                     ( 0 )
#define TDD_BUZZER_LOGD_ENABLE              ( 0 )

#define TDD_BUZZER_LOGI(...)                TAL_PR_INFO(__VA_ARGS__)
#define TDD_BUZZER_LOGE(...)                TAL_PR_ERR(__VA_ARGS__)

#if (TDD_BUZZER_LOGD_ENABLE != 0)
#define TDD_BUZZER_LOGD(...)                TAL_PR_DEBUG(__VA_ARGS__)
#define TDD_BUZZER_HEXDUMP_LOGD(...)        TAL_PR_HEXDUMP_DEBUG(__VA_ARGS__)
#else
#define TDD_BUZZER_LOGD(...)
#define TDD_BUZZER_HEXDUMP_LOGD(...)
#endif

/***********************************************************************
 ********************* struct ******************************************
 **********************************************************************/
#pragma pack(1)
typedef struct {
    const UINT16_T* pTune;
    const UINT16_T* pDurt;
    UINT32_T size;
} ty_music_t;
#pragma pack()

#pragma pack(1)
typedef struct {
    UINT8_T real_custom_index;
    UINT16_T tuya_common_index;
}voice_mapping_table_t;
#pragma pack()

#pragma pack(1)
typedef struct {
    UINT8_T volume_level;
    UINT32_T pwm_duty;
} volume_with_duty_mapping_table_t;
#pragma pack()

typedef struct {
    UINT32_T pin;
} TKL_PWM_IO_T;

/***********************************************************************
 ********************* variable ****************************************
 **********************************************************************/
/*********************************************************  短鸣一声  *********************************************************/
//简谱->频率
STATIC const UINT16_T tune1[]= {    //TY_MUSIC_SHORT_ONCE = 0,
    NTD1
};
//简谱->节拍
STATIC const UINT16_T durt1[]= {
    10
};

/*********************************************************  长鸣一声 *********************************************************/
//简谱->频率
STATIC const UINT16_T tune2[]= {    //TY_MUSIC_LONG_ONCE,                //长鸣一声
    NTD3
};
//简谱->节拍
STATIC const UINT16_T durt2[]= {
    60
};

/*********************************************************  嘀2声  平调*********************************************************/
//简谱->频率
STATIC const UINT16_T tune3[]= {    //TY_MUSIC_SHORT_TWICE,              //短鸣两声
    NTD3,0,NTD3
};

//简谱->节拍
STATIC const UINT16_T durt3[]= {
    10,8,10
};

/*********************************************************  嘀2声  降调*********************************************************/
//简谱->频率
STATIC const UINT16_T tune4[]= {    //TY_MUSIC_FAIL_TWICE,              //降调两声
    NTD3,0,NTD1
};
//简谱->节拍
STATIC const UINT16_T durt4[]= {
    10,8,10
};

/*********************************************************  嘀2声  升调*********************************************************/
//简谱->频率
STATIC const UINT16_T tune5[]= {    //TY_MUSIC_SUCCESS_TWICE,            //升调两声
    NTD1,0,NTD4
};
//简谱->节拍
STATIC const UINT16_T durt5[]= {
    10,8,10
};

/*********************************************************  短鸣七声 降调 *********************************************************/
//简谱->频率
STATIC const UINT16_T tune6[]= {    //TY_MUSIC_SHORT_SEVEN,              //短鸣七声
    NTD7,0,NTD6,0,NTD5,0,NTD4,0,NTD3,0,NTD2,0,NTD1
};
//简谱->节拍
STATIC const UINT16_T durt6[]= {
    10,4,10,4,10,4,10,4,10,4,10,4,10,
};

/*********************************************************  长鸣三声 *********************************************************/
//简谱->频率
STATIC const UINT16_T tune7[]= {        //TY_MUSIC_LONG_THREE
    NTD3,0,NTD3,0,NTD3
};
//简谱->节拍
STATIC const UINT16_T durt7[]= {
    20,4,20,4,20
};

/*********************************************************  长鸣六声 *********************************************************/
//简谱->频率
STATIC const UINT16_T tune8[]= {        //TY_MUSIC_LONG_SEX
    NTD3,0,NTD3,0,NTD3,0,NTD3,0,NTD3,0,NTD3
};
//简谱->节拍
STATIC const UINT16_T durt8[]= {
    20,4,20,4,20,4,20,4,20,4,20
};

/*********************************************************  嘀3声 升调 *********************************************************/
//简谱->频率
STATIC const UINT16_T tune9[]= {
    NTD1,0,NTD2,0,NTD5
};
//简谱->节拍
STATIC const UINT16_T durt9[]= {
    10,4,10,4,20
};

/*********************************************************  嘀3声 降调 *********************************************************/
//简谱->频率
STATIC const UINT16_T tune10[]= {
    NTD5,0,NTD3,0,NTD1
};
//简谱->节拍
STATIC const UINT16_T durt10[]= {
    10,4,10,4,20
};

/*********************************************************  嘀5声 升调 *********************************************************/
//简谱->频率
STATIC const UINT16_T tune11[]= {   //TY_MUSIC_SUCCESS_FIVE
    NTD1,0,NTD3,0,NTD5,NTD3,0,NTD5
};
//简谱->节拍
STATIC const UINT16_T durt11[]= {
    10,4,10,4,10,4,10,4,20
};

/*********************************************************  升调长短*********************************************************/
//简谱->频率
STATIC const UINT16_T tune12[]= {    //TY_MUSIC_SUCCESS_LONG_SHORT,
    NTD1,0,NTD4
};
//简谱->节拍
STATIC const UINT16_T durt12[]= {
    60,8,10
};

/*********************************************************  降调长短*********************************************************/
//简谱->频率
STATIC const UINT16_T tune13[]= {    //TY_MUSIC_FAIL_LONG_SHORT,
    NTD3,0,NTD1
};
//简谱->节拍
STATIC const UINT16_T durt13[]= {
    60,8,10
};

/*********************************************************  嘀5声 降调 *********************************************************/
//简谱->频率
STATIC const UINT16_T tune14[]= {   //TY_MUSIC_FAIL_FIVE
    NTD3,0,NTD3,0,NTD3,NTD3,0,NTD3
};
//简谱->节拍
STATIC const UINT16_T durt14[]= {
    10,10,10,10,10,10,10,10,20
};

/*********************************************************  音乐指针  *********************************************************/
STATIC ty_music_t music[]= {
    { tune1,  durt1,  sizeof(tune1)/sizeof(tune1[0]) },
    { tune2,  durt2,  sizeof(tune2)/sizeof(tune2[0]) },
    { tune3,  durt3,  sizeof(tune3)/sizeof(tune3[0]) },
    { tune4,  durt4,  sizeof(tune4)/sizeof(tune4[0]) },
    { tune5,  durt5,  sizeof(tune5)/sizeof(tune5[0]) },
    { tune6,  durt6,  sizeof(tune6)/sizeof(tune6[0]) },
    { tune7,  durt7,  sizeof(tune7)/sizeof(tune7[0]) },
    { tune8,  durt8,  sizeof(tune8)/sizeof(tune8[0]) },
    { tune9,  durt9,  sizeof(tune9)/sizeof(tune9[0]) },
    { tune10, durt10, sizeof(tune10)/sizeof(tune10[0]) },
    { tune11, durt11, sizeof(tune11)/sizeof(tune11[0]) },
    { tune12, durt12, sizeof(tune12)/sizeof(tune12[0]) },
    { tune13, durt13, sizeof(tune13)/sizeof(tune13[0]) },
    { tune14, durt14, sizeof(tune14)/sizeof(tune14[0]) },
};

/* voice volume mapping table */
STATIC CONST voice_mapping_table_t voice_mapping_table[] = {
        //常用音效
    {0, SOUND_KEY_PRESS},
    //{1, SOUND_CLOSE_LOCK_SUCCESS},
    {9, SOUND_CLOSE_LOCK_SUCCESS},
    {13, SOUND_ALARM_LOWPOWER},
    {13, SOUND_ALARM_VOLT_EMPTY},
    {8, SOUND_OPEN_LOCK_SUCCESS},
    // {9, SOUND_OPEN_LOCK_FAILED},
    {3, SOUND_OPEN_LOCK_FAILED},
    {5, SOUND_RESET_FACTORY_SETTING},

    {2, SOUND_LOCK_CONNECT_SUCCESS},
    {3, SOUND_FAILED_COMMON},
    {4, SOUND_OPERATE_SUCCESS},
    {6, SOUND_ELEC_ANTI_LOCK_WARNING},
    {3, SOUND_COMMON_ADD_FAIL},
    {7, SOUND_ALARM_COMMON},
    {1, SOUND_DOOR_DIRECTION_SETTING},

/*短鸣一声tune0[];
/长鸣一声tune1[];
/嘀5声 降调tune13[];
/嘀3声 升调tune8[];
/嘀3声 降调tune9[];
/短鸣七声 降调 tune5[];

/嘀2声  平调tune2[];
/嘀2声  降调tune3[];
/嘀2声  升调tune4[];
/长鸣三声 ****tune6[];

/长鸣六声 ****tune7[];
/嘀5声 升调tune10[];
/升调长短*****tune11[];
/降调长短*****tune12[];
*/
};

STATIC CONST volume_with_duty_mapping_table_t volume_mapping_table[] = {
    {0, 0},
    {1, 15},
    {2, 35},
    {3, 50},
};

STATIC UINT32_T s_music_idx = 0;
STATIC UINT32_T s_tune_idx = 0;
STATIC UINT32_T s_music_mode = TY_MUSIC_MODE_ONCE;
STATIC BOOL_T pwm_starting_stu = FALSE;
STATIC UINT8_T buzzer_volume_level = 2; // default: middle
STATIC UINT8_T buzzing_stu = 0;
STATIC UINT8_T next_buzzer_idx = 0xff;

STATIC TIMER_ID sg_buzzer_update_beat_timer_id = NULL;
STATIC TIMER_ID sg_buzzer_continue_next_timer_id = NULL;

ty_music_param_t tmp_param = {TY_MUSIC_MODE_ONCE, 0, 10, 100, 10};//10 100 10


/***********************************************************************
 ********************* function ****************************************
 **********************************************************************/
STATIC UINT32_T ty_music_handler(ty_music_param_t* param);
STATIC VOID_T tdd_voice_direct_playback_sound(UINT8_T voice_index);
STATIC VOID_T __music_update_beat_timeout_handler(TIMER_ID timer_id, VOID_T *arg);
STATIC VOID_T __music_continue_next_timeout_handler(TIMER_ID timer_id, VOID_T *arg);
#if (TDD_BUZZER_TEST)
STATIC VOID_T create_buzzer_test_timer(VOID_T);
#endif

STATIC VOID_T create_music_pdl_related_timer(VOID_T)
{
    OPERATE_RET ret0 = OPRT_OK, ret1 = OPRT_OK;

    // ret0 = tal_sw_timer_create(__music_update_beat_timeout_handler, NULL, &sg_buzzer_update_beat_timer_id);
    // ret1 = tal_sw_timer_create(__music_continue_next_timeout_handler, NULL, &sg_buzzer_continue_next_timer_id);
    if (sg_buzzer_update_beat_timer_id == NULL) {
        ret0 = tal_sw_timer_create(__music_update_beat_timeout_handler, NULL, &sg_buzzer_update_beat_timer_id);
    }

    if (sg_buzzer_continue_next_timer_id == NULL) {
        ret1 = tal_sw_timer_create(__music_continue_next_timeout_handler, NULL, &sg_buzzer_continue_next_timer_id);
    }

    if (ret0 != OPRT_OK || ret1 != OPRT_OK) {
        TDD_BUZZER_LOGE("create buzzer timer failed, ret->[%d, %d]", ret0, ret1);
    }
}

STATIC VOID_T music_updata_beat_timer_reset(UINT32_T ticks)
{
    if (sg_buzzer_update_beat_timer_id != NULL) {
        tal_sw_timer_start(sg_buzzer_update_beat_timer_id, ticks, TAL_TIMER_ONCE);
    }
}

STATIC VOID_T __music_update_beat_timeout_handler(TIMER_ID timer_id, VOID_T *arg)
{
    if (ty_music_handler(&tmp_param) != 0) {
        music_updata_beat_timer_reset(tmp_param.out_durt * tmp_param.durt_factor / 10);
    }
}

STATIC VOID_T __music_continue_next_timeout_handler(TIMER_ID timer_id, VOID_T *arg)
{
    if (next_buzzer_idx != 0xff) {
        tdd_voice_direct_playback_sound(next_buzzer_idx);
        next_buzzer_idx = 0xff;
    }
}

VOID_T ty_music_buzzer_start(UINT32_T freq)
{
    if (freq == 0) {
        return;
    }

    if (buzzer_volume_level > 3) {
        buzzer_volume_level = 2;
    }

    UINT32_T duty = volume_mapping_table[buzzer_volume_level].pwm_duty;
    tal_pwm_duty_set(BUZZER_PWM_MUM, duty);
    tal_pwm_frequency_set(BUZZER_PWM_MUM, freq);
    TDD_BUZZER_LOGD("freq: %d, duty:%d", freq, duty);

    if (pwm_starting_stu == FALSE) {
        tal_pwm_start(BUZZER_PWM_MUM);
        pwm_starting_stu = TRUE;
    }
}

VOID_T ty_music_buzzer_stop(VOID_T)
{
    tal_pwm_stop(BUZZER_PWM_MUM);

    pwm_starting_stu = FALSE;
    TDD_BUZZER_LOGD("ty_music_buzzer_stop");
}

VOID_T ty_music_delay_ms(UINT32_T ms)
{
    TDD_BUZZER_LOGD("ty_music_delay_ms:%d", ms);
    tkl_system_delay(ms);
}

UINT32_T ty_music_start(ty_music_param_t* param)
{
    if(param == NULL) {
        return 1;
    }

    //默认值
    if(param->tune_factor == 0) {
        param->tune_factor = 10;
    }
    if(param->durt_factor == 0) {
        param->durt_factor = 100;
    }
    if(param->pause_ms == 0) {
        param->pause_ms = 10;
    }

    s_music_mode = param->mode;
    s_music_idx = param->music_idx;
    s_tune_idx = 0;
    buzzing_stu = 1;

    UINT16_T tune = music[s_music_idx].pTune[s_tune_idx];
    UINT16_T durt = music[s_music_idx].pDurt[s_tune_idx];

    ty_music_buzzer_start(tune*param->tune_factor);
    param->out_durt = durt;
    return 0;
}

UINT32_T ty_music_stop(VOID_T)
{
    s_tune_idx = music[s_music_idx].size;
    s_music_mode = TY_MUSIC_MODE_ONCE;
    return 0;
}

STATIC UINT32_T ty_music_handler(ty_music_param_t* param)
{
    s_tune_idx++;
    if(s_tune_idx < music[s_music_idx].size) {
        ty_music_buzzer_stop();
        ty_music_delay_ms(param->pause_ms);

        UINT16_T tune = music[s_music_idx].pTune[s_tune_idx];
        UINT16_T durt = music[s_music_idx].pDurt[s_tune_idx];

        ty_music_buzzer_start(tune*param->tune_factor);
        param->out_durt = durt;
        return 1;
    } else {
        if(s_music_mode == TY_MUSIC_MODE_ONCE) {
            ty_music_buzzer_stop();
            buzzing_stu = 0;
            if (next_buzzer_idx != 0xff) {
                tal_sw_timer_start(sg_buzzer_continue_next_timer_id, 500, TAL_TIMER_ONCE);
            }
            return 0;
        } else {
            ty_music_start(param);
            return 1;
        }
    }
}

STATIC INT32_T voice_search_and_mapping(UINT8_T tuya_common_index, UINT8_T* real_custom_index)
{
    INT32_T ret = -1;
    voice_mapping_table_t* search_voice_node = NULL;

    for (UINT8_T i = 0; i < sizeof(voice_mapping_table)/sizeof(voice_mapping_table_t); i++) {

        search_voice_node = (voice_mapping_table_t*)&voice_mapping_table[i];
        if (search_voice_node->tuya_common_index == tuya_common_index) {
            *real_custom_index = search_voice_node->real_custom_index;
            return  0;
        }
    }
    return ret;
}

STATIC VOID_T tdd_voice_direct_playback_sound(UINT8_T voice_index)
{
    if (voice_index >= sizeof(music)/sizeof(ty_music_t)) {
        TDD_BUZZER_LOGE("invalid music idx");
        return;
    }
    TDD_BUZZER_LOGI("start buzzer, index: %d", voice_index);

    if (pwm_starting_stu) {
        ty_music_buzzer_stop();
    }

    tmp_param.music_idx = voice_index;
    ty_music_start(&tmp_param);
    music_updata_beat_timer_reset(tmp_param.out_durt * tmp_param.durt_factor / 10);
}

OPERATE_RET tdd_voice_playback_sound(UINT8_T voice_order, UINT8_T pause_flg)
{
    UINT8_T real_index;

    if (buzzer_volume_level == FALSE) {
        TDD_BUZZER_LOGI("volume setting mute");
        return OPRT_COM_ERROR;
    }

    if (0 != voice_search_and_mapping(voice_order, &real_index)) {
        TDD_BUZZER_LOGE("voice_mapping_table missing target_audio = %d", voice_order);
        return OPRT_NOT_SUPPORTED;
    }

    if (pause_flg == 0 && buzzing_stu != 0) {
        next_buzzer_idx = real_index;
    } else {
        tdd_voice_direct_playback_sound(real_index);
    }

    return OPRT_OK;
}

OPERATE_RET tdd_voice_chip_loop_playback_sound_stop(VOID_T)
{
    ty_music_stop();
    TDD_BUZZER_LOGI("buzzer brake immediately");

    return OPRT_OK;
}

OPERATE_RET tdd_voice_setting_volume(UINT8_T volume)
{
    buzzer_volume_level = 3;//volume;
    TDD_BUZZER_LOGI("buzzer volume setting: %d", volume);

    return OPRT_OK;
}

OPERATE_RET tdd_voice_drv_init(VOID_T)
{
    TKL_PWM_IO_T pwm_io = {
        .pin = BUZZER_PIN_ID,
    };

    extern OPERATE_RET tkl_pwm_ioctl(TUYA_PWM_NUM_E port, UINT32_T cmd, VOID *args);
    tkl_pwm_ioctl(BUZZER_PWM_MUM, 0, &pwm_io);

    TUYA_PWM_BASE_CFG_T pwm_cfg = {
        .polarity = TUYA_PWM_POSITIVE,
        .count_mode = TUYA_PWM_CNT_UP,
        .duty = 80,
        .cycle = 100,
        .frequency = 4000,  // (bet: Hz)
    };

    tal_pwm_init(BUZZER_PWM_MUM, &pwm_cfg);

    create_music_pdl_related_timer();
#if (TDD_BUZZER_TEST)
    create_buzzer_test_timer();
#endif

    TDD_BUZZER_LOGI("buzzer driver init ok");
    return OPRT_OK;
}

OPERATE_RET tdd_voice_drv_init_enhanced(voice_common_paras_t *param)
{
    if (!param) {
        return OPRT_INVALID_PARM;
    }

    TKL_PWM_IO_T pwm_io = {
        .pin = BUZZER_PIN_ID,
    };

    extern OPERATE_RET tkl_pwm_ioctl(TUYA_PWM_NUM_E port, UINT32_T cmd, VOID *args);
    tkl_pwm_ioctl(BUZZER_PWM_MUM, 0, &pwm_io);

    tal_pwm_init(BUZZER_PWM_MUM, &param->dev.pwm_cfg);

    create_music_pdl_related_timer();
#if (TDD_BUZZER_TEST)
    create_buzzer_test_timer();
#endif

    TDD_BUZZER_LOGI("buzzer driver init enhanced ok");
    return OPRT_OK;
}

OPERATE_RET tdd_voice_drv_deinit(VOID_T)
{
    tkl_pwm_deinit(BUZZER_PWM_MUM);

    TUYA_GPIO_BASE_CFG_T gpio_cfg = {
        .mode = TUYA_GPIO_PUSH_PULL,
        .direct = TUYA_GPIO_OUTPUT,
        .level = TUYA_GPIO_LEVEL_LOW,
    };
    tkl_gpio_init(BUZZER_PIN_ID, &gpio_cfg);
    tkl_gpio_write(BUZZER_PIN_ID, TUYA_GPIO_LEVEL_LOW);

    return OPRT_OK;
}

INT32_T tdd_voice_get_current_status(UINT8_T* voice_order)
{
    TDD_BUZZER_LOGD("get buzzer status: %d", buzzing_stu);
	return buzzing_stu;
}

#if (TDD_BUZZER_TEST)// test
STATIC TIMER_ID sg_buzzer_test_timer_id = NULL;
STATIC UINT8_T sg_buzzer_voice_index = 0;

/***********************************************************************
 ********************* function ****************************************
 **********************************************************************/
STATIC VOID_T __buzzer_test_timeout_handler(TIMER_ID timer_id, VOID_T *arg);

STATIC VOID_T create_buzzer_test_timer(VOID_T)
{
    OPERATE_RET ret = OPRT_OK;

    if (sg_buzzer_test_timer_id == NULL) {
        ret = tal_sw_timer_create(__buzzer_test_timeout_handler, NULL, &sg_buzzer_test_timer_id);
    }

    if (ret != OPRT_OK) {
        TDD_BUZZER_LOGE("create buzzer timer failed, ret->[%d]", ret);
    }

    if (sg_buzzer_test_timer_id != NULL) {
        tal_sw_timer_start(sg_buzzer_test_timer_id, 1000, TAL_TIMER_CYCLE);
    }
}

STATIC VOID_T __buzzer_test_timeout_handler(TIMER_ID timer_id, VOID_T *arg)
{
    if (FALSE == tdd_voice_get_current_status(NULL)) {

        tdd_voice_direct_playback_sound(sg_buzzer_voice_index);
        sg_buzzer_voice_index++;
        if (sg_buzzer_voice_index>= 13)
            sg_buzzer_voice_index = 0;
    }
}

#endif

