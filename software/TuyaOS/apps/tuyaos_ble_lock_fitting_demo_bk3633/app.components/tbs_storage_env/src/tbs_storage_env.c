/**
 * @file tbs_storage_env.c
 * @brief This is tbs_storage_env file
 * @version 1.0
 * @date 2021-09-10
 *
 * @copyright Copyright 2021-2023 Tuya Inc. All Rights Reserved.
 *
 */

#include "tbs_storage_env.h"
#include "tal_memory.h"
#include "tal_log.h"
#include "tal_util.h"
#if (TBS_ENV_STORAGE_EXTERNAL_FLASH)
#include "tdl_lock_port.h"
#else
#include "tal_flash.h"
#endif

/***********************************************************************
 ********************* constant ( macro and enum ) *********************
 **********************************************************************/
#define env_log_err(...)                TAL_PR_INFO(__VA_ARGS__)

#if (TBS_LOCK_LOG_ENABLE)
#define env_log(...)                    TAL_PR_INFO(__VA_ARGS__)
#define env_log_hexdump(...)            TAL_PR_HEXDUMP_INFO(__VA_ARGS__)
#else
#define env_log(...)
#define env_log_hexdump(...)
#endif

#define ENV_LB_BITMAP_BYTES             ( 6 )   //!< support max STORAGE_LOGIC_BLOCK_NUMS: 38 (( STORAGE_LOGIC_BLOCK_NUMS >> 3) + 1)

// LB-> logic block
// PB-> phy block
/* if Flash address is equal to start address of the row */
#define ENV_WRITE_ADDR_MUST_EQUAL_TO_BLOCK_START_ADDR  ( 0 )

/***********************************************************************
 ********************* struct ******************************************
 **********************************************************************/


/***********************************************************************
 ********************* variable ****************************************
 **********************************************************************/
/* if bitmap = 0, means data in original sector, write to the backup sector */
/* if bitmap = 1, means data in backup sector, write to the original sector */
STATIC UINT8_T blocks_bitmap[ENV_LB_BITMAP_BYTES] = {0};

STATIC UINT32_T env_lb_size;                    //(FLASH_SECTOR_SIZE - SIZEOF(env_page_info_t));
STATIC UINT32_T page_info_addr;                 //(FLASH_SECTOR_SIZE - SIZEOF(env_page_info_t));
STATIC UINT16_T env_pb_store_len_word_offset;   //( (FLASH_SECTOR_SIZE >> 2) -3 );
STATIC UINT16_T env_pb_store_seq_word_offset;   //( (FLASH_SECTOR_SIZE >> 2) -2 );
STATIC UINT16_T env_pb_store_crc_word_offset;   //( (FLASH_SECTOR_SIZE >> 2) -1 );

STATIC UINT32_T env_flash_base_absolute_addr;   // STORAGE_DEV_INFO_BASE_ADDR;   //!< flash memory base addr  (absolute addr)
STATIC UINT32_T env_flash_size_power_of_2;      // FLASH_SECTOR_SIZE_POWER_OF_2;
STATIC UINT32_T env_flash_sector_size;          // FLASH_SECTOR_SIZE;
STATIC UINT8_T env_flash_logic_block_nums;      // STORAGE_LOGIC_BLOCK_NUMS;

/***********************************************************************
 ********************* function ****************************************
 **********************************************************************/
STATIC UINT32_T env_pb_addr_calculate(UINT32_T pb)
{
    return env_flash_base_absolute_addr + (pb << env_flash_size_power_of_2);
}

STATIC VOID_T* env_malloc(CONST size_t size)
{
    UINT8_T *ptr = tal_malloc(size);

    if (ptr) {
        memset(ptr, 0x0, size);
    }

    return ptr;
}

STATIC VOID_T env_free(VOID_T* ptr)
{
    if (ptr != NULL) {
        tal_free(ptr);
    }
}

#if (!TBS_ENV_STORAGE_EXTERNAL_FLASH)
STATIC INT32_T env_flash_erase_sector(UINT32_T addr)
{
    env_log("env flash erase addr=[%x]", addr);
    return tal_flash_erase(addr, env_flash_sector_size);
}

STATIC INT32_T env_flash_read(UINT32_T addr, UINT8_T *buf, UINT32_T size)
{
    env_log("env flash read addr=[%x]", addr);
    return tal_flash_read(addr, buf, size);
}

STATIC INT32_T env_flash_write(UINT32_T addr, UINT8_T *buf, UINT32_T size)
{
    env_log("env flash write addr=[%x]", addr);
    return tal_flash_write(addr, buf, size);
}
#else
STATIC INT32_T env_flash_erase_sector(UINT32_T addr)
{
    env_log("env flash erase addr=[%x]", addr);
    return tdl_sflash_ops.sector_erase(addr, env_flash_sector_size);
}

STATIC INT32_T env_flash_read(UINT32_T addr, UINT8_T *buf, UINT32_T size)
{
    env_log("env flash read addr=[%x]", addr);
    return tdl_sflash_ops.buffer_read(addr, buf, size);
}

STATIC INT32_T env_flash_write(UINT32_T addr, UINT8_T *buf, UINT32_T size)
{
    env_log("env flash write addr=[%x]", addr);
    return tdl_sflash_ops.buffer_write(addr, buf, size);
}
#endif

STATIC UINT32_T env_get_cur_block_phyaddr(uint16_t block, uint16_t offset)
{
    UINT32_T logic_block = (block << 1);
    UINT32_T addr;

    if (blocks_bitmap[block >> 3] & (1 << (block&0x07))) {
        logic_block += 1;
    }

    addr = env_pb_addr_calculate(logic_block) + offset;
    env_log("env get cur block phyaddr=[%x]", addr);
    return addr;
}

STATIC UINT32_T env_get_nxt_block_phyaddr(uint16_t block, uint16_t offset)
{
    UINT32_T logic_block = (block << 1);
    UINT32_T addr;

    if ((blocks_bitmap[block >> 3] & (1 << (block&0x07))) == 0) {
        logic_block += 1;
    }

    addr = env_pb_addr_calculate(logic_block) + offset;
    env_log("env get nxt block phyaddr->[%x]", addr);
    return addr;
}

STATIC INT32_T env_check_available_block(UINT8_T *buf, uint16_t block_index)
{
    UINT32_T *buf1;
    UINT32_T block1_num = 0, block2_num = 0;
    UINT8_T block1_len_ok = 1, block2_len_ok = 1;
    UINT8_T block1_crc_ok = 0, block2_crc_ok = 0;
    UINT32_T space, crc32;
    INT32_T swap = 0;

    buf1 = (UINT32_T *)buf;
    if (env_flash_read(env_pb_addr_calculate(block_index), buf, env_flash_sector_size)) {
        return -1;
    }

    space = buf1[env_pb_store_len_word_offset];
    crc32 = buf1[env_pb_store_crc_word_offset];
    if (space == 0 || space > env_flash_sector_size) {
        block1_len_ok = 0;
    } else if (tal_util_crc32(buf, space, NULL) == crc32) {
        block1_crc_ok = 1;
        block1_num = buf1[env_pb_store_seq_word_offset];
    }

    if (env_flash_read(env_pb_addr_calculate(block_index+1), buf, env_flash_sector_size)) {
        return -1;
    }

    space = buf1[env_pb_store_len_word_offset];
    crc32 = buf1[env_pb_store_crc_word_offset];
    if (space == 0 || space > env_flash_sector_size)
        block2_len_ok = 0;
    else if (tal_util_crc32(buf, space, NULL) == crc32) {
        block2_crc_ok = 1;
        block2_num = buf1[env_pb_store_seq_word_offset];
    }

    // TODO: block num = 0xFFFFFFFF->1
    env_log("b1, crc->[%x] seq->[%d]; ", block1_crc_ok, block1_num);
    env_log("b2, crc->[%x] seq->[%d]", block2_crc_ok, block2_num);
    if ((block1_len_ok == 0) && (block2_len_ok == 0)) {
        swap = -1;
    } else if ((block1_crc_ok == 0) && (block2_crc_ok == 0)) {
        swap = -1;
    } else if ((block1_crc_ok == 0) && (block2_crc_ok == 1)) {
        swap = 1;
    } else if ((block1_crc_ok == 1) && (block2_crc_ok == 1)) {
        if (block1_num < block2_num) {
            swap = 1;
        }
    }

    return swap;
}

STATIC UINT32_T env_get_block_used_space(UINT32_T space)
{
#if (FSTORAGE_USED_TYPE == FSTORAGE_USED_ENV)
    (VOID_T)(space);
    return env_lb_size;
#elif (FSTORAGE_USED_TYPE == FSTORAGE_USED_PAGE)
    if (space > env_lb_size) {
        space = env_lb_size;
        env_log("Error!!!! FSTORAGE_USED_PAGE, block used space can't over env_lb_size");
    }

    return space;
#endif
}

OPERATE_RET tbs_storge_env_read_data(UINT32_T ReadAddr, UINT8_T *pBuffer, UINT32_T NumByteToRead)
{
    uint16_t logic_block_index;
    UINT32_T i;
    UINT32_T walking_offset, offset=0, buf_offset=0;
    UINT32_T phy_addr;

    logic_block_index = (ReadAddr / env_lb_size);
    walking_offset = (ReadAddr % env_lb_size);
    offset = walking_offset;
    for (i=0; i<NumByteToRead; i++) {
        walking_offset++;
        if (walking_offset >= env_lb_size) {
            phy_addr = env_get_cur_block_phyaddr(logic_block_index, offset);
            if (env_flash_read(phy_addr, &(pBuffer[buf_offset]), (walking_offset-offset))) {
                return OPRT_COM_ERROR;
            }

            logic_block_index += 1;
            buf_offset += (walking_offset - offset);
            offset = 0;
            walking_offset = 0;
        }
    }

    if (walking_offset > 0) {
        phy_addr = env_get_cur_block_phyaddr(logic_block_index, offset);
        if (env_flash_read(phy_addr, &(pBuffer[buf_offset]), (walking_offset-offset))) {
            return OPRT_COM_ERROR;
        }
    }

    return OPRT_OK;
}

OPERATE_RET tbs_storge_env_write_data(UINT32_T WriteAddr, UINT8_T *pBuffer, UINT32_T NumByteToWrite, UINT32_T block_used_space)
{
    UINT8_T *buf = NULL;
    UINT32_T *buf1 = NULL;
    uint16_t logic_block_index;
    UINT32_T i, crc;
    UINT32_T walking_offset, offset=0, buf_offset=0;
    UINT32_T cur_block_phyaddr, nxt_block_phyaddr;
    //UINT32_T used_space = (is_full_used) ? (env_lb_size) : (block_used_space);
    UINT32_T used_space = env_get_block_used_space(block_used_space);

    logic_block_index = (WriteAddr / env_lb_size);
    walking_offset = (WriteAddr % env_lb_size);
    offset = walking_offset;

    buf = (UINT8_T *)env_malloc(env_flash_sector_size);
    if (buf == NULL) {
        env_log_err("env malloc err!!! no enough heap");
        return OPRT_COM_ERROR;
    }

    buf1 = (UINT32_T *)buf;
    for (i=0; i<NumByteToWrite; i++) {
        walking_offset++;
        if (walking_offset >= env_lb_size) {
            cur_block_phyaddr = env_get_cur_block_phyaddr(logic_block_index, 0);
            nxt_block_phyaddr = env_get_nxt_block_phyaddr(logic_block_index, 0);
            if (env_flash_read(cur_block_phyaddr, buf, env_flash_sector_size)) {
                env_free(buf);
                return OPRT_COM_ERROR;
            }

            memcpy(&(buf[offset]), &(pBuffer[buf_offset]), (walking_offset-offset));
            buf1[env_pb_store_len_word_offset] = used_space;
            buf1[env_pb_store_seq_word_offset] += 1;
            crc = tal_util_crc32(buf, used_space, NULL);
            buf1[env_pb_store_crc_word_offset] = crc;
            env_log("env write, phyaddr->[%x] crc->[%x] seq->[%d] space=[%d]", nxt_block_phyaddr, crc, buf1[env_pb_store_seq_word_offset], used_space);
            if (env_flash_erase_sector(nxt_block_phyaddr)) {
                env_free(buf);
                return OPRT_COM_ERROR;
            }

#if (ENV_WRITE_ADDR_MUST_EQUAL_TO_BLOCK_START_ADDR == 1)
            if (env_flash_write(nxt_block_phyaddr, buf, used_space+SIZEOF(env_page_info_t))) {
                env_free(buf);
                return OPRT_COM_ERROR;
            } else {
                blocks_bitmap[logic_block_index >> 3] ^= (1 << (logic_block_index&0x07));
            }
#else
            if (env_flash_write(nxt_block_phyaddr, buf, used_space)) {
                env_free(buf);
                return OPRT_COM_ERROR;
            } else if (env_flash_write(nxt_block_phyaddr+page_info_addr, &buf[page_info_addr], SIZEOF(env_page_info_t))) {
                env_free(buf);
                return OPRT_COM_ERROR;
            } else {
                blocks_bitmap[logic_block_index >> 3] ^= (1 << (logic_block_index&0x07));
            }
#endif

            logic_block_index += 1;
            buf_offset += (walking_offset - offset);
            offset = 0;
            walking_offset = 0;
        }
    }

    if (walking_offset > 0) {
        cur_block_phyaddr = env_get_cur_block_phyaddr(logic_block_index, 0);
        nxt_block_phyaddr = env_get_nxt_block_phyaddr(logic_block_index, 0);
        if (env_flash_read(cur_block_phyaddr, buf, env_flash_sector_size)) {
            env_free(buf);
            return OPRT_COM_ERROR;
        }

        memcpy(&(buf[offset]), &(pBuffer[buf_offset]), (walking_offset-offset));
        buf1[env_pb_store_len_word_offset] = used_space;
        buf1[env_pb_store_seq_word_offset] += 1;
        crc = tal_util_crc32(buf, used_space, NULL);
        buf1[env_pb_store_crc_word_offset] = crc;
        env_log("env write, phyaddr->[%x] crc->[%x] seq->[%d] space=[%d]", nxt_block_phyaddr, crc, buf1[env_pb_store_seq_word_offset], used_space);
        if (env_flash_erase_sector(nxt_block_phyaddr)) {
            env_free(buf);
            return OPRT_COM_ERROR;
        }

#if (ENV_WRITE_ADDR_MUST_EQUAL_TO_BLOCK_START_ADDR == 1)
        if (env_flash_write(nxt_block_phyaddr, buf, used_space+SIZEOF(env_page_info_t))) {
            env_free(buf);
            return OPRT_COM_ERROR;
        } else {
            blocks_bitmap[logic_block_index >> 3] ^= (1 << (logic_block_index&0x07));
        }
#else
        if (env_flash_write(nxt_block_phyaddr, buf, used_space)) {
            env_free(buf);
            return OPRT_COM_ERROR;
        } else if (env_flash_write(nxt_block_phyaddr+page_info_addr, &buf[page_info_addr], SIZEOF(env_page_info_t))) {
            env_free(buf);
            return OPRT_COM_ERROR;
        } else {
            blocks_bitmap[logic_block_index >> 3] ^= (1 << (logic_block_index&0x07));
        }
#endif
    }

    env_free(buf);
    return OPRT_OK;
}

OPERATE_RET tbs_storge_env_init(env_desc_info_t *env_info)
{
    UINT8_T *buf = NULL;
    UINT16_T nums = 0;
    INT32_T check_ret = 0;

    if (env_info->env_sector_size != 0x200 && \
        env_info->env_sector_size != 0x400 && \
        env_info->env_sector_size != 0x1000 && \
        env_info->env_sector_size != 0x2000) {
        return OPRT_INVALID_PARM;
    }

    env_lb_size      = (env_info->env_sector_size - SIZEOF(env_page_info_t));
    page_info_addr   = (env_info->env_sector_size - SIZEOF(env_page_info_t));

    env_pb_store_len_word_offset    = ((env_info->env_sector_size >> 2) -3);
    env_pb_store_seq_word_offset    = ((env_info->env_sector_size >> 2) -2);
    env_pb_store_crc_word_offset    = ((env_info->env_sector_size >> 2) -1);

    env_flash_base_absolute_addr    = env_info->env_flash_base_addr;    //!< flash memory base addr  (absolute addr)
    env_flash_size_power_of_2       = env_info->env_sector_size_power_of_2;
    env_flash_sector_size           = env_info->env_sector_size;
    env_flash_logic_block_nums      = env_info->env_sector_logic_nums;

    buf = (UINT8_T *)env_malloc(env_flash_sector_size);
    if (buf == NULL) {
        return OPRT_COM_ERROR;
    }

    for (nums=0; nums<env_flash_logic_block_nums; nums++) {
        check_ret = env_check_available_block(buf, (nums<<1));

        if (check_ret == 0) {
            blocks_bitmap[nums >> 3] &= ~(1 << (nums&0x07));
        } else if (check_ret == 1) {
            blocks_bitmap[nums >> 3] |= (1 << (nums&0x07));
        } else {
            blocks_bitmap[nums >> 3] &= ~(1 << (nums&0x07));
            env_log("env block is clean, unused");
        }
    }

    env_free(buf);
    return OPRT_OK;
}

