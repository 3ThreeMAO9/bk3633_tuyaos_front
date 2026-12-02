/**
 * @file tdd_nfc_comm.c
 * @brief This is tdd_nfc_comm file
 * @version 1.0
 * @date 2021-09-10
 *
 * @copyright Copyright 2021-2023 Tuya Inc. All Rights Reserved.
 *
 */

#include "tdd_nfc_comm.h"
#include "tdd_nfc_logic.h"
#include "tal_sw_timer.h"
#include "tal_ble_hmac.h"
#include "tal_log.h"
#include "tuya_ble_api.h"

/***********************************************************************
 ********************* constant ( macro and enum ) *********************
 **********************************************************************/

                
/***********************************************************************
 ********************* struct ******************************************
 **********************************************************************/


/***********************************************************************
 ********************* variable ****************************************
 **********************************************************************/
STATIC ENUM_NFC_WMODE nfc_work_mode_stu = NFC_WORK_MODE_MATCH;
STATIC UINT8_T sg_nfc_exist_stu = 0;
STATIC UINT8_T sg_nfc_lpcd_stu = 0;

nfc_send_msg_to_app nfc_send_msg_to_app_cb = NULL;

STATIC TIMER_ID nfc_timer_handle_delay_reinit = NULL;
STATIC VOID_T nfc_drv_timer_callback_delay_reinit(TIMER_ID timer_id, VOID_T *arg);

#if (NFC_DETECTION_MODE_COMPOSITE || NFC_DETECTION_MODE_PERIOD_SCAN)
STATIC TIMER_ID nfc_timer_handle_scan_card = NULL;
STATIC VOID_T nfc_drv_timer_callback_scan_card(TIMER_ID timer_id, VOID_T *arg);
#endif

/***********************************************************************
 ********************* function ****************************************
 **********************************************************************/
//port
extern OPERATE_RET tdd_nfc_drv_init(VOID_T);
extern OPERATE_RET tdd_nfc_iic_init(VOID_T);
extern OPERATE_RET tdd_nfc_iic_deinit(VOID_T);
extern OPERATE_RET tdd_nfc_set_npd_pin(UINT8_T state);

STATIC VOID_T tdd_lock_nfc_sched_event_handler(int32_t evt_id, VOID_T *data);

STATIC VOID_T nfc_delay_reinit_timer_reset(UINT32_T ticks)
{
    if (nfc_timer_handle_delay_reinit == NULL)
        tal_sw_timer_create(nfc_drv_timer_callback_delay_reinit, NULL, &nfc_timer_handle_delay_reinit);

    if (nfc_timer_handle_delay_reinit == NULL)
        return;

    tal_sw_timer_start(nfc_timer_handle_delay_reinit, ticks, TAL_TIMER_ONCE);
}

STATIC VOID_T nfc_drv_timer_callback_delay_reinit(TIMER_ID timer_id, VOID_T *arg)
{
    lpcd_reinit_again();
}

#if (NFC_DETECTION_MODE_PERIOD_SCAN || NFC_DETECTION_MODE_COMPOSITE)
/*STATIC*/ VOID_T nfc_scan_card_timer_reset(UINT32_T ticks)
{
    if (nfc_timer_handle_scan_card == NULL)
        tal_sw_timer_create(nfc_drv_timer_callback_scan_card, NULL, &nfc_timer_handle_scan_card);

    if (nfc_timer_handle_scan_card == NULL)
        return;

    tal_sw_timer_start(nfc_timer_handle_scan_card, ticks, TAL_TIMER_CYCLE);
}

STATIC VOID_T nfc_scan_card_timer_stop(VOID_T)
{
    if (nfc_timer_handle_scan_card == NULL)
        return;

    tal_sw_timer_stop(nfc_timer_handle_scan_card);
}

STATIC VOID_T nfc_drv_timer_callback_scan_card(TIMER_ID timer_id, VOID_T *arg)
{
    tdd_nfc_sched_event_send(NFC_CARD_PRRIOD_SCAN_EVENT);
}
#endif

OPERATE_RET tdd_nfc_sched_event_send(ENUM_NFC_SCHED_EVENTS sched_event)
{
    tuya_ble_custom_evt_t custom_evt;

    custom_evt.evt_id = sched_event;
    custom_evt.data = NULL;
    custom_evt.custom_event_handler = tdd_lock_nfc_sched_event_handler;

    return tuya_ble_custom_event_send(custom_evt);
}

VOID_T tdd_nfc_send_lpcd_event(VOID_T)
{
    tdd_nfc_sched_event_send(NFC_CARD_NEAR_IRQ_EVENT);
}

STATIC INT32_T calc_custom_m1_card_key(UINT8_T *uid, UINT8_T *key)
{
    UINT8_T sector_keya[6] = {0};

    if (uid == NULL || key == NULL)
       return -1;

    sector_keya[0] = ~uid[0];
    sector_keya[1] = uid[0]&uid[1];
    sector_keya[2] = ~uid[0]+0x33;
    sector_keya[3] = uid[3]&uid[2];
    sector_keya[4] = uid[0]^uid[1]^uid[2]^uid[3];
    sector_keya[5] = uid[0]+uid[1]+uid[2]+uid[3];

    memcpy(key, sector_keya, sizeof(sector_keya));
    return 0;
}

INT32_T tdd_nfc_mifare_card_event_process(UINT8_T sector_id, nfc_card_basic_info_t *info)
{
    UINT8_T result;
    UINT8_T auth_key[6] = {0};
    UINT8_T hash_digest[20];
    UINT8_T rd_buf[16] = {0}, wr_buf[16] = {0};

    nfc_msg_t nfc_msg;
    memset(&nfc_msg, 0x00, sizeof(nfc_msg));
    nfc_msg.operate_result = NFC_OPERATE_SUCCESS;
    memcpy(&nfc_msg.card_basic_info, info, sizeof(nfc_card_basic_info_t));

    /* 1. Authentications, 1.used uid based hash key; 2. used default FF */
    for (INT32_T auth_seq=0; auth_seq<3; auth_seq++) {
        if (auth_seq == 0)
            calc_custom_m1_card_key(info->uid, auth_key);
        else
            memset(auth_key, 0xFF, 6);

        result = mifare_auth(1, sector_id, auth_key, info->uid);
        if (result == NFC_OPERATE_SUCCESS) {
            nfc_msg.operate_result = NFC_OPERATE_SUCCESS;
            break;
        } else {
            nfc_msg.operate_result = NFC_OPERATE_AUTH_FAILED;

            /* first auth faild, polling again */
            lpcd_polling_again();
        }
    }

    /* 2. According to the current mode, Write sector data or compare sector data */
    if (nfc_msg.operate_result == NFC_OPERATE_SUCCESS) {
        TDD_NFC_LOGI("nfc auth success");

        calc_custom_m1_card_key(info->uid, auth_key);
        hmac_sha1_crypt(auth_key, 6, info->uid, 6, hash_digest);

        if (nfc_work_mode_stu == NFC_WORK_MODE_MATCH) {
            /* match */
            result = mifare_block_read(DATA_BLOCK2(sector_id), rd_buf);
            if (result != NFC_OPERATE_SUCCESS) {
                nfc_msg.operate_result = NFC_OPERATE_READ_FAILED;
            } else if (memcmp(rd_buf, hash_digest, 16) != 0) {
                nfc_msg.operate_result = NFC_OPERATE_MATCH_FAILED;
            }
        } else if (nfc_work_mode_stu == NFC_WORK_MODE_BONDING) {
            /* bonding */
            result = mifare_block_read(CTRL_BLOCK3(sector_id), rd_buf);
            if (result != NFC_OPERATE_SUCCESS) {
                nfc_msg.operate_result = NFC_OPERATE_READ_FAILED;
            } else {
                /* Control block default data: FF FF FF FF FF FF FF 07 80 69 FF FF FF FF FF FF */
                memcpy(wr_buf, rd_buf, 16);
                memcpy(wr_buf, auth_key, 6);
                TDD_NFC_HEXDUMP_LOGD("nfc modify mifare block key ", wr_buf, 16);
                result = mifare_block_write(CTRL_BLOCK3(sector_id), wr_buf);
                if (result != NFC_OPERATE_SUCCESS)
                    nfc_msg.operate_result = NFC_OPERATE_WRITE_FAILED;
                else {
                    memcpy(wr_buf, hash_digest, 16);
                    result = mifare_block_write(DATA_BLOCK2(sector_id), wr_buf);

                    nfc_msg.operate_result = (result == NFC_OPERATE_SUCCESS) ? NFC_OPERATE_SUCCESS: NFC_OPERATE_WRITE_FAILED;
                }
            }
        }
    }

    /* 3. report the result to application */
    TDD_NFC_LOGI("nfc mifare card process result =[%d]", nfc_msg.operate_result);
    if (nfc_msg.operate_result != NFC_OPERATE_NO_CARD)
        nfc_send_msg_to_app_cb(&nfc_msg);

    return nfc_msg.operate_result;
}

VOID_T tdd_nfc_reinit_timer_start(VOID_T)
{
    nfc_delay_reinit_timer_reset(200);
}

OPERATE_RET tdd_nfc_work_mode_switch(UINT8_T state)
{
    nfc_work_mode_stu = state;
    return OPRT_OK;
}

OPERATE_RET tdd_nfc_module_init(nfc_send_msg_to_app cb)
{
    OPERATE_RET ret = tdd_nfc_drv_init();

    if (ret != OPRT_OK) {
        TDD_NFC_LOGE("nfc module init fail");
        return ret;
    }
    sg_nfc_exist_stu = 1;
    sg_nfc_lpcd_stu = 0;

    nfc_send_msg_to_app_cb = cb;

#if (NFC_DETECTION_MODE_LPCD)
    nfc_lpcd_init();
#endif
#if (NFC_DETECTION_MODE_PERIOD_SCAN || NFC_DETECTION_MODE_COMPOSITE)
    nfc_scan_card_timer_reset(1000);
#endif
    TDD_NFC_LOGI("nfc module init");
    return 0;
}

BOOL_T tdd_nfc_get_lpcd_stu(VOID_T)
{
    return sg_nfc_lpcd_stu;
}

BOOL_T tdd_nfc_is_module_exist(VOID_T)
{
    return sg_nfc_exist_stu;
}
extern UINT8_T      tdd_nfc_get_irq_state(VOID_T);
OPERATE_RET tdd_nfc_into_sleep(VOID_T)
{
#if (NFC_DETECTION_MODE_COMPOSITE)
    nfc_scan_card_timer_stop();
#endif
#if (configUSE_I2C_CHANNEL)
    tdd_nfc_iic_init();
#endif
    nfc_lpcd_init();
    sg_nfc_lpcd_stu = 1;

    TDD_NFC_LOGI("nfc into sleep000[%d]",tdd_nfc_get_irq_state());
    
#if (configUSE_I2C_CHANNEL)
    tdd_nfc_iic_deinit();
#endif
    return OPRT_OK;
}

OPERATE_RET tdd_nfc_turn_off_detection(VOID_T)
{
#if (NFC_DETECTION_MODE_PERIOD_SCAN || NFC_DETECTION_MODE_COMPOSITE)
    nfc_scan_card_timer_stop();
#endif
#if (configUSE_I2C_CHANNEL)
    tdd_nfc_iic_init();
#endif
    tdd_nfc_set_npd_pin(0);
    sg_nfc_lpcd_stu = 1;
    TDD_NFC_LOGI("nfc into sleep");
#if (configUSE_I2C_CHANNEL)
    tdd_nfc_iic_deinit();
#endif
    return OPRT_OK;
}

OPERATE_RET tdd_nfc_exit_sleep(VOID_T)
{
#if (configUSE_I2C_CHANNEL)
    tdd_nfc_iic_init();
#endif
#if (NFC_DETECTION_MODE_COMPOSITE)
    nfc_scan_card_timer_reset(1000);
#endif
    sg_nfc_lpcd_stu = 0;
    TDD_NFC_LOGI("nfc exit sleep");
    return OPRT_OK;
}

STATIC VOID_T tdd_lock_nfc_sched_event_handler(int32_t evt_id, VOID_T *data)
{
    TDD_NFC_LOGD("nfc event:%d[1:lpcd 2:scan]", evt_id);
    if (evt_id == NFC_CARD_NEAR_IRQ_EVENT || \
        evt_id == NFC_CARD_PRRIOD_SCAN_EVENT) {
        lpcd_event_process();
    }
}

