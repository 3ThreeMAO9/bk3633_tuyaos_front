/**
 * @file tbl_lock_comm.c
 * @brief This is tbl_lock_comm file
 * @version 1.0
 * @date 2021-09-10
 *
 * @copyright Copyright 2021-2023 Tuya Inc. All Rights Reserved.
 *
 */

#include "tbl_lock_include.h"

#if (configUSE_M2M_MODULE)
#include "tuya_m2m_basic_api.h"
#include "tuya_m2m_protocol.h"
#endif

#if (DEV_ROLE_AS_FITTING)
#include "tbl_lock_fitting_blec_app.h"
#endif

/* vendor tkl 层接口：强制重建广播 / 软复位，用于广播自愈看门狗 */
extern OPERATE_RET tkl_ble_gap_adv_force_restart(VOID_T);
extern VOID_T tkl_system_reset(VOID_T);

/***********************************************************************
 ********************* constant ( macro and enum ) *********************
 **********************************************************************/


/***********************************************************************
 ********************* struct ******************************************
 **********************************************************************/


/***********************************************************************
 ********************* variable ****************************************
 **********************************************************************/
CONST fixed_lock_state_with_dp_mapping_table_t fixed_lock_state_with_dp_mapping_table[] = {
    {STATE_TYPE_VBAT_STATE,              TUYA_DP_STATUS_BATTERY_STATE,          DT_ENUM,        1},//,         0
    {STATE_TYPE_VBAT_PERCENT,            TUYA_DP_STATUS_BATTERY_PERCENT,        DT_VALUE,       4},//,         100},
    {STATE_TYPE_VBAT_PERCENT_KIT,        TUYA_DP_STATUS_BATTERY_PERCENT_KIT,    DT_RAW,         2},//,         0x6400},
    {STATE_TYPE_INDOOR_ANTI_LOCK,        TUYA_DP_STATUS_INDOOR_ANTI_LOCK_STU,   DT_BOOL,        1},//,         FALSE},
    {STATE_TYPE_CHILD_LOCK,              TUYA_DP_STATUS_CHILD_LOCK_STU,         DT_BOOL,        1},//,         FALSE},
    {STATE_TYPE_ELEC_ANTI_LOCK,          TUYA_DP_SETTING_ELECTRONIC_ANTI_LOCK,  DT_BOOL,        1},//,         FALSE},
    {STATE_TYPE_DOOR,                    TUYA_DP_STATUS_DOOR_STU,               DT_ENUM,        1},//,         DOOR_STU_CLOSED},
    {STATE_TYPE_OPENED_INSIDE,           TUYA_DP_RECORD_LOCK_OPENED_INSIDE,     DT_BOOL,        1},//,         FALSE},
    {STATE_TYPE_LOCK,                    TUYA_DP_STATUS_LOCK_STU,               DT_BOOL,        1},//,         FALSE},
};

/***********************************************************************
 ********************* function ****************************************
 **********************************************************************/
VOID_T tbl_lock_unified_limit_ekeys_unusable_stu(VOID_T)
{
    tysl_app_mgt_data.lock_stu.bits1.ekeys_unusable         = TRUE;

    tysl_app_mgt_data.lock_stu.bits1.fp_unusable            = TRUE;
    tysl_app_mgt_data.lock_stu.bits1.nfc_unusable           = TRUE;
    tysl_app_mgt_data.lock_stu.bits1.pwd_unusable           = TRUE;
    tysl_app_mgt_data.lock_stu.bits1.face_unusable          = TRUE;
    tysl_app_mgt_data.lock_stu.bits1.palm_vein_unusable     = TRUE;
    tysl_app_mgt_data.lock_stu.bits1.finger_vein_unusable   = TRUE;
    tysl_app_mgt_data.lock_stu.bits1.iris_unusable          = TRUE;
    tysl_app_mgt_data.lock_stu.bits1.bm_unusable            = TRUE;
    tysl_app_mgt_data.lock_stu.bits1.phonekey_unusable     = TRUE;
}

VOID_T tbl_lock_unified_release_ekeys_unusable_stu(VOID_T)
{
    tysl_app_mgt_data.lock_stu.bits1.ekeys_unusable         = FALSE;

    tysl_app_mgt_data.lock_stu.bits1.fp_unusable            = FALSE;
    tysl_app_mgt_data.lock_stu.bits1.nfc_unusable           = FALSE;
    tysl_app_mgt_data.lock_stu.bits1.pwd_unusable           = FALSE;
    tysl_app_mgt_data.lock_stu.bits1.face_unusable          = FALSE;
    tysl_app_mgt_data.lock_stu.bits1.palm_vein_unusable     = FALSE;
    tysl_app_mgt_data.lock_stu.bits1.finger_vein_unusable   = FALSE;
    tysl_app_mgt_data.lock_stu.bits1.iris_unusable          = FALSE;
    tysl_app_mgt_data.lock_stu.bits1.bm_unusable            = FALSE;
    tysl_app_mgt_data.lock_stu.bits1.phonekey_unusable     = FALSE;
}

OPERATE_RET tbl_lock_get_local_time_with_dst(tal_utc_date_t *p_local_time)
{
    if (p_local_time == NULL) {
        return OPRT_INVALID_PARM;
    }

    UINT32_T timestamp;
    INT32_T  timezone = tysl_app_mgt_data.timezone;
    BOOL_T is_within_dst = FALSE;

    tal_rtc_time_get(&timestamp);

    // Convert to local time with dst process.
    if (tysl_app_mgt_data.is_dst_vaild && \
        timestamp >= tysl_app_mgt_data.dst_start_timestamp && \
        timestamp <= tysl_app_mgt_data.dst_end_timestamp) {
        is_within_dst = TRUE;
    }

    tal_utc_timestamp2date((timestamp + timezone*36), p_local_time, is_within_dst);
    tbl_lock_log_info("local_time(dst=%d)->[%d-%d-%d %d:%d:%d] [%d]", is_within_dst, \
        p_local_time->year, p_local_time->month, p_local_time->day, \
        p_local_time->hour, p_local_time->min, p_local_time->sec, p_local_time->dayIndex);

    return OPRT_OK;
}

OPERATE_RET tbl_lock_get_time_context(time_context_t *p_time_ctx)
{
    if (p_time_ctx == NULL) {
        return OPRT_INVALID_PARM;
    }

    UINT32_T timestamp;
    // INT32_T  timezone = tysl_app_mgt_data.timezone;
    INT32_T  timezone = tal_utc_get_time_zone();
    BOOL_T is_within_dst = FALSE;
    tal_utc_date_t local_time;

    tal_rtc_time_get(&timestamp);

    // Convert to local time with dst process.
    if (tysl_app_mgt_data.is_dst_vaild && \
        timestamp >= tysl_app_mgt_data.dst_start_timestamp && \
        timestamp <= tysl_app_mgt_data.dst_end_timestamp) {
        is_within_dst = TRUE;
    }

    tal_utc_timestamp2date((timestamp + timezone*36), &local_time, is_within_dst);
    tbl_lock_log_info("ts=[%d] tz=[%d] local_time(dst=%d)->[%d-%d-%d %d:%d:%d] [%d]", \
        timestamp, timezone, is_within_dst, \
        local_time.year, local_time.month, local_time.day, \
        local_time.hour, local_time.min, local_time.sec, local_time.dayIndex);

    // copy info to p_time_ctx
    p_time_ctx->timestamp           = timestamp;
    p_time_ctx->timezone            = timezone;
    p_time_ctx->is_dst_vaild        = tysl_app_mgt_data.is_dst_vaild;
    p_time_ctx->dst_start_timestamp = tysl_app_mgt_data.dst_start_timestamp;
    p_time_ctx->dst_end_timestamp   = tysl_app_mgt_data.dst_end_timestamp;
    memcpy(&p_time_ctx->local_time, &local_time, SIZEOF(tal_utc_date_t));

    return OPRT_OK;
}

BOOL_T tbl_lock_is_within_disturb_mode_timeslot(VOID_T)
{
    if (!tysl_app_mgt_data.disturb_mode_stu) {
        return FALSE;
    }

    BOOL_T stu = TRUE;
    tal_utc_date_t local_time;
    tbl_lock_get_local_time_with_dst(&local_time);

    UINT16_T t_now_min = (local_time.hour*60 + local_time.min);
    tbl_lock_log_info("disturb mode compare ->[%d] [%d-%d]", t_now_min, tysl_app_mgt_data.disturb_mode_start_timeslot, tysl_app_mgt_data.disturb_mode_end_timeslot);

    if (tysl_app_mgt_data.disturb_mode_start_timeslot == tysl_app_mgt_data.disturb_mode_end_timeslot) {
        // For example xx:00 ~ 次日xx:00
        stu = TRUE;
    } else if (tysl_app_mgt_data.disturb_mode_start_timeslot > tysl_app_mgt_data.disturb_mode_end_timeslot) {
        // For example 22:00 ~ 06:00
        if (t_now_min >= tysl_app_mgt_data.disturb_mode_end_timeslot && t_now_min < tysl_app_mgt_data.disturb_mode_start_timeslot) {
            stu = FALSE;
        }
    } else {
        // For example 06:00 ~ 10:00
        if (t_now_min < tysl_app_mgt_data.disturb_mode_start_timeslot) {
            stu = FALSE;
        } else if (t_now_min >= tysl_app_mgt_data.disturb_mode_end_timeslot) {
            stu = FALSE;
        }
    }

    return stu;
}

#if (configUSE_BLE_MODULE)
#if (configSUPORT_SLEEP_MODE && (configLOCK_BLE_CONTINUE_ADV_MODE != 0))
// 广播自愈看门狗：只在"已绑定且无连接"时生效，连接/操作期间一律跳过，避免打断连接。
// 1) 周期性强制重建：间隔 TBL_LOCK_ADV_PERIODIC_REBUILD_SEC，判据不依赖
//    tal_ble_advertising_is_started()，用于覆盖"协议栈状态显示 STARTED、
//    但空口实际已经停止"的盲区；
// 2) 广播确实没有在运行时计时：超过 TBL_LOCK_ADV_RESET_TIMEOUT_SEC 仍拉不起来，
//    直接软复位兜底。
// 目的是避免现场出现"广播永久丢失、只能人工重新上电"的情况。
//
// 注意：周期重建分支不能提前 return。设备无广播时会长时间深度睡眠，
// 应用可能很稀疏才被唤醒一次；如果周期重建后直接返回，下面的"未运行"计时永远
// 不会推进，软复位兜底也就永远不会触发，表现为只能断电恢复。
//
// 重要：看门狗只允许在"唤醒(ADV_EXIT_SLEEP)"时执行，绝不能在"进休眠(ADV_ENTER_SLEEP)"
// 时执行。进休眠紧接着就会 tal_cpu_allow_sleep()，此时 force_restart() 发出的
// GAPM_STOP/DELETE 命令大概率还没被协议栈处理完，带着挂起的广播命令进入睡眠会让
// 睡眠流程卡死。唤醒路径里 CPU 处于运行态，做重建/复位都安全。
#define TBL_LOCK_ADV_PERIODIC_REBUILD_SEC   (30)
#define TBL_LOCK_ADV_RESET_TIMEOUT_SEC      (60)

STATIC UINT8_T  s_adv_lost_cnt        = 0;
STATIC UINT32_T s_adv_last_rebuild_ts = 0;
STATIC UINT32_T s_adv_lost_since_ts   = 0;

STATIC BOOL_T tbl_lock_adv_health_watchdog(VOID_T)
{
    UINT32_T now_ts = 0;
    BOOL_T   rtc_ok = FALSE;
    BOOL_T   started = FALSE;
    BOOL_T   rebuilt = FALSE;

    if (!tysl_app_mgt_data.lock_stu.bits1.lock_binding_stu) {
        s_adv_lost_cnt = 0;
        s_adv_last_rebuild_ts = 0;
        s_adv_lost_since_ts = 0;
        return FALSE;
    }

    // 有从机链路(手机/网关/keypad)连接中：不重建广播，断开后重新开始计时。
    // 这里不能用 tal_ble_conn_num_get()：它统计的是"全部连接"，包含本机作为
    // 主机连接门锁的那条链路，而那是正常业务，不能因此停掉广播自愈。
#if (TUYA_BLE_MAX_CONNECTIONS > 1)
    if (!tuya_ble_multi_link_is_allow_start_advertising()) {
#else
    if (BONDING_CONN == tuya_ble_connect_status_get() ||
        BONDING_UNAUTH_CONN == tuya_ble_connect_status_get() ||
        UNBONDING_CONN == tuya_ble_connect_status_get() ||
        UNBONDING_UNAUTH_CONN == tuya_ble_connect_status_get()) {
#endif
        s_adv_lost_cnt = 0;
        s_adv_last_rebuild_ts = 0;
        s_adv_lost_since_ts = 0;
        return FALSE;
    }

#if (configUSE_PHONEKEY_MODULE)
    if (tysl_app_mgt_data.request_phonekey_beacon_stu != 0) {
        // 手机钥匙信标过程中不重建，避免打断手机开锁
        return FALSE;
    }
#endif

    rtc_ok = (tal_rtc_time_get(&now_ts) == OPRT_OK);

    // 周期性验证重建：只针对"本地状态显示 STARTED"的情况，专门覆盖
    // "协议栈状态显示 STARTED、但空口实际已经停止"的盲区。
    // 未 STARTED 的情况交给下面的计数/超时逻辑，避免打断正在进行的创建/建链流程。
    started = tal_ble_advertising_is_started();
    if (rtc_ok && started) {
        if (s_adv_last_rebuild_ts == 0) {
            s_adv_last_rebuild_ts = now_ts;
        } else if ((now_ts - s_adv_last_rebuild_ts) >= TBL_LOCK_ADV_PERIODIC_REBUILD_SEC) {
            s_adv_last_rebuild_ts = now_ts;
            tbl_lock_log_info("adv health: periodic verify rebuild adv, ts=%d", now_ts);
            tkl_ble_gap_adv_force_restart();
            rebuilt = TRUE;
        }
    }

    if (started) {
        s_adv_lost_cnt = 0;
        s_adv_lost_since_ts = 0;
        return rebuilt;
    }

    // 广播未运行：这里继续累计，即使本次已经做过周期重建也要统计，
    // 否则稀疏唤醒时会一直停在周期分支、永远无法升级到软复位。
    if (s_adv_lost_cnt < 0xFF) {
        s_adv_lost_cnt++;
    }
    tbl_lock_log_info("adv health: adv not running, cnt=%d", s_adv_lost_cnt);

    if (rtc_ok) {
        if (s_adv_lost_since_ts == 0) {
            s_adv_lost_since_ts = now_ts;
        } else if ((now_ts - s_adv_lost_since_ts) >= TBL_LOCK_ADV_RESET_TIMEOUT_SEC) {
            tbl_lock_log_info("adv health: adv lost for %d s, system reset",
                              (now_ts - s_adv_lost_since_ts));
            tkl_system_reset();
            return TRUE;
        }
    }

    if (s_adv_lost_cnt >= 10) {
        tbl_lock_log_info("adv health: rebuild failed, system reset");
        tkl_system_reset();
        return TRUE;
    } else if (s_adv_lost_cnt >= 3) {
        tbl_lock_log_info("adv health: force rebuild adv");
        tkl_ble_gap_adv_force_restart();
        rebuilt = TRUE;
    }

    return rebuilt;
}
#endif

// 休眠期间固定广播间隔：500ms。
// 不使用 1s 慢速广播(网关低占空比扫描容易扫不到)，也不使用 100ms 快广播(增加休眠功耗)。
#define TBL_LOCK_SLEEP_ADV_INTERVAL_MS   (500)

// 找网关 / 断开重连窗口统一使用 500ms 广播间隔，不再使用 100ms 快广播。
// 100ms 广播整机电流约 200uA，且"DP 上报请求网关连接"与"网关反复连上又断开"
// 会不断刷新这个窗口，现场表现为 200uA 长时间不回落、反复开锁也无法恢复。
#define TBL_LOCK_GW_CONN_ADV_INTERVAL_MS     (500)
// 断开后保留的重连窗口时长。原为 30s，网关快速连断时会被反复刷新，收敛到 5s。
#define TBL_LOCK_DISCONNECT_RECONN_PERIOD_MS (5000)

#if (configSUPORT_SLEEP_MODE && (configLOCK_BLE_CONTINUE_ADV_MODE != 0))
// 休眠前广播兜底。
// 在休眠决策阶段(lp_mgr_sleep_allowed_check)确认广播已经在跑：若没有，就在 CPU
// 仍然运行的时候把广播拉起来，并返回 FALSE 推迟本次休眠。绝不能在 __enter_sleep()
// 最后一步(紧接着 tal_cpu_allow_sleep())才下发广播命令：GAPM(delete/create/
// set data/start)命令链会在挂起前被截断，协议栈与控制器状态错位，下次唤醒 create
// 返回 0x9C(LL_ERR_COMMAND_DISALLOWED)，SDK 又不重试，表现为永久无广播。
// 最多推迟 TBL_LOCK_SLEEP_ADV_PREPARE_MAX_RETRY 次；仍拉不起来就软复位兜底。
// 绝不能带着"无广播"进入休眠：那样设备会永久失联，只能重新上电。
#define TBL_LOCK_SLEEP_ADV_PREPARE_MAX_RETRY   (4)

STATIC UINT8_T s_sleep_adv_retry_cnt = 0;

BOOL_T tbl_lock_ble_sleep_adv_prepare(VOID_T)
{
    TAL_BLE_ADV_PARAMS_T adv_param = {
        .adv_interval_min = TBL_LOCK_SLEEP_ADV_INTERVAL_MS*8/5,
        .adv_interval_max = TBL_LOCK_SLEEP_ADV_INTERVAL_MS*8/5,
        .adv_type = TAL_BLE_ADV_TYPE_CS_UNDIR,
    };

    if (!tysl_app_mgt_data.lock_stu.bits1.lock_binding_stu) {
        s_sleep_adv_retry_cnt = 0;
        return TRUE;
    }

    // 有从机链路(手机/网关/keypad)连接中：不打断连接，也不开广播。
    // 不能用 tal_ble_conn_num_get()：它含本机作为主机连接门锁的链路，
    // 主从一体时会把正常业务当成"连接中"，导致休眠前永远不补广播。
#if (TUYA_BLE_MAX_CONNECTIONS > 1)
    if (!tuya_ble_multi_link_is_allow_start_advertising()) {
#else
    if (BONDING_CONN == tuya_ble_connect_status_get() ||
        BONDING_UNAUTH_CONN == tuya_ble_connect_status_get() ||
        UNBONDING_CONN == tuya_ble_connect_status_get() ||
        UNBONDING_UNAUTH_CONN == tuya_ble_connect_status_get()) {
#endif
        s_sleep_adv_retry_cnt = 0;
        return TRUE;
    }

#if (configUSE_PHONEKEY_MODULE)
    if (tysl_app_mgt_data.request_phonekey_beacon_stu != 0) {
        // 手机钥匙信标过程中不打断
        s_sleep_adv_retry_cnt = 0;
        return TRUE;
    }
#endif

    if (tal_ble_advertising_is_started()) {
        s_sleep_adv_retry_cnt = 0;
        return TRUE;
    }

    if (s_sleep_adv_retry_cnt < TBL_LOCK_SLEEP_ADV_PREPARE_MAX_RETRY) {
        s_sleep_adv_retry_cnt++;
        if (s_sleep_adv_retry_cnt == 1) {
            // 正常路径：写入 500ms 休眠广播参数并启动
            tal_ble_advertising_start(&adv_param);
            tbl_lock_log_info("sleep adv prepare: adv not running, start(%d/%d), delay sleep",
                              s_sleep_adv_retry_cnt, TBL_LOCK_SLEEP_ADV_PREPARE_MAX_RETRY);
        } else {
            // 仍未启动：协议栈很可能卡在 STARTING/STOPPING/DELETE 等中间态
            // (唤醒/建链时 GAPM 命令链被截断导致状态机停住)。此时 start() 只会
            // 置标志、不会推进状态机，必须强制重建 delete-all -> create -> set data
            // -> start，才能把广播真正拉起来。force_restart 复用上面已写入的 500ms 参数。
            tkl_ble_gap_adv_force_restart();
            tbl_lock_log_info("sleep adv prepare: adv still not running, force rebuild(%d/%d), delay sleep",
                              s_sleep_adv_retry_cnt, TBL_LOCK_SLEEP_ADV_PREPARE_MAX_RETRY);
        }
        return FALSE;
    }

    // 多次尝试(含强制重建)仍无法拉起广播。若这里允许休眠，设备会带着"无广播"睡下去，
    // 只能靠重新上电恢复。软复位作为最后兜底：控制器侧广播集可能与协议栈错位，
    // 只有整机复位才能彻底清除。
    tbl_lock_log_info("sleep adv prepare: adv can not start, system reset (last resort)");
    s_sleep_adv_retry_cnt = 0;
    tkl_system_reset();
    return FALSE;
}
#endif

OPERATE_RET tbl_lock_ble_advertising_pending_start(lock_adv_evt_t adv_start_evt, UINT32_T period)
{
    STATIC lock_adv_evt_t next_adv_evt = ADV_EVENT_NULL;
    STATIC UINT32_T next_adv_period = 0;

    TAL_BLE_ADV_PARAMS_T adv_param = {
        .adv_interval_min = TUYA_BLE_APP_FAST_ADV_INTERVAL*8/5,
        .adv_interval_max = TUYA_BLE_APP_FAST_ADV_INTERVAL*8/5,
        .adv_type = TAL_BLE_ADV_TYPE_CS_UNDIR,
    };

#if (configSUPORT_SLEEP_MODE && (configLOCK_BLE_CONTINUE_ADV_MODE != 0))
    // 只在唤醒(ADV_EXIT_SLEEP)时做广播健康检查（自愈看门狗）。
    // 不能在进休眠(ADV_ENTER_SLEEP)时做：后面紧接 tal_cpu_allow_sleep()，
    // force_restart() 的 GAPM 命令未处理完就进入睡眠会把睡眠流程卡死。
    // 已发起强制重建时直接返回，由广播状态机自己完成 停止->删除->创建->启动 流程。
    if (adv_start_evt == ADV_EXIT_SLEEP) {
        if (tbl_lock_adv_health_watchdog()) {
            return OPRT_OK;
        }
    }
#endif

#if (configUSE_PHONEKEY_MODULE)
    if (tysl_app_mgt_data.request_phonekey_beacon_stu != 0 && \
        adv_start_evt != ADV_HOLD_PHONEKEY_BEACON && \
        adv_start_evt != ADV_RELEASE_PHONEKEY_BEACON) {
        // During the phone key beacon adv, another adv must wait until phone key beacon is finished
        next_adv_evt = adv_start_evt;
        next_adv_period = period;
        tbl_lock_log_info("next adv evt: %d, period: %d", adv_start_evt, period);
        return OPRT_OK;
    }
#endif

    switch (adv_start_evt) {
        case ADV_HOLD_GW_CONN_REQ:
            tuya_ble_adv_change_with_connecting_request();
            // 找网关窗口用 500ms，不用 100ms(整机约 200uA，且会被反复刷新)
            adv_param.adv_interval_min = TBL_LOCK_GW_CONN_ADV_INTERVAL_MS*8/5;
            adv_param.adv_interval_max = TBL_LOCK_GW_CONN_ADV_INTERVAL_MS*8/5;
        case ADV_ON_DEMAND:
        case ADV_BINDING_START:
        case ADV_HOLD_DOORBELL_BEACON:
            tysl_app_mgt_data.specific_adv_period_stu = 1;
            tal_ble_advertising_start(&adv_param);
            tbl_lock_specific_adv_timeout_timer_reset(period);
            // if current adv is interrupted by phonekey beacon,continue current adv after phonekey beacon has finished
            next_adv_period = period;
            tbl_lock_log_info("ble specific adv start, type: %d, period: %d", adv_start_evt, period);
        break;

#if (configUSE_PHONEKEY_MODULE)
        case ADV_HOLD_PHONEKEY_BEACON:
            tysl_app_mgt_data.request_phonekey_beacon_stu = 1;
            tysl_app_mgt_data.specific_adv_period_stu = 1;
            adv_param.adv_interval_min = 20*8/5;
            adv_param.adv_interval_max = 20*8/5;
            tal_ble_advertising_start(&adv_param);
            tbl_lock_specific_adv_timeout_timer_reset(period);
            tbl_lock_log_info("hold phonekey adv start, period: %d", period);
        break;

        case ADV_RELEASE_PHONEKEY_BEACON:
            tysl_app_mgt_data.request_phonekey_beacon_stu = 0;

#if (configSUPPORT_REQUEST_BLE_GW_CONNECT)
            if (tysl_app_mgt_data.request_ble_gw_conn_stu) {
                tuya_ble_adv_change_with_connecting_request();
            } else {
                tuya_ble_adv_change();
            }
#else
            tuya_ble_adv_change();
#endif

            if (next_adv_evt != ADV_EVENT_NULL) {
                tbl_lock_log_info("release phonekey adv, start next adv period");
                tbl_lock_ble_advertising_pending_start(next_adv_evt, next_adv_period);
                next_adv_evt = ADV_EVENT_NULL;
                next_adv_period = 0;
                return OPRT_OK;
            }

            if (next_adv_period != 0) {
                tal_ble_advertising_start(&adv_param);
                tbl_lock_specific_adv_timeout_timer_reset(next_adv_period);
                next_adv_period = 0;
                tbl_lock_log_info("release phonekey adv, continue last adv period");
                return OPRT_OK;
            }

            tysl_app_mgt_data.specific_adv_period_stu = 0;

#if (configSUPORT_SLEEP_MODE)
            if (dev_lp_mgr_ops.get_sleep_state() == TRUE) {
                adv_param.adv_interval_min = TBL_LOCK_SLEEP_ADV_INTERVAL_MS*8/5;
                adv_param.adv_interval_max = TBL_LOCK_SLEEP_ADV_INTERVAL_MS*8/5;
                tbl_lock_log_info("release phonekey adv at sleep mode, ble adv start: [%d]", adv_param.adv_interval_min);
            }
#endif

#if (TUYA_BLE_MAX_CONNECTIONS <= 1)
            if (tuya_ble_connect_status_get() == BONDING_CONN || tuya_ble_connect_status_get() == BONDING_UNAUTH_CONN) {
                tal_ble_advertising_stop();
                tbl_lock_log_info("ble already connect, release phonekey adv - stop it");
                return OPRT_OK;
            }
#endif
            tal_ble_advertising_start(&adv_param);
            tbl_lock_log_info("release phonekey adv");
        break;
#endif

#if (TUYA_BLE_MAX_CONNECTIONS > 1)
        case ADV_BLE_EVT_CONNECT:
        {
            // 手机/网关连上后，若还有空闲从机链路，继续保持广播，
            // 保证另一台设备(手机或网关)仍能发现本机。
            BOOL_T allow_adv = tuya_ble_multi_link_is_allow_start_advertising();

            tbl_lock_log_info("ble connect evt: allow_adv=%d", allow_adv);
            if (TRUE == allow_adv) {
                tbl_lock_log_info("ble connect, keep adv for another phone/gateway");
                tal_ble_advertising_start(&adv_param);
            }
        }
        break;
#endif

        case ADV_BLE_EVT_DISCONNECT:
            tysl_app_mgt_data.specific_adv_period_stu = 1;
            if (!tysl_app_mgt_data.lock_stu.bits1.lock_binding_stu && tysl_app_mgt_data.lock_stu.bits1.binding_start) {
                // keep adv when ble disconnect binding start
                tal_ble_advertising_start(&adv_param);
            }

            // 断开后保留一小段重连窗口：间隔 500ms、窗口 5s。
            // 原来用 100ms + 30s，网关反复连断会把整机电流长时间顶在 ~200uA。
            if (tysl_app_mgt_data.lock_stu.bits1.lock_binding_stu) {
                adv_param.adv_interval_min = TBL_LOCK_GW_CONN_ADV_INTERVAL_MS*8/5;
                adv_param.adv_interval_max = TBL_LOCK_GW_CONN_ADV_INTERVAL_MS*8/5;
                tal_ble_advertising_start(&adv_param);
                tbl_lock_specific_adv_timeout_timer_reset(TBL_LOCK_DISCONNECT_RECONN_PERIOD_MS);
                next_adv_period = TBL_LOCK_DISCONNECT_RECONN_PERIOD_MS;
                tbl_lock_log_info("ble disconnect, recon window[%d]ms, adv interval[%d]",
                                  TBL_LOCK_DISCONNECT_RECONN_PERIOD_MS, adv_param.adv_interval_min);
            }
        break;

        case ADV_ON_DEMAND_TIMEOUT:
            // 操作窗口(快广播/断开重连窗口/手机钥匙)已结束，必须清掉"被操作"标记，
            // 否则后续唤醒(ADV_EXIT_SLEEP)会一直被判定为"被操作"而跳过重启广播。
            tysl_app_mgt_data.specific_adv_period_stu = 0;
#if (configLOCK_BLE_CONTINUE_ADV_MODE == 0)
            tbl_lock_ble_advertising_stop();
            tbl_lock_specific_adv_timeout_timer_stop();
#elif (configSUPORT_SLEEP_MODE)
            {
                BOOL_T slave_link_busy = FALSE;

                // 从机链路仍在连接中时不重启广播，断开后由 DISCONNECT 分支重新拉起，
                // 避免"已连接还广播"导致网关/手机能扫到却连不上。
#if (TUYA_BLE_MAX_CONNECTIONS > 1)
                slave_link_busy = !tuya_ble_multi_link_is_allow_start_advertising();
#else
                slave_link_busy = (BONDING_CONN == tuya_ble_connect_status_get() ||
                                   BONDING_UNAUTH_CONN == tuya_ble_connect_status_get() ||
                                   UNBONDING_CONN == tuya_ble_connect_status_get() ||
                                   UNBONDING_UNAUTH_CONN == tuya_ble_connect_status_get());
#endif
                if (slave_link_busy) {
                    tbl_lock_log_info("on demand adv timeout, ble link active, skip adv start");
                    break;
                }

                // 操作窗口结束后，统一回落到固定的 500ms 休眠广播间隔：
                // 不使用 1s 慢速广播(网关低占空比扫描容易扫不到)，保持网关/keypad 可连接。
                adv_param.adv_interval_min = TBL_LOCK_SLEEP_ADV_INTERVAL_MS*8/5;
                adv_param.adv_interval_max = TBL_LOCK_SLEEP_ADV_INTERVAL_MS*8/5;
                tbl_lock_log_info("on demand adv timeout, fixed sleep adv interval: [%d]", adv_param.adv_interval_min);
                tal_ble_advertising_start(&adv_param);
            }
#endif
        break;

#if (configSUPORT_SLEEP_MODE)
        case ADV_ENTER_SLEEP:
            {
                BOOL_T slave_link_busy = FALSE;

                // 只看从机链路(手机/网关/keypad)，不能把"本机作为主机连接门锁"的链路算进来，
                // 否则主从一体时会误判为已连满而不广播，网关/手机就发现不了设备。
#if (TUYA_BLE_MAX_CONNECTIONS > 1)
                slave_link_busy = !tuya_ble_multi_link_is_allow_start_advertising();
#else
                slave_link_busy = (BONDING_CONN == tuya_ble_connect_status_get() ||
                                   BONDING_UNAUTH_CONN == tuya_ble_connect_status_get() ||
                                   UNBONDING_CONN == tuya_ble_connect_status_get() ||
                                   UNBONDING_UNAUTH_CONN == tuya_ble_connect_status_get());
#endif
                if (slave_link_busy) {
                    tbl_lock_log_info("enter sleep, ble link active, without adv");
                    break;
                }
            }
            if (!tysl_app_mgt_data.lock_stu.bits1.lock_binding_stu) {
                // lock unbinding stu, should not change or start adv when enter/exit sleep
                break;
            }
            // 进休眠不是"被操作"：广播还在跑就保持。
            // 这里绝不能下发广播命令：此刻已走到 __enter_sleep() 最后一步，紧接着
            // 就会 tal_cpu_allow_sleep()，GAPM(delete/create/set data/start)命令链会在
            // 挂起前被截断，导致协议栈与控制器状态错位：下次唤醒 create 返回
            // 0x9C(LL_ERR_COMMAND_DISALLOWED)，SDK 不重试，设备就此永久无广播。
            // 广播兜底已在休眠决策阶段(lp_mgr_sleep_allowed_check ->
            // tbl_lock_ble_sleep_adv_prepare, CPU 仍在运行时)完成，只有确认广播
            // 已运行才允许休眠。
            // 这里也绝不能设置 specific_adv_period_stu，否则每次进休眠都置 1，
            // 唤醒时会被误判为"被操作"而永远跳过重启广播。
            //
            // 也不能在休眠前保留 fast adv 窗口定时器：到期后
            // ADV_ON_DEMAND_TIMEOUT 会在休眠中调用 tal_ble_advertising_start()，
            // 广播已是 STARTED 会触发 stop->delete->create->start 重建，
            // 既让设备几十秒维持在近 1mA(未真正深睡)，又是在休眠中下发 GAPM 命令。
            // 休眠期间广播固定 500ms 由控制器自主运行，这里直接停掉该窗口。
            tysl_app_mgt_data.specific_adv_period_stu = 0;
            tbl_lock_specific_adv_timeout_timer_stop();
            next_adv_period = 0;

            if (tal_ble_advertising_is_started()) {
                tbl_lock_log_info("enter sleep, adv already running");
                break;
            }
            tbl_lock_log_info("enter sleep, no adv cmd here (adv started:0)");
        break;

        case ADV_EXIT_SLEEP:
            {
                BOOL_T slave_link_busy = FALSE;

                // 同上：只判断从机链路，避免主机连接门锁时误判为连满
#if (TUYA_BLE_MAX_CONNECTIONS > 1)
                slave_link_busy = !tuya_ble_multi_link_is_allow_start_advertising();
#else
                slave_link_busy = (BONDING_CONN == tuya_ble_connect_status_get() ||
                                   BONDING_UNAUTH_CONN == tuya_ble_connect_status_get() ||
                                   UNBONDING_CONN == tuya_ble_connect_status_get() ||
                                   UNBONDING_UNAUTH_CONN == tuya_ble_connect_status_get());
#endif
                if (slave_link_busy) {
                    tbl_lock_log_info("exit sleep, ble link active, without adv");
                    break;
                }
            }
            if (!tysl_app_mgt_data.lock_stu.bits1.lock_binding_stu) {
                // lock unbinding stu, should not change or start adv when enter/exit sleep
                break;
            }
            // 只有"正在被操作"(操作窗口内且广播确实在运行)才跳过；
            // 其余情况每次唤醒都重启广播，保证网关/手机能重新发现设备。
            if (tal_ble_advertising_is_started() && tysl_app_mgt_data.specific_adv_period_stu) {
                tbl_lock_log_info("exit sleep, in operation, keep adv");
                break;
            }

            // 唤醒时重启广播(已是 STARTED 时 tkl 会先停止再重建)，固定 500ms 休眠广播间隔
            adv_param.adv_interval_min = TBL_LOCK_SLEEP_ADV_INTERVAL_MS*8/5;
            adv_param.adv_interval_max = TBL_LOCK_SLEEP_ADV_INTERVAL_MS*8/5;
            tal_ble_advertising_start(&adv_param);
            tbl_lock_log_info("exit sleep, force sleep adv start: [%d]", adv_param.adv_interval_min);
        break;
#endif

#if (SUPPORT_ADV_BEACON_LINKED_GW_DOORBELL_CALL)
        case ADV_RELEASE_DOORBELL_BEACON:
            tysl_app_mgt_data.specific_adv_period_stu = 0;
            {
#if (TUYA_BLE_MAX_CONNECTIONS > 1)
                if (!tuya_ble_multi_link_is_allow_start_advertising()) {
#else
                if (BONDING_CONN == tuya_ble_connect_status_get() ||
                    BONDING_UNAUTH_CONN == tuya_ble_connect_status_get() ||
                    UNBONDING_CONN == tuya_ble_connect_status_get() ||
                    UNBONDING_UNAUTH_CONN == tuya_ble_connect_status_get()) {
#endif
                    tal_ble_advertising_stop();
                    tbl_lock_log_info("release doorbell beacon, stop adv");
                    break;
                }
            }

            #if (configSUPORT_SLEEP_MODE)
            if (dev_lp_mgr_ops.get_sleep_state() == TRUE) {
                adv_param.adv_interval_min = TBL_LOCK_SLEEP_ADV_INTERVAL_MS*8/5;
                adv_param.adv_interval_max = TBL_LOCK_SLEEP_ADV_INTERVAL_MS*8/5;
            }
            #endif
            tbl_lock_log_info("release doorbell beacon, ble adv start: [%d]", adv_param.adv_interval_min);
            tal_ble_advertising_start(&adv_param);
        break;
#endif

#if (configSUPPORT_REQUEST_BLE_GW_CONNECT)
        case ADV_RELEASE_GW_CONN_REQ:
            tysl_app_mgt_data.specific_adv_period_stu = 0;
            tuya_ble_adv_change();

            {
#if (TUYA_BLE_MAX_CONNECTIONS > 1)
                if (!tuya_ble_multi_link_is_allow_start_advertising()) {
#else
                if (BONDING_CONN == tuya_ble_connect_status_get() ||
                    BONDING_UNAUTH_CONN == tuya_ble_connect_status_get() ||
                    UNBONDING_CONN == tuya_ble_connect_status_get() ||
                    UNBONDING_UNAUTH_CONN == tuya_ble_connect_status_get()) {
#endif
                    break;
                }
            }
            #if (configSUPORT_SLEEP_MODE)
            if (dev_lp_mgr_ops.get_sleep_state() == TRUE) {
                adv_param.adv_interval_min = TBL_LOCK_SLEEP_ADV_INTERVAL_MS*8/5;
                adv_param.adv_interval_max = TBL_LOCK_SLEEP_ADV_INTERVAL_MS*8/5;
            }
            #endif
            tbl_lock_log_info("release gw conn req, ble adv start: [%d]", adv_param.adv_interval_min);
            tal_ble_advertising_start(&adv_param);
        break;
#endif

        default:
        break;
    }

    return OPRT_OK;
}

OPERATE_RET tbl_lock_ble_advertising_stop(VOID_T)
{
    tysl_app_mgt_data.specific_adv_period_stu = 0;
    tal_ble_advertising_stop();
    tbl_lock_log_info("lock ble adv stop");
    return OPRT_OK;
}
#endif

OPERATE_RET tbl_lock_report_lock_status(ENUM_LOCK_STATE_TYPE lock_state_type, UINT32_T lock_state_status)
{
    smartlock_evt_param_t smartlock_event;

    smartlock_event.evt_class = SMARTLOCK_EVT_CLASS_COMMON;
    smartlock_event.sub_evt = COMMON_SUB_EVT_DOOR_LOCK_STATUS_REPORT;

    smartlock_event.door_lock_msg.type = lock_state_type;
    smartlock_event.door_lock_msg.state = lock_state_status;
    tuya_smartlock_event_send(&smartlock_event);

    if (lock_state_type == STATE_TYPE_LOCK) {
#if (configPDL_SIMULATOR_ENABLE)
        tfm_lock_simulator_sync_doorlock_state(lock_state_status);
#endif

#if (TUYA_M2M_SUPPORT_MATTER && !MATTER_OVER_THREAD_WITH_BLE_DUAL_MODE)
        tbl_matter_sync_doorlock_attribute(LOCK_STATE_ATTR_ID, lock_state_status);
#endif
    }

    return OPRT_OK;
}

ENUM_OPEN_LOCK_EKEYS_TYPE tbl_lock_auth_type_mapping_to_ekeys_type(ENUM_OPEN_LOCK_METHOD_TYPE auth_type)
{
    ENUM_OPEN_LOCK_EKEYS_TYPE ekeys_type = OPEN_LOCK_TYPE_NONE;

    if (auth_type == AUTHENTICATION_TYPE_PWD) {
        ekeys_type = OPEN_LOCK_TYPE_PWD;
    } else if (auth_type == AUTHENTICATION_TYPE_FP) {
        ekeys_type = OPEN_LOCK_TYPE_FP;
    } else if (auth_type == AUTHENTICATION_TYPE_NFC) {
        ekeys_type = OPEN_LOCK_TYPE_NFC;
    } else if (auth_type == AUTHENTICATION_TYPE_TEMPORARY_PWD) {
        ekeys_type = OPEN_LOCK_TYPE_PWD;
    } else if (auth_type == AUTHENTICATION_TYPE_FACEID) {
        ekeys_type = OPEN_LOCK_TYPE_FACE;
    } else if (auth_type == AUTHENTICATION_TYPE_PALM_VEIN) {
        ekeys_type = OPEN_LOCK_TYPE_PALM_VEIN;
    } else if (auth_type == AUTHENTICATION_TYPE_FINGER_VEIN) {
        ekeys_type = OPEN_LOCK_TYPE_FINGER_VEIN;
    } else if (auth_type == AUTHENTICATION_TYPE_IRIS) {
        ekeys_type = OPEN_LOCK_TYPE_IRIS;
    } else if (auth_type == AUTHENTICATION_TYPE_PHONEKEY) {
        ekeys_type = OPEN_LOCK_TYPE_PHONEKEY;
    }

    return ekeys_type;
}

#if (RESET_FACTORY_AUTH_ADMIN_EKEYS)
STATIC BOOL_T __admin_auth_reset_factory_pending(ENUM_OPEN_LOCK_METHOD_TYPE auth_type, UINT8_T admin_stu)
{
    /* local reset factory, pending admin */
    if (tysl_app_mgt_data.local_reset_factory_stage != KEY_LONG_PRESSED) {
        return FALSE;
    }

    if (admin_stu) {
        tbl_lock_pwd_touch_panel_sleep_immediately();
        tbl_lock_send_local_reset_factory_event();
    } else {
        tbl_lock_local_reset_factory_admin_auth_err_handler();
    }

    return TRUE;
}
#endif

#if (configSUPPORT_DIGITAL_MENU)
STATIC BOOL_T __delete_authed_ekeys_pending(ENUM_OPEN_LOCK_METHOD_TYPE auth_type, UINT16_T pwd_sn)
{
    /* delete the ekeys whitch is identified successfully */
    if (!tysl_app_mgt_data.local_setting_stu.identify_del_stu) {
        return FALSE;
    }

    tysl_app_mgt_data.local_setting_stu.identify_del_stu = 0;

    ENUM_DEL_EKEYS_RET delete_return_val = tbl_lock_ekeys_del_specified_ekey(pwd_sn, TRUE);
    if (delete_return_val == RET_REFUSE_UNIQUE_ADMIN) {
        tbl_lock_log_info("refuse to delete the unique admin user");
        interactive_cant_del_unique_admin_user();
    } else if (delete_return_val == RET_NOT_EXIST) {
        tbl_lock_log_info("the userid is not enroll");
        interactive_current_user_not_exist();
    } else {
        // RET_SUCCESS
        ENUM_OPEN_LOCK_EKEYS_TYPE ekeys_type = tbl_lock_auth_type_mapping_to_ekeys_type(auth_type);

        UINT8_T temp_del_pwdsn = tbl_lock_ekeys_cal_index_by_store_sn(ekeys_type, pwd_sn);
        interactive_comn_delete_one_ekey_success(temp_del_pwdsn, ekeys_type);
    }

    tbs_menu_esc_current_menu(MENU_RETURN_PRE);
    tbl_lock_log_info("identify delete open lock type :%d", pwd_sn);

    return TRUE;
}
#endif

#if (configSUPPORT_ELECT_ANTILOCK || configSUPPORT_MECHANICAL_ANTILOCK)
BOOL_T tbl_lock_anti_lock_mode_restricts_unlocking_pending(UINT8_T admin_stu)
{
    if (tysl_app_mgt_data.electric_anti_lock_stu) {
#if (ELECT_ANTILOCK_RESTRICTS_LOCAL_REGULAR_USER || ELECT_ANTILOCK_RESTRICTS_ALL_REGULAR_USER)
        if (!admin_stu) {
            interactive_electronic_anti_lock_warning();
            return TRUE;
        }
#endif

#if (ELECT_ANTILOCK_RESTRICTS_ALL_USER || ELECT_ANTILOCK_RESTRICTS_ALL_LOCAL_USER)
        interactive_electronic_anti_lock_warning();
        return TRUE;
#endif

#if (ADMIN_AUTH_AUTO_CLEAR_ELECT_ANTILOCK_MODE)
        tbl_lock_settings_elec_anti_lock_mode(FALSE);
#endif
    }

#if (configSUPPORT_MECHANICAL_ANTILOCK)
    if (tysl_app_mgt_data.mechanical_anti_lock_stu) {
        interactive_mechanical_anti_lock_warning();
        return TRUE;
    }
#endif

    return FALSE;
}
#endif

BOOL_T tbl_lock_repeat_unlock_permission_pending(VOID_T)
{
#if (configEKEYS_SUSPEND_WHEN_ALREADY_UNLOCK)
    #if (LATCH_TYPE_DEADBOLT)
    if (tysl_app_mgt_data.lock_stu.bits1.open_lock_process) {
        tbl_lock_log_info("repeat_unlock_permission, open_lock_process ing");
        return FALSE;
    }
    #endif

    if (tysl_app_mgt_data.lock_stu.bits1.already_unlock) {
        tbl_lock_log_info("openlock, but lock has already unlocked!");
        tbl_lock_report_lock_status(STATE_TYPE_LOCK, TRUE);

        if (tysl_app_mgt_data.autolock_stu) {
            interactive_lock_has_already_opened();
        } else {
            interactive_lock_has_already_opened_extension(FALSE);
        }
        return FALSE;
    }
#endif
    return TRUE;
}

#if (configUSE_PWD_MODULE || configUSE_FP_MODULE || configUSE_NFC_MODULE || configUSE_BM_MODULE || configUSE_PHONEKEY_MODULE)
OPERATE_RET tbl_lock_auth_success_open_doorlock_pending(ENUM_OPEN_LOCK_METHOD_TYPE auth_type, UINT16_T ekeys_sn)
{
    OPERATE_RET ret = OPRT_COM_ERROR;

    ekeys_store_t ram_pwd_data = tbl_lock_get_ekeys_info_by_sn(ekeys_sn);

#if (RESET_FACTORY_AUTH_ADMIN_EKEYS)
    if (FALSE != __admin_auth_reset_factory_pending(auth_type, ram_pwd_data.info.bits1.is_admin))
        return ret;
#endif
#if (configSUPPORT_DIGITAL_MENU)
    if (FALSE != __delete_authed_ekeys_pending(auth_type, ekeys_sn))
        return ret;
    else if (FALSE != tbl_lock_pwd_enter_menu_auth_pending(auth_type, ram_pwd_data.info.bits1.is_admin))
        return ret;
#endif
#if (configSUPPORT_ELECT_ANTILOCK || configSUPPORT_MECHANICAL_ANTILOCK)
    if (FALSE != tbl_lock_anti_lock_mode_restricts_unlocking_pending(ram_pwd_data.info.bits1.is_admin)) {
#if (configUSE_PHONEKEY_MODULE)
        if (auth_type == AUTHENTICATION_TYPE_PHONEKEY) {
            tbl_lock_phonekey_beacon_response(PK_UNLOCK_ANTILOCK_LIMIT, ram_pwd_data.info.bits1.account_id, ram_pwd_data.info.bits1.is_admin);
        }
#endif
        return ret;
    }
#endif
    if (FALSE == tbl_lock_repeat_unlock_permission_pending()) {
#if (configUSE_PHONEKEY_MODULE)
        if (auth_type == AUTHENTICATION_TYPE_PHONEKEY) {
            tbl_lock_phonekey_beacon_response(PK_UNLOCK_ALREADY_UNLOCK, ram_pwd_data.info.bits1.account_id, ram_pwd_data.info.bits1.is_admin);
        }
#endif
        return ret;
    }
    /* lock factory state */
    if (tysl_app_mgt_data.lock_stu.bits1.lock_factory_stu) {
        tuya_smartlock_operate_doorlock(TRUE, OPEN_LOCK_WITH_CLOSE, AUTHENTICATION_TYPE_FACTORY, 0xffff);
        return OPRT_OK;
    }

    /* temporary password is not restricted by combine auth */
    if (ram_pwd_data.info.bits1.pwd_type == OPEN_LOCK_TYPE_TEMPORARY_PWD) {
        tuya_smartlock_operate_doorlock(TRUE, OPEN_LOCK_WITH_CLOSE, auth_type, ekeys_sn);
        tbl_lock_push_auth_record_policy(0xFF, AUTHENTICATION_TYPE_TEMPORARY_PWD, ekeys_sn);
        return OPRT_OK;
    }

#if (configCOMBINE_AUTH_ENABLE == 0)
    tuya_smartlock_operate_doorlock(TRUE, OPEN_LOCK_WITH_CLOSE, auth_type, ekeys_sn);
    tbl_lock_push_auth_record_policy(ram_pwd_data.info.bits1.account_id, auth_type, ekeys_sn);
#elif (configCOMBINE_AUTH_ENABLE)
    /* combine auth pending */
    ENUM_COMBINE_AUTH_STAGE stage = tbl_lock_combine_auth_pending(auth_type, (UINT16_T)(ram_pwd_data.info.bits1.account_id));
    if (stage == ONCE_AUTH_FINISH) {
        /* combine auth is not enabled */
        tuya_smartlock_operate_doorlock(TRUE, OPEN_LOCK_WITH_CLOSE, auth_type, ekeys_sn);
        tbl_lock_push_auth_record_policy(ram_pwd_data.info.bits1.account_id, auth_type, ekeys_sn);
    } else if (stage == COMBINE_AUTH_WITHOUT_CAPABLE) {
        /* the user without combine auth capability */
        interactive_warning_no_combine_auth_capable();
    } else if (stage == COMBINE_AUTH_SUCCESS) {
        /* combine auth pass */
        interactive_turn_off_combine_auth_led();

        tysl_app_mgt_data.combine_auth.mark_info_type2  = auth_type;
        tysl_app_mgt_data.combine_auth.mark_info_pwdsn2 = ekeys_sn;

        tbl_lock_log_info("combine_auth_mark_info, mode=[%d] type1=[%d] sn1=[%d] type2=[%d] sn2=[%d]",
                tysl_app_mgt_data.combine_auth.mode_type, \
                tysl_app_mgt_data.combine_auth.mark_info_type1, \
                tysl_app_mgt_data.combine_auth.mark_info_pwdsn1, \
                tysl_app_mgt_data.combine_auth.mark_info_type2, \
                tysl_app_mgt_data.combine_auth.mark_info_pwdsn2);

        tuya_smartlock_operate_doorlock(TRUE, OPEN_LOCK_WITH_CLOSE, auth_type, 0xffff);
        tbl_lock_push_auth_record_policy(ram_pwd_data.info.bits1.account_id, AUTHENTICATION_TYPE_COMBINE, 0);
    } else if (stage == COMBINE_AUTH_FAILED) {
        /* combine auth failed */
        interactive_user_auth_failed();
    } else if (stage == COMBINE_AUTH_PROGRESS) {
        /* combine auth in the process */
        ENUM_OPEN_LOCK_METHOD_TYPE need_auth = tbl_lock_combine_auth_get_another_type(auth_type);

#if (configUSE_FP_MODULE || configUSE_NFC_MODULE || configUSE_PWD_MODULE || configUSE_BM_MODULE || configUSE_PHONEKEY_MODULE)
        /* unifiled clear others locking state */
        tbl_lock_ekeys_unified_clear_locking_info();
#endif

#if (configUSE_FP_MODULE)
        tbl_lock_fp_op_limit_release();
#endif

#if (configUSE_BM_MODULE)
        tbl_lock_bm_op_limit_release();
#endif

        /* clear tamper alarm */
        tbl_lock_settings_clear_tamper_alarm();

#if (configUSE_PWD_MODULE)
        if (need_auth == AUTHENTICATION_TYPE_PWD) {
            tbl_lock_pwd_touch_panel_wakeup_immediately(KEYPAD_TOUCH_AUTO_SLEEP_PEROID);
        }
#endif

        interactive_warning_need_combine_auth(need_auth);

        tysl_app_mgt_data.combine_auth.mark_info_type1  = auth_type;
        tysl_app_mgt_data.combine_auth.mark_info_pwdsn1 = ekeys_sn;
        tbl_lock_log_info("combine_auth_mark_info1, type=[%d] ekeys_sn=[%d]", auth_type, ekeys_sn);
    }
#endif

    return OPRT_OK;
}
#endif

OPERATE_RET tbl_lock_push_auth_record_policy(UINT8_T user_id, ENUM_OPEN_LOCK_METHOD_TYPE auth_type, UINT32_T assist_data)
{
#if (STORAGE_AUTH_RECORD_POLICY ==  ALONG_WITH_OPERATE_DOORLOCK)
    tbl_lock_record_push_auth_record(user_id, auth_type, assist_data);
#elif (STORAGE_AUTH_RECORD_POLICY ==  WAIT_OPERATE_DOORLOCK_FINISH)
    tysl_app_mgt_data.storage_auth_reocrd_info.storage_stu = TRUE;
    tysl_app_mgt_data.storage_auth_reocrd_info.auth_userid = user_id;
    tysl_app_mgt_data.storage_auth_reocrd_info.auth_type   = auth_type;
    tysl_app_mgt_data.storage_auth_reocrd_info.assist_data = assist_data;

    /* delay storage auth record period */
    //UINT32_T period = (moto_drv_paras.sleep_duration == 0) ? (2000) : (moto_drv_paras.sleep_duration - 500);
    UINT32_T period = 2000;
    storage_auth_record_timer_reset(period);
#endif

#if (TUYA_M2M_MEDIA_FUNCTION_ENABLE)
    tbl_lock_push_unlock_capture_photo(auth_type);
#endif
    return OPRT_OK;
}

#if (TUYA_M2M_MEDIA_FUNCTION_ENABLE)
ENUM_CAPTURE_EVENT_TYPE tbl_lock_auth_type_mapping_to_capture_type(ENUM_OPEN_LOCK_METHOD_TYPE auth_type)
{
    UINT8_T capture_type = 0xFF;

    if (auth_type == AUTHENTICATION_TYPE_PWD) {
        capture_type = CAPTURE_EVENT_TYPE_PWD_UNLOCK;
    } else if (auth_type == AUTHENTICATION_TYPE_NFC) {
        capture_type = CAPTURE_EVENT_TYPE_NFC_UNLOCK;
    } else if (auth_type == AUTHENTICATION_TYPE_FP) {
        capture_type = CAPTURE_EVENT_TYPE_FP_UNLOCK;
    } else if (auth_type == AUTHENTICATION_TYPE_DYNAMIC_PWD) {
        capture_type = CAPTURE_EVENT_TYPE_DYNAMIC_PWD_UNLOCK;
    } else if (auth_type == AUTHENTICATION_TYPE_OFFLINE_PWD) {
        capture_type = CAPTURE_EVENT_TYPE_OFFLINE_PWD_UNLOCK;
    } else if (auth_type == AUTHENTICATION_TYPE_OFFLINE_PWD_CLEAR_ONE) {
        capture_type = CAPTURE_EVENT_TYPE_OFFLINE_PWD_UNLOCK;
    } else if (auth_type == AUTHENTICATION_TYPE_OFFLINE_PWD_CLEAR_ALL) {
        capture_type = CAPTURE_EVENT_TYPE_OFFLINE_PWD_UNLOCK;
    } else if (auth_type == AUTHENTICATION_TYPE_TEMPORARY_PWD) {
        capture_type = CAPTURE_EVENT_TYPE_TEMPORARY_PWD_UNLOCK;
    }

    return capture_type;
}

OPERATE_RET tbl_lock_push_unlock_capture_photo(ENUM_OPEN_LOCK_METHOD_TYPE auth_type)
{
    timestamp_info_t ts;
    UINT8_T capture_type = 0xFF;

    capture_type = tbl_lock_auth_type_mapping_to_capture_type(auth_type);
    tbl_lock_log_info("startup unlock capture, photo_mode =[%d][3_security_mode], capture_type = [%d]", \
                        tysl_app_mgt_data.photo_mode, capture_type);

    if (tysl_app_mgt_data.photo_mode == PHOTO_MODE_SECURITY && capture_type != 0xFF) {

        ts.type = UNIX_TIMESTAMP;
        tal_rtc_time_get(&ts.timestamp);
        tuya_m2m_startup_capture_stream((ENUM_CAPTURE_EVENT_TYPE)capture_type, CAPTURE_VIDEO, &ts);
    }
    return OPRT_OK;
}
#endif

#if (TUYA_M2M_REQUEST_REMOTE_UNLOCK_ENABLE)
STATIC VOID_T tbl_lock_request_remote_unlock_capture(VOID_T)
{
    timestamp_info_t ts;
    ts.type = UNIX_TIMESTAMP;
    tal_rtc_time_get(&ts.timestamp);

    tbl_lock_log_info("request remote unlock, photo mode: %d", tysl_app_mgt_data.photo_mode);
    if (tysl_app_mgt_data.photo_mode != PHOTO_MODE_CLOSE) {
        tuya_m2m_status_t ret = tuya_m2m_startup_capture_stream(CAPTURE_EVENT_TYPE_DOORBELL_REMOTE_UNLOCK, CAPTURE_VIDEO, &ts);

        if (TRUE == tuya_m2m_connect_with_cloud_status_get()) {
            tbl_lock_request_remote_unlock_pop_window();
        }

        if (ret == TUYA_M2M_SUCCESS || ret == TUYA_M2M_PROCESSING) {
            tysl_app_mgt_data.request_remote_unlock_stu = TRUE;
        }
    }
}
#endif

OPERATE_RET tbl_lock_doorbell_call_handler(VOID_T)
{
#if (configSUPPORT_DOORBELL_CALL)
    if (tysl_app_mgt_data.req_doorbell_call_stu) {
        tbl_lock_log_info("block repeat doorbell call, wait period=%d(s)", BLOCK_REPEAT_DOORBELL_CALL_PERIOD);
        return OPRT_COM_ERROR;
    }

    interactive_doorbell_pressed(tysl_app_mgt_data.doorbell_sound);

#if (configSUPPORT_REQUEST_BLE_GW_CONNECT && SUPPORT_ADV_BEACON_LINKED_GW_DOORBELL_CALL)
    tbl_lock_hold_ble_gw_doorbell_beacon(30000);
#endif

    tbl_lock_record_push_doorbell_record();

#if (TUYA_M2M_REQUEST_REMOTE_UNLOCK_ENABLE)
    tbl_lock_request_remote_unlock_capture();
#endif

#if (configUSE_M2M_MODULE && (TUYA_M2M_TYPE == TUYA_M2M_WIFI) && (TUYA_M2M_MODULE == M2M_WIFI_MODULE_AC7916))
    if (OPRT_OK == tbl_lock_m2m_local_stream_timer_reset(20000)) {
        tuya_m2m_control_local_stream(TRUE);
    }
#endif

    // start block repeat doorbell call timer, the requested call will be ignored before the set time is up
    if (OPRT_OK == tbl_lock_limit_doorbell_call_timer_reset(BLOCK_REPEAT_DOORBELL_CALL_PERIOD*1000)) {
        tysl_app_mgt_data.req_doorbell_call_stu = TRUE;
    }
    return OPRT_OK;
#else
    tbl_lock_log_info("not support doorbell call, need enable configSUPPORT_DOORBELL_CALL macro");
    return OPRT_NOT_SUPPORTED;
#endif
}

#if (!DEV_ROLE_AS_FITTING)
OPERATE_RET tbl_lock_hold_already_unlock_limit(VOID_T)
{
    tbl_lock_log_info("hold already unlock limit");

#if (LATCH_TYPE_NORMAL)
    tysl_app_mgt_data.lock_stu.bits1.already_unlock = 1;
    tysl_app_mgt_data.lock_stu.bits1.already_locked = 0;
#endif

#if (configEKEYS_SUSPEND_WHEN_ALREADY_UNLOCK && configUSE_FP_MODULE)
    tbl_lock_fp_op_limit_hold();
#endif

#if (configEKEYS_SUSPEND_WHEN_ALREADY_UNLOCK && configUSE_BM_MODULE)
    tbl_lock_bm_op_limit_hold();
#endif

    return OPRT_OK;
}

OPERATE_RET tbl_lock_release_already_unlock_limit(VOID_T)
{
    tbl_lock_log_info("release already unlock limit");

#if (LATCH_TYPE_NORMAL)
    tysl_app_mgt_data.lock_stu.bits1.already_unlock = 0;
    tysl_app_mgt_data.lock_stu.bits1.already_locked = 1;
#endif

#if (configUSE_FP_MODULE)
    tbl_lock_fp_op_limit_release();
#endif

#if (configUSE_BM_MODULE)
    tbl_lock_bm_op_limit_release();
#endif

#if (RESTORE_AUTOMATIC_LOCK_WHEN_CLOSE_LOCK)
    if (tysl_app_mgt_data.autolock_stu == 0) {
        tbl_lock_settings_keep_open_mode(FALSE);
        tbl_lock_dp_object_report(TUYA_DP_SETTING_AUTOLOCK_STU, DT_BOOL, &tysl_app_mgt_data.autolock_stu, 1);
    }
#endif

#if (configSUPPORT_CLOSE_AUTOMATIC_LOCK)
    /* locked interactive */
    interactive_automatic_lock_success();
#endif

    return OPRT_OK;
}
#endif

OPERATE_RET tbl_lock_close_lock_immediately(VOID_T)
{
    if (tysl_app_mgt_data.lock_stu.bits1.already_locked) {
        tbl_lock_report_lock_status(STATE_TYPE_LOCK, FALSE);
        interactive_lock_has_already_closed();

        return OPRT_OK;
    }

#if (LATCH_TYPE_DEADBOLT)
    if (tysl_app_mgt_data.lock_stu.bits1.close_lock_process) {
        tbl_lock_log_info("close_lock_process ing");
        return OPRT_COM_ERROR;
    }
#endif

#if (!DEV_ROLE_AS_FITTING)
#if (!configLOCK_SPLIT_FORM_LOCK)
    tbl_lock_lock_motor_reverse_immediately();
    tysl_app_mgt_data.lock_stu.bits1.close_lock_process = TRUE;
#else
    #if (LATCH_TYPE_DEADBOLT)
    tysl_app_mgt_data.lock_stu.bits1.close_lock_process = TRUE;
    #endif

    #if (SPLIT_CONTROL_VIA_77AA)
    tbl_lock_inboard_motor_control(CLOSE_LOCK_KEEP);
    #elif (SPLIT_CONTROL_VIA_PASSTHROUGH)
    tbl_lock_split_ctrl_motor(CLOSE_LOCK_KEEP);
    #endif
#endif

    #if (!LATCH_TYPE_DEADBOLT)
    tbl_lock_release_already_unlock_limit();
    tbl_lock_report_lock_status(STATE_TYPE_LOCK, FALSE);
    #endif
#endif

#if (configSUPPORT_CLOSE_AUTOMATIC_LOCK)
    interactive_automatic_lock_start();
#endif

    tbl_lock_log_info("close lock immediately");
    return OPRT_OK;
}

BOOL_T tuya_smartlock_operate_doorlock(BOOL_T ignore_battery_level, ENUM_OPEN_LOCK_MODE open_lock_mode, ENUM_OPEN_LOCK_METHOD_TYPE auth_type, UINT16_T ekeys_sn)
{
#if (!DEV_ROLE_AS_FITTING)
    BOOL_T permit = FALSE;

#if (configSUPPORT_BLE_IBEACON)
    BOOL_T ibeacon_unlock_stu = FALSE;
#endif

#if (configUSE_PWD_MODULE)
    tbl_lock_pwd_touch_panel_sleep_immediately();   // touch panel sleep
#endif

    /* vbat measure */
    tbl_lock_vbat_measure_and_upload(0, VBAT_MEASURE_AFTER_UNLOCK_PERIOD, FALSE);

#if (SUPPORT_ADJUST_MOTOR_SPEED_BY_VBAT)
    tbl_lock_adjust_motor_speed(tysl_app_mgt_data_vbat_paras.reliable_percent);
#endif

    if (open_lock_mode == CLOSE_LOCK_KEEP) {
        tbl_lock_release_already_unlock_limit();
    } else {
        /* Already unlock, hold unlock state */
        tbl_lock_hold_already_unlock_limit();
    }

    /* Driving motor open lock */
    if (tysl_app_mgt_data.lock_stu.bits1.motor_locked == 0) {
        if (ignore_battery_level)
            permit = TRUE;
        else if (tysl_app_mgt_data_vbat_paras.lp_remained_tims != 1)
            permit = TRUE;
        else
            permit = TRUE;
    }

    if (permit) {
#if (configSUPORT_SLEEP_MODE)
        dev_lp_mgr_ops.wakeup_handler(FALSE);
#endif

#if (configSUPPORT_BLE_IBEACON)
        if (open_lock_mode == OPEN_LOCK_WITH_CLOSE && auth_type == AUTHENTICATION_TYPE_BLE_NEAR_FIELD) {
            ibeacon_unlock_stu = tbl_lock_ble_ibeacon_openlock_control();
        }
        if (!ibeacon_unlock_stu) {
            tbl_lock_lock_motor_control(open_lock_mode);
        }
#elif (configLOCK_SPLIT_FORM_LOCK)
        #if (LATCH_TYPE_DEADBOLT)
        if (open_lock_mode == CLOSE_LOCK_KEEP) {
            tysl_app_mgt_data.lock_stu.bits1.close_lock_process = TRUE;
        } else {
            tysl_app_mgt_data.lock_stu.bits1.open_lock_process = TRUE;
        }
        #endif

        #if (SPLIT_CONTROL_VIA_77AA)
        tbl_lock_inboard_motor_control(open_lock_mode);
        #elif (SPLIT_CONTROL_VIA_PASSTHROUGH)
        tbl_lock_split_ctrl_motor(open_lock_mode);
        #endif
#else
        tbl_lock_lock_motor_control(open_lock_mode);
#endif

#if (LATCH_TYPE_NORMAL && !configLOCK_SPLIT_FORM_LOCK)
        BOOL_T lock_status = (open_lock_mode == CLOSE_LOCK_KEEP) ? FALSE: TRUE;
        tbl_lock_report_lock_status(STATE_TYPE_LOCK, lock_status);
#endif
    }

     /* vbat lowpower pending */
    tbl_lock_vbat_lowpower_pending();

#if (configSUPPORT_GUARD_MODE)
    tbl_lock_settings_clear_guard_alarm();
#endif

    /* Clear tamper alarm */
    tbl_lock_settings_clear_tamper_alarm();

#if (configUSE_FP_MODULE || configUSE_NFC_MODULE || configUSE_PWD_MODULE || configUSE_BM_MODULE || configUSE_PHONEKEY_MODULE)
    /* Clear other authentication type locking information */
    //clear_other_authentication_type_locking_info(auth_type);
    tbl_lock_ekeys_unified_clear_locking_info();
#endif

    if (permit) {
        interactive_user_auth_success(auth_type, ekeys_sn);
        tbl_lock_log_info("operate doorlock success, mode=%d auth_type=%d sn=%d", open_lock_mode, auth_type, ekeys_sn);
    }

    return permit;
#else
    extern OPERATE_RET tbl_lock_fitting_blec_app_pre_connect_req(VOID_T);
    tbl_lock_fitting_blec_app_pre_connect_req();//这个有快速连接的作用           
    tbl_lock_log_info("tbl_lock_fitting_blec_app_pre_connect_req---------");
    // as fitting logic
#if (configUSE_PWD_MODULE)
    tbl_lock_pwd_touch_panel_sleep_immediately();
#endif

    /* vbat measure */
    tbl_lock_vbat_measure_and_upload(0, VBAT_MEASURE_AFTER_UNLOCK_PERIOD, FALSE);

    /* Already unlock, hold unlock state */
    //tbl_lock_hold_already_unlock_limit();

     /* vbat lowpower pending */
    tbl_lock_vbat_lowpower_pending();

#if (configSUPPORT_GUARD_MODE)
    tbl_lock_settings_clear_guard_alarm();
#endif

    /* Clear tamper alarm */
    tbl_lock_settings_clear_tamper_alarm();

#if (configUSE_FP_MODULE || configUSE_NFC_MODULE || configUSE_PWD_MODULE || configUSE_BM_MODULE || configUSE_PHONEKEY_MODULE)
    /* Clear other authentication type locking infomatoin */
    tbl_lock_ekeys_unified_clear_locking_info();
#endif

    interactive_user_auth_success(auth_type, ekeys_sn);

    // get the slaveid corresponding to the ekey
    INT32_T slave_id;
    if (tbl_lock_ekeys_get_slave_id(ekeys_sn, (UINT16_T *)&slave_id) != OPRT_OK) {
        slave_id = DEFAULT_MATCH_SLAVEID;
    }

    tbl_lock_fitting_blec_app_unlock_policy(slave_id);

    return TRUE;
#endif
}

OPERATE_RET tbl_lock_trigger_enter_binding_network_status(VOID_T)
{
    INT32_T ret = OPRT_OK;
    smartlock_evt_param_t post_evt;

    /* if dev is bonded, used interactive warning; otherwise start ble adv */
    if (tysl_app_mgt_data.lock_stu.bits1.lock_binding_stu) {
#if (!configUSE_BLE_MODULE)
        interactive_already_binding();
        ret = OPRT_COM_ERROR;
#elif (configLOCK_BLE_CONTINUE_ADV_MODE)
        interactive_already_binding();
        ret = OPRT_COM_ERROR;
#else
        post_evt.evt_class = SMARTLOCK_EVT_CLASS_COMMON;
        post_evt.sub_evt = COMMON_SUB_EVT_ON_DEMAND_ADV_START;
        tuya_smartlock_event_send(&post_evt);
#endif
    } else {
        post_evt.evt_class = SMARTLOCK_EVT_CLASS_COMMON;
        post_evt.sub_evt = COMMON_SUB_EVT_BINDING_START;
        tuya_smartlock_event_send(&post_evt);
    }

    return ret;
}

STATIC OPERATE_RET tbl_lock_send_binding_success_event(VOID_T)
{
    smartlock_evt_param_t post_evt;
    post_evt.evt_class = SMARTLOCK_EVT_CLASS_COMMON;
    post_evt.sub_evt = COMMON_SUB_EVT_BINDING_SUCCESS;
    tuya_smartlock_event_send(&post_evt);

    return OPRT_OK;
}

BOOL_T tbl_lock_get_binding_status(VOID_T)
{
    return tysl_app_mgt_data.lock_stu.bits1.lock_binding_stu;
}

OPERATE_RET tbl_lock_trigger_synchronize_time(UINT32_T timestamp_s, INT16_T time_zone)
{
    smartlock_evt_param_t smartlock_event;

    smartlock_event.evt_class = SMARTLOCK_EVT_CLASS_COMMON;
    smartlock_event.sub_evt = COMMON_SUB_EVT_SYNC_TIMESTAMP;
    smartlock_event.sync_ts_msg.timestamp = timestamp_s;
    smartlock_event.sync_ts_msg.timezone = time_zone;
    smartlock_event.sync_ts_msg.set_rtc = TRUE;
    tuya_smartlock_event_send(&smartlock_event);

    return OPRT_OK;
}

BOOL_T tbl_lock_get_factory_status(VOID_T)
{
    return tysl_app_mgt_data.lock_stu.bits1.lock_factory_stu;
}

OPERATE_RET tbl_lock_trigger_enter_local_reset_factory_status(VOID_T)
{
    smartlock_evt_param_t event;
    event.evt_class = SMARTLOCK_EVT_CLASS_COMMON;
    event.sub_evt = COMMON_SUB_EVT_LOCAL_RESET_FACTORY_ENTRY;
    tuya_smartlock_event_send(&event);

    return OPRT_OK;
}

OPERATE_RET tbl_lock_local_reset_factory_admin_auth_err_handler(VOID_T)
{
#if (RESET_FACTORY_AUTH_ADMIN_EKEYS)
    if (++tysl_app_mgt_data.local_reset_factory_retry_errs >= LOCAL_RESET_FACTORY_ADMIN_AUTH_RETRY_ERRS) {
        tysl_app_mgt_data.local_reset_factory_stage = ADMIN_PERMIT_RETRY_ERRS;

#if (configUSE_PWD_MODULE)
        tbl_lock_pwd_touch_panel_sleep_immediately();
#endif
    } else {
        interactive_user_auth_failed();
    }
#endif

    return OPRT_OK;
}

OPERATE_RET tbl_lock_send_local_reset_factory_event(VOID_T)
{
    tysl_app_mgt_data.local_reset_factory_stage = ADMIN_PERMIT_AUTH;

    smartlock_evt_param_t event;
    event.evt_class = SMARTLOCK_EVT_CLASS_COMMON;
    event.sub_evt = COMMON_SUB_EVT_LOCAL_RESET_FACTORY;
    tuya_smartlock_event_send(&event);

    tbl_lock_log_info("send local reset factory event");
    return OPRT_OK;
}

OPERATE_RET tbl_lock_send_reset_factory_failed_event(VOID_T)
{
    tysl_app_mgt_data.local_reset_factory_stage = IDLE;

    smartlock_evt_param_t event;
    event.evt_class = SMARTLOCK_EVT_CLASS_COMMON;
    event.sub_evt = COMMON_SUB_EVT_LOCAL_RESET_FACTORY_FAILED;
    tuya_smartlock_event_send(&event);
    return OPRT_OK;
}

OPERATE_RET tbl_lock_already_unlock_pending_handler(ENUM_OPEN_LOCK_EKEYS_TYPE ekey_type)
{
    BOOL_T with_manual_close_lock_permit = FALSE;

    //!< if autolock closed, pending whether has permission to lock
        // - with permission, do close doorlock logic
        // - without permission, interactive_lock_has_already_opened_extension
    //!< if autolock opened, interactive_lock_has_already_opened
#if (LATCH_TYPE_DEADBOLT)
    if (tysl_app_mgt_data.lock_stu.bits1.open_lock_process) {
        tbl_lock_log_info("open_lock_process ing");
        return OPRT_COM_ERROR;
    }
#endif

    if (tysl_app_mgt_data.lock_stu.bits1.already_unlock) {
        if (ekey_type == OPEN_LOCK_TYPE_PWD) {
            //!< presse the manual lock key, palyback the key press sound.
            interactive_normal_voice_playback(SOUND_KEY_PRESS, 1);

#if (WHEN_CLOSE_AUTOMATIC_LOCK_CAN_MANUAL_CLOSE_LOCK_TYPE_PWD)
            //!< Filter frequenty triggers
            if (tysl_app_mgt_data.lock_stu.bits1.close_lock_process) {
                tbl_lock_log_info("close_lock_process ing");
                return OPRT_COM_ERROR;
            } else if (tysl_app_mgt_data.lock_stu.bits1.open_lock_process) {
                tbl_lock_log_info("open_lock_process ing");
                return OPRT_COM_ERROR;
            }

            /* push local manual locked record */
            tbl_lock_record_push_closelock_record(CLOSE_LOCK_TYPE_MANUAL_LOCK, 0xFF);

            tbl_lock_close_lock_immediately();
            tbl_lock_log_info("already unlock, manual lock");
            tysl_app_mgt_data.lock_stu.bits1.recv_manual_close_lock_dp = TRUE;
            return OPRT_COM_ERROR;
#endif
        }

#if (configSUPPORT_CLOSE_AUTOMATIC_LOCK)
        if (tysl_app_mgt_data.autolock_stu == 0) {
            //!< pending the ekey whether have manual close doorlock permit.
            if (0) {

            }
#if (WHEN_CLOSE_AUTOMATIC_LOCK_CAN_MANUAL_CLOSE_LOCK_TYPE_PWD)
            else if (ekey_type == OPEN_LOCK_TYPE_PWD) {
                with_manual_close_lock_permit = TRUE;
            }
#endif
#if (WHEN_CLOSE_AUTOMATIC_LOCK_CAN_MANUAL_CLOSE_LOCK_TYPE_NFC)
            else if (ekey_type == OPEN_LOCK_TYPE_NFC) {
                with_manual_close_lock_permit = TRUE;
            }
#endif
#if (WHEN_CLOSE_AUTOMATIC_LOCK_CAN_MANUAL_CLOSE_LOCK_TYPE_FP)
            else if (ekey_type == OPEN_LOCK_TYPE_FP) {
                with_manual_close_lock_permit = TRUE;
            }
#endif
#if (WHEN_CLOSE_AUTOMATIC_LOCK_CAN_MANUAL_CLOSE_LOCK_TYPE_BM)
            else if (ekey_type == OPEN_LOCK_TYPE_FACE || \
                ekey_type == OPEN_LOCK_TYPE_PALM_VEIN || \
                ekey_type == OPEN_LOCK_TYPE_FINGER_VEIN || \
                ekey_type == OPEN_LOCK_TYPE_IRIS) {
                with_manual_close_lock_permit = TRUE;
            }
#endif

            if (!with_manual_close_lock_permit) {
                tbl_lock_log_info("without manual close lock permit");
                interactive_lock_has_already_opened_extension(FALSE);

                return OPRT_COM_ERROR;
            }

            //!< Filter frequenty triggers
#if (LATCH_TYPE_DEADBOLT)
            if (tysl_app_mgt_data.lock_stu.bits1.close_lock_process) {
                tbl_lock_log_info("close_lock_process ing");
                return OPRT_COM_ERROR;
            }
#endif
            /* push local manual locked record */
            tbl_lock_record_push_closelock_record(CLOSE_LOCK_TYPE_MANUAL_LOCK, 0xFF);

            tbl_lock_close_lock_immediately();
            tbl_lock_log_info("already unlock, manual lock");
            tysl_app_mgt_data.lock_stu.bits1.recv_manual_close_lock_dp = TRUE;

            return OPRT_COM_ERROR;
        }
#endif

#if (configEKEYS_SUSPEND_WHEN_ALREADY_UNLOCK)
        //!< autolock is enable
        interactive_lock_has_already_opened();
        tbl_lock_log_info("already unlock, need't unlock, wait autolock");
        return OPRT_COM_ERROR;
#endif
    }

    return OPRT_OK;
}

OPERATE_RET tbl_lock_factory_stu_auth_unlock_handler(VOID_T)
{
#if (FACTORY_MODE_LIMIT_ALL_EKEYS_UNUSABLE)
    tbl_lock_log_info("factory stu, limit all ekeys auth to unlock");
    interactive_factory_mode_limit_ekeys_unusable();
    return OPRT_OK;
#endif

    tbl_lock_log_info("factory stu auth unlock");

#if (configUSE_PWD_MODULE && configSUPPORT_DIGITAL_MENU)
    if (tysl_app_mgt_data.local_setting_stu.stage != LOCAL_SETTING_STAGE_IDLE) {
        interactive_local_lock_setting_start();
        return OPRT_OK;
    }
#endif

    if (FALSE == tbl_lock_repeat_unlock_permission_pending())
        return OPRT_OK;

#if (configSUPPORT_CLOSE_AUTOMATIC_LOCK)
    if (tysl_app_mgt_data.lock_stu.bits1.already_unlock && tysl_app_mgt_data.autolock_stu == 0) {
        tbl_lock_close_lock_immediately();
        return OPRT_OK;
    }
#endif

    tuya_smartlock_operate_doorlock(TRUE, OPEN_LOCK_WITH_CLOSE, AUTHENTICATION_TYPE_FACTORY, 0xFFFF);
    return OPRT_OK;
}

#if (CLEAR_LOCAL_DATA_AFTER_BINDING || (configUSE_M2M_MODULE && TUYA_M2M_SUPPORT_MATTER))
STATIC VOID_T tbl_lock_clear_local_user_data(VOID_T)
{
    tbl_lock_storage_clear_local_user_data();

#if (configUSE_FP_MODULE)
    /* delete all fp */
    bm_cmd_info_t fp_cmd_info;
    fp_cmd_info.cmd_type = FP_ERASE_ALL;
    tbl_lock_fp_app_cmd_handler(&fp_cmd_info);
#endif

#if (configUSE_BM_MODULE)
    /* delete all bm */
    bm_cmd_info_t bm_cmd_info = {0};
    bm_cmd_info.cmd_type = BM_ERASE_ALL;
    tbl_lock_bm_app_cmd_handler(&bm_cmd_info);
#endif
}
#endif

STATIC VOID_T tbl_lock_reset_factory_handler(BOOL_T clr_tuya_ble_sdk_data)
{
    if (clr_tuya_ble_sdk_data) {
#if (configUSE_BLE_MODULE)
        tuya_ble_device_factory_reset();
#endif
#if (configUSE_M2M_MODULE)
        tuya_m2m_device_factory_reset();
#endif
    }

    tbl_lock_storage_restore_factory_settings();

#if (configUSE_FP_MODULE)
    /* delete all fp */
    bm_cmd_info_t fp_cmd_info = {0};
    fp_cmd_info.cmd_type = FP_ERASE_ALL;
    tbl_lock_fp_app_cmd_handler(&fp_cmd_info);
#endif

#if (configUSE_BM_MODULE)
    /* delete all bm */
    bm_cmd_info_t bm_cmd_info = {0};
    bm_cmd_info.cmd_type = BM_ERASE_ALL;
    tbl_lock_bm_app_cmd_handler(&bm_cmd_info);
#endif
}

OPERATE_RET tbl_lock_del_factory_password(VOID_T)
{
    UINT16_T ekeys_sn = 0;
    ekeys_store_t ram_ekeys_data;

    tbl_lock_storage_read_ekey_data(SIZEOF(ekeys_store_t)*(ekeys_sn), (UINT8_T *)(&ram_ekeys_data), SIZEOF(ekeys_store_t));
    if (ram_ekeys_data.info.bits1.pwd_stu == EKEYS_STATE_EMPTY) {
        return OPRT_OK;
    }

    memset((UINT8_T *)(&ram_ekeys_data), 0x00, SIZEOF(ekeys_store_t));

    /* free pwdsn bitmap */
    tysl_app_mgt_data.pwdsn_bitmap[ekeys_sn/32] &= ~(1 << (ekeys_sn%32));
    tbl_lock_storage_write_cfg_info(CFG_INFO_PWDSN_BITMAP_ADDR, (UINT8_T *)&(tysl_app_mgt_data.pwdsn_bitmap), PWDSN_BITMAP_SIZE);

    tbl_lock_storage_write_ekey_data(SIZEOF(ekeys_store_t)*ekeys_sn, (UINT8_T *)(&ram_ekeys_data), SIZEOF(ekeys_store_t));
    return OPRT_OK;
}

OPERATE_RET tbl_lock_common_init(VOID_T)
{
#if (!DEV_ROLE_AS_FITTING && !configLOCK_SPLIT_FORM_LOCK)
    tbl_lock_operate_lock_create_related_timer();
#endif
    return OPRT_OK;
}

STATIC VOID_T tbl_lock_common_connect_stu_update_event_handler(connect_msg_t connect_msg)
{
    smartlock_evt_param_t post_evt;
    BOOL_T invalid_link_state = FALSE;
    UINT8_T connect_msg_target = connect_msg.target;
    UINT8_T connect_msg_stu = connect_msg.stu;

#if (configUSE_BLE_MODULE)
    if (connect_msg_target == BLE_CHANNEL && connect_msg_stu == LINK_CONNECT) {
#if (TUYA_BLE_MAX_CONNECTIONS > 1)
        tuya_ble_connect_status_t ble_connect_stu = tuya_ble_multi_link_connect_status_get(connect_msg.conn_idx);
#else
        tuya_ble_connect_status_t ble_connect_stu = tuya_ble_connect_status_get();
#endif

        tbl_lock_log_info("ble connect, target: %s, stu: %d", (connect_msg_target == 1)? "ble": "m2m", connect_msg_stu);
        if (ble_connect_stu == BONDING_CONN) {
            if (!tysl_app_mgt_data.lock_stu.bits1.lock_binding_stu) {
                tbl_lock_log_info("dev binding success, register by ble");
                /* binding success */
                tbl_lock_send_binding_success_event();
            } else {
                interactive_ble_connect();
#if (configLOCK_BLE_CONTINUE_ADV_MODE == 0)
                tbl_lock_specific_adv_timeout_timer_stop();
#endif
            }
#if (TUYA_BLE_MAX_CONNECTIONS > 1)
            tuya_ble_connect_source_type_t peer_type = tuya_ble_multi_link_connect_source_type_get(connect_msg.conn_idx);
            tbl_lock_log_info("peer_type = %d(1-app 2-gw 3-applet 4-lock fitting 5-ios app), conn_idx: %d", peer_type, connect_msg.conn_idx);

            if (FALSE == tuya_ble_multi_link_is_able_up_cloud(peer_type)) {
                invalid_link_state = TRUE;
            }
#else
            tuya_ble_connect_source_type_t peer_type = tuya_ble_connect_source_type_get();
            tbl_lock_log_info("peer_type = %d(1-app 2-gw 3-applet 4-lock fitting 5-ios app)", peer_type);
            if (peer_type == LOCK_FITTING) {
                invalid_link_state = TRUE;
            }
#endif

#if (configSUPPORT_REQUEST_BLE_GW_CONNECT)
#if (configUSE_M2M_MODULE)
            if (peer_type == GATEWAY) {
                tbl_lock_release_requst_ble_gw_connect_limit();
            }
#endif
            tbl_lock_release_ble_gw_conn_request();
#endif

#if (configPDL_SIMULATOR_ENABLE)
            tfm_lock_simulator_sync_ble_connect_state(TRUE);
#endif
        } else {
            invalid_link_state = TRUE;
        }
    } else if (connect_msg_target == BLE_CHANNEL && connect_msg_stu == LOST_CONNECT) {
#if (TUYA_BLE_MAX_CONNECTIONS > 1)
            tuya_ble_connect_source_type_t peer_type = tuya_ble_multi_link_connect_source_type_get(connect_msg.conn_idx);
            tbl_lock_log_info("peer_type = %d(1-app 2-gw 3-applet 4-lock fitting 5-ios app), disconn_idx: %d", peer_type, connect_msg.conn_idx);

            if (FALSE == tuya_ble_multi_link_is_able_up_cloud(peer_type)) {
                invalid_link_state = TRUE;
            }
#else
            tuya_ble_connect_source_type_t peer_type = tuya_ble_connect_source_type_get();
            tbl_lock_log_info("peer_type = %d(1-app 2-gw 3-applet 4-lock fitting 5-ios app)", peer_type);
            if (peer_type == LOCK_FITTING) {
                invalid_link_state = TRUE;
            }
#endif

#if (configUSE_FP_MODULE)
        tbl_lock_fp_enroll_broken();
#endif

#if (configUSE_NFC_MODULE)
        tbl_lock_nfc_binding_broken();
#endif

#if (TUYA_BLE_FILE_ENABLE)
        tbl_lock_voice_file_disconnect_handler();
#endif

#if (configPDL_SIMULATOR_ENABLE)
        tfm_lock_simulator_sync_ble_connect_state(FALSE);
#endif
    }
#endif // configUSE_BLE_MODULE

#if (configUSE_M2M_MODULE)
    if (connect_msg_target == M2M_CHANNEL && connect_msg_stu == LINK_CONNECT) {
        if (!tysl_app_mgt_data.lock_stu.bits1.lock_binding_stu) {
#if (configUSE_BLE_MODULE && TUYA_M2M_SUPPORT_MATTER)
            tbl_lock_log_info("ble needs to be paired network first before matter can be activated.");
            return;
#else
            // if (!tysl_app_mgt_data.lock_stu.bits1.binding_start) {
            //     tbl_lock_log_info("dev binding success, register by m2mm, but is not binding state");
            //     return;
            // }

            /* binding success through m2m channel */
            tbl_lock_log_info("dev binding success, register by m2m");
            tbl_lock_send_binding_success_event();
#endif
        } else {
            interactive_m2m_connect();

#if (TUYA_BLE_FEATURE_EXT_MODULE_ENABLE && TUYA_M2M_REQUEST_REMOTE_UNLOCK_ENABLE)
            tbl_lock_report_remote_viewing_status(TY_START_VIEW, TY_VIEW_STU_CONN_CLOUD);
#endif
#if (TUYA_M2M_REQUEST_REMOTE_UNLOCK_ENABLE)
            if (tysl_app_mgt_data.request_remote_unlock_stu) {
                tbl_lock_request_remote_unlock_pop_window();
            }
#endif
        }

#if (TUYA_M2M_REQUEST_REMOTE_UNLOCK_ENABLE)
        tysl_app_mgt_data.m2m_already_connect_cloud = TRUE;
#endif

        /* sync dev dps statues */
#if (M2M_BLE_MODULE)
        __NOP();
#else
        tbl_lock_sync_dps_status_handler(M2M_CHANNEL, 0, NULL);
#endif
    } else if (connect_msg_target == M2M_CHANNEL && connect_msg_stu == LOST_CONNECT) {
#if (TUYA_M2M_REQUEST_REMOTE_UNLOCK_ENABLE)
        if (tysl_app_mgt_data.m2m_already_connect_cloud && tysl_app_mgt_data.request_remote_unlock_stu) {
            tbl_lock_stop_request_remote_unlock();
        }
        tysl_app_mgt_data.m2m_already_connect_cloud = FALSE;
#endif

        //!< currently matter unsupport to online add ekeys.
#if ((TUYA_M2M_LOW_POWER_DEV && !TUYA_M2M_SUPPORT_MATTER) || M2M_BLE_MODULE)
#if (configUSE_FP_MODULE)
        tbl_lock_fp_enroll_broken();
#endif

#if (configUSE_NFC_MODULE)
        tbl_lock_nfc_binding_broken();
#endif
#endif
    }
#endif // configUSE_M2M_MODULE

    /* Notify record mgr, conn state is update */
    if (!invalid_link_state) {
        post_evt.evt_class = SMARTLOCK_EVT_CLASS_RECORD;
        post_evt.sub_evt = RECORD_SUB_EVT_CONNECT_STU;
        post_evt.connect_msg.target = connect_msg_target;
        post_evt.connect_msg.stu = connect_msg_stu;
        tuya_smartlock_event_send(&post_evt);
    }
}

VOID_T tbl_lock_common_event_handler(smartlock_evt_param_t *event)
{
    smartlock_evt_param_t *common_evt = (smartlock_evt_param_t *)(event);
    UINT8_T stu;
    UINT32_T binding_timeout_period, reboot_period;

#if (configUSE_BLE_MODULE)
    TAL_BLE_ADV_PARAMS_T adv_param = {
        .adv_interval_min = TUYA_BLE_APP_FAST_ADV_INTERVAL*8/5,
        .adv_interval_max = TUYA_BLE_APP_FAST_ADV_INTERVAL*8/5,
        .adv_type = TAL_BLE_ADV_TYPE_CS_UNDIR,
    };
#endif

    switch (common_evt->sub_evt) {
        case COMMON_SUB_EVT_CONNECT_STU:
            tbl_lock_log_info("dev connect stu, target->[%d] stu->[%d]", common_evt->connect_msg.target, common_evt->connect_msg.stu);

            tbl_lock_common_connect_stu_update_event_handler(common_evt->connect_msg);
            break;

        case COMMON_SUB_EVT_DOOR_LOCK_STATUS_REPORT: {
            tbl_lock_dp_object_report(fixed_lock_state_with_dp_mapping_table[common_evt->door_lock_msg.type].dp_id, \
                                    fixed_lock_state_with_dp_mapping_table[common_evt->door_lock_msg.type].dp_tp, \
                                    (UINT8_T *)&common_evt->door_lock_msg.state, \
                                    fixed_lock_state_with_dp_mapping_table[common_evt->door_lock_msg.type].dp_len);
        }
        break;

        case COMMON_SUB_EVT_STORAGE_AUTH_REOCRD:
#if (STORAGE_AUTH_RECORD_POLICY == WAIT_OPERATE_DOORLOCK_FINISH)
            tbl_lock_log_info("storage record");
            tbl_lock_record_push_auth_record(tysl_app_mgt_data.storage_auth_reocrd_info.auth_userid, \
                                tysl_app_mgt_data.storage_auth_reocrd_info.auth_type, \
                                tysl_app_mgt_data.storage_auth_reocrd_info.assist_data);
            tysl_app_mgt_data.storage_auth_reocrd_info.storage_stu = FALSE;
#endif
            break;

        case COMMON_SUB_EVT_SYNC_TIMESTAMP: {
            UINT32_T diff;
            UINT32_T cur_store_timestmap = tysl_app_mgt_data.timestamp;

            diff = ABS_DIFF(common_evt->sync_ts_msg.timestamp, cur_store_timestmap);

            tysl_app_mgt_data.timestamp = common_evt->sync_ts_msg.timestamp;
            /* judge timezone & timestamp diff >= 6hours */
            if ((tysl_app_mgt_data.timezone != common_evt->sync_ts_msg.timezone) || (diff >= 21600)) {
                tysl_app_mgt_data.timezone = common_evt->sync_ts_msg.timezone;

                tbl_lock_log_info("storage timestamp & timezone [%d %d]", tysl_app_mgt_data.timestamp, tysl_app_mgt_data.timezone);
                tbl_lock_storage_write_cfg_info(CFG_INFO_TIMESTAMP_ADDR, (UINT8_T *)&(tysl_app_mgt_data.timestamp), 8);
            }

            // dst changed
            if ((tysl_app_mgt_data.is_dst_vaild != common_evt->sync_ts_msg.is_dst_vaild) || \
                (tysl_app_mgt_data.dst_start_timestamp != common_evt->sync_ts_msg.dst_start_timestamp) || \
                (tysl_app_mgt_data.dst_end_timestamp != common_evt->sync_ts_msg.dst_end_timestamp)) {
                tysl_app_mgt_data.is_dst_vaild = common_evt->sync_ts_msg.is_dst_vaild;
                if (tysl_app_mgt_data.is_dst_vaild) {
                    tysl_app_mgt_data.dst_start_timestamp = common_evt->sync_ts_msg.dst_start_timestamp;
                    tysl_app_mgt_data.dst_end_timestamp = common_evt->sync_ts_msg.dst_end_timestamp;
                } else {
                    tysl_app_mgt_data.dst_start_timestamp = 0;
                    tysl_app_mgt_data.dst_end_timestamp = 0;
                }

                tbl_lock_log_info("storage dst [%d, %d~%d]", tysl_app_mgt_data.is_dst_vaild, tysl_app_mgt_data.dst_start_timestamp, tysl_app_mgt_data.dst_end_timestamp);
                tbl_lock_storage_write_cfg_info(CFG_INFO_DST_TIMESTAMP_ADDR, (UINT8_T *)&(tysl_app_mgt_data.dst_start_timestamp), 8);
            }

            if (common_evt->sync_ts_msg.set_rtc) {
                tbl_lock_log_info("update rtc");
                tal_rtc_time_set(tysl_app_mgt_data.timestamp);
                tal_utc_set_time_zone(tysl_app_mgt_data.timezone);
            }

#if (SUPPORT_VBAT_REPLACE_RECORD_REPORT)
            UINT8_T reliable_battery = tysl_app_mgt_data_vbat_paras.reliable_percent;
            UINT8_T store_battery;

            tbl_lock_storage_read_cfg_info(CFG_INFO_BATTERY_PERCENT_ADDR, &store_battery, 1);
            if (ABS_DIFF(reliable_battery, store_battery) >= 5) {
                tbl_lock_storage_write_cfg_info(CFG_INFO_BATTERY_PERCENT_ADDR, (UINT8_T *)&reliable_battery, 1);
            }
#endif

#if (configUSE_FP_MODULE || configUSE_NFC_MODULE || configUSE_PWD_MODULE || configUSE_BM_MODULE || configUSE_PHONEKEY_MODULE)
            /* Traverse open lock type list, delete expired password */
            tbl_lock_traverse_expire_unused_ekeys_then_delete(tysl_app_mgt_data.timestamp);
#endif
        } break;

        case COMMON_SUB_EVT_LOCAL_RESET_FACTORY_ENTRY:
            /* entry local reset factory */
#if (RESET_FACTORY_AUTH_ADMIN_EKEYS == 0)
            tbl_lock_send_local_reset_factory_event();
#else
            if (tysl_app_mgt_data.local_reset_factory_stage == IDLE) {
                tysl_app_mgt_data.local_reset_factory_stage = KEY_LONG_PRESSED;
                tysl_app_mgt_data.local_reset_factory_retry_errs = 0;

#if (configUSE_PWD_MODULE && RESET_FACTORY_AUTH_ADMIN_TYPE_PWD)
                tbl_lock_pwd_touch_panel_wakeup_immediately(LOCAL_RESET_FACTORY_TIMEOUT_PERIOD);
#endif

                tysl_app_mgt_data.lock_stu.bits1.pwd_unusable = FALSE;
                tysl_app_mgt_data.lock_stu.bits1.phonekey_unusable     = TRUE;

                /* others open lock type unusable */
                #if (RESET_FACTORY_AUTH_ADMIN_TYPE_FP == 0)
                tysl_app_mgt_data.lock_stu.bits1.fp_unusable  = TRUE;
                #endif
                #if (RESET_FACTORY_AUTH_ADMIN_TYPE_PWD == 0)
                tysl_app_mgt_data.lock_stu.bits1.pwd_unusable = TRUE;
                #endif
                #if (RESET_FACTORY_AUTH_ADMIN_TYPE_NFC == 0)
                tysl_app_mgt_data.lock_stu.bits1.nfc_unusable = TRUE;
                #endif
                #if (RESET_FACTORY_AUTH_ADMIN_TYPE_BM == 0)
                tysl_app_mgt_data.lock_stu.bits1.face_unusable = TRUE;
                tysl_app_mgt_data.lock_stu.bits1.palm_vein_unusable = TRUE;
                tysl_app_mgt_data.lock_stu.bits1.finger_vein_unusable = TRUE;
                tysl_app_mgt_data.lock_stu.bits1.iris_unusable = TRUE;
                #endif

                tbl_lock_log_info("local reset factory entry, need admin auth");
            }
#endif
            break;

        case COMMON_SUB_EVT_LOCAL_RESET_FACTORY_FAILED:
            tysl_app_mgt_data.local_reset_factory_stage = IDLE;
            tysl_app_mgt_data.local_reset_factory_retry_errs = 0;

            /* others open lock type usable */
            tysl_app_mgt_data.lock_stu.bits1.ekeys_unusable = FALSE;
            tysl_app_mgt_data.lock_stu.bits1.phonekey_unusable = FALSE;
            interactive_reset_factory_failed();
            tbl_lock_log_info("local reset factory failed");
            break;

        case COMMON_SUB_EVT_LOCAL_RESET_FACTORY:
#if (configUSE_BLE_MODULE)
            tuya_ble_device_factory_reset();
#endif

#if (configUSE_M2M_MODULE)
            tuya_m2m_device_factory_reset();
#endif
            common_evt->reset_factory_msg.channel = OTHERS_CHANNEL;
        case COMMON_SUB_EVT_RESET_FACTORY:
#if (TUYA_BLE_FEATURE_EXT_MODULE_ENABLE)
            if (common_evt->reset_factory_msg.channel == BLE_CHANNEL) {
                tuya_m2m_device_factory_reset();
            } else if (common_evt->reset_factory_msg.channel == M2M_CHANNEL) {
                tuya_ble_device_factory_reset();
            }
#endif
#if (configUSE_BLE_MODULE)
            tbl_lock_ble_advertising_stop();
#endif
            tbl_lock_log_info("lock reset factory setting...");
            reboot_period = 2000;

            tbl_lock_reset_factory_handler(FALSE);

#if (configUSE_M2M_MODULE)
            reboot_period += 1000;
            tuya_m2m_device_clear_all_sys_settings_data();
#endif
#if (configUSE_FP_MODULE & configUSE_FACE_MODULE)
            reboot_period += 2000;
#endif

#if (configLOCK_SPLIT_FORM_LOCK)
            tbl_lock_split_ctrl_sync_dev_binding_state(FALSE);
#elif (SPLIT_CONTROL_VIA_PASSTHROUGH && SPLIT_CTRL_ROLE_AS_COPROCESSOR)
            reboot_period = 1000;
#endif

            interactive_reset_factory_success();
            tysl_app_mgt_data.lock_stu.bits1.reset_factory_wait_reboot = TRUE;
            tbl_lock_log_info("waiting system reboot[%d]", reboot_period);
            tbl_lock_system_reboot_timer_reset(reboot_period);
            break;

        case COMMON_SUB_EVT_REBOOT:
            tbl_lock_log_info("reboot!!!");
            tal_system_reset();
            break;

        case COMMON_SUB_EVT_COMBINE_AUTH_TIMEOUT:
#if (configCOMBINE_AUTH_ENABLE)
            tbl_lock_combine_auth_clear_mark_stu();
            interactive_turn_off_combine_auth_led();

            tbl_lock_log_info("combine auth timeout");
#endif
            break;

#if (configSUPPORT_REQUEST_BLE_GW_CONNECT)
        case COMMON_SUB_EVT_REQUEST_BLE_GW_CONN_TIMEOUT:
            if (tysl_app_mgt_data.specific_adv_timer_stu == 0) {
                tbl_lock_release_ble_gw_conn_request();
#if (TUYA_BLE_FEATURE_EXT_MODULE_ENABLE)
                tbl_lock_log_info("request connect gw timeout, request wifi connect");
                tuya_m2m_hold_conn_request(TUYA_M2M_CONNECT_TIMEOUT_PERIOD);
#endif
            }
            break;
#endif

#if (SUPPORT_ADV_BEACON_LINKED_GW_DOORBELL_CALL)
        case COMMON_SUB_EVT_DOORBELL_BEACON_TIMEOUT:
            if (tysl_app_mgt_data.specific_adv_timer_stu == 0) {
                tbl_lock_release_ble_gw_doorbell_beacon();
            }
            break;
#endif

#if (configUSE_PHONEKEY_MODULE)
        case COMMON_SUB_EVT_PHONEKEY_BEACON_TIMEOUT:
            if (tysl_app_mgt_data.specific_adv_timer_stu == 0) {
                tbl_lock_ble_advertising_pending_start(ADV_RELEASE_PHONEKEY_BEACON, 0);
            }
            break;
#endif

        case COMMON_SUB_EVT_BINDING_START:
            if (tysl_app_mgt_data.lock_stu.bits1.lock_binding_stu) {
                return;
            }

            binding_timeout_period = TUYA_APP_BINDING_TIMEOUT_PERIOD;

            if (!tysl_app_mgt_data.lock_stu.bits1.binding_start) {
                tysl_app_mgt_data.lock_stu.bits1.binding_start = TRUE;
#if (M2M_BLE_MODULE)
                tuya_m2m_ble_onoff_adv(TRUE);
                tuya_m2m_ble_onoff_lp(FALSE);
#endif

#if (configUSE_BLE_MODULE)
                /* Start ble adv, setting binding timeout, only in factory mode will trigerr */
                tbl_lock_ble_advertising_pending_start(ADV_BINDING_START, binding_timeout_period);
                tbl_lock_log_info("into pair network, adv inv: %d, bind_timeout=%d", adv_param.adv_interval_min, binding_timeout_period);
#elif (configUSE_M2M_MODULE)
                #if (TUYA_M2M_SUPPORT_MATTER)
                binding_timeout_period = TUYA_M2M_MATTER_BINDING_TIMEOUT_PERIOD;
                #endif

                /* setting binding timeout, only in factory mode will trigerr */
                tuya_m2m_into_pair_network_mode(PNM_FIX, binding_timeout_period);
                tbl_lock_log_info("into pair network: %d [0:ez 1:ap 2:both 3:fix], bind_timeout=%d", PNM_FIX, binding_timeout_period);
#endif
            }

            tbl_lock_specific_adv_timeout_timer_reset(binding_timeout_period);  //m2m binding share the timer
            interactive_binding_start(binding_timeout_period);
#if (configSUPORT_SLEEP_MODE)
            dev_lp_mgr_ops.set_sleep_enable(FALSE);
#endif
            tysl_app_mgt_data.lock_stu.bits1.nfc_unusable = TRUE;
            tysl_app_mgt_data.lock_stu.bits1.fp_unusable = TRUE;
            //tysl_app_mgt_data.lock_stu.bits1.pwd_unusable = TRUE;

#if (PAIR_NETWORK_LIMIT_ALL_EKEYS_UNUSABLE)
            tbl_lock_unified_limit_ekeys_unusable_stu();
#endif
            break;

        case COMMON_SUB_EVT_BINDING_SUCCESS:
            tbl_lock_log_info("COMMON_SUB_EVT_BINDING_SUCCESS");
            tysl_app_mgt_data.lock_stu.bits1.binding_start = FALSE;

            tbl_lock_specific_adv_timeout_timer_stop();
#if (configSUPORT_SLEEP_MODE)
            dev_lp_mgr_ops.set_sleep_enable(TRUE);
#endif
#if (M2M_BLE_MODULE)
            tuya_m2m_ble_onoff_lp(TRUE);
#endif
            /* modify dev factory stu & binding stu*/
            tbl_lock_settings_exit_factory_mode();

            tysl_app_mgt_data.lock_stu.bits1.lock_binding_stu = TRUE;
            stu = tysl_app_mgt_data.lock_stu.bits1.lock_binding_stu;
            tbl_lock_storage_write_cfg_info(CFG_INFO_LOCK_BINDING_STU_ADDR, &stu, 1);

            /* clear local user data */
#if (CLEAR_LOCAL_DATA_AFTER_BINDING)
            tbl_lock_clear_local_user_data();
#endif

#if (configSUPPORT_DIGITAL_MENU)
            tbs_menu_exit_menu(FALSE);
#endif
            interactive_binding_success();

            tbl_lock_unified_release_ekeys_unusable_stu();

#if (configLOCK_SPLIT_FORM_LOCK)
            tbl_lock_split_ctrl_sync_dev_binding_state(TRUE);

            split_ctrl_self_calibrate_cmd_t cmd = {
                .state = 1,
                .motor_direct = 0,
                .rotate_duration = 4000,
            };
            tbl_lock_split_ctrl_send_self_calibrate_event(&cmd);
#endif

#if (configUSE_BLE_MODULE && TUYA_M2M_SUPPORT_MATTER)
            // ble binding success, auto control matter module into pair network state.
            if (!tysl_app_mgt_data.request_matter_pair_nwk_stu) {
                app_lock_log_info("matter over thread, auto into pair network mode");
                tuya_m2m_into_pair_network_mode(PNM_FIX, TUYA_M2M_MATTER_BINDING_TIMEOUT_PERIOD);
                tysl_app_mgt_data.request_matter_pair_nwk_stu = TRUE;
                tysl_app_mgt_data.is_manual_ctrl_matter_pair_nwk = FALSE;
            }
#endif
            break;

        case COMMON_SUB_EVT_BINDING_FAILED:
            tbl_lock_log_info("binding timeout");

#if (M2M_BLE_MODULE)
            tuya_m2m_ble_onoff_adv(FALSE);
            tuya_m2m_ble_onoff_lp(TRUE);
#endif

#if (configUSE_BLE_MODULE)
            tbl_lock_ble_advertising_stop();
#endif

#if (configSUPPORT_DIGITAL_MENU)
            tbs_menu_exit_menu(FALSE);
#endif
#if (configSUPORT_SLEEP_MODE)
            dev_lp_mgr_ops.set_sleep_enable(TRUE);
#endif
            tbl_lock_specific_adv_timeout_timer_stop();
            tysl_app_mgt_data.lock_stu.bits1.binding_start = FALSE;
            interactive_binding_failed();

            tbl_lock_unified_release_ekeys_unusable_stu();
            break;

        case COMMON_SUB_EVT_BINDING_STOP:
            tbl_lock_log_info("binding stop");
            tysl_app_mgt_data.lock_stu.bits1.binding_start = FALSE;

#if (configUSE_BLE_MODULE)
            tbl_lock_ble_advertising_stop();
#endif
#if (M2M_BLE_MODULE)
            tuya_m2m_ble_onoff_lp(TRUE);
#endif
#if (configSUPORT_SLEEP_MODE)
            dev_lp_mgr_ops.set_sleep_enable(TRUE);
#endif
            tbl_lock_specific_adv_timeout_timer_stop();
            tbl_lock_unified_release_ekeys_unusable_stu();
            interactive_binding_stoped();
            break;

#if (configUSE_BLE_MODULE)
#if (!configLOCK_BLE_CONTINUE_ADV_MODE)
        case COMMON_SUB_EVT_ON_DEMAND_ADV_START: {
            tuya_ble_connect_status_t ble_connect_stu = tuya_ble_connect_status_get();
            if (ble_connect_stu == BONDING_CONN) {
                return;
            }

            tbl_lock_ble_advertising_pending_start(ADV_ON_DEMAND, TUYA_BLE_APP_ON_DEMAND_ADV_PERIOD);
        } break;
#endif
        case COMMON_SUB_EVT_ON_DEMAND_ADV_STOP:
            tbl_lock_log_info("on demand adv stop");
            tbl_lock_ble_advertising_pending_start(ADV_ON_DEMAND_TIMEOUT, TUYA_BLE_APP_CONTINUES_ADV_PERIOD);
            break;
#endif

#if (configUSE_M2M_MODULE && (TUYA_M2M_TYPE == TUYA_M2M_WIFI) && (TUYA_M2M_MODULE == M2M_WIFI_MODULE_AC7916))
        case COMMON_SUB_EVT_FINISH_LOCAL_STRAM:
            if (tuya_m2m_get_local_stream() != FALSE) {
                tuya_m2m_control_local_stream(FALSE);
            }
            tbl_lock_m2m_local_stream_timer_release();
            break;
#endif

        case COMMON_SUB_EVT_RELEASE_DOORBELL_CALL:
            tbl_lock_limit_doorbell_call_timer_release();
            tysl_app_mgt_data.req_doorbell_call_stu = FALSE;
            break;

#if (configUSE_M2M_MODULE && TUYA_M2M_SUPPORT_MATTER)
        case COMMON_SUB_EVT_REMOVE_TUYA_FABRIC: {
            tbl_lock_diagnostic_logs_info("remove tuya fabric");

            tbl_lock_clear_local_user_data();
            tbl_lock_common_clear_add_ekeys_filter_sn();

            tbl_lock_log_info("remove tuya fabric, clear local data done.");
        } break;
#endif

        default:
            break;
    }
}

