// SPDX-License-Identifier: MIT
/* libakaudiofilter/effect_PcmBuf.c: reconstructed from the machine code of Anyka's AK3918AV130
 * libakaudiofilter, which is published without its source.
 */
#include <stdint.h>
#include <stdio.h>
#include <string.h>

void *Effect_PcmBuf_Open(void *open_param, void *pstEffectAttr, void *pParamFactory);
int Effect_PcmBuf_SetAttr(void *effect, void *pstEffectAttr, void *pParamFactory);

extern uintptr_t **g_sdlib_cb_V2_2;
extern void parse_filter_common_param(void *factory, void *filter_info);
extern void parse_pcmbuf_param(void *factory, void *pcmbuf_param);
extern const void *_SD_PcmBuf_login(void *plogInput);
extern void *_SD_Filter_Open(void *filter_input);
extern int _SD_Filter_Close(void *audio_filter);
extern int _SD_Filter_GetParam(void *audio_filter, void *info);
extern int _SD_Filter_SetParam(void *audio_filter, void *info);

void *Effect_PcmBuf_Open(void *open_param, void *pstEffectAttr, void *pParamFactory)
{
	unsigned char filter_input[0x104];
	uint16_t version;
	uint16_t field_2;
	uint32_t *cb;
	void *audio_filter;
	void *lock;
	unsigned char *effect;

	if (open_param == 0)
		return (void *)"Effect PcmBuf of AudioFilter Version V2.03.08";

	version = *(uint16_t *)open_param;
	memset(filter_input, 0, 0x104);
	*(const char **)filter_input = "AudioFilter Version V2.03.08";
	if (version != 0x28) {
		printf("## ERR: Effect open l%d: unsupported common version: %d\n",
		       0x40, version);
		return 0;
	}

	cb = *(uint32_t **)((char *)open_param + 20);
	if (cb != 0) {
		*(uint32_t *)(filter_input + 4) = cb[0];
		*(uint32_t *)(filter_input + 8) = cb[1];
		*(uint32_t *)(filter_input + 12) = cb[2];
		*(uint32_t *)(filter_input + 16) = cb[3];
		*(uint32_t *)(filter_input + 20) = cb[4];
	}
	*(uint32_t *)(filter_input + 0x20) = *(uint32_t *)((char *)open_param + 4);
	*(uint16_t *)(filter_input + 0x2a) =
		(uint16_t)*(uint32_t *)((char *)open_param + 12);
	*(uint16_t *)(filter_input + 0x28) =
		(uint16_t)*(uint32_t *)((char *)open_param + 16);
	*(uint32_t *)(filter_input + 0x24) = *(uint32_t *)((char *)open_param + 8);
	if (pParamFactory != 0)
		parse_filter_common_param(pParamFactory, filter_input + 0x20);
	if (*(int *)(filter_input + 0x20) != 0x11) {
		printf("effect type and interface mismatch: type is %d, but interface is %d\n",
		       *(int *)(filter_input + 0x20), 0x11);
		return 0;
	}

	*(const void **)(filter_input + 0x100) = _SD_PcmBuf_login(0);
	*(uint32_t *)(filter_input + 0x30) = 0x14;
	if (pstEffectAttr != 0)
		memcpy(filter_input + 0x34, pstEffectAttr, 0x14);
	if (pParamFactory != 0)
		parse_pcmbuf_param(pParamFactory, filter_input + 0x34);

	version = *(uint16_t *)open_param;
	field_2 = *((uint16_t *)open_param + 1);
	audio_filter = _SD_Filter_Open(filter_input);
	if (audio_filter != 0) {
		lock = ((void *(*)(int))((uintptr_t *)g_sdlib_cb_V2_2)[4])(0);
		if (lock == 0) {
			_SD_Filter_Close(audio_filter);
		} else {
			effect = ((void *(*)(unsigned int))((uintptr_t *)g_sdlib_cb_V2_2)[0])(0xc);
			if (effect != 0) {
				*(uint16_t *)effect = version;
				*(uint16_t *)(effect + 2) = field_2;
				*(void **)(effect + 4) = audio_filter;
				*(void **)(effect + 8) = lock;
				return effect;
			}
			_SD_Filter_Close(audio_filter);
			((void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[5])(lock);
		}
	}
	printf("Effect PcmBuf open error\n");
	return 0;
}

int Effect_PcmBuf_SetAttr(void *effect, void *pstEffectAttr, void *pParamFactory)
{
	unsigned char default_attr[20];
	unsigned char info[224];
	int ret;

	if (pstEffectAttr == 0) {
		pstEffectAttr = default_attr;
		memset(pstEffectAttr, 0, 20);
	}
	if (pParamFactory != 0)
		parse_pcmbuf_param(pParamFactory, pstEffectAttr);
	((void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[6])(*(void **)((char *)effect + 8));
	ret = _SD_Filter_GetParam(*(void **)((char *)effect + 4), info);
	if (ret != 0) {
		memcpy(info + 20, pstEffectAttr, *(uint32_t *)(info + 16));
		ret = _SD_Filter_SetParam(*(void **)((char *)effect + 4), info);
	}
	((void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[7])(*(void **)((char *)effect + 8));
	return ret;
}

/* hidden in the stock object */
__asm__(".hidden Effect_PcmBuf_Open");
__asm__(".hidden Effect_PcmBuf_SetAttr");
