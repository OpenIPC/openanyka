// SPDX-License-Identifier: MIT
/*
 * The interface of Anyka's AK3918AV130 libraries, as programs built for the
 * SDK expect it: the declarations of the SDK's ak_vqe.h without its comments.
 */
#ifndef _AK_VQE_H_
#define _AK_VQE_H_

#include "ak_common.h"
#include "ak_common_audio.h"

#define AUDIO_EFFECT_USER_MAX_NUM       (10)

enum ak_vqe_error_type
{
    ERROR_VQE_OPEN_LIB_ERROR = (MODULE_ID_VQE << 24) + 0,
    ERROR_VQE_LIB_ERROR,
    ERROR_VQE_CLOSE_LIB_ERROR,
    ERROR_VQE_USER_TOO_MANY,
    ERROR_VQE_USER_NULL,
    ERROR_VQE_NO_USER,
    ERROR_VQE_OUTBUF_LEN_ERROR,
    ERROR_VQE_ECHO_ERROR,
    ERROR_VQE_THREAD_CREATE_FAILED,
    ERROR_VQE_LOOPBACK_ERROR,
    ERROR_VQE_SET_AI_ERROR,
    ERROR_VQE_SET_AO_ERROR,
    ERROR_VQE_FILL_ERROR,
    ERROR_VQE_EQ_NO_OPEN,
    ERROR_VQE_NO_MATCH_VAD_TYPE,
    ERROR_VQE_RESULT_NO_RETURN
};

enum ak_vqe_type
{
    AK_VQE_RESAMPLE,
    AK_VQE_ASLC,
    AK_VQE_EQ,
    AK_VQE_PITCH,
    AK_VQE_TONE_DETECTION,

    AK_VQE_TYPE_NUM
};

const char* ak_vqe_get_version(void);

int ak_vqe_open(enum ak_vqe_type vqe_type, int *vqe_handle_id);

int ak_vqe_set_res_attr(int vqe_handle_id,
                           struct ak_audio_data_attr *pcm_attr_in,
                           struct ak_audio_data_attr *pcm_attr_out);

int ak_vqe_set_aslc_attr(int vqe_handle_id,
                             struct ak_audio_data_attr *pcm_attr_in,
                             int db);

int ak_vqe_set_eq_attr(int vqe_handle_id,
                           struct ak_audio_data_attr *pcm_attr_in,
                           struct ak_audio_eq_attr *eq_attr);

int ak_vqe_process(int vqe_handle_id,
                       unsigned char *inbuf, unsigned int inbuf_len,
                       unsigned char **outbuf,
                       unsigned int *ret_data_len);

int ak_vqe_close(int vqe_handle_id);

char *ak_vqe_get_filter_info(void);

int ak_vqe_set_pitch_attr(int vqe_handle_id,
                           struct ak_audio_data_attr *pcm_attr_in,
                           struct ak_audio_pitch_attr *pitch_attr);

int ak_vqe_set_tw_attr(int vqe_handle_id,
                         struct ak_audio_data_attr *pcm_attr_in);

#endif
