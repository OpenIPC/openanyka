// SPDX-License-Identifier: MIT
/* libakaudiofilter/nr_interface.c: reconstructed from the machine code of Anyka's AK3918AV130
 * libakaudiofilter, which is published without its source.
 */
#include <stdint.h>
#include <string.h>

/* SDK nr_interface.o: data, in the stock object's order */
union AK_NR_logInfo_u { const void *w[9]; char bytes[36]; };

static int _SD_NR_IOCtrl(void *filter, int *io);
static int nr_set_param(void *filter, void *nr_param);
static int _SD_NR_SetParam(void *filter);
static int _SD_NR_Close(void *filter);
static int _SD_NR_Control(void *filter);
static int _SD_NR_Open(void *filter);
const void *_SD_NR_login(void *plogInput);

extern int aec_preprocess_ctl(void *state, int request, void *ptr);
extern uintptr_t **g_sdlib_cb_V2_2;
extern uint32_t sdfilter_global_zone_mask;
extern void sd_filter_set_pcm_padding(void *filter, int padding);
static int nr_set_param(void *filter, void *nr_param);
extern void aec_preprocess_state_destroy(void *state);
extern void *sd_filter_get_input_frame(void *filter);
extern int aec_preprocess_run(void *state, void *pcm);
extern void *aec_preprocess_state_init(int frame_size, int sampling_rate);
extern int sd_filter_init_input_frame_buffer(void *filter, int size);
static int _SD_NR_Close(void *filter);
extern int _ff9ca706c7(int filter_type, void *log_info);

static union AK_NR_logInfo_u AK_NR_logInfo;

static int _SD_NR_IOCtrl(void *filter, int *io)
{
	int request = io[0];
	void *nr;
	void *preprocess;

	if (request > 99)
		return 0;
	nr = *(void **)((char *)filter + 0x40);
	preprocess = *(void **)((char *)nr + 0x14);
	return aec_preprocess_ctl(preprocess, request, (void *)io[1]) == 0;
}

static int nr_set_param(void *filter, void *nr_param)
{
	uint32_t *param = nr_param;
	void *nr = *(void **)((char *)filter + 0x40);
	uint32_t agc_ena;
	uint32_t agc_level;
	uint16_t max_gain;
	int16_t noise_suppress;
	int16_t sensitivity;
	int ctl;
	void (*printf_cb)(const char *, ...);
	int agc_level_pct;
	int min_gain_pct;

	if (param[1] != 0 && param[0] != 0)
		agc_ena = 1;
	else
		agc_ena = 0;
	agc_level = param[2];
	max_gain = *(uint16_t *)((char *)param + 12);
	noise_suppress = *(int16_t *)((char *)param + 16);
	sensitivity = *(int16_t *)((char *)param + 18);
	if (agc_level == 0)
		agc_level = 0x6000;
	if (max_gain == 0)
		max_gain = 4;
	if (noise_suppress == 0)
		noise_suppress = -40;
	if (sensitivity == 0)
		sensitivity = 100;
	param[1] = agc_ena;
	param[2] = agc_level;
	*(uint16_t *)((char *)param + 12) = max_gain;
	*(int16_t *)((char *)param + 16) = noise_suppress;
	*(int16_t *)((char *)param + 18) = sensitivity;

	if ((sdfilter_global_zone_mask & 0x10) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("##\tnrEna         = %d\n", param[0]);
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("##\tagcEna        = %d\n", param[1]);
		agc_level_pct = (int)(param[2] * 100) + 0x7fff;
		if (agc_level_pct < 0)
			agc_level_pct += 0x7fff;
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("##\tagcLevel      = %d%% Fs\n", agc_level_pct >> 15);
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("##\tmaxGain       = %d%%\n",
			  *(uint16_t *)((char *)param + 12) * 100);
		min_gain_pct = (*(uint16_t *)((char *)param + 14) * 100 + 0x3fc) >> 10;
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("##\tminGain       = %d%%\n", min_gain_pct);
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("##\tnoiseSuppress = %d dB\n",
			  *(int16_t *)((char *)param + 16));
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("##\tsensitivity   = %d\n",
			  *(int16_t *)((char *)param + 18));
		agc_ena = param[1];
		agc_level = param[2];
		max_gain = *(uint16_t *)((char *)param + 12);
		noise_suppress = *(int16_t *)((char *)param + 16);
		sensitivity = *(int16_t *)((char *)param + 18);
	}

	*(uint16_t *)((char *)nr + 12) = max_gain;
	*(uint16_t *)((char *)nr + 14) = *(uint16_t *)((char *)param + 14);
	*(uint32_t *)((char *)nr + 4) = agc_ena;
	*(uint32_t *)((char *)nr + 8) = agc_level;
	*(int16_t *)((char *)nr + 16) = noise_suppress;
	*(int16_t *)((char *)nr + 18) = sensitivity;

	ctl = (int)agc_ena;
	aec_preprocess_ctl(*(void **)((char *)nr + 0x14), 2, &ctl);
	ctl = *(int *)((char *)nr + 8);
	aec_preprocess_ctl(*(void **)((char *)nr + 0x14), 6, &ctl);
	ctl = *(uint16_t *)((char *)nr + 12);
	aec_preprocess_ctl(*(void **)((char *)nr + 0x14), 30, &ctl);
	ctl = *(uint16_t *)((char *)nr + 14);
	aec_preprocess_ctl(*(void **)((char *)nr + 0x14), 50, &ctl);
	ctl = *(int16_t *)((char *)nr + 16);
	aec_preprocess_ctl(*(void **)((char *)nr + 0x14), 18, &ctl);
	ctl = *(int16_t *)((char *)nr + 18);
	aec_preprocess_ctl(*(void **)((char *)nr + 0x14), 51, &ctl);

	*(uint32_t *)nr = param[0];
	if (param[0] != 0)
		sd_filter_set_pcm_padding(filter, *(int *)((char *)nr + 0x18));
	else
		sd_filter_set_pcm_padding(filter, 0);
	return 1;
}

/* g_sdlib_cb_V2_2 holds the callback table pointer; stock indexes it directly. */
static int _SD_NR_SetParam(void *filter)
{
	uintptr_t *cb;
	void *nr_param;
	void (*printf_cb)(const char *, ...);

	nr_param = *(void **)((char *)filter + 0x18);
	if ((sdfilter_global_zone_mask & 0x10) != 0) {
		cb = (uintptr_t *)g_sdlib_cb_V2_2;
		printf_cb = (void (*)(const char *, ...))cb[2];
		printf_cb("## set NR\n");
	}
	return nr_set_param(filter, nr_param);
}

static int _SD_NR_Close(void *filter)
{
	void *nr = *(void **)((char *)filter + 0x40);
	void *preprocess;
	void (*free_cb)(void *);

	if (nr == 0)
		return 0;
	preprocess = *(void **)((char *)nr + 0x14);
	if (preprocess != 0)
		aec_preprocess_state_destroy(preprocess);
	free_cb = (void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[1];
	free_cb(nr);
	*(void **)((char *)filter + 0x40) = 0;
	return 1;
}

static int _SD_NR_Control(void *filter)
{
	void *nr;
	void *buf;
	void *out;
	uint32_t out_size;
	uint32_t frame_size;
	uint32_t offset;
	int count;
	void *in;
	void *dest;
	uint32_t n;

	nr = *(void **)((char *)filter + 0x40);
	buf = *(void **)((char *)filter + 0x38);
	if (*(int *)nr == 0) {
		n = *(uint32_t *)((char *)buf + 4);
		if (*(uint32_t *)((char *)buf + 0x14) < n)
			n = *(uint32_t *)((char *)buf + 0x14);
		memcpy(*(void **)((char *)buf + 0x10), *(void **)buf, n);
		*(char **)buf = *(char **)buf + n;
		*(uint32_t *)((char *)buf + 4) -= n;
		return (int)n;
	}

	out_size = *(uint32_t *)((char *)buf + 0x14);
	out = *(void **)((char *)buf + 0x10);
	frame_size = *(uint32_t *)((char *)nr + 0x18);
	offset = 0;
	count = 0;
	for (;;) {
		if (out_size - offset < frame_size) {
			if (count == 0)
				return -5;
			return (int)(count * (int)frame_size);
		}
		dest = (char *)out + offset;
		in = sd_filter_get_input_frame(filter);
		if (in == 0) {
			if (count == 0)
				return 0;
			frame_size = *(uint32_t *)((char *)nr + 0x18);
			return (int)(count * (int)frame_size);
		}
		if (in != dest)
			memcpy(dest, in, *(uint32_t *)((char *)nr + 0x18));
		if (aec_preprocess_run(*(void **)((char *)*(void **)((char *)filter + 0x40) + 0x14),
				       dest) == 0)
			continue;
		frame_size = *(uint32_t *)((char *)nr + 0x18);
		offset += frame_size;
		count++;
	}
}

static int _SD_NR_Open(void *filter)
{
	void *(*malloc_cb)(unsigned int);
	void *nr;
	void *nr_param;
	void *preprocess;
	void (*printf_cb)(const char *, ...);
	int ret;

	if (*(uint16_t *)((char *)filter + 0x14) != 1) {
		if ((sdfilter_global_zone_mask & 1) == 0)
			return 0;
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## ERROR: NR don't support multi-channel\n");
		return 0;
	}
	nr_param = *(void **)((char *)filter + 0x18);
	malloc_cb = (void *(*)(unsigned int))((uintptr_t *)g_sdlib_cb_V2_2)[0];
	nr = malloc_cb(0x1c);
	if (nr != 0) {
		memset(nr, 0, 0x1c);
		*(void **)((char *)filter + 0x40) = nr;
		if ((sdfilter_global_zone_mask & 0x10) != 0) {
			printf_cb = (void (*)(const char *, ...))
				((uintptr_t *)g_sdlib_cb_V2_2)[2];
			printf_cb("## open NR\n");
		}
		preprocess = aec_preprocess_state_init(
			0x80, *(int *)((char *)filter + 0x10));
		*(void **)((char *)nr + 0x14) = preprocess;
		if (preprocess != 0) {
			*(int *)((char *)nr + 0x18) = 0x100;
			nr_set_param(filter, nr_param);
			ret = sd_filter_init_input_frame_buffer(
				filter, *(int *)((char *)nr + 0x18));
			if (ret != 0) {
				*((unsigned char *)filter + 0x3e) =
					(unsigned char)(*((unsigned char *)filter +
							  0x3e) |
							8);
				return ret;
			}
		}
	}
	_SD_NR_Close(filter);
	return 0;
}

const void *_SD_NR_login(void *plogInput)
{
	(void)plogInput;
	_ff9ca706c7(5, AK_NR_logInfo.bytes);
	return AK_NR_logInfo.bytes;
}

static union AK_NR_logInfo_u AK_NR_logInfo = { { (const void *)_SD_NR_Open, (const void *)_SD_NR_Control, (const void *)_SD_NR_Close, (const void *)_SD_NR_SetParam, (const void *)_SD_NR_IOCtrl, (const void *)0x14, "nr", "noise reduction", 0 } };
