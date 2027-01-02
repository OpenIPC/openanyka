// SPDX-License-Identifier: MIT
/* libakaudiofilter/howling_suppression.c: reconstructed from the machine code of Anyka's AK3918AV130
 * libakaudiofilter, which is published without its source.
 */
#include <stdint.h>
#include <string.h>

static void updateNotchFreqs(void *state, int notch_idx, int freq_bin);
void howlingSuppressionDeInit(void *state);
void *howlingSuppressionInit(int fft_size, int sample_rate, short hold_frames);
void howlingSuppressionProcess(void *state, void *detection, void *out);
void howlingSuppressionSetParams(void *state, short hold_frames);
void howlingSuppressionSetNotifyHandle(void *state, void *notify, void *notify_param);

extern uintptr_t **g_sdlib_cb_V2_2;
extern uint32_t sdfilter_global_zone_mask;
extern void iirnotch(int freq, int bin, int sample_rate, void *coeff_a,
		     void *coeff_b);
extern void howlingSuppressionDeInit(void *state);
extern void *howlingDetectionGetDecisionFeature(void *state);
extern void *howlingDetectionGetPowerBuf(void *state);
extern void *howlingDetectionGetFreqDataBuf(void *state);
extern void *howlingDetectionGetWinBuf(void *state, short *len);
extern void iirFilterProcess(void *filter, short *out, int len, short *in);
static void updateNotchFreqs(void *state, int notch_idx, int freq_bin);

static void updateNotchFreqs(void *state, int notch_idx, int freq_bin)
{
	void (*printf_cb)(const char *, ...);
	short *notch_bins;
	short *hold_count;
	int *freq_table;
	int old_bin;

	notch_bins = *(short **)((char *)state + 8);
	old_bin = notch_bins[notch_idx];
	if (old_bin == freq_bin) {
		hold_count = *(short **)((char *)state + 0xc);
		hold_count[notch_idx] = 0;
		return;
	}
	if ((sdfilter_global_zone_mask & 0x8100) == 0x8100) {
		freq_table = *(int **)((char *)state + 0x18);
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## howling rise on %dHz\n", freq_table[freq_bin] >> 2);
		if ((sdfilter_global_zone_mask & 0x8100) == 0x8100) {
			notch_bins = *(short **)((char *)state + 8);
			freq_table = *(int **)((char *)state + 0x18);
			printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
			printf_cb("## howling fall on %dHz\n",
				  freq_table[notch_bins[notch_idx]] >> 2);
		}
		notch_bins = *(short **)((char *)state + 8);
	}
	freq_table = *(int **)((char *)state + 0x18);
	hold_count = *(short **)((char *)state + 0xc);
	notch_bins[notch_idx] = (short)freq_bin;
	hold_count[notch_idx] = 0;
	iirnotch(freq_table[freq_bin], freq_bin, *(int *)state,
		 (char *)*(void **)((char *)state + 0x10) + notch_idx * 12,
		 (char *)*(void **)((char *)state + 0x14) + notch_idx * 12);
}

void howlingSuppressionDeInit(void *state)
{
	void (*free_cb)(void *);
	void *buf;

	if (state == 0)
		return;
	buf = *(void **)((char *)state + 8);
	if (buf != 0) {
		free_cb = (void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[1];
		free_cb(buf);
	}
	buf = *(void **)((char *)state + 0xc);
	if (buf != 0) {
		free_cb = (void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[1];
		free_cb(buf);
	}
	buf = *(void **)((char *)state + 0x1c);
	if (buf != 0) {
		free_cb = (void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[1];
		free_cb(buf);
	}
	buf = *(void **)((char *)state + 0x10);
	if (buf != 0) {
		free_cb = (void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[1];
		free_cb(buf);
	}
	buf = *(void **)((char *)state + 0x14);
	if (buf != 0) {
		free_cb = (void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[1];
		free_cb(buf);
	}
	buf = *(void **)((char *)state + 0x18);
	if (buf != 0) {
		free_cb = (void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[1];
		free_cb(buf);
	}
	free_cb = (void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[1];
	free_cb(state);
}

void *howlingSuppressionInit(int fft_size, int sample_rate, short hold_frames)
{
	void *(*malloc_cb)(unsigned int);
	char *state;
	void *buf;
	int nbin;
	int nbytes;
	int i;
	int *freq_table;

	malloc_cb = (void *(*)(unsigned int))((uintptr_t *)g_sdlib_cb_V2_2)[0];
	state = malloc_cb(0x28);
	if (state == 0)
		return 0;
	memset(state, 0, 0x28);
	*(int *)state = sample_rate;
	*(short *)(state + 6) = hold_frames;
	*(short *)(state + 4) = 0;

	nbin = (fft_size / 2) + 1;
	malloc_cb = (void *(*)(unsigned int))((uintptr_t *)g_sdlib_cb_V2_2)[0];
	buf = malloc_cb(0x14);
	if (buf == 0) {
		*(void **)(state + 8) = 0;
		goto fail;
	}
	memset(buf, 0, 0x14);
	*(void **)(state + 8) = buf;

	malloc_cb = (void *(*)(unsigned int))((uintptr_t *)g_sdlib_cb_V2_2)[0];
	buf = malloc_cb(0x14);
	if (buf == 0) {
		*(void **)(state + 0xc) = 0;
		goto fail;
	}
	memset(buf, 0, 0x14);
	*(void **)(state + 0xc) = buf;

	nbytes = fft_size & ~1;
	malloc_cb = (void *(*)(unsigned int))((uintptr_t *)g_sdlib_cb_V2_2)[0];
	buf = malloc_cb((unsigned int)nbytes);
	if (buf == 0) {
		*(void **)(state + 0x1c) = 0;
		goto fail;
	}
	memset(buf, 0, (unsigned int)nbytes);
	*(void **)(state + 0x1c) = buf;

	malloc_cb = (void *(*)(unsigned int))((uintptr_t *)g_sdlib_cb_V2_2)[0];
	buf = malloc_cb(0x78);
	if (buf == 0) {
		*(void **)(state + 0x10) = 0;
		goto fail;
	}
	memset(buf, 0, 0x78);
	*(void **)(state + 0x10) = buf;

	malloc_cb = (void *(*)(unsigned int))((uintptr_t *)g_sdlib_cb_V2_2)[0];
	buf = malloc_cb(0x78);
	if (buf == 0) {
		*(void **)(state + 0x14) = 0;
		goto fail;
	}
	memset(buf, 0, 0x78);
	*(void **)(state + 0x14) = buf;

	nbytes = nbin << 2;
	malloc_cb = (void *(*)(unsigned int))((uintptr_t *)g_sdlib_cb_V2_2)[0];
	freq_table = malloc_cb((unsigned int)nbytes);
	if (freq_table == 0) {
		*(void **)(state + 0x18) = 0;
		goto fail;
	}
	memset(freq_table, 0, (unsigned int)nbytes);
	*(int **)(state + 0x18) = freq_table;
	if (nbin <= 0)
		return state;
	i = 0;
	do {
		freq_table[i] = (*(int *)state * i * 4) / fft_size;
		i = (short)(i + 1);
	} while (i < nbin);
	return state;

fail:
	howlingSuppressionDeInit(state);
	return 0;
}

/*
 * Remaining uncertainty: unused notch slots store bin 0, so the ±2 match
 * window also accepts detected bins 0..2 against an empty slot. Stock does
 * that compare with no extra empty-slot check.
 */
void howlingSuppressionProcess(void *state, void *detection, void *out)
{
	void (*printf_cb)(const char *, ...);
	void (*notify)(int event, void *info, void *param, int filter_id);
	short *feature;
	short *howl_bins;
	short *notch_bins;
	short *hold_count;
	short *win;
	short *freq_data;
	short *hist;
	int *power;
	int *freq_table;
	short nhowl;
	short i;
	short j;
	short detected;
	short existing;
	short best_idx;
	short best_hold;
	short hold;
	short win_len;
	short half;
	short nstage_enable;
	int slot;
	int sum;
	struct {
		uint32_t howlingFreq;
		unsigned char trigger;
		unsigned char nHowlingFreq;
	} info;
	struct {
		short nstage;
		short pad;
		short *enable;
		void *coeff_b;
		void *coeff_a;
	} filter;

	feature = howlingDetectionGetDecisionFeature(detection);
	nhowl = *(short *)feature;
	if (nhowl > 0) {
		howl_bins = *(short **)((char *)feature + 4);
		for (i = 0; i < nhowl; i = (short)(i + 1)) {
			detected = howl_bins[i];
			notch_bins = *(short **)((char *)state + 8);
			for (j = 0; j < 10; j++) {
				existing = notch_bins[j];
				if ((int)existing - 2 <= (int)detected &&
				    (int)detected <= (int)existing + 2) {
					power = howlingDetectionGetPowerBuf(detection);
					notch_bins = *(short **)((char *)state + 8);
					if (power[detected] >
					    power[notch_bins[j]])
						updateNotchFreqs(state, j, detected);
					else {
						hold_count = *(short **)((char *)state + 0xc);
						hold_count[j] = 0;
					}
					goto next_howl;
				}
			}

			notch_bins = *(short **)((char *)state + 8);
			for (slot = 0; slot < 10; slot++) {
				if (notch_bins[slot] == 0) {
					hold_count = *(short **)((char *)state + 0xc);
					freq_table = *(int **)((char *)state + 0x18);
					notch_bins[slot] = detected;
					hold_count[slot] = 0;
					iirnotch(freq_table[detected], detected,
						 *(int *)state,
						 (char *)*(void **)((char *)state + 0x10) +
							 slot * 12,
						 (char *)*(void **)((char *)state + 0x14) +
							 slot * 12);
					*(uint16_t *)((char *)state + 4) =
						(uint16_t)(*(uint16_t *)((char *)state + 4) + 1);
					if ((sdfilter_global_zone_mask & 0x8100) == 0x8100) {
						freq_table = *(int **)((char *)state + 0x18);
						printf_cb = (void (*)(const char *, ...))
							((uintptr_t *)g_sdlib_cb_V2_2)[2];
						printf_cb("## howling rise on %dHz\n",
							  freq_table[howl_bins[i]] >> 2);
					}
					notify = *(void (**)(int, void *, void *, int))
						((char *)state + 0x20);
					if (notify != 0) {
						freq_table = *(int **)((char *)state + 0x18);
						*(uint32_t *)&info = 0;
						*((uint32_t *)&info + 1) = 0;
						info.howlingFreq =
							(uint32_t)(freq_table[howl_bins[i]] >> 2);
						info.trigger = 1;
						info.nHowlingFreq =
							*(unsigned char *)((char *)state + 4);
						notify(0x30130000, &info,
						       *(void **)((char *)state + 0x24), 0);
					}
					goto next_howl;
				}
			}

			power = howlingDetectionGetPowerBuf(detection);
			hold_count = *(short **)((char *)state + 0xc);
			best_idx = 0;
			best_hold = 0;
			for (j = 0; j < 10; j = (short)(j + 1)) {
				hold = hold_count[j];
				if (hold > best_hold) {
					best_hold = hold;
					best_idx = j;
				} else if (hold == best_hold) {
					notch_bins = *(short **)((char *)state + 8);
					if (power[notch_bins[j]] <
					    power[notch_bins[best_idx]])
						best_idx = j;
				}
			}
			if (best_hold > 5) {
				notch_bins = *(short **)((char *)state + 8);
				if (power[howl_bins[i]] >
				    power[notch_bins[best_idx]])
					updateNotchFreqs(state, best_idx, howl_bins[i]);
			}
next_howl:
			;
		}
	}

	freq_data = howlingDetectionGetFreqDataBuf(detection);
	win = howlingDetectionGetWinBuf(detection, &win_len);
	nstage_enable = *(short *)((char *)state + 4);
	if (nstage_enable > 0) {
		filter.nstage = 10;
		filter.enable = *(short **)((char *)state + 8);
		filter.coeff_b = *(void **)((char *)state + 0x10);
		filter.coeff_a = *(void **)((char *)state + 0x14);
		iirFilterProcess(&filter, win, win_len, freq_data);
	}

	half = (short)(win_len >> 1);
	if (half > 0) {
		hist = *(short **)((char *)state + 0x1c);
		for (j = 0; j < half; j++) {
			sum = (int)hist[j] + (int)win[j];
			if ((sum >> 15) != (sum >> 31))
				sum = (sum >> 31) ^ 0x7fff;
			*((short *)out + j) = (short)sum;
			hist[j] = win[half + j];
		}
	}

	notch_bins = *(short **)((char *)state + 8);
	for (j = 0; j < 10; j++) {
		if (notch_bins[j] == 0)
			continue;
		hold_count = *(short **)((char *)state + 0xc);
		hold = (short)((uint16_t)hold_count[j] + 1);
		hold_count[j] = hold;
		if (*(short *)((char *)state + 6) >= hold)
			continue;
		if ((sdfilter_global_zone_mask & 0x8100) == 0x8100) {
			freq_table = *(int **)((char *)state + 0x18);
			printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
			printf_cb("## howling fall on %dHz\n",
				  freq_table[notch_bins[j]] >> 2);
			notch_bins = *(short **)((char *)state + 8);
		}
		notify = *(void (**)(int, void *, void *, int))((char *)state + 0x20);
		if (notify != 0) {
			freq_table = *(int **)((char *)state + 0x18);
			*(uint32_t *)&info = 0;
			*((uint32_t *)&info + 1) = 0;
			info.howlingFreq = (uint32_t)(freq_table[notch_bins[j]] >> 2);
			info.trigger = 0;
			info.nHowlingFreq =
				(unsigned char)(*(uint16_t *)((char *)state + 4) - 1);
			notify(0x30130000, &info, *(void **)((char *)state + 0x24), 0);
			notch_bins = *(short **)((char *)state + 8);
		}
		hold_count = *(short **)((char *)state + 0xc);
		notch_bins[j] = 0;
		hold_count[j] = 0;
		*(uint16_t *)((char *)state + 4) =
			(uint16_t)(*(uint16_t *)((char *)state + 4) - 1);
	}
}

void howlingSuppressionSetParams(void *state, short hold_frames)
{
    *(short *)((char *)state + 6) = hold_frames;
}

void howlingSuppressionSetNotifyHandle(void *state, void *notify, void *notify_param)
{
    *(void **)((char *)state + 0x20) = notify;
    *(void **)((char *)state + 0x24) = notify_param;
}

/* hidden in the stock object */
__asm__(".hidden howlingSuppressionDeInit");
__asm__(".hidden howlingSuppressionInit");
__asm__(".hidden howlingSuppressionProcess");
__asm__(".hidden howlingSuppressionSetParams");
__asm__(".hidden howlingSuppressionSetNotifyHandle");
