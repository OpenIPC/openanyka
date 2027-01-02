// SPDX-License-Identifier: MIT
/* libakaudiofilter/effect_wrapper_common.c: reconstructed from the machine code of Anyka's AK3918AV130
 * libakaudiofilter, which is published without its source.
 */
#include <stdint.h>
#include <stdio.h>
#include <string.h>

void *Effect_Open(void *open_info, void *effect_param, void *factory);
void *Effect_GetModuleHandle(void *effect);
int Effect_Close(void *effect);
int Effect_Process(void *effect, void *buf);
int Effect_Reset(void *effect);
int Effect_SetAttr(void *effect, void *pstEffectAttr, void *pParamFactory);
int Effect_GetAttr(void *effect, void *pstEffectAttr);

extern uintptr_t **g_sdlib_cb_V2_2;
extern const char STR_LOGIN_FAIL_V2_2[];
extern void parse_filter_common_param(void *factory, void *filter_info);
extern int sd_filter_get_param_size(int type);
extern void *_SD_Filter_Open(void *filter_input);
extern int _SD_Filter_Close(void *audio_filter);
extern int _SD_Filter_Control(void *audio_filter, void *audio_filter_buf);
extern int _SD_Filter_Reset(void *filter);
extern int _SD_Filter_GetParam(void *audio_filter, void *info);
extern int _SD_Filter_SetParam(void *audio_filter, void *info);

void *Effect_Open(void *open_info, void *effect_param, void *factory)
{
	unsigned char filter_input[260];
	uint16_t version;
	uint16_t field2;
	void *cb;
	void *filter;
	void *mutex;
	void *handle;
	int param_size;

	if (open_info == 0)
		return (void *)"Effect general of AudioFilter Version V2.03.08";

	version = *(uint16_t *)open_info;
	memset(filter_input, 0, 260);
	*(const char **)filter_input = "AudioFilter Version V2.03.08";
	if (version != 0x28) {
		printf("## ERR: Effect open l%d: unsupported common version: %d\n",
		       0x40, version);
		return 0;
	}

	cb = *(void **)((char *)open_info + 20);
	if (cb != 0) {
		*(uint32_t *)(filter_input + 4) = *(uint32_t *)cb;
		*(uint32_t *)(filter_input + 8) = *((uint32_t *)cb + 1);
		*(uint32_t *)(filter_input + 12) = *((uint32_t *)cb + 2);
		*(uint32_t *)(filter_input + 16) = *((uint32_t *)cb + 3);
		*(uint32_t *)(filter_input + 20) = *((uint32_t *)cb + 4);
	}
	*(uint32_t *)(filter_input + 0x20) = *(uint32_t *)((char *)open_info + 4);
	*(uint32_t *)(filter_input + 0x24) = *(uint32_t *)((char *)open_info + 8);
	*(uint16_t *)(filter_input + 0x28) =
		(uint16_t)*(uint32_t *)((char *)open_info + 16);
	*(uint16_t *)(filter_input + 0x2a) =
		(uint16_t)*(uint32_t *)((char *)open_info + 12);
	if (factory != 0)
		parse_filter_common_param(factory, filter_input + 0x20);

	param_size = sd_filter_get_param_size(*(int *)(filter_input + 0x20));
	if (param_size < 0) {
		((void (*)(const char *))((uintptr_t *)g_sdlib_cb_V2_2)[2])(STR_LOGIN_FAIL_V2_2);
		return 0;
	}

	*(uint32_t *)(filter_input + 0x30) = (uint32_t)param_size;
	if (effect_param != 0)
		memcpy(filter_input + 0x34, effect_param, (unsigned int)param_size);

	version = *(uint16_t *)open_info;
	field2 = *(uint16_t *)((char *)open_info + 2);
	filter = _SD_Filter_Open(filter_input);
	if (filter != 0) {
		mutex = ((void *(*)(int))((uintptr_t *)g_sdlib_cb_V2_2)[4])(0);
		if (mutex == 0) {
			_SD_Filter_Close(filter);
		} else {
			handle = ((void *(*)(unsigned int))((uintptr_t *)g_sdlib_cb_V2_2)[0])(12);
			if (handle != 0) {
				*(uint16_t *)handle = version;
				*(uint16_t *)((char *)handle + 2) = field2;
				*(void **)((char *)handle + 4) = filter;
				*(void **)((char *)handle + 8) = mutex;
				return handle;
			}
			_SD_Filter_Close(filter);
			((void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[5])(mutex);
		}
	}
	printf("effect open error\n");
	return 0;
}

void *Effect_GetModuleHandle(void *effect)
{
	return *(void **)((char *)effect + 4);
}

int Effect_Close(void *effect)
{
	int ret;

	((void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[6])(*(void **)((char *)effect + 8));
	ret = _SD_Filter_Close(*(void **)((char *)effect + 4));
	((void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[7])(*(void **)((char *)effect + 8));
	((void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[5])(*(void **)((char *)effect + 8));
	((void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[1])(effect);
	return ret;
}

int Effect_Process(void *effect, void *buf)
{
	unsigned char filter_buf[36];
	int ret;

	if (*(uint16_t *)effect != 0x28) {
		printf("## ERR: Effect open l%d: unsupported common version: %d\n",
		       0xe0, *(uint16_t *)effect);
		return -1;
	}
	memset(filter_buf, 0, 36);
	*(uint32_t *)(filter_buf + 0) = *(uint32_t *)buf;
	*(uint32_t *)(filter_buf + 4) = *(uint32_t *)((char *)buf + 4);
	*(uint32_t *)(filter_buf + 16) = *(uint32_t *)((char *)buf + 8);
	*(uint32_t *)(filter_buf + 20) = *(uint32_t *)((char *)buf + 12);
	((void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[6])(*(void **)((char *)effect + 8));
	ret = _SD_Filter_Control(*(void **)((char *)effect + 4), filter_buf);
	((void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[7])(*(void **)((char *)effect + 8));
	*(uint32_t *)buf = *(uint32_t *)(filter_buf + 0);
	*(uint32_t *)((char *)buf + 4) = *(uint32_t *)(filter_buf + 4);
	return ret;
}

int Effect_Reset(void *effect)
{
	int (*get_mutex)(void *) =
		(int (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[6];
	int (*release_mutex)(void *) =
		(int (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[7];
	void *mutex = *(void **)((char *)effect + 8);
	int ret;

	get_mutex(mutex);
	ret = _SD_Filter_Reset(*(void **)((char *)effect + 4));
	release_mutex(mutex);
	return ret;
}

int Effect_SetAttr(void *effect, void *pstEffectAttr, void *pParamFactory)
{
	unsigned char info[228];
	int ret;

	if (pstEffectAttr == 0) {
		printf("ERROR: Effect_SetAttr: pstEffectAttr must not be null.\n");
		return 0;
	}
	if (pParamFactory != 0)
		printf("WARN: Effect_SetAttr: pParamFactory is not parsed. You may want to use Effect_XXX_Set?\n");
	((void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[6])(*(void **)((char *)effect + 8));
	ret = _SD_Filter_GetParam(*(void **)((char *)effect + 4), info);
	if (ret != 0) {
		memcpy(info + 20, pstEffectAttr, *(uint32_t *)(info + 16));
		ret = _SD_Filter_SetParam(*(void **)((char *)effect + 4), info);
	}
	((void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[7])(*(void **)((char *)effect + 8));
	return ret;
}

int Effect_GetAttr(void *effect, void *pstEffectAttr)
{
	unsigned char info[228];
	int ret;

	if (pstEffectAttr == 0) {
		printf("ERROR: Effect_GetAttr: pstEffectAttr must not be null.\n");
		return 0;
	}
	((void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[6])(*(void **)((char *)effect + 8));
	ret = _SD_Filter_GetParam(*(void **)((char *)effect + 4), info);
	if (ret != 0)
		memcpy(pstEffectAttr, info + 20, *(uint32_t *)(info + 16));
	((void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[7])(*(void **)((char *)effect + 8));
	return ret;
}

