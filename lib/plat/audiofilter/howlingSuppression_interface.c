// SPDX-License-Identifier: MIT
/* libakaudiofilter/howlingSuppression_interface.c: reconstructed from the machine code of Anyka's AK3918AV130
 * libakaudiofilter, which is published without its source.
 */
#include <stdint.h>
#include <string.h>

/* SDK howlingSuppression_interface.o: data, in the stock object's order */
union AK_HowlingSuppression2_logInfo_u { const void *w[9]; char bytes[36]; };

static int howlingSuppression2_Reopen(void *filter, void *hs_param);
static int _SD_HowlingSuppression2_Close(void *filter);
static int _SD_HowlingSuppression2_SetParam(void *filter);
static int _SD_HowlingSuppression2_Control(void *filter);
static int _SD_HowlingSuppression2_Open(void *filter);
const void *_SD_HowlingSuppression2_login(void *plogInput);

extern uintptr_t **g_sdlib_cb_V2_2;
extern uint32_t sdfilter_global_zone_mask;
extern void *howlingDetectionInit(int fft_size, void *params, int sample_rate);
extern int howlingDetectionSetParams(void *state, void *params);
extern void *howlingSuppressionInit(int fft_size, int sample_rate, short hold_frames);
extern void howlingSuppressionSetParams(void *state, short hold_frames);
extern void howlingSuppressionSetNotifyHandle(void *state, void *notify,
					     void *notify_param);
extern void howlingDetectionDeInit(void *state);
extern void howlingSuppressionDeInit(void *state);
static int howlingSuppression2_Reopen(void *filter, void *param);
static int _SD_HowlingSuppression2_Close(void *filter);
extern void *sd_filter_get_input_frame(void *filter);
extern void howlingDetection(void *state, void *pcm, int len);
extern void howlingSuppressionProcess(void *state, void *detection, void *out);
static int howlingSuppression2_Reopen(void *filter, void *hs_param);
extern int sd_filter_init_input_frame_buffer(void *filter, int size);
extern int _ff9ca706c7(int filter_type, void *log_info);

static union AK_HowlingSuppression2_logInfo_u AK_HowlingSuppression2_logInfo;

static int howlingSuppression2_Reopen(void *filter, void *hs_param)
{
	unsigned char detect_params[28];
	void *hs;
	void (*printf_cb)(const char *, ...);
	uint16_t hs_ena;
	int16_t papr_thr;
	int16_t pnpr_thr;
	int16_t phpr_thr;
	uint16_t ipmp_thr;
	uint16_t ipmp_can;
	uint16_t duration_ms;
	int16_t ptpr_thr;
	int16_t imsd_thr;
	uint16_t imsd_his;
	int sample_rate;
	short hold_frames;
	void *detection;
	void *suppression;

	hs_ena = *(uint16_t *)hs_param;
	papr_thr = *(int16_t *)((char *)hs_param + 2);
	pnpr_thr = *(int16_t *)((char *)hs_param + 4);
	phpr_thr = *(int16_t *)((char *)hs_param + 6);
	ipmp_thr = *(uint16_t *)((char *)hs_param + 8);
	ipmp_can = *(uint16_t *)((char *)hs_param + 10);
	duration_ms = *(uint16_t *)((char *)hs_param + 12);
	ptpr_thr = *(int16_t *)((char *)hs_param + 14);
	imsd_thr = *(int16_t *)((char *)hs_param + 16);
	imsd_his = *(uint16_t *)((char *)hs_param + 18);
	hs = *(void **)((char *)filter + 0x40);

	if (ipmp_thr == 0)
		ipmp_thr = 4;
	if (ipmp_can == 0)
		ipmp_can = 6;
	if (papr_thr == 0)
		papr_thr = 10;
	if (pnpr_thr == 0)
		pnpr_thr = 10;
	if (phpr_thr == 0)
		phpr_thr = 23;
	if (duration_ms == 0)
		duration_ms = 800;
	if (ptpr_thr == 0)
		ptpr_thr = 8;
	if (imsd_thr == 0)
		imsd_thr = 1;
	if (imsd_his == 0)
		imsd_his = 16;

	*(int16_t *)((char *)hs_param + 4) = pnpr_thr;
	*(uint16_t *)((char *)hs_param + 8) = ipmp_thr;
	*(uint16_t *)((char *)hs_param + 10) = ipmp_can;
	if (ipmp_thr >= ipmp_can) {
		*(uint16_t *)((char *)hs_param + 10) = 6;
		*(uint16_t *)((char *)hs_param + 8) = 4;
		ipmp_thr = 4;
		ipmp_can = 6;
	}
	*(uint16_t *)((char *)hs_param + 18) = imsd_his;
	*(int16_t *)((char *)hs_param + 2) = papr_thr;
	*(int16_t *)((char *)hs_param + 6) = phpr_thr;
	*(uint16_t *)((char *)hs_param + 12) = duration_ms;
	*(int16_t *)((char *)hs_param + 14) = ptpr_thr;
	*(int16_t *)((char *)hs_param + 16) = imsd_thr;

	if ((sdfilter_global_zone_mask & 0x10) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("##\thsEna             = %d\n", hs_ena);
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("##\tpaprThr           = %d\n", papr_thr);
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("##\tpnprThr           = %d\n", pnpr_thr);
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("##\tphprThr           = %d\n", phpr_thr);
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("##\tipmpThr           = %d\n", ipmp_thr);
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("##\tipmpCanNumFrames  = %d\n", ipmp_can);
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("##\tdurationMs        = %d\n", duration_ms);
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("##\tptprThr           = %d\n", ptpr_thr);
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("##\timsdThr           = %d\n", imsd_thr);
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("##\timsdpHisNumFrames = %d\n", imsd_his);
	}

	memset(detect_params, 0, 0x1c);
	*(int32_t *)(detect_params + 0) = (int32_t)papr_thr << 15;
	*(int32_t *)(detect_params + 4) = (int32_t)pnpr_thr << 15;
	*(int32_t *)(detect_params + 8) = (int32_t)phpr_thr << 15;
	*(uint16_t *)(detect_params + 12) = ipmp_thr;
	*(uint16_t *)(detect_params + 14) = ipmp_can;
	*(int32_t *)(detect_params + 16) = (int32_t)ptpr_thr << 15;
	*(uint16_t *)hs = hs_ena;

	if (hs_ena == 0)
		return 1;

	sample_rate = *(int *)((char *)filter + 0x10);
	hold_frames = (short)((int)((((uint64_t)0x10624dd3 *
				      (uint32_t)(sample_rate * duration_ms)) >> 32) << 3) >> 16);

	detection = *(void **)((char *)hs + 4);
	if (detection != 0) {
		howlingSuppressionSetParams(*(void **)((char *)hs + 8), hold_frames);
		return howlingDetectionSetParams(detection, detect_params);
	}
	if (*(void **)((char *)hs + 8) != 0)
		return 1;

	detection = howlingDetectionInit(0x100, detect_params, sample_rate);
	*(void **)((char *)hs + 4) = detection;
	if (detection == 0)
		return 0;
	suppression = howlingSuppressionInit(0x100, sample_rate, hold_frames);
	*(void **)((char *)hs + 8) = suppression;
	if (suppression == 0)
		return 0;
	howlingSuppressionSetNotifyHandle(suppression, *(void **)filter,
					  *(void **)((char *)filter + 4));
	return 1;
}

static int _SD_HowlingSuppression2_Close(void *filter)
{
	void *hs = *(void **)((char *)filter + 0x40);
	void *detection;
	void *suppression;
	void (*free_cb)(void *);

	if (hs != 0) {
		detection = *(void **)((char *)hs + 4);
		if (detection != 0)
			howlingDetectionDeInit(detection);
		suppression = *(void **)((char *)hs + 8);
		if (suppression != 0)
			howlingSuppressionDeInit(suppression);
		free_cb = (void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[1];
		free_cb(hs);
		*(void **)((char *)filter + 0x40) = 0;
	}
	return 1;
}

static int _SD_HowlingSuppression2_SetParam(void *filter)
{
	void *param;
	int ret;
	void (*printf_cb)(const char *, ...);

	param = *(void **)((char *)filter + 0x18);
	if ((sdfilter_global_zone_mask & 0x10) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## set HowlingSuppression2 params\n");
	}
	ret = howlingSuppression2_Reopen(filter, param);
	if (ret == 0)
		_SD_HowlingSuppression2_Close(filter);
	return ret;
}

static int _SD_HowlingSuppression2_Control(void *filter)
{
	void *buf;
	void *hs;
	uint32_t out_size;
	void *out;
	uint32_t frame_size;
	uint32_t offset;
	int count;
	void *in;
	void *dest;
	void *detection;
	void *suppression;

	buf = *(void **)((char *)filter + 0x38);
	hs = *(void **)((char *)filter + 0x40);
	out_size = *(uint32_t *)((char *)buf + 0x14);
	frame_size = *(uint32_t *)((char *)hs + 0xc);
	out = *(void **)((char *)buf + 0x10);
	if (out_size < frame_size)
		return -5;
	offset = 0;
	count = 0;
	for (;;) {
		in = sd_filter_get_input_frame(filter);
		dest = (char *)out + offset;
		if (in == 0) {
			if (count == 0)
				return 0;
			frame_size = *(uint32_t *)((char *)hs + 0xc);
			break;
		}
		if (*(uint16_t *)hs == 0) {
			memcpy(dest, in, *(uint32_t *)((char *)hs + 0xc));
		} else {
			detection = *(void **)((char *)hs + 4);
			if (detection != 0)
				howlingDetection(detection, in,
						 *(int16_t *)((char *)hs + 0xc));
			suppression = *(void **)((char *)hs + 8);
			if (suppression != 0)
				howlingSuppressionProcess(suppression,
							  *(void **)((char *)hs + 4),
							  dest);
		}
		frame_size = *(uint32_t *)((char *)hs + 0xc);
		count++;
		offset += frame_size;
		if (out_size - offset < frame_size)
			break;
	}
	return (int)(frame_size * (uint32_t)count);
}

static int _SD_HowlingSuppression2_Open(void *filter)
{
	void *(*malloc_cb)(unsigned int);
	void (*printf_cb)(const char *, ...);
	void *hs_param;
	void *hs;
	int ret;

	if (*(uint16_t *)((char *)filter + 0x14) != 1) {
		if ((sdfilter_global_zone_mask & 1) != 0) {
			printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
			printf_cb("## ERROR: HowlingSuppression2 don't support multi-channel\n");
		}
		return 0;
	}
	hs_param = *(void **)((char *)filter + 0x18);
	malloc_cb = (void *(*)(unsigned int))((uintptr_t *)g_sdlib_cb_V2_2)[0];
	hs = malloc_cb(0x10);
	if (hs == 0)
		return 0;
	memset(hs, 0, 0x10);
	*(void **)((char *)filter + 0x40) = hs;
	if ((sdfilter_global_zone_mask & 0x10) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## Open HowlingSuppression2\n");
	}
	if (howlingSuppression2_Reopen(filter, hs_param) != 0) {
		*(int *)((char *)hs + 0xc) = 0x100;
		ret = sd_filter_init_input_frame_buffer(filter, 0x100);
		if (ret != 0) {
			*((unsigned char *)filter + 0x3e) =
				(unsigned char)(*((unsigned char *)filter + 0x3e) | 8);
			return ret;
		}
	}
	_SD_HowlingSuppression2_Close(filter);
	return 0;
}

const void *_SD_HowlingSuppression2_login(void *plogInput)
{
	(void)plogInput;
	_ff9ca706c7(30, AK_HowlingSuppression2_logInfo.bytes);
	return AK_HowlingSuppression2_logInfo.bytes;
}

static union AK_HowlingSuppression2_logInfo_u AK_HowlingSuppression2_logInfo = { { (const void *)_SD_HowlingSuppression2_Open, (const void *)_SD_HowlingSuppression2_Control, (const void *)_SD_HowlingSuppression2_Close, (const void *)_SD_HowlingSuppression2_SetParam, 0, (const void *)0x14, "hs2", "howling suppression2", 0 } };
