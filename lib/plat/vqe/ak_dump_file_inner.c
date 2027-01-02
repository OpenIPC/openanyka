// SPDX-License-Identifier: MIT
/* libplat_vqe/ak_dump_file_inner.c: reconstructed from the machine code of Anyka's AK3918AV130
 * libplat_vqe, which is published without its source.
 */
#include <stdint.h>
#include <stdio.h>
#include "ak_thread.h"
#include "ak_log.h"
#include <string.h>
#include "ak_common.h"

/* One dump file. */
struct vqe_dump_item {
	uint32_t id;
	int field_04;
	uint32_t enable;
	uint32_t field_0c;
	uint64_t write_count;
	FILE *file;
	const char *name;
	uint32_t written;
	int ch_num;
	char file_name[0x264];
	uint32_t field_28c;
};

static void *DumpfileThread(void *arg);
static int InitWavHeaderToFile(FILE *fp, int sample_rate, int bits_per_sample, int channels);
static int UpdateWavHeaderToFile(FILE *file, int data_len, const int *sample_rate, const int *bits, int ch_num);
static void DumpFileDataToLocalPath_0001040c(int id, int len, const void *data, char *ch_num);
void DumpFileDataToLocalPath(int id, int len, const void *data, char *ch_num, int *enable);
void DumpFileOpen(const int *wav_info, uint32_t *attr);
void DumpFileCloseAll(const int *wav_info);
void DumpFileClose(int id, const int *wav_info);
void DumpFileDataToMem(int id, int len, const void *data, char *info, int *enable);
void DumpFileSetInfo(const void *info);
void DumpFileEnableDef(uint32_t enable);
int DumpFileThreadCreate(void);
void DumpFileThreadDestroy(void);
int DumpFileGetEnableList(uint32_t **enable_list);

static int s32DumpThreadRun;
extern int VqeAmpDumpGetData(FILE *stream, int *len, uint64_t *ts, int index,
			     int size);
static void DumpFileDataToLocalPath_0001040c(int id, int len,
					     const void *data, char *ch_num);
static int InitWavHeaderToFile(FILE *fp, int sample_rate, int bits_per_sample,
			       int channels);
static int UpdateWavHeaderToFile(FILE *file, int data_len,
				 const int *sample_rate, const int *bits,
				 int ch_num);
extern void DumpFileOpen(const int *wav_info, uint32_t *attr);
extern void DumpFileClose(int id, const int *wav_info);
static ak_pthread_t stDumpTid;
static void *DumpfileThread(void *arg);

/*
 * SDK ak_dump_file_inner.o .data. The functions address the items by byte offset.
 * They hold pointers: the section attribute keeps them out of .data.rel.
 */
static union {
	struct vqe_dump_item item[17];
	uint8_t bytes[17 * 0x290];
} stDumpList __attribute__((section(".data"))) = {
	.item = {
		{ .id = 0x01000010, .field_04 = -1, .name = "010_adc_stream" },
		{ .id = 0x01000011, .field_04 = -1, .name = "011_dac_loopback" },
		{ .id = 0x01000015, .field_04 = -1, .name = "015_near_denc" },
		{ .id = 0x01000020, .field_04 = -1, .name = "020_near_eq" },
		{ .id = 0x01000030, .field_04 = -1, .name = "030_synced_pair" },
		{ .id = 0x01000040, .field_04 = -1, .name = "040_aec" },
		{ .id = 0x01000050, .field_04 = -1, .name = "050_near_nr" },
		{ .id = 0x01000060, .field_04 = -1, .name = "060_core_result" },
		{ .id = 0x01000065, .field_04 = -1, .name = "065_near_hs" },
		{ .id = 0x01000070, .field_04 = -1, .name = "070_near_vol" },
		{ .id = 0x01000080, .field_04 = -1, .name = "080_result" },
		{ .id = 0x01000110, .field_04 = -1, .name = "110_far_stream" },
		{ .id = 0x01000120, .field_04 = -1, .name = "120_far_eq" },
		{ .id = 0x01000130, .field_04 = -1, .name = "130_far_nr" },
		{ .id = 0x01000140, .field_04 = -1, .name = "140_far_hs" },
		{ .id = 0x01000150, .field_04 = -1, .name = "150_far_vol" },
		{ .id = 0x01000160, .field_04 = -1, .name = "160_dac_stream" },
	},
};
static union {
	struct {
		uint32_t enable;
		uint32_t file_ms;	/* length of a file */
		uint32_t field_08;
		uint32_t field_0c;
		char path_prefix[0x100];
		uint32_t item_enable[17];
		uint32_t field_154;
	} attr;
	uint32_t word[86];
} stDumpAttr = {
	.attr = {
		.file_ms = 10000,
		.field_08 = 0x1f77,
		.path_prefix = "/tmp/",
		.item_enable = { 1, 0, 0, 1, 1, 0, 0, 1, 0, 1, 1, 1 },
	},
};
/* SDK ak_dump_file_inner.o .bss */
static int s32DumpThreadRun;
static ak_pthread_t stDumpTid;

static void *DumpfileThread(void *arg)
{
	int len;
	uint64_t ts;
	unsigned char *entry;
	int i;

	(void)arg;
	ak_print(25, 4, "[%s:%d] thread id: %ld\n", "DumpfileThread", 63,
		 ak_thread_get_tid());
	ak_thread_set_name("mpp_dump_file");

	len = 0;
	ts = 0;
	while (s32DumpThreadRun != 0) {
		entry = stDumpList.bytes;
		for (i = 0; i < 17; i++, entry += 0x290) {
			if (*(int *)(entry + 8) != 0)
				VqeAmpDumpGetData(*(FILE **)(entry + 0x18),
						  &len, &ts, i, 0);
		}
	}

	ak_print(25, 4, "[%s:%d] ### thread id: %ld exit ###\n\n",
		 "DumpfileThread", 77, ak_thread_get_tid());
	ak_thread_exit();
	return 0;
}

static int InitWavHeaderToFile(FILE *fp, int sample_rate, int bits_per_sample,
			int channels)
{
	/* 44-byte PCM WAV header; both chunk sizes are left at zero. */
	struct {
		char riff[4];
		uint32_t riff_size;
		char wave[4];
		char fmt[4];
		uint32_t fmt_size;
		uint16_t format;
		uint16_t channels;
		uint32_t sample_rate;
		uint32_t byte_rate;
		uint16_t block_align;
		uint16_t bits_per_sample;
		char data[4];
		uint32_t data_size;
	} header = {
		.riff = { 'R', 'I', 'F', 'F' },
		.riff_size = 0,
		.wave = { 'W', 'A', 'V', 'E' },
		.fmt = { 'f', 'm', 't', ' ' },
		.fmt_size = 16,
		.format = 1,
		.channels = channels,
		.sample_rate = sample_rate,
		.byte_rate = channels * (bits_per_sample * sample_rate) / 8,
		.block_align = bits_per_sample * channels / 8,
		.bits_per_sample = bits_per_sample,
		.data = { 'd', 'a', 't', 'a' },
		.data_size = 0,
	};

	if (fwrite(&header, 1, sizeof(header), fp) < sizeof(header)) {
		ak_print(50, 1, "[%s:%d] fwrite error\n",
			 "InitWavHeaderToFile", 0x70);
		return -1;
	}
	return 0;
}

/* Writes the 44 byte PCM WAV header at the start of a dump file. */
static int UpdateWavHeaderToFile(FILE *file, int data_len, const int *sample_rate,
			  const int *bits, int ch_num)
{
	struct {
		char riff[4];
		uint32_t file_len;
		char wave[4];
		char fmt[4];
		uint32_t fmt_len;
		uint16_t audio_format;
		uint16_t channels;
		uint32_t sample_rate;
		uint32_t byte_rate;
		uint16_t block_align;
		uint16_t bits_per_sample;
		char data[4];
		uint32_t data_len;
	} header;

	ak_print(50, 3, "[%s:%d] DataLen =%d, FileLen=%d, u32ChNum=%d\n",
		 "UpdateWavHeaderToFile", 0x8c, data_len, data_len + 36, ch_num);

	header.riff[0] = 'R';
	header.riff[1] = 'I';
	header.riff[2] = 'F';
	header.riff[3] = 'F';
	header.file_len = data_len + 36;
	header.wave[0] = 'W';
	header.wave[1] = 'A';
	header.wave[2] = 'V';
	header.wave[3] = 'E';
	header.fmt[0] = 'f';
	header.fmt[1] = 'm';
	header.fmt[2] = 't';
	header.fmt[3] = ' ';
	header.fmt_len = 16;
	header.audio_format = 1;
	header.channels = ch_num;
	header.sample_rate = *sample_rate;
	header.byte_rate = (uint32_t)(ch_num * *bits * *sample_rate) >> 3;
	header.block_align = (uint32_t)(ch_num * *bits) >> 3;
	header.bits_per_sample = *bits;
	header.data[0] = 'd';
	header.data[1] = 'a';
	header.data[2] = 't';
	header.data[3] = 'a';
	header.data_len = data_len;

	if (fseek(file, 0, SEEK_SET) < 0) {
		ak_print(50, 1, "[%s:%d] fseek error\n",
			 "UpdateWavHeaderToFile", 0x9f);
		return -1;
	}
	if (fwrite(&header, 1, sizeof(header), file) < sizeof(header)) {
		ak_print(50, 1, "[%s:%d] fwrite error\n",
			 "UpdateWavHeaderToFile", 0xa5);
		return -1;
	}
	return 0;
}

/*
 * stDumpList holds 17 entries of 0x290 bytes:
 *   0x00 item id
 *   0x08 enable
 *   0x10 number of writes (64 bit)
 *   0x18 FILE pointer
 *   0x20 number of bytes written
 *   0x24 channel number, latched while it is still zero
 */
static void DumpFileDataToLocalPath_0001040c(int id, int len, const void *data,
				      char *ch_num)
{
	int i;

	for (i = 0; i < 17; i++) {
		uint8_t *item = stDumpList.bytes + i * 0x290;
		int written;

		if (*(int *)item != id || *(int *)(item + 8) == 0)
			continue;

		if (*(FILE **)(item + 0x18) == NULL) {
			ak_print(50, 1, "[%s:%d] ERROR: stDumpList[%d].pFd = NULL\n",
				 "DumpFileDataToLocalPath", 199, i);
			return;
		}

		written = fwrite(data, 1, len, *(FILE **)(item + 0x18));
		if (written < len)
			ak_print(50, 1,
				 "[%s:%d] ERROR: item:%d, sdata:%ld, swrite:%d, pFd=%p, data=%p\n",
				 "DumpFileDataToLocalPath", 205, i, (long)len,
				 written, *(FILE **)(item + 0x18), data);

		*(uint64_t *)(item + 0x10) += 1;
		*(uint32_t *)(item + 0x20) += written;

		if (*(int *)(item + 0x24) == 0) {
			int channels = *(const signed char *)ch_num;

			*(int *)(item + 0x24) = channels;
			ak_print(50, 4, "[%s:%d] ChNum[%d]=%d\n",
				 "DumpFileDataToLocalPath", 211, i, channels);
		}
	}
}

void DumpFileDataToLocalPath(int id, int len, const void *data, char *ch_num,
			     int *enable)
{
	if (*enable == 0)
		return;

	DumpFileDataToLocalPath_0001040c(id, len, data, ch_num);
}

/*
 * wav_info holds the sample rate and then the bits per sample.
 *
 * attr (stDumpAttr when NULL):
 *   0x000 global enable
 *   0x010 path prefix of the dump files (string)
 *   0x110 one enable word for each of the 17 stDumpList entries
 *
 * stDumpList entries are 0x290 bytes; the fields used here are:
 *   0x00 item id
 *   0x08 enable
 *   0x18 FILE pointer
 *   0x1c item name
 *   0x28 file name (0x264 bytes)
 */
void DumpFileOpen(const int *wav_info, uint32_t *attr)
{
	char file_name[0x264];
	struct ak_date date;
	int i;

	memset(file_name, 0, sizeof(file_name));
	ak_get_localdate(&date);
	if (attr == NULL)
		attr = stDumpAttr.word;

	for (i = 0; i < 17; i++) {
		uint8_t *item = stDumpList.bytes + i * 0x290;
		uint32_t enable;
		FILE *file;

		if (attr[0] == 0)
			continue;
		enable = attr[0x110 / sizeof(attr[0]) + i];
		if (enable == 0 || *(FILE **)(item + 0x18) != NULL)
			continue;

		*(uint32_t *)(item + 8) = enable;
		memset(file_name, 0, sizeof(file_name));
		/* The month is printed as ak_get_localdate() returns it. */
		sprintf(file_name, "%s%d-%d-%d-%d-%d-%d_%03x_%s.wav",
			(const char *)attr + 0x10, date.year, date.month,
			date.day, date.hour, date.minute, date.second,
			*(uint32_t *)item & 0xfff,
			*(const char **)(item + 0x1c));

		file = fopen(file_name, "wb");
		*(FILE **)(item + 0x18) = file;
		if (file == NULL) {
			/* The remaining entries are not tried, and this one
			 * keeps its enable word set. */
			ak_print(50, 1, "[%s:%d] open %s failed\n",
				 "DumpFileOpen", 0x106, file_name);
			return;
		}
		memcpy(item + 0x28, file_name, sizeof(file_name));
		/* Only item 0x01000030 is written with two channels. */
		InitWavHeaderToFile(*(FILE **)(item + 0x18), wav_info[0],
				    wav_info[1],
				    *(uint32_t *)item == 0x01000030 ? 2 : 1);
	}
}

/*
 * wav_info holds the sample rate and then the bits per sample.  stDumpList is
 * 17 entries of 0x290 bytes; see DumpFileDataToLocalPath for the layout.
 */
void DumpFileCloseAll(const int *wav_info)
{
	int i;

	for (i = 0; i < 17; i++) {
		uint8_t *item = stDumpList.bytes + i * 0x290;

		if (*(FILE **)(item + 0x18) != NULL) {
			UpdateWavHeaderToFile(*(FILE **)(item + 0x18),
					      *(int *)(item + 0x20),
					      &wav_info[0], &wav_info[1],
					      *(int *)(item + 0x24));
			fclose(*(FILE **)(item + 0x18));
			*(FILE **)(item + 0x18) = NULL;
			*(uint32_t *)(item + 0x20) = 0;
		}
	}

	for (i = 0; i < 17; i++)
		*(int *)(stDumpList.bytes + i * 0x290 + 8) = 0;
}

/*
 * Closes the dump file of item id once it holds stDumpAttr[1] milliseconds of
 * audio, and renames it from "*.wav" to "*_dump.wav".
 *
 * wav_info holds the sample rate, the bits per sample and the channel count.
 * stDumpList is 17 entries of 0x290 bytes; the fields used here are:
 *   0x00 item id
 *   0x08 enable
 *   0x18 FILE pointer
 *   0x20 number of bytes written
 *   0x24 channel number
 *   0x28 file name (0x264 bytes)
 */
void DumpFileClose(int id, const int *wav_info)
{
	char new_name[0x264];
	uint8_t *item;
	char *file_name;
	char *suffix;
	uint32_t max_len;
	size_t name_len;
	int i;

	/* All 32 bit unsigned: the product wraps for a long dump time. */
	max_len = ((uint32_t)wav_info[1] >> 3) * stDumpAttr.word[1] *
		  (uint32_t)wav_info[2] * (uint32_t)wav_info[0] / 1000;
	if (max_len & 1)
		max_len++;

	for (i = 0; i < 17; i++) {
		if (*(int *)(stDumpList.bytes + i * 0x290) == id)
			break;
	}
	if (i == 17)
		return;

	item = stDumpList.bytes + i * 0x290;
	if (max_len == 0 || *(uint32_t *)(item + 0x20) < max_len ||
	    *(FILE **)(item + 0x18) == NULL)
		return;

	UpdateWavHeaderToFile(*(FILE **)(item + 0x18),
			      *(int *)(item + 0x20), &wav_info[0],
			      &wav_info[1], *(int *)(item + 0x24));
	fclose(*(FILE **)(item + 0x18));
	*(FILE **)(item + 0x18) = NULL;
	*(uint32_t *)(item + 0x20) = 0;
	*(uint32_t *)(item + 8) = 0;

	file_name = (char *)item + 0x28;
	name_len = strlen(file_name);
	if (name_len >= sizeof(new_name) ||
	    strlen("_dump.wav") >= sizeof(new_name) - name_len) {
		ak_print(50, 1, "[%s:%d] ERROR: File_name is too long\n",
			 "DumpFileClose", 0x160);
		return;
	}

	memset(new_name, 0, sizeof(new_name));
	memcpy(new_name, file_name, strlen(file_name));
	/*
	 * Stock does not check for NULL, and the first ".wav" is the one
	 * replaced even if it is part of the path prefix. The memset above
	 * supplies the terminator.
	 */
	suffix = strstr(new_name, ".wav");
	memcpy(suffix, "_dump.wav", strlen("_dump.wav"));
	rename(file_name, new_name);
}

/*
 * info: byte 0 is the channel count, byte 1 the bits per sample (both read
 * signed), and the word at offset 4 the sample rate.
 */
void DumpFileDataToMem(int id, int len, const void *data, char *info,
		       int *enable)
{
	/* Sample rate, bits, channels, stored twice; the last 16 bytes stay 0. */
	int wav_info[10];

	memset(wav_info, 0, sizeof(wav_info));
	if (stDumpAttr.word[0] == 0)
		return;

	wav_info[0] = wav_info[3] = *(const int *)(info + 4);
	wav_info[1] = wav_info[4] = ((const signed char *)info)[1];
	wav_info[2] = wav_info[5] = ((const signed char *)info)[0];

	DumpFileOpen(wav_info, stDumpAttr.word);
	if (*enable != 0)
		DumpFileDataToLocalPath_0001040c(id, len, data, info);
	DumpFileClose(id, wav_info);
}

void DumpFileSetInfo(const void *info)
{
	memset((unsigned char *)stDumpAttr.word + 0x10, 0, 0x100);
	memcpy((unsigned char *)stDumpAttr.word + 0x10,
	       (const unsigned char *)info + 4, 0x100);
	stDumpAttr.word[1] = *(const uint32_t *)((const unsigned char *)info + 0x204) * 1000;
}

void DumpFileEnableDef(uint32_t enable)
{
	stDumpAttr.word[0] = enable;
}

int DumpFileThreadCreate(void)
{
	int result;

	s32DumpThreadRun = 1;
	result = ak_thread_create(&stDumpTid, DumpfileThread, 0, 0x19000, -1);
	if (result == 0) {
		ak_print(25, 5, "[%s:%d] create DumpfileThread thread OK\n",
			 "DumpFileThreadCreate", 0x1c0);
		return result;
	}
	/* The message shows the returned code, not the thread error. */
	result = 0x115;
	ak_print(25, 1, "[%s:%d] create DumpfileThread FAILED, s32Ret=%d\n",
		 "DumpFileThreadCreate", 0x1be, result);
	return result;
}

void DumpFileThreadDestroy(void)
{
	if (s32DumpThreadRun != 0) {
		s32DumpThreadRun = 0;
		ak_print(25, 3, "[%s:%d] join DumpfileThread thread ...\n",
			 "DumpFileThreadDestroy", 0x1d3);
		ak_thread_join(stDumpTid);
		ak_print(25, 3, "[%s:%d] join DumpfileThread OK\n",
			 "DumpFileThreadDestroy", 0x1d5);
	}
}

int DumpFileGetEnableList(uint32_t **enable_list)
{
	*enable_list = stDumpAttr.word + 0x110 / sizeof(stDumpAttr.word[0]);
	return 0;
}

