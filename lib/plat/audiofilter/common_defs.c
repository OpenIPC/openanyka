// SPDX-License-Identifier: MIT
/* libakaudiofilter/common_defs.c: reconstructed from the machine code of Anyka's AK3918AV130
 * libakaudiofilter, which is published without its source.
 */
#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>

static void sd_null_printf(void);
static int sd_null_create_mutex(void);
static void sd_null_delete_mutex(void);
static int sd_null_get_mutex(void);
static int sd_null_release_mutex(void);
static __attribute__((constructor)) void init_sdlib_cb(void);
uintptr_t *_SD_GetPlatformDependentList(void);
int sd_update_global_cb_V2_2(uintptr_t *cb);
void sd_debug_print_hex_V2_2(const unsigned char *data, int len);

extern uintptr_t **g_sdlib_cb_V2_2;
static uintptr_t _sdlib_cb_V2_2[];
static void sd_null_printf(void);
static int sd_null_create_mutex(void);
static void sd_null_delete_mutex(void);
static int sd_null_get_mutex(void);
static int sd_null_release_mutex(void);
extern const char STR_API_CHECK_FAIL_V2_2[];

/* SDK common_defs.o: data, in the stock object's order */
static uintptr_t _sdlib_cb_V2_2[10];
uintptr_t **g_sdlib_cb_V2_2;
const char STR_API_CHECK_FAIL_V2_2[32] = "## ERROR: %s: (%s) is not true\n";
const char STR_ASSERT_X_V2_2[50] = "## ASSERT: %s, line %d: AK_ASSERT_X(%s). %s=0x%x\n";
const char STR_ASSERT_V2_2[39] = "## ASSERT: %s, line %d: AK_ASSERT(%s)\n";
const char STR_API_LOCK_FAIL_V2_2[32] = "## ERROR: %s is locked by 0x%x\n";
const char STR_MALLOC_FAIL_V2_2[28] = "## ERROR: malloc %s failed\n";
const char STR_PRIVATELEN_WRONG_V2_2[45] = "## ERROR: m_PrivateSize is %d, should be %d\n";
const char STR_PRIVATELEN_NOT_SET_V2_2[35] = "## WARN: m_PrivateSize not inited\n";
const char STR_STRUCT_NOT_MEMSET_V2_2[56] = "## WARN: struct in param list should first memset to 0\n";
const char STR_VERSION_DIFFERENT_V2_2[42] = "## NOTE: module version is different: %s\n";
const char STR_LOGIN_FAIL_V2_2[32] = "## ERROR: module doesn't login\n";
const char STR_CHECK_CHIPID_FAIL_V2_2[32] = "## ERROR: this is not CHIP(%d)\n";
const char STR_CHECK_VERSION_FAIL_V2_2[65] = "## ERROR: version mismatch: caller uses %s, while the lib is %s\n";

static void sd_null_printf(void)
{
}

static int sd_null_create_mutex(void)
{
    return 0;
}

static void sd_null_delete_mutex(void)
{
}

static int sd_null_get_mutex(void)
{
    return 1;
}

static int sd_null_release_mutex(void)
{
    return 1;
}

/* in the stock object's .init_array */
static __attribute__((constructor)) void init_sdlib_cb(void)
{
	if (g_sdlib_cb_V2_2 != 0)
		return;
	_sdlib_cb_V2_2[0] = (uintptr_t)malloc;
	_sdlib_cb_V2_2[1] = (uintptr_t)free;
	_sdlib_cb_V2_2[2] = (uintptr_t)sd_null_printf;
	_sdlib_cb_V2_2[4] = (uintptr_t)sd_null_create_mutex;
	_sdlib_cb_V2_2[5] = (uintptr_t)sd_null_delete_mutex;
	_sdlib_cb_V2_2[6] = (uintptr_t)sd_null_get_mutex;
	_sdlib_cb_V2_2[7] = (uintptr_t)sd_null_release_mutex;
	g_sdlib_cb_V2_2 = (uintptr_t **)_sdlib_cb_V2_2;
}

uintptr_t *_SD_GetPlatformDependentList(void)
{
    return (uintptr_t *)g_sdlib_cb_V2_2;
}

int sd_update_global_cb_V2_2(uintptr_t *cb)
{
	uintptr_t *dst;
	void (*printf_cb)(const char *, ...);

	dst = (uintptr_t *)g_sdlib_cb_V2_2;
	if (cb[0] != 0)
		dst[0] = cb[0];
	if (cb[1] != 0)
		dst[1] = cb[1];
	if (cb[2] != 0)
		dst[2] = cb[2];
	if (cb[3] != 0)
		dst[3] = cb[3];

	dst = (uintptr_t *)g_sdlib_cb_V2_2;
	if (dst[4] == 0)
		dst[4] = (uintptr_t)sd_null_create_mutex;
	if (dst[5] == 0)
		dst[5] = (uintptr_t)sd_null_delete_mutex;
	if (dst[6] == 0)
		dst[6] = (uintptr_t)sd_null_get_mutex;
	if (dst[7] == 0)
		dst[7] = (uintptr_t)sd_null_release_mutex;

	if (dst[2] == 0)
		dst[2] = (uintptr_t)sd_null_printf;
	else if (dst[2] == 1)
		dst[2] = (uintptr_t)printf;

	printf_cb = (void (*)(const char *, ...))dst[2];
	if (dst[0] == 0) {
		printf_cb(STR_API_CHECK_FAIL_V2_2, "sd_update_global_cb_V2_2",
			  "g_sdlib_cb->Malloc");
		return 0;
	}
	if (dst[1] == 0) {
		printf_cb(STR_API_CHECK_FAIL_V2_2, "sd_update_global_cb_V2_2",
			  "g_sdlib_cb->Free");
		return 0;
	}
	return 1;
}

void sd_debug_print_hex_V2_2(const unsigned char *data, int len)
{
	char line[64];
	char *out;
	int line_no;
	int n;
	int i;
	void (*printf_cb)(const char *, ...);

	if (len == 0)
		return;
	line_no = 0;
	do {
		sprintf(line, "\t%04x: ", line_no);
		n = len;
		if (n > 16)
			n = 16;
		out = line + 7;
		if (n > 0) {
			for (i = 0; i < n; i++) {
				sprintf(out, "%02x ", data[i]);
				out += 3;
			}
			data += n;
		}
		sprintf(out, "\n");
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(line);
		len -= n;
		line_no++;
	} while (len != 0);
}

