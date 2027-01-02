// SPDX-License-Identifier: MIT
/*
 * The interface of Anyka's AK3918AV130 libraries, as programs built for the
 * SDK expect it: the declarations of the SDK's ak_amp_msg.h without its comments.
 */
#ifndef _AK_AMP_H_
#define _AK_AMP_H_

#include "ak_common.h"
#include "ak_common_audio.h"

enum ak_amp_msg_error_type
{
    ERROR_AMP_MSG_OPEN_LIB_ERROR = (MODULE_ID_AMP_MSG << 24) + 0,
    ERROR_AMP_MSG_WRITE_ERROR,
    ERROR_AMP_MSG_READ_ERROR,
    ERROR_AMP_MSG_OPEN_ERROR,
    ERROR_AMP_MSG_CLOSE_ERROR
};

struct rpmsg_ctrl_msg_ack {
    unsigned int id;
    unsigned int ack;
    unsigned int ret;
};

const char* ak_amp_msg_get_version(void);

int ak_amp_msg_enable(void);

int ak_amp_msg_disable(void);

int ak_amp_msg_create_ch(int *amp_ch_fd, int channel_id);

int ak_amp_msg_destroy_ch(int amp_ch_fd);

int ak_amp_msg_read(int amp_ch_fd, int *cmd_id, unsigned char *data, unsigned int *data_len);

int ak_amp_msg_write(int amp_ch_fd, int cmd_id, unsigned char *data, unsigned int data_len);

int ak_amp_msg_get_param(int amp_ch_fd, int cmd_id, unsigned char *data, unsigned int *data_len);

#endif
