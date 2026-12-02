//
// Created by qianh on 2019/8/16.
//

#ifndef __FPE_CONFIG_H__
#define __FPE_CONFIG_H__

#include "tal_log.h"
#include "tal_memory.h"

#define FPE_RADIX                 ( 10 )
//#define FPE_LOG_PRINT

#if (FPE_LOG_PRINT)
#define fpe_log(...)            TAL_PR_INFO(__VA_ARGS__)
#endif

#define fpe_calloc(n, size)     tal_malloc(n*size)
#define fpe_malloc(size)        tal_malloc(size)
#define fpe_free(ptr)           tal_free(ptr)

#endif //__FPE_CONFIG_H__
