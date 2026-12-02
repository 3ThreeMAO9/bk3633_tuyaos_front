/**
 * @file tdd_fp_protocol.c
 * @brief This is tdd_fp_protocol file
 * @version 1.0
 * @date 2021-09-10
 *
 * @copyright Copyright 2021-2023 Tuya Inc. All Rights Reserved.
 *
 */

#include "tdd_fp_protocol.h"
#include "tal_memory.h"
#include "tal_log.h"

/***********************************************************************
 ********************* constant ( macro and enum ) *********************
 **********************************************************************/
#define TDD_FP_LOGI(...)                    TAL_PR_INFO(__VA_ARGS__)
#define TDD_FP_LOGE(...)                    TAL_PR_ERR(__VA_ARGS__)

#define TDD_FP_HEXDUMP_LOGE(...)            TAL_PR_HEXDUMP_WARN(__VA_ARGS__)

#if (TDD_FP_LOG_ENABLE)
#define TDD_FP_LOGD(...)                    TAL_PR_DEBUG(__VA_ARGS__)
#define TDD_FP_HEXDUMP_LOGD(...)            TAL_PR_HEXDUMP_DEBUG(__VA_ARGS__)
#else
#define TDD_FP_LOGD(...)
#define TDD_FP_HEXDUMP_LOGD(...)
#endif

/***********************************************************************
 ********************* struct ******************************************
 **********************************************************************/
typedef struct {
    UINT8_T del_failed_retry_count;
    UINT8_T del_total_cnt;
    UINT8_T del_cur_cnt;
    UINT8_T *del_id;
} fp_multiple_del_info_t;

/***********************************************************************
 ********************* variable ****************************************
 **********************************************************************/
const char fp_fixed_cmd_match_capture_image[]  = {0xEF, 0x01, 0xFF, 0xFF, 0xFF, 0xFF, 0x01, 0x00, 0x03, 0x01, 0x00, 0x05};
const char fp_fixed_cmd_enroll_capture_image[] = {0xEF, 0x01, 0xFF, 0xFF, 0xFF, 0xFF, 0x01, 0x00, 0x03, 0x29, 0x00, 0x2D};
const char fp_fixed_cmd_general_templete[]     = {0xEF, 0x01, 0xFF, 0xFF, 0xFF, 0xFF, 0x01, 0x00, 0x03, 0x05, 0x00, 0x09};
const char fp_fixed_cmd_read_templete_nums[]   = {0xEF, 0x01, 0xFF, 0xFF, 0xFF, 0xFF, 0x01, 0x00, 0x03, 0x1D, 0x00, 0x21};
const char fp_fixed_cmd_empty_templete[]       = {0xEF, 0x01, 0xFF, 0xFF, 0xFF, 0xFF, 0x01, 0x00, 0x03, 0x0D, 0x00, 0x11};
const char fp_fixed_cmd_sleep[]                = {0xEF, 0x01, 0xFF, 0xFF, 0xFF, 0xFF, 0x01, 0x00, 0x03, 0x33, 0x00, 0x37};

const char fp_variable_cmd_general_extract[]   = {0xEF, 0x01, 0xFF, 0xFF, 0xFF, 0xFF, 0x01, 0x00, 0x04, 0x02, 0x00, 0x00, 0x00};
const char fp_variable_cmd_search_templete[]   = {0xEF, 0x01, 0xFF, 0xFF, 0xFF, 0xFF, 0x01, 0x00, 0x08, 0x04, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
const char fp_variable_cmd_store_templete[]    = {0xEF, 0x01, 0xFF, 0xFF, 0xFF, 0xFF, 0x01, 0x00, 0x06, 0x06, 0x00, 0x00, 0x00, 0x00, 0x00};
const char fp_variable_cmd_read_index_table[]  = {0xEF, 0x01, 0xFF, 0xFF, 0xFF, 0xFF, 0x01, 0x00, 0x04, 0x1F, 0x00, 0x00, 0x00};
const char fp_variable_cmd_del_templete[]      = {0xEF, 0x01, 0xFF, 0xFF, 0xFF, 0xFF, 0x01, 0x00, 0x07, 0x0C, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};

#if (FP_MODULE_lIGHTS_CONTROL)
const char fp_variable_cmd_led_control[]       = {0xEF, 0x01, 0xFF, 0xFF, 0xFF, 0xFF, 0x01, 0x00, 0x07, 0x3C, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
#endif

fp_multiple_del_info_t fp_multiple_del_info = {0};

extern fp_send_msg_to_app fp_send_msg_to_app_cb;

/***********************************************************************
 ********************* function ****************************************
 **********************************************************************/
extern UINT32_T tdd_fp_get_irq_pin_stu(VOID_T);
extern VOID_T fp_long_press_timeout_stop(VOID_T);
extern BOOL_T tdd_fp_get_op_limit_state(VOID_T);
extern INT32_T tdd_fp_sched_event_post_with_data(ENUM_FP_SCHED_EVENTS sched_event, VOID_T *data, UINT16_T len);
extern INT32_T tdd_fp_sched_event_post_only_evt(ENUM_FP_SCHED_EVENTS sched_event);

STATIC UINT16_T __cal_sum(UINT8_T *data, UINT16_T size)
{
    UINT16_T sum = 0;

    for (int pos=0; pos<size; pos++) {
        sum += data[pos];
    }

    return (UINT16_T)sum;
}

VOID_T fp_cmd_into_sleep(VOID_T)
{
    fp_op_info.cmd_size = SIZEOF(fp_fixed_cmd_sleep);
    memcpy(fp_op_info.cmd_buf, fp_fixed_cmd_sleep, fp_op_info.cmd_size);

    fp_op_info.op_timeout = FP_COMMON_TIMEOUT;
}

VOID_T fp_cmd_capture_image(UINT8_T operate_cmd)
{
    if (operate_cmd == FP_CMD_ENROLL_GETIMAGE) {
        fp_op_info.cmd_size = SIZEOF(fp_fixed_cmd_enroll_capture_image);
        memcpy(fp_op_info.cmd_buf, fp_fixed_cmd_enroll_capture_image, fp_op_info.cmd_size);
    } else {
        fp_op_info.cmd_size = SIZEOF(fp_fixed_cmd_match_capture_image);
        memcpy(fp_op_info.cmd_buf, fp_fixed_cmd_match_capture_image, fp_op_info.cmd_size);
    }

    fp_op_info.op_timeout = FP_COMMON_TIMEOUT;
}

STATIC VOID_T fp_cmd_general_extract(UINT8_T buffer_id)
{
    UINT16_T sum;

    fp_op_info.cmd_size = SIZEOF(fp_variable_cmd_general_extract);
    memcpy(fp_op_info.cmd_buf, fp_variable_cmd_general_extract, fp_op_info.cmd_size);

    fp_op_info.cmd_buf[VARIABLE_FILED_START_POS] = buffer_id;
    sum = __cal_sum(&fp_op_info.cmd_buf[CALC_SUM_START_POS], (fp_op_info.cmd_size - 8));
    fp_op_info.cmd_buf[fp_op_info.cmd_size-2] = (UINT8_T)(sum >> 8);
    fp_op_info.cmd_buf[fp_op_info.cmd_size-1] = (UINT8_T)(sum);

    fp_op_info.op_timeout = FP_COMMON_TIMEOUT;
}

STATIC VOID_T fp_cmd_general_templete(VOID_T)
{
    fp_op_info.cmd_size = SIZEOF(fp_fixed_cmd_general_templete);
    memcpy(fp_op_info.cmd_buf, fp_fixed_cmd_general_templete, fp_op_info.cmd_size);

    fp_op_info.op_timeout = FP_COMMON_TIMEOUT*2;
}

STATIC VOID_T fp_cmd_store_templete(UINT8_T buffer_id, UINT16_T page_id)
{
    UINT16_T sum;

    fp_op_info.cmd_size = SIZEOF(fp_variable_cmd_store_templete);
    memcpy(fp_op_info.cmd_buf, fp_variable_cmd_store_templete, fp_op_info.cmd_size);

    fp_op_info.cmd_buf[VARIABLE_FILED_START_POS+0] = buffer_id;
    fp_op_info.cmd_buf[VARIABLE_FILED_START_POS+1] = (UINT8_T)(page_id >> 8);
    fp_op_info.cmd_buf[VARIABLE_FILED_START_POS+2] = (UINT8_T)(page_id);
    sum = __cal_sum(&fp_op_info.cmd_buf[CALC_SUM_START_POS], (fp_op_info.cmd_size - 8));
    fp_op_info.cmd_buf[fp_op_info.cmd_size-2] = (UINT8_T)(sum >> 8);
    fp_op_info.cmd_buf[fp_op_info.cmd_size-1] = (UINT8_T)(sum);

    fp_op_info.op_timeout = FP_COMMON_TIMEOUT;
}

STATIC VOID_T fp_cmd_match1n(UINT8_T buffer_id, UINT16_T start_page, UINT16_T page_num)
{
    UINT16_T sum;

    fp_op_info.cmd_size = SIZEOF(fp_variable_cmd_search_templete);
    memcpy(fp_op_info.cmd_buf, fp_variable_cmd_search_templete, fp_op_info.cmd_size);

    fp_op_info.cmd_buf[VARIABLE_FILED_START_POS+0] = buffer_id;
    fp_op_info.cmd_buf[VARIABLE_FILED_START_POS+1] = (UINT8_T)(start_page >> 8);
    fp_op_info.cmd_buf[VARIABLE_FILED_START_POS+2] = (UINT8_T)(start_page);
    fp_op_info.cmd_buf[VARIABLE_FILED_START_POS+3] = (UINT8_T)(page_num >> 8);
    fp_op_info.cmd_buf[VARIABLE_FILED_START_POS+4] = (UINT8_T)(page_num);
    sum = __cal_sum(&fp_op_info.cmd_buf[CALC_SUM_START_POS], (fp_op_info.cmd_size - 8));
    fp_op_info.cmd_buf[fp_op_info.cmd_size-2] = (UINT8_T)(sum >> 8);
    fp_op_info.cmd_buf[fp_op_info.cmd_size-1] = (UINT8_T)(sum);

    fp_op_info.op_timeout = FP_COMMON_TIMEOUT;
}

STATIC VOID_T fp_cmd_del_templete(UINT16_T templete_id, UINT16_T templete_nums)
{
    UINT16_T sum;

    fp_op_info.cmd_size = SIZEOF(fp_variable_cmd_del_templete);
    memcpy(fp_op_info.cmd_buf, fp_variable_cmd_del_templete, fp_op_info.cmd_size);

    fp_op_info.cmd_buf[VARIABLE_FILED_START_POS+0] = (UINT8_T)(templete_id >> 8);
    fp_op_info.cmd_buf[VARIABLE_FILED_START_POS+1] = (UINT8_T)(templete_id);
    fp_op_info.cmd_buf[VARIABLE_FILED_START_POS+2] = (UINT8_T)(templete_nums >> 8);
    fp_op_info.cmd_buf[VARIABLE_FILED_START_POS+3] = (UINT8_T)(templete_nums);
    sum = __cal_sum(&fp_op_info.cmd_buf[CALC_SUM_START_POS], (fp_op_info.cmd_size - 8));
    fp_op_info.cmd_buf[fp_op_info.cmd_size-2] = (UINT8_T)(sum >> 8);
    fp_op_info.cmd_buf[fp_op_info.cmd_size-1] = (UINT8_T)(sum);
    TDD_FP_LOGD("fp del_templete, id=[%d], nums=[%d]", templete_id, templete_nums);

    fp_op_info.op_timeout = FP_COMMON_TIMEOUT;
}

#if (FP_MODULE_lIGHTS_CONTROL)
VOID_T fp_cmd_led_control(UINT8_T color, ENUM_FP_LED_FUNC led_mode, UINT8_T cycle_cnt)
{
    UINT16_T sum;

    fp_op_info.cmd_size = SIZEOF(fp_variable_cmd_led_control);
    memcpy(fp_op_info.cmd_buf, fp_variable_cmd_led_control, fp_op_info.cmd_size);

    fp_op_info.cmd_buf[VARIABLE_FILED_START_POS+0] = (UINT8_T)led_mode;
    fp_op_info.cmd_buf[VARIABLE_FILED_START_POS+1] = FP_LIGHTS_CONTROL_PERIOD;
    fp_op_info.cmd_buf[VARIABLE_FILED_START_POS+2] = color;
    fp_op_info.cmd_buf[VARIABLE_FILED_START_POS+3] = cycle_cnt;
    sum = __cal_sum(&fp_op_info.cmd_buf[CALC_SUM_START_POS], (fp_op_info.cmd_size - 8));
    fp_op_info.cmd_buf[fp_op_info.cmd_size-2] = (UINT8_T)(sum >> 8);
    fp_op_info.cmd_buf[fp_op_info.cmd_size-1] = (UINT8_T)(sum);
    TDD_FP_LOGI("p led_contorl, mode:[0x%x], period:[%d], color:[%d], cycle cnt:[%d]", led_mode, FP_LIGHTS_CONTROL_PERIOD, color, cycle_cnt);

    fp_op_info.op_timeout = FP_COMMON_TIMEOUT;
}
#endif

STATIC VOID_T fp_cmd_empty_templete(VOID_T)
{
    fp_op_info.cmd_size = SIZEOF(fp_fixed_cmd_empty_templete);
    memcpy(fp_op_info.cmd_buf, fp_fixed_cmd_empty_templete, fp_op_info.cmd_size);

    fp_op_info.op_timeout = FP_COMMON_TIMEOUT*3;
}

STATIC VOID_T fp_cmd_get_id_availability(UINT8_T index)
{
    UINT16_T sum;

    fp_op_info.cmd_size = SIZEOF(fp_variable_cmd_read_index_table);
    memcpy(fp_op_info.cmd_buf, fp_variable_cmd_read_index_table, fp_op_info.cmd_size);

    fp_op_info.cmd_buf[VARIABLE_FILED_START_POS+0] = (UINT8_T)(index);
    sum = __cal_sum(&fp_op_info.cmd_buf[CALC_SUM_START_POS], (fp_op_info.cmd_size - 8));
    fp_op_info.cmd_buf[fp_op_info.cmd_size-2] = (UINT8_T)(sum >> 8);
    fp_op_info.cmd_buf[fp_op_info.cmd_size-1] = (UINT8_T)(sum);

    fp_op_info.op_timeout = FP_COMMON_TIMEOUT*2;
}

STATIC INT32_T fp_search_availability_id(UINT8_T *index_table, UINT8_T size, UINT16_T *id)
{
    UINT8_T tmp;
    int index, bit, ret = -1;
    UINT16_T available_id = 0xFFFF;

    for (index=0; index<size; index++) {
        for (bit=0; bit<8; bit++) {
            tmp = (1 << bit);
            if ((index_table[index] & tmp) == 0) {
                available_id = (8*index) + bit;
                ret = 0;
                break;
            }
        }

        if (ret != -1)
            break;
    }

    // Available id rang: 0~~(FP_SUPPORT_ENROLL_NUMS-1)
    if (available_id >= FP_SUPPORT_ENROLL_NUMS)
        ret = -1;
    else
        *id = available_id;

    TDD_FP_LOGD("fp search availability id, ret=[%d], id=[%d]", ret, available_id);
    return ret;
}

STATIC VOID_T fp_read_templete_nums(VOID_T)
{
    fp_op_info.cmd_size = SIZEOF(fp_fixed_cmd_read_templete_nums);
    memcpy(fp_op_info.cmd_buf, fp_fixed_cmd_read_templete_nums, fp_op_info.cmd_size);

    fp_op_info.op_timeout = FP_COMMON_TIMEOUT;
}

VOID_T tdd_fp_app_cmd_match(fp_cmd_info_t *cmd_info)
{
    TDD_FP_LOGD("rcv bll fp cmd=[%d] id=[%d]", cmd_info->fp_cmd_type, cmd_info->fp_user_id);
    if (cmd_info->fp_cmd_type == FP_ENROLL) {
        fp_op_info.work_mode         = FP_WKM_ENROLL;

        fp_op_info.cur_enroll_cnt     = 0;
        fp_op_info.total_enroll_cnt = FP_ENROLL_COUNTER;

        fp_cmd_capture_image(FP_CMD_ENROLL_GETIMAGE);
    } else if (cmd_info->fp_cmd_type == FP_MATCH1N) {
        fp_cmd_capture_image(FP_CMD_MATCH_GETIMAGE);
    } else if (cmd_info->fp_cmd_type == FP_ERASE_ONE) {
        fp_multiple_del_info.del_failed_retry_count = 0;
        fp_multiple_del_info.del_cur_cnt = 0;
        fp_multiple_del_info.del_total_cnt = 1;

        fp_cmd_del_templete(cmd_info->fp_user_id, 1);
        tdd_fp_sched_event_post_only_evt(FP_START_WITHOUT_FINGER_PRESS_EVENT);
    } else if (cmd_info->fp_cmd_type == FP_ERASE_MULTIPLE) {
        fp_multiple_del_info.del_failed_retry_count = 0;
        fp_multiple_del_info.del_cur_cnt = 0;
        fp_multiple_del_info.del_total_cnt = cmd_info->multiple_erase_counter;
        TDD_FP_LOGI("del_total_cnt:%d", fp_multiple_del_info.del_total_cnt);

        fp_multiple_del_info.del_id = (UINT8_T *)tal_malloc(2*fp_multiple_del_info.del_total_cnt);

        if (fp_multiple_del_info.del_id == NULL)
            return ;
        TDD_FP_HEXDUMP_LOGD("multiple_erase_user_id:", cmd_info->multiple_erase_user_id, 2*fp_multiple_del_info.del_total_cnt);

        memcpy(fp_multiple_del_info.del_id, cmd_info->multiple_erase_user_id, 2*fp_multiple_del_info.del_total_cnt);
        tal_free(cmd_info->multiple_erase_user_id);

        TDD_FP_HEXDUMP_LOGD("fp_multiple_del_info.del_id:", fp_multiple_del_info.del_id, 2*fp_multiple_del_info.del_total_cnt);

//        UINT16_T user_id = (UINT16_T)(fp_multiple_del_info.del_id[fp_multiple_del_info.del_cur_cnt*2]);

        UINT16_T user_id = (UINT16_T)((fp_multiple_del_info.del_id[fp_multiple_del_info.del_cur_cnt*2]) + (fp_multiple_del_info.del_id[fp_multiple_del_info.del_cur_cnt*2+1]<<8));

        TDD_FP_LOGI("del user id: %d", user_id);
        fp_cmd_del_templete(user_id, 1);
        tdd_fp_sched_event_post_only_evt(FP_START_WITHOUT_FINGER_PRESS_EVENT);
    } else if (cmd_info->fp_cmd_type == FP_ERASE_ALL) {
        fp_cmd_empty_templete();
        tdd_fp_sched_event_post_only_evt(FP_START_WITHOUT_FINGER_PRESS_EVENT);
    } else if (cmd_info->fp_cmd_type == FP_GET_VALID_TEMPLETE_NUMS) {
        fp_read_templete_nums();
        tdd_fp_sched_event_post_only_evt(FP_START_WITHOUT_FINGER_PRESS_EVENT);
    } else {
        TDD_FP_LOGE("unsupport fp app cmd");
    }
}

VOID_T tdd_fp_reset_default_cmd(VOID_T)
{
    fp_op_info.work_mode = FP_WKM_MATCH;

    fp_cmd_capture_image(FP_CMD_MATCH_GETIMAGE);
}

VOID_T tdd_fp_cmd_into_sleep(VOID_T)
{
    fp_cmd_into_sleep();
}

VOID_T tdd_fp_reset_protocol_parse(VOID_T)
{
    fp_rcv_info.sum = 0;
    fp_rcv_info.rcv_size = 0;
    fp_rcv_info.rcv_pkg_dlen = 0;
    fp_rcv_info.rcv_fsm_state = FP_RCV_FIRST_HEAD;
}

VOID_T tdd_fp_protocol_init(VOID_T)
{
    tdd_fp_reset_default_cmd();
    tdd_fp_reset_protocol_parse();

    /* Active fp need send sleep cmd after init */
    fp_cmd_into_sleep();
    tdd_fp_sched_event_post_only_evt(FP_START_WITHOUT_FINGER_PRESS_EVENT);
}

VOID_T tdd_fp_protocol_parse(UINT8_T *p_data, UINT16_T len)
{
    UINT8_T data;

    for (int i=0; i<len; i++) {
        data = p_data[i];

        switch (fp_rcv_info.rcv_fsm_state) {
            case FP_RCV_FIRST_HEAD:
                if (data == FP_FIRST_HEAD) {
                    fp_rcv_info.sum = 0;
                    fp_rcv_info.rcv_size = 0;
                    fp_rcv_info.rcv_pkg_dlen = 0;
                    fp_rcv_info.rcv_buf[fp_rcv_info.rcv_size++] = data;
                    fp_rcv_info.rcv_fsm_state = FP_RCV_SECOND_HEAD;
                }
                break;

            case FP_RCV_SECOND_HEAD:
                if (data == FP_SECOND_HEAD) {
                    fp_rcv_info.rcv_buf[fp_rcv_info.rcv_size++] = data;
                    fp_rcv_info.rcv_fsm_state = FP_RCV_PKG_SIZE;
                } else {
                    fp_rcv_info.rcv_size = 0;
                    fp_rcv_info.rcv_fsm_state = FP_RCV_FIRST_HEAD;
                }
                break;

            case FP_RCV_PKG_SIZE:
                fp_rcv_info.rcv_buf[fp_rcv_info.rcv_size++] = data;
                if (fp_rcv_info.rcv_size >= 9) {
                    fp_rcv_info.rcv_pkg_dlen = ((fp_rcv_info.rcv_buf[7] << 8) + fp_rcv_info.rcv_buf[8]);

                    fp_rcv_info.rcv_fsm_state = FP_RCV_DATAS;
                }
                break;

            case FP_RCV_DATAS:
                fp_rcv_info.rcv_buf[fp_rcv_info.rcv_size++] = data;
                if (fp_rcv_info.rcv_size >= (9 + fp_rcv_info.rcv_pkg_dlen)) {
                    fp_rcv_info.rcv_pkg_dlen = 0;
                    fp_rcv_info.sum = __cal_sum(&fp_rcv_info.rcv_buf[CALC_SUM_START_POS], (fp_rcv_info.rcv_size-8));
                    if (fp_rcv_info.rcv_buf[fp_rcv_info.rcv_size-2] == (UINT8_T)(fp_rcv_info.sum >> 8) && \
                        fp_rcv_info.rcv_buf[fp_rcv_info.rcv_size-1] == (UINT8_T)(fp_rcv_info.sum)) {
                        tdd_fp_sched_event_post_with_data(FP_RCV_PKT_EVENT, fp_rcv_info.rcv_buf, fp_rcv_info.rcv_size);
                    } else {
                        TDD_FP_LOGE("fp sum err, calc->[%04X]", fp_rcv_info.sum);
                        TDD_FP_HEXDUMP_LOGE("fp sum err, data", fp_rcv_info.rcv_buf, fp_rcv_info.rcv_size);
                    }

                    tdd_fp_reset_protocol_parse();
                }
                break;

            default:
                fp_rcv_info.rcv_fsm_state = FP_RCV_FIRST_HEAD;
                break;
        }

        if (fp_rcv_info.rcv_size >= FP_COMMUNICATE_BUF_MAXSIZE)
            tdd_fp_reset_protocol_parse();
    }
}

VOID_T tdd_fp_pkg_handle(UINT8_T *data, UINT16_T size)
{
    (VOID_T)(size);
    UINT16_T page_id;
    fp_pkg_list_t *pkg = (fp_pkg_list_t *)data;
    fp_msg_t fp_report = {0, 0, 0, 0, 0};

    fp_report.op_result = ((pkg->data[0]) == FP_ACK_SUCCESS) ? (0) : (1);
    switch (fp_op_info.cmd_buf[CMD_CODE_START_POS]) {
        case FP_CMD_MATCH_GETIMAGE:
            if (fp_report.op_result == FP_ACK_SUCCESS) {
                if ((fp_op_info.enroll_wait_finger_raise != FALSE) || \
                    (fp_op_info.match_wait_finger_raise != FALSE) || \
                    (tdd_fp_get_op_limit_state())) {
                    tdd_fp_sched_event_post_only_evt(FP_SND_PKT_EVENT);
                } else {
                    fp_cmd_general_extract(1);
                    tdd_fp_sched_event_post_only_evt(FP_SND_PKT_EVENT);
                }
                fp_op_info.match_retry = 0;
            } else if (++fp_op_info.match_retry >= FP_SYNC_CAPTURE_IMAGE_DEFAULT_RETRYS) {
                fp_op_info.enroll_wait_finger_raise = FALSE;
                fp_op_info.match_wait_finger_raise = FALSE;
                fp_op_info.match_retry = 0;

                TDD_FP_LOGD("fp raise");

                fp_long_press_timeout_stop();

#if (FP_MODULE_lIGHTS_CONTROL)
                fp_cmd_led_control(fp_op_info.light_control_colour, LED_MODE_KEEP_OFF, 0);
#else
                fp_cmd_into_sleep();
#endif

                tdd_fp_sched_event_post_only_evt(FP_SND_PKT_EVENT);

                fp_report.op_cmd 	= FP_CAPTURE_AND_EXTRACT;
                fp_report.err_code  = pkg->data[0];
                fp_send_msg_to_app_cb(&fp_report);
                TDD_FP_LOGI("fp report: cmd[fp extract feature], err_code[%d]", fp_report.err_code);
            } else {
                tdd_fp_sched_event_post_only_evt(FP_SND_PKT_EVENT);
            }
            break;

        case FP_CMD_ENROLL_GETIMAGE: {
            STATIC UINT8_T pre_op_result = 0xff;
            if (pre_op_result != fp_report.op_result) {
                pre_op_result = fp_report.op_result;
                TDD_FP_LOGD("FP_CMD_ENROLL_GETIMAGE->[%d]", fp_report.op_result);
            }
            if (fp_report.op_result == FP_ACK_SUCCESS) {
                fp_op_info.match_retry = 0;
                if (fp_op_info.enroll_wait_finger_raise == FALSE) {
                    fp_op_info.enroll_wait_finger_raise = TRUE;
                    TDD_FP_LOGD("fp_cmd_general_extract");
                    fp_cmd_general_extract((fp_op_info.cur_enroll_cnt+1));
                    tdd_fp_sched_event_post_only_evt(FP_SND_PKT_EVENT);
                } else {
                    tdd_fp_sched_event_post_only_evt(FP_SND_PKT_EVENT);
                }
            } else if (++fp_op_info.match_retry >= FP_SYNC_CAPTURE_IMAGE_DEFAULT_RETRYS) {
                fp_op_info.match_retry = 0;
                TDD_FP_LOGD("fp raise");

                fp_long_press_timeout_stop();
                fp_op_info.enroll_wait_finger_raise = FALSE;

#if (FP_MODULE_lIGHTS_CONTROL)
                fp_cmd_led_control(fp_op_info.light_control_colour, LED_MODE_KEEP_OFF, 0);
#endif
                tdd_fp_sched_event_post_only_evt(FP_SND_PKT_EVENT);
            } else {
                tdd_fp_sched_event_post_only_evt(FP_SND_PKT_EVENT);
            }
        }
            break;

        case FP_CMD_GEN_EXTRACT:
            if (fp_op_info.work_mode == FP_WKM_MATCH) {
                if (fp_report.op_result == FP_ACK_SUCCESS) {
                    fp_cmd_match1n(1, 0, (FP_SUPPORT_ENROLL_NUMS-1));
                    tdd_fp_sched_event_post_only_evt(FP_SND_PKT_EVENT);
                } else {
                    fp_cmd_into_sleep();
                    tdd_fp_sched_event_post_only_evt(FP_SND_PKT_EVENT);

                    fp_report.op_cmd 	= FP_CAPTURE_AND_EXTRACT;
                    fp_report.err_code  = pkg->data[0];
                    fp_send_msg_to_app_cb(&fp_report);
                    TDD_FP_LOGI("fp report: cmd[fp extract feature], err_code[%d], userid[%d]", fp_report.err_code, fp_report.user_id);
                }
            } else if (fp_op_info.work_mode == FP_WKM_ENROLL) {
                if (fp_report.op_result == FP_ACK_SUCCESS) {
                    fp_report.op_cmd = FP_ENROLL_MID;
                    fp_report.attach_info.enroll_cnt = (fp_op_info.cur_enroll_cnt + 1);
                    fp_send_msg_to_app_cb(&fp_report);
                    TDD_FP_LOGI("fp report: cmd[fp enroll mid], enroll_cnt[%d], result:success", fp_report.attach_info.enroll_cnt);
#if (FP_MODULE_lIGHTS_CONTROL)
                    fp_op_info.light_control_colour = LED_COLOR_BLUE;
#endif
                    fp_op_info.cur_enroll_cnt += 1;
                    if (fp_op_info.cur_enroll_cnt < fp_op_info.total_enroll_cnt) {
                        TDD_FP_LOGI("continue enroll");
                        fp_cmd_into_sleep();
                        tdd_fp_sched_event_post_only_evt(FP_SND_PKT_EVENT);
                    } else {
                        TDD_FP_LOGI("fp_cmd_general_templete");
                        fp_cmd_general_templete();
                        tdd_fp_sched_event_post_only_evt(FP_SND_PKT_EVENT);
                    }
                } else {
                    fp_cmd_capture_image(FP_CMD_ENROLL_GETIMAGE);
                    tdd_fp_sched_event_post_only_evt(FP_SND_PKT_EVENT);
#if (FP_MODULE_lIGHTS_CONTROL)
                    fp_op_info.light_control_colour = LED_COLOR_RED;
#endif
                    fp_report.op_cmd = FP_ENROLL_MID;
                    fp_report.attach_info.enroll_cnt = (fp_op_info.cur_enroll_cnt + 1);
                    fp_send_msg_to_app_cb(&fp_report);
                    TDD_FP_LOGI("fp report: cmd[fp enroll mid], enroll_cnt[%d], result:fail", fp_report.attach_info.enroll_cnt);
                }
            } else {
                fp_cmd_into_sleep();
                tdd_fp_sched_event_post_only_evt(FP_SND_PKT_EVENT);
            }
            break;

        case FP_CMD_SEARCH_TEMPLETE:
            //tdd_fp_sched_event_post_only_evt(FP_OP_FINISH_WITH_PWRDOWN_EVENT);
            fp_cmd_into_sleep();
            tdd_fp_sched_event_post_only_evt(FP_SND_PKT_EVENT);
            fp_op_info.match_wait_finger_raise = TRUE;
#if (FP_MODULE_lIGHTS_CONTROL)
            if (fp_report.op_result == FP_ACK_SUCCESS) {
                fp_op_info.light_control_colour = LED_COLOR_BLUE;
            } else {
                fp_op_info.light_control_colour = LED_COLOR_RED;
            }
#endif
            fp_report.op_cmd  = FP_MATCH1N;
            fp_report.user_id = (UINT16_T)((pkg->data[1]<<8) + pkg->data[2]);
            fp_send_msg_to_app_cb(&fp_report);
            TDD_FP_LOGI("fp report: cmd[fp match], userid[%d], result[%d]", fp_report.user_id, fp_report.op_result);
            break;

        case FP_CMD_GEN_TEMPLETE:
            if (fp_report.op_result == FP_ACK_SUCCESS) {
                fp_cmd_get_id_availability(0);
                tdd_fp_sched_event_post_only_evt(FP_SND_PKT_EVENT);
            } else {
                fp_cmd_into_sleep();
                tdd_fp_sched_event_post_only_evt(FP_SND_PKT_EVENT);
                fp_op_info.work_mode        = FP_WKM_MATCH;
                fp_op_info.cur_enroll_cnt   = 0;
                fp_op_info.total_enroll_cnt = 0;

                fp_report.op_cmd	= FP_ENROLL;
                fp_report.err_code	= pkg->data[0];
                fp_report.user_id	= fp_op_info.enroll_id;
                fp_send_msg_to_app_cb(&fp_report);
                TDD_FP_LOGI("fp report: cmd[fp enroll], err_code[%d], userid[%d]", fp_report.err_code, fp_report.user_id);

//                fp_report.op_cmd	 = FP_GET_ID_AVAILABILITY;
//                fp_report.err_code = pkg->data[0];
//                fp_send_msg_to_app_cb(&fp_report);
//                TDD_FP_LOGI("fp report: cmd[get availd id], err_code[%d]", fp_report.err_code);
            }
            break;

        case FP_CMD_READ_TEMPLETE_INDEX_TABLE:
            if (fp_report.op_result != FP_ACK_SUCCESS) {
                fp_cmd_into_sleep();
                tdd_fp_sched_event_post_only_evt(FP_SND_PKT_EVENT);
                fp_report.op_cmd	= FP_GET_ID_AVAILABILITY;
                fp_report.err_code	= pkg->data[0];
                fp_send_msg_to_app_cb(&fp_report);
                TDD_FP_LOGI("fp report: cmd[get availd id], err_code[%d]", fp_report.err_code);
            } else if (fp_search_availability_id(&(pkg->data)[1], 32, &page_id)) {
                fp_cmd_into_sleep();
                tdd_fp_sched_event_post_only_evt(FP_SND_PKT_EVENT);
                fp_report.op_cmd	= FP_GET_ID_AVAILABILITY;
                fp_report.err_code	= 0x01;
                fp_send_msg_to_app_cb(&fp_report);
                TDD_FP_LOGI("fp report: cmd[get availd id], err_code[%d]", fp_report.err_code);
            } else {
                fp_op_info.enroll_id = (UINT8_T)(page_id);

                fp_cmd_store_templete(1, page_id);
                tdd_fp_sched_event_post_only_evt(FP_SND_PKT_EVENT);
            }
            break;

        case FP_CMD_STORE_TEMPLETE:
            fp_cmd_into_sleep();
            tdd_fp_sched_event_post_only_evt(FP_SND_PKT_EVENT);
            fp_op_info.match_wait_finger_raise = TRUE;

            fp_op_info.work_mode        = FP_WKM_MATCH;
            fp_op_info.cur_enroll_cnt   = 0;
            fp_op_info.total_enroll_cnt = 0;

            fp_report.op_cmd	= FP_ENROLL;
            fp_report.err_code	= pkg->data[0];
            fp_report.user_id	= fp_op_info.enroll_id;
            fp_send_msg_to_app_cb(&fp_report);
            TDD_FP_LOGI("fp report: cmd[fp enroll], err_code[%d], userid[%d]", fp_report.err_code, fp_report.user_id);
            break;

        case FP_CMD_DEL_TEMPLETE:
            if (fp_report.op_result != FP_ACK_SUCCESS) {
                TDD_FP_LOGE("fp del templete failed->[%d], retry_count=[%d]", pkg->data[0], fp_multiple_del_info.del_failed_retry_count);

                //!< if del fails again after retrying, also set del_cur_cnt+1, otherwise the delete will continue forever.
                if (++fp_multiple_del_info.del_failed_retry_count >= 3) {
                    fp_multiple_del_info.del_failed_retry_count = 0;
                    fp_multiple_del_info.del_cur_cnt += 1;
                }
            } else {
                fp_multiple_del_info.del_failed_retry_count = 0;
                fp_multiple_del_info.del_cur_cnt += 1;
            }

            fp_report.op_cmd = FP_ERASE_ONE;
            fp_send_msg_to_app_cb(&fp_report);
            TDD_FP_LOGI("fp report: cmd[erase one], result[ok]");
            /* process multiple delete */
            if ((fp_multiple_del_info.del_cur_cnt < fp_multiple_del_info.del_total_cnt) && \
                (fp_multiple_del_info.del_cur_cnt != fp_multiple_del_info.del_total_cnt)) {

//                UINT16_T user_id = (UINT16_T)(fp_multiple_del_info.del_id[fp_multiple_del_info.del_cur_cnt*2]);
                UINT16_T user_id = (UINT16_T)((fp_multiple_del_info.del_id[fp_multiple_del_info.del_cur_cnt*2]) + (fp_multiple_del_info.del_id[fp_multiple_del_info.del_cur_cnt*2+1]<<8));
                fp_cmd_del_templete(user_id, 1);

                tdd_fp_sched_event_post_only_evt(FP_SND_PKT_EVENT);
            } else {
                if (fp_multiple_del_info.del_id != NULL) {
                    tal_free(fp_multiple_del_info.del_id);
                }
                memset(&fp_multiple_del_info, 0x00, SIZEOF(fp_multiple_del_info_t));

                fp_cmd_into_sleep();
                tdd_fp_sched_event_post_only_evt(FP_SND_PKT_EVENT);
            }
            break;

        case FP_CMD_EMPTY_TEMPLETE:
            if (fp_report.op_result != FP_ACK_SUCCESS) {
                TDD_FP_LOGE("fp empty templete failed->[%d]", pkg->data[0]);
            }

            fp_cmd_into_sleep();
            tdd_fp_sched_event_post_only_evt(FP_SND_PKT_EVENT);
            fp_report.op_cmd = FP_ERASE_ALL;
            fp_send_msg_to_app_cb(&fp_report);
            TDD_FP_LOGI("fp report: cmd[erase all], result[ok]");
            break;

        case FP_CMD_READ_VALID_TEMPLETE_NUMS:
            fp_cmd_into_sleep();
            tdd_fp_sched_event_post_only_evt(FP_SND_PKT_EVENT);
            fp_report.op_cmd = FP_GET_VALID_TEMPLETE_NUMS;
            fp_report.attach_info.templete_nums = (UINT16_T)((pkg->data[1]<<8) + pkg->data[2]);
            fp_send_msg_to_app_cb(&fp_report);
            TDD_FP_LOGI("fp report: cmd[get templet nums], nums[%d]", fp_report.attach_info.templete_nums);
            break;

#if (FP_MODULE_lIGHTS_CONTROL)
        case FP_CMD_LED_CONTROL:
            TDD_FP_LOGD("fp led control result->[%d]", fp_report.op_result);

            if (fp_op_info.light_control_state == FALSE) {
                fp_cmd_into_sleep();
            } else {
                TDD_FP_LOGD("fp_op_info.work_mode->[%d],(0:match 1:enroll)", fp_op_info.work_mode);
                if (fp_op_info.work_mode == FP_WKM_MATCH) {
                    fp_cmd_capture_image(FP_CMD_MATCH_GETIMAGE);
                } else if (fp_op_info.work_mode == FP_WKM_ENROLL) {
                    fp_cmd_capture_image(FP_CMD_ENROLL_GETIMAGE);
                }
            }
            tdd_fp_sched_event_post_only_evt(FP_SND_PKT_EVENT);
            break;
#endif
        case FP_CMD_INTO_SLEEP:
            if (fp_report.op_result != FP_ACK_SUCCESS) {
                TDD_FP_LOGE("fp into sleep failed->[%d]", pkg->data[0]);
                if (fp_op_info.work_mode == FP_WKM_ENROLL) {
                    TDD_FP_LOGD("fp enroll mid");
#if (FP_MODULE_lIGHTS_CONTROL)
                    fp_cmd_led_control(fp_op_info.light_control_colour, LED_MODE_KEEP_ON, 0);
#else
                    fp_cmd_capture_image(FP_CMD_ENROLL_GETIMAGE);
#endif
                    tdd_fp_sched_event_post_only_evt(FP_SND_PKT_EVENT);
                    break;
                } else {
                    fp_cmd_into_sleep();
                    tdd_fp_sched_event_post_only_evt(FP_SND_PKT_EVENT); //if fp into sleep failed, reset fp and retry into sleep
                }
            } else {
                TDD_FP_LOGD("fp into sleep success");
                if (fp_op_info.match_wait_finger_raise) {
                    TDD_FP_LOGD("fp match wait finger raise");
#if (FP_MODULE_lIGHTS_CONTROL)
                    fp_cmd_led_control(fp_op_info.light_control_colour, LED_MODE_KEEP_ON, 0);
#else
                    fp_cmd_capture_image(FP_CMD_MATCH_GETIMAGE);
#endif
                    tdd_fp_sched_event_post_only_evt(FP_SND_PKT_EVENT);
                    break;
                }

                if (fp_op_info.enroll_wait_finger_raise) {
                    TDD_FP_LOGD("fp enroll wait finger raise");
#if (FP_MODULE_lIGHTS_CONTROL)
                    fp_cmd_led_control(fp_op_info.light_control_colour, LED_MODE_KEEP_ON, 0);
#else
                    fp_cmd_capture_image(FP_CMD_ENROLL_GETIMAGE);
#endif
                    tdd_fp_sched_event_post_only_evt(FP_SND_PKT_EVENT);
                    break;
                }

                if (fp_op_info.work_mode == FP_WKM_ENROLL) {
                    TDD_FP_LOGD("fp enroll mid");
                    fp_cmd_capture_image(FP_CMD_ENROLL_GETIMAGE);
                    tdd_fp_sched_event_post_only_evt(FP_SND_PKT_EVENT);
                    break;
                }

                if (tdd_fp_get_irq_pin_stu() != fp_op_info.common_paras.default_int_level) { //if fp module is still not default level
                    TDD_FP_LOGE("fp irq pin stu is still 0, send sleep command");
                    fp_cmd_into_sleep();
                    tdd_fp_sched_event_post_only_evt(FP_SND_PKT_EVENT);
                    break;
                }
            }
            tdd_fp_sched_event_post_only_evt(FP_OP_FINISH_WITH_PWRDOWN_EVENT);
            break;

        default:
            fp_cmd_into_sleep();
            tdd_fp_sched_event_post_only_evt(FP_SND_PKT_EVENT);
            break;
    }
}

