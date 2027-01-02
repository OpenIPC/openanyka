// SPDX-License-Identifier: MIT
/* libakaudiofilter/eq_main.c: reconstructed from the machine code of Anyka's AK3918AV130
 * libakaudiofilter, which is published without its source.
 */
#include <stdint.h>
#include <string.h>
#include <math.h>

/* SDK eq_main.o: data, in the stock object's order */
union AK_EQ_logInfo_u { const void *w[9]; char bytes[36]; };

static int _SD_EQ_Close(void *filter);
static int _SD_EQ_SetPara(void *filter);
static int _SD_EQ_Open(void *filter);
static int _SD_EQ_Control(void *filter);
int _SD_EQ_SetOsmpBitwidth(void *filter, int bitwidth);
int _SD_EQ_SetIsmpBitwidth(void *filter, int bitwidth);
int _SD_EQ_GetEdit(void);
int _SD_EQ_SetTmpbuf1(void *filter, void *tmpbuf, int size);
void *_SD_Filter_GetEqTimePara(void *audio_filter, void *info);
int _SD_Filter_DestoryEqTimePara(void *audio_filter, void *peqTime);
int _SD_Filter_SetEqTimePara(void *audio_filter, void *peqTime);
const void *_SD_EQ_login(void *plogInput);

extern uintptr_t **g_sdlib_cb_V2_2;
extern uint32_t sdfilter_global_zone_mask;
extern int _AK_EQ_ParamSave(void *param, void *eq);
extern const char STR_MALLOC_FAIL_V2_2[];
extern void _AK_EQ_ParamUpdate(void *filter, void *eq);
extern int _AK_EQ_Freqz(void *filter, int chan);
extern int __aeabi_idiv(int numerator, int denominator);
extern const char STR_API_CHECK_FAIL_V2_2[];
extern const char STR_API_LOCK_FAIL_V2_2[];
extern int _AK_EQ_checkSetting(void *band, int sample_rate);
extern void _AK_EQ_GetTimeDesc(void *band, void *desc, int sample_rate);
extern int _ff9ca706c7(int type, const void *info);

static union AK_EQ_logInfo_u AK_EQ_logInfo;

static int _SD_EQ_Close(void *filter)
{
	void *eq;
	void (*printf_cb)(const char *, ...);
	void (*free_cb)(void *);

	if (filter == 0)
		return 0;
	eq = *(void **)((char *)filter + 0x40);
	if ((sdfilter_global_zone_mask & 0x20) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## EQ close\n");
	}
	if (*(void **)((char *)eq + 0x2cc) != 0) {
		free_cb = (void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[1];
		free_cb(*(void **)((char *)eq + 0x2cc));
		*(void **)((char *)eq + 0x2cc) = 0;
	}
	if (*(void **)((char *)eq + 0x20c) != 0 &&
	    *(int *)((char *)eq + 0x214) == 1) {
		free_cb = (void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[1];
		free_cb(*(void **)((char *)eq + 0x20c));
		*(void **)((char *)eq + 0x20c) = 0;
	}
	free_cb = (void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[1];
	free_cb(*(void **)((char *)filter + 0x40));
	*(void **)((char *)filter + 0x40) = 0;
	return 1;
}

static int _SD_EQ_SetPara(void *filter)
{
	void (*printf_cb)(const char *, ...);

	if (filter == 0)
		return -1;
	if (*(void **)((char *)filter + 0x40) == 0)
		return -1;
	_AK_EQ_ParamSave((char *)filter + 0xc, *(void **)((char *)filter + 0x40));
	if ((sdfilter_global_zone_mask & 0x20) == 0)
		return 1;
	printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
	printf_cb("## _SD_EQ_SetPara ok\n");
	return 1;
}

static int _SD_EQ_Open(void *filter)
{
	void *(*malloc_cb)(unsigned int);
	void *eq;
	void *buf;
	void (*printf_cb)(const char *, ...);

	malloc_cb = (void *(*)(unsigned int))((uintptr_t *)g_sdlib_cb_V2_2)[0];
	eq = malloc_cb(0x2d8);
	*(void **)((char *)filter + 0x40) = eq;
	if (eq == 0)
		return 0;
	memset(eq, 0, 0x2d8);
	*((unsigned char *)eq + 0x2d0) = 0x10;
	*((unsigned char *)eq + 0x2d1) = 0x10;
	malloc_cb = (void *(*)(unsigned int))((uintptr_t *)g_sdlib_cb_V2_2)[0];
	buf = malloc_cb(0xd8);
	*(void **)((char *)eq + 0x2cc) = buf;
	if (buf == 0)
		return 0;
	memset(buf, 0, 0xd8);
	_AK_EQ_ParamSave((char *)filter + 0xc, eq);
	*(int *)((char *)eq + 0x210) = 0;
	*(int *)((char *)eq + 0x214) = 0;
	*((unsigned char *)filter + 0x3e) =
		(unsigned char)(*((unsigned char *)filter + 0x3e) | 8);
	if ((sdfilter_global_zone_mask & 0x20) == 0)
		return 1;
	printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
	printf_cb("## EQ open ok\n");
	return 1;
}

static int _SD_EQ_Control(void *filter)
{
	char *eq;
	uint32_t *pcm;
	uint32_t nbytes;
	int nsamples;
	int produced;
	int32_t gain;
	int16_t *src;
	int16_t *dst;
	int16_t sample;
	int32_t prod;
	int32_t scaled;
	void *(*malloc_cb)(unsigned int);
	void (*free_cb)(void *);
	void (*printf_cb)(const char *, ...);

	if (filter == 0)
		return -2;
	eq = *(char **)((char *)filter + 0x40);
	if (eq == 0)
		return -2;
	if (*(int *)(eq + 0x21c) != 0)
		_AK_EQ_ParamUpdate(filter, eq);
	pcm = *(uint32_t **)((char *)filter + 0x38);
	nbytes = pcm[1];
	if (pcm[5] < nbytes)
		nbytes = pcm[5];
	if (*(unsigned char *)eq == 0 || *(int *)(eq + 0x218) == 0) {
		if (*(int16_t *)(*(char **)((char *)filter + 0x18) + 4) == 0) {
			if ((void *)pcm[4] != (void *)pcm[0])
				memcpy((void *)pcm[4], (void *)pcm[0], nbytes);
		} else {
			gain = *(int32_t *)(eq + 0x220);
			nsamples = (int)(nbytes >> 1);
			if (nsamples != 0) {
				src = (int16_t *)pcm[0];
				dst = (int16_t *)pcm[4];
				do {
					sample = *src++;
					prod = gain * sample;
					scaled = prod >> 10;
					if ((prod >> 31) != (prod >> 25))
						scaled = (prod >> 31) ^ 0x7fff;
					*dst++ = (int16_t)scaled;
					nsamples--;
				} while (nsamples != 0);
			}
		}
	} else {
		nsamples = __aeabi_idiv((int)nbytes,
					*((unsigned char *)eq + 0x2d1) >> 3);
		*(int *)(eq + 0x2d4) = nsamples;
		if (*(uint32_t *)(eq + 0x210) < (uint32_t)nsamples) {
			if (*(void **)(eq + 0x20c) != 0 &&
			    *(int *)(eq + 0x214) == 1) {
				free_cb = (void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[1];
				free_cb(*(void **)(eq + 0x20c));
				*(void **)(eq + 0x20c) = 0;
			}
			malloc_cb = (void *(*)(unsigned int))((uintptr_t *)g_sdlib_cb_V2_2)[0];
			*(void **)(eq + 0x20c) = malloc_cb((unsigned int)nsamples << 2);
			if (*(void **)(eq + 0x20c) == 0) {
				if ((sdfilter_global_zone_mask & 1) != 0) {
					printf_cb = (void (*)(const char *, ...))
						((uintptr_t *)g_sdlib_cb_V2_2)[2];
					printf_cb(STR_MALLOC_FAIL_V2_2, "eq tbub1");
				}
				return -4;
			}
			*(int *)(eq + 0x210) = nsamples;
			*(int *)(eq + 0x214) = 1;
		}
		if (*(uint16_t *)((char *)filter + 0x14) == 2) {
			produced = _AK_EQ_Freqz(filter, 0);
			produced += _AK_EQ_Freqz(filter, 1);
		} else {
			*(uint16_t *)((char *)filter + 0x14) = 1;
			produced = _AK_EQ_Freqz(filter, 0);
		}
		nbytes = (uint32_t)produced *
			 (*((unsigned char *)eq + 0x2d0) >> 3);
	}
	pcm = *(uint32_t **)((char *)filter + 0x38);
	pcm[0] += nbytes;
	pcm = *(uint32_t **)((char *)filter + 0x38);
	pcm[1] -= nbytes;
	return (int)nbytes;
}

int _SD_EQ_SetOsmpBitwidth(void *filter, int bitwidth)
{
	void *eq;

	if (filter == 0)
		return 0;
	if (bitwidth != 16 && bitwidth != 32)
		return 0;
	eq = *(void **)((char *)filter + 0x40);
	*((unsigned char *)eq + 0x2d0) = (unsigned char)bitwidth;
	return 1;
}

int _SD_EQ_SetIsmpBitwidth(void *filter, int bitwidth)
{
	void *eq;

	if (filter == 0)
		return 0;
	if (bitwidth != 16 && bitwidth != 32)
		return 0;
	eq = *(void **)((char *)filter + 0x40);
	*((unsigned char *)eq + 0x2d1) = (unsigned char)bitwidth;
	return 1;
}

int _SD_EQ_GetEdit(void)
{
	return 1;
}

int _SD_EQ_SetTmpbuf1(void *filter, void *tmpbuf, int size)
{
	void *eq;
	void (*free_cb)(void *);

	eq = *(void **)((char *)filter + 0x40);
	if (*(int *)((char *)eq + 0x214) == 1 &&
	    *(void **)((char *)eq + 0x20c) != 0) {
		free_cb = (void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[1];
		free_cb(*(void **)((char *)eq + 0x20c));
	}
	if (size < 0)
		size = size + 3;
	*(int *)((char *)eq + 0x210) = size >> 2;
	*(void **)((char *)eq + 0x20c) = tmpbuf;
	*(int *)((char *)eq + 0x214) = 0;
	return 0;
}

/* info is T_AUDIO_FILTER_IN_INFO; m_eq starts at +0x14 after the padded
 * header. The returned 0xd8-byte block is cIsEnable, preGain, prevol, bands,
 * then up to 10 time descriptors of 0x14 bytes. Stock divides preGain by
 * 1023.0 rather than 1024.0 when converting Q10 dB to linear Q10 gain. */
void *_SD_Filter_GetEqTimePara(void *audio_filter, void *info)
{
	void (*printf_cb)(const char *, ...);
	void *(*malloc_cb)(unsigned int);
	uint16_t flags;
	uint16_t locked;
	uint32_t bands[40];
	uint32_t band[4];
	void *peq;
	int sample_rate;
	int nvalid;
	int i;
	int16_t preGain;
	double db;

	if (audio_filter == 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2, "_SD_Filter_GetEqTimePara",
			  "audio_filter");
		return 0;
	}
	if (info == 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2, "_SD_Filter_GetEqTimePara",
			  "info");
		return 0;
	}
	if (*(int *)info != 1) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2, "_SD_Filter_GetEqTimePara",
			  "_SD_FILTER_EQ == info->m_Type");
		return 0;
	}
	if ((sdfilter_global_zone_mask & 8) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## ++ %s (%p)\n", "_SD_Filter_GetEqTimePara",
			  audio_filter);
	}
	flags = *(uint16_t *)((char *)audio_filter + 0x3c);
	locked = (uint16_t)(flags & 0x90d0);
	if (locked != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		/* stock omits the locked-mask argument the format string expects */
		printf_cb(STR_API_LOCK_FAIL_V2_2, "_SD_Filter_GetEqTimePara");
	}
	flags = *(uint16_t *)((char *)audio_filter + 0x3c);
	*(uint16_t *)((char *)audio_filter + 0x3c) = (uint16_t)(flags | 0x80);
	if ((sdfilter_global_zone_mask & 0x100) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## _SD_Filter_GetEqTimePara(), info:%p, type:%d\n",
			  info, *(int *)info);
	}

	memset(bands, 0, 0xa0);
	nvalid = 0;
	sample_rate = *(int *)((char *)info + 4);
	for (i = 0; i < 10; i++) {
		if (*((unsigned char *)info + 0x7a + i) != 0)
			continue;
		band[1] = *(uint32_t *)((char *)info + 0x20 + i * 4);
		band[3] = (uint32_t)*(int16_t *)((char *)info + 0x48 + i * 2);
		band[2] = *(uint16_t *)((char *)info + 0x5c + i * 2);
		band[0] = *((unsigned char *)info + 0x70 + i);
		if (_AK_EQ_checkSetting(band, sample_rate) == 1) {
			bands[nvalid * 4] = band[0];
			bands[nvalid * 4 + 1] = band[1];
			bands[nvalid * 4 + 2] = band[2];
			bands[nvalid * 4 + 3] = band[3];
			*((unsigned char *)info + 0x7a + i) = 0;
			nvalid = nvalid + 1;
		} else {
			*((unsigned char *)info + 0x7a + i) = 1;
		}
	}

	malloc_cb = (void *(*)(unsigned int))((uintptr_t *)g_sdlib_cb_V2_2)[0];
	peq = malloc_cb(0xd8);
	if (peq == 0) {
		peq = 0;
	} else {
		memset(peq, 0, 0xd8);
		*(int *)((char *)peq + 12) = nvalid;
		preGain = *(int16_t *)((char *)info + 0x18);
		db = (double)preGain / 1023.0;
		db = db / 20.0;
		db = pow(10.0, db);
		db = db * 1024.0;
		*(int *)((char *)peq + 8) = (int)db;
		*(int *)((char *)peq + 4) = preGain;
		for (i = 0; i < nvalid; i++)
			_AK_EQ_GetTimeDesc(&bands[i * 4],
					   (char *)peq + 0x10 + i * 0x14,
					   sample_rate);
		if (nvalid != 0 && *(int *)((char *)info + 0x14) != 0)
			*(int *)peq = 1;
		else
			*(int *)peq = 0;
		if ((sdfilter_global_zone_mask & 0x10) != 0) {
			printf_cb = (void (*)(const char *, ...))
				((uintptr_t *)g_sdlib_cb_V2_2)[2];
			printf_cb("## _SD_EQ_GetEqTimePara(): cIsEnable(%d), bands(%d), prevol(%d), pab(%p)\n",
				  *(int *)peq, *(int *)((char *)peq + 12),
				  *(int *)((char *)peq + 8),
				  (char *)peq + 0x10);
		}
	}

	flags = *(uint16_t *)((char *)audio_filter + 0x3c);
	*(uint16_t *)((char *)audio_filter + 0x3c) = (uint16_t)(flags & 0xff7f);
	if ((sdfilter_global_zone_mask & 8) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		/* stock omits the pointer argument the format string expects */
		printf_cb("## -- %s (%p)\n", "_SD_Filter_GetEqTimePara");
	}
	return peq;
}

int _SD_Filter_DestoryEqTimePara(void *audio_filter, void *peqTime)
{
	void (*printf_cb)(const char *, ...);
	void (*free_cb)(void *);
	uint16_t flags;
	uint16_t locked;

	if (audio_filter == 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2, "_SD_Filter_DestoryEqTimePara",
			  "audio_filter");
		return 0;
	}
	if (peqTime == 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2, "_SD_Filter_DestoryEqTimePara",
			  "peqTime");
		return 0;
	}
	if ((sdfilter_global_zone_mask & 8) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## ++ %s (%p)\n", "_SD_Filter_DestoryEqTimePara",
			  audio_filter);
	}
	flags = *(uint16_t *)((char *)audio_filter + 0x3c);
	locked = (uint16_t)(flags & 0x90d0);
	if (locked != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		/* stock omits the locked-mask argument the format string expects */
		printf_cb(STR_API_LOCK_FAIL_V2_2, "_SD_Filter_DestoryEqTimePara");
	}
	flags = *(uint16_t *)((char *)audio_filter + 0x3c);
	*(uint16_t *)((char *)audio_filter + 0x3c) = (uint16_t)(flags | 0x80);
	free_cb = (void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[1];
	free_cb(peqTime);
	flags = *(uint16_t *)((char *)audio_filter + 0x3c);
	*(uint16_t *)((char *)audio_filter + 0x3c) = (uint16_t)(flags & 0xff7f);
	if ((sdfilter_global_zone_mask & 8) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## -- %s (%p)\n", "_SD_Filter_DestoryEqTimePara",
			  audio_filter);
	}
	return 1;
}

int _SD_Filter_SetEqTimePara(void *audio_filter, void *peqTime)
{
	void (*printf_cb)(const char *, ...);
	uint16_t flags;
	uint16_t locked;
	void *eq;
	int ret;

	if (audio_filter == 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2, "_SD_Filter_SetEqTimePara",
			  "audio_filter");
		return 0;
	}
	if (peqTime == 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2, "_SD_Filter_SetEqTimePara",
			  "peqTime");
		return 0;
	}
	if ((sdfilter_global_zone_mask & 8) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## ++ %s (%p)\n", "_SD_Filter_SetEqTimePara",
			  audio_filter);
	}
	flags = *(uint16_t *)((char *)audio_filter + 0x3c);
	locked = (uint16_t)(flags & 0x90d0);
	if (locked != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_LOCK_FAIL_V2_2, "_SD_Filter_SetEqTimePara",
			  locked);
	}
	flags = *(uint16_t *)((char *)audio_filter + 0x3c);
	*(uint16_t *)((char *)audio_filter + 0x3c) = (uint16_t)(flags | 0x80);
	eq = *(void **)((char *)audio_filter + 0x40);
	if (eq == 0) {
		ret = 0;
	} else {
		*(int *)((char *)eq + 0x21c) = 2;
		memcpy(*(void **)((char *)eq + 0x2cc), peqTime, 0xd8);
		ret = 1;
	}
	flags = *(uint16_t *)((char *)audio_filter + 0x3c);
	*(uint16_t *)((char *)audio_filter + 0x3c) = (uint16_t)(flags & 0xff7f);
	if ((sdfilter_global_zone_mask & 8) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## -- %s (%p)\n", "_SD_Filter_SetEqTimePara",
			  audio_filter);
	}
	return ret;
}

const void *_SD_EQ_login(void *plogInput)
{
    (void)plogInput;
    _ff9ca706c7(1, AK_EQ_logInfo.bytes);
    return AK_EQ_logInfo.bytes;
}

static union AK_EQ_logInfo_u AK_EQ_logInfo = { { (const void *)_SD_EQ_Open, (const void *)_SD_EQ_Control, (const void *)_SD_EQ_Close, (const void *)_SD_EQ_SetPara, 0, (const void *)0x84, "EQ", "soft", 0 } };

/* hidden in the stock object */
__asm__(".hidden _SD_EQ_SetOsmpBitwidth");
__asm__(".hidden _SD_EQ_SetIsmpBitwidth");
__asm__(".hidden _SD_EQ_GetEdit");
__asm__(".hidden _SD_EQ_SetTmpbuf1");
