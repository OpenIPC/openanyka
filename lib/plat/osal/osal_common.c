// SPDX-License-Identifier: MIT
/* libplat_osal/osal_common.c: reconstructed from the machine code of Anyka's AK3918AV130
 * libplat_osal, which is published without its source.
 */
#include <dlfcn.h>
#include <stddef.h>
#include "ak_log.h"
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/select.h>
#include <sys/time.h>
#include <time.h>
#include "ak_common.h"
#include <fcntl.h>
#include <unistd.h>

static void call_iface_start(const char *library, const char *symbol, void *argument);
static unsigned int osal_get_chip_id_0001009c(void);
static void call_iface_stop(const char *library, const char *symbol);
void osal_sleep_ms(int milliseconds);
void osal_get_ostime(struct ak_timeval *tv);
int osal_settimeofday(const struct timeval *tv, const struct timezone *tz);
void osal_cb_flush_dcache(void);
void osal_ats_start(unsigned int port);
void osal_ats_stop(void);
void osal_its_start(unsigned int port);
void osal_its_stop(void);
int osal_setitimer(int which, const struct itimerval *new_value, struct itimerval *old_value);
unsigned int osal_get_chip_id(void);
int osal_open(const char *path, int flags);
int osal_get_mem_bank_num(void);
int osal_get_chip_type(void);

static unsigned int chip_id;
static unsigned char chip_id_init_flag;
static void call_iface_start(const char *library, const char *symbol,
			     void *argument);
static void call_iface_stop(const char *library, const char *symbol);
static unsigned int osal_get_chip_id_0001009c(void);
static const char uuid_path[11];
extern int osal_get_mem_bank_num(void);
extern int osal_uuid_open(const char *path);
extern int osal_uuid_close(void);
extern int osal_uuid_get_global_id(void *buf);
extern int osal_uuid_get_global_length(int *length);

/* SDK osal_common.o .bss and .rodata. */
static unsigned int chip_id;
static unsigned char chip_id_init_flag;
static const char uuid_path[] = "/dev/efuse";

static void call_iface_start(const char *library, const char *symbol,
		      void *argument)
{
	void *handle = dlopen(library, 1);
	void (*start_fn)(void *);
	const char *error;

	if (handle == NULL) {
		ak_print(3, 1, "Start server, but can't find file : %s\n", library);
		return;
	}
	(void)dlerror();
	start_fn = (void (*)(void *))dlsym(handle, symbol);
	error = dlerror();
	if (error == NULL) {
		start_fn(argument);
		return;
	}
	ak_print(3, 1, "Start server, but can't find interface : %s\n", symbol);
}

static unsigned int osal_get_chip_id_0001009c(void)
{
    char buffer[30];
    FILE *stream = popen("devmem 0x08000000", "r");

    if (!stream) {
        perror("popen failed");
        return UINT32_MAX;
    }
    memset(buffer, 0, sizeof(buffer));
    if (fgets(buffer, sizeof(buffer), stream)) {
        if (sscanf(buffer, "%x", &chip_id) == -1) {
            perror("sscanf failed");
            chip_id = UINT32_MAX;
            pclose(stream);
            return chip_id;
        }
        chip_id_init_flag = 1;
        if (chip_id != 0x20160101U) {
            pclose(stream);
            return chip_id;
        }
    }

    /* The first stream is left open on this path in the vendor code. */
    stream = popen("devmem 0x080003fc", "r");
    if (!stream) {
        perror("popen failed");
        return UINT32_MAX;
    }
    if (fgets(buffer, sizeof(buffer), stream)) {
        if (sscanf(buffer, "%x", &chip_id) == -1) {
            perror("sscanf failed");
            chip_id = UINT32_MAX;
        } else {
            chip_id_init_flag = 1;
            if (chip_id != UINT32_MAX && (chip_id >> 8) == 0x565735U) {
                pclose(stream);
                return chip_id;
            }
        }
        /* The vendor code closes this stream twice on this error path. */
        pclose(stream);
    }
    chip_id = UINT32_MAX;
    pclose(stream);
    return chip_id;
}

static void call_iface_stop(const char *library, const char *symbol)
{
	void *handle = dlopen(library, 1);
	void (*stop_fn)(void);
	const char *error;

	if (handle == NULL) {
		ak_print(3, 1, "Start server, but can't find file : %s\n", library);
		return;
	}
	(void)dlerror();
	stop_fn = (void (*)(void))dlsym(handle, symbol);
	error = dlerror();
	if (error == NULL) {
		stop_fn();
		return;
	}
	ak_print(3, 1, "Start server, but can't find interface : %s\n", symbol);
}

void osal_sleep_ms(int milliseconds)
{
	struct timeval timeout = {
		.tv_sec = 0,
		.tv_usec = (suseconds_t)(milliseconds * 1000),
	};

	(void)select(0, NULL, NULL, NULL, &timeout);
}

/*
 * The only SDK caller, void ak_get_ostime(struct ak_timeval *), tail-calls this
 * function. Stock leaves only the scratch low word of the division by 1000 in
 * r0, so there is no return value.
 */
void osal_get_ostime(struct ak_timeval *tv)
{
	struct timespec now = {0};

	if (tv == NULL)
		return;
	(void)clock_gettime(CLOCK_MONOTONIC, &now);
	tv->sec = now.tv_sec;
	tv->usec = now.tv_nsec / 1000;
}

int osal_settimeofday(const struct timeval *tv, const struct timezone *tz)
{
	return settimeofday(tv, tz);
}

void osal_cb_flush_dcache(void)
{
}

/*
 * No SDK header declares osal_ats_start(). The parameter name and type come from
 * ak_ats_start(unsigned int port) in ak_ats.h, which receives the value unchanged.
 * The void return type follows call_iface_start(): the binary tail-calls it, so
 * whatever it leaves in r0 is not a defined result.
 */
void osal_ats_start(unsigned int port)
{
	/* 1 selects the default port of the audio tool server. */
	if (port == 1)
		call_iface_start("/usr/lib/libapp_ats.so", "ak_ats_start",
				 (void *)(uintptr_t)8012);
	else
		call_iface_start("/usr/lib/libapp_ats.so", "ak_ats_start",
				 (void *)(uintptr_t)port);
}

void osal_ats_stop(void)
{
	call_iface_stop("/usr/lib/libapp_ats.so", "ak_ats_stop");
}

/*
 * No SDK header declares osal_its_start(). The parameter name and type come from
 * ak_its_start(unsigned int port) in ak_its.h, which receives the value unchanged.
 * The void return type follows call_iface_start(): the binary tail-calls it, so
 * whatever it leaves in r0 is not a defined result.
 */
void osal_its_start(unsigned int port)
{
	/* 1 selects the default port of the ISP tool server. */
	if (port == 1)
		call_iface_start("/usr/lib/libapp_its.so", "ak_its_start",
				 (void *)(uintptr_t)8765);
	else
		call_iface_start("/usr/lib/libapp_its.so", "ak_its_start",
				 (void *)(uintptr_t)port);
}

void osal_its_stop(void)
{
	call_iface_stop("/usr/lib/libapp_its.so", "ak_its_stop");
}

int osal_setitimer(int which, const struct itimerval *new_value,
		   struct itimerval *old_value)
{
	return setitimer(which, new_value, old_value);
}

unsigned int osal_get_chip_id(void)
{
    if (chip_id_init_flag == 1)
        return chip_id;

    return osal_get_chip_id_0001009c();
}

int osal_open(const char *path, int flags)
{
	int fd = open(path, flags);

	if (fd < 0)
		return fd;
	if (fcntl(fd, F_SETFD, FD_CLOEXEC) < 0) {
		close(fd);
		return -1;
	}
	return fd;
}

int osal_get_mem_bank_num(void)
{
    unsigned int value = 0xffffffffU;
    char buf[30];
    FILE *pipe = popen("devmem 0x21000000", "r");
    int count;

    if (!pipe) {
        ak_print(3, 1, "popen failed");
        return -1;
    }
    memset(buf, 0, sizeof(buf));
    if (!fgets(buf, sizeof(buf), pipe)) {
        pclose(pipe);
        return -1;
    }
    if (sscanf(buf, "%x", &value) == -1) {
        ak_print(3, 1, "sscanf failed");
        pclose(pipe);
        return -1;
    }
    pclose(pipe);
    count = (value & 0x200) ? 8 : 4;
    ak_print(3, 6, "mem bank num = %d\n", count);
    return count;
}

/*
 * Return a chip type number (1..26), or 0 when the chip is unknown or its
 * global ID cannot be read. No SDK header names these numbers, so they are
 * kept as literals. Byte 5 of the global ID selects the variant.
 *
 * osal_uuid_get_global_id() copies as many bytes as the efuse driver reports,
 * without knowing the size of this 32-byte buffer (vendor behaviour).
 */
int osal_get_chip_type(void)
{
	unsigned int id;
	unsigned int family;
	unsigned int match;
	unsigned int flag;
	unsigned char global_id[32];
	int length;
	int id_ret;
	int length_ret;
	int bank_num;

	if (chip_id_init_flag == 1)
		id = chip_id;
	else
		id = osal_get_chip_id_0001009c();

	if (id == 0x00201502U)
		return 1;
	if (id == 0x00201601U)
		return 2;

	if (id == 0x20160101U) {
		length = -1;
		memset(global_id, 0, sizeof(global_id));
		if (osal_uuid_open(uuid_path) != 0) {
			ak_print(3, 1, " ak_uuid_open failed\n");
			return 0;
		}
		id_ret = osal_uuid_get_global_id(global_id);
		length_ret = osal_uuid_get_global_length(&length);
		ak_print(3, 6, "global length= %d\n", length);
		osal_uuid_close();
		if (id_ret != 0 || length_ret != 0) {
			ak_print(3, 1, "get global id failed");
			return 0;
		}

		match = (global_id[5] >> 2) & 0xf;
		ak_print(3, 6, "match = %d\n", match);
		switch (match) {
		case 5:
			return 5;
		case 6:
			return 7;
		case 7:
			return 6;
		case 8:
			return 4;
		case 9:
			return 8;
		case 11:
			return 3;
		default:
			return 0;
		}
	}

	family = id >> 8;

	if (family == 0x535335U) {
		length = -1;
		memset(global_id, 0, sizeof(global_id));
		if (osal_uuid_open(uuid_path) != 0) {
			ak_print(3, 1, "ak_uuid_open failed");
			return 0;
		}
		id_ret = osal_uuid_get_global_id(global_id);
		length_ret = osal_uuid_get_global_length(&length);
		ak_print(3, 6, "global length= %d\n", length);
		osal_uuid_close();
		if (id_ret != 0 || length_ret != 0) {
			ak_print(3, 1, "get global id failed");
			return 0;
		}

		match = global_id[5] & 0xf;
		flag = id & 0x1;
		ak_print(3, 6, "match = %d, chip_id & 0x1 = %d\n", match, flag);
		switch (match) {
		case 1:
			return flag ? 18 : 13;
		case 2:
			return flag ? 19 : 14;
		case 3:
			return flag ? 17 : 12;
		case 4:
			bank_num = osal_get_mem_bank_num();
			if (bank_num == 8)
				return flag ? 15 : 10;
			if (bank_num == 4)
				return flag ? 16 : 11;
			ak_print(3, 1, "get_mem_bank_num failed");
			return 0;
		default:
			return 0;
		}
	}

	if (family == 0x535637U) {
		length = -1;
		memset(global_id, 0, sizeof(global_id));
		if (osal_uuid_open(uuid_path) != 0) {
			ak_print(3, 1, "ak_uuid_open failed");
			return 0;
		}
		id_ret = osal_uuid_get_global_id(global_id);
		length_ret = osal_uuid_get_global_length(&length);
		ak_print(3, 6, "global length= %d\n", length);
		osal_uuid_close();
		if (id_ret != 0 || length_ret != 0) {
			ak_print(3, 1, "get global id failed");
			return 0;
		}

		match = global_id[5] & 0xf;
		ak_print(3, 6, "match = %d\n", match);
		if (match == 1)
			return 22;
		if (match == 2)
			return 23;
		return 0;
	}

	if (id == 0x20190200U)
		return 20;
	if (family == 0x535434U)
		return 9;
	if (id == 0x00201702U)
		return 21;

	if (family == 0x565735U) {
		length = -1;
		memset(global_id, 0, sizeof(global_id));
		if (osal_uuid_open(uuid_path) != 0) {
			ak_print(3, 1, "ak_uuid_open failed");
			return 0;
		}
		id_ret = osal_uuid_get_global_id(global_id);
		length_ret = osal_uuid_get_global_length(&length);
		ak_print(3, 6, "global length= %d\n", length);
		osal_uuid_close();
		if (id_ret != 0 || length_ret != 0) {
			ak_print(3, 1, "get global id failed");
			return 0;
		}

		match = global_id[5] & 0xf;
		ak_print(3, 6, "match = %d, chip_id & 0x2 = %d\n", match, id & 0x2);
		if (match == 2)
			return 25;
		if (match == 3)
			return 26;
		if (match == 1)
			return 24;
		return 0;
	}

	ak_print(3, 1, "Error: unknown chip id, please check!\n");
	return 0;
}

