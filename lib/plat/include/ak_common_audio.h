// SPDX-License-Identifier: MIT
/*
 * The interface of Anyka's AK3918AV130 libraries, as programs built for the
 * SDK expect it: the declarations of the SDK's ak_common_audio.h without its comments.
 */
#ifndef _AK_COMMON_AUDIO_H_
#define _AK_COMMON_AUDIO_H_

#define _H3D_CHIP_ID             0x20170200
#define _H3B_CHIP_ID             0x20160101
#define _H322_A_CHIP_ID          0x53533500
#define _H322_C_CHIP_ID          0x53533501

#define AI_MAX_CHN_CNT              (8)
#define AO_MAX_CHN_CNT              (2)

#define DMA_PERIODS_MIN             (8)
#define DMA_PERIODS_MAX             (80)
#define PRIORITY_MIN                (1)
#define PRIORITY_MAX                (99)

#define MAX_FRAME_LEN               (8192)
#define MIN_FRAME_LEN               (320)

#define    EQ_MAX_BANDS             (10)
#define    MAX_AUDIO_FILE_PATH_LEN  (256)
#define    MAX_AUDIO_FILE_NAME_LEN  (256)
#define    DEF_DEV_BUF_LEN          (512)

#define CONF_FILE_NAME_STR_MAX_NUM	        (256)
#define CONF_FILE_SECTION_STR_MAX_NUM	    (64)

#define SYNC_COMPEN_STATUS   (170)

#define DEF_AI_AGC_LEVEL   (24576)
#define DEF_AI_AGC_MIN_GAIN     (0)
#define DEF_AI_AGC_MAX_GAIN     (4)
#define DEF_AI_NEAR_SENSITIVE   (40)

#define DEF_AI_NOISE_SUP_DB     (-40)

#define DEF_AEC_OUT_DIGI_GAIN   (1024)
#define DEF_AEC_IN_DIGI_GAIN    (1024)
#define DEF_AEC_TAIL            (512)

#define DEF_AI_LIMIT            (32768)
#define DEF_AI_DB               (0)

#define DEF_AO_AGC_LEVEL   (24576)
#define DEF_AO_AGC_MIN_GAIN     (0)
#define DEF_AO_AGC_MAX_GAIN     (4)
#define DEF_AO_NEAR_SENSITIVE   (20)

#define AO_DMA_PERIODS_MIN     DMA_PERIODS_MIN
#define AO_DMA_PERIODS_MAX     DMA_PERIODS_MAX
#define AO_DMA_PERIODS_DEF     (DMA_PERIODS_MIN << 1)
#define AO_PRIORITY_MIN        PRIORITY_MIN
#define AO_PRIORITY_MAX        PRIORITY_MAX
#define AO_PRIORITY_DEF        (50)
#define DUMP_FILE_PATH_LEN     ((MAX_AUDIO_FILE_PATH_LEN << 1) + 100)

#define DEF_AO_NOISE_SUP_DB     (-40)

#define DEF_AO_LIMIT            (32768)
#define DEF_AO_DB               (0)

#define AK_VAD_TYPE_PARAM(position, algorithm, id, probe_flag)  ((position) | \
   ((algorithm)<<4) | ((id)<<8) | (probe_flag ? (1<<15) : 0))

struct ak_amp_msg_reg
{
    const char* (*amp_msg_get_version)(void);
    int (*amp_msg_enable)(void);
    int (*amp_msg_disable)(void);
    int (*amp_msg_create_ch)(int *amp_ch_fd, int channel_id);
    int (*amp_msg_destroy_ch)(int amp_ch_fd);
    int (*amp_msg_read)(int amp_ch_fd, int *cmd_id, unsigned char *data, unsigned int *data_len);
    int (*amp_msg_write)(int amp_ch_fd, int cmd_id, unsigned char *data, unsigned int data_len);
    int (*amp_msg_get_param)(int amp_ch_fd, int cmd_id, unsigned char *data, unsigned int *data_len);
};

typedef enum {
    VQE_NEAR = 0,
    VQE_FAR = 1,
} VQE_PATH_E;

typedef struct stWaveParam {
    int s32Enable;
    int s32UserId;
    int s32DevId;
    int s32ChnId;
} WAVE_CB_PARAM_S;

enum ak_vad_algorithm {
    AK_VAD_DET_SOUND_LEVEL = 0x00,
    AK_VAD_DET_BABY_SCREAM = 0x01,
    AK_VAD_DET_BABY_SCREAM_AI = 0x02
};

enum ak_vad_type
{
    AK_VAD_RESERVED      = 0x00,
    AK_VAD_DET_AFTER_NR  = 0x01,
    AK_VAD_DET_AFTER_AGC = 0x02,
    AK_VAD_DET_AFTER_ADC = 0x03,
    AK_VAD_DET_PROBE     = 0x8000
};

enum audio_func_status
{
    AUDIO_FUNC_DISABLE = 0x00,
    AUDIO_FUNC_ENABLE,
};

enum ak_audio_channel_type
{
    AUDIO_CHANNEL_RESERVED = 0x00,
    AUDIO_CHANNEL_MONO,
    AUDIO_CHANNEL_STEREO,
};

enum ak_audio_type
{
    AK_AUDIO_TYPE_UNKNOWN,
    AK_AUDIO_TYPE_MIDI,
    AK_AUDIO_TYPE_MP3,
    AK_AUDIO_TYPE_AMR,
    AK_AUDIO_TYPE_AAC,
    AK_AUDIO_TYPE_WMA,
    AK_AUDIO_TYPE_PCM,
    AK_AUDIO_TYPE_ADPCM_IMA,
    AK_AUDIO_TYPE_ADPCM_MS,
    AK_AUDIO_TYPE_ADPCM_FLASH,
    AK_AUDIO_TYPE_APE,
    AK_AUDIO_TYPE_FLAC,
    AK_AUDIO_TYPE_OGG_FLAC,
    AK_AUDIO_TYPE_RA8LBR,
    AK_AUDIO_TYPE_DRA,
    AK_AUDIO_TYPE_OGG_VORBIS,
    AK_AUDIO_TYPE_AC3,
    AK_AUDIO_TYPE_PCM_ALAW,
    AK_AUDIO_TYPE_PCM_ULAW,
    AK_AUDIO_TYPE_SBC,
    AK_AUDIO_TYPE_MSBC,
    AK_AUDIO_TYPE_SPEEX,
    AK_AUDIO_TYPE_SPEEX_WB,
    AK_AUDIO_TYPE_OPUS,
    AK_AUDIO_TYPE_G722,
    AK_AUDIO_TYPE_VPWM,
    AK_AUDIO_TYPE_G729A,
    AK_AUDIO_TYPE_MAX
};

enum ak_audio_sample_rate
{
    AK_AUDIO_SAMPLE_RATE_8000  = 8000,
    AK_AUDIO_SAMPLE_RATE_9600  = 9600,
    AK_AUDIO_SAMPLE_RATE_11025 = 11025,
    AK_AUDIO_SAMPLE_RATE_12000 = 12000,
    AK_AUDIO_SAMPLE_RATE_16000 = 16000,
    AK_AUDIO_SAMPLE_RATE_22050 = 22050,
    AK_AUDIO_SAMPLE_RATE_24000 = 24000,
    AK_AUDIO_SAMPLE_RATE_32000 = 32000,
    AK_AUDIO_SAMPLE_RATE_44100 = 44100,
    AK_AUDIO_SAMPLE_RATE_48000 = 48000,
    AK_AUDIO_SAMPLE_RATE_64000 = 64000,
    AK_AUDIO_SAMPLE_RATE_96000 = 96000
};

enum ak_audio_dev_buf_size
{
    AK_AUDIO_DEV_BUF_SIZE_256 = 256,
    AK_AUDIO_DEV_BUF_SIZE_512 = 512,
    AK_AUDIO_DEV_BUF_SIZE_1024 = 1024,
    AK_AUDIO_DEV_BUF_SIZE_2048 = 2048,
    AK_AUDIO_DEV_BUF_SIZE_3072 = 3072,
    AK_AUDIO_DEV_BUF_SIZE_4096 = 4096
};

enum ak_audio_sample_bit
{
    AK_AUDIO_SAMPLE_BIT_16 = 16
};

#define AK_AUDIO_SMPLE_BIT_16 AK_AUDIO_SAMPLE_BIT_16

struct ak_audio_data_attr
{
    enum ak_audio_sample_rate sample_rate;
    enum ak_audio_sample_bit sample_bits;
    enum ak_audio_channel_type channel_num;
};

struct audio_stream
{
    unsigned char *data;
    unsigned int len;
    unsigned long long ts;
    unsigned long seq_no;
};

struct ak_audio_eq_attr
{
    signed short  pre_gain;
    unsigned long bands;
    unsigned long bandfreqs[EQ_MAX_BANDS];
    signed short  bandgains[EQ_MAX_BANDS];
    unsigned short bandQ[EQ_MAX_BANDS];
    unsigned short band_types[EQ_MAX_BANDS];
    unsigned char  smoothEna;
    unsigned short smoothTime;
    unsigned char   dcRmEna;
    unsigned long   dcfb;
    unsigned char   aslc_ena;
    unsigned short  aslc_level_max;
    unsigned char enable;
    unsigned char band_enable[EQ_MAX_BANDS];
};

typedef enum
{
    VQE_PITCH_NORMAL = 0,
    VQE_PITCH_CHILD_VOICE = 1,

    VQE_PITCH_RESERVE = 5
}VQE_PITCH_MODES;

struct ak_audio_pitch_attr
{
    unsigned int 	pitchMode;

    unsigned char 	pitchTempo;
};

enum ak_audio_eq_type
{
    TYPE_NO ,
    TYPE_HPF ,
    TYPE_LPF ,
    TYPE_HSF ,
    TYPE_LSF ,
    TYPE_PF1
};

enum ak_atclib_print_level
{
    AUDIO_PRINT_LEVEL_ERROR    =  0x0001,
    AUDIO_PRINT_LEVEL_WARNING  =  0x0002,
    AUDIO_PRINT_LEVEL_INFO     =  0x0004,
    AUDIO_PRINT_LEVEL_FUNCTION =  0x0008,
    AUDIO_PRINT_LEVEL_PARAM    =  0x0010,
    AUDIO_PRINT_LEVEL_TRACE    =  0x0020,
    AUDIO_PRINT_LEVEL_OPEN     =  0x0040,
    AUDIO_PRINT_LEVEL_CLOSE    =  0x0080,
    AUDIO_PRINT_LEVEL_EVENT    =  0x0100,
    AUDIO_PRINT_LEVEL_VERBOSE  =  0x8000,
    AUDIO_PRINT_LEVEL_DEFAULT  =  (AUDIO_PRINT_LEVEL_ERROR |
                                   AUDIO_PRINT_LEVEL_WARNING |
                                   AUDIO_PRINT_LEVEL_INFO |
                                   AUDIO_PRINT_LEVEL_OPEN |
                                   AUDIO_PRINT_LEVEL_CLOSE |
                                   AUDIO_PRINT_LEVEL_EVENT)
};

struct ak_audio_save_file_info
{
    int  enable;
    char file_path[MAX_AUDIO_FILE_PATH_LEN];
    char file_name[MAX_AUDIO_FILE_NAME_LEN];
    int  save_second;
};

struct ak_audio_aec_attr
{
    unsigned long   audio_out_threshold;
    signed short    audio_out_digi_gain;
    signed short    audio_in_digi_gain;
    int crc;
    unsigned short  tail;
    int enable;
    unsigned long audio_farBreakdownThresh;
};

struct ak_audio_agc_attr
{
    unsigned long   agc_level;
    signed short    agc_max_gain;
    signed short    agc_min_gain;
    signed short    near_sensitivity;
    int crc;
    int enable;
};

struct ak_audio_vad_attr
{
    signed long  vad_thresh;
    signed long  vad_level;
    int enable;
    unsigned long vad_type;
};

struct ak_audio_vad_npu_attr
{
    struct ak_audio_vad_attr vad_attr;
    char *model_name;
};

struct ak_audio_vad_status
{
    int trigger;
    unsigned long long ts;
};

struct ak_audio_vad_status_ex
{
    int trigger;
    unsigned long long ts;
    signed long vadThresh;
    unsigned long vadType;
    signed long vadLevel;
    unsigned long long pre_ts;
    signed long reserve;
    int active;
};

struct ak_audio_nr_attr
{
    signed short  noise_suppress_db;
    int crc;
    int enable;
};

struct ak_audio_aslc_attr
{
    signed long limit;
    signed long  aslc_db;
    int crc;
};

struct ak_hs_info
{
    unsigned int howlingFreq;
    unsigned char  trigger;
    unsigned char  nHowlingFreq;
    unsigned long long ts;
    unsigned int flags;
};

typedef struct akAUDIO_HS_INFO_S
{
    unsigned int   u32HowlingFreq;
    char  achTrigger;
    char  achHowlingFreq;
    unsigned long long   ts;
    unsigned int   u32Flags;
} AUDIO_HS_INFO_S;

typedef int (*HS_PROCESS_FUN)(VQE_PATH_E ePath, int s32DevId,
    int s32ChnId, AUDIO_HS_INFO_S *pstHsInfo);

struct ak_audio_hs_attr
{
    int            crc;
    int            enable;
    HS_PROCESS_FUN hs_cb;
    int            ptpr_Thr;
    int            Reserve;
    int            Reserve1;
    int            Reserve2;
};

struct ak_ai_vqe_config
{
    struct ak_audio_nr_attr   nr_attr;
    struct ak_audio_agc_attr  agc_attr;
    struct ak_audio_aec_attr  aec_attr;
    struct ak_audio_eq_attr   eq_attr;
    struct ak_audio_aslc_attr aslc_attr;
    struct ak_audio_vad_attr  vad_attr;
    struct ak_audio_hs_attr   hs_attr;
};

struct ak_audio_threshold_attr
{
    unsigned long   audio_out_threshold;
};

struct ak_ao_vqe_config
{
    struct ak_audio_nr_attr        nr_attr;
    struct ak_audio_eq_attr        eq_attr;
    struct ak_audio_aslc_attr      aslc_attr;
    struct ak_audio_hs_attr        hs_attr;
};

enum ak_audio_ai_dev_id
{
    DEV_ADC = 0,
    DEV_PDM = 1,
    DEV_I2S0_AI = 2,
    DEV_I2S1_AI = 3,
    DEV_AI_MAX  = 20
};

enum ak_audio_ao_dev_id
{
    DEV_DAC = 0,
    DEV_I2S0_AO = 1,
    DEV_AO_MAX  = 8
};

struct ak_dev_buf_status
{
    int buf_total_len;
    int buf_remain_len;
    int devbuf_remain_len;
    long long devbuf_fill_zero_byte;
    int devBuf_total_len;
    int reserve;
};

static inline int ak_audio_check_sample(int sample_rate)
{
    if (sample_rate != AK_AUDIO_SAMPLE_RATE_8000 &&
        sample_rate != AK_AUDIO_SAMPLE_RATE_9600 &&
        sample_rate != AK_AUDIO_SAMPLE_RATE_12000 &&
        sample_rate != AK_AUDIO_SAMPLE_RATE_11025 &&
        sample_rate != AK_AUDIO_SAMPLE_RATE_16000 &&
        sample_rate != AK_AUDIO_SAMPLE_RATE_22050 &&
        sample_rate != AK_AUDIO_SAMPLE_RATE_24000 &&
        sample_rate != AK_AUDIO_SAMPLE_RATE_32000 &&
        sample_rate != AK_AUDIO_SAMPLE_RATE_44100 &&
        sample_rate != AK_AUDIO_SAMPLE_RATE_48000 &&
        sample_rate != AK_AUDIO_SAMPLE_RATE_96000) {
        return -1;
    }
    return 0;
}

static inline int ak_audio_check_sample_bit(int sample_bit)
{
    if (sample_bit != 16) {
        return -1;
    }
    return 0;
}

static inline int ak_audio_check_channle(int channel_num)
{
    if (channel_num != AUDIO_CHANNEL_MONO &&
        channel_num != AUDIO_CHANNEL_STEREO) {
        return -1;
    }
    return 0;
}

static inline unsigned int ak_audio_len_to_interval(struct ak_audio_data_attr *pcm_attr, unsigned int data_len)
{

    unsigned int sample_bytes = (pcm_attr->sample_bits >> 3);
    unsigned int sec_bytes = (pcm_attr->sample_rate * sample_bytes * pcm_attr->channel_num);

    if (0 == sec_bytes)
        sec_bytes = 8000 * (16 >> 3) * 1;

    return ((1000 * data_len) / sec_bytes);
}

static inline unsigned int ak_audio_interval_to_len(struct ak_audio_data_attr *pcm_attr, unsigned int interval)
{
    unsigned int sample_bytes = (pcm_attr->sample_bits >> 3);
    unsigned int size = (pcm_attr->sample_rate * pcm_attr->channel_num * \
    interval * sample_bytes ) / 1000;
    if (size & 1) {
        size++;
    }

    return size;
}

static inline void ak_stereo_to_mono(void *dest, void *src, int src_len)
{
    int i;

    for (i=0; i<src_len/4; i++) {
        ((signed short*)dest)[i] = ((signed short*)src)[2*i];
    }
}

static inline void ak_mono_to_stereo(const unsigned char *src, \
    int src_len, unsigned char *dest)
{
    int i = 0;
    int buf_size = src_len << 1;

    for (i=buf_size/4; i>0; i--) {
        ((signed short*)dest)[2*i-1] = ((signed short*)src)[i-1];
        ((signed short*)dest)[2*i-2] = ((signed short*)src)[i-1];
    }
}

static inline unsigned int ak_get_dev_buf_len(int sample_rate)
{
    unsigned int dev_buf_len = 0;

    if (AK_AUDIO_SAMPLE_RATE_16000 > sample_rate)
        dev_buf_len = DEF_DEV_BUF_LEN;
    else if (AK_AUDIO_SAMPLE_RATE_32000 > sample_rate)
        dev_buf_len = DEF_DEV_BUF_LEN << 1;
    else if (AK_AUDIO_SAMPLE_RATE_48000 >= sample_rate)
        dev_buf_len = DEF_DEV_BUF_LEN << 2;
    else
        dev_buf_len = DEF_DEV_BUF_LEN << 3;
    return dev_buf_len;
}

static inline unsigned int ak_get_min_frame_len(int s32SampleRate, \
enum ak_audio_sample_bit enSampleBits, enum ak_audio_channel_type enSoundMode)
{
    unsigned int u32DevMinBufLen = 0;

    if (AK_AUDIO_SAMPLE_RATE_16000 > s32SampleRate) {
        u32DevMinBufLen = MIN_FRAME_LEN;
    } else if (AK_AUDIO_SAMPLE_RATE_32000 > s32SampleRate)
        u32DevMinBufLen = MIN_FRAME_LEN << 1;
    else if (AK_AUDIO_SAMPLE_RATE_48000 >= s32SampleRate)
        u32DevMinBufLen = MIN_FRAME_LEN << 2;
    else
        u32DevMinBufLen = MIN_FRAME_LEN << 3;

    if (AUDIO_CHANNEL_MONO != enSoundMode) {
        u32DevMinBufLen = u32DevMinBufLen << 1;
    }

    return u32DevMinBufLen;
}

static inline unsigned int ak_get_max_frame_len(int s32SampleRate, \
enum ak_audio_sample_bit enSampleBits, enum ak_audio_channel_type enSoundMode)
{
    unsigned int u32DevMaxBufLen = 0;

    if (AK_AUDIO_SAMPLE_RATE_48000 >= s32SampleRate)
        u32DevMaxBufLen = MAX_FRAME_LEN >> 1;
    else
        u32DevMaxBufLen = MAX_FRAME_LEN ;

    if (AUDIO_CHANNEL_MONO != enSoundMode) {
        u32DevMaxBufLen =  u32DevMaxBufLen << 1;
    }
    return u32DevMaxBufLen;
}
#endif
