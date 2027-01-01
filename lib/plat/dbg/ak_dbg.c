// SPDX-License-Identifier: MIT
/* libplat_dbg/ak_dbg.c: reconstructed from the machine code of Anyka's AK3918AV130
 * libplat_dbg, which is published without its source.
 */
#include <ak_common.h>
#include <ak_dbg.h>
#include <string.h>
#include <stdio.h>
#include "ak_common.h"
#include "ak_dbg.h"
#include <stdarg.h>
#include <stddef.h>
#include <ak_log.h>

const char *ak_dbg_get_version(void);
int ak_debug_info(enum module_id module_id_in, enum dbg_type dbg_type_param, char *pc_data);
int ak_set_debug_str_info(enum module_id module_id_param, enum dbg_type dbg_type_param, char *title, char *str);
int ak_set_debug_num_info(enum module_id module_id_param, enum dbg_type dbg_type_param, char *title, int num);
int ak_dbg_json(enum module_id module_id_param, enum dbg_type dbg_type_param, ...);
int ak_debug_enable(char on_off);

static const char dbg_version[];
static unsigned char _s_dbg_enable;
extern int dbg_info(enum module_id module_id_in, enum dbg_type dbg_type_param, char *pc_data);
extern int dbg_info(enum module_id module_id_param, enum dbg_type dbg_type_param, char *str);
extern const char *ak_get_module_name(unsigned int module_id);
extern int dbg_add_str(unsigned int module_id, int type, const char *key, const char *value);
extern int dbg_add_num(unsigned int module_id, int type, const char *key, double value);
extern int dbg_add_obj(unsigned int module_id, int type, const char *key, const char *value);
extern int dbg_drop(unsigned int module_id, int type, const char *key);
extern int dbg_read(unsigned int module_id, int type, int is_json, char *buf, int size);

/* SDK ak_dbg.o .rodata+0x0 (20 bytes) */
static const char dbg_version[20] = "libplat_dbg V2.0.00";
/* SDK ak_dbg.o .data+0x0: debug output is on until ak_debug_enable(0) */
static unsigned char _s_dbg_enable = 1;

const char *ak_dbg_get_version(void)
{
    return dbg_version;
}

int ak_debug_info(enum module_id module_id_in, enum dbg_type dbg_type_param, char *pc_data)
{
    if (_s_dbg_enable == 0)
        return 0;

    /* Stock tail-calls dbg_info(), so its 0 or -1 is the result. */
    return dbg_info(module_id_in, dbg_type_param, pc_data);
}

/*
 * Formats "title=str" into a 64-byte buffer and passes it to dbg_info() when
 * debug output is enabled and returns its result. When disabled, returns 0.
 */
int ak_set_debug_str_info(enum module_id module_id_param, enum dbg_type dbg_type_param,
			  char *title, char *str)
{
	char buf[0x40];

	memset(buf, 0, 0x40);
	if (_s_dbg_enable != 0) {
		snprintf(buf, 0x40, "%s=%s", title, str);
		return dbg_info(module_id_param, dbg_type_param, buf);
	}
	return 0;
}

/*
 * Formats "title = num" into a 64-byte buffer and passes it to dbg_info() when
 * debug output is enabled and returns its result. When disabled, returns 0.
 */
int ak_set_debug_num_info(enum module_id module_id_param, enum dbg_type dbg_type_param,
			  char *title, int num)
{
	char buf[64];

	memset(buf, 0, sizeof(buf));
	if (_s_dbg_enable != 0) {
		snprintf(buf, sizeof(buf), "%s = %d", title, num);
		return dbg_info(module_id_param, dbg_type_param, buf);
	}
	return 0;
}

/*
 * The first variable argument is an enum dbg_act; the rest depend on it:
 *   DBG_ACT_ADD_STR     const char *key, const char *value
 *   DBG_ACT_ADD_INT     const char *key, int value (stored as a double)
 *   DBG_ACT_ADD_DOUBLE  const char *key, double value
 *   DBG_ACT_ADD_OBJ     const char *key, const char *value (JSON text)
 *   DBG_ACT_DROP        const char *key
 *   DBG_ACT_READ        int is_json, char *buf, int size
 *
 * Stock has the key checks in an inlined helper, dbg_check_key(), which its log
 * strings still name. ADD_OBJ and DROP do not check the key: dbg_add_obj() and
 * dbg_drop() accept a NULL key and then act on the whole file.
 */
int ak_dbg_json(enum module_id module_id_param, enum dbg_type dbg_type_param, ...)
{
	va_list ap;
	unsigned int action;
	const char *key;
	const char *value;
	double num;
	int is_json;
	char *buf;
	int size;
	int ret;

	if (_s_dbg_enable == 0)
		return 0;

	if (strcmp(ak_get_module_name(module_id_param), "ALL") == 0) {
		ak_print(MODULE_ID_DBG, LOG_LEVEL_ERROR,
			 "[%s:%d] module_id_param[ %d ] is invalid.\n",
			 __func__, 148, module_id_param);
		return -1;
	}
	if ((unsigned int)dbg_type_param > DBG_TYPE_STAT) {
		ak_print(MODULE_ID_DBG, LOG_LEVEL_ERROR,
			 "[%s:%d] dbg_type_param[ %d ] is invalid.\n",
			 __func__, 158, dbg_type_param);
		return -1;
	}

	va_start(ap, dbg_type_param);
	action = va_arg(ap, unsigned int);

	switch (action) {
	case DBG_ACT_ADD_STR:
		key = va_arg(ap, const char *);
		value = va_arg(ap, const char *);
		if (key == NULL)
			goto key_null;
		if (strlen(key) == 0)
			goto key_empty;
		if (value == NULL) {
			ak_print(MODULE_ID_DBG, LOG_LEVEL_ERROR,
				 "[%s:%d] value is NULL.\n", __func__, 174);
			goto fail;
		}
		ret = dbg_add_str(module_id_param, dbg_type_param, key, value);
		break;

	case DBG_ACT_ADD_INT:
	case DBG_ACT_ADD_DOUBLE:
		key = va_arg(ap, const char *);
		if (action == DBG_ACT_ADD_INT)
			num = va_arg(ap, int);
		else
			num = va_arg(ap, double);
		if (key == NULL)
			goto key_null;
		if (strlen(key) == 0)
			goto key_empty;
		ret = dbg_add_num(module_id_param, dbg_type_param, key, num);
		break;

	case DBG_ACT_ADD_OBJ:
		key = va_arg(ap, const char *);
		value = va_arg(ap, const char *);
		if (value == NULL) {
			ak_print(MODULE_ID_DBG, LOG_LEVEL_ERROR,
				 "[%s:%d] value is NULL.\n", __func__, 203);
			goto fail;
		}
		ret = dbg_add_obj(module_id_param, dbg_type_param, key, value);
		break;

	case DBG_ACT_DROP:
		key = va_arg(ap, const char *);
		ret = dbg_drop(module_id_param, dbg_type_param, key);
		break;

	case DBG_ACT_READ:
		is_json = va_arg(ap, int);
		buf = va_arg(ap, char *);
		size = va_arg(ap, int);
		ret = dbg_read(module_id_param, dbg_type_param, is_json, buf, size);
		break;

	default:
		ak_print(MODULE_ID_DBG, LOG_LEVEL_ERROR,
			 "[%s:%d] action[ %d ] is invalid.\n",
			 __func__, 221, action);
		goto fail;
	}

	va_end(ap);
	return ret;

key_null:
	ak_print(MODULE_ID_DBG, LOG_LEVEL_ERROR,
		 "[%s:%d] key is NULL.\n", "dbg_check_key", 95);
	goto fail;
key_empty:
	ak_print(MODULE_ID_DBG, LOG_LEVEL_ERROR,
		 "[%s:%d] key length is 0.\n", "dbg_check_key", 99);
fail:
	va_end(ap);
	return -1;
}

int ak_debug_enable(char on_off)
{
    _s_dbg_enable = on_off;
    return 0;
}

