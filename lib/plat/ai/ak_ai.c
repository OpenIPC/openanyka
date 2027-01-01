// SPDX-License-Identifier: MIT
/* libplat_ai/ak_ai.c: reconstructed from the machine code of Anyka's AK3918AV130
 * libplat_ai, which is published without its source.
 */
#include "ak_thread.h"
#include "ak_common.h"
#include "ak_log.h"
#include <stddef.h>
#include "ak_ai.h"
#include "ak_mem.h"
#include <stdio.h>
#include <string.h>
#include "ak_dbg.h"
#include <stdint.h>
#include <sys/stat.h>
#include <unistd.h>
#include "ak_common_audio.h"
#include <stdlib.h>

struct AiDbgFile {
	FILE *file;
	unsigned int limit;
	unsigned int written;
};
/* Payload of IOC_PREPARE, from the driver's ak_pcm.h. */
struct akpcm_pars {
	unsigned int id;
	unsigned int rate;
	unsigned int channels;
	unsigned int sample_bits;
	unsigned int period_bytes;
	unsigned int periods;
	unsigned int reserved;
};
typedef void (*vqe_dump_callback_t)(int, int, int, char *, int *);

static int AiCheckMicNumSoundModeChn(void *dev_ctrl, int mic_num);
static int DestroyChBuf(void *dev_ctrl);
static void AiDestroyDevBuf(void *ai);
static int CpDevInfoDbgStr(char *buf, int dev, char *title);
static int AiSetDebugInfo(void *ai);
static int AiDevDeinit(int *ai_handle);
static void SetDbgNumInfo(int dev, int ch, char *title, int num);
static int AiOpenDbgFile(char *channel, const char *path, const char *name);
static void *AiGetChnHandle(int dev_id, int channel_id);
static int AiSampleSoundModeCondition(int sample_rate, int vqe_type);
static int InitChBuf(int dev_id, void *dev_ctrl);
static int InitChBufByChId(void *dev_ctrl, int dev_id, int channel_id);
static int EnableVqeBeforeEnableCh(unsigned int channel, char **attr, int type, unsigned int value);
static int AiGetSource(int fd, int *source);
static int GetMuteStat(int ai_handle_id, int source_type, int *muted);
static int AiSetSource(int fd, int source);
static int AiGetGain(void *dev_ctrl, int channel_id, int *gain);
static int SetGain(int *ai_handle, int *device_id, int channel, unsigned int gain);
static int AiSetSourceAndGain(void *dev_ctrl, unsigned int channel_id, int gain, int enable);
static int IninDevMem(int dev_id);
static int AiSetDrvDGain(int ai_handle_id, int *device_id, int gain);
static void AiVqeDeinit(void *ai_channel);
static int SetDumpEnable(uint32_t *dev_id, uint32_t enable);
static int DetStartRunning(void *state);
static void AiWriteDbgFile(struct AiDbgFile *state, const void *data, unsigned int size);
static int SendDataToVqeForOneCh(unsigned int *read_dev_count, unsigned char *channel, unsigned char *data, unsigned int len, unsigned long long ts);
static void *AiCapturePcmThread(void *arg);
static int DetStopRunning(void *state);
static int AiGetFrmNoBlock(unsigned char *channel, struct frame *pcm_frame);
static int AiCheckSaveFileParam(struct ak_audio_save_file_info *info);
static int SetDetChNrAndAgc(int *chn_id, void **vqe_attr);
static int AiDGainAdjust(int dev_id, int direction);
static int SetDetChNr(int *chn_id, void **vqe_attr);
const char *ak_ai_get_version(void);
void ak_ai_print_filter_info(void);
int ak_ai_get_params(int ai_handle_id, struct ak_audio_data_attr *pcm_attr);
int AK_MPI_AI_Enable(unsigned int dev_id);
int ak_ai_open(const struct ak_audio_in_param *param, int *ai_handle_id);
int AK_MPI_AI_Disable(unsigned int dev_id);
int ak_ai_start_capture(int ai_handle_id);
static int DetectEnable(void);
int ak_ai_stop_capture(int ai_handle_id);
int ak_ai_close(int ai_handle_id);
static int DetectDisable(void);
int AK_MPI_AI_SetMute(unsigned int dev_id, unsigned int channel_id, unsigned int enable);
int ak_ai_set_gain(int ai_handle_id, int gain);
int AK_MPI_AI_GetMute(unsigned int dev_id, unsigned int channel_id, int *mute);
int ak_ai_get_gain(int ai_handle_id, int *gain);
int ak_ai_set_volume(int ai_handle_id, int db);
int ak_ai_get_volume(int ai_handle_id, int *db);
int ak_ai_get_frame(int ai_handle_id, struct frame *pcm_frame, unsigned char block);
int ak_ai_release_frame(int ai_handle_id, struct frame *pcm_frame);
static void *DetectThread(void *arg);
unsigned int AK_MPI_AI_SetDrvBufPeriods(unsigned int dev_id, unsigned int channel_id, int periods);
int AK_MPI_AI_GetDrvBufPeriods(unsigned int dev_id, unsigned int channel_id, int *periods);
unsigned int AK_MPI_AI_SetThreadPriority(unsigned int dev_id, unsigned int channel_id, int priority);
int AK_MPI_AI_GetThreadPriority(unsigned int dev_id, unsigned int channel_id, int *priority);
int ak_ai_set_driver_buf_periods(int periods);
int ak_ai_get_driver_buf_periods(int *periods);
int ak_ai_set_thread_priority(int priority);
int ak_ai_get_thread_priority(int *priority);
int ak_ai_set_aec_driver_buf_periods(int periods);
int ak_ai_get_aec_driver_buf_periods(int *periods);
int ak_ai_set_aec_thread_priority(int priority);
int ak_ai_get_aec_thread_priority(int *priority);
int ak_ai_set_lib_print_level(int ai_handle_id, int print_level);
int ak_ai_save_file(int ai_handle_id, struct ak_audio_save_file_info *save_file_info);
int AK_MPI_AI_EnableVqe(int dev_id, int channel_id, int type);
int AK_MPI_AI_DisableVqe(int dev_id, int channel_id, int type);
int AK_MPI_AI_SetVqeAttr(int dev_id, int channel_id, int type, void *attr);
int AK_MPI_AI_GetVqeAttr(int dev_id, int channel_id, int type, void *attr);
int ak_ai_enable_nr(int ai_handle_id, int nr_enable);
int ak_ai_enable_agc(int ai_handle_id, int agc_enable);
int ak_ai_enable_aec(int ai_handle_id, int aec_enable);
int ak_ai_enable_eq(int ai_handle_id, int enable);
int ak_ai_enable_hs(int ai_handle_id, int hs_enable);
int ak_ai_set_nr_attr(int ai_handle_id, struct ak_audio_nr_attr *nr_attr);
int ak_ai_get_nr_attr(int ai_handle_id, struct ak_audio_nr_attr *nr_attr);
int ak_ai_set_agc_attr(int ai_handle_id, struct ak_audio_agc_attr *agc_attr);
int ak_ai_get_agc_attr(int ai_handle_id, struct ak_audio_agc_attr *agc_attr);
int ak_ai_set_aec_attr(int ai_handle_id, struct ak_audio_aec_attr *aec_attr);
int ak_ai_get_aec_attr(int ai_handle_id, struct ak_audio_aec_attr *aec_attr);
int ak_ai_set_eq_attr(int ai_handle_id, struct ak_audio_eq_attr *eq_attr);
int ak_ai_get_eq_attr(int ai_handle_id, struct ak_audio_eq_attr *eq_attr);
int ak_ai_set_aslc_attr(int ai_handle_id, struct ak_audio_aslc_attr *aslc_attr);
int ak_ai_get_aslc_attr(int ai_handle_id, struct ak_audio_aslc_attr *aslc_attr);
int ak_ai_set_hs_attr(int ai_handle_id, struct ak_audio_hs_attr *hs_attr);
int ak_ai_get_hs_attr(int ai_handle_id, struct ak_audio_hs_attr *hs_attr);
int ak_ai_load_ch_conf(int ai_handle_id, char *pch_conf_file, char *pch_section);
int ak_ai_set_frame_length(int ai_handle_id, int frame_length);
int ak_ai_get_frame_length(int ai_handle_id, int *frame_length);
unsigned int AK_MPI_AI_SetDumpCb(unsigned int dev_id, unsigned int chn_id, vqe_dump_callback_t callback);
int ak_ai_get_source_frame(int ai_handle_id, struct frame *pcm_frame, unsigned char block);
int ak_ai_release_source_frame(int ai_handle_id, struct frame *pcm_frame);
int ak_ai_reset_source_frame_list(int ai_handle_id);
int ak_ai_reset_params(int ai_handle_id, struct ak_audio_in_param *param, int frame_length);
int ak_ai_set_source(int ai_handle_id, enum ak_ai_source src);
int ak_ai_get_source(int ai_handle_id, int *source);
int ak_ai_enable_vad(int ai_handle_id, int vad_enable);
int ak_ai_set_vad_attr(int ai_handle_id, struct ak_audio_vad_attr *vad_attr);
int ak_ai_get_vad_attr(int ai_handle_id, struct ak_audio_vad_attr *vad_attr);
int ak_ai_get_vad_status(int ai_handle_id, struct ak_audio_vad_status *vad_status);
int ak_ai_get_vad_status_ex(int ai_handle_id, struct ak_audio_vad_status_ex *vad_status);
int ak_ai_set_vad_npu_attr(int ai_handle_id, struct ak_audio_vad_npu_attr *vad_npu_attr);
int ak_ai_get_vad_npu_attr(int ai_handle_id, struct ak_audio_vad_npu_attr *vad_npu_attr);
int ak_ai_get_handle_id(int dev_id, int *ai_handle_id);
int ak_ai_print_runtime_status(int ai_handle_id);
int ak_ai_save_aec_dump_file(int ai_handle_id, int enable);
int ak_ai_set_aec_dump_file_info(int ai_handle_id, struct ak_audio_save_file_info *save_file_info);
int ak_ai_get_dev_buf_size(int ai_handle_id, int *dev_buf_size);
int ak_ai_load_dev_conf(int dev_id, char *pch_conf_file, char *pch_section);
int ak_ai_amp_register(struct ak_amp_msg_reg *amp_reg);

extern ak_rwlock_t tAiMux;
extern int osal_ai_reset_buf(int fd);
static void AiDestroyDevBuf(void *ai);
static const char *const pchVqeTypeStr[];
extern int osal_ai_get_source(int fd, int *source);
static int AiGetSource(int fd, int *source);
extern int osal_ai_set_source(int fd, int source);
static int CpDevInfoDbgStr(char *buf, int dev_id, char *title);
extern int osal_ai_get_gain(int fd, int *gain);
extern int osal_ai_set_gain(int fd, unsigned int gain);
static int CpDevInfoDbgStr(char *buf, int dev, char *title);
static int AiSetSource(int fd, int source);
static int GetMuteStat(int ai_handle_id, int source_type, int *muted);
static int SetGain(int *ai_handle, int *device_id, int channel,
		   unsigned int gain);
extern int osal_ai_set_digital_gain(int ai_handle_id, int enable, int gain);
extern int VqeAiClose(int handle);
extern int VqeEnableDump(int direction, uint32_t dev_id, int enable);
extern void DumpFileEnableDef(uint32_t enable);
static void *DetectThread(void *arg);
static void AiWriteDbgFile(struct AiDbgFile *state, const void *data,
			   unsigned int size);
extern int VqeSendAdc(unsigned int user_id, void *data, int data_len,
		      uint64_t ts);
static int SendDataToVqeForOneCh(unsigned int *read_dev_count,
				 unsigned char *channel, unsigned char *data,
				 unsigned int len, unsigned long long ts);
extern int osal_ai_get_pcm_timer(int fd, uint64_t *dev_ts);
extern int osal_ai_read(int fd, void *data, int data_len, int *read_len);
extern unsigned int __aeabi_uidiv(unsigned int numerator,
				  unsigned int denominator);
extern int VqeGetAdc(uint32_t user_id, uint8_t *data_out, int out_buf_len,
		     int *out_len, uint64_t *ts);
static void *AiGetChnHandle(int dev_id, int channel_id);
static int AiSetDrvDGain(int ai_handle_id, int *device_id, int gain);
extern int osal_ai_get_digital_gain(int ai_handle_id, int *enable, int *gain);
static const char achAiVersion[];
extern char *VqeGetFilterVersion(void);
static int IninDevMem(int dev_id);
static int DestroyChBuf(void *dev_ctrl);
static int AiCheckMicNumSoundModeChn(void *dev_ctrl, int mic_num);
extern const char *osal_get_version(void);
extern const char *AK_MPI_AUDIO_DETECT_GetVersion(void);
extern int osal_ai_open(int dev_id, int *adc_fd);
extern int osal_ai_close(int fd);
extern int osal_ai_get_mic_info(int fd, int *mic_info);
static int AiSetDebugInfo(void *ai);
extern int AK_MPI_AI_Enable(unsigned int dev_id);
static int InitChBuf(int dev_id, void *dev_ctrl);
static void *AiCapturePcmThread(void *arg);
static int AiDGainAdjust(int dev_id, int direction);
static int AiDevDeinit(int *ai_handle);
static int AiGetGain(void *dev_ctrl, int channel_id, int *gain);
static void AiVqeDeinit(void *ai_channel);
static int InitChBufByChId(void *dev_ctrl, int dev_id, int channel_id);
static void SetDbgNumInfo(int dev, int ch, char *title, int num);
static int SetDumpEnable(uint32_t *dev_id, uint32_t enable);
extern int osal_ai_capture_resume(int fd);
extern int osal_ai_get_adc_actual_rate(int fd, int *sample_rate);
extern int osal_ai_set_param(int fd, void *dev_pars);
extern int VqeAiOpen(int dev_id, int chn_id, struct ak_audio_data_attr *attr,
		     unsigned int actual_rate, char *conf_file, int *arg6,
		     int *user_id, int mic_num, int src_cnt, int *dma_attr,
		     int sync_comp);
extern int VqeSetAiJitterbufUpperBound(uint32_t user_id, int upper_bound_ms);
extern int VqeSetAiAllConfig(unsigned int user_id, void *conf);
extern int VqeSetAiNr(uint32_t user_id, struct ak_audio_nr_attr *nr_attr);
extern int VqeSetAiAgc(uint32_t user_id, struct ak_audio_agc_attr *agc_attr);
extern int VqeSetAiAec(unsigned int user_id, void *aec_attr);
extern int VqeSetAiEq(uint32_t user_id, struct ak_audio_eq_attr *attr);
extern int VqeSetAiAslc(int vqe_id, struct ak_audio_aslc_attr *aslc_attr,
			int (*dgain_adjust)(int dev_id, int direction));
extern int VqeSetAiHs(uint32_t user_id, struct ak_audio_hs_attr *hs_attr);
static int DetStartRunning(void *state);
extern int AK_MPI_AUDIO_DETECT_Init(unsigned int user_id,
				    unsigned int sample_rate,
				    unsigned int sample_bits,
				    unsigned int sound_mode,
				    unsigned int type, const void *detect_attr);
extern int AK_MPI_AUDIO_DETECT_SetAttr(unsigned int user_id, int type,
				       void *attr);
extern int AK_MPI_AI_Disable(unsigned int dev_id);
static int DetStopRunning(void *state);
extern int AK_MPI_AUDIO_DETECT_DeInit(int user_id);
static int AiSetSourceAndGain(void *dev_ctrl, unsigned int channel_id,
			      int gain, int enable);
extern int AK_MPI_AI_SetMute(unsigned int dev_id, unsigned int channel_id,
			     unsigned int enable);
extern int AK_MPI_AI_GetMute(unsigned int dev_id, unsigned int channel_id,
			     int *mute);
extern int VqeGetAiAslc(int vqe_id, struct ak_audio_aslc_attr *aslc_attr);
static int AiGetFrmNoBlock(unsigned char *channel, struct frame *pcm_frame);
extern int AK_MPI_AUDIO_DETECT_Process(unsigned int user_id, void *inbuf,
				       unsigned int inlen,
				       void **detect_result);
extern unsigned int AK_MPI_AI_SetDrvBufPeriods(unsigned int dev_id, unsigned int channel_id, int periods);
extern int AK_MPI_AI_GetDrvBufPeriods(unsigned int dev_id, unsigned int channel_id, int *periods);
extern unsigned int AK_MPI_AI_SetThreadPriority(unsigned int dev_id, unsigned int channel_id, int priority);
extern int AK_MPI_AI_GetThreadPriority(unsigned int dev_id, unsigned int channel_id, int *priority);
extern int VqeSetLibPrintLevel(int print_level);
static int AiCheckSaveFileParam(struct ak_audio_save_file_info *info);
static int AiOpenDbgFile(char *channel, const char *path, const char *name);
static int AiSampleSoundModeCondition(int sample_rate, int vqe_type);
static int EnableVqeBeforeEnableCh(unsigned int channel, char **attr, int type,
				   unsigned int value);
extern int VqeGetAiNr(uint32_t user_id, void *output);
extern int VqeGetAiAgc(uint32_t user_id, struct ak_audio_agc_attr *agc_attr);
extern int VqeGetAiAec(uint32_t user_id, void *output);
extern int VqeGetAiEq(uint32_t user_id, void *output);
extern int VqeGetAiHs(uint32_t user_id, struct ak_audio_hs_attr *hs_attr);
extern int AK_MPI_AI_EnableVqe(int dev_id, int channel_id, int type);
extern int AK_MPI_AI_DisableVqe(int dev_id, int channel_id, int type);
extern int AK_MPI_AI_SetVqeAttr(int dev_id, int channel_id, int type,
				void *attr);
extern int AK_MPI_AI_GetVqeAttr(int dev_id, int channel_id, int type,
				void *attr);
extern int VqeParseStr(char *file, char *section, void *entries, int count);
extern int VqeAiLoadConf(unsigned int user_id, const char *file_name,
			 const char *section, void *entries, int entry_count);
extern int VqeSetDumpCallback(vqe_dump_callback_t callback);
static int DetectEnable(void);
static int DetectDisable(void);
static int SetDetChNr(int *chn_id, void **vqe_attr);
static int SetDetChNrAndAgc(int *chn_id, void **vqe_attr);
extern int AK_MPI_AUDIO_DETECT_GetAttr(int dev_id, int channel_id,
				       void *attr);
extern void DumpFileSetInfo(const void *info);
extern int VqeRegisterRpmsg(int user, int *callbacks);

/* SDK ak_ai.o .rodata+0x94, indexed by the VQE type. */
static const char *const pchVqeTypeStr[6] = {
	"NR", "AGC", "AEC", "EQ", "ASLC", "HS",
};
static const char achAiVersion[19] = "libplat_ai V1.5.01";
/*
 * SDK ak_ai.o .data, in stock order: the lock of all devices and the device
 * records. The functions address it by byte offset. The section attribute keeps
 * the object, which holds a pointer, out of .data.rel. The edits above remove
 * the declarations of the other objects: the merger puts those first, and the
 * compiler would then place stAiDevCtrl behind them.
 */
static union {
	struct {
		int first;	/* no function uses it */
		ak_rwlock_t *lock;
		void *dev[20];
	} ctrl;
	unsigned char bytes[88];
} stAiDevCtrl __attribute__((section(".data"))) = {
	.ctrl = { .lock = &tAiMux },
};
static unsigned int u32AiPrdNum = 16;
static unsigned int u32LoopbackPrdNum = 8;
static int s32AiPriority = 50;
static int s32LoopbackPriority = 50;
static int s32SyncComp = 170;
/* SDK ak_ai.o .bss */
static int s32Count_8988;
/* static of SendDataToVqeForOneCh() */
static int s32DetFlag;

static int AiCheckMicNumSoundModeChn(void *dev_ctrl, int mic_num)
{
	unsigned char *device = dev_ctrl;
	unsigned int src_cnt;
	int max_chn;
	int i;

	if (mic_num <= 0) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] ERROR: no such resource is configured in dts\n",
			 __func__, 0x1e5);
		return 0x101;
	}

	src_cnt = *(unsigned int *)(device + 0x30);
	if (src_cnt != 1 && src_cnt != (unsigned int)mic_num) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] ERROR: u32SrcCnt:%d must be 1 or equal with mic number:%d\n",
			 __func__, 0x1eb, src_cnt, mic_num);
		return 0x101;
	}

	if (mic_num == 1) {
		/* +0x2c is the sound mode; only logged, not rejected. */
		if (!(src_cnt <= 1 && *(unsigned int *)(device + 0x2c) == 1))
			ak_print(MODULE_ID_AI, LOG_LEVEL_NOTICE,
				 "[%s:%d] NOTICE: Single mic                                 and SoundMode is STEREO\n",
				 __func__, 0x1f3);
	} else if (mic_num == 2) {
		if (src_cnt == *(unsigned int *)(device + 8) &&
		    *(int *)(device + 0x2c) != 1) {
			ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
				 "[%s:%d] ERROR: If multi-mic,mic_num = chncnt,                                SoundMode must be mono mode\n",
				 __func__, 0x1f9);
			return 0x101;
		}
	}

	/* Highest channel index that has a channel buffer. */
	max_chn = -1;
	for (i = 0; i < 8; i++) {
		if (*(void **)(device + 0x44 + i * 4) != 0 && i > max_chn)
			max_chn = i;
	}

	/* Vendor quirk: an index equal to the channel count is accepted. */
	if (max_chn != -1 &&
	    *(unsigned int *)(device + 0x34) < (unsigned int)max_chn) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] ERROR: s32AiChnId=%d must                             less than u32ChnCnt %d\n",
			 __func__, 0x20a, max_chn,
			 *(unsigned int *)(device + 0x34));
		return 0x101;
	}

	return 0;
}

static int DestroyChBuf(void *dev_ctrl)
{
	unsigned char *device = dev_ctrl;
	unsigned int i;

	if (device == NULL) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] pstDev is null\n", __func__, 0x986);
		return 0x100;
	}

	for (i = 0; i < *(unsigned int *)(device + 0x34); i++) {
		unsigned char **slot = (unsigned char **)(device + 0x44 + i * 4);
		unsigned char *channel = *slot;

		if (channel == NULL)
			continue;

		if (*(int *)(channel + 0xc) != 0) {
			ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
				 "[%s:%d] dev not disable chn id :%d!\n",
				 __func__, 0x98c, i);
			return ERROR_AI_CHN_RUNNING;
		}
		if (*(void **)(channel + 0x14) != NULL) {
			ak_mem_free(*(void **)(channel + 0x14));
			*(void **)(*slot + 0x14) = NULL;
			channel = *slot;
		}
		if (*(void **)(channel + 0x18) != NULL) {
			ak_mem_free(*(void **)(channel + 0x18));
			*(void **)(*slot + 0x18) = NULL;
			channel = *slot;
		}
		ak_mem_free(channel);
		*slot = NULL;
	}

	return 0;
}

static void AiDestroyDevBuf(void *ai)
{
	if (*(void **)((char *)ai + 0x64) != NULL) {
		ak_mem_free(*(void **)((char *)ai + 0x64));
		*(void **)((char *)ai + 0x64) = NULL;
	}
	if (*(void **)((char *)ai + 0x6c) != NULL) {
		ak_mem_free(*(void **)((char *)ai + 0x6c));
		*(void **)((char *)ai + 0x6c) = NULL;
	}
	if (*(void **)((char *)ai + 0x74) != NULL) {
		ak_mem_free(*(void **)((char *)ai + 0x74));
		*(void **)((char *)ai + 0x74) = NULL;
	}
}

static int CpDevInfoDbgStr(char *buf, int dev, char *title)
{
	if (strlen(title) > 24) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] ERROR: pcTitle too long!\n",
			 "CpDevInfoDbgStr", 0x185);
	}

	return sprintf(buf, "Dev%d_%s", dev, title);
}

static int AiSetDebugInfo(void *ai)
{
	ak_set_debug_num_info(MODULE_ID_AI, DBG_TYPE_PARAM, "AiSampleRate",
			      *(int *)((char *)ai + 0x24));
	ak_set_debug_num_info(MODULE_ID_AI, DBG_TYPE_PARAM, "AiSoundMode",
			      *(int *)((char *)ai + 0x2c));
	ak_set_debug_num_info(MODULE_ID_AI, DBG_TYPE_PARAM, "AiSampleBits",
			      *(int *)((char *)ai + 0x28));
	ak_set_debug_num_info(MODULE_ID_AI, DBG_TYPE_PARAM, "AiSrcCnt",
			      *(int *)((char *)ai + 0x30));
	ak_set_debug_num_info(MODULE_ID_AI, DBG_TYPE_PARAM, "AiChnCnt",
			      *(int *)((char *)ai + 0x34));
	return 0;
}

static int AiDevDeinit(int *ai_handle)
{
	int result = osal_ai_reset_buf(*ai_handle);

	if (result != 0) {
		ak_print(5, 1, "[%s:%d] osal_ai_reset_buf failed!\n",
			 "AiDevDeinit", 0x741);
		*ai_handle = -1;
		result = -1;
	}
	AiDestroyDevBuf(ai_handle);
	return result;
}

static void SetDbgNumInfo(int dev, int ch, char *title, int num)
{
	char buf[32];

	memset(buf, 0, sizeof(buf));
	if (strlen(title) > 22) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] ERROR: pcTitle too long!\n",
			 "SetDbgNumInfo", 0x162);
	}
	snprintf(buf, sizeof(buf), "Dev%d_Ch%d_%s", dev, ch, title);
	ak_set_debug_num_info(MODULE_ID_AI, DBG_TYPE_STAT, buf, num);
}

/*
 * channel + 0x20 and channel + 0x2c are the input and output debug files,
 * each a FILE pointer followed by two words (size limit, bytes written).
 */
static int AiOpenDbgFile(char *channel, const char *path, const char *name)
{
	char input_name[522];
	/*
	 * The output name can take 525 bytes with maximum-length arguments;
	 * the stock frame has 528 bytes here although only 522 are cleared.
	 */
	char output_name[528];
	size_t length;

	length = strlen(path);
	if (length - 1 > 254) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] pchFilePath length = %d ,        0< path_size < %d \n",
			 __func__, 0x78b, (int)length, 256);
		return 0x101;
	}
	length = strlen(name);
	if (length - 1 > 254) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] pchFileName length = %d ,      0< name_size < %d\n",
			 __func__, 0x792, (int)length, 256);
		return 0x101;
	}

	memset(input_name, 0, sizeof(input_name));
	sprintf(input_name, "%s%s%s", path, name, "_input.pcm");
	ak_print(MODULE_ID_AI, LOG_LEVEL_NOTICE,
		 "[%s:%d] input_full_name =%s\n", __func__, 0x79e, input_name);
	*(FILE **)(channel + 0x20) = fopen(input_name, "w+");
	if (*(FILE **)(channel + 0x20) == NULL) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] open %s error\n", __func__, 0x7a4,
			 input_name);
		goto fail;
	}

	memset(output_name, 0, 522);
	sprintf(output_name, "%s%s%s", path, name, "_output_ch.pcm");
	ak_print(MODULE_ID_AI, LOG_LEVEL_NOTICE,
		 "[%s:%d] output_full_name =%s\n", __func__, 0x7b3,
		 output_name);
	*(FILE **)(channel + 0x2c) = fopen(output_name, "w+");
	if (*(FILE **)(channel + 0x2c) != NULL)
		return 0;
	ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
		 "[%s:%d] open %s error\n", __func__, 0x7ba, output_name);

fail:
	if (*(FILE **)(channel + 0x20) != NULL) {
		fclose(*(FILE **)(channel + 0x20));
		*(FILE **)(channel + 0x20) = NULL;
		*(unsigned int *)(channel + 0x24) = 0;
		*(unsigned int *)(channel + 0x28) = 0;
	}
	if (*(FILE **)(channel + 0x2c) != NULL) {
		fclose(*(FILE **)(channel + 0x2c));
		*(FILE **)(channel + 0x2c) = NULL;
		*(unsigned int *)(channel + 0x30) = 0;
		*(unsigned int *)(channel + 0x34) = 0;
	}
	return 0x10d;
}

static void *AiGetChnHandle(int dev_id, int channel_id)
{
	unsigned char *device;
	void *channel;

	/* device pointers start at +8; dev_id is not range checked */
	device = *(unsigned char **)(stAiDevCtrl.bytes + (dev_id + 2) * 4);
	if (device == NULL) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] ERROR: stAiDevCtrl[%d] is NULL\n",
			 __func__, 0x370, dev_id);
		return NULL;
	}

	if ((unsigned int)channel_id > 7) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] ERROR: chnid is [0,%d], now is %d\n",
			 __func__, 0x376, 7, channel_id);
		return NULL;
	}

	channel = *(void **)(device + channel_id * 4 + 0x44);
	if (channel == NULL) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_WARNING,
			 "[%s:%d] WARNING: pstChnInfo[%d] is NULL\n",
			 __func__, 0x37b, channel_id);
		return channel;
	}

	if (dev_id != *(int *)channel) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] ERROR: AiDevId-AiChnId %d and AiChnId %dis not match\n",
			 __func__, 0x381, *(int *)channel, dev_id);
		return NULL;
	}

	return channel;
}

static int AiSampleSoundModeCondition(int sample_rate, int vqe_type)
{
	if (sample_rate == 8000 || sample_rate == 16000)
		return 0;

	ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
		 "[%s:%d] %s no support %d sample rate\n",
		 "AiSampleSoundModeCondition", 0x195,
		 pchVqeTypeStr[vqe_type], sample_rate);
	return 0x101;
}

static int InitChBuf(int dev_id, void *dev_ctrl)
{
	unsigned char *device = dev_ctrl;
	unsigned int i;

	for (i = 0; i < *(unsigned int *)(device + 0x34); i++) {
		unsigned char **slot = (unsigned char **)(device + 0x44 + i * 4);

		if (*slot != NULL)
			continue;

		*slot = ak_mem_alloc(MODULE_ID_AI, 0xd0);
		if (*slot == NULL) {
			ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
				 "[%s:%d] ak_mem_alloc failed!\n",
				 __func__, 0x952);
			return 0x102;
		}

		memset(*slot, 0, 0xd0);
		*(unsigned int *)(*slot + 4) = i;
		*(int *)*slot = dev_id;
		*(int *)(*slot + 0x40) = -1;
	}

	return 0;
}

static int InitChBufByChId(void *dev_ctrl, int dev_id, int channel_id)
{
	unsigned char *device = dev_ctrl;
	unsigned char **slot;
	unsigned int channel_count = *(unsigned int *)(device + 0x34);

	/* no range check when the channel count is zero */
	if (channel_count != 0 &&
	    channel_count - 1 < (unsigned int)channel_id) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] s32AiChnId %d more than chncnt\n",
			 __func__, 0x966, channel_id);
		return 0x101;
	}

	slot = (unsigned char **)(device + channel_id * 4 + 0x44);
	if (*slot != NULL) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_WARNING,
			 "[%s:%d] WARNING: s32AiChnId %d has exist\n",
			 __func__, 0x96c, channel_id);
		return 0;
	}

	*slot = ak_mem_alloc(MODULE_ID_AI, 0xd0);
	if (*slot == NULL) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] ak_mem_alloc failed!\n", __func__, 0x973);
		return 0x102;
	}

	memset(*slot, 0, 0xd0);
	*(int *)(*slot + 0x40) = -1;
	*(int *)*slot = dev_id;
	memset(*slot + 0x2c, 0, 0xc);
	memset(*slot + 0x20, 0, 0xc);
	return 0;
}

static int EnableVqeBeforeEnableCh(unsigned int channel, char **attr, int type,
			    unsigned int value)
{
	char *p = *attr;

	if (!p) {
		p = ak_mem_alloc_(MODULE_ID_AI, 0xf0, __func__,
				  ak_get_os_timestamp());
		*attr = p;
		if (!p) {
			ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
				 "[%s:%d] ERROR: CH%d Malloc pstChn->pstAiVqeAttr failed!\n",
				 __func__, 0xaab, channel);
			return 0x102;
		}
		memset(p, 0, 0xf0);
	}

	switch (type) {
	case 0:
		if (!*(uint32_t *)(p + 0xe8))
			*(uint16_t *)(p + 0xe4) = 0xffd8;
		*(uint32_t *)(p + 0xec) = value;
		*(uint32_t *)(p + 0xe8) = 0xc;
		break;
	case 1:
		if (!*(uint32_t *)(p + 0x2c)) {
			*(uint16_t *)(p + 0x26) = 0;
			*(uint32_t *)(p + 0x20) = 0x6000;
			*(uint16_t *)(p + 0x24) = 4;
			*(uint16_t *)(p + 0x28) = 0x28;
		}
		*(uint32_t *)(p + 0x30) = value;
		*(uint32_t *)(p + 0x2c) = 0x14;
		break;
	case 2:
		if (!*(uint32_t *)(p + 0x10)) {
			*(uint16_t *)(p + 2) = 0x400;
			*(uint16_t *)p = 0x400;
			*(uint16_t *)(p + 4) = 0x200;
		}
		*(uint32_t *)(p + 8) = value;
		*(uint32_t *)(p + 0x10) = 0x20;
		break;
	case 3:
		p[0xbc] = value;
		break;
	case 5:
		*(uint32_t *)(p + 0xcc) = value;
		*(uint32_t *)(p + 0xc8) = 0x1c;
		break;
	default:
		ak_print(MODULE_ID_AI, LOG_LEVEL_WARNING,
			 "[%s:%d] now not support type\n", __func__, 0xad9);
		return 0x101;
	}

	return 0;
}

static int AiGetSource(int fd, int *source)
{
	int value = 2;

	if (source == NULL) {
		ak_print(5, 1, "[%s:%d] ERROR: s32GetSrc is point null\n",
			 "AiGetSource", 0x444);
		return 0x100;
	}

	if (osal_ai_get_source(fd, &value) != 0) {
		ak_print(5, 1, "[%s:%d] ERROR: osal_ai_get_source failed\n",
			 "AiGetSource", 0x448);
		return 0x0500000c;
	}

	*source = value;
	return 0;
}

static int GetMuteStat(int ai_handle_id, int source_type, int *muted)
{
	unsigned int source = 0;
	int result = AiGetSource(ai_handle_id, (int *)&source);

	if (result != 0) {
		ak_print(5, 1, "[%s:%d] ERROR: AiGetSource failed, ret = %d\n",
			 "GetMuteStat", 0x47a, result);
		return 0x0500000c;
	}

	if (source_type == 1)
		*muted = (source & 0x0f) == 0;
	else
		*muted = (source & 0xf0) == 0;
	return 0;
}

static int AiSetSource(int fd, int source)
{
	int current_source = 2;
	int result = osal_ai_get_source(fd, &current_source);

	if (result == 0) {
		if (current_source == source || osal_ai_set_source(fd, source) == 0)
			return 0;
		ak_print(5, 1, "[%s:%d] osal_ai_set_source failed\n",
			 "AiSetSource", 0x432);
	} else {
		ak_print(5, 1, "[%s:%d] osal_ai_get_source failed\n",
			 "AiSetSource", 0x42c);
	}

	return 0x0500000c;
}

/*
 * dev_ctrl: +0 fd, +4 device id, +8 mic number, +0x30 source count,
 * +0x34 channel count. The three blocks below are inlined static helpers;
 * their names come from the __func__ strings.
 */
static int AiGetGain(void *dev_ctrl, int channel_id, int *gain)
{
	unsigned char *device = dev_ctrl;
	char debug_info[32];
	int source;
	unsigned int value;
	unsigned int src_cnt;
	unsigned int chn_cnt;
	int result;

	if (*(int *)(device + 4) == 1) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_WARNING,
			 "[%s:%d] get gain not support PDM\n",
			 __func__, 0x671);
		return 0;
	}

	if (*(int *)(device + 8) <= 1) {
		/* SingleMicGetGain */
		source = 0;
		value = 0;
		memset(debug_info, 0, sizeof(debug_info));
		result = AiGetSource(*(int *)device, &source);
		if (result != 0) {
			ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
				 "[%s:%d] ERROR: AiGetSource failed, ret = %d\n",
				 "SingleMicGetGain", 0x61b, result);
			goto single_failed;
		}
		if (source == 0)
			ak_print(MODULE_ID_AI, LOG_LEVEL_WARNING,
				 "[%s:%d] WARNING: Now is mute!\n",
				 "SingleMicGetGain", 0x61e);
		result = osal_ai_get_gain(*(int *)device, (int *)&value);
		if (result != 0) {
			ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
				 "[%s:%d] ERROR: osal_ai_get_gain failed, ret = %d\n",
				 "SingleMicGetGain", 0x621, result);
			goto single_failed;
		}
		*gain = value & 0xff;
		ak_print(MODULE_ID_AI, LOG_LEVEL_NOTICE,
			 "[%s:%d] Notice: *s32Gain = 0x%x\n",
			 "SingleMicGetGain", 0x623, value & 0xff);
		CpDevInfoDbgStr(debug_info, *(int *)(device + 4),
				"SingleMic_Gain");
		ak_dbg_json(MODULE_ID_AI, DBG_TYPE_STAT, 1, debug_info, *gain);
		return result;

single_failed:
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] ERROR: SingleMicGetGain failed, ret = %d\n",
			 __func__, 0x684, 0x0500000c);
		return 0x0500000c;
	}

	ak_print(MODULE_ID_AI, LOG_LEVEL_NOTICE,
		 "[%s:%d] Notice: multi-mic \n", __func__, 0x678);

	src_cnt = *(unsigned int *)(device + 0x30);
	if (src_cnt == 1) {
		/* MultiMicSingleChannelGetGain */
		source = 0;
		value = 0;
		memset(debug_info, 0, sizeof(debug_info));
		result = AiGetSource(*(int *)device, &source);
		if (result != 0) {
			ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
				 "[%s:%d] ERROR: AiGetSource failed, ret = %d\n",
				 "MultiMicSingleChannelGetGain", 0x5f0,
				 result);
			goto single_channel_failed;
		}
		/* both nibbles of the source must match */
		if ((source & 0xf0) != ((source << 4) & 0xff)) {
			ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
				 "[%s:%d] ERROR: get s32Source, s32Source = 0x%x\n",
				 "MultiMicSingleChannelGetGain", 0x603,
				 source);
			goto single_channel_failed;
		}
		if ((source & 0xf) == 0)
			ak_print(MODULE_ID_AI, LOG_LEVEL_WARNING,
				 "[%s:%d] WARNING: Now is mute!\n",
				 "MultiMicSingleChannelGetGain", 0x5f4);
		result = osal_ai_get_gain(*(int *)device, (int *)&value);
		if (result != 0) {
			ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
				 "[%s:%d] ERROR: osal_ai_get_gain failed, ret = %d\n",
				 "MultiMicSingleChannelGetGain", 0x5f7,
				 result);
			goto single_channel_failed;
		}
		if ((value & 0xff00) != ((value & 0xff) << 8)) {
			ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
				 "[%s:%d] ERROR: get s32CurGain, s32CurGain = 0x%x\n",
				 "MultiMicSingleChannelGetGain", 0x5fe,
				 value);
			goto single_channel_failed;
		}
		*gain = value & 0xff;
		CpDevInfoDbgStr(debug_info, *(int *)(device + 4),
				"DoubleMicSigChn_Gain");
		ak_dbg_json(MODULE_ID_AI, DBG_TYPE_STAT, 1, debug_info, *gain);
		return result;

single_channel_failed:
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] ERROR: MultiMicSingleChannelGetGain failed, ret = %d\n",
			 __func__, 0x67c, 0x0500000c);
		return 0x0500000c;
	}

	/* MultiMicMultiChannelGetGain */
	source = 0;
	value = 0;
	memset(debug_info, 0, sizeof(debug_info));
	chn_cnt = *(unsigned int *)(device + 0x34);
	result = AiGetSource(*(int *)device, &source);
	if (result != 0) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] ERROR: AiGetSource failed, ret = %d\n",
			 "MultiMicMultiChannelGetGain", 0x5c8, result);
		goto multi_channel_failed;
	}

	/* low channels read the low byte, the rest the second byte */
	if ((unsigned int)channel_id < chn_cnt / src_cnt) {
		if ((source & 0xf) == 0)
			ak_print(MODULE_ID_AI, LOG_LEVEL_WARNING,
				 "[%s:%d] WARNING: Now is mute!\n",
				 "MultiMicMultiChannelGetGain", 0x5cc);
		result = osal_ai_get_gain(*(int *)device, (int *)&value);
		if (result != 0) {
			ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
				 "[%s:%d] ERROR: osal_ai_get_gain failed, ret = %d\n",
				 "MultiMicMultiChannelGetGain", 0x5cf,
				 result);
			goto multi_channel_failed;
		}
		*gain = value & 0xff;
		CpDevInfoDbgStr(debug_info, *(int *)(device + 4),
				"DoubleMic_Gain_L");
	} else {
		if ((source & 0xf0) == 0)
			ak_print(MODULE_ID_AI, LOG_LEVEL_WARNING,
				 "[%s:%d] WARNING: Now is mute!\n",
				 "MultiMicMultiChannelGetGain", 0x5d4);
		result = osal_ai_get_gain(*(int *)device, (int *)&value);
		if (result != 0) {
			ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
				 "[%s:%d] ERROR: osal_ai_get_gain failed, ret = %d\n",
				 "MultiMicMultiChannelGetGain", 0x5d7,
				 result);
			goto multi_channel_failed;
		}
		*gain = (value >> 8) & 0xff;
		CpDevInfoDbgStr(debug_info, *(int *)(device + 4),
				"DoubleMic_Gain_R");
	}
	ak_dbg_json(MODULE_ID_AI, DBG_TYPE_STAT, 1, debug_info, *gain);
	return 0;

multi_channel_failed:
	ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
		 "[%s:%d] ERROR: MultiMicMultiChannelGetGain failed, ret = %d\n",
		 __func__, 0x680, 0x0500000c);
	return 0x0500000c;
}

static int SetGain(int *ai_handle, int *device_id, int channel, unsigned int gain)
{
	char debug_info[32];
	unsigned int value = 0;
	int result;

	memset(debug_info, 0, sizeof(debug_info));
	result = osal_ai_get_gain(*ai_handle, (int *)&value);
	if (result != 0) {
		ak_print(5, 1, "[%s:%d] ERROR: osal_ai_get_gain\n",
			 "SetGain", 0x462);
		return 0x0500000c;
	}

	if (channel == 0) {
		value = (value & 0xff) | (gain << 8);
		CpDevInfoDbgStr(debug_info, *device_id, "DoubleMic_Gain_R");
	} else {
		value = (value & 0xff00) | gain;
		CpDevInfoDbgStr(debug_info, *device_id, "DoubleMic_Gain_L");
	}

	result = osal_ai_set_gain(*ai_handle, value);
	if (result != 0)
		return result;

	ak_dbg_json(5, 1, 1, debug_info, gain);
	return 0;
}

/*
 * enable == 1 mutes, any other value unmutes and sets the gain.
 *
 * Device fields, named from the log strings and from their use here:
 * dev[0] is the driver fd, dev[1] the device id (1 = PDM), dev[2] the number
 * of microphones, dev[14] the source type (0 = MIC, 1 = LINEIN). dev[12] and
 * dev[13] are not named by the binary: dev[12] == 1 selects the "only one
 * channel" path, and dev[13] / dev[12] is the first channel id of the second
 * half. The source register holds one 4-bit source per half: 2 is MIC, 4 is
 * LINEIN, 0 is muted.
 *
 * Stock compares channel_id with 0 as a signed number. The callers' prototype
 * has it unsigned, hence the cast.
 */
static int AiSetSourceAndGain(void *dev_ctrl, unsigned int channel_id, int gain,
		       int enable)
{
	int *dev = dev_ctrl;
	int source_type;
	char debug_info[32];
	unsigned int channel_split;
	int source;
	int muted;
	int value;
	int result;

	if (dev[0] < 0) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] dev not open!\n", __func__, 0x575);
		return ERROR_AI_DEV_NOT_OPEN;
	}
	if (dev[1] == 1) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_WARNING,
			 "[%s:%d] set gain not support PDM!\n",
			 __func__, 0x57b);
		return 0;
	}
	if (dev[12] == 1 && dev[2] > 1 && (int)channel_id > 0) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_WARNING,
			 "[%s:%d] WARNING: mic array,"
			 "                         just allow to set the gain of channle 0\n",
			 __func__, 0x583);
		return 0;
	}

	source_type = dev[14];
	if (source_type == 0) {
		if ((unsigned int)gain > 8) {
			ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
				 "[%s:%d] ERROR: MIC s32Gain must in [0, %d],"
				 "                                 no support %d\n",
				 __func__, 0x58e, 8, gain);
			return 0x101;
		}
	} else if (source_type == 1) {
		if (gain != 0) {
			ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
				 "[%s:%d] ERROR: LINEIN s32Gain must be 0,"
				 "                                 no support %d\n",
				 __func__, 0x596, gain);
			return 0x101;
		}
	} else {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] ERROR: s32SourceType must be"
			 "                 AUDIO_ADC_SOURCE_MIC=%d or AUDIO_ADC_SOURCE_LINEIN=%d, not support %d\n",
			 __func__, 0x59d, 0, 1, source_type);
		return 0x101;
	}

	if (dev[2] <= 1)
		goto single_mic;

	ak_print(MODULE_ID_AI, LOG_LEVEL_NOTICE,
		 "[%s:%d] Notice: multi-mic \n", __func__, 0x5a4);
	if (dev[12] == 1)
		goto multi_mic_single_channel;

	/* stock: MultiMicMultiChannelSetGain(), inlined */
	source = 0;
	memset(debug_info, 0, sizeof(debug_info));
	muted = 0;
	channel_split = (unsigned int)dev[13] / (unsigned int)dev[12];
	ak_print(MODULE_ID_AI, LOG_LEVEL_NOTICE,
		 "[%s:%d] Notice: multi-mic different channel\n",
		 "MultiMicMultiChannelSetGain", 0x49d);

	result = GetMuteStat(dev[0], channel_id < channel_split, &muted);
	if (result != 0) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] ERROR: GetMuteStat failed!\n",
			 "MultiMicMultiChannelSetGain", 0x4a5);
		goto multi_channel_failed;
	}
	if (AiGetSource(dev[0], &source) != 0) {
		result = ERROR_AI_DRIVER_FAILED;
		goto multi_channel_failed;
	}

	if (enable == 1) {
		if (muted == 1) {
			ak_print(MODULE_ID_AI, LOG_LEVEL_WARNING,
				 "[%s:%d] WARNING: mute already\n",
				 "MultiMicMultiChannelSetGain", 0x4af);
			return 0;
		}
		if (channel_id < channel_split) {
			source &= ~0x0f;
			CpDevInfoDbgStr(debug_info, dev[1],
					"DoubleMicMuteEna_L");
		} else {
			source &= ~0xf0;
			CpDevInfoDbgStr(debug_info, dev[1],
					"DoubleMicMuteEna_R");
		}
		if (AiSetSource(dev[0], source) != 0) {
			result = ERROR_AI_DRIVER_FAILED;
			goto multi_channel_failed;
		}
		ak_dbg_json(MODULE_ID_AI, DBG_TYPE_STAT, DBG_ACT_ADD_INT,
			    debug_info, 1);
		return 0;
	}

	if (muted == 1) {
		value = source_type == 0 ? 2 : 4;
		if (channel_id < channel_split) {
			source = (source & ~0x0f) | value;
			CpDevInfoDbgStr(debug_info, dev[1],
					"DoubleMicMuteEna_L");
		} else {
			source = (source & ~0xf0) | (value << 4);
			CpDevInfoDbgStr(debug_info, dev[1],
					"DoubleMicMuteEna_R");
		}
		if (AiSetSource(dev[0], source) != 0) {
			result = ERROR_AI_DRIVER_FAILED;
			goto multi_channel_failed;
		}
		ak_dbg_json(MODULE_ID_AI, DBG_TYPE_STAT, DBG_ACT_ADD_INT,
			    debug_info, enable);
	}

	/* SetGain() channel 1 is the low gain byte (L), 0 the high one (R) */
	if (channel_id < channel_split) {
		result = SetGain(dev, &dev[1], 1, gain);
		CpDevInfoDbgStr(debug_info, dev[1], "DoubleMic_Gain_L");
	} else {
		result = SetGain(dev, &dev[1], 0, gain);
		CpDevInfoDbgStr(debug_info, dev[1], "DoubleMic_Gain_R");
	}
	/* logged even when SetGain() failed */
	ak_dbg_json(MODULE_ID_AI, DBG_TYPE_STAT, DBG_ACT_ADD_INT,
		    debug_info, gain);
	if (result == 0)
		return 0;

multi_channel_failed:
	ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
		 "[%s:%d] ERROR: MultiMicMultiChannelSetGain failed, ret = %d\n",
		 __func__, 0x5ad, result);
	return ERROR_AI_DRIVER_FAILED;

multi_mic_single_channel:
	/* stock: MultiMicSingleChannelSetGain(), inlined */
	source = 0;
	memset(debug_info, 0, sizeof(debug_info));
	ak_print(MODULE_ID_AI, LOG_LEVEL_NOTICE,
		 "[%s:%d] Notice: multi-mic only one channel\n",
		 "MultiMicSingleChannelSetGain", 0x4f3);
	if (AiGetSource(dev[0], &source) != 0) {
		result = ERROR_AI_DRIVER_FAILED;
		goto single_channel_failed;
	}

	if ((source & 0x0f) != 0) {
		if (enable == 1) {
			source = 0;
			ak_print(MODULE_ID_AI, LOG_LEVEL_NOTICE,
				 "[%s:%d] Notice: mute s32Source = 0x%x\n",
				 "MultiMicSingleChannelSetGain", 0x503, source);
			if (osal_ai_set_source(dev[0], source) != 0) {
				result = ERROR_AI_GAIN_ERROR;
				goto single_channel_failed;
			}
			CpDevInfoDbgStr(debug_info, dev[1],
					"DoubleMicSigChnMuteEna");
			ak_dbg_json(MODULE_ID_AI, DBG_TYPE_STAT,
				    DBG_ACT_ADD_INT, debug_info, enable);
			return 0;
		}
	} else {
		if (enable == 1) {
			ak_print(MODULE_ID_AI, LOG_LEVEL_WARNING,
				 "[%s:%d] WARNING: mute already\n",
				 "MultiMicSingleChannelSetGain", 0x500);
			return 0;
		}
		source = source_type == 0 ? 0x22 : 0x44;
		ak_print(MODULE_ID_AI, LOG_LEVEL_NOTICE,
			 "[%s:%d] Notice: no mute s32Source = 0x%x\n",
			 "MultiMicSingleChannelSetGain", 0x515, source);
		if (AiSetSource(dev[0], source) != 0) {
			result = ERROR_AI_GAIN_ERROR;
			goto single_channel_failed;
		}
		CpDevInfoDbgStr(debug_info, dev[1], "DoubleMicSigChnMuteEna");
		ak_dbg_json(MODULE_ID_AI, DBG_TYPE_STAT, DBG_ACT_ADD_INT,
			    debug_info, enable);
	}

	/* the same gain for both halves */
	if (osal_ai_set_gain(dev[0], gain | (gain << 8)) != 0) {
		result = ERROR_AI_DRIVER_FAILED;
		goto single_channel_failed;
	}
	CpDevInfoDbgStr(debug_info, dev[1], "DoubleMicSigChn_Gain");
	ak_dbg_json(MODULE_ID_AI, DBG_TYPE_STAT, DBG_ACT_ADD_INT,
		    debug_info, gain);
	return 0;

single_channel_failed:
	ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
		 "[%s:%d] ERROR: MultiMicSingleChannelSetGain failed, ret = %d\n",
		 __func__, 0x5a8, result);
	return ERROR_AI_DRIVER_FAILED;

single_mic:
	/* stock: SingleMicSetGain(), inlined */
	source = 0;
	memset(debug_info, 0, sizeof(debug_info));
	if (AiGetSource(dev[0], &source) != 0) {
		result = ERROR_AI_DRIVER_FAILED;
		goto single_mic_failed;
	}

	if (source != 0) {
		if (enable == 1) {
			source = 0;
			ak_print(MODULE_ID_AI, LOG_LEVEL_NOTICE,
				 "[%s:%d] Notice: mute\n",
				 "SingleMicSetGain", 0x546);
			if (osal_ai_set_source(dev[0], source) != 0) {
				result = ERROR_AI_GAIN_ERROR;
				goto single_mic_failed;
			}
			CpDevInfoDbgStr(debug_info, dev[1],
					"SigMicSigChnMuteEna");
			ak_dbg_json(MODULE_ID_AI, DBG_TYPE_STAT,
				    DBG_ACT_ADD_INT, debug_info, enable);
			return 0;
		}
	} else {
		if (enable == 1) {
			ak_print(MODULE_ID_AI, LOG_LEVEL_WARNING,
				 "[%s:%d] WARNING: mute already\n",
				 "SingleMicSetGain", 0x543);
			return 0;
		}
		source = source_type == 0 ? 2 : 4;
		ak_print(MODULE_ID_AI, LOG_LEVEL_NOTICE,
			 "[%s:%d] Notice: no mute s32Source = %s\n",
			 "SingleMicSetGain", 0x557,
			 source_type == 0 ? "MIC" : "LINEIN");
		/* unlike the other two paths, unmuting is not logged as JSON */
		if (AiSetSource(dev[0], source) != 0) {
			result = ERROR_AI_GAIN_ERROR;
			goto single_mic_failed;
		}
	}

	if (osal_ai_set_gain(dev[0], gain) != 0) {
		result = ERROR_AI_DRIVER_FAILED;
		goto single_mic_failed;
	}
	CpDevInfoDbgStr(debug_info, dev[1], "SingleMic_Gain");
	ak_dbg_json(MODULE_ID_AI, DBG_TYPE_STAT, DBG_ACT_ADD_INT,
		    debug_info, gain);
	return 0;

single_mic_failed:
	ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
		 "[%s:%d] ERROR: SingleMicSetGain failed, ret = %d\n",
		 __func__, 0x5b1, result);
	return ERROR_AI_DRIVER_FAILED;
}

static int IninDevMem(int dev_id)
{
	void *device;
	uint32_t i;

	device = ak_mem_alloc_(5, 0x90, "IninDevMem", (long)ak_get_os_timestamp());
	if (device == NULL) {
		ak_print(5, 1, "[%s:%d] ak_mem_alloc failed!\n",
			 "IninDevMem", 0xcf7);
		return 0x102;
	}

	memset(device, 0, 0x90);
	*(uint32_t *)device = UINT32_MAX;
	*((int *)device + 1) = dev_id;
	*(void **)(stAiDevCtrl.bytes + (dev_id + 2) * 4) = device;
	memset((char *)device + 0x24, 0, 0x20);
	for (i = 0x44; i <= 0x60; i += 4)
		*(uint32_t *)((char *)device + i) = 0;

	ak_set_debug_num_info(5, 1, "AiDevId", dev_id);
	return 0;
}

static int AiSetDrvDGain(int ai_handle_id, int *device_id, int gain)
{
	char debug_name[32] = { 0 };
	int result;

	result = osal_ai_set_digital_gain(ai_handle_id, 0, gain);
	if (result != 0) {
		ak_print(5, 1, "[%s:%d] osal_ai_set_digital_gain failed!\n",
			 "AiSetDrvDGain", 0x3a0);
		return 0x0500000c;
	}

	CpDevInfoDbgStr(debug_name, *device_id, "DevDigShiftValue");
	ak_dbg_json(5, 1, 1, debug_name, gain);
	return 0;
}

static void AiVqeDeinit(void *ai_channel)
{
	if (ai_channel == NULL ||
	    VqeAiClose(*(int *)((char *)ai_channel + 8)) == 0) {
		*(int *)((char *)ai_channel + 8) = -1;
		return;
	}

	ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
		 "[%s:%d] VqeAiClose FAILED\n", "AiVqeDeinit", 0xb9a);
	*(int *)((char *)ai_channel + 8) = -1;
}

static int SetDumpEnable(uint32_t *dev_id, uint32_t enable)
{
	int result;

	result = VqeEnableDump(0, *dev_id, enable);
	if (result != 0) {
		ak_print(5, 1, "[%s:%d] VqeEnableDump Ai failed!\n",
			 "SetDumpEnable", 0x14a);
		return 0x05000016;
	}

	result = VqeEnableDump(1, *dev_id, enable);
	if (result != 0) {
		ak_print(5, 1, "[%s:%d] VqeEnableDump Ao failed!\n",
			 "SetDumpEnable", 0x14f);
		return 0x05000016;
	}

	DumpFileEnableDef(enable);
	return 0;
}

static int DetStartRunning(void *state)
{
	int *words = state;
	int result;

	if (words[0x44 / 4] == 1) {
		ak_print(5, 5, "[%s:%d] Capture thread already start\n",
			 "DetStartRunning", 0x0c14);
		return 0x05000019;
	}

	words[0x44 / 4] = 1;
	result = ak_thread_create((ak_pthread_t *)((char *)state + 0x48),
				  DetectThread, state, 0x19000, -1);
	if (result == 0) {
		ak_print(5, 5, "[%s:%d] create DetectThread OK\n",
			 "DetStartRunning", 0x0c22);
		return 0;
	}

	ak_print(5, 1, "[%s:%d] create DetectThread FAILED\n",
		 "DetStartRunning", 0x0c1e);
	words[0x44 / 4] = 0;
	return 0x05000015;
}

static void AiWriteDbgFile(struct AiDbgFile *state, const void *data, unsigned int size)
{
	fwrite(data, 1, size, state->file);
	state->written += size;
	if (state->written < state->limit || state->file == NULL)
		return;

	fclose(state->file);
	state->file = NULL;
	state->limit = 0;
	state->written = 0;
}

static int SendDataToVqeForOneCh(unsigned int *read_dev_count, unsigned char *channel,
			  unsigned char *data, unsigned int len,
			  unsigned long long ts)
{
	int result;

	if (*(int *)(channel + 8) < 0 || *(int *)(channel + 0xc) == 0) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] ERROR: s32ChnEna = %d, ChId = %d\n",
			 __func__, 0x820, *(int *)(channel + 0xc),
			 *(int *)(channel + 4));
		return 0x101;
	}
	if (len == 0 || data == NULL) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] AiChnInfo=%p,pu8ReadBuf=%p,u32DataLen=%d\n",
			 __func__, 0x826, channel, data, len);
		return 0x101;
	}

	/* debug dump file state lives at channel + 0x20 */
	if (*(FILE **)(channel + 0x20) != NULL)
		AiWriteDbgFile((struct AiDbgFile *)(channel + 0x20), data, len);

	result = VqeSendAdc(*(int *)(channel + 8), data, len, ts);
	if (result == 0)
		return result;

	/* rate limit the failure report */
	if (s32Count_8988++ > 100)
		s32Count_8988 = 0;
	if (s32Count_8988 == 0) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] VqeSendAdc failed\n", __func__, 0x83e);
		ak_print(MODULE_ID_AI, LOG_LEVEL_NOTICE,
			 "[%s:%d] chn %d : read_dev_count=%d\n", __func__,
			 0x840, *(int *)(channel + 4), *read_dev_count);
		ak_print(MODULE_ID_AI, LOG_LEVEL_NOTICE,
			 "[%s:%d] chn %d : get_frame_count=%d\n", __func__,
			 0x842, *(int *)(channel + 4),
			 *(int *)(channel + 0x38));
		ak_print(MODULE_ID_AI, LOG_LEVEL_NOTICE,
			 "[%s:%d] chn %d : release_frame_count=%d\n", __func__,
			 0x844, *(int *)(channel + 4),
			 *(int *)(channel + 0x3c));
	}
	return result;
}

/*
 * device: +0 fd, +8 mic number, +0x30 source count, +0x34 channel count,
 * +0x44 channel pointers, +0x64 read buffer, +0x68 read buffer size,
 * +0x70 bytes read, +0x74 deinterleaved copy (may be NULL), +0x78 64-bit
 * timestamp, +0x80 set to 1 by ak_ai_get_frame() and ak_ai_get_source_frame()
 * (data read before that is dropped), +0x84 run flag, +0x88 read count.
 *
 * Uncertain: the name of the inlined deinterleave step, which has no strings.
 */
static void *AiCapturePcmThread(void *arg)
{
	unsigned char *device = arg;
	unsigned char *channel;
	unsigned char *src;
	unsigned char *dst;
	unsigned int chn_per_src;
	unsigned int chn_len;
	unsigned int offset;
	unsigned int mic_num;
	unsigned int i;
	unsigned long long ts;
	int len;
	int pos;
	int result;

	ak_print(MODULE_ID_AI, LOG_LEVEL_NORMAL, "[%s:%d] thread id: %ld\n",
		 __func__, 0x884, ak_thread_get_tid());
	ak_thread_set_name("mpp_ai");

	while (*(int *)(device + 0x84) != 0) {
		/* AiGetFrame, inlined */
		if (osal_ai_read(*(int *)device, *(void **)(device + 0x64),
				 *(int *)(device + 0x68),
				 (int *)(device + 0x70)) != 0) {
			ak_print(MODULE_ID_AI, LOG_LEVEL_NOTICE,
				 "[%s:%d] read ended\n", "AiGetFrame", 0x7f9);
			goto get_frame_failed;
		}
		if (osal_ai_get_pcm_timer(*(int *)device,
					  (uint64_t *)(device + 0x78)) != 0) {
			ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
				 "[%s:%d] osal_ai_get_pcm_timer error\n",
				 "AiGetFrame", 0x7ff);
			goto get_frame_failed;
		}
		if (*(int *)(device + 0x80) != 1)
			continue;

		/* split interleaved 16-bit samples into one block per mic */
		dst = *(unsigned char **)(device + 0x74);
		if (dst != NULL) {
			src = *(unsigned char **)(device + 0x64);
			len = *(int *)(device + 0x70);
			if (*(int *)(device + 8) == 2) {
				for (pos = 0; pos < len; pos += 4) {
					memcpy(dst, src + pos, 2);
					memcpy(dst + (len >> 1), src + pos + 2,
					       2);
					dst += 2;
				}
			} else {
				/* every other mic number is handled as 4 */
				for (pos = 0; pos < len; pos += 8) {
					memcpy(dst, src + pos, 2);
					memcpy(dst + (len >> 2), src + pos + 2,
					       2);
					memcpy(dst + (len >> 1), src + pos + 4,
					       2);
					memcpy(dst + ((len * 3) >> 2),
					       src + pos + 6, 2);
					dst += 2;
				}
			}
		}
		*(unsigned int *)(device + 0x88) += 1;

		result = 0;
		if (*(int *)(device + 8) > 1 &&
		    *(int *)(device + 8) == *(int *)(device + 0x30)) {
			/* one source per mic: each channel gets its mic block */
			/*
			 * chn_per_src is 0 when there are fewer channels than
			 * sources; the libgcc helper is called directly so
			 * that dividing by it behaves as in stock.
			 */
			chn_per_src = __aeabi_uidiv(
				*(unsigned int *)(device + 0x34),
				*(unsigned int *)(device + 0x30));
			len = *(int *)(device + 0x70);
			ts = *(unsigned long long *)(device + 0x78);
			for (i = 0; i < *(unsigned int *)(device + 0x34); i++) {
				channel = *(unsigned char **)(device + 0x44 +
							      i * 4);
				if (channel == NULL ||
				    *(int *)(channel + 0xc) == 0)
					continue;
				mic_num = *(unsigned int *)(device + 8);
				chn_len = (unsigned int)len / mic_num;
				offset = (unsigned int)len *
					 __aeabi_uidiv(i, chn_per_src) /
					 mic_num;
				/* +0x74 is not checked for NULL here (stock) */
				result = SendDataToVqeForOneCh(
					(unsigned int *)(device + 0x88),
					channel,
					*(unsigned char **)(device + 0x74) +
						offset,
					chn_len, ts);
			}
		} else if (*(int *)(device + 0x30) == 1) {
			/* one source: every channel gets the whole buffer */
			for (i = 0; i < *(unsigned int *)(device + 0x34); i++) {
				channel = *(unsigned char **)(device + 0x44 +
							      i * 4);
				if (channel == NULL ||
				    *(int *)(channel + 0xc) == 0)
					continue;
				result = SendDataToVqeForOneCh(
					(unsigned int *)(device + 0x88),
					channel,
					*(unsigned char **)(device + 0x64),
					*(unsigned int *)(device + 0x70),
					*(unsigned long long *)(device + 0x78));
			}
		} else {
			ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
				 "[%s:%d] u32SrcCnt set error\n",
				 __func__, 0x899);
			continue;
		}

		/* only the result of the last channel sent is checked (stock) */
		if (result < 0)
			break;
	}
	goto thread_exit;

get_frame_failed:
	ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
		 "[%s:%d] AiGetFrame failed \n", __func__, 0x88f);

thread_exit:
	ak_print(MODULE_ID_AI, LOG_LEVEL_NORMAL,
		 "[%s:%d] ### thread id: %ld exit ###\n\n",
		 __func__, 0x8a1, ak_thread_get_tid());
	ak_thread_exit();
	return NULL;
}

static int DetStopRunning(void *state)
{
	int *words = state;
	ak_pthread_t thread;

	if (words[0x44 / 4] == 0) {
		ak_print(5, 5, "[%s:%d] NOTE: Detect thread already stop\n",
			 "DetStopRunning", 0x0c31);
		return 0x05000019;
	}

	words[0x44 / 4] = 0;
	ak_print(5, 4, "[%s:%d] Join Detect thread...\n",
		 "DetStopRunning", 0x0c36);
	thread = *(ak_pthread_t *)((char *)state + 0x48);
	ak_thread_join(thread);
	ak_print(5, 3, "[%s:%d] NOTE: Detect thread join OK\n",
		 "DetStopRunning", 0x0c38);
	words[0x98 / 4] = 0;
	return 0;
}

static int AiGetFrmNoBlock(unsigned char *channel, struct frame *pcm_frame)
{
	uint64_t ts = 0;
	int out_len;
	int result;

	pcm_frame->len = 0;
	pcm_frame->data = ak_mem_alloc(MODULE_ID_AI,
				       *(unsigned int *)(channel + 0x10));
	if (pcm_frame->data == NULL) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] malloc pstFrm->data fialed\n",
			 __func__, 0x8f0);
		return 0x102;
	}

	/* stock: AiGetPcmFromVqe(), inlined */
	out_len = 0;
	result = VqeGetAdc(*(int *)(channel + 8), pcm_frame->data,
			   *(int *)(channel + 0x10), &out_len, &ts);
	if (result == 0x1900000f) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] VqeGetAdc failed\n",
			 "AiGetPcmFromVqe", 0x8d2);
		result = ERROR_AI_AMP_ERROR;
	} else if (result == 0) {
		if ((unsigned int)out_len - 1 >= 0x2000) {
			ak_print(MODULE_ID_AI, LOG_LEVEL_INFO,
				 "[%s:%d] read from vqe return len=%d\n",
				 "AiGetPcmFromVqe", 0x8d8, out_len);
			result = ERROR_AI_NO_DATA;
		} else {
			/* a short read is only logged */
			if ((unsigned int)out_len <
			    *(unsigned int *)(channel + 0x10))
				ak_print(MODULE_ID_AI, LOG_LEVEL_INFO,
					 "[%s:%d] read from vqe len=%d, frame_size=%d not enough\n",
					 "AiGetPcmFromVqe", 0x8dd, out_len,
					 *(unsigned int *)(channel + 0x10));

			pcm_frame->len = out_len;
			*(int *)(channel + 0x38) += 1;
			pcm_frame->seq_no = *(int *)(channel + 0x38);
			/* signed 64-bit division */
			pcm_frame->ts = (long long)ts / 1000;
			/* output debug file state lives at channel + 0x2c */
			if (*(FILE **)(channel + 0x2c) != NULL)
				AiWriteDbgFile((struct AiDbgFile *)(channel + 0x2c),
					       pcm_frame->data, out_len);
			return 0;
		}
	}

	ak_mem_free(pcm_frame->data);
	pcm_frame->data = NULL;
	return result;
}

static int AiCheckSaveFileParam(struct ak_audio_save_file_info *info)
{
	struct stat st;

	if (info == NULL) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] pstSaveFileInfo is NULL\n", __func__, 0x218);
		return 0x100;
	}
	if ((unsigned int)info->enable > 1) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] enable = %d, invalid\n", __func__, 0x21c,
			 info->enable);
		return 0x101;
	}
	if ((unsigned int)info->save_second - 1 > 179) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] save_second = %d, invalid, must in [1~180]\n",
			 __func__, 0x222, info->save_second);
		return 0x101;
	}

	memset(&st, 0, sizeof(st));
	if (stat(info->file_path, &st) != 0) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] stat error. path:%s, error\n", __func__,
			 0x229, info->file_path);
		return 0x101;
	}
	if (!S_ISDIR(st.st_mode)) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] path is not dir. path:%s\n", __func__, 0x22e,
			 info->file_path);
		return 0x101;
	}
	if (access(info->file_path, W_OK) != 0) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] path can not write. path:%s\n", __func__,
			 0x233, info->file_path);
		return 0x101;
	}
	if (strlen(info->file_path) > 256) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] file_path = %s, invalid\n", __func__, 0x23a,
			 info->file_path);
		return 0x101;
	}
	if (strlen(info->file_name) > 256) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] file_name = %s, invalid\n", __func__, 0x241,
			 info->file_name);
		return 0x101;
	}

	return 0;
}

/*
 * Allocates the channel's VQE attributes. The stock clone keeps no check for
 * an existing allocation; its callers test *vqe_attr first.
 */
static int SetDetChNrAndAgc(int *chn_id, void **vqe_attr)
{
	unsigned char *attr;
	unsigned char *channel;

	*vqe_attr = ak_mem_alloc(MODULE_ID_AI, 0xf0);
	if (*vqe_attr == NULL) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] ERROR: CH%d Malloc pstChn->pstAiVqeAttr failed!\n",
			 __func__, 0xcdd, *chn_id);
		return 0x102;
	}
	memset(*vqe_attr, 0, 0xf0);

	/* channel 0 is dereferenced without a NULL check (stock) */
	channel = AiGetChnHandle(0, 0);
	if (*(unsigned char **)(channel + 0x18) != NULL) {
		memcpy((unsigned char *)*vqe_attr + 0xe4,
		       *(unsigned char **)(channel + 0x18) + 0xe4, 0x0c);
		memcpy((unsigned char *)*vqe_attr + 0x20,
		       *(unsigned char **)(channel + 0x18) + 0x20, 0x14);
		return 0;
	}

	attr = *vqe_attr;
	*(int *)(attr + 0xec) = 0;
	*(int *)(attr + 0x30) = 0;
	*(unsigned short *)(attr + 0x26) = 0;
	*(short *)(attr + 0xe4) = -40;
	*(int *)(attr + 0xe8) = 12;
	*(int *)(attr + 0x2c) = 20;
	*(int *)(attr + 0x20) = 0x6000;
	*(unsigned short *)(attr + 0x24) = 4;
	*(unsigned short *)(attr + 0x28) = 40;
	return 0;
}

/*
 * ASLC callback: steps the driver digital gain up by one when direction is
 * positive, down by one otherwise.
 *
 * Uncertain: the name of the second osal_ai_get_digital_gain() output. The
 * SDK's osal function is a stub that returns 0 without reading its arguments;
 * "enable" follows the matching argument of osal_ai_set_digital_gain().
 */
static int AiDGainAdjust(int dev_id, int direction)
{
	unsigned char *device;
	int enable;
	int gain;

	device = *(unsigned char **)(stAiDevCtrl.bytes + (dev_id + 2) * 4);
	if (device == NULL) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] dev not enable!\n", __func__, 0x3ab);
		return ERROR_AI_DEV_INFO_NULL;
	}

	/* inlined AiGetDrvDGain() */
	gain = 0;
	enable = 0;
	if (osal_ai_get_digital_gain(*(int *)device, &enable, &gain) != 0) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] osal_ai_get_digital_gain failed!\n",
			 "AiGetDrvDGain", 0x390);
		return ERROR_AI_DRIVER_FAILED;
	}

	if (direction > 0)
		return AiSetDrvDGain(*(int *)device, (int *)(device + 4),
				     gain + 1);
	return AiSetDrvDGain(*(int *)device, (int *)(device + 4), gain - 1);
}

/* allocates the channel's VQE attributes if they do not exist yet */
static int SetDetChNr(int *chn_id, void **vqe_attr)
{
	unsigned char *attr;
	unsigned char *channel;

	if (*vqe_attr != NULL)
		return 0;

	*vqe_attr = ak_mem_alloc(MODULE_ID_AI, 0xf0);
	if (*vqe_attr == NULL) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] ERROR: CH%d Malloc pstChn->pstAiVqeAttr failed!\n",
			 __func__, 0xcc6, *chn_id);
		return 0x102;
	}
	memset(*vqe_attr, 0, 0xf0);

	/* channel 0 is dereferenced without a NULL check (stock) */
	channel = AiGetChnHandle(0, 0);
	attr = *vqe_attr;
	if (*(unsigned char **)(channel + 0x18) != NULL) {
		memcpy(attr + 0xe4,
		       *(unsigned char **)(channel + 0x18) + 0xe4, 0x0c);
	} else {
		*(int *)(attr + 0xec) = 0;
		*(short *)(attr + 0xe4) = -40;
		*(int *)(attr + 0xe8) = 12;
	}
	return 0;
}

const char *ak_ai_get_version(void)
{
	return achAiVersion;
}

void ak_ai_print_filter_info(void)
{
	char *version = VqeGetFilterVersion();

	ak_print(MODULE_ID_AI, 4, "[%s:%d] filter version: %s\n",
		 __func__, 0xd1b, version);
}

int ak_ai_get_params(int ai_handle_id, struct ak_audio_data_attr *pcm_attr)
{
	unsigned char *device;
	int result;

	if (pcm_attr == NULL) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] pcm_attr is NULL\n", __func__, 0xdcc);
		return 0x100;
	}
	if ((unsigned int)ai_handle_id > 2) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] s32AiDevId=%d is invalid!\n",
			 __func__, 0xdd0, ai_handle_id);
		return ERROR_AI_DEV_ID_NOT_SUPPORT;
	}

	ak_thread_rwlock_rdlock(*(ak_rwlock_t **)(stAiDevCtrl.bytes + 4));
	device = *(unsigned char **)(stAiDevCtrl.bytes + 8);
	if (device == NULL) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] dev not enable!\n", __func__, 0xdd4);
		result = ERROR_AI_DEV_INFO_NULL;
	} else {
		*pcm_attr = *(struct ak_audio_data_attr *)(device + 0x24);
		result = 0;
	}
	ak_thread_rwlock_unlock(*(ak_rwlock_t **)(stAiDevCtrl.bytes + 4));
	return result;
}

int AK_MPI_AI_Enable(unsigned int dev_id)
{
	unsigned char *device;
	int mic_info;
	int mic_num;
	int result;
	int i;

	ak_print(MODULE_ID_AI, LOG_LEVEL_NORMAL, "[%s:%d] ai version: %s\n",
		 __func__, 0xde6, achAiVersion);
	ak_set_debug_str_info(MODULE_ID_AI, DBG_TYPE_STAT, "ai_version",
			      (char *)achAiVersion);
	ak_set_debug_str_info(MODULE_ID_AI, DBG_TYPE_STAT, "osal_version",
			      (char *)osal_get_version());
	ak_set_debug_str_info(MODULE_ID_AI, DBG_TYPE_STAT, "detect_version",
			      (char *)AK_MPI_AUDIO_DETECT_GetVersion());

	if (dev_id > 2) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] s32AiDevId=%d is invalid!\n",
			 __func__, 0xdec, dev_id);
		return ERROR_AI_DEV_ID_NOT_SUPPORT;
	}

	/* no lock is taken here (stock) */
	device = *(unsigned char **)(stAiDevCtrl.bytes + (dev_id + 2) * 4);
	if (device == NULL) {
		result = IninDevMem(dev_id);
		if (result != 0) {
			ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
				 "[%s:%d] ERROR: IninDevMem failed!\n",
				 __func__, 0xdf2);
			return result;
		}
		device = *(unsigned char **)(stAiDevCtrl.bytes + (dev_id + 2) * 4);
		if (device == NULL) {
			ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
				 "[%s:%d] dev not enable!\n", __func__, 0xdf6);
			return ERROR_AI_DEV_INFO_NULL;
		}
	}

	if (*(int *)device != -1) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] DEV alreadly enable!\n", __func__, 0xe15);
		return ERROR_AI_DEV_ALREADY_OPEN;
	}

	if (osal_ai_open(dev_id, (int *)device) != 0) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] osal_ai_open failed!\n", __func__, 0xdfa);
		result = 0x10d;
		goto fail;
	}

	mic_info = 0;
	result = osal_ai_get_mic_info(*(int *)device, &mic_info);
	if (result < 0) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] ERROR: osal_ai_get_mic_info failed, ret = %d\n",
			 __func__, 0xe01, result);
		result = ERROR_AI_DRIVER_FAILED;
		goto fail;
	}

	*(int *)(device + 0x8c) = mic_info;
	mic_num = 0;
	for (i = 0; i < 32; i++) {
		if (((unsigned int)mic_info >> i) & 1)
			mic_num++;
	}

	/* result keeps osal_ai_get_mic_info's value when this is skipped */
	if (*(int *)(device + 0x30) != 0) {
		result = AiCheckMicNumSoundModeChn(device, mic_num);
		if (result != 0) {
			ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
				 "[%s:%d] AiCheckMicNumSoundModeChn failed!\n",
				 __func__, 0xe0b);
			goto fail;
		}
	}

	*(int *)(device + 8) = mic_num;
	ak_set_debug_num_info(MODULE_ID_AI, DBG_TYPE_PARAM, "AiMicNum",
			      mic_num);
	*(int *)(device + 0xc) = 0;
	return result;

fail:
	if (*(int *)device >= 0) {
		osal_ai_close(*(int *)device);
		*(int *)device = -1;
	}
	/* device stays allocated and registered in stAiDevCtrl (stock) */
	if (DestroyChBuf(device) != 0) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] ERROR: DestroyChBuf failed!\n",
			 __func__, 0xe25);
	}
	return result;
}

int ak_ai_open(const struct ak_audio_in_param *param, int *ai_handle_id)
{
	/*
	 * Device attributes, copied to device + 0x24: sample rate, sample
	 * bits, channel number, source count (+0xc), channel count (+0x10).
	 */
	int attr[8];
	char title[32];
	unsigned char *device;
	unsigned char *old_device;
	unsigned int dev_id;
	unsigned int enabled;
	int source;
	int gain;
	int result;
	int i;

	dev_id = param->dev_id;
	memset(attr, 0, sizeof(attr));
	attr[0] = param->pcm_data_attr.sample_rate;
	attr[1] = param->pcm_data_attr.sample_bits;
	attr[2] = param->pcm_data_attr.channel_num;
	attr[4] = 4;
	attr[3] = 1;

	/* stock: AiCheckPubAttr(), inlined */
	if (attr[1] != 16) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] sample bit only suppirt 16bit , now is %d \n",
			 "AiCheckPubAttr", 0x1aa, attr[1]);
		goto check_failed;
	}
	if ((unsigned int)attr[2] - 1 > 1) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] channel_num not support , now is %d \n",
			 "AiCheckPubAttr", 0x1af, attr[2]);
		goto check_failed;
	}
	if (attr[0] != 8000 && attr[0] != 9600 && attr[0] != 12000 &&
	    attr[0] != 11025 && attr[0] != 16000 && attr[0] != 22050 &&
	    attr[0] != 24000 && attr[0] != 32000 && attr[0] != 48000 &&
	    attr[0] != 44100 && attr[0] != 96000) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] sample rate not support, now is %d \n",
			 "AiCheckPubAttr", 0x1b4, attr[0]);
		goto check_failed;
	}
	if (ai_handle_id == NULL) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] s32ChnlId is NULL\n",
			 "AiCheckPubAttr", 0x1cb);
		goto check_failed;
	}

	if (dev_id > 2) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] s32AiDevId=%d is invalid!\n",
			 __func__, 0xd34, dev_id);
		return ERROR_AI_DEV_ID_NOT_SUPPORT;
	}

	/* stAiDevCtrl + 4 holds a pointer to tAiMux */
	ak_thread_rwlock_wrlock(*(ak_rwlock_t **)(stAiDevCtrl.bytes + 4));
	old_device = *(unsigned char **)(stAiDevCtrl.bytes + (dev_id + 2) * 4);
	if (old_device == NULL) {
		result = IninDevMem(dev_id);
		if (result != 0) {
			ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
				 "[%s:%d] ERROR: IninDevMem failed!\n",
				 __func__, 0xd6c);
			goto unlock;
		}
		device = *(unsigned char **)(stAiDevCtrl.bytes + (dev_id + 2) * 4);
		memcpy(device + 0x24, attr, sizeof(attr));
		AiSetDebugInfo(device);
		result = AK_MPI_AI_Enable(dev_id);
		if (result == 0) {
			*ai_handle_id = 0;
		} else {
			/* same message as the IninDevMem failure (stock) */
			ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
				 "[%s:%d] ERROR: IninDevMem failed!\n",
				 __func__, 0xd74);
			ak_mem_free(*(void **)(stAiDevCtrl.bytes + (dev_id + 2) * 4));
			*(void **)(stAiDevCtrl.bytes + (dev_id + 2) * 4) = old_device;
		}
		goto unlock;
	}

	if (*(int *)(old_device + 0x84) != 0) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] Device alreadly enabled, can't set!\n",
			 __func__, 0xd39);
		result = ERROR_AI_CHN_RUNNING;
		goto unlock;
	}

	if (*(int *)(old_device + 0x34) == attr[4] &&
	    *(int *)(old_device + 0x30) == attr[3]) {
		memcpy(old_device + 0x24, attr, sizeof(attr));
		device = old_device;
	} else {
		ak_print(MODULE_ID_AI, LOG_LEVEL_NOTICE,
			 "[%s:%d] reset u32ChnCnt!\n", __func__, 0xd41);
		DestroyChBuf(*(void **)(stAiDevCtrl.bytes + (dev_id + 2) * 4));
		device = *(unsigned char **)(stAiDevCtrl.bytes + (dev_id + 2) * 4);
		memcpy(device + 0x24, attr, sizeof(attr));
		result = InitChBuf(dev_id, device);
		if (result != 0)
			goto unlock;
		device = *(unsigned char **)(stAiDevCtrl.bytes + (dev_id + 2) * 4);
	}
	AiSetDebugInfo(device);

	/* stock: CheckChCnt(), inlined: channel buffers at +0x44..+0x60 */
	device = *(unsigned char **)(stAiDevCtrl.bytes + (dev_id + 2) * 4);
	enabled = 0;
	for (i = 0; i < 8; i++) {
		if (*(void **)(device + 0x44 + i * 4) != NULL)
			enabled++;
	}
	if ((unsigned int)attr[4] < enabled) {
		/* the two counts are swapped in the message (stock) */
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] u32ChnCnt is %d, but enable channel count is %d\n",
			 "CheckChCnt", 0x9aa, enabled, attr[4]);
		result = 0x101;
		goto unlock;
	}

	/* +8: number of microphones */
	if (*(int *)(device + 8) == 0) {
		result = 0;
		goto unlock;
	}
	result = AiCheckMicNumSoundModeChn(device, *(int *)(device + 8));
	if (result != 0) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] AiCheckMicNumSoundModeChn failed!\n",
			 __func__, 0xd5a);
		goto unlock;
	}
	result = InitChBuf(dev_id,
			   *(void **)(stAiDevCtrl.bytes + (dev_id + 2) * 4));
	if (result != 0)
		goto unlock;

	/* stock: MultiMicSingleChannelRefreshGain(), inlined */
	device = *(unsigned char **)(stAiDevCtrl.bytes + (dev_id + 2) * 4);
	if (*(int *)(device + 8) <= 1 || attr[3] != 1)
		goto unlock;

	source = 0;
	gain = 0;
	memset(title, 0, sizeof(title));
	/* device + 0: driver handle, + 4: device id */
	i = AiGetSource(*(int *)device, &source);
	if (i != 0) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] ERROR: AiGetSource failed, ret = %d\n",
			 "MultiMicSingleChannelRefreshGain", 0x63b, i);
		result = ERROR_AI_DRIVER_FAILED;
		goto unlock;
	}
	if ((source & 0xf0) != ((source << 4) & 0xff)) {
		if ((source & 0xf) == 0) {
			source = 0;
			ak_print(MODULE_ID_AI, LOG_LEVEL_NOTICE,
				 "[%s:%d] Notice: mute s32Source = 0x%x\n",
				 "MultiMicSingleChannelRefreshGain", 0x640,
				 source);
			if (osal_ai_set_source(*(int *)device, source) != 0) {
				result = ERROR_AI_GAIN_ERROR;
				goto unlock;
			}
			CpDevInfoDbgStr(title, *(int *)(device + 4),
					"DoubleMicSigChnMuteEna");
			ak_dbg_json(MODULE_ID_AI, DBG_TYPE_STAT,
				    DBG_ACT_ADD_INT, title, 1);
			goto unlock;
		} else if ((source & 0xf) == 2) {
			source = 0x22;
			i = AiSetSource(*(int *)device, source);
			if (i != 0) {
				result = ERROR_AI_GAIN_ERROR;
				goto unlock;
			}
			CpDevInfoDbgStr(title, *(int *)(device + 4),
					"DoubleMicSigChnMuteEna");
			ak_dbg_json(MODULE_ID_AI, DBG_TYPE_STAT,
				    DBG_ACT_ADD_INT, title, i);
		} else {
			ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
				 "[%s:%d] ERROR: source different, 0x%x, 0x%x\n",
				 "MultiMicSingleChannelRefreshGain", 0x650,
				 source & 0xf0, (source << 4) & 0xff);
			result = 0x101;
			goto unlock;
		}
	}

	/* the two gain bytes must match: copy the low one to the high one */
	i = osal_ai_get_gain(*(int *)device, &gain);
	if (i != 0) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] ERROR: osal_ai_get_gain failed, ret = %d\n",
			 "MultiMicSingleChannelRefreshGain", 0x656, i);
		result = ERROR_AI_DRIVER_FAILED;
		goto unlock;
	}
	if ((gain & 0xff00) == ((gain & 0xff) << 8))
		goto unlock;
	if (osal_ai_set_gain(*(int *)device,
			     (gain & 0xff) | ((gain & 0xff) << 8)) != 0) {
		result = ERROR_AI_DRIVER_FAILED;
		goto unlock;
	}
	CpDevInfoDbgStr(title, *(int *)(device + 4), "DoubleMicSigChn_Gain");
	ak_dbg_json(MODULE_ID_AI, DBG_TYPE_STAT, DBG_ACT_ADD_INT, title,
		    gain & 0xff);

unlock:
	ak_thread_rwlock_unlock(*(ak_rwlock_t **)(stAiDevCtrl.bytes + 4));
	return result;

check_failed:
	ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
		 "[%s:%d] AiCheckPubAttr failed \n", __func__, 0xd30);
	return ERROR_AI_PUB_ATTR_ERROR;
}

int AK_MPI_AI_Disable(unsigned int dev_id)
{
	unsigned char *device;
	int result;

	ak_print(MODULE_ID_AI, LOG_LEVEL_NOTICE, "[%s:%d] enter...\n",
		 __func__, 0xe35);
	if (dev_id > 2) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] s32AiDevId=%d is invalid!\n",
			 __func__, 0xe37, dev_id);
		return ERROR_AI_DEV_ID_NOT_SUPPORT;
	}

	/* stAiDevCtrl + 4 holds a pointer to tAiMux */
	ak_thread_rwlock_wrlock(*(ak_rwlock_t **)(stAiDevCtrl.bytes + 4));
	device = *(unsigned char **)(stAiDevCtrl.bytes + (dev_id + 2) * 4);
	if (device == NULL) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] dev not enable!\n", __func__, 0xe39);
		result = ERROR_AI_DEV_INFO_NULL;
	} else if (*(int *)(device + 0xc) != 0) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] Has channels not be disable! pstDev->s32EnaChnCnt = %d\n",
			 __func__, 0xe3d, *(int *)(device + 0xc));
		result = ERROR_AI_CHN_RUNNING;
	} else {
		if (*(int *)device < 0) {
			ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
				 "[%s:%d] ai dev not open!\n",
				 __func__, 0xe49);
			result = ERROR_AI_DEV_NOT_OPEN;
		} else if (osal_ai_close(*(int *)device) != 0) {
			ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
				 "[%s:%d] dev close failed!\n",
				 __func__, 0xe45);
			result = ERROR_AI_DRIVER_FAILED;
		} else {
			result = 0;
		}
		*(int *)device = -1;
		if (DestroyChBuf(device) != 0) {
			ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
				 "[%s:%d] DestroyChBuf failed!\n",
				 __func__, 0xe4e);
			result = 0x100;
		}
		/* the device is freed even if DestroyChBuf failed (stock) */
		ak_mem_free(device);
		*(void **)(stAiDevCtrl.bytes + (dev_id + 2) * 4) = NULL;
	}
	ak_thread_rwlock_unlock(*(ak_rwlock_t **)(stAiDevCtrl.bytes + 4));

	ak_print(MODULE_ID_AI, LOG_LEVEL_NOTICE, "[%s:%d] leaved...\n",
		 __func__, 0xe58);
	return result;
}

/*
 * device:  +0 fd, +4 device id, +8 mic number, +0xc enabled channel count,
 *          +0x10 / +0x14 capture / loopback period count, +0x18 / +0x1c
 *          loopback / capture thread priority, +0x20 capture thread id,
 *          +0x24 sample rate, +0x28 sample bits, +0x2c sound mode (channel
 *          number), +0x30 source count, +0x44 channel pointers, +0x64 and
 *          +0x6c buffers, +0x68 their size, +0x74 per-mic buffer, +0x80 cleared
 *          here and set by ak_ai_get_frame(), +0x84 capture thread run flag.
 * channel: +0 device id, +4 channel id, +8 VQE id, +0xc enabled flag, +0x10
 *          frame length, +0x14 VQE configuration file, +0x18 VQE attributes
 *          recorded before the enable (0xf0 bytes: AEC +0, AGC +0x20, ASLC
 *          +0x34, EQ +0x40, HS +0xc8, NR +0xe4), +0x1c dump enable, +0x40 a
 *          word filled by VqeAiOpen().
 *
 * AiDevInit(), AiInitDevBuf(), SetDevDigitalGain(), AiSetChParam(),
 * AiVqeInit(), SetVqeAllConf() and AiCaptureStartRunning() are inlined in
 * stock; the messages keep their names.
 *
 * Uncertain: conf_file, arg6 and dma_attr of VqeAiOpen() are named from its
 * pseudo-C (it reads conf_file and conf_file + 0x100, stores a mode in *arg6
 * and copies two words from dma_attr). The second and third arguments of
 * osal_ai_set_digital_gain(), a stub in the SDK, follow its finished prototype,
 * though the values 6 and 7 passed here do not look like an enable flag. Stock
 * also zeroes 8 bytes for the actual rate, of which only 4 are ever used.
 */
int ak_ai_start_capture(int ai_handle_id)
{
	struct ak_audio_data_attr attr;
	struct akpcm_pars pars;
	unsigned char *device;
	unsigned char *channel;
	unsigned char *saved;
	int dma_attr[2] = {0, 0};
	int actual_rate;
	int gain;
	int vqe_id;
	int buf_len;
	int rate;
	int len;
	int result;

	/* 8 is accepted here (stock); the callees then reject it */
	if ((unsigned int)ai_handle_id > 8) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] s32AiChnId=%d is invalid!\n",
			 __func__, 0xe6c, ai_handle_id);
		return ERROR_AI_CHN_ID_NOT_SUPPORT;
	}

	/* stAiDevCtrl + 4 holds a pointer to tAiMux */
	ak_thread_rwlock_wrlock(*(ak_rwlock_t **)(stAiDevCtrl.bytes + 4));
	device = *(unsigned char **)(stAiDevCtrl.bytes + 8);
	if (device == NULL) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] dev not enable!\n", __func__, 0xe6f);
		result = ERROR_AI_DEV_INFO_NULL;
		goto unlock;
	}
	if (*(int *)device < 0) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] dev not open \n", __func__, 0xe73);
		result = ERROR_AI_DEV_NOT_OPEN;
		goto unlock;
	}
	if (*(int *)(device + 0x24) == 0) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] dev not set pubattr\n", __func__, 0xe79);
		result = ERROR_AI_NOT_SET_PUBATTR;
		goto unlock;
	}
	if (*(void **)(device + 0x44 + ai_handle_id * 4) == NULL) {
		result = InitChBufByChId(device, 0, ai_handle_id);
		if (result != 0) {
			ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
				 "[%s:%d] ERROR: InitChBufByChId failed\n",
				 __func__, 0xe7d);
			goto unlock;
		}
	}
	channel = AiGetChnHandle(0, ai_handle_id);
	if (channel == NULL) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_WARNING,
			 "[%s:%d] pstChn %d is NULL!\n",
			 __func__, 0xe7e, ai_handle_id);
		result = ERROR_AI_CHN_INFO_NULL;
		goto unlock;
	}
	if (*(int *)(device + 8) > 1 && *(void **)(channel + 0x14) == NULL) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] mic number > 1, must load config before enable channel\n",
			 __func__, 0xe82);
		result = ERROR_TYPE_INVALID_ARG;
		goto unlock;
	}
	if (*(int *)(channel + 0xc) != 0) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] already enable chn\n", __func__, 0xe87);
		result = ERROR_AI_CHN_HAS_BEEN_ENABLED;
		goto unlock;
	}

	/* AiDevInit() */
	if (*(int *)(device + 0x84) != 0) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_INFO,
			 "[%s:%d] DEV %d alreadly init\n",
			 "AiDevInit", 0x6f4, *(int *)(device + 4));
	} else {
		if (*(unsigned int *)(device + 0x10) != u32AiPrdNum)
			*(unsigned int *)(device + 0x10) = u32AiPrdNum;
		if (*(unsigned int *)(device + 0x14) != u32LoopbackPrdNum)
			*(unsigned int *)(device + 0x14) = u32LoopbackPrdNum;
		if (*(int *)(device + 0x1c) != s32AiPriority)
			*(int *)(device + 0x1c) = s32AiPriority;
		if (*(int *)(device + 0x18) != s32LoopbackPriority)
			*(int *)(device + 0x18) = s32LoopbackPriority;

		rate = *(int *)(device + 0x24);
		pars.id = 0;
		pars.rate = rate;
		pars.channels = *(int *)(device + 0x2c);
		pars.sample_bits = *(int *)(device + 0x28);
		pars.periods = *(unsigned int *)(device + 0x10);
		pars.reserved = 0;
		if (rate < 16000)
			len = 512;
		else if (rate < 32000)
			len = 1024;
		else if (rate <= 48000)
			len = 2048;
		else
			len = 4096;
		if (*(int *)(device + 8) > 1)
			len *= *(int *)(device + 8);
		pars.period_bytes = len;
		ak_set_debug_num_info(MODULE_ID_AI, DBG_TYPE_STAT,
				      "AiPeriodByte", pars.period_bytes);
		ak_set_debug_num_info(MODULE_ID_AI, DBG_TYPE_STAT,
				      "AiPeriod", pars.periods);

		/* AiInitDevBuf() */
		rate = *(int *)(device + 0x24);
		if (rate < 16000)
			len = 512;
		else if (rate < 32000)
			len = 1024;
		else if (rate <= 48000)
			len = 2048;
		else
			len = 4096;
		buf_len = len * *(int *)(device + 8);
		ak_set_debug_num_info(MODULE_ID_AI, DBG_TYPE_STAT,
				      "u32ReadBufLen", buf_len);
		if (*(void **)(device + 0x64) == NULL) {
			*(void **)(device + 0x64) =
				ak_mem_alloc_(MODULE_ID_AI, buf_len,
					      "AiInitDevBuf",
					      (long)ak_get_os_timestamp());
			if (*(void **)(device + 0x64) == NULL) {
				ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
					 "[%s:%d] malloc audio read buffer failed\n",
					 "AiInitDevBuf", 0x6af);
				goto init_buf_failed;
			}
		}
		if (*(void **)(device + 0x6c) == NULL) {
			*(void **)(device + 0x6c) =
				ak_mem_alloc_(MODULE_ID_AI, buf_len,
					      "AiInitDevBuf",
					      (long)ak_get_os_timestamp());
			if (*(void **)(device + 0x6c) == NULL) {
				ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
					 "[%s:%d] malloc pu8SrcFrmBuf failed\n",
					 "AiInitDevBuf", 0x6b6);
				AiDestroyDevBuf(device);
				goto init_buf_failed;
			}
		}
		/* one source per mic: always allocated, never tested (stock) */
		if (*(int *)(device + 8) > 1 &&
		    *(int *)(device + 8) == *(int *)(device + 0x30)) {
			*(void **)(device + 0x74) =
				ak_mem_alloc_(MODULE_ID_AI, buf_len,
					      "AiInitDevBuf",
					      (long)ak_get_os_timestamp());
			if (*(void **)(device + 0x74) == NULL) {
				ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
					 "[%s:%d] malloc pu8SrcFrmBuf failed\n",
					 "AiInitDevBuf", 0x6c0);
				AiDestroyDevBuf(device);
				goto init_buf_failed;
			}
		}
		*(int *)(device + 0x68) = buf_len;

		if (osal_ai_set_param(*(int *)device, &pars) != 0) {
			ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
				 "[%s:%d] osal_ai_set_param failed\n",
				 "AiDevInit", 0x722);
			goto dev_init_failed;
		}

		/* SetDevDigitalGain(): other device ids are left alone */
		if (*(int *)(device + 4) == 0) {
			if (*(unsigned int *)(device + 0x24) >= 48000) {
				if (osal_ai_set_digital_gain(*(int *)device,
							     6, 4) != 0) {
					ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
						 "[%s:%d] osal_ai_set_digital_gain failed\n",
						 "SetDevDigitalGain", 0x6d0);
					goto dev_init_failed;
				}
			} else if (osal_ai_set_digital_gain(*(int *)device,
							    7, 4) != 0) {
				ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
					 "[%s:%d] osal_ai_set_digital_gain failed\n",
					 "SetDevDigitalGain", 0x6d6);
				goto dev_init_failed;
			}
		} else if (*(int *)(device + 4) == 1) {
			if (*(int *)(device + 0x24) == 8000) {
				if (osal_ai_set_digital_gain(*(int *)device,
							     7, 4) != 0) {
					ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
						 "[%s:%d] osal_ai_set_digital_gain failed\n",
						 "SetDevDigitalGain", 0x6de);
					goto dev_init_failed;
				}
			} else if (osal_ai_set_digital_gain(*(int *)device,
							    7, 1) != 0) {
				ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
					 "[%s:%d] osal_ai_set_digital_gain failed\n",
					 "SetDevDigitalGain", 0x6e4);
				goto dev_init_failed;
			}
		}

		if (osal_ai_reset_buf(*(int *)device) != 0) {
			ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
				 "[%s:%d] osal_ai_reset_buf failed\n",
				 "AiDevInit", 0x72c);
			goto dev_init_failed;
		}
		if (osal_ai_capture_resume(*(int *)device) != 0) {
			ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
				 "[%s:%d] osal_ai_capture_resume failed\n",
				 "AiDevInit", 0x731);
			goto dev_init_failed;
		}
	}

	/* AiSetChParam() */
	if (*(int *)(channel + 0xc) != 0) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_WARNING,
			 "[%s:%d] already enable chn\n",
			 "AiSetChParam", 0x751);
		result = ERROR_AI_CHN_HAS_BEEN_ENABLED;
		goto unlock;
	}
	*(int *)channel = 0;
	*(int *)(channel + 4) = ai_handle_id;
	if (*(int *)(channel + 0x10) == 0) {
		rate = *(int *)(device + 0x24);
		if (rate < 16000)
			len = 512;
		else if (rate < 32000)
			len = 1024;
		else if (rate <= 48000)
			len = 2048;
		else
			len = 4096;
		*(int *)(channel + 0x10) = len;
		if (*(int *)(device + 0x2c) != 1)
			*(int *)(channel + 0x10) = len * 2;
	}

	/* AiVqeInit() */
	gain = 0;
	vqe_id = -1;
	actual_rate = *(int *)(device + 0x24);
	if (*(int *)(device + 8) > 1 && *(int *)(device + 0x30) == 1 &&
	    *(void **)(channel + 0x14) == NULL) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] ERROR: Mic arrary,                 must load config before AK_MPI_AI_EnableChn\n",
			 "AiVqeInit", 0xb5d);
		goto vqe_init_failed;
	}
	if (osal_ai_get_adc_actual_rate(*(int *)device, &actual_rate) != 0)
		ak_print(MODULE_ID_AI, LOG_LEVEL_WARNING,
			 "[%s:%d] error, osal_ai_get_adc_actual_rate failed.\n",
			 "AiVqeInit", 0xb64);
	SetDbgNumInfo(*(int *)channel, *(int *)(channel + 4), "ai_hw_sample",
		      actual_rate);
	dma_attr[0] = *(int *)(device + 0x14);
	dma_attr[1] = *(int *)(device + 0x18);
	attr.sample_rate = *(int *)(device + 0x24);
	attr.sample_bits = *(int *)(device + 0x28);
	attr.channel_num = *(int *)(device + 0x2c);
	if (VqeAiOpen(*(int *)channel, *(int *)(channel + 4), &attr,
		      actual_rate, *(char **)(channel + 0x14),
		      (int *)(channel + 0x40), &vqe_id, *(int *)(device + 8),
		      *(int *)(device + 0x30), dma_attr, s32SyncComp) != 0) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] VqeAiOpen FAILED, s32VqeId = %d, s32ChnId = %d\n",
			 "AiVqeInit", 0xb76, vqe_id, *(int *)(channel + 4));
		goto vqe_init_failed;
	}
	*(int *)(channel + 8) = vqe_id;
	if (*(int *)(channel + 0x40) != 0 || *(int *)(device + 8) <= 1)
		VqeSetAiJitterbufUpperBound(vqe_id, 300);

	/*
	 * SetVqeAllConf(): defaults when there is neither a configuration file
	 * nor a recorded attribute, else the recorded attributes that are set
	 * (their crc word is not 0). The CH%d messages print the VQE id, as in
	 * stock. A failure closes the VQE but the start carries on.
	 */
	saved = *(unsigned char **)(channel + 0x18);
	if (*(void **)(channel + 0x14) == NULL && saved == NULL) {
		struct ak_audio_nr_attr *nr;
		struct ak_audio_agc_attr *agc;
		struct ak_audio_aslc_attr *aslc;
		struct ak_audio_hs_attr *hs;

		saved = ak_mem_alloc_(MODULE_ID_AI, 0xf0, "SetVqeAllConf",
				      (long)ak_get_os_timestamp());
		*(unsigned char **)(channel + 0x18) = saved;
		if (saved == NULL) {
			ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
				 "[%s:%d] ERROR: CH%d Malloc pstChn->pstAiVqeAttr failed!\n",
				 "SetVqeAllConf", 0xb0f, vqe_id);
			goto close_vqe;
		}

		/*
		 * The block is not cleared: the rest of the AEC part (from
		 * +0xc, its crc at +0x10 included) and of the HS part stay as
		 * allocated (stock).
		 */
		nr = (struct ak_audio_nr_attr *)(saved + 0xe4);
		nr->noise_suppress_db = -40;
		nr->crc = sizeof(*nr);
		nr->enable = 0;

		agc = (struct ak_audio_agc_attr *)(saved + 0x20);
		agc->agc_level = 24576;
		agc->agc_max_gain = 4;
		agc->agc_min_gain = 0;
		agc->near_sensitivity = 40;
		agc->crc = sizeof(*agc);
		agc->enable = 0;

		*(uint16_t *)(saved + 0) = 1024;	/* audio_out_digi_gain */
		*(uint16_t *)(saved + 2) = 1024;	/* audio_in_digi_gain */
		*(uint16_t *)(saved + 4) = 512;
		*(uint32_t *)(saved + 8) = 0;		/* aec_enable */

		aslc = (struct ak_audio_aslc_attr *)(saved + 0x34);
		aslc->limit = 32768;
		aslc->aslc_db = 0;
		aslc->crc = sizeof(*aslc);

		memset(saved + 0x40, 0, sizeof(struct ak_audio_eq_attr));

		hs = (struct ak_audio_hs_attr *)(saved + 0xc8);
		hs->crc = sizeof(*hs);
		hs->enable = 0;

		result = VqeSetAiAllConfig(*(int *)(channel + 8),
					   *(void **)(channel + 0x18));
		if (result != 0) {
			ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
				 "[%s:%d] VqeSetAiAllConfig failed, ret = %d\n",
				 "SetVqeAllConf", 0xb19, result);
			goto close_vqe;
		}
	} else if (saved != NULL) {
		if (*(int *)(saved + 0xe8) != 0) {
			if (VqeSetAiNr(*(int *)(channel + 8),
				       (struct ak_audio_nr_attr *)
				       (saved + 0xe4)) != 0) {
				ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
					 "[%s:%d] ERROR: CH%d VqeSetAiNr failed\n",
					 "SetVqeAllConf", 0xb25, vqe_id);
				goto close_vqe;
			}
			saved = *(unsigned char **)(channel + 0x18);
		}
		/* the EQ part has no crc: its enable byte is tested */
		if (*(saved + 0xbc) != 0) {
			if (VqeSetAiEq(*(int *)(channel + 8),
				       (struct ak_audio_eq_attr *)
				       (saved + 0x40)) != 0) {
				ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
					 "[%s:%d] ERROR: CH%d VqeSetAiEq failed\n",
					 "SetVqeAllConf", 0xb2b, vqe_id);
				goto close_vqe;
			}
			saved = *(unsigned char **)(channel + 0x18);
		}
		if (*(int *)(saved + 0x3c) != 0) {
			if (VqeSetAiAslc(*(int *)(channel + 8),
					 (struct ak_audio_aslc_attr *)
					 (saved + 0x34), AiDGainAdjust) != 0) {
				ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
					 "[%s:%d] ERROR: CH%d VqeSetAiAslc failed\n",
					 "SetVqeAllConf", 0xb32, vqe_id);
				goto close_vqe;
			}
			saved = *(unsigned char **)(channel + 0x18);
		}
		if (*(int *)(saved + 0x2c) != 0) {
			if (VqeSetAiAgc(*(int *)(channel + 8),
					(struct ak_audio_agc_attr *)
					(saved + 0x20)) != 0) {
				ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
					 "[%s:%d] ERROR: CH%d VqeSetAiAgc failed\n",
					 "SetVqeAllConf", 0xb38, vqe_id);
				goto close_vqe;
			}
			saved = *(unsigned char **)(channel + 0x18);
		}
		if (*(int *)(saved + 0x10) != 0) {
			if (VqeSetAiAec(*(int *)(channel + 8), saved) != 0) {
				ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
					 "[%s:%d] ERROR: CH%d VqeSetAiAec failed\n",
					 "SetVqeAllConf", 0xb3e, vqe_id);
				goto close_vqe;
			}
			saved = *(unsigned char **)(channel + 0x18);
		}
		if (*(int *)(saved + 0xc8) != 0) {
			if (VqeSetAiHs(*(int *)(channel + 8),
				       (struct ak_audio_hs_attr *)
				       (saved + 0xc8)) != 0) {
				ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
					 "[%s:%d] ERROR: CH%d VqeSetAiHs failed\n",
					 "SetVqeAllConf", 0xb44, vqe_id);
				goto close_vqe;
			}
		}
	}
	ak_print(MODULE_ID_AI, LOG_LEVEL_NOTICE,
		 "[%s:%d] SetVqeAllConf success, s32VqeId = %d\n",
		 "AiVqeInit", 0xb85, *(int *)(channel + 8));
	goto vqe_configured;

close_vqe:
	VqeAiClose(vqe_id);
	*(int *)(channel + 8) = -1;

vqe_configured:
	SetDbgNumInfo(*(int *)channel, *(int *)(channel + 4), "VqeId", vqe_id);
	result = AiGetGain(device, *(int *)(channel + 4), &gain);
	if (*(int *)(channel + 0x1c) != 0)
		SetDumpEnable((uint32_t *)(channel + 8),
			      *(int *)(channel + 0x1c));
	if (result != 0)
		goto vqe_init_failed;	/* the VQE stays open (stock) */

	/* AiCaptureStartRunning() */
	*(int *)(device + 0x80) = 0;
	if (*(int *)(device + 0x84) == 1) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_INFO,
			 "[%s:%d] Capture thread already start\n",
			 "AiCaptureStartRunning", 0x8b1);
	} else {
		*(int *)(device + 0x84) = 1;
		if (ak_thread_create((ak_pthread_t *)(device + 0x20),
				     AiCapturePcmThread, device,
				     ANYKA_THREAD_MIN_STACK_SIZE,
				     *(int *)(device + 0x1c)) != 0) {
			ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
				 "[%s:%d] create AiCapturePcmThread FAILED\n",
				 "AiCaptureStartRunning", 0x8bb);
			*(int *)(device + 0x84) = 0;
			ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
				 "[%s:%d] AiCaptureStartRunnin FAILED\n",
				 __func__, 0xeac);
			AiVqeDeinit(channel);
			result = ERROR_AI_THREAD_CREATE_FAILED;
			goto deinit_dev;
		}
		ak_print(MODULE_ID_AI, LOG_LEVEL_INFO,
			 "[%s:%d] create capture pcm thread OK\n",
			 "AiCaptureStartRunning", 0x8bf);
	}

	*(int *)(channel + 0xc) = 1;
	*(int *)(device + 0xc) += 1;
	SetDbgNumInfo(0, ai_handle_id, "FrameLen", *(int *)(channel + 0x10));
	result = 0;
	goto unlock;

init_buf_failed:
	ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
		 "[%s:%d] AiInitDevBuf failed\n", "AiDevInit", 0x71d);
dev_init_failed:
	/* buffers allocated above are kept for the next attempt (stock) */
	ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
		 "[%s:%d] AiDevInit failed\n", __func__, 0xe90);
	result = ERROR_AI_DRIVER_FAILED;
	goto unlock;

vqe_init_failed:
	ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
		 "[%s:%d] AiVqeInit failed\n", __func__, 0xea0);
	result = ERROR_AI_VQE_ERROR;
deinit_dev:
	if (*(int *)(device + 0xc) == 0)
		AiDevDeinit((int *)device);
unlock:
	ak_thread_rwlock_unlock(*(ak_rwlock_t **)(stAiDevCtrl.bytes + 4));
	return result;
}

static int DetectEnable(void)
{
	unsigned char *device;
	unsigned char *channel;
	int enabled;
	int result;

	if (s32DetFlag == 1) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_NOTICE,
			 "[%s:%d] Update Vad Attr!\n", __func__, 0xc42);
	} else {
		result = ak_ai_start_capture(1);
		if (result != 0) {
			ak_print(MODULE_ID_AI, LOG_LEVEL_NOTICE,
				 "[%s:%d] ERROR: start channel %d failed!\n",
				 __func__, 0xc47, 1);
			return result;
		}
	}

	/* stAiDevCtrl + 4 holds a pointer to tAiMux */
	ak_thread_rwlock_rdlock(*(ak_rwlock_t **)(stAiDevCtrl.bytes + 4));
	device = *(unsigned char **)(stAiDevCtrl.bytes + 8);
	if (device == NULL) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] dev not enable!\n", __func__, 0xc4d);
		result = ERROR_AI_DEV_INFO_NULL;
	} else {
		channel = AiGetChnHandle(0, 1);
		if (channel == NULL) {
			ak_print(MODULE_ID_AI, LOG_LEVEL_WARNING,
				 "[%s:%d] pstChn %d is NULL!\n",
				 __func__, 0xc4e, 1);
			result = ERROR_AI_CHN_INFO_NULL;
		} else {
			enabled = s32DetFlag;
			/* first use: default detector attributes at +0x58 */
			if (*(int *)(channel + 0x68) == 0) {
				*(int *)(channel + 0x5c) = 0;
				*(int *)(channel + 0x60) = 0x666;
				*(int *)(channel + 0x68) = 1;
			}
			if (enabled == 1) {
				result = AK_MPI_AUDIO_DETECT_SetAttr(
					*(int *)(channel + 0x4c), 0,
					channel + 0x58);
				if (result != 0)
					ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
						 "[%s:%d] ERROR: set vad attr failed!\n",
						 __func__, 0xc58);
			} else {
				result = AK_MPI_AUDIO_DETECT_Init(
					*(int *)(channel + 0x4c),
					*(unsigned int *)(device + 0x24),
					*(unsigned int *)(device + 0x28),
					*(unsigned int *)(device + 0x2c),
					0, channel + 0x58);
				if (result == 0) {
					result = DetStartRunning(channel);
					/* set even if the thread did not start (stock) */
					s32DetFlag = 1;
				} else {
					ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
						 "[%s:%d] ERROR: enable vad failed!\n",
						 __func__, 0xc62);
				}
			}
		}
	}
	ak_thread_rwlock_unlock(*(ak_rwlock_t **)(stAiDevCtrl.bytes + 4));
	return result;
}

/*
 * device:  +0xc enabled channel count, +0x20 capture thread id,
 *          +0x84 capture thread run flag.
 * channel: +0xc enabled flag, +0x20 and +0x2c debug files (a FILE pointer
 *          followed by two words each), +0x4c detector type (2 is set by
 *          ak_ai_set_vad_npu_attr()), +0x58 its allocated model name.
 *
 * Stock frees the model name only while other channels are still enabled, not
 * when the last channel is stopped.
 */
int ak_ai_stop_capture(int ai_handle_id)
{
	unsigned char *device;
	unsigned char *channel;
	int result;

	/* 8 is accepted here (stock); AiGetChnHandle() then rejects it */
	if ((unsigned int)ai_handle_id > 8) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] s32AiChnId=%d is invalid!\n",
			 __func__, 0xed2, ai_handle_id);
		return ERROR_AI_CHN_ID_NOT_SUPPORT;
	}

	/* stAiDevCtrl + 4 holds a pointer to tAiMux */
	ak_thread_rwlock_rdlock(*(ak_rwlock_t **)(stAiDevCtrl.bytes + 4));
	device = *(unsigned char **)(stAiDevCtrl.bytes + 8);
	if (device == NULL) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] dev not enable!\n", __func__, 0xed4);
		result = ERROR_AI_DEV_INFO_NULL;
		goto unlock;
	}
	channel = AiGetChnHandle(0, ai_handle_id);
	if (channel == NULL) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_WARNING,
			 "[%s:%d] pstChn %d is NULL!\n",
			 __func__, 0xed5, ai_handle_id);
		result = ERROR_AI_CHN_INFO_NULL;
		goto unlock;
	}
	ak_print(MODULE_ID_AI, LOG_LEVEL_NOTICE,
		 "[%s:%d] NOTICE: Disable Ch=%d, now Channle Count=%d\n",
		 __func__, 0xed8, ai_handle_id, *(int *)(device + 0xc));
	ak_thread_rwlock_unlock(*(ak_rwlock_t **)(stAiDevCtrl.bytes + 4));

	/* the lock was dropped, so look everything up again */
	ak_thread_rwlock_wrlock(*(ak_rwlock_t **)(stAiDevCtrl.bytes + 4));
	device = *(unsigned char **)(stAiDevCtrl.bytes + 8);
	if (device == NULL) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] dev not enable!\n", __func__, 0xee6);
		result = ERROR_AI_DEV_INFO_NULL;
		goto unlock;
	}
	channel = AiGetChnHandle(0, ai_handle_id);
	if (channel == NULL) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_WARNING,
			 "[%s:%d] pstChn %d is NULL!\n",
			 __func__, 0xeec, ai_handle_id);
		result = ERROR_AI_CHN_INFO_NULL;
		goto unlock;
	}
	if (*(int *)(device + 0xc) <= 0) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_NOTICE,
			 "[%s:%d] Notice: No channel be opened, Channle Count=%d\n",
			 __func__, 0xef2, *(int *)(device + 0xc));
		result = ERROR_AI_CHN_NOT_ENABLE;
		goto unlock;
	}
	if (*(int *)(channel + 0xc) == 0) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_WARNING,
			 "[%s:%d] already disable chn %d\n",
			 __func__, 0xf0f, ai_handle_id);
		result = ERROR_AI_CHN_NOT_ENABLE;
		goto unlock;
	}

	result = 0;
	*(int *)(device + 0xc) -= 1;
	*(int *)(channel + 0xc) = 0;
	if (*(int *)(device + 0xc) == 0) {
		/* last channel: stop the capture thread and the device */
		*(int *)(device + 0x84) = 0;
		ak_print(MODULE_ID_AI, LOG_LEVEL_NORMAL,
			 "[%s:%d] join capture pcm thread...\n",
			 __func__, 0xefd);
		ak_thread_join(*(ak_pthread_t *)(device + 0x20));
		ak_print(MODULE_ID_AI, LOG_LEVEL_NOTICE,
			 "[%s:%d] capture pcm thread join OK\n",
			 __func__, 0xeff);
		AiVqeDeinit(channel);
		if (AiDevDeinit((int *)device) != 0)
			result = ERROR_AI_DRIVER_FAILED;
	} else {
		AiVqeDeinit(channel);
		if (*(int *)(channel + 0x4c) == 2 &&
		    *(void **)(channel + 0x58) != NULL) {
			ak_mem_free(*(void **)(channel + 0x58));
			*(void **)(channel + 0x58) = NULL;
		}
	}

	if (*(FILE **)(channel + 0x20) != NULL) {
		fclose(*(FILE **)(channel + 0x20));
		*(FILE **)(channel + 0x20) = NULL;
		*(unsigned int *)(channel + 0x24) = 0;
		*(unsigned int *)(channel + 0x28) = 0;
	}
	if (*(FILE **)(channel + 0x2c) != NULL) {
		fclose(*(FILE **)(channel + 0x2c));
		*(FILE **)(channel + 0x2c) = NULL;
		*(unsigned int *)(channel + 0x30) = 0;
		*(unsigned int *)(channel + 0x34) = 0;
	}

unlock:
	ak_thread_rwlock_unlock(*(ak_rwlock_t **)(stAiDevCtrl.bytes + 4));
	return result;
}

/* The handle argument is unused in stock: device 0 is always closed. */
int ak_ai_close(int ai_handle_id)
{
	unsigned char *device;
	void *channel1;
	void *channel2;
	void *channel3;
	int enabled_channels;

	ak_print(MODULE_ID_AI, LOG_LEVEL_NOTICE, "[%s:%d] enter...\n",
		 __func__, 0xd97);

	/* stAiDevCtrl + 4 holds a pointer to tAiMux */
	ak_thread_rwlock_wrlock(*(ak_rwlock_t **)(stAiDevCtrl.bytes + 4));
	device = *(unsigned char **)(stAiDevCtrl.bytes + 8);
	if (device == NULL) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] dev not enable!\n", __func__, 0xd9d);
		ak_thread_rwlock_unlock(*(ak_rwlock_t **)(stAiDevCtrl.bytes + 4));
		return ERROR_AI_DEV_INFO_NULL;
	}
	enabled_channels = *(int *)(device + 0xc);
	channel1 = *(void **)(device + 0x48);
	channel2 = *(void **)(device + 0x4c);
	channel3 = *(void **)(device + 0x50);
	ak_thread_rwlock_unlock(*(ak_rwlock_t **)(stAiDevCtrl.bytes + 4));

	if (enabled_channels != 0) {
		if (channel1 != NULL)
			ak_ai_stop_capture(1);
		if (channel2 != NULL)
			ak_ai_stop_capture(2);
		if (channel3 != NULL)
			ak_ai_stop_capture(3);
	}
	AK_MPI_AI_Disable(0);

	ak_print(MODULE_ID_AI, LOG_LEVEL_NOTICE, "[%s:%d] leaved...\n",
		 __func__, 0xdbc);
	return 0;
}

static int DetectDisable(void)
{
	void *channel;
	int result;

	ak_thread_rwlock_rdlock(*(ak_rwlock_t **)(stAiDevCtrl.bytes + 4));
	channel = AiGetChnHandle(0, 1);
	if (channel == NULL) {
		ak_thread_rwlock_unlock(*(ak_rwlock_t **)(stAiDevCtrl.bytes + 4));
		ak_print(5, 2, "[%s:%d] pstChn %d is NULL!\n",
			 "DetectDisable", 0xc76, 1);
		return 0x05000006;
	}

	DetStopRunning(channel);
	result = AK_MPI_AUDIO_DETECT_DeInit(*(int *)((char *)channel + 0x4c));
	if (result != 0) {
		ak_thread_rwlock_unlock(*(ak_rwlock_t **)(stAiDevCtrl.bytes + 4));
		ak_print(5, 1, "[%s:%d] ERROR: Disable vad failed!\n",
			 "DetectDisable", 0xc7e);
		return result;
	}

	ak_thread_rwlock_unlock(*(ak_rwlock_t **)(stAiDevCtrl.bytes + 4));
	result = ak_ai_stop_capture(1);
	if (result == 0) {
		s32DetFlag = 0;
	} else {
		ak_print(5, 3, "[%s:%d] ERROR: stop channel %d failed!\n",
			 "DetectDisable", 0xc84, 1);
	}
	return result;
}

int AK_MPI_AI_SetMute(unsigned int dev_id, unsigned int channel_id,
		      unsigned int enable)
{
	unsigned char *device;
	int gain = 0;
	int result;

	if (enable > 1) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] s32Enable should 0 or 1\n", __func__, 0xf7f);
		return 0x101;
	}
	if (dev_id > 2) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] s32AiDevId=%d is invalid!\n",
			 __func__, 0xf82, dev_id);
		return ERROR_AI_DEV_ID_NOT_SUPPORT;
	}
	if (channel_id > 8) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] s32AiChnId=%d is invalid!\n",
			 __func__, 0xf83, channel_id);
		return ERROR_AI_CHN_ID_NOT_SUPPORT;
	}

	/* stAiDevCtrl + 4 holds a pointer to tAiMux */
	ak_thread_rwlock_rdlock(*(ak_rwlock_t **)(stAiDevCtrl.bytes + 4));
	device = *(unsigned char **)(stAiDevCtrl.bytes + (dev_id + 2) * 4);
	if (device == NULL) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] dev not enable!\n", __func__, 0xf85);
		result = ERROR_AI_DEV_INFO_NULL;
	} else if (*(int *)(device + 4) == 1) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_WARNING,
			 "[%s:%d] set mute not support PDM!\n", __func__, 0xf8a);
		result = 0x101;
	} else {
		result = AiGetGain(device, channel_id, &gain);
		if (result != 0) {
			ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
				 "[%s:%d] AiGetGain failed\n", __func__, 0xf93);
		} else {
			result = AiSetSourceAndGain(device, channel_id, gain,
						    enable);
			if (result != 0)
				ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
					 "[%s:%d] AiSetSourceAndGain failed\n",
					 __func__, 0xf98);
		}
	}
	ak_thread_rwlock_unlock(*(ak_rwlock_t **)(stAiDevCtrl.bytes + 4));
	return result;
}

int ak_ai_set_gain(int ai_handle_id, int gain)
{
	unsigned char *device;
	int result;

	/* 8 is accepted here (stock) */
	if ((unsigned int)ai_handle_id > 8) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] s32AiChnId=%d is invalid!\n",
			 __func__, 0xf2e, ai_handle_id);
		return ERROR_AI_CHN_ID_NOT_SUPPORT;
	}

	/* a gain of 0 mutes the input instead */
	if (gain == 0)
		return AK_MPI_AI_SetMute(0, ai_handle_id, 1);

	/* stAiDevCtrl + 4 holds a pointer to tAiMux */
	ak_thread_rwlock_rdlock(*(ak_rwlock_t **)(stAiDevCtrl.bytes + 4));
	device = *(unsigned char **)(stAiDevCtrl.bytes + 8);
	if (device == NULL) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] dev not enable!\n", __func__, 0xf33);
		result = ERROR_AI_DEV_INFO_NULL;
	} else {
		result = AiSetSourceAndGain(device, ai_handle_id, gain, 0);
		if (result != 0)
			ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
				 "[%s:%d] ai_set_gain failed\n",
				 __func__, 0xf37);
	}
	ak_thread_rwlock_unlock(*(ak_rwlock_t **)(stAiDevCtrl.bytes + 4));
	return result;
}

int AK_MPI_AI_GetMute(unsigned int dev_id, unsigned int channel_id,
		      int *mute)
{
	unsigned char *device;
	unsigned int src_cnt;
	unsigned int chn_cnt;
	int result;

	if (dev_id > 2) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] s32AiDevId=%d is invalid!\n",
			 __func__, 0xfae, dev_id);
		return ERROR_AI_DEV_ID_NOT_SUPPORT;
	}
	if (channel_id > 8) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] s32AiChnId=%d is invalid!\n",
			 __func__, 0xfaf, channel_id);
		return ERROR_AI_CHN_ID_NOT_SUPPORT;
	}
	if (mute == NULL) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] ps32Enable is NULL!\n", __func__, 0xfb1);
		return 0x100;
	}

	/* stAiDevCtrl + 4 holds a pointer to tAiMux */
	ak_thread_rwlock_rdlock(*(ak_rwlock_t **)(stAiDevCtrl.bytes + 4));
	device = *(unsigned char **)(stAiDevCtrl.bytes + (dev_id + 2) * 4);
	if (device == NULL) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] dev not enable!\n", __func__, 0xfb5);
		result = ERROR_AI_DEV_INFO_NULL;
	} else if (*(int *)(device + 4) == 1) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_WARNING,
			 "[%s:%d] get mute not support PDM!\n", __func__, 0xfb9);
		result = 0x101;
	} else {
		/* source type 1 tests the low nibble of the source mask */
		src_cnt = *(unsigned int *)(device + 0x30);
		chn_cnt = *(unsigned int *)(device + 0x34);
		result = GetMuteStat(*(int *)device,
				     channel_id < chn_cnt / src_cnt, mute);
	}
	ak_thread_rwlock_unlock(*(ak_rwlock_t **)(stAiDevCtrl.bytes + 4));
	return result;
}

int ak_ai_get_gain(int ai_handle_id, int *gain)
{
	void *device;
	int value = 0;
	int mute = 0;
	int result;

	if ((unsigned int)ai_handle_id > 8) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] s32AiChnId=%d is invalid!\n",
			 __func__, 0xf51, ai_handle_id);
		return ERROR_AI_CHN_ID_NOT_SUPPORT;
	}
	if (gain == NULL) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] ps32Gain is NULL!\n", __func__, 0xf54);
		return 0x100;
	}

	result = AK_MPI_AI_GetMute(0, ai_handle_id, &mute);
	if (result != 0)
		return result;
	if (mute == 1) {
		*gain = 0;
		return result;
	}

	/* stAiDevCtrl + 4 holds a pointer to tAiMux */
	ak_thread_rwlock_rdlock(*(ak_rwlock_t **)(stAiDevCtrl.bytes + 4));
	device = *(void **)(stAiDevCtrl.bytes + 8);
	if (device == NULL) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] dev not enable!\n", __func__, 0xf60);
		result = ERROR_AI_DEV_INFO_NULL;
	} else {
		result = AiGetGain(device, ai_handle_id, &value);
		if (result == 0) {
			ak_print(MODULE_ID_AI, LOG_LEVEL_NORMAL,
				 "[%s:%d] get gain %d\n", __func__, 0xf67,
				 value);
			*gain = value;
		} else {
			ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
				 "[%s:%d] ai_set_gain failed\n",
				 __func__, 0xf64);
		}
	}
	ak_thread_rwlock_unlock(*(ak_rwlock_t **)(stAiDevCtrl.bytes + 4));
	ak_print(MODULE_ID_AI, LOG_LEVEL_NORMAL, "[%s:%d] Ret %d\n",
		 __func__, 0xf6c, result);
	return result;
}

int ak_ai_set_volume(int ai_handle_id, int db)
{
	struct ak_audio_aslc_attr aslc = { 0 };
	unsigned char *device;
	unsigned char *channel;
	unsigned char *gain;
	int result;

	if ((unsigned int)ai_handle_id > 8) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] s32AiChnId=%d is invalid!\n",
			 __func__, 0xfd6, ai_handle_id);
		return ERROR_AI_CHN_ID_NOT_SUPPORT;
	}
	if ((unsigned int)db + 90 > 110) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] db is invalid!,should be [%d,%d]\n",
			 __func__, 0xfd8, -90, 20);
		return 0x101;
	}

	/* stAiDevCtrl + 4 holds a pointer to tAiMux */
	ak_thread_rwlock_rdlock(*(ak_rwlock_t **)(stAiDevCtrl.bytes + 4));
	device = *(unsigned char **)(stAiDevCtrl.bytes + 8);
	if (device == NULL) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] dev not enable!\n", __func__, 0xfdd);
		result = ERROR_AI_DEV_INFO_NULL;
	} else if (*(void **)(device + 0x44 + ai_handle_id * 4) == NULL &&
		   (result = InitChBufByChId(device, 0, ai_handle_id)) != 0) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] ERROR: InitChBufByChId failed\n",
			 __func__, 0xfde);
	} else {
		channel = AiGetChnHandle(0, ai_handle_id);
		if (channel == NULL) {
			ak_print(MODULE_ID_AI, LOG_LEVEL_WARNING,
				 "[%s:%d] pstChn %d is NULL!\n",
				 __func__, 0xfdf, ai_handle_id);
			result = ERROR_AI_CHN_INFO_NULL;
		} else if (*(int *)(channel + 0xc) == 0) {
			/* inlined SetDigitalGainBeforeEnableCh() */
			gain = *(unsigned char **)(channel + 0x18);
			if (gain == NULL) {
				gain = ak_mem_alloc_(MODULE_ID_AI, 0xf0,
					"SetDigitalGainBeforeEnableCh",
					(long)ak_get_os_timestamp());
				*(unsigned char **)(channel + 0x18) = gain;
				if (gain == NULL) {
					ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
						 "[%s:%d] ERROR: CH%d Malloc pstChn->pstAiVqeAttr failed!\n",
						 "SetDigitalGainBeforeEnableCh",
						 0xaf0, ai_handle_id);
					result = 0x102;
					goto unlock;
				}
				memset(gain, 0, 0xf0);
				gain = *(unsigned char **)(channel + 0x18);
			}
			if (*(int *)(gain + 0x3c) == 0)
				*(int *)(gain + 0x34) = 0x8000;
			*(int *)(gain + 0x38) = db;
			*(int *)(gain + 0x3c) = 12;
			result = 0;
		} else {
			ak_print(MODULE_ID_AI, LOG_LEVEL_NOTICE,
				 "[%s:%d] db =%d\n", __func__, 0xfe6, db);
			result = VqeGetAiAslc(*(int *)(channel + 8), &aslc);
			if (result != 0) {
				ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
					 "[%s:%d] VqeGetAiAslc FAILED\n",
					 __func__, 0xfe8);
				result = ERROR_AI_VQE_ERROR;
			} else {
				aslc.aslc_db = db;
				result = VqeSetAiAslc(*(int *)(channel + 8),
						      &aslc, AiDGainAdjust);
				if (result != 0) {
					ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
						 "[%s:%d] VqeSetAiAslc FAILED\n",
						 __func__, 0xfee);
					result = ERROR_AI_VQE_ERROR;
				}
			}
		}
	}
unlock:
	ak_thread_rwlock_unlock(*(ak_rwlock_t **)(stAiDevCtrl.bytes + 4));
	return result;
}

int ak_ai_get_volume(int ai_handle_id, int *db)
{
	struct ak_audio_aslc_attr aslc = { 0 };
	unsigned char *channel;
	unsigned char *gain;
	int result;

	if ((unsigned int)ai_handle_id > 8) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] s32AiChnId=%d is invalid!\n",
			 __func__, 0x1006, ai_handle_id);
		return ERROR_AI_CHN_ID_NOT_SUPPORT;
	}
	if (db == NULL) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] db is NULL!\n", __func__, 0x1008);
		return 0x100;
	}

	/* stAiDevCtrl + 4 holds a pointer to tAiMux */
	ak_thread_rwlock_rdlock(*(ak_rwlock_t **)(stAiDevCtrl.bytes + 4));
	if (*(void **)(stAiDevCtrl.bytes + 8) == NULL) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] dev not enable!\n", __func__, 0x100d);
		result = ERROR_AI_DEV_INFO_NULL;
	} else {
		channel = AiGetChnHandle(0, ai_handle_id);
		if (channel == NULL) {
			ak_print(MODULE_ID_AI, LOG_LEVEL_WARNING,
				 "[%s:%d] pstChn %d is NULL!\n",
				 __func__, 0x100e, ai_handle_id);
			result = ERROR_AI_CHN_INFO_NULL;
		} else if (*(int *)(channel + 0xc) != 0) {
			result = VqeGetAiAslc(*(int *)(channel + 8), &aslc);
			if (result == 0) {
				*db = aslc.aslc_db;
			} else {
				ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
					 "[%s:%d] VqeGetAiAslc failed!\n",
					 __func__, 0x1021);
				*db = 0;
			}
		} else {
			gain = *(unsigned char **)(channel + 0x18);
			if (gain == NULL) {
				ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
					 "[%s:%d]  not set digital gain and not enablechn\n",
					 __func__, 0x101a);
				result = ERROR_AI_CHN_NOT_ENABLE;
			} else {
				*db = *(int *)(gain + 0x38);
				result = 0;
			}
		}
	}
	ak_thread_rwlock_unlock(*(ak_rwlock_t **)(stAiDevCtrl.bytes + 4));
	return result;
}

/*
 * The names of the device and channel fields are not known from the binary, so
 * they stay as offsets. device + 0x24, + 0x28 and + 0x2c are multiplied into a
 * byte rate (rate, bits per sample, channel count).
 */
int ak_ai_get_frame(int ai_handle_id, struct frame *pcm_frame,
		    unsigned char block)
{
	struct ak_timeval start_time;
	struct ak_timeval cur_time;
	unsigned char *device;
	unsigned char *channel;
	unsigned int bytes_per_sec;
	unsigned int sleep_ms;
	const short *src;
	short *stereo;
	int timeout_ms;
	int len;
	int i;
	int result;

	if ((unsigned int)ai_handle_id > 8) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] s32AiChnId=%d is invalid!\n",
			 __func__, 0x103c, ai_handle_id);
		return ERROR_AI_CHN_ID_NOT_SUPPORT;
	}
	if (block > 1) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] s32TimeOut is invalid!\n", __func__, 0x103f);
		return 0x101;
	}

	/* stock: AiCheckFrmParam(), inlined */
	if (pcm_frame == NULL) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] pstFrm is NULL\n", "AiCheckFrmParam", 0x24f);
		goto check_failed;
	}
	if (pcm_frame->data != NULL) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] pstFrm->data must be NULL, now is %p \n",
			 "AiCheckFrmParam", 0x254, pcm_frame->data);
		goto check_failed;
	}

	/* "block" waits for at most one second */
	timeout_ms = block ? 1000 : 0;

	/* stAiDevCtrl + 4 holds a pointer to tAiMux */
	ak_thread_rwlock_rdlock(*(ak_rwlock_t **)(stAiDevCtrl.bytes + 4));
	device = *(unsigned char **)(stAiDevCtrl.bytes + 8);
	if (device == NULL) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] dev not enable!\n", __func__, 0x104c);
		result = ERROR_AI_DEV_INFO_NULL;
		goto unlock;
	}
	channel = AiGetChnHandle(0, ai_handle_id);
	if (channel == NULL) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_WARNING,
			 "[%s:%d] pstChn %d is NULL!\n",
			 __func__, 0x104d, ai_handle_id);
		result = ERROR_AI_CHN_INFO_NULL;
		goto unlock;
	}
	if (*(int *)(channel + 0xc) == 0) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] chn %d not enable please enable\n",
			 __func__, 0x1050, *(int *)(channel + 4));
		result = 0x101;
		goto unlock;
	}

	*(int *)(device + 0x80) = 1;

	if (timeout_ms == 0) {
		result = AiGetFrmNoBlock(channel, pcm_frame);
		if (result != 0) {
			ak_print(MODULE_ID_AI, LOG_LEVEL_INFO,
				 "[%s:%d] AiGetFrmNoBlock failed\n",
				 __func__, 0x105d);
			goto unlock;
		}
	} else {
		/* stock: AiGetFrmTimeout(), inlined */
		start_time.sec = 0;
		start_time.usec = 0;
		cur_time.sec = 0;
		cur_time.usec = 0;
		ak_get_ostime(&start_time);
		ak_get_ostime(&cur_time);

		/* poll interval: the duration of one frame, 10 ms at least */
		bytes_per_sec = *(unsigned int *)(device + 0x24) *
				*(unsigned int *)(device + 0x2c) *
				(*(unsigned int *)(device + 0x28) >> 3);
		if (bytes_per_sec == 0)
			bytes_per_sec = 16000;
		sleep_ms = *(unsigned int *)(channel + 0x10) * 1000 /
			   bytes_per_sec;
		if (*(int *)(channel + 0x40) == 0 && *(int *)(device + 8) > 1)
			sleep_ms /= *(unsigned int *)(device + 8);
		if (sleep_ms < 10)
			sleep_ms = 10;
		if (sleep_ms > (unsigned int)timeout_ms)
			sleep_ms = timeout_ms;

		for (;;) {
			result = AiGetFrmNoBlock(channel, pcm_frame);
			if (result != ERROR_AI_NO_DATA && result != 0) {
				ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
					 "[%s:%d] AiGetFrmNoBlock failed!\n",
					 "AiGetFrmTimeout", 0x926);
				break;
			}
			if (result == ERROR_AI_NO_DATA)
				ak_sleep_ms(sleep_ms);
			ak_get_ostime(&cur_time);
			if (ak_diff_ms_time(&cur_time, &start_time) >=
			    timeout_ms) {
				/*
				 * Also logged when a frame did arrive, but
				 * late. The result is then still 0.
				 */
				ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
					 "[%s:%d] Channel %d:get frame timeout\n",
					 "AiGetFrmTimeout", 0x92b,
					 *(int *)(channel + 4));
				break;
			}
			if (result == 0)
				break;
		}
	}

	/*
	 * With two channels on the device, every 16-bit sample is written twice,
	 * which turns the mono frame into a stereo one. A failed read leaves
	 * len at 0 and skips this.
	 */
	if (pcm_frame->len != 0 && *(int *)(device + 0x2c) == 2) {
		stereo = ak_mem_alloc(MODULE_ID_AI, pcm_frame->len * 2);
		if (stereo == NULL) {
			/* the mono data stays in pcm_frame */
			ak_print(MODULE_ID_AI, LOG_LEVEL_INFO,
				 "[%s:%d] ERROR: Malloc failed!\n",
				 __func__, 0x1064);
			result = 0x100;
			goto unlock;
		}
		src = (const short *)pcm_frame->data;
		len = (int)(pcm_frame->len * 2);
		for (i = len / 4 - 1; i >= 0; i--) {
			stereo[i * 2 + 1] = src[i];
			stereo[i * 2] = src[i];
		}
		pcm_frame->len = len;
		ak_mem_free(pcm_frame->data);
		pcm_frame->data = (unsigned char *)stereo;
	}

unlock:
	ak_thread_rwlock_unlock(*(ak_rwlock_t **)(stAiDevCtrl.bytes + 4));
	return result;

check_failed:
	ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
		 "[%s:%d] AiCheckGetFrmParam failed! AiChnId=%d\n",
		 __func__, 0x1044, ai_handle_id);
	return 0x101;
}

int ak_ai_release_frame(int ai_handle_id, struct frame *pcm_frame)
{
	unsigned char *channel;
	int result;

	if ((unsigned int)ai_handle_id > 8) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] s32AiChnId=%d is invalid!\n",
			 __func__, 0x1080, ai_handle_id);
		return ERROR_AI_CHN_ID_NOT_SUPPORT;
	}

	/* stock: AiCheckRelFrmParam(), inlined */
	if (pcm_frame == NULL) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] Ch %d:pstFrm is NULL!\n",
			 "AiCheckRelFrmParam", 0x262, ai_handle_id);
		goto check_failed;
	}
	if (pcm_frame->data == NULL) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] Ch %d:pstFrm->data is NULL, can not be release \n",
			 "AiCheckRelFrmParam", 0x267, ai_handle_id);
		goto check_failed;
	}
	/* the three checks below only warn */
	if (pcm_frame->len == 0)
		ak_print(MODULE_ID_AI, LOG_LEVEL_WARNING,
			 "[%s:%d] Ch %d:pstFrm->len=%d, wrong length\n",
			 "AiCheckRelFrmParam", 0x26c, ai_handle_id,
			 pcm_frame->len);
	if (pcm_frame->ts == 0)
		ak_print(MODULE_ID_AI, LOG_LEVEL_WARNING,
			 "[%s:%d] Ch %d:pstFrm->ts=%lld, wrong ts\n",
			 "AiCheckRelFrmParam", 0x270, ai_handle_id,
			 pcm_frame->ts);
	if (pcm_frame->seq_no == 0)
		ak_print(MODULE_ID_AI, LOG_LEVEL_WARNING,
			 "[%s:%d] Ch %d:pstFrm->seq_no=%ld, wrong seq_no\n",
			 "AiCheckRelFrmParam", 0x274, ai_handle_id,
			 pcm_frame->seq_no);

	/* stAiDevCtrl + 4 holds a pointer to tAiMux */
	ak_thread_rwlock_rdlock(*(ak_rwlock_t **)(stAiDevCtrl.bytes + 4));
	if (*(void **)(stAiDevCtrl.bytes + 8) == NULL) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] dev not enable!\n", __func__, 0x1088);
		result = ERROR_AI_DEV_INFO_NULL;
	} else {
		channel = AiGetChnHandle(0, ai_handle_id);
		if (channel == NULL) {
			ak_print(MODULE_ID_AI, LOG_LEVEL_WARNING,
				 "[%s:%d] pstChn %d is NULL!\n",
				 __func__, 0x1089, ai_handle_id);
			result = ERROR_AI_CHN_INFO_NULL;
		} else {
			if (pcm_frame->data != NULL) {
				ak_mem_free(pcm_frame->data);
				result = 0;
			} else {
				ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
					 "[%s:%d] pstFrame is NULL can't be released\n",
					 __func__, 0x108e);
				result = 0x100;
			}
			pcm_frame->data = NULL;
			pcm_frame->len = 0;
			pcm_frame->seq_no = 0;
			pcm_frame->ts = 0;
			/* release_frame_count */
			*(int *)(channel + 0x3c) += 1;
		}
	}
	ak_thread_rwlock_unlock(*(ak_rwlock_t **)(stAiDevCtrl.bytes + 4));
	return result;

check_failed:
	ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
		 "[%s:%d] AiCheckRelFrmParam failed!\n", __func__, 0x1084);
	return 0x101;
}

static void *DetectThread(void *arg)
{
	unsigned char *channel = arg;
	unsigned char *node;
	unsigned long long ts;
	struct frame frame = { 0 };
	int user_id;
	int value;
	int result;

	ak_print(MODULE_ID_AI, LOG_LEVEL_NORMAL, "[%s:%d] thread id: %ld\n",
		 __func__, 0xbe2, ak_thread_get_tid());
	ak_thread_set_name("mpp_det");

	/* +0x44: run flag, +4: channel id */
	while (*(int *)(channel + 0x44) != 0) {
		result = ak_ai_get_frame(*(int *)(channel + 4), &frame, 1);
		if (result != 0) {
			if (result == ERROR_AI_NO_DATA) {
				ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
					 "[%s:%d] chn:%d, ak_ai_get_frame NO DATA\n",
					 __func__, 0xbed,
					 *(int *)(channel + 4));
				continue;
			}
			ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
				 "[%s:%d] chn:%d, ak_ai_get_frame FAILED\n",
				 __func__, 0xbf0, *(int *)(channel + 4));
			break;
		}

		result = AK_MPI_AUDIO_DETECT_Process(
			*(int *)(channel + 0x4c), frame.data, frame.len,
			(void **)(channel + 0x98));
		if (result != 0) {
			/* module id 0xfe, unlike the other messages (stock) */
			ak_print(0xfe, LOG_LEVEL_ERROR,
				 "[%s:%d] ERROR:  Vad Detect Error: s32Ret = %d\n",
				 __func__, 0xbf9, result);
			ak_ai_release_frame(*(int *)(channel + 4), &frame);
			break;
		}

		/*
		 * Walk the result list (next at +0x20). A node has a 64-bit
		 * time at +8, relative to the frame's timestamp.
		 */
		node = *(unsigned char **)(channel + 0x98);
		ts = frame.ts;
		if (node != NULL) {
			value = *(int *)(channel + 0x54);
			user_id = *(int *)(channel + 0x4c);
			do {
				*(int *)(channel + 0xa0) = 1;
				*(int *)(channel + 0xb4) = value;
				if (user_id == 0) {
					if (*(unsigned long long *)(node + 8) != 0) {
						*(int *)(channel + 0xb0) =
							*(int *)(channel + 0x60);
						*(int *)(channel + 0xb8) =
							*(int *)(channel + 0x64);
						if (*(unsigned long long *)(channel + 0xc0) == 0)
							*(unsigned long long *)(channel + 0xc0) =
								*(unsigned long long *)(node + 8) + ts;
						else
							*(unsigned long long *)(channel + 0xc0) =
								*(unsigned long long *)(channel + 0xa8);
						*(unsigned long long *)(channel + 0xa8) =
							*(unsigned long long *)(node + 8) + ts;
					}
				} else if (user_id == 1) {
					if (*(unsigned long long *)(node + 8) != 0) {
						*(int *)(channel + 0xb0) =
							*(int *)(channel + 0x5c);
						*(int *)(channel + 0xb8) =
							*(int *)(channel + 0x60);
						if (*(unsigned long long *)(channel + 0xc0) == 0)
							*(unsigned long long *)(channel + 0xc0) =
								*(unsigned long long *)(node + 8) + ts;
						else
							*(unsigned long long *)(channel + 0xc0) =
								*(unsigned long long *)(channel + 0xa8);
						*(unsigned long long *)(channel + 0xa8) =
							*(unsigned long long *)(node + 8) + ts;
					}
				} else if (user_id == 2) {
					if (*(unsigned long long *)(node + 8) != 0) {
						*(int *)(channel + 0xb0) =
							*(int *)(channel + 0x5c);
						*(int *)(channel + 0xb8) =
							*(int *)(channel + 0x64);
						if (*(unsigned long long *)(channel + 0xc0) == 0)
							*(unsigned long long *)(channel + 0xc0) =
								*(unsigned long long *)(node + 8) + ts;
						else
							*(unsigned long long *)(channel + 0xc0) =
								*(unsigned long long *)(channel + 0xa8);
						*(unsigned long long *)(channel + 0xa8) =
							*(unsigned long long *)(node + 8) + ts;
						*(int *)(channel + 0xcc) =
							*(signed char *)(node + 0x12);
					}
				}
				node = *(unsigned char **)(node + 0x20);
			} while (node != NULL);
		}
		ak_ai_release_frame(*(int *)(channel + 4), &frame);
	}

	ak_print(MODULE_ID_AI, LOG_LEVEL_NORMAL,
		 "[%s:%d] ### thread id: %ld exit ###\n\n",
		 __func__, 0xc05, ak_thread_get_tid());
	ak_thread_exit();
	return NULL;
}

/* channel_id selects the driver buffer type: 0 AI, 1 loopback, 2 AO */
unsigned int AK_MPI_AI_SetDrvBufPeriods(unsigned int dev_id,
					unsigned int channel_id, int periods)
{
	unsigned char *device;
	unsigned int result = 0;

	if (dev_id > 2) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] s32AiDevId=%d is invalid!\n",
			 __func__, 0x10a7, dev_id);
		return ERROR_AI_DEV_ID_NOT_SUPPORT;
	}
	if (channel_id > 2) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] enDrvBufType is invalid!\n",
			 __func__, 0x10a9);
		return 0x101;
	}
	if ((unsigned int)periods - 8 > 0x48) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] periods should be [%d,%d]\n",
			 __func__, 0x10ad, 8, 0x50);
		return 0x101;
	}

	/* stAiDevCtrl + 4 holds a pointer to tAiMux */
	ak_thread_rwlock_rdlock(*(ak_rwlock_t **)(stAiDevCtrl.bytes + 4));
	device = *(unsigned char **)(stAiDevCtrl.bytes + (dev_id + 2) * 4);

	if (device != NULL && *(int *)(device + 0x84) != 0) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] dev has been running, can't set drvbuf!\n",
			 __func__, 0x10b5);
		result = ERROR_AI_DEV_ALREADY_OPEN;
	} else if (channel_id == 1) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_NORMAL,
			 "[%s:%d] set AUDIO_DRV_BUF_LOOPBACK\n",
			 __func__, 0x10c3);
		if (device != NULL)
			*(int *)(device + 0x14) = periods;
		else
			u32LoopbackPrdNum = periods;
	} else if (channel_id == 2) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] you should set AUDIO_DRV_BUF_AO in Ao module\n",
			 __func__, 0x10cb);
		result = 0x101;
	} else {
		ak_print(MODULE_ID_AI, LOG_LEVEL_NORMAL,
			 "[%s:%d] set AUDIO_DRV_BUF_AI\n", __func__, 0x10bb);
		if (device != NULL)
			*(int *)(device + 0x10) = periods;
		else
			u32AiPrdNum = periods;
	}

	ak_thread_rwlock_unlock(*(ak_rwlock_t **)(stAiDevCtrl.bytes + 4));
	return result;
}

/* channel_id selects the driver buffer type: 0 AI, 1 loopback, 2 AO */
int AK_MPI_AI_GetDrvBufPeriods(unsigned int dev_id, unsigned int channel_id,
			       int *periods)
{
	unsigned char *device;
	int value;
	int result = 0;

	if (dev_id > 2) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] s32AiDevId=%d is invalid!\n",
			 __func__, 0x10e3, dev_id);
		return ERROR_AI_DEV_ID_NOT_SUPPORT;
	}
	if (channel_id > 2) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] enDrvBufType is invalid!\n",
			 __func__, 0x10e5);
		/* stock returns the channel id error code for a bad type */
		return ERROR_AI_CHN_ID_NOT_SUPPORT;
	}
	if (periods == NULL) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] pu32Periods is NULL!\n", __func__, 0x10e9);
		return 0x100;
	}

	/* stAiDevCtrl + 4 holds a pointer to tAiMux */
	ak_thread_rwlock_rdlock(*(ak_rwlock_t **)(stAiDevCtrl.bytes + 4));
	device = *(unsigned char **)(stAiDevCtrl.bytes + (dev_id + 2) * 4);

	/* the getter also copies the global value into the device (stock) */
	if (channel_id == 1) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_NORMAL,
			 "[%s:%d] get AUDIO_DRV_BUF_LOOPBACK\n",
			 __func__, 0x10fe);
		value = u32LoopbackPrdNum;
		if (device != NULL && *(int *)(device + 0x14) != value)
			*(int *)(device + 0x14) = value;
		*periods = value;
	} else if (channel_id == 2) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] you should get AUDIO_DRV_BUF_AO in Ao module\n",
			 __func__, 0x110a);
		result = 0x101;
	} else {
		ak_print(MODULE_ID_AI, LOG_LEVEL_NORMAL,
			 "[%s:%d] get AUDIO_DRV_BUF_AI\n", __func__, 0x10f2);
		value = u32AiPrdNum;
		if (device != NULL && *(int *)(device + 0x10) != value)
			*(int *)(device + 0x10) = value;
		*periods = value;
	}

	/* applies to the AO error path too, on the caller's value (stock) */
	if (*periods == 0)
		*periods = 16;

	ak_thread_rwlock_unlock(*(ak_rwlock_t **)(stAiDevCtrl.bytes + 4));
	return result;
}

/* channel_id selects the thread type: 0 AI, 1 loopback, 2 AO */
unsigned int AK_MPI_AI_SetThreadPriority(unsigned int dev_id,
					 unsigned int channel_id, int priority)
{
	unsigned char *device;
	unsigned int result = 0;

	if (dev_id > 2) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] s32AiDevId=%d is invalid!\n",
			 __func__, 0x1126, dev_id);
		return ERROR_AI_DEV_ID_NOT_SUPPORT;
	}
	if (channel_id > 2) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] enThreadType should be [%d,%d]\n",
			 __func__, 0x1128, 0, 2);
		return 0x101;
	}
	if (priority < -1) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] priority should not be less than 0,but can be -1\n",
			 __func__, 0x112d);
		return 0x101;
	}
	if (priority > 99) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] s32Priority = %d, priority should not be more than %d\n",
			 __func__, 0x1131, priority, 99);
		return 0x101;
	}
	if (priority == 0) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] priority should not be 0\n",
			 __func__, 0x1134);
		return 0x101;
	}

	/* stAiDevCtrl + 4 holds a pointer to tAiMux */
	ak_thread_rwlock_rdlock(*(ak_rwlock_t **)(stAiDevCtrl.bytes + 4));
	device = *(unsigned char **)(stAiDevCtrl.bytes + (dev_id + 2) * 4);

	if (device != NULL && *(int *)(device + 0x84) != 0) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] must be call Set ThreadPriority before EnableChn\n",
			 __func__, 0x113c);
		result = ERROR_AI_CHN_HAS_BEEN_ENABLED;
	} else if (channel_id == 1) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_NORMAL,
			 "[%s:%d] set AUDIO_THREAD_LOOPBACK\n",
			 __func__, 0x114a);
		if (device != NULL)
			*(int *)(device + 0x18) = priority;
		else
			s32LoopbackPriority = priority;
	} else if (channel_id == 2) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] should be set AUDIO_THREAD_AO in AO \n",
			 __func__, 0x1152);
		result = 0x101;
	} else {
		ak_print(MODULE_ID_AI, LOG_LEVEL_NORMAL,
			 "[%s:%d] set AUDIO_THREAD_AI\n", __func__, 0x1142);
		if (device != NULL)
			*(int *)(device + 0x1c) = priority;
		else
			s32AiPriority = priority;
	}

	ak_thread_rwlock_unlock(*(ak_rwlock_t **)(stAiDevCtrl.bytes + 4));
	return result;
}

/* channel_id selects the thread type: 0 AI, 1 loopback, 2 AO */
int AK_MPI_AI_GetThreadPriority(unsigned int dev_id, unsigned int channel_id,
				int *priority)
{
	unsigned char *device;
	int value;
	int result = 0;

	if (dev_id > 2) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] s32AiDevId=%d is invalid!\n",
			 __func__, 0x1169, dev_id);
		return ERROR_AI_DEV_ID_NOT_SUPPORT;
	}
	if (channel_id > 2) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] enThreadType should be [%d,%d]\n",
			 __func__, 0x116b, 0, 2);
		return 0x101;
	}
	if (priority == NULL) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] ps32Priority is NULL!\n", __func__, 0x116f);
		return 0x101;
	}

	/* stAiDevCtrl + 4 holds a pointer to tAiMux */
	ak_thread_rwlock_rdlock(*(ak_rwlock_t **)(stAiDevCtrl.bytes + 4));
	device = *(unsigned char **)(stAiDevCtrl.bytes + (dev_id + 2) * 4);

	/* the getter also copies the global value into the device (stock) */
	if (channel_id == 1) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_NORMAL,
			 "[%s:%d] get AUDIO_THREAD_LOOPBACK\n",
			 __func__, 0x1184);
		value = s32LoopbackPriority;
		if (device != NULL && *(int *)(device + 0x18) != value)
			*(int *)(device + 0x18) = value;
		*priority = value;
	} else if (channel_id == 2) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] should be get AUDIO_THREAD_AO in AO \n",
			 __func__, 0x118f);
		result = 0x101;
	} else {
		ak_print(MODULE_ID_AI, LOG_LEVEL_NORMAL,
			 "[%s:%d] get AUDIO_THREAD_AI\n", __func__, 0x1179);
		value = s32AiPriority;
		if (device != NULL && *(int *)(device + 0x1c) != value)
			*(int *)(device + 0x1c) = value;
		*priority = value;
	}

	ak_thread_rwlock_unlock(*(ak_rwlock_t **)(stAiDevCtrl.bytes + 4));
	return result;
}

int ak_ai_set_driver_buf_periods(int periods)
{
	return AK_MPI_AI_SetDrvBufPeriods(0, 0, periods);
}

int ak_ai_get_driver_buf_periods(int *periods)
{
	return AK_MPI_AI_GetDrvBufPeriods(0, 0, periods);
}

int ak_ai_set_thread_priority(int priority)
{
	return AK_MPI_AI_SetThreadPriority(0, 0, priority);
}

int ak_ai_get_thread_priority(int *priority)
{
	return AK_MPI_AI_GetThreadPriority(0, 0, priority);
}

int ak_ai_set_aec_driver_buf_periods(int periods)
{
	return AK_MPI_AI_SetDrvBufPeriods(0, 1, periods);
}

int ak_ai_get_aec_driver_buf_periods(int *periods)
{
	return AK_MPI_AI_GetDrvBufPeriods(0, 1, periods);
}

int ak_ai_set_aec_thread_priority(int priority)
{
	return AK_MPI_AI_SetThreadPriority(0, 1, priority);
}

int ak_ai_get_aec_thread_priority(int *priority)
{
	return AK_MPI_AI_GetThreadPriority(0, 1, priority);
}

int ak_ai_set_lib_print_level(int ai_handle_id, int print_level)
{
	if ((unsigned int)ai_handle_id < 9)
		return VqeSetLibPrintLevel(print_level);

	ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
		 "[%s:%d] s32AiChnId=%d is invalid!\n",
		 "ak_ai_set_lib_print_level", 0x11df, ai_handle_id);
	return 0x05000004;
}

int ak_ai_save_file(int ai_handle_id,
		    struct ak_audio_save_file_info *save_file_info)
{
	unsigned char *device;
	char *channel;
	unsigned int bytes_per_ms;
	unsigned int size;
	int result;

	if ((unsigned int)ai_handle_id > 8) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] s32AiChnId=%d is invalid!\n",
			 __func__, 0x11f3, ai_handle_id);
		return ERROR_AI_CHN_ID_NOT_SUPPORT;
	}
	result = AiCheckSaveFileParam(save_file_info);
	if (result != 0) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] AiCheckSaveFileParam failed\n",
			 __func__, 0x11f6);
		return result;
	}

	/* stAiDevCtrl + 4 holds a pointer to tAiMux */
	ak_thread_rwlock_wrlock(*(ak_rwlock_t **)(stAiDevCtrl.bytes + 4));
	device = *(unsigned char **)(stAiDevCtrl.bytes + 8);
	if (device == NULL) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] dev not enable!\n", __func__, 0x11fa);
		result = ERROR_AI_DEV_INFO_NULL;
	} else if (*(void **)(device + ai_handle_id * 4 + 0x44) == NULL &&
		   (result = InitChBufByChId(device, 0, ai_handle_id)) != 0) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] ERROR: InitChBufByChId failed\n",
			 __func__, 0x11fb);
	} else {
		channel = AiGetChnHandle(0, ai_handle_id);
		if (channel == NULL) {
			ak_print(MODULE_ID_AI, LOG_LEVEL_WARNING,
				 "[%s:%d] pstChn %d is NULL!\n",
				 __func__, 0x11fc, ai_handle_id);
			result = ERROR_AI_CHN_INFO_NULL;
		} else {
			/*
			 * Device pcm attributes: 0x24 sample rate, 0x28 sample
			 * bits, 0x2c channel count. The size is save_second
			 * worth of bytes divided by 1000, rounded up to even.
			 */
			bytes_per_ms = (unsigned int)save_file_info->save_second *
				       (*(unsigned int *)(device + 0x2c) *
					*(unsigned int *)(device + 0x24)) *
				       (*(unsigned int *)(device + 0x28) >> 3) /
				       1000;
			if (bytes_per_ms & 1)
				bytes_per_ms++;

			if (save_file_info->enable != 0) {
				result = AiOpenDbgFile(channel,
						       save_file_info->file_path,
						       save_file_info->file_name);
				if (result != 0) {
					ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
						 "[%s:%d] AiOpenDbgFile failed\n",
						 __func__, 0x1207);
				} else {
					size = bytes_per_ms * 1000;
					ak_print(MODULE_ID_AI, LOG_LEVEL_NOTICE,
						 "[%s:%d] AiOpenDbgFile success, stOutputSave_fp = %p\n",
						 __func__, 0x120c,
						 *(FILE **)(channel + 0x2c));
					/* input limit 0x24, output limit 0x30 */
					if (*(int *)(device + 8) != 1 &&
					    *(int *)(device + 0x2c) == 1) {
						*(unsigned int *)(channel + 0x30) = size;
						*(unsigned int *)(channel + 0x24) =
							size * *(int *)(device + 8);
					} else {
						*(unsigned int *)(channel + 0x24) = size;
						*(unsigned int *)(channel + 0x30) = size;
					}
				}
			}
		}
	}
	ak_thread_rwlock_unlock(*(ak_rwlock_t **)(stAiDevCtrl.bytes + 4));
	return result;
}

/*
 * Types: 0 NR, 1 AGC, 2 AEC, 3 EQ, 5 howling suppression. Types 4 (ASLC) and 6
 * pass the range check; on an enabled channel they only log a warning and
 * return 0.
 *
 * Uncertain: what the untouched fields of the 0x20-byte AEC block hold. It is
 * a libplat_vqe layout, not the SDK's struct ak_audio_aec_attr, so its fields
 * stay as offsets.
 */
int AK_MPI_AI_EnableVqe(int dev_id, int channel_id, int type)
{
	unsigned char *device;
	unsigned char *channel;
	int result;

	if ((unsigned int)dev_id > 2) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] s32AiDevId=%d is invalid!\n",
			 __func__, 0x1233, dev_id);
		return ERROR_AI_DEV_ID_NOT_SUPPORT;
	}
	/* 8 passes here and is rejected later by the callees */
	if ((unsigned int)channel_id > 8) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] s32AiChnId=%d is invalid!\n",
			 __func__, 0x1234, channel_id);
		return ERROR_AI_CHN_ID_NOT_SUPPORT;
	}
	if ((unsigned int)type > 6) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] enVqeType is out of range, enVqeType = %d\n",
			 __func__, 0x1236, type);
		return ERROR_TYPE_INVALID_ARG;
	}

	/* stAiDevCtrl + 4 holds a pointer to tAiMux */
	ak_thread_rwlock_rdlock(*(ak_rwlock_t **)(stAiDevCtrl.bytes + 4));
	device = *(unsigned char **)(stAiDevCtrl.bytes + (dev_id + 2) * 4);
	if (device == NULL) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] dev not enable!\n", __func__, 0x123b);
		result = ERROR_AI_DEV_INFO_NULL;
		goto unlock;
	}
	if (*(int *)(device + 0x2c) == 0) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] this API not support queue mode to enable vqe\n",
			 __func__, 0x123f);
		result = ERROR_TYPE_INVALID_ARG;
		goto unlock;
	}
	if (*(void **)(device + channel_id * 4 + 0x44) == NULL) {
		result = InitChBufByChId(device, dev_id, channel_id);
		if (result != 0) {
			ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
				 "[%s:%d] ERROR: InitChBufByChId failed\n",
				 __func__, 0x1243);
			goto unlock;
		}
	}
	channel = AiGetChnHandle(dev_id, channel_id);
	if (channel == NULL) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_WARNING,
			 "[%s:%d] pstChn %d is NULL!\n",
			 __func__, 0x1244, channel_id);
		result = ERROR_AI_CHN_INFO_NULL;
		goto unlock;
	}

	/* channel: +0x08 VQE id, +0x0c enabled, +0x18 saved VQE attributes */
	if (*(int *)(channel + 0xc) == 0) {
		result = EnableVqeBeforeEnableCh(channel_id,
						 (char **)(channel + 0x18),
						 type, 1);
		goto unlock;
	}

	/* Each case keeps the current attributes, or the defaults if unreadable. */
	switch (type) {
	case 0:
		result = AiSampleSoundModeCondition(*(int *)(device + 0x24), 0);
		if (result != 0) {
			ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
				 "[%s:%d] AiSampleSoundModeCondition failed\n",
				 __func__, 0x124d);
			goto unlock;
		}
		if (*(int *)(channel + 0xc) != 0) {
			struct ak_audio_nr_attr nr = { 0 };

			if (VqeGetAiNr(*(int *)(channel + 8), &nr) != 0) {
				nr.noise_suppress_db = DEF_AI_NOISE_SUP_DB;
				nr.crc = sizeof(nr);
			}
			nr.enable = 1;
			result = VqeSetAiNr(*(int *)(channel + 8), &nr);
			if (result != 0) {
				ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
					 "[%s:%d] VqeSetAiNr failed\n",
					 __func__, 0x1259);
				goto unlock;
			}
		}
		break;
	case 3:
	{
		struct ak_audio_eq_attr eq;

		memset(&eq, 0, sizeof(eq));
		if (VqeGetAiEq(*(int *)(channel + 8), &eq) != 0)
			memset(&eq, 0, sizeof(eq));
		eq.enable = 1;
		result = VqeSetAiEq(*(int *)(channel + 8), &eq);
		if (result != 0) {
			ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
				 "[%s:%d] VqeSetAiEq failed\n",
				 __func__, 0x1269);
			goto unlock;
		}
		break;
	}
	case 2:
		result = AiSampleSoundModeCondition(*(int *)(device + 0x24), 2);
		if (result != 0) {
			ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
				 "[%s:%d] AiSampleSoundModeCondition failed\n",
				 __func__, 0x1272);
			goto unlock;
		}
		if (*(int *)(channel + 0xc) != 0) {
			uint8_t aec[0x20] __attribute__((aligned(4)));

			memset(aec, 0, sizeof(aec));
			if (VqeGetAiAec(*(int *)(channel + 8), aec) != 0) {
				*(uint16_t *)(aec + 2) = DEF_AEC_IN_DIGI_GAIN;
				*(uint16_t *)(aec + 0) = DEF_AEC_OUT_DIGI_GAIN;
				*(uint16_t *)(aec + 4) = DEF_AEC_TAIL;
			}
			*(int *)(aec + 8) = 1;	/* enable */
			result = VqeSetAiAec(*(int *)(channel + 8), aec);
			if (result != 0) {
				ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
					 "[%s:%d] VqeSetAiAec failed\n",
					 __func__, 0x127e);
				goto unlock;
			}
		}
		break;
	case 1:
	{
		struct ak_audio_nr_attr nr = { 0 };

		result = AiSampleSoundModeCondition(*(int *)(device + 0x24), 1);
		if (result != 0) {
			ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
				 "[%s:%d] AiSampleSoundModeCondition failed\n",
				 __func__, 0x1287);
			goto unlock;
		}
		/* AGC requires NR to be running */
		if (VqeGetAiNr(*(int *)(channel + 8), &nr) != 0 ||
		    nr.enable == 0) {
			ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
				 "[%s:%d] nr no enable, can not enable agc!\n",
				 __func__, 0x128d);
			result = ERROR_AI_NR_NOT_OPEN;
			goto unlock;
		}
		if (*(int *)(channel + 0xc) != 0) {
			struct ak_audio_agc_attr agc = { 0 };

			if (VqeGetAiAgc(*(int *)(channel + 8), &agc) != 0) {
				agc.crc = sizeof(agc);
				agc.agc_level = DEF_AI_AGC_LEVEL;
				agc.agc_min_gain = DEF_AI_AGC_MIN_GAIN;
				agc.agc_max_gain = DEF_AI_AGC_MAX_GAIN;
				agc.near_sensitivity = DEF_AI_NEAR_SENSITIVE;
			}
			agc.enable = 1;
			result = VqeSetAiAgc(*(int *)(channel + 8), &agc);
			if (result != 0) {
				ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
					 "[%s:%d] VqeSetAiAgc failed\n",
					 __func__, 0x12a4);
				goto unlock;
			}
		}
		break;
	}
	case 5:
		result = AiSampleSoundModeCondition(*(int *)(device + 0x24), 5);
		if (result != 0) {
			ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
				 "[%s:%d] AiSampleSoundModeCondition failed\n",
				 __func__, 0x12ad);
			goto unlock;
		}
		if (*(int *)(channel + 0xc) != 0) {
			struct ak_audio_hs_attr hs = { 0 };

			if (VqeGetAiHs(*(int *)(channel + 8), &hs) != 0)
				hs.crc = sizeof(hs);
			hs.enable = 1;
			result = VqeSetAiHs(*(int *)(channel + 8), &hs);
			if (result != 0) {
				ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
					 "[%s:%d] VqeSetAiHs failed\n",
					 __func__, 0x12b9);
				goto unlock;
			}
		}
		/*
		 * Likely vendor bug, a missing break: after enabling howling
		 * suppression stock still logs the warning below. It returns 0
		 * either way.
		 */
		/* fall through */
	default:
		ak_print(MODULE_ID_AI, LOG_LEVEL_WARNING,
			 "[%s:%d]  now not support vqetype enable\n",
			 __func__, 0x12bf);
		break;
	}
	result = 0;

unlock:
	ak_thread_rwlock_unlock(*(ak_rwlock_t **)(stAiDevCtrl.bytes + 4));
	return result;
}

/*
 * Types: 0 NR, 1 AGC, 2 AEC, 3 EQ, 5 howling suppression. Types 4 (ASLC) and 6
 * pass the range check but cannot be disabled here.
 *
 * Uncertain: what the untouched fields of the 0x20-byte AEC block hold. It is
 * a libplat_vqe layout, not the SDK's struct ak_audio_aec_attr, so its fields
 * stay as offsets.
 */
int AK_MPI_AI_DisableVqe(int dev_id, int channel_id, int type)
{
	unsigned char *device;
	unsigned char *channel;
	int result;

	if ((unsigned int)dev_id > 2) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] s32AiDevId=%d is invalid!\n",
			 __func__, 0x12d4, dev_id);
		return ERROR_AI_DEV_ID_NOT_SUPPORT;
	}
	/* 8 passes here and is rejected later by the callees */
	if ((unsigned int)channel_id > 8) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] s32AiChnId=%d is invalid!\n",
			 __func__, 0x12d5, channel_id);
		return ERROR_AI_CHN_ID_NOT_SUPPORT;
	}
	if ((unsigned int)type > 6) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] enVqeType is out of range, enVqeType = %d\n",
			 __func__, 0x12d7, type);
		return ERROR_TYPE_INVALID_ARG;
	}

	/* stAiDevCtrl + 4 holds a pointer to tAiMux */
	ak_thread_rwlock_rdlock(*(ak_rwlock_t **)(stAiDevCtrl.bytes + 4));
	device = *(unsigned char **)(stAiDevCtrl.bytes + (dev_id + 2) * 4);
	if (device == NULL) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] dev not enable!\n", __func__, 0x12db);
		result = ERROR_AI_DEV_INFO_NULL;
		goto unlock;
	}
	if (*(int *)(device + 0x2c) == 0) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] this API not support queue mode to disable vqe\n",
			 __func__, 0x12df);
		result = ERROR_TYPE_INVALID_ARG;
		goto unlock;
	}
	if (*(void **)(device + channel_id * 4 + 0x44) == NULL) {
		result = InitChBufByChId(device, dev_id, channel_id);
		if (result != 0) {
			ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
				 "[%s:%d] ERROR: InitChBufByChId failed\n",
				 __func__, 0x12e3);
			goto unlock;
		}
	}
	channel = AiGetChnHandle(dev_id, channel_id);
	if (channel == NULL) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_WARNING,
			 "[%s:%d] pstChn %d is NULL!\n",
			 __func__, 0x12e4, channel_id);
		result = ERROR_AI_CHN_INFO_NULL;
		goto unlock;
	}

	/* channel: +0x08 VQE id, +0x0c enabled, +0x18 saved VQE attributes */
	if (*(int *)(channel + 0xc) == 0) {
		result = EnableVqeBeforeEnableCh(channel_id,
						 (char **)(channel + 0x18),
						 type, 0);
		goto unlock;
	}

	switch (type) {
	case 0:
		result = AiSampleSoundModeCondition(*(int *)(device + 0x24), 0);
		if (result != 0) {
			ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
				 "[%s:%d] AiSampleSoundModeCondition failed\n",
				 __func__, 0x12ee);
			goto unlock;
		}
		if (*(int *)(channel + 0xc) != 0) {
			struct ak_audio_nr_attr nr = { 0 };

			if (VqeGetAiNr(*(int *)(channel + 8), &nr) != 0) {
				nr.noise_suppress_db = -40;
				nr.crc = sizeof(nr);
			}
			nr.enable = 0;
			result = VqeSetAiNr(*(int *)(channel + 8), &nr);
			if (result != 0) {
				ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
					 "[%s:%d] VqeSetAiNr failed\n",
					 __func__, 0x12fa);
				goto unlock;
			}
		}
		break;
	case 3:
	{
		struct ak_audio_eq_attr eq;

		memset(&eq, 0, sizeof(eq));
		if (VqeGetAiEq(*(int *)(channel + 8), &eq) != 0)
			memset(&eq, 0, sizeof(eq));
		eq.enable = 0;
		result = VqeSetAiEq(*(int *)(channel + 8), &eq);
		if (result != 0) {
			ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
				 "[%s:%d] VqeSetAiEq failed\n",
				 __func__, 0x130a);
			goto unlock;
		}
		break;
	}
	case 2:
		result = AiSampleSoundModeCondition(*(int *)(device + 0x24), 2);
		if (result != 0) {
			ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
				 "[%s:%d] AiSampleSoundModeCondition failed\n",
				 __func__, 0x1313);
			goto unlock;
		}
		if (*(int *)(channel + 0xc) != 0) {
			uint8_t aec[0x20] __attribute__((aligned(4)));

			memset(aec, 0, sizeof(aec));
			if (VqeGetAiAec(*(int *)(channel + 8), aec) != 0) {
				*(uint16_t *)(aec + 2) = DEF_AEC_IN_DIGI_GAIN;
				*(uint16_t *)(aec + 0) = DEF_AEC_OUT_DIGI_GAIN;
				*(uint16_t *)(aec + 4) = DEF_AEC_TAIL;
			}
			*(int *)(aec + 8) = 0;	/* enable */
			result = VqeSetAiAec(*(int *)(channel + 8), aec);
			if (result != 0) {
				ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
					 "[%s:%d] VqeSetAiAec failed\n",
					 __func__, 0x131f);
				goto unlock;
			}
		}
		break;
	case 1:
	{
		struct ak_audio_nr_attr nr = { 0 };

		result = AiSampleSoundModeCondition(*(int *)(device + 0x24), 1);
		if (result != 0) {
			ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
				 "[%s:%d] AiSampleSoundModeCondition failed\n",
				 __func__, 0x1328);
			goto unlock;
		}
		/* stock refuses to disable AGC too when NR is off */
		if (VqeGetAiNr(*(int *)(channel + 8), &nr) != 0 ||
		    nr.enable == 0) {
			ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
				 "[%s:%d] nr no enable, can not enable agc!\n",
				 __func__, 0x132e);
			result = ERROR_AI_NR_NOT_OPEN;
			goto unlock;
		}
		if (*(int *)(channel + 0xc) != 0) {
			struct ak_audio_agc_attr agc = { 0 };

			/* AGC already off: the defaults are not loaded */
			if (VqeGetAiAgc(*(int *)(channel + 8), &agc) != 0 ||
			    agc.enable != 0) {
				agc.crc = sizeof(agc);
				agc.agc_level = 0x6000;
				agc.agc_min_gain = 0;
				agc.agc_max_gain = 4;
				agc.near_sensitivity = 40;
			}
			agc.enable = 0;
			result = VqeSetAiAgc(*(int *)(channel + 8), &agc);
			if (result != 0) {
				ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
					 "[%s:%d] VqeSetAiAgc failed\n",
					 __func__, 0x133b);
				goto unlock;
			}
		}
		break;
	}
	case 5:
		result = AiSampleSoundModeCondition(*(int *)(device + 0x24), 5);
		if (result != 0) {
			ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
				 "[%s:%d] AiSampleSoundModeCondition failed\n",
				 __func__, 0x1344);
			goto unlock;
		}
		if (*(int *)(channel + 0xc) != 0) {
			struct ak_audio_hs_attr hs = { 0 };

			if (VqeGetAiHs(*(int *)(channel + 8), &hs) != 0)
				hs.crc = sizeof(hs);
			hs.enable = 0;
			result = VqeSetAiHs(*(int *)(channel + 8), &hs);
			if (result != 0) {
				ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
					 "[%s:%d] VqeSetAiHs failed\n",
					 __func__, 0x1350);
				goto unlock;
			}
		}
		/*
		 * Likely vendor bug, a missing break: after disabling howling
		 * suppression stock still warns and returns 0x101.
		 */
		/* fall through */
	default:
		ak_print(MODULE_ID_AI, LOG_LEVEL_WARNING,
			 "[%s:%d]  not support vqetype enable\n",
			 __func__, 0x1356);
		result = ERROR_TYPE_INVALID_ARG;
		goto unlock;
	}
	result = 0;

unlock:
	ak_thread_rwlock_unlock(*(ak_rwlock_t **)(stAiDevCtrl.bytes + 4));
	return result;
}

/*
 * Types: 0 NR, 1 AGC, 2 AEC, 3 EQ, 4 ASLC, 5 howling suppression. Type 6 passes
 * the range check but is not supported. attr is the structure for that type.
 *
 * Before the channel is enabled the attributes are saved in a 0xf0-byte block:
 * +0x00 AEC, +0x20 AGC, +0x34 ASLC, +0x40 EQ, +0xc8 HS, +0xe4 NR. That part is
 * the inlined LoadVqeAttrBeforeEnableCh() and its AiCheck*Param() helpers,
 * whose names survive in the log strings. Attributes are checked after they are
 * saved, so rejected values stay in the block.
 *
 * Uncertain: the AEC block is a libplat_vqe layout, not the SDK's struct
 * ak_audio_aec_attr, so its fields stay as offsets, named by the log strings.
 */
int AK_MPI_AI_SetVqeAttr(int dev_id, int channel_id, int type, void *attr)
{
	unsigned char *device;
	unsigned char *channel;
	unsigned char *saved;
	int result;

	if ((unsigned int)dev_id > 2) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] s32AiDevId=%d is invalid!\n",
			 __func__, 0x1372, dev_id);
		return ERROR_AI_DEV_ID_NOT_SUPPORT;
	}
	/* 8 passes here and is rejected later by the callees */
	if ((unsigned int)channel_id > 8) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] s32AiChnId=%d is invalid!\n",
			 __func__, 0x1373, channel_id);
		return ERROR_AI_CHN_ID_NOT_SUPPORT;
	}
	if (attr == NULL) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] pstVqeAttr is NULL!\n", __func__, 0x1374);
		return ERROR_TYPE_POINTER_NULL;
	}
	if ((unsigned int)type > 6) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] enVqeType is %d out of range \n",
			 __func__, 0x1376, type);
		return ERROR_TYPE_INVALID_ARG;
	}

	/* stAiDevCtrl + 4 holds a pointer to tAiMux */
	ak_thread_rwlock_rdlock(*(ak_rwlock_t **)(stAiDevCtrl.bytes + 4));
	device = *(unsigned char **)(stAiDevCtrl.bytes + (dev_id + 2) * 4);
	if (device == NULL) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] dev not enable!\n", __func__, 0x137a);
		result = ERROR_AI_DEV_INFO_NULL;
		goto unlock;
	}
	if (*(int *)(device + 0x2c) == 0) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] this API not support queue mode to set\n",
			 __func__, 0x137e);
		result = ERROR_TYPE_INVALID_ARG;
		goto unlock;
	}
	if (*(void **)(device + channel_id * 4 + 0x44) == NULL) {
		result = InitChBufByChId(device, dev_id, channel_id);
		if (result != 0) {
			ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
				 "[%s:%d] ERROR: InitChBufByChId failed\n",
				 __func__, 0x1382);
			goto unlock;
		}
	}
	channel = AiGetChnHandle(dev_id, channel_id);
	if (channel == NULL) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_WARNING,
			 "[%s:%d] pstChn %d is NULL!\n",
			 __func__, 0x1383, channel_id);
		result = ERROR_AI_CHN_INFO_NULL;
		goto unlock;
	}

	/* channel: +0x08 VQE id, +0x0c enabled, +0x18 saved VQE attributes */
	if (*(int *)(channel + 0xc) != 0) {
		switch (type) {
		case 0:
			result = AiSampleSoundModeCondition(
					*(int *)(device + 0x24), 0);
			if (result != 0)
				goto unlock;
			if (VqeSetAiNr(*(int *)(channel + 8), attr) != 0) {
				ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
					 "[%s:%d] VqeSetAiNr failed\n",
					 __func__, 0x1390);
				result = ERROR_AI_VQE_ERROR;
				goto unlock;
			}
			break;
		case 3:
			if (VqeSetAiEq(*(int *)(channel + 8), attr) != 0) {
				ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
					 "[%s:%d] VqeSetAiEq failed\n",
					 __func__, 0x1397);
				result = ERROR_AI_VQE_ERROR;
				goto unlock;
			}
			break;
		case 4:
			if (VqeSetAiAslc(*(int *)(channel + 8), attr,
					 AiDGainAdjust) != 0) {
				ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
					 "[%s:%d] VqeSetAiAslc failed\n",
					 __func__, 0x139f);
				result = ERROR_AI_VQE_ERROR;
				goto unlock;
			}
			break;
		case 1:
			result = AiSampleSoundModeCondition(
					*(int *)(device + 0x24), 1);
			if (result != 0)
				goto unlock;
			if (VqeSetAiAgc(*(int *)(channel + 8), attr) != 0) {
				ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
					 "[%s:%d] VqeSetAiAgc failed\n",
					 __func__, 0x13aa);
				result = ERROR_AI_VQE_ERROR;
				goto unlock;
			}
			break;
		case 2:
			result = AiSampleSoundModeCondition(
					*(int *)(device + 0x24), 2);
			if (result != 0)
				goto unlock;
			if (VqeSetAiAec(*(int *)(channel + 8), attr) != 0) {
				ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
					 "[%s:%d] VqeSetAiAec failed\n",
					 __func__, 0x13b5);
				result = ERROR_AI_VQE_ERROR;
				goto unlock;
			}
			break;
		case 5:
			if (VqeSetAiHs(*(int *)(channel + 8), attr) != 0) {
				ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
					 "[%s:%d] VqeSetAiHs failed\n",
					 __func__, 0x13bd);
				result = ERROR_AI_VQE_ERROR;
				goto unlock;
			}
			break;
		default:
			/* stock only warns here and returns 0 */
			ak_print(MODULE_ID_AI, LOG_LEVEL_WARNING,
				 "[%s:%d] now not support type\n",
				 __func__, 0x13c3);
			break;
		}
		result = 0;
		goto unlock;
	}

	/* inlined LoadVqeAttrBeforeEnableCh() */
	if (*(unsigned char **)(channel + 0x18) == NULL) {
		saved = ak_mem_alloc_(MODULE_ID_AI, 0xf0,
				      "LoadVqeAttrBeforeEnableCh",
				      (long)ak_get_os_timestamp());
		*(unsigned char **)(channel + 0x18) = saved;
		if (saved == NULL) {
			ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
				 "[%s:%d] ERROR: CH%d Malloc pstChn->pstAiVqeAttr failed!\n",
				 "LoadVqeAttrBeforeEnableCh", 0xa4c,
				 channel_id);
			result = ERROR_TYPE_MALLOC_FAILED;
			goto unlock;
		}
		memset(saved, 0, 0xf0);
	}
	saved = *(unsigned char **)(channel + 0x18);

	switch (type) {
	case 0:
	{
		struct ak_audio_nr_attr *nr =
			(struct ak_audio_nr_attr *)(saved + 0xe4);

		result = AiSampleSoundModeCondition(*(int *)(device + 0x24), 0);
		if (result != 0)
			goto unlock;
		memcpy(nr, attr, sizeof(*nr));
		nr->crc = sizeof(*nr);

		/* inlined AiCheckNrParam() */
		if ((unsigned int)nr->enable > 1) {
			ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
				 "[%s:%d] enable = %d, it must be 0 or 1\n",
				 "AiCheckNrParam", 0x284, nr->enable);
			goto invalid;
		}
		if (nr->enable != 0 &&
		    (uint16_t)(nr->noise_suppress_db + 60) > 59) {
			ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
				 "[%s:%d] noise_suppress_db = %d, it must in [-60,0)\n",
				 "AiCheckNrParam", 0x28d,
				 nr->noise_suppress_db);
			goto invalid;
		}
		break;
	}
	case 1:
	{
		struct ak_audio_agc_attr *agc =
			(struct ak_audio_agc_attr *)(saved + 0x20);

		result = AiSampleSoundModeCondition(*(int *)(device + 0x24), 1);
		if (result != 0)
			goto unlock;
		memcpy(agc, attr, sizeof(*agc));
		agc->crc = sizeof(*agc);

		/* inlined AiCheckAgcParam() */
		if ((unsigned int)agc->enable > 1) {
			ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
				 "[%s:%d] enable = %d,it must be 0 or 1\n",
				 /* stock passes no value for the last %d */
				 "AiCheckAgcParam", 0x29d);
			goto invalid;
		}
		if (agc->enable == 0)
			break;
		if (agc->agc_level - 1 > 32766) {
			ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
				 "[%s:%d] agc_level must in 1~32767\n",
				 "AiCheckAgcParam", 0x2a6);
			goto invalid;
		}
		if ((uint16_t)(agc->agc_max_gain - 2) > 6) {
			ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
				 "[%s:%d] agc_max_gain must in 2~8\n",
				 "AiCheckAgcParam", 0x2ab);
			goto invalid;
		}
		if ((uint16_t)agc->agc_min_gain > 1024) {
			ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
				 "[%s:%d] agc_min_gain must in 0~1024\n",
				 "AiCheckAgcParam", 0x2b0);
			goto invalid;
		}
		/* 0 is accepted despite the message */
		if ((uint16_t)agc->near_sensitivity > 100) {
			ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
				 "[%s:%d] near_sensitivity must in 1~100\n",
				 "AiCheckAgcParam", 0x2b8);
			goto invalid;
		}
		break;
	}
	case 2:
		result = AiSampleSoundModeCondition(*(int *)(device + 0x24), 2);
		if (result != 0)
			goto unlock;
		memcpy(saved, attr, 0x20);
		*(uint32_t *)(saved + 0x10) = 0x20;	/* crc */

		/* inlined AiCheckAecParam() */
		if (*(uint32_t *)(saved + 0x18) > 1) {
			ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
				 "[%s:%d] s32AoDevId = %d, it is invalid!\n",
				 "AiCheckAecParam", 0x2c8,
				 *(int *)(saved + 0x18));
			goto invalid;
		}
		if (*(uint32_t *)(saved + 0x1c) > 6) {
			ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
				 "[%s:%d] s32AoChnId = %d is invalid!\n",
				 "AiCheckAecParam", 0x2cc,
				 *(int *)(saved + 0x1c));
			goto invalid;
		}
		if (*(uint32_t *)(saved + 8) > 1) {
			ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
				 "[%s:%d] aec_enable = %d,it must be 0 or 1\n",
				 "AiCheckAecParam", 0x2d2,
				 *(int *)(saved + 8));
			goto invalid;
		}
		if (*(uint32_t *)(saved + 8) == 0)
			break;
		if (*(uint16_t *)(saved + 2) > 1024) {
			ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
				 "[%s:%d] audio_in_digi_gain must in 0~1024\n",
				 "AiCheckAecParam", 0x2db);
			goto invalid;
		}
		if (*(uint16_t *)(saved + 0) > 1024) {
			ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
				 "[%s:%d] audio_out_digi_gain must in 0~1024\n",
				 "AiCheckAecParam", 0x2e0);
			goto invalid;
		}
		if (*(uint32_t *)(saved + 0xc) > 32768) {
			ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
				 "[%s:%d] audio_farBreakdownThresh must in 0 ~ 32768,if not use default 0 \n ",
				 "AiCheckAecParam", 0x2e7);
			goto invalid;
		}
		break;
	case 3:
	{
		struct ak_audio_eq_attr *eq =
			(struct ak_audio_eq_attr *)(saved + 0x40);
		int i;

		memcpy(eq, attr, sizeof(*eq));

		/*
		 * Inlined AiCheckEqParam(). Stock tests the computed address,
		 * so this never triggers; integer arithmetic keeps the test.
		 */
		if ((uintptr_t)saved + 0x40 == 0) {
			ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
				 "[%s:%d] pstEqAttr is NULL\n",
				 "AiCheckEqParam", 0x2f2);
			goto invalid;
		}
		if (eq->enable > 1) {
			ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
				 "[%s:%d] eq_enable must be 0 or 1\n",
				 "AiCheckEqParam", 0x2f7);
			goto invalid;
		}
		if (eq->enable == 0)
			break;
		if (eq->bands > 10) {
			ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
				 "[%s:%d] bands must in 0~10, bands =%lu, error\n",
				 "AiCheckEqParam", 0x301, eq->bands);
			goto invalid;
		}
		printf("EQpregain is: %d pstEqAttr->pre_gain", eq->pre_gain);
		if ((uint16_t)(eq->pre_gain + 12288) > 24576) {
			ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
				 "[%s:%d] pre_gain must in -12288~12288, pre_gain =%d, error\n",
				 "AiCheckEqParam", 0x309, eq->pre_gain);
			goto invalid;
		}
		/* all 10 bands are checked, whatever eq->bands says */
		for (i = 0; i < 10; i++) {
			if (eq->band_enable[i] > 1) {
				ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
					 "[%s:%d] band_enable must be 0 or 1, now band_enable[%d]=%d\n",
					 "AiCheckEqParam", 0x313, i,
					 eq->band_enable[i]);
				goto invalid;
			}
			if (eq->band_enable[i] == 0)
				continue;
			if (eq->bandfreqs[i] - 20 > 26646) {
				ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
					 "[%s:%d] bandfreqs must in 20~26666\n",
					 "AiCheckEqParam", 0x31b);
				goto invalid;
			}
			/* only TYPE_HPF and TYPE_LPF may have no gain */
			if (eq->bandgains[i] == 0 &&
			    (uint16_t)(eq->band_types[i] - TYPE_HPF) > 1) {
				ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
					 "[%s:%d] bandgains must not be 0\n",
					 "AiCheckEqParam", 0x321);
				goto invalid;
			}
			if ((uint16_t)(eq->band_types[i] - TYPE_HPF) > 4) {
				ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
					 "[%s:%d] band_types must in 1~5\n",
					 "AiCheckEqParam", 0x330);
				goto invalid;
			}
		}
		break;
	}
	case 4:
	{
		struct ak_audio_aslc_attr *aslc =
			(struct ak_audio_aslc_attr *)(saved + 0x34);

		memcpy(aslc, attr, sizeof(*aslc));
		aslc->crc = sizeof(*aslc);

		/* inlined AiCheckAslcParam() */
		if ((unsigned long)aslc->aslc_db + 90 > 110) {
			ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
				 "[%s:%d] aslc_db =%ld, aslc_db must be -90~20\n",
				 "AiCheckAslcParam", 0x341, aslc->aslc_db);
			goto invalid;
		}
		if ((unsigned long)aslc->limit > 32768) {
			ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
				 "[%s:%d] limit =%ld, limit must be 0~32768\n",
				 "AiCheckAslcParam", 0x346, aslc->limit);
			goto invalid;
		}
		break;
	}
	case 5:
	{
		struct ak_audio_hs_attr *hs =
			(struct ak_audio_hs_attr *)(saved + 0xc8);

		memcpy(hs, attr, sizeof(*hs));
		hs->crc = sizeof(*hs);
		break;
	}
	default:
		ak_print(MODULE_ID_AI, LOG_LEVEL_WARNING,
			 "[%s:%d] now not support type\n",
			 "LoadVqeAttrBeforeEnableCh", 0xa92);
		goto invalid;
	}
	result = 0;
	goto unlock;

invalid:
	result = ERROR_TYPE_INVALID_ARG;
unlock:
	ak_thread_rwlock_unlock(*(ak_rwlock_t **)(stAiDevCtrl.bytes + 4));
	return result;
}

/*
 * Types: 0 NR, 1 AGC, 2 AEC, 3 EQ, 4 ASLC, 5 howling suppression. Type 6 passes
 * the range check but is not supported. attr is the structure for that type;
 * the ak_ai_get_*_attr() wrappers pass 0x88 bytes, the size of the largest (EQ).
 *
 * Uncertain: the AEC block is a libplat_vqe layout, not the SDK's struct
 * ak_audio_aec_attr, so its fields stay as offsets.
 */
int AK_MPI_AI_GetVqeAttr(int dev_id, int channel_id, int type, void *attr)
{
	unsigned char *device;
	unsigned char *channel;
	unsigned char *saved;
	int result;

	if ((unsigned int)dev_id > 2) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] s32AiDevId=%d is invalid!\n",
			 __func__, 0x13dc, dev_id);
		return ERROR_AI_DEV_ID_NOT_SUPPORT;
	}
	/* 8 passes here and is rejected later by the callees */
	if ((unsigned int)channel_id > 8) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] s32AiChnId=%d is invalid!\n",
			 __func__, 0x13dd, channel_id);
		return ERROR_AI_CHN_ID_NOT_SUPPORT;
	}
	if (attr == NULL) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] pstVqeAttr is NULL!\n", __func__, 0x13de);
		return ERROR_TYPE_POINTER_NULL;
	}
	if ((unsigned int)type > 6) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] enVqeType is %d , out of range\n",
			 __func__, 0x13e0, type);
		return ERROR_TYPE_INVALID_ARG;
	}

	/* stAiDevCtrl + 4 holds a pointer to tAiMux */
	ak_thread_rwlock_rdlock(*(ak_rwlock_t **)(stAiDevCtrl.bytes + 4));
	device = *(unsigned char **)(stAiDevCtrl.bytes + (dev_id + 2) * 4);
	if (device == NULL) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] dev not enable!\n", __func__, 0x13e4);
		result = ERROR_AI_DEV_INFO_NULL;
		goto unlock;
	}
	if (*(int *)(device + 0x2c) == 0) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] this API not support queue mode to get\n",
			 __func__, 0x13e8);
		result = ERROR_TYPE_INVALID_ARG;
		goto unlock;
	}
	if (*(void **)(device + channel_id * 4 + 0x44) == NULL) {
		result = InitChBufByChId(device, dev_id, channel_id);
		if (result != 0) {
			ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
				 "[%s:%d] ERROR: InitChBufByChId failed\n",
				 __func__, 0x13ec);
			goto unlock;
		}
	}
	channel = AiGetChnHandle(dev_id, channel_id);
	if (channel == NULL) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_WARNING,
			 "[%s:%d] pstChn %d is NULL!\n",
			 __func__, 0x13ed, channel_id);
		result = ERROR_AI_CHN_INFO_NULL;
		goto unlock;
	}

	/* channel: +0x08 VQE id, +0x0c enabled, +0x18 saved VQE attributes */
	if (*(int *)(channel + 0xc) == 0) {
		/*
		 * Inlined GetVqeAttrBeforeEnableCh(): return the attributes
		 * saved for the channel, or the defaults if none were saved.
		 */
		switch (type) {
		case 0:
		{
			struct ak_audio_nr_attr *nr = attr;

			result = AiSampleSoundModeCondition(
					*(int *)(device + 0x24), 0);
			if (result != 0)
				goto unlock;
			saved = *(unsigned char **)(channel + 0x18);
			if (saved != NULL) {
				memcpy(nr, saved + 0xe4, sizeof(*nr));
				if (nr->crc != sizeof(*nr))
					nr->crc = sizeof(*nr);
			} else {
				nr->enable = 0;
				nr->noise_suppress_db = -40;
				nr->crc = sizeof(*nr);
			}
			break;
		}
		case 1:
		{
			struct ak_audio_agc_attr *agc = attr;

			result = AiSampleSoundModeCondition(
					*(int *)(device + 0x24), 1);
			if (result != 0)
				goto unlock;
			saved = *(unsigned char **)(channel + 0x18);
			if (saved != NULL) {
				memcpy(agc, saved + 0x20, sizeof(*agc));
			} else {
				agc->enable = 0;
				agc->agc_min_gain = 0;
				agc->crc = sizeof(*agc);
				agc->agc_level = 0x6000;
				agc->agc_max_gain = 4;
				agc->near_sensitivity = 40;
			}
			break;
		}
		case 2:
		{
			uint8_t *aec = attr;

			result = AiSampleSoundModeCondition(
					*(int *)(device + 0x24), 2);
			if (result != 0)
				goto unlock;
			saved = *(unsigned char **)(channel + 0x18);
			if (saved != NULL) {
				/* copies 0x18 bytes of the 0x20-byte block */
				memcpy(aec, saved, 0x18);
			} else {
				*(int *)(aec + 8) = 0;	/* enable */
				*(uint16_t *)(aec + 2) = DEF_AEC_IN_DIGI_GAIN;
				*(uint16_t *)(aec + 0) = DEF_AEC_OUT_DIGI_GAIN;
				*(uint16_t *)(aec + 4) = DEF_AEC_TAIL;
			}
			break;
		}
		case 3:
			saved = *(unsigned char **)(channel + 0x18);
			if (saved != NULL)
				memcpy(attr, saved + 0x40,
				       sizeof(struct ak_audio_eq_attr));
			else
				memset(attr, 0,
				       sizeof(struct ak_audio_eq_attr));
			break;
		case 4:
		{
			struct ak_audio_aslc_attr *aslc = attr;

			saved = *(unsigned char **)(channel + 0x18);
			if (saved != NULL) {
				memcpy(aslc, saved + 0x34, sizeof(*aslc));
			} else {
				aslc->aslc_db = 0;
				aslc->limit = 0x8000;
				aslc->crc = sizeof(*aslc);
			}
			break;
		}
		case 5:
		{
			struct ak_audio_hs_attr *hs = attr;

			/* only crc and enable get defaults */
			saved = *(unsigned char **)(channel + 0x18);
			if (saved != NULL) {
				memcpy(hs, saved + 0xc8, sizeof(*hs));
			} else {
				hs->enable = 0;
				hs->crc = sizeof(*hs);
			}
			break;
		}
		default:
			ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
				 "[%s:%d] now not support type\n",
				 "GetVqeAttrBeforeEnableCh", 0xa32);
			result = ERROR_TYPE_INVALID_ARG;
			goto unlock;
		}
		result = 0;
		goto unlock;
	}

	switch (type) {
	case 0:
		result = AiSampleSoundModeCondition(*(int *)(device + 0x24), 0);
		if (result != 0)
			goto unlock;
		if (VqeGetAiNr(*(int *)(channel + 8), attr) != 0) {
			ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
				 "[%s:%d] VqeGetAiNr failed\n",
				 __func__, 0x13fb);
			result = ERROR_AI_VQE_ERROR;
			goto unlock;
		}
		break;
	case 3:
		if (VqeGetAiEq(*(int *)(channel + 8), attr) != 0) {
			ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
				 "[%s:%d] VqeGetAiEq failed\n",
				 __func__, 0x1403);
			result = ERROR_AI_VQE_ERROR;
			goto unlock;
		}
		break;
	case 4:
		if (VqeGetAiAslc(*(int *)(channel + 8), attr) != 0) {
			ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
				 "[%s:%d] VqeGetAiAslc failed\n",
				 __func__, 0x140b);
			result = ERROR_AI_VQE_ERROR;
			goto unlock;
		}
		break;
	case 1:
		result = AiSampleSoundModeCondition(*(int *)(device + 0x24), 1);
		if (result != 0)
			goto unlock;
		if (VqeGetAiAgc(*(int *)(channel + 8), attr) != 0) {
			ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
				 "[%s:%d] VqeGetAiAgc failed\n",
				 __func__, 0x1417);
			result = ERROR_AI_VQE_ERROR;
			goto unlock;
		}
		break;
	case 2:
		result = AiSampleSoundModeCondition(*(int *)(device + 0x24), 2);
		if (result != 0)
			goto unlock;
		if (VqeGetAiAec(*(int *)(channel + 8), attr) != 0) {
			ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
				 "[%s:%d] VqeGetAiAec failed\n",
				 __func__, 0x1423);
			result = ERROR_AI_VQE_ERROR;
			goto unlock;
		}
		break;
	case 5:
		if (VqeGetAiHs(*(int *)(channel + 8), attr) != 0) {
			ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
				 "[%s:%d] VqeGetAiHs failed\n",
				 __func__, 0x142b);
			result = ERROR_AI_VQE_ERROR;
			goto unlock;
		}
		break;
	default:
		ak_print(MODULE_ID_AI, LOG_LEVEL_WARNING,
			 "[%s:%d] now not support type\n", __func__, 0x1432);
		result = ERROR_TYPE_INVALID_ARG;
		goto unlock;
	}
	result = 0;

unlock:
	ak_thread_rwlock_unlock(*(ak_rwlock_t **)(stAiDevCtrl.bytes + 4));
	return result;
}

int ak_ai_enable_nr(int ai_handle_id, int nr_enable)
{
	if (nr_enable == 1)
		return AK_MPI_AI_EnableVqe(0, ai_handle_id, 0);
	if (nr_enable == 0)
		return AK_MPI_AI_DisableVqe(0, ai_handle_id, 0);

	ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
		 "[%s:%d] Invalid Enable Value! Enable Value must be 0 or 1\n",
		 __func__, 0x1446);
	return 0x101;
}

int ak_ai_enable_agc(int ai_handle_id, int agc_enable)
{
	if (agc_enable == 1)
		return AK_MPI_AI_EnableVqe(0, ai_handle_id, 1);
	if (agc_enable == 0)
		return AK_MPI_AI_DisableVqe(0, ai_handle_id, 1);

	ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
		 "[%s:%d] Invalid Enable Value! Enable Value must be 0 or 1\n",
		 __func__, 0x1457);
	return 0x101;
}

int ak_ai_enable_aec(int ai_handle_id, int aec_enable)
{
	if (aec_enable == 1)
		return AK_MPI_AI_EnableVqe(0, ai_handle_id, 2);
	if (aec_enable == 0)
		return AK_MPI_AI_DisableVqe(0, ai_handle_id, 2);

	ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
		 "[%s:%d] Invalid Enable Value! Enable Value must be 0 or 1\n",
		 __func__, 0x1468);
	return 0x101;
}

int ak_ai_enable_eq(int ai_handle_id, int enable)
{
	if (enable == 1)
		return AK_MPI_AI_EnableVqe(0, ai_handle_id, 3);
	if (enable == 0)
		return AK_MPI_AI_DisableVqe(0, ai_handle_id, 3);

	ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
		 "[%s:%d] Invalid Enable Value! Enable Value must be 0 or 1\n",
		 __func__, 0x1479);
	return 0x101;
}

int ak_ai_enable_hs(int ai_handle_id, int hs_enable)
{
	if (hs_enable == 1)
		return AK_MPI_AI_EnableVqe(0, ai_handle_id, 5);
	if (hs_enable == 0)
		return AK_MPI_AI_DisableVqe(0, ai_handle_id, 5);

	ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
		 "[%s:%d] Invalid Enable Value! Enable Value must be 0 or 1\n",
		 __func__, 0x148a);
	return 0x101;
}

int ak_ai_set_nr_attr(int ai_handle_id, struct ak_audio_nr_attr *nr_attr)
{
	char attr[0x88];

	memset(attr, 0, sizeof(attr));
	if (nr_attr == NULL) {
		ak_print(5, 1, "[%s:%d] nr_attr is NULL\n",
			 "ak_ai_set_nr_attr", 0x1496);
		return 0x101;
	}
	memcpy(attr, nr_attr, 0x0c);
	return AK_MPI_AI_SetVqeAttr(0, ai_handle_id, 0, attr);
}

int ak_ai_get_nr_attr(int ai_handle_id, struct ak_audio_nr_attr *nr_attr)
{
	char attr[0x88];
	int result;

	memset(attr, 0, sizeof(attr));
	if (nr_attr == NULL) {
		ak_print(5, 1, "[%s:%d] nr_attr is NULL\n",
			 "ak_ai_get_nr_attr", 0x14a4);
		return 0x101;
	}
	result = AK_MPI_AI_GetVqeAttr(0, ai_handle_id, 0, attr);
	if (result == 0)
		memcpy(nr_attr, attr, 0x0c);
	return result;
}

int ak_ai_set_agc_attr(int ai_handle_id, struct ak_audio_agc_attr *agc_attr)
{
	char attr[0x88];

	memset(attr, 0, sizeof(attr));
	if (agc_attr == NULL) {
		ak_print(5, 1, "[%s:%d] agc_attr is NULL\n",
			 "ak_ai_set_agc_attr", 0x14b8);
		return 0x101;
	}
	memcpy(attr, agc_attr, 0x14);
	return AK_MPI_AI_SetVqeAttr(0, ai_handle_id, 1, attr);
}

int ak_ai_get_agc_attr(int ai_handle_id, struct ak_audio_agc_attr *agc_attr)
{
	char attr[0x88];
	int result;

	memset(attr, 0, sizeof(attr));
	if (agc_attr == NULL) {
		ak_print(5, 1, "[%s:%d] agc_attr is NULL\n",
			 "ak_ai_get_agc_attr", 0x14c6);
		return 0x101;
	}
	result = AK_MPI_AI_GetVqeAttr(0, ai_handle_id, 1, attr);
	if (result == 0)
		memcpy(agc_attr, attr, 0x14);
	return result;
}

int ak_ai_set_aec_attr(int ai_handle_id, struct ak_audio_aec_attr *aec_attr)
{
	char attr[0x88];
	const char *source = (const char *)aec_attr;

	memset(attr, 0, sizeof(attr));
	if (aec_attr == NULL) {
		ak_print(5, 1, "[%s:%d] aec_attr is NULL\n",
			 "ak_ai_set_aec_attr", 0x14da);
		return 0x101;
	}
	/* The VQE block's offsets differ from the public struct's. */
	*(uint16_t *)(attr + 0) = *(const uint16_t *)(source + 4);
	*(uint16_t *)(attr + 2) = *(const uint16_t *)(source + 6);
	*(uint16_t *)(attr + 4) = *(const uint16_t *)(source + 12);
	*(uint32_t *)(attr + 8) = *(const uint32_t *)(source + 16);
	*(uint32_t *)(attr + 12) = *(const uint32_t *)(source + 20);
	return AK_MPI_AI_SetVqeAttr(0, ai_handle_id, 2, attr);
}

int ak_ai_get_aec_attr(int ai_handle_id, struct ak_audio_aec_attr *aec_attr)
{
	char attr[0x88];
	int result;

	memset(attr, 0, sizeof(attr));
	if (aec_attr == NULL) {
		ak_print(5, 1, "[%s:%d] aec_attr is NULL\n",
			 "ak_ai_get_aec_attr", 0x14ed);
		return 0x101;
	}
	result = AK_MPI_AI_GetVqeAttr(0, ai_handle_id, 2, attr);
	if (result == 0) {
		char *dest = (char *)aec_attr;
		/* The VQE block's offsets differ from the public struct's. */
		*(uint16_t *)(dest + 4) = *(uint16_t *)(attr + 0);
		*(uint16_t *)(dest + 6) = *(uint16_t *)(attr + 2);
		*(uint16_t *)(dest + 12) = *(uint16_t *)(attr + 4);
		*(uint32_t *)(dest + 16) = *(uint32_t *)(attr + 8);
		*(uint32_t *)(dest + 20) = *(uint32_t *)(attr + 12);
	}
	return result;
}

int ak_ai_set_eq_attr(int ai_handle_id, struct ak_audio_eq_attr *eq_attr)
{
	char attr[0x88];

	memset(attr, 0, sizeof(attr));
	if (eq_attr == NULL) {
		ak_print(5, 1, "[%s:%d] eq_attr is NULL\n",
			 "ak_ai_set_eq_attr", 0x1505);
		return 0x101;
	}
	memcpy(attr, eq_attr, 0x88);
	return AK_MPI_AI_SetVqeAttr(0, ai_handle_id, 3, attr);
}

int ak_ai_get_eq_attr(int ai_handle_id, struct ak_audio_eq_attr *eq_attr)
{
	char attr[0x88];
	int result;

	memset(attr, 0, sizeof(attr));
	if (eq_attr == NULL) {
		ak_print(5, 1, "[%s:%d] eq_attr is NULL\n",
			 "ak_ai_get_eq_attr", 0x1513);
		return 0x101;
	}
	result = AK_MPI_AI_GetVqeAttr(0, ai_handle_id, 3, attr);
	if (result == 0)
		memcpy(eq_attr, attr, 0x88);
	return result;
}

int ak_ai_set_aslc_attr(int ai_handle_id, struct ak_audio_aslc_attr *aslc_attr)
{
	char attr[0x88];

	memset(attr, 0, sizeof(attr));
	if (aslc_attr == NULL) {
		ak_print(5, 1, "[%s:%d] aslc_attr is NULL\n",
			 "ak_ai_set_aslc_attr", 0x1527);
		return 0x101;
	}
	memcpy(attr, aslc_attr, 0x0c);
	return AK_MPI_AI_SetVqeAttr(0, ai_handle_id, 4, attr);
}

int ak_ai_get_aslc_attr(int ai_handle_id, struct ak_audio_aslc_attr *aslc_attr)
{
	char attr[0x88];
	int result;

	memset(attr, 0, sizeof(attr));
	if (aslc_attr == NULL) {
		ak_print(5, 1, "[%s:%d] aslc_attr is NULL\n",
			 "ak_ai_get_aslc_attr", 0x1535);
		return 0x101;
	}
	result = AK_MPI_AI_GetVqeAttr(0, ai_handle_id, 4, attr);
	if (result == 0)
		memcpy(aslc_attr, attr, 0x0c);
	return result;
}

int ak_ai_set_hs_attr(int ai_handle_id, struct ak_audio_hs_attr *hs_attr)
{
	char attr[0x88];

	memset(attr, 0, sizeof(attr));
	if (hs_attr == NULL) {
		ak_print(5, 1, "[%s:%d] hs_attr is NULL\n",
			 "ak_ai_set_hs_attr", 0x1549);
		return 0x101;
	}
	memcpy(attr, hs_attr, 0x1c);
	return AK_MPI_AI_SetVqeAttr(0, ai_handle_id, 5, attr);
}

int ak_ai_get_hs_attr(int ai_handle_id, struct ak_audio_hs_attr *hs_attr)
{
	char attr[0x88];
	int result;

	memset(attr, 0, sizeof(attr));
	if (hs_attr == NULL) {
		ak_print(5, 1, "[%s:%d] hs_attr is NULL\n",
			 "ak_ai_get_hs_attr", 0x1557);
		return 0x101;
	}
	result = AK_MPI_AI_GetVqeAttr(0, ai_handle_id, 5, attr);
	if (result == 0)
		memcpy(hs_attr, attr, 0x1c);
	return result;
}

/*
 * Device record: +0 fd, +4 device id, +0x44 channel pointers.
 * Channel record: +4 channel id, +8 VQE user id, +0xc running flag,
 * +0x14 stConfFile (0x200 bytes: file name at 0, section at 0x100).
 *
 * The running-channel branch is the vendor's AiLoadConfAndSetGain(), which the
 * compiler inlined here and which has no symbol of its own.
 *
 * Suspected vendor bugs, kept:
 * - With "mute" = 0, the gain is read back from the device and applied when
 *   "gain" IS in the file, and nothing is done when it is missing. The strstr()
 *   test looks inverted. With "mute" != 0 and no "gain", the initial value is
 *   passed (0 when stopped, 28 when running).
 * - The "dev_d_gain" value indexes a five entry table without a range check.
 * - Errors from the earlier gain calls are overwritten by the later ones.
 */
int ak_ai_load_ch_conf(int ai_handle_id, char *pch_conf_file, char *pch_section)
{
	/* The 40 byte records VqeParseStr() and VqeAiLoadConf() fill in. */
	struct conf_entry {
		const char *key;
		char value[36];
	};
	int dgain_table[5] = { 4, 3, 2, 1, 0 };
	struct conf_entry entries[3] = {
		{ "gain", {0} }, { "mute", {0} }, { "dev_d_gain", {0} }
	};
	int gain = 0;
	unsigned char *device;
	unsigned char *channel;
	int mute;
	int result;

	if ((unsigned int)ai_handle_id > 8) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] s32AiChnId=%d is invalid!\n",
			 __func__, 0x1578, ai_handle_id);
		return ERROR_AI_CHN_ID_NOT_SUPPORT;
	}
	if (pch_conf_file == NULL) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] pch_conf_file is NULL!\n", __func__, 0x1579);
		return 0x100;
	}
	if (pch_section == NULL) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] pch_section is NULL!\n", __func__, 0x157a);
		return 0x100;
	}
	if (strlen(pch_conf_file) > 256) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] pchConfFile length is too long!\n",
			 __func__, 0x157d);
		return 0x101;
	}
	if (strlen(pch_section) > 64) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] pchSection length is too long!\n",
			 __func__, 0x1582);
		return 0x101;
	}

	/* stAiDevCtrl + 4 holds a pointer to tAiMux */
	ak_thread_rwlock_wrlock(*(ak_rwlock_t **)(stAiDevCtrl.bytes + 4));
	device = *(unsigned char **)(stAiDevCtrl.bytes + 8);
	if (device == NULL) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] dev not enable!\n", __func__, 0x1587);
		result = ERROR_AI_DEV_INFO_NULL;
		goto unlock;
	}
	if (*(void **)(device + 0x44 + ai_handle_id * 4) == NULL) {
		result = InitChBufByChId(device, 0, ai_handle_id);
		if (result != 0) {
			ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
				 "[%s:%d] ERROR: InitChBufByChId failed\n",
				 __func__, 0x1588);
			goto unlock;
		}
	}
	channel = AiGetChnHandle(0, ai_handle_id);
	if (channel == NULL) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_WARNING,
			 "[%s:%d] pstChn %d is NULL!\n",
			 __func__, 0x1589, ai_handle_id);
		result = ERROR_AI_CHN_INFO_NULL;
		goto unlock;
	}
	/* stock compares with -1, so an fd of -1 itself is let through */
	if (*(int *)device < -1) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] dev not open!\n", __func__, 0x158c);
		result = ERROR_AI_DEV_NOT_OPEN;
		goto unlock;
	}

	if (*(int *)(channel + 0xc) != 0) {
		/*
		 * AiLoadConfAndSetGain(): apply to the running VQE instance.
		 * The third record has no key; VqeAiLoadConf() skips it.
		 */
		int vqe_gain = 28;
		struct conf_entry vqe_entries[3];

		memset(vqe_entries, 0, sizeof(vqe_entries));
		vqe_entries[0].key = "gain";
		vqe_entries[1].key = "mute";
		ak_print(MODULE_ID_AI, LOG_LEVEL_NOTICE,
			 "[%s:%d] s32VqeUserId=%d##pstChn=%p\n",
			 "AiLoadConfAndSetGain", 0x9c3,
			 *(int *)(channel + 8), channel);
		result = VqeAiLoadConf(*(unsigned int *)(channel + 8),
				       pch_conf_file, pch_section,
				       vqe_entries, 3);
		if (result != 0)
			goto unlock;
		if (memcmp(vqe_entries[0].value, "(null)",
			   strlen("(null)")) != 0) {
			vqe_gain = atoi(vqe_entries[0].value);
			result = AiSetSourceAndGain(device,
						    *(int *)(channel + 4),
						    vqe_gain, 0);
		}
		if (memcmp(vqe_entries[1].value, "(null)",
			   strlen("(null)")) != 0) {
			mute = atoi(vqe_entries[1].value);
			if (mute == 0) {
				if (strstr(vqe_entries[0].value,
					   "(null)") != NULL)
					goto unlock;
				result = AiGetGain(device,
						   *(int *)(channel + 4),
						   &vqe_gain);
				if (result != 0) {
					ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
						 "[%s:%d] ERROR: AiGetGain failed!\n",
						 "AiLoadConfAndSetGain", 0x9d6);
					goto unlock;
				}
			}
			result = AiSetSourceAndGain(device,
						    *(int *)(channel + 4),
						    vqe_gain, mute);
		}
		goto unlock;
	}

	/* Channel not running yet: apply the gains and remember the file. */
	if (*(void **)(channel + 0x14) == NULL) {
		*(void **)(channel + 0x14) = ak_mem_alloc(MODULE_ID_AI, 0x200);
		if (*(void **)(channel + 0x14) == NULL) {
			ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
				 "[%s:%d] malloc pstChn->stConfFile failed!\n",
				 __func__, 0x1596);
			result = 0x102;
			goto unlock;
		}
	}
	result = VqeParseStr(pch_conf_file, pch_section, entries, 3);
	if (result == 0) {
		if (memcmp(entries[0].value, "(null)", strlen("(null)")) != 0) {
			gain = atoi(entries[0].value);
			result = AiSetSourceAndGain(device, ai_handle_id,
						    gain, 0);
		}
		if (memcmp(entries[2].value, "(null)", strlen("(null)")) != 0)
			result = AiSetDrvDGain(*(int *)device,
					       (int *)(device + 4),
					       dgain_table[atoi(entries[2].value)]);
		if (memcmp(entries[1].value, "(null)", strlen("(null)")) != 0) {
			mute = atoi(entries[1].value);
			if (mute == 0) {
				if (strstr(entries[0].value, "(null)") != NULL)
					goto save_conf;
				result = AiGetGain(device, ai_handle_id, &gain);
				if (result != 0) {
					/* stock skips saving the names here */
					ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
						 "[%s:%d] ERROR: AiGetGain failed!\n",
						 __func__, 0x15ae);
					goto unlock;
				}
			}
			result = AiSetSourceAndGain(device, ai_handle_id,
						    gain, mute);
		}
	}

save_conf:
	/*
	 * Reached even when VqeParseStr() failed. A 256 byte file name leaves
	 * no terminator before the section name.
	 */
	memset(*(char **)(channel + 0x14), 0, 0x100);
	memset(*(char **)(channel + 0x14) + 0x100, 0, 0x40);
	memcpy(*(char **)(channel + 0x14), pch_conf_file,
	       strlen(pch_conf_file));
	memcpy(*(char **)(channel + 0x14) + 0x100, pch_section,
	       strlen(pch_section));

unlock:
	ak_thread_rwlock_unlock(*(ak_rwlock_t **)(stAiDevCtrl.bytes + 4));
	return result;
}

int ak_ai_set_frame_length(int ai_handle_id, int frame_length)
{
	struct ak_audio_data_attr *pcm_attr;
	unsigned char *device;
	unsigned char *channel;
	int min_len;
	int max_len;
	int result;

	if ((unsigned int)ai_handle_id > 8) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] s32AiChnId=%d is invalid!\n",
			 __func__, 0x1614, ai_handle_id);
		return ERROR_AI_CHN_ID_NOT_SUPPORT;
	}
	if (frame_length & 1) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_NOTICE,
			 "[%s:%d] not support frame interval =%d\n",
			 __func__, 0x1617, frame_length);
		return 0x101;
	}
	if (frame_length < MIN_FRAME_LEN) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] not support frame length =%d\n",
			 __func__, 0x161b, frame_length);
		return 0x101;
	}

	/* stAiDevCtrl + 4 holds a pointer to tAiMux */
	ak_thread_rwlock_wrlock(*(ak_rwlock_t **)(stAiDevCtrl.bytes + 4));
	device = *(unsigned char **)(stAiDevCtrl.bytes + 8);
	if (device == NULL) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] dev not enable!\n", __func__, 0x1620);
		result = ERROR_AI_DEV_INFO_NULL;
	} else if (*(void **)(device + 0x44 + ai_handle_id * 4) == NULL &&
		   (result = InitChBufByChId(device, 0, ai_handle_id)) != 0) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] ERROR: InitChBufByChId failed\n",
			 __func__, 0x1621);
	} else {
		channel = AiGetChnHandle(0, ai_handle_id);
		if (channel == NULL) {
			ak_print(MODULE_ID_AI, LOG_LEVEL_WARNING,
				 "[%s:%d] pstChn %d is NULL!\n",
				 __func__, 0x1622, ai_handle_id);
			result = ERROR_AI_CHN_INFO_NULL;
		} else if (*(int *)(channel + 0xc) != 0) {
			ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
				 "[%s:%d] capture has already start, can not set frame interval\n",
				 __func__, 0x1626);
			result = ERROR_AI_CHN_RUNNING;
		} else if (frame_length == *(int *)(channel + 0x10)) {
			ak_print(MODULE_ID_AI, LOG_LEVEL_NOTICE,
				 "[%s:%d] set frame length is the same, length =%d\n",
				 __func__, 0x162c, frame_length);
			result = 0;
		} else {
			pcm_attr = (struct ak_audio_data_attr *)(device + 0x24);
			min_len = ak_get_min_frame_len(pcm_attr->sample_rate,
						       pcm_attr->sample_bits,
						       pcm_attr->channel_num);
			max_len = ak_get_max_frame_len(pcm_attr->sample_rate,
						       pcm_attr->sample_bits,
						       pcm_attr->channel_num);
			if (frame_length < min_len || frame_length > max_len) {
				ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
					 "[%s:%d] not support frame length =%d\n",
					 __func__, 0x1639, frame_length);
				result = 0x101;
			} else {
				*(int *)(channel + 0x10) = frame_length;
				ak_print(MODULE_ID_AI, LOG_LEVEL_NORMAL,
					 "[%s:%d] set_frame_length = %d\n",
					 __func__, 0x163f, frame_length);
				SetDbgNumInfo(0, ai_handle_id, "frame_size",
					      *(int *)(channel + 0x10));
				result = 0;
			}
		}
	}
	ak_thread_rwlock_unlock(*(ak_rwlock_t **)(stAiDevCtrl.bytes + 4));
	return result;
}

int ak_ai_get_frame_length(int ai_handle_id, int *frame_length)
{
	unsigned char *device;
	unsigned char *channel;
	int sample_rate;
	int length;
	int result;

	if (frame_length == NULL) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] frame_length is NULL!\n", __func__, 0x1654);
		return 0x100;
	}
	if ((unsigned int)ai_handle_id > 8) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] s32AiChnId=%d is invalid!\n",
			 __func__, 0x165a, ai_handle_id);
		return ERROR_AI_CHN_ID_NOT_SUPPORT;
	}

	/* stAiDevCtrl + 4 holds a pointer to tAiMux */
	ak_thread_rwlock_rdlock(*(ak_rwlock_t **)(stAiDevCtrl.bytes + 4));
	device = *(unsigned char **)(stAiDevCtrl.bytes + 8);
	if (device == NULL) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] dev not enable!\n", __func__, 0x165d);
		result = ERROR_AI_DEV_INFO_NULL;
	} else if (*(void **)(device + ai_handle_id * 4 + 0x44) == NULL &&
		   (result = InitChBufByChId(device, 0, ai_handle_id)) != 0) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] ERROR: InitChBufByChId failed\n",
			 __func__, 0x165e);
	} else {
		channel = AiGetChnHandle(0, ai_handle_id);
		if (channel == NULL) {
			ak_print(MODULE_ID_AI, LOG_LEVEL_WARNING,
				 "[%s:%d] pstChn %d is NULL!\n",
				 __func__, 0x165f, ai_handle_id);
			result = ERROR_AI_CHN_INFO_NULL;
		} else {
			sample_rate = *(int *)(device + 0x24);
			if (sample_rate == 0) {
				ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
					 "[%s:%d] dev not set pubattr\n",
					 __func__, 0x1663);
				result = ERROR_AI_NOT_SET_PUBATTR;
			} else {
				length = *(int *)(channel + 0x10);
				if (length == 0) {
					/* pick a default from the sample rate */
					if (sample_rate < 16000)
						length = 512;
					else if (sample_rate < 32000)
						length = 1024;
					else if (sample_rate > 48000)
						length = 4096;
					else
						length = 2048;
					*(int *)(channel + 0x10) = length;
					/* doubled unless mono */
					if (*(int *)(device + 0x2c) != 1) {
						length <<= 1;
						*(int *)(channel + 0x10) = length;
					}
				}
				*frame_length = length;
				result = 0;
			}
		}
	}
	ak_thread_rwlock_unlock(*(ak_rwlock_t **)(stAiDevCtrl.bytes + 4));
	return result;
}

unsigned int AK_MPI_AI_SetDumpCb(unsigned int dev_id, unsigned int chn_id,
				 vqe_dump_callback_t callback)
{
	unsigned int result;

	if (dev_id > 2) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] s32AiDevId=%d is invalid!\n",
			 __func__, 0x167e, dev_id);
		return ERROR_AI_DEV_ID_NOT_SUPPORT;
	}
	if (chn_id > 8) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] s32AiChnId=%d is invalid!\n",
			 __func__, 0x167f, chn_id);
		return ERROR_AI_CHN_ID_NOT_SUPPORT;
	}

	/* stAiDevCtrl + 4 holds a pointer to tAiMux */
	ak_thread_rwlock_wrlock(*(ak_rwlock_t **)(stAiDevCtrl.bytes + 4));
	if (*(void **)(stAiDevCtrl.bytes + (dev_id + 2) * 4) == NULL) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] dev not enable!\n", __func__, 0x1681);
		result = ERROR_AI_DEV_INFO_NULL;
	} else if (AiGetChnHandle(dev_id, chn_id) == NULL) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_WARNING,
			 "[%s:%d] pstChn %d is NULL!\n",
			 __func__, 0x1682, chn_id);
		result = ERROR_AI_CHN_INFO_NULL;
	} else {
		result = VqeSetDumpCallback(callback);
	}
	ak_thread_rwlock_unlock(*(ak_rwlock_t **)(stAiDevCtrl.bytes + 4));
	return result;
}

int ak_ai_get_source_frame(int ai_handle_id, struct frame *pcm_frame,
			   unsigned char block)
{
	unsigned char *channel;

	if ((unsigned int)ai_handle_id > 8) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] s32AiChnId=%d is invalid!\n",
			 __func__, 0x16af, ai_handle_id);
		return ERROR_AI_CHN_ID_NOT_SUPPORT;
	}

	/*
	 * The source frame always comes from channel 3; the id is ignored.
	 * stAiDevCtrl + 4 holds a pointer to tAiMux.
	 */
	ak_thread_rwlock_rdlock(*(ak_rwlock_t **)(stAiDevCtrl.bytes + 4));
	channel = AiGetChnHandle(0, 3);
	if (channel == NULL || *(int *)(channel + 0xc) == 0) {
		/* The channel is not capturing: start it, ignoring the result. */
		ak_thread_rwlock_unlock(*(ak_rwlock_t **)(stAiDevCtrl.bytes + 4));
		ak_ai_start_capture(3);
	} else {
		ak_thread_rwlock_unlock(*(ak_rwlock_t **)(stAiDevCtrl.bytes + 4));
	}

	return ak_ai_get_frame(3, pcm_frame, block);
}

int ak_ai_release_source_frame(int ai_handle_id, struct frame *pcm_frame)
{
	if ((unsigned int)ai_handle_id > 8) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] s32AiChnId=%d is invalid!\n",
			 __func__, 0x16c9, ai_handle_id);
		return ERROR_AI_CHN_ID_NOT_SUPPORT;
	}

	/* the source frame always belongs to channel 3; the id is ignored */
	return ak_ai_release_frame(3, pcm_frame);
}

int ak_ai_reset_source_frame_list(int ai_handle_id)
{
	if ((unsigned int)ai_handle_id > 8) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] s32AiChnId=%d is invalid!\n",
			 __func__, 0x16d2, ai_handle_id);
		return ERROR_AI_CHN_ID_NOT_SUPPORT;
	}

	/* the source capture runs on channel 3; the id is ignored */
	return ak_ai_stop_capture(3);
}

int ak_ai_reset_params(int ai_handle_id, struct ak_audio_in_param *param,
		       int frame_length)
{
	struct ak_audio_data_attr *pcm_attr;
	unsigned char *device;
	unsigned char *channel;
	int dev_id;
	int min_len;
	int rate;
	int result;

	if (param == NULL && frame_length <= 0) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] param = NULL && 0 >= frame_length\n",
			 __func__, 0x16db);
		return 0x101;
	}

	if (param == NULL) {
		dev_id = 0;
	} else {
		dev_id = param->dev_id;
		if (dev_id != ai_handle_id) {
			ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
				 "[%s:%d] error ai_handle_id should equal param->dev_id:            ai_handle_id = %d, param->dev_id = %d\n",
				 __func__, 0x16e1, ai_handle_id, dev_id);
			return 0x101;
		}
		if ((unsigned int)dev_id - 2 <= 1) {
			ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
				 "[%s:%d] ak_ai_reset_params() not support i2s,            please call ak_ai_stop_capture(), ak_ai_close(), and call ak_ai_open(), reset the params !\n",
				 __func__, 0x16e7);
			return 0x101;
		}
		if (param->pcm_data_attr.sample_bits != AK_AUDIO_SAMPLE_BIT_16) {
			ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
				 "[%s:%d] sample bit only suppirt 16bit , now is %d \n",
				 __func__, 0x16ed,
				 param->pcm_data_attr.sample_bits);
			return 0x101;
		}
		if ((unsigned int)param->pcm_data_attr.channel_num - 1 > 1) {
			ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
				 "[%s:%d] channel_num not support , now is %d \n",
				 __func__, 0x16f2,
				 param->pcm_data_attr.channel_num);
			return 0x101;
		}
		rate = param->pcm_data_attr.sample_rate;
		if (rate != AK_AUDIO_SAMPLE_RATE_8000 &&
		    rate != AK_AUDIO_SAMPLE_RATE_9600 &&
		    rate != AK_AUDIO_SAMPLE_RATE_12000 &&
		    rate != AK_AUDIO_SAMPLE_RATE_11025 &&
		    rate != AK_AUDIO_SAMPLE_RATE_16000 &&
		    rate != AK_AUDIO_SAMPLE_RATE_22050 &&
		    rate != AK_AUDIO_SAMPLE_RATE_24000 &&
		    rate != AK_AUDIO_SAMPLE_RATE_32000 &&
		    rate != AK_AUDIO_SAMPLE_RATE_96000 &&
		    rate != AK_AUDIO_SAMPLE_RATE_44100 &&
		    rate != AK_AUDIO_SAMPLE_RATE_48000) {
			ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
				 "[%s:%d] sample rate not support, now is %d \n",
				 __func__, 0x16f7, rate);
			return 0x101;
		}
	}

	/*
	 * stAiDevCtrl + 4 holds a pointer to tAiMux. Only the read lock is
	 * taken although the settings are written (stock).
	 */
	ak_thread_rwlock_rdlock(*(ak_rwlock_t **)(stAiDevCtrl.bytes + 4));
	/* dev_id is only checked against ai_handle_id and i2s (stock) */
	device = *(unsigned char **)(stAiDevCtrl.bytes + (dev_id + 2) * 4);
	if (device == NULL) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] dev not enable!\n", __func__, 0x1703);
		result = ERROR_AI_DEV_INFO_NULL;
		goto unlock;
	}
	channel = AiGetChnHandle(dev_id, ai_handle_id);
	if (channel == NULL) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_WARNING,
			 "[%s:%d] pstChn %d is NULL!\n",
			 __func__, 0x1704, ai_handle_id);
		result = ERROR_AI_CHN_INFO_NULL;
		goto unlock;
	}
	if (*(int *)(channel + 0xc) != 0) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] capture start has begin,             please use ak_ai_stop_capture first\n",
			 __func__, 0x1708);
		result = ERROR_AI_CHN_RUNNING;
		goto unlock;
	}

	pcm_attr = (struct ak_audio_data_attr *)(device + 0x24);
	if (param != NULL) {
		*pcm_attr = param->pcm_data_attr;
		AiSetDebugInfo(device);
		ak_print(MODULE_ID_AI, LOG_LEVEL_NOTICE,
			 "[%s:%d] params reset to rate=%d, channel=%d\n",
			 __func__, 0x1714, pcm_attr->sample_rate,
			 pcm_attr->channel_num);
	}

	min_len = ak_get_dev_buf_len(pcm_attr->sample_rate);
	if (pcm_attr->channel_num == AUDIO_CHANNEL_STEREO)
		min_len <<= 1;

	result = 0;
	if (frame_length == 0)
		goto unlock;

	if (frame_length > MAX_FRAME_LEN || frame_length < min_len ||
	    (frame_length & 1)) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] not support frame length =%d\n",
			 __func__, 0x171d, frame_length);
		result = 0x101;
	} else if (pcm_attr->channel_num == AUDIO_CHANNEL_STEREO &&
		   (frame_length & 3)) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] STEREO not support frame length =%d\n",
			 __func__, 0x1723, frame_length);
		result = 0x101;
	} else if (frame_length != *(int *)(channel + 0x10)) {
		*(int *)(channel + 0x10) = frame_length;
		ak_set_debug_num_info(MODULE_ID_AI, DBG_TYPE_STAT,
				      "frame_size", frame_length);
		ak_set_debug_num_info(MODULE_ID_AI, DBG_TYPE_STAT,
				      "frame_interval",
				      ak_audio_len_to_interval(pcm_attr,
							       frame_length));
		ak_print(MODULE_ID_AI, LOG_LEVEL_NOTICE,
			 "[%s:%d] frame_length reset to %d\n",
			 __func__, 0x1730, frame_length);
	}

unlock:
	ak_thread_rwlock_unlock(*(ak_rwlock_t **)(stAiDevCtrl.bytes + 4));
	return result;
}

int ak_ai_set_source(int ai_handle_id, enum ak_ai_source src)
{
	unsigned char *device;
	int result;

	if ((unsigned int)ai_handle_id > 8) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] s32AiChnId=%d is invalid!\n",
			 __func__, 0x1741, ai_handle_id);
		return ERROR_AI_CHN_ID_NOT_SUPPORT;
	}

	ak_thread_rwlock_rdlock(*(ak_rwlock_t **)(stAiDevCtrl.bytes + 4));
	device = *(unsigned char **)(stAiDevCtrl.bytes + 8);
	if (device == NULL) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] dev not enable!\n", __func__, 0x1743);
		result = ERROR_AI_DEV_INFO_NULL;
	} else if (src == AI_SOURCE_LINEIN) {
		*(int *)(device + 0x38) = AI_SOURCE_LINEIN;
		result = 0;
	} else if (src == AI_SOURCE_MIC) {
		*(int *)(device + 0x38) = AI_SOURCE_MIC;
		result = 0;
	} else {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] Invalid AiSourceType!\n", __func__, 0x1754);
		result = 0x101;
	}
	ak_thread_rwlock_unlock(*(ak_rwlock_t **)(stAiDevCtrl.bytes + 4));
	return result;
}

int ak_ai_get_source(int ai_handle_id, int *source)
{
	uint32_t *device;

	if (source == NULL) {
		ak_print(5, 1, "[%s:%d] src is NULL\n",
			 "ak_ai_get_source", 0x1764);
		return 0x100;
	}
	if ((unsigned int)ai_handle_id > 8) {
		ak_print(5, 1, "[%s:%d] s32AiChnId=%d is invalid!\n",
			 "ak_ai_get_source", 0x1769, ai_handle_id);
		return 0x05000004;
	}

	ak_thread_rwlock_rdlock(*(ak_rwlock_t **)(stAiDevCtrl.bytes + 4));
	device = *(uint32_t **)(stAiDevCtrl.bytes + 8);
	if (device == NULL) {
		ak_print(5, 1, "[%s:%d] dev not enable!\n",
			 "ak_ai_get_source", 0x176c);
		ak_thread_rwlock_unlock(*(ak_rwlock_t **)(stAiDevCtrl.bytes + 4));
		return 0x05000005;
	}

	*source = *(int *)((char *)device + 0x38);
	ak_thread_rwlock_unlock(*(ak_rwlock_t **)(stAiDevCtrl.bytes + 4));
	return 0;
}

int ak_ai_enable_vad(int ai_handle_id, int vad_enable)
{
	/* ai_handle_id is not used: both helpers work on a fixed channel */
	(void)ai_handle_id;

	if (vad_enable == 1)
		return DetectEnable();
	if (vad_enable == 0)
		return DetectDisable();

	ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
		 "[%s:%d] Invalid Enable Value! Enable Value must be 0 or 1\n",
		 __func__, 0x1783);
	return 0x101;
}

/*
 * vad_type: bits 0-3 select the preprocessing (1: NR, 2: NR and AGC),
 * bits 4-7 the detector (only 0 is accepted here), bit 15 is stored at +0x5c.
 *
 * Channel record: +4 channel id, +0x18 VQE attributes, +0x4c detector type,
 * +0x54 vad_type, +0x5c..+0x64 detector attributes, +0x68 attributes set.
 *
 * Suspected vendor bugs, kept:
 * - The "dev not enable" and InitChBufByChId() error paths return with tAiMux
 *   still read-locked.
 * - The results of SetDetChNr() and SetDetChNrAndAgc() are ignored, so a failed
 *   allocation leads to a write through a NULL pointer.
 */
int ak_ai_set_vad_attr(int ai_handle_id, struct ak_audio_vad_attr *vad_attr)
{
	unsigned char *device;
	unsigned char *channel;
	unsigned char *vqe_attr;
	unsigned long vad_type;
	unsigned int detect_type;
	int result;

	/* ai_handle_id is not used: VAD always works on channel 1 */
	(void)ai_handle_id;

	/* stAiDevCtrl + 4 holds a pointer to tAiMux */
	ak_thread_rwlock_rdlock(*(ak_rwlock_t **)(stAiDevCtrl.bytes + 4));
	device = *(unsigned char **)(stAiDevCtrl.bytes + 8);
	if (device == NULL) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] dev not enable!\n", __func__, 0x1790);
		return ERROR_AI_DEV_INFO_NULL;
	}
	if (*(void **)(device + 0x48) == NULL) {
		result = InitChBufByChId(device, 0, 1);
		if (result != 0) {
			ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
				 "[%s:%d] ERROR: InitChBufByChId failed\n",
				 __func__, 0x1791);
			return result;
		}
	}
	channel = AiGetChnHandle(0, 1);
	if (channel == NULL) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] pstChn is NULL!\n", __func__, 0x1794);
		ak_thread_rwlock_unlock(*(ak_rwlock_t **)(stAiDevCtrl.bytes + 4));
		return ERROR_AI_CHN_INFO_NULL;
	}

	if ((vad_attr->vad_type & 0xf) == 1) {
		SetDetChNr((int *)(channel + 4), (void **)(channel + 0x18));
		vqe_attr = *(unsigned char **)(channel + 0x18);
		*(int *)(vqe_attr + 0xec) = 1;
	} else if ((vad_attr->vad_type & 0xf) == 2) {
		if (*(void **)(channel + 0x18) == NULL)
			SetDetChNrAndAgc((int *)(channel + 4),
					 (void **)(channel + 0x18));
		vqe_attr = *(unsigned char **)(channel + 0x18);
		*(int *)(vqe_attr + 0xec) = 1;
		*(int *)(vqe_attr + 0x30) = 1;
	}

	vad_type = vad_attr->vad_type;
	detect_type = (vad_type & 0xf0) >> 4;
	if (detect_type != 0) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] ERROR: type error %d\n",
			 __func__, 0x17ae, detect_type);
		ak_thread_rwlock_unlock(*(ak_rwlock_t **)(stAiDevCtrl.bytes + 4));
		return 0x101;
	}

	*(int *)(channel + 0x4c) = detect_type;
	*(unsigned long *)(channel + 0x54) = vad_type;
	*(int *)(channel + 0x5c) = (vad_type & 0x8000) >> 15;
	*(int *)(channel + 0x60) = vad_attr->vad_thresh;
	*(int *)(channel + 0x64) = vad_attr->vad_level;
	*(int *)(channel + 0x68) = 1;
	ak_thread_rwlock_unlock(*(ak_rwlock_t **)(stAiDevCtrl.bytes + 4));

	if (vad_attr->enable == 1)
		return DetectEnable();
	if (vad_attr->enable == 0)
		return DetectDisable();

	ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
		 "[%s:%d] Invalid Enable Value! Enable Value must be 0 or 1\n",
		 __func__, 0x17bc);
	return 0x101;
}

int ak_ai_get_vad_attr(int ai_handle_id, struct ak_audio_vad_attr *vad_attr)
{
	unsigned char *channel;
	int state;
	int result;
	(void)ai_handle_id;

	ak_thread_rwlock_rdlock(*(ak_rwlock_t **)(stAiDevCtrl.bytes + 4));
	channel = AiGetChnHandle(0, 1);
	if (channel == NULL) {
		ak_print(5, 2, "[%s:%d] pstChn %d is NULL!\n",
			 "ak_ai_get_vad_attr", 0x17cb, 1);
		result = 0x05000006;
	} else {
		state = *(int *)(channel + 0x4c);
		if (state != 0) {
			if (state == 2)
				ak_print(5, 1,
					 "[%s:%d] ERROR: get AI cry attr, please use \n",
					 "ak_ai_get_vad_attr", 0x17d3);
			else
				ak_print(5, 1, "[%s:%d] ERROR: Error type!\n",
					 "ak_ai_get_vad_attr", 0x17d7);
			result = 0x101;
		} else {
			AK_MPI_AUDIO_DETECT_GetAttr(0, 0, channel + 0x58);
			((int *)vad_attr)[0] = *(int *)(channel + 0x60);
			((int *)vad_attr)[1] = *(int *)(channel + 0x64);
			((int *)vad_attr)[2] = *(int *)(channel + 0x44);
			((int *)vad_attr)[3] = *(int *)(channel + 0x54);
			result = 0;
		}
	}
	ak_thread_rwlock_unlock(*(ak_rwlock_t **)(stAiDevCtrl.bytes + 4));
	return result;
}

int ak_ai_get_vad_status(int ai_handle_id,
			 struct ak_audio_vad_status *vad_status)
{
	unsigned char *device;
	unsigned char *channel;
	int result;

	if ((unsigned int)ai_handle_id > 8) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] s32AiChnId=%d is invalid!\n",
			 __func__, 0x17e6, ai_handle_id);
		return ERROR_AI_CHN_ID_NOT_SUPPORT;
	}

	vad_status->ts = 0;
	vad_status->trigger = 0;

	/* stAiDevCtrl + 4 holds a pointer to tAiMux */
	ak_thread_rwlock_rdlock(*(ak_rwlock_t **)(stAiDevCtrl.bytes + 4));
	device = *(unsigned char **)(stAiDevCtrl.bytes + 8);
	if (device == NULL) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] dev not enable!\n", __func__, 0x17ee);
		result = ERROR_AI_DEV_INFO_NULL;
	} else if (*(void **)(device + 0x48) == NULL &&
		   (result = InitChBufByChId(device, 0, 1)) != 0) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] ERROR: InitChBufByChId failed\n",
			 __func__, 0x17ef);
	} else {
		/* channel 1 is used whatever ai_handle_id is (stock) */
		channel = AiGetChnHandle(0, 1);
		if (channel == NULL) {
			ak_print(MODULE_ID_AI, LOG_LEVEL_WARNING,
				 "[%s:%d] pstChn %d is NULL!\n",
				 __func__, 0x17f0, 1);
			result = ERROR_AI_CHN_INFO_NULL;
		} else {
			vad_status->ts =
				*(unsigned long long *)(channel + 0xa8);
			/* trigger is always reported as 1 (stock) */
			vad_status->trigger = 1;
			result = 0;
		}
	}
	ak_thread_rwlock_unlock(*(ak_rwlock_t **)(stAiDevCtrl.bytes + 4));
	return result;
}

int ak_ai_get_vad_status_ex(int ai_handle_id,
			    struct ak_audio_vad_status_ex *vad_status)
{
	unsigned char *channel;
	unsigned int type;
	int channel_id;
	int result;

	if ((unsigned int)ai_handle_id > 8) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] s32AiChnId=%d is invalid!\n",
			 __func__, 0x17ff, ai_handle_id);
		return ERROR_AI_CHN_ID_NOT_SUPPORT;
	}
	if (vad_status == NULL) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] ERROR: vad_status is NUL!\n",
			 __func__, 0x1804);
		return 0x100;
	}

	type = (vad_status->vadType & 0xf0) >> 4;
	vad_status->trigger = 0;
	vad_status->active = 0;
	vad_status->pre_ts = 0;
	vad_status->ts = 0;

	/* the channel comes from vadType, not from ai_handle_id (stock) */
	if (type == 0) {
		channel_id = 1;
	} else if (type == 2) {
		channel_id = 2;
	} else {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] ERROR: vad_status type error %d!\n",
			 __func__, 0x1812, type);
		return 0x101;
	}

	/* stAiDevCtrl + 4 holds a pointer to tAiMux */
	ak_thread_rwlock_rdlock(*(ak_rwlock_t **)(stAiDevCtrl.bytes + 4));
	if (*(void **)(stAiDevCtrl.bytes + 8) == NULL) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] dev not enable!\n", __func__, 0x1817);
		result = ERROR_AI_DEV_INFO_NULL;
	} else {
		channel = AiGetChnHandle(0, channel_id);
		if (channel == NULL) {
			ak_print(MODULE_ID_AI, LOG_LEVEL_WARNING,
				 "[%s:%d] pstChn %d is NULL!\n",
				 __func__, 0x1818, channel_id);
			result = ERROR_AI_CHN_INFO_NULL;
		} else {
			vad_status->pre_ts =
				*(unsigned long long *)(channel + 0xc0);
			vad_status->trigger = *(int *)(channel + 0xa0);
			vad_status->ts = *(unsigned long long *)(channel + 0xa8);
			vad_status->active = *(int *)(channel + 0xcc);
			result = 0;
		}
	}
	ak_thread_rwlock_unlock(*(ak_rwlock_t **)(stAiDevCtrl.bytes + 4));
	return result;
}

/*
 * vad_type: bits 0-3 select the preprocessing (1: NR, 2: NR and AGC), bit 15
 * is stored at +0x60. Bits 4-7 are not checked here.
 *
 * Device record: +0x24, +0x28 and +0x2c sample rate, sample bits and sound
 * mode, +0x4c channel 2.
 * Channel record: +4 channel id, +0x18 VQE attributes, +0x4c detector type,
 * +0x58..+0x64 detector attributes, starting with the allocated model name.
 *
 * The enable and disable parts are the static functions DetectAICryEnable()
 * and DetectAICryDisable(), which stock has inlined here. Their names survive
 * only in the log calls.
 *
 * Suspected vendor bugs, kept:
 * - The "dev not enable" and InitChBufByChId() error paths return with tAiMux
 *   still read-locked.
 * - The results of SetDetChNr() and SetDetChNrAndAgc() are ignored, so a failed
 *   allocation leads to a write through a NULL pointer.
 * - ak_ai_get_vad_npu_attr() hands out the channel's own model name pointer.
 *   Passing it back here copies from the buffer that was just freed.
 * - An invalid enable value is logged but returns 0.
 */
int ak_ai_set_vad_npu_attr(int ai_handle_id,
			   struct ak_audio_vad_npu_attr *vad_npu_attr)
{
	unsigned char *device;
	unsigned char *channel;
	unsigned char *vqe_attr;
	unsigned long vad_type;
	unsigned int name_size;
	int result;

	/* ai_handle_id is not used: NPU VAD always works on channel 2 */
	(void)ai_handle_id;

	if (vad_npu_attr == NULL) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] ERROR: vad_npu_attr is NULL!\n",
			 __func__, 0x1834);
		return ERROR_TYPE_POINTER_NULL;
	}
	if (vad_npu_attr->model_name == NULL) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] ERROR: vad_npu_attr->model_name is NULL!\n",
			 __func__, 0x1838);
		return ERROR_TYPE_POINTER_NULL;
	}

	/* stAiDevCtrl + 4 holds a pointer to tAiMux */
	ak_thread_rwlock_rdlock(*(ak_rwlock_t **)(stAiDevCtrl.bytes + 4));
	device = *(unsigned char **)(stAiDevCtrl.bytes + 8);
	if (device == NULL) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] dev not enable!\n", __func__, 0x183d);
		return ERROR_AI_DEV_INFO_NULL;
	}
	if (*(void **)(device + 0x4c) == NULL) {
		result = InitChBufByChId(device, 0, 2);
		if (result != 0) {
			ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
				 "[%s:%d] ERROR: InitChBufByChId failed\n",
				 __func__, 0x183e);
			return result;
		}
	}
	channel = AiGetChnHandle(0, 2);
	if (channel == NULL) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] pstChn is NULL!\n", __func__, 0x1841);
		ak_thread_rwlock_unlock(*(ak_rwlock_t **)(stAiDevCtrl.bytes + 4));
		return ERROR_AI_CHN_INFO_NULL;
	}

	vad_type = vad_npu_attr->vad_attr.vad_type;
	name_size = strlen(vad_npu_attr->model_name) + 1;

	if ((vad_type & 0xf) == 1) {
		SetDetChNr((int *)(channel + 4), (void **)(channel + 0x18));
		vqe_attr = *(unsigned char **)(channel + 0x18);
		*(int *)(vqe_attr + 0xec) = 1;
	} else if ((vad_type & 0xf) == 2) {
		if (*(void **)(channel + 0x18) == NULL)
			SetDetChNrAndAgc((int *)(channel + 4),
					 (void **)(channel + 0x18));
		vqe_attr = *(unsigned char **)(channel + 0x18);
		*(int *)(vqe_attr + 0xec) = 1;
		*(int *)(vqe_attr + 0x30) = 1;
	}

	*(int *)(channel + 0x5c) = vad_npu_attr->vad_attr.vad_thresh;
	*(int *)(channel + 0x64) = vad_npu_attr->vad_attr.vad_level;
	*(int *)(channel + 0x60) = (vad_type & 0x8000) >> 15;
	*(int *)(channel + 0x4c) = 2;

	if (*(void **)(channel + 0x58) != NULL)
		ak_mem_free(*(void **)(channel + 0x58));
	*(void **)(channel + 0x58) = ak_mem_alloc(MODULE_ID_AI, name_size);
	if (*(void **)(channel + 0x58) == NULL) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] ERROR: Malloc ps8ModelName failed!\n",
			 __func__, 0x185f);
		ak_thread_rwlock_unlock(*(ak_rwlock_t **)(stAiDevCtrl.bytes + 4));
		return ERROR_TYPE_MALLOC_FAILED;
	}
	memset(*(void **)(channel + 0x58), 0, name_size);
	memcpy(*(void **)(channel + 0x58), vad_npu_attr->model_name, name_size);
	ak_thread_rwlock_unlock(*(ak_rwlock_t **)(stAiDevCtrl.bytes + 4));

	if (vad_npu_attr->vad_attr.enable == 1) {
		/* inlined DetectAICryEnable() */
		result = ak_ai_start_capture(2);
		if (result != 0) {
			ak_print(MODULE_ID_AI, LOG_LEVEL_NOTICE,
				 "[%s:%d] ERROR: start channel %d failed!\n",
				 "DetectAICryEnable", 0xc90, 2);
			return result;
		}

		ak_thread_rwlock_rdlock(*(ak_rwlock_t **)(stAiDevCtrl.bytes + 4));
		device = *(unsigned char **)(stAiDevCtrl.bytes + 8);
		if (device == NULL) {
			ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
				 "[%s:%d] dev not enable!\n",
				 "DetectAICryEnable", 0xc95);
			result = ERROR_AI_DEV_INFO_NULL;
			goto enable_unlock;
		}
		channel = AiGetChnHandle(0, 2);
		if (channel == NULL) {
			ak_print(MODULE_ID_AI, LOG_LEVEL_WARNING,
				 "[%s:%d] pstChn %d is NULL!\n",
				 "DetectAICryEnable", 0xc96, 2);
			result = ERROR_AI_CHN_INFO_NULL;
			goto enable_unlock;
		}
		result = AK_MPI_AUDIO_DETECT_Init(
			*(int *)(channel + 0x4c),
			*(unsigned int *)(device + 0x24),
			*(unsigned int *)(device + 0x28),
			*(unsigned int *)(device + 0x2c),
			2, channel + 0x58);
		if (result != 0)
			ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
				 "[%s:%d] ERROR: enable vad failed!\n",
				 "DetectAICryEnable", 0xc9d);
		else
			result = DetStartRunning(channel);
enable_unlock:
		ak_thread_rwlock_unlock(*(ak_rwlock_t **)(stAiDevCtrl.bytes + 4));
		return result;
	}

	if (vad_npu_attr->vad_attr.enable == 0) {
		/* inlined DetectAICryDisable() */
		ak_thread_rwlock_rdlock(*(ak_rwlock_t **)(stAiDevCtrl.bytes + 4));
		channel = AiGetChnHandle(0, 2);
		if (channel == NULL) {
			ak_thread_rwlock_unlock(
				*(ak_rwlock_t **)(stAiDevCtrl.bytes + 4));
			ak_print(MODULE_ID_AI, LOG_LEVEL_WARNING,
				 "[%s:%d] pstChn %d is NULL!\n",
				 "DetectAICryDisable", 0xcaf, 2);
			return ERROR_AI_CHN_INFO_NULL;
		}
		DetStopRunning(channel);
		result = AK_MPI_AUDIO_DETECT_DeInit(*(int *)(channel + 0x4c));
		ak_thread_rwlock_unlock(*(ak_rwlock_t **)(stAiDevCtrl.bytes + 4));
		if (result != 0) {
			ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
				 "[%s:%d] ERROR: Disable AI Cry failed!\n",
				 "DetectAICryDisable", 0xcb7);
			return result;
		}
		return ak_ai_stop_capture(2);
	}

	ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
		 "[%s:%d] Enable is invalid, Enable should be 0 or 1\n",
		 __func__, 0x186f);
	return 0;
}

int ak_ai_get_vad_npu_attr(int ai_handle_id,
			   struct ak_audio_vad_npu_attr *vad_npu_attr)
{
	unsigned char *channel;
	unsigned char *config;
	unsigned long vad_type;
	int result;
	(void)ai_handle_id;

	if (vad_npu_attr == NULL) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] ERROR: vad_npu_attr is NULL!\n",
			 __func__, 0x1884);
		return 0x100;
	}

	/* stAiDevCtrl + 4 holds a pointer to tAiMux */
	ak_thread_rwlock_rdlock(*(ak_rwlock_t **)(stAiDevCtrl.bytes + 4));
	/* channel 2 is used whatever ai_handle_id is (stock) */
	channel = AiGetChnHandle(0, 2);
	if (channel == NULL) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_WARNING,
			 "[%s:%d] pstChn %d is NULL!\n", __func__, 0x1889, 2);
		result = ERROR_AI_CHN_INFO_NULL;
	} else {
		/* channel + 0x18 is not checked for NULL (stock) */
		config = *(unsigned char **)(channel + 0x18);
		vad_npu_attr->vad_attr.vad_thresh = *(int *)(channel + 0x5c);
		vad_npu_attr->vad_attr.vad_level = *(int *)(channel + 0x64);
		vad_npu_attr->vad_attr.enable = *(int *)(channel + 0x44);
		if (*(int *)(config + 0xec) == 0)
			vad_type = *(int *)(channel + 0x60) != 0 ? 0x8023 : 0x23;
		else if (*(int *)(config + 0x30) == 0)
			vad_type = *(int *)(channel + 0x60) != 0 ? 0x8021 : 0x21;
		else
			vad_type = *(int *)(channel + 0x60) != 0 ? 0x8022 : 0x22;
		vad_npu_attr->vad_attr.vad_type = vad_type;
		vad_npu_attr->model_name = *(char **)(channel + 0x58);
		result = 0;
	}
	ak_thread_rwlock_unlock(*(ak_rwlock_t **)(stAiDevCtrl.bytes + 4));
	return result;
}

int ak_ai_get_handle_id(int dev_id, int *ai_handle_id)
{
	if ((unsigned int)dev_id > 2) {
		ak_print(5, 1, "[%s:%d] s32AiDevId=%d is invalid!\n",
			 "ak_ai_get_handle_id", 0x18ac, dev_id);
		return 0x05000003;
	}

	if (ai_handle_id == NULL) {
		ak_print(5, 1, "[%s:%d] ai_handle_id is NULL\n",
			 "ak_ai_get_handle_id", 0x18b1);
		return 0x100;
	}

	*ai_handle_id = 0;
	return 0;
}

int ak_ai_print_runtime_status(int ai_handle_id)
{
	unsigned char *device;
	unsigned char *channel;
	int result;

	if ((unsigned int)ai_handle_id > 8) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] s32AiChnId=%d is invalid!\n",
			 __func__, 0x18c6, ai_handle_id);
		return ERROR_AI_CHN_ID_NOT_SUPPORT;
	}

	/* stAiDevCtrl + 4 holds a pointer to tAiMux */
	ak_thread_rwlock_rdlock(*(ak_rwlock_t **)(stAiDevCtrl.bytes + 4));
	device = *(unsigned char **)(stAiDevCtrl.bytes + 8);
	if (device == NULL) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] dev not enable!\n", __func__, 0x18c9);
		result = ERROR_AI_DEV_INFO_NULL;
	} else {
		channel = AiGetChnHandle(0, ai_handle_id);
		if (channel == NULL) {
			ak_print(MODULE_ID_AI, LOG_LEVEL_WARNING,
				 "[%s:%d] pstChn %d is NULL!\n",
				 __func__, 0x18ca, ai_handle_id);
			result = ERROR_AI_CHN_INFO_NULL;
		} else {
			ak_print(MODULE_ID_AI, LOG_LEVEL_NOTICE,
				 "[%s:%d] read_dev_count=%d\n",
				 __func__, 0x18cc, *(int *)(device + 0x88));
			ak_print(MODULE_ID_AI, LOG_LEVEL_NOTICE,
				 "[%s:%d] get_frame_count=%d\n",
				 __func__, 0x18cd, *(int *)(channel + 0x38));
			ak_print(MODULE_ID_AI, LOG_LEVEL_NOTICE,
				 "[%s:%d] release_frame_count=%d\n",
				 __func__, 0x18ce, *(int *)(channel + 0x3c));
			result = 0;
		}
	}
	ak_thread_rwlock_unlock(*(ak_rwlock_t **)(stAiDevCtrl.bytes + 4));
	return result;
}

int ak_ai_save_aec_dump_file(int ai_handle_id, int enable)
{
	unsigned char *channel;
	int result;

	if ((unsigned int)ai_handle_id > 8) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] s32AiChnId=%d is invalid!\n",
			 __func__, 0x18e3, ai_handle_id);
		return ERROR_AI_CHN_ID_NOT_SUPPORT;
	}
	if ((unsigned int)enable > 1) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] enable must be 0 or 1\n", __func__, 0x18e5);
		return 0x101;
	}

	/* stAiDevCtrl + 4 holds a pointer to tAiMux */
	ak_thread_rwlock_rdlock(*(ak_rwlock_t **)(stAiDevCtrl.bytes + 4));
	if (*(void **)(stAiDevCtrl.bytes + 8) == NULL) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] dev not enable!\n", __func__, 0x18e9);
		result = ERROR_AI_DEV_INFO_NULL;
	} else {
		channel = AiGetChnHandle(0, ai_handle_id);
		if (channel == NULL) {
			ak_print(MODULE_ID_AI, LOG_LEVEL_WARNING,
				 "[%s:%d] pstChn %d is NULL!\n",
				 __func__, 0x18ea, ai_handle_id);
			result = ERROR_AI_CHN_INFO_NULL;
		} else if (*(int *)(channel + 0xc) != 0 &&
			   (result = SetDumpEnable((uint32_t *)(channel + 8),
						   enable)) != 0) {
			ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
				 "[%s:%d] SetDumpEnable failed!\n",
				 __func__, 0x18ee);
		} else {
			/* stock writes the channel under the read lock only */
			*(int *)(channel + 0x1c) = enable;
			result = 0;
		}
	}
	ak_thread_rwlock_unlock(*(ak_rwlock_t **)(stAiDevCtrl.bytes + 4));
	return result;
}

int ak_ai_set_aec_dump_file_info(int ai_handle_id,
				 struct ak_audio_save_file_info *save_file_info)
{
	unsigned char *device;
	unsigned char *channel;
	int result;

	if ((unsigned int)ai_handle_id > 8) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] s32AiChnId=%d is invalid!\n",
			 __func__, 0x1908, ai_handle_id);
		return ERROR_AI_CHN_ID_NOT_SUPPORT;
	}
	result = AiCheckSaveFileParam(save_file_info);
	if (result != 0) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] AiCheckSaveFileParam failed\n",
			 __func__, 0x190b);
		return result;
	}

	/* stAiDevCtrl + 4 holds a pointer to tAiMux */
	ak_thread_rwlock_wrlock(*(ak_rwlock_t **)(stAiDevCtrl.bytes + 4));
	device = *(unsigned char **)(stAiDevCtrl.bytes + 8);
	if (device == NULL) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] dev not enable!\n", __func__, 0x190f);
		result = ERROR_AI_DEV_INFO_NULL;
	} else if (*(void **)(device + ai_handle_id * 4 + 0x44) == NULL &&
		   (result = InitChBufByChId(device, 0, ai_handle_id)) != 0) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] ERROR: InitChBufByChId failed\n",
			 __func__, 0x1910);
	} else {
		channel = AiGetChnHandle(0, ai_handle_id);
		if (channel == NULL) {
			ak_print(MODULE_ID_AI, LOG_LEVEL_WARNING,
				 "[%s:%d] pstChn %d is NULL!\n",
				 __func__, 0x1911, ai_handle_id);
			result = ERROR_AI_CHN_INFO_NULL;
		} else {
			DumpFileSetInfo(save_file_info);
			if (*(int *)(channel + 0xc) != 0 &&
			    (result = SetDumpEnable((uint32_t *)(channel + 8),
						    save_file_info->enable)) != 0) {
				ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
					 "[%s:%d] SetDumpEnable failed!\n",
					 __func__, 0x1918);
			} else {
				*(int *)(channel + 0x1c) = save_file_info->enable;
				result = 0;
			}
		}
	}
	ak_thread_rwlock_unlock(*(ak_rwlock_t **)(stAiDevCtrl.bytes + 4));
	return result;
}

int ak_ai_get_dev_buf_size(int ai_handle_id, int *dev_buf_size)
{
	unsigned char *device;
	int sample_rate;
	int result;

	if (dev_buf_size == NULL) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] dev_buf_size is NULL\n", __func__, 0x1930);
		return 0x100;
	}
	if ((unsigned int)ai_handle_id > 8) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] s32AiChnId=%d is invalid!\n",
			 __func__, 0x1936, ai_handle_id);
		return ERROR_AI_CHN_ID_NOT_SUPPORT;
	}

	ak_thread_rwlock_rdlock(*(ak_rwlock_t **)(stAiDevCtrl.bytes + 4));
	device = *(unsigned char **)(stAiDevCtrl.bytes + 8);
	if (device == NULL) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] dev not enable!\n", __func__, 0x1939);
		result = ERROR_AI_DEV_INFO_NULL;
	} else {
		sample_rate = *(int *)(device + 0x24);
		if (sample_rate < 16000)
			*dev_buf_size = 512;
		else if (sample_rate < 32000)
			*dev_buf_size = 1024;
		else if (sample_rate > 48000)
			*dev_buf_size = 4096;
		else
			*dev_buf_size = 2048;
		result = 0;
	}
	ak_thread_rwlock_unlock(*(ak_rwlock_t **)(stAiDevCtrl.bytes + 4));
	return result;
}

int ak_ai_load_dev_conf(int dev_id, char *pch_conf_file, char *pch_section)
{
	struct {
		const char *key;
		char value[36];
	} entry = { "sync_comp", {0} };
	int result;

	if ((unsigned int)dev_id > 2) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] s32AiDevId=%d is invalid!\n", __func__,
			 0x1950, dev_id);
		return ERROR_AI_DEV_ID_NOT_SUPPORT;
	}
	if (pch_conf_file == NULL) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] pch_conf_file is NULL!\n", __func__, 0x1952);
		return 0x100;
	}
	if (pch_section == NULL) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] pch_section is NULL!\n", __func__, 0x1953);
		return 0x100;
	}
	if (strlen(pch_conf_file) > 256) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] pchConfFile length is too long!\n", __func__,
			 0x1956);
		return 0x101;
	}
	if (strlen(pch_section) > 64) {
		ak_print(MODULE_ID_AI, LOG_LEVEL_ERROR,
			 "[%s:%d] pchSection length is too long!\n", __func__,
			 0x195b);
		return 0x101;
	}

	/* stAiDevCtrl + 4 holds a pointer to tAiMux */
	ak_thread_rwlock_wrlock(*(ak_rwlock_t **)(stAiDevCtrl.bytes + 4));
	result = VqeParseStr(pch_conf_file, pch_section, &entry, 1);
	if (result == 0 && memcmp(entry.value, "(null)", strlen("(null)")) != 0)
		s32SyncComp = atoi(entry.value);
	ak_thread_rwlock_unlock(*(ak_rwlock_t **)(stAiDevCtrl.bytes + 4));
	return result;
}

int ak_ai_amp_register(struct ak_amp_msg_reg *amp_reg)
{
	return VqeRegisterRpmsg(0, (int *)amp_reg);
}

