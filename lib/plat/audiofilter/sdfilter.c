// SPDX-License-Identifier: MIT
/* libakaudiofilter/sdfilter.c: reconstructed from the machine code of Anyka's AK3918AV130
 * libakaudiofilter, which is published without its source.
 */
#include <stdint.h>
#include <string.h>
#include <fcntl.h>
#include <stdio.h>
#include <sys/mman.h>
#include <unistd.h>

struct filter_entry {
	int type;
	void *login;
	struct filter_entry *next;
};

static int check_filter_version(const char *strVersion);
static int get_filter_param(void *filter, void *info);
void _SD_Filter_SetDebugZones(uint32_t debugZones);
struct filter_entry *search_filter_entry(int type);
int _ff9ca706c7(int filter_type, void *log_info);
void sd_filter_delete_entries(void);
char *_SD_GetAudioFilterVersionInfo(void);
int _SD_CheckAudioFilterVersion(void *filter_input);
int sd_filter_get_param_size(int type);
static int set_filter_param(void *filter, void *info);
unsigned int _SD_Filter_GetType(void *audio_filter);
void *get_filter_type_logInfo(int type);
void sd_filter_spawn(void *src, void *dst);
void *_lol010(void *info);
const char *_SD_Filter_GetName(void *audio_filter);
void *sd_filter_get_input_pcm(void *filter, int size);
void *sd_filter_get_input_frame(void *filter);
void sd_filter_set_pcm_padding(void *filter, int padding);
int sd_filter_init_input_frame_buffer(void *filter, int size);
int _lolOlO(void *filter);
void *_lo1OlO(void *info);
void *_SD_Filter_Open(void *filter_input);
int _lo1O1O(void *filter);
int _SD_Filter_Close(void *audio_filter);
int _SD_Filter_SetParam(void *audio_filter, void *info);
int _SD_Filter_GetParam(void *audio_filter, void *info);
int _SD_Filter_IOControl(void *audio_filter, void *param);
int _SD_Filter_SetVolume(void *audio_filter, unsigned short volume);
int _SD_Filter_SetVolumeDB(void *audio_filter, int vol_dB);
int _SD_Filter_GetDataSize(void *audio_filter);
void _SD_Filter_Reset_Internal(void *audio_filter);
int _SD_Filter_Control(void *audio_filter, void *audio_filter_buf);
int _SD_Filter_Reset(void *audio_filter);

extern uintptr_t **g_sdlib_cb_V2_2;
extern const char STR_CHECK_VERSION_FAIL_V2_2[];
extern uint32_t sdfilter_global_zone_mask;
static struct filter_entry _filter_entry_unknow;
static int check_filter_version(const char *strVersion);
extern struct filter_entry *search_filter_entry(int type);
extern const char STR_API_CHECK_FAIL_V2_2[];
extern const char STR_PRIVATELEN_NOT_SET_V2_2[];
extern const char STR_MALLOC_FAIL_V2_2[];
extern int sd_filter_get_param_size(int type);
extern void *get_filter_type_logInfo(int type);
static int set_filter_param(void *filter, void *info);
extern int sdbuf_init__1_2(int *buf, int size, void **cb);
extern void *sd_frame_in_get_rp_1_2(void *frame, int nbytes, void **cb);
extern int sd_frame_in_update_rp_1_2(void *frame, int len);
extern void *sd_filter_get_input_pcm(void *filter, int size);
extern const char *_SD_Filter_GetName(void *audio_filter);
extern void sdbuf_destroy__1_2(int *buf, void **cb);
extern void sd_filter_set_pcm_padding(void *filter, int padding);
extern void *_lol010(void *info);
static int get_filter_param(void *filter, void *info);
extern int _lolOlO(void *filter);
extern const char STR_CHECK_CHIPID_FAIL_V2_2[];
extern const char STR_VERSION_DIFFERENT_V2_2[];
extern const char STR_LOGIN_FAIL_V2_2[];
extern const char STR_STRUCT_NOT_MEMSET_V2_2[];
extern int sd_update_global_cb_V2_2(uintptr_t *cb);
extern void *_lo1OlO(void *info);
extern const char STR_API_LOCK_FAIL_V2_2[];
extern int _lo1O1O(void *filter);
extern int _SD_Filter_IOControl(void *audio_filter, void *param);
extern void _SD_Filter_Reset_Internal(void *audio_filter);

/* SDK sdfilter.o: data, in the stock object's order */
static struct filter_entry _filter_entry_unknow;
uint32_t sdfilter_global_zone_mask = 455;

static int check_filter_version(const char *strVersion)
{
	int minor;
	void (*printf_cb)(const char *, ...);

	if (strcmp(strVersion, "AudioFilter Version V2.03.08") == 0)
		return 0;
	minor = (strVersion[26] - '0') * 10 + (strVersion[27] - '0');
	if (memcmp(strVersion, "AudioFilter Version V2.03.08", 26) == 0 &&
	    minor >= 0)
		return 1;
	printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
	printf_cb(STR_CHECK_VERSION_FAIL_V2_2, strVersion,
		  "AudioFilter Version V2.03.08");
	return -1;
}

static int get_filter_param(void *filter, void *info)
{
	char *src = filter;
	char *dst = info;
	uint32_t private_size;

	*(uint32_t *)(dst + 0) = *(uint32_t *)(src + 0xc);
	*(uint32_t *)(dst + 4) = *(uint32_t *)(src + 0x10);
	*(uint16_t *)(dst + 8) = *(uint16_t *)(src + 0x14);
	*(uint16_t *)(dst + 10) = *(uint16_t *)(src + 0x16);
	private_size = *(uint32_t *)(src + 0x1c);
	*(uint32_t *)(dst + 16) = private_size;
	memcpy(dst + 20, *(void **)(src + 0x18), private_size);
	return 1;
}

void _SD_Filter_SetDebugZones(uint32_t debugZones)
{
	void (*printf_cb)(const char *, ...) =
		(void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];

	if (printf_cb != 0)
		printf_cb("## _SD_Filter_SetDebugZones 0x%x\n", debugZones);
	sdfilter_global_zone_mask = debugZones;
}

struct filter_entry *search_filter_entry(int type)
{
	struct filter_entry *cur = &_filter_entry_unknow;
	struct filter_entry *next;

	for (;;) {
		next = cur->next;
		if (next == 0)
			return cur;
		cur = next;
		if (cur->type == type)
			return cur;
	}
}

int _ff9ca706c7(int filter_type, void *log_info)
{
	const char *strVersion;
	struct filter_entry *entry;
	struct filter_entry *node;
	void *(*malloc_cb)(unsigned int);

	strVersion = *(const char **)((char *)log_info + 0x20);
	if (strVersion != 0 && check_filter_version(strVersion) < 0)
		return 0;
	entry = search_filter_entry(filter_type);
	if (entry->type == filter_type) {
		entry->login = log_info;
		return 1;
	}
	malloc_cb = (void *(*)(unsigned int))((uintptr_t *)g_sdlib_cb_V2_2)[0];
	node = malloc_cb(12);
	node->type = filter_type;
	node->login = log_info;
	node->next = 0;
	entry->next = node;
	return 1;
}

void sd_filter_delete_entries(void)
{
	struct filter_entry *cur = &_filter_entry_unknow;
	struct filter_entry *next;
	void (*free_cb)(void *);

	do {
		next = cur->next;
		if (cur->type != 0) {
			free_cb = (void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[1];
			free_cb(cur);
		}
		cur = next;
	} while (cur != 0);
}

char *_SD_GetAudioFilterVersionInfo(void)
{
	return "AudioFilter Version V2.03.08";
}

int _SD_CheckAudioFilterVersion(void *filter_input)
{
	void (*printf_cb)(const char *, ...);
	const char *strVersion;
	int ret;

	if (filter_input == 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2, "_SD_CheckAudioFilterVersion",
			  "filter_input");
		return 0;
	}
	strVersion = *(const char **)filter_input;
	if (strVersion == 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2, "_SD_CheckAudioFilterVersion",
			  "filter_input->strVersion");
		return 0;
	}
	ret = check_filter_version(strVersion);
	return ret >= 0;
}

int sd_filter_get_param_size(int type)
{
	struct filter_entry *entry;

	entry = search_filter_entry(type);
	if (type == entry->type)
		return *(int *)((char *)entry->login + 0x14);
	return -1;
}

static int set_filter_param(void *filter, void *info)
{
	char *dst = filter;
	char *src = info;
	int expected;
	int private_size;
	void *(*malloc_cb)(unsigned int);
	void (*printf_cb)(const char *, ...);
	void *buf;

	*(uint32_t *)(dst + 0xc) = *(uint32_t *)(src + 0);
	*(uint32_t *)(dst + 0x10) = *(uint32_t *)(src + 4);
	*(uint16_t *)(dst + 0x14) = *(uint16_t *)(src + 8);
	*(uint16_t *)(dst + 0x16) = *(uint16_t *)(src + 10);

	expected = sd_filter_get_param_size(*(int *)src);
	private_size = *(int *)(src + 16);
	if (expected < 0) {
		expected = private_size;
	} else if (private_size != expected) {
		if (private_size == 0) {
			if ((sdfilter_global_zone_mask & 2) != 0) {
				printf_cb = (void (*)(const char *, ...))
					((uintptr_t *)g_sdlib_cb_V2_2)[2];
				printf_cb(STR_PRIVATELEN_NOT_SET_V2_2);
			}
		} else {
			if ((sdfilter_global_zone_mask & 2) != 0) {
				printf_cb = (void (*)(const char *, ...))
					((uintptr_t *)g_sdlib_cb_V2_2)[2];
				printf_cb("## WARN: m_PrivateSize not match: (%d -> %d)\n",
					  expected, private_size);
			}
			expected = private_size;
		}
	}

	if (expected == 0)
		return 1;

	if (*(void **)(dst + 0x18) == 0) {
		malloc_cb = (void *(*)(unsigned int))((uintptr_t *)g_sdlib_cb_V2_2)[0];
		buf = malloc_cb((unsigned int)expected);
		*(void **)(dst + 0x18) = buf;
		if (buf == 0) {
			if ((sdfilter_global_zone_mask & 1) == 0)
				return 0;
			printf_cb = (void (*)(const char *, ...))
				((uintptr_t *)g_sdlib_cb_V2_2)[2];
			printf_cb(STR_MALLOC_FAIL_V2_2, "private param");
			return 0;
		}
		*(int *)(dst + 0x1c) = expected;
	}

	memcpy(*(void **)(dst + 0x18), src + 20, (unsigned int)expected);
	return 1;
}

unsigned int _SD_Filter_GetType(void *audio_filter)
{
	void (*printf_cb)(const char *, ...) =
		(void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];

	if (audio_filter == 0) {
		printf_cb(STR_API_CHECK_FAIL_V2_2, "_SD_Filter_GetType", "audio_filter");
		return 0;
	}
	return *(unsigned int *)((char *)audio_filter + 0xc);
}

void *get_filter_type_logInfo(int type)
{
	struct filter_entry *entry;

	entry = search_filter_entry(type);
	if (type == entry->type)
		return entry->login;
	return 0;
}

void sd_filter_spawn(void *src, void *dst)
{
	char *in = src;
	char *out = dst;
	uint32_t private_size;

	memset(out, 0, 0x104);
	*(uint32_t *)(out + 0x14) = *(uint32_t *)(in + 0);
	*(uint32_t *)(out + 0x18) = *(uint32_t *)(in + 4);
	*(uint32_t *)(out + 0x1c) = *(uint32_t *)(in + 8);
	*(uint32_t *)(out + 0x20) = *(uint32_t *)(in + 0xc);
	*(uint32_t *)(out + 0x24) = *(uint32_t *)(in + 0x10);
	*(uint16_t *)(out + 0x28) = *(uint16_t *)(in + 0x14);
	*(uint16_t *)(out + 0x2a) = *(uint16_t *)(in + 0x16);
	private_size = *(uint32_t *)(in + 0x1c);
	*(uint32_t *)(out + 0x30) = private_size;
	if (private_size != 0)
		memcpy(out + 0x34, *(void **)(in + 0x18), private_size);
	*(void **)(out + 0x100) = get_filter_type_logInfo(*(int *)(in + 0xc));
}

void *_lol010(void *info)
{
	void *(*malloc_cb)(unsigned int);
	void (*free_cb)(void *);
	void *filter;

	malloc_cb = (void *(*)(unsigned int))((uintptr_t *)g_sdlib_cb_V2_2)[0];
	filter = malloc_cb(0x54);
	if (filter == 0)
		return 0;
	memset(filter, 0, 0x54);
	*(uint32_t *)filter = *(uint32_t *)((char *)info + 0x14);
	*(uint32_t *)((char *)filter + 4) = *(uint32_t *)((char *)info + 0x18);
	*(uint32_t *)((char *)filter + 8) = *(uint32_t *)((char *)info + 0x1c);
	if (set_filter_param(filter, (char *)info + 0x20) == 0) {
		free_cb = (void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[1];
		free_cb(filter);
		return 0;
	}
	return filter;
}

const char *_SD_Filter_GetName(void *audio_filter)
{
	void (*printf_cb)(const char *, ...);
	void *log_info;
	const char *name;

	if (audio_filter == 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2, "_SD_Filter_GetName",
			  "audio_filter");
		return 0;
	}
	log_info = get_filter_type_logInfo(*(int *)((char *)audio_filter + 0xc));
	if (log_info == 0)
		return "null";
	name = *(const char **)((char *)log_info + 0x18);
	if (name == 0)
		return "no name";
	return name;
}

void *sd_filter_get_input_pcm(void *filter, int size)
{
	void *frame;
	int *pcm;
	int *cache;
	int *main_buf;
	void *ptr;
	int avail;
	int pad;

	frame = *(void **)((char *)filter + 0x44);
	pcm = *(int **)((char *)filter + 0x38);
	cache = *((int **)frame + 1);
	main_buf = *(int **)frame;
	main_buf[3] = pcm[0];
	main_buf = *(int **)frame;
	main_buf[2] = pcm[1];
	main_buf = *(int **)frame;
	main_buf[0] = 0;
	main_buf = *(int **)frame;
	main_buf[1] = main_buf[2];

	if (*((unsigned char *)filter + 0x3f) != 0 && cache[3] == 0 &&
	    *(int *)((char *)filter + 0x48) > 0) {
		if (sdbuf_init__1_2(cache, *(int *)((char *)filter + 0x4c),
				    (void **)g_sdlib_cb_V2_2) == 0) {
			if ((sdfilter_global_zone_mask & 1) != 0) {
				((void (*)(const char *, const char *))
					 ((uintptr_t *)g_sdlib_cb_V2_2)[2])(
					STR_MALLOC_FAIL_V2_2, "frame");
			}
			return 0;
		}
	}

	ptr = sd_frame_in_get_rp_1_2(frame, size, (void **)g_sdlib_cb_V2_2);
	if (ptr == 0) {
		if (*((unsigned char *)filter + 0x3f) != 0) {
			avail = cache[1] - cache[0];
			if (avail > 0 ||
			    *(int *)((char *)filter + 0x50) <
				    *(int *)((char *)filter + 0x4c)) {
				pad = size - avail;
				memset((char *)cache[3] + cache[1], 0, pad);
				ptr = (char *)cache[3] + cache[0];
				cache[0] = 0;
				cache[1] = 0;
				*(int *)((char *)filter + 0x50) =
					*(int *)((char *)filter + 0x50) + pad;
			}
		}
	} else {
		sd_frame_in_update_rp_1_2(frame, size);
	}

	main_buf = *(int **)frame;
	pcm[0] = main_buf[3] + main_buf[0];
	main_buf = *(int **)frame;
	pcm[1] = main_buf[1] - main_buf[0];
	main_buf = *(int **)frame;
	main_buf[3] = 0;
	main_buf = *(int **)frame;
	main_buf[2] = 0;
	main_buf = *(int **)frame;
	main_buf[0] = 0;
	main_buf = *(int **)frame;
	main_buf[1] = 0;
	return ptr;
}

void *sd_filter_get_input_frame(void *filter)
{
	return sd_filter_get_input_pcm(filter, *(int *)((char *)filter + 0x48));
}

void sd_filter_set_pcm_padding(void *filter, int padding)
{
    *(int *)((char *)filter + 0x4c) = padding;
}

int sd_filter_init_input_frame_buffer(void *filter, int size)
{
	void *(*malloc_cb)(unsigned int);
	void (*printf_cb)(const char *, ...);
	void **fib;
	int *frame;

	fib = *(void ***)((char *)filter + 0x44);
	if (fib == 0) {
		malloc_cb = (void *(*)(unsigned int))((uintptr_t *)g_sdlib_cb_V2_2)[0];
		fib = malloc_cb(12);
		if (fib == 0) {
			if ((sdfilter_global_zone_mask & 1) == 0)
				return 0;
			printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
			printf_cb(STR_MALLOC_FAIL_V2_2, "fib");
			return 0;
		}
		memset(fib, 0, 12);
		*(void ***)((char *)filter + 0x44) = fib;
		malloc_cb = (void *(*)(unsigned int))((uintptr_t *)g_sdlib_cb_V2_2)[0];
		fib[0] = malloc_cb(16);
		if (fib[0] == 0) {
			if ((sdfilter_global_zone_mask & 1) == 0)
				return 0;
			printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
			printf_cb(STR_MALLOC_FAIL_V2_2, "fib.io_buf");
			return 0;
		}
		memset(fib[0], 0, 16);
		malloc_cb = (void *(*)(unsigned int))((uintptr_t *)g_sdlib_cb_V2_2)[0];
		fib[1] = malloc_cb(16);
		if (fib[1] == 0) {
			if ((sdfilter_global_zone_mask & 1) == 0)
				return 0;
			printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
			printf_cb(STR_MALLOC_FAIL_V2_2, "fib.frame");
			return 0;
		}
		memset(fib[1], 0, 16);
	}
	frame = fib[1];
	if (frame[3] != 0 && *(int *)((char *)filter + 0x48) < size) {
		if ((sdfilter_global_zone_mask & 4) != 0) {
			printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
			printf_cb("## filter (%s %p) change input frame buffer size: %d->%dB\n",
				  _SD_Filter_GetName(filter), filter,
				  *(int *)((char *)filter + 0x48), size);
		}
		sdbuf_destroy__1_2(frame, (void **)g_sdlib_cb_V2_2);
	}
	*(int *)((char *)filter + 0x48) = size;
	if (*(int *)((char *)filter + 0x4c) == 0)
		sd_filter_set_pcm_padding(filter, size);
	return 1;
}

int _lolOlO(void *filter)
{
	void (*free_cb)(void *) =
		(void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[1];
	void *private_param = *(void **)((char *)filter + 0x18);

	if (private_param != 0)
		free_cb(private_param);
	free_cb = (void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[1];
	free_cb(filter);
	return 1;
}

void *_lo1OlO(void *info)
{
	void (*printf_cb)(const char *, ...);
	void *login;
	void *filter;
	int (*open_cb)(void *);
	int opened;

	login = *(void **)((char *)info + 0x100);
	filter = _lol010(info);
	if (filter == 0)
		return 0;
	memcpy((char *)filter + 0x24, login, 0x14);
	open_cb = *(int (**)(void *))((char *)filter + 0x24);
	if (open_cb != 0) {
		opened = open_cb(filter);
		get_filter_param(filter, (char *)info + 0x20);
		if (opened == 0) {
			if ((sdfilter_global_zone_mask & 1) != 0) {
				printf_cb = (void (*)(const char *, ...))
					((uintptr_t *)g_sdlib_cb_V2_2)[2];
				printf_cb("## filter open failed\n");
			}
			_lolOlO(filter);
			return 0;
		}
	}
	if ((sdfilter_global_zone_mask & 0x20) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## open filter %s\n", _SD_Filter_GetName(filter));
	}
	return filter;
}

void *_SD_Filter_Open(void *filter_input)
{
	void (*printf_cb)(const char *, ...);
	char *in = filter_input;
	void *log_info;
	const char *name;
	const char *extra;
	const char *mod_version;
	char msg[120];
	char *end;
	int fd;
	void *map;
	uint32_t chip;
	void *handle;

	if (filter_input == 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2, "_SD_Filter_Open",
			  "filter_input");
		return 0;
	}
	if (*(const char **)in == 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2, "_SD_Filter_Open",
			  "filter_input->strVersion");
		return 0;
	}
	if (sd_update_global_cb_V2_2((uintptr_t *)(in + 4)) == 0)
		return 0;
	if (check_filter_version(*(const char **)in) < 0)
		return 0;

	fd = open("/dev/mem", 0);
	if (fd <= 0) {
		/* stock treats fd 0 as failure as well as a negative fd */
		if ((sdfilter_global_zone_mask & 1) != 0) {
			printf_cb = (void (*)(const char *, ...))
				((uintptr_t *)g_sdlib_cb_V2_2)[2];
			printf_cb("open(/dev/mem) failed.\n");
		}
	} else {
		map = mmap(0, 0x1000, 1, 1, fd, 0x08000000);
		/* stock: mmap result is not checked */
		chip = *(uint32_t *)map;
		close(fd);
		munmap(map, 0x1000);
		if ((chip & 0xffffff00) == 0x20160100 &&
		    (int)(int16_t)0x1234 * (int)(int16_t)0x4321 == 0x04c5f4b4)
			goto chip_ok;
	}
	printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
	printf_cb(STR_CHECK_CHIPID_FAIL_V2_2, 0);
	return 0;

chip_ok:
	log_info = *(void **)(in + 0x100);
	if (log_info == 0) {
		log_info = get_filter_type_logInfo(*(int *)(in + 0x20));
		*(void **)(in + 0x100) = log_info;
	}

	memset(msg, 0, 0x78);
	sprintf(msg, "## -- %s, type: %d", "AudioFilter Version V2.03.08",
		*(int *)(in + 0x20));
	end = msg;
	if (*end != 0) {
		do {
			end++;
		} while (*end != 0);
	}

	if (log_info == 0) {
		sprintf(end, " (NOT LOGIN)");
		if (*end != 0) {
			do {
				end++;
			} while (*end != 0);
		}
		sprintf(end, " --\n");
		if ((sdfilter_global_zone_mask & 0x40) != 0) {
			printf_cb = (void (*)(const char *, ...))
				((uintptr_t *)g_sdlib_cb_V2_2)[2];
			printf_cb(msg);
		}
	} else {
		name = *(const char **)((char *)log_info + 0x18);
		if (name != 0) {
			sprintf(end, ", %s", name);
			if (*end != 0) {
				do {
					end++;
				} while (*end != 0);
			}
		}
		extra = *(const char **)((char *)log_info + 0x1c);
		if (extra != 0) {
			sprintf(end, " (%s)", extra);
			if (*end != 0) {
				do {
					end++;
				} while (*end != 0);
			}
		}
		sprintf(end, " --\n");
		if ((sdfilter_global_zone_mask & 0x40) != 0) {
			printf_cb = (void (*)(const char *, ...))
				((uintptr_t *)g_sdlib_cb_V2_2)[2];
			printf_cb(msg);
		}
		mod_version = *(const char **)((char *)log_info + 0x20);
		if (mod_version != 0 &&
		    check_filter_version(mod_version) != 0 &&
		    (sdfilter_global_zone_mask & 0x40) != 0) {
			printf_cb = (void (*)(const char *, ...))
				((uintptr_t *)g_sdlib_cb_V2_2)[2];
			printf_cb(STR_VERSION_DIFFERENT_V2_2, mod_version);
		}
	}

	if (*(void **)(in + 0x100) == 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_LOGIN_FAIL_V2_2);
		return 0;
	}
	if (*(uint32_t *)(in + 0x2c) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_STRUCT_NOT_MEMSET_V2_2);
	}

	handle = _lo1OlO(filter_input);
	if (handle == 0)
		return 0;
	if ((sdfilter_global_zone_mask & 0x40) == 0)
		return handle;
	printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
	printf_cb("## _SD_Filter_Open OK (%s %p)\n",
		  _SD_Filter_GetName(handle), handle);
	return handle;
}

int _lo1O1O(void *filter)
{
	void (*printf_cb)(const char *, ...);
	void (*free_cb)(void *);
	void (*close_cb)(void *);
	void *io;
	int *main_buf;
	int *cache;
	int pending;

	if ((sdfilter_global_zone_mask & 0x20) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## close filter %s\n", _SD_Filter_GetName(filter));
	}
	close_cb = *(void (**)(void *))((char *)filter + 0x2c);
	if (close_cb != 0)
		close_cb(filter);
	io = *(void **)((char *)filter + 0x44);
	if (io != 0) {
		main_buf = *(int **)io;
		if (main_buf != 0) {
			sdbuf_destroy__1_2(main_buf, (void **)g_sdlib_cb_V2_2);
			free_cb = (void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[1];
			free_cb(*(void **)io);
			*(void **)io = 0;
		}
		cache = *((int **)io + 1);
		if (cache != 0) {
			pending = cache[1] - cache[0];
			if (pending > 0 && (sdfilter_global_zone_mask & 2) != 0) {
				printf_cb = (void (*)(const char *, ...))
					((uintptr_t *)g_sdlib_cb_V2_2)[2];
				printf_cb("## WARN: close filter (%s %p) with pending input %dB\n",
					  _SD_Filter_GetName(filter), filter, pending);
			}
			sdbuf_destroy__1_2(cache, (void **)g_sdlib_cb_V2_2);
			free_cb = (void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[1];
			free_cb(*((void **)io + 1));
			*((void **)io + 1) = 0;
		}
		free_cb = (void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[1];
		free_cb(io);
		*(void **)((char *)filter + 0x44) = 0;
	}
	_lolOlO(filter);
	return 1;
}

int _SD_Filter_Close(void *audio_filter)
{
	void (*printf_cb)(const char *, ...);
	uint16_t flags;
	uint16_t locked;
	int ret;

	if (audio_filter == 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2, "_SD_Filter_Close",
			  "audio_filter");
		return 0;
	}
	if ((sdfilter_global_zone_mask & 8) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## ++ %s (%p)\n", "_SD_Filter_Close", audio_filter);
	}
	flags = *(uint16_t *)((char *)audio_filter + 0x3c);
	locked = (uint16_t)(flags & 0x90d0);
	if (locked != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_LOCK_FAIL_V2_2, "_SD_Filter_Close", locked);
	}
	flags = *(uint16_t *)((char *)audio_filter + 0x3c);
	*(uint16_t *)((char *)audio_filter + 0x3c) = (uint16_t)(flags | 0x8000);
	if ((sdfilter_global_zone_mask & 0x80) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## _SD_Filter_Close (%s %p)\n",
			  _SD_Filter_GetName(audio_filter), audio_filter);
	}
	ret = _lo1O1O(audio_filter);
	if ((sdfilter_global_zone_mask & 8) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## -- %s (%p)\n", "_SD_Filter_Close", audio_filter);
	}
	return ret;
}

int _SD_Filter_SetParam(void *audio_filter, void *info)
{
	void (*printf_cb)(const char *, ...);
	int (*set_cb)(void *);
	uint16_t flags;
	uint16_t locked;
	int ret;

	if (audio_filter == 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2, "_SD_Filter_SetParam",
			  "audio_filter");
		return 0;
	}
	if (info == 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2, "_SD_Filter_SetParam", "info");
		return 0;
	}
	if ((sdfilter_global_zone_mask & 8) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## ++ %s (%p)\n", "_SD_Filter_SetParam", audio_filter);
	}
	flags = *(uint16_t *)((char *)audio_filter + 0x3c);
	locked = (uint16_t)(flags & 0x90d0);
	if (locked != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_LOCK_FAIL_V2_2, "_SD_Filter_SetParam", locked);
	}
	flags = *(uint16_t *)((char *)audio_filter + 0x3c);
	*(uint16_t *)((char *)audio_filter + 0x3c) = (uint16_t)(flags | 0x40);
	set_cb = *(int (**)(void *))((char *)audio_filter + 0x30);
	if (set_cb == 0) {
		if ((sdfilter_global_zone_mask & 2) == 0) {
			ret = 0;
		} else {
			printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
			printf_cb("## %s warn: %s not support SetParam\n",
				  "_SD_Filter_SetParam",
				  _SD_Filter_GetName(audio_filter));
			ret = 0;
		}
	} else {
		*(uint16_t *)((char *)info + 10) = 16;
		if (*(uint16_t *)((char *)info + 8) == 0 ||
		    *(int *)((char *)info + 4) == 0) {
			if ((sdfilter_global_zone_mask & 1) == 0) {
				ret = 0;
			} else {
				printf_cb = (void (*)(const char *, ...))
					((uintptr_t *)g_sdlib_cb_V2_2)[2];
				printf_cb("## %s err: sr=%d, ch=%d\n",
					  "_SD_Filter_SetParam",
					  *(int *)((char *)info + 4),
					  *(uint16_t *)((char *)info + 8));
				ret = 0;
			}
		} else {
			set_filter_param(audio_filter, info);
			*((unsigned char *)audio_filter + 0x20) = 1;
			ret = set_cb(audio_filter);
			get_filter_param(audio_filter, info);
		}
	}
	flags = *(uint16_t *)((char *)audio_filter + 0x3c);
	*(uint16_t *)((char *)audio_filter + 0x3c) = (uint16_t)(flags & 0xffbf);
	if ((sdfilter_global_zone_mask & 8) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## -- %s (%p)\n", "_SD_Filter_SetParam", audio_filter);
	}
	return ret;
}

int _SD_Filter_GetParam(void *audio_filter, void *info)
{
	void (*printf_cb)(const char *, ...);

	if (audio_filter == 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2, "_SD_Filter_GetParam",
			  "audio_filter");
		return 0;
	}
	if (info == 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2, "_SD_Filter_GetParam",
			  "info");
		return 0;
	}
	return get_filter_param(audio_filter, info);
}

int _SD_Filter_IOControl(void *audio_filter, void *param)
{
	void (*printf_cb)(const char *, ...);
	int (*ioctrl)(void *, void *);

	if (audio_filter == 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2, "_SD_Filter_IOControl", "audio_filter");
		return 0;
	}
	if (param == 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2, "_SD_Filter_IOControl", "param");
		return 0;
	}
	ioctrl = *(int (**)(void *, void *))((char *)audio_filter + 0x34);
	if (ioctrl == 0)
		return 0;
	return ioctrl(audio_filter, param);
}

int _SD_Filter_SetVolume(void *audio_filter, unsigned short volume)
{
	void (*printf_cb)(const char *, ...);
	uint16_t flags;
	uint16_t locked;

	(void)volume;
	if (audio_filter == 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2, "_SD_Filter_SetVolume",
			  "audio_filter");
		return 0;
	}
	if ((sdfilter_global_zone_mask & 8) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## ++ %s (%p)\n", "_SD_Filter_SetVolume", audio_filter);
	}
	flags = *(uint16_t *)((char *)audio_filter + 0x3c);
	locked = (uint16_t)(flags & 0x90d0);
	if (locked != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_LOCK_FAIL_V2_2, "_SD_Filter_SetVolume", locked);
	}
	flags = *(uint16_t *)((char *)audio_filter + 0x3c);
	*(uint16_t *)((char *)audio_filter + 0x3c) = (uint16_t)(flags | 0x80);
	if ((sdfilter_global_zone_mask & 2) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## %s warn: this API is obsolete\n",
			  "_SD_Filter_SetVolume");
	}
	flags = *(uint16_t *)((char *)audio_filter + 0x3c);
	*(uint16_t *)((char *)audio_filter + 0x3c) = (uint16_t)(flags & 0xff7f);
	if ((sdfilter_global_zone_mask & 8) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## -- %s (%p)\n", "_SD_Filter_SetVolume", audio_filter);
	}
	return 0;
}

int _SD_Filter_SetVolumeDB(void *audio_filter, int vol_dB)
{
	void (*printf_cb)(const char *, ...);
	uint16_t flags;
	uint16_t locked;

	(void)vol_dB;
	if (audio_filter == 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2, "_SD_Filter_SetVolumeDB",
			  "audio_filter");
		return 0;
	}
	if ((sdfilter_global_zone_mask & 8) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## ++ %s (%p)\n", "_SD_Filter_SetVolumeDB",
			  audio_filter);
	}
	flags = *(uint16_t *)((char *)audio_filter + 0x3c);
	locked = (uint16_t)(flags & 0x90d0);
	if (locked != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_LOCK_FAIL_V2_2, "_SD_Filter_SetVolumeDB", locked);
	}
	flags = *(uint16_t *)((char *)audio_filter + 0x3c);
	*(uint16_t *)((char *)audio_filter + 0x3c) = (uint16_t)(flags | 0x80);
	if ((sdfilter_global_zone_mask & 2) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## %s warn: this API is obsolete\n",
			  "_SD_Filter_SetVolumeDB");
	}
	flags = *(uint16_t *)((char *)audio_filter + 0x3c);
	*(uint16_t *)((char *)audio_filter + 0x3c) = (uint16_t)(flags & 0xff7f);
	if ((sdfilter_global_zone_mask & 8) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## -- %s (%p)\n", "_SD_Filter_SetVolumeDB",
			  audio_filter);
	}
	return 0;
}

int _SD_Filter_GetDataSize(void *audio_filter)
{
	void (*printf_cb)(const char *, ...);
	struct {
		uint32_t cmd;
		int32_t size;
	} ctrl;

	ctrl.cmd = 0x7f000001;
	ctrl.size = 0;
	if (audio_filter == 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2, "_SD_Filter_GetDataSize",
			  "audio_filter");
		return -2;
	}
	if (_SD_Filter_IOControl(audio_filter, &ctrl) == 0)
		return -1;
	return ctrl.size;
}

void _SD_Filter_Reset_Internal(void *audio_filter)
{
	struct {
		uint32_t cmd;
		uint32_t arg;
	} ctl;
	void *io;
	uint32_t *buf;

	ctl.cmd = 0x7f000002;
	ctl.arg = 0;
	_SD_Filter_IOControl(audio_filter, &ctl);
	io = *(void **)((char *)audio_filter + 0x44);
	if (io != 0) {
		buf = *(uint32_t **)((char *)io + 4);
		buf[0] = 0;
		buf[1] = 0;
	}
	*((unsigned char *)audio_filter + 0x3f) = 0;
	*(uint32_t *)((char *)audio_filter + 0x50) = 0;
}

int _SD_Filter_Control(void *audio_filter, void *audio_filter_buf)
{
	void (*printf_cb)(const char *, ...);
	int (*process)(void *);
	char *filter = audio_filter;
	char *buf = audio_filter_buf;
	char saved[36];
	char flush_buf[36];
	uint16_t flags;
	uint16_t locked;
	int flushing;
	int ret;

	if (audio_filter == 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2, "_SD_Filter_Control",
			  "audio_filter");
		return -2;
	}
	if (audio_filter_buf == 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2, "_SD_Filter_Control",
			  "audio_filter_buf");
		return -2;
	}
	if ((sdfilter_global_zone_mask & 8) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## ++ %s (%p)\n", "_SD_Filter_Control", audio_filter);
	}
	flags = *(uint16_t *)(filter + 0x3c);
	locked = (uint16_t)(flags & 0x90d0);
	if (locked != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_LOCK_FAIL_V2_2, "_SD_Filter_Control", locked);
	}
	flags = *(uint16_t *)(filter + 0x3c);
	*(uint16_t *)(filter + 0x3c) = (uint16_t)(flags | 0x10);
	if ((sdfilter_global_zone_mask & 0x20) != 0)
		memcpy(saved, buf, 0x24);
	if ((*(unsigned char *)(filter + 0x3e) & 1) != 0 &&
	    *(void **)buf != 0 &&
	    *(void **)(buf + 16) == *(void **)buf) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## ERROR! ");
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("filter (%s %p) do not support in-place IO\n",
			  _SD_Filter_GetName(audio_filter), audio_filter);
		ret = -1;
		goto out;
	}
	*(void **)(filter + 0x38) = buf;
	if ((*(uint32_t *)(buf + 8) & 1) != 0) {
		if ((sdfilter_global_zone_mask & 0x20) != 0) {
			printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
			printf_cb("## %s (%s %p) flush\n", "_SD_Filter_Control",
				  _SD_Filter_GetName(audio_filter), audio_filter);
		}
		*(unsigned char *)(filter + 0x3f) = 1;
		flushing = 1;
	} else if (*(unsigned char *)(filter + 0x3f) == 0) {
		flushing = 0;
	} else {
		memset(flush_buf, 0, 0x24);
		if ((sdfilter_global_zone_mask & 2) != 0) {
			printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
			printf_cb("## warn: %s %s, fill new when still in flushing. wait till flush complete\n",
				  "_SD_Filter_Control",
				  _SD_Filter_GetName(audio_filter));
		}
		*(void **)(filter + 0x38) = flush_buf;
		flushing = 1;
	}
	process = *(int (**)(void *))(filter + 0x28);
	if (process == 0) {
		ret = 0;
	} else {
		ret = process(audio_filter);
		if (ret > 0) {
			if ((*(unsigned char *)(filter + 0x3e) & 2) == 0) {
				*(void **)(buf + 24) = *(void **)(buf + 12);
				*(void **)(buf + 12) = 0;
			}
		}
		if (ret >= 0) {
			if ((*(unsigned char *)(filter + 0x3e) & 8) == 0) {
				*(char **)buf = *(char **)buf + *(uint32_t *)(buf + 4);
				*(uint32_t *)(buf + 4) = 0;
			}
		}
		if (ret == 0) {
			if (*(uint32_t *)(buf + 20) == 0) {
				ret = -5;
			} else if (flushing && *(uint32_t *)(buf + 4) == 0 &&
				   *(int *)(filter + 0x50) >=
					   *(int *)(filter + 0x4c)) {
				if ((sdfilter_global_zone_mask & 0x20) != 0) {
					printf_cb = (void (*)(const char *, ...))
						((uintptr_t *)g_sdlib_cb_V2_2)[2];
					printf_cb("## %s (%s %p) flush complete\n",
						  "_SD_Filter_Control",
						  _SD_Filter_GetName(audio_filter),
						  audio_filter);
				}
				*(unsigned char *)(filter + 0x3f) = 0;
				*(uint32_t *)(buf + 8) &= ~1u;
				_SD_Filter_Reset_Internal(audio_filter);
				ret = -9;
			}
		}
	}
	*(void **)(buf + 24) =
		*(void **)((char *)*(void **)(filter + 0x38) + 24);
	*(void **)(filter + 0x38) = 0;
	if ((sdfilter_global_zone_mask & 0x20) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## %s (%s %p): in (%d) (%d), out (%d) (%d)\n",
			  "_SD_Filter_Control",
			  _SD_Filter_GetName(audio_filter), audio_filter,
			  *(uint32_t *)(saved + 4),
			  *(char **)buf - *(char **)saved,
			  *(uint32_t *)(saved + 20), ret);
	}
out:
	flags = *(uint16_t *)(filter + 0x3c);
	*(uint16_t *)(filter + 0x3c) = (uint16_t)(flags & 0xffef);
	if ((sdfilter_global_zone_mask & 8) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## -- %s (%p)\n", "_SD_Filter_Control", audio_filter);
	}
	return ret;
}

int _SD_Filter_Reset(void *audio_filter)
{
	void (*printf_cb)(const char *, ...);
	uint16_t flags;
	uint16_t locked;
	int ret;

	if (audio_filter == 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2, "_SD_Filter_Reset",
			  "audio_filter");
		return 0;
	}
	if ((sdfilter_global_zone_mask & 8) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## ++ %s (%p)\n", "_SD_Filter_Reset", audio_filter);
	}
	flags = *(uint16_t *)((char *)audio_filter + 0x3c);
	locked = (uint16_t)(flags & 0x90d0);
	if (locked != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_LOCK_FAIL_V2_2, "_SD_Filter_Reset", locked);
	}
	flags = *(uint16_t *)((char *)audio_filter + 0x3c);
	*(uint16_t *)((char *)audio_filter + 0x3c) = (uint16_t)(flags | 0x1000);
	/* stock Internal leaves _SD_Filter_IOControl's result in r0 */
	ret = ((int (*)(void *))_SD_Filter_Reset_Internal)(audio_filter);
	flags = *(uint16_t *)((char *)audio_filter + 0x3c);
	*(uint16_t *)((char *)audio_filter + 0x3c) = (uint16_t)(flags & 0xefff);
	if ((sdfilter_global_zone_mask & 8) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## -- %s (%p)\n", "_SD_Filter_Reset", audio_filter);
	}
	return ret;
}

/* hidden in the stock object */
__asm__(".hidden search_filter_entry");
__asm__(".hidden sd_filter_delete_entries");
__asm__(".hidden _SD_Filter_IOControl");
