// SPDX-License-Identifier: MIT
/*
 * The interface of Anyka's AK3918AV130 libraries, as programs built for the
 * SDK expect it: the declarations of the SDK's ak_uuid.h without its comments.
 */
#ifndef _AK_UUID_H_
#define _AK_UUID_H_

#include "ak_common.h"

enum ak_uuid_error_type
{
    ERROR_UUID_INVALID_ARG  = (MODULE_ID_UUID << 24) + 0,
    ERROR_UUID_GLOBAL_ID_ZERO,
    ERROR_UUID_UNWRITABLE,
    ERROR_UUID_OTHERS ,
    ERROR_UUID_DEV_NOT_OPENED,
    ERROR_UUID_DEV_NOT_EXISTED,
    ERROR_UUID_DEV_ALREADY_OPENED,
    ERROR_UUID_UNKNOW
};

int ak_uuid_open(void);

int ak_uuid_close(void);

int ak_uuid_get_global_id(unsigned char** buf);

int ak_uuid_get_global_id_length(int* length);

const char* ak_uuid_get_version(void);

#endif
