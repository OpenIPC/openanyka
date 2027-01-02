// SPDX-License-Identifier: MIT
/* libakaudiofilter/aslc_interface.c: reconstructed from the machine code of Anyka's AK3918AV130
 * libakaudiofilter, which is published without its source.
 */
#include <stdint.h>
#include <string.h>
#include <math.h>

/* SDK aslc_interface.o: data, in the stock object's order */
union AK_ASLC_logInfo_u { const void *w[9]; char bytes[36]; };

static int aslc_ParamSave(void *aslc, void *info);
static unsigned int aslc_update_padding(void *filter);
int _SD_ASLC_SetPara(void *filter);
int _SD_ASLC_Close(void *filter);
int _SD_ASLC_Open(void *filter);
int _SD_ASLC_SetIfo(void *filter, void *info);
int _SD_ASLC_Control(void *filter);
int _SD_ASLC_SetOsmpBitwidth(void *filter, int bitwidth);
int _SD_Filter_SetAslcSilenceLevel(void *audio_filter, uint32_t silenceLevel);
int _SD_Filter_SetAslcSilenceTime(void *audio_filter, uint32_t silenceTime);
const void *_SD_ASLC_login(void *plogInput);

extern uintptr_t **g_sdlib_cb_V2_2;
extern uint32_t sdfilter_global_zone_mask;
extern unsigned int __aeabi_uidiv(unsigned int numerator, unsigned int denominator);
extern int __aeabi_idiv(int numerator, int denominator);
extern int ak_aslc_SetMileStone(void *state, int *milestone);
extern int ak_aslc_SetTimeParam(void *state, void *param);
extern int sd_filter_init_input_frame_buffer(void *filter, int size);
extern void sd_filter_set_pcm_padding(void *filter, int padding);
static int aslc_ParamSave(void *aslc, void *param);
static unsigned int aslc_update_padding(void *filter);
extern void ak_aslc_destory(void *state);
extern int ak_aslc_init(void *state);
static int aslc_ParamSave(void *aslc, void *info);
extern int _SD_ASLC_Close(void *filter);
extern void ak_aslc_clean(void *state);
extern void *sd_filter_get_input_pcm(void *filter, int size);
extern int ak_aslc_process(void *filter);
extern const char STR_API_CHECK_FAIL_V2_2[];
extern const char STR_API_LOCK_FAIL_V2_2[];
extern int _SD_Filter_IOControl(void *audio_filter, void *param);
extern int _ff9ca706c7(int type, const void *info);

static union AK_ASLC_logInfo_u AK_ASLC_logInfo;

static int aslc_ParamSave(void *aslc, void *info)
{
	char *st = aslc;
	char *in = info;
	char *param;
	uint16_t start;
	int32_t look_ahead;
	int32_t attack;
	int32_t release;
	uint16_t channels;
	int32_t gain;
	int32_t milestone[21];
	int32_t preset;
	float vol;
	float db_x;
	float db_y;
	float chosen;
	float tmp;
	void (*printf_cb)(const char *, ...);
	int ret;

	param = *(char **)(in + 0xc);
	start = *(uint16_t *)(param + 4);
	if (start == 0)
		start = *(uint16_t *)(param + 2);
	*(uint16_t *)(param + 4) = start;

	attack = *(int32_t *)(param + 0x14);
	if (attack == 0)
		attack = 1;
	*(int32_t *)(param + 0x14) = attack;

	release = *(int32_t *)(param + 0x18);
	if (release == 0)
		release = 0x514;
	*(int32_t *)(param + 0x18) = release;

	look_ahead = *(int32_t *)(param + 0x10);
	if (look_ahead == 0)
		look_ahead = 2;
	*(int32_t *)(param + 0x10) = look_ahead;

	if ((sdfilter_global_zone_mask & 0x10) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## maxLenin:%d, jointCh:%d\n",
			  *(uint16_t *)(param + 0xe), *(uint16_t *)(param + 0xc));
		if ((sdfilter_global_zone_mask & 0x10) != 0) {
			printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
			printf_cb("## preset:%d, vol_dB:%d(Q10)\n",
				  *(int32_t *)(param + 0x1c), *(int32_t *)(param + 8));
		}
	}

	*(int32_t *)(st + 0x1c) = *(int32_t *)(in + 4);
	channels = *(uint16_t *)(in + 8);
	*(int32_t *)(st + 0x20) = channels;
	if (channels == 1) {
		*(int32_t *)st = 0;
	} else if (channels == 2) {
		*(int32_t *)st = (*(uint16_t *)(param + 0xc) != 0) ? 2 : 1;
	} else {
		if ((sdfilter_global_zone_mask & 1) != 0) {
			printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
			printf_cb("## aslc not support %d channels\n", channels);
		}
		return -1;
	}

	*(uint16_t *)(st + 0x8e) = (uint16_t)__aeabi_uidiv(
		(uint16_t)__aeabi_uidiv(*(uint16_t *)(param + 0xe),
				       *(uint16_t *)(in + 0xa) >> 3),
		channels);

	gain = (int32_t)(powf(10.0f, ((float)*(int32_t *)(param + 8) / 1024.0f) / 20.0f) *
			 32768.0f);
	*(int32_t *)(st + 0x2c) = gain;

	memcpy(milestone, param + 0x20, 0x54);
	if (*param == 0) {
		*(int32_t *)(st + 0x2c) = 0x8000;
		milestone[0] = 2;
		milestone[3] = 0x8000;
		milestone[4] = 0x8000;
	} else {
		preset = *(int32_t *)(param + 0x1c);
		if (preset == 0) {
			memset(milestone, 0, 0x54);
			if (gain > *(uint16_t *)(param + 2)) {
				milestone[0] = 3;
				milestone[3] = __aeabi_idiv(*(uint16_t *)(param + 4) << 15, gain);
				milestone[4] = *(uint16_t *)(param + 4);
				milestone[5] = 0x8000;
				milestone[6] = *(uint16_t *)(param + 2);
			} else {
				milestone[0] = 2;
				milestone[3] = 0x8000;
				milestone[4] = gain;
			}
		} else if (preset == 1) {
			if (milestone[0] == 0) {
				milestone[0] = 5;
				milestone[1] = 0;
				milestone[2] = 0;
				milestone[3] = (int32_t)(powf(10.0f, -2.5f) * 32768.0f);
				milestone[4] = 0;
				milestone[5] = (int32_t)(powf(10.0f, -2.0f) * 32768.0f);
				milestone[6] = (int32_t)(powf(10.0f, -2.0f) * 32768.0f);
				milestone[7] = (int32_t)(powf(10.0f, 0.0f) * 32768.0f);
				milestone[8] = *(uint16_t *)(param + 2);
				milestone[9] = (int32_t)(powf(10.0f, 0.0f) * 32768.0f);
				milestone[10] = *(uint16_t *)(param + 2);
			}
			if (milestone[0] != 5) {
				if ((sdfilter_global_zone_mask & 1) != 0) {
					printf_cb = (void (*)(const char *, ...))
						((uintptr_t *)g_sdlib_cb_V2_2)[2];
					printf_cb("## noise gate must have 5-point milestones. see template as reference\n");
				}
				return -1;
			}
			vol = (float)*(int32_t *)(param + 8) / 1024.0f;
			db_x = log10f((float)milestone[5] * (1.0f / 32768.0f)) * 20.0f;
			db_y = log10f((float)milestone[10] * (1.0f / 32768.0f)) * 20.0f;
			chosen = vol + db_x;
			if (!(db_y > chosen))
				chosen = db_y;
			milestone[6] = (int32_t)(powf(10.0f, chosen / 20.0f) * 32768.0f);

			db_x = log10f((float)milestone[5] * (1.0f / 32768.0f)) * 20.0f;
			db_y = log10f((float)milestone[10] * (1.0f / 32768.0f)) * 20.0f;
			tmp = db_y - vol;
			if (!(tmp < 0.0f))
				tmp = 0.0f;
			if (db_x > tmp)
				chosen = db_x;
			else if (db_y - vol < 0.0f)
				chosen = db_y - vol;
			else
				chosen = 0.0f;
			milestone[7] = (int32_t)(powf(10.0f, chosen / 20.0f) * 32768.0f);
		}
	}

	ret = ak_aslc_SetMileStone(aslc, milestone);
	if (ret < 0)
		return -1;
	return ak_aslc_SetTimeParam(aslc, param) >> 31;
}

static unsigned int aslc_update_padding(void *filter)
{
	void *aslc = *(void **)((char *)filter + 0x40);
	unsigned int bits_per_sample = *(uint16_t *)((char *)filter + 0x16);
	int lookahead_samples = *(int *)((char *)aslc + 0x14);
	int channels = *(int *)((char *)aslc + 0x20);
	unsigned int padding = (bits_per_sample * (unsigned int)channels *
				(unsigned int)lookahead_samples) >> 3;

	sd_filter_init_input_frame_buffer(filter, (int)padding);
	sd_filter_set_pcm_padding(filter, (int)padding);
	return padding;
}

int _SD_ASLC_SetPara(void *filter)
{
	if (aslc_ParamSave(*(void **)((char *)filter + 0x40), (char *)filter + 0xc) < 0)
		return 0;
	aslc_update_padding(filter);
	return 1;
}

int _SD_ASLC_Close(void *filter)
{
	void *aslc;
	void *buf;
	void (*printf_cb)(const char *, ...);
	void (*free_cb)(void *);

	aslc = *(void **)((char *)filter + 0x40);
	if ((sdfilter_global_zone_mask & 0x20) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## ASLC close\n");
	}
	if (aslc != 0) {
		ak_aslc_destory(aslc);
		buf = *(void **)((char *)aslc + 0x9c);
		if (buf != 0) {
			free_cb = (void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[1];
			free_cb(buf);
			*(void **)((char *)aslc + 0x9c) = 0;
		}
		free_cb = (void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[1];
		free_cb(aslc);
		*(void **)((char *)filter + 0x40) = 0;
	}
	return 1;
}

int _SD_ASLC_Open(void *filter)
{
	void *(*malloc_cb)(unsigned int);
	void (*printf_cb)(const char *, ...);
	void *aslc;
	unsigned char *param;

	malloc_cb = (void *(*)(unsigned int))((uintptr_t *)g_sdlib_cb_V2_2)[0];
	aslc = malloc_cb(0xac);
	if (aslc == 0)
		return 0;
	*(void **)((char *)filter + 0x40) = aslc;
	memset(aslc, 0, 0xac);
	param = *(unsigned char **)((char *)filter + 0x18);
	if (ak_aslc_init(aslc) < 0) {
		_SD_ASLC_Close(filter);
		return 0;
	}
	if ((sdfilter_global_zone_mask & 0x10) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## sr:%d, ch:%d, bitsPerSmp:%d\n",
			  *(int *)((char *)filter + 0x10),
			  *(uint16_t *)((char *)filter + 0x14),
			  *(uint16_t *)((char *)filter + 0x16));
	}
	if (aslc_ParamSave(aslc, (char *)filter + 0xc) < 0) {
		_SD_ASLC_Close(filter);
		return 0;
	}
	aslc_update_padding(filter);
	*((unsigned char *)filter + 0x3e) =
		(unsigned char)(*((unsigned char *)filter + 0x3e) | 8);
	if ((sdfilter_global_zone_mask & 0x40) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## ASLC OPEN OK ena:%d, lookAheadLen:%d\n",
			  *param, *(int *)((char *)aslc + 0x14));
	}
	return 1;
}

int _SD_ASLC_SetIfo(void *filter, void *info)
{
	void *aslc;
	uint32_t cmd;
	void (*printf_cb)(const char *, ...);
	int32_t level;
	uint16_t time_ms;
	uint32_t cnt;

	aslc = *(void **)((char *)filter + 0x40);
	cmd = *(uint32_t *)info;
	if (cmd == 2) {
		time_ms = *(uint16_t *)((char *)info + 4);
		cnt = ((uint32_t)time_ms * *(uint32_t *)((char *)aslc + 0x1c)) / 1000u;
		*(uint32_t *)((char *)aslc + 0x28) = cnt;
		if ((sdfilter_global_zone_mask & 0x100) == 0)
			return 1;
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("# ASLC set silence: time=%d, cnt=%d\n", time_ms, cnt);
		return 1;
	}
	if (cmd == 0x7f000002) {
		ak_aslc_clean(aslc);
		return 1;
	}
	if (cmd != 1)
		return 0;
	level = *(int32_t *)((char *)info + 4);
	*(int32_t *)((char *)aslc + 0x24) = level;
	if ((sdfilter_global_zone_mask & 0x100) == 0)
		return 1;
	printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
	printf_cb("# ASLC set silence: level=%d\n", level);
	return 1;
}

int _SD_ASLC_Control(void *filter)
{
	char *aslc;
	int *pcm;
	uint16_t bits;
	int channels;
	int frame_bytes;
	int avail;
	int want;
	int nframes;
	int filled;
	int need;
	int new_cap;
	int nbytes;
	int nsamples;
	int produced;
	int ret;
	int fetched;
	void *saved;
	void *newbuf;
	void *oldbuf;
	int32_t *dst;
	int16_t *src;
	int i;
	void *(*malloc_cb)(unsigned int);
	void (*free_cb)(void *);
	void (*printf_cb)(const char *, ...);

	aslc = *(char **)((char *)filter + 0x40);
	pcm = *(int **)((char *)filter + 0x38);
	bits = *(uint16_t *)((char *)filter + 0x16);
	channels = *(int *)(aslc + 0x20);
	frame_bytes = (int)(bits >> 3) * channels;
	avail = pcm[1];
	fetched = 0;
	saved = 0;

	if (avail == 0 && *((unsigned char *)filter + 0x3f) != 0) {
		int room;
		int cap;

		saved = (void *)pcm[0];
		room = *(int *)((char *)filter + 0x4c) - *(int *)((char *)filter + 0x50);
		room &= ~(room >> 31);
		cap = pcm[5];
		if (room < cap)
			cap = room;
		want = cap;
		pcm[0] = (int)(uintptr_t)sd_filter_get_input_pcm(filter, want);
		if (pcm[0] == 0)
			want = avail;
		fetched = 1;
	} else {
		want = pcm[5];
		if (avail < want)
			want = avail;
	}

	nframes = want / frame_bytes;
	filled = *(int *)(aslc + 0xa8);
	need = filled + nframes;
	if ((uint32_t)*(int *)(aslc + 0xa0) < (uint32_t)need) {
		new_cap = nframes + *(int *)(aslc + 0x14);
		if (need >= new_cap)
			new_cap = need;
		nbytes = channels * 4 * new_cap;
		malloc_cb = (void *(*)(unsigned int))((uintptr_t *)g_sdlib_cb_V2_2)[0];
		newbuf = malloc_cb((unsigned int)nbytes);
		if (newbuf == 0) {
			if ((sdfilter_global_zone_mask & 1) != 0) {
				printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
				printf_cb("## err: malloc aslc buf (%dB) failed\n", nbytes);
			}
			ret = -4;
			goto restore;
		}
		oldbuf = *(void **)(aslc + 0x9c);
		if (oldbuf != 0) {
			memcpy(newbuf, oldbuf, (size_t)(filled * channels * 4));
			if ((sdfilter_global_zone_mask & 4) != 0) {
				printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
				printf_cb("## realloc %d\n", nbytes);
			}
			free_cb = (void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[1];
			free_cb(oldbuf);
		}
		*(void **)(aslc + 0x9c) = newbuf;
		*(int *)(aslc + 0xa0) = new_cap;
	}

	dst = (int32_t *)(*(char **)(aslc + 0x9c) +
			  *(int *)(aslc + 0xa8) * channels * 4);
	nsamples = nframes * channels;
	if (bits == 16) {
		src = (int16_t *)(uintptr_t)pcm[0];
		if (nsamples > 0) {
			for (i = 0; i < nsamples; i++)
				dst[i] = src[i];
		}
	} else if (bits == 32) {
		memcpy(dst, (void *)(uintptr_t)pcm[0], (size_t)(nsamples * 4));
	} else {
		ret = -3;
		goto restore;
	}

	*(int *)(aslc + 0xa8) = *(int *)(aslc + 0xa8) + nframes;
	produced = ak_aslc_process(filter);
	ret = *(int *)(aslc + 0x98) * produced;
	if (ret >= 0) {
		pcm[1] = pcm[1] - want;
		pcm[0] = pcm[0] + want;
	}

restore:
	if (fetched) {
		pcm[0] = (int)(uintptr_t)saved;
		pcm[1] = 0;
	}
	return ret;
}

int _SD_ASLC_SetOsmpBitwidth(void *filter, int bitwidth)
{
	void (*printf_cb)(const char *, ...);
	void *aslc;

	if (bitwidth == 16 || bitwidth == 32) {
		aslc = *(void **)((char *)filter + 0x40);
		*(uint32_t *)((char *)aslc + 0x98) = (uint32_t)bitwidth >> 3;
		return 1;
	}
	if ((sdfilter_global_zone_mask & 1) == 0)
		return 0;
	printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
	printf_cb("## aslc invalid bit: %d\n", bitwidth);
	return 0;
}

int _SD_Filter_SetAslcSilenceLevel(void *audio_filter, uint32_t silenceLevel)
{
	void (*printf_cb)(const char *, ...);
	uint16_t flags;
	uint16_t locked;
	struct {
		uint32_t cmd;
		uint32_t arg;
	} ctl;
	int ret;

	if (audio_filter == 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2, "_SD_Filter_SetAslcSilenceLevel",
			  "audio_filter");
		return 0;
	}
	if ((sdfilter_global_zone_mask & 8) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## ++ %s (%p)\n", "_SD_Filter_SetAslcSilenceLevel",
			  audio_filter);
	}
	flags = *(uint16_t *)((char *)audio_filter + 0x3c);
	locked = (uint16_t)(flags & 0x90d0);
	if (locked != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_LOCK_FAIL_V2_2, "_SD_Filter_SetAslcSilenceLevel",
			  locked);
	}
	flags = *(uint16_t *)((char *)audio_filter + 0x3c);
	*(uint16_t *)((char *)audio_filter + 0x3c) = (uint16_t)(flags | 0x80);
	ctl.cmd = 1;
	ctl.arg = silenceLevel;
	ret = _SD_Filter_IOControl(audio_filter, &ctl);
	flags = *(uint16_t *)((char *)audio_filter + 0x3c);
	*(uint16_t *)((char *)audio_filter + 0x3c) = (uint16_t)(flags & 0xff7f);
	if ((sdfilter_global_zone_mask & 8) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## -- %s (%p)\n", "_SD_Filter_SetAslcSilenceLevel",
			  audio_filter);
	}
	return ret;
}

int _SD_Filter_SetAslcSilenceTime(void *audio_filter, uint32_t silenceTime)
{
	void (*printf_cb)(const char *, ...);
	uint16_t flags;
	uint16_t locked;
	struct {
		uint32_t cmd;
		uint32_t arg;
	} ctl;
	int ret;

	if (audio_filter == 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2, "_SD_Filter_SetAslcSilenceTime",
			  "audio_filter");
		return 0;
	}
	if ((sdfilter_global_zone_mask & 8) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## ++ %s (%p)\n", "_SD_Filter_SetAslcSilenceTime",
			  audio_filter);
	}
	flags = *(uint16_t *)((char *)audio_filter + 0x3c);
	locked = (uint16_t)(flags & 0x90d0);
	if (locked != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_LOCK_FAIL_V2_2, "_SD_Filter_SetAslcSilenceTime",
			  locked);
	}
	flags = *(uint16_t *)((char *)audio_filter + 0x3c);
	*(uint16_t *)((char *)audio_filter + 0x3c) = (uint16_t)(flags | 0x80);
	ctl.cmd = 2;
	ctl.arg = silenceTime;
	ret = _SD_Filter_IOControl(audio_filter, &ctl);
	flags = *(uint16_t *)((char *)audio_filter + 0x3c);
	*(uint16_t *)((char *)audio_filter + 0x3c) = (uint16_t)(flags & 0xff7f);
	if ((sdfilter_global_zone_mask & 8) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## -- %s (%p)\n", "_SD_Filter_SetAslcSilenceTime",
			  audio_filter);
	}
	return ret;
}

const void *_SD_ASLC_login(void *plogInput)
{
    (void)plogInput;
    _ff9ca706c7(0xb, AK_ASLC_logInfo.bytes);
    return AK_ASLC_logInfo.bytes;
}

static union AK_ASLC_logInfo_u AK_ASLC_logInfo = { { (const void *)_SD_ASLC_Open, (const void *)_SD_ASLC_Control, (const void *)_SD_ASLC_Close, (const void *)_SD_ASLC_SetPara, (const void *)_SD_ASLC_SetIfo, (const void *)0x74, "ASLC", 0, 0 } };

/* hidden in the stock object */
__asm__(".hidden _SD_ASLC_SetPara");
__asm__(".hidden _SD_ASLC_Close");
__asm__(".hidden _SD_ASLC_Open");
__asm__(".hidden _SD_ASLC_SetIfo");
__asm__(".hidden _SD_ASLC_Control");
__asm__(".hidden _SD_ASLC_SetOsmpBitwidth");
