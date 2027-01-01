// SPDX-License-Identifier: MIT
/* libplat_vpss/isp_cfg_file.c: reconstructed from the machine code of Anyka's AK3918AV130
 * libplat_vpss, which is published without its source.
 */
#include <stdio.h>
#include <stddef.h>
#include <string.h>
#include "ak_log.h"
#include <errno.h>
#include "ak_common.h"
#include "ak_mem.h"

/*
 * The 0x200-byte head in front of every subfile. The field names come from the
 * log strings of check_data(); the unnamed ranges are never read here.
 */
struct isp_cfg_head {
	unsigned int main_version;	/* 0x00 */
	char version[16];		/* 0x04 */
	unsigned int sensor_id;		/* 0x14 */
	unsigned short year;		/* 0x18 */
	unsigned char month;		/* 0x1a */
	unsigned char day;		/* 0x1b */
	unsigned char hour;		/* 0x1c */
	unsigned char minute;		/* 0x1d */
	unsigned char second;		/* 0x1e */
	unsigned char mode;		/* 0x1f */
	unsigned char style_id;		/* 0x20 */
	unsigned char field_21[0x5f];
	char field_80[0x180];		/* printed with %s */
};

static int check_data(int dev, unsigned int mode, const char *path, unsigned int file_size, unsigned char *file_data, unsigned int sensor_id, unsigned char style_id, unsigned int *offset);
static FILE *open_file(const char *path);
void isp_cfg_file_set_path(int dev, const char *path);
void isp_cfg_file_clear_path(int dev);
unsigned char isp_cfg_file_get_style_id(void);
int isp_cfg_file_set_style_id(unsigned char style_id);
int isp_cfg_file_load(int dev, unsigned int mode, void *data, unsigned int *size);
int isp_cfg_file_store(int dev, const void *data, size_t size);
int isp_cfg_file_get_headinfo(int dev, unsigned int index, void *headinfo);

extern int isp_module_check_cfg(const void *cfgbuf, unsigned int *size);
static char cfg_file_path[4][256];
static char isp_cfg_file_name[4][256];
extern int vi_dev_get_sensor_id(unsigned int dev, unsigned int *sensor_id);
static FILE *open_file(const char *path);
static int check_data(int dev, unsigned int mode, const char *path,
		      unsigned int file_size, unsigned char *file_data,
		      unsigned int sensor_id, unsigned char style_id,
		      unsigned int *offset);
extern void isp_cfg_file_clear_path(int dev);
extern unsigned char isp_cfg_file_get_style_id(void);
static FILE *isp_cfg_fp[4];

/* SDK isp_cfg_file.o .bss, in stock order; one entry per device. */
static char cfg_file_path[4][256] __attribute__((aligned(4)));
static char isp_cfg_file_name[4][256] __attribute__((aligned(4)));
static FILE *isp_cfg_fp[4];

/*
 * Walks the subfiles of a loaded configuration file, checks each head and its
 * module data, and stores in *offset the position of the module data of the
 * subfile for mode (0 when mode is 5). Returns 0 or -1.
 *
 * Vendor behaviour kept as is:
 * - A negative dev is not rejected.
 * - The position of a later subfile is computed from the previous one with the
 *   subfile number used as a mode number, so it is only right when the
 *   subfiles are in mode order.
 * - A file with a single subfile is rejected, after *offset is written.
 * - The closing dump indexes the positions by mode 0..count-1, including modes
 *   that are not in the file (position -1).
 */
static int check_data(int dev, unsigned int mode, const char *path,
	       unsigned int file_size, unsigned char *file_data,
	       unsigned int sensor_id, unsigned char style_id,
	       unsigned int *offset)
{
	struct isp_cfg_head head;
	struct {
		int field_0;
		int mode_offset[5];
		int subfile_len[5];
	} info;
	unsigned int size;
	unsigned int pos;
	unsigned int total;
	int count;
	int i;

	if (dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0xca, dev);
		return -1;
	}
	if (mode > 5 || offset == NULL || path == NULL) {
		ak_print(10, 1,
			 "[%s:%d] invalid argument, path: %s, offset: %p, mode: %d\n",
			 __func__, 0xd2, path, offset, mode);
		return -1;
	}

	memset(&head, 0, sizeof(head));
	memset(&info, 0, sizeof(info));
	info.mode_offset[0] = -1;
	info.mode_offset[1] = -1;
	info.mode_offset[2] = -1;
	info.mode_offset[3] = -1;
	info.mode_offset[4] = -1;

	pos = 0;
	total = 0;
	for (i = 0; ; i++) {
		memcpy(&head, file_data + pos, sizeof(head));

		if (head.main_version != 7) {
			ak_print(10, 1,
				 "[%s:%d] config file: %s is wrong version, main_version:%d\n",
				 __func__, 0x108, path, head.main_version);
			return -1;
		}
		if (head.year <= 1899 ||
		    head.month < 1 || head.month > 12 ||
		    head.day < 1 || head.day > 31 ||
		    head.hour > 23 || head.minute > 59 || head.second > 59 ||
		    head.mode > 4) {
			ak_print(10, 1, "[%s:%d] file: %s head info err!\n",
				 __func__, 0x111, path);
			return -1;
		}
		if (head.style_id != style_id || head.sensor_id != sensor_id) {
			ak_print(10, 2, "[%s:%d] %s is not need file!\n",
				 __func__, 0x11f, path);
			ak_print(10, 4,
				 "[%s:%d] sensor_id:0x%x, 0x%x, style_id:%d, %d\n",
				 __func__, 0x122, sensor_id, head.sensor_id,
				 style_id, head.style_id);
			return -1;
		}

		info.subfile_len[i] += 0x200;
		pos += 0x200;
		size = file_size - pos;
		if (isp_module_check_cfg(file_data + pos, &size) < 0) {
			ak_print(10, 1, "[%s:%d] %s isp data err!\n", __func__,
				 0x139, path);
			return -1;
		}
		pos += size;
		info.subfile_len[i] += size;
		total += size + 0x200;

		if (i == 0) {
			info.mode_offset[head.mode] = 0;
			if (file_size <= total)
				break;
		} else {
			info.mode_offset[head.mode] = info.mode_offset[i - 1] +
						      info.subfile_len[i - 1];
			if (file_size <= total || i == 4)
				break;
		}
	}
	count = i + 1;

	if (mode == 5) {
		*offset = 0;
	} else {
		if (info.mode_offset[mode] == -1) {
			ak_print(10, 1,
				 "[%s:%d] %s no this subfile! mode : %d\n",
				 __func__, 0x158, path, mode);
			return -1;
		}
		*offset = info.mode_offset[mode] + 0x200;
	}

	if (count == 1) {
		ak_print(10, 1, "[%s:%d] subfile %s is not enough, cnt: %u\n",
			 __func__, 0x161, path, count);
		return -1;
	}

	ak_print(10, 3, "[isp.conf]version: %s, sensor id: 0x%x, style id: %d\n",
		 head.version, head.sensor_id, head.style_id);

	for (i = 0; i < count; i++) {
		memcpy(&head, file_data + info.mode_offset[i], sizeof(head));
		ak_print(10, 4,
			 "isp subfile %d, modify time: %d-%d-%d %02d:%02d:%02d\n",
			 i, head.year, head.month, head.day, head.hour,
			 head.minute, head.second);
		ak_print(10, 4, "%s\n\n", head.field_80);
	}

	return 0;
}

/* Logs a failed open of path. Always returns NULL. */
static FILE *open_file(const char *path)
{
	ak_print(10, 1, "[%s:%d] open %s failed, %s\n", __func__, 0x9d, path,
		 strerror(errno));
	return NULL;
}

void isp_cfg_file_set_path(int dev, const char *path)
{
	if (dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0x22d, dev);
		return;
	}
	if (path == NULL)
		return;

	memset(cfg_file_path[dev], 0, 0x100);
	strncpy(cfg_file_path[dev], path, 0xff);
	if (strlen(path) > 0xff)
		cfg_file_path[dev][0xff] = 0;
}

void isp_cfg_file_clear_path(int dev)
{
	if (dev < 4) {
		memset(cfg_file_path[dev], 0, 0x100);
		return;
	}

	ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0x23f, dev);
}

/*
 * Reads the one-byte style id from /etc/config/styleId. The byte is 0 when
 * the file cannot be opened.
 */
unsigned char isp_cfg_file_get_style_id(void)
{
	unsigned char style = 0;
	FILE *fp;

	fp = fopen("/etc/config/styleId", "rb");
	if (fp != NULL) {
		fread(&style, 1, 1, fp);
		fclose(fp);
	}
	return style;
}

/*
 * Writes the style id byte to /etc/config/styleId. Returns -1 when the file
 * cannot be opened, otherwise 0.
 */
int isp_cfg_file_set_style_id(unsigned char style_id)
{
	unsigned char style = style_id;
	FILE *fp;

	fp = fopen("/etc/config/styleId", "wb");
	if (fp == NULL)
		return -1;

	fwrite(&style, 1, 1, fp);
	fclose(fp);
	return 0;
}

/*
 * Reads the configuration file set for dev, validates it, and copies it to
 * data from the offset check_data() selects for mode up to the end of the
 * file. *size receives the number of bytes copied. Returns 0 or -1.
 *
 * Vendor behaviour kept as is: a negative dev is not rejected, the results of
 * fread() and vi_dev_get_sensor_id() are ignored, and *size is never read, so
 * the capacity the callers put there does not limit the copy.
 *
 * Uncertain: the signedness of mode, *size and the check_data() arguments.
 * The binary only shows that they are 32-bit (style_id is a byte).
 */
int isp_cfg_file_load(int dev, unsigned int mode, void *data,
		      unsigned int *size)
{
	unsigned int offset = 0;
	unsigned int sensor_id;
	unsigned int file_size;
	unsigned char *file_data;
	const char *path;
	FILE *fp;
	int ret;

	if (dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0x27a, dev);
		return -1;
	}

	path = cfg_file_path[dev];
	fp = fopen(path, "rb");
	if (fp == NULL) {
		fp = open_file(path);
		if (fp == NULL)
			return -1;
	}

	fseek(fp, 0, SEEK_END);
	file_size = ftell(fp);
	if (file_size <= 0x200) {
		ak_print(10, 1, "[%s:%d] file_size too small", __func__, 0x289);
		ret = -1;
		goto close;
	}

	file_data = ak_mem_alloc_(10, file_size + 16, __FUNCTION__,
				  ak_get_os_timestamp());
	if (file_data == NULL) {
		ak_print(10, 1, "[%s:%d] calloc failed, size: %d\n", __func__,
			 0x291, file_size + 16);
		ret = -1;
		goto close;
	}

	rewind(fp);
	fread(file_data, 1, file_size, fp);

	/* Inlined helper, logged under its own name (check_file). */
	sensor_id = 0;
	vi_dev_get_sensor_id(dev, &sensor_id);
	ret = check_data(dev, mode, path, file_size, file_data, sensor_id,
			 isp_cfg_file_get_style_id(), &offset);
	if (ret != 0) {
		ak_print(10, 4, "[%s:%d] read sensor fail\n", "check_file",
			 0x1ba);
		if (mode == 0)
			isp_cfg_file_clear_path(dev);
		ret = -1;
	} else {
		memset(isp_cfg_file_name[dev], 0, 0x100);
		strcpy(isp_cfg_file_name[dev], path);
		ak_print(10, 4, "[%s:%d] check isp cfg: %s OK\n", "check_file",
			 0x1c4, isp_cfg_file_name[dev]);

		*size = file_size - offset;
		memcpy(data, file_data + offset, file_size - offset);
	}

	ak_mem_free(file_data);
close:
	fclose(fp);
	return ret;
}

int isp_cfg_file_store(int dev, const void *data, size_t size)
{
	int ret;

	(void)&cfg_file_path;	/* stock anchors the .bss accesses here */

	/* Signed test: a negative dev is not rejected. */
	if (dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0x2c4, dev);
		return -1;
	}
	if (data == NULL || size == 0) {
		ak_print(10, 1, "[%s:%d] param NULL!\n", __func__, 0x2c9);
		return -1;
	}

	if (isp_cfg_fp[dev] != NULL)
		fclose(isp_cfg_fp[dev]);

	remove(isp_cfg_file_name[dev]);
	isp_cfg_fp[dev] = fopen(isp_cfg_file_name[dev], "w+b");
	if (isp_cfg_fp[dev] == NULL) {
		/* Inlined helper, logged under its own name. */
		ak_print(10, 1, "[%s:%d] open %s failed, %s\n", "create_file",
			 0x4e, isp_cfg_file_name[dev], strerror(errno));
		ak_print(10, 1, "%s isp_cfg_fp open failed!\n", __func__);
		ret = -1;
	} else {
		fseek(isp_cfg_fp[dev], 0, SEEK_SET);
		if (fwrite(data, 1, size, isp_cfg_fp[dev]) != size) {
			/* Inlined helper, logged under its own name. */
			ak_print(10, 1, "%s isp_cfg_fp write failed!\n",
				 "write_data");
			ret = -1;
		} else {
			ret = 0;
		}
	}

	if (isp_cfg_fp[dev] != NULL) {
		fclose(isp_cfg_fp[dev]);
		isp_cfg_fp[dev] = NULL;
	}
	return ret;
}

/*
 * Copies the 0x200-byte head of subfile number index (counted in file order
 * from 0) of the loaded configuration file to headinfo. Returns 0 or -1.
 *
 * A negative dev is not rejected. The step to the next subfile is the word at
 * offset 0x24 of each head, used as stored in the file.
 *
 * Uncertain: the parameter name index and its signedness (the binary only
 * tests it for equality), and the real type behind headinfo.
 */
int isp_cfg_file_get_headinfo(int dev, unsigned int index, void *headinfo)
{
	unsigned int head[0x200 / 4];
	unsigned int offset;
	unsigned int i;
	const char *path;
	FILE *fp;
	int ret;

	memset(head, 0, 0x200);

	if (dev > 3) {
		ak_print(10, 1, "[%s:%d] dev:%d error!\n", __func__, 0x2ea, dev);
		return -1;
	}
	if (headinfo == NULL) {
		ak_print(10, 1, "[%s:%d] headinfo NULL!\n", __func__, 0x2ef);
		return -1;
	}

	path = isp_cfg_file_name[dev];
	fp = fopen(path, "rb");
	if (fp == NULL) {
		fp = open_file(path);
		if (fp == NULL)
			return -1;
	}

	offset = 0;
	for (i = 0; i < index; i++) {
		fseek(fp, offset, SEEK_SET);
		if (fread(head, 1, 0x200, fp) != 0x200) {
			ak_print(10, 1, "[%s:%d] read failed!\n", __func__,
				 0x2fb);
			ret = -1;
			goto close;
		}
		offset += head[0x24 / 4];
	}

	fseek(fp, offset, SEEK_SET);
	if (fread(headinfo, 1, 0x200, fp) != 0x200) {
		ak_print(10, 1, "[%s:%d] read failed!\n", __func__, 0x306);
		ret = -1;
	} else {
		ret = 0;
	}

close:
	fclose(fp);
	return ret;
}

