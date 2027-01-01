// SPDX-License-Identifier: MIT
/* libplat_uuid/ak_uuid.c: reconstructed from the machine code of Anyka's AK3918AV130
 * libplat_uuid, which is published without its source.
 */
#include "ak_log.h"
#include "ak_uuid.h"
#include "ak_common.h"
#include "ak_mem.h"
#include <stddef.h>
#include "ak_uuid_wr.h"

static int parse_error_type(int error);
int ak_uuid_open(void);
int ak_uuid_close(void);
int ak_uuid_get_global_id(unsigned char **buf);
int ak_uuid_get_global_id_length(int *length);
int ak_uuid_get_custom_id_length(int *length);
int ak_uuid_get_custom_id(unsigned char **buf);
int ak_uuid_set_custom_id(unsigned char *buf, int buf_len);
const char *ak_uuid_get_version(void);

static int uuid_open_flag;
static unsigned char *global_id_buf;
static unsigned char *custom_id_buf;
static int global_length;
static int custom_length;
static const char path[11];
extern int osal_uuid_open(const char *path);
extern int osal_uuid_get_global_length(int *length);
extern int osal_uuid_get_custom_length(int *length);
static int parse_error_type(int error);
extern int osal_uuid_close(void);
extern int osal_uuid_get_global_id(void *buf);
extern int osal_uuid_get_custom_id(void *buf);
extern int osal_uuid_set_custom_id(const void *buf);
static const char uuid_version[21];

/* SDK ak_uuid.o .rodata+0x24 (11 bytes) and .rodata+0xd8 (21 bytes). */
static const char path[11] = "/dev/efuse";
static const char uuid_version[21] = "libplat_uuid V2.0.01";
/* SDK ak_uuid.o .data. */
static int global_length = -1;
static int custom_length = -1;
/* SDK ak_uuid.o .bss. */
static int uuid_open_flag;
static unsigned char *global_id_buf;
static unsigned char *custom_id_buf;

/* Map an osal_uuid_* error code (-1..-4) to the public ak_uuid error codes. */
static int parse_error_type(int error)
{
    switch (error) {
    case -1:
        ak_print(MODULE_ID_UUID, LOG_LEVEL_ERROR,
                 "[%s:%d] ak_uuid param error\n", __func__, 52);
        return ERROR_UUID_INVALID_ARG;
    case -2:
        ak_print(MODULE_ID_UUID, LOG_LEVEL_ERROR,
                 "[%s:%d] ak_uuid global id is zero\n", __func__, 55);
        return ERROR_UUID_GLOBAL_ID_ZERO;
    case -3:
        ak_print(MODULE_ID_UUID, LOG_LEVEL_ERROR,
                 "[%s:%d] ak_uuid custom id  unwritable\n", __func__, 58);
        return ERROR_UUID_UNWRITABLE;
    case -4:
        ak_print(MODULE_ID_UUID, LOG_LEVEL_ERROR,
                 "[%s:%d] ak_uuid other error\n", __func__, 61);
        return ERROR_UUID_OTHERS;
    default:
        return ERROR_UUID_UNKNOW;
    }
}

int ak_uuid_open(void)
{
    int ret;

    if (uuid_open_flag != 0) {
        ak_print(MODULE_ID_UUID, LOG_LEVEL_ERROR,
                 "[%s:%d] uuid dev already opened\n", __func__, 79);
        return ERROR_UUID_DEV_ALREADY_OPENED;
    }

    if (osal_uuid_open(path) != 0) {
        ak_print(MODULE_ID_UUID, LOG_LEVEL_ERROR,
                 "[%s:%d] ak_uuid open  failed\n", __func__, 86);
        return ERROR_UUID_DEV_NOT_EXISTED;
    }

    /* vendor bug: the later failure paths leave the device open and flagged */
    uuid_open_flag = 1;

    ret = osal_uuid_get_global_length(&global_length);
    if (ret != 0)
        return parse_error_type(ret);

    global_id_buf = ak_mem_alloc_(MODULE_ID_UUID, global_length,
                                  __FUNCTION__, ak_get_os_timestamp());
    if (global_id_buf == NULL) {
        ak_print(MODULE_ID_UUID, LOG_LEVEL_NOTICE,
                 "[%s:%d] malloc global_id_buf failed,global_id_buf is NULL\n",
                 __func__, 103);
        return -1;
    }

    ret = osal_uuid_get_custom_length(&custom_length);
    if (ret != 0)
        return parse_error_type(ret);

    if (custom_length == 0) {
        ak_print(MODULE_ID_UUID, LOG_LEVEL_NOTICE,
                 "[%s:%d] custom length = %d,no custom part, \n",
                 __func__, 115, custom_length);
    } else if (custom_length > 0) {
        custom_id_buf = ak_mem_alloc_(MODULE_ID_UUID, custom_length,
                                      __FUNCTION__, ak_get_os_timestamp());
        if (custom_id_buf == NULL) {
            ak_print(MODULE_ID_UUID, LOG_LEVEL_NOTICE,
                     "[%s:%d] malloc custom_id_buf failed,custom_id_buf is NULL\n",
                     __func__, 122);
            return -1;
        }
    }

    return 0;
}

int ak_uuid_close(void)
{
	int ret = 0;

	if (uuid_open_flag != 1) {
		ak_print(0x20, 1, "[%s:%d] uuid dev not open\n", __func__, 140);
		return 0x20000004;
	}
	if (osal_uuid_close() != 0) {
		ak_print(0x20, 1, "[%s:%d] ak_uuid dev close failed\n", __func__, 146);
		ret = 0x20000004;
	}
	if (global_id_buf != NULL) {
		ak_mem_free(global_id_buf);
		global_id_buf = NULL;
	}
	if (custom_id_buf != NULL) {
		ak_mem_free(custom_id_buf);
		custom_id_buf = NULL;
	}
	uuid_open_flag = 0;
	return ret;
}

int ak_uuid_get_global_id(unsigned char **buf)
{
	int err;
	int ret = 0;

	if (buf == NULL) {
		ak_print(0x20, 1, "[%s:%d] buf address is NULL\n", __func__, 172);
		return 0x20000000;
	}
	if (uuid_open_flag == 0) {
		ak_print(0x20, 1, "[%s:%d] ak_uuid dev not open\n", __func__, 177);
		return 0x20000005;
	}
	err = osal_uuid_get_global_id(global_id_buf);
	if (err != 0)
		ret = parse_error_type(err);
	*buf = global_id_buf;
	return ret;
}

int ak_uuid_get_global_id_length(int *length)
{
	int err;

	if (length == NULL) {
		ak_print(MODULE_ID_UUID, LOG_LEVEL_ERROR,
			 "[%s:%d] length is NULL\n", __func__, 198);
		return ERROR_UUID_INVALID_ARG;
	}
	if (uuid_open_flag == 0) {
		ak_print(MODULE_ID_UUID, LOG_LEVEL_ERROR,
			 "[%s:%d] ak_uuid dev not open\n", __func__, 203);
		/* stock returns 0x20000005, not ERROR_UUID_DEV_NOT_OPENED (0x20000004) */
		return ERROR_UUID_DEV_NOT_EXISTED;
	}
	err = osal_uuid_get_global_length(length);
	if (err != 0)
		return parse_error_type(err);
	return 0;
}

int ak_uuid_get_custom_id_length(int *length)
{
	int err;

	if (length == NULL) {
		ak_print(MODULE_ID_UUID, LOG_LEVEL_ERROR,
			 "[%s:%d] length is NULL\n", __func__, 224);
		return ERROR_UUID_INVALID_ARG;
	}
	if (uuid_open_flag == 0) {
		ak_print(MODULE_ID_UUID, LOG_LEVEL_ERROR,
			 "[%s:%d] ak_uuid dev not open\n", __func__, 229);
		/* stock returns 0x20000005, not ERROR_UUID_DEV_NOT_OPENED (0x20000004) */
		return ERROR_UUID_DEV_NOT_EXISTED;
	}
	err = osal_uuid_get_custom_length(length);
	if (err != 0)
		return parse_error_type(err);
	return 0;
}

int ak_uuid_get_custom_id(unsigned char **buf)
{
	int err;
	int ret = 0;

	if (buf == NULL) {
		ak_print(0x20, 1, "[%s:%d] buf address is  NULL\n", __func__, 250);
		return 0x20000000;
	}
	if (uuid_open_flag == 0) {
		ak_print(0x20, 1, "[%s:%d] ak_uuid dev not open\n", __func__, 255);
		return 0x20000005;
	}
	err = osal_uuid_get_custom_id(custom_id_buf);
	if (err != 0)
		ret = parse_error_type(err);
	*buf = custom_id_buf;
	return ret;
}

int ak_uuid_set_custom_id(unsigned char *buf, int buf_len)
{
	int err;

	if (buf == NULL) {
		ak_print(MODULE_ID_UUID, LOG_LEVEL_ERROR,
			 "[%s:%d] buf is NULL\n", __func__, 279);
		return ERROR_UUID_INVALID_ARG;
	}
	if (uuid_open_flag == 0) {
		ak_print(MODULE_ID_UUID, LOG_LEVEL_ERROR,
			 "[%s:%d] ak_uuid dev not open\n", __func__, 284);
		/* stock returns "not existed" here, not ERROR_UUID_DEV_NOT_OPENED */
		return ERROR_UUID_DEV_NOT_EXISTED;
	}
	if (custom_length != buf_len) {
		ak_print(MODULE_ID_UUID, LOG_LEVEL_ERROR,
			 "set custom buf length should be %d\n", custom_length);
		return ERROR_UUID_INVALID_ARG;
	}

	err = osal_uuid_set_custom_id(buf);
	if (err != 0)
		return parse_error_type(err);
	return 0;
}

const char *ak_uuid_get_version(void)
{
	return uuid_version;
}

