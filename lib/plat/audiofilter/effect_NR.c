// SPDX-License-Identifier: MIT
/* libakaudiofilter/effect_NR.c: reconstructed from the machine code of Anyka's AK3918AV130
 * libakaudiofilter, which is published without its source.
 */
#include <stdint.h>
#include <stdio.h>
#include <string.h>

void *Effect_NR_Open(void *open_info, void *nr_param, void *factory);
int Effect_NR_SetAttr(void *effect, void *pstEffectAttr, void *pParamFactory);

extern uintptr_t **g_sdlib_cb_V2_2;
extern void parse_filter_common_param(void *factory, void *filter_info);
extern void parse_nr_param(void *factory, void *nr_param);
extern const void *_SD_NR_login(void *plogInput);
extern void *_SD_Filter_Open(void *filter_input);
extern int _SD_Filter_Close(void *audio_filter);
extern int _SD_Filter_GetParam(void *audio_filter, void *info);
extern int _SD_Filter_SetParam(void *audio_filter, void *info);

void *Effect_NR_Open(void *open_info, void *nr_param, void *factory)
{
	unsigned char filter_input[260];
	uint16_t version;
	uint16_t field2;
	void *cb;
	void *filter;
	void *mutex;
	void *handle;
	int type;

	if (open_info == 0)
		return (void *)"Effect NR of AudioFilter Version V2.03.08";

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

	type = *(int *)(filter_input + 0x20);
	if (type != 5) {
		printf("effect type and interface mismatch: type is %d, but interface is %d\n",
		       type, 5);
		return 0;
	}

	*(uint32_t *)(filter_input + 0x30) = 20;
	*(const void **)(filter_input + 0x100) = _SD_NR_login(0);
	if (nr_param != 0)
		memcpy(filter_input + 0x34, nr_param, 20);
	if (factory != 0)
		parse_nr_param(factory, filter_input + 0x34);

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
	printf("Effect NR open error\n");
	return 0;
}

int Effect_NR_SetAttr(void *effect, void *pstEffectAttr, void *pParamFactory)
{
	unsigned char default_attr[20];
	unsigned char info[228];
	int ret;

	if (pstEffectAttr == 0) {
		pstEffectAttr = default_attr;
		memset(pstEffectAttr, 0, 20);
	}
	if (pParamFactory != 0)
		parse_nr_param(pParamFactory, pstEffectAttr);
	((void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[6])(*(void **)((char *)effect + 8));
	ret = _SD_Filter_GetParam(*(void **)((char *)effect + 4), info);
	if (ret != 0) {
		memcpy(info + 20, pstEffectAttr, *(uint32_t *)(info + 16));
		ret = _SD_Filter_SetParam(*(void **)((char *)effect + 4), info);
	}
	((void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[7])(*(void **)((char *)effect + 8));
	return ret;
}

