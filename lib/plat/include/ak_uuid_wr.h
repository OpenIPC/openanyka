// SPDX-License-Identifier: MIT
/*
 * The interface of Anyka's AK3918AV130 libraries, as programs built for the
 * SDK expect it: the declarations of the SDK's ak_uuid_wr.h without its comments.
 */
#ifndef _AK_UUID_WR_H_
#define _AK_UUID_WR_H_

int ak_uuid_get_custom_id_length(int* lenght);

int ak_uuid_get_custom_id(unsigned char** buf);

int ak_uuid_set_custom_id(unsigned char *buf,int buf_len);

#endif
