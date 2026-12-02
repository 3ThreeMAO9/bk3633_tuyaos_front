/**
 * @file tdl_lock_port_pdl.h
 * @brief This is tdl_lock_port_pdl file
 * @version 1.0
 * @date 2021-09-10
 *
 * @copyright Copyright 2021-2023 Tuya Inc. All Rights Reserved.
 *
 */

#ifndef __TDL_LOCK_PORT_PDL_H__
#define __TDL_LOCK_PORT_PDL_H__

#include "tuya_cloud_types.h"
#include "tuya_error_code.h"
#include "tdl_lock_port_core.h"

#ifdef __cplusplus
extern "C" {
#endif

/***********************************************************************
 ********************* constant ( macro and enum ) *********************
 **********************************************************************/


/***********************************************************************
 ********************* struct ******************************************
 **********************************************************************/
typedef OPERATE_RET (*bs_send_msg_to_app)(bs_msg_t *);
typedef OPERATE_RET (*dbs_send_msg_to_app)(dbs_msg_t *);    // deadbolt sensor message
typedef OPERATE_RET (*touch_send_msg_to_app)(pwd_msg_t *);
typedef OPERATE_RET (*nfc_send_msg_to_app)(nfc_msg_t *);
typedef OPERATE_RET (*nfc_card_detected_user_func_t)(void *);
typedef OPERATE_RET (*fp_send_msg_to_app)(bm_msg_t *);
typedef OPERATE_RET (*bm_send_msg_to_app)(bm_msg_t *);
typedef OPERATE_RET (*phonekey_send_msg_to_app)(VOID_T);
typedef INT16_T (*vbat_calc_callback)(INT32_T adc_val);
typedef INT16_T (*current_calc_callback)(INT32_T adc_val);

typedef struct {
    nfc_send_msg_to_app             send_msg_to_app;
    nfc_card_detected_user_func_t   detected_card_func;
} nfc_register_user_callback_t;

#pragma pack(1)
typedef struct {
    BOOL_T   enable_lpcd;       //!< 0-polling mode 1-LPCD mode
    UINT32_T poll_period;       //!< if polling mode, the poll interval, unit:ms
    UINT32_T poll_resume_period; //!< when picc detected, stop poll period, unit:ms
    UINT32_T poll_duration;     //!< discloop total duration, FFFFFFFF means always
} nfc_cfg_paras_t;
#pragma pack()

#pragma pack(1)
typedef struct {
    UINT32_T baud;              //!< uart baud rate
    UINT32_T pwrup_wait_period; //!< power on time required
    UINT8_T enroll_counter;     //!< enroll need capture fingerprint image numbers
    UINT8_T security_level;     //!< fingerprint security level
    UINT8_T default_int_level;  //!< default interrupt level
    UINT8_T uart_is_multiplexing;//!< fp uart is occupied by others module or not, 0-free 1-occupied
} fp_cfg_paras_t;
#pragma pack()

#pragma pack(1)
typedef struct {
    UINT32_T baud;              //!< uart baud rate
    UINT32_T pwrup_wait_period; //!< power on time required
    UINT8_T enroll_counter;     //!< enroll need capture fingerprint image numbers
    UINT8_T security_level;     //!< fingerprint security level
    UINT8_T default_int_level;  //!< default interrupt level
    UINT8_T uart_is_multiplexing;//!< bm uart is occupied by others module or not, 0-free 1-occupied
} bm_cfg_paras_t;
#pragma pack()

#pragma pack(1)
typedef struct {
    UINT16_T file_id;       //!< voice file id, could used for different language types
    UINT32_T file_ver;      //!< voice file version
    UINT8_T status;         //!< voice file state, 0-invalid, 1-valid
} tuya_voice_mgt_info_t;
#pragma pack()

#pragma pack(1)
typedef struct {
    UINT8_T voice_type;
    union {
        TUYA_PWM_BASE_CFG_T pwm_cfg;
    } dev;
} voice_cfg_paras_t;
#pragma pack()

#pragma pack(1)
typedef struct {
    UINT8_T touch_type;

    UINT8_T channle_nums;           //!< touch channel numbers, default is 12
    BOOL_T independent_sensitivity; //!<
    UINT8_T arg_sensitivity[16];    //!<
} touch_cfg_paras_t;
#pragma pack()

typedef struct {
    INT16_T (*get_vbat_vol)(VOID_T);

    OPERATE_RET (*init)(vbat_calc_callback cb);
    OPERATE_RET (*deinit)(VOID_T);
} tdl_vbat_adc_ops_t;

typedef struct {
    OPERATE_RET (*forward)(UINT8_T);
    OPERATE_RET (*reverse)(UINT8_T);
    OPERATE_RET (*brake)(VOID_T);
    OPERATE_RET (*sleep)(VOID_T);
    OPERATE_RET (*init)(dbs_send_msg_to_app);
    UINT8_T (*get_speed)(VOID_T);
    
    // with current measure
    INT16_T (*measure_current)(current_calc_callback cb);
    // with deadbolt sensor
    INT16_T (*get_sensor_state)(UINT8_T);
} tdl_motor_ops_t;

typedef struct {
    INT32_T (*get_state)(UINT8_T);

    OPERATE_RET (*init)(bs_send_msg_to_app);
    OPERATE_RET (*independent_reinit)(UINT8_T, BOOL_T, BOOL_T);

    OPERATE_RET (*into_sleep)(VOID_T);
    OPERATE_RET (*exit_sleep)(VOID_T);
} tdl_bs_ops_t;

typedef struct {
    OPERATE_RET (*init)(bs_send_msg_to_app);
    OPERATE_RET (*irq_anable)(VOID_T);
} tdl_rd_ops_t;

typedef struct {
    OPERATE_RET (*playback_sound)(UINT8_T , UINT8_T);
    OPERATE_RET (*chip_loop_playback_sound)(UINT8_T, UINT16_T);
    OPERATE_RET (*chip_loop_playback_sound_stop)(VOID_T);
    OPERATE_RET (*setting_volume)(UINT8_T);
    OPERATE_RET (*setting_language)(UINT8_T);
    OPERATE_RET (*init)(VOID_T);
    OPERATE_RET (*init_enhanced)(voice_cfg_paras_t *);
    OPERATE_RET (*deinit)(VOID_T);
    INT32_T (*get_current_status)(UINT8_T*);
} tdl_voice_ops_t;

typedef struct {
    OPERATE_RET (*set_led_brightness_unified)(UINT8_T);
    OPERATE_RET (*set_led_brightness_unified_with_channles)(UINT8_T, UINT8_T);
    OPERATE_RET (*set_led_brightness_independent)(UINT8_T, UINT8_T);
    OPERATE_RET (*set_led_brightness_multiple)(UINT16_T, UINT8_T);  //Specify the brightness of certain lights

    OPERATE_RET (*init)(VOID_T);
    OPERATE_RET (*into_sleep)(VOID_T);
    OPERATE_RET (*exit_sleep)(VOID_T);
} tdl_lighting_ops_t;

typedef struct {
    OPERATE_RET (*sleep)(VOID_T);
    OPERATE_RET (*wakup)(VOID_T);
    OPERATE_RET (*set_unified_sensitivity)(UINT8_T);
    OPERATE_RET (*init)(touch_send_msg_to_app);
    OPERATE_RET (*init_enhanced)(touch_cfg_paras_t *, touch_send_msg_to_app cb);
} tdl_touch_ops_t;

typedef struct {
    OPERATE_RET (*ndef_write_partial)(UINT32_T, UINT8_T*, UINT16_T);
    OPERATE_RET (*ndef_read_all)(UINT8_T*, UINT16_T);
    OPERATE_RET (*ndef_write_all)(UINT8_T*, UINT16_T);
    OPERATE_RET (*silent_state_setting)(BOOL_T);
    OPERATE_RET (*init)(phonekey_send_msg_to_app);
} tdl_phonekey_ops_t;

typedef struct {
    OPERATE_RET (*op_limit_hold)(VOID_T);
    OPERATE_RET (*op_limit_release)(VOID_T);
    OPERATE_RET (*enroll_success_handler)(VOID_T);
    OPERATE_RET (*enroll_failed_handler)(VOID_T);
    INT32_T (*get_enroll_nbs)(VOID_T);
    OPERATE_RET (*set_enroll_nbs)(UINT8_T);

    OPERATE_RET (*app_cmd_handler)(bm_cmd_info_t *);
    OPERATE_RET (*uart_data_handler)(UINT8_T*, UINT16_T);
    OPERATE_RET (*init)(fp_cfg_paras_t *, fp_send_msg_to_app cb);
    BOOL_T (*get_uart_stu)(VOID_T);
} tdl_fp_ops_t;

typedef struct {
    OPERATE_RET (*op_limit_hold)(VOID_T);
    OPERATE_RET (*op_limit_release)(VOID_T);
    OPERATE_RET (*enroll_success_handler)(VOID_T);
    OPERATE_RET (*enroll_failed_handler)(VOID_T);
    INT32_T (*get_enroll_nbs)(VOID_T);
    OPERATE_RET (*set_enroll_nbs)(UINT8_T);

    OPERATE_RET (*app_cmd_handler)(bm_cmd_info_t *);
    OPERATE_RET (*uart_data_handler)(UINT8_T*, UINT16_T);
    OPERATE_RET (*init)(bm_cfg_paras_t *, bm_send_msg_to_app cb);
    BOOL_T (*get_uart_stu)(VOID_T);
} tdl_bm_ops_t;

typedef struct {
    OPERATE_RET (*mode_switch)(UINT8_T);
    BOOL_T (*is_module_exist)(VOID_T);
    OPERATE_RET (*init)(nfc_send_msg_to_app cb);
    OPERATE_RET (*into_sleep)(VOID_T);
    OPERATE_RET (*exit_sleep)(VOID_T);

    OPERATE_RET (*init_enhanced)(nfc_cfg_paras_t *, nfc_register_user_callback_t *callback);
    OPERATE_RET (*set_discloop_param)(nfc_cfg_paras_t *);
    OPERATE_RET (*stop_discloop_then_resume)(UINT32_T);
    OPERATE_RET (*into_deep_power_down_mode)(VOID_T); //!< deep power down mode, NPD pin set to 0
} tdl_nfc_ops_t;

typedef struct {
    OPERATE_RET (*power_en)(BOOL_T);
    OPERATE_RET (*show_char)(UINT8_T, UINT8_T, UINT8_T, UINT8_T);
    OPERATE_RET (*draw_element)(UINT8_T, UINT8_T,UINT8_T, UINT8_T, CONST UINT8_T*);
    OPERATE_RET (*clear)(VOID_T);
    OPERATE_RET (*init)(VOID_T);
} tdl_oled_ops_t;

typedef struct {
    OPERATE_RET (*init)(VOID_T);
    OPERATE_RET (*sector_erase)(UINT32_T, UINT32_T);
    OPERATE_RET (*buffer_read)(UINT32_T, UINT8_T*, UINT16_T);
    OPERATE_RET (*buffer_write)(UINT32_T, UINT8_T*, UINT16_T);
    BOOL_T (*get_busy_stu)(VOID_T);

    OPERATE_RET (*wake_up)(VOID_T);
    OPERATE_RET (*sleep_down)(VOID_T);
} tdl_sflash_ops_t;

typedef struct {
    UINT16_T vbat_vol;
    UINT8_T m2m_insert_stu; //!<ble+x, simulator m2m insert state
    BOOL_T auto_dp_process; //!< whether dp paser and report

    // add others
    UINT8_T fp_enroll_counter;
    UINT8_T bm_enroll_counter;
} tdl_simulator_params_t;

/***********************************************************************
 ********************* variable ****************************************
 **********************************************************************/
extern tdl_vbat_adc_ops_t       tdl_vbat_adc_ops;
extern tdl_motor_ops_t          tdl_motor_ops;
extern tdl_bs_ops_t             tdl_bs_ops;
extern tdl_fp_ops_t             tdl_lock_fp_ops;
extern tdl_bm_ops_t             tdl_lock_face_ops;
extern tdl_bm_ops_t             tdl_lock_bm_ops;
extern tdl_bm_ops_t             tdl_lock_finger_vein_ops;
extern tdl_bm_ops_t             tdl_lock_iris_ops;
extern tdl_nfc_ops_t            tdl_nfc_ops;
extern tdl_touch_ops_t          tdl_touch_ops;
extern tdl_phonekey_ops_t       tdl_phonekey_ops;
extern tdl_voice_ops_t          tdl_voice_ops;
extern tdl_lighting_ops_t       tdl_lighting_ops;
extern tdl_sflash_ops_t         tdl_sflash_ops;
extern tdl_oled_ops_t           tdl_oled_ops;
extern tdl_rd_ops_t             tdl_rd_ops;
extern tdl_simulator_params_t   tdl_simulator_params;

/***********************************************************************
 ********************* function ****************************************
 **********************************************************************/


#ifdef __cplusplus
}
#endif

#endif /* __TDL_LOCK_PORT_PDL_H__ */

