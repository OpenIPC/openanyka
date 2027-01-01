// SPDX-License-Identifier: MIT
/* libplat_ao/ak_ao.c: reconstructed from the machine code of Anyka's AK3918AV130
 * libplat_ao, which is published without its source.
 */
#include "ak_thread.h"
#include "ak_common.h"
#include "ak_log.h"
#include "ak_mem.h"
#include "ak_dbg.h"
#include <stdio.h>
#include <string.h>
#include "ak_ao.h"
#include <stdint.h>
#include "ak_common_audio.h"
#include <stddef.h>
#include <sys/stat.h>
#include <unistd.h>
#include <stdlib.h>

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

static unsigned int DestroyChBuf(void *dev_ctrl);
static int AoSetDebugInfo(void *ao);
static void SetDbgNumInfo(int dev, int ch, char *title, int num);
static int AoOpenDbgFile(char *state, const char *path, const char *name);
static unsigned int *AoGetChnHandle(unsigned int dev_id, unsigned int channel_id);
static int AoSampleSoundModeCondition(int sample_rate, int idx);
static int InitChBuf(unsigned int dev_id, void *dev_ctrl);
static int InitChBufByChId(void *dev_ctrl, int dev_id, int channel_id);
static int EnableVqeBeforeEnableCh(unsigned int channel, char **attr, int type, unsigned int value);
static int InitDevMem(int dev_id);
static int AoSetSrcAndSpk(int dac_fd);
static int AoVqeDeinit(int *cnt, void *chn);
static int AoDevDeinit(int *dev_fd);
static int AoSetSourceAndGain(void *dev, int gain, int mute);
static void *AoPlayPcmThread(void *arg);
const char *ak_ao_get_version(void);
char *ak_ao_get_filter_info(void);
const char *AK_MPI_AO_GetVqeVersion(void);
int AK_MPI_AO_GetPubAttr(unsigned int dev_id, struct ak_audio_out_param *param);
int AK_MPI_AO_Enable(unsigned int dev_id);
unsigned int AK_MPI_AO_Disable(unsigned int dev_id);
unsigned int AK_MPI_AO_EnableChn(unsigned int dev_id, unsigned int chn_id);
int ak_ao_open(const struct ak_audio_out_param *param, int *ao_handle_id);
int AK_MPI_AO_DisableChn(unsigned int dev_id, unsigned int chn_id);
int ak_ao_close(int ao_handle_id);
int AK_MPI_AO_SetMute(unsigned int dev_id, unsigned int chn_id, unsigned int enable);
unsigned int AK_MPI_AO_GetMute(unsigned int dev_id, unsigned int chn_id, int *enable);
int ak_ao_set_gain(int ao_handle_id, int gain);
int ak_ao_get_gain(int ao_handle_id, int *gain);
int ak_ao_set_volume(int ao_handle_id, int db);
int ak_ao_get_volume(int ao_handle_id, int *db);
int AK_MPI_AO_EnableVqe(unsigned int dev_id, unsigned int chn_id, unsigned int vqe_type);
int AK_MPI_AO_DisableVqe(unsigned int dev_id, unsigned int chn_id, unsigned int vqe_type);
int ak_ao_enable_nr(int ao_handle_id, int enable);
int ak_ao_enable_eq(int ao_handle_id, int enable);
int ak_ao_enable_hs(int ao_handle_id, int enable);
int AK_MPI_AO_SetVqeAttr(int dev_id, int channel_id, int type, void *attr);
int AK_MPI_AO_GetVqeAttr(int dev_id, int channel_id, int type, void *attr);
int ak_ao_set_nr_attr(int ao_handle_id, struct ak_audio_nr_attr *nr_attr);
int ak_ao_get_nr_attr(int ao_handle_id, struct ak_audio_nr_attr *nr_attr);
int ak_ao_set_aslc_attr(int ao_handle_id, struct ak_audio_aslc_attr *aslc_attr);
int ak_ao_get_aslc_attr(int ao_handle_id, struct ak_audio_aslc_attr *aslc_attr);
int ak_ao_set_eq_attr(int ao_handle_id, struct ak_audio_eq_attr *eq_attr);
int ak_ao_get_eq_attr(int ao_handle_id, struct ak_audio_eq_attr *eq_attr);
int ak_ao_set_hs_attr(int ao_handle_id, struct ak_audio_hs_attr *hs_attr);
int ak_ao_get_hs_attr(int ao_handle_id, struct ak_audio_hs_attr *hs_attr);
int ak_ao_send_frame(int ao_handle_id, unsigned char *send_pcm_data, int send_pcm_len, int *play_pcm_len);
int ak_ao_flush(int ao_handle_id);
int ak_ao_save_file(int ao_handle_id, struct ak_audio_save_file_info *save_file_info);
int ak_ao_get_buf_status(int ao_handle_id, struct ak_dev_buf_status *buf_status);
int ak_ao_set_lib_print_level(int print_level);
unsigned int AK_MPI_AO_SetThreadPriority(unsigned int dev_id, int thread_type, int priority);
unsigned int AK_MPI_AO_GetThreadPriority(unsigned int dev_id, int thread_type, int *priority);
unsigned int AK_MPI_AO_SetDrvBufPeriods(unsigned int dev_id, unsigned int channel_id, unsigned int periods);
unsigned int AK_MPI_AO_GetDrvBufPeriods(unsigned int dev_id, unsigned int type, unsigned int *periods);
int ak_ao_set_driver_buf_periods(int periods);
int ak_ao_get_driver_buf_periods(int *periods);
int ak_ao_set_thread_priority(int priority);
int ak_ao_get_thread_priority(int *priority);
int ak_ao_cancel(int ao_handle_id);
int ak_ao_restart(int ao_handle_id);
int ak_ao_get_handle_id(int dev_id, int *ao_handle_id);
int ak_ao_print_runtime_status(int ao_handle_id);
int ak_ao_reset_params(int ao_handle_id, struct ak_audio_out_param *param);
int ak_ao_get_dev_buf_size(int ao_handle_id, int *dev_buf_size);
int ak_ao_get_params(int ao_handle_id, struct ak_audio_data_attr *pcm_attr);
int ak_ao_load_ch_conf(int ao_handle_id, char *pch_conf_file, char *pch_section);
unsigned int AK_MPI_AO_Dump(unsigned int dev_id, unsigned int channel_id, unsigned int enable);
unsigned int AK_MPI_AO_SetDumpCb(unsigned int dev_id, unsigned int chn_id, vqe_dump_callback_t callback);
int ak_ao_load_dev_conf(int dev_id, char *file, char *section);

extern ak_rwlock_t tAoMux;
static const char *const pchVqeTypeStr[];
extern int osal_ao_get_source(int dac_fd, unsigned int *source);
extern int osal_ao_set_source(int dac_fd, int source);
extern int osal_ao_enable_speaker(int dac_fd, unsigned int enable);
extern int VqeAoClose(unsigned int handle);
extern int osal_ao_clear_buffer(int dac_fd);
extern int osal_ao_set_gain(int dac_fd, unsigned int gain);
static int AoSetSrcAndSpk(int dac_fd);
extern int VqeGetDac(unsigned int handle, void *data, int data_len, int *out_len);
extern int osal_ao_write_data(int dac_fd, const void *data, int data_len,
                              int *written_len);
extern char *VqeGetFilterVersion(void);
extern const char *VqeGetVersion(void);
static int InitDevMem(int dev_id);
extern int VqeLoopbackOpen(unsigned int dev_id);
extern int VqeLoopbackClose(void);
extern int osal_ao_open(unsigned int dev_id, int *dac_fd);
extern int osal_ao_close(int dac_fd);
extern int osal_ao_get_spk_info(int dac_fd, uint32_t *spk_info);
extern const char *osal_get_version(void);
static unsigned int DestroyChBuf(void *dev_ctrl);
static unsigned int *AoGetChnHandle(unsigned int dev_id, unsigned int channel_id);
static int InitChBufByChId(void *dev_ctrl, int dev_id, int channel_id);
static void SetDbgNumInfo(int dev, int ch, char *title, int num);
static void *AoPlayPcmThread(void *arg);
static int AoVqeDeinit(int *cnt, void *chn);
static int AoDevDeinit(int *dev_fd);
extern int osal_ao_set_param(int dac_fd, void *dev_pars);
extern int osal_ao_start_playing(int dac_fd);
extern int osal_ao_get_dac_actual_rate(int dac_fd, unsigned int *sample_rate);
extern int osal_ao_get_gain(int dac_fd, unsigned int *gain);
extern int VqeAoOpen(int dev_id, int chn_id, struct ak_audio_data_attr *attr,
		     unsigned int actual_rate, char *conf_file, int *arg6,
		     int *user_id, int *dma_attr, int sync_comp);
extern int VqeSetAoAllConfig(unsigned int user_id, void *conf);
extern int VqeSetAoNr(uint32_t user_id, struct ak_audio_nr_attr *attr);
extern int VqeSetAoEq(uint32_t user_id, struct ak_audio_eq_attr *attr);
extern int VqeSetAoAslc(unsigned int handle, int *config);
extern int VqeSetAoHs(uint32_t user_id, struct ak_audio_hs_attr *attr);
static int InitChBuf(unsigned int dev_id, void *dev_ctrl);
static int AoSetDebugInfo(void *ao);
extern int AK_MPI_AO_Enable(unsigned int dev_id);
extern unsigned int AK_MPI_AO_EnableChn(unsigned int dev_id, unsigned int chn_id);
extern unsigned int AK_MPI_AO_Disable(unsigned int dev_id);
extern int AK_MPI_AO_DisableChn(unsigned int dev_id, unsigned int chn_id);
static int AoSetSourceAndGain(void *dev, int gain, int mute);
extern int AK_MPI_AO_SetMute(unsigned int dev_id, unsigned int chn_id,
			     unsigned int enable);
extern unsigned int AK_MPI_AO_GetMute(unsigned int dev_id, unsigned int chn_id, int *enable);
extern int VqeGetAoAslc(unsigned int handle, int *config);
static int EnableVqeBeforeEnableCh(unsigned int channel, char **attr, int type,
				   unsigned int value);
extern int VqeGetAoNr(uint32_t user_id, void *output);
extern int VqeGetAoEq(uint32_t user_id, void *output);
extern int VqeGetAoHs(uint32_t user_id, struct ak_audio_hs_attr *hs_attr);
extern int AK_MPI_AO_EnableVqe(unsigned int dev_id, unsigned int chn_id,
			       unsigned int vqe_type);
extern int AK_MPI_AO_DisableVqe(unsigned int dev_id, unsigned int chn_id,
				unsigned int vqe_type);
static int AoSampleSoundModeCondition(int sample_rate, int idx);
extern int AK_MPI_AO_SetVqeAttr(int dev_id, int channel_id, int type,
				void *attr);
extern int AK_MPI_AO_GetVqeAttr(int dev_id, int channel_id, int type,
				void *attr);
extern int VqeSendFarPcm(unsigned int handle, unsigned char *data, int len, int *sent);
extern int VqeAoFlush(unsigned int handle, int *flush);
static int AoOpenDbgFile(char *state, const char *path, const char *name);
extern int osal_ao_get_buf_status(int dac_fd, void *buf_status);
extern int VqeGetBufStatus(unsigned int handle, int *remain, int *total);
extern int VqeSetLibPrintLevel(int print_level);
extern unsigned int AK_MPI_AO_SetDrvBufPeriods(unsigned int dev_id, unsigned int channel_id, unsigned int periods);
extern unsigned int AK_MPI_AO_GetDrvBufPeriods(unsigned int dev_id, unsigned int type, unsigned int *periods);
extern unsigned int AK_MPI_AO_SetThreadPriority(unsigned int dev_id, int thread_type, int priority);
extern unsigned int AK_MPI_AO_GetThreadPriority(unsigned int dev_id, int thread_type, int *priority);
static unsigned int *AoGetChnHandle(unsigned int dev_id,
				    unsigned int channel_id);
extern unsigned int AK_MPI_AO_EnableChn(unsigned int dev_id,
					unsigned int channel_id);
extern int VqeParseStr(char *file, char *section, void *entries, int count);
extern int VqeAoLoadConf(unsigned int user_id, const char *file_name,
			 const char *section, void *entries, int entry_count);
extern int VqeEnableDump(int direction, uint32_t dev_id, int enable);
extern int VqeSetDumpCallback(vqe_dump_callback_t callback);

/* SDK ak_ao.o .rodata+0x5c, indexed by the VQE type. */
static const char *const pchVqeTypeStr[6] = {
	"NR", "AGC", "AEC", "EQ", "ASLC", "HS",
};
/*
 * SDK ak_ao.o .data, in stock order: the eight devices, then the lock of all of
 * them. The functions address it by byte offset. The section attribute keeps the
 * object, which holds a pointer, out of .data.rel. The edits above remove the
 * declarations of the other objects: the merger puts those first, and the compiler
 * would then place stAoDevCtrl behind them.
 */
static union {
	struct {
		void *dev[8];
		ak_rwlock_t *lock;
	} ctrl;
	char bytes[36];
} stAoDevCtrl __attribute__((section(".data"))) = {
	.ctrl = { .lock = &tAoMux },
};
static char achAoVersion[19] = "libplat_ao V1.4.00";
static int s32SyncComp = SYNC_COMPEN_STATUS;
static int s32AoPriority = AO_PRIORITY_DEF;
static unsigned int u32AoPrdNum = AO_DMA_PERIODS_DEF;

static unsigned int DestroyChBuf(void *dev_ctrl)
{
    char *dev = dev_ctrl;
    unsigned int i;
    if (!dev) {
        ak_print(6, 1, "[%s:%d] pstDev is null\n", "DestroyChBuf", 0x608);
        return 0x100;
    }
    for (i = 0; i < *(unsigned int *)(dev + 0x38); i++) {
        char **slot = (char **)(dev + 0x48 + i * 4);
        char *channel = *slot;
        if (!channel)
            continue;
        if (*(int *)(channel + 8)) {
            ak_print(6, 1, "[%s:%d] dev not disable chn id :%d!\n", "DestroyChBuf", 0x60e, i);
            return 0x0600001b;
        }
        if (*(void **)(channel + 0x10)) {
            ak_mem_free(*(void **)(channel + 0x10));
            *(void **)(*slot + 0x10) = 0;
            channel = *slot;
        }
        if (*(void **)(channel + 0x14)) {
            ak_mem_free(*(void **)(channel + 0x14));
            *(void **)(*slot + 0x14) = 0;
            channel = *slot;
        }
        ak_mem_free(channel);
        *slot = 0;
    }
    return 0;
}

static int AoSetDebugInfo(void *ao)
{
	ak_set_debug_num_info(MODULE_ID_AO, DBG_TYPE_PARAM, "AoSampleRate",
			      *(int *)((char *)ao + 0x28));
	ak_set_debug_num_info(MODULE_ID_AO, DBG_TYPE_PARAM, "AoSoundMode",
			      *(int *)((char *)ao + 0x30));
	ak_set_debug_num_info(MODULE_ID_AO, DBG_TYPE_PARAM, "AoSampleBits",
			      *(int *)((char *)ao + 0x2c));
	ak_set_debug_num_info(MODULE_ID_AO, DBG_TYPE_PARAM, "AoSrcCnt",
			      *(int *)((char *)ao + 0x34));
	ak_set_debug_num_info(MODULE_ID_AO, DBG_TYPE_PARAM, "AoChnCnt",
			      *(int *)((char *)ao + 0x38));
	return 0;
}

static void SetDbgNumInfo(int dev, int ch, char *title, int num)
{
	char buf[32];

	memset(buf, 0, sizeof(buf));
	if (strlen(title) > 0x16) {
		ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
			 "[%s:%d] ERROR: pcTitle too long!\n",
			 __func__, 0xde);
	}
	snprintf(buf, sizeof(buf), "Dev%d_Ch%d_%s", dev, ch, title);
	ak_set_debug_num_info(MODULE_ID_AO, DBG_TYPE_STAT, buf, num);
}

static int AoOpenDbgFile(char *state, const char *path, const char *name)
{
    char full_name[522];
    size_t length = strlen(path);
    FILE *file;

    if (length - 1 > 254) {
        ak_print(6, 1, "[%s:%d] pchFilePath length = %d ,        0< path_size < %d \n", "AoOpenDbgFile", 0x29c, (int)length, 256);
        return 0x101;
    }
    length = strlen(name);
    if (length - 1 > 254) {
        ak_print(6, 1, "[%s:%d] pchFileName length = %d ,      0< name_size < %d\n", "AoOpenDbgFile", 0x2a3, (int)length, 256);
        return 0x101;
    }
    memset(full_name, 0, sizeof(full_name));
    sprintf(full_name, "%s%s%s", path, name, "_input.pcm");
    ak_print(6, 3, "[%s:%d] input_full_name =%s\n", "AoOpenDbgFile", 0x2af, full_name);
    file = fopen(full_name, "w+");
    *(FILE **)(state + 0x20) = file;
    if (file)
        return 0;
    ak_print(6, 1, "[%s:%d] open %s error\n", "AoOpenDbgFile", 0x2b6, full_name);
    file = *(FILE **)(state + 0x20);
    if (file) {
        fclose(file);
        *(FILE **)(state + 0x20) = NULL;
        *(int *)(state + 0x24) = 0;
        *(int *)(state + 0x28) = 0;
    }
    return 0x10d;
}

static unsigned int *AoGetChnHandle(unsigned int dev_id, unsigned int channel_id)
{
	char *dev = *(char **)(stAoDevCtrl.bytes + dev_id * 4);
	unsigned int *channel;

	if (!dev) {
		ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
			 "[%s:%d] ERROR: apstAoDevArry[%d] is NULL\n",
			 "AoGetChnHandle", 0x315, dev_id);
		return 0;
	}
	if (channel_id > 1) {
		ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
			 "[%s:%d] ERROR: AoChnId is [0, %d],             AoChnId now is %d\n",
			 "AoGetChnHandle", 0x31c, *(int *)(dev + 0x38) - 1, channel_id);
		return 0;
	}
	channel = *(unsigned int **)(dev + 0x48 + channel_id * 4);
	if (!channel) {
		ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
			 "[%s:%d] ERROR: AoChn[%d] is NULL\n",
			 "AoGetChnHandle", 0x321, channel_id);
		return 0;
	}
	if (*channel != dev_id) {
		ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
			 "[%s:%d] AoDevId and AoChnId is not match\n",
			 "AoGetChnHandle", 0x326);
		return 0;
	}
	return channel;
}

static int AoSampleSoundModeCondition(int sample_rate, int idx)
{
	if (sample_rate == 8000 || sample_rate == 16000)
		return 0;

	ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
		 "[%s:%d] %s no support %d sample rate\n",
		 __func__, 0x412, pchVqeTypeStr[idx], sample_rate);
	return 0x101;
}

static int InitChBuf(unsigned int dev_id, void *dev_ctrl)
{
    char *dev = dev_ctrl;
    unsigned int i;
    for (i = 0; i < *(unsigned int *)(dev + 0x38); i++) {
        char **slot = (char **)(dev + 0x48 + i * 4);
        char *buffer;
        if (*slot)
            continue;
        buffer = ak_mem_alloc_(6, 0x38, "InitChBuf", ak_get_os_timestamp());
        *slot = buffer;
        if (!buffer) {
            ak_print(6, 1, "[%s:%d] ak_mem_alloc failed!\n", "InitChBuf", 0x5e4);
            return 0x102;
        }
        memset(buffer, 0, 0x38);
        buffer = *slot;
        *(unsigned int *)(buffer + 4) = i;
        *(unsigned int *)buffer = dev_id;
    }
    return 0;
}

static int InitChBufByChId(void *dev_ctrl, int dev_id, int channel_id)
{
	char *channel = (char *)dev_ctrl + channel_id * 4;
	void *buffer = *(void **)(channel + 0x48);

	if (buffer != NULL) {
		ak_print(MODULE_ID_AO, LOG_LEVEL_WARNING,
			 "[%s:%d] WARNING: s32AoChnId %d has exist\n",
			 "InitChBufByChId", 0x5f3, channel_id);
		return 0;
	}

	buffer = ak_mem_alloc_(MODULE_ID_AO, 0x38, "InitChBufByChId",
			       ak_get_os_timestamp());
	*(void **)(channel + 0x48) = buffer;
	if (buffer == NULL) {
		ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
			 "[%s:%d] ak_mem_alloc failed!\n", "InitChBufByChId",
			 0x5f9);
		return 0x102;
	}

	memset(buffer, 0, 0x38);
	*(int *)buffer = dev_id;
	*(int *)((char *)buffer + 0x34) = -1;
	return 0;
}

static int EnableVqeBeforeEnableCh(unsigned int channel, char **attr, int type, unsigned int value)
{
    char *p = *attr;
    if (!p) {
        p = ak_mem_alloc_(6, 0xbc, "EnableVqeBeforeEnableCh", ak_get_os_timestamp());
        *attr = p;
        if (!p) {
            ak_print(6, 1, "[%s:%d] ERROR: CH%d Malloc pstChn->pstAoVqeAttr failed!\n", "EnableVqeBeforeEnableCh", 0x4a5, channel);
            return 0x102;
        }
        memset(p, 0, 0xbc);
    }
    if (type == 3) {
        p[0x88] = value;
    } else if (type == 5) {
        if (!*(uint32_t *)(p + 0xa0))
            memset(p + 0xa0, 0, 0x1c);
        p = *attr;
        *(uint32_t *)(p + 0xa4) = value;
        *(uint32_t *)(p + 0xa0) = 0x1c;
    } else if (type == 0) {
        if (!*(uint32_t *)(p + 4))
            *(uint16_t *)p = 0xffd8;
        *(uint32_t *)(p + 4) = 12;
        *(uint32_t *)(p + 8) = value;
    } else {
        ak_print(6, 2, "[%s:%d] now not support type\n", "EnableVqeBeforeEnableCh", 0x4c2);
        return 0x101;
    }
    return 0;
}

static int InitDevMem(int dev_id)
{
	void *dev;

	dev = ak_mem_alloc_(MODULE_ID_AO, 0x50, "InitDevMem",
			    ak_get_os_timestamp());
	if (dev == NULL) {
		ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
			 "[%s:%d] ak_mem_alloc failed!\n", "InitDevMem", 0x63e);
		return 0x102;
	}

	memset(dev, 0, 0x50);
	*(int *)((char *)dev + 4) = -1;
	*(int *)((char *)dev + 0) = dev_id;
	*(void **)(stAoDevCtrl.bytes + dev_id * 4) = dev;
	memset((char *)dev + 0x28, 0, 0x1c);
	*(int *)((char *)dev + 0x48) = 0;
	*(int *)((char *)dev + 0x4c) = 0;
	ak_set_debug_num_info(MODULE_ID_AO, DBG_TYPE_STAT, "AoDevId", dev_id);
	return 0;
}

static int AoSetSrcAndSpk(int dac_fd)
{
    unsigned int source = 4;
    int ret = osal_ao_get_source(dac_fd, &source);

    if (ret) {
        ak_print(6, 1, "[%s:%d] ERROR: osal_ao_get_source failed, ret = %d\n",
                 __func__, 0x1ed, ret);
        return 0x06000011;
    }
    if (source == 0) {
        source = 4;
        ret = osal_ao_set_source(dac_fd, source);
        if (ret) {
            ak_print(6, 1, "[%s:%d] ERROR: osal_ao_set_source failed, ret = %d\n",
                     __func__, 0x1f1, ret);
            return 0x06000011;
        }
        ret = osal_ao_enable_speaker(dac_fd, 1);
        if (ret) {
            ak_print(6, 1, "[%s:%d] ERROR: osal_ao_enable_speaker failed, ret = %d\n",
                     __func__, 0x1f3, ret);
            return 0x06000011;
        }
    }
    return 0;
}

static int AoVqeDeinit(int *cnt, void *chn)
{
	if (chn != NULL) {
		if (VqeAoClose(*(unsigned int *)((char *)chn + 0x18)) != 0) {
			ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
				 "[%s:%d] VqeAoClose FAILED\n",
				 __func__, 0x57f);
		}
	}

	/* Stock writes the handle back even when chn is NULL (vendor bug, kept). */
	*(int *)((char *)chn + 0x18) = -1;
	*cnt = *cnt - 1;
	return 0;
}

static int AoDevDeinit(int *dev_fd)
{
	if (osal_ao_clear_buffer(*dev_fd) != 0) {
		ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
			 "[%s:%d] osal_ao_clear_buffer failed!\n",
			 __func__, 0x264);
		*dev_fd = -1;
		return -1;
	}
	return 0;
}

/*
 * dev is the AO device record; the DAC descriptor is at +4.
 * The mute branch is the vendor's AoSetMute(), which the compiler inlined here
 * and which has no symbol of its own.
 */
static int AoSetSourceAndGain(void *dev, int gain, int mute)
{
	int *dac_fd = (int *)((char *)dev + 4);
	unsigned int source;
	int ret;

	if (gain < 0 || gain > 6) {
		ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
			 "[%s:%d] ERROR: DAC s32Gain must in [%d, %d], no support %d\n",
			 "AoSetSourceAndGain", 0x209, 0, 6, gain);
		return 0x101;
	}

	if (mute == 1) {
		ak_print(MODULE_ID_AO, LOG_LEVEL_NOTICE,
			 "[%s:%d] Notice: mute, s32Source = %s\n",
			 "AoSetSourceAndGain", 0x210, "MUTE");

		/* AoSetMute() */
		source = 0;
		if (osal_ao_get_source(*dac_fd, &source)) {
			ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
				 "[%s:%d] osal_ao_get_source error\n",
				 "AoSetMute", 0x1db);
			return 0x06000011;
		}
		ak_print(MODULE_ID_AO, LOG_LEVEL_NOTICE,
			 "[%s:%d] ao gain source = %s\n",
			 "AoSetMute", 0x1df, source ? "DAC" : "MUTE");
		if (source && osal_ao_set_source(*dac_fd, 0)) {
			ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
				 "[%s:%d] osal_ao_set_source error\n",
				 "AoSetMute", 0x1e2);
			return 0x06000011;
		}
		return 0;
	}

	ret = AoSetSrcAndSpk(*dac_fd);
	if (ret) {
		/* The message names osal_ao_enable_speaker, as in stock. */
		ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
			 "[%s:%d] ERROR: osal_ao_enable_speaker failed, ret = %d\n",
			 "AoSetSourceAndGain", 0x214, ret);
		return 0x06000011;
	}
	ret = osal_ao_set_gain(*dac_fd, gain);
	if (ret) {
		ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
			 "[%s:%d] ERROR: osal_ao_set_gain failed, ret = %d\n",
			 "AoSetSourceAndGain", 0x217, ret);
		return 0x06000011;
	}
	return 0;
}

static void *AoPlayPcmThread(void *arg)
{
    char *dev = arg;
    char *channel;
    void *buffer;
    int sample_rate, buffer_size;
    int written_len = 0;
    int data_len = 0;

    ak_print(6, 4, "[%s:%d] thread id: %ld\n", __func__, 0x334,
             ak_thread_get_tid());
    ak_thread_set_name("mpp_ao");
    sample_rate = *(int *)(dev + 0x28);
    if (sample_rate < 16000)
        buffer_size = 512;
    else if (sample_rate < 32000)
        buffer_size = 1024;
    else if (sample_rate <= 48000)
        buffer_size = 2048;
    else
        buffer_size = 4096;
    buffer = ak_mem_alloc(6, buffer_size);
    if (!buffer) {
        ak_print(6, 1, "[%s:%d] calloc dac aslc buffer failed\n", __func__, 0x340);
        return NULL;
    }

    channel = *(char **)(dev + 0x48);
    if (!channel)
        channel = *(char **)(dev + 0x4c);

    while (dev[0x0c]) {
        ak_print(6, 5, "[%s:%d] sleep...\n", __func__, 0x34d);
        ak_thread_sem_wait((ak_sem_t *)(dev + 0x14));
        ak_print(6, 5, "[%s:%d] wakup...\n", __func__, 0x34f);
        data_len = 512;
        while (*(int *)(channel + 8)) {
            if (VqeGetDac(*(unsigned int *)(channel + 0x18), buffer,
                          buffer_size, &data_len)) {
                ak_print(6, 1, "[%s:%d] VqeGetDac failed\n", __func__, 0x355);
                break;
            }
            if (!data_len) {
                ak_print(6, 5, "[%s:%d] s32SendFrameCnt =%d\n", __func__, 0x35a,
                         *(int *)(channel + 0x2c));
                ak_print(6, 5, "[%s:%d] s32WrtToDrvCnt =%d\n", __func__, 0x35b,
                         *(int *)(channel + 0x30));
                break;
            }
            if (osal_ao_write_data(*(int *)(dev + 4), buffer, data_len,
                                   &written_len) == 0) {
                ++*(int *)(channel + 0x30);
            } else {
                ak_print(6, 1, "[%s:%d] write failed\n", __func__, 0x365);
                ak_sleep_ms(10);
            }
        }
    }

    ak_mem_free(buffer);
    ak_print(6, 4, "[%s:%d] ### thread id: %ld exit ###\n\n", __func__, 0x377,
             ak_thread_get_tid());
    ak_thread_exit();
    ak_print(6, 3, "[%s:%d] leaved...\n", __func__, 0x379);
    return NULL;
}

/* Version string in .data (stock ELF symbol achAoVersion, 19 bytes). */
const char *ak_ao_get_version(void)
{
	return achAoVersion;
}

char *ak_ao_get_filter_info(void)
{
	return VqeGetFilterVersion();
}

const char *AK_MPI_AO_GetVqeVersion(void)
{
	return VqeGetVersion();
}

int AK_MPI_AO_GetPubAttr(unsigned int dev_id, struct ak_audio_out_param *param)
{
	void *rwlock;
	void *dev;
	int ret;

	if (param == NULL) {
		ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
			 "[%s:%d] pstParam is NULL\n",
			 "AK_MPI_AO_GetPubAttr", 0x6DB);
		return 0x100;
	}
	if (dev_id > 1) {
		ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
			 "[%s:%d] s32AoDevId=%d is invalid!\n",
			 "AK_MPI_AO_GetPubAttr", 0x6DE, dev_id);
		return 0x06000003;
	}

	rwlock = *(void **)(stAoDevCtrl.bytes + 0x20);
	ak_thread_rwlock_rdlock((ak_rwlock_t *)rwlock);
	dev = *(void **)(stAoDevCtrl.bytes + dev_id * 4);
	if (dev == NULL) {
		ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
			 "[%s:%d] dev not enable!\n",
			 "AK_MPI_AO_GetPubAttr", 0x6E2);
		ret = 0x06000005;
	} else {
		memcpy(param, (char *)dev + 0x28, 0x1c);
		ret = 0;
	}
	ak_thread_rwlock_unlock((ak_rwlock_t *)rwlock);
	return ret;
}

int AK_MPI_AO_Enable(unsigned int dev_id)
{
    char *dev;
    int ret, count, i;
    uint32_t info = 0;
    ak_print(6,4,"[%s:%d] ao version: %s\n",__func__,0x6f7,achAoVersion);
    ak_set_debug_str_info(6,1,"ao_version",achAoVersion);
    ak_set_debug_str_info(6,1,"osal_version",(char *)osal_get_version());
    if (dev_id > 1) {
        ak_print(6,1,"[%s:%d] s32AoDevId=%d is invalid!\n",__func__,0x6fc,dev_id);
        return 0x06000003;
    }
    dev = *(char **)(stAoDevCtrl.bytes + dev_id * 4);
    if (!dev) {
        ret = InitDevMem(dev_id);
        if (ret) {
            ak_print(6,1,"[%s:%d] ERROR: IninDevMem failed!\n",__func__,0x703);
            goto out;
        }
        dev = *(char **)(stAoDevCtrl.bytes + dev_id * 4);
        if (!dev) {
            ak_print(6,1,"[%s:%d] dev not enable!\n",__func__,0x70a);
            ret = 0x06000005;
            goto out;
        }
    }
    if (*(int *)(dev+4) != -1) {
        ak_print(6,1,"[%s:%d] DEV alreadly enable!\n",__func__,0x723);
        ret = 0x0600000a;
        goto out;
    }
    if (osal_ao_open(dev_id,(int *)(dev+4))) {
        ak_print(6,1,"[%s:%d] osal_ao_open failed!\n",__func__,0x712);
        ret = 0x0600000a;
        goto fail;
    }
    if (AoSetSrcAndSpk(*(int *)(dev+4))) {
        ak_print(6,1,"[%s:%d]  AoSetSrcAndSpk faied!\n",__func__,0x718);
        ret = 0x06000011;
        goto fail;
    }
    if (VqeLoopbackOpen(dev_id)) {
        ak_print(6,2,"[%s:%d] Open loopback faied!\n",__func__,0x71e);
        VqeLoopbackClose();
        ret = 0x0600001e;
        goto fail;
    }
    ret = osal_ao_get_spk_info(*(int *)(dev+4), &info);
    if (ret < 0) {
        ak_print(6,1,"[%s:%d] ERROR: osal_ao_get_spk_info failed, ret = %d\n",__func__,0x72c,ret);
        ret = 0x109;
        goto fail;
    }
    ak_print(6,5,"[%s:%d] Notice: s32Info = %d\n",__func__,0x730,info);
    for (count = 0, i = 0; i < 32; i++) count += (info >> i) & 1;
    ak_print(6,5,"[%s:%d] Notice: s32SpkNum = %d, MIXER_OUT_SEL_DAC = %d\n",__func__,0x733,count,4);
    ret = ak_thread_sem_init((ak_sem_t *)(dev+0x14),0);
    if (ret) {
        ak_print(6,1,"[%s:%d] ERROR: ak_thread_sem_init, ret = %d\n",__func__,0x738,ret);
        ret = 0x0600001f;
        goto fail;
    }
    *(int *)(dev+0x24) = 0;
    ret = 0;
out:
    ak_print(6,5,"[%s:%d] leaved...\n",__func__,0x741);
    return ret;
fail:
    if (*(int *)(dev+4) >= 0) {
        osal_ao_close(*(int *)(dev+4));
        *(int *)(dev+4) = -1;
    }
    ak_print(6,3,"[%s:%d] leaved...,ret = %d\n",__func__,0x751,ret);
    return ret;
}

unsigned int AK_MPI_AO_Disable(unsigned int dev_id)
{
    char *dev;
    unsigned int ret;
    if (dev_id > 1) {
        ak_print(6, 1, "[%s:%d] s32AoDevId=%d is invalid!\n", "AK_MPI_AO_Disable", 0x75e, dev_id);
        return 0x06000003;
    }
    ak_thread_rwlock_wrlock(*(ak_rwlock_t **)(stAoDevCtrl.bytes + 0x20));
    dev = *(char **)(stAoDevCtrl.bytes + dev_id * 4);
    if (!dev) {
        ak_print(6, 1, "[%s:%d] dev not enable!\n", "AK_MPI_AO_Disable", 0x761);
        ret = 0x06000005;
    } else if (*(int *)(dev + 0x24)) {
        ak_print(6, 1, "[%s:%d] Has channels not be disable!\n", "AK_MPI_AO_Disable", 0x764);
        ret = 0x06000006;
    } else {
        ak_thread_sem_post((ak_sem_t *)(dev + 0x14));
        ak_thread_sem_destroy((ak_sem_t *)(dev + 0x14));
        if (*(int *)(dev + 4) < 0) {
            ak_print(6, 1, "[%s:%d] ao dev not open!\n", "AK_MPI_AO_Disable", 0x772);
            ret = 0x06000023;
        } else if (osal_ao_close(*(int *)(dev + 4))) {
            ak_print(6, 1, "[%s:%d] dac_dev_close failed!\n", "AK_MPI_AO_Disable", 0x76f);
            ret = 0x0600001a;
        } else {
            ret = 0;
        }
        *(int *)(dev + 4) = -1;
        if (DestroyChBuf(dev)) {
            ak_print(6, 1, "[%s:%d] ERROR: DestroyChBuf failed\n", "AK_MPI_AO_Disable", 0x777);
            ret = 0x100;
        }
        if (VqeLoopbackClose())
            ak_print(6, 1, "[%s:%d] close loopback failed!\n", "AK_MPI_AO_Disable", 0x77b);
        ak_mem_free(dev);
        *(char **)(stAoDevCtrl.bytes + dev_id * 4) = 0;
    }
    ak_thread_rwlock_unlock(*(ak_rwlock_t **)(stAoDevCtrl.bytes + 0x20));
    ak_print(6, 4, "[%s:%d] leave\n", "AK_MPI_AO_Disable", 0x784);
    return ret;
}

/*
 * Device record: +4 DAC descriptor, +8 play thread priority, +0xc play thread
 * run flag, +0x10 play thread, +0x24 enabled channel count, +0x28 sample rate,
 * +0x2c sample bits, +0x30 channel number, +0x38 channel count, +0x44 DMA
 * period count, +0x48 channel pointers.
 * Channel record (words): [0] device id, [1] channel id, [2] enable flag,
 * [4] configuration file, [5] attributes recorded before the enable
 * (struct ak_ao_vqe_config), [6] VQE user id, [13] a word VqeAoOpen() clears.
 *
 * AoDevInit(), AoDacSetParam(), AoSetChParam(), AoVqeInit(), SetVqeAllConf()
 * and AoPlayStartRunning() are inlined in stock; the messages keep their names.
 *
 * Uncertain: conf_file, arg6 and dma_attr of VqeAoOpen() are named from its
 * pseudo-C (it reads conf_file and conf_file + 0x100, sets *arg6 to 0 and
 * copies two words from dma_attr). Stock also zeroes 8 bytes for the actual
 * rate, of which only the first 4 are ever used.
 *
 * Stock takes no lock here.
 */
unsigned int AK_MPI_AO_EnableChn(unsigned int dev_id, unsigned int chn_id)
{
	char *dev;
	unsigned int *channel;
	struct ak_ao_vqe_config *conf;
	struct ak_audio_data_attr attr;
	unsigned int actual_rate = 0;
	unsigned int gain = 0;
	int dma_attr[2] = {0, 0};
	int user_id = -1;
	int ret;

	if (dev_id > 1) {
		ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
			 "[%s:%d] s32AoDevId=%d is invalid!\n",
			 "AK_MPI_AO_EnableChn", 0x7c3, dev_id);
		return ERROR_AO_DEV_ID_NOT_SUPPORT;
	}
	/*
	 * Stock accepts up to 6 here; AoGetChnHandle() then rejects ids over 1.
	 * For those ids the slot test and InitChBufByChId() below already reach
	 * past the 0x50 byte device record (vendor bug, kept).
	 */
	if (chn_id > 6) {
		ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
			 "[%s:%d] s32AoChnId=%d is invalid!\n",
			 "AK_MPI_AO_EnableChn", 0x7c4, chn_id);
		return ERROR_AO_CHN_ID_NOT_SUPPORT;
	}

	dev = *(char **)(stAoDevCtrl.bytes + dev_id * 4);
	if (dev == NULL) {
		ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
			 "[%s:%d] dev not enable!\n",
			 "AK_MPI_AO_EnableChn", 0x7c6);
		return ERROR_AO_DEV_INFO_NULL;
	}
	if (*(int *)(dev + 4) < 0) {
		ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
			 "[%s:%d] dev not open \n",
			 "AK_MPI_AO_EnableChn", 0x7c9);
		return ERROR_AO_DEV_NOT_OPEN;
	}
	if (*(int *)(dev + 0x28) == 0) {
		ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
			 "[%s:%d] dev not set pubattr\n",
			 "AK_MPI_AO_EnableChn", 0x7cf);
		return ERROR_AO_NOT_SET_PUBATTR;
	}
	if (*(void **)(dev + 0x48 + chn_id * 4) == NULL) {
		ret = InitChBufByChId(dev, dev_id, chn_id);
		if (ret != 0) {
			ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
				 "[%s:%d] ERROR: InitChBufByChId failed\n",
				 "AK_MPI_AO_EnableChn", 0x7d3);
			return ret;
		}
	}
	channel = AoGetChnHandle(dev_id, chn_id);
	if (channel == NULL) {
		ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
			 "[%s:%d] pstChn is NULL!\n",
			 "AK_MPI_AO_EnableChn", 0x7d4);
		return ERROR_AO_CHN_INFO_NULL;
	}
	if (channel[2] != 0) {
		ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
			 "[%s:%d] Channle enable already!\n",
			 "AK_MPI_AO_EnableChn", 0x7d7);
		return ERROR_AO_CHN_HAS_BEEN_ENABLED;
	}

	if (chn_id == 1) {
		/* Channel 1 only gets a copy of the first existing channel. */
		unsigned int count = *(unsigned int *)(dev + 0x38);
		unsigned int i;

		for (i = 0; i != count; i++) {
			void *src = *(void **)(dev + 0x48 + i * 4);

			if (src != NULL) {
				memcpy(*(void **)(dev + 0x4c), src, 0x38);
				break;
			}
		}
		return 0;
	}

	/* AoDevInit() */
	if (*(unsigned char *)(dev + 0xc) == 0) {
		struct akpcm_pars pars;
		int sample_rate;

		if (*(int *)(dev + 8) == 0)
			*(int *)(dev + 8) = 50;
		if (*(int *)(dev + 0x44) == 0)
			*(int *)(dev + 0x44) = 16;

		/* AoDacSetParam() */
		memset(&pars, 0, sizeof(pars));
		sample_rate = *(int *)(dev + 0x28);
		pars.rate = sample_rate;
		pars.channels = *(unsigned int *)(dev + 0x30);
		pars.sample_bits = *(unsigned int *)(dev + 0x2c);
		pars.periods = *(unsigned int *)(dev + 0x44);
		if (sample_rate < 16000)
			pars.period_bytes = 1024;
		else if (sample_rate < 32000)
			pars.period_bytes = 2048;
		else if (sample_rate <= 48000)
			pars.period_bytes = 4096;
		else
			pars.period_bytes = 8192;
		ak_print(MODULE_ID_AO, LOG_LEVEL_NOTICE,
			 "[%s:%d] NOTICE: stPcmPars.period_bytes = %d\n",
			 "AoDacSetParam", 0x232, pars.period_bytes);
		ak_print(MODULE_ID_AO, LOG_LEVEL_NOTICE,
			 "[%s:%d] NOTICE: stPcmPars.periods = %d\n",
			 "AoDacSetParam", 0x233, pars.periods);
		ak_set_debug_num_info(MODULE_ID_AO, DBG_TYPE_STAT,
				      "ao_period_bytes", pars.period_bytes);
		ak_set_debug_num_info(MODULE_ID_AO, DBG_TYPE_STAT,
				      "ao_periods", pars.periods);
		if (osal_ao_set_param(*(int *)(dev + 4), &pars) != 0) {
			ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
				 "[%s:%d] osal_ao_set_param error\n",
				 "AoDacSetParam", 0x239);
			ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
				 "[%s:%d] AoDacSetParam failed!\n",
				 "AoDevInit", 0x252);
			goto dev_init_failed;
		}
		ret = osal_ao_start_playing(*(int *)(dev + 4));
		if (ret != 0) {
			ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
				 "[%s:%d] ERROR: osal_ao_start_playing failed, ret = %d\n",
				 "AoDevInit", 0x256, ret);
			goto dev_init_failed;
		}
	} else {
		ak_print(MODULE_ID_AO, LOG_LEVEL_INFO,
			 "[%s:%d] DEV %d alreadly init\n",
			 "AoDevInit", 0x24b, *(int *)dev);
	}

	/* AoSetChParam() */
	if (channel[2] != 0) {
		ak_print(MODULE_ID_AO, LOG_LEVEL_WARNING,
			 "[%s:%d] AoChnId has enabled !\n",
			 "AoSetChParam", 0x276);
		ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
			 "[%s:%d] AiSetChParam had set\n",
			 "AK_MPI_AO_EnableChn", 0x7eb);
		return ERROR_AO_CHN_HAS_BEEN_ENABLED;
	}
	channel[0] = dev_id;
	channel[1] = chn_id;
	attr.sample_rate = *(int *)(dev + 0x28);
	attr.sample_bits = *(int *)(dev + 0x2c);
	attr.channel_num = *(int *)(dev + 0x30);

	/* AoVqeInit() */
	if (osal_ao_get_dac_actual_rate(*(int *)(dev + 4), &actual_rate) != 0)
		ak_print(MODULE_ID_AO, LOG_LEVEL_WARNING,
			 "[%s:%d] error, osal_ao_get_dac_actual_rate failed.\n",
			 "AoVqeInit", 0x54e);
	ak_set_debug_num_info(MODULE_ID_AO, DBG_TYPE_STAT, "ao_hw_sample",
			      actual_rate);
	dma_attr[0] = *(int *)(dev + 0x44);
	dma_attr[1] = *(int *)(dev + 8);
	if (VqeAoOpen(channel[0], channel[1], &attr, actual_rate,
		      (char *)(uintptr_t)channel[4], (int *)&channel[13],
		      &user_id, dma_attr, s32SyncComp) != 0) {
		ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
			 "[%s:%d] VqeAoOpen failed, s32VqeUserId = %d\n",
			 "AoVqeInit", 0x55a, user_id);
		goto vqe_init_failed;
	}
	channel[6] = user_id;

	/*
	 * SetVqeAllConf(): defaults when there is neither a configuration file
	 * nor a recorded attribute, else the recorded attributes that are set.
	 * The CH%d messages print the VQE user id, as in stock.
	 */
	ret = 0;
	conf = (struct ak_ao_vqe_config *)(uintptr_t)channel[5];
	if (conf == NULL && channel[4] == 0) {
		conf = ak_mem_alloc_(MODULE_ID_AO, sizeof(*conf),
				     "SetVqeAllConf",
				     (long)ak_get_os_timestamp());
		channel[5] = (uintptr_t)conf;
		if (conf == NULL) {
			ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
				 "[%s:%d] ERROR: CH%d Malloc pstChn->pstAoVqeAttr failed!\n",
				 "SetVqeAllConf", 0x50b, user_id);
			ret = ERROR_TYPE_MALLOC_FAILED;
			goto conf_done;
		}
		/* The crc fields are set to the size of their structure. */
		conf->nr_attr.noise_suppress_db = -40;
		conf->nr_attr.crc = sizeof(conf->nr_attr);
		conf->nr_attr.enable = 0;
		conf->aslc_attr.limit = 0x8000;
		conf->aslc_attr.aslc_db = 0;
		conf->aslc_attr.crc = sizeof(conf->aslc_attr);
		memset(&conf->eq_attr, 0, sizeof(conf->eq_attr));
		memset(&conf->hs_attr, 0, sizeof(conf->hs_attr));
		ret = VqeSetAoAllConfig(channel[6],
					(void *)(uintptr_t)channel[5]);
		if (ret != 0)
			ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
				 "[%s:%d] VqeSetAoAllConfig failed, ret = %d\n",
				 "SetVqeAllConf", 0x515, ret);
	} else if (conf != NULL) {
		if (conf->nr_attr.crc != 0 &&
		    VqeSetAoNr(channel[6], &conf->nr_attr) != 0) {
			ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
				 "[%s:%d] ERROR: CH%d VqeSetAoNr failed\n",
				 "SetVqeAllConf", 0x520, user_id);
			ret = ERROR_AO_VQE_ERROR;
			goto conf_done;
		}
		conf = (struct ak_ao_vqe_config *)(uintptr_t)channel[5];
		if (conf->eq_attr.enable != 0 &&
		    VqeSetAoEq(channel[6], &conf->eq_attr) != 0) {
			ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
				 "[%s:%d] ERROR: CH%d VqeSetAoEq failed\n",
				 "SetVqeAllConf", 0x526, user_id);
			ret = ERROR_AO_VQE_ERROR;
			goto conf_done;
		}
		conf = (struct ak_ao_vqe_config *)(uintptr_t)channel[5];
		if (conf->aslc_attr.crc != 0 &&
		    VqeSetAoAslc(channel[6], (int *)&conf->aslc_attr) != 0) {
			ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
				 "[%s:%d] ERROR: CH%d VqeSetAoAslc failed\n",
				 "SetVqeAllConf", 0x52c, user_id);
			ret = ERROR_AO_VQE_ERROR;
			goto conf_done;
		}
		conf = (struct ak_ao_vqe_config *)(uintptr_t)channel[5];
		if (conf->hs_attr.crc != 0 &&
		    VqeSetAoHs(channel[6], &conf->hs_attr) != 0) {
			ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
				 "[%s:%d] ERROR: CH%d VqeSetAoHs failed\n",
				 "SetVqeAllConf", 0x532, user_id);
			ret = ERROR_AO_VQE_ERROR;
		}
	}
conf_done:
	if (ret != 0) {
		VqeAoClose(user_id);
		channel[6] = -1;
	} else {
		ak_print(MODULE_ID_AO, LOG_LEVEL_INFO,
			 "[%s:%d] AiVqeInit success, s32VqeId = %d\n",
			 "AoVqeInit", 0x564, channel[6]);
	}
	SetDbgNumInfo(channel[0], channel[1], "VqeId", user_id);
	if (osal_ao_get_gain(*(int *)(dev + 4), &gain) != 0) {
		/* Stock leaves the VQE user open here. */
		ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
			 "[%s:%d] ERROR: Get gain failed\n",
			 "AoVqeInit", 0x569);
		goto vqe_init_failed;
	}
	memset(&channel[8], 0, 0xc);
	SetDbgNumInfo(channel[0], channel[1], "ao_gain", gain);
	/* Counted even when the VQE configuration failed (vendor bug, kept). */
	*(int *)(dev + 0x24) += 1;
	if (ret != 0)
		goto vqe_init_failed;

	/* AoPlayStartRunning() */
	if (*(unsigned char *)(dev + 0xc) == 1) {
		ak_print(MODULE_ID_AO, LOG_LEVEL_NOTICE,
			 "[%s:%d] Capture thread already start\n",
			 "AoPlayStartRunning", 0x387);
	} else {
		*(unsigned char *)(dev + 0xc) = 1;
		if (ak_thread_create((ak_pthread_t *)(dev + 0x10),
				     AoPlayPcmThread, dev,
				     ANYKA_THREAD_MIN_STACK_SIZE,
				     *(int *)(dev + 8)) != 0) {
			*(unsigned char *)(dev + 0xc) = 0;
			/* Stock prints its own error code, not the result. */
			ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
				 "[%s:%d] create capture_pcm_thread FAILED, ret=%d\n",
				 "AoPlayStartRunning", 0x390,
				 ERROR_AO_THREAD_CREATE_FAILED);
			ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
				 "[%s:%d] AoPlayStartRunning failed!\n",
				 "AK_MPI_AO_EnableChn", 0x7f8);
			if (AoVqeDeinit((int *)(dev + 0x24), channel) != 0)
				ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
					 "[%s:%d] VqeAoClose failed\n",
					 "AK_MPI_AO_EnableChn", 0x808);
			if (AoDevDeinit((int *)(dev + 4)) != 0)
				ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
					 "[%s:%d] AoDevDenit failed!\n",
					 "AK_MPI_AO_EnableChn", 0x80d);
			return ERROR_TYPE_INVALID_ARG;
		}
		ak_print(MODULE_ID_AO, LOG_LEVEL_INFO,
			 "[%s:%d] create capture pcm thread OK\n",
			 "AoPlayStartRunning", 0x393);
	}
	channel[2] = 1;
	return 0;

dev_init_failed:
	ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR, "[%s:%d] AoDevInit failed\n",
		 "AK_MPI_AO_EnableChn", 0x7e2);
	return ERROR_AO_DRIVER_FAILED;

vqe_init_failed:
	ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR, "[%s:%d] AoVqeInit failed!\n",
		 "AK_MPI_AO_EnableChn", 0x7f0);
	return ERROR_AO_VQE_ERROR;
}

int ak_ao_open(const struct ak_audio_out_param *param, int *ao_handle_id)
{
    uint32_t attr[7];
    unsigned int dev_id, count;
    int ret, line;
    char *dev;

    if (!param) {
        ak_print(6, 1, "[%s:%d] ERRROR: param is NULL!\n", "ak_ao_open", 0x67a);
        return 0x100;
    }
    attr[0] = param->pcm_data_attr.sample_rate;
    attr[1] = param->pcm_data_attr.sample_bits;
    attr[2] = param->pcm_data_attr.channel_num;
    dev_id = param->dev_id;
    attr[3] = 1; attr[4] = 1; attr[5] = 0; attr[6] = 0;
    if (attr[1] != 16) {
        ak_print(6, 1, "[%s:%d] sample bit only suppirt 16bit , now is %d \n", "AoCheckPubAttr", 0x128, attr[1]);
        goto invalid_attr;
    }
    if (attr[2] - 1 > 1) {
        ak_print(6, 1, "[%s:%d] SoundMode not support , now is %d \n", "AoCheckPubAttr", 0x12d, attr[2]);
        goto invalid_attr;
    }
    switch (attr[0]) {
    case 8000: case 9600: case 12000: case 11025: case 16000:
    case 22050: case 24000: case 32000: case 48000: case 44100: case 96000:
        break;
    default:
        ak_print(6, 1, "[%s:%d] sample rate not support, now is %d \n", "AoCheckPubAttr", 0x132, attr[0]);
        goto invalid_attr;
    }
    if (!ao_handle_id) {
        ak_print(6, 1, "[%s:%d] ao_handle_id is NULL \n", "AoCheckPubAttr", 0x140);
        goto invalid_attr;
    }
    if (dev_id > 1) {
        ak_print(6, 1, "[%s:%d] s32AoDevId=%d is invalid!\n", "ak_ao_open", 0x68b, dev_id);
        return 0x06000003;
    }
    ak_thread_rwlock_wrlock(*(ak_rwlock_t **)(stAoDevCtrl.bytes + 0x20));
    dev = *(char **)(stAoDevCtrl.bytes + dev_id * 4);
    if (dev) {
        if (dev[0x0c]) {
            ak_print(6, 1, "[%s:%d] chn alreadly enabled, can't set!\n", "ak_ao_open", 0x692);
            ret = 0x06000008;
            goto unlock;
        }
        if (*(uint32_t *)(dev + 0x34) != attr[3] || *(uint32_t *)(dev + 0x38) != attr[4]) {
            ak_print(6, 5, "[%s:%d] reset u32ChnCnt!\n", "ak_ao_open", 0x699);
            DestroyChBuf(dev);
            dev = *(char **)(stAoDevCtrl.bytes + dev_id * 4);
            memcpy(dev + 0x28, attr, sizeof(attr));
            ret = InitChBuf(dev_id, dev);
            if (ret)
                goto unlock;
            dev = *(char **)(stAoDevCtrl.bytes + dev_id * 4);
        } else {
            memcpy(dev + 0x28, attr, sizeof(attr));
        }
        AoSetDebugInfo(dev);
        dev = *(char **)(stAoDevCtrl.bytes + dev_id * 4);
        count = (*(uint32_t *)(dev + 0x48) != 0) + (*(uint32_t *)(dev + 0x4c) != 0);
        if (attr[4] < count) {
            ak_print(6, 1, "[%s:%d] u32ChnCnt is %d, but enable channel count is %d\n", "CheckChCnt", 0x3a3, count, attr[4]);
            ret = 0x101;
        } else {
            ret = InitChBuf(dev_id, dev);
        }
        goto unlock;
    }
    ret = InitDevMem(dev_id);
    if (ret) {
        ak_print(6, 1, "[%s:%d] ERROR: IninDevMem failed!\n", "ak_ao_open", 0x6b4);
        goto unlock;
    }
    dev = *(char **)(stAoDevCtrl.bytes + dev_id * 4);
    memcpy(dev + 0x28, attr, sizeof(attr));
    AoSetDebugInfo(dev);
    ret = AK_MPI_AO_Enable(dev_id);
    if (ret) {
        line = 0x6bd;
    } else {
        ret = AK_MPI_AO_EnableChn(dev_id, 0);
        if (!ret) {
            *ao_handle_id = 0;
            goto unlock;
        }
        line = 0x6c4;
    }
    ak_print(6, 1, "[%s:%d] ERROR: IninDevMem failed!\n", "ak_ao_open", line);
    ak_mem_free(*(char **)(stAoDevCtrl.bytes + dev_id * 4));
    *(char **)(stAoDevCtrl.bytes + dev_id * 4) = 0;
unlock:
    ak_thread_rwlock_unlock(*(ak_rwlock_t **)(stAoDevCtrl.bytes + 0x20));
    return ret;
invalid_attr:
    ak_print(6, 1, "[%s:%d] AoCheckPubAttr failed \n", "ak_ao_open", 0x688);
    return 0x101;
}

/*
 * Device record: +4 DAC descriptor, +0xc play thread run flag, +0x10 play
 * thread, +0x14 its semaphore, +0x24 enabled channel count, +0x48 channel
 * pointers (so +0x4c is channel 1).
 * Channel record: +8 enable flag, +0x20 FILE pointer. The meaning of the two
 * words cleared after it (+0x24, +0x28) is not known from this function.
 */
int AK_MPI_AO_DisableChn(unsigned int dev_id, unsigned int chn_id)
{
	char *dev;
	char *chn;
	int ret;

	if (dev_id > 1) {
		ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
			 "[%s:%d] s32AoDevId=%d is invalid!\n",
			 __func__, 0x820, dev_id);
		return 0x06000003;
	}
	/* Stock accepts up to 6 here; AoGetChnHandle() then rejects ids over 1. */
	if (chn_id > 6) {
		ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
			 "[%s:%d] s32AoChnId=%d is invalid!\n",
			 __func__, 0x821, chn_id);
		return 0x06000004;
	}

	ak_thread_rwlock_wrlock(*(ak_rwlock_t **)(stAoDevCtrl.bytes + 0x20));
	dev = *(char **)(stAoDevCtrl.bytes + dev_id * 4);
	if (!dev) {
		ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
			 "[%s:%d] dev not enable!\n", __func__, 0x823);
		ret = 0x06000005;
		goto unlock;
	}
	chn = (char *)AoGetChnHandle(dev_id, chn_id);
	if (!chn) {
		ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
			 "[%s:%d] pstChn is NULL!\n", __func__, 0x824);
		ret = 0x06000006;
		goto unlock;
	}

	if (chn_id == 1) {
		if (*(void **)(dev + 0x4c))
			ak_mem_free(*(void **)(dev + 0x4c));
		*(void **)(dev + 0x4c) = NULL;
		ret = 0;
		goto unlock;
	}

	ret = 0;
	if (*(int *)(chn + 8)) {
		*(int *)(chn + 8) = 0;
		if (AoVqeDeinit((int *)(dev + 0x24), chn)) {
			ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
				 "[%s:%d] VqeAoClose failed\n", __func__, 0x831);
			ret = 0x06000016;
		}
		if (*(int *)(dev + 0x24) == 0) {
			/* Last channel: stop the play thread and the device. */
			*(unsigned char *)(dev + 0xc) = 0;
			ak_thread_sem_post((ak_sem_t *)(dev + 0x14));
			ak_print(MODULE_ID_AO, LOG_LEVEL_NOTICE,
				 "[%s:%d] join play pcm thread...\n",
				 __func__, 0x839);
			ak_thread_join(*(ak_pthread_t *)(dev + 0x10));
			ak_print(MODULE_ID_AO, LOG_LEVEL_NOTICE,
				 "[%s:%d] play pcm thread join OK\n",
				 __func__, 0x83c);
			if (*(void **)(dev + 0x4c))
				ak_mem_free(*(void **)(dev + 0x4c));
			*(void **)(dev + 0x4c) = NULL;
			if (AoDevDeinit((int *)(dev + 4))) {
				ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
					 "[%s:%d] AoDevDenit failed!\n",
					 __func__, 0x841);
				ret = 0x06000011;
				/* Stock leaves the channel's file open here. */
				goto unlock;
			}
		}
	}
	if (*(FILE **)(chn + 0x20)) {
		fclose(*(FILE **)(chn + 0x20));
		*(FILE **)(chn + 0x20) = NULL;
		*(int *)(chn + 0x24) = 0;
		*(int *)(chn + 0x28) = 0;
	}

unlock:
	ak_thread_rwlock_unlock(*(ak_rwlock_t **)(stAoDevCtrl.bytes + 0x20));
	ak_print(MODULE_ID_AO, LOG_LEVEL_NOTICE,
		 "[%s:%d] leave\n", __func__, 0x851);
	return ret;
}

int ak_ao_close(int ao_handle_id)
{
    char *dev;
    int enabled, ret;
    if (ao_handle_id) {
        ak_print(6,1,"[%s:%d] ERROR: ao_handle_id error!\n",__func__,0x795);
        return 0x101;
    }
    ak_print(6,3,"[%s:%d] Enter...\n",__func__,0x798);
    ak_thread_rwlock_wrlock(*(ak_rwlock_t **)(stAoDevCtrl.bytes+0x20));
    dev = *(char **)stAoDevCtrl.bytes;
    if (!dev) {
        ak_print(6,1,"[%s:%d] dev not enable!\n",__func__,0x7a1);
        ak_thread_rwlock_unlock(*(ak_rwlock_t **)(stAoDevCtrl.bytes+0x20));
        ret = 0x06000005;
    } else {
        enabled = *(int *)(dev+0x24);
        ak_thread_rwlock_unlock(*(ak_rwlock_t **)(stAoDevCtrl.bytes+0x20));
        if (enabled) AK_MPI_AO_DisableChn(0,0);
        AK_MPI_AO_Disable(0);
        ret = 0;
    }
    ak_print(6,3,"[%s:%d] leaved...\n",__func__,0x7b2);
    return ret;
}

/*
 * Device record: +4 is the DAC descriptor.
 * The debug title part at the end is the vendor's SetDevDbgNumInfo(), which the
 * compiler inlined here and which has no symbol of its own.
 */
int AK_MPI_AO_SetMute(unsigned int dev_id, unsigned int chn_id,
		      unsigned int enable)
{
	const char *title = "HpMuteEna";
	unsigned int gain = 0;
	char buf[32];
	char *dev;
	int ret;

	if (dev_id > 1) {
		ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
			 "[%s:%d] s32AoDevId=%d is invalid!\n",
			 "AK_MPI_AO_SetMute", 0x864, dev_id);
		return ERROR_AO_DEV_ID_NOT_SUPPORT;
	}
	if (chn_id > 6) {
		ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
			 "[%s:%d] s32AoChnId=%d is invalid!\n",
			 "AK_MPI_AO_SetMute", 0x865, chn_id);
		return ERROR_AO_CHN_ID_NOT_SUPPORT;
	}
	if (enable > 1) {
		ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
			 "[%s:%d] ERROR: Invalid enable = %d,                    enable must in [0,1]\n",
			 "AK_MPI_AO_SetMute", 0x869, enable);
		return 0x101;
	}

	ak_thread_rwlock_rdlock(*(ak_rwlock_t **)(stAoDevCtrl.bytes + 0x20));
	dev = *(char **)(stAoDevCtrl.bytes + dev_id * 4);
	if (!dev) {
		ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
			 "[%s:%d] dev not enable!\n",
			 "AK_MPI_AO_SetMute", 0x86e);
		ret = ERROR_AO_DEV_INFO_NULL;
		goto unlock;
	}

	ak_print(MODULE_ID_AO, LOG_LEVEL_NORMAL, "[%s:%d] set mute %d\n",
		 "AK_MPI_AO_SetMute", 0x870, enable);

	/* The current gain is written back when the output is unmuted. */
	if (osal_ao_get_gain(*(int *)(dev + 4), &gain)) {
		ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
			 "[%s:%d] ERROR: Get gain failed\n",
			 "AK_MPI_AO_SetMute", 0x874);
		ret = ERROR_AO_DRIVER_FAILED;
		goto unlock;
	}
	ret = AoSetSourceAndGain(dev, gain, enable);
	if (ret) {
		/* The message names AK_MPI_AO_SetGain, as in stock. */
		ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
			 "[%s:%d] ERROR: AK_MPI_AO_SetGain, ret = %d\n",
			 "AK_MPI_AO_SetMute", 0x879, ret);
		goto unlock;
	}

	/* SetDevDbgNumInfo() */
	memset(buf, 0, sizeof(buf));
	if (strlen(title) > 0x16) {
		ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
			 "[%s:%d] ERROR: pcTitle too long!\n",
			 "SetDevDbgNumInfo", 0xf0);
	}
	snprintf(buf, sizeof(buf), "Dev%d_%s", dev_id, title);
	ak_set_debug_num_info(MODULE_ID_AO, DBG_TYPE_STAT, buf, enable);

unlock:
	ak_thread_rwlock_unlock(*(ak_rwlock_t **)(stAoDevCtrl.bytes + 0x20));
	ak_print(MODULE_ID_AO, LOG_LEVEL_NOTICE, "[%s:%d] leave\n",
		 "AK_MPI_AO_SetMute", 0x880);
	return ret;
}

unsigned int AK_MPI_AO_GetMute(unsigned int dev_id, unsigned int chn_id, int *enable)
{
    char *dev;
    unsigned int source = 0;
    int ret;
    ak_rwlock_t *lock;
    if (dev_id > 1) {
        ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR, "[%s:%d] s32AoDevId=%d is invalid!\n", "AK_MPI_AO_GetMute", 0x892, dev_id);
        return 0x06000003;
    }
    if (chn_id > 6) {
        ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR, "[%s:%d] s32AoChnId=%d is invalid!\n", "AK_MPI_AO_GetMute", 0x893, chn_id);
        return 0x06000004;
    }
    if (!enable) {
        ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR, "[%s:%d] ERROR: ps32Enable is NULL\n", "AK_MPI_AO_GetMute", 0x896);
        return 0x101;
    }
    lock = *(ak_rwlock_t **)(stAoDevCtrl.bytes + 0x20);
    ak_thread_rwlock_rdlock(lock);
    dev = *(char **)(stAoDevCtrl.bytes + dev_id * 4);
    if (!dev) {
        ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR, "[%s:%d] dev not enable!\n", "AK_MPI_AO_GetMute", 0x89b);
        ret = 0x06000005;
    } else {
        ret = osal_ao_get_source(*(int *)(dev + 4), &source);
        if (ret)
            ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR, "[%s:%d] ERROR: AK_MPI_AO_SetGain, ret = %d\n", "AK_MPI_AO_GetMute", 0x89f, ret);
        else
            *enable = source == 0;
    }
    ak_thread_rwlock_unlock(*(ak_rwlock_t **)(stAoDevCtrl.bytes + 0x20));
    return ret;
}

int ak_ao_set_gain(int ao_handle_id, int gain)
{
	char *dev;
	int ret;

	if (ao_handle_id != 0) {
		ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
			 "[%s:%d] ERROR: ao_handle_id error!\n",
			 __func__, 0x8bc);
		return 0x101;
	}

	/* A gain of 0 mutes the output; the stored gain is left alone. */
	if (gain == 0)
		return AK_MPI_AO_SetMute(0, 0, 1);

	/* stAoDevCtrl + 0x20 holds a pointer to tAoMux */
	ak_thread_rwlock_rdlock(*(ak_rwlock_t **)(stAoDevCtrl.bytes + 0x20));
	dev = *(char **)stAoDevCtrl.bytes;
	if (!dev) {
		ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
			 "[%s:%d] dev not enable!\n", __func__, 0x8c8);
		ret = ERROR_AO_DEV_INFO_NULL;
		goto unlock;
	}
	if (!AoGetChnHandle(0, 0)) {
		ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
			 "[%s:%d] pstChn is NULL!\n", __func__, 0x8c9);
		ret = ERROR_AO_CHN_INFO_NULL;
		goto unlock;
	}

	ak_print(MODULE_ID_AO, LOG_LEVEL_NORMAL, "[%s:%d] set gain %d\n",
		 __func__, 0x8cc, gain);

	ret = AoSetSourceAndGain(dev, gain, 0);
	if (ret) {
		ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
			 "[%s:%d] ERROR: AK_MPI_AO_SetGain, ret = %d\n",
			 __func__, 0x8d0, ret);
		goto unlock;
	}
	SetDbgNumInfo(0, 0, "ao_gain", gain);

unlock:
	ak_thread_rwlock_unlock(*(ak_rwlock_t **)(stAoDevCtrl.bytes + 0x20));
	ak_print(MODULE_ID_AO, LOG_LEVEL_NOTICE, "[%s:%d] leave\n",
		 __func__, 0x8d8);
	return ret;
}

int ak_ao_get_gain(int ao_handle_id, int *gain)
{
    int mute = 0;
    int ret;
    char *dev;
    if (ao_handle_id != 0) {
        ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR, "[%s:%d] ERROR: ao_handle_id error!\n", "ak_ao_get_gain", 0x8eb);
        return 0x101;
    }
    if (!gain) {
        ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR, "[%s:%d] gain is NULL\n", "ak_ao_get_gain", 0x8f0);
        return 0x100;
    }
    ret = AK_MPI_AO_GetMute(0, 0, &mute);
    if (ret)
        return ret;
    if (mute == 1) {
        *gain = 0;
        return 0;
    }
    ak_thread_rwlock_rdlock(*(ak_rwlock_t **)(stAoDevCtrl.bytes + 0x20));
    dev = *(char **)stAoDevCtrl.bytes;
    if (!dev) {
        ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR, "[%s:%d] dev not enable!\n", "ak_ao_get_gain", 0x903);
        ret = 0x06000005;
    } else if (osal_ao_get_gain(*(int *)(dev + 4), (unsigned int *)gain)) {
        ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR, "[%s:%d] ERROR: Get gain failed\n", "ak_ao_get_gain", 0x907);
        ret = 0x06000011;
    }
    ak_thread_rwlock_unlock(*(ak_rwlock_t **)(stAoDevCtrl.bytes + 0x20));
    return ret;
}

int ak_ao_set_volume(int ao_handle_id, int db)
{
    char *dev, *attr;
    unsigned int *channel;
    int config[3] = {0, 0, 0}, ret;
    if ((unsigned int)db + 90U > 110U) {
        ak_print(6, 1, "[%s:%d] db =%d, db must in [-90, 20]\n", "ak_ao_set_volume", 0x91c, db);
        return 0x101;
    }
    if (ao_handle_id != 0) {
        ak_print(6, 1, "[%s:%d] ERROR: ao_handle_id error!\n", "ak_ao_set_volume", 0x920);
        return 0x101;
    }
    ak_thread_rwlock_rdlock(*(ak_rwlock_t **)(stAoDevCtrl.bytes + 0x20));
    dev = *(char **)stAoDevCtrl.bytes;
    if (!dev) {
        ak_print(6, 1, "[%s:%d] dev not enable!\n", "ak_ao_set_volume", 0x92a);
        ret = 0x06000005;
    } else if (!*(void **)(dev + 0x48) && (ret = InitChBufByChId(dev, 0, 0)) != 0) {
        ak_print(6, 1, "[%s:%d] ERROR: InitChBufByChId failed\n", "ak_ao_set_volume", 0x92b);
    } else if (!(channel = AoGetChnHandle(0, 0))) {
        ak_print(6, 1, "[%s:%d] pstChn is NULL!\n", "ak_ao_set_volume", 0x92c);
        ret = 0x06000006;
    } else if (!channel[2]) {
        attr = (char *)(uintptr_t)channel[5];
        if (!attr) {
            attr = ak_mem_alloc_(6, 0xbc, "SetDigitalGainBeforeEnableCh", (long)ak_get_os_timestamp());
            channel[5] = (uintptr_t)attr;
            if (!attr) {
                ak_print(6, 1, "[%s:%d] ERROR: CH%d Malloc pstChn->pstAoVqeAttr failed!\n", "SetDigitalGainBeforeEnableCh", 0x4d9, 0);
                ret = 0x102;
                goto out;
            }
            memset(attr, 0, 0xbc);
            attr = (char *)(uintptr_t)channel[5];
        }
        *(int *)(attr + 0x98) = db;
        if (!*(int *)(attr + 0x9c))
            *(int *)(attr + 0x94) = 0x8000;
        *(int *)(attr + 0x9c) = 12;
        ret = 0;
    } else if (VqeGetAoAslc(channel[6], config)) {
        ak_print(6, 1, "[%s:%d] VqeGetAoAslc failed\n", "ak_ao_set_volume", 0x933);
        ret = 0x06000016;
    } else {
        config[1] = db;
        if (VqeSetAoAslc(channel[6], config)) {
            ak_print(6, 1, "[%s:%d] VqeSetAoAslc failed!\n", "ak_ao_set_volume", 0x939);
            ret = 0x06000016;
        } else {
            ret = 0;
        }
    }
out:
    ak_thread_rwlock_unlock(*(ak_rwlock_t **)(stAoDevCtrl.bytes + 0x20));
    return ret;
}

int ak_ao_get_volume(int ao_handle_id, int *db)
{
    unsigned int *channel;
    int config[3] = {0, 0, 0}, ret;
    if (!db) {
        ak_print(6, 1, "[%s:%d] ps32DGain is NULL\n", "ak_ao_get_volume", 0x94e);
        return 0x100;
    }
    if (ao_handle_id != 0) {
        ak_print(6, 1, "[%s:%d] ERROR: ao_handle_id error!\n", "ak_ao_get_volume", 0x952);
        return 0x101;
    }
    ak_thread_rwlock_rdlock(*(ak_rwlock_t **)(stAoDevCtrl.bytes + 0x20));
    if (!*(char **)stAoDevCtrl.bytes) {
        ak_print(6, 1, "[%s:%d] dev not enable!\n", "ak_ao_get_volume", 0x95c);
        ret = 0x06000005;
    } else if (!(channel = AoGetChnHandle(0, 0))) {
        ak_print(6, 1, "[%s:%d] pstChn is NULL!\n", "ak_ao_get_volume", 0x95d);
        ret = 0x06000006;
    } else if (!channel[2]) {
        if (!channel[5]) {
            ak_print(6, 1, "[%s:%d]  not set digital gain and not enablechn\n", "ak_ao_get_volume", 0x969);
            ret = 0x06000021;
        } else {
            *db = *(int *)((char *)(uintptr_t)channel[5] + 0x98);
            ret = 0;
        }
    } else {
        ret = VqeGetAoAslc(channel[6], config);
        if (ret) {
            ak_print(6, 1, "[%s:%d] VqeGetAoAslc failed!\n", "ak_ao_get_volume", 0x971);
            *db = 0;
        } else {
            *db = config[1];
        }
    }
    ak_thread_rwlock_unlock(*(ak_rwlock_t **)(stAoDevCtrl.bytes + 0x20));
    return ret;
}

/*
 * vqe_type 0 is noise reduction, 3 the equalizer and 5 howling suppression
 * (from the ak_ao_enable_nr/eq/hs() callers). The other values up to 6 pass
 * the range check but are only logged, and 0 is returned.
 */
int AK_MPI_AO_EnableVqe(unsigned int dev_id, unsigned int chn_id,
			unsigned int vqe_type)
{
	char *dev;
	unsigned int *channel;
	int ret;

	if (vqe_type > 6) {
		ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
			 "[%s:%d] enVqeType is out of range\n",
			 "AK_MPI_AO_EnableVqe", 0x988);
		return 0x101;
	}
	if (dev_id > 1) {
		ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
			 "[%s:%d] s32AoDevId=%d is invalid!\n",
			 "AK_MPI_AO_EnableVqe", 0x98c, dev_id);
		return 0x06000003;
	}
	/* Stock accepts up to 6 here; AoGetChnHandle() then rejects ids over 1. */
	if (chn_id > 6) {
		ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
			 "[%s:%d] s32AoChnId=%d is invalid!\n",
			 "AK_MPI_AO_EnableVqe", 0x98d, chn_id);
		return 0x06000004;
	}

	/* Stock takes the lock for reading although it may allocate the channel. */
	ak_thread_rwlock_rdlock(*(ak_rwlock_t **)(stAoDevCtrl.bytes + 0x20));
	dev = *(char **)(stAoDevCtrl.bytes + dev_id * 4);
	if (!dev) {
		ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
			 "[%s:%d] dev not enable!\n",
			 "AK_MPI_AO_EnableVqe", 0x98f);
		ret = 0x06000005;
		goto out;
	}
	if (!*(void **)(dev + 0x48 + chn_id * 4)) {
		/* The second argument is the device id stored in the channel. */
		ret = InitChBufByChId(dev, dev_id, chn_id);
		if (ret != 0) {
			ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
				 "[%s:%d] ERROR: InitChBufByChId failed\n",
				 "AK_MPI_AO_EnableVqe", 0x990);
			goto out;
		}
	}
	channel = AoGetChnHandle(dev_id, chn_id);
	if (!channel) {
		ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
			 "[%s:%d] pstChn is NULL!\n",
			 "AK_MPI_AO_EnableVqe", 0x991);
		ret = 0x06000006;
		goto out;
	}
	if (!channel[2]) {
		/* Channel not enabled yet: only record the setting. */
		ret = EnableVqeBeforeEnableCh(chn_id, (char **)&channel[5],
					      vqe_type, 1);
		goto out;
	}

	switch (vqe_type) {
	case 0: {
		struct ak_audio_nr_attr nr_attr = {0};
		int sample_rate = *(int *)(dev + 0x28);

		if (sample_rate != 8000 && sample_rate != 16000) {
			ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
				 "[%s:%d] nr no support %d sample rate\n",
				 "AK_MPI_AO_EnableVqe", 0x99c, sample_rate);
			ret = 0x101;
			break;
		}
		if (channel[0] != DEV_DAC) {
			ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
				 "[%s:%d] set nr only support dac device\n",
				 "AK_MPI_AO_EnableVqe", 0x9a1);
			ret = 0x101;
			break;
		}
		if (VqeGetAoNr(channel[6], &nr_attr) != 0) {
			nr_attr.noise_suppress_db = -40;
			nr_attr.crc = 12;
		}
		nr_attr.enable = 1;
		ret = VqeSetAoNr(channel[6], &nr_attr);
		if (ret != 0)
			ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
				 "[%s:%d] VqeSetAoNr failed\n",
				 "AK_MPI_AO_EnableVqe", 0x9ae);
		break;
	}
	case 3: {
		struct ak_audio_eq_attr eq_attr;

		memset(&eq_attr, 0, sizeof(eq_attr));
		if (VqeGetAoEq(channel[6], &eq_attr) != 0)
			memset(&eq_attr, 0, sizeof(eq_attr));
		eq_attr.enable = 1;
		ret = VqeSetAoEq(channel[6], &eq_attr);
		if (ret != 0)
			ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
				 "[%s:%d] VqeSetAoEq failed\n",
				 "AK_MPI_AO_EnableVqe", 0x9bd);
		break;
	}
	case 5: {
		struct ak_audio_hs_attr hs_attr = {0};

		if (VqeGetAoHs(channel[6], &hs_attr) != 0)
			memset(&hs_attr, 0, sizeof(hs_attr));
		hs_attr.enable = 1;
		ret = VqeSetAoHs(channel[6], &hs_attr);
		if (ret != 0)
			ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
				 "[%s:%d] VqeSetAoHs failed\n",
				 "AK_MPI_AO_EnableVqe", 0x9cc);
		break;
	}
	default:
		ak_print(MODULE_ID_AO, LOG_LEVEL_WARNING,
			 "[%s:%d] now not support vqetype enable\n",
			 "AK_MPI_AO_EnableVqe", 0x9d5);
		ret = 0;
		break;
	}
out:
	ak_thread_rwlock_unlock(*(ak_rwlock_t **)(stAoDevCtrl.bytes + 0x20));
	return ret;
}

/*
 * vqe_type 0 is noise reduction, 3 the equalizer and 5 howling suppression
 * (from the ak_ao_enable_nr/eq/hs() callers). The other values up to 6 pass
 * the range check but are only logged, and 0 is returned.
 */
int AK_MPI_AO_DisableVqe(unsigned int dev_id, unsigned int chn_id,
			 unsigned int vqe_type)
{
	char *dev;
	unsigned int *channel;
	int ret;

	if (vqe_type > 6) {
		ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
			 "[%s:%d] enVqeType is out of range\n",
			 "AK_MPI_AO_DisableVqe", 0x9e9);
		return 0x101;
	}
	if (dev_id > 1) {
		ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
			 "[%s:%d] s32AoDevId=%d is invalid!\n",
			 "AK_MPI_AO_DisableVqe", 0x9ed, dev_id);
		return 0x06000003;
	}
	/* Stock accepts up to 6 here; AoGetChnHandle() then rejects ids over 1. */
	if (chn_id > 6) {
		ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
			 "[%s:%d] s32AoChnId=%d is invalid!\n",
			 "AK_MPI_AO_DisableVqe", 0x9ee, chn_id);
		return 0x06000004;
	}

	/* The enable path takes this lock for reading only. */
	ak_thread_rwlock_wrlock(*(ak_rwlock_t **)(stAoDevCtrl.bytes + 0x20));
	dev = *(char **)(stAoDevCtrl.bytes + dev_id * 4);
	if (!dev) {
		ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
			 "[%s:%d] dev not enable!\n",
			 "AK_MPI_AO_DisableVqe", 0x9f0);
		ret = 0x06000005;
		goto out;
	}
	if (!*(void **)(dev + 0x48 + chn_id * 4)) {
		/* The second argument is the device id stored in the channel. */
		ret = InitChBufByChId(dev, dev_id, chn_id);
		if (ret != 0) {
			ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
				 "[%s:%d] ERROR: InitChBufByChId failed\n",
				 "AK_MPI_AO_DisableVqe", 0x9f1);
			goto out;
		}
	}
	channel = AoGetChnHandle(dev_id, chn_id);
	if (!channel) {
		ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
			 "[%s:%d] pstChn is NULL!\n",
			 "AK_MPI_AO_DisableVqe", 0x9f2);
		ret = 0x06000006;
		goto out;
	}
	if (!channel[2]) {
		/* Channel not enabled yet: only record the setting. */
		ret = EnableVqeBeforeEnableCh(chn_id, (char **)&channel[5],
					      vqe_type, 0);
		goto out;
	}
	if (channel[0] != dev_id) {
		ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
			 "[%s:%d] AoChnId and AoDevId is not match \n",
			 "AK_MPI_AO_DisableVqe", 0x9f9);
		ret = 0x06000019;
		goto out;
	}

	switch (vqe_type) {
	case 0: {
		struct ak_audio_nr_attr nr_attr = {0};
		int sample_rate = *(int *)(dev + 0x28);

		if (sample_rate != 8000 && sample_rate != 16000) {
			ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
				 "[%s:%d] nr no support %d sample rate\n",
				 "AK_MPI_AO_DisableVqe", 0xa02, sample_rate);
			ret = 0x101;
			break;
		}
		if (dev_id != DEV_DAC) {
			ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
				 "[%s:%d] set nr only support dac device\n",
				 "AK_MPI_AO_DisableVqe", 0xa07);
			ret = 0x101;
			break;
		}
		if (VqeGetAoNr(channel[6], &nr_attr) != 0) {
			nr_attr.noise_suppress_db = -40;
			nr_attr.crc = 12;
		}
		nr_attr.enable = 0;
		ret = VqeSetAoNr(channel[6], &nr_attr);
		if (ret != 0)
			ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
				 "[%s:%d] VqeSetAoNr failed\n",
				 "AK_MPI_AO_DisableVqe", 0xa14);
		break;
	}
	case 3: {
		struct ak_audio_eq_attr eq_attr;

		memset(&eq_attr, 0, sizeof(eq_attr));
		if (VqeGetAoEq(channel[6], &eq_attr) != 0)
			memset(&eq_attr, 0, sizeof(eq_attr));
		eq_attr.enable = 0;
		ret = VqeSetAoEq(channel[6], &eq_attr);
		if (ret != 0)
			ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
				 "[%s:%d] VqeSetAoEq failed\n",
				 "AK_MPI_AO_DisableVqe", 0xa23);
		break;
	}
	case 5: {
		struct ak_audio_hs_attr hs_attr = {0};

		if (VqeGetAoHs(channel[6], &hs_attr) != 0)
			memset(&hs_attr, 0, sizeof(hs_attr));
		hs_attr.enable = 0;
		ret = VqeSetAoHs(channel[6], &hs_attr);
		if (ret != 0)
			ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
				 "[%s:%d] VqeSetAoHs failed\n",
				 "AK_MPI_AO_DisableVqe", 0xa32);
		break;
	}
	default:
		ak_print(MODULE_ID_AO, LOG_LEVEL_WARNING,
			 "[%s:%d] now not support vqetype disable\n",
			 "AK_MPI_AO_DisableVqe", 0xa3b);
		ret = 0;
		break;
	}
out:
	ak_thread_rwlock_unlock(*(ak_rwlock_t **)(stAoDevCtrl.bytes + 0x20));
	return ret;
}

int ak_ao_enable_nr(int ao_handle_id, int enable)
{
	if (ao_handle_id != 0) {
		ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
			 "[%s:%d] ERROR: ao_handle_id error!\n",
			 "ak_ao_enable_nr", 0xA48);
		return 0x101;
	}

	if (enable == 1)
		return AK_MPI_AO_EnableVqe(0, 0, 0);
	if (enable == 0)
		return AK_MPI_AO_DisableVqe(0, 0, 0);

	ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
		 "[%s:%d] Invalid Enable Value! Enable Value must be 0 or 1\n",
		 "ak_ao_enable_nr", 0xA53);
	return 0x101;
}

int ak_ao_enable_eq(int ao_handle_id, int enable)
{
	if (ao_handle_id != 0) {
		ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
			 "[%s:%d] ERROR: ao_handle_id error!\n",
			 "ak_ao_enable_eq", 0xA5D);
		return 0x101;
	}

	if (enable == 1)
		return AK_MPI_AO_EnableVqe(0, 0, 3);
	if (enable == 0)
		return AK_MPI_AO_DisableVqe(0, 0, 3);

	ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
		 "[%s:%d] Invalid Enable Value! Enable Value must be 0 or 1\n",
		 "ak_ao_enable_eq", 0xA68);
	return 0x101;
}

int ak_ao_enable_hs(int ao_handle_id, int enable)
{
	if (ao_handle_id != 0) {
		ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
			 "[%s:%d] ERROR: ao_handle_id error!\n",
			 "ak_ao_enable_hs", 0xA72);
		return 0x101;
	}

	if (enable == 1)
		return AK_MPI_AO_EnableVqe(0, 0, 5);
	if (enable == 0)
		return AK_MPI_AO_DisableVqe(0, 0, 5);

	ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
		 "[%s:%d] Invalid Enable Value! Enable Value must be 0 or 1\n",
		 "ak_ao_enable_hs", 0xA7D);
	return 0x101;
}

/*
 * type 0 is noise reduction, 3 the equalizer, 4 ASLC and 5 howling suppression
 * (from the ak_ao_set_*_attr() callers). The other values up to 6 pass the
 * range check but are unsupported: on an enabled channel they are logged and 0
 * is returned, before the channel is enabled they give 0x101.
 *
 * channel[2] is non-zero once the channel is enabled. Until then the attributes
 * are kept in the 0xbc byte buffer channel[5]: NR at 0, EQ at 0x0c, ASLC at
 * 0x94 and HS at 0xa0. Stock has that part inlined from
 * LoadVqeAttrBeforeEnableCh(), whose name its messages carry.
 */
int AK_MPI_AO_SetVqeAttr(int dev_id, int channel_id, int type, void *attr)
{
	char *dev;
	unsigned int *channel;
	char *saved;
	int ret;

	if ((unsigned int)type > 6) {
		ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
			 "[%s:%d] enVqeType is out of range, enVqeType = %d\n",
			 "AK_MPI_AO_SetVqeAttr", 0xa92, type);
		return ERROR_TYPE_INVALID_ARG;
	}
	if (attr == NULL) {
		ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
			 "[%s:%d] pstVqeAttr is NULLd\n",
			 "AK_MPI_AO_SetVqeAttr", 0xa96);
		return ERROR_TYPE_POINTER_NULL;
	}
	if ((unsigned int)dev_id > 1) {
		ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
			 "[%s:%d] s32AoDevId=%d is invalid!\n",
			 "AK_MPI_AO_SetVqeAttr", 0xa9a, dev_id);
		return ERROR_AO_DEV_ID_NOT_SUPPORT;
	}
	/* Stock accepts up to 6 here; AoGetChnHandle() then rejects ids over 1. */
	if ((unsigned int)channel_id > 6) {
		ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
			 "[%s:%d] s32AoChnId=%d is invalid!\n",
			 "AK_MPI_AO_SetVqeAttr", 0xa9b, channel_id);
		return ERROR_AO_CHN_ID_NOT_SUPPORT;
	}

	/* Stock takes the lock for reading although it may allocate and store. */
	ak_thread_rwlock_rdlock(*(ak_rwlock_t **)(stAoDevCtrl.bytes + 0x20));
	dev = *(char **)(stAoDevCtrl.bytes + dev_id * 4);
	if (dev == NULL) {
		ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
			 "[%s:%d] dev not enable!\n",
			 "AK_MPI_AO_SetVqeAttr", 0xa9d);
		ret = ERROR_AO_DEV_INFO_NULL;
		goto out;
	}
	if (*(void **)(dev + 0x48 + channel_id * 4) == NULL) {
		ret = InitChBufByChId(dev, dev_id, channel_id);
		if (ret != 0) {
			ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
				 "[%s:%d] ERROR: InitChBufByChId failed\n",
				 "AK_MPI_AO_SetVqeAttr", 0xa9e);
			goto out;
		}
	}
	channel = AoGetChnHandle(dev_id, channel_id);
	if (channel == NULL) {
		ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
			 "[%s:%d] pstChn is NULL!\n",
			 "AK_MPI_AO_SetVqeAttr", 0xa9f);
		ret = ERROR_AO_CHN_INFO_NULL;
		goto out;
	}

	if (channel[2] == 0) {
		/* Channel not enabled yet: only record the attributes. */
		saved = (char *)(uintptr_t)channel[5];
		if (saved == NULL) {
			saved = ak_mem_alloc_(MODULE_ID_AO, 0xbc,
					      "LoadVqeAttrBeforeEnableCh",
					      (long)ak_get_os_timestamp());
			channel[5] = (uintptr_t)saved;
			if (saved == NULL) {
				ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
					 "[%s:%d] ERROR: CH%d Malloc pstChn->pstAoVqeAttr failed!\n",
					 "LoadVqeAttrBeforeEnableCh", 0x469,
					 channel_id);
				ret = ERROR_TYPE_MALLOC_FAILED;
				goto out;
			}
			memset(saved, 0, 0xbc);
		}

		/* The crc fields are set to the size of their structure. */
		switch (type) {
		case 0:
			ret = AoSampleSoundModeCondition(*(int *)(dev + 0x28), 0);
			if (ret != 0)
				break;
			memcpy(saved, attr, 0x0c);
			((struct ak_audio_nr_attr *)saved)->crc = 0x0c;
			break;
		case 3:
			memcpy(saved + 0x0c, attr, 0x88);
			ret = 0;
			break;
		case 4:
			memcpy(saved + 0x94, attr, 0x0c);
			((struct ak_audio_aslc_attr *)(saved + 0x94))->crc = 0x0c;
			ret = 0;
			break;
		case 5:
			memcpy(saved + 0xa0, attr, 0x1c);
			((struct ak_audio_hs_attr *)(saved + 0xa0))->crc = 0x1c;
			ret = 0;
			break;
		default:
			ak_print(MODULE_ID_AO, LOG_LEVEL_WARNING,
				 "[%s:%d] now not support type\n",
				 "LoadVqeAttrBeforeEnableCh", 0x48c);
			ret = ERROR_TYPE_INVALID_ARG;
			break;
		}
		goto out;
	}

	switch (type) {
	case 0:
		if (AoSampleSoundModeCondition(*(int *)(dev + 0x28), 0) != 0) {
			ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
				 "[%s:%d] nr no support %d sample rate\n",
				 "AK_MPI_AO_SetVqeAttr", 0xaab,
				 *(int *)(dev + 0x28));
			ret = ERROR_TYPE_INVALID_ARG;
			break;
		}
		if (channel[0] != DEV_DAC) {
			ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
				 "[%s:%d] set nr only support dac device\n",
				 "AK_MPI_AO_SetVqeAttr", 0xab1);
			ret = ERROR_TYPE_INVALID_ARG;
			break;
		}
		ret = VqeSetAoNr(channel[6], attr);
		if (ret != 0)
			ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
				 "[%s:%d] VqeSetAoNr failed\n",
				 "AK_MPI_AO_SetVqeAttr", 0xab8);
		break;
	case 3:
		ret = VqeSetAoEq(channel[6], attr);
		if (ret != 0)
			ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
				 "[%s:%d] VqeSetAoEq failed\n",
				 "AK_MPI_AO_SetVqeAttr", 0xabf);
		break;
	case 4:
		ret = VqeSetAoAslc(channel[6], attr);
		if (ret != 0)
			ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
				 "[%s:%d] VqeSetAoAslc failed\n",
				 "AK_MPI_AO_SetVqeAttr", 0xacd);
		break;
	case 5:
		ret = VqeSetAoHs(channel[6], attr);
		if (ret != 0)
			ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
				 "[%s:%d] VqeSetAoHs failed\n",
				 "AK_MPI_AO_SetVqeAttr", 0xac6);
		break;
	default:
		ak_print(MODULE_ID_AO, LOG_LEVEL_NOTICE,
			 "[%s:%d] now not support type\n",
			 "AK_MPI_AO_SetVqeAttr", 0xad2);
		ret = 0;
		break;
	}
out:
	ak_thread_rwlock_unlock(*(ak_rwlock_t **)(stAoDevCtrl.bytes + 0x20));
	return ret;
}

/*
 * type 0 is noise reduction, 3 the equalizer, 4 ASLC and 5 howling suppression
 * (from the ak_ao_get_*_attr() callers). The other values up to 6 pass the
 * range check but are unsupported: on an enabled channel they are logged and 0
 * is returned, before the channel is enabled they give 0x101.
 *
 * channel[2] is non-zero once the channel is enabled. Until then the attributes
 * are kept in the buffer channel[5], laid out as struct ak_ao_vqe_config; when
 * there is none, defaults are returned. Stock has that part inlined from
 * GetVqeAttrBeforeEnableCh(), whose name its message carries.
 *
 * Some messages say VqeSetAo* after a failed VqeGetAo*, as in stock.
 */
int AK_MPI_AO_GetVqeAttr(int dev_id, int channel_id, int type, void *attr)
{
	char *dev;
	unsigned int *channel;
	int ret;

	if ((unsigned int)type > 6) {
		ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
			 "[%s:%d] enVqeType is out of range\n",
			 "AK_MPI_AO_GetVqeAttr", 0xae9);
		return ERROR_TYPE_INVALID_ARG;
	}
	/* AK_MPI_AO_SetVqeAttr() returns ERROR_TYPE_POINTER_NULL here. */
	if (attr == NULL) {
		ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
			 "[%s:%d] pstVqeAttr is NULLd\n",
			 "AK_MPI_AO_GetVqeAttr", 0xaed);
		return ERROR_TYPE_INVALID_ARG;
	}
	if ((unsigned int)dev_id > 1) {
		ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
			 "[%s:%d] s32AoDevId=%d is invalid!\n",
			 "AK_MPI_AO_GetVqeAttr", 0xaf2, dev_id);
		return ERROR_AO_DEV_ID_NOT_SUPPORT;
	}
	/* Stock accepts up to 6 here; AoGetChnHandle() then rejects ids over 1. */
	if ((unsigned int)channel_id > 6) {
		ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
			 "[%s:%d] s32AoChnId=%d is invalid!\n",
			 "AK_MPI_AO_GetVqeAttr", 0xaf3, channel_id);
		return ERROR_AO_CHN_ID_NOT_SUPPORT;
	}

	/* Stock takes the lock for reading although it may allocate the channel. */
	ak_thread_rwlock_rdlock(*(ak_rwlock_t **)(stAoDevCtrl.bytes + 0x20));
	dev = *(char **)(stAoDevCtrl.bytes + dev_id * 4);
	if (dev == NULL) {
		ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
			 "[%s:%d] dev not enable!\n",
			 "AK_MPI_AO_GetVqeAttr", 0xaf5);
		ret = ERROR_AO_DEV_INFO_NULL;
		goto out;
	}
	if (*(void **)(dev + 0x48 + channel_id * 4) == NULL) {
		ret = InitChBufByChId(dev, dev_id, channel_id);
		if (ret != 0) {
			ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
				 "[%s:%d] ERROR: InitChBufByChId failed\n",
				 "AK_MPI_AO_GetVqeAttr", 0xaf6);
			goto out;
		}
	}
	channel = AoGetChnHandle(dev_id, channel_id);
	if (channel == NULL) {
		ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
			 "[%s:%d] pstChn is NULL!\n",
			 "AK_MPI_AO_GetVqeAttr", 0xaf7);
		ret = ERROR_AO_CHN_INFO_NULL;
		goto out;
	}

	if (channel[2] == 0) {
		/* Channel not enabled yet: report the recorded attributes. */
		const struct ak_ao_vqe_config *saved =
			(const struct ak_ao_vqe_config *)(uintptr_t)channel[5];

		switch (type) {
		case 0:
			ret = AoSampleSoundModeCondition(*(int *)(dev + 0x28), 0);
			if (ret != 0)
				break;
			if (saved != NULL) {
				memcpy(attr, &saved->nr_attr,
				       sizeof(saved->nr_attr));
			} else {
				struct ak_audio_nr_attr *nr_attr = attr;

				nr_attr->noise_suppress_db = -40;
				nr_attr->crc = sizeof(*nr_attr);
				nr_attr->enable = 0;
			}
			break;
		case 3:
			if (saved != NULL)
				memcpy(attr, &saved->eq_attr,
				       sizeof(saved->eq_attr));
			else
				memset(attr, 0, sizeof(saved->eq_attr));
			ret = 0;
			break;
		case 4:
			if (saved != NULL) {
				memcpy(attr, &saved->aslc_attr,
				       sizeof(saved->aslc_attr));
			} else {
				struct ak_audio_aslc_attr *aslc_attr = attr;

				aslc_attr->limit = 0x8000;
				aslc_attr->aslc_db = 0;
				aslc_attr->crc = sizeof(*aslc_attr);
			}
			ret = 0;
			break;
		case 5:
			if (saved != NULL)
				memcpy(attr, &saved->hs_attr,
				       sizeof(saved->hs_attr));
			else
				memset(attr, 0, sizeof(saved->hs_attr));
			ret = 0;
			break;
		default:
			ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
				 "[%s:%d] now not support type\n",
				 "GetVqeAttrBeforeEnableCh", 0x44f);
			ret = ERROR_TYPE_INVALID_ARG;
			break;
		}
		goto out;
	}

	switch (type) {
	case 0:
		if (AoSampleSoundModeCondition(*(int *)(dev + 0x28), 0) != 0) {
			ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
				 "[%s:%d] nr no support %d sample rate\n",
				 "AK_MPI_AO_GetVqeAttr", 0xb02,
				 *(int *)(dev + 0x28));
			ret = ERROR_TYPE_INVALID_ARG;
			break;
		}
		if (channel[0] != DEV_DAC) {
			ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
				 "[%s:%d] set nr only support dac device\n",
				 "AK_MPI_AO_GetVqeAttr", 0xb07);
			ret = ERROR_TYPE_INVALID_ARG;
			break;
		}
		ret = VqeGetAoNr(channel[6], attr);
		if (ret != 0)
			ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
				 "[%s:%d] VqeSetAoNr failed\n",
				 "AK_MPI_AO_GetVqeAttr", 0xb0e);
		break;
	case 3:
		ret = VqeGetAoEq(channel[6], attr);
		if (ret != 0)
			ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
				 "[%s:%d] VqeSetAoEq failed\n",
				 "AK_MPI_AO_GetVqeAttr", 0xb15);
		break;
	case 4:
		ret = VqeGetAoAslc(channel[6], attr);
		if (ret != 0)
			ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
				 "[%s:%d] VqeGetAoAslc failed\n",
				 "AK_MPI_AO_GetVqeAttr", 0xb23);
		break;
	case 5:
		ret = VqeGetAoHs(channel[6], attr);
		if (ret != 0)
			ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
				 "[%s:%d] VqeSetAoHs failed\n",
				 "AK_MPI_AO_GetVqeAttr", 0xb1c);
		break;
	default:
		ak_print(MODULE_ID_AO, LOG_LEVEL_NOTICE,
			 "[%s:%d] now not support type\n",
			 "AK_MPI_AO_GetVqeAttr", 0xb28);
		ret = 0;
		break;
	}
out:
	ak_thread_rwlock_unlock(*(ak_rwlock_t **)(stAoDevCtrl.bytes + 0x20));
	return ret;
}

int ak_ao_set_nr_attr(int ao_handle_id, struct ak_audio_nr_attr *nr_attr)
{
	char attr[0x88];

	if (ao_handle_id != 0) {
		ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
			 "[%s:%d] ERROR: ao_handle_id error!\n",
			 "ak_ao_set_nr_attr", 0xB36);
		return 0x101;
	}

	memset(attr, 0, sizeof(attr));
	if (nr_attr == NULL) {
		ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
			 "[%s:%d] nr_attr is NULL\n", "ak_ao_set_nr_attr", 0xB3C);
		return 0x101;
	}

	memcpy(attr, nr_attr, 0x0c);
	return AK_MPI_AO_SetVqeAttr(0, 0, 0, attr);
}

int ak_ao_get_nr_attr(int ao_handle_id, struct ak_audio_nr_attr *nr_attr)
{
	char attr[0x88];
	int ret;

	if (ao_handle_id != 0) {
		ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
			 "[%s:%d] ERROR: ao_handle_id error!\n",
			 "ak_ao_get_nr_attr", 0xB48);
		return 0x101;
	}

	memset(attr, 0, sizeof(attr));
	if (nr_attr == NULL) {
		ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
			 "[%s:%d] nr_attr is NULL\n", "ak_ao_get_nr_attr", 0xB4E);
		return 0x101;
	}

	ret = AK_MPI_AO_GetVqeAttr(0, 0, 0, attr);
	if (ret == 0)
		memcpy(nr_attr, attr, 0x0c);
	return ret;
}

int ak_ao_set_aslc_attr(int ao_handle_id, struct ak_audio_aslc_attr *aslc_attr)
{
	char attr[0x88];

	if (ao_handle_id != 0) {
		ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
			 "[%s:%d] ERROR: ao_handle_id error!\n",
			 "ak_ao_set_aslc_attr", 0xB60);
		return 0x101;
	}

	memset(attr, 0, sizeof(attr));
	if (aslc_attr == NULL) {
		ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
			 "[%s:%d] aslc_attr is NULL\n",
			 "ak_ao_set_aslc_attr", 0xB66);
		return 0x101;
	}

	memcpy(attr, aslc_attr, 0x0c);
	return AK_MPI_AO_SetVqeAttr(0, 0, 4, attr);
}

int ak_ao_get_aslc_attr(int ao_handle_id, struct ak_audio_aslc_attr *aslc_attr)
{
	char attr[0x88];
	int ret;

	if (ao_handle_id != 0) {
		ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
			 "[%s:%d] ERROR: ao_handle_id error!\n",
			 "ak_ao_get_aslc_attr", 0xB72);
		return 0x101;
	}

	memset(attr, 0, sizeof(attr));
	if (aslc_attr == NULL) {
		ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
			 "[%s:%d] aslc_attr is NULL\n",
			 "ak_ao_get_aslc_attr", 0xB78);
		return 0x101;
	}

	ret = AK_MPI_AO_GetVqeAttr(0, 0, 4, attr);
	if (ret == 0)
		memcpy(aslc_attr, attr, 0x0c);
	return ret;
}

int ak_ao_set_eq_attr(int ao_handle_id, struct ak_audio_eq_attr *eq_attr)
{
	char attr[0x88];

	if (ao_handle_id != 0) {
		ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
			 "[%s:%d] ERROR: ao_handle_id error!\n",
			 "ak_ao_set_eq_attr", 0xB8A);
		return 0x101;
	}

	memset(attr, 0, sizeof(attr));
	if (eq_attr == NULL) {
		ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
			 "[%s:%d] eq_attr is NULL\n", "ak_ao_set_eq_attr", 0xB90);
		return 0x101;
	}

	memcpy(attr, eq_attr, 0x88);
	return AK_MPI_AO_SetVqeAttr(0, 0, 3, attr);
}

int ak_ao_get_eq_attr(int ao_handle_id, struct ak_audio_eq_attr *eq_attr)
{
	char attr[0x88];
	int ret;

	if (ao_handle_id != 0) {
		ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
			 "[%s:%d] ERROR: ao_handle_id error!\n",
			 "ak_ao_get_eq_attr", 0xB9C);
		return 0x101;
	}

	memset(attr, 0, sizeof(attr));
	if (eq_attr == NULL) {
		ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
			 "[%s:%d] eq_attr is NULL\n",
			 "ak_ao_get_eq_attr", 0xBA2);
		return 0x101;
	}

	ret = AK_MPI_AO_GetVqeAttr(0, 0, 3, attr);
	if (ret == 0)
		memcpy(eq_attr, attr, 0x88);
	return ret;
}

int ak_ao_set_hs_attr(int ao_handle_id, struct ak_audio_hs_attr *hs_attr)
{
	char attr[0x88];

	if (ao_handle_id != 0) {
		ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
			 "[%s:%d] ERROR: ao_handle_id error!\n",
			 "ak_ao_set_hs_attr", 0xBB4);
		return 0x101;
	}

	memset(attr, 0, sizeof(attr));
	if (hs_attr == NULL) {
		ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
			 "[%s:%d] hs_attr is NULL\n", "ak_ao_set_hs_attr", 0xBBA);
		return 0x101;
	}

	memcpy(attr, hs_attr, 0x1c);
	return AK_MPI_AO_SetVqeAttr(0, 0, 5, attr);
}

int ak_ao_get_hs_attr(int ao_handle_id, struct ak_audio_hs_attr *hs_attr)
{
	char attr[0x88];
	int ret;

	if (ao_handle_id != 0) {
		ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
			 "[%s:%d] ERROR: ao_handle_id error!\n",
			 "ak_ao_get_hs_attr", 0xBC6);
		return 0x101;
	}

	memset(attr, 0, sizeof(attr));
	if (hs_attr == NULL) {
		ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
			 "[%s:%d] hs_attr is NULL\n",
			 "ak_ao_get_hs_attr", 0xBCC);
		return 0x101;
	}

	ret = AK_MPI_AO_GetVqeAttr(0, 0, 5, attr);
	if (ret == 0)
		memcpy(hs_attr, attr, 0x1C);
	return ret;
}

int ak_ao_send_frame(int ao_handle_id, unsigned char *send_pcm_data, int send_pcm_len, int *play_pcm_len)
{
    char *dev;
    unsigned int *channel;
    int ret, limit, mode, sent = 0, played = 0, left = send_pcm_len;
    unsigned int denominator, delay;
    struct ak_timeval start = {0}, now = {0};
    ak_print(6,5,"[%s:%d] enter...\n",__func__,0xbe9);
    if (ao_handle_id) {
        ak_print(6,1,"[%s:%d] ERROR: ao_handle_id error!\n",__func__,0xbed);
        return 0x101;
    }
    if (!send_pcm_data) {
        ak_print(6,1,"[%s:%d] data buffer is NULL\n","AoCheckSendFrameParam",0x164);
        ret = 0x100;
        goto bad_param;
    }
    if (send_pcm_len <= 0) {
        ak_print(6,1,"[%s:%d] s32SendPcmLen =%d, error\n","AoCheckSendFrameParam",0x168,send_pcm_len);
        ret = 0x101;
        goto bad_param;
    }
    if (send_pcm_len > 25600) {
        ak_print(6,1,"[%s:%d] s32SendPcmLen =%d, must use len <= %d\n","AoCheckSendFrameParam",0x16e,send_pcm_len,25600);
        ret = 0x0600000d;
        goto bad_param;
    }
    ak_thread_rwlock_rdlock(*(ak_rwlock_t **)(stAoDevCtrl.bytes+0x20));
    dev = *(char **)stAoDevCtrl.bytes;
    if (!dev) {
        ak_print(6,1,"[%s:%d] dev not enable!\n",__func__,0xbfd);
        ret = 0x06000005;
        goto out;
    }
    channel = AoGetChnHandle(0,0);
    if (!channel) {
        ak_print(6,1,"[%s:%d] pstChn is NULL!\n",__func__,0xbfe);
        ret = 0x06000006;
        goto out;
    }
    if (*(int *)(dev+0x4c)) {
        ak_print(6,5,"[%s:%d] priority channel enable\n",__func__,0xc01);
        ret = 0;
        goto out;
    }
    mode = *(int *)(dev+0x30);
    limit = *(int *)(dev+0x28) > 48000 ? 16384 : mode == 2 ? 8192 : 4096;
    if (send_pcm_len > limit) {
        ak_print(6,1,"[%s:%d] s32SendPcmLen =%d, error, s32SendPcmLen must < %d\n","AoCheckSendFrameLen",0x18e,send_pcm_len,limit);
        goto bad_len;
    }
    if (mode == 1 && (send_pcm_len & 1)) {
        ak_print(6,1,"[%s:%d] AUDIO_CHANNEL_MONO: play_pcm_len must be multiple of 2,        s32SendPcmLen = %d\n","AoCheckSendFrameLen",0x193,send_pcm_len);
        goto bad_len;
    }
    if (mode == 2 && (send_pcm_len & 3)) {
        ak_print(6,1,"[%s:%d] AUDIO_CHANNEL_STEREO: play_pcm_len must be multiple of 4,        s32SendPcmLen = %d\n","AoCheckSendFrameLen",0x198,send_pcm_len);
        goto bad_len;
    }
    if (channel[8]) {
        fwrite(send_pcm_data,1,send_pcm_len,(FILE *)(uintptr_t)channel[8]);
        channel[10] += send_pcm_len;
        if (channel[10] >= channel[9] && channel[8]) {
            fclose((FILE *)(uintptr_t)channel[8]);
            channel[8] = channel[9] = channel[10] = 0;
        }
    }
    if (!dev[0xc]) {
        ak_print(6,1,"[%s:%d] can't be sent frame because ao chn not enable!\n",__func__,0xc10);
        ret = 0x104;
        goto out;
    }
    channel[11]++;
    ak_get_ostime(&start);
    ak_get_ostime(&now);
    denominator = (*(unsigned int *)(dev+0x2c) >> 3) * *(unsigned int *)(dev+0x30) * *(unsigned int *)(dev+0x28);
    if (!denominator) denominator = 16000;
    delay = (unsigned int)(send_pcm_len * 1000) / denominator;
    if (delay < 10) delay = 10;
    if (delay >= 2000) delay = 2000;
    ret = 0;
    while (*(char **)stAoDevCtrl.bytes) {
        if (!AoGetChnHandle(0,0)) {
            ak_print(6,1,"[%s:%d] pstChn is NULL!\n","AoSendDataToVqe",0x5aa);
            ret = 0x06000006;
            goto send_done;
        }
        ret = VqeSendFarPcm(channel[6],send_pcm_data+played,left,&sent);
        if (ret == 0x1900000b) {
            ak_thread_rwlock_unlock(*(ak_rwlock_t **)(stAoDevCtrl.bytes+0x20));
            ak_sleep_ms(delay);
            ak_thread_rwlock_rdlock(*(ak_rwlock_t **)(stAoDevCtrl.bytes+0x20));
        } else if (ret) {
            ak_print(6,1,"[%s:%d] VqeSendFarPcm failed\n","AoSendDataToVqe",0x5b9);
            goto send_done;
        }
        if (sent) {
            ak_thread_sem_post((ak_sem_t *)(dev+0x14));
            left -= sent;
            played += sent;
        }
        ak_get_ostime(&now);
        if (ak_diff_ms_time(&now,&start) > 1999) {
            ak_print(6,1,"[%s:%d] loop timeout!\n","AoSendDataToVqe",0x5c5);
            ret = 0x06000020;
            goto send_done;
        }
        if (sent && !left) goto send_done;
    }
    ak_print(6,1,"[%s:%d] dev not enable!\n","AoSendDataToVqe",0x5a9);
    ret = 0x06000005;
send_done:
    if (ret == 0x06000020)
        ak_print(6,1,"[%s:%d] vqe buffer has full, can not send frame \n",__func__,0xc19);
    else if (ret)
        ak_print(6,1,"[%s:%d] AoSendDataToVqe failed \n",__func__,0xc1b);
    if (play_pcm_len) *play_pcm_len = played;
out:
    ak_thread_rwlock_unlock(*(ak_rwlock_t **)(stAoDevCtrl.bytes+0x20));
    ak_print(6,5,"[%s:%d] exit...\n",__func__,0xc24);
    return ret;
bad_len:
    ak_print(6,1,"[%s:%d] AoCheckSendFrameLen is failed\n",__func__,0xc09);
    ret = 0x101;
    goto out;
bad_param:
    ak_print(6,1,"[%s:%d] AoCheckSendFrameParam is failed\n",__func__,0xbf2);
    return ret;
}

int ak_ao_flush(int ao_handle_id)
{
    char *dev;
    unsigned int *channel;
    int ret, flush = 1;
    ak_print(6, 5, "[%s:%d] enter...\n", "ak_ao_flush", 0xc32);
    if ((unsigned int)ao_handle_id > 6) {
        ak_print(6, 1, "[%s:%d] s32AoChnId=%d is invalid!\n", "ak_ao_flush", 0xc38, ao_handle_id);
        return 0x06000004;
    }
    ak_thread_rwlock_wrlock(*(ak_rwlock_t **)(stAoDevCtrl.bytes + 0x20));
    dev = *(char **)stAoDevCtrl.bytes;
    if (!dev) {
        ak_print(6, 1, "[%s:%d] dev not enable!\n", "ak_ao_flush", 0xc3a);
        ret = 0x06000005;
    } else if (!(channel = AoGetChnHandle(0, ao_handle_id))) {
        ak_print(6, 1, "[%s:%d] pstChn is NULL!\n", "ak_ao_flush", 0xc3b);
        ret = 0x06000006;
    } else if (channel[0]) {
        ak_print(6, 1, "[%s:%d] s32AoChnId and s32AoDevId is not match \n", "ak_ao_flush", 0xc3e);
        ret = 0x06000019;
    } else {
        ret = VqeAoFlush(channel[6], &flush);
        if (ret)
            ak_print(6, 1, "[%s:%d] ERR: VqeAoFlush, s32Ret = %d\n", "ak_ao_flush", 0xc45, ret);
        ak_thread_sem_post((ak_sem_t *)(dev + 0x14));
    }
    ak_thread_rwlock_unlock(*(ak_rwlock_t **)(stAoDevCtrl.bytes + 0x20));
    ak_print(6, 5, "[%s:%d] exit, s32Ret = %d\n", "ak_ao_flush", 0xc4b, ret);
    return ret;
}

/*
 * The parameter checks are inlined from AoCheckSaveFileParam() in stock, and
 * their messages carry that name. With enable == 0 stock only validates the
 * arguments and returns 0; it does not close a file that is already open.
 */
int ak_ao_save_file(int ao_handle_id, struct ak_audio_save_file_info *save_file_info)
{
	struct stat st;
	char *dev;
	unsigned int *channel;
	unsigned int kbytes;
	int ret;

	if (ao_handle_id != 0) {
		ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
			 "[%s:%d] ERROR: ao_handle_id error!\n",
			 "ak_ao_save_file", 0xc5f);
		return ERROR_TYPE_INVALID_ARG;
	}

	if (save_file_info == NULL) {
		ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
			 "[%s:%d] pstSaveFileInfo is NULL\n",
			 "AoCheckSaveFileParam", 0x1a7);
		ret = ERROR_TYPE_POINTER_NULL;
		goto bad_param;
	}
	ret = ERROR_TYPE_INVALID_ARG;
	if ((unsigned int)save_file_info->enable > 1) {
		ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
			 "[%s:%d] enable = %d, invalid\n",
			 "AoCheckSaveFileParam", 0x1ab, save_file_info->enable);
		goto bad_param;
	}
	if ((unsigned int)save_file_info->save_second - 1 > 179) {
		ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
			 "[%s:%d] save_second = %d, invalid, must in [1~180]\n",
			 "AoCheckSaveFileParam", 0x1b1,
			 save_file_info->save_second);
		goto bad_param;
	}
	memset(&st, 0, sizeof(st));
	if (stat(save_file_info->file_path, &st) != 0) {
		ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
			 "[%s:%d] stat error. path:%s, error\n",
			 "AoCheckSaveFileParam", 0x1b7,
			 save_file_info->file_path);
		goto bad_param;
	}
	if (!S_ISDIR(st.st_mode)) {
		ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
			 "[%s:%d] path is not dir. path:%s\n",
			 "AoCheckSaveFileParam", 0x1bc,
			 save_file_info->file_path);
		goto bad_param;
	}
	if (access(save_file_info->file_path, W_OK) != 0) {
		ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
			 "[%s:%d] path can not write. path:%s\n",
			 "AoCheckSaveFileParam", 0x1c0,
			 save_file_info->file_path);
		goto bad_param;
	}
	if (strlen(save_file_info->file_path) > 256) {
		ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
			 "[%s:%d] file_path = %s, invalid\n",
			 "AoCheckSaveFileParam", 0x1c6,
			 save_file_info->file_path);
		goto bad_param;
	}
	if (strlen(save_file_info->file_name) > 256) {
		ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
			 "[%s:%d] file_name = %s, invalid\n",
			 "AoCheckSaveFileParam", 0x1cb,
			 save_file_info->file_name);
		goto bad_param;
	}

	ak_thread_rwlock_wrlock(*(ak_rwlock_t **)(stAoDevCtrl.bytes + 0x20));
	dev = *(char **)stAoDevCtrl.bytes;
	if (dev == NULL) {
		ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
			 "[%s:%d] dev not enable!\n", "ak_ao_save_file", 0xc6a);
		ret = ERROR_AO_DEV_INFO_NULL;
		goto out;
	}
	if (*(void **)(dev + 0x48) == NULL) {
		ret = InitChBufByChId(dev, 0, 0);
		if (ret != 0) {
			ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
				 "[%s:%d] ERROR: InitChBufByChId failed\n",
				 "ak_ao_save_file", 0xc6b);
			goto out;
		}
	}
	channel = AoGetChnHandle(0, 0);
	if (channel == NULL) {
		ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
			 "[%s:%d] pstChn is NULL!\n", "ak_ao_save_file", 0xc6c);
		ret = ERROR_AO_CHN_INFO_NULL;
		goto out;
	}
	ret = 0;
	if (save_file_info->enable == 0)
		goto out;

	ret = AoOpenDbgFile((char *)channel, save_file_info->file_path,
			    save_file_info->file_name);
	if (ret != 0) {
		ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
			 "[%s:%d] AoOpenDbgFile is failed!\n",
			 "ak_ao_save_file", 0xc72);
		goto out;
	}

	/*
	 * Bytes of PCM in save_second: sample rate (+0x28) * channels (+0x30) *
	 * bytes per sample (bits at +0x2c), rounded to an even number of 1000s.
	 */
	kbytes = *(unsigned int *)(dev + 0x28) * *(unsigned int *)(dev + 0x30) *
		 (unsigned int)save_file_info->save_second *
		 (*(unsigned int *)(dev + 0x2c) >> 3) / 1000;
	if (kbytes & 1)
		kbytes++;
	channel[9] = kbytes * 1000;
	channel[10] = 0;
out:
	ak_thread_rwlock_unlock(*(ak_rwlock_t **)(stAoDevCtrl.bytes + 0x20));
	return ret;

bad_param:
	ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
		 "[%s:%d] AoCheckSaveFileParam failed\n",
		 "ak_ao_save_file", 0xc64);
	return ret;
}

int ak_ao_get_buf_status(int ao_handle_id, struct ak_dev_buf_status *buf_status)
{
    char *dev;
    unsigned int *channel;
    int remain = -1, total = -1, dev_status[4] = {0}, size, ret;
    if (ao_handle_id != 0) {
        ak_print(6,1,"[%s:%d] ERROR: ao_handle_id error!\n",__func__,0xc9a);
        return 0x101;
    }
    if (!buf_status) {
        ak_print(6,1,"[%s:%d] buf_status is NULL\n",__func__,0xc9e);
        return 0x100;
    }
    ak_thread_rwlock_rdlock(*(ak_rwlock_t **)(stAoDevCtrl.bytes + 0x20));
    dev = *(char **)stAoDevCtrl.bytes;
    if (!dev) {
        ak_print(6,1,"[%s:%d] dev not enable!\n",__func__,0xca7);
        ret = 0x06000005;
    } else if (!(channel = AoGetChnHandle(0,0))) {
        ak_print(6,1,"[%s:%d] pstChn is NULL!\n",__func__,0xca8);
        ret = 0x06000006;
    } else if (channel[0]) {
        ak_print(6,1,"[%s:%d] s32AoChnId and s32AoDevId is not match \n",__func__,0xcab);
        ret = 0x06000005;
    } else if (osal_ao_get_buf_status(*(int *)(dev+4), dev_status)) {
        ak_print(6,1,"[%s:%d] osal_ao_get_buf_status failed\n",__func__,0xcb1);
        ret = 0x06000011;
    } else if (VqeGetBufStatus(channel[6], &remain, &total) || remain == -1) {
        ak_print(6,1,"[%s:%d] ak_vqe_inner_get_buf_status failed\n",__func__,0xcb8);
        ret = 0x06000016;
    } else {
        int rate = *(int *)(dev+0x28);
        size = rate < 16000 ? 1024 : rate < 32000 ? 2048 : rate <= 48000 ? 4096 : 8192;
        size *= *(int *)(dev+0x44);
        buf_status->devbuf_remain_len = dev_status[2];
        buf_status->devbuf_fill_zero_byte = *(long long *)dev_status;
        buf_status->devBuf_total_len = size;
        buf_status->buf_remain_len = remain + dev_status[2];
        buf_status->buf_total_len = total + size;
        ak_print(6,3,"[%s:%d] s32VqeBufRemainLen=%d, s32DevBufRemainLen=%d, s64DevFillZeroLen = %lld\n",__func__,0xcc7,remain,dev_status[2],buf_status->devbuf_fill_zero_byte);
        ak_print(6,3,"[%s:%d] s32DevBufTotalLen=%d, s32VqeBufTotalLen=%d\n",__func__,0xcca,size,total);
        ret = 0;
    }
    ak_thread_rwlock_unlock(*(ak_rwlock_t **)(stAoDevCtrl.bytes + 0x20));
    return ret;
}

int ak_ao_set_lib_print_level(int print_level)
{
	/* The stock code discards the VQE library's return value. */
	VqeSetLibPrintLevel(print_level);
	return 0;
}

unsigned int AK_MPI_AO_SetThreadPriority(unsigned int dev_id, int thread_type, int priority)
{
    char *dev;
    unsigned int ret = 0;
    if (thread_type != 2) {
        ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR, "[%s:%d] enThreadType should be %d in Ao\n", "AK_MPI_AO_SetThreadPriority", 0xcea, 2);
        return 0x101;
    }
    if (priority < -1) {
        ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR, "[%s:%d] priority should not be less than 0,but can be -1\n", "AK_MPI_AO_SetThreadPriority", 0xcef);
        return 0x101;
    }
    if (priority > 99) {
        ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR, "[%s:%d] s32Priority = %d, priority should not be more than %d\n", "AK_MPI_AO_SetThreadPriority", 0xcf3, priority, 99);
        return 0x101;
    }
    if (!priority) {
        ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR, "[%s:%d] priority should not be 0\n", "AK_MPI_AO_SetThreadPriority", 0xcf6);
        return 0x101;
    }
    if (dev_id > 1) {
        ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR, "[%s:%d] s32AoDevId=%d is invalid!\n", "AK_MPI_AO_SetThreadPriority", 0xcf9, dev_id);
        return 0x06000003;
    }
    ak_thread_rwlock_wrlock(*(ak_rwlock_t **)(stAoDevCtrl.bytes + 0x20));
    dev = *(char **)(stAoDevCtrl.bytes + dev_id * 4);
    if (!dev)
        s32AoPriority = priority;
    else if (!*(unsigned char *)(dev + 12))
        *(int *)(dev + 8) = priority;
    else {
        ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR, "[%s:%d] must be call Set ThreadPriority before play run thread\n", "AK_MPI_AO_SetThreadPriority", 0xcff);
        ret = 0x0600001c;
    }
    ak_thread_rwlock_unlock(*(ak_rwlock_t **)(stAoDevCtrl.bytes + 0x20));
    return ret;
}

unsigned int AK_MPI_AO_GetThreadPriority(unsigned int dev_id, int thread_type, int *priority)
{
	char *dev;
	ak_rwlock_t *lock;
	int value;
	if (thread_type != 2) {
		ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR, "[%s:%d] enThreadType should be %d in Ao\n", "AK_MPI_AO_GetThreadPriority", 0xd1d, 2);
		return 0x101;
	}
	if (!priority) {
		ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR, "[%s:%d] ps32Priority is NULL!\n", "AK_MPI_AO_GetThreadPriority", 0xd21);
		return 0x100;
	}
	if (dev_id > 1) {
		ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR, "[%s:%d] s32AoDevId=%d is invalid!\n", "AK_MPI_AO_GetThreadPriority", 0xd24, dev_id);
		return 0x06000003;
	}
	lock = *(ak_rwlock_t **)(stAoDevCtrl.bytes + 0x20);
	ak_thread_rwlock_rdlock(lock);
	dev = *(char **)(stAoDevCtrl.bytes + dev_id * 4);
	value = s32AoPriority;
	if (dev && *(int *)(dev + 8) != value)
		*(int *)(dev + 8) = value;
	*priority = value;
	ak_thread_rwlock_unlock(lock);
	return 0;
}

unsigned int AK_MPI_AO_SetDrvBufPeriods(unsigned int dev_id, unsigned int channel_id, unsigned int periods)
{
	char *dev;
	ak_rwlock_t *lock;
	unsigned int ret = 0;
	(void)channel_id;
	if (periods - 8 > 72) {
		ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR, "[%s:%d] periods should be [%d,%d]\n", "AK_MPI_AO_SetDrvBufPeriods", 0xd43, 8, 80);
		return 0x101;
	}
	if (dev_id > 1) {
		ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR, "[%s:%d] s32AoDevId=%d is invalid!\n", "AK_MPI_AO_SetDrvBufPeriods", 0xd46, dev_id);
		return 0x06000003;
	}
	lock = *(ak_rwlock_t **)(stAoDevCtrl.bytes + 0x20);
	ak_thread_rwlock_wrlock(lock);
	dev = *(char **)(stAoDevCtrl.bytes + dev_id * 4);
	if (!dev) {
		u32AoPrdNum = periods;
	} else if (!*(unsigned char *)(dev + 0xc)) {
		*(unsigned int *)(dev + 0x44) = periods;
	} else {
		ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR, "[%s:%d] dev has been running ,can't set driver buf periods!\n", "AK_MPI_AO_SetDrvBufPeriods", 0xd4c);
		ret = 0x06000007;
	}
	ak_thread_rwlock_unlock(lock);
	return ret;
}

unsigned int AK_MPI_AO_GetDrvBufPeriods(unsigned int dev_id, unsigned int type, unsigned int *periods)
{
    char *dev;
    ak_rwlock_t *lock;
    if (type > 2) {
        ak_print(6, 1, "[%s:%d] enDrvBufType should be [%d,%d]\n", "AK_MPI_AO_GetDrvBufPeriods", 0xd69, 0, 2);
        return 0x101;
    }
    if (type != 2) {
        ak_print(6, 1, "[%s:%d] enDrvBufType should be %d in AO\n", "AK_MPI_AO_GetDrvBufPeriods", 0xd6e, 2);
        return 0x101;
    }
    if (!periods) {
        ak_print(6, 1, "[%s:%d] pu32Periods is NULL!\n", "AK_MPI_AO_GetDrvBufPeriods", 0xd72);
        return 0x100;
    }
    if (dev_id > 1) {
        ak_print(6, 1, "[%s:%d] s32AoDevId=%d is invalid!\n", "AK_MPI_AO_GetDrvBufPeriods", 0xd75, dev_id);
        return 0x06000003;
    }
    lock = *(ak_rwlock_t **)(stAoDevCtrl.bytes + 0x20);
    ak_thread_rwlock_rdlock(lock);
    dev = *(char **)(stAoDevCtrl.bytes + dev_id * 4);
    if (dev && *(unsigned int *)(dev + 0x44) != u32AoPrdNum)
        *(unsigned int *)(dev + 0x44) = u32AoPrdNum;
    *periods = u32AoPrdNum;
    ak_thread_rwlock_unlock(*(ak_rwlock_t **)(stAoDevCtrl.bytes + 0x20));
    return 0;
}

int ak_ao_set_driver_buf_periods(int periods)
{
	return AK_MPI_AO_SetDrvBufPeriods(0, 2, periods);
}

int ak_ao_get_driver_buf_periods(int *periods)
{
	return AK_MPI_AO_GetDrvBufPeriods(0, 2, (unsigned int *)periods);
}

int ak_ao_set_thread_priority(int priority)
{
	return AK_MPI_AO_SetThreadPriority(0, 2, priority);
}

int ak_ao_get_thread_priority(int *priority)
{
	return AK_MPI_AO_GetThreadPriority(0, 2, priority);
}

int ak_ao_cancel(int ao_handle_id)
{
	if (ao_handle_id != 0) {
		ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
			 "[%s:%d] ERROR: ao_handle_id error!\n",
			 "ak_ao_cancel", 0xDAD);
		return 0x101;
	}

	return AK_MPI_AO_DisableChn(0, 0);
}

int ak_ao_restart(int ao_handle_id)
{
	void *rwlock;
	unsigned int *channel;
	int ret;

	if (ao_handle_id != 0) {
		ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
			 "[%s:%d] ERROR: ao_handle_id error!\n",
			 "ak_ao_restart", 0xDC0);
		return 0x101;
	}

	rwlock = *(void **)(stAoDevCtrl.bytes + 0x20);
	ak_thread_rwlock_wrlock((ak_rwlock_t *)rwlock);
	if (*(int *)stAoDevCtrl.bytes == 0) {
		ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
			 "[%s:%d] dev not enable!\n",
			 "ak_ao_restart", 0xDC6);
		ret = 0x06000005;
	} else {
		channel = AoGetChnHandle(0, 0);
		if (channel == NULL) {
			ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
				 "[%s:%d] pstChn is NULL!\n",
				 "ak_ao_restart", 0xDC7);
			ret = 0x06000006;
		} else {
			ret = AK_MPI_AO_EnableChn(0, 0);
		}
	}
	ak_thread_rwlock_unlock((ak_rwlock_t *)rwlock);
	return ret;
}

int ak_ao_get_handle_id(int dev_id, int *ao_handle_id)
{
	/* Only device ids 0 and 1 are accepted; the stock code compares unsigned. */
	if ((unsigned int)dev_id < 2) {
		*ao_handle_id = 0;
		return 0;
	}

	ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
		 "[%s:%d] s32AoDevId=%d is invalid!\n",
		 __func__, 0xdda, dev_id);
	return ERROR_AO_DEV_ID_NOT_SUPPORT;
}

int ak_ao_print_runtime_status(int ao_handle_id)
{
	unsigned int *channel;
	void *rwlock = *(void **)(stAoDevCtrl.bytes + 0x20);

	if (ao_handle_id != 0) {
		ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
			 "[%s:%d] ERROR: ao_handle_id error!\n",
			 "ak_ao_print_runtime_status", 0xDED);
		return 0x101;
	}

	ak_thread_rwlock_rdlock((ak_rwlock_t *)rwlock);
	channel = AoGetChnHandle(ao_handle_id, ao_handle_id);
	if (channel == NULL) {
		ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
			 "[%s:%d] pstChn is NULL!\n",
			 "ak_ao_print_runtime_status", 0xDF3);
	} else {
		ak_print(MODULE_ID_AO, LOG_LEVEL_NOTICE,
			 "[%s:%d] send_frame_count=%d\n",
			 "ak_ao_print_runtime_status", 0xDF5, channel[0x2c / 4]);
		ak_print(MODULE_ID_AO, LOG_LEVEL_NOTICE,
			 "[%s:%d] write_to_driver_count=%d\n",
			 "ak_ao_print_runtime_status", 0xDF6, channel[0x30 / 4]);
	}

	return ak_thread_rwlock_unlock((ak_rwlock_t *)rwlock);
}

int ak_ao_reset_params(int ao_handle_id, struct ak_audio_out_param *param)
{
    char *dev;
    int rate, ret;
    if (ao_handle_id) {
        ak_print(6,1,"[%s:%d] ERROR: ao_handle_id error!\n",__func__,0xe07);
        return 0x101;
    }
    if (!param) {
        ak_print(6,1,"[%s:%d] ERRROR: param is NULL!\n",__func__,0xe0b);
        return 0x100;
    }
    rate = param->pcm_data_attr.sample_rate;
    if (rate != 8000 && rate != 9600 && rate != 12000 && rate != 11025 && rate != 16000 && rate != 22050 && rate != 24000 && rate != 32000 && rate != 44100 && rate != 48000 && rate != 96000) {
        ak_print(6,1,"[%s:%d] sample rate not support now is %d \n",__func__,0xe10,rate);
        return 0x101;
    }
    if (param->pcm_data_attr.sample_bits != 16) {
        ak_print(6,1,"[%s:%d] sample bit not support now is %d \n",__func__,0xe15,param->pcm_data_attr.sample_bits);
        return 0x101;
    }
    if ((unsigned int)param->pcm_data_attr.channel_num - 1 > 1) {
        ak_print(6,1,"[%s:%d] sample rate not support now is %d \n",__func__,0xe1a,param->pcm_data_attr.channel_num);
        return 0x101;
    }
    if ((unsigned int)param->dev_id > 1) {
        ak_print(6,1,"[%s:%d] s32AoDevId=%d is invalid!\n",__func__,0xe20,param->dev_id);
        return 0x06000003;
    }
    ak_thread_rwlock_wrlock(*(ak_rwlock_t **)(stAoDevCtrl.bytes+0x20));
    dev = *(char **)stAoDevCtrl.bytes;
    if (!dev) {
        ak_print(6,1,"[%s:%d] dev not enable!\n",__func__,0xe27);
    } else if (*(int *)(dev+0x28) == rate && *(int *)(dev+0x30) == (int)param->pcm_data_attr.channel_num) {
        ak_print(6,1,"[%s:%d] set sample rate and channel number is the same!        sample_rate=%d\n",__func__,0xe2c,rate);
    } else {
        ak_thread_rwlock_unlock(*(ak_rwlock_t **)(stAoDevCtrl.bytes+0x20));
        ret = AK_MPI_AO_DisableChn(0,0);
        if (ret) return ret;
        ak_thread_rwlock_wrlock(*(ak_rwlock_t **)(stAoDevCtrl.bytes+0x20));
        dev = *(char **)stAoDevCtrl.bytes;
        if (!dev) {
            ak_print(6,1,"[%s:%d] dev not enable!\n",__func__,0xe3a);
        } else {
            *(int *)(dev+0x28) = param->pcm_data_attr.sample_rate;
            *(int *)(dev+0x30) = param->pcm_data_attr.channel_num;
            AK_MPI_AO_EnableChn(0,0);
        }
    }
    return ak_thread_rwlock_unlock(*(ak_rwlock_t **)(stAoDevCtrl.bytes+0x20));
}

int ak_ao_get_dev_buf_size(int ao_handle_id, int *dev_buf_size)
{
	char *dev;
	ak_rwlock_t *lock;
	int rate, ret = 0;
	if (!dev_buf_size) {
		ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR, "[%s:%d] dev_buf_size is NULL\n", "ak_ao_get_dev_buf_size", 0xe54);
		return 0x100;
	}
	if (ao_handle_id != 0) {
		ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR, "[%s:%d] ERROR: ao_handle_id error!\n", "ak_ao_get_dev_buf_size", 0xe58);
		return 0x101;
	}
	lock = *(ak_rwlock_t **)(stAoDevCtrl.bytes + 0x20);
	ak_thread_rwlock_rdlock(lock);
	dev = *(char **)stAoDevCtrl.bytes;
	if (!dev) {
		ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR, "[%s:%d] dev not enable!\n", "ak_ao_get_dev_buf_size", 0xe60);
		ret = 0x06000005;
	} else {
		rate = *(int *)(dev + 0x28);
		if (rate < 16000)
			*dev_buf_size = 0x400;
		else if (rate < 32000)
			*dev_buf_size = 0x800;
		else if (rate <= 48000)
			*dev_buf_size = 0x1000;
		else
			*dev_buf_size = 0x2000;
	}
	ak_thread_rwlock_unlock(lock);
	return ret;
}

int ak_ao_get_params(int ao_handle_id, struct ak_audio_data_attr *pcm_attr)
{
	char *dev;
	ak_rwlock_t *lock;
	int ret = 0;

	if (!pcm_attr) {
		ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR, "[%s:%d] dev_buf_size is NULL\n", "ak_ao_get_params", 0xe77);
		return 0x100;
	}
	if (ao_handle_id != 0) {
		ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR, "[%s:%d] ERROR: ao_handle_id error!\n", "ak_ao_get_params", 0xe7b);
		return 0x101;
	}
	lock = *(ak_rwlock_t **)(stAoDevCtrl.bytes + 0x20);
	ak_thread_rwlock_rdlock(lock);
	dev = *(char **)stAoDevCtrl.bytes;
	if (!dev) {
		ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR, "[%s:%d] dev not enable!\n", "ak_ao_get_params", 0xe81);
		ret = 0x06000005;
	} else {
		memcpy(pcm_attr, dev + 0x28, 12);
	}
	ak_thread_rwlock_unlock(lock);
	return ret;
}

/*
 * Device record: +4 DAC descriptor, +0x48 channel pointers.
 * Channel record: +8 enable flag, +0x10 stConfFile (0x200 bytes: file name at
 * 0, section at 0x100), +0x18 VQE user id.
 *
 * The enabled-channel branch is the vendor's AoLoadConfAndSetGain(), which the
 * compiler inlined here and which has no symbol of its own.
 *
 * Suspected vendor bugs, kept in both branches:
 * - With "mute" = 0, the gain is read back from the DAC and applied when "gain"
 *   IS in the file, and nothing is done when it is missing. The strstr() test
 *   looks inverted. With "mute" = 1 and no "gain", gain 0 is passed.
 * - An error from the first AoSetSourceAndGain() is overwritten by the second.
 */
int ak_ao_load_ch_conf(int ao_handle_id, char *pch_conf_file, char *pch_section)
{
	/* The 40 byte records VqeParseStr() and VqeAoLoadConf() fill in. */
	struct conf_entry {
		const char *key;
		char value[36];
	};
	struct conf_entry entries[2] = { { "gain", {0} }, { "mute", {0} } };
	unsigned int gain = 0;
	char *dev;
	char *chn;
	int mute;
	int ret;

	ak_print(MODULE_ID_AO, LOG_LEVEL_NOTICE, "[%s:%d] Notice: %s entry\n",
		 __func__, 0xe9c, __func__);
	if ((unsigned int)ao_handle_id > 6) {
		ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
			 "[%s:%d] s32AoChnId=%d is invalid!\n",
			 __func__, 0xe9d, ao_handle_id);
		return ERROR_AO_CHN_ID_NOT_SUPPORT;
	}
	if (!pch_conf_file) {
		ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
			 "[%s:%d] pchConfFile is NULL!\n", __func__, 0xea0);
		return 0x100;
	}
	if (!pch_section) {
		ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
			 "[%s:%d] pchSection is NULL!\n", __func__, 0xea4);
		return 0x100;
	}
	if (strlen(pch_conf_file) > 256) {
		ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
			 "[%s:%d] pchConfFile length is too long!\n",
			 __func__, 0xea8);
		return 0x101;
	}
	if (strlen(pch_section) > 64) {
		ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
			 "[%s:%d] pchSection length is too long!\n",
			 __func__, 0xeac);
		return 0x101;
	}

	ak_thread_rwlock_wrlock(*(ak_rwlock_t **)(stAoDevCtrl.bytes + 0x20));
	dev = *(char **)stAoDevCtrl.bytes;
	if (!dev) {
		ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
			 "[%s:%d] dev not enable!\n", __func__, 0xeb1);
		ret = ERROR_AO_DEV_INFO_NULL;
		goto unlock;
	}
	/*
	 * Vendor bug: ids 2..6 pass the check above, but the 0x50 byte device
	 * record only has pointers for channels 0 and 1, so this reads (and
	 * InitChBufByChId() may write) past its end.
	 */
	if (!*(void **)(dev + 0x48 + ao_handle_id * 4)) {
		ret = InitChBufByChId(dev, 0, ao_handle_id);
		if (ret) {
			ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
				 "[%s:%d] ERROR: InitChBufByChId failed\n",
				 __func__, 0xeb2);
			goto unlock;
		}
	}
	chn = (char *)AoGetChnHandle(0, ao_handle_id);
	if (!chn) {
		ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
			 "[%s:%d] pstChn is NULL!\n", __func__, 0xeb3);
		ret = ERROR_AO_CHN_INFO_NULL;
		goto unlock;
	}
	if (*(int *)(dev + 4) == -1) {
		ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
			 "[%s:%d] dev not open!\n", __func__, 0xeb6);
		ret = ERROR_AO_DEV_NOT_OPEN;
		goto unlock;
	}

	if (*(int *)(chn + 8)) {
		/* AoLoadConfAndSetGain(): apply to the running VQE instance. */
		struct conf_entry vqe_entries[2] = {
			{ "gain", {0} }, { "mute", {0} }
		};
		unsigned int vqe_gain = 0;

		ret = VqeAoLoadConf(*(unsigned int *)(chn + 0x18),
				    pch_conf_file, pch_section, vqe_entries, 2);
		if (ret)
			goto unlock;
		if (memcmp(vqe_entries[0].value, "(null)", strlen("(null)"))) {
			vqe_gain = atoi(vqe_entries[0].value);
			ret = AoSetSourceAndGain(dev, vqe_gain, 0);
		}
		if (memcmp(vqe_entries[1].value, "(null)", strlen("(null)"))) {
			mute = atoi(vqe_entries[1].value);
			if (!mute) {
				if (strstr(vqe_entries[0].value, "(null)"))
					goto unlock;
				ret = osal_ao_get_gain(*(int *)(dev + 4),
						       &vqe_gain);
				if (ret) {
					ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
						 "[%s:%d] ERROR: osal_ao_get_gain failed!\n",
						 "AoLoadConfAndSetGain", 0x3cd);
					goto unlock;
				}
			}
			ret = AoSetSourceAndGain(dev, vqe_gain, mute);
		}
		goto unlock;
	}

	/* Channel not enabled yet: apply gain and mute, remember the file. */
	if (!*(void **)(chn + 0x10)) {
		*(void **)(chn + 0x10) = ak_mem_alloc(MODULE_ID_AO, 0x200);
		if (!*(void **)(chn + 0x10)) {
			ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
				 "[%s:%d] malloc pstChn->stConfFile failed!\n",
				 __func__, 0xec0);
			ret = 0x102;
			goto unlock;
		}
	}
	ret = VqeParseStr(pch_conf_file, pch_section, entries, 2);
	if (!ret) {
		if (memcmp(entries[0].value, "(null)", strlen("(null)"))) {
			gain = atoi(entries[0].value);
			ret = AoSetSourceAndGain(dev, gain, 0);
		}
		if (memcmp(entries[1].value, "(null)", strlen("(null)"))) {
			mute = atoi(entries[1].value);
			if (!mute) {
				if (strstr(entries[0].value, "(null)"))
					goto save_conf;
				ret = osal_ao_get_gain(*(int *)(dev + 4), &gain);
				if (ret) {
					/* Stock skips saving the names here. */
					ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR,
						 "[%s:%d] ERROR: osal_ao_get_gain failed!\n",
						 __func__, 0xed4);
					goto unlock;
				}
			}
			ret = AoSetSourceAndGain(dev, gain, mute);
		}
	}

save_conf:
	/*
	 * Reached even when VqeParseStr() failed. A 256 byte file name leaves
	 * no terminator before the section name.
	 */
	memset(*(char **)(chn + 0x10), 0, 0x100);
	memset(*(char **)(chn + 0x10) + 0x100, 0, 0x40);
	memcpy(*(char **)(chn + 0x10), pch_conf_file, strlen(pch_conf_file));
	memcpy(*(char **)(chn + 0x10) + 0x100, pch_section, strlen(pch_section));

unlock:
	ak_thread_rwlock_unlock(*(ak_rwlock_t **)(stAoDevCtrl.bytes + 0x20));
	ak_print(MODULE_ID_AO, LOG_LEVEL_NOTICE,
		 "[%s:%d] Notice: %s exit, ret=%d\n",
		 __func__, 0xee5, __func__, ret);
	return ret;
}

unsigned int AK_MPI_AO_Dump(unsigned int dev_id, unsigned int channel_id, unsigned int enable)
{
    unsigned int *channel, ret;
    if (enable > 1) {
        ak_print(6, 1, "[%s:%d] enable must be 0 or 1\n", "AK_MPI_AO_Dump", 0xf3a);
        return 0x101;
    }
    if (dev_id > 1) {
        ak_print(6, 1, "[%s:%d] s32AoDevId=%d is invalid!\n", "AK_MPI_AO_Dump", 0xf3d, dev_id);
        return 0x06000003;
    }
    if (channel_id > 6) {
        ak_print(6, 1, "[%s:%d] s32AoChnId=%d is invalid!\n", "AK_MPI_AO_Dump", 0xf3e, channel_id);
        return 0x06000004;
    }
    ak_thread_rwlock_rdlock(*(ak_rwlock_t **)(stAoDevCtrl.bytes + 0x20));
    if (!*(char **)(stAoDevCtrl.bytes + dev_id * 4)) {
        ak_print(6, 1, "[%s:%d] dev not enable!\n", "AK_MPI_AO_Dump", 0xf40);
        ret = 0x06000005;
    } else if (!(channel = AoGetChnHandle(dev_id, channel_id))) {
        ak_print(6, 1, "[%s:%d] pstChn is NULL!\n", "AK_MPI_AO_Dump", 0xf41);
        ret = 0x06000006;
    } else if (VqeEnableDump(1, channel[6], enable)) {
        ak_print(6, 1, "[%s:%d] VqeEnableDump failed!\n", "AK_MPI_AO_Dump", 0xf44);
        ret = 0x06000016;
    } else {
        channel[7] = enable;
        ret = 0;
    }
    ak_thread_rwlock_unlock(*(ak_rwlock_t **)(stAoDevCtrl.bytes + 0x20));
    return ret;
}

unsigned int AK_MPI_AO_SetDumpCb(unsigned int dev_id, unsigned int chn_id, vqe_dump_callback_t callback)
{
    unsigned int ret;
    if (dev_id > 1) {
        ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR, "[%s:%d] s32AoDevId=%d is invalid!\n", "AK_MPI_AO_SetDumpCb", 0xf5a, dev_id);
        return 0x06000003;
    }
    if (chn_id > 6) {
        ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR, "[%s:%d] s32AoChnId=%d is invalid!\n", "AK_MPI_AO_SetDumpCb", 0xf5b, chn_id);
        return 0x06000004;
    }
    ak_thread_rwlock_wrlock(*(ak_rwlock_t **)(stAoDevCtrl.bytes + 0x20));
    if (!*(char **)(stAoDevCtrl.bytes + dev_id * 4)) {
        ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR, "[%s:%d] dev not enable!\n", "AK_MPI_AO_SetDumpCb", 0xf5e);
        ret = 0x06000005;
    } else if (!AoGetChnHandle(dev_id, chn_id)) {
        ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR, "[%s:%d] pstChn is NULL!\n", "AK_MPI_AO_SetDumpCb", 0xf5f);
        ret = 0x06000006;
    } else {
        ret = VqeSetDumpCallback(callback);
    }
    ak_thread_rwlock_unlock(*(ak_rwlock_t **)(stAoDevCtrl.bytes + 0x20));
    return ret;
}

int ak_ao_load_dev_conf(int dev_id, char *file, char *section)
{
    struct { const char *key; char value[36]; } entry = { "sync_comp", {0} };
    int ret;
    if ((unsigned int)dev_id > 1) {
        ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR, "[%s:%d] s32AoDevId=%d is invalid!\n", "ak_ao_load_dev_conf", 0xf97, dev_id);
        return 0x06000003;
    }
    ak_print(MODULE_ID_AO, LOG_LEVEL_NOTICE, "[%s:%d] Notice: %s entry\n", "ak_ao_load_dev_conf", 0xf99, "ak_ao_load_dev_conf");
    if (!file) {
        ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR, "[%s:%d] pchConfFile is NULL!\n", "ak_ao_load_dev_conf", 0xf9c);
        return 0x100;
    }
    if (!section) {
        ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR, "[%s:%d] pchSection is NULL!\n", "ak_ao_load_dev_conf", 0xfa0);
        return 0x100;
    }
    if (strlen(file) > 256) {
        ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR, "[%s:%d] pchConfFile length is too long!\n", "ak_ao_load_dev_conf", 0xfa4);
        return 0x101;
    }
    if (strlen(section) > 64) {
        ak_print(MODULE_ID_AO, LOG_LEVEL_ERROR, "[%s:%d] pchSection length is too long!\n", "ak_ao_load_dev_conf", 0xfa8);
        return 0x101;
    }
    ak_thread_rwlock_wrlock(*(ak_rwlock_t **)(stAoDevCtrl.bytes + 0x20));
    ret = VqeParseStr(file, section, &entry, 1);
    if (!ret && memcmp(entry.value, "(null)", strlen("(null)")))
        s32SyncComp = atoi(entry.value);
    ak_thread_rwlock_unlock(*(ak_rwlock_t **)(stAoDevCtrl.bytes + 0x20));
    ak_print(MODULE_ID_AO, LOG_LEVEL_NOTICE, "[%s:%d] Notice: %s exit, ret=%d\n", "ak_ao_load_dev_conf", 0xfb9, "ak_ao_load_dev_conf", ret);
    return ret;
}

