// SPDX-License-Identifier: MIT
/*
 * The interface of Anyka's AK3918AV130 libraries, as programs built for the
 * SDK expect it: the declarations of the SDK's ak_dbg.h without its comments.
 */
#ifndef _AK_DBG_H_
#define _AK_DBG_H_

#define DBG_SUPPORT

enum dbg_type {
    DBG_TYPE_PARAM,
    DBG_TYPE_STAT,
};

enum dbg_act {
    DBG_ACT_ADD_STR ,
    DBG_ACT_ADD_INT ,
    DBG_ACT_ADD_DOUBLE ,
    DBG_ACT_ADD_OBJ ,
    DBG_ACT_DROP ,
    DBG_ACT_READ ,
};

int ak_debug_info( enum module_id module_id_in, \
    enum dbg_type dbg_type_param, char *pc_data );

const char* ak_dbg_get_version(void);

int ak_set_debug_str_info(enum module_id module_id_param, \
    enum dbg_type dbg_type_param, char *title, char *str);

int ak_set_debug_num_info(enum module_id module_id_param, \
    enum dbg_type dbg_type_param, char *title, int num);

int ak_dbg_json( enum module_id module_id_param, \
    enum dbg_type dbg_type_param, ... );

#endif
