// SPDX-License-Identifier: MIT
/* libakaudiofilter/pcm_buffer.c: reconstructed from the machine code of Anyka's AK3918AV130
 * libakaudiofilter, which is published without its source.
 */
#include <stdint.h>
#include <string.h>

/* SDK pcm_buffer.o: data, in the stock object's order */
union PCM_Buf_logInfo_u { const void *w[9]; char bytes[36]; };

static int pcmbuf_apply_new_param(void *filter, void *param);
int _SD_PcmBuf_SetParam(void *filter);
int _SD_PcmBuf_Open(void *filter);
int _SD_PcmBuf_Close(void *audio_filter);
static int _SD_PcmBuf_IO(void *audio_filter, int *ctrl);
static int pcmbuf_sample_level(int16_t sample);
int _SD_PcmBuf_Control(void *filter);
const void *_SD_PcmBuf_login(void *plogInput);

extern uintptr_t **g_sdlib_cb_V2_2;
extern uint32_t sdfilter_global_zone_mask;
extern int __aeabi_idiv(int numerator, int denominator);
extern const char STR_MALLOC_FAIL_V2_2[];
static int pcmbuf_apply_new_param(void *filter, void *param);
extern int sdbuf_init__1_2(int *buf, int size, void **cb);
extern int sdbuf_get_dataLen__1_2(int *buf);
extern void sdbuf_destroy__1_2(int *buf, void **cb);
extern int sdbuf_get_freeLen__1_2(int *buf);
extern int sdbuf_fill__1_2(int *buf, void *src, int len, int flag);
extern int sdbuf_read__1_2(int *buf, void *dst, int len, int flag);
extern void *sdbuf_get_continuous_read_ptr__1_2(int *buf, int *len);
extern int sdbuf_update_rp__1_2(int *buf, int len);
extern unsigned int __aeabi_uidiv(unsigned int numerator, unsigned int denominator);
extern int _ff9ca706c7(int filter_type, void *log_info);

static union PCM_Buf_logInfo_u PCM_Buf_logInfo;

static int pcmbuf_apply_new_param(void *filter, void *param)
{
	uint32_t *priv = *(uint32_t **)((char *)filter + 0x40);
	uint32_t *new_param = param;
	void (*printf_cb)(const char *, ...);

	if (new_param[2] != priv[5] && (sdfilter_global_zone_mask & 2) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## warn: can't change PcmBuf size online\n");
	}
	priv[0] = new_param[0];
	priv[1] = new_param[1];
	priv[2] = (uint32_t)__aeabi_idiv(*(uint16_t *)((char *)new_param + 12),
					 (int)priv[3]);
	priv[4] = new_param[4];
	priv[5] = new_param[2];
	if ((sdfilter_global_zone_mask & 0x10) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## PcmBuf %p apply params:\n", filter);
		if ((sdfilter_global_zone_mask & 0x10) != 0) {
			printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
			printf_cb("## in sr: %d, out sr: %d, size: %d, bound: %d\n",
				  priv[0], priv[1], priv[5], priv[4]);
		}
	}
	return 1;
}

int _SD_PcmBuf_SetParam(void *filter)
{
	char *pcm = filter;
	uint32_t *priv = *(uint32_t **)(pcm + 0x40);
	uint32_t *param = *(uint32_t **)(pcm + 0x18);
	uint32_t sample_rate = *(uint32_t *)(pcm + 0x10);
	uint32_t value;
	uint16_t frame;

	value = param[0];
	if (value == 0)
		value = sample_rate;
	param[0] = value;
	value = param[1];
	if (value == 0)
		value = sample_rate;
	param[1] = value;
	value = param[2];
	if (value == 0)
		value = priv[5];
	param[2] = value;
	frame = *(uint16_t *)((char *)param + 12);
	if (frame == 0)
		frame = (uint16_t)((uint16_t)priv[2] * (uint16_t)priv[3]);
	*(uint16_t *)((char *)param + 12) = frame;
	return 1;
}

int _SD_PcmBuf_Open(void *filter)
{
	char *pcm = filter;
	void *(*malloc_cb)(unsigned int);
	void (*printf_cb)(const char *, ...);
	uint32_t *param;
	uint32_t *priv;
	uint16_t frame;
	uint32_t size;

	if (*(uint16_t *)(pcm + 0x16) != 16 ||
	    *(int32_t *)(pcm + 0x10) == 0 ||
	    *(uint16_t *)(pcm + 0x14) == 0) {
		if ((sdfilter_global_zone_mask & 1) == 0)
			return 0;
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## PcmBuf invalid para: bps(%d), sr(%d), ch(%d)\n",
			  *(uint16_t *)(pcm + 0x16),
			  *(int32_t *)(pcm + 0x10),
			  *(uint16_t *)(pcm + 0x14));
		return 0;
	}

	param = *(uint32_t **)(pcm + 0x18);
	malloc_cb = (void *(*)(unsigned int))((uintptr_t *)g_sdlib_cb_V2_2)[0];
	priv = malloc_cb(0x34);
	if (priv == 0) {
		if ((sdfilter_global_zone_mask & 1) == 0)
			return 0;
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_MALLOC_FAIL_V2_2, "PcmBuf");
		return 0;
	}

	memset(priv, 0, 0x34);
	priv[3] = (uint32_t)*(uint16_t *)(pcm + 0x14) << 1;
	*(void **)(pcm + 0x40) = priv;

	if (param[0] == 0)
		param[0] = *(uint32_t *)(pcm + 0x10);
	if (param[1] == 0)
		param[1] = *(uint32_t *)(pcm + 0x10);
	size = param[2];
	if (size == 0)
		size = 0x800;
	param[2] = size;
	frame = *(uint16_t *)((char *)param + 12);
	if (frame == 0)
		frame = (uint16_t)((priv[3] & 0x7ff) << 5);
	*(uint16_t *)((char *)param + 12) = frame;
	priv[5] = size;
	pcmbuf_apply_new_param(filter, param);
	sdbuf_init__1_2((int *)((char *)priv + 0x18),
			(int)(priv[5] + priv[3]),
			(void **)g_sdlib_cb_V2_2);
	*(unsigned char *)(pcm + 0x3e) =
		(unsigned char)(*(unsigned char *)(pcm + 0x3e) | 0xf);
	if ((sdfilter_global_zone_mask & 0x20) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## PcmBuf open OK\n");
	}
	return 1;
}

int _SD_PcmBuf_Close(void *audio_filter)
{
	char *inner = *(char **)((char *)audio_filter + 0x40);
	int pending;
	void (*printf_cb)(const char *, ...);
	void (*free_cb)(void *);

	if (inner != 0) {
		pending = sdbuf_get_dataLen__1_2((int *)(inner + 0x18));
		if ((pending != 0 || *(int *)(inner + 0x30) != 0) &&
		    (sdfilter_global_zone_mask & 0x80) != 0) {
			printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
			printf_cb("## PcmBuf %p close while %d B pending, %d points to compensate\n",
				  audio_filter, pending, *(int *)(inner + 0x30));
		}
		sdbuf_destroy__1_2((int *)(inner + 0x18), (void **)g_sdlib_cb_V2_2);
		free_cb = (void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[1];
		free_cb(inner);
		*(void **)((char *)audio_filter + 0x40) = 0;
	}
	return 1;
}

static int _SD_PcmBuf_IO(void *audio_filter, int *ctrl)
{
	int *inner = *(int **)((char *)audio_filter + 0x40);
	int cmd = ctrl[0];

	if (cmd == 0x11000001) {
		int free_len = sdbuf_get_freeLen__1_2((int *)((char *)inner + 0x18));
		int frame = inner[3];

		ctrl[1] = frame * __aeabi_idiv(free_len, frame);
		return 1;
	}
	if (cmd == 0x7f000001) {
		ctrl[1] = sdbuf_get_dataLen__1_2((int *)((char *)inner + 0x18));
		return 1;
	}
	return 0;
}

/*
 * Remaining: quiet-sample magnitude subtracts one from negative values
 * before the absolute value, so the accepted range is [-8, 9] rather than
 * a symmetric +/-9. upperBound flush divides by (bufSize - upperBound)
 * with no zero check, matching stock.
 */
static int pcmbuf_sample_level(int16_t sample)
{
	int value = sample;

	value = value - (int)((unsigned int)value >> 31);
	value = value << 16;
	return (value >> 31) ^ (value >> 16);
}

int _SD_PcmBuf_Control(void *filter)
{
	char *pcm = filter;
	char *io;
	int32_t *priv;
	int32_t *sdbuf;
	void (*printf_cb)(const char *, ...);
	char *out_ptr;
	char *out_start;
	int out_len;
	int in_len;
	int take;
	int nframes;
	int chunk;
	int frame_bytes;
	int chunk_bytes;
	int free_len;
	int filled;
	int compensate;
	int extra;
	int skip;
	int bytes;
	int progress;
	int data_len;
	int excess;
	int thresh;
	int dropped;
	int i;
	int peak;
	int level;
	int16_t *src;
	int16_t *frame;
	int channels;
	int contig_len;
	int cumu_in;
	int cumu_out;
	int in_sr;
	int out_sr;
	int insert_left;

	priv = *(int32_t **)(pcm + 0x40);
	io = *(char **)(pcm + 0x38);
	out_start = *(char **)(io + 0x10);
	out_ptr = out_start;
	out_len = *(int32_t *)(io + 0x14);

	if (*(unsigned char *)(pcm + 0x20) != 0) {
		*(unsigned char *)(pcm + 0x20) = 0;
		if (pcmbuf_apply_new_param(filter, *(void **)(pcm + 0x18)) == 0 &&
		    (sdfilter_global_zone_mask & 2) != 0) {
			printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
			printf_cb("## warn: PcmBuf can't apply new params\n");
		}
	}

	progress = 0;
	do {
		in_len = *(int32_t *)(io + 4);
		if (in_len == 0) {
			progress = 0;
		} else {
			priv = *(int32_t **)(pcm + 0x40);
			chunk_bytes = priv[2] * priv[3];
			take = in_len;
			if (chunk_bytes < take)
				take = chunk_bytes;
			src = *(int16_t **)io;
			sdbuf = priv + 6;
			free_len = sdbuf_get_freeLen__1_2(sdbuf);
			frame_bytes = priv[3];
			free_len = frame_bytes * __aeabi_idiv(free_len, frame_bytes);
			if (take >= free_len) {
				free_len = sdbuf_get_freeLen__1_2(sdbuf);
				frame_bytes = priv[3];
				take = frame_bytes * __aeabi_idiv(free_len, frame_bytes);
			}
			nframes = __aeabi_idiv(take, priv[3]);
			while (nframes != 0) {
				chunk = priv[2];
				if (nframes < chunk)
					chunk = nframes;
				cumu_in = priv[10] + chunk;
				priv[10] = cumu_in;
				cumu_out = priv[11] + chunk;
				priv[11] = cumu_out;
				in_sr = priv[0];
				out_sr = priv[1];
				compensate = (int)__aeabi_uidiv(
					(unsigned int)(cumu_in * out_sr + in_sr - 1),
					(unsigned int)in_sr) - cumu_out;
				priv[12] = compensate;
				if (compensate != 0) {
					if ((sdfilter_global_zone_mask & 0x10000) != 0) {
						printf_cb = (void (*)(const char *, ...))
							((uintptr_t *)g_sdlib_cb_V2_2)[2];
						printf_cb("## PcmBuf insert %d (cumu %d in, %d out)\n",
							  compensate, cumu_in, cumu_out);
						cumu_in = priv[10];
						in_sr = priv[0];
					}
					if (cumu_in >= in_sr) {
						cumu_out = priv[11];
						out_sr = priv[1];
						if (cumu_out >= out_sr) {
							cumu_in -= in_sr;
							cumu_out -= out_sr;
							while (cumu_in >= in_sr) {
								if (cumu_out < out_sr) {
									priv[10] = cumu_in;
									priv[11] = cumu_out;
									break;
								}
								cumu_in -= in_sr;
								cumu_out -= out_sr;
							}
							if (cumu_in < in_sr) {
								priv[10] = cumu_in;
								priv[11] = cumu_out;
							}
						}
					}
					compensate = priv[12];
					if (compensate != 0 && chunk == priv[2]) {
						channels = *(uint16_t *)(pcm + 0x14);
						bytes = chunk * channels;
						if (bytes > 0) {
							if (pcmbuf_sample_level(src[0]) <= 9) {
								for (i = 1; i < bytes; i++) {
									if (pcmbuf_sample_level(src[i]) > 9)
										goto fill_chunk;
								}
								goto quiet_chunk;
							}
						} else if (bytes == 0) {
quiet_chunk:
							if (compensate > 0) {
								free_len = sdbuf_get_freeLen__1_2(sdbuf);
								frame_bytes = priv[3];
								extra = __aeabi_idiv(
									frame_bytes *
										__aeabi_idiv(free_len,
											     frame_bytes),
									frame_bytes) - nframes;
								if (extra > compensate)
									extra = compensate;
								if (extra != 0) {
									insert_left = extra * frame_bytes;
									if ((sdfilter_global_zone_mask &
									     0x10000) != 0) {
										printf_cb =
											(void (*)(const char *,
												  ...))
												((uintptr_t *)g_sdlib_cb_V2_2)[2];
										printf_cb("## PcmBuf %p insert %d samples\n",
											  filter, extra);
									}
									while (insert_left != 0) {
										bytes = priv[2] * priv[3];
										if (bytes > insert_left)
											bytes = insert_left;
										filled = sdbuf_fill__1_2(
											sdbuf, src, bytes, 0);
										insert_left -= filled;
										if (bytes > filled)
											break;
									}
									filled = extra -
										 __aeabi_idiv(insert_left,
											      priv[3]);
									priv[12] = priv[12] - filled;
									priv[11] = priv[11] + filled;
								}
							} else if (compensate < 0) {
								skip = -compensate;
								if (skip > chunk)
									skip = chunk;
								if ((sdfilter_global_zone_mask &
								     0x10000) != 0) {
									printf_cb =
										(void (*)(const char *,
											  ...))
											((uintptr_t *)g_sdlib_cb_V2_2)[2];
									printf_cb("## PcmBuf %p remove %d samples\n",
										  filter, skip);
								}
								priv[12] = priv[12] + skip;
								chunk = chunk - skip;
								priv[11] = priv[11] - skip;
								src = (int16_t *)((char *)src +
										  ((skip * priv[3]) & ~1));
								nframes = nframes - skip;
							}
						}
					}
				} else if (cumu_in >= in_sr) {
					cumu_out = priv[11];
					out_sr = priv[1];
					if (cumu_out >= out_sr) {
						cumu_in -= in_sr;
						cumu_out -= out_sr;
						while (cumu_in >= in_sr) {
							if (cumu_out < out_sr) {
								priv[10] = cumu_in;
								priv[11] = cumu_out;
								break;
							}
							cumu_in -= in_sr;
							cumu_out -= out_sr;
						}
						if (cumu_in < in_sr) {
							priv[10] = cumu_in;
							priv[11] = cumu_out;
						}
					}
				}
fill_chunk:
				filled = sdbuf_fill__1_2(sdbuf, src, chunk * priv[3], 0);
				src = (int16_t *)((char *)src + (filled & ~1));
				nframes = nframes - __aeabi_idiv(filled, priv[3]);
			}
			if (take == 0) {
				progress = 0;
			} else {
				*(int32_t *)(io + 4) = *(int32_t *)(io + 4) - take;
				*(char **)io = *(char **)io + take;
				progress = 1;
			}
		}

		priv = *(int32_t **)(pcm + 0x40);
		if (priv[4] > 0) {
			sdbuf = priv + 6;
			data_len = sdbuf_get_dataLen__1_2(sdbuf);
			if (data_len > priv[4]) {
				excess = data_len - priv[4];
				nframes = __aeabi_idiv(excess, priv[3]);
				thresh = (int16_t)(__aeabi_idiv(excess * 32000,
								priv[5] - priv[4]) +
						   10);
				if (nframes > 0) {
					dropped = 0;
					channels = *(uint16_t *)(pcm + 0x14);
					for (i = 0; i < nframes; i++) {
						frame = sdbuf_get_continuous_read_ptr__1_2(
							sdbuf, &contig_len);
						if (frame != 0) {
							peak = pcmbuf_sample_level(frame[0]);
							if (channels > 1) {
								for (level = 1; level < channels;
								     level++) {
									int mag = pcmbuf_sample_level(
										frame[level]);
									if (mag >= peak)
										peak = mag;
								}
							}
							if (thresh <= peak)
								break;
							sdbuf_update_rp__1_2(sdbuf, priv[3]);
							dropped++;
						}
					}
					if (dropped != 0) {
						if ((sdfilter_global_zone_mask & 0x10000) != 0) {
							printf_cb = (void (*)(const char *, ...))
								((uintptr_t *)g_sdlib_cb_V2_2)[2];
							printf_cb("## PcmBuf %p flush %d samples below %d\n",
								  filter, dropped, thresh);
						}
						progress++;
					}
				}
			}
		}

		if (out_len != 0) {
			priv = *(int32_t **)(pcm + 0x40);
			sdbuf = priv + 6;
			data_len = sdbuf_get_dataLen__1_2(sdbuf);
			frame_bytes = priv[3];
			bytes = out_len;
			if (bytes > data_len)
				bytes = data_len;
			nframes = __aeabi_idiv(bytes, frame_bytes);
			if (nframes >= priv[2])
				nframes = priv[2];
			bytes = frame_bytes * nframes;
			if (bytes != 0) {
				progress++;
				filled = sdbuf_read__1_2(sdbuf, out_ptr, bytes, 0);
				out_ptr += filled;
				out_len -= filled;
			}
		}
	} while (progress != 0);

	return (int)(out_ptr - out_start);
}

const void *_SD_PcmBuf_login(void *plogInput)
{
	(void)plogInput;
	_ff9ca706c7(17, PCM_Buf_logInfo.bytes);
	return PCM_Buf_logInfo.bytes;
}

static union PCM_Buf_logInfo_u PCM_Buf_logInfo = { { (const void *)_SD_PcmBuf_Open, (const void *)_SD_PcmBuf_Control, (const void *)_SD_PcmBuf_Close, (const void *)_SD_PcmBuf_SetParam, (const void *)_SD_PcmBuf_IO, (const void *)0x14, "pcm buffer", 0, 0 } };

/* hidden in the stock object */
__asm__(".hidden _SD_PcmBuf_SetParam");
__asm__(".hidden _SD_PcmBuf_Open");
__asm__(".hidden _SD_PcmBuf_Close");
__asm__(".hidden _SD_PcmBuf_Control");
