// SPDX-License-Identifier: MIT
/* libakaudiofilter/sd_buffer.c: reconstructed from the machine code of Anyka's AK3918AV130
 * libakaudiofilter, which is published without its source.
 */
#include <stdint.h>
#include <string.h>

int sdbuf_init__1_2(int *buf, int size, void **cb);
void sdbuf_destroy__1_2(int *buf, void **cb);
int sdbuf_get_dataLen__1_2(int *buf);
int sdbuf_get_freeLen__1_2(int *buf);
int sdbuf_clear__1_2(uint32_t *buf);
int sdbuf_check_freeInfo__1_2(int *buf, void *info);
int sdbuf_update_wp__1_2(int *buf, int len);
int sdbuf_update_rp__1_2(int *buf, int len);
int sdbuf_fill__1_2(int *buf, void *src, int len, int flag);
int sdbuf_fill_zeros__1_2(int *buf, int len, int flag);
void *sdbuf_get_continuous_read_ptr__1_2(int *buf, int *len);
int sdbuf_copy__1_2(int *buf, void *dst, int len, int flag);
int sdbuf_read__1_2(int *buf, void *dst, int len, int flag);

extern int sdbuf_get_dataLen__1_2(int *buf);
extern int sdbuf_get_freeLen__1_2(int *buf);
extern int sdbuf_check_freeInfo__1_2(int *buf, void *info);
extern int sdbuf_update_wp__1_2(int *buf, int len);
extern int sdbuf_copy__1_2(int *buf, void *dst, int len, int flag);
extern int sdbuf_update_rp__1_2(int *buf, int len);

int sdbuf_init__1_2(int *buf, int size, void **cb)
{
	void *data;

	data = ((void *(*)(int))cb[0])(size);
	buf[3] = (int)data;
	if (data != 0) {
		buf[2] = size;
		buf[1] = 0;
		buf[0] = 0;
		return 1;
	}
	return 0;
}

void sdbuf_destroy__1_2(int *buf, void **cb)
{
	if (buf[3] == 0)
		return;
	((void (*)(void *))cb[1])((void *)buf[3]);
	buf[3] = 0;
	buf[2] = 0;
	buf[1] = 0;
	buf[0] = 0;
}

int sdbuf_get_dataLen__1_2(int *buf)
{
	int len = buf[1] - buf[0];

	if (len < 0)
		len += buf[2];
	return len;
}

int sdbuf_get_freeLen__1_2(int *buf)
{
	if (buf[3] == 0)
		return 0;
	return (buf[2] - 1) - sdbuf_get_dataLen__1_2(buf);
}

int sdbuf_clear__1_2(uint32_t *buf)
{
    buf[1] = 0;
    buf[0] = 0;
    return 1;
}

int sdbuf_check_freeInfo__1_2(int *buf, void *info)
{
	int *out = info;
	int data;
	int size;
	int free_len;
	int first;

	data = buf[3];
	size = buf[2];
	free_len = sdbuf_get_freeLen__1_2(buf);
	if (free_len == 0) {
		out[1] = 0;
		out[3] = 0;
		return 0;
	}
	out[0] = data + buf[1];
	first = size - buf[1];
	if (free_len < first)
		first = free_len;
	out[1] = first;
	free_len = free_len - first;
	if (free_len != 0) {
		out[2] = data;
		out[3] = free_len;
		return 2;
	}
	out[3] = 0;
	return 1;
}

int sdbuf_update_wp__1_2(int *buf, int len)
{
	unsigned int wp;
	unsigned int size;

	wp = (unsigned int)buf[1];
	size = (unsigned int)buf[2];
	/* stock calls get_freeLen and discards the result */
	(void)sdbuf_get_freeLen__1_2(buf);
	if (buf[3] != 0) {
		wp = wp + (unsigned int)len;
		if (size <= wp)
			wp = wp - size;
		buf[1] = (int)wp;
	}
	return 1;
}

int sdbuf_update_rp__1_2(int *buf, int len)
{
	unsigned int rp;

	rp = (unsigned int)buf[0];
	/* stock calls get_dataLen and discards the result */
	(void)sdbuf_get_dataLen__1_2(buf);
	rp = rp + (unsigned int)len;
	if (rp >= (unsigned int)buf[2])
		rp = rp - (unsigned int)buf[2];
	buf[0] = (int)rp;
	return 1;
}

int sdbuf_fill__1_2(int *buf, void *src, int len, int flag)
{
	int free_len;
	int first;
	int second;
	int remain;
	void *info[4];

	free_len = sdbuf_get_freeLen__1_2(buf);
	if (flag != 0 && free_len < len)
		return 0;
	if (free_len < len)
		len = free_len;
	if (len == 0) {
		first = 0;
		second = 0;
	} else {
		sdbuf_check_freeInfo__1_2(buf, info);
		first = (int)info[1];
		if (len < first)
			first = len;
		memcpy(info[0], src, (size_t)first);
		remain = len - first;
		if (remain == 0) {
			second = 0;
		} else {
			second = (int)info[3];
			if (remain < second)
				second = remain;
			memcpy(info[2], (char *)src + first, (size_t)second);
		}
	}
	len = first + second;
	sdbuf_update_wp__1_2(buf, len);
	return len;
}

int sdbuf_fill_zeros__1_2(int *buf, int len, int flag)
{
	int free_len;
	int first;
	int second;
	int remain;
	void *info[4];

	free_len = sdbuf_get_freeLen__1_2(buf);
	if (flag != 0 && free_len < len)
		return 0;
	if (free_len < len)
		len = free_len;
	if (len == 0) {
		first = 0;
		second = 0;
	} else {
		sdbuf_check_freeInfo__1_2(buf, info);
		first = (int)info[1];
		if (len < first)
			first = len;
		memset(info[0], 0, (size_t)first);
		remain = len - first;
		if (remain == 0) {
			second = 0;
		} else {
			second = (int)info[3];
			if (remain < second)
				second = remain;
			memset(info[2], 0, (size_t)second);
		}
	}
	len = first + second;
	sdbuf_update_wp__1_2(buf, len);
	return len;
}

void *sdbuf_get_continuous_read_ptr__1_2(int *buf, int *len)
{
	unsigned int rp = (unsigned int)buf[0];
	unsigned int end = (unsigned int)buf[1];

	if (rp > end)
		end = (unsigned int)buf[2];
	*len = (int)(end - rp);
	if (*len == 0)
		return 0;
	return (char *)buf[3] + rp;
}

int sdbuf_copy__1_2(int *buf, void *dst, int len, int flag)
{
	int rp;
	int wp;
	int data_len;
	int copy_len;
	int contig;
	int first;
	int second;

	rp = buf[0];
	wp = buf[1];
	data_len = sdbuf_get_dataLen__1_2(buf);
	if (flag != 0 && data_len < len)
		return 0;
	if (data_len < len)
		copy_len = data_len;
	else
		copy_len = len;
	if ((unsigned int)rp <= (unsigned int)wp)
		contig = wp - rp;
	else
		contig = buf[2] - rp;
	if (contig < copy_len)
		first = contig;
	else
		first = copy_len;
	if (first == 0) {
		second = 0;
	} else {
		memcpy(dst, (char *)buf[3] + rp, (size_t)first);
		second = copy_len - first;
		if (second >= wp)
			second = wp;
		if (second != 0)
			memcpy((char *)dst + first, (void *)buf[3],
			       (size_t)second);
	}
	return first + second;
}

int sdbuf_read__1_2(int *buf, void *dst, int len, int flag)
{
	int n;

	n = sdbuf_copy__1_2(buf, dst, len, flag);
	sdbuf_update_rp__1_2(buf, n);
	return n;
}

