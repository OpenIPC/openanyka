// SPDX-License-Identifier: MIT
/* libplat_audio_detect/ak_audio_detect.c: reconstructed from the machine code of Anyka's AK3918AV130
 * libplat_audio_detect, which is published without its source.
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
#include <fcntl.h>
#include "ak_dbg.h"

typedef int (*audio_detect_check_t)(const void *);
typedef int (*audio_detect_convert_t)(int, void *, void *);
/* One detection type. The functions address the table by byte offset. */
struct audio_detect_entry {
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
typedef struct {
    unsigned int type;
    int (*open)(void *, void *, void *);
    void (*close)(void);
    void (*process)(void);
    void (*set_attr)(void);
} audio_detect_registration;

static int CheckstLsslAttr(void);
static int VAD_FunAttr2FilterParam(uint32_t arg0, const uint32_t *attr, uint8_t *filter);
static int VAD_FunFilterParam2Attr(uint32_t arg0, const uint32_t *attr, uint32_t *dst);
static int CRY_FunAttr2FilterParam(unsigned int arg1, const uint32_t *attr, void *filter_param);
static int CRY_FunFilterParam2Attr(unsigned int arg1, const uint32_t *filter_param, uint32_t *attr);
static int AICRY_FunAttr2FilterParam(unsigned int arg1, const uint32_t *attr, void *filter_param);
static int AIKWS_FunAttr2FilterParam(uint32_t arg0, const void *attr, uint8_t *filter);
static int AICRY_FunFilterParam2Attr(unsigned int arg1, const void *filter_param, uint32_t *attr);
static int AIKWS_FunFilterParam2Attr(uint32_t arg0, const void *filter, void *attr);
static int LSSL_FunAttr2FilterParam(uint32_t arg0, const uint16_t *attr, uint8_t *filter);
static int LSSL_FunFilterParam2Attr(uint32_t arg0, const uint16_t *attr, uint16_t *dst);
static int EffectMemFree(void *ptr);
static void EffectPrintCb(const char *fmt, ...);
static void *EffectAlloc(unsigned int size);
static int SSL_FunAttr2FilterParam(uint32_t arg0, const uint16_t *attr, uint8_t *filter);
static int SSL_FunFilterParam2Attr(uint32_t arg0, const uint16_t *attr, uint16_t *dst);
static void ListMoveTail(void *list_ptr);
static int CheckstCryAttr(const void *attr);
static int CheckstVadAttr(const void *attr);
static void ListAddTail(void);
static int CheckstAiKwsAttr(const void *attr);
static int CheckstAiCryAttr(const void *attr);
static uint32_t SetCallBackFuns(void);
static int CheckstSslAttr(void);
int CheckEffectParam(int detect_type, void *attr);
const char *AK_MPI_AUDIO_DETECT_GetVersion(void);
char *AK_MPI_AUDIO_DETECT_GetFilterVersion(void);
uint32_t AK_MPI_AUDIO_DETECT_SetLibPrintLevel(uint32_t level);
int AK_MPI_AUDIO_DETECT_LoadConf(unsigned int user_id, int type, const char *file, const char *section);
int AK_MPI_AUDIO_DETECT_SetAttr(unsigned int user_id, int type, void *attr);
int AK_MPI_AUDIO_DETECT_Init(unsigned int user_id, unsigned int sample_rate, unsigned int sample_bits, unsigned int sound_mode, unsigned int type, const void *detect_attr);
int AK_MPI_AUDIO_DETECT_Register(audio_detect_registration *detect);
int AK_MPI_AUDIO_DETECT_DeInit(int user_id);
int AK_MPI_AUDIO_DETECT_Process(unsigned int user_id, void *inbuf, unsigned int inlen, void **detect_result);
int AK_MPI_AUDIO_DETECT_Reset(int user_id);
int AK_MPI_AUDIO_DETECT_GetAttr(int user_id, int type, void *attr);

extern int Effect_GetAttr(void *handle, void *param);
static unsigned char u8FlagCbInit_8947;
static void *pstEffectInfo[10];
static int s32VadTimeOutCnt;
static int s32VadDetectCnt;
extern uintptr_t *_SD_GetPlatformDependentList(void);
static void *EffectAlloc(unsigned int size);
static void EffectPrintCb(const char *fmt, ...);
extern void *ak_cb_mutex_init(int lock_on_init);
extern int ak_cb_mutex_destroy(ak_mutex_t *mutex);
extern unsigned int ak_cb_mutex_lock(ak_mutex_t *mutex);
extern unsigned int ak_cb_mutex_unlock(ak_mutex_t *mutex);
static const audio_detect_check_t FunCheckAttr_8815[];
static const char AudioDetectVersion[];
extern char *_SD_GetAudioFilterVersionInfo(void);
static uint32_t SetCallBackFuns(void);
extern void _SD_Filter_SetDebugZones(uint32_t debugZones);
extern void SD_ParamFactory_SetDebugZones(uint32_t debugZones);
extern ak_rwlock_t tAudioDetectMux;
static void *pstEffectInfo[];
extern void *SD_ParamFactory_Create_ByCfgFile(void *, int, const char *);
extern void SD_ParamFactory_Destroy(void *);
static const audio_detect_convert_t FunAttr2FilterParam_9083[];
extern int CheckEffectParam(int detect_type, void *attr);
extern void Effect_Open(void), Effect_Close(void), Effect_Process(void), Effect_SetAttr(void);
static void ListMoveTail(void *list_ptr);
static void ListAddTail(void);
extern unsigned int __aeabi_uidiv(unsigned int numerator, unsigned int denominator);
extern int Effect_Reset(void *handle);
static const audio_detect_convert_t FunFilterParam2Attr_9103[];

/*
 * SDK ak_audio_detect.o .data, in stock order. The section attribute keeps the
 * objects, which hold pointers, out of .data.rel.
 */
static union {
	struct audio_detect_entry entry[7];
	unsigned char bytes[7 * 32];
} stAudioDetectReg __attribute__((section(".data"))) = {
	.entry = {
		{ .type = 0, .param_size = 0x18, .filter_type = 0x16, .get_attr = Effect_GetAttr },
		{ .type = 1, .param_size = 0x0d, .filter_type = 0x15, .get_attr = Effect_GetAttr },
		{ .type = 2, .param_size = 0x2c, .filter_type = 0x17, .get_attr = Effect_GetAttr },
		{ .type = 3, .param_size = 0x64, .filter_type = 0x19, .get_attr = Effect_GetAttr },
		{ .type = 4, .param_size = 0x38, .filter_type = 0x1a, .get_attr = Effect_GetAttr },
		{ .type = 5, .param_size = 0x20, .filter_type = 0x1f, .get_attr = Effect_GetAttr },
		{ .type = 6, .param_size = 0x20, .filter_type = 0x20, .get_attr = Effect_GetAttr },
	},
};
static union {
	void *fn[5];	/* allocate, free, print, two unused */
	unsigned char bytes[20];
} stCallBackFun __attribute__((section(".data"))) = {
	.fn = { EffectAlloc, EffectMemFree, EffectPrintCb },
};
static unsigned char u8FlagCbInit_8947;
static void *pstEffectInfo[10];
static int s32VadTimeOutCnt;
static int s32VadDetectCnt;
/* SDK ak_audio_detect.o .rodata+0xa0 */
static const char AudioDetectVersion[] = "libplat_AudioDetect V1.2.04";
/* SDK ak_audio_detect.o .rodata, indexed by detection type. Type 6 has no entry. */
static const audio_detect_check_t FunCheckAttr_8815[7] = {
	CheckstVadAttr,
	CheckstCryAttr,
	CheckstAiCryAttr,
	(audio_detect_check_t)CheckstSslAttr,
	(audio_detect_check_t)CheckstLsslAttr,
	CheckstAiKwsAttr,
};
static const audio_detect_convert_t FunAttr2FilterParam_9083[7] = {
	(audio_detect_convert_t)VAD_FunAttr2FilterParam,
	(audio_detect_convert_t)CRY_FunAttr2FilterParam,
	(audio_detect_convert_t)AICRY_FunAttr2FilterParam,
	(audio_detect_convert_t)SSL_FunAttr2FilterParam,
	(audio_detect_convert_t)LSSL_FunAttr2FilterParam,
	(audio_detect_convert_t)AIKWS_FunAttr2FilterParam,
};
static const audio_detect_convert_t FunFilterParam2Attr_9103[7] = {
	(audio_detect_convert_t)VAD_FunFilterParam2Attr,
	(audio_detect_convert_t)CRY_FunFilterParam2Attr,
	(audio_detect_convert_t)AICRY_FunFilterParam2Attr,
	(audio_detect_convert_t)SSL_FunFilterParam2Attr,
	(audio_detect_convert_t)LSSL_FunFilterParam2Attr,
	(audio_detect_convert_t)AIKWS_FunFilterParam2Attr,
};

static int CheckstLsslAttr(void)
{
	return 0;
}

/* Copies four 32-bit words from attr into filter + 0x14..0x23. */
static int VAD_FunAttr2FilterParam(uint32_t arg0, const uint32_t *attr, uint8_t *filter)
{
	(void)arg0;
	*(uint32_t *)(filter + 0x14) = attr[0];
	*(uint32_t *)(filter + 0x18) = attr[1];
	*(uint32_t *)(filter + 0x1c) = attr[2];
	*(uint32_t *)(filter + 0x20) = attr[3];
	return 0;
}

/* Copies four 32-bit words from attr to dst. */
static int VAD_FunFilterParam2Attr(uint32_t arg0, const uint32_t *attr, uint32_t *dst)
{
	(void)arg0;
	dst[0] = attr[0];
	dst[1] = attr[1];
	dst[2] = attr[2];
	dst[3] = attr[3];
	return 0;
}

static int CRY_FunAttr2FilterParam(unsigned int arg1, const uint32_t *attr, void *filter_param)
{
	/* arg1 is not read by the binary. */
	*(uint32_t *)((uint8_t *)filter_param + 0x14) = attr[0];
	*(uint32_t *)((uint8_t *)filter_param + 0x18) = attr[1];
	*(uint32_t *)((uint8_t *)filter_param + 0x1c) = attr[2];
	return 0;
}

static int CRY_FunFilterParam2Attr(unsigned int arg1, const uint32_t *filter_param, uint32_t *attr)
{
	/* arg1 is not read by the binary. */
	attr[0] = filter_param[0];
	attr[1] = filter_param[1];
	attr[2] = filter_param[2];
	return 0;
}

static int AICRY_FunAttr2FilterParam(unsigned int arg1, const uint32_t *attr, void *filter_param)
{
	/* arg1 is not read by the binary. */
	*(uint32_t *)((uint8_t *)filter_param + 0x28) = attr[0];
	*(uint32_t *)((uint8_t *)filter_param + 0x30) = 0;
	*(uint32_t *)((uint8_t *)filter_param + 0x38) = attr[3];
	return 0;
}

/*
 * Mixed-width copy: one word at +0x14, five 16-bit fields at +0x1c..+0x24,
 * one word at +0x28. Source offsets are bytes 0, 4, 6, 8, 10, 12 and 16.
 */
static int AIKWS_FunAttr2FilterParam(uint32_t arg0, const void *attr, uint8_t *filter)
{
	const uint8_t *src = (const uint8_t *)attr;

	(void)arg0;
	*(uint32_t *)(filter + 0x14) = *(const uint32_t *)(src + 0);
	*(uint16_t *)(filter + 0x1c) = *(const uint16_t *)(src + 4);
	*(uint16_t *)(filter + 0x1e) = *(const uint16_t *)(src + 6);
	*(uint16_t *)(filter + 0x20) = *(const uint16_t *)(src + 8);
	*(uint16_t *)(filter + 0x22) = *(const uint16_t *)(src + 10);
	*(uint16_t *)(filter + 0x24) = *(const uint16_t *)(src + 12);
	*(uint32_t *)(filter + 0x28) = *(const uint32_t *)(src + 16);
	return 0;
}

static int AICRY_FunFilterParam2Attr(unsigned int arg1, const void *filter_param, uint32_t *attr)
{
	/* arg1 is not read by the binary. */
	attr[0] = *(const uint32_t *)((const uint8_t *)filter_param + 0x14);
	attr[2] = 0;
	attr[3] = *(const uint32_t *)((const uint8_t *)filter_param + 0x24);
	return 0;
}

/*
 * Inverse of AIKWS_FunAttr2FilterParam: one word to dst + 0, five 16-bit
 * fields to dst + 4..12 and one word to dst + 16.
 */
static int AIKWS_FunFilterParam2Attr(uint32_t arg0, const void *filter, void *attr)
{
	const uint8_t *src = (const uint8_t *)filter;
	uint8_t *dst = (uint8_t *)attr;

	(void)arg0;
	*(uint32_t *)(dst + 0) = *(const uint32_t *)(src + 0);
	*(uint16_t *)(dst + 4) = *(const uint16_t *)(src + 8);
	*(uint16_t *)(dst + 6) = *(const uint16_t *)(src + 10);
	*(uint16_t *)(dst + 8) = *(const uint16_t *)(src + 12);
	*(uint16_t *)(dst + 10) = *(const uint16_t *)(src + 14);
	*(uint16_t *)(dst + 12) = *(const uint16_t *)(src + 16);
	*(uint32_t *)(dst + 16) = *(const uint32_t *)(src + 20);
	return 0;
}

/*
 * Four 16-bit fields from attr to filter + 0x14..0x1b, then one word at
 * +0x1c and one word at +0x20 from attr bytes 8 and 12.
 */
static int LSSL_FunAttr2FilterParam(uint32_t arg0, const uint16_t *attr, uint8_t *filter)
{
	const uint8_t *src = (const uint8_t *)attr;

	(void)arg0;
	*(uint16_t *)(filter + 0x14) = attr[0];
	*(uint16_t *)(filter + 0x16) = attr[1];
	*(uint16_t *)(filter + 0x18) = attr[2];
	*(uint16_t *)(filter + 0x1a) = attr[3];
	*(uint32_t *)(filter + 0x1c) = *(const uint32_t *)(src + 8);
	*(uint32_t *)(filter + 0x20) = *(const uint32_t *)(src + 12);
	return 0;
}

/*
 * Inverse of LSSL_FunAttr2FilterParam: four 16-bit fields to dst[0..3],
 * then one word at dst bytes 8 and 12.
 */
static int LSSL_FunFilterParam2Attr(uint32_t arg0, const uint16_t *attr, uint16_t *dst)
{
	const uint8_t *src = (const uint8_t *)attr;
	uint8_t *out = (uint8_t *)dst;

	(void)arg0;
	dst[0] = attr[0];
	dst[1] = attr[1];
	dst[2] = attr[2];
	dst[3] = attr[3];
	*(uint32_t *)(out + 8) = *(const uint32_t *)(src + 8);
	*(uint32_t *)(out + 12) = *(const uint32_t *)(src + 12);
	return 0;
}

/*
 * Frees a block through the SDK wrapper. The stock code tail-calls
 * ak_mem_free, so its return value reaches the caller; a NULL pointer
 * returns 0 without calling it.
 */
static int EffectMemFree(void *ptr)
{
	if (ptr == NULL)
		return 0;
	return ak_mem_free(ptr);
}

/*
 * Variadic print helper: formats fmt and its arguments into a 1 KiB buffer,
 * then emits it through ak_print at module 0x21, level 4.
 */
static void EffectPrintCb(const char *fmt, ...)
{
	char buf[1024];
	va_list ap;

	memset(buf, 0, 0x400);
	va_start(ap, fmt);
	vsnprintf(buf, 0x400, fmt, ap);
	va_end(ap);
	ak_print(0x21, 4, "%s", buf);
}

static void *EffectAlloc(unsigned int size)
{
	time_t timestamp;

	timestamp = ak_get_os_timestamp();
	/*
	 * Suspected vendor bug: the stock passes MODULE_ID_ATC_ECHO (0x21) here,
	 * not MODULE_ID_AUDIO_DETECT. Kept as in the binary.
	 */
	return ak_mem_alloc_(MODULE_ID_ATC_ECHO, size, "EffectAlloc", timestamp);
}

/*
 * Copies a 16-bit field pair, a word and a 52-byte block from attr to
 * filter: fields at +0x14, +0x16, word at +0x18, block at +0x1c.
 */
static int SSL_FunAttr2FilterParam(uint32_t arg0, const uint16_t *attr, uint8_t *filter)
{
	(void)arg0;
	*(uint16_t *)(filter + 0x14) = attr[0];
	*(uint16_t *)(filter + 0x16) = attr[1];
	*(uint32_t *)(filter + 0x18) = *(const uint32_t *)((const uint8_t *)attr + 4);
	memcpy(filter + 0x1c, (const uint8_t *)attr + 8, 0x34);
	return 0;
}

/*
 * Inverse of SSL_FunAttr2FilterParam: two 16-bit fields and one word to
 * dst[0..7], then a 52-byte block from attr + 8 to dst + 8.
 */
static int SSL_FunFilterParam2Attr(uint32_t arg0, const uint16_t *attr, uint16_t *dst)
{
	uint8_t *out = (uint8_t *)dst;

	(void)arg0;
	dst[0] = attr[0];
	dst[1] = attr[1];
	*(uint32_t *)(out + 4) = *(const uint32_t *)((const uint8_t *)attr + 4);
	memcpy(out + 8, (const uint8_t *)attr + 8, 0x34);
	return 0;
}

/*
 * ListMoveTail: moves the head node of the list at offset 0 to the tail of
 * the list whose head and tail are at offsets 8 and 12. Offset 4 is set to 0
 * when the source list becomes empty. The link is at node + 0x20 and is
 * cleared on the moved node.
 */
static void ListMoveTail(void *list_ptr)
{
	uint8_t *list = list_ptr;
	uint8_t *node = *(uint8_t **)(list + 0);
	uint8_t *next;

	if (*(uint8_t **)(list + 8) == NULL) {
		next = *(uint8_t **)(node + 0x20);
		*(uint8_t **)(list + 8) = node;
		*(uint8_t **)(list + 12) = node;
		*(uint8_t **)(list + 0) = next;
	} else {
		*(uint8_t **)(*(uint8_t **)(list + 12) + 0x20) = node;
		next = *(uint8_t **)(node + 0x20);
		*(uint8_t **)(list + 12) = node;
		*(uint8_t **)(list + 0) = next;
	}
	if (next == NULL)
		*(uint32_t *)(list + 4) = 0;
	*(uint8_t **)(node + 0x20) = NULL;
}

/*
 * CheckstCryAttr: validates the cry attribute block. Threshold at +4 must be
 * at most 0x8000 and the level at +8 at most 4. A bad threshold returns 0x101
 * after printing line 0x301, a bad level returns 0x101 after printing line
 * 0x307. Otherwise returns 0.
 */
static int CheckstCryAttr(const void *attr)
{
	const uint32_t *cry = attr;
	uint32_t thresh = cry[1];
	uint32_t level;

	if (thresh > 0x8000U) {
		ak_print(0x31, 1,
			 "[%s:%d] ERROR: stCryAttr.s32CryThresh = %d, it should in [0,32768]\n",
			 "CheckstCryAttr", 0x301, (int)thresh);
		return 0x101;
	}
	level = cry[2];
	if (level <= 4U)
		return 0;
	ak_print(0x31, 1,
		 "[%s:%d] ERROR: stCryAttr.s32CryLevel = %d, it should in [0,4]\n",
		 "CheckstCryAttr", 0x307, (int)level);
	return 0x101;
}

/*
 * CheckstVadAttr: validates the VAD attribute block. Probe at +4 must be at
 * most 1 (line 0x2e1 on error), threshold at +8 at most 0x8000 (line 0x2e7),
 * and level at +12 at most 4 (line 0x2ed). Returns 0x101 on an error, else 0.
 */
static int CheckstVadAttr(const void *attr)
{
	const uint32_t *vad = attr;
	uint32_t probe = vad[1];
	uint32_t thresh;
	uint32_t level;

	if (probe > 1U) {
		ak_print(0x31, 1,
			 "[%s:%d] ERROR: stVadAttr.u32Probe = %d\n",
			 "CheckstVadAttr", 0x2e1, (int)probe);
		return 0x101;
	}
	thresh = vad[2];
	if (thresh > 0x8000U) {
		ak_print(0x31, 1,
			 "[%s:%d] ERROR: stVadAttr.s32VadThresh = %d, it should in [0,32768]\n",
			 "CheckstVadAttr", 0x2e7, (int)thresh);
		return 0x101;
	}
	level = vad[3];
	if (level <= 4U)
		return 0;
	ak_print(0x31, 1,
		 "[%s:%d] ERROR: stVadAttr.s32VadLevel = %d, it should in [0,4]\n",
		 "CheckstVadAttr", 0x2ed, (int)level);
	return 0x101;
}

static void ListAddTail(void)
{
	ak_print(MODULE_ID_AUDIO_DETECT, LOG_LEVEL_ERROR,
		 "[%s:%d] ERROR: pstEffectUser->pstDetResult is NULL!\n",
		 "ListAddTail", 232);
}

/*
 * CheckstAiKwsAttr: checks the model name pointer at attr + 0x10 against
 * the 0x80-byte limit. A NULL name returns 0x100. A name with strlen + 1
 * above 0x80 prints an error and returns 0x101. Otherwise returns 0.
 */
static int CheckstAiKwsAttr(const void *attr)
{
	const char *name = *(const char *const *)((const unsigned char *)attr + 0x10);

	if (name == NULL) {
		ak_print(0x31, 1,
			 "[%s:%d] ERROR: stAIKwsAttr->ps8ModelName is NULL pointer\n",
			 "CheckstAiKwsAttr", 0x35c);
		return 0x100;
	}
	if ((unsigned int)strlen(name) + 1U < 0x81U)
		return 0;
	/*
	 * Suspected vendor bug: the stock binary passes name + 1 to strlen for
	 * the printed value, not strlen(name) + 1 as the format text says.
	 * Kept as in the binary.
	 */
	ak_print(0x31, 1,
		 "[%s:%d] strlen(stAIKwsAttr->ps8ModelName) + 1 = %d, max len = %d\n",
		 "CheckstAiKwsAttr", 0x364, (int)strlen(name + 1), 0x80);
	return 0x101;
}

/*
 * CheckstAiCryAttr: checks the model name pointer at offset 0 of the
 * attribute block against the 0x80-byte limit. A NULL name returns 0x100.
 * A name with strlen + 1 above 0x80 prints an error and returns 0x101.
 * Otherwise returns 0.
 */
static int CheckstAiCryAttr(const void *attr)
{
	const char *name = *(const char *const *)attr;

	if (name == NULL) {
		ak_print(0x31, 1,
			 "[%s:%d] ERROR: pstAiCryAttr->ps8ModelName is NULL pointer\n",
			 "CheckstAiCryAttr", 0x31c);
		return 0x100;
	}
	if ((unsigned int)strlen(name) + 1U < 0x81U)
		return 0;
	/*
	 * Suspected vendor bug: the stock binary passes name + 1 to strlen for
	 * the printed value, not strlen(name) + 1 as the format text says.
	 * Kept as in the binary.
	 */
	ak_print(0x31, 1,
		 "[%s:%d] strlen(pstAiCryAttr->ps8ModelName)+1 = %d, max len = %d\n",
		 "CheckstAiCryAttr", 0x324, (int)strlen(name + 1), 0x80);
	return 0x101;
}

static uint32_t SetCallBackFuns(void)
{
    uintptr_t *cb;
    if (u8FlagCbInit_8947) {
        ak_print(49, 5, "[%s:%d] Info: sd_cb already init\n", __func__, 0x5e6);
        return 0;
    }
    cb = _SD_GetPlatformDependentList();
    if (!cb) {
        ak_print(49, 1, "[%s:%d] ERROR: sd_cb is null\n", __func__, 0x5e2);
        return 0x100;
    }
    ak_print(49, 3, "[%s:%d] Notice: sd_cb->printf = 0x%x\n", __func__, 0x5d4, (unsigned int)cb[2]);
    cb[0] = (uintptr_t)EffectAlloc;
    cb[1] = (uintptr_t)ak_mem_free;
    cb[2] = (uintptr_t)EffectPrintCb;
    cb[4] = (uintptr_t)ak_cb_mutex_init;
    cb[5] = (uintptr_t)ak_cb_mutex_destroy;
    cb[6] = (uintptr_t)ak_cb_mutex_lock;
    cb[7] = (uintptr_t)ak_cb_mutex_unlock;
    u8FlagCbInit_8947 = 1;
    return 0;
}

static int CheckstSslAttr(void)
{
	return 0;
}

int CheckEffectParam(int detect_type, void *attr)
{
    int ret;
    ak_print(49, 3, "[%s:%d] Notice: entry\n", "CheckEffectParam", 0x532);
    if (!attr) {
        ak_print(49, 1, "[%s:%d] ERROR: pstDetectAttr is NULL!\n", "CheckEffectParam", 0x534);
        ret = 0x100;
    } else {
        ret = FunCheckAttr_8815[detect_type](attr);
        if (ret) {
            ak_print(49, 1, "[%s:%d] ERROR: CheckEffectAttr, enDetectType = %d, s32Ret = %d\n", "CheckEffectParam", 0x538, detect_type, ret);
            ret = 0x100;
        }
    }
    ak_print(49, 3, "[%s:%d] Notice: exit, s32Ret = %d\n", "CheckEffectParam", 0x53e, ret);
    return ret;
}

const char *AK_MPI_AUDIO_DETECT_GetVersion(void)
{
	return AudioDetectVersion;
}

char *AK_MPI_AUDIO_DETECT_GetFilterVersion(void)
{
	/* Tail call in the binary: the callee's return value passes through. */
	return _SD_GetAudioFilterVersionInfo();
}

/*
 * Registers the callbacks first, then passes the same debug value to the
 * filter and parameter factory. Returns the SetCallBackFuns result.
 */
uint32_t AK_MPI_AUDIO_DETECT_SetLibPrintLevel(uint32_t level)
{
	uint32_t ret = SetCallBackFuns();

	_SD_Filter_SetDebugZones(level);
	SD_ParamFactory_SetDebugZones(level);
	return ret;
}

int AK_MPI_AUDIO_DETECT_LoadConf(unsigned int user_id, int type, const char *file, const char *section)
{
    int ret, size, read_len, actual;
    unsigned char *info;
    void *buf, *factory;
    FILE *stream;
    int (*set_attr)(void *, int, void *);
    (void)&u8FlagCbInit_8947;
    ak_print(49, 3, "[%s:%d] Notice: entry\n", __func__, 0x9a6);
    if (!file) {
        ak_print(49, 1, "[%s:%d] ERROR: pchFile is NULL!\n", __func__, 0x9a8);
        ret = 0x100; goto out;
    }
    if (!section) {
        ak_print(49, 1, "[%s:%d] ERROR: pchSection is NULL!\n", __func__, 0x9a9);
        ret = 0x100; goto out;
    }
    if (user_id > 9) {
        ak_print(49, 1, "[%s:%d] s32DetectUserId:%d is not in [0,%d]\n", __func__, 0x9af, user_id, 9);
        ret = 0x101; goto out;
    }
    ak_thread_rwlock_wrlock(&tAudioDetectMux);
    info = pstEffectInfo[user_id];
    if (!info) {
        ak_print(49, 1, "[%s:%d] s32DetectUserId:%d is not in used\n", __func__, 0x9b7, user_id);
        ret = 0x101; goto unlock;
    }
    actual = *(int *)info;
    if (actual != type) {
        ak_print(49, 1, "[%s:%d] ERROR: s32DetectUserId->enDetectType:%d, not equ enDetectType:%d\n", __func__, 0x9bf, actual, type);
        ret = 0x101; goto unlock;
    }
    stream = fopen(file, "rt");
    if (!stream) {
        ak_print(49, 1, "[%s:%d] ERROR: fopen %s failed\n", "ReadConfFile", 0x3d6, file);
        ret = 0x10d; goto read_error;
    }
    if (fcntl(fileno(stream), F_SETFD, 1) < 0) {
        ak_print(49, 1, "[%s:%d] ERROR: file: %s fcntl failed\n", "ReadConfFile", 0x3bb, file);
        ret = 0x10e; goto close_error;
    }
    fseek(stream, 0, SEEK_END);
    size = ftell(stream);
    fseek(stream, 0, SEEK_SET);
    if (size <= 0) {
        ak_print(49, 1, "[%s:%d] ERROR: file size is wrong!\n", "ReadConfFile", 0x3c3);
        ret = 0x101; goto close_error;
    }
    buf = ak_mem_alloc_(49, size, "ReadConfFile", ak_get_os_timestamp());
    if (!buf) {
        ak_print(49, 1, "[%s:%d] ERROR: Malloc failed\n", "ReadConfFile", 0x3d1);
        ret = 0x102; goto close_error;
    }
    read_len = fread(buf, 1, size, stream);
    if (read_len != size)
        ak_print(49, 2, "[%s:%d] FileLen: %d, ReadLen: %d\n", "ReadConfFile", 0x3cc, size, read_len);
    fclose(stream);
    if (read_len <= 0) {
        ak_print(49, 1, "[%s:%d] ERROR: file size error\n", "Init_pParamFactory", 0x3fb);
        ret = 0x101; goto free_error;
    }
    factory = SD_ParamFactory_Create_ByCfgFile(buf, read_len, section);
    if (!factory) {
        ak_print(49, 1, "[%s:%d] ERROR: SD_ParamFactory_Create_ByCfgFile\n", "Init_pParamFactory", 0x407);
        ret = 0x31000001; goto free_error;
    }
    ak_print(49, 3, "[%s:%d] Notice: SD_ParamFactory_Create_ByCfgFile OK\n", "Init_pParamFactory", 0x40b);
    ak_mem_free(buf);
    set_attr = *(int (**)(void *, int, void *))(stAudioDetectReg.bytes + actual * 32 + 24);
    if (!set_attr) {
        ak_print(49, 1, "[%s:%d] ERROR: stAudioDetectReg[enDetectType].EffectSetAttr is NULL\n", __func__, 0x9cb);
        ret = 0x100;
    } else if (set_attr(*(void **)(info + 4), 0, factory) != 1) {
        ak_print(49, 1, "[%s:%d] ERROR: detect LoadConf\n", __func__, 0x9d1);
        ret = 0x31000001;
    } else ret = 0;
    SD_ParamFactory_Destroy(factory);
    goto unlock;
close_error:
    fclose(stream);
read_error:
    ak_print(49, 1, "[%s:%d] ERROR: ReadConfFile\n", "Init_pParamFactory", 0x400);
    goto factory_error;
free_error:
    ak_mem_free(buf);
factory_error:
    ak_print(49, 1, "[%s:%d] ERROR: Init_pParamFactory failed, s32Ret=%d\n", __func__, 0x9c6, ret);
unlock:
    ak_thread_rwlock_unlock(&tAudioDetectMux);
out:
    ak_print(49, 3, "[%s:%d] Notice: exit, s32Ret = %d\n", __func__, 0x9df, ret);
    return ret;
}

int AK_MPI_AUDIO_DETECT_SetAttr(unsigned int user_id, int type, void *attr)
{
    uint32_t filter[56];
    unsigned char *info;
    int ret, result;
    int (*set_attr)(void *, void *, void *);
    (void)&u8FlagCbInit_8947;
    memset(filter, 0, sizeof(filter));
    ak_print(49, 3, "[%s:%d] Notice: entry\n", __func__, 0x9f9);
    if (!attr) {
        ak_print(49, 1, "[%s:%d] ERROR: pstDetectAttr is NULL!\n", __func__, 0x9fc);
        ret = 0x100; goto out;
    }
    if (user_id > 9) {
        ak_print(49, 1, "[%s:%d] s32DetectUserId:%d is not in [0,%d]\n", __func__, 0xa02, user_id, 9);
        ret = 0x101; goto out;
    }
    ret = CheckEffectParam(type, attr);
    if (ret) {
        ak_print(49, 1, "[%s:%d] ERROR: CheckEffectParam failed, s32Ret=%d\n", __func__, 0xa09, ret);
        goto out;
    }
    ak_thread_rwlock_wrlock(&tAudioDetectMux);
    info = pstEffectInfo[user_id];
    if (!info) {
        ak_print(49, 1, "[%s:%d] s32DetectUserId:%d is not in used\n", __func__, 0xa0e, user_id);
        ret = 0x101;
    } else if (*(int *)info != type) {
        ak_print(49, 1, "[%s:%d] ERROR: s32DetectUserId->enDetectType = %d, not equ enDetectType = %d\n", __func__, 0xa17, *(int *)info, type);
        ret = 0x101;
    } else if ((result = FunAttr2FilterParam_9083[type](type, attr, filter)) != 0) {
        ak_print(49, 1, "[%s:%d] ERROR: Attr2FilterParam failed, s32Ret=%d\n", __func__, 0xa1e, result);
        ret = 0x101;
    } else {
        set_attr = *(int (**)(void *, void *, void *))(stAudioDetectReg.bytes + type * 32 + 24);
        if (!set_attr) {
            ak_print(49, 1, "[%s:%d] ERROR: stAudioDetectReg[enDetectType].EffectSetAttr is NULL\n", __func__, 0xa23);
            ret = 0x100;
        } else if (set_attr(*(void **)(info + 4), attr, 0) != 1) {
            /* Stock passes attr, not the converted filter buffer. */
            ak_print(49, 1, "[%s:%d] ERROR: EffectSetAttr\n", __func__, 0xa29);
            ret = 0x31000001;
        }
    }
    ak_thread_rwlock_unlock(&tAudioDetectMux);
out:
    ak_print(49, 3, "[%s:%d] Notice: exit, s32Ret = %d\n", __func__, 0xa32, ret);
    return ret;
}

int AK_MPI_AUDIO_DETECT_Init(unsigned int user_id, unsigned int sample_rate,
                            unsigned int sample_bits, unsigned int sound_mode,
                            unsigned int type, const void *detect_attr)
{
    uint32_t *info, *param;
    const uint32_t *attr = detect_attr;
    const uint16_t *attr16 = detect_attr;
    unsigned char *entry;
    uint32_t open_param[6];
    void *(*effect_open)(void *, void *, void *);
    void *handle;
    unsigned int param_size, error_line;
    const char *param_func;
    int ret;

    (void)&u8FlagCbInit_8947; /* Section anchor for pstEffectInfo. */
    ak_dbg_json(49, 1, 0, "AudioEffect_version", AudioDetectVersion);
    ak_dbg_json(49, 1, 0, "filter_version", _SD_GetAudioFilterVersionInfo());

    ret = 0x101;
    if (!attr) {
        ak_print(49, 1, "[%s:%d] ERROR: pstDetectAttr is NULL!\n", "CheckParamInEffectInit", 0x559);
        ret = 0x100;
    } else if (type > 6) {
        ak_print(49, 1, "[%s:%d] ERROR: enDetectType = %d is not in [0,%d]\n", "CheckParamInEffectInit", 0x55f, type, 6);
    } else if (user_id > 9) {
        ak_print(49, 1, "[%s:%d] s32DetectUserId:%d is not in [0,%d]\n", "CheckParamInEffectInit", 0x567, user_id, 9);
    } else if (sample_rate != 8000 && sample_rate != 9600 &&
               sample_rate != 12000 && sample_rate != 11025 &&
               sample_rate != 16000 && sample_rate != 22050 &&
               sample_rate != 24000 && sample_rate != 32000 &&
               sample_rate != 48000 && sample_rate != 44100 &&
               sample_rate != 96000) {
        ak_print(49, 1, "[%s:%d] ERROR: enSampleRate = %d\n", "CheckParamInEffectInit", 0x56f, sample_rate);
    } else if (sample_bits != 16) {
        ak_print(49, 1, "[%s:%d] ERROR: enSampleBits = %d\n", "CheckParamInEffectInit", 0x576, sample_bits);
    } else if (type > 5 || sound_mode != 1) {
        ak_print(49, 1, "[%s:%d] ERROR: not support enSoundMode:%d Combination enDetectType :%d\n", "CheckParamInEffectInit", 0x57e, sound_mode, type);
    } else {
        ret = 0;
    }
    ak_print(49, 3, "[%s:%d] Notice: exit, s32Ret = %d\n", "CheckParamInEffectInit", 0x584, ret);
    if (ret) {
        ak_print(49, 1, "[%s:%d] ERROR: CheckParamInEffectInit failed, s32Ret=%d\n", __func__, 0xaa7, ret);
        goto out;
    }

    ak_print(49, 3, "[%s:%d] Notice: entry\n", __func__, 0xaa9);
    ak_thread_rwlock_wrlock(&tAudioDetectMux);
    ak_print(49, 3, "[%s:%d] Notice: lock\n", __func__, 0xaac);
    if (pstEffectInfo[user_id]) {
        /* The stock diagnostic reuses the zero return code in its stack
         * argument slot in place of the user ID. */
        ak_print(49, 1, "[%s:%d] ERROR: UserId = %d already exist\n", __func__, 0xaae, 0);
        goto unlock;
    }
    ret = SetCallBackFuns();
    if (ret) {
        ak_print(49, 1, "[%s:%d] ERROR: SetCallBackFuns failed, s32Ret=%d\n", __func__, 0xab3, ret);
        goto unlock;
    }
    info = ak_mem_alloc_(49, 100, __func__, ak_get_os_timestamp());
    if (!info) {
        ak_print(49, 1, "[%s:%d] ERROR: malloc pstEffectUser failed\n", __func__, 0xab8);
        ret = 0x102;
        goto unlock;
    }
    memset(info, 0, 100);
    info[0] = type;
    info[0x14] = sample_rate;
    info[0x15] = sample_bits;
    info[0x16] = sound_mode;
    info[0x18] = sound_mode;

    ak_print(49, 3, "[%s:%d] Notice: entry\n", "InitParamAndOpenLib_SetAttr", 0x4f6);
    entry = stAudioDetectReg.bytes + type * 32;
    open_param[0] = 40 | ((uint32_t)*(uint16_t *)(entry + 4) << 16);
    open_param[1] = *(uint32_t *)(entry + 8);
    open_param[2] = sample_rate;
    open_param[3] = sample_bits;
    open_param[4] = info[0x18] && type - 3 <= 1 ? info[0x18] : info[0x16];
    open_param[5] = (uintptr_t)stCallBackFun.bytes;
    if (!*(void **)(entry + 12)) {
        ak_print(49, 1, "[%s:%d] ERROR: EffectOpen is NULL\n", "InitParamAndOpenLib_SetAttr", 0x4fd);
        ret = 0x100;
        goto open_error;
    }

    switch (type) {
    case 0:
        param_size = 16; param_func = "SetVadInitParam"; error_line = 0x45d;
        break;
    case 1:
        param_size = 12; param_func = "SetCryInitParam"; error_line = 0x470;
        break;
    case 2:
        param_size = 40; param_func = "SetAICryInitParam"; error_line = 0x482;
        break;
    case 3:
        param_size = 60; param_func = "SetSslInitParam"; error_line = 0x493;
        break;
    case 4:
        param_size = 16; param_func = "SetLsslInitParam"; error_line = 0x4a8;
        break;
    default:
        param_size = 28; param_func = "SetAIKwsInitParam"; error_line = 0x4bd;
        break;
    }
    param = ak_mem_alloc_(49, param_size, param_func, ak_get_os_timestamp());
    if (!param) {
        ak_print(49, 1, "[%s:%d] ERROR: Malloc pstDetectAttr failed\n", param_func, error_line);
    } else {
        memset(param, 0, param_size);
        switch (type) {
        case 0:
            param[0] = attr[0];
            param[1] = attr[1];
            param[2] = attr[2];
            param[3] = attr[3];
            break;
        case 1:
            param[0] = attr[0];
            param[1] = attr[1];
            param[2] = attr[2];
            break;
        case 2:
            param[5] = attr[0];
            param[9] = attr[3];
            param[7] = 0;
            break;
        case 3:
            ((uint16_t *)param)[0] = attr16[0];
            ((uint16_t *)param)[1] = attr16[1];
            param[1] = attr[1];
            memcpy(param + 2, attr + 2, 52);
            break;
        case 4:
            ((uint16_t *)param)[0] = attr16[0];
            ((uint16_t *)param)[1] = attr16[1];
            ((uint16_t *)param)[2] = attr16[2];
            ((uint16_t *)param)[3] = attr16[3];
            param[2] = attr[2];
            param[3] = attr[3];
            break;
        default:
            param[0] = attr[0];
            ((uint16_t *)param)[4] = attr16[2];
            ((uint16_t *)param)[5] = attr16[3];
            ((uint16_t *)param)[6] = attr16[4];
            ((uint16_t *)param)[7] = attr16[5];
            ((uint16_t *)param)[8] = attr16[6];
            param[5] = attr[4];
            break;
        }
    }

    /* Stock still opens the filter if attribute allocation failed. */
    effect_open = *(void *(**)(void *, void *, void *))(entry + 12);
    handle = effect_open(open_param, param, NULL);
    if (!handle) {
        ak_print(49, 1, "[%s:%d] ERROR: Create Filter Lib\n", "InitParamAndOpenLib_SetAttr", 0x516);
        if (param)
            ak_mem_free(param);
        ret = 0x31000001;
        goto open_error;
    }
    info[1] = (uintptr_t)handle;
    if (param)
        ak_mem_free(param);
    ak_print(49, 3, "[%s:%d] Notice: exit, s32Ret = %d\n", "InitParamAndOpenLib_SetAttr", 0x522, 0);
    info[0x17] = (uintptr_t)ak_mem_alloc_(49, 20, "InitDetList", ak_get_os_timestamp());
    if (!info[0x17]) {
        ak_print(49, 1, "[%s:%d] ERROR: malloc pstDetResult failed\n", "InitDetList", 0x938);
        ret = 0x102;
        ak_print(49, 1, "[%s:%d] ERROR: InitDetList failed, s32Ret=%d\n", __func__, 0xace, ret);
        /* The stock error path leaks the opened handle. */
        ak_mem_free(info);
        goto unlock;
    }
    memset((void *)(uintptr_t)info[0x17], 0, 20);
    pstEffectInfo[user_id] = info;
    goto unlock;
open_error:
    ak_print(49, 3, "[%s:%d] Notice: exit, s32Ret = %d\n", "InitParamAndOpenLib_SetAttr", 0x522, ret);
    ak_print(49, 1, "[%s:%d] ERROR: InitParamAndOpenLib_SetAttr failed, s32Ret=%d\n", __func__, 0xaca, ret);
    ak_mem_free(info);
unlock:
    ak_thread_rwlock_unlock(&tAudioDetectMux);
    ak_print(49, 3, "[%s:%d] Notice: unlock\n", __func__, 0xae1);
out:
    ak_print(49, 3, "[%s:%d] Notice: exit, s32Ret = %d\n", __func__, 0xae4, ret);
    return ret;
}

int AK_MPI_AUDIO_DETECT_Register(audio_detect_registration *detect)
{
    int ret = 0;
    unsigned char *entry;
    const char *version_name = 0;
    int version;
    ak_print(49, 3, "[%s:%d] Notice: entry\n", __func__, 0xaf5);
    if (!detect) {
        ak_print(49, 1, "[%s:%d] ERROR: pstAudioDetect is NULL\n", __func__, 0xaf8);
        ret = 0x100;
    } else if (detect->type > 6) {
        ak_print(49, 1, "[%s:%d] enDetectType:%d is not in [0,%d]\n", __func__, 0xb01, detect->type, 6);
        ret = 0x101;
    } else if (!detect->open) {
        ak_print(49, 1, "[%s:%d] ERROR: pstAudioDetect->EffectOpen is NULL!\n", __func__, 0xb06);
        ret = 0x100;
    } else if (!detect->close) {
        ak_print(49, 1, "[%s:%d] ERROR: pstAudioDetect->EffectClose is NULL!\n", __func__, 0xb07);
        ret = 0x100;
    } else if (!detect->process) {
        ak_print(49, 1, "[%s:%d] ERROR: pstAudioDetect->EffectProcess is NULL!\n", __func__, 0xb08);
        ret = 0x100;
    } else {
        ak_thread_rwlock_wrlock(&tAudioDetectMux);
        entry = stAudioDetectReg.bytes + detect->type * 32;
        *(unsigned int *)entry = detect->type;
        *(void (**)(void))(entry + 12) = detect->open ? (void (*)(void))detect->open : Effect_Open;
        *(void (**)(void))(entry + 16) = detect->close ? detect->close : Effect_Close;
        *(void (**)(void))(entry + 20) = detect->process ? detect->process : Effect_Process;
        *(void (**)(void))(entry + 24) = detect->set_attr ? detect->set_attr : Effect_SetAttr;
        ak_thread_rwlock_unlock(&tAudioDetectMux);
        ak_dbg_json(49, 1, 0, "AudioEffect_version", AudioDetectVersion);
        ak_dbg_json(49, 1, 0, "filter_version", _SD_GetAudioFilterVersionInfo());
        switch (detect->type) {
        case 0: version_name = "SoundLevelDetect_version"; break;
        case 1: version_name = "CryDetect_version"; break;
        case 2: version_name = "AiCryDetect_version"; break;
        case 3: version_name = "SoundSourcelocalization_version"; break;
        case 4: version_name = "LineArraySsl_version"; break;
        }
        if (version_name) {
            version = detect->open(0, 0, 0);
            ak_dbg_json(49, 1, 0, version_name, version);
        }
    }
    ak_print(49, 3, "[%s:%d] NOTICE: exit, s32Ret = %d\n", __func__, 0xb26, ret);
    return ret;
}

int AK_MPI_AUDIO_DETECT_DeInit(int user_id)
{
    int ret, result;
    unsigned char *info, *lists, *node, *next, *second;
    void *handle;
    int (*close_effect)(void *);
    (void)&u8FlagCbInit_8947;
    if ((unsigned)user_id > 9) {
        ak_print(49, 1, "[%s:%d] s32DetectUserId:%d is not in [0,%d]\n", __func__, 0xb3c, user_id, 9);
        ret = 0x101;
        goto out;
    }
    ak_print(49, 3, "[%s:%d] Notice: entry\n", __func__, 0xb40);
    ak_thread_rwlock_wrlock(&tAudioDetectMux);
    ak_print(49, 3, "[%s:%d] Notice: lock\n", __func__, 0xb42);
    info = pstEffectInfo[user_id];
    if (!info) {
        ak_print(49, 1, "[%s:%d] s32DetectUserId: %d is not in used\n", __func__, 0xb45, user_id);
        ret = 0x101;
        goto unlock;
    }
    handle = *(void **)(info + 4);
    if (!handle) {
        ak_print(49, 1, "[%s:%d] DetecttHandle is NULL pointer, s32DetectUserId = %d\n", __func__, 0xb4f, user_id);
        ret = 0x101;
    } else {
        close_effect = *(int (**)(void *))(stAudioDetectReg.bytes + *(int *)info * 32 + 16);
        if (!close_effect) {
            ak_print(49, 1, "[%s:%d] stAudioDetectReg[enDetectType].EffectClose is NULL pointer, s32DetectUserId = %d\n", __func__, 0xb60, user_id);
            ret = 0x101;
        } else {
            result = close_effect(handle);
            if (result == 1) {
                *(void **)(info + 4) = 0;
                ret = 0;
            } else {
                ak_print(49, 1, "[%s:%d] ERROR: close filter handle: 0x%x, s32Ret = %d\n", __func__, 0xb5a, (unsigned int)(uintptr_t)handle, result);
                ret = 0x117;
            }
        }
    }
    lists = *(unsigned char **)(info + 0x5c);
    if (lists) {
        node = *(unsigned char **)lists;
        second = *(unsigned char **)(lists + 8);
        while (node) {
            next = *(unsigned char **)(node + 0x20);
            ak_mem_free(node);
            node = next;
        }
        node = second;
        while (node) {
            next = *(unsigned char **)(node + 0x20);
            ak_mem_free(node);
            node = next;
        }
        lists = *(unsigned char **)(info + 0x5c);
        if (lists) {
            ak_mem_free(lists);
            *(void **)(info + 0x5c) = 0;
        }
    }
    if (*(void **)(info + 0x48)) {
        ak_mem_free(*(void **)(info + 0x48));
        *(void **)(info + 0x48) = 0;
    }
    ak_mem_free(info);
    pstEffectInfo[user_id] = 0;
unlock:
    ak_thread_rwlock_unlock(&tAudioDetectMux);
    ak_print(49, 3, "[%s:%d] Notice: unlock\n", __func__, 0xb70);
out:
    ak_print(49, 3, "[%s:%d] Notice: exit, s32Ret = %d\n", __func__, 0xb72, ret);
    return ret;
}

int AK_MPI_AUDIO_DETECT_Process(unsigned int user_id, void *inbuf,
                               unsigned int inlen, void **detect_result)
{
    uint32_t *info, *node, **list;
    unsigned char *result;
    unsigned int type, result_size, remaining, consumed, bytes_per_sec, elapsed;
    uint32_t frame[4];
    struct ak_timeval start = {0}, end = {0};
    int ret, changed;
    const char *note_func;
    unsigned int error_line, direction_size;
    void *directions;

    (void)&u8FlagCbInit_8947; /* Section anchor for pstEffectInfo and counters. */
    if (user_id > 9) {
        ak_print(49, 1, "[%s:%d] s32DetectUserId:%d is not in [0,%d]\n", "CheckProcessParam", 0x595, user_id, 9);
        goto invalid;
    }
    if (!inbuf) {
        ak_print(49, 1, "[%s:%d] inbuf is NULL\n", "CheckProcessParam", 0x599);
        goto invalid;
    }
    if (!inlen) {
        ak_print(49, 1, "[%s:%d] inlen is <= 0\n", "CheckProcessParam", 0x59e);
        goto invalid;
    }
    if (inlen > 8192) {
        ak_print(49, 1, "[%s:%d] inlen too big: %d, MaxLen=%d\n", "CheckProcessParam", 0x5a4, inlen, 8192);
        goto invalid;
    }

    ak_thread_rwlock_rdlock(&tAudioDetectMux);
    info = pstEffectInfo[user_id];
    if (!info) {
        ak_print(49, 1, "[%s:%d] s32DetectUserId:%d is not in used\n", __func__, 0xb93, user_id);
        ret = 0x101;
        goto unlock;
    }
    if (*detect_result) {
        list = (uint32_t **)(uintptr_t)info[0x17];
        if (*detect_result != list[0] && *detect_result != list[2])
            ak_print(49, 1, "[%s:%d] pstDetectResult is not NULL\n", __func__, 0xb9b);
    }
    type = info[0];
    switch (type) {
    case 0:
        result_size = 8; break;
    case 1:
        result_size = 1; break;
    case 2: case 5:
        result_size = 4; break;
    case 3: case 4:
        result_size = 40; break;
    default:
        result_size = inlen; break;
    }
    if (!info[0x12]) {
        info[0x12] = (uintptr_t)ak_mem_alloc_(49, result_size, "InitResultMemery", ak_get_os_timestamp());
        if (!info[0x12]) {
            ak_print(49, 1, "[%s:%d] ERROR: malloc pstDetResult failed\n", "InitResultMemery", 0x954);
            ret = 0x102;
            ak_print(49, 1, "[%s:%d] ERROR: InitResultMemery failed, s32Ret=%d\n", __func__, 0xba0, ret);
            goto unlock;
        }
        info[0x13] = result_size;
        type = info[0];
    }
    if (!*(void **)(stAudioDetectReg.bytes + type * 32 + 20)) {
        ak_print(49, 1, "[%s:%d] ERROR: EffectProcess is NULL\n", "Process", 0x6b1);
        ret = 0x100;
        goto output;
    }

    frame[0] = (uintptr_t)inbuf;
    frame[1] = inlen;
    frame[2] = info[0x12];
    frame[3] = info[0x13];
    void *handle = (void *)(uintptr_t)info[1];
    ak_get_ostime(&start);
    list = (uint32_t **)(uintptr_t)info[0x17];
    if (list[2]) {
        /* Stock attaches the returned list to the first node, even when
         * multiple nodes are already in the first list. */
        if (!list[0])
            list[0] = list[2];
        else
            list[0][8] = (uintptr_t)list[2];
        list[1] = list[3];
        list[2] = NULL;
        list[3] = NULL;
    }

    remaining = frame[1];
    while (frame[1]) {
        int (*effect_process)(void *, void *) =
            *(int (**)(void *, void *))(stAudioDetectReg.bytes + type * 32 + 20);
        changed = effect_process(handle, frame);
        if (changed < 0) {
            /* The error argument is always zero in stock. */
            ak_print(49, 1, "[%s:%d] ERROR: EffectProcess, ret = %d\n", "Process", 0x6cc, 0);
            ret = 0x31000001;
            goto output;
        }
        if (!changed)
            goto timing;
        ak_print(49, 6, "[%s:%d] s32ChangeFlag = %d\n", "Process", 0x6d3, 1);
        consumed = remaining >= frame[1] ? remaining - frame[1] : 0;
        result = (unsigned char *)(uintptr_t)info[0x12];
        bytes_per_sec = (info[0x15] >> 3) * info[0x16] * info[0x14];
        switch (type) {
        case 0:
            if (!result[1])
                goto timing;
            note_func = "VAD_AddNote";
            error_line = 0x17a;
            break;
        case 1:
            if (!result[0])
                goto timing;
            note_func = "CRY_AddNote";
            error_line = 0x19f;
            break;
        case 2:
            note_func = "AICRY_AddNote";
            error_line = 0x1c5;
            list = (uint32_t **)(uintptr_t)info[0x17];
            node = list[0];
            if (!result[1] && !node)
                goto timing;
            break;
        case 3:
            direction_size = (info[4] - 1) * 12;
            node = ak_mem_alloc_(49, 40, "SSL_AddNote", ak_get_os_timestamp());
            if (!node) {
                ak_print(49, 1, "[%s:%d] ERROR: malloc ssl result note error\n", "SSL_AddNote", 0x220);
                goto timing;
            }
            elapsed = __aeabi_uidiv(consumed * 1000, bytes_per_sec ? bytes_per_sec : 16000);
            node[2] = elapsed;
            node[3] = 0;
            directions = ak_mem_alloc_(49, direction_size, "SSL_AddNote", ak_get_os_timestamp());
            if (!directions) {
                ak_mem_free(node);
                ak_print(49, 1, "[%s:%d] ERROR: malloc ssl pastSndSrcDir error\n", "SSL_AddNote", 0x21c);
                goto timing;
            }
            node[2] = elapsed;
            node[3] = 0;
            node[4] = *(uint32_t *)result;
            memcpy(directions, result + 4, direction_size);
            node[5] = (uintptr_t)directions;
            goto append;
        case 5:
            if (!*(uint16_t *)result)
                goto timing;
            note_func = "AIKWS_AddNote";
            error_line = 0x1ec;
            break;
        default:
            goto timing;
        }

        elapsed = __aeabi_uidiv(consumed * 1000, bytes_per_sec ? bytes_per_sec : 16000);

        if (type != 2) {
            list = (uint32_t **)(uintptr_t)info[0x17];
            node = list[0];
        }
        if (!node) {
            node = ak_mem_alloc_(49, 40, note_func, ak_get_os_timestamp());
            if (!node) {
                ak_print(49, 1, "[%s:%d] ERROR: malloc ai AICry result note error\n", note_func, error_line);
                goto timing;
            }
            node[2] = elapsed;
            node[3] = 0;
            if (type == 0) {
                node[4] = *(uint32_t *)(result + 4);
            } else if (type == 2 || type == 5) {
                ((uint16_t *)node)[8] = *(uint16_t *)(result + 2);
                if (type == 2)
                    ((uint8_t *)node)[18] = result[1];
            }
append:
            /* Vendor bug, kept: with a node in the first list and none in the
             * second, list[3] is NULL and the write below faults. */
            list = (uint32_t **)(uintptr_t)info[0x17];
            if (!list) {
                ListAddTail();
            } else {
                if (!list[0])
                    list[2] = node;
                else
                    list[3][8] = (uintptr_t)node;
                list[3] = node;
                node[8] = 0;
            }
        } else {
            node[2] = elapsed;
            node[3] = 0;
            if (type == 0) {
                list = (uint32_t **)(uintptr_t)info[0x17];
                list[0][4] = *(uint32_t *)(result + 4);
            } else if (type == 2 || type == 5) {
                list = (uint32_t **)(uintptr_t)info[0x17];
                ((uint16_t *)list[0])[8] = *(uint16_t *)(result + 2);
                if (type == 2) {
                    list = (uint32_t **)(uintptr_t)info[0x17];
                    ((uint8_t *)list[0])[18] = result[1];
                }
            }
            ListMoveTail((void *)(uintptr_t)info[0x17]);
        }

timing:
        remaining = frame[1];
        ak_get_ostime(&end);
        if (ak_diff_ms_time(&end, &start) >= 500) {
            ++s32VadTimeOutCnt;
            ak_print(49, 2, "[%s:%d] VAD Detect timeout CNT: %d\n", "Process", 0x6fa, s32VadTimeOutCnt);
        }
        if (s32VadTimeOutCnt > 4) {
            ak_print(49, 1, "[%s:%d] VAD Detect timeout\n", "Process", 0x6fe);
            s32VadTimeOutCnt = 0;
            s32VadDetectCnt = 0;
            break;
        }
        if (++s32VadDetectCnt >= 1000) {
            s32VadTimeOutCnt = 0;
            s32VadDetectCnt = 0;
        }
    }
    ret = 0;
output:
    list = (uint32_t **)(uintptr_t)info[0x17];
    *detect_result = list[2];
unlock:
    ak_thread_rwlock_unlock(&tAudioDetectMux);
    return ret;
invalid:
    ak_print(49, 1, "[%s:%d] ERROR: CheckProcessParam failed, s32Ret=%d\n", __func__, 0xb8e, 0x101);
    return 0x101;
}

int AK_MPI_AUDIO_DETECT_Reset(int user_id)
{
    int ret;
    int *info;
    (void)&u8FlagCbInit_8947; /* section anchor */
    if ((unsigned)user_id > 9) {
        ak_print(49, 1, "[%s:%d] s32DetectUserId:%d is not in [0,%d]\n", __func__, 0xbbc, user_id, 9);
        return 0x101;
    }
    ak_thread_rwlock_wrlock(&tAudioDetectMux);
    info = pstEffectInfo[user_id];
    if (!info) {
        ak_print(49, 1, "[%s:%d] s32DetectUserId:%d is not in used\n", __func__, 0xbc2, user_id);
        ret = 0x101;
    } else if (info[0] != 4) {
        ak_print(49, 1, "[%s:%d] ERROR: Reset only support Tpye %d, not support Type %d\n", __func__, 0xbca, 4, info[0]);
        ret = 0x101;
    } else {
        int result = Effect_Reset((void *)(uintptr_t)info[1]);
        if (result == 1) ret = 0;
        else {
            ak_print(49, 1, "[%s:%d] ERROR: Effect_Reset, s32Ret = %d\n", __func__, 0xbd1, result);
            ret = 0x31000001;
        }
    }
    ak_thread_rwlock_unlock(&tAudioDetectMux);
    return ret;
}

int AK_MPI_AUDIO_DETECT_GetAttr(int user_id, int type, void *attr)
{
    int ret, actual, size;
    int *info;
    void *param;
    int (*get_attr)(void *, void *);
    (void)&u8FlagCbInit_8947;
    ak_print(49, 3, "[%s:%d] Notice: entry\n", __func__, 0xbef);
    if (!attr) {
        ak_print(49, 1, "[%s:%d] ERROR: pstDetectAttr is NULL!\n", __func__, 0xbf2);
        ret = 0x100;
        goto out;
    }
    if ((unsigned)user_id > 9) {
        ak_print(49, 1, "[%s:%d] s32DetectUserId:%d is not in [0,%d]\n", __func__, 0xbf8, user_id, 9);
        ret = 0x101;
        goto out;
    }
    ak_thread_rwlock_rdlock(&tAudioDetectMux);
    info = pstEffectInfo[user_id];
    if (!info) {
        ak_print(49, 1, "[%s:%d] s32DetectUserId:%d is not in used\n", __func__, 0xc06, user_id);
        ret = 0x101;
        goto unlock;
    }
    actual = info[0];
    if (actual != type) {
        ak_print(49, 1, "[%s:%d] ERROR: s32DetectUserId->enDetectType = %d, not equ enDetectType = %d\n", __func__, 0xc0f, actual, type);
        ret = 0x101;
        goto unlock;
    }
    switch (actual) {
    case 0: case 4: size = 16; break;
    case 1: size = 12; break;
    case 2: size = 40; break;
    case 3: size = 60; break;
    default:
        ak_print(49, 1, "[%s:%d] ERROR: enDetectType error, %d\n", "MallocFilterParam", 0x7fd, actual);
        size = 0;
        break;
    }
    param = size ? ak_mem_alloc_(49, size, "MallocFilterParam", ak_get_os_timestamp()) : 0;
    if (!param) {
        ak_print(49, 1, "[%s:%d] ERROR: pstEffectParam is NULL\n", __func__, 0xc17);
        ret = 0x101;
        goto unlock;
    }
    get_attr = *(int (**)(void *, void *))(stAudioDetectReg.bytes + actual * 32 + 28);
    if (!get_attr) {
        ak_print(49, 1, "[%s:%d] ERROR: stAudioDetectReg[enDetectType].EffectGetAttr is NULL\n", __func__, 0xc1e);
        ret = 0x100; /* The reference leaks param on this path. */
        goto unlock;
    }
    if (get_attr((void *)(uintptr_t)info[1], param) != 1)
        ak_print(49, 1, "[%s:%d] ERROR: EffectGetAttr failed\n", __func__, 0xc24);
    ret = FunFilterParam2Attr_9103[actual](actual, param, attr);
    ak_mem_free(param);
unlock:
    ak_thread_rwlock_unlock(&tAudioDetectMux);
out:
    ak_print(49, 3, "[%s:%d] Notice: exit, s32Ret = %d\n", __func__, 0xc2f, ret);
    return ret;
}

