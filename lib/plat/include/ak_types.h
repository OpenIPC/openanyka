// SPDX-License-Identifier: MIT
/*
 * The interface of Anyka's AK3918AV130 libraries, as programs built for the
 * SDK expect it: the declarations of the SDK's ak_types.h without its comments.
 *
 * Copyright (C) 2006 Anyka (GuangZhou) Software Technology Co., Ltd.
 */
#ifndef __AK_TYPES_H__
#define __AK_TYPES_H__

#include <stdint.h>
#include <stddef.h>

typedef    uint8_t                  AK_U8;
typedef    char                     AK_CHAR;
typedef    uint16_t                 AK_U16;
typedef    uint32_t                 AK_U32;
typedef    double                   AK_DOUBLE;
#ifdef _MSC_VER
typedef    unsigned __int64         AK_U64;
#else
typedef    uint64_t                 AK_U64;
#endif
typedef    int8_t                   AK_S8;
typedef    int16_t                  AK_S16;
typedef    int32_t                  AK_S32;
#ifdef _MSC_VER
typedef    __int64                  AK_S64;
#else
typedef    int64_t                  AK_S64;
#endif
typedef    void                     AK_VOID;
typedef    volatile uint32_t        AK_UINT32;
typedef     uintptr_t               AK_HANDLE;

#define    AK_U8_MAX             ((AK_U8)0xff)
#define    AK_U16_MAX            ((AK_U16)0xffff)
#define    AK_U32_MAX            ((AK_U32)0xffffffff)
#define    AK_U64_MAX            ((AK_U64)0xffffffffffffffff)
#define    AK_S8_MIN             ((AK_S8)(-127-1))
#define    AK_S8_MAX             ((AK_S8)127)
#define    AK_S16_MIN            ((AK_S16)(-32767L-1L))
#define    AK_S16_MAX            ((AK_S16)(32767L))
#define    AK_S32_MIN            ((AK_S32)(-2147483647L-1L))
#define    AK_S32_MAX            ((AK_S32)(2147483647L))
#define    AK_S64_MIN            ((AK_S64)(-9223372036854775807LL-1LL))
#define    AK_S64_MAX            ((AK_S64)(9223372036854775807LL))

#define AK_VOID                  void

typedef    uint8_t              AK_BOOL;
#define AK_FALSE                (0)
#define AK_TRUE                 (1)

#define AK_EMPTY

#endif
