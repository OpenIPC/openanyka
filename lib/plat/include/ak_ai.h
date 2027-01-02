// SPDX-License-Identifier: MIT
/*
 * The interface of Anyka's AK3918AV130 libraries, as programs built for the
 * SDK expect it: the declarations of the SDK's ak_ai.h without its comments.
 */
#ifndef _AK_AI_H_
#define _AK_AI_H_

#include "ak_common.h"
#include "ak_common_audio.h"

enum ak_ai_error_type
{
    ERROR_AI_OPEN_LIB_ERROR = (MODULE_ID_AI << 24) + 0,
    ERROR_AI_NR_NOT_OPEN,
    ERROR_AI_RESET_RB_ERROR,
    ERROR_AI_DEV_ID_NOT_SUPPORT,
    ERROR_AI_CHN_ID_NOT_SUPPORT,
    ERROR_AI_DEV_INFO_NULL,
    ERROR_AI_CHN_INFO_NULL,
    ERROR_AI_GAIN_ERROR,
    ERROR_AI_NOT_RUNNING,
    ERROR_AI_DEV_READ_ERROR,
    ERROR_AI_FRAME_SIZE_NOT_SET,
    ERROR_AI_DEV_ALREADY_OPEN,
    ERROR_AI_DRIVER_FAILED,
    ERROR_AI_MUTE_IS_ON,
    ERROR_AI_ASLC_ERROR,
    ERROR_AI_EQ_ERROR,
    ERROR_AI_NO_DATA,
    ERROR_AI_RB_NOT_ENOUGH_DATA,
    ERROR_AI_RB_READ_NOT_ENOUGH,
    ERROR_AI_DEV_INVALID_FD,
    ERROR_AI_CLOSE_FILTER_LIB_ERROR,
    ERROR_AI_THREAD_CREATE_FAILED,
    ERROR_AI_VQE_ERROR,
    ERROR_AI_PUB_ATTR_ERROR,
    ERROR_AI_CHN_HAS_BEEN_ENABLED,
    ERROR_AI_CHN_RUNNING,
    ERROR_AI_NOT_GET_FRAME,
    ERROR_AI_CONF_FILE_ERROR,
    ERROR_AI_CHN_NOT_ENABLE,
    ERROR_AI_STRING_TOO_BIG,
    ERROR_AI_DEV_NOT_OPEN,
    ERROR_AI_NOT_SET_PUBATTR,
    ERROR_AI_AMP_ERROR
};

enum ak_ai_source
{
    AI_SOURCE_MIC,
    AI_SOURCE_LINEIN
};

struct ak_audio_in_param
{
    struct ak_audio_data_attr pcm_data_attr;
    int dev_id;
};

void ak_ai_print_filter_info(void);

const char* ak_ai_get_version(void);

int ak_ai_open(const struct ak_audio_in_param *param, int *ai_handle_id);

int ak_ai_get_handle_id(int dev_id, int *ai_handle_id);

int ak_ai_start_capture(int ai_handle_id);

int ak_ai_stop_capture(int ai_handle_id);

int ak_ai_get_frame(int ai_handle_id, struct frame *pcm_frame, \
    unsigned char block);

int ak_ai_release_frame(int ai_handle_id, struct frame *pcm_frame);

int ak_ai_get_dev_buf_size(int ai_handle_id, int *dev_buf_size);

int ak_ai_set_frame_length(int ai_handle_id, int frame_length);

int ak_ai_get_frame_length(int ai_handle_id, int *frame_length);

int ak_ai_set_gain(int ai_handle_id, int gain);

int ak_ai_get_gain(int ai_handle_id, int *gain);

int ak_ai_set_volume(int ai_handle_id, int db);

int ak_ai_get_volume(int ai_handle_id, int *db);

int ak_ai_enable_nr(int ai_handle_id, int nr_enable);

int ak_ai_enable_agc(int ai_handle_id, int agc_enable);

int ak_ai_enable_aec(int ai_handle_id, int aec_enable);

int ak_ai_enable_eq(int ai_handle_id, int enable);

int ak_ai_set_agc_attr(int ai_handle_id, struct ak_audio_agc_attr *agc_attr);

int ak_ai_get_agc_attr(int ai_handle_id, struct ak_audio_agc_attr *agc_attr);

int ak_ai_set_aec_attr(int ai_handle_id, struct ak_audio_aec_attr *aec_attr);

int ak_ai_get_aec_attr(int ai_handle_id, struct ak_audio_aec_attr *aec_attr);

int ak_ai_set_eq_attr(int ai_handle_id, struct ak_audio_eq_attr *eq_attr);

int ak_ai_get_eq_attr(int ai_handle_id, struct ak_audio_eq_attr *eq_attr);

int ak_ai_set_vad_attr(int ai_handle_id, struct ak_audio_vad_attr *vad_attr);

int ak_ai_set_vad_npu_attr(int ai_handle_id, struct ak_audio_vad_npu_attr *vad_npu_attr);

int ak_ai_get_vad_npu_attr(int ai_handle_id, struct ak_audio_vad_npu_attr *vad_npu_attr);

int ak_ai_get_vad_attr(int ai_handle_id, struct ak_audio_vad_attr * vad_attr);

int ak_ai_get_vad_status(int ai_handle_id, \
    struct ak_audio_vad_status *vad_status);

int ak_ai_set_source(int ai_handle_id, enum ak_ai_source src);

int ak_ai_get_source(int ai_handle_id, int *src);

int ak_ai_print_runtime_status(int ai_handle_id);

int ak_ai_save_aec_dump_file(int ai_handle_id, int enable);

int ak_ai_close(int ai_handle_id);

int ak_ai_set_nr_attr(int ai_handle_id, struct ak_audio_nr_attr *nr_attr);

int ak_ai_get_nr_attr(int ai_handle_id, struct ak_audio_nr_attr *nr_attr);

int ak_ai_save_file(int ai_handle_id, \
    struct ak_audio_save_file_info *save_file_info);

int ak_ai_set_aslc_attr(int ai_handle_id, struct ak_audio_aslc_attr *aslc_attr);

int ak_ai_get_aslc_attr(int ai_handle_id, struct ak_audio_aslc_attr *aslc_attr);

int ak_ai_set_lib_print_level(int ai_handle_id, int print_level);

int ak_ai_get_params(int ai_handle_id, struct ak_audio_data_attr *pcm_attr);

int ak_ai_reset_params(int ai_handle_id, struct ak_audio_in_param *param, int frame_length);

int ak_ai_set_aec_dump_file_info(int ai_handle_id, \
    struct ak_audio_save_file_info *save_file_info);

int ak_ai_enable_vad(int ai_handle_id, int vad_enable);

int ak_ai_get_vad_status_ex(int ai_handle_id, \
    struct ak_audio_vad_status_ex *vad_status);

int ak_ai_set_driver_buf_periods(int periods);

int ak_ai_get_driver_buf_periods(int *periods);

int ak_ai_set_thread_priority(int priority);

int ak_ai_get_thread_priority(int *priority);

int ak_ai_set_aec_driver_buf_periods(int periods);

int ak_ai_get_aec_driver_buf_periods(int *periods);

int ak_ai_set_aec_thread_priority(int priority);

int ak_ai_get_aec_thread_priority(int *priority);

int ak_ai_get_source_frame(int ai_handle_id, struct frame *pcm_frame, unsigned char block);

int ak_ai_release_source_frame(int ai_handle_id, struct frame *pcm_frame);

int ak_ai_reset_source_frame_list(int ai_handle_id);

int ak_ai_enable_hs(int ai_handle_id, int hs_enable);

int ak_ai_get_hs_attr(int ai_handle_id, struct ak_audio_hs_attr *hs_attr);

int ak_ai_set_hs_attr(int ai_handle_id, struct ak_audio_hs_attr *hs_attr);

int ak_ai_load_ch_conf(int  ai_handle_id, char *pch_conf_file, char *pch_section);

int ak_ai_load_dev_conf(int  dev_id, char *pch_conf_file, char *pch_section);

int ak_ai_amp_register(struct ak_amp_msg_reg *amp_reg);
#endif
