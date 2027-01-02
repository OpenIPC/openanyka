// SPDX-License-Identifier: MIT
/*
 * The interface of Anyka's AK3918AV130 libraries, as programs built for the
 * SDK expect it: the declarations of the SDK's ak_ao.h without its comments.
 */
#ifndef _AK_AO_H_
#define _AK_AO_H_

#include "ak_common_audio.h"
#include "ak_common.h"

#define DAC_DEV_MIN_GAIN        (0)
#define DAC_DEV_MAX_GAIN        (6)

enum ak_ao_error_type
{
    ERROR_AO_OPEN_LIB_ERROR = (MODULE_ID_AO << 24) + 0,
    ERROR_AO_INIT_LIB_ERROR,
    ERROR_AO_CLOSE_LIB_ERROR,
    ERROR_AO_DEV_ID_NOT_SUPPORT,
    ERROR_AO_CHN_ID_NOT_SUPPORT,
    ERROR_AO_DEV_INFO_NULL,
    ERROR_AO_CHN_INFO_NULL,
    ERROR_AO_DEV_ALREADY_OPEN,
    ERROR_AO_CHN_ALREADY_OPEN,
    ERROR_AO_DEV_HANDLE_NULL,
    ERROR_AO_DEV_INVALID_FD,
    ERROR_AO_DEV_PLAYING,
    ERROR_AO_SET_PARAM_IS_THE_SAME,
    ERROR_AO_FRAME_SIZE_TOO_LONG,
    ERROR_AO_SET_MUTE_ERROR,
    ERROR_AO_SET_DAC_GAIN_ERROR,
    ERROR_AO_NOTICE_END_ERROR,
    ERROR_AO_DRIVER_FAILED,
    ERROR_AO_EQ_ERROR,
    ERROR_AO_CLOSE_FILTER_LIB_ERROR,
    ERROR_AO_GAIN_ERROR,
    ERROR_AO_MUTE_IS_ON,
    ERROR_AO_VQE_ERROR,
    ERROR_AO_THREAD_CREATE_FAILED,
    ERROR_AO_PUB_ATTR_ERROR,
    ERROR_AO_DEV_CHN_NOT_MATCH,
    ERROR_AO_DEV_CLOSE_ERROR,
    ERROR_AO_CHN_RUNNING,
    ERROR_AO_CHN_HAS_BEEN_ENABLED,
    ERROR_AO_CONF_FILE_ERROR,
    ERROR_AO_OPEN_LOOPBACK,
    ERROR_AO_INIT_SEM,
    ERROR_AO_FILL_VQE_ERROR,
    ERROR_AO_CHN_NOT_ENABLE,
    ERROR_AO_STRING_TOO_BIG,
    ERROR_AO_DEV_NOT_OPEN,
    ERROR_AO_NOT_SET_PUBATTR
};

struct ak_audio_out_param
{
    struct ak_audio_data_attr pcm_data_attr;
    int dev_id;
};

const char* ak_ao_get_version(void);

int ak_ao_open(const struct ak_audio_out_param *param, int *ao_handle_id);

int ak_ao_get_handle_id(int dev_id, int *ao_handle_id);

int ak_ao_send_frame(int ao_handle_id, unsigned char *send_pcm_data, \
                     int send_pcm_len, int *play_pcm_len);

int ak_ao_set_gain(int ao_handle_id, int gain);

int ak_ao_get_gain(int ao_handle_id, int *gain);

int ak_ao_set_volume(int ao_handle_id, int db);

int ak_ao_get_volume(int ao_handle_id, int *db);

int ak_ao_enable_eq(int ao_handle_id, int enable);

int ak_ao_set_eq_attr(int ao_handle_id, struct ak_audio_eq_attr *eq_attr);

int ak_ao_get_eq_attr(int ao_handle_id, struct ak_audio_eq_attr *eq_attr);

int ak_ao_get_dev_buf_size(int ao_handle_id, int *dev_buf_size);

int ak_ao_print_runtime_status(int ao_handle_id);

int ak_ao_close(int ao_handle_id);

int ak_ao_save_file(int ao_handle_id, \
    struct ak_audio_save_file_info *save_file_info);

int ak_ao_set_aslc_attr(int ao_handle_id, struct ak_audio_aslc_attr *aslc_attr);

int ak_ao_get_aslc_attr(int ao_handle_id, struct ak_audio_aslc_attr *aslc_attr);

int ak_ao_set_nr_attr(int ao_handle_id, struct ak_audio_nr_attr *nr_attr);

int ak_ao_get_nr_attr(int ao_handle_id, struct ak_audio_nr_attr *nr_attr);

char *ak_ao_get_filter_info(void);

int ak_ao_enable_nr(int ao_handle_id, int enable);

int ak_ao_cancel(int ao_handle_id);

int ak_ao_get_buf_status(int ao_handle_id, \
    struct ak_dev_buf_status *buf_status);

int ak_ao_enable_hs(int ao_handle_id, int enable);

int ak_ao_get_hs_attr(int ao_handle_id, struct ak_audio_hs_attr *hs_attr);

int ak_ao_reset_params(int ao_handle_id, struct ak_audio_out_param *param);

int ak_ao_restart(int ao_handle_id);

int ak_ao_get_params(int ao_handle_id, struct ak_audio_data_attr *pcm_attr);

int ak_ao_set_driver_buf_periods(int periods);

int ak_ao_get_driver_buf_periods(int *periods);

int ak_ao_set_thread_priority(int priority);

int ak_ao_get_thread_priority(int *priority);

int ak_ao_set_hs_attr(int ao_handle_id, struct ak_audio_hs_attr *hs_attr);

int ak_ao_flush(int ao_handle_id);

int ak_ao_set_lib_print_level(int print_level);

int ak_ao_load_ch_conf(int ao_handle_id, char *pch_conf_file, char *pch_section);

int ak_ao_load_dev_conf(int dev_id, char *pch_conf_file, char *pch_section);
#endif
