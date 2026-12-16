/**
 * @file tbl_lock_vbat.c
 * @brief This is tbl_lock_vbat file
 * @version 1.0
 * @date 2021-09-10
 *
 * @copyright Copyright 2021-2023 Tuya Inc. All Rights Reserved.
 *
 */


#include "tbl_lock_include.h"
#include "tal_sw_timer.h"

/***********************************************************************
 ********************* constant ( macro and enum ) *********************
 **********************************************************************/


/***********************************************************************
 ********************* struct ******************************************
 **********************************************************************/


/***********************************************************************
 ********************* variable ****************************************
 **********************************************************************/
vbat_paras_type tysl_app_mgt_data_vbat_paras = {0};

/***********************************************************************
 ********************* function ****************************************
 **********************************************************************/
UINT8_T tbl_lock_get_vbat_percent(UINT16_T *sample_vol)
{
    UINT16_T vol, linear_vol;
    UINT8_T percent;

    vol = tdl_vbat_adc_ops.get_vbat_vol();
    linear_vol = vol;

#if (VBAT_AUTO_DETERMINE_VOLT_RANGE)
    if (vol > VBAT_TYPE_JUDGMENT_THRESHOLD) {    //7.4v lithium battery
        if (linear_vol < VBAT_MIN_POWER_VOLT_LIT)
            linear_vol = VBAT_MIN_POWER_VOLT_LIT;
        if (linear_vol > VBAT_MAX_POWER_VOLT_LIT)
            linear_vol = VBAT_MAX_POWER_VOLT_LIT;

        percent = ((linear_vol - VBAT_MIN_POWER_VOLT_LIT)*100) / (VBAT_MAX_POWER_VOLT_LIT - VBAT_MIN_POWER_VOLT_LIT);
        tbl_lock_log_info("get vbat info, type->[lithium], volt->[%d], percent->[%d]", vol, percent);
    } else {    //4*1.5v dry battery
        if (linear_vol < VBAT_MIN_POWER_VOLT_DRY)
            linear_vol = VBAT_MIN_POWER_VOLT_DRY;
        if (linear_vol > VBAT_MAX_POWER_VOLT_DRY)
            linear_vol = VBAT_MAX_POWER_VOLT_DRY;

        percent = ((linear_vol - VBAT_MIN_POWER_VOLT_DRY)*100) / (VBAT_MAX_POWER_VOLT_DRY - VBAT_MIN_POWER_VOLT_DRY);
        tbl_lock_log_info("get vbat info, type->[dry], volt->[%d], percent->[%d]", vol, percent);
    }
#else
    if (linear_vol < VBAT_MIN_POWER_VOLT)
        linear_vol = VBAT_MIN_POWER_VOLT;
    if (linear_vol > VBAT_MAX_POWER_VOLT)
        linear_vol = VBAT_MAX_POWER_VOLT;

    percent = ((linear_vol - VBAT_MIN_POWER_VOLT)*100) / (VBAT_MAX_POWER_VOLT - VBAT_MIN_POWER_VOLT);
#endif

    if (sample_vol != NULL)
        *sample_vol = vol;

    return percent;
}

ENUM_VBAT_STATE tbl_lock_vbat_percent_mapping_to_state(UINT8_T percent)
{
    ENUM_VBAT_STATE vbat_state;

    if ((percent <= 100) && (percent >= 61))
        vbat_state = VBAT_STATE_HIGH;
    else if ((percent <= 60) && (percent >= 21))
        vbat_state = VBAT_STATE_MIDDLE;
    else if ((percent <= 20) && (percent > 0))
        vbat_state = VBAT_STATE_LOW;
    else if (percent == 0)
        vbat_state = VBAT_STATE_EMPTY;

    return vbat_state;
}

STATIC VOID_T execute_vbat_measure(BOOL_T need_force_update)
{
    STATIC UINT8_T check_cnt = 0;
    STATIC UINT8_T percent_real = 100;
    UINT16_T vol;
    UINT8_T percent;
    int8_t diff;

    /* Smooth characteristic curve of battery */
    INT32_T retry_max = (need_force_update != FALSE) ? (4*MAX_VOL_CHECK_CNT) : (1);
    for (INT32_T i=0; i<retry_max; i++) {
        percent = tbl_lock_get_vbat_percent(&vol);
        diff = (percent - tysl_app_mgt_data_vbat_paras.last_percent);
        tbl_lock_log_info("vol->[%d]; last_percent[%d] now_percent->[%d] diff[%d]", \
                vol, tysl_app_mgt_data_vbat_paras.last_percent, percent, diff);
        tysl_app_mgt_data_vbat_paras.last_percent = percent;
        if ((diff < 0 ? -diff : diff) > MAX_PERCENTAGE_DIFF) { /* 避免引入 abs() 库函数 */
            check_cnt = 0;
        } else {
            if (++check_cnt >= MAX_VOL_CHECK_CNT) {
                check_cnt = 0;

                tysl_app_mgt_data_vbat_paras.reliable_volt = vol;
                tysl_app_mgt_data_vbat_paras.reliable_percent = percent;

                /* Vbat percent changed event, only decline */
                tbl_lock_log_info("vbat vol [%d] updata, from [%d] to [%d]", vol, percent_real, tysl_app_mgt_data_vbat_paras.reliable_percent);
                if (tysl_app_mgt_data_vbat_paras.reliable_percent < percent_real) {
                    percent_real = tysl_app_mgt_data_vbat_paras.reliable_percent;
                }

                break;
            }
        }
    }
}

OPERATE_RET tbl_lock_vbat_measure_and_upload(BOOL_T force_report, UINT32_T delay_ticks, BOOL_T need_force_update)
{
    UINT8_T dp_id, dp_type, dp_len;
    UINT8_T dp_data[4] = {0};

    if (delay_ticks != 0) {
        /* Start measure vbat timer, Vbat sample will after N seconds */
        tbl_lock_vbat_delay_measure_timer_reset(delay_ticks);
    } else {
        execute_vbat_measure(need_force_update);

#if (VBAT_MEASURE_REPORT_PERCENTAGE)
        /* report vbat percent */
        dp_id   = TUYA_DP_STATUS_BATTERY_PERCENT;
        dp_type = DT_VALUE;
        dp_len  = 4;
        dp_data[3] = tysl_app_mgt_data_vbat_paras.reliable_percent;
#endif

#if (VBAT_MEASURE_REPORT_STATE)
        /* report vbat state */
        dp_id   = TUYA_DP_STATUS_BATTERY_STATE;
        dp_type = DT_ENUM;
        dp_len  = 1;
        dp_data[0] = tbl_lock_vbat_percent_mapping_to_state(tysl_app_mgt_data_vbat_paras.reliable_percent);
#endif

        tbl_lock_dp_object_force_report(force_report, dp_id, dp_type, dp_data, dp_len);

#if (TUYA_M2M_SUPPORT_MATTER && !MATTER_OVER_THREAD_WITH_BLE_DUAL_MODE)
        if (force_report) {
            tbl_matter_sync_doorlock_attribute(BAT_PERCENT_REMAINING_ATTR_ID, tysl_app_mgt_data_vbat_paras.reliable_percent);
        }
#endif

#if (SUPPORT_VBAT_REPLACE_RECORD_REPORT)
        UINT32_T ts;
        UINT8_T reliable_battery = tysl_app_mgt_data_vbat_paras.reliable_percent;
        tal_rtc_time_get(&ts);

        tbl_lock_storage_write_cfg_info(CFG_INFO_TIMESTAMP_ADDR, (UINT8_T *)&ts, 4);
        tbl_lock_storage_write_cfg_info(CFG_INFO_BATTERY_PERCENT_ADDR, (UINT8_T *)&reliable_battery, 1);
#endif
    }

    return OPRT_OK;
}

OPERATE_RET tbl_lock_vbat_lowpower_pending(VOID_T)
{
    tbl_lock_log_info("vbat lowpower pending, reliable_percent->[%d]", tysl_app_mgt_data_vbat_paras.reliable_percent);
#if (!VBAT_LOWPOWER_STATE_LIMIT_UNLOCKING_TIMES)
    if (tysl_app_mgt_data_vbat_paras.reliable_percent <= VBAT_EMPTYPOWER_ALARM_PERCENT) {
        if (tysl_app_mgt_data_vbat_paras.vbat_volt_stu != VBAT_VOLT_EMPTY) {
            /* push empty power alarm */
            tysl_app_mgt_data_vbat_paras.vbat_volt_stu = VBAT_VOLT_EMPTY;
            tbl_lock_record_push_alarm_record(ALARM_BAT_VOL_EMPTY);
        }
    } else if (tysl_app_mgt_data_vbat_paras.reliable_percent <= VBAT_LOWPOWER_ALARM_PERCENT) {
        /* push lowpower alarm */
        if (tysl_app_mgt_data_vbat_paras.vbat_volt_stu != VBAT_VOLT_LOW) {
            tysl_app_mgt_data_vbat_paras.vbat_volt_stu = VBAT_VOLT_LOW;
            tbl_lock_record_push_alarm_record(ALARM_BAT_VOL_LOW);
        }
    } else {
        tysl_app_mgt_data_vbat_paras.vbat_volt_stu = VBAT_VOLT_NORAML;
    }
#else
    /* vbat vol pending, If lowpower process lp_remained_cnts */
//    if (tysl_app_mgt_data_vbat_paras.reliable_volt < tysl_app_mgt_data_vbat_paras.lp_volt) {
    if (tysl_app_mgt_data_vbat_paras.reliable_percent <= VBAT_LOWPOWER_ALARM_PERCENT) {
        if (tysl_app_mgt_data_vbat_paras.lp_remained_tims == 0) {
            tysl_app_mgt_data_vbat_paras.lp_remained_tims = 101;
//            tysl_app_mgt_data_vbat_paras.lp_volt = VBAT_LOWPOWER_VOL_LV2;
        }
    } else {
        tysl_app_mgt_data_vbat_paras.lp_remained_tims = 0;
//        tysl_app_mgt_data_vbat_paras.lp_volt = VBAT_LOWPOWER_VOL_LV1;

        tysl_app_mgt_data_vbat_paras.vbat_volt_stu = VBAT_VOLT_NORAML;
    }

    if (tysl_app_mgt_data_vbat_paras.lp_remained_tims >= 1) {
        if (tysl_app_mgt_data_vbat_paras.lp_remained_tims > 1) {
            tysl_app_mgt_data_vbat_paras.lp_remained_tims--;
        }

        tysl_app_mgt_data_vbat_paras.vbat_volt_stu = VBAT_VOLT_LOW;

        /* the effective unlocking times are used up when the power is low */
        if (tysl_app_mgt_data_vbat_paras.lp_remained_tims <= 5) {
            tysl_app_mgt_data_vbat_paras.vbat_volt_stu = VBAT_VOLT_EMPTY;
            tbl_lock_record_push_alarm_record(ALARM_BAT_VOL_EMPTY);
        } else {
            /* push lowpower alarm */
            tbl_lock_record_push_alarm_record(ALARM_BAT_VOL_LOW);
        }
    }

    tbl_lock_log_info("lowpower stu->[%d], remained unlock times->[%d]",  \
                tysl_app_mgt_data_vbat_paras.vbat_volt_stu, tysl_app_mgt_data_vbat_paras.lp_remained_tims);
#endif

    return OPRT_OK;
}

OPERATE_RET tbl_lock_vbat_update_volt_state(BOOL_T need_report_alarm_event)
{
    if (tysl_app_mgt_data_vbat_paras.reliable_percent <= VBAT_EMPTYPOWER_ALARM_PERCENT) {
        tysl_app_mgt_data_vbat_paras.vbat_volt_stu = VBAT_VOLT_EMPTY;
    } else if (tysl_app_mgt_data_vbat_paras.reliable_percent <= VBAT_LOWPOWER_ALARM_PERCENT) {
        tysl_app_mgt_data_vbat_paras.vbat_volt_stu = VBAT_VOLT_LOW;
    } else {
        tysl_app_mgt_data_vbat_paras.vbat_volt_stu = VBAT_VOLT_NORAML;
    }

    tbl_lock_log_info("update_vbat_volt_stu, percent->[%d] stu=[%d]", \
        tysl_app_mgt_data_vbat_paras.reliable_percent, tysl_app_mgt_data_vbat_paras.vbat_volt_stu);

    if (need_report_alarm_event && (tysl_app_mgt_data_vbat_paras.vbat_volt_stu != VBAT_VOLT_NORAML)) {
        ENUM_ALARM_TYPE alarm_type;
        alarm_type = (tysl_app_mgt_data_vbat_paras.vbat_volt_stu == VBAT_VOLT_LOW) ? ALARM_BAT_VOL_LOW : ALARM_BAT_VOL_EMPTY;
        tbl_lock_record_push_alarm_record(alarm_type);
    }

    return OPRT_OK;
}

OPERATE_RET tbl_lock_vbat_power_on_record_pending(UINT8_T last_percent)
{
#if (!DEV_ROLE_AS_FITTING && !SPLIT_CTRL_ROLE_AS_COPROCESSOR && TUYA_DP_RECORD_POWER_ON)
	if (tysl_app_mgt_data.lock_stu.bits1.lock_binding_stu) {
	    UINT8_T data;

	    if (tysl_app_mgt_data_vbat_paras.reliable_percent - 30 > last_percent) {  // replace new battery
	        data = REPLACE_BATTERY;
	    } else {
	        data = REPEAT_POWER_ON;
	    }

	    tbl_lock_record_push_record_simply(0xFF, TUYA_DP_RECORD_POWER_ON, DT_ENUM, &data, 1);
	}
#endif

    return OPRT_OK;
}

VBAT_VOLT_STU tbl_lock_get_vbat_volt_stu(VOID_T)
{
    return (VBAT_VOLT_STU)tysl_app_mgt_data_vbat_paras.vbat_volt_stu;
}

OPERATE_RET tbl_lock_vbat_lowpower_led_indicate(VOID_T)
{
    VBAT_VOLT_STU vbat_volt_stu = tbl_lock_get_vbat_volt_stu();
    if (vbat_volt_stu != VBAT_VOLT_NORAML) {
        tbl_lock_log_info("vbat_volt_stu:%d", vbat_volt_stu);
        interactive_low_power_warning_led();
    }

    return OPRT_OK;
}

OPERATE_RET tbl_lock_vbat_app_mgt_data_init(VOID_T)
{
    UINT16_T reliable_volt_temp;
    UINT8_T volt_percent;
    UINT8_T volt_stu;

    //tbl_lock_log_info("stru addr:%x, volt addr:%x, reliable_volt_temp addr:%x", &tysl_app_mgt_data, &tysl_app_mgt_data_vbat_paras.reliable_volt, &reliable_volt_temp);
    tysl_app_mgt_data_vbat_paras.period_update_lp_event_count = 0;
    volt_percent = tbl_lock_get_vbat_percent(&reliable_volt_temp);
    tysl_app_mgt_data_vbat_paras.reliable_volt = reliable_volt_temp;    // avoid invalid memory access
    tysl_app_mgt_data_vbat_paras.last_percent = volt_percent;
    tysl_app_mgt_data_vbat_paras.reliable_percent = volt_percent;
    if (volt_percent <= VBAT_EMPTYPOWER_ALARM_PERCENT) {
        volt_stu = VBAT_VOLT_EMPTY;
    } else if (volt_percent <= VBAT_LOWPOWER_ALARM_PERCENT) {
        volt_stu = VBAT_VOLT_LOW;
    } else {
        volt_stu = VBAT_VOLT_NORAML;
    }

    tysl_app_mgt_data_vbat_paras.vbat_volt_stu = volt_stu;
    tbl_lock_log_info("dev pwrup, measure vbat volt->[%d] percent->[%d], stu->[%s]", \
                    tysl_app_mgt_data_vbat_paras.reliable_volt, \
                    tysl_app_mgt_data_vbat_paras.reliable_percent, \
                    (volt_stu==VBAT_VOLT_NORAML)? "NORMAL":(volt_stu==VBAT_VOLT_LOW)?"LOW":"EMPTY");

    if (tysl_app_mgt_data_vbat_paras.reliable_percent < VBAT_LOWPOWER_ALARM_PERCENT) {
        /* vbat measure */
        tbl_lock_vbat_measure_and_upload(0, 2000, FALSE); //dalay and retry measure vbat
#if 0
        tysl_app_mgt_data_vbat_paras.lp_remained_tims = 100;
//        tysl_app_mgt_data_vbat_paras.lp_volt = VBAT_LOWPOWER_VOL_LV2;
        tysl_app_mgt_data_vbat_paras.vbat_volt_stu = VBAT_VOLT_LOW;
        tbl_lock_log_info("dev pwrup, but bat vol low");
#endif
    }

    //!< If there is no vbat measure requirement, the periodic sampling timer will not be activated.
#if (VBAT_MEASURE_ENABLE)
    tbl_lock_vbat_period_scan_timer_start(10*60000);
#endif

    return OPRT_OK;
}

VOID_T tbl_lock_vbat_event_handler(smartlock_evt_param_t *event)
{
    smartlock_evt_param_t *common_evt = (smartlock_evt_param_t *)(event);
    BOOL_T do_vbat_measure = FALSE;
    STATIC UINT16_T vbat_period_cnts = 0;

    if (common_evt->sub_evt != COMMON_SUB_EVT_VBAT_MEASURE) {
        global_err_log_info("unsupport vbat event");
        return;
    }

    if (common_evt->vbat_measure_msg.measure_type == ONCE_MEASURE) {
        do_vbat_measure = TRUE;
        tbl_lock_vbat_delay_measure_timer_release();
    } else if (common_evt->vbat_measure_msg.measure_type == PERIOD_MEASURE) {
        if (++vbat_period_cnts >= 36) {
            /* period 6 hours */
#if (configSUPORT_SLEEP_MODE)
            dev_lp_mgr_ops.wakeup_handler(FALSE);
#endif

            vbat_period_cnts = 0;
            do_vbat_measure = TRUE;
            tbl_lock_log_info("vbat period measure");
        }
    }

    if (do_vbat_measure) {
        if (common_evt->vbat_measure_msg.measure_type == ONCE_MEASURE)
            tbl_lock_vbat_measure_and_upload(FALSE, 0, FALSE);
        else if (common_evt->vbat_measure_msg.measure_type == PERIOD_MEASURE) {
            tbl_lock_vbat_measure_and_upload(TRUE, 0, TRUE);

            BOOL_T period_update_lp_event = FALSE;
            // period(3 days) update vbat state, and report alarm event if vbat is low or empty.
            if (++tysl_app_mgt_data_vbat_paras.period_update_lp_event_count >= 4*3) {
                tysl_app_mgt_data_vbat_paras.period_update_lp_event_count = 0;
                period_update_lp_event = TRUE;
            }

            tbl_lock_vbat_update_volt_state(period_update_lp_event);
        }
    }
}

