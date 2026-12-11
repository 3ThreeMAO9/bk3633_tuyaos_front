/**
 * @file tbs_storage_env.h
 * @brief This is tbs_storage_env file
 * @version 1.0
 * @date 2021-09-10
 *
 * @copyright Copyright 2021-2023 Tuya Inc. All Rights Reserved.
 *
 */

#ifndef __TBS_STORAGE_ENV_H__
#define __TBS_STORAGE_ENV_H__

#include "tuya_cloud_types.h"
#include "tuya_error_code.h"
#include "tal_memory.h"

#ifdef __cplusplus
extern "C" {
#endif

/***********************************************************************
 ********************* constant ( macro and enum ) *********************
 **********************************************************************/
/* Flash storage policy
   * env    - means linear storage space
   * page   - based page/block
   * @note : only choose one
  */
#define FSTORAGE_USED_ENV         ( 1 )
#define FSTORAGE_USED_PAGE        ( 2 )
#define FSTORAGE_USED_TYPE        ( FSTORAGE_USED_ENV )

/**@brief   Default flash config, need modify by chip platform.. */
#define DEFAULT_FLASH_SECTOR_SIZE                   ( 4096 )    /* sector size */
#define DEFAULT_FLASH_SECTOR_SIZE_POWER_OF_2        ( 12 )      /* 2^n = FLASH_SECTOR_SIZE */
#define DEFAULT_STORAGE_DEV_INFO_BASE_ADDR          ( 0x6C000 )
#define DEFAULT_STORAGE_LOGIC_BLOCK_NUMS            ( 2 )       /* total 2*STORAGE_LOGIC_BLOCK_NUMS sectors: 2块=16KB, 数据容量 2*4084B */

/***********************************************************************
 ********************* struct ******************************************
 **********************************************************************/
/**@brief   env describe structure. */
#pragma pack(1)
typedef struct {
    UINT32_T env_sector_size;            //!< per block size, in byte
    UINT8_T  env_sector_size_power_of_2; //!< per block size equal to 2^n
    UINT32_T env_flash_base_addr;        //!< flash memory base addr
    UINT8_T env_sector_logic_nums;       //!< env logic nums, total 2*env_logic_size
} env_desc_info_t;
#pragma pack()

/**@brief   Flash block/page info structure. */
#pragma pack(1)
typedef struct {
    UINT32_T size;  //!< per block/page used space
    UINT32_T sn;    //!< write seq number
    UINT32_T crc32; //!< vaild storage data crc32 val
} env_page_info_t;
#pragma pack()

/***********************************************************************
 ********************* variable ****************************************
 **********************************************************************/


/***********************************************************************
 ********************* function ****************************************
 **********************************************************************/

/**
 * @brief tbs_storge_env_init
 *
 * @param[in] param: none
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbs_storge_env_init(env_desc_info_t *env_info);

/**
 * @brief tbs_storge_env_read_data
 *
 * @param[in] ReadAddr: based env virtual/logic address
 * @param[in] pBuffer: read data buff point
 * @param[in] NumByteToRead: raed data sizes
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbs_storge_env_read_data(UINT32_T ReadAddr, UINT8_T *pBuffer, UINT32_T NumByteToRead);

/**
 * @brief tbs_storge_env_write_data
 *
 * @param[in] WriteAddr: WriteAddr
 * @param[in] *pBuffer: *pBuffer
 * @param[in] NumByteToWrite: NumByteToWrite
 * @param[in] block_used_space: block_used_space
 *
 * @return OPRT_OK on success. Others on error, please refer to tuya_error_code.h
 */
OPERATE_RET tbs_storge_env_write_data(UINT32_T WriteAddr, UINT8_T *pBuffer, UINT32_T NumByteToWrite, UINT32_T block_used_space);


#ifdef __cplusplus
}
#endif

#endif /* __TBS_STORAGE_ENV_H__ */

