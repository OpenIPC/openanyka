// SPDX-License-Identifier: MIT
/* libplat_amp_msg/ak_amp_msg.c: reconstructed from the machine code of Anyka's AK3918AV130
 * libplat_amp_msg, which is published without its source.
 */
#include "ak_amp_msg.h"
#include "ak_log.h"
#include "ak_common.h"
#include <stdint.h>
#include <string.h>
#include <stdio.h>

const char *ak_amp_msg_get_version(void);
int ak_amp_msg_enable(void);
int ak_amp_msg_disable(void);
int ak_amp_msg_create_ch(int *amp_ch_fd, int channel_id);
int ak_amp_msg_destroy_ch(int amp_ch_fd);
int ak_amp_msg_read(int amp_ch_fd, int *cmd_id, unsigned char *data, unsigned int *data_len);
int ak_amp_msg_get_param(int amp_ch_fd, int cmd_id, unsigned char *data, unsigned int *data_len);
int ak_amp_msg_write(int amp_ch_fd, int cmd_id, unsigned char *data, unsigned int data_len);
int ak_amp_msg_write_no_reply(int amp_ch_fd, int cmd_id, unsigned char *data, unsigned int data_len);

static const char achAmpVersion[];
extern int OsalAmpOpen(void);
extern int OsalAmpClose(void);
extern int OsalAmpCreateCh(int *channel_fd, int channel_id);
extern int OsalAmpDestroyCh(int channel_fd);
extern int OsalAmpRead(int channel_fd, void *data, int *data_len);
extern int OsalAmpWrite(int channel_fd, const void *data, unsigned int data_len);

/* SDK ak_amp_msg.o .rodata+0x0 (24 bytes). */
static const char achAmpVersion[] = "libplat_amp_msg V1.0.00";

const char *ak_amp_msg_get_version(void)
{
    return achAmpVersion;
}

int ak_amp_msg_enable(void)
{
    int ret = 0;

    if (OsalAmpOpen() != 0) {
        ak_print(MODULE_ID_AMP_MSG, LOG_LEVEL_ERROR,
                 "[%s:%d] ERROR: rpmsg open failed!\n", __func__, 42);
        ret = ERROR_AMP_MSG_OPEN_ERROR;
    }
    return ret;
}

int ak_amp_msg_disable(void)
{
    if (OsalAmpClose() != 0) {
        ak_print(MODULE_ID_AMP_MSG, LOG_LEVEL_DEBUG,
                 "[%s:%d] ERROR: OsalAmpClose failed!\n", __func__, 61);
    }
    /* stock returns the close error code whether or not OsalAmpClose failed */
    return ERROR_AMP_MSG_CLOSE_ERROR;
}

int ak_amp_msg_create_ch(int *amp_ch_fd, int channel_id)
{
    int ret;

    /* the stock passes amp_ch_fd and channel_id through unchanged */
    ret = OsalAmpCreateCh(amp_ch_fd, channel_id);
    if (*amp_ch_fd == -1) {
        ak_print(MODULE_ID_AMP_MSG, LOG_LEVEL_ERROR,
                 "[%s:%d] ERROR: rpmsg channel open failed!\n", __func__, 82);
        return ERROR_AMP_MSG_OPEN_ERROR;
    }
    return ret;
}

int ak_amp_msg_destroy_ch(int amp_ch_fd)
{
    if (OsalAmpDestroyCh(amp_ch_fd) != 0) {
        ak_print(MODULE_ID_AMP_MSG, LOG_LEVEL_DEBUG,
                 "[%s:%d] ERROR: OsalAmpDestroyCh failed!\n", __func__, 100);
    }
    /* stock returns the close error code whether or not OsalAmpDestroyCh failed */
    return ERROR_AMP_MSG_CLOSE_ERROR;
}

int ak_amp_msg_read(int amp_ch_fd, int *cmd_id, unsigned char *data,
                    unsigned int *data_len)
{
    uint32_t msg[128];	/* 512-byte rpmsg buffer, zeroed by stock */
    int ret;

    memset(msg, 0, sizeof(msg));
    ret = OsalAmpRead(amp_ch_fd, msg, (int *)data_len);
    if (ret == 0) {
        *cmd_id = (int)msg[0];
        memcpy(data, (unsigned char *)msg + 4, *data_len - 4);
        *data_len = *data_len - 4;
        return 0;
    }
    ak_print(MODULE_ID_AMP_MSG, LOG_LEVEL_ERROR,
             "[%s:%d] ERROR: rpmsg reply failed!\n", __func__, 124);
    return ERROR_AMP_MSG_READ_ERROR;
}

/* libplat_amp_msg/ak_amp_msg.c/00010238
 * Frame: 4-byte little-endian cmd_id, then data. A reply whose id is 0x68 is
 * only logged; a reply echoing cmd_id has its payload copied to data; any
 * other reply is dropped. All three return 0.
 */
int ak_amp_msg_get_param(int amp_ch_fd, int cmd_id, unsigned char *data,
                         unsigned int *data_len)
{
    uint32_t msg[128];	/* 512-byte rpmsg buffer */
    unsigned char *buf = (unsigned char *)msg;
    int reply_len;

    if (*data_len > 508) {
        printf("ERROR: data_len too long: %u!\n", *data_len);
        return ERROR_TYPE_INVALID_ARG;
    }

    memset(msg, 0, sizeof(msg));
    buf[1] = (unsigned char)((unsigned int)cmd_id >> 8);
    buf[2] = (unsigned char)((unsigned int)cmd_id >> 16);
    buf[3] = (unsigned char)((unsigned int)cmd_id >> 24);
    buf[0] = (unsigned char)cmd_id;
    memcpy(buf + 4, data, *data_len);
    if (OsalAmpWrite(amp_ch_fd, msg, *data_len + 4) != 0) {
        ak_print(MODULE_ID_AMP_MSG, LOG_LEVEL_ERROR,
                 "[%s:%d] ERROR: rpmsg write failed!\n", __func__, 168);
        return ERROR_AMP_MSG_WRITE_ERROR;
    }

    reply_len = 0;
    if (OsalAmpRead(amp_ch_fd, msg, &reply_len) != 0) {
        ak_print(MODULE_ID_AMP_MSG, LOG_LEVEL_ERROR,
                 "[%s:%d] ERROR: rpmsg reply failed!\n", __func__, 176);
        return ERROR_AMP_MSG_READ_ERROR;
    }

    if (msg[0] == 0x68) {
        ak_print(MODULE_ID_AMP_MSG, LOG_LEVEL_NORMAL,
                 "[%s:%d] 收到小核回复: amp_ch_fd=%d, ack.id %d-%d\n",
                 __func__, 184, amp_ch_fd, (int)msg[0], (int)msg[1]);
    } else if ((uint32_t)cmd_id == msg[0]) {
        /*
         * Vendor bugs: *data_len is not updated despite the header saying so,
         * the copy is not bounded by the caller's buffer, and a reply shorter
         * than 4 bytes makes the length underflow.
         */
        memcpy(data, buf + 4, reply_len - 4);
    }
    return 0;
}

/* libplat_amp_msg/ak_amp_msg.c/000103ec
 * Frame: 4-byte little-endian cmd_id, then data. The reply is read back into
 * the same buffer and its contents are ignored.
 */
int ak_amp_msg_write(int amp_ch_fd, int cmd_id, unsigned char *data,
                     unsigned int data_len)
{
    unsigned char buf[512];
    int reply_len;

    if (data_len > 508) {
        printf("ERROR: data_len too long: %u!\n", data_len);
        return ERROR_TYPE_INVALID_ARG;
    }

    memset(buf, 0, sizeof(buf));
    buf[2] = (unsigned char)((unsigned int)cmd_id >> 16);
    buf[3] = (unsigned char)((unsigned int)cmd_id >> 24);
    buf[0] = (unsigned char)cmd_id;
    buf[1] = (unsigned char)((unsigned int)cmd_id >> 8);
    memcpy(buf + 4, data, data_len);
    if (OsalAmpWrite(amp_ch_fd, buf, data_len + 4) != 0) {
        ak_print(MODULE_ID_AMP_MSG, LOG_LEVEL_ERROR,
                 "[%s:%d] ERROR: rpmsg write failed!\n", __func__, 227);
        return ERROR_AMP_MSG_WRITE_ERROR;
    }

    reply_len = 0;
    if (OsalAmpRead(amp_ch_fd, buf, &reply_len) != 0) {
        ak_print(MODULE_ID_AMP_MSG, LOG_LEVEL_ERROR,
                 "[%s:%d] ERROR: rpmsg reply failed!\n", __func__, 235);
        return ERROR_AMP_MSG_READ_ERROR;
    }
    return 0;
}

/* libplat_amp_msg/ak_amp_msg.c/00010528
 * Not in ak_amp_msg.h. Frame: 4-byte little-endian cmd_id, then data.
 */
int ak_amp_msg_write_no_reply(int amp_ch_fd, int cmd_id, unsigned char *data,
                              unsigned int data_len)
{
    unsigned char buf[512];

    if (data_len > 508) {
        printf("ERROR: data_len too long: %u!\n", data_len);
        return ERROR_TYPE_INVALID_ARG;
    }

    memset(buf, 0, sizeof(buf));
    buf[2] = (unsigned char)((unsigned int)cmd_id >> 16);
    buf[3] = (unsigned char)((unsigned int)cmd_id >> 24);
    buf[0] = (unsigned char)cmd_id;
    buf[1] = (unsigned char)((unsigned int)cmd_id >> 8);
    memcpy(buf + 4, data, data_len);
    OsalAmpWrite(amp_ch_fd, buf, data_len + 4);
    return 0;
}

