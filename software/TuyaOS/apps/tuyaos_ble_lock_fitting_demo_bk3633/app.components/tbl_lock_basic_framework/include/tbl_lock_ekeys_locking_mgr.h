/**
 * @file tbl_lock_ekeys_locking_mgr.h
 * @brief This is tbl_lock_ekeys_locking_mgr file
 * @version 1.0
 * @date 2021-09-10
 *
 * @copyright Copyright 2021-2023 Tuya Inc. All Rights Reserved.
 *
 */

#ifndef __TBL_LOCK_EKEYS_LOCKING_MGR_H__
#define __TBL_LOCK_EKEYS_LOCKING_MGR_H__

#include "tuya_cloud_types.h"
#include "tuya_error_code.h"
#include "tuya_smartlock_config.h"
#include "tbl_lock_comm_def.h"

#ifdef __cplusplus
extern "C" {
#endif

/***********************************************************************
 ********************* constant ( macro and enum ) *********************
 **********************************************************************/
/**@brief   The graphical relationship of locking stage/trial and error/locking duration
 *
 * @note    SDK currently supports up to 5 levels of locking stage/level
 *
 *      --------------------------------------------------------------------------
 *      |  stage   |   trial and error  |   duration  |        description       |
 *      --------------------------------------------------------------------------
 *      |  STAGE1  |         x1         |      y1     |   unlocking -> level-1   |
 *      |          |                    |             |                          |
 *      |  STAGE2  |         x2         |      y2     |     level-1 -> level-2   |
 *      |          |                    |             |                          |
 *      |  STAGE3  |         x3         |      y3     |     level-2 -> level-3   |
 *      |          |                    |             |                          |
 *      |  STAGE4  |         x4         |      y4     |     level-3 -> level-4   |
 *      |          |                    |             |                          |
 *      |  STAGE5  |         x5         |      y5     |     level-4 -> level-5   |
 *      --------------------------------------------------------------------------
 */

//!< The locking stage/level.
typedef enum  {
    LOCKING_STAGE1 = 0,
    LOCKING_STAGE2,
    LOCKING_STAGE3,
    LOCKING_STAGE4,
    LOCKING_STAGE5,
} EUNM_LOCKING_STAGE;

//!< The locking duration/period, unit: ms.
typedef enum {
    LOCKING_STATE1_DURATION = 0,
    LOCKING_STATE2_DURATION = (3*60000),
    LOCKING_STATE3_DURATION = (3*60000),
    LOCKING_STATE4_DURATION = (3*60000),
    LOCKING_STATE5_DURATION = (3*60000),
    AUTO_UNLOCKING_DURATION = (3*60000),
} ENUM_LOCKING_DURATION;

// !< The locking stage/level default params
#ifndef EKEYS_LOCKING_DURATION
#define EKEYS_LOCKING_DURATION          ( 3 )
#endif

// ekeys unified trial and error locking times.
#if (EKEYS_LOCKING_POLICY_UNIFIED)

#ifndef EKEYS_LOCKING_TOTAL_TRIALS_NUMS
#define EKEYS_LOCKING_TOTAL_TRIALS_NUMS ( 8 )
#endif

#endif

// each ekeys trial and error locking times.
#if (EKEYS_LOCKING_POLICY_INDEPENDENT)

#ifndef EKEYS_LOCKING_FP_TRIALS_NUMS
#define EKEYS_LOCKING_FP_TRIALS_NUMS            ( 8 )
#endif

#ifndef EKEYS_LOCKING_PWD_TRIALS_NUMS
#define EKEYS_LOCKING_PWD_TRIALS_NUMS           ( 5 )
#endif

#ifndef EKEYS_LOCKING_NFC_TRIALS_NUMS
#define EKEYS_LOCKING_NFC_TRIALS_NUMS           ( 5 )
#endif

#ifndef EKEYS_LOCKING_BM_TRIALS_NUMS
#define EKEYS_LOCKING_BM_TRIALS_NUMS            ( 8 )
#endif

#ifndef EKEYS_LOCKING_PHONEKEY_TRIALS_NUMS
#define EKEYS_LOCKING_PHONEKEY_TRIALS_NUMS      ( 5 )
#endif

#endif

/***********************************************************************
 ********************* struct ******************************************
 **********************************************************************/
/**@brief    ekeys locking related parameters type, include duration and counts */
#pragma pack(1)
typedef struct {
    UINT32_T locking_duration;
    UINT8_T locking_count;
} locking_time_type;
#pragma pack()

#pragma pack(1)
typedef struct {
#if (EKEYS_LOCKING_POLICY_INDEPENDENT)
    UINT8_T pwd_locking_stage;              //!< password trial and error locking stage
    UINT8_T pwd_match_err_cnt;              //!< password trial and error counts

    UINT8_T fp_match_err_cnt;               //!< fp trial and error counts
    UINT8_T fp_locking_stage;               //!< fp trial and error locking stage

    UINT8_T nfc_match_err_cnt;              //!< nfc trial and error counts
    UINT8_T nfc_locking_stage;              //!< nfc trial and error locking stage

    UINT8_T bm_match_err_cnt;               //!< bm trial and error counts
    UINT8_T bm_locking_stage;               //!< bm trial and error locking stage

    UINT8_T phonekey_match_err_cnt;         //!< phone key trial and error counts
    UINT8_T phonekey_locking_stage;         //!< phone key trial and error locking stage
#elif (EKEYS_LOCKING_POLICY_UNIFIED)
    UINT8_T ekeys_match_err_cnt;            //!< ekeys unified trial and error counts
    UINT8_T ekeys_locking_stage;            //!< ekeys unified trial and error locking stage
#endif
} ekeys_locking_mgr_t;
#pragma pack()

/***********************************************************************
 ********************* variable ****************************************
 **********************************************************************/


/***********************************************************************
 ********************* function ****************************************
 **********************************************************************/
/**
 * @brief tbl_lock_ekeys_update_match_err_state
 *
 * @param[in] match_result: match_result
 * @param[in] ret: ret
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_ekeys_update_match_err_state(ENUM_OPEN_LOCK_EKEYS_TYPE ekey_type, INT32_T match_result, UINT16_T ret);

/**
 * @brief tbl_lock_ekeys_unified_clear_locking_info
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_ekeys_unified_clear_locking_info(VOID_T);

/**
 * @brief tbl_lock_ekeys_independent_clear_locking_info
 *
 * @param[in] clear_open_lock_type: clear_open_lock_type
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_ekeys_independent_clear_locking_info(ENUM_OPEN_LOCK_EKEYS_TYPE ekey_type);


#ifdef __cplusplus
}
#endif

#endif /* __TBL_LOCK_EKEYS_LOCKING_MGR_H__ */

