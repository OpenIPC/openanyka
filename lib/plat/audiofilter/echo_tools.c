// SPDX-License-Identifier: MIT
/* libakaudiofilter/echo_tools.c: reconstructed from the machine code of Anyka's AK3918AV130
 * libakaudiofilter, which is published without its source.
 */
#include <stdint.h>
#include <stdio.h>
#include <string.h>

int echo_reset_filter(void **filter_ptr);
int echo_reset_processor(void *module);
void print_set_module(void *handle, const char *name, int load, int enable);
int echo_GetFilterParam(void *filter, void *param, unsigned int size);
int echo_SetFilterParam(void **filter, void *info, int type, int enable, void *param);
int echo_GetProcessorParam(void *module, void *param, unsigned int size);
int echo_SetProcessorParam(void *module, void *src, int type, int enable, void *param);

extern int _SD_Filter_Reset(void *filter);
extern void sd_filter_spawn(void *filter, void *info);
extern void _lo1O1O(void *filter);
extern void *_lo1OlO(void *info);
extern void *SD_Graph_Detach_Module(void *module);
extern int echo_reset_filter(void **filter);
extern int SD_Graph_Attach_Module(void *module, int type, void *filter);
extern uintptr_t **g_sdlib_cb_V2_2;
extern uint32_t sdecho_global_zone_mask;
extern int _SD_Filter_GetParam(void *audio_filter, void *info);
extern const char STR_LOGIN_FAIL_V2_2[];
extern void *get_filter_type_logInfo(int type);
extern int _SD_Filter_SetParam(void *audio_filter, void *info);
extern void *SD_Graph_Get_Module_Handle(void *module);
extern int echo_SetFilterParam(void **filter, void *info, int type, int enable, void *param);

int echo_reset_filter(void **filter_ptr)
{
	void *filter = *filter_ptr;
	unsigned char info[260];
	void *opened;
	int ret;

	ret = _SD_Filter_Reset(filter);
	if (ret != 0)
		return 1;
	sd_filter_spawn(filter, info);
	*(void **)(info + 28) = *(void **)((char *)filter + 8);
	_lo1O1O(filter);
	*filter_ptr = 0;
	opened = _lo1OlO(info);
	if (opened != 0) {
		*filter_ptr = opened;
		return 1;
	}
	return 0;
}

int echo_reset_processor(void *module)
{
	void *filter;

	filter = SD_Graph_Detach_Module(module);
	if (filter == 0)
		return 1;
	if (echo_reset_filter(&filter) == 0)
		return 0;
	SD_Graph_Attach_Module(module, *(int *)((char *)filter + 0xc), filter);
	return 1;
}

void print_set_module(void *handle, const char *name, int load, int enable)
{
	char buf[100];
	char *p;
	void (*printf_cb)(const char *, ...);

	if ((sdecho_global_zone_mask & 0x100) == 0)
		return;
	memset(buf, 0, 100);
	if (load == 0 && handle == 0)
		return;
	sprintf(buf, "## Echo: ");
	p = buf;
	while (*p != '\0')
		p++;
	if (load == 0) {
		sprintf(p, "unload %s\n", name);
	} else {
		if (handle == 0)
			sprintf(p, "load %s", name);
		else
			sprintf(p, "set %s param", name);
		while (*p != '\0')
			p++;
		if (enable < 0)
			sprintf(p, "\n");
		else if (enable == 0)
			sprintf(p, " (%sable)\n", "dis");
		else
			sprintf(p, " (%sable)\n", "en");
	}
	printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
	printf_cb(buf);
}

int echo_GetFilterParam(void *filter, void *param, unsigned int size)
{
	unsigned char info[228];

	if (filter == 0)
		return 0;
	_SD_Filter_GetParam(filter, info);
	memcpy(param, info + 20, size);
	return 1;
}

int echo_SetFilterParam(void **filter, void *info, int type, int enable,
			void *param)
{
	void *log_info;
	uint32_t private_size;
	void (*printf_cb)(const char *, ...);
	void *opened;
	int ret;

	if (enable == 0) {
		if (*filter != 0) {
			_lo1O1O(*filter);
			*filter = 0;
		}
		return 1;
	}

	log_info = get_filter_type_logInfo(type);
	if (log_info == 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_LOGIN_FAIL_V2_2);
		return 0;
	}

	private_size = *(uint32_t *)((char *)log_info + 0x14);
	if (*filter != 0) {
		_SD_Filter_GetParam(*filter, (char *)info + 0x20);
		memcpy((char *)info + 0x34, param, private_size);
		ret = _SD_Filter_SetParam(*filter, (char *)info + 0x20);
		return ret != 0;
	}

	*(void **)((char *)info + 0x100) = log_info;
	*(int *)((char *)info + 0x20) = type;
	*(uint32_t *)((char *)info + 0x30) = private_size;
	memcpy((char *)info + 0x34, param, private_size);
	opened = _lo1OlO(info);
	if (opened != 0) {
		*filter = opened;
		return 1;
	}
	return 0;
}

int echo_GetProcessorParam(void *module, void *param, unsigned int size)
{
	unsigned char info[228];
	void *filter = SD_Graph_Get_Module_Handle(module);

	if (filter == 0)
		return 0;
	_SD_Filter_GetParam(filter, info);
	memcpy(param, info + 20, size);
	return 1;
}

int echo_SetProcessorParam(void *module, void *src, int type, int enable, void *param)
{
	void *filter;
	unsigned char info[0x104];
	int ret;

	if (enable == 0) {
		filter = SD_Graph_Detach_Module(module);
		if (filter == 0)
			return 1;
		_lo1O1O(filter);
		return 1;
	}
	filter = SD_Graph_Get_Module_Handle(module);
	sd_filter_spawn(src, info);
	*(uint32_t *)(info + 0x1c) =
		(*(uint32_t *)(info + 0x1c) & 0xff0000) | ((uint32_t)type << 8);
	ret = echo_SetFilterParam(&filter, info, type, 1, param);
	if (ret == 0)
		return 0;
	SD_Graph_Attach_Module(module, type, filter);
	return ret;
}

/* hidden in the stock object */
__asm__(".hidden echo_reset_filter");
__asm__(".hidden echo_reset_processor");
__asm__(".hidden print_set_module");
__asm__(".hidden echo_GetFilterParam");
__asm__(".hidden echo_SetFilterParam");
__asm__(".hidden echo_GetProcessorParam");
__asm__(".hidden echo_SetProcessorParam");
