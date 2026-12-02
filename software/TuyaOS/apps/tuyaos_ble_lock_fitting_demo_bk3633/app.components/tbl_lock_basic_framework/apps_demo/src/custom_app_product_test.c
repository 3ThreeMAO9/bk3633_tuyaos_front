/**
 * @file custom_app_product_test.c
 * @brief This is custom_app_product_test file
 * @version 1.0
 * @date 2023-12-21
 *
 * @copyright Copyright 2023-2023 Tuya Inc. All Rights Reserved.
 *
 */

#include "custom_app_product_test.h"
#include "tbl_lock_include.h"
#include "tdl_lock_port.h"
#include "string.h"
#include "stdio.h"
#if (configUSE_LIGHT_MODULE)
#include "custom_app_lighting_mgr.h"
#endif
#if (configUSE_M2M_MODULE)
#include "tuya_m2m_include.h"
#endif

#if (configFTM_ENABLED)

/***********************************************************************
 ********************* constant ( macro and enum ) *********************
 **********************************************************************/
#if (TAPP_LOCK_LOG_ENABLE)
#define tysl_ftm_log_info(...)              TAL_PR_INFO(__VA_ARGS__)
#define tysl_ftm_log_hexdump_info(...)      TAL_PR_HEXDUMP_INFO(__VA_ARGS__)
#else
#define tysl_ftm_log_info(...)
#define tysl_ftm_log_hexdump_info(...)
#endif

#define FTM_RSP_TRUE        "{\"ret\":true}"
#define FTM_RSP_FALSE       "{\"ret\":false}"

/* Timer handles */
#define FTM_PCBA_REPEAT_ITEM_PERIOD         ( 500 )

/***********************************************************************
 ********************* struct ******************************************
 **********************************************************************/


/***********************************************************************
 ********************* variable ****************************************
 **********************************************************************/
STATIC product_test_info_t product_test_info = {0};

STATIC VOID_T ftm_timer_timeout_callback(TIMER_ID timer_id, VOID_T *arg);
STATIC VOID_T *x_ftm_pcba_timer_handle = NULL;

/***********************************************************************
 ********************* function ****************************************
 **********************************************************************/
STATIC VOID_T ftm_pcba_mode_entry(VOID_T);
STATIC VOID_T ftm_pcba_led_all_turn_on(VOID_T);
STATIC VOID_T ftm_pcba_led_all_turn_off(VOID_T);

STATIC VOID_T ftm_pcba_timer_start(UINT32_T ticks, TIMER_TYPE time_type)
{
    if (x_ftm_pcba_timer_handle == NULL) {
        tal_sw_timer_create(ftm_timer_timeout_callback, NULL, &x_ftm_pcba_timer_handle);
    }
    if (x_ftm_pcba_timer_handle == NULL) {
        tysl_ftm_log_info("create ftm timer failed, timer id->[%d]");
    }

    tal_sw_timer_start(x_ftm_pcba_timer_handle, ticks, time_type);
}

STATIC VOID_T ftm_pcba_timer_stop(VOID_T)
{
    if (x_ftm_pcba_timer_handle != NULL) {
        tal_sw_timer_stop(x_ftm_pcba_timer_handle);
        tal_sw_timer_delete(x_ftm_pcba_timer_handle);
        x_ftm_pcba_timer_handle = NULL;
    }
}

STATIC VOID_T ftm_timer_timeout_callback(TIMER_ID timer_id, VOID_T *arg)
{
    if (!product_test_info.is_start) {
        tysl_ftm_log_info("entry ftm timeout, close ftm uart");
        tal_sw_timer_delete(x_ftm_pcba_timer_handle);   // release the timer

    } else {
        product_test_info.repeat_cnts += 1;

        if (product_test_info.repeat_item == TY_FTM_PCBA_CMD_LED) {
            if (product_test_info.repeat_cnts % 2 == 0) {
                ftm_pcba_led_all_turn_on();
            } else {
                ftm_pcba_led_all_turn_off();
            }
        } else if (product_test_info.repeat_item == TY_FTM_PCBA_CMD_MOTOR) {
#if (!configLOCK_SPLIT_FORM_LOCK && !DEV_ROLE_AS_FITTING)
            if (product_test_info.repeat_cnts % 2 == 0) {
                tdl_motor_ops.forward(100);
            } else {
                tdl_motor_ops.reverse(100);
            }
#endif
        } else if (product_test_info.repeat_item == TY_FTM_PCBA_CMD_AUDIO) {
#if (configUSE_VOICE_MODULE)
            if (product_test_info.repeat_cnts % 2 == 0) {
                tdl_voice_ops.playback_sound(SOUND_OPERATE_SUCCESS, 0);
            }
#endif
        }
    }
}

#if (configUSE_BLE_MODULE)

tuya_ble_status_t tuya_ble_prod_beacon_scan_start(VOID_T)
{
    /* means dev into factory test mode */
    BOOL_T need_start_ble_adv = FALSE;

    if (!product_test_info.is_start) {
        ftm_pcba_mode_entry();

#if (configLOCK_BLE_CONTINUE_ADV_MODE == 0)
    need_start_ble_adv = TRUE;
#elif (configLOCK_FACTORY_STU_BLE_ADV == 0)
    need_start_ble_adv = TRUE;
#endif

        /* start ble adv, inorder to rssi test */
        if (need_start_ble_adv) {
            TAL_BLE_ADV_PARAMS_T adv_param = {
                .adv_interval_min = 200*8/5,
                .adv_interval_max = 200*8/5,
                .adv_type = TAL_BLE_ADV_TYPE_CS_UNDIR,
            };
            tal_ble_advertising_start(&adv_param);

            tysl_ftm_log_info("start ble adv");
        }
    }

    return TUYA_BLE_SUCCESS;
}

tuya_ble_status_t tuya_ble_prod_beacon_scan_stop(VOID_T)
{
    return TUYA_BLE_SUCCESS;
}

tuya_ble_status_t tuya_ble_prod_beacon_get_rssi_avg(INT8_T *rssi)
{
    *rssi = -30;
    return TUYA_BLE_SUCCESS;
}

tuya_ble_status_t tuya_ble_prod_gpio_test(CHAR_T* error_sequence, UINT8_T *para, UINT8_T len)
{
    // TODO .. if needed gpio test, add code here

    return TUYA_BLE_SUCCESS;
}

#endif

STATIC VOID_T ftm_pcba_led_all_turn_on(VOID_T)
{
    // control board all leds on
#if (configUSE_LIGHT_MODULE)
    tdl_lighting_ops.set_led_brightness_unified(BACKLIGHT_DEFAULT_BRIGHTNESS);
#endif
}

STATIC VOID_T ftm_pcba_led_all_turn_off(VOID_T)
{
    // control board all leds off
#if (configUSE_LIGHT_MODULE)
    tdl_lighting_ops.set_led_brightness_unified(BACKLIGHT_MIN_BRIGHTNESS);
#endif
}

STATIC VOID_T ftm_pcba_mode_entry(VOID_T)
{
    if (product_test_info.is_start) {
        return;
    }

    ftm_pcba_timer_stop();
    product_test_info.is_start  = TRUE;
    product_test_info.tdd_item.stu = 0;
    tysl_ftm_log_info("into product test mode");

    /* if tamper switch is being alarm, stop it */
    tbl_lock_settings_clear_tamper_alarm();
}

STATIC VOID_T ftm_pcba_mode_exit(VOID_T)
{
    product_test_info.is_start  = FALSE;
    product_test_info.tdd_item.stu = 0;

    /* exit ftm, do system reset */
    tysl_ftm_log_info("exit product test mode");
    tbl_lock_system_reboot_timer_reset(2000);
}

STATIC VOID_T ftm_pcba_response(UINT8_T channel, UINT16_T sub_cmd, UINT8_T *data, UINT16_T size)
{
    UINT8_T *rsp = NULL;
    UINT16_T rsp_len;
    UINT16_T data_len = size + 3;

    rsp = (UINT8_T *)tal_malloc(16+size);
    TUYA_LOCK_CHECK_NULL(rsp);

    rsp[0] = TY_FTM_PROTOCOL_FIRST_HEAD;
    rsp[1] = TY_FTM_PROTOCOL_SECOND_HEAD;
    rsp[2] = TY_FTM_PROTOCOL_VERSION;
    rsp[3] = TY_FTM_PCBA_CMD_SET;
    rsp[4] = (UINT8_T)(data_len >> 8);
    rsp[5] = (UINT8_T)(data_len);
    rsp[6] = PROTOCOL_TYPE_BLE;
    rsp[7] = (UINT8_T)(sub_cmd >> 8);
    rsp[8] = (UINT8_T)(sub_cmd);
    memcpy(&rsp[9], data, size);
    rsp_len = data_len + 6;

    rsp[rsp_len] = tal_util_check_sum8(rsp, rsp_len);
    rsp_len += 1;

#if (configUSE_BLE_MODULE)
    tuya_ble_production_test_asynchronous_response(channel, rsp, rsp_len);
#else
    tysl_ftm_log_info("warning! product test response api need to be realized by yourself");
    tal_uart_write(0, (VOID_T*)rsp, rsp_len);
#endif

    tal_free(rsp);
}

#if (configUSE_FP_MODULE)
STATIC VOID_T tuya_ftm_pcba_push_fingerprint_msg(VOID_T)
{
    if (!product_test_info.tdd_item.bits1.fp) {
        return;
    }
    ftm_pcba_response(product_test_info.channel, TY_FTM_PCBA_CMD_FINGERPRINT, (UINT8_T *)FTM_RSP_TRUE, strlen(FTM_RSP_TRUE));
}
#endif

#if (configUSE_NFC_MODULE)
STATIC VOID_T tuya_ftm_pcba_push_nfc_msg(VOID_T)
{
    if (!product_test_info.tdd_item.bits1.nfc) {
        return;
    }

    ftm_pcba_response(product_test_info.channel, TY_FTM_PCBA_CMD_COMMOM, (UINT8_T *)FTM_RSP_TRUE, strlen(FTM_RSP_TRUE));
}
#endif

STATIC VOID_T tuya_ftm_pcba_push_button_sensor_msg(uint8_t bid)
{
    if (!product_test_info.tdd_item.bits1.bs)
        return;

    UINT8_T tmp_buf[32], tmp_len;

    if (bid == (BUTTON_SENSOR_1 + 20)) {  /*tamper key */
        tmp_len = sprintf((VOID_T *)tmp_buf, "{\"D60\":true}");
        ftm_pcba_response(product_test_info.channel, TY_FTM_PCBA_CMD_BUTTON_SENSOR, tmp_buf, tmp_len);
    } else {
        tmp_len = sprintf((VOID_T *)tmp_buf, "{\"keyID\":%d}", bid);
        ftm_pcba_response(product_test_info.channel, TY_FTM_PCBA_CMD_KEY, tmp_buf, tmp_len);
    }
}

INT32_T tbl_lock_sched_event_intercept_in_prod_test_mode(smartlock_evt_param_t *event)
{
    INT32_T intercept = 0;

    if (!product_test_info.is_start)
        return -1;

    if (event->evt_class == SMARTLOCK_EVT_CLASS_BUTTON_SENSOR) {
        tuya_ftm_pcba_push_button_sensor_msg(event->button_sensor_msg.pin_no + 20);
    } else if (event->evt_class == SMARTLOCK_EVT_CLASS_FP) {
        #if (configUSE_FP_MODULE)
        tuya_ftm_pcba_push_fingerprint_msg();
        #endif
    } else if (event->evt_class == SMARTLOCK_EVT_CLASS_PWD) {
        #if (configUSE_PWD_MODULE)
        interactive_touch_panel_pressed(event->pwd_msg.key_val, 200);
        tuya_ftm_pcba_push_button_sensor_msg(event->pwd_msg.key_val);
        #endif
    } else if (event->evt_class == SMARTLOCK_EVT_CLASS_PHONEKEY) {
        #if (configUSE_PHONEKEY_MODULE)
//        tuya_ftm_pcba_push_phonekey_msg();
        #endif
    } else if (event->evt_class == SMARTLOCK_EVT_CLASS_NFC) {
        #if (configUSE_NFC_MODULE)
        if (event->nfc_msg.operate_result == NFC_OPERATE_SUCCESS)
            tuya_ftm_pcba_push_nfc_msg();
        #endif
    } else {
        intercept = -1;
    }

    return intercept;
}

VOID_T tuya_ble_custom_app_production_test_process(UINT8_T channel, UINT8_T* p_in_data, UINT16_T in_len)
{
    UINT16_T cmd = 0;
    UINT8_T *data_buffer = NULL;
    UINT16_T data_len = ((p_in_data[4]<<8) + p_in_data[5]);
    BOOL_T test_items_err = FALSE;

    if ((p_in_data[6] != 3) || (data_len < 3))
        return;

    cmd = (p_in_data[7]<<8) + p_in_data[8];
    data_len -= 3;
    if (data_len > 0) {
        data_buffer = p_in_data+9;
    }

    if (!product_test_info.is_start) {
        ftm_pcba_mode_entry();

        /* stop bll pair network timeout timer */
        if (channel == FTM_CHANNEL_BLE) {
            smartlock_evt_param_t event = {
                .evt_class = SMARTLOCK_EVT_CLASS_COMMON,
                .sub_evt = COMMON_SUB_EVT_BINDING_STOP,
            };
            tuya_smartlock_event_send(&event);
        }
    }

    product_test_info.channel = (ENUM_FTM_CHANNEL)channel;
    tysl_ftm_log_info("pcba cmd=[%04X], channel=[%d]", cmd, channel);
    tysl_ftm_log_hexdump_info("ftm data=", p_in_data, in_len);
    switch (cmd) {
        case TY_FTM_PCBA_CMD_ENTER:
#if (configUSE_BLE_MODULE)
            if (tuya_ble_connect_status_get() != BONDING_CONN) {
#elif (configUSE_M2M_MODULE)
            if (tuya_m2m_binding_status_get() == FALSE) {
#else
            if (1) {
#endif
                // device local operation has exited factory mode
                if (!tbl_lock_get_factory_status()) {
                    tysl_ftm_log_info("device is local used, can't entry product test mode");
                    ftm_pcba_response(channel, cmd, (UINT8_T *)FTM_RSP_FALSE, strlen(FTM_RSP_FALSE));
                } else {
                    ftm_pcba_mode_entry();
                    ftm_pcba_response(channel, cmd, (UINT8_T *)FTM_RSP_TRUE, strlen(FTM_RSP_TRUE));
                }
            } else {
                tysl_ftm_log_info("device is bonded, can't entry product test mode");
                ftm_pcba_response(channel, cmd, (UINT8_T *)FTM_RSP_FALSE, strlen(FTM_RSP_FALSE));
            }
            break;

        case TY_FTM_PCBA_CMD_EXIT:
            ftm_pcba_response(channel, cmd, (UINT8_T *)FTM_RSP_TRUE, strlen(FTM_RSP_TRUE));

            ftm_pcba_mode_exit();
            break;

        case TY_FTM_PCBA_CMD_LED:
            if (data_buffer[0] == LED_ALL_TURN_ON) {
                //turn on all lights
                ftm_pcba_led_all_turn_on();
            } else if (data_buffer[0] == LED_ALL_TURN_OFF) {
                //turn off all lights
                ftm_pcba_timer_stop();
                product_test_info.repeat_cnts = 0;
                product_test_info.repeat_item = 0;

                ftm_pcba_led_all_turn_off();
            } else if (data_buffer[0] == LED_ALL_BLINK) {
                //toggle lights
                ftm_pcba_led_all_turn_on();

                product_test_info.repeat_cnts = 0;
                product_test_info.repeat_item = TY_FTM_PCBA_CMD_LED;
                ftm_pcba_timer_start(FTM_PCBA_REPEAT_ITEM_PERIOD, TAL_TIMER_CYCLE);
            }

            ftm_pcba_response(channel, cmd, (UINT8_T *)FTM_RSP_TRUE, strlen(FTM_RSP_TRUE));
            break;

        case TY_FTM_PCBA_CMD_MOTOR:
#if (!configLOCK_SPLIT_FORM_LOCK && !DEV_ROLE_AS_FITTING)
            if (data_buffer[0] == MOTOR_FORWARD) {
                tdl_motor_ops.forward(100);
            } else if (data_buffer[0] == MOTOR_REVERSE) {
                tdl_motor_ops.reverse(100);
            } else if (data_buffer[0] == MOTOR_SLEEP) {
                ftm_pcba_timer_stop();
                product_test_info.repeat_cnts = 0;
                product_test_info.repeat_item = 0;

                tdl_motor_ops.sleep();
            } else if (data_buffer[0] == MOTOR_AUTO) {
                tdl_motor_ops.forward(100);

                product_test_info.repeat_cnts = 0;
                product_test_info.repeat_item = TY_FTM_PCBA_CMD_MOTOR;
                ftm_pcba_timer_start(FTM_PCBA_REPEAT_ITEM_PERIOD, TAL_TIMER_CYCLE);
            }

            ftm_pcba_response(channel, cmd, (UINT8_T *)FTM_RSP_TRUE, strlen(FTM_RSP_TRUE));
#else
            ftm_pcba_response(channel, cmd, (UINT8_T *)FTM_RSP_FALSE, strlen(FTM_RSP_FALSE));
#endif
            break;

        case TY_FTM_PCBA_CMD_AUDIO:
#if (configUSE_VOICE_MODULE)
            if (strncmp((CHAR_T *)data_buffer, "{\"state\":\"on\"}", strlen("{\"state\":\"on\"}")) == 0) {
                tdl_voice_ops.setting_volume(VOICE_VOLUME_DEFAULT_EMUM_LEVEL);
                tdl_voice_ops.playback_sound(SOUND_OPERATE_SUCCESS, 1);

                product_test_info.repeat_cnts = 0;
                product_test_info.repeat_item = TY_FTM_PCBA_CMD_AUDIO;
                ftm_pcba_timer_start(FTM_PCBA_REPEAT_ITEM_PERIOD, TAL_TIMER_CYCLE);
            } else if (strncmp((CHAR_T *)data_buffer, "{\"state\":\"off\"}", strlen("{\"state\":\"off\"}")) == 0) {
                ftm_pcba_timer_stop();
                product_test_info.repeat_cnts = 0;
                product_test_info.repeat_item = 0;
            }

            ftm_pcba_response(channel, cmd, (UINT8_T *)FTM_RSP_TRUE, strlen(FTM_RSP_TRUE));
#else
            ftm_pcba_response(channel, cmd, (UINT8_T *)FTM_RSP_FALSE, strlen(FTM_RSP_FALSE));
#endif
            break;

         case TY_FTM_PCBA_CMD_FINGERPRINT:
#if (configUSE_FP_MODULE)
            product_test_info.tdd_item.bits1.fp = TRUE;

            // send test cmd to fp module.
            bm_cmd_info_t fp_cmd_info;
            fp_cmd_info.cmd_type = FP_GET_VALID_TEMPLETE_NUMS;
            tbl_lock_fp_app_cmd_handler(&fp_cmd_info);
#else
            ftm_pcba_response(channel, cmd, (UINT8_T *)FTM_RSP_FALSE, strlen(FTM_RSP_FALSE));
#endif
            break;

        case TY_FTM_PCBA_CMD_KEY:
            product_test_info.tdd_item.bits1.bs = TRUE;

#if (configUSE_PWD_MODULE)
            tdl_touch_ops.wakup();
            interactive_backlight_turn_on();
#endif
            break;

        case TY_FTM_PCBA_CMD_BUTTON_SENSOR:
            product_test_info.tdd_item.bits1.bs = TRUE;
        break;

        case TY_FTM_PCBA_CMD_VBAT_ADC: {
            UINT8_T tmp_buf[50], tmp_len;
            int16_t vbat = tdl_vbat_adc_ops.get_vbat_vol();

            tmp_len = sprintf((VOID_T *)tmp_buf, "{\"ret\":true,\"volt\":\"%d\"}", vbat);
            ftm_pcba_response(channel, cmd, tmp_buf, tmp_len);
        }
        break;

        case TY_FTM_PCBA_CMD_READ_MAC: {
            UINT8_T mac_addr_str[12 + 1];
            UINT8_T tmp_buf[50], tmp_len;

#if (configUSE_BLE_MODULE)
            memcpy(mac_addr_str, tuya_ble_current_para.auth_settings.mac_string, MAC_LEN*2);
            mac_addr_str[12] = '\0';

            int swap_len = MAC_LEN*2;
            char temp[2];

            for (int i=0; i<swap_len/2; i+=2) {
                temp[0] = mac_addr_str[i];
                temp[1] = mac_addr_str[i+1];

                mac_addr_str[i] = mac_addr_str[swap_len-2-i];
                mac_addr_str[i+1] = mac_addr_str[swap_len-1-i];

                mac_addr_str[swap_len-2-i] = temp[0];
                mac_addr_str[swap_len-1-i] = temp[1];
            }

            tmp_len = sprintf((VOID_T *)tmp_buf, "{\"ret\":true,\"mac\":\"%s\"}", mac_addr_str);
            ftm_pcba_response(channel, cmd, tmp_buf, tmp_len);
#else
            ftm_pcba_response(channel, cmd, (UINT8_T *)FTM_RSP_FALSE, strlen(FTM_RSP_FALSE));
#endif
        } break;

#if 0
        case TY_FTM_PCBA_CMD_READ_PID: {
            UINT8_T pid[16+1] = {0};

#if (configUSE_BLE_MODULE)
            memcpy(pid, TY_DEVICE_PID, strlen(TY_DEVICE_PID));
#else
            memcpy(pid, APP_PRODUCT_ID, strlen(APP_PRODUCT_ID));
#endif

            UINT8_T tmp_buf[50], tmp_len;
            tmp_len = sprintf((VOID_T *)tmp_buf, "{\"ret\":true,\"pid\":\"%s\"}", pid);
            ftm_pcba_response(channel, cmd, tmp_buf, tmp_len);
        } break;

        case TY_FTM_PCBA_CMD_READ_FW_INFO: {
            UINT8_T tmp_buf[90], tmp_len;

#if (configUSE_BLE_MODULE)
            tmp_len = sprintf((VOID_T *)tmp_buf, "{\"ret\":true,\"firmName\":\"%s\",\"firmVer\":\"%s\"}", TUYA_BLE_APP_BUILD_FIRMNAME_STRING, TUYA_BLE_APP_VERSION_STRING);
#else
            tmp_len = sprintf((VOID_T *)tmp_buf, "{\"ret\":true,\"firmName\":\"%s\",\"firmVer\":\"%s\"}", TUYA_M2M_APP_BUILD_FIRMNAME_STRING, TUYA_M2M_APP_VERSION_STRING);
#endif

            ftm_pcba_response(channel, cmd, tmp_buf, tmp_len);
        } break;

        case TY_FTM_PCBA_CMD_BLE_RSSI: {
            /* mode-1: dongle direct return the rssi */
            /* mode-2: DUT scan beacon rssi */
            tysl_ftm_log_info("TY_FTM_PCBA_CMD_BLE_RSSI");
            int rssi = -45;
            if (rssi > -80) {
                UINT8_T tmp_buf[50], tmp_len;
                tmp_len = sprintf((VOID_T *)tmp_buf, "{\"ret\":true,\"rssi\":\"%d\"}", -rssi);
                ftm_pcba_response(channel, cmd, tmp_buf, tmp_len);
            } else {
                UINT8_T tmp_buf[] = "{\"ret\":false}";
                ftm_pcba_response(channel, cmd, tmp_buf, strlen((VOID_T *)tmp_buf));
            }
        } break;
#endif

        case TY_FTM_PCBA_CMD_BURNIN:
            ftm_pcba_response(channel, cmd, (UINT8_T *)FTM_RSP_TRUE, strlen(FTM_RSP_TRUE));
            break;

        case TY_FTM_PCBA_CMD_COMMOM:
            if (strncmp((CHAR_T *)data_buffer, "{\"testItem\":\"NFCTest\"}", strlen("{\"testItem\":\"NFCTest\"}")) == 0) {
#if (configUSE_NFC_MODULE)
                if (tdl_nfc_ops.is_module_exist())
                    product_test_info.tdd_item.bits1.nfc = TRUE;
                else
                    ftm_pcba_response(channel, cmd, (UINT8_T *)FTM_RSP_FALSE, strlen(FTM_RSP_FALSE));
#else
                ftm_pcba_response(channel, cmd, (UINT8_T *)FTM_RSP_FALSE, strlen(FTM_RSP_FALSE));
#endif
            } else if (strncmp((CHAR_T *)data_buffer, "{\"testItem\":\"sleep\"}", strlen("{\"testItem\":\"sleep\"}")) == 0) {
                /* sleep */

            } else {
                // TODO .. Others needed customize
            }
            break;

        default:
            test_items_err = TRUE;
            tysl_ftm_log_info("unknow production test cmd->[%x]", cmd);
            break;
    }

    if (product_test_info.tdd_item.bits1.bs && (cmd != TY_FTM_PCBA_CMD_KEY) && (cmd != TY_FTM_PCBA_CMD_BUTTON_SENSOR)) {
        product_test_info.tdd_item.bits1.bs = FALSE;

        #if (configUSE_PWD_MODULE)
        interactive_backlight_turn_off();
        #endif
    } else if (product_test_info.tdd_item.bits1.fp && (cmd != TY_FTM_PCBA_CMD_FINGERPRINT)) {
        product_test_info.tdd_item.bits1.fp = FALSE;
    } else if (product_test_info.tdd_item.bits1.nfc && (cmd != TY_FTM_PCBA_CMD_COMMOM)) {
        product_test_info.tdd_item.bits1.nfc = FALSE;
    }

    if (test_items_err) {
        tysl_ftm_log_info("pcba cmd err, cmd->[%d]", cmd);
        ftm_pcba_mode_exit();
    }
}

BOOL_T tuya_product_test_entry_status_get(VOID_T)
{
    return product_test_info.is_start;
}

OPERATE_RET tuya_product_test_init(VOID_T)
{
    product_test_info.is_start  = FALSE;
    product_test_info.tdd_item.stu = 0;

#if (configPDL_SIMULATOR_ENABLE == 0)
    ftm_pcba_timer_start(1000, TAL_TIMER_ONCE);
#endif

    return OPRT_OK;
}

#endif

