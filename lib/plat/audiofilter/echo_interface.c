// SPDX-License-Identifier: MIT
/* libakaudiofilter/echo_interface.c: reconstructed from the machine code of Anyka's AK3918AV130
 * libakaudiofilter, which is published without its source.
 */
#include <stdint.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <unistd.h>

/* SDK echo_interface.o: data, in the stock object's order */
union near_graph_stack_u { const void *w[45]; char bytes[180]; };
union far_graph_stack_u { const void *w[25]; char bytes[100]; };
typedef void (*echo_dump_cb)(uint32_t item_id, int32_t size, const void *data,
			     const void *meta, void *cb_dump_param,
			     uint8_t path_id);
struct echo_pcm_meta {
	int8_t nChannels;
	int8_t bitsPerSample;
	int8_t byte_align;
	int32_t sampleRate;
	uint64_t ts;
};

static void sd_null_notify(void);
static void sd_null_dump(void);
static int echo_core_set_nearDigiGain(void *echo, int nearDigiGain);
void echo_dump_internal(uint32_t item_id, int32_t size, const void *data, const void *meta, void *echo);
static void dump_synced_pair(void *echo, const int16_t *near, const int16_t *far);
static int abs16(int16_t sample);
static int echo_core_control(void *echo, void *echo_buf);
static int do_module_echo_core(void *echo, void *echo_buf);
static int init_echo_ctrl(void *echo, void *echo_input);
static void check_and_destroy_factory(void *factory);
static void load_auto_cfg_meta(void *echo);
static void echo_core_update(void *echo);
static int aec_set_param(void *echo, void *aec_param);
static void try_load_auto_cfg(void *echo, int flag);
static int samples_to_us(int samples, int sample_rate);
static int us_to_samples(int delay_us, int sample_rate);
static uint32_t ts_to_ms(uint32_t ts);
static int try_syncing(void *echo);
static int delay_us_from_frames(int frames, int sample_rate);
static void fill_graph_port(uint32_t *port, void *data, int len, int64_t ts);
static int consumed_from_peer(void *peer, void *echo, int buf_off);
static int near_path_task(void *echo);
static int echo_GetHsParam(void *module, void *hs_param);
static void print_echo_nr_params(void *nr_param);
static void print_echo_eq_params(void *eq_param);
static void print_echo_hs_params(void *param);
static void print_echo_jitterbuf_params(void *param);
static int echo_SetAslcParam(int channels, void *src, void *module, int enable, void *aslc_param);
static int echo_SetVolumeParam(void *channels, void *src, void *module, int enable, void *vol_param);
static void echo_notified_by_filter(uint32_t event, void *param, void *echo, void *filter_id);
static int restart_sync(void *echo);
static int echo_SetHsParam(void *src, void *module, void *hs_param);
void _SD_Echo_SetDebugZones(uint32_t debugZones);
void echo_core_dump_internal(uint32_t item_id, int32_t size, const void *data, void *echo);
static void echo_detach_and_close(void **slot);
int _SD_Echo_Close(void *hEcho);
static int echo_sample_bytes(int bits);
void *_SD_Echo_Open(void *echo_input);
int _SD_Echo_Reset(void *hEcho);
int _SD_Echo_Flush(void *hEcho, int hUser);
int _SD_Echo_FillFarStream(void *hEcho, unsigned char *pbuf, int len, uint64_t ts, int atomic);
int _SD_Echo_GetDacStream(void *hEcho, unsigned char *pbuf, int len, uint64_t *ts, int atomic);
int _SD_Echo_Process(void *hEcho, void *echo_buf);
int _SD_Echo_FillAdcStream(void *hEcho, unsigned char *pbuf, int len, uint64_t ts, int atomic);
int _SD_Echo_FillDacLoopback(void *hEcho, unsigned char *pbuf, int len, uint64_t ts, int atomic);
int _SD_Echo_GetResult(void *hEcho, unsigned char *pbuf, int len, uint64_t *ts, int atomic);
int _SD_Echo_GetAecParam(void *hEcho, void *aec_param);
static int32_t echo_gain_percent_1024(int16_t gain);
static int32_t echo_gain_percent_32768(int32_t value);
int _SD_Echo_SetAecParam(void *hEcho, int load, void *aec_param);
int _SD_Echo_GetNrParam(void *hEcho, void *nr_param);
int _SD_Echo_SetNrParam(void *hEcho, int load_module, void *nr_param);
int _SD_Echo_GetRnnoiseParam(void *echo, void *param);
int _SD_Echo_SetRnnoiseParam(void *echo, int load_module, void *rnnoise_param);
int _SD_Echo_GetAIDenoiseParam(void *echo, void *param);
int _SD_Echo_SetAIDenoiseParam(void *echo, int load_module, void *aidenoise_param);
int _SD_Echo_GetAgcParam(void *hEcho, void *agc_param);
int _SD_Echo_SetAgcParam(void *hEcho, int load_module, void *agc_param);
int _SD_Echo_GetNearEqParam(void *hEcho, void *eq_param);
int _SD_Echo_SetNearEqParam(void *hEcho, int load_module, void *eq_param);
int _SD_Echo_GetFarEqParam(void *hEcho, void *eq_param);
int _SD_Echo_SetFarEqParam(void *hEcho, int load_module, void *eq_param);
int _SD_Echo_GetFarNrParam(void *hEcho, void *nr_param);
int _SD_Echo_SetFarNrParam(void *hEcho, int load_module, void *nr_param);
int _SD_Echo_GetFarHowlingSuppressParam(void *hEcho, void *hs_param);
int _SD_Echo_SetFarHowlingSuppressParam(void *hEcho, int load_module, void *hs_param);
int _SD_Echo_GetNearHowlingSuppressParam(void *hEcho, void *hs_param);
int _SD_Echo_SetNearHowlingSuppressParam(void *hEcho, int load_module, void *hs_param);
int _SD_Echo_GetFarVolumeParam(void *hEcho, void *vol_param);
int _SD_Echo_SetFarVolumeParam(void *hEcho, int load_module, void *vol_param);
int _SD_Echo_GetNearVolumeParam(void *hEcho, void *vol_param);
int _SD_Echo_SetNearVolumeParam(void *hEcho, int load_module, void *vol_param);
int _SD_Echo_GetFarAslcParam(void *hEcho, void *aslc_param);
int _SD_Echo_SetFarAslcParam(void *hEcho, int load_module, void *aslc_param);
int _SD_Echo_GetNearAslcParam(void *hEcho, void *aslc_param);
int _SD_Echo_SetNearAslcParam(void *hEcho, int load_module, void *aslc_param);
int _SD_Echo_GetFarJitterBufParam(void *hEcho, void *pcmbuf_param);
int _SD_Echo_SetFarJitterBufParam(void *hEcho, int load_module, void *pcmbuf_param);
int _SD_Echo_GetNearJitterBufParam(void *hEcho, void *pcmbuf_param);
int _SD_Echo_SetNearJitterBufParam(void *hEcho, int load_module, void *pcmbuf_param);
int _SD_Echo_GetDencParam(void *hEcho, void *denc_param);
int _SD_Echo_SetDencParam(void *hEcho, int load_module, void *denc_param);

extern uintptr_t **g_sdlib_cb_V2_2;
extern uint32_t sdecho_global_zone_mask;
extern int _SD_Filter_Control(void *audio_filter, void *audio_filter_buf);
extern int32_t DEBUG_DUMP_SYNCED_PAIR;
static void dump_synced_pair(void *echo, const int16_t *near, const int16_t *far);
static int echo_core_control(void *echo, void *echo_buf);
extern const void *_SD_PcmBuf_login(void *plogInput);
extern void *_lo1OlO(void *info);
extern void *SD_Graph_Create(void *graph_info, void *port_meta, uint16_t chunk_size);
static void echo_notified_by_filter(uint32_t event, void *param, void *echo,
				    void *filter_id);
extern void echo_dump_internal(uint32_t item_id, int32_t size, const void *data,
			       const void *meta, void *echo);
static void sd_null_notify(void);
static void sd_null_dump(void);
extern char *SD_ParamFactory_EnumRefCountLessThan(void *factory, int max_count);
extern char *SD_ParamFactory_GetValue(void *factory, const char *name);
extern void SD_ParamFactory_Destroy(void *factory);
extern void *SD_ParamFactory_Create_ByCfgFile(const char *strCfg, int fileSize,
					      char *strSectionName);
extern int str_to_int(const char *str);
static void check_and_destroy_factory(void *factory);
extern int _SD_Filter_IOControl(void *audio_filter, void *param);
extern int __aeabi_idiv(int numerator, int denominator);
static void echo_core_update(void *echo);
extern int _SD_Echo_SetFarPathParam(void *hEcho, void *factory);
extern int _SD_Echo_SetNearPathParam(void *hEcho, void *factory);
extern void *SD_Graph_Get_Module_Handle(void *module);
extern int _SD_Filter_GetDataSize(void *filter);
extern int sdbuf_get_dataLen__1_2(int *buf);
extern int sdbuf_update_rp__1_2(int *buf, int len);
extern int SD_Graph_Connect_Port(void *port, void *peer);
extern void SD_Graph_Process(void *graph);
extern void SD_Graph_Disconnect_Port(void *port);
extern void *sdbuf_get_continuous_read_ptr__1_2(int *buf, int *len);
extern unsigned int _SD_Filter_GetType(void *audio_filter);
extern int echo_GetFilterParam(void *filter, void *param, unsigned int size);
static const char *const eq_type_name[];
extern int echo_SetProcessorParam(void *module, void *src, int type, int enable,
				  void *param);
extern int echo_GetProcessorParam(void *module, void *param, unsigned int size);
static int echo_SetVolumeParam(void *channels, void *src, void *module,
			       int enable, void *vol_param);
static int aec_set_param(void *echo, void *aec_param);
extern int echo_reset_processor(void *module);
extern void SD_Graph_Reset_From(void *graph, void *port);
extern const char STR_API_CHECK_FAIL_V2_2[];
extern const char STR_API_LOCK_FAIL_V2_2[];
extern void *SD_Graph_Detach_Module(void *module);
extern void SD_Graph_Destroy(void *graph);
extern void _lo1O1O(void *filter);
extern void sdbuf_destroy__1_2(int *buf, void **cb);
extern const char STR_CHECK_CHIPID_FAIL_V2_2[];
extern const char STR_MALLOC_FAIL_V2_2[];
extern const char STR_STRUCT_NOT_MEMSET_V2_2[];
static const unsigned char default_vol_param[8];
extern int sd_update_global_cb_V2_2(uintptr_t *cb);
extern int _SD_CheckAudioFilterVersion(void *filter_input);
static int init_echo_ctrl(void *echo, void *echo_input);
extern int _SD_Echo_Close(void *hEcho);
extern void *SD_Graph_Add_Processor(void *graph, void *proc_info, void *prev);
extern int SD_Graph_Attach_Module(void *module, int type, void *filter);
extern int SD_Graph_Set_Meta(void *module, void *in_meta, void *out_meta);
extern void SD_Graph_Construct(void *graph);
extern void *SD_Graph_Get_InPort(void *graph, unsigned int index);
extern void *SD_Graph_Get_OutPort(void *graph);
static int echo_core_set_nearDigiGain(void *echo, int nearDigiGain);
extern int sdbuf_init__1_2(int *buf, int size, void **cb);
static void load_auto_cfg_meta(void *echo);
extern int echo_reset_filter(void **filter);
extern void SD_Graph_Reset(void *graph);
extern int sdbuf_clear__1_2(int *buf);
static void try_load_auto_cfg(void *echo, int flag);
extern void *SD_Graph_Get_Port_Meta(void *port);
extern int _SD_Filter_PcmBuf_GetFreeSize(void *audio_filter);
extern int sdbuf_get_freeLen__1_2(int *buf);
extern int sdbuf_fill__1_2(int *buf, void *src, int len, int flag);
static int near_path_task(void *echo);
static int restart_sync(void *echo);
static int try_syncing(void *echo);
extern int sdbuf_fill_zeros__1_2(int *buf, int len, int flag);
extern const char STR_LOGIN_FAIL_V2_2[];
extern void print_set_module(void *handle, const char *name, int load,
			     int enable);
extern void *get_filter_type_logInfo(int type);
static void print_echo_nr_params(void *nr_param);
extern void sd_filter_spawn(void *filter, void *info);
extern int echo_SetFilterParam(void **filter, void *info, int type, int enable,
			       void *param);
static void print_echo_eq_params(void *eq_param);
static int echo_GetHsParam(void *module, void *hs_param);
static void print_echo_hs_params(void *param);
static int echo_SetHsParam(void *src, void *module, void *hs_param);
static int echo_SetAslcParam(int channels, void *src, void *module, int enable,
			     void *aslc_param);
static void print_echo_jitterbuf_params(void *param);

static union near_graph_stack_u near_graph_stack;
static union far_graph_stack_u far_graph_stack = { { (const void *)0x11, (const void *)0x1, 0, (const void *)0x1000160, "far_jitterBuf", (const void *)0xb, (const void *)0x1, 0, (const void *)0x1000150, "far_volume", (const void *)0x13, (const void *)0x1, 0, (const void *)0x1000140, "far_hs", (const void *)0x5, (const void *)0x1, 0, (const void *)0x1000130, "far_nr", (const void *)0x1, (const void *)0x1, 0, (const void *)0x1000120, "far_eq" } };
static const char *const eq_type_name[6] = { "none", "hpf", "lpf", "hsf", "lsf", "pf1" };
static const unsigned char default_vol_param[8] = {
	0, 128, 0, 0, 0, 0, 0, 0
};
int32_t DEBUG_DUMP_SYNCED_PAIR = 1;
uint32_t sdecho_global_zone_mask = 471;

static void sd_null_notify(void)
{
}

static void sd_null_dump(void)
{
}

static int echo_core_set_nearDigiGain(void *echo, int nearDigiGain)
{
	int16_t gain;
	int32_t scaled;
	void (*printf_cb)(const char *, ...);

	if (nearDigiGain == 0)
		nearDigiGain = 1024;
	if (*(int16_t *)((char *)echo + 0xea) == nearDigiGain)
		return 1;
	gain = (int16_t)nearDigiGain;
	*(int16_t *)((char *)echo + 0xdc) = gain;
	*(int16_t *)((char *)echo + 0xea) = gain;
	if ((sdecho_global_zone_mask & 0x10) == 0)
		return 1;
	scaled = nearDigiGain * 100 + 0x3ff;
	if (scaled < 0)
		scaled += 0x3ff;
	printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
	printf_cb("## nearDigiGain is set to %d%%\n", scaled >> 10);
	return 1;
}

void echo_dump_internal(uint32_t item_id, int32_t size, const void *data,
			const void *meta, void *echo)
{
	echo_dump_cb dump;

	dump = *(echo_dump_cb *)((char *)echo + 0x1c);
	dump(item_id, size, data, meta, *(void **)((char *)echo + 0x24),
	     *((uint8_t *)echo + 7));
}

static void dump_synced_pair(void *echo, const int16_t *near, const int16_t *far)
{
	int16_t pair[128];
	struct echo_pcm_meta meta;
	const int16_t *near_end;
	echo_dump_cb dump;
	int i;

	near_end = near + 128;
	do {
		if (far == 0) {
			memset(pair, 0, 256);
		} else {
			for (i = 0; i < 64; i++)
				pair[i * 2] = far[i];
		}
		/* stock advances far by 64 samples even after a NULL memset */
		far += 64;
		for (i = 0; i < 64; i++)
			pair[i * 2 + 1] = near[i];
		*(uint32_t *)&meta = 0;
		meta.nChannels = 2;
		meta.bitsPerSample = 16;
		meta.byte_align = 4;
		meta.sampleRate = *(int32_t *)((char *)echo + 0xc);
		meta.ts = 0;
		dump = *(echo_dump_cb *)((char *)echo + 0x1c);
		dump(0x01000030, 256, pair, &meta,
		     *(void **)((char *)echo + 0x24),
		     *((uint8_t *)echo + 7));
		near += 64;
	} while (near != near_end);
}

static int abs16(int16_t sample)
{
	uint32_t value;

	value = (uint32_t)(int32_t)sample;
	value = value - (value >> 31);
	value = value << 16;
	return (int)(((int32_t)value >> 31) ^ ((int32_t)value >> 16));
}

static int echo_core_control(void *echo, void *echo_buf)
{
	int16_t *near;
	int16_t *far;
	int16_t *out;
	int32_t aec_enable;
	int32_t frame_size;
	int16_t near_gain;
	int16_t far_gain;
	int32_t scaled;
	int clip_near;
	int loud_far;
	int clipped;
	int i;
	int32_t far_limit;
	void *echo_state;
	void **aec_entry;
	int nbytes;
	void *nr_filter;
	unsigned char filter_buf[36];
	struct echo_pcm_meta meta;
	echo_dump_cb dump;
	int ret;

	near = *(int16_t **)echo_buf;
	out = *(int16_t **)((char *)echo_buf + 16);
	clip_near = 0;
	loud_far = 0;
	if (near == 0 || out == 0)
		return 0;
	aec_enable = *(int32_t *)((char *)echo + 0xd4);
	far = *(int16_t **)((char *)echo_buf + 8);
	if (aec_enable != 0 && far == 0)
		return 0;
	frame_size = *(int32_t *)((char *)echo + 0x14);
	if (frame_size > 0) {
		near_gain = *(int16_t *)((char *)echo + 0xea);
		clipped = 0;
		for (i = 0; i < frame_size; i++) {
			scaled = ((int32_t)near_gain * (int32_t)near[i]) >> 10;
			if (scaled < -31999) {
				near[i] = -32000;
				clipped = 1;
			} else if (scaled > 31999) {
				near[i] = 32000;
				clipped = 1;
			} else {
				near[i] = (int16_t)scaled;
			}
		}
		if (clipped)
			clip_near = 1;
	}
	if (aec_enable == 0) {
		if (near != out) {
			memcpy(out, near, (size_t)frame_size << 1);
			frame_size = *(int32_t *)((char *)echo + 0x14);
		}
	} else {
		far_limit = *(int32_t *)((char *)echo + 0xec);
		echo_state = *(void **)((char *)echo + 0xf0);
		aec_entry = *(void ***)((char *)echo + 0xd0);
		if (far_limit >= 1 && frame_size >= 1) {
			if (abs16(far[0]) > far_limit) {
				loud_far = 1;
			} else {
				for (i = 1; i < frame_size; i++) {
					if (abs16(far[i]) > far_limit) {
						loud_far = 1;
						break;
					}
				}
			}
		}
		far_gain = *(int16_t *)((char *)echo + 0xe8);
		if (far_gain != 1024 && frame_size > 0) {
			for (i = 0; i < frame_size; i++)
				far[i] = (int16_t)(((int32_t)far[i] * (int32_t)far_gain) >> 10);
		}
		if (clip_near != 0)
			((int (*)(void *, int, void *))aec_entry[7])(echo_state, 31,
								    &clip_near);
		if (loud_far != 0)
			((int (*)(void *, int, void *))aec_entry[7])(echo_state, 32,
								    &loud_far);
		((void (*)(void *, int16_t *, int16_t *, int16_t *))aec_entry[3])(
			echo_state, near, far, out);
		*(uint32_t *)&meta = 0;
		meta.nChannels = 1;
		meta.bitsPerSample = 16;
		meta.byte_align = 2;
		meta.sampleRate = *(int32_t *)((char *)echo + 0xc);
		meta.ts = 0;
		dump = *(echo_dump_cb *)((char *)echo + 0x1c);
		dump(0x01000040, *(int32_t *)((char *)echo + 0x14) << 1, out, &meta,
		     *(void **)((char *)echo + 0x24), *((uint8_t *)echo + 7));
		frame_size = *(int32_t *)((char *)echo + 0x14);
	}
	nbytes = frame_size << 1;
	nr_filter = *(void **)((char *)echo + 0xf4);
	ret = nbytes;
	if (nr_filter != 0) {
		memset(filter_buf, 0, 36);
		*(void **)(filter_buf + 0) = out;
		*(int32_t *)(filter_buf + 4) = nbytes;
		*(void **)(filter_buf + 16) = out;
		*(int32_t *)(filter_buf + 20) = nbytes;
		ret = _SD_Filter_Control(nr_filter, filter_buf);
	}
	return ret / 2;
}

static int do_module_echo_core(void *echo, void *echo_buf)
{
	char *st = echo;
	char *buf = echo_buf;
	int frame_size;
	int nbytes;
	int aec_enable;
	int delay;
	int use_int;
	int64_t ts;
	int ret;
	struct {
		void *near;
		int near_len;
		void *far;
		int far_len;
		void *out;
		int out_len;
	} core_buf;

	frame_size = *(int32_t *)(st + 0x14);
	nbytes = frame_size << 1;
	core_buf.far = 0;
	core_buf.far_len = 0;
	if (nbytes > *(int32_t *)(buf + 0x30))
		return -5;
	if (nbytes > *(int32_t *)(buf + 8))
		return 0;
	aec_enable = *(int32_t *)(st + 0xd4);
	if (aec_enable != 0 && nbytes > *(int32_t *)(buf + 0xc))
		return 0;

	core_buf.near = *(void **)buf;
	core_buf.near_len = nbytes;
	core_buf.out = *(void **)(buf + 0x2c);
	core_buf.out_len = nbytes;
	ts = *(int64_t *)(buf + 0x18);

	if (nbytes < -1)
		use_int = nbytes >= -4293;
	else
		use_int = nbytes <= 4293;
	if (use_int)
		delay = (frame_size * 1000000) / *(int32_t *)(st + 0xac);
	else
		delay = (int)((float)frame_size * 1000000.0f /
			      (float)*(int32_t *)(st + 0xac));

	if (aec_enable != 0) {
		core_buf.far = *(void **)(buf + 4);
		core_buf.far_len = nbytes;
	}
	*(int64_t *)(st + 0xf8) = ts - delay;
	if (DEBUG_DUMP_SYNCED_PAIR != 0)
		dump_synced_pair(echo, core_buf.near, core_buf.far);

	ret = echo_core_control(echo, &core_buf);
	*(char **)buf = *(char **)buf + nbytes;
	*(int32_t *)(buf + 8) -= nbytes;
	ret <<= 1;
	if (aec_enable != 0) {
		*(char **)(buf + 4) = *(char **)(buf + 4) + nbytes;
		*(int32_t *)(buf + 0xc) -= nbytes;
	} else if (*(int32_t *)(buf + 0xc) != 0) {
		*(char **)(buf + 4) = *(char **)(buf + 4) + *(int32_t *)(buf + 0xc);
		*(int32_t *)(buf + 0xc) = 0;
	}
	*(int64_t *)(buf + 0x38) = -1;
	return ret;
}

static int init_echo_ctrl(void *echo, void *echo_input)
{
	unsigned char filter_input[0x104];
	void *graph_info[2];
	unsigned char port_meta[8];
	void *notify;
	void *dump;
	void *pcmbuf;
	uint8_t path_id;
	uint8_t path_type;
	uint16_t mode;
	uint32_t sample_rate;
	uint32_t hw_sample_rate;

	path_id = *((uint8_t *)echo_input + 0x24);
	*((uint8_t *)echo + 7) = path_id;
	notify = *(void **)((char *)echo_input + 0x14);
	mode = *(uint16_t *)((char *)echo_input + 0x26);
	sample_rate = *(uint32_t *)((char *)echo_input + 0x28);
	hw_sample_rate = *(uint32_t *)((char *)echo_input + 0x34);
	*(uint32_t *)((char *)echo + 0x14) = 128;
	*(uint16_t *)((char *)echo + 8) = mode;
	*(uint32_t *)((char *)echo + 0xc) = sample_rate;
	*(uint32_t *)((char *)echo + 0x10) = hw_sample_rate;
	dump = *(void **)((char *)echo_input + 0x18);

	if (notify == 0)
		notify = *(void **)((char *)echo + 0x18);
	if (dump == 0)
		dump = *(void **)((char *)echo + 0x1c);
	if (notify == 0)
		notify = (void *)sd_null_notify;
	*(void **)((char *)echo + 0x18) = notify;
	if (dump == 0)
		dump = (void *)sd_null_dump;
	*(void **)((char *)echo + 0x1c) = dump;
	*(void **)((char *)echo + 0x20) = *(void **)((char *)echo_input + 0x1c);
	*(void **)((char *)echo + 0x24) = *(void **)((char *)echo_input + 0x20);

	memset(filter_input, 0, 0x104);
	memcpy(filter_input + 4, (char *)echo_input + 4, 16);
	*(const char **)filter_input = "AudioFilter Version V2.03.08";
	*(void **)(filter_input + 0x14) = (void *)echo_notified_by_filter;
	*(void **)(filter_input + 0x18) = echo;
	*(uint32_t *)(filter_input + 0x1c) = ((uint32_t)path_id << 16) | 0x1100;
	*(const void **)(filter_input + 0x100) = _SD_PcmBuf_login(0);

	*(uint32_t *)(filter_input + 0x20) = 17;
	*(uint32_t *)(filter_input + 0x24) = *(uint32_t *)((char *)echo + 0xc);
	*(uint16_t *)(filter_input + 0x28) = *(uint16_t *)((char *)echo_input + 0x2c);
	*(uint16_t *)(filter_input + 0x2a) = *(uint16_t *)((char *)echo_input + 0x2e);
	*(uint32_t *)(filter_input + 0x30) = 20;
	path_type = *((uint8_t *)echo + 6);
	if (path_type == 0) {
		*(uint32_t *)(filter_input + 0x34) = *(uint32_t *)((char *)echo + 0x10);
		*(uint32_t *)(filter_input + 0x38) = *(uint32_t *)((char *)echo + 0xc);
	} else {
		*(uint32_t *)(filter_input + 0x34) = *(uint32_t *)((char *)echo + 0xc);
		*(uint32_t *)(filter_input + 0x38) = *(uint32_t *)((char *)echo + 0x10);
	}
	*(uint32_t *)(filter_input + 0x3c) = *(uint32_t *)((char *)echo_input + 0x38);

	pcmbuf = _lo1OlO(filter_input);
	if (pcmbuf == 0)
		return 0;
	*(void **)((char *)echo + 0x28) = pcmbuf;

	graph_info[0] = (void *)echo_dump_internal;
	graph_info[1] = echo;
	port_meta[0] = (unsigned char)*(uint16_t *)((char *)echo_input + 0x2c);
	port_meta[1] = (unsigned char)*(uint16_t *)((char *)echo_input + 0x2e);
	port_meta[2] = 0;
	port_meta[3] = 0;
	if (path_type == 0)
		*(uint32_t *)(port_meta + 4) = *(uint32_t *)((char *)echo_input + 0x28);
	else
		*(uint32_t *)(port_meta + 4) = *(uint32_t *)((char *)echo_input + 0x34);
	*(void **)((char *)echo + 0x30) =
		SD_Graph_Create(graph_info, port_meta,
				(uint16_t)(*(uint32_t *)((char *)echo + 0x14) << 1));
	*(void **)echo = ((void *(*)(int))((uintptr_t *)g_sdlib_cb_V2_2)[4])(0);
	return 1;
}

static void check_and_destroy_factory(void *factory)
{
	char *name;
	char *value;
	void (*printf_cb)(const char *, ...);

	while ((name = SD_ParamFactory_EnumRefCountLessThan(factory, 1)) != 0) {
		value = SD_ParamFactory_GetValue(factory, name);
		if (value == 0)
			continue;
		if ((sdecho_global_zone_mask & 4) == 0)
			continue;
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## warn: unrecognized param: %s=%s\n", name, value);
	}
	SD_ParamFactory_Destroy(factory);
}

/*
 * Remaining: malloc() is not checked, matching stock. The halfword at
 * echo+0x36 is the auto_audio_config_flag used later as a signed reload
 * interval; the section name lives at echo+0x3a.
 */
static void load_auto_cfg_meta(void *echo)
{
	const char *filename = "/etc/config/auto_audio_config_meta.ini";
	FILE *fp;
	long file_size;
	char *buf;
	size_t nread;
	char *section;
	void *factory;
	char *value;
	void (*printf_cb)(const char *, ...);

	fp = fopen(filename, "rt");
	if (fp == 0)
		return;

	fseek(fp, 0, SEEK_END);
	file_size = ftell(fp);
	fseek(fp, 0, SEEK_SET);
	buf = malloc((size_t)file_size + 1);
	nread = fread(buf, 1, (size_t)file_size, fp);
	buf[nread] = 0;
	fclose(fp);

	section = (char *)echo + 0x3a;
	if ((sdecho_global_zone_mask & 4) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## find auto-load configMeta \"%s\", section [%s]\n",
			  filename, section);
	}

	factory = SD_ParamFactory_Create_ByCfgFile(buf, (int)nread, section);
	free(buf);
	if (factory == 0)
		return;

	value = SD_ParamFactory_GetValue(factory, "auto_audio_config_flag");
	if (value != 0)
		*(int16_t *)((char *)echo + 0x36) = (int16_t)str_to_int(value);
	check_and_destroy_factory(factory);
}

static void echo_core_update(void *echo)
{
	struct {
		int32_t request;
		void *echo_state;
	} ctl;
	void *nr_filter;

	nr_filter = *(void **)((char *)echo + 0xf4);
	if (nr_filter == 0)
		return;
	ctl.echo_state = 0;
	if (*(int *)((char *)echo + 0xd4) != 0)
		ctl.echo_state = *(void **)((char *)echo + 0xf0);
	ctl.request = 24; /* SPEEX_PREPROCESS_SET_ECHO_STATE */
	_SD_Filter_IOControl(nr_filter, &ctl);
}

static int aec_set_param(void *echo, void *aec_param)
{
	char *ctrl = echo;
	char *param = aec_param;
	void **aec_entry;
	uint16_t tail;
	int16_t farDigiGain;
	int16_t nearDigiGain;
	int32_t farLimit;
	int32_t scaled;
	int32_t tail_arg;

	aec_entry = *(void ***)(ctrl + 0xd0);
	tail = *(uint16_t *)(param + 4);
	farDigiGain = *(int16_t *)(param + 6);
	nearDigiGain = *(int16_t *)(param + 8);
	farLimit = *(int32_t *)(param + 12);
	if (tail == 0)
		tail = 512;
	if (farDigiGain == 0)
		farDigiGain = 1024;
	if (nearDigiGain == 0)
		nearDigiGain = 1024;
	if (farLimit == 0)
		farLimit = 0x8000;
	*(uint16_t *)(param + 4) = tail;
	*(int16_t *)(param + 6) = farDigiGain;
	*(int16_t *)(param + 8) = nearDigiGain;
	*(int32_t *)(param + 12) = farLimit;

	if (*(int32_t *)param != 0) {
		if (*(uint16_t *)(ctrl + 0xd8) != tail) {
			tail_arg = tail;
			if (((int (*)(void *, int, void *))aec_entry[7])(
				    *(void **)(ctrl + 0xf0), 30, &tail_arg) == 0)
				*(uint16_t *)(ctrl + 0xd8) =
					*(uint16_t *)(param + 4);
		}
		if (*(int32_t *)(ctrl + 0xd4) == 0)
			*(unsigned char *)(ctrl + 0x88) =
				*(unsigned char *)(ctrl + 0x81) == 0;
	} else if (*(int32_t *)(ctrl + 0xd4) != 0) {
		((void (*)(void *))aec_entry[1])(*(void **)(ctrl + 0xf0));
		*(unsigned char *)(ctrl + 0x88) = 0;
	}

	farLimit = *(int32_t *)(param + 12);
	farDigiGain = *(int16_t *)(param + 6);
	*(int32_t *)(ctrl + 0xe0) = farLimit;
	*(int16_t *)(ctrl + 0xda) = farDigiGain;
	*(int32_t *)(ctrl + 0xd4) = *(int32_t *)param;
	scaled = (farLimit * farDigiGain) >> 10;
	if (scaled <= 16384)
		*(int16_t *)(ctrl + 0xe8) = farDigiGain;
	else
		*(int16_t *)(ctrl + 0xe8) =
			(int16_t)__aeabi_idiv(0x1000000, farLimit);
	*(int32_t *)(ctrl + 0xe4) = *(int32_t *)(param + 16);
	*(int32_t *)(ctrl + 0xec) = *(int32_t *)(param + 16);
	echo_core_update(echo);
	return 1;
}

/*
 * Remaining: malloc() is not checked, matching stock. The signed halfword
 * at echo+0x36 is auto_audio_config_flag: 0 disables reload, a negative
 * value loads once and is cleared to 0, and a positive value is the
 * rand() modulus used after the first attempt. Byte +0x38 records that
 * the first load was attempted; byte +0x39 records that the config file
 * was present. The section name lives at echo+0x3a.
 */
static void try_load_auto_cfg(void *echo, int flag)
{
	const char *filename = "/etc/config/auto_audio_config.ini";
	int16_t interval;
	FILE *fp;
	long file_size;
	char *buf;
	size_t nread;
	char *section;
	void *factory;
	void (*printf_cb)(const char *, ...);

	interval = *(int16_t *)((char *)echo + 0x36);
	if (interval == 0)
		return;
	if (interval < 0) {
		*(int16_t *)((char *)echo + 0x36) = 0;
	} else if (*(signed char *)((char *)echo + 0x38) == 0) {
		*((unsigned char *)echo + 0x38) = 1;
	} else {
		if (flag != 0)
			return;
		if (rand() % interval != 0)
			return;
	}

	fp = fopen(filename, "rt");
	if (*(signed char *)((char *)echo + 0x39) != 0) {
		if (fp == 0) {
			*((unsigned char *)echo + 0x39) = 0;
			return;
		}
		fclose(fp);
		return;
	}
	if (fp == 0)
		return;

	*((unsigned char *)echo + 0x39) = 1;
	fseek(fp, 0, SEEK_END);
	file_size = ftell(fp);
	fseek(fp, 0, SEEK_SET);
	buf = malloc((size_t)file_size + 1);
	nread = fread(buf, 1, (size_t)file_size, fp);
	buf[nread] = 0;
	fclose(fp);

	section = (char *)echo + 0x3a;
	if ((sdecho_global_zone_mask & 0x10) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## using auto-load configFile \"%s\", section [%s]\n",
			  filename, section);
	}

	factory = SD_ParamFactory_Create_ByCfgFile(buf, (int)nread, section);
	free(buf);
	if (factory == 0)
		return;

	if (*((unsigned char *)echo + 6) == 1)
		_SD_Echo_SetFarPathParam(echo, factory);
	else
		_SD_Echo_SetNearPathParam(echo, factory);
	check_and_destroy_factory(factory);
}

/*
 * Remaining: the +0x82 threshold is kept as (value * 80) / 100; its field
 * name is not fixed by this function. Timestamp overlap uses the low 32 bits
 * after the 64-bit delta is known to fit in a signed 32-bit range.
 */
static int samples_to_us(int samples, int sample_rate)
{
	int mag;

	mag = samples;
	if (mag < 0)
		mag = -mag;
	if (mag <= 0x862)
		return samples * 1000000 / sample_rate;
	return (int)((float)samples * 1000000.0f / (float)sample_rate);
}

static int us_to_samples(int delay_us, int sample_rate)
{
	int mag;
	int limit;

	limit = 0x7fffffff / sample_rate;
	mag = delay_us;
	if (mag < 0)
		mag = -mag;
	if (mag < limit)
		return (sample_rate * delay_us) / 1000000;
	return (int)((float)(uint32_t)delay_us * (float)sample_rate / 1000000.0f);
}

static uint32_t ts_to_ms(uint32_t ts)
{
	return (uint32_t)(((uint64_t)0x10624dd3 * (uint64_t)ts) >> 38);
}

static int try_syncing(void *echo)
{
	void (*printf_cb)(const char *, ...);
	int64_t near_ts64;
	int64_t far_ts64;
	int64_t ts_diff;
	int abs_diff;
	int near_align;
	int far_align;
	int near_len;
	int far_len;
	int min_len;
	int threshold;
	int sample_rate;
	int near_delay;
	int far_delay;
	uint32_t near_ts;
	uint32_t far_ts;
	uint32_t near_start;
	uint32_t far_start;
	uint32_t min_ts;
	uint32_t max_ts;
	int delay_us;
	int samples;
	int tail;
	int *near_buf;
	int *far_buf;
	void *jitter;

	if (*((unsigned char *)echo + 0x89) == 0 ||
	    *((unsigned char *)echo + 0x8a) == 0)
		return 0;

	near_ts64 = *(int64_t *)((char *)echo + 0xa0);
	far_ts64 = *(int64_t *)((char *)echo + 0xc0);
	ts_diff = near_ts64 - far_ts64;
	if (ts_diff != (int32_t)ts_diff) {
		if ((sdecho_global_zone_mask & 2) != 0) {
			uint32_t diff_hi;
			uint32_t diff_lo;

			diff_hi = (uint32_t)((uint64_t)ts_diff >> 32);
			diff_lo = (uint32_t)ts_diff;
			printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
			printf_cb("## WARN: tsDiff of syncBufs is too big: 0x%x %x\n",
				  diff_hi, diff_lo);
		}
		return 0;
	}

	abs_diff = (int32_t)ts_diff;
	if (abs_diff < 0)
		abs_diff = -abs_diff;
	near_align = *((signed char *)echo + 0xaa);
	far_align = *((signed char *)echo + 0xca);
	if (abs_diff > 0x30d40 &&
	    (sdecho_global_zone_mask & 0x8002) == 0x8002) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## WARN: echo last ts is not synced: %u %u\n",
			  ts_to_ms((uint32_t)near_ts64),
			  ts_to_ms((uint32_t)far_ts64));
	}

	near_buf = (int *)((char *)echo + 0x90);
	far_buf = (int *)((char *)echo + 0xb0);
	near_len = sdbuf_get_dataLen__1_2(near_buf);
	far_len = sdbuf_get_dataLen__1_2(far_buf);
	threshold = ((int)*(uint16_t *)((char *)echo + 0x82) * 80) / 100;
	min_len = near_len < far_len ? near_len : far_len;
	if (min_len > threshold) {
		jitter = SD_Graph_Get_Module_Handle(*(void **)((char *)echo + 0x74));
		if ((sdecho_global_zone_mask & 0x8002) == 0x8002) {
			printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
			printf_cb("## WARN: echo syncBufs are about to overflow: %d %d, jitterBuf size: %d\n",
				  near_len, far_len, _SD_Filter_GetDataSize(jitter));
		}
	}

	sample_rate = *(int *)((char *)echo + 0x10);
	near_ts = *(uint32_t *)((char *)echo + 0xa0);
	near_delay = samples_to_us(sdbuf_get_dataLen__1_2(near_buf) / near_align,
				   sample_rate);
	near_start = near_ts - (uint32_t)near_delay;
	far_ts = *(uint32_t *)((char *)echo + 0xc0);
	far_delay = samples_to_us(sdbuf_get_dataLen__1_2(far_buf) / far_align,
				  sample_rate);
	far_start = far_ts - (uint32_t)far_delay;

	min_ts = near_ts < far_ts ? near_ts : far_ts;
	if (min_ts > 0x039386ff) {
		max_ts = near_ts > far_ts ? near_ts : far_ts;
		if (max_ts > 0xfc6c78ff) {
			near_ts += 0x7fffffff;
			near_start += 0x7fffffff;
			far_ts += 0x7fffffff;
			far_start += 0x7fffffff;
		}
	} else {
		near_ts += 60000000;
		near_start += 60000000;
		far_ts += 60000000;
		far_start += 60000000;
	}

	if (near_start >= far_start && near_start <= far_ts) {
		if (near_start > far_start) {
			delay_us = (int)(near_start - far_start);
			samples = us_to_samples(delay_us, sample_rate);
			sdbuf_update_rp__1_2(far_buf, samples * far_align);
			if ((sdecho_global_zone_mask & 0x10000) != 0) {
				printf_cb = (void (*)(const char *, ...))
					((uintptr_t *)g_sdlib_cb_V2_2)[2];
				printf_cb("## synced: discard farSync %d samples\n",
					  samples);
			}
		}
	} else if (near_start <= far_start && far_start <= near_ts) {
		if (near_start < far_start) {
			delay_us = (int)(far_start - near_start);
			samples = us_to_samples(delay_us, sample_rate);
			sdbuf_update_rp__1_2(near_buf, samples * near_align);
			if ((sdecho_global_zone_mask & 0x8004) == 0x8004) {
				printf_cb = (void (*)(const char *, ...))
					((uintptr_t *)g_sdlib_cb_V2_2)[2];
				printf_cb("## synced: discard nearSync %d samples\n",
					  samples);
			}
		}
	} else if (near_start > far_ts) {
		tail = *(uint16_t *)((char *)echo + 0xd8);
		delay_us = samples_to_us(tail + 10, sample_rate);
		if (far_ts <= near_start - (uint32_t)delay_us)
			delay_us = (int)(far_ts - far_start);
		else
			delay_us = (int)(near_start - (uint32_t)delay_us - far_start);
		if (delay_us <= 0)
			return 0;
		samples = us_to_samples(delay_us, sample_rate);
		sdbuf_update_rp__1_2(far_buf, samples * far_align);
		if ((sdecho_global_zone_mask & 0x10000) != 0) {
			printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
			printf_cb("## not synced: discard farSync %d samples\n",
				  samples);
		}
		return 0;
	} else {
		if (near_ts >= far_start)
			return 0;
		delay_us = (int)(near_ts - near_start);
		if (delay_us <= 0)
			return 0;
		samples = us_to_samples(delay_us, sample_rate);
		sdbuf_update_rp__1_2(near_buf, samples * near_align);
		if ((sdecho_global_zone_mask & 0x8004) == 0x8004) {
			printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
			printf_cb("## not synced: discard nearSync %d samples\n",
				  samples);
		}
		return 0;
	}

	if ((sdecho_global_zone_mask & 4) != 0) {
		min_ts = *(uint32_t *)((char *)echo + 0xa0);
		if (*(uint32_t *)((char *)echo + 0xc0) <= min_ts)
			min_ts = *(uint32_t *)((char *)echo + 0xc0);
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## sync at ts %u\n", ts_to_ms(min_ts));
	}
	*((unsigned char *)echo + 0x88) = 2;
	return 1;
}

static int delay_us_from_frames(int frames, int sample_rate)
{
	int mag;

	mag = frames;
	if (mag < 0)
		mag = -mag;
	if (mag <= 0x862)
		return frames * 1000000 / sample_rate;
	return (int)((float)frames * 1000000.0f / (float)sample_rate);
}

static void fill_graph_port(uint32_t *port, void *data, int len, int64_t ts)
{
	port[0] = 0;
	port[1] = (uint32_t)len;
	port[2] = (uint32_t)len;
	port[3] = (uint32_t)(uintptr_t)data;
	*(int64_t *)(port + 4) = ts;
}

static int consumed_from_peer(void *peer, void *echo, int buf_off)
{
	int peer_pos;
	int buf_pos;

	peer_pos = *(int *)peer + *(int *)((char *)peer + 12);
	buf_pos = *(int *)((char *)echo + buf_off) +
		  *(int *)((char *)echo + buf_off + 12);
	return peer_pos - buf_pos;
}

static int near_path_task(void *echo)
{
	uint32_t near_port[8];
	uint32_t far_port[8];
	int contig_len;
	void *contig;
	int frames;
	int delay;
	int64_t ts;
	void *peer;
	int consumed;
	int progressed;
	int total;
	int *near_buf;
	int *far_buf;

	memset(near_port, 0, 32);
	memset(far_port, 0, 32);
	near_buf = (int *)((char *)echo + 0x90);
	far_buf = (int *)((char *)echo + 0xb0);
	total = 0;
	for (;;) {
		if (*((unsigned char *)echo + 0x88) != 1) {
			contig = sdbuf_get_continuous_read_ptr__1_2(near_buf, &contig_len);
			if (contig_len != 0) {
				ts = *(int64_t *)((char *)echo + 0xa0);
				frames = (sdbuf_get_dataLen__1_2(near_buf) - contig_len) /
					 *((signed char *)echo + 0xaa);
				delay = delay_us_from_frames(frames,
							     *(int32_t *)((char *)echo + 0x10));
				fill_graph_port(near_port, contig, contig_len, ts - delay);
				SD_Graph_Connect_Port(*(void **)((char *)echo + 0x50),
						      near_port);
			}
			if (*(int32_t *)((char *)echo + 0xd4) != 0) {
				contig = sdbuf_get_continuous_read_ptr__1_2(far_buf,
									   &contig_len);
				if (contig_len != 0) {
					ts = *(int64_t *)((char *)echo + 0xc0);
					frames = (sdbuf_get_dataLen__1_2(far_buf) - contig_len) /
						 *((signed char *)echo + 0xca);
					delay = delay_us_from_frames(
						frames, *(int32_t *)((char *)echo + 0x10));
					fill_graph_port(far_port, contig, contig_len,
							ts - delay);
					SD_Graph_Connect_Port(*(void **)((char *)echo + 0x54),
							      far_port);
				}
			}
		}
		SD_Graph_Process(*(void **)((char *)echo + 0x30));
		progressed = 0;
		peer = *(void **)((char *)*(void **)((char *)echo + 0x50) + 0x14);
		SD_Graph_Disconnect_Port(*(void **)((char *)echo + 0x50));
		if (peer != 0) {
			consumed = consumed_from_peer(peer, echo, 0x90);
			if (consumed != 0) {
				sdbuf_update_rp__1_2(near_buf, consumed);
				progressed = 1;
			}
		}
		peer = *(void **)((char *)*(void **)((char *)echo + 0x54) + 0x14);
		SD_Graph_Disconnect_Port(*(void **)((char *)echo + 0x54));
		if (peer != 0) {
			consumed = consumed_from_peer(peer, echo, 0xb0);
			if (consumed != 0) {
				sdbuf_update_rp__1_2(far_buf, consumed);
				progressed = progressed + 1;
				total = total + progressed;
				continue;
			}
		}
		total = total + progressed;
		if (progressed == 0)
			return total;
	}
}

static int echo_GetHsParam(void *module, void *hs_param)
{
	void *filter;
	unsigned int type;
	unsigned char buf[28];
	int ret;

	filter = SD_Graph_Get_Module_Handle(module);
	if (filter == 0)
		return 0;
	type = _SD_Filter_GetType(filter);
	if (type == 19) {
		ret = echo_GetFilterParam(filter, buf, 0x1c);
		if (ret == 0)
			return 0;
		*(uint32_t *)hs_param = *(uint32_t *)buf;
		*(int16_t *)((char *)hs_param + 12) = *(int16_t *)(buf + 14);
		*(int16_t *)((char *)hs_param + 14) = *(int16_t *)(buf + 4);
		*(int16_t *)((char *)hs_param + 16) = *(int16_t *)(buf + 10);
		*(uint32_t *)((char *)hs_param + 4) = 1;
		return ret;
	}
	if (type == 30) {
		ret = echo_GetFilterParam(filter, buf, 0x14);
		if (ret == 0)
			return 0;
		*(uint32_t *)hs_param = *(uint16_t *)buf;
		*(int16_t *)((char *)hs_param + 8) = *(int16_t *)(buf + 12);
		*(int16_t *)((char *)hs_param + 10) = *(int16_t *)(buf + 2);
		*(int16_t *)((char *)hs_param + 12) = *(int16_t *)(buf + 4);
		*(int16_t *)((char *)hs_param + 14) = *(int16_t *)(buf + 6);
		*(int16_t *)((char *)hs_param + 16) = *(int16_t *)(buf + 14);
		*(uint32_t *)((char *)hs_param + 4) = 2;
		return ret;
	}
	return 0;
}

static void print_echo_nr_params(void *nr_param)
{
	void (*printf_cb)(const char *, ...) =
		(void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];

	printf_cb("##\tnrEna           = %d\n", *(uint32_t *)nr_param);
	printf_cb("##\tnoiseSuppressDb = %d\n",
		  *(int16_t *)((char *)nr_param + 4));
}

static void print_echo_eq_params(void *eq_param)
{
	void (*printf_cb)(const char *, ...);
	int bands;
	int i;
	unsigned int type;
	char mark;

	printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
	printf_cb("##\teqmode       = %d\n", *(int32_t *)eq_param);
	printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
	printf_cb("##\tpreGain      = %d/1024\n",
		  *(int16_t *)((char *)eq_param + 4));
	printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
	bands = *(int32_t *)((char *)eq_param + 8);
	printf_cb("##\tbands        = %d\n", bands);
	if (bands <= 0)
		return;
	for (i = 0; i < bands; i++) {
		type = *((unsigned char *)eq_param + 0x5c + i);
		if (type - 1 < 5) {
			mark = *((unsigned char *)eq_param + 0x66 + i) != 0 ?
			       'x' : ' ';
			printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
			printf_cb("##\t  %c(%s, %d, %d, %d)\n", mark,
				  eq_type_name[type],
				  *(int32_t *)((char *)eq_param + 12 + i * 4),
				  *(int16_t *)((char *)eq_param + 0x34 + i * 2),
				  *(uint16_t *)((char *)eq_param + 0x48 + i * 2));
		} else {
			printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
			printf_cb("##\t  x(%d(wrong type), %d, %d, %d\n", type,
				  *(int32_t *)((char *)eq_param + 12 + i * 4),
				  *(int16_t *)((char *)eq_param + 0x34 + i * 2),
				  *(uint16_t *)((char *)eq_param + 0x48 + i * 2));
		}
	}
}

static void print_echo_hs_params(void *param)
{
	void (*printf_cb)(const char *, ...) =
		(void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];

	printf_cb("##\thsEna          = %d\n", *(int32_t *)param);
	printf_cb("##\thsAlgorithm    = %d\n", *(int32_t *)((char *)param + 4));
	printf_cb("##\thsDurationMs   = %d\n", *(int16_t *)((char *)param + 8));
	printf_cb("##\tpaprThr        = %d\n", *(int16_t *)((char *)param + 10));
	printf_cb("##\tpnprThr        = %d\n", *(int16_t *)((char *)param + 12));
	printf_cb("##\tphprThr        = %d\n", *(int16_t *)((char *)param + 14));
	printf_cb("##\tptprThr        = %d\n", *(int16_t *)((char *)param + 16));
}

static void print_echo_jitterbuf_params(void *param)
{
	void (*printf_cb)(const char *, ...) =
		(void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];

	printf_cb("##\tInputSampleRate  = %d\n", *(int32_t *)param);
	printf_cb("##\tOutputSampleRate = %d\n", *(int32_t *)((char *)param + 4));
	printf_cb("##\tbufSize          = %d\n", *(int32_t *)((char *)param + 8));
	printf_cb("##\tframeSize        = %d\n", *(uint16_t *)((char *)param + 12));
	printf_cb("##\tupperBound       = %d\n", *(int32_t *)((char *)param + 16));
}

static int echo_SetAslcParam(int channels, void *src, void *module, int enable,
		      void *aslc_param)
{
	char *param = aslc_param;
	uint16_t limit;
	int32_t look_ahead;
	int32_t attack;
	int32_t release;
	int32_t scaled;
	int32_t nstone;
	int i;
	void (*printf_cb)(const char *, ...);
	int ret;

	if (enable == 0) {
		echo_SetProcessorParam(module, *(void **)src, 11, 0, 0);
		return 1;
	}

	limit = *(uint16_t *)(param + 2);
	look_ahead = *(int32_t *)(param + 16);
	attack = *(int32_t *)(param + 20);
	release = *(int32_t *)(param + 24);
	if (limit == 0)
		limit = 0x8000;
	if (look_ahead == 0)
		look_ahead = 6;
	if (attack == 0)
		attack = 3;
	if (release == 0)
		release = 300;
	*(uint16_t *)(param + 14) = (uint16_t)(channels << 1);
	*(uint16_t *)(param + 2) = limit;
	*(int32_t *)(param + 16) = look_ahead;
	*(int32_t *)(param + 20) = attack;
	*(int32_t *)(param + 24) = release;

	if ((sdecho_global_zone_mask & 0x10) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("##\taslcLimitLevel    = %d%%\n",
			  (int)(limit * 100 + 0x7fff) >> 15);
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("##\taslcStartLevel    = %d%%\n",
			  (int)(*(uint16_t *)(param + 4) * 100 + 0x7fff) >> 15);
		scaled = *(int32_t *)(param + 8) * 100 + 0x3ff;
		if (scaled < 0)
			scaled += 0x3ff;
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("##\tvol_dB            = %d/100 dB\n", scaled >> 10);
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("##\tjointChannels     = %d\n",
			  *(uint16_t *)(param + 12));
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("##\tlookAheadTime     = %dms\n",
			  *(int32_t *)(param + 16));
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("##\tgainAttackTime    = %dms\n",
			  *(int32_t *)(param + 20));
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("##\tgainReleaseTime   = %dms\n",
			  *(int32_t *)(param + 24));
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("##\taslcPreset        = %d\n",
			  *(int32_t *)(param + 28));
		nstone = *(int32_t *)(param + 32);
		if (nstone != 0) {
			printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
			printf_cb("##\tMileStone:\n");
			if (*(int32_t *)(param + 32) > 0) {
				i = 0;
				do {
					printf_cb = (void (*)(const char *, ...))
						((uintptr_t *)g_sdlib_cb_V2_2)[2];
					printf_cb("##\t  (%d, %d)\n",
						  *(int32_t *)(param + 36 + i * 8),
						  *(int32_t *)(param + 40 + i * 8));
					i++;
				} while (i < *(int32_t *)(param + 32));
			}
		}
	}

	ret = echo_SetProcessorParam(module, *(void **)src, 11, 1, aslc_param);
	return ret != 0;
}

static int echo_SetVolumeParam(void *channels, void *src, void *module, int enable,
			void *vol_param)
{
	unsigned char aslc_param[0x74];
	int32_t limit;
	int32_t scaled;
	void (*printf_cb)(const char *, ...);
	int ret;

	memset(aslc_param, 0, 0x74);
	if (enable == 0) {
		echo_SetProcessorParam(module, *(void **)src, 11, 0, 0);
		return 1;
	}

	limit = *(int32_t *)vol_param;
	if (limit == 0)
		limit = 0x8000;
	*(int32_t *)vol_param = limit;

	if ((sdecho_global_zone_mask & 0x10) != 0) {
		scaled = limit * 100 + 0x7fff;
		if (scaled < 0)
			scaled += 0x7fff;
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("##\tlimit        = %d%%\n", scaled >> 15);
		if ((sdecho_global_zone_mask & 0x10) != 0) {
			scaled = *(int32_t *)((char *)vol_param + 4) * 100 + 0x3ff;
			if (scaled < 0)
				scaled += 0x3ff;
			printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
			printf_cb("##\tvol_dB       = %d/100 dB\n", scaled >> 10);
		}
	}

	ret = echo_GetProcessorParam(module, aslc_param, 0x74);
	if (ret == 0) {
		memset(aslc_param, 0, 0x74);
		aslc_param[0] = 1;
		*(uint16_t *)(aslc_param + 14) = (uint16_t)(*(int32_t *)channels << 1);
		*(uint16_t *)(aslc_param + 12) = 2;
		*(int32_t *)(aslc_param + 16) = 6;
		*(int32_t *)(aslc_param + 20) = 3;
		*(int32_t *)(aslc_param + 24) = 300;
		*(int32_t *)(aslc_param + 28) = 0;
	}

	*(uint16_t *)(aslc_param + 2) = *(uint16_t *)vol_param;
	*(uint16_t *)(aslc_param + 4) = *(uint16_t *)vol_param;
	*(int32_t *)(aslc_param + 8) = *(int32_t *)((char *)vol_param + 4);
	ret = echo_SetProcessorParam(module, *(void **)src, 11, 1, aslc_param);
	return ret != 0;
}

/*
 * Remaining: stock compares the second filter event against 0x30230000
 * (FILTER_EVENT_BASE | 0x23<<16). The current public header's
 * FILTER_EVENT_NNE_TASK is one type later after enum growth.
 * The fourth callback argument (filterId) is unused. Howling volume
 * ducking is -6 dB per active frequency, applied as Q15 gain from
 * powf(10, -6*n/20) and Q10 vol_dB of -0x1800*n; a non-positive cached
 * vol_dB is added, a positive cached vol_dB is ignored.
 */
static void echo_notified_by_filter(uint32_t event, void *param, void *echo,
			     void *filter_id)
{
	struct {
		uint32_t howlingFreq;
		uint8_t trigger;
		uint8_t nHowlingFreq;
		uint8_t pad[2];
		uint64_t ts;
		uint32_t flags;
	} howling;
	int32_t vol_param[2];
	void (*notify)(uint32_t, void *, void *, uint8_t);
	void (*printf_cb)(const char *, ...);
	void *module;
	int32_t *cached_vol;
	uint8_t trigger;
	uint8_t nHowlingFreq;
	int32_t vol_dB;
	int q15;

	(void)filter_id;

	if (event != 0x30130000) {
		if (event == 0x30230000) {
			notify = *(void (**)(uint32_t, void *, void *, uint8_t))
				((char *)echo + 0x18);
			notify(4, param, *(void **)((char *)echo + 0x20),
			       *((uint8_t *)echo + 7));
		}
		return;
	}

	howling.howlingFreq = *(uint32_t *)param;
	howling.trigger = *((uint8_t *)param + 4);
	howling.nHowlingFreq = *((uint8_t *)param + 5);
	howling.ts = 0;
	howling.flags = 1;

	if ((sdecho_global_zone_mask & 0x100) != 0) {
		printf_cb = (void (*)(const char *, ...))
			((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## howling %s on %dHz in path %x\n",
			  howling.trigger == 0 ? "falls" : "arises",
			  (int)howling.howlingFreq, *((uint8_t *)echo + 7));
	}

	notify = *(void (**)(uint32_t, void *, void *, uint8_t))
		((char *)echo + 0x18);
	notify(3, &howling, *(void **)((char *)echo + 0x20),
	       *((uint8_t *)echo + 7));
	if ((howling.flags & 1) != 0)
		return;

	if (*((uint8_t *)echo + 6) == 0) {
		module = *(void **)((char *)echo + 0x70);
		cached_vol = (int32_t *)((char *)echo + 0x78);
	} else {
		module = *(void **)((char *)echo + 0x64);
		cached_vol = (int32_t *)((char *)echo + 0x6c);
	}

	trigger = *((uint8_t *)param + 4);
	nHowlingFreq = *((uint8_t *)param + 5);
	if (trigger != 1 && nHowlingFreq == 0) {
		vol_param[0] = cached_vol[0];
		vol_param[1] = cached_vol[1];
	} else {
		q15 = (int)(powf(10.0f,
				 (float)(-6 * (int)nHowlingFreq) / 20.0f) *
			    32768.0f);
		vol_param[0] = (cached_vol[0] * q15) >> 15;
		vol_dB = -0x1800 * (int32_t)nHowlingFreq;
		if (cached_vol[1] <= 0)
			vol_dB += cached_vol[1];
		vol_param[1] = vol_dB;
	}

	if ((sdecho_global_zone_mask & 0x110) == 0x110) {
		printf_cb = (void (*)(const char *, ...))
			((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## hs change volume:\n");
	}

	echo_SetVolumeParam((char *)echo + 0x14, (char *)echo + 0x28, module, 1,
			    vol_param);
}

static int restart_sync(void *echo)
{
	unsigned char aec_param[20];
	void (*printf_cb)(const char *, ...);
	int ret;

	if ((sdecho_global_zone_mask & 0x8004) == 0x8004) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## restart sync\n");
	}
	memcpy(aec_param, (char *)echo + 0xd4, 0x14);
	*(int32_t *)aec_param = 0;
	aec_set_param(echo, aec_param);
	*(int32_t *)aec_param = 1;
	aec_set_param(echo, aec_param);
	ret = echo_reset_processor(*(void **)((char *)echo + 0x60));
	if (ret != 0) {
		SD_Graph_Reset_From(*(void **)((char *)echo + 0x30),
				    *(void **)((char *)echo + 0x64));
		return 1;
	}
	return 0;
}

/* stock: echo_SetHsParam.isra.10.part.11, enable specialized to 1 */
static int echo_SetHsParam(void *src, void *module, void *hs_param)
{
	void *filter;
	unsigned int type;
	int32_t algorithm;
	unsigned char param[28];
	int ret;

	filter = SD_Graph_Get_Module_Handle(module);
	if (filter != 0) {
		type = _SD_Filter_GetType(filter);
		algorithm = *(int32_t *)((char *)hs_param + 4);
		if (type == 19) {
			if (algorithm == 1)
				goto apply_hs1;
		} else if (algorithm == 2) {
			goto apply_hs2;
		}
		if (algorithm != 2)
			echo_SetProcessorParam(module, 0, (int)type, 0, 0);
	}

	algorithm = *(int32_t *)((char *)hs_param + 4);
	if (algorithm == 2) {
apply_hs2:
		*(uint32_t *)(param + 8) = 0;
		*(uint32_t *)(param + 12) = 0;
		*(uint32_t *)(param + 16) = 0;
		*(uint16_t *)param = (uint16_t)*(uint32_t *)hs_param;
		*(uint16_t *)(param + 2) = *(uint16_t *)((char *)hs_param + 10);
		*(uint16_t *)(param + 4) = *(uint16_t *)((char *)hs_param + 12);
		*(uint16_t *)(param + 6) = *(uint16_t *)((char *)hs_param + 14);
		*(uint16_t *)(param + 12) = *(uint16_t *)((char *)hs_param + 8);
		ret = echo_SetProcessorParam(module, *(void **)src, 30, 1, param);
		return ret != 0;
	}

apply_hs1:
	*(uint32_t *)(param + 4) = 0;
	*(uint32_t *)(param + 8) = 0;
	*(uint32_t *)(param + 12) = 0;
	*(uint32_t *)(param + 16) = 0;
	*(uint32_t *)(param + 20) = 0;
	*(uint32_t *)(param + 24) = 0;
	*(uint32_t *)param = *(uint32_t *)hs_param;
	*(uint16_t *)(param + 4) = *(uint16_t *)((char *)hs_param + 14);
	*(uint16_t *)(param + 10) = *(uint16_t *)((char *)hs_param + 16);
	*(uint16_t *)(param + 14) = *(uint16_t *)((char *)hs_param + 12);
	ret = echo_SetProcessorParam(module, *(void **)src, 19, 1, param);
	return ret != 0;
}

void _SD_Echo_SetDebugZones(uint32_t debugZones)
{
	void (*printf_cb)(const char *, ...) =
		(void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];

	if (printf_cb != 0)
		printf_cb("## _SD_Echo_SetDebugZones 0x%x\n", debugZones);
	sdecho_global_zone_mask = debugZones;
}

/* stock leaves the padding byte after byte_align uninitialized */
void echo_core_dump_internal(uint32_t item_id, int32_t size, const void *data,
			     void *echo)
{
	struct echo_pcm_meta meta;
	echo_dump_cb dump;

	meta.nChannels = 1;
	meta.bitsPerSample = 16;
	meta.byte_align = 2;
	meta.sampleRate = *(int32_t *)((char *)echo + 0xac);
	meta.ts = *(uint64_t *)((char *)echo + 0xf8);
	dump = *(echo_dump_cb *)((char *)echo + 0x1c);
	dump(item_id, size, data, &meta, *(void **)((char *)echo + 0x24),
	     *((uint8_t *)echo + 7));
}

static void echo_detach_and_close(void **slot)
{
	void *module;
	void *filter;

	module = *slot;
	if (module == 0)
		return;
	filter = SD_Graph_Detach_Module(module);
	if (filter != 0)
		_lo1O1O(filter);
	*slot = 0;
}

int _SD_Echo_Close(void *hEcho)
{
	char *echo = hEcho;
	void (*printf_cb)(const char *, ...);
	void (*lock_cb)(void *);
	void (*unlock_cb)(void *);
	void (*destroy_lock_cb)(void *);
	void (*free_cb)(void *);
	uint16_t flags;
	uint16_t locked;
	int pending;
	void **slot;
	void **end;
	void *node;
	void *next;
	void *module;

	if (hEcho == 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2, "_SD_Echo_Close", "hEcho");
		return 0;
	}

	lock_cb = (void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[6];
	lock_cb(*(void **)echo);
	if ((sdecho_global_zone_mask & 8) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## ++ %s (%p)\n", "_SD_Echo_Close", hEcho);
	}
	if ((sdecho_global_zone_mask & 0x80) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## _SD_Echo_Close (%p)\n", hEcho);
	}

	flags = *(uint16_t *)(echo + 4);
	if (*((unsigned char *)echo + 6) != 0) {
		locked = (uint16_t)(flags & 0x81b8);
		if (locked != 0) {
			printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
			/* stock omits the locked-mask argument the format string expects */
			printf_cb(STR_API_LOCK_FAIL_V2_2, "_SD_Echo_Close");
			flags = *(uint16_t *)(echo + 4);
		}
		*(uint16_t *)(echo + 4) = (uint16_t)(flags | 0x8000);
		echo_detach_and_close((void **)(echo + 0x58));
		echo_detach_and_close((void **)(echo + 0x5c));
		echo_detach_and_close((void **)(echo + 0x60));
		echo_detach_and_close((void **)(echo + 0x64));
		echo_detach_and_close((void **)(echo + 0x68));
	} else {
		locked = (uint16_t)(flags & 0x80a7);
		if (locked != 0) {
			printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
			/* stock omits the locked-mask argument the format string expects */
			printf_cb(STR_API_LOCK_FAIL_V2_2, "_SD_Echo_Close");
			flags = *(uint16_t *)(echo + 4);
		}
		*(uint16_t *)(echo + 4) = (uint16_t)(flags | 0x8000);
		module = *(void **)(echo + 0x64);
		if (module != 0)
			SD_Graph_Detach_Module(module);
		if (*(void **)(echo + 0xf0) != 0) {
			(*(void (**)(void *))(*(char **)(echo + 0xd0) + 8))(
				*(void **)(echo + 0xf0));
		}
		if (*(void **)(echo + 0xf4) != 0) {
			_lo1O1O(*(void **)(echo + 0xf4));
			*(void **)(echo + 0xf4) = 0;
		}
		if (*(void **)(echo + 0x9c) != 0) {
			pending = sdbuf_get_dataLen__1_2((int *)(echo + 0x90));
			if (pending > *(int8_t *)(echo + 0xaa) * *(int32_t *)(echo + 0x14) &&
			    (sdecho_global_zone_mask & 0x80) != 0) {
				printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
				printf_cb("## nearSyncBuf pending %d B\n", pending);
			}
			sdbuf_destroy__1_2((int *)(echo + 0x90), (void **)g_sdlib_cb_V2_2);
		}
		if (*(void **)(echo + 0xbc) != 0) {
			pending = sdbuf_get_dataLen__1_2((int *)(echo + 0xb0));
			if (pending > *(int8_t *)(echo + 0xca) * *(int32_t *)(echo + 0x14) &&
			    (sdecho_global_zone_mask & 0x80) != 0) {
				printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
				printf_cb("## farSyncBuf pending %d B\n", pending);
			}
			sdbuf_destroy__1_2((int *)(echo + 0xb0), (void **)g_sdlib_cb_V2_2);
		}
		echo_detach_and_close((void **)(echo + 0x5c));
		echo_detach_and_close((void **)(echo + 0x60));
		echo_detach_and_close((void **)(echo + 0x68));
		echo_detach_and_close((void **)(echo + 0x6c));
		echo_detach_and_close((void **)(echo + 0x70));
		echo_detach_and_close((void **)(echo + 0x74));

		slot = (void **)(echo + 0xfc);
		end = (void **)(echo + 0x108);
		do {
			slot++;
			node = *slot;
			while (node != 0) {
				_lo1O1O(*(void **)((char *)node + 0x18));
				next = *(void **)((char *)node + 0x1c);
				free_cb = (void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[1];
				free_cb(node);
				node = next;
			}
		} while (slot != end);
	}

	if (*(void **)(echo + 0x30) != 0) {
		SD_Graph_Destroy(*(void **)(echo + 0x30));
		*(void **)(echo + 0x30) = 0;
	}
	unlock_cb = (void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[7];
	unlock_cb(*(void **)echo);
	destroy_lock_cb = (void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[5];
	destroy_lock_cb(*(void **)echo);
	free_cb = (void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[1];
	free_cb(hEcho);
	if ((sdecho_global_zone_mask & 8) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## -- %s (%p)\n", "_SD_Echo_Close", hEcho);
	}
	return 1;
}

static int echo_sample_bytes(int bits)
{
	int bytes;

	if (bits < 0)
		bits += 7;
	bytes = bits >> 3;
	if (bytes == 3)
		return 4;
	return bytes;
}

/*
 * Remaining: mmap of /dev/mem is not checked. Far-path Set_Meta leaves
 * meta[2] and meta[3] uninitialized. D-ENC Set_Meta only overwrites
 * channels. Processor handles for synced_near and synced_far are discarded.
 */
void *_SD_Echo_Open(void *echo_input)
{
	char *in = echo_input;
	void (*printf_cb)(const char *, ...);
	void *(*malloc_cb)(unsigned int);
	void *handle;
	void *proc;
	void *map;
	signed char meta[8];
	uint32_t chip;
	uint32_t hw_sample_rate;
	uint32_t jitter_buf_len;
	uint16_t sync_buf_len;
	uint16_t mode;
	uint16_t channels;
	int fd;
	int bits;
	int sample_bytes;
	int sync_compensate;
	int denc;
	const char *path_name;

	if (echo_input == 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2, "_SD_Echo_Open", "echo_input");
		return 0;
	}
	if (*(const char **)in == 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2, "_SD_Echo_Open",
			  "echo_input->strVersion");
		return 0;
	}
	if (sd_update_global_cb_V2_2((uintptr_t *)(in + 4)) == 0)
		return 0;
	if (_SD_CheckAudioFilterVersion(echo_input) == 0)
		return 0;

	fd = open("/dev/mem", 0);
	if (fd <= 0) {
		/* stock treats fd 0 as failure as well as a negative fd */
		if ((sdecho_global_zone_mask & 1) != 0) {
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
	if ((sdecho_global_zone_mask & 0x40) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## --%s, Echo--\n", "AudioFilter Version V2.03.08");
	}

	hw_sample_rate = *(uint32_t *)(in + 0x34);
	jitter_buf_len = *(uint32_t *)(in + 0x38);
	sync_buf_len = *(uint16_t *)(in + 0x3e);
	if (hw_sample_rate == 0)
		hw_sample_rate = *(uint32_t *)(in + 0x28);
	if (jitter_buf_len == 0)
		jitter_buf_len = 1024;
	if (sync_buf_len == 0)
		sync_buf_len = 1024;
	*(uint32_t *)(in + 0x34) = hw_sample_rate;
	*(uint32_t *)(in + 0x38) = jitter_buf_len;
	*(uint16_t *)(in + 0x3e) = sync_buf_len;

	if ((sdecho_global_zone_mask & 0x10) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("##\tpathId        = %d\n", *((unsigned char *)in + 0x24));
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("##\tmode          = 0x%x\n", *(uint16_t *)(in + 0x26));
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("##\tsample rate   = %d\n", *(uint32_t *)(in + 0x28));
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("##\thw sr         = %d\n", *(uint32_t *)(in + 0x34));
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("##\tchannels      = %d\n", *(uint16_t *)(in + 0x2c));
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("##\tbit depth     = %d\n", *(uint16_t *)(in + 0x2e));
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("##\tjitterBufLen  = %d\n", *(uint32_t *)(in + 0x38));
		if (*(int16_t *)(in + 0x26) >= 0) {
			printf_cb = (void (*)(const char *, ...))
				((uintptr_t *)g_sdlib_cb_V2_2)[2];
			printf_cb("##\tsyncedInputs  = %d\n", *(uint16_t *)(in + 0x3c));
			printf_cb = (void (*)(const char *, ...))
				((uintptr_t *)g_sdlib_cb_V2_2)[2];
			printf_cb("##\tsyncBufLen    = %d\n", *(uint16_t *)(in + 0x3e));
			printf_cb = (void (*)(const char *, ...))
				((uintptr_t *)g_sdlib_cb_V2_2)[2];
			printf_cb("##\tsyncCompensate= %d\n", *(int32_t *)(in + 0x40));
		}
	}

	if (*(uint16_t *)(in + 0x2e) != 16) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## ERROR! ");
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("Echo don't support bit depth other than 16\n");
		return 0;
	}
	if (*(uint32_t *)(in + 0x30) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_STRUCT_NOT_MEMSET_V2_2);
	}

	mode = *(uint16_t *)(in + 0x26);
	if ((mode & 0x8000) == 0) {
		denc = mode & 0x40;
		channels = *(uint16_t *)(in + 0x2c);
		if (denc != 0 && channels != 1) {
			printf_cb = (void (*)(const char *, ...))
				((uintptr_t *)g_sdlib_cb_V2_2)[2];
			printf_cb("## ERROR! ");
			printf_cb = (void (*)(const char *, ...))
				((uintptr_t *)g_sdlib_cb_V2_2)[2];
			printf_cb("Echo don't support multi-channel when using D-ENC\n");
			handle = 0;
			goto out;
		}

		malloc_cb = (void *(*)(unsigned int))((uintptr_t *)g_sdlib_cb_V2_2)[0];
		handle = malloc_cb(0x110);
		if (handle == 0) {
			if ((sdecho_global_zone_mask & 1) != 0) {
				printf_cb = (void (*)(const char *, ...))
					((uintptr_t *)g_sdlib_cb_V2_2)[2];
				printf_cb(STR_MALLOC_FAIL_V2_2, "echo handle");
			}
			goto out;
		}
		memset(handle, 0, 0x110);
		*((unsigned char *)handle + 6) = 0;
		if (init_echo_ctrl(handle, echo_input) == 0) {
			if ((sdecho_global_zone_mask & 1) != 0) {
				printf_cb = (void (*)(const char *, ...))
					((uintptr_t *)g_sdlib_cb_V2_2)[2];
				printf_cb("## err: init echo ctrl failed\n");
			}
			_SD_Echo_Close(handle);
			handle = 0;
			goto out;
		}

		*((unsigned char *)handle + 0x80) = denc != 0;
		*((unsigned char *)handle + 0x81) =
			(unsigned char)*(uint16_t *)(in + 0x3c);
		*(uint16_t *)((char *)handle + 0x82) = *(uint16_t *)(in + 0x3e);
		sync_compensate = *(int32_t *)(in + 0x40);
		if ((uint32_t)sync_compensate + 0x862u > 0x10c4u)
			*(int32_t *)((char *)handle + 0x84) =
				(int)((float)sync_compensate * 1000000.0f /
				      (float)*(int32_t *)((char *)handle + 0x10));
		else
			*(int32_t *)((char *)handle + 0x84) =
				(1000000 * sync_compensate) /
				*(int32_t *)((char *)handle + 0x10);
		memcpy((char *)handle + 0x78, default_vol_param, 8);

		proc = SD_Graph_Add_Processor(*(void **)((char *)handle + 0x30),
					      near_graph_stack.bytes, 0);
		*(void **)((char *)handle + 0x74) = proc;
		SD_Graph_Attach_Module(proc, 17, *(void **)((char *)handle + 0x28));
		bits = *(signed char *)(in + 0x2e);
		channels = *(uint16_t *)(in + 0x2c);
		sample_bytes = echo_sample_bytes(bits);
		if (sample_bytes != 3)
			sample_bytes &= 0xff;
		meta[0] = (signed char)channels;
		meta[1] = (signed char)bits;
		meta[2] = (signed char)((int)channels * sample_bytes);
		*(uint32_t *)(meta + 4) = *(uint32_t *)(in + 0x34);
		SD_Graph_Set_Meta(*(void **)((char *)handle + 0x74), meta, 0);

		proc = SD_Graph_Add_Processor(*(void **)((char *)handle + 0x30),
					      near_graph_stack.bytes + 0x14, proc);
		*(void **)((char *)handle + 0x70) = proc;
		proc = SD_Graph_Add_Processor(*(void **)((char *)handle + 0x30),
					      near_graph_stack.bytes + 0x28, proc);
		*(void **)((char *)handle + 0x6c) = proc;
		proc = SD_Graph_Add_Processor(*(void **)((char *)handle + 0x30),
					      near_graph_stack.bytes + 0x3c, proc);
		*(void **)((char *)handle + 0x68) = proc;
		proc = SD_Graph_Add_Processor(*(void **)((char *)handle + 0x30),
					      near_graph_stack.bytes + 0x50, proc);
		*(void **)((char *)handle + 0x64) = proc;
		SD_Graph_Attach_Module(proc, 20, handle);
		echo_core_set_nearDigiGain(handle, 0);
		proc = SD_Graph_Add_Processor(*(void **)((char *)handle + 0x30),
					      near_graph_stack.bytes + 0x64, proc);
		proc = SD_Graph_Add_Processor(*(void **)((char *)handle + 0x30),
					      near_graph_stack.bytes + 0x78, proc);
		*(void **)((char *)handle + 0x60) = proc;
		if (*((unsigned char *)handle + 0x80) != 0) {
			proc = SD_Graph_Add_Processor(*(void **)((char *)handle + 0x30),
						      near_graph_stack.bytes + 0x8c, proc);
			*(void **)((char *)handle + 0x5c) = proc;
			meta[0] = 2;
			SD_Graph_Set_Meta(proc, meta, 0);
		}

		bits = meta[1];
		sample_bytes = echo_sample_bytes(bits);
		if (sample_bytes != 3)
			sample_bytes &= 0xff;
		meta[2] = (signed char)(meta[0] * sample_bytes);
		memcpy((char *)handle + 0xa8, meta, 8);
		SD_Graph_Add_Processor(*(void **)((char *)handle + 0x30),
				       near_graph_stack.bytes + 0xa0,
				       *(void **)((char *)handle + 0x64));
		bits = meta[1];
		sample_bytes = echo_sample_bytes(bits);
		meta[0] = 1;
		meta[2] = (signed char)sample_bytes;
		memcpy((char *)handle + 0xc8, meta, 8);
		SD_Graph_Construct(*(void **)((char *)handle + 0x30));
		*(void **)((char *)handle + 0x50) =
			SD_Graph_Get_InPort(*(void **)((char *)handle + 0x30), 0);
		*(void **)((char *)handle + 0x54) =
			SD_Graph_Get_InPort(*(void **)((char *)handle + 0x30), 1);
		*(void **)((char *)handle + 0x58) =
			SD_Graph_Get_OutPort(*(void **)((char *)handle + 0x30));
		if (*((unsigned char *)handle + 0x81) == 0 &&
		    sdbuf_init__1_2((int *)((char *)handle + 0x90),
				    *(uint16_t *)((char *)handle + 0x82),
				    (void **)g_sdlib_cb_V2_2) == 0) {
			_SD_Echo_Close(handle);
			handle = 0;
			goto out;
		}
		sprintf((char *)handle + 0x3a, "auto_near_path_%d",
			*((unsigned char *)handle + 7));
		load_auto_cfg_meta(handle);
	} else {
		malloc_cb = (void *(*)(unsigned int))((uintptr_t *)g_sdlib_cb_V2_2)[0];
		handle = malloc_cb(0x74);
		if (handle == 0) {
			if ((sdecho_global_zone_mask & 1) != 0) {
				printf_cb = (void (*)(const char *, ...))
					((uintptr_t *)g_sdlib_cb_V2_2)[2];
				printf_cb(STR_MALLOC_FAIL_V2_2, "echo far handle");
			}
			goto out;
		}
		memset(handle, 0, 0x74);
		*((unsigned char *)handle + 6) = 1;
		if (init_echo_ctrl(handle, echo_input) == 0) {
			if ((sdecho_global_zone_mask & 1) != 0) {
				printf_cb = (void (*)(const char *, ...))
					((uintptr_t *)g_sdlib_cb_V2_2)[2];
				printf_cb("## err: init echo far ctrl failed\n");
			}
			_SD_Echo_Close(handle);
			handle = 0;
			goto out;
		}

		memcpy((char *)handle + 0x6c, default_vol_param, 8);
		proc = SD_Graph_Add_Processor(*(void **)((char *)handle + 0x30),
					      far_graph_stack.bytes, 0);
		*(void **)((char *)handle + 0x68) = proc;
		SD_Graph_Attach_Module(proc, 17, *(void **)((char *)handle + 0x28));
		meta[0] = (signed char)*(uint16_t *)(in + 0x2c);
		meta[1] = (signed char)*(uint16_t *)(in + 0x2e);
		*(uint32_t *)(meta + 4) = *(uint32_t *)(in + 0x28);
		SD_Graph_Set_Meta(*(void **)((char *)handle + 0x68), meta, 0);
		proc = SD_Graph_Add_Processor(*(void **)((char *)handle + 0x30),
					      far_graph_stack.bytes + 0x14, proc);
		*(void **)((char *)handle + 0x64) = proc;
		proc = SD_Graph_Add_Processor(*(void **)((char *)handle + 0x30),
					      far_graph_stack.bytes + 0x28, proc);
		*(void **)((char *)handle + 0x60) = proc;
		proc = SD_Graph_Add_Processor(*(void **)((char *)handle + 0x30),
					      far_graph_stack.bytes + 0x3c, proc);
		*(void **)((char *)handle + 0x5c) = proc;
		proc = SD_Graph_Add_Processor(*(void **)((char *)handle + 0x30),
					      far_graph_stack.bytes + 0x50, proc);
		*(void **)((char *)handle + 0x58) = proc;
		SD_Graph_Construct(*(void **)((char *)handle + 0x30));
		*(void **)((char *)handle + 0x50) =
			SD_Graph_Get_InPort(*(void **)((char *)handle + 0x30), 0);
		*(void **)((char *)handle + 0x54) =
			SD_Graph_Get_OutPort(*(void **)((char *)handle + 0x30));
		sprintf((char *)handle + 0x3a, "auto_far_path_%d",
			*((unsigned char *)handle + 7));
		load_auto_cfg_meta(handle);
	}

out:
	if ((sdecho_global_zone_mask & 0x40) != 0) {
		mode = *(uint16_t *)(in + 0x26);
		path_name = "far_path";
		if ((mode & 0x8000) == 0)
			path_name = "near_path";
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## _SD_Echo_Open %s (%p), pathId:%d, mode:0x%x\n",
			  path_name, handle, *((unsigned char *)in + 0x24), mode);
	}
	return handle;
}

/*
 * Remaining: lock-fail printf omits the locked-mask argument, matching
 * _SD_Echo_Close. Filter-list reset ignores echo_reset_filter's result.
 */
int _SD_Echo_Reset(void *hEcho)
{
	void (*printf_cb)(const char *, ...);
	uint16_t flags;
	uint16_t locked;
	int ret;
	unsigned char aec_param[20];
	int32_t aec_enable;
	void *handle;
	void *node;
	int i;
	struct {
		int32_t request;
		void **echo;
	} ctl;

	if (hEcho == 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2, "_SD_Echo_Reset", "hEcho");
		return 0;
	}
	if (*((unsigned char *)hEcho + 6) > 1) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2, "_SD_Echo_Reset",
			  "pCtrl->pathType == 0 || pCtrl->pathType == 1");
		return 0;
	}

	((void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[6])(*(void **)hEcho);
	if ((sdecho_global_zone_mask & 8) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## ++ %s (%p)\n", "_SD_Echo_Reset", hEcho);
	}
	if ((sdecho_global_zone_mask & 0x100) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## %s (%p)\n", "_SD_Echo_Reset", hEcho);
	}

	flags = *(uint16_t *)((char *)hEcho + 4);
	if (*((unsigned char *)hEcho + 6) == 0) {
		locked = (uint16_t)(flags & 0x80a7);
		if (locked != 0) {
			printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
			/* stock omits the locked-mask argument the format string expects */
			printf_cb(STR_API_LOCK_FAIL_V2_2, "_SD_Echo_Reset");
			flags = *(uint16_t *)((char *)hEcho + 4);
		}
		*(uint16_t *)((char *)hEcho + 4) = (uint16_t)(flags | 0x80);
		if (*((unsigned char *)hEcho + 0x81) == 0) {
			sdbuf_clear__1_2((int *)((char *)hEcho + 0x90));
			*((unsigned char *)hEcho + 0x89) = 0;
			sdbuf_clear__1_2((int *)((char *)hEcho + 0xb0));
			*((unsigned char *)hEcho + 0x8a) = 0;
		}
		ret = echo_reset_processor(*(void **)((char *)hEcho + 0x60));
		if (ret != 0) {
			SD_Graph_Detach_Module(*(void **)((char *)hEcho + 0x64));
			if (*(void **)((char *)hEcho + 0xf4) == 0 ||
			    echo_reset_filter((void **)((char *)hEcho + 0xf4)) != 0) {
				memcpy(aec_param, (char *)hEcho + 0xd4, 0x14);
				aec_enable = *(int32_t *)aec_param;
				*(int32_t *)aec_param = 0;
				aec_set_param(hEcho, aec_param);
				*(int32_t *)aec_param = aec_enable;
				aec_set_param(hEcho, aec_param);
				SD_Graph_Attach_Module(*(void **)((char *)hEcho + 0x64),
						       20, hEcho);
				if (echo_reset_processor(*(void **)((char *)hEcho + 0x68)) != 0 &&
				    echo_reset_processor(*(void **)((char *)hEcho + 0x6c)) != 0 &&
				    echo_reset_processor(*(void **)((char *)hEcho + 0x70)) != 0) {
					handle = SD_Graph_Get_Module_Handle(
						*(void **)((char *)hEcho + 0x70));
					if (handle == 0 ||
					    echo_SetVolumeParam((char *)hEcho + 0x14,
								(char *)hEcho + 0x28,
								*(void **)((char *)hEcho + 0x70),
								1,
								(char *)hEcho + 0x78) != 0) {
						if (echo_reset_processor(
							    *(void **)((char *)hEcho + 0x74)) != 0) {
							*(void **)((char *)hEcho + 0x28) =
								SD_Graph_Get_Module_Handle(
									*(void **)((char *)hEcho + 0x74));
							for (i = 0; i < 3; i++) {
								node = *(void **)((char *)hEcho + 0x100 +
										  i * 4);
								while (node != 0) {
									echo_reset_filter(
										(void **)((char *)node + 0x18));
									node = *(void **)((char *)node + 0x1c);
								}
							}
							if (*(void **)((char *)hEcho + 0x100) != 0 &&
							    *(void **)((char *)hEcho + 0xf4) != 0) {
								ctl.request = 0x34;
								ctl.echo = &hEcho;
								_SD_Filter_IOControl(
									*(void **)((char *)hEcho + 0xf4),
									&ctl);
							}
							SD_Graph_Reset(*(void **)((char *)hEcho + 0x30));
							ret = 1;
							goto out;
						}
					}
				}
			}
		}
		ret = 0;
	} else {
		locked = (uint16_t)(flags & 0x81b8);
		if (locked != 0) {
			printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
			/* stock omits the locked-mask argument the format string expects */
			printf_cb(STR_API_LOCK_FAIL_V2_2, "_SD_Echo_Reset");
			flags = *(uint16_t *)((char *)hEcho + 4);
		}
		*(uint16_t *)((char *)hEcho + 4) = (uint16_t)(flags | 0x80);
		if (echo_reset_processor(*(void **)((char *)hEcho + 0x58)) != 0 &&
		    echo_reset_processor(*(void **)((char *)hEcho + 0x5c)) != 0 &&
		    echo_reset_processor(*(void **)((char *)hEcho + 0x60)) != 0 &&
		    echo_reset_processor(*(void **)((char *)hEcho + 0x64)) != 0) {
			handle = SD_Graph_Get_Module_Handle(
				*(void **)((char *)hEcho + 0x64));
			if (handle == 0 ||
			    echo_SetVolumeParam((char *)hEcho + 0x14,
						(char *)hEcho + 0x28,
						*(void **)((char *)hEcho + 0x64),
						1,
						(char *)hEcho + 0x6c) != 0) {
				if (echo_reset_processor(
					    *(void **)((char *)hEcho + 0x68)) != 0) {
					*(void **)((char *)hEcho + 0x28) =
						SD_Graph_Get_Module_Handle(
							*(void **)((char *)hEcho + 0x68));
					SD_Graph_Reset(*(void **)((char *)hEcho + 0x30));
					ret = 1;
					goto out;
				}
			}
		}
		ret = 0;
	}

out:
	flags = *(uint16_t *)((char *)hEcho + 4);
	*(uint16_t *)((char *)hEcho + 4) = (uint16_t)(flags & 0xff7f);
	if ((sdecho_global_zone_mask & 8) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## -- %s (%p)\n", "_SD_Echo_Reset", hEcho);
	}
	((void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[7])(*(void **)hEcho);
	return ret;
}

int _SD_Echo_Flush(void *hEcho, int hUser)
{
	void (*printf_cb)(const char *, ...);
	uint16_t flags;
	uint16_t locked;
	uint32_t port[8];
	int ret;

	if (hEcho == 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2, "_SD_Echo_Flush", "hEcho");
		return 0;
	}
	if (*((unsigned char *)hEcho + 6) > 1) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2, "_SD_Echo_Flush",
			  "pCtrl->pathType == 0 || pCtrl->pathType == 1");
		return 0;
	}
	if (hUser == 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2, "_SD_Echo_Flush", "hUser");
		return 0;
	}
	if ((sdecho_global_zone_mask & 8) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## ++ %s (%p)\n", "_SD_Echo_Flush", hEcho);
	}
	if ((sdecho_global_zone_mask & 0x100) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## %s push user handle %d\n", "_SD_Echo_Flush", hUser);
	}
	if (*((unsigned char *)hEcho + 0x34) != 0) {
		ret = 0;
		if ((sdecho_global_zone_mask & 1) != 0) {
			printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
			printf_cb("## ERR: %s: can not flush when previous flush is not complete\n",
				  "_SD_Echo_Flush");
		}
	} else if (*((unsigned char *)hEcho + 6) != 0) {
		((void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[6])(*(void **)hEcho);
		flags = *(uint16_t *)((char *)hEcho + 4);
		locked = (uint16_t)(flags & 0x81b8);
		if (locked != 0) {
			printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
			printf_cb(STR_API_LOCK_FAIL_V2_2, "_SD_Echo_Flush", locked);
			flags = *(uint16_t *)((char *)hEcho + 4);
		}
		*(uint16_t *)((char *)hEcho + 4) = (uint16_t)(flags | 0x100);
		memset(port, 0, 32);
		*((unsigned char *)hEcho + 0x34) = 1;
		port[6] = (uint32_t)hUser;
		SD_Graph_Connect_Port(*(void **)((char *)hEcho + 0x50), port);
		SD_Graph_Process(*(void **)((char *)hEcho + 0x30));
		SD_Graph_Disconnect_Port(*(void **)((char *)hEcho + 0x50));
		flags = *(uint16_t *)((char *)hEcho + 4);
		*(uint16_t *)((char *)hEcho + 4) = (uint16_t)(flags & 0xfeff);
		((void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[7])(*(void **)hEcho);
		ret = 1;
	} else {
		ret = 0;
		if ((sdecho_global_zone_mask & 1) != 0) {
			printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
			printf_cb("## ERR: %s: not support flush near path\n",
				  "_SD_Echo_Flush");
		}
	}
	if ((sdecho_global_zone_mask & 8) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## -- %s (%p)\n", "_SD_Echo_Flush", hEcho);
	}
	return ret;
}

int _SD_Echo_FillFarStream(void *hEcho, unsigned char *pbuf, int len,
			   uint64_t ts, int atomic)
{
	unsigned char port[32];
	struct echo_pcm_meta meta;
	void (*printf_cb)(const char *, ...);
	uint16_t flags;
	signed char byte_align;
	int samples;
	int aligned_len;
	int free_size;
	int duration;
	int sample_rate;
	int consumed;
	int leftover;
	int64_t stamp;
	void *port_meta;
	echo_dump_cb dump;
	int ret;

	memset(port, 0, 32);
	if (hEcho == 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2, "_SD_Echo_FillFarStream",
			  "hEcho");
		return -2;
	}
	if (*((unsigned char *)hEcho + 6) != 1) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2, "_SD_Echo_FillFarStream",
			  "pCtrl->pathType == 1");
		return -2;
	}
	if (len < 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2, "_SD_Echo_FillFarStream",
			  "len >= 0");
		return -3;
	}
	try_load_auto_cfg(hEcho, pbuf == 0);
	if ((sdecho_global_zone_mask & 8) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## ++ %s (%p)\n", "_SD_Echo_FillFarStream", hEcho);
	}
	((void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[6])(*(void **)hEcho);
	flags = *(uint16_t *)((char *)hEcho + 4);
	if ((flags & 0x81b8) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		/* stock omits the locked-mask argument the format string expects */
		printf_cb(STR_API_LOCK_FAIL_V2_2, "_SD_Echo_FillFarStream");
		flags = *(uint16_t *)((char *)hEcho + 4);
	}
	*(uint16_t *)((char *)hEcho + 4) = (uint16_t)(flags | 8);

	ret = 0;
	if (atomic != 0 && *((unsigned char *)hEcho + 0x34) != 0)
		goto out;

	byte_align = *(signed char *)((char *)SD_Graph_Get_Port_Meta(
					     *(void **)((char *)hEcho + 0x50)) +
				     2);
	samples = len / byte_align;
	aligned_len = samples * byte_align;
	if (len != aligned_len) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2, "_SD_Echo_FillFarStream",
			  "len == alignedLen");
	}
	free_size = _SD_Filter_PcmBuf_GetFreeSize(
		SD_Graph_Get_Module_Handle(*(void **)((char *)hEcho + 0x68)));
	if (pbuf == 0) {
		ret = free_size;
		goto out;
	}
	if (atomic != 0 && aligned_len > free_size &&
	    *(void **)((char *)hEcho + 0x2c) == 0)
		goto out;

	*(uint32_t *)(port + 0) = 0;
	*(uint32_t *)(port + 4) = (uint32_t)len;
	*(uint32_t *)(port + 8) = (uint32_t)len;
	*(void **)(port + 12) = pbuf;
	sample_rate = *(int *)((char *)hEcho + 0x0c);
	if ((uint32_t)(samples + 0x862) > 0x10c4)
		duration = (int)((float)samples * 1000000.0f / (float)sample_rate);
	else
		duration = samples * 1000000 / sample_rate;
	stamp = (int64_t)ts + duration;
	*(int64_t *)(port + 16) = stamp;
	SD_Graph_Connect_Port(*(void **)((char *)hEcho + 0x50), port);
	SD_Graph_Process(*(void **)((char *)hEcho + 0x30));
	SD_Graph_Disconnect_Port(*(void **)((char *)hEcho + 0x50));
	leftover = (int)(*(uint32_t *)(port + 4) - *(uint32_t *)(port + 0));
	consumed = aligned_len - leftover;
	ret = consumed;
	if (consumed != 0) {
		port_meta = SD_Graph_Get_Port_Meta(*(void **)((char *)hEcho + 0x50));
		memcpy(&meta, port_meta, 8);
		sample_rate = *(int *)((char *)port_meta + 4);
		if ((uint32_t)(leftover + 0x862) > 0x10c4)
			duration = (int)((float)leftover * 1000000.0f /
					 (float)sample_rate);
		else
			duration = leftover * 1000000 / sample_rate;
		meta.ts = (uint64_t)(stamp - duration);
		dump = *(echo_dump_cb *)((char *)hEcho + 0x1c);
		dump(0x01000110, consumed, pbuf, &meta,
		     *(void **)((char *)hEcho + 0x24),
		     *((unsigned char *)hEcho + 7));
	}

out:
	if ((sdecho_global_zone_mask & 0x40020) == 0x40020) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## %s                   %p (%d) (%d), ts %u\n",
			  "_SD_Echo_FillFarStream", pbuf, len, ret,
			  (uint32_t)(((uint64_t)0x10624dd3 * (uint32_t)ts) >> 38));
	}
	flags = *(uint16_t *)((char *)hEcho + 4);
	*(uint16_t *)((char *)hEcho + 4) = (uint16_t)(flags & 0xfff7);
	((void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[7])(*(void **)hEcho);
	if ((sdecho_global_zone_mask & 8) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## -- %s (%p)\n", "_SD_Echo_FillFarStream", hEcho);
	}
	return ret;
}

int _SD_Echo_GetDacStream(void *hEcho, unsigned char *pbuf, int len,
			  uint64_t *ts, int atomic)
{
	unsigned char port[32];
	void (*printf_cb)(const char *, ...);
	uint16_t flags;
	uint16_t locked;
	int data_size;
	int produced;
	int samples;
	int duration;
	int sample_rate;
	int64_t stamp;
	signed char byte_align;
	uint32_t zone;

	memset(port, 0, 32);
	if (hEcho == 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2, "_SD_Echo_GetDacStream",
			  "hEcho");
		return -2;
	}
	if (*((unsigned char *)hEcho + 6) != 1) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2, "_SD_Echo_GetDacStream",
			  "pCtrl->pathType == 1");
		return -2;
	}
	if (len < 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2, "_SD_Echo_GetDacStream",
			  "len >= 0");
		return -3;
	}
	if ((sdecho_global_zone_mask & 8) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## ++ %s (%p)\n", "_SD_Echo_GetDacStream", hEcho);
	}
	((void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[6])(*(void **)hEcho);
	flags = *(uint16_t *)((char *)hEcho + 4);
	locked = (uint16_t)(flags & 0x81b8);
	if (locked != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_LOCK_FAIL_V2_2, "_SD_Echo_GetDacStream", locked);
		flags = *(uint16_t *)((char *)hEcho + 4);
	}
	*(uint16_t *)((char *)hEcho + 4) = (uint16_t)(flags | 0x10);

	data_size = _SD_Filter_GetDataSize(
		SD_Graph_Get_Module_Handle(*(void **)((char *)hEcho + 0x68)));
	produced = data_size;
	stamp = 0;
	if (pbuf == 0) {
		zone = sdecho_global_zone_mask;
	} else if (atomic != 0 && len > data_size &&
		   *((unsigned char *)hEcho + 0x34) == 0) {
		produced = 0;
		zone = sdecho_global_zone_mask;
	} else {
		byte_align = *(signed char *)((char *)SD_Graph_Get_Port_Meta(
						     *(void **)((char *)hEcho + 0x54)) +
					     2);
		*(uint32_t *)(port + 0) = 0;
		*(uint32_t *)(port + 4) = 0;
		*(uint32_t *)(port + 8) = (uint32_t)len;
		*(void **)(port + 12) = pbuf;
		SD_Graph_Connect_Port(*(void **)((char *)hEcho + 0x54), port);
		SD_Graph_Process(*(void **)((char *)hEcho + 0x30));
		SD_Graph_Disconnect_Port(*(void **)((char *)hEcho + 0x54));
		produced = (int)(*(uint32_t *)(port + 4) - *(uint32_t *)(port + 0));
		if (produced == 0) {
			stamp = 0;
		} else {
			samples = produced / byte_align;
			sample_rate = *(int *)((char *)hEcho + 0x10);
			if ((uint32_t)(samples + 0x862) > 0x10c4)
				duration = (int)((float)samples * 1000000.0f /
						 (float)sample_rate);
			else
				duration = samples * 1000000 / sample_rate;
			stamp = *(int64_t *)(port + 16) - duration;
			if (ts != 0)
				*ts = (uint64_t)stamp;
		}
		if (*(uint32_t *)(port + 24) != 0) {
			if ((sdecho_global_zone_mask & 0x100) != 0) {
				printf_cb = (void (*)(const char *, ...))
					((uintptr_t *)g_sdlib_cb_V2_2)[2];
				printf_cb("## pop user handle %d\n",
					  *(uint32_t *)(port + 24));
			}
			*((unsigned char *)hEcho + 0x34) = 0;
			zone = sdecho_global_zone_mask;
		} else {
			zone = sdecho_global_zone_mask;
		}
	}

	if ((zone & 0x40020) == 0x40020) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## %s                    %p (%d) (%d), ts %u\n",
			  "_SD_Echo_GetDacStream", pbuf, len, produced,
			  (uint32_t)(((uint64_t)0x10624dd3 * (uint32_t)stamp) >> 38));
	}

	flags = *(uint16_t *)((char *)hEcho + 4);
	*(uint16_t *)((char *)hEcho + 4) = (uint16_t)(flags & 0xffef);
	((void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[7])(*(void **)hEcho);
	if ((sdecho_global_zone_mask & 8) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## -- %s (%p)\n", "_SD_Echo_GetDacStream", hEcho);
	}
	return produced;
}

int _SD_Echo_Process(void *hEcho, void *echo_buf)
{
	void (*printf_cb)(const char *, ...);
	int ret;

	if (hEcho == 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2, "_SD_Echo_Process", "hEcho");
		return -2;
	}
	if (echo_buf == 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2, "_SD_Echo_Process", "echo_buf");
		return -2;
	}
	if (*((unsigned char *)hEcho + 6) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2, "_SD_Echo_Process",
			  "pCtrl->pathType == 0");
		return -2;
	}
	if (*((unsigned char *)hEcho + 0x81) == 0)
		return -3;
	if ((sdecho_global_zone_mask & 8) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## ++ %s (%p)\n", "_SD_Echo_Process", hEcho);
	}
	ret = echo_core_control(hEcho, echo_buf) << 1;
	if ((sdecho_global_zone_mask & 8) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## -- %s (%p)\n", "_SD_Echo_Process", hEcho);
	}
	return ret;
}

int _SD_Echo_FillAdcStream(void *hEcho, unsigned char *pbuf, int len,
			   uint64_t ts, int atomic)
{
	struct echo_pcm_meta meta;
	void (*printf_cb)(const char *, ...);
	uint16_t flags;
	uint16_t locked;
	signed char byte_align;
	int samples;
	int aligned_len;
	int free_len;
	int duration;
	int sample_rate;
	int discard;
	int diff;
	int64_t last_ts;
	int64_t delta;
	int64_t stamp;
	int *near_buf;
	echo_dump_cb dump;
	int ret;

	(void)atomic;
	if (hEcho == 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2, "_SD_Echo_FillAdcStream",
			  "hEcho");
		return -2;
	}
	if (*((unsigned char *)hEcho + 6) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2, "_SD_Echo_FillAdcStream",
			  "pCtrl->pathType == 0");
		return -2;
	}
	if (len < 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2, "_SD_Echo_FillAdcStream",
			  "len >= 0");
		return -3;
	}
	try_load_auto_cfg(hEcho, pbuf == 0);
	if ((sdecho_global_zone_mask & 8) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## ++ %s (%p)\n", "_SD_Echo_FillAdcStream", hEcho);
	}
	((void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[6])(*(void **)hEcho);
	flags = *(uint16_t *)((char *)hEcho + 4);
	locked = (uint16_t)(flags & 0x80a7);
	if (locked != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_LOCK_FAIL_V2_2, "_SD_Echo_FillAdcStream",
			  locked);
		flags = *(uint16_t *)((char *)hEcho + 4);
	}
	*(uint16_t *)((char *)hEcho + 4) = (uint16_t)(flags | 1);

	ret = 0;
	if (*((unsigned char *)hEcho + 0x80) == 1) {
		if ((sdecho_global_zone_mask & 1) != 0) {
			printf_cb = (void (*)(const char *, ...))
				((uintptr_t *)g_sdlib_cb_V2_2)[2];
			printf_cb("## ERR: %s fails because d-enc is not loaded\n",
				  "_SD_Echo_FillAdcStream");
		}
		goto out;
	}

	byte_align = *(signed char *)((char *)hEcho + 0xaa);
	samples = len / byte_align;
	aligned_len = samples * byte_align;
	if (len != aligned_len) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2, "_SD_Echo_FillAdcStream",
			  "len == alignedLen");
	}
	near_buf = (int *)((char *)hEcho + 0x90);
	free_len = sdbuf_get_freeLen__1_2(near_buf);
	free_len = (free_len / byte_align) * byte_align;
	if (pbuf == 0) {
		ret = free_len;
		goto out;
	}
	if (*((unsigned char *)hEcho + 0x88) == 1) {
		if (aligned_len > free_len) {
			discard = aligned_len - free_len;
			sdbuf_update_rp__1_2(near_buf, discard);
			if ((sdecho_global_zone_mask & 4) != 0) {
				printf_cb = (void (*)(const char *, ...))
					((uintptr_t *)g_sdlib_cb_V2_2)[2];
				printf_cb("## syncing: nearSyncBuf overflow, discard %d samples\n",
					  discard >> 1);
			}
		}
	} else if (aligned_len > free_len) {
		ret = 0;
		goto out;
	}
	(void)sdbuf_get_freeLen__1_2(near_buf);
	if (aligned_len == 0) {
		ret = 0;
	} else {
		if (*((unsigned char *)hEcho + 0x89) != 0) {
			samples = aligned_len / byte_align;
			sample_rate = *(int *)((char *)hEcho + 0x10);
			if ((uint32_t)(samples + 0x862) > 0x10c4)
				duration = (int)((float)samples * 1000000.0f /
						 (float)sample_rate);
			else
				duration = samples * 1000000 / sample_rate;
			last_ts = *(int64_t *)((char *)hEcho + 0xa0);
			delta = (int64_t)ts - last_ts;
			diff = duration - (int)delta;
			if (diff < 0)
				diff = -diff;
			if ((int32_t)(delta >> 32) != 0 ||
			    duration < 0 ||
			    diff > 0x3a98) {
				if ((sdecho_global_zone_mask & 0x8002) == 0x8002) {
					printf_cb = (void (*)(const char *, ...))
						((uintptr_t *)g_sdlib_cb_V2_2)[2];
					printf_cb("## WARN: %s wrong ts: %u -> %u, len=%d\n",
						  "_SD_Echo_FillAdcStream",
						  (uint32_t)(((uint64_t)0x10624dd3 *
							      (uint32_t)last_ts) >> 38),
						  (uint32_t)(((uint64_t)0x10624dd3 *
							      (uint32_t)ts) >> 38),
						  aligned_len);
				}
				if (*(int32_t *)((char *)hEcho + 0xd4) != 0) {
					sdbuf_clear__1_2(near_buf);
					*((unsigned char *)hEcho + 0x89) = 0;
					restart_sync(hEcho);
				}
			}
		}
		memcpy(&meta, (char *)hEcho + 0xa8, 8);
		samples = aligned_len / byte_align;
		sample_rate = *(int *)((char *)hEcho + 0xac);
		if ((uint32_t)(samples + 0x862) > 0x10c4)
			duration = (int)((float)samples * 1000000.0f /
					 (float)sample_rate);
		else
			duration = samples * 1000000 / sample_rate;
		stamp = (int64_t)ts - duration;
		meta.ts = (uint64_t)stamp;
		dump = *(echo_dump_cb *)((char *)hEcho + 0x1c);
		dump(0x01000010, aligned_len, pbuf, &meta,
		     *(void **)((char *)hEcho + 0x24),
		     *((unsigned char *)hEcho + 7));
		ret = sdbuf_fill__1_2(near_buf, pbuf, aligned_len, 1);
		*((unsigned char *)hEcho + 0x89) = 1;
		*(uint64_t *)((char *)hEcho + 0xa0) = ts;
		if (*((unsigned char *)hEcho + 0x88) == 1 &&
		    *((unsigned char *)hEcho + 0x8a) != 0)
			try_syncing(hEcho);
	}
	near_path_task(hEcho);

out:
	if ((sdecho_global_zone_mask & 0x80020) == 0x80020) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## %s                   %p (%d) (%d), ts %u\n",
			  "_SD_Echo_FillAdcStream", pbuf, len, ret,
			  (uint32_t)(((uint64_t)0x10624dd3 * (uint32_t)ts) >> 38));
	}
	flags = *(uint16_t *)((char *)hEcho + 4);
	*(uint16_t *)((char *)hEcho + 4) = (uint16_t)(flags & 0xfffe);
	((void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[7])(*(void **)hEcho);
	if ((sdecho_global_zone_mask & 8) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## -- %s (%p)\n", "_SD_Echo_FillAdcStream", hEcho);
	}
	return ret;
}

/*
 * Remaining: +0x84 is added to the caller timestamp as a signed 32-bit
 * offset; its field name is not fixed by this function. First-fill padding
 * uses sdbuf_fill_zeros with flag 0, matching the leftover +0x8a byte.
 * Stock lock-fail printf omits the mask. atomic is unused.
 */
int _SD_Echo_FillDacLoopback(void *hEcho, unsigned char *pbuf, int len,
			     uint64_t ts, int atomic)
{
	struct echo_pcm_meta meta;
	void (*printf_cb)(const char *, ...);
	uint16_t flags;
	uint16_t locked;
	signed char byte_align;
	int samples;
	int aligned_len;
	int free_len;
	int duration;
	int sample_rate;
	int discard;
	int pad;
	int filled;
	int overflow;
	int diff;
	int64_t last_ts;
	int64_t delta;
	int64_t stamp;
	int *far_buf;
	echo_dump_cb dump;
	int ret;

	(void)atomic;
	if (hEcho == 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2, "_SD_Echo_FillDacLoopback",
			  "hEcho");
		return -2;
	}
	if (*((unsigned char *)hEcho + 6) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2, "_SD_Echo_FillDacLoopback",
			  "pCtrl->pathType == 0");
		return -2;
	}
	if (len < 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2, "_SD_Echo_FillDacLoopback",
			  "len >= 0");
		return -3;
	}
	if ((sdecho_global_zone_mask & 8) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## ++ %s (%p)\n", "_SD_Echo_FillDacLoopback", hEcho);
	}
	((void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[6])(*(void **)hEcho);
	flags = *(uint16_t *)((char *)hEcho + 4);
	locked = (uint16_t)(flags & 0x80a7);
	if (locked != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		/* stock omits the locked-mask argument the format string expects */
		printf_cb(STR_API_LOCK_FAIL_V2_2, "_SD_Echo_FillDacLoopback");
		flags = *(uint16_t *)((char *)hEcho + 4);
	}
	*(uint16_t *)((char *)hEcho + 4) = (uint16_t)(flags | 2);

	byte_align = *(signed char *)((char *)hEcho + 0xca);
	samples = len / byte_align;
	aligned_len = samples * byte_align;
	if (len != aligned_len) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2, "_SD_Echo_FillDacLoopback",
			  "len == alignedLen");
	}

	ret = aligned_len;
	if (*(int32_t *)((char *)hEcho + 0xd4) == 0) {
		if ((sdecho_global_zone_mask & 2) != 0) {
			printf_cb = (void (*)(const char *, ...))
				((uintptr_t *)g_sdlib_cb_V2_2)[2];
			printf_cb("## WARN: _SD_Echo_FillDacLoopback discard data because aec is not enabled\n");
		}
		goto out;
	}

	far_buf = (int *)((char *)hEcho + 0xb0);
	free_len = sdbuf_get_freeLen__1_2(far_buf);
	free_len = (free_len / byte_align) * byte_align;
	if (pbuf == 0) {
		ret = free_len;
		goto out;
	}

	overflow = aligned_len > free_len;
	if (*((unsigned char *)hEcho + 0x88) != 1 && overflow) {
		ret = 0;
		goto out;
	}

	if (aligned_len == 0) {
		if (*((unsigned char *)hEcho + 0x88) == 1 && overflow) {
			discard = -free_len;
			sdbuf_update_rp__1_2(far_buf, discard);
			if ((sdecho_global_zone_mask & 4) != 0) {
				printf_cb = (void (*)(const char *, ...))
					((uintptr_t *)g_sdlib_cb_V2_2)[2];
				printf_cb("## syncing: farSyncBuf overflow, discard %d samples\n",
					  discard / byte_align);
				(void)sdbuf_get_freeLen__1_2(far_buf);
				ret = 0;
				goto near_task;
			}
		}
		(void)sdbuf_get_freeLen__1_2(far_buf);
		goto near_task;
	}

	if (*((unsigned char *)hEcho + 0x8a) == 0) {
		pad = free_len - aligned_len;
		if (pad < 0)
			pad += 15;
		pad &= ~15;
		filled = sdbuf_fill_zeros__1_2(far_buf, pad, 0);
		free_len = free_len - filled;
		overflow = aligned_len > free_len;
	}

	if (*((unsigned char *)hEcho + 0x88) == 1 && overflow) {
		discard = aligned_len - free_len;
		sdbuf_update_rp__1_2(far_buf, discard);
		if ((sdecho_global_zone_mask & 4) != 0) {
			printf_cb = (void (*)(const char *, ...))
				((uintptr_t *)g_sdlib_cb_V2_2)[2];
			printf_cb("## syncing: farSyncBuf overflow, discard %d samples\n",
				  discard / byte_align);
			(void)sdbuf_get_freeLen__1_2(far_buf);
		} else {
			(void)sdbuf_get_freeLen__1_2(far_buf);
		}
	} else {
		(void)sdbuf_get_freeLen__1_2(far_buf);
	}

	ts += *(int32_t *)((char *)hEcho + 0x84);
	if (*((unsigned char *)hEcho + 0x8a) != 0) {
		samples = aligned_len / byte_align;
		sample_rate = *(int *)((char *)hEcho + 0x10);
		if ((uint32_t)(samples + 0x862) > 0x10c4)
			duration = (int)((float)samples * 1000000.0f /
					 (float)sample_rate);
		else
			duration = samples * 1000000 / sample_rate;
		last_ts = *(int64_t *)((char *)hEcho + 0xc0);
		delta = (int64_t)ts - last_ts;
		diff = duration - (int)delta;
		if (diff < 0)
			diff = -diff;
		if ((int32_t)(delta >> 32) != 0 ||
		    duration < 0 ||
		    diff > 0x3a98) {
			if ((sdecho_global_zone_mask & 0x8002) == 0x8002) {
				printf_cb = (void (*)(const char *, ...))
					((uintptr_t *)g_sdlib_cb_V2_2)[2];
				printf_cb("## WARN: _SD_Echo_FillDacLoopback wrong ts: %u -> %u, len=%d\n",
					  (uint32_t)(((uint64_t)0x10624dd3 *
						      (uint32_t)last_ts) >> 38),
					  (uint32_t)(((uint64_t)0x10624dd3 *
						      (uint32_t)ts) >> 38),
					  aligned_len);
			}
			sdbuf_clear__1_2(far_buf);
			*((unsigned char *)hEcho + 0x8a) = 0;
			restart_sync(hEcho);
		}
	}

	memcpy(&meta, (char *)hEcho + 0xc8, 8);
	samples = aligned_len / byte_align;
	sample_rate = *(int *)((char *)hEcho + 0xcc);
	if ((uint32_t)(samples + 0x862) > 0x10c4)
		duration = (int)((float)samples * 1000000.0f / (float)sample_rate);
	else
		duration = samples * 1000000 / sample_rate;
	stamp = (int64_t)ts - duration;
	meta.ts = (uint64_t)stamp;
	dump = *(echo_dump_cb *)((char *)hEcho + 0x1c);
	dump(0x01000011, aligned_len, pbuf, &meta,
	     *(void **)((char *)hEcho + 0x24),
	     *((unsigned char *)hEcho + 7));
	ret = sdbuf_fill__1_2(far_buf, pbuf, aligned_len, 1);
	*((unsigned char *)hEcho + 0x8a) = 1;
	*(uint64_t *)((char *)hEcho + 0xc0) = ts;
	if (*((unsigned char *)hEcho + 0x88) == 1 &&
	    *((unsigned char *)hEcho + 0x89) != 0)
		try_syncing(hEcho);

near_task:
	near_path_task(hEcho);

out:
	if ((sdecho_global_zone_mask & 0x80020) == 0x80020) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## _SD_Echo_FillDacLoopback                 %p (%d) (%d), ts %u\n",
			  pbuf, len, ret,
			  (uint32_t)(((uint64_t)0x10624dd3 * (uint32_t)ts) >> 38));
	}
	flags = *(uint16_t *)((char *)hEcho + 4);
	*(uint16_t *)((char *)hEcho + 4) = (uint16_t)(flags & 0xfffd);
	((void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[7])(*(void **)hEcho);
	if ((sdecho_global_zone_mask & 8) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## -- %s (%p)\n", "_SD_Echo_FillDacLoopback", hEcho);
	}
	return ret;
}

int _SD_Echo_GetResult(void *hEcho, unsigned char *pbuf, int len,
		       uint64_t *ts, int atomic)
{
	unsigned char port[32];
	void (*printf_cb)(const char *, ...);
	uint16_t flags;
	uint16_t locked;
	int data_size;
	int produced;
	int samples;
	int duration;
	int sample_rate;
	int64_t stamp;
	signed char byte_align;

	memset(port, 0, 32);
	if (hEcho == 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2, "_SD_Echo_GetResult",
			  "hEcho");
		return -2;
	}
	if (*((unsigned char *)hEcho + 6) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2, "_SD_Echo_GetResult",
			  "pCtrl->pathType == 0");
		return -2;
	}
	if (len < 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2, "_SD_Echo_GetResult",
			  "len >= 0");
		return -3;
	}
	if ((sdecho_global_zone_mask & 8) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## ++ %s (%p)\n", "_SD_Echo_GetResult", hEcho);
	}
	((void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[6])(*(void **)hEcho);
	flags = *(uint16_t *)((char *)hEcho + 4);
	locked = (uint16_t)(flags & 0x80a7);
	if (locked != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_LOCK_FAIL_V2_2, "_SD_Echo_GetResult", locked);
		flags = *(uint16_t *)((char *)hEcho + 4);
	}
	*(uint16_t *)((char *)hEcho + 4) = (uint16_t)(flags | 4);

	byte_align = *(signed char *)((char *)SD_Graph_Get_Port_Meta(
					     *(void **)((char *)hEcho + 0x58)) +
				     2);
	near_path_task(hEcho);
	data_size = _SD_Filter_GetDataSize(
		SD_Graph_Get_Module_Handle(*(void **)((char *)hEcho + 0x74)));
	produced = data_size;
	stamp = 0;
	if (pbuf == 0) {
		;
	} else if (atomic != 0 && len > data_size) {
		produced = 0;
	} else {
		*(uint32_t *)(port + 0) = 0;
		*(uint32_t *)(port + 4) = 0;
		*(uint32_t *)(port + 8) = (uint32_t)len;
		*(void **)(port + 12) = pbuf;
		SD_Graph_Connect_Port(*(void **)((char *)hEcho + 0x58), port);
		SD_Graph_Process(*(void **)((char *)hEcho + 0x30));
		SD_Graph_Disconnect_Port(*(void **)((char *)hEcho + 0x58));
		produced = (int)(*(uint32_t *)(port + 4) - *(uint32_t *)(port + 0));
		if (produced != 0) {
			samples = produced / byte_align;
			sample_rate = *(int *)((char *)hEcho + 0x0c);
			if ((uint32_t)(samples + 0x862) > 0x10c4)
				duration = (int)((float)samples * 1000000.0f /
						 (float)sample_rate);
			else
				duration = samples * 1000000 / sample_rate;
			stamp = *(int64_t *)(port + 16) - duration;
			if (ts != 0)
				*ts = (uint64_t)stamp;
		}
	}

	if ((sdecho_global_zone_mask & 0x80020) == 0x80020) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## _SD_Echo_GetResult                       %p (%d) (%d), ts %u\n",
			  pbuf, len, produced,
			  (uint32_t)(((uint64_t)0x10624dd3 * (uint32_t)stamp) >> 38));
	}

	flags = *(uint16_t *)((char *)hEcho + 4);
	*(uint16_t *)((char *)hEcho + 4) = (uint16_t)(flags & 0xfffb);
	((void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[7])(*(void **)hEcho);
	if ((sdecho_global_zone_mask & 8) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## -- %s (%p)\n", "_SD_Echo_GetResult", hEcho);
	}
	return produced;
}

int _SD_Echo_GetAecParam(void *hEcho, void *aec_param)
{
	void (*printf_cb)(const char *, ...);
	uint16_t flags;
	uint16_t locked;

	if (hEcho == 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2, "_SD_Echo_GetAecParam", "hEcho");
		return 0;
	}
	if (*((unsigned char *)hEcho + 6) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2, "_SD_Echo_GetAecParam",
			  "pCtrl->pathType == 0");
		return 0;
	}
	if (aec_param == 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2, "_SD_Echo_GetAecParam",
			  "aec_param");
		return 0;
	}
	if (*(void **)((char *)hEcho + 0xf0) == 0)
		return 0;
	if ((sdecho_global_zone_mask & 8) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## ++ %s (%p)\n", "_SD_Echo_GetAecParam", hEcho);
	}
	((void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[6])(*(void **)hEcho);
	flags = *(uint16_t *)((char *)hEcho + 4);
	locked = (uint16_t)(flags & 0x80a7);
	if (locked != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_LOCK_FAIL_V2_2, "_SD_Echo_GetAecParam", locked);
		flags = *(uint16_t *)((char *)hEcho + 4);
	}
	*(uint16_t *)((char *)hEcho + 4) = (uint16_t)(flags | 0x20);
	memcpy(aec_param, (char *)hEcho + 0xd4, 0x14);
	flags = *(uint16_t *)((char *)hEcho + 4);
	*(uint16_t *)((char *)hEcho + 4) = (uint16_t)(flags & 0xffdf);
	((void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[7])(*(void **)hEcho);
	if ((sdecho_global_zone_mask & 8) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## -- %s (%p)\n", "_SD_Echo_GetAecParam", hEcho);
	}
	return 1;
}

static int32_t echo_gain_percent_1024(int16_t gain)
{
	int32_t scaled;

	scaled = (int32_t)gain * 100 + 0x3ff;
	if (scaled < 0)
		scaled += 0x3ff;
	return scaled >> 10;
}

static int32_t echo_gain_percent_32768(int32_t value)
{
	int32_t scaled;

	scaled = value * 100 + 0x7fff;
	if (scaled < 0)
		scaled += 0x7fff;
	return scaled >> 15;
}

int _SD_Echo_SetAecParam(void *hEcho, int load, void *aec_param)
{
	void (*printf_cb)(const char *, ...);
	void *log_info;
	void **aec_entry;
	uint16_t flags;
	uint16_t tail;
	int16_t farDigiGain;
	int16_t nearDigiGain;
	int32_t farLimit;
	int enable;
	int ret;
	void *handle;

	if (hEcho == 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2, "_SD_Echo_SetAecParam",
			  "hEcho");
		return 0;
	}
	if (*((unsigned char *)hEcho + 6) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2, "_SD_Echo_SetAecParam",
			  "pCtrl->pathType == 0");
		return 0;
	}
	if ((sdecho_global_zone_mask & 8) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## ++ %s (%p)\n", "_SD_Echo_SetAecParam", hEcho);
	}
	enable = -1;
	if (aec_param != 0)
		enable = *(int *)aec_param;
	print_set_module(*(void **)((char *)hEcho + 0xf0), "AEC", load, enable);

	((void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[6])(*(void **)hEcho);
	flags = *(uint16_t *)((char *)hEcho + 4);
	if ((flags & 0x80a7) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		/* stock omits the locked-mask argument the format string expects */
		printf_cb(STR_API_LOCK_FAIL_V2_2, "_SD_Echo_SetAecParam");
		flags = *(uint16_t *)((char *)hEcho + 4);
	}
	*(uint16_t *)((char *)hEcho + 4) = (uint16_t)(flags | 0x20);

	log_info = get_filter_type_logInfo(0x14);
	/* integer sum: stock keeps the NULL test below */
	aec_entry = (void **)((uintptr_t)log_info + 0x24);
	*(void ***)((char *)hEcho + 0xd0) = aec_entry;
	if (aec_entry == 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_LOGIN_FAIL_V2_2);
		ret = 0;
		goto out;
	}

	if (load == 0) {
		handle = *(void **)((char *)hEcho + 0xf0);
		if (handle != 0) {
			((void (*)(void *)) * (void ***)((char *)log_info + 0x2c))(
				handle);
			*(void **)((char *)hEcho + 0xf0) = 0;
			*(int32_t *)((char *)hEcho + 0xd4) = 0;
			sdbuf_destroy__1_2((int *)((char *)hEcho + 0xb0),
					   (void **)g_sdlib_cb_V2_2);
			*((unsigned char *)hEcho + 0x8a) = 0;
			echo_core_update(hEcho);
		}
		if (aec_param == 0)
			nearDigiGain = 0;
		else
			nearDigiGain = *(int16_t *)((char *)aec_param + 8);
		echo_core_set_nearDigiGain(hEcho, nearDigiGain);
		ret = 1;
		goto out;
	}

	if (aec_param == 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2, "_SD_Echo_SetAecParam",
			  "aec_param");
		ret = 0;
		goto out;
	}

	tail = *(uint16_t *)((char *)aec_param + 4);
	farDigiGain = *(int16_t *)((char *)aec_param + 6);
	nearDigiGain = *(int16_t *)((char *)aec_param + 8);
	farLimit = *(int32_t *)((char *)aec_param + 12);
	if (tail == 0)
		tail = 512;
	if (farDigiGain == 0)
		farDigiGain = 1024;
	if (nearDigiGain == 0)
		nearDigiGain = 1024;
	if (farLimit == 0)
		farLimit = 0x8000;
	*(uint16_t *)((char *)aec_param + 4) = tail;
	*(int16_t *)((char *)aec_param + 6) = farDigiGain;
	*(int16_t *)((char *)aec_param + 8) = nearDigiGain;
	*(int32_t *)((char *)aec_param + 12) = farLimit;

	if ((sdecho_global_zone_mask & 0x10) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("##\taecEna        = %d\n", *(int *)aec_param);
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("##\ttail          = %d\n",
			  *(uint16_t *)((char *)aec_param + 4));
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("##\tfarDigiGain   = %d%%\n",
			  echo_gain_percent_1024(
				  *(int16_t *)((char *)aec_param + 6)));
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("##\tnearDigiGain  = %d%%\n",
			  echo_gain_percent_1024(
				  *(int16_t *)((char *)aec_param + 8)));
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("##\tfarLimit      = %d%%\n",
			  echo_gain_percent_32768(
				  *(int32_t *)((char *)aec_param + 12)));
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("##\tfarBreakdownThresh  = %d%%\n",
			  echo_gain_percent_32768(
				  *(int32_t *)((char *)aec_param + 16)));
	}

	handle = *(void **)((char *)hEcho + 0xf0);
	if (handle == 0) {
		if (*(void **)((char *)hEcho + 0xbc) == 0) {
			if (sdbuf_init__1_2((int *)((char *)hEcho + 0xb0),
					    *(uint16_t *)((char *)hEcho + 0x82),
					    (void **)g_sdlib_cb_V2_2) == 0) {
				ret = 0;
				goto out;
			}
			*((unsigned char *)hEcho + 0x8a) = 0;
		}
		handle = ((void *(*)(int, int)) *
			  (void ***)((char *)log_info + 0x24))(
			*(int *)((char *)hEcho + 0x14),
			*(uint16_t *)((char *)aec_param + 4));
		*(void **)((char *)hEcho + 0xf0) = handle;
		if (handle == 0) {
			ret = 0;
			goto out;
		}
		*(uint16_t *)((char *)hEcho + 0xd8) =
			*(uint16_t *)((char *)aec_param + 4);
		((int (*)(void *, int, void *)) *
		 (void ***)((char *)log_info + 0x40))(
			handle, 24, (char *)hEcho + 0x0c);
	}

	aec_set_param(hEcho, aec_param);
	echo_core_set_nearDigiGain(hEcho,
				   *(int16_t *)((char *)aec_param + 8));
	ret = 1;

out:
	flags = *(uint16_t *)((char *)hEcho + 4);
	*(uint16_t *)((char *)hEcho + 4) = (uint16_t)(flags & 0xffdf);
	((void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[7])(*(void **)hEcho);
	if ((sdecho_global_zone_mask & 8) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## -- %s (%p)\n", "_SD_Echo_SetAecParam", hEcho);
	}
	return ret;
}

int _SD_Echo_GetNrParam(void *hEcho, void *nr_param)
{
	void (*printf_cb)(const char *, ...);
	unsigned char filter_nr[20];

	if (hEcho == 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2, "_SD_Echo_GetNrParam", "hEcho");
		return 0;
	}
	if (*((unsigned char *)hEcho + 6) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2, "_SD_Echo_GetNrParam",
			  "pCtrl->pathType == 0");
		return 0;
	}
	if (nr_param == 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2, "_SD_Echo_GetNrParam",
			  "nr_param");
		return 0;
	}
	if (echo_GetFilterParam(*(void **)((char *)hEcho + 0xf4), filter_nr,
				0x14) == 0)
		return 0;
	if ((sdecho_global_zone_mask & 8) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## ++ %s (%p)\n", "_SD_Echo_GetNrParam", hEcho);
	}
	*(uint32_t *)nr_param = *(uint32_t *)filter_nr;
	*(int16_t *)((char *)nr_param + 4) = *(int16_t *)(filter_nr + 16);
	if ((sdecho_global_zone_mask & 8) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## -- %s (%p)\n", "_SD_Echo_GetNrParam", hEcho);
	}
	return 1;
}

/*
 * Near NR lives in the preprocess filter at hEcho+0xf4. The 20-byte filter
 * block keeps AGC fields at +4..+15; this setter only overwrites nrEna at
 * +0 and noiseSuppressDb at +16. hEcho+7 is copied into info+0x1c with
 * type 5. Stock lock-fail printf omits the locked-mask argument.
 */
int _SD_Echo_SetNrParam(void *hEcho, int load_module, void *nr_param)
{
	void (*printf_cb)(const char *, ...);
	uint16_t flags;
	int enable;
	int ret;
	unsigned char filter_nr[20];
	unsigned char info[0x104];

	*(uint32_t *)filter_nr = 0;
	*(uint32_t *)(filter_nr + 4) = 0;
	*(uint32_t *)(filter_nr + 8) = 0;
	*(uint32_t *)(filter_nr + 12) = 0;
	*(uint32_t *)(filter_nr + 16) = 0;

	if (hEcho == 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2, "_SD_Echo_SetNrParam",
			  "hEcho");
		return 0;
	}
	if (*((unsigned char *)hEcho + 6) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2, "_SD_Echo_SetNrParam",
			  "pCtrl->pathType == 0");
		return 0;
	}
	if (load_module != 0 && nr_param == 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2, "_SD_Echo_SetNrParam",
			  "!load_module || nr_param");
		return 0;
	}
	if ((sdecho_global_zone_mask & 8) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## ++ %s (%p)\n", "_SD_Echo_SetNrParam", hEcho);
	}
	enable = -1;
	if (nr_param != 0)
		enable = *(int *)nr_param;
	print_set_module(*(void **)((char *)hEcho + 0xf4), "NR", load_module,
			 enable);

	((void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[6])(*(void **)hEcho);
	flags = *(uint16_t *)((char *)hEcho + 4);
	if ((flags & 0x80a7) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		/* stock omits the locked-mask argument the format string expects */
		printf_cb(STR_API_LOCK_FAIL_V2_2, "_SD_Echo_SetNrParam");
		flags = *(uint16_t *)((char *)hEcho + 4);
	}
	*(uint16_t *)((char *)hEcho + 4) = (uint16_t)(flags | 0x20);

	if (*(void **)((char *)hEcho + 0xf4) != 0)
		echo_GetFilterParam(*(void **)((char *)hEcho + 0xf4), filter_nr,
				    0x14);

	if (load_module != 0) {
		if ((sdecho_global_zone_mask & 0x10) != 0)
			print_echo_nr_params(nr_param);
		*(uint32_t *)filter_nr = *(uint32_t *)nr_param;
		*(uint16_t *)(filter_nr + 16) =
			*(uint16_t *)((char *)nr_param + 4);
	}

	sd_filter_spawn(*(void **)((char *)hEcho + 0x28), info);
	*(uint32_t *)(info + 0x1c) =
		((uint32_t)*((unsigned char *)hEcho + 7) << 16) | 0x500;
	ret = 0;
	if (echo_SetFilterParam((void **)((char *)hEcho + 0xf4), info, 5,
				load_module & 0xff, filter_nr) != 0) {
		echo_core_update(hEcho);
		ret = 1;
	}

	flags = *(uint16_t *)((char *)hEcho + 4);
	*(uint16_t *)((char *)hEcho + 4) = (uint16_t)(flags & 0xffdf);
	((void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[7])(*(void **)hEcho);
	if ((sdecho_global_zone_mask & 8) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## -- %s (%p)\n", "_SD_Echo_SetNrParam", hEcho);
	}
	return ret;
}

int _SD_Echo_GetRnnoiseParam(void *echo, void *param)
{
	(void)echo;
	(void)param;
	return 0;
}

int _SD_Echo_SetRnnoiseParam(void *echo, int load_module, void *rnnoise_param)
{
	void (*printf_cb)(const char *, ...);

	(void)echo;
	(void)rnnoise_param;
	if (load_module == 0 || (sdecho_global_zone_mask & 1) == 0)
		return 0;
	printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
	printf_cb("## %s ERR: Echo not support Rnnoise\n",
		  "_SD_Echo_SetRnnoiseParam");
	return 0;
}

int _SD_Echo_GetAIDenoiseParam(void *echo, void *param)
{
	(void)echo;
	(void)param;
	return 0;
}

int _SD_Echo_SetAIDenoiseParam(void *echo, int load_module, void *aidenoise_param)
{
	void (*printf_cb)(const char *, ...);

	(void)echo;
	(void)aidenoise_param;
	if (load_module == 0 || (sdecho_global_zone_mask & 1) == 0)
		return 0;
	printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
	printf_cb("## %s ERR: Echo not support AIDenoise\n",
		  "_SD_Echo_SetAIDenoiseParam");
	return 0;
}

int _SD_Echo_GetAgcParam(void *hEcho, void *agc_param)
{
	void (*printf_cb)(const char *, ...);
	unsigned char buf[20] __attribute__((aligned(4)));
	int ret;

	if (hEcho == 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2, "_SD_Echo_GetAgcParam", "hEcho");
		return 0;
	}
	if (*((unsigned char *)hEcho + 6) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2, "_SD_Echo_GetAgcParam",
			  "pCtrl->pathType == 0");
		return 0;
	}
	if (agc_param == 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2, "_SD_Echo_GetAgcParam",
			  "agc_param");
		return 0;
	}
	if ((sdecho_global_zone_mask & 8) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## ++ %s (%p)\n", "_SD_Echo_GetAgcParam", hEcho);
	}
	ret = echo_GetFilterParam(*(void **)((char *)hEcho + 0xf4), buf, 0x14);
	if (ret != 0) {
		*(uint32_t *)agc_param = *(uint32_t *)(buf + 4);
		*(uint32_t *)((char *)agc_param + 4) = *(uint32_t *)(buf + 8);
		*(uint16_t *)((char *)agc_param + 8) = *(uint16_t *)(buf + 12);
		*(uint16_t *)((char *)agc_param + 10) = *(uint16_t *)(buf + 14);
		*(int16_t *)((char *)agc_param + 12) = *(int16_t *)(buf + 18);
		ret = 1;
	}
	if ((sdecho_global_zone_mask & 8) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## -- %s (%p)\n", "_SD_Echo_GetAgcParam", hEcho);
	}
	return ret;
}

/* AGC lives inside the NR filter at hEcho+0xf4. load_module=0 only clears
 * agcEna. Request 0x35 is Speex GET_AGC_GAIN; Anyka's NR ioctl uses it after
 * a successful param update. */
int _SD_Echo_SetAgcParam(void *hEcho, int load_module, void *agc_param)
{
	void (*printf_cb)(const char *, ...);
	uint16_t flags;
	int enable;
	int ret;
	uint32_t filter_nr[5];
	unsigned char info[0x104];
	struct {
		int32_t request;
		void **echo;
	} ctl;

	filter_nr[0] = 0;
	filter_nr[1] = 0;
	filter_nr[2] = 0;
	filter_nr[3] = 0;
	filter_nr[4] = 0;

	if (hEcho == 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2, "_SD_Echo_SetAgcParam",
			  "hEcho");
		return 0;
	}
	if (*((unsigned char *)hEcho + 6) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2, "_SD_Echo_SetAgcParam",
			  "pCtrl->pathType == 0");
		return 0;
	}
	if (load_module != 0 && agc_param == 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2, "_SD_Echo_SetAgcParam",
			  "!load_module || agc_param");
		return 0;
	}
	if ((sdecho_global_zone_mask & 8) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## ++ %s (%p)\n", "_SD_Echo_SetAgcParam", hEcho);
	}
	enable = -1;
	if (agc_param != 0)
		enable = *(int *)agc_param;
	print_set_module(*(void **)((char *)hEcho + 0xf4), "AGC", load_module,
			 enable);

	((void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[6])(*(void **)hEcho);
	flags = *(uint16_t *)((char *)hEcho + 4);
	if ((flags & 0x80a7) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		/* stock omits the locked-mask argument the format string expects */
		printf_cb(STR_API_LOCK_FAIL_V2_2, "_SD_Echo_SetAgcParam");
		flags = *(uint16_t *)((char *)hEcho + 4);
	}
	*(uint16_t *)((char *)hEcho + 4) = (uint16_t)(flags | 0x20);

	if (*(void **)((char *)hEcho + 0xf4) != 0)
		echo_GetFilterParam(*(void **)((char *)hEcho + 0xf4), filter_nr,
				    0x14);

	if (load_module == 0) {
		filter_nr[1] = 0;
	} else if (filter_nr[0] == 0) {
		if ((sdecho_global_zone_mask & 1) != 0) {
			printf_cb = (void (*)(const char *, ...))
				((uintptr_t *)g_sdlib_cb_V2_2)[2];
			printf_cb("## ERR: can't load AGC before enabling NR\n");
		}
		ret = 0;
		goto out;
	} else {
		if ((sdecho_global_zone_mask & 0x10) != 0) {
			printf_cb = (void (*)(const char *, ...))
				((uintptr_t *)g_sdlib_cb_V2_2)[2];
			printf_cb("##\tagcEna          = %d\n",
				  *(int *)agc_param);
			printf_cb = (void (*)(const char *, ...))
				((uintptr_t *)g_sdlib_cb_V2_2)[2];
			printf_cb("##\tagcLevel        = %d\n",
				  *(int *)((char *)agc_param + 4));
			printf_cb = (void (*)(const char *, ...))
				((uintptr_t *)g_sdlib_cb_V2_2)[2];
			printf_cb("##\tmaxGain         = %d\n",
				  *(uint16_t *)((char *)agc_param + 8));
			printf_cb = (void (*)(const char *, ...))
				((uintptr_t *)g_sdlib_cb_V2_2)[2];
			printf_cb("##\tminGain         = %d\n",
				  *(uint16_t *)((char *)agc_param + 10));
			printf_cb = (void (*)(const char *, ...))
				((uintptr_t *)g_sdlib_cb_V2_2)[2];
			printf_cb("##\tnearSensitivity = %d\n",
				  *(int16_t *)((char *)agc_param + 12));
		}
		filter_nr[1] = *(uint32_t *)agc_param;
		filter_nr[2] = *(uint32_t *)((char *)agc_param + 4);
		*(uint16_t *)((char *)filter_nr + 12) =
			*(uint16_t *)((char *)agc_param + 8);
		*(uint16_t *)((char *)filter_nr + 14) =
			*(uint16_t *)((char *)agc_param + 10);
		*(uint16_t *)((char *)filter_nr + 18) =
			*(uint16_t *)((char *)agc_param + 12);
	}

	if (*(void **)((char *)hEcho + 0xf4) == 0) {
		ret = 1;
		goto out;
	}

	sd_filter_spawn(*(void **)((char *)hEcho + 0x28), info);
	*(uint32_t *)(info + 0x1c) =
		((uint32_t)*((unsigned char *)hEcho + 7) << 16) | 0x500;
	if (echo_SetFilterParam((void **)((char *)hEcho + 0xf4), info, 5, 1,
				filter_nr) != 0) {
		ctl.request = 0x35;
		ctl.echo = &hEcho;
		ret = 1;
		_SD_Filter_IOControl(*(void **)((char *)hEcho + 0xf4), &ctl);
	} else {
		ret = 0;
	}

out:
	flags = *(uint16_t *)((char *)hEcho + 4);
	*(uint16_t *)((char *)hEcho + 4) = (uint16_t)(flags & 0xffdf);
	((void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[7])(*(void **)hEcho);
	if ((sdecho_global_zone_mask & 8) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## -- %s (%p)\n", "_SD_Echo_SetAgcParam", hEcho);
	}
	return ret;
}

int _SD_Echo_GetNearEqParam(void *hEcho, void *eq_param)
{
	void (*printf_cb)(const char *, ...);
	int ret;

	if (hEcho == 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2, "_SD_Echo_GetNearEqParam", "hEcho");
		return 0;
	}
	if (*((unsigned char *)hEcho + 6) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2, "_SD_Echo_GetNearEqParam",
			  "pCtrl->pathType == 0");
		return 0;
	}
	if (eq_param == 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2, "_SD_Echo_GetNearEqParam",
			  "eq_param");
		return 0;
	}
	if ((sdecho_global_zone_mask & 8) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## ++ %s (%p)\n", "_SD_Echo_GetNearEqParam", hEcho);
	}
	ret = echo_GetProcessorParam(*(void **)((char *)hEcho + 0x60), eq_param,
				     0x84);
	if ((sdecho_global_zone_mask & 8) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## -- %s (%p)\n", "_SD_Echo_GetNearEqParam", hEcho);
	}
	return ret;
}

int _SD_Echo_SetNearEqParam(void *hEcho, int load_module, void *eq_param)
{
	void (*printf_cb)(const char *, ...);
	uint16_t flags;
	int ret;

	if (hEcho == 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2, "_SD_Echo_SetNearEqParam",
			  "hEcho");
		return 0;
	}
	if (*((unsigned char *)hEcho + 6) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2, "_SD_Echo_SetNearEqParam",
			  "pCtrl->pathType == 0");
		return 0;
	}
	if (load_module != 0 && eq_param == 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2, "_SD_Echo_SetNearEqParam",
			  "!load_module || eq_param");
		return 0;
	}
	if ((sdecho_global_zone_mask & 8) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## ++ %s (%p)\n", "_SD_Echo_SetNearEqParam", hEcho);
	}
	print_set_module(
		SD_Graph_Get_Module_Handle(*(void **)((char *)hEcho + 0x60)),
		"near_EQ", load_module, -1);

	((void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[6])(*(void **)hEcho);
	flags = *(uint16_t *)((char *)hEcho + 4);
	if ((flags & 0x80a7) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		/* stock omits the locked-mask argument the format string expects */
		printf_cb(STR_API_LOCK_FAIL_V2_2, "_SD_Echo_SetNearEqParam");
		flags = *(uint16_t *)((char *)hEcho + 4);
	}
	*(uint16_t *)((char *)hEcho + 4) = (uint16_t)(flags | 0x20);

	if (load_module != 0) {
		if ((sdecho_global_zone_mask & 0x10) != 0)
			print_echo_eq_params(eq_param);
		*(uint16_t *)((char *)eq_param + 0x82) = 0x80;
	}

	ret = echo_SetProcessorParam(*(void **)((char *)hEcho + 0x60),
				     *(void **)((char *)hEcho + 0x28), 1,
				     load_module & 0xff, eq_param);
	flags = *(uint16_t *)((char *)hEcho + 4);
	*(uint16_t *)((char *)hEcho + 4) = (uint16_t)(flags & 0xffdf);
	((void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[7])(*(void **)hEcho);
	if ((sdecho_global_zone_mask & 8) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## -- %s (%p)\n", "_SD_Echo_SetNearEqParam", hEcho);
	}
	return ret != 0;
}

int _SD_Echo_GetFarEqParam(void *hEcho, void *eq_param)
{
	void (*printf_cb)(const char *, ...);
	int ret;

	if (hEcho == 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2, "_SD_Echo_GetFarEqParam", "hEcho");
		return 0;
	}
	if (*((unsigned char *)hEcho + 6) != 1) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2, "_SD_Echo_GetFarEqParam",
			  "pCtrl->pathType == 1");
		return 0;
	}
	if (eq_param == 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2, "_SD_Echo_GetFarEqParam",
			  "eq_param");
		return 0;
	}
	if ((sdecho_global_zone_mask & 8) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## ++ %s (%p)\n", "_SD_Echo_GetFarEqParam", hEcho);
	}
	ret = echo_GetProcessorParam(*(void **)((char *)hEcho + 0x58), eq_param,
				     0x84);
	if ((sdecho_global_zone_mask & 8) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## -- %s (%p)\n", "_SD_Echo_GetFarEqParam", hEcho);
	}
	return ret;
}

int _SD_Echo_SetFarEqParam(void *hEcho, int load_module, void *eq_param)
{
	void (*printf_cb)(const char *, ...);
	uint16_t flags;
	int ret;

	if (hEcho == 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2, "_SD_Echo_SetFarEqParam",
			  "hEcho");
		return 0;
	}
	if (*((unsigned char *)hEcho + 6) != 1) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2, "_SD_Echo_SetFarEqParam",
			  "pCtrl->pathType == 1");
		return 0;
	}
	if (load_module != 0 && eq_param == 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2, "_SD_Echo_SetFarEqParam",
			  "!load_module || eq_param");
		return 0;
	}
	if ((sdecho_global_zone_mask & 8) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## ++ %s (%p)\n", "_SD_Echo_SetFarEqParam", hEcho);
	}
	print_set_module(
		SD_Graph_Get_Module_Handle(*(void **)((char *)hEcho + 0x58)),
		"far_EQ", load_module, -1);

	((void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[6])(*(void **)hEcho);
	flags = *(uint16_t *)((char *)hEcho + 4);
	if ((flags & 0x81b8) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		/* stock omits the locked-mask argument the format string expects */
		printf_cb(STR_API_LOCK_FAIL_V2_2, "_SD_Echo_SetFarEqParam");
		flags = *(uint16_t *)((char *)hEcho + 4);
	}
	*(uint16_t *)((char *)hEcho + 4) = (uint16_t)(flags | 0x20);

	if (load_module != 0) {
		if ((sdecho_global_zone_mask & 0x10) != 0)
			print_echo_eq_params(eq_param);
		*(uint16_t *)((char *)eq_param + 0x82) = 0x80;
	}

	ret = echo_SetProcessorParam(*(void **)((char *)hEcho + 0x58),
				     *(void **)((char *)hEcho + 0x28), 1,
				     load_module & 0xff, eq_param);
	flags = *(uint16_t *)((char *)hEcho + 4);
	*(uint16_t *)((char *)hEcho + 4) = (uint16_t)(flags & 0xffdf);
	((void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[7])(*(void **)hEcho);
	if ((sdecho_global_zone_mask & 8) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## -- %s (%p)\n", "_SD_Echo_SetFarEqParam", hEcho);
	}
	return ret != 0;
}

int _SD_Echo_GetFarNrParam(void *hEcho, void *nr_param)
{
	void (*printf_cb)(const char *, ...);
	unsigned char buf[20] __attribute__((aligned(4)));
	int ret;

	if (hEcho == 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2, "_SD_Echo_GetFarNrParam",
			  "hEcho");
		return 0;
	}
	if (*((unsigned char *)hEcho + 6) != 1) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2, "_SD_Echo_GetFarNrParam",
			  "pCtrl->pathType == 1");
		return 0;
	}
	if (nr_param == 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2, "_SD_Echo_GetFarNrParam",
			  "nr_param");
		return 0;
	}
	if ((sdecho_global_zone_mask & 8) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## ++ %s (%p)\n", "_SD_Echo_GetFarNrParam", hEcho);
	}
	ret = echo_GetProcessorParam(*(void **)((char *)hEcho + 0x5c), buf, 0x14);
	if (ret != 0) {
		*(uint32_t *)nr_param = *(uint32_t *)buf;
		*(int16_t *)((char *)nr_param + 4) = *(int16_t *)(buf + 16);
		ret = 1;
	}
	if ((sdecho_global_zone_mask & 8) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## -- %s (%p)\n", "_SD_Echo_GetFarNrParam", hEcho);
	}
	return ret;
}

/*
 * Far NR is the graph module at hEcho+0x5c. The 20-byte processor block
 * matches near NR: nrEna at +0, noiseSuppressDb at +16. If the module
 * pointer is NULL, GetProcessorParam is skipped and ret stays 0. A failed
 * SetProcessorParam then returns that earlier Get result. Stock lock-fail
 * printf omits the locked-mask argument.
 */
int _SD_Echo_SetFarNrParam(void *hEcho, int load_module, void *nr_param)
{
	void (*printf_cb)(const char *, ...);
	uint16_t flags;
	int enable;
	int ret;
	unsigned char filter_nr[20];

	ret = 0;
	*(uint32_t *)filter_nr = 0;
	*(uint32_t *)(filter_nr + 4) = 0;
	*(uint32_t *)(filter_nr + 8) = 0;
	*(uint32_t *)(filter_nr + 12) = 0;
	*(uint32_t *)(filter_nr + 16) = 0;

	if (hEcho == 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2, "_SD_Echo_SetFarNrParam",
			  "hEcho");
		return 0;
	}
	if (*((unsigned char *)hEcho + 6) != 1) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2, "_SD_Echo_SetFarNrParam",
			  "pCtrl->pathType == 1");
		return 0;
	}
	if (load_module != 0 && nr_param == 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2, "_SD_Echo_SetFarNrParam",
			  "!load_module || nr_param");
		return 0;
	}
	if ((sdecho_global_zone_mask & 8) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## ++ %s (%p)\n", "_SD_Echo_SetFarNrParam", hEcho);
	}
	enable = -1;
	if (nr_param != 0)
		enable = *(int *)nr_param;
	print_set_module(
		SD_Graph_Get_Module_Handle(*(void **)((char *)hEcho + 0x5c)),
		"far_NR", load_module, enable);

	((void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[6])(*(void **)hEcho);
	flags = *(uint16_t *)((char *)hEcho + 4);
	if ((flags & 0x81b8) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		/* stock omits the locked-mask argument the format string expects */
		printf_cb(STR_API_LOCK_FAIL_V2_2, "_SD_Echo_SetFarNrParam");
		flags = *(uint16_t *)((char *)hEcho + 4);
	}
	*(uint16_t *)((char *)hEcho + 4) = (uint16_t)(flags | 0x20);

	if (*(void **)((char *)hEcho + 0x5c) != 0)
		ret = echo_GetProcessorParam(*(void **)((char *)hEcho + 0x5c),
					     filter_nr, 0x14);

	if (load_module != 0) {
		if ((sdecho_global_zone_mask & 0x10) != 0)
			print_echo_nr_params(nr_param);
		*(uint32_t *)filter_nr = *(uint32_t *)nr_param;
		*(uint16_t *)(filter_nr + 16) =
			*(uint16_t *)((char *)nr_param + 4);
	}

	if (echo_SetProcessorParam(*(void **)((char *)hEcho + 0x5c),
				   *(void **)((char *)hEcho + 0x28), 5,
				   load_module & 0xff, filter_nr) != 0)
		ret = 1;

	flags = *(uint16_t *)((char *)hEcho + 4);
	*(uint16_t *)((char *)hEcho + 4) = (uint16_t)(flags & 0xffdf);
	((void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[7])(*(void **)hEcho);
	if ((sdecho_global_zone_mask & 8) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## -- %s (%p)\n", "_SD_Echo_SetFarNrParam", hEcho);
	}
	return ret;
}

int _SD_Echo_GetFarHowlingSuppressParam(void *hEcho, void *hs_param)
{
	void (*printf_cb)(const char *, ...);
	int ret;

	if (hEcho == 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2,
			  "_SD_Echo_GetFarHowlingSuppressParam", "hEcho");
		return 0;
	}
	if (*((unsigned char *)hEcho + 6) != 1) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2,
			  "_SD_Echo_GetFarHowlingSuppressParam",
			  "pCtrl->pathType == 1");
		return 0;
	}
	if (hs_param == 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2,
			  "_SD_Echo_GetFarHowlingSuppressParam", "hs_param");
		return 0;
	}
	if ((sdecho_global_zone_mask & 8) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## ++ %s (%p)\n",
			  "_SD_Echo_GetFarHowlingSuppressParam", hEcho);
	}
	ret = echo_GetHsParam(*(void **)((char *)hEcho + 0x60), hs_param);
	if ((sdecho_global_zone_mask & 8) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## -- %s (%p)\n",
			  "_SD_Echo_GetFarHowlingSuppressParam", hEcho);
	}
	return ret;
}

/*
 * Far howling lives at hEcho+0x60. Unload calls
 * echo_SetProcessorParam(module, 0, 0, 0, 0) and returns 1 without using
 * that call's result. Stock lock-fail printf omits the locked-mask
 * argument. The later hs_param==0 path is kept from the binary even
 * though the earlier !load_module || hs_param check makes it unreachable
 * when load_module is nonzero.
 */
int _SD_Echo_SetFarHowlingSuppressParam(void *hEcho, int load_module,
					void *hs_param)
{
	void (*printf_cb)(const char *, ...);
	uint16_t flags;
	int ret;

	if (hEcho == 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2,
			  "_SD_Echo_SetFarHowlingSuppressParam", "hEcho");
		return 0;
	}
	if (*((unsigned char *)hEcho + 6) != 1) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2,
			  "_SD_Echo_SetFarHowlingSuppressParam",
			  "pCtrl->pathType == 1");
		return 0;
	}
	if (load_module != 0 && hs_param == 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2,
			  "_SD_Echo_SetFarHowlingSuppressParam",
			  "!load_module || hs_param");
		return 0;
	}
	if ((sdecho_global_zone_mask & 8) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## ++ %s (%p)\n",
			  "_SD_Echo_SetFarHowlingSuppressParam", hEcho);
	}
	print_set_module(
		SD_Graph_Get_Module_Handle(*(void **)((char *)hEcho + 0x60)),
		"far_HowlingSuppress", load_module, -1);

	((void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[6])(*(void **)hEcho);
	flags = *(uint16_t *)((char *)hEcho + 4);
	if ((flags & 0x81b8) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		/* stock omits the locked-mask argument the format string expects */
		printf_cb(STR_API_LOCK_FAIL_V2_2,
			  "_SD_Echo_SetFarHowlingSuppressParam");
		flags = *(uint16_t *)((char *)hEcho + 4);
	}
	*(uint16_t *)((char *)hEcho + 4) = (uint16_t)(flags | 0x20);

	if (load_module == 0) {
		echo_SetProcessorParam(*(void **)((char *)hEcho + 0x60), 0, 0, 0,
				       0);
		ret = 1;
	} else if (hs_param == 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2,
			  "_SD_Echo_SetFarHowlingSuppressParam", "hs_param");
		ret = 0;
	} else {
		if ((sdecho_global_zone_mask & 0x10) != 0)
			print_echo_hs_params(hs_param);
		ret = echo_SetHsParam((char *)hEcho + 0x28,
				      *(void **)((char *)hEcho + 0x60),
				      hs_param);
	}

	flags = *(uint16_t *)((char *)hEcho + 4);
	*(uint16_t *)((char *)hEcho + 4) = (uint16_t)(flags & 0xffdf);
	((void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[7])(*(void **)hEcho);
	if ((sdecho_global_zone_mask & 8) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## -- %s (%p)\n",
			  "_SD_Echo_SetFarHowlingSuppressParam", hEcho);
	}
	return ret;
}

int _SD_Echo_GetNearHowlingSuppressParam(void *hEcho, void *hs_param)
{
	void (*printf_cb)(const char *, ...);
	int ret;

	if (hEcho == 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2,
			  "_SD_Echo_GetNearHowlingSuppressParam", "hEcho");
		return 0;
	}
	if (*((unsigned char *)hEcho + 6) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2,
			  "_SD_Echo_GetNearHowlingSuppressParam",
			  "pCtrl->pathType == 0");
		return 0;
	}
	if (hs_param == 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2,
			  "_SD_Echo_GetNearHowlingSuppressParam", "hs_param");
		return 0;
	}
	if ((sdecho_global_zone_mask & 8) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## ++ %s (%p)\n",
			  "_SD_Echo_GetNearHowlingSuppressParam", hEcho);
	}
	ret = echo_GetHsParam(*(void **)((char *)hEcho + 0x6c), hs_param);
	if ((sdecho_global_zone_mask & 8) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## -- %s (%p)\n",
			  "_SD_Echo_GetNearHowlingSuppressParam", hEcho);
	}
	return ret;
}

/*
 * Near howling lives at hEcho+0x6c. Unload calls
 * echo_SetProcessorParam(module, 0, 0, 0, 0) and returns 1 without using
 * that call's result. Stock lock-fail printf omits the locked-mask
 * argument. The later hs_param==0 path is kept from the binary even
 * though the earlier !load_module || hs_param check makes it unreachable
 * when load_module is nonzero. g_sdlib_cb_V2_2 holds the callback table
 * pointer; stock indexes that table directly.
 */
int _SD_Echo_SetNearHowlingSuppressParam(void *hEcho, int load_module,
					 void *hs_param)
{
	uintptr_t *cb;
	void (*printf_cb)(const char *, ...);
	uint16_t flags;
	int ret;

	cb = (uintptr_t *)g_sdlib_cb_V2_2;
	if (hEcho == 0) {
		printf_cb = (void (*)(const char *, ...))cb[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2,
			  "_SD_Echo_SetNearHowlingSuppressParam", "hEcho");
		return 0;
	}
	if (*((unsigned char *)hEcho + 6) != 0) {
		printf_cb = (void (*)(const char *, ...))cb[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2,
			  "_SD_Echo_SetNearHowlingSuppressParam",
			  "pCtrl->pathType == 0");
		return 0;
	}
	if (load_module != 0 && hs_param == 0) {
		printf_cb = (void (*)(const char *, ...))cb[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2,
			  "_SD_Echo_SetNearHowlingSuppressParam",
			  "!load_module || hs_param");
		return 0;
	}
	if ((sdecho_global_zone_mask & 8) != 0) {
		printf_cb = (void (*)(const char *, ...))cb[2];
		printf_cb("## ++ %s (%p)\n",
			  "_SD_Echo_SetNearHowlingSuppressParam", hEcho);
	}
	print_set_module(
		SD_Graph_Get_Module_Handle(*(void **)((char *)hEcho + 0x6c)),
		"near_HowlingSuppress", load_module, -1);

	((void (*)(void *))cb[6])(*(void **)hEcho);
	flags = *(uint16_t *)((char *)hEcho + 4);
	if ((flags & 0x81b8) != 0) {
		printf_cb = (void (*)(const char *, ...))cb[2];
		/* stock omits the locked-mask argument the format string expects */
		printf_cb(STR_API_LOCK_FAIL_V2_2,
			  "_SD_Echo_SetNearHowlingSuppressParam");
		flags = *(uint16_t *)((char *)hEcho + 4);
	}
	*(uint16_t *)((char *)hEcho + 4) = (uint16_t)(flags | 0x20);

	if (load_module == 0) {
		echo_SetProcessorParam(*(void **)((char *)hEcho + 0x6c), 0, 0, 0,
				       0);
		ret = 1;
	} else if (hs_param == 0) {
		printf_cb = (void (*)(const char *, ...))cb[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2,
			  "_SD_Echo_SetNearHowlingSuppressParam", "hs_param");
		ret = 0;
	} else {
		if ((sdecho_global_zone_mask & 0x10) != 0)
			print_echo_hs_params(hs_param);
		ret = echo_SetHsParam((char *)hEcho + 0x28,
				      *(void **)((char *)hEcho + 0x6c),
				      hs_param);
	}

	flags = *(uint16_t *)((char *)hEcho + 4);
	*(uint16_t *)((char *)hEcho + 4) = (uint16_t)(flags & 0xffdf);
	((void (*)(void *))cb[7])(*(void **)hEcho);
	if ((sdecho_global_zone_mask & 8) != 0) {
		printf_cb = (void (*)(const char *, ...))cb[2];
		printf_cb("## -- %s (%p)\n",
			  "_SD_Echo_SetNearHowlingSuppressParam", hEcho);
	}
	return ret;
}

int _SD_Echo_GetFarVolumeParam(void *hEcho, void *vol_param)
{
	void (*printf_cb)(const char *, ...);
	unsigned char aslc_param[0x74];
	int ret;

	if (hEcho == 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2, "_SD_Echo_GetFarVolumeParam",
			  "hEcho");
		return 0;
	}
	if (*((unsigned char *)hEcho + 6) != 1) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2, "_SD_Echo_GetFarVolumeParam",
			  "pCtrl->pathType == 1");
		return 0;
	}
	if (vol_param == 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2, "_SD_Echo_GetFarVolumeParam",
			  "vol_param");
		return 0;
	}
	if ((sdecho_global_zone_mask & 8) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## ++ %s (%p)\n", "_SD_Echo_GetFarVolumeParam", hEcho);
	}
	ret = echo_GetProcessorParam(*(void **)((char *)hEcho + 0x64), aslc_param,
				     0x74);
	memcpy(vol_param, (char *)hEcho + 0x6c, 8);
	if ((sdecho_global_zone_mask & 8) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## -- %s (%p)\n", "_SD_Echo_GetFarVolumeParam", hEcho);
	}
	return ret;
}

/*
 * Far volume/ASLC: module at +0x64, cached 8-byte vol_param at +0x6c.
 * load_module=0 restores default_vol_param after a successful unload.
 * Stock lock-fail printf omits the locked-mask argument.
 */
int _SD_Echo_SetFarVolumeParam(void *hEcho, int load_module, void *vol_param)
{
	void (*printf_cb)(const char *, ...);
	uint16_t flags;
	int ret;

	if (hEcho == 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2, "_SD_Echo_SetFarVolumeParam",
			  "hEcho");
		return 0;
	}
	if (*((unsigned char *)hEcho + 6) != 1) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2, "_SD_Echo_SetFarVolumeParam",
			  "pCtrl->pathType == 1");
		return 0;
	}
	if (load_module != 0 && vol_param == 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2, "_SD_Echo_SetFarVolumeParam",
			  "!load_module || vol_param");
		return 0;
	}
	if ((sdecho_global_zone_mask & 8) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## ++ %s (%p)\n", "_SD_Echo_SetFarVolumeParam",
			  hEcho);
	}
	print_set_module(
		SD_Graph_Get_Module_Handle(*(void **)((char *)hEcho + 0x64)),
		"far_Volume", load_module, -1);

	((void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[6])(*(void **)hEcho);
	flags = *(uint16_t *)((char *)hEcho + 4);
	if ((flags & 0x81b8) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		/* stock omits the locked-mask argument the format string expects */
		printf_cb(STR_API_LOCK_FAIL_V2_2, "_SD_Echo_SetFarVolumeParam");
		flags = *(uint16_t *)((char *)hEcho + 4);
	}
	*(uint16_t *)((char *)hEcho + 4) = (uint16_t)(flags | 0x20);

	ret = echo_SetVolumeParam((char *)hEcho + 0x14, (char *)hEcho + 0x28,
				  *(void **)((char *)hEcho + 0x64),
				  load_module, vol_param);
	if (ret != 0) {
		if (load_module == 0)
			memcpy((char *)hEcho + 0x6c, default_vol_param, 8);
		else
			memcpy((char *)hEcho + 0x6c, vol_param, 8);
	}

	flags = *(uint16_t *)((char *)hEcho + 4);
	*(uint16_t *)((char *)hEcho + 4) = (uint16_t)(flags & 0xffdf);
	((void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[7])(*(void **)hEcho);
	if ((sdecho_global_zone_mask & 8) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## -- %s (%p)\n", "_SD_Echo_SetFarVolumeParam",
			  hEcho);
	}
	return ret;
}

int _SD_Echo_GetNearVolumeParam(void *hEcho, void *vol_param)
{
	void (*printf_cb)(const char *, ...);
	unsigned char aslc_param[0x74];
	int ret;

	if (hEcho == 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2, "_SD_Echo_GetNearVolumeParam",
			  "hEcho");
		return 0;
	}
	if (*((unsigned char *)hEcho + 6) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2, "_SD_Echo_GetNearVolumeParam",
			  "pCtrl->pathType == 0");
		return 0;
	}
	if (vol_param == 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2, "_SD_Echo_GetNearVolumeParam",
			  "vol_param");
		return 0;
	}
	if ((sdecho_global_zone_mask & 8) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## ++ %s (%p)\n", "_SD_Echo_GetNearVolumeParam", hEcho);
	}
	ret = echo_GetProcessorParam(*(void **)((char *)hEcho + 0x70), aslc_param,
				     0x74);
	memcpy(vol_param, (char *)hEcho + 0x78, 8);
	if ((sdecho_global_zone_mask & 8) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## -- %s (%p)\n", "_SD_Echo_GetNearVolumeParam", hEcho);
	}
	return ret;
}

/*
 * Near volume/ASLC: module at +0x70, cached 8-byte vol_param at +0x78.
 * load_module=0 restores default_vol_param after a successful unload.
 * Stock lock-fail printf omits the locked-mask argument.
 */
int _SD_Echo_SetNearVolumeParam(void *hEcho, int load_module, void *vol_param)
{
	void (*printf_cb)(const char *, ...);
	uint16_t flags;
	int ret;

	if (hEcho == 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2, "_SD_Echo_SetNearVolumeParam",
			  "hEcho");
		return 0;
	}
	if (*((unsigned char *)hEcho + 6) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2, "_SD_Echo_SetNearVolumeParam",
			  "pCtrl->pathType == 0");
		return 0;
	}
	if (load_module != 0 && vol_param == 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2, "_SD_Echo_SetNearVolumeParam",
			  "!load_module || vol_param");
		return 0;
	}
	if ((sdecho_global_zone_mask & 8) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## ++ %s (%p)\n", "_SD_Echo_SetNearVolumeParam",
			  hEcho);
	}
	print_set_module(
		SD_Graph_Get_Module_Handle(*(void **)((char *)hEcho + 0x70)),
		"near_Volume", load_module, -1);

	((void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[6])(*(void **)hEcho);
	flags = *(uint16_t *)((char *)hEcho + 4);
	if ((flags & 0x80a7) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		/* stock omits the locked-mask argument the format string expects */
		printf_cb(STR_API_LOCK_FAIL_V2_2, "_SD_Echo_SetNearVolumeParam");
		flags = *(uint16_t *)((char *)hEcho + 4);
	}
	*(uint16_t *)((char *)hEcho + 4) = (uint16_t)(flags | 0x20);

	ret = echo_SetVolumeParam((char *)hEcho + 0x14, (char *)hEcho + 0x28,
				  *(void **)((char *)hEcho + 0x70),
				  load_module, vol_param);
	if (ret != 0) {
		if (load_module == 0)
			memcpy((char *)hEcho + 0x78, default_vol_param, 8);
		else
			memcpy((char *)hEcho + 0x78, vol_param, 8);
	}

	flags = *(uint16_t *)((char *)hEcho + 4);
	*(uint16_t *)((char *)hEcho + 4) = (uint16_t)(flags & 0xffdf);
	((void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[7])(*(void **)hEcho);
	if ((sdecho_global_zone_mask & 8) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## -- %s (%p)\n", "_SD_Echo_SetNearVolumeParam",
			  hEcho);
	}
	return ret;
}

int _SD_Echo_GetFarAslcParam(void *hEcho, void *aslc_param)
{
	void (*printf_cb)(const char *, ...);
	int ret;

	if (hEcho == 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2, "_SD_Echo_GetFarAslcParam",
			  "hEcho");
		return 0;
	}
	if (*((unsigned char *)hEcho + 6) != 1) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2, "_SD_Echo_GetFarAslcParam",
			  "pCtrl->pathType == 1");
		return 0;
	}
	if (aslc_param == 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2, "_SD_Echo_GetFarAslcParam",
			  "aslc_param");
		return 0;
	}
	if ((sdecho_global_zone_mask & 8) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## ++ %s (%p)\n", "_SD_Echo_GetFarAslcParam", hEcho);
	}
	ret = echo_GetProcessorParam(*(void **)((char *)hEcho + 0x64), aslc_param,
				     0x74);
	if ((sdecho_global_zone_mask & 8) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## -- %s (%p)\n", "_SD_Echo_GetFarAslcParam", hEcho);
	}
	return ret;
}

/*
 * Far ASLC lives at hEcho+0x64. On success the 8-byte volume cache at
 * hEcho+0x6c is refreshed from aslcLimitLevel/vol_dB, or from
 * default_vol_param when unloading. aslcEna is a byte. Stock lock-fail
 * printf omits the mask. hEcho+0x14 is the value passed as channels.
 */
int _SD_Echo_SetFarAslcParam(void *hEcho, int load_module, void *aslc_param)
{
	void (*printf_cb)(const char *, ...);
	uint16_t flags;
	int enable;
	int ret;

	if (hEcho == 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2, "_SD_Echo_SetFarAslcParam",
			  "hEcho");
		return 0;
	}
	if (*((unsigned char *)hEcho + 6) != 1) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2, "_SD_Echo_SetFarAslcParam",
			  "pCtrl->pathType == 1");
		return 0;
	}
	if (load_module != 0 && aslc_param == 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2, "_SD_Echo_SetFarAslcParam",
			  "!load_module || aslc_param");
		return 0;
	}
	if ((sdecho_global_zone_mask & 8) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## ++ %s (%p)\n", "_SD_Echo_SetFarAslcParam", hEcho);
	}
	enable = -1;
	if (aslc_param != 0)
		enable = *(unsigned char *)aslc_param;
	print_set_module(
		SD_Graph_Get_Module_Handle(*(void **)((char *)hEcho + 0x64)),
		"far_Aslc", load_module, enable);

	((void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[6])(*(void **)hEcho);
	flags = *(uint16_t *)((char *)hEcho + 4);
	if ((flags & 0x81b8) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		/* stock omits the locked-mask argument the format string expects */
		printf_cb(STR_API_LOCK_FAIL_V2_2, "_SD_Echo_SetFarAslcParam");
		flags = *(uint16_t *)((char *)hEcho + 4);
	}
	*(uint16_t *)((char *)hEcho + 4) = (uint16_t)(flags | 0x20);

	ret = echo_SetAslcParam(*(int *)((char *)hEcho + 0x14),
				(char *)hEcho + 0x28,
				*(void **)((char *)hEcho + 0x64), load_module,
				aslc_param);
	if (ret != 0) {
		if (load_module == 0) {
			memcpy((char *)hEcho + 0x6c, default_vol_param, 8);
		} else {
			*(uint32_t *)((char *)hEcho + 0x6c) =
				*(uint16_t *)((char *)aslc_param + 2);
			*(int32_t *)((char *)hEcho + 0x70) =
				*(int32_t *)((char *)aslc_param + 8);
		}
	}

	flags = *(uint16_t *)((char *)hEcho + 4);
	*(uint16_t *)((char *)hEcho + 4) = (uint16_t)(flags & 0xffdf);
	((void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[7])(*(void **)hEcho);
	if ((sdecho_global_zone_mask & 8) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## -- %s (%p)\n", "_SD_Echo_SetFarAslcParam", hEcho);
	}
	return ret;
}

int _SD_Echo_GetNearAslcParam(void *hEcho, void *aslc_param)
{
	void (*printf_cb)(const char *, ...);
	int ret;

	if (hEcho == 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2, "_SD_Echo_GetNearAslcParam",
			  "hEcho");
		return 0;
	}
	if (*((unsigned char *)hEcho + 6) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2, "_SD_Echo_GetNearAslcParam",
			  "pCtrl->pathType == 0");
		return 0;
	}
	if (aslc_param == 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2, "_SD_Echo_GetNearAslcParam",
			  "aslc_param");
		return 0;
	}
	if ((sdecho_global_zone_mask & 8) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## ++ %s (%p)\n", "_SD_Echo_GetNearAslcParam", hEcho);
	}
	ret = echo_GetProcessorParam(*(void **)((char *)hEcho + 0x70), aslc_param,
				     0x74);
	if ((sdecho_global_zone_mask & 8) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## -- %s (%p)\n", "_SD_Echo_GetNearAslcParam", hEcho);
	}
	return ret;
}

/*
 * Near ASLC lives at hEcho+0x70. On success the 8-byte volume cache at
 * hEcho+0x78 is refreshed from aslcLimitLevel/vol_dB, or from
 * default_vol_param when unloading. aslcEna is a byte. Stock lock-fail
 * printf omits the mask. hEcho+0x14 is the value passed as channels.
 */
int _SD_Echo_SetNearAslcParam(void *hEcho, int load_module, void *aslc_param)
{
	void (*printf_cb)(const char *, ...);
	uint16_t flags;
	int enable;
	int ret;

	if (hEcho == 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2, "_SD_Echo_SetNearAslcParam",
			  "hEcho");
		return 0;
	}
	if (*((unsigned char *)hEcho + 6) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2, "_SD_Echo_SetNearAslcParam",
			  "pCtrl->pathType == 0");
		return 0;
	}
	if (load_module != 0 && aslc_param == 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2, "_SD_Echo_SetNearAslcParam",
			  "!load_module || aslc_param");
		return 0;
	}
	if ((sdecho_global_zone_mask & 8) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## ++ %s (%p)\n", "_SD_Echo_SetNearAslcParam", hEcho);
	}
	enable = -1;
	if (aslc_param != 0)
		enable = *(unsigned char *)aslc_param;
	print_set_module(
		SD_Graph_Get_Module_Handle(*(void **)((char *)hEcho + 0x70)),
		"near_Aslc", load_module, enable);

	((void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[6])(*(void **)hEcho);
	flags = *(uint16_t *)((char *)hEcho + 4);
	if ((flags & 0x80a7) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		/* stock omits the locked-mask argument the format string expects */
		printf_cb(STR_API_LOCK_FAIL_V2_2, "_SD_Echo_SetNearAslcParam");
		flags = *(uint16_t *)((char *)hEcho + 4);
	}
	*(uint16_t *)((char *)hEcho + 4) = (uint16_t)(flags | 0x20);

	ret = echo_SetAslcParam(*(int *)((char *)hEcho + 0x14),
				(char *)hEcho + 0x28,
				*(void **)((char *)hEcho + 0x70), load_module,
				aslc_param);
	if (ret != 0) {
		if (load_module == 0) {
			memcpy((char *)hEcho + 0x78, default_vol_param, 8);
		} else {
			*(uint32_t *)((char *)hEcho + 0x78) =
				*(uint16_t *)((char *)aslc_param + 2);
			*(int32_t *)((char *)hEcho + 0x7c) =
				*(int32_t *)((char *)aslc_param + 8);
		}
	}

	flags = *(uint16_t *)((char *)hEcho + 4);
	*(uint16_t *)((char *)hEcho + 4) = (uint16_t)(flags & 0xffdf);
	((void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[7])(*(void **)hEcho);
	if ((sdecho_global_zone_mask & 8) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## -- %s (%p)\n", "_SD_Echo_SetNearAslcParam", hEcho);
	}
	return ret;
}

int _SD_Echo_GetFarJitterBufParam(void *hEcho, void *pcmbuf_param)
{
	void (*printf_cb)(const char *, ...);
	int ret;

	if (hEcho == 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2, "_SD_Echo_GetFarJitterBufParam",
			  "hEcho");
		return 0;
	}
	if (*((unsigned char *)hEcho + 6) != 1) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2, "_SD_Echo_GetFarJitterBufParam",
			  "pCtrl->pathType == 1");
		return 0;
	}
	if (pcmbuf_param == 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2, "_SD_Echo_GetFarJitterBufParam",
			  "pcmbuf_param");
		return 0;
	}
	if ((sdecho_global_zone_mask & 8) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## ++ %s (%p)\n", "_SD_Echo_GetFarJitterBufParam", hEcho);
	}
	ret = echo_GetProcessorParam(*(void **)((char *)hEcho + 0x68),
				     pcmbuf_param, 0x14);
	if ((sdecho_global_zone_mask & 8) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## -- %s (%p)\n", "_SD_Echo_GetFarJitterBufParam", hEcho);
	}
	return ret;
}

/*
 * Far jitter buffer lives at hEcho+0x68. load_module=0 is refused and
 * returns 0. On a successful set, a nonzero upperBound at pcmbuf_param+16
 * stores 1 at hEcho+0x2c; FillFarStream reads that word. Stock lock-fail
 * printf omits the locked-mask argument.
 */
int _SD_Echo_SetFarJitterBufParam(void *hEcho, int load_module,
				  void *pcmbuf_param)
{
	void (*printf_cb)(const char *, ...);
	uint16_t flags;
	int ret;

	if (hEcho == 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2,
			  "_SD_Echo_SetFarJitterBufParam", "hEcho");
		return 0;
	}
	if (*((unsigned char *)hEcho + 6) != 1) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2,
			  "_SD_Echo_SetFarJitterBufParam",
			  "pCtrl->pathType == 1");
		return 0;
	}
	if (load_module == 0) {
		if ((sdecho_global_zone_mask & 1) != 0) {
			printf_cb = (void (*)(const char *, ...))
				((uintptr_t *)g_sdlib_cb_V2_2)[2];
			printf_cb("## you can't unload far_JitterBuf\n");
		}
		return 0;
	}
	if (pcmbuf_param == 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2,
			  "_SD_Echo_SetFarJitterBufParam", "pcmbuf_param");
		return 0;
	}
	if ((sdecho_global_zone_mask & 8) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## ++ %s (%p)\n", "_SD_Echo_SetFarJitterBufParam",
			  hEcho);
	}
	print_set_module(
		SD_Graph_Get_Module_Handle(*(void **)((char *)hEcho + 0x68)),
		"far_JitterBuf", load_module, -1);
	if ((sdecho_global_zone_mask & 0x10) != 0)
		print_echo_jitterbuf_params(pcmbuf_param);

	((void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[6])(*(void **)hEcho);
	flags = *(uint16_t *)((char *)hEcho + 4);
	if ((flags & 0x81b8) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		/* stock omits the locked-mask argument the format string expects */
		printf_cb(STR_API_LOCK_FAIL_V2_2,
			  "_SD_Echo_SetFarJitterBufParam");
		flags = *(uint16_t *)((char *)hEcho + 4);
	}
	*(uint16_t *)((char *)hEcho + 4) = (uint16_t)(flags | 0x20);

	if (echo_SetProcessorParam(*(void **)((char *)hEcho + 0x68),
				   *(void **)((char *)hEcho + 0x28), 17,
				   load_module & 0xff, pcmbuf_param) == 0) {
		ret = 0;
	} else {
		if (*(int32_t *)((char *)pcmbuf_param + 16) != 0)
			*(int32_t *)((char *)hEcho + 0x2c) = 1;
		ret = 1;
	}

	flags = *(uint16_t *)((char *)hEcho + 4);
	*(uint16_t *)((char *)hEcho + 4) = (uint16_t)(flags & 0xffdf);
	((void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[7])(*(void **)hEcho);
	if ((sdecho_global_zone_mask & 8) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## -- %s (%p)\n", "_SD_Echo_SetFarJitterBufParam",
			  hEcho);
	}
	return ret;
}

int _SD_Echo_GetNearJitterBufParam(void *hEcho, void *pcmbuf_param)
{
	void (*printf_cb)(const char *, ...);
	int ret;

	if (hEcho == 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2, "_SD_Echo_GetNearJitterBufParam",
			  "hEcho");
		return 0;
	}
	if (*((unsigned char *)hEcho + 6) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2, "_SD_Echo_GetNearJitterBufParam",
			  "pCtrl->pathType == 0");
		return 0;
	}
	if (pcmbuf_param == 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2, "_SD_Echo_GetNearJitterBufParam",
			  "pcmbuf_param");
		return 0;
	}
	if ((sdecho_global_zone_mask & 8) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## ++ %s (%p)\n", "_SD_Echo_GetNearJitterBufParam", hEcho);
	}
	ret = echo_GetProcessorParam(*(void **)((char *)hEcho + 0x74),
				     pcmbuf_param, 0x14);
	if ((sdecho_global_zone_mask & 8) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## -- %s (%p)\n", "_SD_Echo_GetNearJitterBufParam", hEcho);
	}
	return ret;
}

/*
 * Near jitter buffer lives at hEcho+0x74. load_module=0 is refused and
 * returns 0. On a successful set, a nonzero upperBound at pcmbuf_param+16
 * stores 1 at hEcho+0x2c; FillFarStream reads that word. Stock lock-fail
 * printf omits the locked-mask argument.
 */
int _SD_Echo_SetNearJitterBufParam(void *hEcho, int load_module,
				   void *pcmbuf_param)
{
	void (*printf_cb)(const char *, ...);
	uint16_t flags;
	int ret;

	if (hEcho == 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2,
			  "_SD_Echo_SetNearJitterBufParam", "hEcho");
		return 0;
	}
	if (*((unsigned char *)hEcho + 6) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2,
			  "_SD_Echo_SetNearJitterBufParam",
			  "pCtrl->pathType == 0");
		return 0;
	}
	if (load_module == 0) {
		if ((sdecho_global_zone_mask & 1) != 0) {
			printf_cb = (void (*)(const char *, ...))
				((uintptr_t *)g_sdlib_cb_V2_2)[2];
			printf_cb("## you can't unload near_JitterBuf\n");
		}
		return 0;
	}
	if (pcmbuf_param == 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2,
			  "_SD_Echo_SetNearJitterBufParam", "pcmbuf_param");
		return 0;
	}
	if ((sdecho_global_zone_mask & 8) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## ++ %s (%p)\n", "_SD_Echo_SetNearJitterBufParam",
			  hEcho);
	}
	print_set_module(
		SD_Graph_Get_Module_Handle(*(void **)((char *)hEcho + 0x74)),
		"near_JitterBuf", load_module, -1);
	if ((sdecho_global_zone_mask & 0x10) != 0)
		print_echo_jitterbuf_params(pcmbuf_param);

	((void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[6])(*(void **)hEcho);
	flags = *(uint16_t *)((char *)hEcho + 4);
	if ((flags & 0x80a7) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		/* stock omits the locked-mask argument the format string expects */
		printf_cb(STR_API_LOCK_FAIL_V2_2,
			  "_SD_Echo_SetNearJitterBufParam");
		flags = *(uint16_t *)((char *)hEcho + 4);
	}
	*(uint16_t *)((char *)hEcho + 4) = (uint16_t)(flags | 0x20);

	if (echo_SetProcessorParam(*(void **)((char *)hEcho + 0x74),
				   *(void **)((char *)hEcho + 0x28), 17,
				   load_module & 0xff, pcmbuf_param) == 0) {
		ret = 0;
	} else {
		if (*(int32_t *)((char *)pcmbuf_param + 16) != 0)
			*(int32_t *)((char *)hEcho + 0x2c) = 1;
		ret = 1;
	}

	flags = *(uint16_t *)((char *)hEcho + 4);
	*(uint16_t *)((char *)hEcho + 4) = (uint16_t)(flags & 0xffdf);
	((void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[7])(*(void **)hEcho);
	if ((sdecho_global_zone_mask & 8) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## -- %s (%p)\n", "_SD_Echo_SetNearJitterBufParam",
			  hEcho);
	}
	return ret;
}

int _SD_Echo_GetDencParam(void *hEcho, void *denc_param)
{
	void (*printf_cb)(const char *, ...);
	void *module;

	if (hEcho == 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2, "_SD_Echo_GetDencParam", "hEcho");
		return 0;
	}
	if (*((unsigned char *)hEcho + 6) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2, "_SD_Echo_GetDencParam",
			  "pCtrl->pathType == 0");
		return 0;
	}
	if (denc_param == 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2, "_SD_Echo_GetDencParam",
			  "denc_param");
		return 0;
	}
	module = *(void **)((char *)hEcho + 0x5c);
	if (module == 0)
		return 0;
	return echo_GetProcessorParam(module, denc_param, 0x78);
}

/*
 * hEcho+0x80 is the d-enc load state: 0 unavailable, 1 present but unloaded,
 * 2 loaded. FillAdcStream rejects state 1. denc_param is 0x78 bytes; +0 is
 * unread here. Debug dump prints interfSpherical[0] once, then the same
 * coordinates again in the loop. Stock lock-fail printf omits the mask.
 */
int _SD_Echo_SetDencParam(void *hEcho, int load_module, void *denc_param)
{
	void (*printf_cb)(const char *, ...);
	uint16_t flags;
	int ret;
	int count;
	unsigned int i;
	unsigned int n;
	char *geom;
	unsigned char meta[8];
	signed char bits;
	signed char channels;
	int sample_bytes;

	if (hEcho == 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2, "_SD_Echo_SetDencParam",
			  "hEcho");
		return 0;
	}
	if (*((unsigned char *)hEcho + 6) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2, "_SD_Echo_SetDencParam",
			  "pCtrl->pathType == 0");
		return 0;
	}
	if (load_module != 0 && denc_param == 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2, "_SD_Echo_SetDencParam",
			  "!load_module || denc_param");
		return 0;
	}
	if ((sdecho_global_zone_mask & 8) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## ++ %s (%p)\n", "_SD_Echo_SetDencParam", hEcho);
	}
	if (*((unsigned char *)hEcho + 0x80) != 0) {
		print_set_module(
			SD_Graph_Get_Module_Handle(*(void **)((char *)hEcho + 0x5c)),
			"d-enc", load_module, -1);
	}

	((void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[6])(*(void **)hEcho);
	flags = *(uint16_t *)((char *)hEcho + 4);
	if ((flags & 0x80a7) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_LOCK_FAIL_V2_2, "_SD_Echo_SetDencParam");
		flags = *(uint16_t *)((char *)hEcho + 4);
	}
	*(uint16_t *)((char *)hEcho + 4) = (uint16_t)(flags | 0x20);

	if (load_module == 0) {
		if (*((unsigned char *)hEcho + 0x80) != 2) {
			ret = 1;
			goto out;
		}
		(void)SD_Graph_Get_Module_Handle(*(void **)((char *)hEcho + 0x5c));
		if (echo_SetProcessorParam(*(void **)((char *)hEcho + 0x5c),
					   *(void **)((char *)hEcho + 0x28),
					   24, 0, 0) != 0) {
			*((unsigned char *)hEcho + 0x80) = 1;
			ret = 1;
		} else {
			ret = 0;
		}
		goto out;
	}

	if (*((unsigned char *)hEcho + 0x80) == 0) {
		if ((sdecho_global_zone_mask & 1) != 0) {
			printf_cb = (void (*)(const char *, ...))
				((uintptr_t *)g_sdlib_cb_V2_2)[2];
			printf_cb("## you can't load d-enc when haveDenc is not set\n");
		}
		ret = 0;
		goto out;
	}

	if ((sdecho_global_zone_mask & 0x10) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("##\tarrayGeometry =\n");
		count = *(int32_t *)((char *)denc_param + 4);
		if (count != 0) {
			geom = denc_param;
			i = 0;
			do {
				printf_cb = (void (*)(const char *, ...))
					((uintptr_t *)g_sdlib_cb_V2_2)[2];
				printf_cb("##\t  (%d, %d, %d)\n",
					  *(int32_t *)(geom + 8),
					  *(int32_t *)(geom + 12),
					  *(int32_t *)(geom + 16));
				count = *(int32_t *)((char *)denc_param + 4);
				i++;
				n = (unsigned int)count;
				if (n >= 4)
					n = 4;
				geom += 12;
			} while (i < n);
		}
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("##\ttargetSpherical = (%d, %d, %d)\n",
			  *(int32_t *)((char *)denc_param + 0x38),
			  *(int32_t *)((char *)denc_param + 0x3c),
			  *(int32_t *)((char *)denc_param + 0x40));
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("##\tnumInterf       = %d\n",
			  *(int32_t *)((char *)denc_param + 0x44));
		if (*(int32_t *)((char *)denc_param + 0x44) != 0) {
			printf_cb = (void (*)(const char *, ...))
				((uintptr_t *)g_sdlib_cb_V2_2)[2];
			printf_cb("##\tinterfSpherical =\n",
				  *(int32_t *)((char *)denc_param + 0x48),
				  *(int32_t *)((char *)denc_param + 0x4c),
				  *(int32_t *)((char *)denc_param + 0x50));
			if (*(int32_t *)((char *)denc_param + 0x44) != 0) {
				geom = denc_param;
				i = 0;
				do {
					printf_cb = (void (*)(const char *, ...))
						((uintptr_t *)g_sdlib_cb_V2_2)[2];
					printf_cb("##\t  (%d, %d, %d)\n",
						  *(int32_t *)(geom + 0x48),
						  *(int32_t *)(geom + 0x4c),
						  *(int32_t *)(geom + 0x50));
					count = *(int32_t *)((char *)denc_param +
							     0x44);
					i++;
					n = (unsigned int)count;
					if (n >= 4)
						n = 4;
					geom += 12;
				} while (i < n);
			}
		}
	}

	if (echo_SetProcessorParam(*(void **)((char *)hEcho + 0x5c),
				   *(void **)((char *)hEcho + 0x28), 24, 1,
				   denc_param) == 0) {
		ret = 0;
		goto out;
	}

	memcpy(meta,
	       SD_Graph_Get_Port_Meta(*(void **)((char *)hEcho + 0x50)), 8);
	meta[0] = (unsigned char)*(int32_t *)((char *)denc_param + 4);
	SD_Graph_Set_Meta(*(void **)((char *)hEcho + 0x5c), meta, 0);
	bits = *(signed char *)(meta + 1);
	channels = *(signed char *)meta;
	sample_bytes = bits;
	if (sample_bytes < 0)
		sample_bytes += 7;
	sample_bytes >>= 3;
	if (sample_bytes == 3)
		sample_bytes = 4;
	else
		sample_bytes &= 0xff;
	meta[2] = (unsigned char)(channels * sample_bytes);
	memcpy((char *)hEcho + 0xa8, meta, 8);
	*((unsigned char *)hEcho + 0x80) = 2;
	ret = 1;

out:
	flags = *(uint16_t *)((char *)hEcho + 4);
	*(uint16_t *)((char *)hEcho + 4) = (uint16_t)(flags & 0xffdf);
	((void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[7])(*(void **)hEcho);
	if ((sdecho_global_zone_mask & 8) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## -- %s (%p)\n", "_SD_Echo_SetDencParam", hEcho);
	}
	return ret;
}

static union near_graph_stack_u near_graph_stack = { { (const void *)0x11, (const void *)0x1, 0, (const void *)0x1000080, "near_jitterBuf", (const void *)0xb, (const void *)0x1, 0, (const void *)0x1000070, "near_volume", (const void *)0x13, (const void *)0x1, 0, (const void *)0x1000065, "near_hs", (const void *)0x1d, (const void *)0x1, 0, (const void *)0x1000063, "near_aiden", (const void *)0x14, (const void *)0x2, (const void *)do_module_echo_core, (const void *)0x1000060, "echo_core", (const void *)0xffffffff, (const void *)0x1, 0, 0, "synced_near", (const void *)0x1, (const void *)0x1, 0, (const void *)0x1000020, "near_eq", (const void *)0x18, (const void *)0x1, 0, (const void *)0x1000015, "d-enc", (const void *)0xffffffff, (const void *)0x1, 0, 0, "synced_far" } };

/* hidden in the stock object */
__asm__(".hidden echo_dump_internal");
__asm__(".hidden echo_core_dump_internal");
__asm__(".hidden _SD_Echo_Process");
__asm__(".hidden _SD_Echo_GetFarAslcParam");
__asm__(".hidden _SD_Echo_SetFarAslcParam");
__asm__(".hidden _SD_Echo_GetNearAslcParam");
__asm__(".hidden _SD_Echo_SetNearAslcParam");
__asm__(".hidden DEBUG_DUMP_SYNCED_PAIR");
__asm__(".hidden sdecho_global_zone_mask");
