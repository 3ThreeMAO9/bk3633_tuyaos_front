/**
 * @file tbl_lock_ekeys_mgr.h
 * @brief This is tbl_lock_ekeys_mgr file
 * @version 1.0
 * @date 2021-09-10
 *
 * @copyright Copyright 2021-2023 Tuya Inc. All Rights Reserved.
 *
 */

#ifndef __TBL_LOCK_EKEYS_MGR_H__
#define __TBL_LOCK_EKEYS_MGR_H__

#include "tuya_cloud_types.h"
#include "tuya_error_code.h"
#include "tuya_smartlock_config.h"
#include "tbl_lock_comm_def.h"
#include "tbl_lock_storage.h"
#if (configCOMBINE_AUTH_ENABLE)
#include "tbl_lock_combine_auth.h"
#endif
#if (configUSE_M2M_MODULE)
#include "tuya_m2m_protocol.h"
#endif

#ifdef __cplusplus
extern "C" {
#endif

/***********************************************************************
 ********************* constant ( macro and enum ) *********************
 **********************************************************************/
typedef enum {
    RET_SUCCESS = 0,
    RET_NOT_EXIST,
    RET_REFUSE_UNIQUE_ADMIN,
} ENUM_DEL_EKEYS_RET;

typedef enum {
    //!< timeliness-used counter
    TY_OPEN_LOCK_CNT_FOREVER    = 0,
    TY_OPEN_LOCK_CNT_ONLY_ONE   = 1,
    TY_OPEN_LOCK_CNT_NONE       = 0xFF,
} ENUM_TY_OPEN_LOCK_CNT;

typedef enum {
    //!< timeliness-cycle type
    CYCLE_TYPE_NULL = 0,
    CYCLE_TYPE_BY_DAY,
    CYCLE_TYPE_BY_WEEK,
    CYCLE_TYPE_BY_MONTH,
} ENUM_CYCLE_TYPE;

typedef enum {
    ADD_ERR_NULL                = 0xFF, //!< success

    ADD_ERR_TIMEOUT             = 0,    //!< add timeout
    ADD_ERR_FAILED              = 1,    //!< add failed
    ADD_ERR_REPEAT              = 2,    //!< repeat add
    ADD_ERR_CAPACITY_FULL       = 3,    //!< ekeys capacity full
    ADD_ERR_PWD_CONTENT         = 4,    //!< pwd content[rang from 0-9] err
    ADD_ERR_PWD_LEN             = 5,    //!< pwd length err
    ADD_ERR_UNSUPPORT_TYPE      = 6,    //!< unsupport add type
    ADD_ERR_FP_BEING_ENROLL     = 7,    //!< fp is enroll ing
    ADD_ERR_NFC_BEING_BONDING   = 8,    //!< nfc card is bonding
    ADD_ERR_FACE_BEING_BONDING  = 9,    //!< faceid is bonding
    ADD_ERR_WEAK_PWD            = 0x0A, //!< weak password
    ADD_ERR_PALM_VEIN_BEING_BONDING     = 0x0B,    //!< palm vein is bonding
    ADD_ERR_FINGER_VEIN_BEING_BONDING   = 0x0C,    //!< finger vein is bonding
    ADD_ERR_IRIS_BEING_BONDING  = 0x0D,    //!< irsi is bonding
    ADD_ERR_PARAS               = 0xFE, //!< err param
} ENUM_ADD_EKEYS_ERR_RET;

typedef enum {
    OP_CODE_SUCCESS                 = ( 0 ),    //!< operate success
    OP_CODE_ERR_ACCOUNT_NOT_EXIST   = ( 1 ),    //!< operate err-user is not exist
    OP_CODE_ERR_PWDSN_CAPACITY_FULL = ( 2 ),    //!< operate err-ekeys capacity full
    OP_CODE_ERR_PWD_CONTENT         = ( 3 ),    //!< operate err-pwd content err, rang from[0-9]
    OP_CODE_ERR_PWD_LEN             = ( 4 ),    //!< operate err-pwd length parms err
    OP_CODE_ERR_PWDSN               = ( 5 ),    //!< operate err-pwd ekeys id err
    OP_CODE_ERR_INTERNAL            = ( 6 ),    //!< operate err-sdk internal err, such as flash operate
    OP_CODE_ERR_UNSUPPORT_TYPE      = ( 7 ),    //!< operate err-unsupport ekeys type
    OP_CODE_ERR_UNSUPPORT_FUNCTION  = ( 8 ),    //!< operate err-unsupport function
    OP_CODE_ERR_FP_BEING_ENROLL     = ( 9 ),    //!< operate err-fp is being enroll
    OP_CODE_ERR_NFC_BEING_BONDING   = ( 10 ),   //!< operate err-nfc is being bond
    OP_CODE_ERR_PWDSN_OCCUPY        = ( 11 ),   //!< operate err-ekeys is is already used
    OP_CODE_ERR_PARAS               = ( 12 ),   //!< operate err-param error
    OP_CODE_ERR_BUSY                = ( 13 ),   //!< operate err-busy
    OP_CODE_ERR_MEM_MALLOC          = ( 14 ),   //!< operate err-malloc failed
    OP_CODE_ERR_LOCK_ALREDY_OPENED  = ( 15 ),   //!< operate err-the doorlock is already opened
    OP_CODE_ERR_WEAK_PWD            = ( 16 ),   //!< operate err-weak password
    OP_CODE_ERR_NOT_FOUND           = ( 17 ),   //!< operate err-not exist
} ENUM_CFG_EKEYS_RET;

typedef enum {
    TMP_PWD_TYPE_CNTS  = 0x00, //!< used times effective
    TMP_PWD_TYPE_CYCLE = 0x01, //!< cycle mode effective
} ENUM_TY_TMP_PWD_TYPE;

/***********************************************************************
 ********************* struct ******************************************
 **********************************************************************/
#pragma pack(1)
typedef struct _tuya_timeliness_attr {
    UINT32_T start_time;        //!< effective start timestamp
    UINT32_T end_time;          //!< effective end timestamp
    UINT8_T  cycle_type;        //!< cycle type. 1-day 2-month 3-week
    UINT32_T cycle_data;        //!< cycle data.
    UINT8_T start_timeslot[2];  //!< effective start timeslot [Format -> hour:minutes]
    UINT8_T end_timeslot[2];    //!< effective start timeslot [Format -> hour:minutes]
} tuya_timeliness_attr;
#pragma pack()

#pragma pack(1)
typedef struct _tuya_temporary_attr {
    tuya_timeliness_attr timeliness;
    UINT8_T open_lock_cnt;
    UINT8_T pwd_len;
    UINT8_T pwd_content[16];
} tuya_temporary_attr;
#pragma pack()

/***********************************************************************
 ********************* variable ****************************************
 **********************************************************************/


/***********************************************************************
 ********************* function ****************************************
 **********************************************************************/
/**
 * @brief tbl_lock_ekeys_type_pending
 *
 * @param[in] ekeys_type: ekeys_type
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_ekeys_type_pending(ENUM_OPEN_LOCK_EKEYS_TYPE ekeys_type);

/**
 * @brief tbl_lock_ekeys_cal_store_sn_by_index
 *
 * @param[in] auth_type: auth_type
 * @param[in] sn: sn
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
UINT16_T tbl_lock_ekeys_cal_store_sn_by_index(ENUM_OPEN_LOCK_EKEYS_TYPE ekey_type, UINT16_T sn);

/**
 * @brief tbl_lock_ekeys_cal_index_by_store_sn
 *
 * @param[in] ekey_type: ekey_type
 * @param[in] store_ekeys_sn: store_ekeys_sn
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
UINT16_T tbl_lock_ekeys_cal_index_by_store_sn(ENUM_OPEN_LOCK_EKEYS_TYPE ekey_type, UINT16_T store_ekeys_sn);

/**
 * @brief tbl_lock_get_ekeys_info_by_sn
 *
 * @param[in] ekey_sn: ekey_sn
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
ekeys_store_t tbl_lock_get_ekeys_info_by_sn(UINT16_T sn);

/**
 * @brief tbl_lock_ekeys_find_unused_ekey_sn
 *
 * @param[in] ekeys_type:
 * @param[in] addr_pwd_sn:
 * @param[in] admin_stu:
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
ENUM_ADD_EKEYS_ERR_RET tbl_lock_ekeys_find_unused_ekey_sn(ENUM_OPEN_LOCK_EKEYS_TYPE ekeys_type, UINT16_T *addr_pwd_sn, UINT8_T admin_stu);

/**
 * @brief tbl_lock_ekeys_query_whether_register_by_userid
 *
 * @param[in] ekeys_type:
 * @param[in] user_id:
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
INT32_T tbl_lock_ekeys_query_whether_register_by_userid(ENUM_OPEN_LOCK_EKEYS_TYPE ekeys_type, UINT16_T user_id);

/**
 * @brief tbl_lock_ekeys_is_specified_sn_valid
 *
 * @param[in] pwd_sn: pwd_sn
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
BOOL_T tbl_lock_ekeys_is_specified_sn_valid(UINT16_T pwd_sn);

/**
 * @brief tbl_lock_ekeys_del_specified_ekey
 *
 * @param[in] pwd_sn: pwd_sn
 * @param[in] retain_unique_admin_pwd: retain_unique_admin_pwd
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
ENUM_DEL_EKEYS_RET tbl_lock_ekeys_del_specified_ekey(UINT16_T ekeys_sn, BOOL_T retain_unique_admin_pwd);

/**
 * @brief tbl_lock_update_malloc_pwdsn
 *
 * @param[in] pwd_sn: pwd_sn
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
ENUM_CFG_EKEYS_RET tbl_lock_ekeys_del_specified_ekeys_with_type(ENUM_OPEN_LOCK_EKEYS_TYPE ekey_type, UINT16_T ekeys_sn);

/**
 * @brief tbl_lock_del_ekeys_by_specified_type
 *
 * @param[in] ekeys_type: ekeys_type
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_del_ekeys_by_specified_type(ENUM_OPEN_LOCK_EKEYS_TYPE ekeys_type);

/**
 * @brief tbl_lock_del_ekeys_under_account
 *
 * @param[in] account_id: account_id
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_del_ekeys_under_account(UINT16_T account_id);

/**
 * @brief tbl_lock_ekeys_cfg_timeliness_attr_under_account
 *
 * @param[in] account_id: account_id
 * @param[in] is_admin: is_admin
 * @param[in] *attr: *attr
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_ekeys_cfg_timeliness_attr_under_account(UINT8_T account_id, BOOL_T is_admin, tuya_timeliness_attr *attr);

/**
 * @brief tbl_lock_ekeys_config_user_role
 *
 * @param[in] account_id: account_id
 * @param[in] is_admin: is_admin
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_ekeys_config_user_role(UINT8_T account_id, BOOL_T is_admin);

/**
 * @brief tbl_lock_config_ekeys_stu
 *
 * @param[in] pwd_sn:
 * @param[in] ekeys_stu:
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_config_ekeys_stu(UINT16_T pwd_sn, ENUM_FREEZE_THAW_STATE ekeys_stu);

/**
 * @brief tbl_lock_config_user_stu
 *
 * @param[in] user_id: user_id
 * @param[in] user_stu: user_stu
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_config_user_stu(UINT32_T user_id, ENUM_FREEZE_THAW_STATE user_stu);

/**
 * @brief tbl_lock_ekeys_cancel_addition_process
 *
 * @param[in] ekey_type: ekey_type
 * @param[in] *pwd_sn: *pwd_sn
 * @param[in] *account_id: *account_id
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_ekeys_cancel_addition_process(ENUM_OPEN_LOCK_EKEYS_TYPE ekey_type, UINT16_T *pwd_sn, UINT16_T *account_id);

/**
 * @brief tbl_lock_ekeys_success_add_handler
 *
 * @param[in] ekey_type: ekey_type
 * @param[in] pwdsn: pwdsn
 * @param[in] input_pwd: input_pwd
 * @param[in] input_pwd_len: input_pwd_len
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_ekeys_success_add_handler(ENUM_OPEN_LOCK_EKEYS_TYPE ekey_type, UINT16_T pwdsn, UINT64_T input_pwd, UINT8_T input_pwd_len);

/**
 * @brief tbl_lock_ekeys_whether_repeat_pending
 *
 * @param[in] ekey_type: ekey_type
 * @param[in] input_pwd: input_pwd
 * @param[in] input_pwd_len: input_pwd_len
 * @param[in] *ekeys_index: *ekeys_index
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_ekeys_whether_repeat_pending(ENUM_OPEN_LOCK_EKEYS_TYPE ekey_type, UINT64_T input_pwd, UINT8_T input_pwd_len, UINT16_T *ekeys_index);

/**
 * @brief tbl_smartlock_settings_add_open_lock_mode
 *
 * @param[in]
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
ENUM_ADD_EKEYS_ERR_RET tbl_lock_ekeys_add_ekeys_handler(ENUM_OPEN_LOCK_EKEYS_TYPE ekeys_type, UINT16_T *pwd_sn, ekeys_store_t *p_pwd_data, tuya_timeliness_attr *p_pwd_timeness_attr);

/**
 * @brief tbl_lock_ekeys_cancel_local_addition_ekeys
 *
 * @param[in] retain_type: retain_type
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_ekeys_cancel_local_addition_ekeys(VOID_T);

/**
 * @brief tbl_smartlock_settings_get_enrolled_admin_count
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
UINT16_T tbl_lock_ekeys_get_enrolled_admin_count(VOID_T);

/**
 * @brief tbl_lock_ekeys_ekeys_match_directly
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
INT32_T tbl_lock_ekeys_ekeys_match_directly(ENUM_OPEN_LOCK_EKEYS_TYPE ekey_type, UINT64_T ekey_content, UINT8_T ekey_content_len, UINT16_T *ekey_index);

/**
 * @brief tbl_lock_traverse_expire_unused_ekeys_then_delete
 *
 * @param[in] now_timestamp: now_timestamp
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_traverse_expire_unused_ekeys_then_delete(UINT32_T now_timestamp);

/**
 * @brief tbl_lock_ekeys_get_attribute_stu
 *
 * @param[in] index: index
 *
 * @return OPRT_OK on success. Others on error, please refer to enum TYSL_EKEYS_ATTR_ERR_CODE
 */
TYSL_EKEYS_ATTR_ERR_CODE tbl_lock_ekeys_get_attribute_stu(INT32_T index);

/**
 * @brief tbl_lock_ekeys_add_temporary_pwd
 *
 * @param[in] stu_type: 0: used times effective or freeze   1: cycle mode effective or effect

 *
 * @return OPRT_OK on success. Others on error, please refer to enum TYSL_EKEYS_ATTR_ERR_CODE
 */
ENUM_CFG_EKEYS_RET tbl_lock_ekeys_add_temporary_pwd(tuya_temporary_attr *p_attr, UINT16_T *pwd_sn, UINT8_T stu_type, UINT16_T cloud_sn);

#if (DEV_ROLE_AS_FITTING)
/**
 * @brief tbl_lock_ekeys_get_slave_id
 *
 * @param[in] ekeys_sn:
 * @param[in] *slave_id:
 *
 * @return OPRT_OK on success. Others on error, please refer to enum TYSL_EKEYS_ATTR_ERR_CODE
 */
OPERATE_RET tbl_lock_ekeys_get_slave_id(UINT16_T ekeys_sn, UINT16_T *slave_id);

/**
 * @brief tbl_lock_del_ekeys_under_slave_id
 *
 * @param[in] slave_id: slave_id
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_del_ekeys_under_slave_id(UINT16_T slave_id);

#endif

#if (TUYA_M2M_TEMPORARY_PWD_ENABLE)
/**
 * @brief tbl_lock_ekeys_pull_temporary_pwd_from_cloud_handler
 *
 * @param[in] remote_pwd:
 *
 * @return OPRT_OK on success. Others on error, please refer to enum TYSL_EKEYS_ATTR_ERR_CODE
 */
ENUM_CFG_EKEYS_RET tbl_lock_ekeys_pull_temporary_pwd_from_cloud_handler(temporary_pwd_info_t *remote_pwd);
#endif

/**
 * @brief tbl_lock_ekeys_free_all_malloc_pwdsn
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbl_lock_ekeys_free_all_malloc_pwdsn(VOID);


#ifdef __cplusplus
}
#endif

#endif /* __TBL_LOCK_EKEYS_MGR_H__ */

