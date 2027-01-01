// SPDX-License-Identifier: MIT
/* libplat_audio_effect/ak_audio_effect.c: reconstructed from the machine code of Anyka's AK3918AV130
 * libplat_audio_effect, which is published without its source.
 */
#include <stdint.h>
#include <stddef.h>
#include "ak_mem.h"
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include "ak_log.h"
#include <time.h>
#include "ak_common.h"
#include "ak_thread.h"
#include <ak_log.h>
#include "ak_dbg.h"
#include <fcntl.h>
#include "ak_vqe.h"

/* One effect type. The functions address the table by byte offset. */
struct audio_effect_entry {
	uint32_t type;
	uint16_t param_size;
	uint16_t pad_06;
	uint32_t filter_type;
	void *open;
	void *close;
	void *process;
	void *set_attr;
	void *get_attr;
};

static int EffectMemFree(void *ptr);
static void EffectPrintCb(const char *fmt, ...);
static void *EffectAlloc(unsigned int size);
static int CheckEffectParam(unsigned int type, void *attr);
static int SetCallBackFuns(void);
static int OpenFilter(unsigned int type, void *effect_info, void *input);
static int CheckPcmParam(int *pcm_attr);
int CheckParamInEffectOpen(unsigned int user_id, void *vqe_handle_id, unsigned int effect_type);
const char *AK_MPI_AUDIO_EFFECT_GetVersion(void);
char *AK_MPI_AUDIO_EFFECT_GetFilterVersion(void);
int AK_MPI_AUDIO_EFFECT_SetLibPrintLevel(int level);
int AK_MPI_AUDIO_EFFECT_LoadConf(unsigned int user_id, int type, const char *file, const char *section);
int AK_MPI_AUDIO_EFFECT_Register(uint32_t *effect);
int AK_MPI_AUDIO_EFFECT_DeInit(unsigned int user_id);
int ak_vqe_open(enum ak_vqe_type vqe_type, int *vqe_handle_id);
int ak_vqe_set_res_attr(int vqe_handle_id, struct ak_audio_data_attr *pcm_attr_in, struct ak_audio_data_attr *pcm_attr_out);
int ak_vqe_set_aslc_attr(int vqe_handle_id, struct ak_audio_data_attr *pcm_attr_in, int db);
int ak_vqe_set_eq_attr(int vqe_handle_id, struct ak_audio_data_attr *pcm_attr_in, struct ak_audio_eq_attr *eq_attr);
int ak_vqe_process(int vqe_handle_id, unsigned char *inbuf, unsigned int inbuf_len, unsigned char **outbuf, unsigned int *ret_data_len);
int ak_vqe_close(int user_id);
char *ak_vqe_get_filter_info(void);
int ak_vqe_set_pitch_attr(int vqe_handle_id, struct ak_audio_data_attr *pcm_attr_in, struct ak_audio_pitch_attr *pitch_attr);
int ak_vqe_set_tw_attr(int vqe_handle_id, struct ak_audio_data_attr *pcm_attr_in);

extern int Effect_GetAttr(void *handle, void *param);
extern int Effect_Close(void *handle);
extern int Effect_Process(void *handle, void *data);
extern void *Effect_ASLC_Open(void *config, void *params, int arg2);
extern int Effect_ASLC_SetAttr(void *handle, int arg1, void *param);
extern void *Effect_EQ_Open(void *config, void *params, int arg2);
extern int Effect_EQ_SetAttr(void *handle, int arg1, void *param);
static unsigned char u8FlagCbInit_8952;
static void *pstEffectInfo[10];
extern uintptr_t *_SD_GetPlatformDependentList(void);
static void *EffectAlloc(unsigned int size);
static void EffectPrintCb(const char *fmt, ...);
extern void *ak_cb_mutex_init(int lock_on_init);
extern int ak_cb_mutex_destroy(ak_mutex_t *mutex);
extern unsigned int ak_cb_mutex_lock(ak_mutex_t *mutex);
extern unsigned int ak_cb_mutex_unlock(ak_mutex_t *mutex);
static const char AudioEffectVersion[];
extern char *_SD_GetAudioFilterVersionInfo(void);
static int SetCallBackFuns(void);
extern void _SD_Filter_SetDebugZones(int level);
extern void SD_ParamFactory_SetDebugZones(int level);
extern ak_rwlock_t tAudioEffectMux;
static void *pstEffectInfo[];
extern void *SD_ParamFactory_Create_ByCfgFile(void *, int, const char *);
extern void SD_ParamFactory_Destroy(void *);
extern void Effect_SetAttr(void);
extern int CheckParamInEffectOpen(unsigned int, void *, unsigned int);
static int CheckEffectParam(unsigned int type, void *attr);
static int CheckPcmParam(int *pcm_attr);
static int OpenFilter(unsigned int type, void *effect_info, void *input);
extern int AK_MPI_AUDIO_DETECT_DeInit(int user_id);

/*
 * SDK ak_audio_effect.o .data, in stock order. The section attribute keeps the
 * objects, which hold pointers, out of .data.rel.
 */
static union {
	struct audio_effect_entry entry[5];
	unsigned char bytes[5 * 32];
} stAudioEffectReg __attribute__((section(".data"))) = {
	.entry = {
		{ .type = 0, .param_size = 0x10, .filter_type = 3, .get_attr = Effect_GetAttr },
		{ .type = 1, .filter_type = 0x0b, .open = Effect_ASLC_Open, .close = Effect_Close,
		  .process = Effect_Process, .set_attr = Effect_ASLC_SetAttr, .get_attr = Effect_GetAttr },
		{ .type = 2, .filter_type = 1, .open = Effect_EQ_Open, .close = Effect_Close,
		  .process = Effect_Process, .set_attr = Effect_EQ_SetAttr, .get_attr = Effect_GetAttr },
		{ .type = 3, .filter_type = 7, .get_attr = Effect_GetAttr },
		{ .type = 4, .filter_type = 0x0c, .get_attr = Effect_GetAttr },
	},
};
static union {
	void *fn[5];	/* allocate, free, print, two unused */
	unsigned char bytes[20];
} stCallBackFun __attribute__((section(".data"))) = {
	.fn = { EffectAlloc, EffectMemFree, EffectPrintCb },
};
static unsigned char u8FlagCbInit_8952;
static void *pstEffectInfo[10];
/* SDK ak_audio_effect.o .rodata+0x140 */
static const char AudioEffectVersion[] = "libplat_AudioEffect V1.1.08";

/* Frees through ak_mem_free(); a NULL pointer returns 0 without calling it.
 * The tail call returns ak_mem_free()'s result in r0. */
static int EffectMemFree(void *ptr)
{
	if (ptr == NULL)
		return 0;
	return ak_mem_free(ptr);
}

/* Formats into a 1024-byte buffer and prints it at module 0x33, level 4. */
static void EffectPrintCb(const char *fmt, ...)
{
	char buf[1024];
	va_list ap;

	memset(buf, 0, sizeof(buf));
	va_start(ap, fmt);
	vsnprintf(buf, sizeof(buf), fmt, ap);
	va_end(ap);
	ak_print(51, 4, "%s", buf);
}

/* Allocation tagged with module 0x33, the function name and the OS timestamp.
 * The timestamp goes in as a 32-bit long, as the stock code passes r0 only. */
static void *EffectAlloc(unsigned int size)
{
	return ak_mem_alloc_(0x33, size, __func__, (long)ak_get_os_timestamp());
}

static int CheckEffectParam(unsigned int type, void *attr)
{
    unsigned char *p = attr;
    uint32_t v, count, i;
    int16_t gain;
    uint16_t band_type;
    int ret = 0, line = 0;
    ak_print(48, 3, "[%s:%d] Notice: entry\n", __func__, 0x2fc);
    if (!p) {
        ak_print(48, 1, "[%s:%d] ERROR: pstEffectAttr is NULL!\n", __func__, 0x2fd);
        ret = 0x100; goto out;
    }
    switch (type) {
    case 0:
        v = *(uint32_t *)p;
        if (v == 8000 || v == 9600 || v == 12000 || v == 11025 || v == 16000 || v == 22050 || v == 24000 || v == 32000 || v == 44100 || v == 48000 || v == 96000) break;
        ak_print(48, 1, "[%s:%d] ERR: enSampleRate = %d\n", "CheckstResAttr", 0x17e, v);
        line = 0x303; goto invalid;
    case 1:
        v = *(uint32_t *)(p + 4);
        if (v + 90U > 110) {
            ak_print(48, 1, "[%s:%d] ERR: aslc_db =%ld, aslc_db must be [-90,20]\n", "CheckstAslcAttr", 0x195, (long)(int32_t)v);
        } else if (*(uint32_t *)p > 32768) {
            ak_print(48, 1, "[%s:%d] ERR: limit =%ld, limit must be [0,32768]\n", "CheckstAslcAttr", 0x19b, (long)*(uint32_t *)p);
        } else break;
        line = 0x30a; goto invalid;
    case 2:
        if (p[124] > 1) {
            /* Stock omits the enable value from this variadic call. */
            ak_print(48, 1, "[%s:%d] ERR: enable = %d ,it must be 0 or 1\n", "CheckstEqAttr", 0x1ae);
            goto eq_invalid;
        }
        count = *(uint32_t *)(p + 4);
        if (count > 10) {
            ak_print(48, 1, "[%s:%d] ERR: bands must in (0,10], bands =%d\n", "CheckstEqAttr", 0x1b5, count);
            goto eq_invalid;
        }
        gain = *(int16_t *)p;
        if (gain < -12288 || gain > 12288) {
            ak_print(48, 1, "[%s:%d] ERR: pre_gain must in [-12288, 12288], pre_gain = %d\n", "CheckstEqAttr", 0x1bc, gain);
            goto eq_invalid;
        }
        for (i = 0; i < count; ++i) {
            v = p[125 + i];
            if (v > 1) {
                ak_print(48, 1, "[%s:%d] ERR: band_enable must be 0 or 1, now band_enable[%d]=%d\n", "CheckstEqAttr", 0x1c6, i, v);
                goto eq_invalid;
            }
            if (!v) {
                ak_print(48, 3, "[%s:%d] Notice: band_enable[%d] = 0\n", "CheckstEqAttr", 0x1ca, i);
                count = *(uint32_t *)(p + 4);
                continue;
            }
            v = *(uint32_t *)(p + 8 + 4*i);
            if (v - 20U > 0x6816) {
                ak_print(48, 1, "[%s:%d] ERR: bandfreqs must in [20,26666], bandfreqs[%d] = %d\n", "CheckstEqAttr", 0x1d0, i, v);
                goto eq_invalid;
            }
            band_type = *(uint16_t *)(p + 88 + 2*i);
            if (*(int16_t *)(p + 48 + 2*i) == 0) {
                if ((uint16_t)(band_type - 1) > 1) {
                    ak_print(48, 1, "[%s:%d] ERR: bandgains must not be 0\n", "CheckstEqAttr", 0x1d6);
                    goto eq_invalid;
                }
            } else if ((uint16_t)(band_type - 1) > 4) {
                ak_print(48, 1, "[%s:%d] ERR: band_types must in [1,5],band_types[%d] = %d\n", "CheckstEqAttr", 0x1e9, i, band_type);
                goto eq_invalid;
            }
        }
        break;
eq_invalid:
        line = 0x311; goto invalid;
    case 3:
        if (*(uint32_t *)p != 1) {
            ak_print(25, 1, "[%s:%d] pitchMode must be %d\n", "CheckstPitchAttr", 0x1fd, 1);
        } else if (p[4] > 10) {
            ak_print(25, 1, "[%s:%d] pitchTempo must in [0,10], pitchTempo = %d, error\n", "CheckstPitchAttr", 0x204, p[4]);
        } else break;
        line = 0x318; goto invalid;
    default:
        ak_print(48, 1, "[%s:%d] ERROR: enEffectType = %d\n", __func__, 0x31e, type);
        ret = 0x101; goto out;
    }
    goto out;
invalid:
    ret = 0x101;
    ak_print(48, 1, "[%s:%d] ERROR: enEffectType = %d, s32Ret = %d\n", __func__, line, type, ret);
out:
    ak_print(48, 3, "[%s:%d] Notice: exit, s32Ret = %d\n", __func__, 0x322, ret);
    return ret;
}

static int SetCallBackFuns(void)
{
    uintptr_t *cb;
    if (u8FlagCbInit_8952) {
        ak_print(48, 5, "[%s:%d] Info: sd_cb already init\n", __func__, 0x420);
        return 0;
    }
    cb = _SD_GetPlatformDependentList();
    if (!cb) {
        ak_print(48, 1, "[%s:%d] ERROR: sd_cb is null\n", __func__, 0x41c);
        return 0x100;
    }
    ak_print(48, 3, "[%s:%d] Notice: sd_cb->printf = 0x%x\n", __func__, 0x40e, (unsigned int)cb[2]);
    cb[0] = (uintptr_t)EffectAlloc;
    cb[1] = (uintptr_t)ak_mem_free;
    cb[2] = (uintptr_t)EffectPrintCb;
    cb[4] = (uintptr_t)ak_cb_mutex_init;
    cb[5] = (uintptr_t)ak_cb_mutex_destroy;
    cb[6] = (uintptr_t)ak_cb_mutex_lock;
    cb[7] = (uintptr_t)ak_cb_mutex_unlock;
    u8FlagCbInit_8952 = 1;
    return 0;
}

static int OpenFilter(unsigned int type, void *effect_info, void *input)
{
    unsigned char *info = effect_info, *in = input, *params;
    unsigned int info_type = *(uint32_t *)info, size, i;
    const char *name, *logname;
    int null_line, alloc_line;
    struct { uint16_t size, field2; uint32_t field4, field8, field12, field16; void *callbacks; } config;
    void *(*open_fn)(void *, void *, int);
    void *handle;
    config.size = 0x28;
    config.field2 = *(uint16_t *)(stAudioEffectReg.bytes + info_type * 0x20 + 4);
    config.field4 = *(uint32_t *)(stAudioEffectReg.bytes + info_type * 0x20 + 8);
    config.field8 = *(uint32_t *)(info + 0x98);
    config.field12 = *(uint32_t *)(info + 0x9c);
    config.field16 = *(uint32_t *)(info + 0xa0);
    config.callbacks = stCallBackFun.bytes;
    (void)&stAudioEffectReg.bytes;
    open_fn = *(void *(**)(void *, void *, int))(stAudioEffectReg.bytes + type * 0x20 + 12);
    if (!open_fn) {
        ak_print(48, 1, "[%s:%d] ERROR: EffectOpen is NULL\n", __func__, 0x6eb);
        return 0x100;
    }
    switch (type) {
    case 0: size = 16; name = logname = "SetResInitParam"; null_line = 0x669; alloc_line = 0x66f; break;
    case 1: size = 116; name = logname = "SetAslcInitParam"; null_line = 0x67d; alloc_line = 0x683; break;
    case 2: size = 132; name = logname = "SetEqInitParam"; null_line = 0x691; alloc_line = 0x698; break;
    case 3: size = 8; name = logname = "SetPitchInitParam"; null_line = 0x6b6; alloc_line = 0x6bd; break;
    case 4: size = 4; name = logname = "SetTwInitParam"; null_line = 0; alloc_line = 0x6d4; break;
    default: goto init_error;
    }
    if (type != 4 && !in) {
        ak_print(48, 1, "[%s:%d] ERROR: pInParam = %p\n", logname, null_line, input);
        goto init_error;
    }
    params = ak_mem_alloc_(48, size, name, ak_get_os_timestamp());
    if (!params) {
        ak_print(48, 1, "[%s:%d] ERROR: Malloc pstEffectAttr failed\n", logname, alloc_line);
        goto init_error;
    }
    memset(params, 0, size);
    switch (type) {
    case 0:
        *(uint32_t *)params = *(uint32_t *)in;
        *(uint32_t *)(info + 8) = *(uint32_t *)in;
        break;
    case 1:
        *(uint16_t *)(params + 2) = 0x400;
        *(uint32_t *)(params + 8) = *(uint32_t *)in;
        break;
    case 2:
        *(uint32_t *)params = 7;
        *(uint16_t *)(params + 4) = *(uint16_t *)in;
        *(uint32_t *)(params + 8) = *(uint32_t *)(in + 4);
        params[124] = !in[124];
        *(uint16_t *)(params + 126) = 0x6d60;
        for (i = 0; i < 10; ++i) {
            *(uint32_t *)(params + 12 + 4*i) = *(uint32_t *)(in + 8 + 4*i);
            *(uint16_t *)(params + 52 + 2*i) = *(uint16_t *)(in + 48 + 2*i);
            *(uint16_t *)(params + 72 + 2*i) = *(uint16_t *)(in + 68 + 2*i);
            params[92+i] = *(uint16_t *)(in + 88 + 2*i);
            params[102+i] = !in[125+i];
        }
        params[128] = 4;
        *(uint16_t *)(params + 130) = 0;
        break;
    case 3:
        *(uint32_t *)params = *(uint32_t *)in;
        params[4] = in[4];
        break;
    }
    handle = open_fn(&config, params, 0);
    if (handle) {
        *(void **)(info + 4) = handle;
        ak_mem_free(params);
        return 0;
    }
    ak_print(48, 1, "[%s:%d] ERROR: Create Filter Lib\n", __func__, 0x705);
    ak_mem_free(params);
    return 0x30000001;
init_error:
    ak_print(48, 1, "[%s:%d] ERROR: Set init param error!\n", __func__, 0x6fc);
    return 0x102;
}

static int CheckPcmParam(int *pcm_attr)
{
	int rate, value;

	if (!pcm_attr) {
		ak_print(48, 1, "[%s:%d] pcm_attr is NULL\n", "CheckPcmParam", 204);
		return 0x100;
	}
	rate = pcm_attr[0];
	if (rate != 8000 && rate != 9600 && rate != 12000 && rate != 11025 &&
	    rate != 16000 && rate != 22050 && rate != 24000 && rate != 32000 &&
	    rate != 44100 && rate != 48000 && rate != 96000) {
		/* The stock diagnostic prints sample bits instead of the rate. */
		ak_print(48, 1, "[%s:%d] ERROR: samplerate %d\n", "CheckPcmParam", 209, pcm_attr[1]);
		return 0x101;
	}
	value = pcm_attr[1];
	if (value != 16) {
		ak_print(48, 1, "[%s:%d] ERROR: samplebit %d\n", "CheckPcmParam", 215, value);
		return 0x101;
	}
	value = pcm_attr[2];
	if ((unsigned)value - 1U > 1) {
		ak_print(48, 1, "[%s:%d] ERROR: channel number %d\n", "CheckPcmParam", 221, value);
		return 0x101;
	}
	return 0;
}

int CheckParamInEffectOpen(unsigned int user_id, void *vqe_handle_id, unsigned int effect_type)
{
	int ret = 0;
	ak_dbg_json(48, 1, 0, "AudioEffect_version", AudioEffectVersion);
	ak_dbg_json(48, 1, 0, "filter_version", _SD_GetAudioFilterVersionInfo());
	if (effect_type > 4) {
		ak_print(48, 1, "[%s:%d] ERROR: enEffectType = %d is not in [0,%d]\n", __func__, 900, effect_type, 4);
		ret = 0x101;
	} else if (user_id > 9) {
		ak_print(48, 1, "[%s:%d] s32EffectUserId:%d is not in [0,%d]\n", __func__, 908, user_id, 9);
		ret = 0x101;
	} else if (!vqe_handle_id) {
		ak_print(48, 1, "[%s:%d] vqe_handle_id is NULL\n", __func__, 915);
		ret = 0x101;
	}
	ak_print(48, 3, "[%s:%d] Notice: exit, s32Ret = %d\n", __func__, 921, ret);
	return ret;
}

const char *AK_MPI_AUDIO_EFFECT_GetVersion(void)
{
	return AudioEffectVersion;
}

char *AK_MPI_AUDIO_EFFECT_GetFilterVersion(void)
{
	return _SD_GetAudioFilterVersionInfo();
}

int AK_MPI_AUDIO_EFFECT_SetLibPrintLevel(int level)
{
	int ret;

	ret = SetCallBackFuns();
	_SD_Filter_SetDebugZones(level);
	SD_ParamFactory_SetDebugZones(level);
	return ret;
}

int AK_MPI_AUDIO_EFFECT_LoadConf(unsigned int user_id, int type, const char *file, const char *section)
{
    int ret = 0, len, read_len, actual_type;
    unsigned char *info;
    void *buf, *factory;
    FILE *fp;
    int (*set_attr)(void *, int, void *);
    (void)&u8FlagCbInit_8952;
    ak_print(48, 3, "[%s:%d] Notice: entry\n", __func__, 0x75a);
    if (!file) {
        ak_print(48, 1, "[%s:%d] ERROR: pchFile is NULL!\n", __func__, 0x75c);
        ret = 0x100; goto out;
    }
    if (!section) {
        ak_print(48, 1, "[%s:%d] ERROR: pchSection is NULL!\n", __func__, 0x75d);
        ret = 0x100; goto out;
    }
    if (user_id > 9) {
        ak_print(48, 1, "[%s:%d] s32EffectUserId:%d is not in [0,%d]\n", __func__, 0x763, user_id, 9);
        ret = 0x101; goto out;
    }
    ak_thread_rwlock_wrlock(&tAudioEffectMux);
    info = pstEffectInfo[user_id];
    if (!info) {
        ak_print(48, 1, "[%s:%d] s32EffectUserId:%d is not in used\n", __func__, 0x76b, user_id);
        ret = 0x101; goto unlock;
    }
    actual_type = *(int *)info;
    if (actual_type != type) {
        ak_print(48, 1, "[%s:%d] ERROR: s32EffectUserId->enEffectType:%d, not equ enEffectType:%d\n", __func__, 0x773, actual_type, type);
        ret = 0x101; goto unlock;
    }
    fp = fopen(file, "rt");
    if (!fp) {
        ak_print(48, 1, "[%s:%d] ERROR: fopen %s failed\n", "ReadConfFile", 0x26f, file);
        ret = 0x10d; goto read_error;
    }
    if (fcntl(fileno(fp), F_SETFD, 1) < 0) {
        ak_print(48, 1, "[%s:%d] ERROR: file: %s fcntl failed\n", "ReadConfFile", 0x254, file);
        ret = 0x10e; goto close_error;
    }
    fseek(fp, 0, SEEK_END);
    len = ftell(fp);
    fseek(fp, 0, SEEK_SET);
    if (len <= 0) {
        ak_print(48, 1, "[%s:%d] ERROR: file size is wrong!\n", "ReadConfFile", 0x25c);
        ret = 0x101; goto close_error;
    }
    buf = ak_mem_alloc_(48, len, "ReadConfFile", ak_get_os_timestamp());
    if (!buf) {
        ak_print(48, 1, "[%s:%d] ERROR: Malloc failed\n", "ReadConfFile", 0x26a);
        ret = 0x102; goto close_error;
    }
    read_len = fread(buf, 1, len, fp);
    if (read_len != len)
        ak_print(48, 2, "[%s:%d] FileLen: %d, ReadLen: %d\n", "ReadConfFile", 0x265, len, read_len);
    fclose(fp);
    if (read_len <= 0) {
        ak_print(48, 1, "[%s:%d] ERROR: file size error\n", "Init_pParamFactory", 0x294);
        ret = 0x101; goto free_error;
    }
    factory = SD_ParamFactory_Create_ByCfgFile(buf, read_len, section);
    if (!factory) {
        ak_print(48, 1, "[%s:%d] ERROR: SD_ParamFactory_Create_ByCfgFile\n", "Init_pParamFactory", 0x2a0);
        ret = 0x30000001; goto free_error;
    }
    ak_print(48, 3, "[%s:%d] Notice: SD_ParamFactory_Create_ByCfgFile OK\n", "Init_pParamFactory", 0x2a4);
    ak_mem_free(buf);
    set_attr = *(int (**)(void *, int, void *))(stAudioEffectReg.bytes + actual_type * 0x20 + 0x18);
    if (!set_attr) {
        ak_print(48, 1, "[%s:%d] ERROR: stAudioEffectReg[enEffectType].EffectSetAttr is NULL\n", __func__, 0x77f);
        ret = 0x100;
    } else if (set_attr(*(void **)(info + 4), 0, factory) != 1) {
        ak_print(48, 1, "[%s:%d] ERROR: Effect LoadConf\n", __func__, 0x785);
        ret = 0x30000001;
    }
    SD_ParamFactory_Destroy(factory);
    goto unlock;
close_error:
    fclose(fp);
read_error:
    ak_print(48, 1, "[%s:%d] ERROR: ReadConfFile\n", "Init_pParamFactory", 0x299);
    goto factory_error;
free_error:
    ak_mem_free(buf);
factory_error:
    ak_print(48, 1, "[%s:%d] ERROR: Init_pParamFactory failed, s32Ret=%d\n", __func__, 0x77a, ret);
unlock:
    ak_thread_rwlock_unlock(&tAudioEffectMux);
out:
    ak_print(48, 3, "[%s:%d] Notice: exit, s32Ret = %d\n", __func__, 0x793, ret);
    return ret;
}

int AK_MPI_AUDIO_EFFECT_Register(uint32_t *effect)
{
    int ret = 0;
    unsigned int type;
    ak_print(48, 3, "[%s:%d] Notice: entry\n", __func__, 0x84a);
    if (!effect) {
        ak_print(48, 1, "[%s:%d] ERROR: pstAudioEffect is NULL\n", __func__, 0x84d);
        ret = 0x100;
    } else if ((type = effect[0]) > 4) {
        ak_print(48, 1, "[%s:%d] enEffectType:%d is not in [0,%d]\n", __func__, 0x856, type, 4);
        ret = 0x101;
    } else {
        if (type == 1)
            ak_print(48, 3, "[%s:%d] Notice: ALSC no need to register\n", __func__, 0x85c);
        else if (type == 2)
            ak_print(48, 3, "[%s:%d] Notice: EQ no need to register\n", __func__, 0x860);
        else if (!effect[1]) {
            ak_print(48, 1, "[%s:%d] ERROR: pstAudioEffect->EffectOpen is NULL!\n", __func__, 0x865);
            ret = 0x100;
            goto out;
        } else if (!effect[2]) {
            ak_print(48, 1, "[%s:%d] ERROR: pstAudioEffect->EffectClose is NULL!\n", __func__, 0x866);
            ret = 0x100;
            goto out;
        } else if (!effect[3]) {
            ak_print(48, 1, "[%s:%d] ERROR: pstAudioEffect->EffectProcess is NULL!\n", __func__, 0x867);
            ret = 0x100;
            goto out;
        } else {
            uint32_t *entry = (uint32_t *)(stAudioEffectReg.bytes + type * 0x20);
            entry[0] = type;
            entry[3] = effect[1];
            entry[4] = effect[2];
            entry[5] = effect[3];
            entry[6] = effect[4] ? effect[4] : (uint32_t)Effect_SetAttr;
        }
        ak_dbg_json(48, 1, 0, "AudioEffect_version", AudioEffectVersion);
        ak_dbg_json(48, 1, 0, "filter_version", _SD_GetAudioFilterVersionInfo());
        if (effect[0] == 0) {
            char *version = ((char *(*)(int, int, int))effect[1])(0, 0, 0);
            ak_dbg_json(48, 1, 0, "Resample_version", version);
        }
    }
out:
    ak_print(48, 3, "[%s:%d] NOTICE: exit, s32Ret = %d\n", __func__, 0x883, ret);
    return ret;
}

int AK_MPI_AUDIO_EFFECT_DeInit(unsigned int user_id)
{
	int ret = 0;
	unsigned char *info;
	void *handle;
	int (*close_fn)(void *);
	int close_ret;
	(void)&u8FlagCbInit_8952; /* section anchor */
	if (user_id > 9) {
		ak_print(48, 1, "[%s:%d] s32EffectUserId:%d is not in [0,%d]\n", __func__, 0x899, user_id, 9);
		ret = 0x101;
		goto out;
	}
	ak_print(48, 3, "[%s:%d] Notice: entry\n", __func__, 0x89d);
	ak_thread_rwlock_wrlock(&tAudioEffectMux);
	ak_print(48, 3, "[%s:%d] Notice: lock\n", __func__, 0x89f);
	info = pstEffectInfo[user_id];
	if (!info) {
		ak_print(48, 1, "[%s:%d] s32EffectUserId: %d is not in used\n", __func__, 0x8a2, user_id);
		ret = 0x101;
	} else {
		handle = *(void **)(info + 4);
		if (!handle) {
			ak_print(48, 1, "[%s:%d] ERROR: Set attr failed, s32EffectUserId = %d\n", __func__, 0x8ac, user_id);
			ret = 0x101;
		} else {
			close_fn = *(int (**)(void *))(stAudioEffectReg.bytes + *(uint32_t *)info * 0x20 + 0x10);
			if (!close_fn) {
				ak_print(48, 1, "[%s:%d] stAudioEffectReg[enEffectType].EffectClose is NULL pointer, s32EffectUserId = %d\n", __func__, 0x8bd, user_id);
				ret = 0x101;
			} else {
				close_ret = close_fn(handle);
				if (close_ret == 1)
					*(void **)(info + 4) = 0;
				else {
					ak_print(48, 1, "[%s:%d] ERROR: close filter handle: 0x%x, s32Ret = %d\n", __func__, 0x8b7, (unsigned int)(uintptr_t)handle, close_ret);
					ret = 0x117;
				}
			}
		}
		if (*(void **)(info + 0x90)) {
			ak_mem_free(*(void **)(info + 0x90));
			*(void **)(info + 0x90) = 0;
		}
		ak_mem_free(info);
		pstEffectInfo[user_id] = 0;
	}
	ak_thread_rwlock_unlock(&tAudioEffectMux);
	ak_print(48, 3, "[%s:%d] Notice: unlock\n", __func__, 0x8c6);
out:
	ak_print(48, 3, "[%s:%d] Notice: exit, s32Ret = %d\n", __func__, 0x8c8, ret);
	return ret;
}

int ak_vqe_open(enum ak_vqe_type vqe_type, int *vqe_handle_id)
{
    int id = 0, ret;
    uint32_t *info;
    (void)&u8FlagCbInit_8952;
    while (id != 9 && pstEffectInfo[id]) ++id;
    ret = CheckParamInEffectOpen(id, vqe_handle_id, vqe_type);
    if (ret) {
        ak_print(48, 1, "[%s:%d] ERROR: CheckParamInEffectOpen failed, s32Ret=%d\n", __func__, 0x979, ret);
        goto out;
    }
    ak_print(48, 3, "[%s:%d] Notice: entry\n", __func__, 0x97b);
    ak_thread_rwlock_wrlock(&tAudioEffectMux);
    ak_print(48, 3, "[%s:%d] Notice: lock\n", __func__, 0x97e);
    if (pstEffectInfo[id]) {
        /* The stock call omits the argument for UserId. */
        ak_print(48, 1, "[%s:%d] ERROR: UserId = %d already exist\n", __func__, 0x980);
    } else if ((ret = SetCallBackFuns()) != 0) {
        ak_print(48, 1, "[%s:%d] ERROR: SetCallBackFuns failed, s32Ret=%d\n", __func__, 0x985, ret);
    } else {
        info = ak_mem_alloc_(48, 0xa8, __func__, ak_get_os_timestamp());
        if (!info) {
            ak_print(48, 1, "[%s:%d] ERROR: malloc pstEffectUser failed\n", __func__, 0x98a);
            ret = 0x102;
        } else {
            memset(info, 0, 0xa8);
            *info = vqe_type;
            pstEffectInfo[id] = info;
            *vqe_handle_id = id;
        }
    }
    ak_thread_rwlock_unlock(&tAudioEffectMux);
    ak_print(48, 3, "[%s:%d] Notice: unlock\n", __func__, 0x9a0);
out:
    ak_print(48, 3, "[%s:%d] Notice: exit, s32Ret = %d\n", __func__, 0x9a3, ret);
    return ret;
}

int ak_vqe_set_res_attr(int vqe_handle_id, struct ak_audio_data_attr *pcm_attr_in, struct ak_audio_data_attr *pcm_attr_out)
{
    int ret; unsigned int type; unsigned char *info; uint32_t attr[0x88 / 4];
    (void)&u8FlagCbInit_8952;
    ak_print(48,3,"[%s:%d] Notice: entry\n",__func__,0x9b7);
    if (!pcm_attr_in) { ak_print(48,1,"[%s:%d] ERROR: pcm_attr_in is NULL!\n",__func__,0x9ba); ret=0x100; }
    else if (!pcm_attr_out) { ak_print(48,1,"[%s:%d] ERROR: pcm_attr_out is NULL!\n",__func__,0x9bb); ret=0x100; }
    else if ((unsigned int)vqe_handle_id > 9) { ak_print(48,1,"[%s:%d] s32EffectUserId:%d is not in [0,%d]\n",__func__,0x9c1,vqe_handle_id,9); ret=0x101; }
    else if (CheckPcmParam((int *)pcm_attr_in) || CheckPcmParam((int *)pcm_attr_out)) { ret=0x101; }
    else if (!(info=pstEffectInfo[vqe_handle_id])) { ak_print(48,1,"[%s:%d] ERROR: User is NULL\n",__func__,0x9d0); ret=0x19000004; }
    else {
        memset(attr,0,sizeof(attr)); attr[0]=*(uint32_t *)pcm_attr_out;
        type=*(uint32_t *)info; memcpy(info+0x98,pcm_attr_in,12);
        ret=CheckEffectParam(type,attr);
        if (ret) ak_print(48,1,"[%s:%d] ERROR: CheckEffectParam failed, s32Ret=%d\n",__func__,0x9dd,ret);
        else {
            ak_thread_rwlock_wrlock(&tAudioEffectMux);
            info=pstEffectInfo[vqe_handle_id];
            if (!info) { ak_print(48,1,"[%s:%d] s32EffectUserId:%d is not in used\n",__func__,0x9e3,vqe_handle_id); ret=0x101; }
            else if (type != *(uint32_t *)info) { ak_print(48,1,"[%s:%d] ERROR: s32EffectUserId->enEffectType = %d, not equ enEffectType = %d\n",__func__,0x9ec,*(uint32_t *)info,type); ret=0x101; }
            else { *(uint32_t *)(info+0xa4)=((uint32_t *)pcm_attr_in)[2]; ret=OpenFilter(type,info,pcm_attr_out); if (ret) ak_print(48,1,"[%s:%d] ERROR: OpenFilter failed, s32Ret=%d\n",__func__,0x9f4,ret); }
            ak_thread_rwlock_unlock(&tAudioEffectMux);
        }
    }
    ak_print(48,3,"[%s:%d] Notice: exit, s32Ret = %d\n",__func__,0x9fa,ret);
    return ret;
}

int ak_vqe_set_aslc_attr(int vqe_handle_id, struct ak_audio_data_attr *pcm_attr_in, int db)
{
    int ret; unsigned int type; unsigned char *info; uint32_t attr[0x88 / 4];
    (void)&u8FlagCbInit_8952;
    ak_print(48,3,"[%s:%d] Notice: entry\n",__func__,0xa0e);
    if (!pcm_attr_in) { ak_print(48,1,"[%s:%d] ERROR: pcm_attr_in is NULL!\n",__func__,0xa11); ret=0x100; }
    else if ((unsigned int)vqe_handle_id > 9) { ak_print(48,1,"[%s:%d] s32EffectUserId:%d is not in [0,%d]\n",__func__,0xa17,vqe_handle_id,9); ret=0x101; }
    else if (CheckPcmParam((int *)pcm_attr_in)) { ret=0x101; }
    else if (!(info=pstEffectInfo[vqe_handle_id])) { ak_print(48,1,"[%s:%d] ERROR: User is NULL\n",__func__,0xa22); ret=0x19000004; }
    else {
        memset(attr,0,sizeof(attr)); attr[0]=0x400; attr[1]=db;
        type=*(uint32_t *)info; memcpy(info+0x98,pcm_attr_in,12);
        ret=CheckEffectParam(type,attr);
        if (ret) ak_print(48,1,"[%s:%d] ERROR: CheckEffectParam failed, s32Ret=%d\n",__func__,0xa30,ret);
        else {
            ak_thread_rwlock_wrlock(&tAudioEffectMux);
            info=pstEffectInfo[vqe_handle_id];
            if (!info) { ak_print(48,1,"[%s:%d] s32EffectUserId:%d is not in used\n",__func__,0xa35,vqe_handle_id); ret=0x101; }
            else if (type != *(uint32_t *)info) { ak_print(48,1,"[%s:%d] ERROR: s32EffectUserId->enEffectType = %d, not equ enEffectType = %d\n",__func__,0xa3e,*(uint32_t *)info,type); ret=0x101; }
            else { ret=OpenFilter(type,info,&db); if (ret) ak_print(48,1,"[%s:%d] ERROR: OpenFilter failed, s32Ret=%d\n",__func__,0xa44,ret); }
            ak_thread_rwlock_unlock(&tAudioEffectMux);
        }
    }
    ak_print(48,3,"[%s:%d] Notice: exit, s32Ret = %d\n",__func__,0xa4a,ret);
    return ret;
}

int ak_vqe_set_eq_attr(int vqe_handle_id, struct ak_audio_data_attr *pcm_attr_in, struct ak_audio_eq_attr *eq_attr)
{
    int ret; unsigned int type; unsigned char *info; unsigned char attr[0x88];
    (void)&u8FlagCbInit_8952;
    ak_print(48,3,"[%s:%d] Notice: entry\n",__func__,0xa5e);
    if (!pcm_attr_in) { ak_print(48,1,"[%s:%d] ERROR: pcm_attr_in is NULL!\n",__func__,0xa61); ret=0x100; }
    else if ((unsigned int)vqe_handle_id > 9) { ak_print(48,1,"[%s:%d] s32EffectUserId:%d is not in [0,%d]\n",__func__,0xa67,vqe_handle_id,9); ret=0x101; }
    else if (CheckPcmParam((int *)pcm_attr_in)) { ret=0x101; }
    else if (!(info=pstEffectInfo[vqe_handle_id])) { ak_print(48,1,"[%s:%d] ERROR: User is NULL\n",__func__,0xa71); ret=0x19000004; }
    else {
        memset(attr,0,sizeof(attr)); memcpy(attr,eq_attr,0x88);
        type=*(uint32_t *)info; memcpy(info+0x98,pcm_attr_in,12);
        ret=CheckEffectParam(type,attr);
        if (ret) ak_print(48,1,"[%s:%d] ERROR: CheckEffectParam failed, s32Ret=%d\n",__func__,0xa7f,ret);
        else {
            ak_thread_rwlock_wrlock(&tAudioEffectMux);
            info=pstEffectInfo[vqe_handle_id];
            if (!info) { ak_print(48,1,"[%s:%d] s32EffectUserId:%d is not in used\n",__func__,0xa84,vqe_handle_id); ret=0x101; }
            else if (type != *(uint32_t *)info) { ak_print(48,1,"[%s:%d] ERROR: s32EffectUserId->enEffectType = %d, not equ enEffectType = %d\n",__func__,0xa8d,*(uint32_t *)info,type); ret=0x101; }
            else { ret=OpenFilter(type,info,eq_attr); if (ret) ak_print(48,1,"[%s:%d] ERROR: OpenFilter failed, s32Ret=%d\n",__func__,0xa93,ret); }
            ak_thread_rwlock_unlock(&tAudioEffectMux);
        }
    }
    ak_print(48,3,"[%s:%d] Notice: exit, s32Ret = %d\n",__func__,0xa98,ret);
    return ret;
}

int ak_vqe_process(int vqe_handle_id, unsigned char *inbuf,
                   unsigned int inbuf_len, unsigned char **outbuf,
                   unsigned int *ret_data_len)
{
    struct process_data {
        unsigned char *input;
        unsigned int input_len;
        unsigned char *output;
        unsigned int output_len;
    } data;
    struct ak_timeval start = {0}, now = {0};
    unsigned char *info;
    unsigned char *buffer;
    unsigned int effect_type, size, capacity;
    void *handle;
    int (**process)(void *, struct process_data *);
    int produced;
    int ret = 0x101;

    (void)&u8FlagCbInit_8952; /* section anchor for pstEffectInfo */
    if ((unsigned int)vqe_handle_id > 9) {
        ak_print(48, 1, "[%s:%d] s32EffectUserId:%d is not in [0,%d]\n",
                 "CheckProcessParam", 0x3ad, vqe_handle_id, 9);
        goto invalid;
    }
    if (!inbuf) {
        ak_print(48, 1, "[%s:%d] inbuf is NULL\n", "CheckProcessParam", 0x3b1);
        goto invalid;
    }
    if (inbuf_len == 0) {
        ak_print(48, 1, "[%s:%d] inlen is <= 0\n", "CheckProcessParam", 0x3b6);
        goto invalid;
    }
    if (inbuf_len > 8192) {
        ak_print(48, 1, "[%s:%d] inlen too big: %d, MaxLen=%d\n",
                 "CheckProcessParam", 0x3bc, inbuf_len, 8192);
        goto invalid;
    }
    if (!ret_data_len) {
        ak_print(48, 1, "[%s:%d] ret_data_len is NULL\n", "CheckProcessParam", 0x3c1);
        ret = 0x100;
        goto invalid;
    }

    ak_thread_rwlock_rdlock(&tAudioEffectMux);
    info = pstEffectInfo[vqe_handle_id];
    if (!info) {
        ak_print(48, 1, "[%s:%d] s32EffectUserId:%d is not in used\n",
                 __func__, 0xab6, vqe_handle_id);
        goto unlock;
    }
    if (*outbuf && *outbuf != *(unsigned char **)(info + 0x90)) {
        ak_print(48, 1, "[%s:%d] outbuf addr wrong, *outbuf=%p, pu8OutBuf =%p\n",
                 __func__, 0xabe, *outbuf, *(unsigned char **)(info + 0x90));
        ret = 0x100;
        goto unlock;
    }

    effect_type = *(uint32_t *)info;
    if (effect_type == AK_VQE_RESAMPLE) {
        unsigned int output_rate = *(uint32_t *)(info + 8);
        unsigned int input_rate = *(uint32_t *)(info + 0x98);
        unsigned int product;

        if (!output_rate) {
            ak_print(48, 1, "[%s:%d] ERROR: s32OutSampleRate is 0\n",
                     "GetOutBufSize", 0x3dd);
            goto size_error;
        }
        if (!input_rate) {
            ak_print(48, 1, "[%s:%d] ERROR: s32OutSampleRate is 0\n",
                     "GetOutBufSize", 0x3e1);
            goto size_error;
        }
        product = output_rate * inbuf_len;
        size = product / input_rate;
        /* Stock tests the signed remainder against the output sample rate. */
        if ((int32_t)product % (int32_t)output_rate)
            size += 4;
        if (size & 1)
            ++size;
        if (size & 3)
            size += 2;
        size += 16;
    } else if (effect_type == AK_VQE_PITCH) {
        size = inbuf_len * 6;
    } else {
        size = inbuf_len;
    }
    if (size < inbuf_len)
        size = inbuf_len;

    buffer = *(unsigned char **)(info + 0x90);
    if (!buffer) {
        buffer = ak_mem_alloc_(48, size, "InitResultMemery", ak_get_os_timestamp());
        *(unsigned char **)(info + 0x90) = buffer;
        if (!buffer) {
            ak_print(48, 1, "[%s:%d] ERROR: malloc pstDetResult failed\n",
                     "InitResultMemery", 0x657);
            ret = 0x102;
            goto init_error;
        }
        *(uint32_t *)(info + 0x94) = size;
        effect_type = *(uint32_t *)info;
    } else if (inbuf_len > *(uint32_t *)(info + 0x94)) {
        ak_print(48, 1, "[%s:%d] ERROR: u32InBufLen = %d too big, it should no more than %d\n",
                 "InitResultMemery", 0x65f, inbuf_len, *(uint32_t *)(info + 0x94));
        goto init_error;
    }

    handle = *(void **)(info + 4);
    *ret_data_len = 0;
    data.input = inbuf;
    data.input_len = inbuf_len;
    data.output = buffer;
    data.output_len = *(uint32_t *)(info + 0x94);
    ak_get_ostime(&start);
    if (!handle) {
        ak_print(48, 1, "[%s:%d] ERROR: EffectHandle is NULL\n", "DATA_Process", 0x4b2);
        ret = 0x100;
        goto process_error;
    }
    process = (int (**)(void *, struct process_data *))(stAudioEffectReg.bytes + effect_type * 0x20 + 0x14);
    if (!*process) {
        ak_print(48, 1, "[%s:%d] ERROR: stAudioEffectReg[enEffectType].EffectProcess is NULL\n",
                 "DATA_Process", 0x4b8);
        ret = 0x100;
        goto process_error;
    }
    while (data.input_len) {
        produced = (*process)(handle, &data);
        if (produced < 0) {
            ak_print(48, 1, "[%s:%d] ERROR: EffectProcess, ret = %d\n",
                     "DATA_Process", 0x4bf, produced);
            goto data_error;
        }
        if (data.input_len) {
            data.output += produced;
            data.output_len -= produced;
        }
        *ret_data_len += produced;
        capacity = *(uint32_t *)(info + 0x94);
        if (*ret_data_len > capacity) {
            ak_print(48, 1, "[%s:%d] ERROR: s32DataOutLen > u32OutBufLen, pu32OutDataLen = %d\n",
                     "DATA_Process", 0x4ce, *ret_data_len);
            goto data_error;
        }
        ak_get_ostime(&now);
        if (ak_diff_ms_time(&now, &start) > 499) {
            ak_print(48, 1, "[%s:%d] enEffectType: %d Detect timeout\n",
                     "DATA_Process", 0x4d7, effect_type);
            goto data_error;
        }
    }
    *outbuf = *(unsigned char **)(info + 0x90);
    ret = 0;
    goto unlock;

size_error:
    ak_print(48, 1, "[%s:%d] ERROR: s32OutBufLen is 0\n", "InitResultMemery", 0x651);
init_error:
    ak_print(48, 1, "[%s:%d] ERROR: InitResultMemery failed, s32Ret=%d\n",
             __func__, 0xac4, ret);
    goto unlock;
data_error:
    *ret_data_len = 0;
    ret = 0x30000001;
process_error:
    ak_print(48, 1, "[%s:%d] DATA_Process error\n", __func__, 0xac9);
unlock:
    ak_thread_rwlock_unlock(&tAudioEffectMux);
    return ret;
invalid:
    ak_print(48, 1, "[%s:%d] ERROR: CheckProcessParam failed, s32Ret=%d\n",
             __func__, 0xab0, ret);
    /* The stock wrapper returns 0x101 even when this logged error is 0x100. */
    return 0x101;
}

int ak_vqe_close(int user_id)
{
	int ret = 0;
	unsigned char *info;
	void *handle;
	int (*close_fn)(void *);
	int close_ret;
	if (user_id == 9)
		return AK_MPI_AUDIO_DETECT_DeInit(user_id);
	(void)&u8FlagCbInit_8952; /* section anchor */
	if ((unsigned int)user_id > 9) {
		ak_print(48, 1, "[%s:%d] s32EffectUserId:%d is not in [0,%d]\n", __func__, 0xaea, user_id, 9);
		ret = 0x101;
		goto out;
	}
	ak_print(48, 3, "[%s:%d] Notice: entry\n", __func__, 0xaee);
	ak_thread_rwlock_wrlock(&tAudioEffectMux);
	ak_print(48, 3, "[%s:%d] Notice: lock\n", __func__, 0xaf0);
	info = pstEffectInfo[user_id];
	if (!info) {
		ak_print(48, 1, "[%s:%d] s32EffectUserId: %d is not in used\n", __func__, 0xaf3, user_id);
		ret = 0x101;
	} else {
		handle = *(void **)(info + 4);
		if (!handle) {
			ak_print(48, 1, "[%s:%d] ERROR: Set attr failed, s32EffectUserId = %d\n", __func__, 0xafd, user_id);
			ret = 0x101;
		} else {
			close_fn = *(int (**)(void *))(stAudioEffectReg.bytes + *(uint32_t *)info * 0x20 + 0x10);
			if (!close_fn) {
				ak_print(48, 1, "[%s:%d] stAudioEffectReg[enEffectType].EffectClose is NULL pointer, s32EffectUserId = %d\n", __func__, 0xb0e, user_id);
				ret = 0x101;
			} else {
				close_ret = close_fn(handle);
				if (close_ret == 1)
					*(void **)(info + 4) = 0;
				else {
					ak_print(48, 1, "[%s:%d] ERROR: close filter handle: 0x%x, s32Ret = %d\n", __func__, 0xb08, (unsigned int)(uintptr_t)handle, close_ret);
					ret = 0x117;
				}
			}
		}
		if (*(void **)(info + 0x90)) {
			ak_mem_free(*(void **)(info + 0x90));
			*(void **)(info + 0x90) = 0;
		}
		ak_mem_free(info);
		pstEffectInfo[user_id] = 0;
	}
	ak_thread_rwlock_unlock(&tAudioEffectMux);
	ak_print(48, 3, "[%s:%d] Notice: unlock\n", __func__, 0xb17);
out:
	ak_print(48, 3, "[%s:%d] Notice: exit, s32Ret = %d\n", __func__, 0xb19, ret);
	return ret;
}

char *ak_vqe_get_filter_info(void)
{
	return _SD_GetAudioFilterVersionInfo();
}

int ak_vqe_set_pitch_attr(int vqe_handle_id, struct ak_audio_data_attr *pcm_attr_in, struct ak_audio_pitch_attr *pitch_attr)
{
    int ret; unsigned int type; unsigned char *info; unsigned char attr[0x88];
    (void)&u8FlagCbInit_8952;
    ak_print(48,3,"[%s:%d] Notice: entry\n",__func__,0xb37);
    if (!pcm_attr_in) { ak_print(48,1,"[%s:%d] ERROR: pcm_attr_in is NULL!\n",__func__,0xb3a); ret=0x100; }
    else if (!pitch_attr) { ak_print(48,1,"[%s:%d] ERROR: pitch_attr is NULL!\n",__func__,0xb3b); ret=0x100; }
    else if ((unsigned int)vqe_handle_id > 9) { ak_print(48,1,"[%s:%d] s32EffectUserId:%d is not in [0,%d]\n",__func__,0xb41,vqe_handle_id,9); ret=0x101; }
    else if (!(info=pstEffectInfo[vqe_handle_id])) { ak_print(48,1,"[%s:%d] ERROR: User is NULL\n",__func__,0xb46); ret=0x19000004; }
    else {
        memset(attr,0,sizeof(attr)); memcpy(attr,pitch_attr,8);
        type=*(uint32_t *)info; memcpy(info+0x98,pcm_attr_in,12);
        ret=CheckEffectParam(type,attr);
        if (ret) ak_print(48,1,"[%s:%d] ERROR: CheckEffectParam failed, s32Ret=%d\n",__func__,0xb53,ret);
        else {
            ak_thread_rwlock_wrlock(&tAudioEffectMux);
            info=pstEffectInfo[vqe_handle_id];
            if (!info) { ak_print(48,1,"[%s:%d] s32EffectUserId:%d is not in used\n",__func__,0xb58,vqe_handle_id); ret=0x101; }
            else if (type != *(uint32_t *)info) { ak_print(48,1,"[%s:%d] ERROR: s32EffectUserId->enEffectType = %d, not equ enEffectType = %d\n",__func__,0xb61,*(uint32_t *)info,type); ret=0x101; }
            else { ret=OpenFilter(type,info,pitch_attr); if (ret) ak_print(48,1,"[%s:%d] ERROR: OpenFilter failed, s32Ret=%d\n",__func__,0xb67,ret); }
            ak_thread_rwlock_unlock(&tAudioEffectMux);
        }
    }
    ak_print(48,3,"[%s:%d] Notice: exit, s32Ret = %d\n",__func__,0xb6c,ret);
    return ret;
}

int ak_vqe_set_tw_attr(int vqe_handle_id, struct ak_audio_data_attr *pcm_attr_in)
{
    int ret;
    unsigned char *info;
    (void)&u8FlagCbInit_8952;
    ak_print(48, 3, "[%s:%d] Notice: entry\n", __func__, 0xb7e);
    if (!pcm_attr_in) {
        ak_print(48, 1, "[%s:%d] ERROR: pcm_attr_in is NULL!\n", __func__, 0xb81);
        ret = 0x100;
    } else if ((unsigned int)vqe_handle_id > 9) {
        ak_print(48, 1, "[%s:%d] s32EffectUserId:%d is not in [0,%d]\n", __func__, 0xb87, vqe_handle_id, 9);
        ret = 0x101;
    } else if (!pstEffectInfo[vqe_handle_id]) {
        ak_print(48, 1, "[%s:%d] ERROR: User is NULL\n", __func__, 0xb8c);
        ret = 0x19000004;
    } else {
        ak_thread_rwlock_wrlock(&tAudioEffectMux);
        info = pstEffectInfo[vqe_handle_id];
        if (!info) {
            ak_print(5, 1, "[%s:%d] ERROR: UserId %d not enable!\n", __func__, 0xb91, vqe_handle_id);
            ret = 0x101;
        } else {
            *(uint32_t *)(info + 0x98) = ((uint32_t *)pcm_attr_in)[0];
            *(uint32_t *)(info + 0x9c) = ((uint32_t *)pcm_attr_in)[1];
            *(uint32_t *)(info + 0xa0) = ((uint32_t *)pcm_attr_in)[2];
            ret = OpenFilter(*(uint32_t *)info, info, 0);
            if (ret)
                ak_print(48, 1, "[%s:%d] ERROR: OpenFilter failed, s32Ret=%d\n", __func__, 0xba0, ret);
        }
        ak_thread_rwlock_unlock(&tAudioEffectMux);
    }
    ak_print(48, 3, "[%s:%d] Notice: exit, s32Ret = %d\n", __func__, 0xba5, ret);
    return ret;
}

