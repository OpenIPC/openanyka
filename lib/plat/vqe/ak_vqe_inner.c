// SPDX-License-Identifier: MIT
/* libplat_vqe/ak_vqe_inner.c: reconstructed from the machine code of Anyka's AK3918AV130
 * libplat_vqe, which is published without its source.
 */
#include <stdint.h>
#include "ak_common_audio.h"
#include "ak_log.h"
#include "ak_mem.h"
#include "ak_thread.h"
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include "ak_common.h"
#include <fcntl.h>
#include "ak_dbg.h"
#include <stdlib.h>

typedef void (*vqe_dump_callback_t)(int, int, int, char *, int *);
typedef int (*nr_get_callback_t)(int, void *);
typedef int (*nr_set_callback_t)(int, int, void *);
typedef int (*get_eq_param_callback_t)(int echo_handle, void *param);
typedef int (*set_eq_param_callback_t)(int echo_handle, int arg2, void *param);
typedef int (*get_nr_param_callback_t)(int echo_handle, void *param);
typedef int (*get_hs_param_callback_t)(int echo_handle, void *param);
typedef int (*hs_set_callback_t)(int, int, void *);
typedef int (*aslc_set_callback_t)(int, int, void *);
typedef int (*get_aslc_param_callback_t)(int echo_handle, void *param);
typedef void (*vqe_notify_callback_t)(int path, uint32_t arg1, uint32_t arg2,
				      void *param);
/* Layout from the sd filter library's sdfilter.h. */
struct sd_param_pcmbuf {
	uint32_t InputSampleRate;
	uint32_t OutputSampleRate;
	uint32_t bufSize;
	uint16_t frameSize;
	uint32_t upperBound;
};

static void DumpFile(int arg0, int arg1, int arg2, char *arg3, int *arg4);
static int SetCallBackFuns(void);
static void EchoPrintCb(const char *fmt, ...);
static void *FilterAlloc(unsigned int size);
static int NrDisable(int amp, int echo_handle, nr_get_callback_t get_param, nr_set_callback_t set_param);
static int EqDisable(int path, int echo_handle, get_eq_param_callback_t get_param, set_eq_param_callback_t set_param);
static int GetNrParam(int path, int echo_handle, void *output, get_nr_param_callback_t get_param);
static int HsDisable(int amp, int echo_handle, get_hs_param_callback_t get_param, hs_set_callback_t set_param);
static int EqEnable(int amp, int echo_handle, void *param, set_eq_param_callback_t set_param);
static int OpenAndReadConfFile(const char *path, char **content);
static int GetAecParam(void *info, void *output);
static void SetDbgNumInfo(int dev, int index, char *title, int num);
static void *AIDenoiseThread(void *arg);
static void *LoopbackThread(void *arg);
static int CheckAecAudioAttr(const void *ai_info, const void *ao_info);
static int CheckEqParam(const struct ak_audio_eq_attr *attr);
static int GetEqParam(int path, int echo_handle, void *output, get_eq_param_callback_t get_param);
static int CheckAecParam(const void *param);
static int GetAiVqeUserHandle(int user_id);
static int CheckNrParam(const void *param);
static int CheckAgcParam(const void *param);
static int CheckAslcParam(const uint32_t *param);
static int CheckHsParam(const uint32_t *param);
static int GetAoVqeUserHandle(int user_id);
static int NrEnable(int amp, int echo_handle, uint16_t param, nr_set_callback_t set_param);
static int AslcEnable(int amp, int echo_handle, unsigned int target, int gain, aslc_set_callback_t set_param);
static int HsEnable(int amp, int echo_handle, hs_set_callback_t set_param);
static int GetAslcParam(int path, int echo_handle, int *limit, int *aslc_db, get_aslc_param_callback_t get_param);
static void GetHsParam(int path, int echo_handle, void *output, get_hs_param_callback_t get_param);
static void VqeNotify(int event, void *param, void *cb_notify_param, unsigned char path_id);
static int AIDenoiseStart(void *info);
static int GetKeyValueAndSetMask_000126b0(void *factory, void *entries, int count);
static void *AiGetConfKey(const char *file_name, const char *section, int *aec_enable, int *echo_mode, void *entries, int entry_count, int *denoise_enable);
static void *AoGetConfKey(const char *file_name, const char *section, void *entries, int entry_count);
static int AgcDisable(int echo_handle);
static int AgcEnable(int echo_handle, const void *param);
static int GetAgcParam(int echo_handle, void *output);
static void SetDbgStrInfo(int dev, int index, char *title);
static void UpdateDebugAecInfo(uint32_t ai_user_id, uint32_t ao_user_id);
static int AecStop(int ai_user_id, int ao_user_id);
static int DisableAec(uint32_t ai_user_id, void *ctx);
static void UpdateDebugFarHsInfo(uint32_t user_id, int echo_handle);
static void UpdateDebugFarNrInfo(uint32_t user_id, int echo_handle);
static void UpdateDebugFarEqInfo(uint32_t user_id, int echo_handle);
static void UpdateDebugFarAslcInfo(uint32_t user_id, int echo_handle);
static void UpdateDebugFarInfo(uint32_t ao_user_id, void *info);
static void UpdateDebugNearNrInfo(uint32_t user_id, void *info);
static void UpdateDebugAgcInfo(uint32_t user_id, void *info);
static void UpdateDebugNearEqInfo(uint32_t user_id, void *info);
static void UpdateDebugNearAslcInfo(uint32_t user_id, void *info);
static void UpdateDebugNearInfo(uint32_t ai_user_id, void *info);
static int AecStart(int ai_user_id, int ao_user_id);
static int EnableAec(uint32_t ai_user_id, void *ctx, void *aec_attr);
int VqeSetLibPrintLevel(int level);
const char *VqeGetVersion(void);
char *VqeGetFilterVersion(void);
int SetAiAllConfExceptAec(int echo_handle, void *conf);
int SetAoAllConf(int echo_handle, void *conf);
int GetKeyValueAndSetMask(void *factory, void *entries, int count);
int VqeAiClose(int handle);
int VqeAoClose(unsigned int handle);
int VqeSetAiAec(unsigned int user_id, void *aec_attr);
int VqeSetAiNr(uint32_t user_id, struct ak_audio_nr_attr *nr_attr);
int VqeGetAiNr(uint32_t user_id, void *output);
int VqeSetAiAgc(uint32_t user_id, struct ak_audio_agc_attr *agc_attr);
int VqeGetAiAgc(uint32_t user_id, struct ak_audio_agc_attr *agc_attr);
int VqeGetAiAec(uint32_t user_id, void *output);
int VqeSetAiAslc(int vqe_id, struct ak_audio_aslc_attr *aslc_attr, int (*dgain_adjust)(int dev_id, int direction));
int VqeGetAiAslc(int vqe_id, struct ak_audio_aslc_attr *aslc_attr);
int VqeSetAiEq(uint32_t user_id, struct ak_audio_eq_attr *attr);
int VqeGetAiEq(uint32_t user_id, void *output);
int VqeSetAiHs(uint32_t user_id, struct ak_audio_hs_attr *hs_attr);
int VqeGetAiHs(uint32_t user_id, struct ak_audio_hs_attr *hs_attr);
int VqeSetAoNr(uint32_t user_id, struct ak_audio_nr_attr *attr);
int VqeGetAoNr(uint32_t user_id, void *output);
int VqeSetAoEq(uint32_t user_id, struct ak_audio_eq_attr *attr);
int VqeGetAoEq(uint32_t user_id, void *output);
int VqeSetAoAslc(uint32_t user_id, int *param);
int VqeGetAoAslc(unsigned int user_id, int *aslc_attr);
int VqeSendAdc(unsigned int user_id, void *data, int data_len, uint64_t timestamp);
int VqeGetAdc(uint32_t user_id, uint8_t *data_out, int out_buf_len, int *out_len, uint64_t *ts);
int VqeSendFarPcm(unsigned int handle, unsigned char *data, int len, int *sent);
int VqeGetDac(unsigned int handle, void *data, int data_len, int *out_len);
int VqeEnableDump(int direction, uint32_t user_id, int enable);
int VqeAiOpen(int dev_id, int chn_id, struct ak_audio_data_attr *attr, unsigned int actual_rate, char *conf_file, int *filter_mode, int *user_id, int mic_num, int src_cnt, int *dma_attr, int sync_comp);
int VqeAoOpen(int dev_id, int chn_id, struct ak_audio_data_attr *attr, unsigned int actual_rate, char *conf_file, int *filter_mode, int *user_id, int *dma_attr, int sync_comp);
int VqeSetAiJitterbufUpperBound(uint32_t user_id, int upper_bound_ms);
int VqeCleanAiBuf(uint32_t user_id);
int VqeCleanAoBuf(uint32_t user_id);
int VqeGetBufStatus(unsigned int handle, int *remain, int *total);
int VqeSetAoHs(uint32_t user_id, struct ak_audio_hs_attr *hs_attr);
int VqeGetAoHs(uint32_t user_id, struct ak_audio_hs_attr *hs_attr);
int VqeCheckAttrParams(int attr_type, const void *attr);
int VqeAoLoadConf(unsigned int user_id, const char *file_name, const char *section, void *entries, int entry_count);
int VqeAiLoadConf(unsigned int user_id, const char *file_name, const char *section, void *entries, int entry_count);
int VqeParseStr(char *file, char *section, void *entries, int count);
int VqeAoLoadCmdLine(unsigned int user_id, const char *str, int str_size, void *entries, int entry_count);
int VqeAiLoadCmdLine(unsigned int user_id, const char *str, int str_size, void *entries, int entry_count);
int VqeAoFlush(unsigned int handle, int *flush);
int VqeLoopbackOpen(unsigned int dev_id);
int VqeLoopbackClose(void);
int VqeSetDumpCallback(vqe_dump_callback_t callback);
int VqeGetAiUserId(int dev_id, int chn_id, int *user_id);
int VqeGetAoUserId(int dev_id, int chn_id, int *user_id);
int VqeReadConf(int direction, uint32_t user_id, char *conf_buf, int conf_buf_len, int *conf_len);
int VqeSetAiAllConfig(unsigned int user_id, void *conf);
int VqeSetAoAllConfig(uint32_t user_id, void *conf);
const char *ak_vqe_get_version(void);
int VqeRegisterRpmsg(int user, int *callbacks);

extern void DumpFileDataToMem(int id, int len, const void *data, char *info,
			      int *enable);
static unsigned char u8FlagCbInit_9745;
static int s32Count_9838;
static void *pstAiVqeInfoList[8];
static void *pstAoVqeInfoList[2];
static int print_count_10523;
static int s32AecAiEnable;
static int s32AecAoEnable;
static vqe_dump_callback_t cbDump;
extern ak_rwlock_t tVqeMux;
extern uintptr_t *_SD_GetPlatformDependentList(void);
static void *FilterAlloc(unsigned int size);
static void EchoPrintCb(const char *fmt, ...);
extern void *ak_cb_mutex_init(int lock_on_init);
extern int ak_cb_mutex_destroy(ak_mutex_t *mutex);
extern unsigned int ak_cb_mutex_lock(ak_mutex_t *mutex);
extern unsigned int ak_cb_mutex_unlock(ak_mutex_t *mutex);
extern int VqeAmpGetParam(int amp, int command, void *param,
			  unsigned int *size);
extern int VqeAmpWriteData(int amp, int command, void *data, int size);
extern int VqeAmpGetParam(int amp, int command, void *param, unsigned int *size);
extern int _SD_Echo_GetAecParam(int echo_handle, void *param);
extern int _SD_Echo_GetResult(void *echo, uint8_t *buf, int len, uint64_t *ts,
			      int atomic);
static int loopback_fd;
extern int osal_loopback_read(int fd, void *data, int data_len, int *read_len);
extern int osal_loopback_get_timer(int fd, uint64_t *dev_ts);
extern int VqeAmpLoopbackSendData(void *data, int len, uint64_t timestamp);
extern int _SD_Echo_FillDacLoopback(void *echo, void *data, int data_len,
				    uint64_t timestamp, int atomic);
static int CheckEqParam(const struct ak_audio_eq_attr *attr);
static void *AIDenoiseThread(void *arg);
extern char *SD_ParamFactory_GetValue(void *factory, const char *name);
extern int SD_ParamFactory_MaskParam(void *factory, const char *name);
static int OpenAndReadConfFile(const char *path, char **content);
static int GetKeyValueAndSetMask_000126b0(void *factory, void *entries,
					  int count);
extern void *SD_ParamFactory_Create_ByCfgFile(void *, int, const char *);
extern void SD_ParamFactory_Destroy(void *);
extern int _SD_Echo_GetAgcParam(int echo_handle, void *param);
extern int _SD_Echo_SetAgcParam(int echo_handle, int arg2, void *param);
static int GetAecParam(void *info, void *output);
static int GetAslcParam(int path, int echo_handle, int *limit, int *aslc_db,
			get_aslc_param_callback_t get_param);
static void SetDbgStrInfo(int dev, int index, char *title);
static void SetDbgNumInfo(int dev, int index, char *title, int num);
extern int _SD_Echo_GetFarVolumeParam(int echo_handle, void *param);
extern int osal_loopback_pause(int fd);
extern int VqeAmpLoopbackDeinit(void);
extern int _SD_Echo_SetAecParam(int echo_handle, int arg2, void *param);
static void UpdateDebugAecInfo(uint32_t ai_user_id, uint32_t ao_user_id);
static int AecStop(int ai_user_id, int ao_user_id);
static void GetHsParam(int path, int echo_handle, void *output,
		       get_hs_param_callback_t get_param);
extern int _SD_Echo_GetFarHowlingSuppressParam(int echo_handle, void *param);
static int GetNrParam(int path, int echo_handle, void *output,
		      get_nr_param_callback_t get_param);
extern int _SD_Echo_GetFarNrParam(int echo_handle, void *param);
static int GetEqParam(int path, int echo_handle, void *output,
		      get_eq_param_callback_t get_param);
extern int _SD_Echo_GetFarEqParam(int echo_handle, void *param);
static void UpdateDebugFarAslcInfo(uint32_t user_id, int echo_handle);
static void UpdateDebugFarEqInfo(uint32_t user_id, int echo_handle);
static void UpdateDebugFarNrInfo(uint32_t user_id, int echo_handle);
static void UpdateDebugFarHsInfo(uint32_t user_id, int echo_handle);
extern int _SD_Echo_GetNrParam(int echo_handle, void *param);
static int GetAgcParam(int echo_handle, void *output);
extern int _SD_Echo_GetNearEqParam(int echo_handle, void *param);
extern int _SD_Echo_GetNearVolumeParam(int echo_handle, void *param);
static void UpdateDebugNearAslcInfo(uint32_t user_id, void *info);
static void UpdateDebugNearEqInfo(uint32_t user_id, void *info);
static void UpdateDebugAgcInfo(uint32_t user_id, void *info);
static void UpdateDebugNearNrInfo(uint32_t user_id, void *info);
extern int osal_loopback_set_param(int fd, void *dev_pars);
extern int VqeAmpLoopbackInit(void);
static void *LoopbackThread(void *arg);
static int CheckAecAudioAttr(const void *ai_info, const void *ao_info);
static int AecStart(int ai_user_id, int ao_user_id);
static int SetCallBackFuns(void);
extern void _SD_Echo_SetDebugZones(int level);
static const char VqeVersion[];
extern char *_SD_GetAudioFilterVersionInfo(void);
static int NrEnable(int amp, int echo_handle, uint16_t param,
		    nr_set_callback_t set_param);
static int NrDisable(int amp, int echo_handle, nr_get_callback_t get_param,
		     nr_set_callback_t set_param);
static int AgcEnable(int echo_handle, const void *param);
static int AgcDisable(int echo_handle);
static int EqEnable(int amp, int echo_handle, void *param,
		    set_eq_param_callback_t set_param);
static int EqDisable(int path, int echo_handle,
		     get_eq_param_callback_t get_param,
		     set_eq_param_callback_t set_param);
static int AslcEnable(int amp, int echo_handle, unsigned int target, int gain,
		      aslc_set_callback_t set_param);
extern int _SD_Echo_SetNrParam(int echo_handle, int arg2, void *param);
extern int _SD_Echo_SetNearEqParam(int echo_handle, int arg2, void *param);
extern int _SD_Echo_SetNearVolumeParam(int echo_handle, int arg2, void *param);
static int HsEnable(int amp, int echo_handle, hs_set_callback_t set_param);
extern int _SD_Echo_SetFarNrParam(int echo_handle, int arg2, void *param);
extern int _SD_Echo_SetFarEqParam(int echo_handle, int arg2, void *param);
extern int _SD_Echo_SetFarVolumeParam(int echo_handle, int arg2, void *param);
extern int _SD_Echo_SetFarHowlingSuppressParam(int echo_handle, int arg2,
					       void *param);
extern int VqeAmpAiDeinit(void);
extern int _SD_Echo_Close(int echo_handle);
static int CheckAecParam(const void *param);
static int EnableAec(uint32_t ai_user_id, void *ctx, void *aec_attr);
static int DisableAec(uint32_t ai_user_id, void *ctx);
static int CheckNrParam(const void *param);
static int CheckAgcParam(const void *param);
static int CheckAslcParam(const uint32_t *param);
static int EqEnable(int path, int echo_handle, void *attr,
		    set_eq_param_callback_t set_param);
static int CheckHsParam(const uint32_t *param);
static int HsDisable(int amp, int echo_handle, get_hs_param_callback_t get_param,
		     hs_set_callback_t set_param);
extern int _SD_Echo_GetNearHowlingSuppressParam(int echo_handle, void *param);
extern int _SD_Echo_SetNearHowlingSuppressParam(int echo_handle, int arg2,
						void *param);
extern int VqeAmpAiSendData(void *data, int data_len, uint64_t timestamp);
extern int _SD_Echo_FillAdcStream(void *echo, void *data, int data_len,
				  uint64_t timestamp, int atomic);
extern int VqeAmpAiGetData(void *buf, int *out_len, uint64_t *ts, int len);
extern int VqeAmpAoSendData(unsigned char *data, int len,
			    unsigned long long ts);
extern int _SD_Echo_FillFarStream(void *echo, unsigned char *data, int len,
				  unsigned long long ts, int atomic);
extern int VqeAmpAoGetData(void *data, int *out_len, uint64_t *timestamp,
			   int data_len);
extern int _SD_Echo_GetDacStream(void *echo, void *buffer, int length,
				 void *timestamp, int atomic);
static int GetAiVqeUserHandle(int user_id);
static int GetAoVqeUserHandle(int user_id);
static void VqeNotify(int event, void *param, void *cb_notify_param,
		      unsigned char path_id);
static void DumpFile(int arg0, int arg1, int arg2, char *arg3, int *arg4);
static void *AiGetConfKey(const char *file_name, const char *section,
			  int *aec_enable, int *echo_mode, void *entries,
			  int entry_count, int *denoise_enable);
static int AIDenoiseStart(void *info);
static void UpdateDebugNearInfo(uint32_t ai_user_id, void *info);
extern int VqeEnableDump(int direction, uint32_t user_id, int enable);
extern int VqeAmpAiInit(void *user);
extern const void *_SD_AEC_login(void *log_input);
extern const void *_SD_ASLC_login(void *log_input);
extern const void *_SD_EQ_login(void *log_input);
extern const void *_SD_HowlingSuppression2_login(void *log_input);
extern const void *_SD_NR_login(void *log_input);
extern const void *_SD_PcmBuf_login(void *log_input);
extern int _SD_Echo_Open(void *echo_in);
extern int _SD_Echo_SetNearPathParam(int echo_handle, void *factory);
static void *AoGetConfKey(const char *file_name, const char *section,
			  void *entries, int entry_count);
static void UpdateDebugFarInfo(uint32_t ao_user_id, void *info);
extern int VqeAmpAoInit(void *user);
extern int VqeAmpAoDeinit(void);
extern int _SD_Echo_SetFarPathParam(int echo_handle, void *factory);
extern int _SD_Echo_SetNearJitterBufParam(void *echo, int load_module,
					  struct sd_param_pcmbuf *param);
extern void _SD_Echo_Reset(void *buffer);
static void *AiGetConfKey(const char *file_name, const char *section,
			  int *aec_enable, int *arg4, void *entries,
			  int entry_count, int *denoise_enable);
extern void *SD_ParamFactory_Create_ByCmdLine(const char *, int);
extern int _SD_Echo_Flush(void *echo, int user);
extern int osal_loopback_open(unsigned int dev_id, int *fd);
extern int osal_loopback_close(int fd);
extern char *_SD_Echo_GetNearPathParamString(void *echo);
extern char *_SD_Echo_GetFarPathParamString(void *echo);
extern int SetAiAllConfExceptAec(int echo_handle, void *conf);
extern int SetAoAllConf(int echo_handle, void *conf);
extern int VqeAmpRpmsgRegister(int user, int *callbacks);

/*
 * SDK ak_vqe_inner.o .data. The section attribute keeps cbDump, which holds a
 * pointer, out of .data.rel and in front of loopback_fd.
 */
static __attribute__((section(".data"))) vqe_dump_callback_t cbDump =
	(vqe_dump_callback_t)DumpFileDataToMem;
static int loopback_fd = -1;
static unsigned char u8FlagCbInit_9745;
static int s32Count_9838;
static void *pstAiVqeInfoList[8];
static void *pstAoVqeInfoList[2];
static int print_count_10523;
static int s32AecAiEnable;
static int s32AecAoEnable;
/* SDK ak_vqe_inner.o .rodata+0x3fc */
static const char VqeVersion[] = "libplat_vqe V1.1.03";

/* Forwards the dump request to the registered callback, if any. */
static void DumpFile(int arg0, int arg1, int arg2, char *arg3, int *arg4)
{
	if (cbDump != 0)
		cbDump(arg0, arg1, arg2, arg3, arg4);
}

/* Installs the platform callbacks of the sd filter library, once. */
static int SetCallBackFuns(void)
{
	uintptr_t *cb;
	int result = 0;

	ak_thread_rwlock_wrlock(&tVqeMux);
	if (u8FlagCbInit_9745) {
		ak_print(25, 5, "[%s:%d] Info: sd_cb already init\n",
			 "SetCallBackFuns", 0x156);
	} else {
		cb = _SD_GetPlatformDependentList();
		if (cb == 0) {
			ak_print(25, 1, "[%s:%d] ERROR: sd_cb is null\n",
				 "SetCallBackFuns", 0x152);
			result = -1;
		} else {
			cb[0] = (uintptr_t)FilterAlloc;
			cb[2] = (uintptr_t)EchoPrintCb;
			cb[1] = (uintptr_t)ak_mem_free;
			cb[4] = (uintptr_t)ak_cb_mutex_init;
			cb[5] = (uintptr_t)ak_cb_mutex_destroy;
			cb[6] = (uintptr_t)ak_cb_mutex_lock;
			cb[7] = (uintptr_t)ak_cb_mutex_unlock;
			u8FlagCbInit_9745 = 1;
		}
	}
	ak_thread_rwlock_unlock(&tVqeMux);
	return result;
}

static void EchoPrintCb(const char *fmt, ...)
{
	char buf[1024];
	va_list ap;

	memset(buf, 0, sizeof(buf));
	va_start(ap, fmt);
	vsnprintf(buf, sizeof(buf), fmt, ap);
	va_end(ap);
	ak_print(33, 4, "%s", buf);
}

static void *FilterAlloc(unsigned int size)
{
	return ak_mem_alloc_(33, size, "FilterAlloc", (long)ak_get_os_timestamp());
}

static int NrDisable(int amp, int echo_handle, nr_get_callback_t get_param,
	      nr_set_callback_t set_param)
{
	struct {
		uint32_t enable;
		uint16_t param;
		uint16_t padding;
	} data = { 0, 0, 0 };
	unsigned int size = sizeof(data);
	int result;

	result = VqeAmpGetParam(amp, 0x6d, &data, &size);
	if (result == 0x19000010) {
		if (echo_handle == 0) {
			ak_print(25, 1, "[%s:%d] ERROR: echo_handle is NULL!\n ",
				 "NrDisable", 0x56f);
			return 0x101;
		}
		if (get_param(echo_handle, &data) != 1)
			ak_print(25, 5, "[%s:%d] nr not open \n ",
				 "NrDisable", 0x573);
	} else if (result != 0) {
		ak_print(25, 3, "[%s:%d] ERRROR: Amp set nr attr failed!\n ",
			 "NrDisable", 0x576);
		return 0x1900000f;
	}
	if (data.enable == 0)
		return 0;

	data.enable = 0;
	result = VqeAmpWriteData(amp, 0x6c, &data, sizeof(data));
	if (result == 0x19000010) {
		if (echo_handle == 0) {
			ak_print(25, 1, "[%s:%d] ERROR: echo_handle is NULL!\n ",
				 "NrDisable", 0x583);
			return 0x101;
		}
		if (set_param(echo_handle, 1, &data) != 1) {
			ak_print(25, 1, "[%s:%d] _SD_Echo_SetNrParam failed\n ",
				 "NrDisable", 0x587);
			return 0x19000001;
		}
	} else if (result != 0) {
		ak_print(25, 3, "[%s:%d] ERRROR: Amp set nr attr failed!\n ",
			 "NrDisable", 0x58b);
		return 0x1900000f;
	}
	return 0;
}

static int EqDisable(int path, int echo_handle, get_eq_param_callback_t get_param,
	      set_eq_param_callback_t set_param)
{
	/* 0x84-byte EQ parameter block; data[2] (offset 8) is cleared to disable. */
	uint32_t data[33];
	unsigned int size;
	int result;

	memset(data, 0, sizeof(data));
	size = sizeof(data);
	result = VqeAmpGetParam(path, 0x71, data, &size);
	if (result == 0x19000010) {
		if (echo_handle == 0) {
			ak_print(25, 1, "[%s:%d] ERROR: echo_handle is NULL!\n ",
				 "EqDisable", 0x519);
			return 0x101;
		}
		if (get_param(echo_handle, data) != 1) {
			ak_print(25, 5, "[%s:%d] eq not open\n ",
				 "EqDisable", 0x51d);
			return 0;
		}
	} else if (result != 0) {
		ak_print(25, 5, "[%s:%d] ERRROR: Amp get eq attr failed!\n ",
			 "EqDisable", 0x521);
		return 0;
	}

	data[2] = 0;
	result = VqeAmpWriteData(path, 0x70, data, sizeof(data));
	if (result == 0x19000010) {
		if (echo_handle == 0) {
			ak_print(25, 1, "[%s:%d] ERROR: echo_handle is NULL!\n ",
				 "EqDisable", 0x52b);
			return 0x101;
		}
		if (set_param(echo_handle, 0, data) != 1) {
			/* The message says "Near" for both directions. */
			ak_print(25, 1,
				 "[%s:%d] _SD_Echo_SetNearEqParam failed\n ",
				 "EqDisable", 0x52f);
			return 0x19000001;
		}
	} else if (result != 0) {
		ak_print(25, 3, "[%s:%d] ERRROR: Amp set eq attr failed!\n ",
			 "EqDisable", 0x533);
		return 0x1900000f;
	}
	return 0;
}

static int GetNrParam(int path, int echo_handle, void *output,
	       get_nr_param_callback_t get_param)
{
	struct ak_audio_nr_attr *attr = output;
	/* data[0] is the enable flag, data[1] the suppression in dB. */
	uint32_t data[2] = { 0 };
	unsigned int size = sizeof(data);
	int result;

	result = VqeAmpGetParam(path, 0x6d, data, &size);
	if (result == 0x19000010) {
		result = get_param(echo_handle, data);
		if (result == 1) {
			attr->enable = data[0];
			attr->noise_suppress_db = (short)data[1];
		} else {
			result = ak_print(25, 3, "[%s:%d] NOTICE: %s nr not open\n",
					  "GetNrParam", 0x417,
					  path == 0 ? "adc" : "dac");
			if (attr->noise_suppress_db == 0)
				attr->noise_suppress_db = -40;
		}
	} else if (result != 0) {
		result = ak_print(25, 3,
				  "[%s:%d] ERRROR: vqe_path %d Amp get nr attr failed!\n",
				  "GetNrParam", 0x420, path);
	}
	/*
	 * Vendor bug: when VqeAmpGetParam() succeeds (returns 0), the data it
	 * read is never copied to the output.
	 */
	attr->crc = sizeof(*attr);
	/* Stock leaves whatever is in r0; no caller uses it. */
	return result;
}

static int HsDisable(int amp, int echo_handle, get_hs_param_callback_t get_param,
	      hs_set_callback_t set_param)
{
	uint32_t data[5] = { 0 };
	unsigned int size = sizeof(data);
	int result;

	result = VqeAmpGetParam(amp, 0x73, data, &size);
	if (result == 0x19000010) {
		if (echo_handle == 0) {
			ak_print(25, 1, "[%s:%d] ERROR: echo_handle is NULL!\n ",
				 "HsDisable", 0x642);
			return 0x101;
		}
		if (get_param(echo_handle, data) != 1)
			ak_print(25, 5, "[%s:%d] howlingSuppress not open \n ",
				 "HsDisable", 0x646);
		data[0] = 0;
		data[1] = 2;
		result = VqeAmpWriteData(amp, 0x72, data, sizeof(data));
		if (result == 0x19000010)
			goto set;
	} else if (result != 0) {
		ak_print(25, 3, "[%s:%d] ERRROR: Amp set hs attr failed!\n ",
			 "HsDisable", 0x649);
		return 0x1900000f;
	} else {
		data[0] = 0;
		data[1] = 2;
		result = VqeAmpWriteData(amp, 0x72, data, sizeof(data));
		if (result == 0x19000010) {
			if (echo_handle == 0) {
				ak_print(25, 1,
					 "[%s:%d] ERROR: echo_handle is NULL!\n ",
					 "HsDisable", 0x653);
				return 0x101;
			}
			goto set;
		}
	}

	if (result != 0) {
		/* Vendor bug: the message says "aslc" instead of "hs". */
		ak_print(25, 3, "[%s:%d] ERRROR: Amp set aslc attr failed!\n ",
			 "HsDisable", 0x65b);
		return 0x1900000f;
	}
	return 0;

set:
	if (set_param(echo_handle, 1, data) != 1) {
		ak_print(25, 1,
			 "[%s:%d] _SD_Echo_SetFarHowlingSuppressParam failed\n ",
			 "HsDisable", 0x657);
		return -1;
	}
	return 0;
}

static int EqEnable(int amp, int echo_handle, void *param,
	     set_eq_param_callback_t set_param)
{
	const struct ak_audio_eq_attr *attr = param;
	/* 0x84 byte EQ parameter block of the echo library. */
	struct {
		uint32_t field_0;
		int16_t pre_gain;
		uint16_t field_6;
		uint32_t bands;
		uint32_t bandfreqs[10];
		uint16_t bandgains[10];
		uint16_t bandQ[10];
		uint8_t band_types[10];
		uint8_t band_disable[10];
		uint8_t field_70[12];
		uint8_t field_7c;
		uint8_t field_7d;
		uint16_t field_7e;
		uint8_t field_80;
		uint8_t field_81;
		uint16_t field_82;
	} data;
	int result;
	int i;

	memset(&data, 0, sizeof(data));
	data.bands = attr->bands;
	data.pre_gain = attr->pre_gain;
	data.field_7e = 28000;
	data.field_7c = 0;
	data.field_0 = 7;
	for (i = 0; i < 10; i++) {
		data.bandfreqs[i] = attr->bandfreqs[i];
		data.bandgains[i] = attr->bandgains[i];
		data.bandQ[i] = attr->bandQ[i];
		/* The block holds "disabled" flags, the attribute "enabled". */
		data.band_disable[i] = !attr->band_enable[i];
		data.band_types[i] = attr->band_types[i];
	}
	data.field_82 = 0;
	data.field_80 = 4;

	result = VqeAmpWriteData(amp, 0x70, &data, sizeof(data));
	if (result == 0x19000010) {
		if (echo_handle == 0) {
			ak_print(25, 1, "[%s:%d] ERROR: echo_handle is NULL!\n ",
				 "EqEnable", 0x4f8);
			return 0x101;
		}
		if (set_param(echo_handle, 1, &data) != 1) {
			/* The message says "Near" for both directions. */
			ak_print(25, 1,
				 "[%s:%d] _SD_Echo_SetNearEqParam failed\n ",
				 "EqEnable", 0x4fc);
			return 0x19000001;
		}
	} else if (result != 0) {
		ak_print(25, 3, "[%s:%d] ERRROR: Amp set eq attr failed!\n ",
			 "EqEnable", 0x500);
		return 0x1900000f;
	}
	return 0;
}

/*
 * Reads a whole configuration file into an ak_mem buffer (not NUL
 * terminated).  Returns the number of bytes read, -1 on failure or 0x100
 * for a NULL path.
 */
static int OpenAndReadConfFile(const char *path, char **content)
{
	FILE *file;
	char *buffer;
	int file_len;
	int read_len;

	if (path == NULL) {
		ak_print(25, 1, "[%s:%d] pstConfFile is NULL!\n",
			 __func__, 0x918);
		return 0x100;
	}
	file = fopen(path, "rt");
	if (file == NULL) {
		ak_print(25, 1, "[%s:%d] ERROR: fopen %s failed\n",
			 __func__, 0x938, path);
		return -1;
	}
	if (fcntl(fileno(file), F_SETFD, FD_CLOEXEC) < 0) {
		ak_print(25, 1, "[%s:%d] file: %s fcntl failed\n",
			 __func__, 0x91e, path);
		fclose(file);
		return -1;
	}
	fseek(file, 0, SEEK_END);
	file_len = ftell(file);
	fseek(file, 0, SEEK_SET);
	if (file_len <= 0) {
		ak_print(25, 1, "[%s:%d] pstConfFile is NULL!\n",
			 __func__, 0x927);
		fclose(file);
		return -1;
	}
	buffer = ak_mem_alloc_(25, file_len, __FUNCTION__,
			       (long)ak_get_os_timestamp());
	if (buffer == NULL) {
		ak_print(25, 1, "[%s:%d] Maloc failed\n", __func__, 0x933);
		fclose(file);
		return -1;
	}
	read_len = fread(buffer, 1, file_len, file);
	if (file_len != read_len)
		ak_print(25, 2, "[%s:%d] FileLen: %d, ReadLen: %d\n",
			 __func__, 0x930, file_len, read_len);
	fclose(file);
	*content = buffer;
	return read_len;
}

/* info is the VQE info structure, not the echo handle. */
static int GetAecParam(void *info, void *output)
{
	const uint8_t *vqe = info;
	uint8_t *attr = output;
	uint32_t data[5] = { 0 };
	unsigned int size = sizeof(data);
	int echo_handle = *(const int *)(vqe + 8);
	uint32_t field_60;
	uint32_t field_64;
	int result;

	result = VqeAmpGetParam(0, 0x7a, data, &size);
	if (result == 0x19000010) {
		if (_SD_Echo_GetAecParam(echo_handle, data) != 1) {
			ak_print(25, 5, "[%s:%d] aec not open\n ",
				 "GetAecParam", 0x458);
			return 0x19000001;
		}
	} else if (result != 0) {
		ak_print(25, 3, "[%s:%d] ERRROR: Amp get aec attr failed!\n ",
			 "GetAecParam", 0x45c);
	}

	field_60 = *(const uint32_t *)(vqe + 0x60);
	field_64 = *(const uint32_t *)(vqe + 0x64);
	*(uint32_t *)(attr + 8) = data[0];
	*(uint16_t *)(attr + 2) = (uint16_t)data[2];
	*(uint16_t *)attr = (uint16_t)(data[1] >> 16);
	*(uint16_t *)(attr + 4) = (uint16_t)data[1];
	*(uint32_t *)(attr + 12) = data[4];
	*(uint32_t *)(attr + 24) = field_60;
	*(uint32_t *)(attr + 28) = field_64;
	return 0;
}

static void SetDbgNumInfo(int dev, int index, char *title, int num)
{
	char buf[32];

	memset(buf, 0, sizeof(buf));
	snprintf(buf, sizeof(buf), dev == 0 ? "NearVqe%d_%s" : "FarVqe%d_%s",
		 index, title);
	ak_set_debug_num_info(25, 1, buf, num);
}

/*
 * Offsets into info:
 *   0x08 echo handle
 *   0x74 thread run flag
 *   0x78 semaphore
 *   0x8c get-task callback
 *   0x90 run-task callback
 *   0x94 context passed to both callbacks
 */
static void *AIDenoiseThread(void *arg)
{
	uint8_t *info = arg;

	ak_print(25, 4, "[%s:%d] thread id: %ld\n",
		 "AIDenoiseThread", 0xb84, ak_thread_get_tid());
	ak_thread_set_name("mpp_AIDenoise");

	while (*(int *)(info + 0x74) != 0) {
		ak_thread_sem_wait((ak_sem_t *)(info + 0x78));
		if (*(int *)(info + 0x74) == 0)
			break;

		if (*(void **)(info + 0x8c) != 0 &&
		    *(void **)(info + 0x90) != 0 &&
		    *(void **)(info + 0x94) != 0) {
			void *task;

			while ((task = (*(void *(**)(void *, int))(info + 0x8c))(
					*(void **)(info + 0x94), 0)) != 0)
				(*(void (**)(void *, void *))(info + 0x90))(
					*(void **)(info + 0x94), task);

			_SD_Echo_GetResult(*(void **)(info + 8), 0, 0, 0, 0);
		}
	}

	ak_print(25, 4, "[%s:%d] ### thread id: %ld exit ###\n\n",
		 "AIDenoiseThread", 0xb9e, ak_thread_get_tid());
	ak_thread_exit();
	return 0;
}

/*
 * Reads the DAC loopback and feeds it to the echo canceller.
 *
 * Offsets into info (the AI VQE info):
 *   0x00 printed as "ai_open"
 *   0x08 echo handle
 *   0x0c printed as "aec_enable"
 *   0x10 thread run flag
 *   0x18 loopback buffer
 *   0x1c loopback buffer size
 *   0x4c compared with sample rates to pick the buffer size
 *   0x60 printed as "ao_open"
 *
 * The part that logs as "FillDacLoopbackData" is a separate vendor function
 * that the compiler inlined here.
 */
static void *LoopbackThread(void *arg)
{
	uint8_t *info = arg;
	unsigned int buf_size;
	int sample_rate;

	ak_print(25, 4, "[%s:%d] thread id: %ld\n",
		 "LoopbackThread", 0x33f, ak_thread_get_tid());
	ak_thread_set_name("mpp_loopback");

	sample_rate = *(int *)(info + 0x4c);
	if (sample_rate < 16000)
		buf_size = 512;
	else if (sample_rate < 32000)
		buf_size = 1024;
	else if (sample_rate <= 48000)
		buf_size = 2048;
	else
		buf_size = 4096;

	while (*(int *)(info + 0x10) != 0) {
		uint64_t timestamp;
		void *data;
		int read_len;
		int result;

		if (*(int *)(info + 0xc) == 0) {
			ak_print(25, 2,
				 "[%s:%d] aec_enable=%d, ai_open=%d, ao_open =%d\n",
				 "LoopbackThread", 0x348, *(int *)(info + 0xc),
				 *(int *)info, *(int *)(info + 0x60));
			ak_sleep_ms(10);
			continue;
		}

		if (*(void **)(info + 0x18) == 0) {
			*(void **)(info + 0x18) =
				ak_mem_alloc_(25, buf_size, "LoopbackThread",
					      (long)ak_get_os_timestamp());
			if (*(void **)(info + 0x18) == 0) {
				ak_print(25, 2,
					 "[%s:%d] malloc loopback_buf failed\n",
					 "LoopbackThread", 0x350);
				break;
			}
			*(unsigned int *)(info + 0x1c) = buf_size;
		} else if (*(unsigned int *)(info + 0x1c) < buf_size) {
			ak_mem_free(*(void **)(info + 0x18));
			*(void **)(info + 0x18) =
				ak_mem_alloc_(25, buf_size, "LoopbackThread",
					      (long)ak_get_os_timestamp());
			if (*(void **)(info + 0x18) == 0) {
				ak_print(25, 2,
					 "[%s:%d] relloc loopback_buf failed\n",
					 "LoopbackThread", 0x359);
				break;
			}
			*(unsigned int *)(info + 0x1c) = buf_size;
		}

		/* The return value is ignored; only the length is checked. */
		read_len = 0;
		osal_loopback_read(loopback_fd, *(void **)(info + 0x18),
				   *(int *)(info + 0x1c), &read_len);
		if (read_len == 0) {
			ak_print(25, 5, "[%s:%d] get loopback data failed\n",
				 "LoopbackThread", 0x364);
			ak_sleep_ms(10);
			continue;
		}

		/* The timestamp stays 0 if the ioctl fails. */
		timestamp = 0;
		osal_loopback_get_timer(loopback_fd, &timestamp);

		/* Inlined FillDacLoopbackData(). */
		data = *(void **)(info + 0x18);
		result = VqeAmpLoopbackSendData(data, read_len, timestamp);
		if (result == 0x19000010) {
			/* No amp path: feed the local echo library. */
			int sent = _SD_Echo_FillDacLoopback(
				*(void **)(info + 8), data, read_len,
				timestamp, 1);

			/*
			 * Vendor bug: the counter only advances while it is 0,
			 * so this is logged once and never again, instead of
			 * once every 100 times.
			 */
			if (read_len != sent && s32Count_9838 == 0) {
				ak_print(25, 2,
					 "[%s:%d] _SD_Echo_FillDacLoopback has %d byte data need to send\n",
					 "FillDacLoopbackData", 0x2ef,
					 read_len - sent);
				if (++s32Count_9838 == 100)
					s32Count_9838 = 0;
			}
		} else if (result != 0) {
			ak_print(25, 3,
				 "[%s:%d] ERRROR: VqeAmpLoopbackSendData failed!\n",
				 "FillDacLoopbackData", 0x2f6);
		}
	}

	ak_print(25, 4, "[%s:%d] ### thread id: %ld exit ###\n\n",
		 "LoopbackThread", 0x373, ak_thread_get_tid());
	ak_thread_exit();
	return 0;
}

static int CheckAecAudioAttr(const void *ai_info, const void *ao_info)
{
	const uint8_t *ai = ai_info;
	const uint8_t *ao = ao_info;
	int ai_rate = *(const int *)(ai + 0x4c);
	int ao_rate = *(const int *)(ao + 0x1c);
	int ai_bits;
	int ao_bits;
	int ai_mode;
	int ao_mode;

	if (ai_rate != ao_rate) {
		ak_print(25, 1,
			 "[%s:%d] ERROR: AEC no support diffrent sample rate, ai sample rate:%d, ao sample rate:%d\n",
			 "CheckAecAudioAttr", 0xfd, ai_rate, ao_rate);
		return 0x101;
	}
	if (ai_rate != 8000 && ai_rate != 16000) {
		ak_print(25, 1,
			 "[%s:%d] ERROR: AEC only support sample rate 8K and 16K, no support %d \n",
			 "CheckAecAudioAttr", 0x105, ai_rate);
		return 0x101;
	}
	ai_bits = *(const int *)(ai + 0x50);
	ao_bits = *(const int *)(ao + 0x20);
	if (ai_bits != ao_bits) {
		ak_print(25, 1,
			 "[%s:%d] ERROR: AEC no support diffrent sample bits, ai sample bits:%d, ao sample bits:%d\n",
			 "CheckAecAudioAttr", 0x10c, ai_bits, ao_bits);
		return 0x101;
	}
	if (ai_bits != 16) {
		ak_print(25, 1,
			 "[%s:%d] ERROR: AEC only support 16bits, no support %d bits\n",
			 "CheckAecAudioAttr", 0x113, ai_bits);
		return 0x101;
	}
	ai_mode = *(const int *)(ai + 0x54);
	ao_mode = *(const int *)(ao + 0x24);
	if (ai_mode != ao_mode) {
		ak_print(25, 1,
			 "[%s:%d] ERROR: AEC no support diffrent enSoundMode, ai enSoundMode:%d, ao enSoundMode:%d\n",
			 "CheckAecAudioAttr", 0x11a, ai_mode, ao_mode);
		return 0x101;
	}
	if (ai_mode != 1) {
		ak_print(25, 1,
			 "[%s:%d] ERROR: AEC only support AUDIO_CHANNEL_MONO, no support enSoundMode:%d\n",
			 "CheckAecAudioAttr", 0x121, ai_mode);
		return 0x101;
	}
	return 0;
}

static int CheckEqParam(const struct ak_audio_eq_attr *attr)
{
	int i;

	if (attr == 0) {
		ak_print(25, 1, "[%s:%d] pstEqAttr is NULL\n",
			 "CheckEqParam", 0x286);
		return 0x101;
	}
	if (attr->enable > 1) {
		ak_print(25, 1, "[%s:%d] eq_enable must be 0 or 1\n",
			 "CheckEqParam", 0x28b);
		return 0x101;
	}
	if (attr->enable == 0)
		return 0;
	if (attr->bands > EQ_MAX_BANDS) {
		ak_print(25, 1,
			 "[%s:%d] bands must in 0~10, bands =%lu, error\n",
			 "CheckEqParam", 0x295, attr->bands);
		return 0x101;
	}
	if (attr->pre_gain < -12288 || attr->pre_gain > 12288) {
		ak_print(25, 1,
			 "[%s:%d] pre_gain must in -12288~12288, pre_gain =%d, error\n",
			 "CheckEqParam", 0x29c, attr->pre_gain);
		return 0x101;
	}
	/* All ten entries are checked, whatever attr->bands says. */
	for (i = 0; i < EQ_MAX_BANDS; i++) {
		if (attr->band_enable[i] > 1) {
			ak_print(25, 1,
				 "[%s:%d] band_enable must be 0 or 1, now band_enable[%d]=%d\n",
				 "CheckEqParam", 0x2a6, i, attr->band_enable[i]);
			return 0x101;
		}
		if (attr->band_enable[i] == 0)
			continue;
		if (attr->bandfreqs[i] < 20 || attr->bandfreqs[i] > 26666) {
			ak_print(25, 1, "[%s:%d] bandfreqs must in 20~26666\n",
				 "CheckEqParam", 0x2ae);
			return 0x101;
		}
		if (attr->bandgains[i] == 0) {
			/* A zero gain is accepted for HPF and LPF only. */
			if (attr->band_types[i] < TYPE_HPF ||
			    attr->band_types[i] > TYPE_LPF) {
				ak_print(25, 1,
					 "[%s:%d] bandgains must not be 0\n",
					 "CheckEqParam", 0x2b4);
				return 0x101;
			}
		} else if (attr->band_types[i] < TYPE_HPF ||
			   attr->band_types[i] > TYPE_PF1) {
			ak_print(25, 1, "[%s:%d] band_types must in 1~5\n",
				 "CheckEqParam", 0x2c3);
			return 0x101;
		}
	}
	return 0;
}

static int GetEqParam(int path, int echo_handle, void *output,
	       get_eq_param_callback_t get_param)
{
	struct ak_audio_eq_attr *attr = output;
	/* 0x84-byte EQ parameter block; its layout differs from *attr. */
	uint32_t data[33];
	const uint8_t *raw = (const uint8_t *)data;
	unsigned int size;
	unsigned long enabled;
	int result;
	int i;

	memset(data, 0, sizeof(data));
	size = sizeof(data);
	result = VqeAmpGetParam(path, 0x71, data, &size);
	if (result == 0x19000010) {
		if (get_param(echo_handle, data) != 1) {
			attr->enable = 0;
			ak_print(25, 3, "[%s:%d] NOTICE: %s eq not open\n",
				 "GetEqParam", 0x480,
				 path == 0 ? "adc" : "dac");
			return 0x1900000c;
		}
	} else if (result != 0) {
		ak_print(25, 3,
			 "[%s:%d] ERRROR: vqe_path %d Amp get eq attr failed!\n",
			 "GetEqParam", 0x484, path);
		return 0x1900000f;
	}

	/* When VqeAmpGetParam() returns 0, its data is used directly. */
	attr->aslc_ena = raw[124];
	attr->bands = *(const uint32_t *)(raw + 8);
	attr->aslc_level_max = *(const uint16_t *)(raw + 126);
	attr->smoothEna = raw[112];
	attr->dcfb = *(const uint32_t *)(raw + 120);
	attr->dcRmEna = raw[116];
	attr->pre_gain = *(const uint16_t *)(raw + 4);
	attr->enable = 1;
	if (attr->bands > EQ_MAX_BANDS) {
		ak_print(25, 1,
			 "[%s:%d] bands must in 0~10, bands =%lu, error\n",
			 "GetEqParam", 0x494, attr->bands);
		return 0x101;
	}

	/*
	 * The loop stops once 'bands' enabled entries were seen; the entries
	 * after that are left untouched.
	 */
	enabled = 0;
	for (i = 0; i < EQ_MAX_BANDS; i++) {
		uint8_t type = raw[92 + i];
		uint8_t off = raw[102 + i];

		attr->bandfreqs[i] = *(const uint32_t *)(raw + 12 + i * 4);
		attr->bandgains[i] = *(const uint16_t *)(raw + 52 + i * 2);
		attr->bandQ[i] = *(const uint16_t *)(raw + 72 + i * 2);
		attr->band_types[i] = type;
		/* The byte at 102 + i is inverted: zero means enabled. */
		if (type != 0 && off == 0) {
			enabled++;
			attr->band_enable[i] = 1;
			if (attr->bands == enabled)
				break;
		} else {
			attr->band_enable[i] = 0;
		}
	}
	CheckEqParam(attr);
	return 0;
}

/*
 * Offsets into param (AEC attributes):
 *   0x00 audio_out_digi_gain       (16 bit)
 *   0x02 audio_in_digi_gain        (16 bit)
 *   0x08 aec_enable                (32 bit)
 *   0x0c audio_farBreakdownThresh  (32 bit)
 *   0x18 s32AoDevId                (32 bit)
 *   0x1c s32AoChnId                (32 bit)
 */
static int CheckAecParam(const void *param)
{
	const uint8_t *attr = param;
	uint32_t dev_id;
	uint32_t chn_id;
	uint32_t enable;

	if (param == 0) {
		ak_print(25, 1, "[%s:%d] pstAecAttr is NULL\n",
			 "CheckAecParam", 0x257);
		return 0x101;
	}
	dev_id = *(const uint32_t *)(attr + 0x18);
	if (dev_id > 1) {
		ak_print(25, 1, "[%s:%d] s32AoDevId = %d, it is invalid!\n",
			 "CheckAecParam", 0x25c, dev_id);
		return 0x101;
	}
	chn_id = *(const uint32_t *)(attr + 0x1c);
	if (chn_id > 6) {
		ak_print(25, 1, "[%s:%d] s32AoChnId = %d is invalid!\n",
			 "CheckAecParam", 0x260, chn_id);
		return 0x101;
	}
	enable = *(const uint32_t *)(attr + 8);
	if (enable > 1) {
		ak_print(25, 1, "[%s:%d] aec_enable = %d,it must be 0 or 1\n",
			 "CheckAecParam", 0x266, enable);
		return 0x101;
	}
	if (enable == 0)
		return 0;
	if (*(const uint16_t *)(attr + 2) > 1024) {
		ak_print(25, 1, "[%s:%d] audio_in_digi_gain must in 0~1024\n",
			 "CheckAecParam", 0x26f);
		return 0x101;
	}
	if (*(const uint16_t *)attr > 1024) {
		ak_print(25, 1, "[%s:%d] audio_out_digi_gain must in 0~1024\n",
			 "CheckAecParam", 0x274);
		return 0x101;
	}
	if (*(const uint32_t *)(attr + 0xc) > 32768) {
		ak_print(25, 1,
			 "[%s:%d] audio_farBreakdownThresh must in 0 ~ 32768,if not use default 0 \n ",
			 "CheckAecParam", 0x27b);
		return 0x101;
	}
	return 0;
}

static int GetAiVqeUserHandle(int user_id)
{
	ak_print(25, 1, "[%s:%d] ai user not support %d \n",
		"GetAiVqeUserHandle", 0x1e7, user_id);
	return 0;
}

static int CheckNrParam(const void *param)
{
	int16_t noise_suppress_db;
	uint32_t enable;

	if (param == 0) {
		ak_print(25, 1, "[%s:%d] pstNrAttr is NULL\n",
			 "CheckNrParam", 0x210);
		return 0x101;
	}
	noise_suppress_db = *(const int16_t *)param;
	enable = *(const uint32_t *)((const uint8_t *)param + 8);
	if (enable > 1) {
		ak_print(25, 1, "[%s:%d] enable = %d, it must be 0 or 1\n",
			 "CheckNrParam", 0x217, enable);
		return 0x101;
	}
	if (enable == 0)
		return 0;
	if (noise_suppress_db < -60 || noise_suppress_db >= 0) {
		ak_print(25, 1, "[%s:%d] noise_suppress_db = %d, it must in [-60,0)\n",
			 "CheckNrParam", 0x220, (int)noise_suppress_db);
		return 0x101;
	}
	return 0;
}

/*
 * Offsets into param (AGC attributes):
 *   0x00 agc_level         (32 bit)
 *   0x04 agc_max_gain      (16 bit)
 *   0x06 agc_min_gain      (16 bit)
 *   0x08 near_sensitivity  (16 bit)
 *   0x10 enable            (32 bit)
 */
static int CheckAgcParam(const void *param)
{
	const uint8_t *attr = param;
	uint32_t enable;

	if (param == 0) {
		ak_print(25, 1, "[%s:%d] pstAgcAttr is NULL\n",
			 "CheckAgcParam", 0x22a);
		return 0x101;
	}
	enable = *(const uint32_t *)(attr + 0x10);
	if (enable > 1) {
		/*
		 * Vendor bug: the format has a third conversion (enable = %d)
		 * but the binary passes no argument for it.
		 */
		ak_print(25, 1, "[%s:%d] enable = %d,it must be 0 or 1\n",
			 "CheckAgcParam", 0x231);
		return 0x101;
	}
	if (enable == 0)
		return 0;
	if (*(const uint32_t *)attr - 1 > 0x7ffe) {
		ak_print(25, 1, "[%s:%d] agc_level must in 1~32767\n",
			 "CheckAgcParam", 0x23a);
		return 0x101;
	}
	if ((uint16_t)(*(const uint16_t *)(attr + 4) - 2) > 6) {
		ak_print(25, 1, "[%s:%d] agc_max_gain must in 2~8\n",
			 "CheckAgcParam", 0x23f);
		return 0x101;
	}
	if (*(const uint16_t *)(attr + 6) > 1024) {
		ak_print(25, 1, "[%s:%d] agc_min_gain must in 0~1024\n",
			 "CheckAgcParam", 0x244);
		return 0x101;
	}
	/* The message says 1~100, but 0 is accepted. */
	if (*(const uint16_t *)(attr + 8) > 100) {
		ak_print(25, 1, "[%s:%d] near_sensitivity must in 1~100\n",
			 "CheckAgcParam", 0x24c);
		return 0x101;
	}
	return 0;
}

static int CheckAslcParam(const uint32_t *param)
{
	uint32_t value;

	if (param == 0) {
		ak_print(25, 1, "[%s:%d] pstAslcAttr is NULL\n",
			 "CheckAslcParam", 0x2ce);
		return 0x101;
	}
	value = param[1];
	if (value + 90U >= 111U) {
		ak_print(25, 1, "[%s:%d] aslc_db =%ld, aslc_db must be -90~20\n",
			 "CheckAslcParam", 0x2d4, (long)value);
		return 0x101;
	}
	value = param[0];
	if (value > 0x8000U) {
		ak_print(25, 1, "[%s:%d] limit =%ld, limit must be 0~32768\n",
			 "CheckAslcParam", 0x2d9, (long)value);
		return 0x101;
	}
	return 0;
}

static int CheckHsParam(const uint32_t *param)
{
	if (param == 0) {
		ak_print(25, 1, "[%s:%d] pstHsAttr is NULL\n",
			 "CheckHsParam", 0x1ff);
		return 0x101;
	}
	if (param[1] > 1) {
		ak_print(25, 1, "[%s:%d] s32Enable = %d, it must be 0 or 1\n",
			 "CheckHsParam", 0x206, param[1]);
		return 0x101;
	}
	return 0;
}

static int GetAoVqeUserHandle(int user_id)
{
	ak_print(25, 1, "[%s:%d] ao user not support %d \n",
		"GetAoVqeUserHandle", 0x1f3, user_id);
	return 0;
}

static int NrEnable(int amp, int echo_handle, uint16_t param,
		     nr_set_callback_t set_param)
{
	struct {
		uint32_t enable;
		uint16_t param;
		uint16_t padding;
	} data = { 1, param, 0 };
	int result;

	result = VqeAmpWriteData(amp, 0x6c, &data, sizeof(data));
	if (result == 0x19000010) {
		if (echo_handle == 0) {
			ak_print(25, 1, "[%s:%d] ERROR: echo_handle is NULL!\n ",
				 "NrEnable", 0x54e);
			return 0x101;
		}
		if (set_param(echo_handle, 1, &data) != 1) {
			ak_print(25, 1, "[%s:%d] _SD_Echo_SetNrParam failed\n ",
				 "NrEnable", 0x552);
			return 0x19000001;
		}
	} else if (result != 0) {
		ak_print(25, 3, "[%s:%d] ERRROR: Amp set nr attr failed!\n ",
			 "NrEnable", 0x556);
		return 0x1900000f;
	}
	return 0;
}

static int AslcEnable(int amp, int echo_handle, unsigned int target,
		       int gain, aslc_set_callback_t set_param)
{
	unsigned int data[2];
	int result;

	data[0] = target;
	data[1] = (unsigned int)gain << 10;
	result = VqeAmpWriteData(amp, 0x6a, data, sizeof(data));
	if (result == 0x19000010) {
		if (echo_handle == 0) {
			ak_print(25, 1, "[%s:%d] ERROR: echo_handle is NULL!\n ",
				 "AslcEnable", 0x600);
			return 0x101;
		}
		if (set_param(echo_handle, 1, data) != 1) {
			ak_print(25, 1, "[%s:%d] _SD_Echo_SetNearVolumeParam failed\n ",
				 "AslcEnable", 0x604);
			return 0x19000001;
		}
	} else if (result != 0) {
		ak_print(25, 3, "[%s:%d] ERRROR: Amp set aslc attr failed!\n ",
			 "AslcEnable", 0x608);
		return 0x1900000f;
	}
	return 0;
}

static int HsEnable(int amp, int echo_handle, hs_set_callback_t set_param)
{
	uint32_t data[5] = { 1, 2, 0, 0, 0 };
	int result;

	result = VqeAmpWriteData(amp, 0x72, data, sizeof(data));
	if (result == 0x19000010) {
		if (echo_handle == 0) {
			ak_print(25, 1, "[%s:%d] ERROR: echo_handle is NULL!\n ",
				 "HsEnable", 0x622);
			return 0x101;
		}
		if (set_param(echo_handle, 1, data) != 1) {
			ak_print(25, 1, "[%s:%d] _SD_Echo_SetFarHowlingSuppressParam failed\n ",
				 "HsEnable", 0x626);
			return -1;
		}
	} else if (result != 0) {
		/* Vendor bug: the message says "aslc" instead of "hs". */
		ak_print(25, 3, "[%s:%d] ERRROR: Amp set aslc attr failed!\n ",
			 "HsEnable", 0x62a);
		return 0x1900000f;
	}
	return 0;
}

static int GetAslcParam(int path, int echo_handle, int *limit, int *aslc_db,
		 get_aslc_param_callback_t get_param)
{
	/* data[0] is the limit, data[1] the gain in dB scaled by 1024. */
	uint32_t data[2] = { 0 };
	unsigned int size = sizeof(data);
	int result;

	result = VqeAmpGetParam(path, 0x6b, data, &size);
	if (result == 0x19000010) {
		if (get_param(echo_handle, data) != 1) {
			ak_print(25, 3, "[%s:%d] NOTICE: %s aslc not open\n",
				 "GetAslcParam", 0x4c1,
				 path == 0 ? "adc" : "dac");
			*aslc_db = 0;
			return 0x19000001;
		}
	} else if (result != 0) {
		/* Vendor bug: the message says "eq" instead of "aslc". */
		ak_print(25, 3,
			 "[%s:%d] ERRROR: vqe_path %d Amp get eq attr failed!\n ",
			 "GetAslcParam", 0x4c6, path);
		return 0x1900000f;
	}
	*aslc_db = (int)data[1] / 1024;
	*limit = data[0];
	return 0;
}

static void GetHsParam(int path, int echo_handle, void *output,
		get_hs_param_callback_t get_param)
{
	uint32_t data[5] = { 0 };
	unsigned int size = sizeof(data);
	int result;

	result = VqeAmpGetParam(path, 0x73, data, &size);
	if (result == 0x19000010) {
		if (get_param(echo_handle, data) != 1)
			ak_print(25, 3,
				 "[%s:%d] NOTICE: %s howling suppress not open\n",
				 "GetHsParam", 0x3fc, path == 0 ? "adc" : "dac");
	} else if (result != 0) {
		ak_print(25, 3,
			 "[%s:%d] ERRROR: vqe_path %d Amp get hs attr failed!\n",
			 "GetHsParam", 0x3ff, path);
	}
	*(uint32_t *)output = data[0];
}

/*
 * Echo library notify callback (ECHO_CALLBACK_FUN_NOTIFY in sdfilter.h):
 * event 3 is howling detection, event 4 is an AI denoise NNE task.
 */
static void VqeNotify(int event, void *param, void *cb_notify_param,
	       unsigned char path_id)
{
	uint8_t *info = cb_notify_param;
	vqe_notify_callback_t callback;

	switch (event) {
	case 1:
	case 2:
		break;
	case 3:
		if (path_id < 8) {
			callback = *(vqe_notify_callback_t *)(info + 0x6c);
			if (callback)
				callback(0, *(uint32_t *)info,
					 *(uint32_t *)(info + 4), param);
		} else if (path_id == 8) {
			callback = *(vqe_notify_callback_t *)(info + 0x3c);
			if (callback)
				callback(1, *(uint32_t *)info,
					 *(uint32_t *)(info + 4), param);
		}
		break;
	case 4:
		if (path_id < 8) {
			const uint32_t *task = param;
			uint32_t first = task[0];
			uint32_t second = task[1];
			uint32_t third = task[2];

			*(uint32_t *)(info + 0x94) = third;
			*(uint32_t *)(info + 0x8c) = first;
			*(uint32_t *)(info + 0x90) = second;
			ak_thread_sem_post((ak_sem_t *)(info + 0x78));
		}
		break;
	default:
		ak_print(25, 3, "[%s:%d] %s: code no found \n",
			 "VqeNotify", 0x1c8, "VqeNotify");
		break;
	}
}

static int AIDenoiseStart(void *info)
{
	int result;
	ak_sem_t *sem = (ak_sem_t *)((char *)info + 0x78);
	ak_pthread_t *thread = (ak_pthread_t *)((char *)info + 0x88);

	if (*thread != (ak_pthread_t)0) {
		ak_print(25, 3, "[%s:%d] AIDenoiseThread already run\n",
			 "AIDenoiseStart", 0xbaa);
		return 0;
	}
	ak_thread_sem_init(sem, 0);
	result = ak_thread_create(thread, AIDenoiseThread, info, 0x19000, -1);
	if (result == 0) {
		ak_print(25, 5, "[%s:%d] create AIDenoiseThread thread OK\n",
			 "AIDenoiseStart", 0xbb5);
		return result;
	}
	ak_print(25, 1, "[%s:%d] create AIDenoiseThread FAILED, s32Ret=%d\n",
		 "AIDenoiseStart", 0xbb3, 0x19000007);
	return 0x19000007;
}

static int GetKeyValueAndSetMask_000126b0(void *factory, void *entries, int count)
{
	struct key_value {
		const char *key;
		char value[32];
		int mask;
	} *entry = entries;
	int masked = 0;
	int total = 0;
	int i;

	for (i = 0; i < count; i++, entry++) {
		const char *value = SD_ParamFactory_GetValue(factory, entry->key);

		if (value != 0) {
			int length = strlen(value);

			if (length > 32) {
				ak_print(25, 1, "[%s:%d] Sring too long: %d\n",
					 "GetKeyValueAndSetMask", 0x9d5, length);
				length = 31;
			}
			/* Vendor behavior: no terminating NUL is written here. */
			strncpy(entry->value, value, length);
		} else {
			ak_print(25, 2, "[%s:%d] Get %s value failed\n",
				 "GetKeyValueAndSetMask", 0x9db, entry->key);
			strncpy(entry->value, "(null)", 7);
		}
		if (entry->mask != 0)
			masked = SD_ParamFactory_MaskParam(factory, entry->key);
		/*
		 * Vendor behavior: the last mask result carries over to
		 * entries without the mask flag and is added again.
		 */
		if (masked != 1)
			total += masked;
	}
	return total;
}

/*
 * Reads the AI side values of a configuration section:
 *   gain, mute    copied into the caller's entries whose key contains the name
 *   aecEna        stored in *aec_enable
 *   echoMode      stored in *echo_mode: 2 "mic_array", 1 "aec_frame", else 0
 *   aidenoiseEna  stored in *denoise_enable, if that pointer is given
 * If a key is missing from the section, its int output is left unchanged; for
 * gain and mute the caller's entry receives the string "(null)".
 * Returns the parameter factory, which the caller destroys, or NULL on
 * failure.
 */
static void *AiGetConfKey(const char *file_name, const char *section,
		   int *aec_enable, int *echo_mode, void *entries,
		   int entry_count, int *denoise_enable)
{
	struct key_value {
		const char *key;
		char value[32];
		int mask;
	} *entry = entries;
	char *content = NULL;
	struct key_value values[6] = {
		{ "gain", "", 0 },
		{ "aecEna", "", 1 },
		{ "aecLoad", "", 1 },	/* only masked, the value is not used */
		{ "echoMode", "", 0 },
		{ "mute", "", 0 },
		{ "aidenoiseEna", "", 0 },
	};
	void *factory;
	int length;
	int i;

	length = OpenAndReadConfFile(file_name, &content);
	/*
	 * Vendor bug: a NULL file_name makes OpenAndReadConfFile() return
	 * 0x100, which passes this check with content still NULL.
	 */
	if (length <= 0) {
		ak_print(25, 1, "[%s:%d] OpenAndReadConfFile error\n",
			 "AiGetConfKey", 0xa0a);
		return NULL;
	}
	/* The stock code does not free content on any path of this function. */
	factory = SD_ParamFactory_Create_ByCfgFile(content, length, section);
	if (factory == NULL) {
		ak_print(25, 1,
			 "[%s:%d] SD_ParamFactory_Create_ByCfgFile error\n",
			 "AiGetConfKey", 0xa0f);
		return NULL;
	}
	if (GetKeyValueAndSetMask_000126b0(factory, values, 6) != 0) {
		SD_ParamFactory_Destroy(factory);
		ak_print(25, 1, "[%s:%d] GetKeyValueAndSetMask error\n",
			 "AiGetConfKey", 0xa15);
		return NULL;
	}

	if (entries != NULL) {
		for (i = 0; i < entry_count; i++, entry++) {
			if (entry->key == NULL)
				continue;
			if (strstr(entry->key, "gain") != NULL)
				strncpy(entry->value, values[0].value, 32);
			if (strstr(entry->key, "mute") != NULL)
				strncpy(entry->value, values[4].value, 32);
		}
	}

	/* GetKeyValueAndSetMask() stores "(null)" for a key it cannot find. */
	if (strstr(values[1].value, "(null)") != NULL)
		ak_print(25, 3, "[%s:%d] not find aecEna\n",
			 "AiGetConfKey", 0xa27);
	else
		*aec_enable = atoi(values[1].value);

	if (strstr(values[3].value, "(null)") != NULL)
		ak_print(25, 3, "[%s:%d] not find echoMode\n",
			 "AiGetConfKey", 0xa2d);
	else if (strcmp(values[3].value, "mic_array") == 0)
		*echo_mode = 2;
	else if (strcmp(values[3].value, "aec_frame") == 0)
		*echo_mode = 1;
	else
		*echo_mode = 0;

	if (denoise_enable != NULL) {
		if (strstr(values[5].value, "(null)") != NULL) {
			ak_print(25, 3, "[%s:%d] not find s32AIDenoiseEna\n",
				 "AiGetConfKey", 0xa3a);
		} else {
			*denoise_enable = atoi(values[5].value);
			ak_print(25, 3, "[%s:%d] s32AIDenoiseEna=%d\n",
				 "AiGetConfKey", 0xa3d, *denoise_enable);
		}
	}
	return factory;
}

/*
 * Reads the "gain" and "mute" values of a section and copies them into the
 * caller's entries whose key contains one of those names.  Returns the
 * parameter factory, which the caller destroys, or NULL on failure.
 */
static void *AoGetConfKey(const char *file_name, const char *section, void *entries,
		   int entry_count)
{
	struct key_value {
		const char *key;
		char value[32];
		int mask;
	} *entry = entries;
	char *content = NULL;
	struct key_value values[2] = {
		{ "gain", "", 0 },
		{ "mute", "", 0 },
	};
	void *factory;
	int length;
	int i;

	length = OpenAndReadConfFile(file_name, &content);
	/*
	 * Vendor bug: a NULL file_name makes OpenAndReadConfFile() return
	 * 0x100, which passes this check with content still NULL.
	 */
	if (length <= 0) {
		ak_print(25, 1, "[%s:%d] OpenAndReadConfFile error\n",
			 "AoGetConfKey", 0xa51);
		return NULL;
	}
	/* The stock code does not free content on any path of this function. */
	factory = SD_ParamFactory_Create_ByCfgFile(content, length, section);
	if (factory == NULL) {
		ak_print(25, 1,
			 "[%s:%d] SD_ParamFactory_Create_ByCfgFile error\n",
			 "AoGetConfKey", 0xa57);
		return NULL;
	}
	if (GetKeyValueAndSetMask_000126b0(factory, values, 2) != 0) {
		SD_ParamFactory_Destroy(factory);
		ak_print(25, 1, "[%s:%d] GetKeyValueAndSetMask error\n",
			 "AoGetConfKey", 0xa5d);
		return NULL;
	}

	if (entries != NULL) {
		for (i = 0; i < entry_count; i++, entry++) {
			if (entry->key == NULL)
				continue;
			if (strstr(entry->key, "gain") != NULL)
				strncpy(entry->value, values[0].value, 32);
			if (strstr(entry->key, "mute") != NULL)
				strncpy(entry->value, values[1].value, 32);
		}
	}
	return factory;
}

static int AgcDisable(int echo_handle)
{
	/* data[0] is the enable flag. */
	uint32_t data[4] = { 0 };
	unsigned int size = sizeof(data);
	int result;

	result = VqeAmpGetParam(0, 0x6f, data, &size);
	if (result == 0x19000010) {
		if (echo_handle == 0) {
			ak_print(25, 1, "[%s:%d] ERROR: echo_handle is NULL!\n ",
				 "AgcDisable", 0x5ca);
			return 0x101;
		}
		if (_SD_Echo_GetAgcParam(echo_handle, data) != 1)
			ak_print(25, 5, "[%s:%d] agc not open\n ",
				 "AgcDisable", 0x5ce);
	} else if (result != 0) {
		ak_print(25, 3, "[%s:%d] ERRROR: Amp set agc attr failed!\n ",
			 "AgcDisable", 0x5d1);
		return 0x1900000f;
	}

	if (data[0] == 0)
		return 0;

	data[0] = 0;
	result = VqeAmpWriteData(0, 0x6e, data, sizeof(data));
	if (result == 0x19000010) {
		if (echo_handle == 0) {
			ak_print(25, 1, "[%s:%d] ERROR: echo_handle is NULL!\n ",
				 "AgcDisable", 0x5dd);
			return 0x101;
		}
		if (_SD_Echo_SetAgcParam(echo_handle, 1, data) != 1) {
			ak_print(25, 1, "[%s:%d] set agc failed\n ",
				 "AgcDisable", 0x5e1);
			return 0x19000001;
		}
	} else if (result != 0) {
		ak_print(25, 3, "[%s:%d] ERRROR: Amp set agc attr failed!\n ",
			 "AgcDisable", 0x5e5);
		return 0x1900000f;
	}
	return 0;
}

static int AgcEnable(int echo_handle, const void *param)
{
	const uint8_t *attr = param;
	struct {
		uint32_t enable;
		uint32_t field_4;
		uint16_t field_8;
		uint16_t field_a;
		uint16_t field_c;
		uint16_t padding;
	} data = {
		1,
		*(const uint32_t *)attr,
		*(const uint16_t *)(attr + 4),
		*(const uint16_t *)(attr + 6),
		*(const uint16_t *)(attr + 8),
		0
	};
	int result;

	result = VqeAmpWriteData(0, 0x6e, &data, sizeof(data));
	if (result == 0x19000010) {
		if (echo_handle == 0) {
			ak_print(25, 1, "[%s:%d] ERROR: echo_handle is NULL!\n ",
				 "AgcEnable", 0x5a9);
			return 0x101;
		}
		if (_SD_Echo_SetAgcParam(echo_handle, 1, &data) != 1) {
			ak_print(25, 1, "[%s:%d] ERRROR: set agc failed!\n ",
				 "AgcEnable", 0x5ad);
			return 0x19000001;
		}
	} else if (result != 0) {
		ak_print(25, 3, "[%s:%d] ERRROR: Amp set agc attr failed!\n ",
			 "AgcEnable", 0x5b1);
		return 0x1900000f;
	}
	return 0;
}

static int GetAgcParam(int echo_handle, void *output)
{
	uint8_t attr[16] = { 0 };
	unsigned int size = sizeof(attr);
	int result;

	result = VqeAmpGetParam(0, 0x6f, attr, &size);
	if (result == 0x19000010) {
		if (_SD_Echo_GetAgcParam(echo_handle, attr) != 1)
			ak_print(25, 3, "[%s:%d] NOTICE: %s agc not open\n",
				 "GetAgcParam", 0x438, "adc");
	} else if (result != 0) {
		ak_print(25, 3, "[%s:%d] ERRROR: Amp get agc attr failed!\n ",
			 "GetAgcParam", 0x43b);
	}
	*(uint32_t *)((uint8_t *)output + 16) = *(uint32_t *)attr;
	*(uint32_t *)output = *(uint32_t *)(attr + 4);
	*(uint16_t *)((uint8_t *)output + 4) = *(uint16_t *)(attr + 8);
	*(uint16_t *)((uint8_t *)output + 6) = *(uint16_t *)(attr + 10);
	*(uint16_t *)((uint8_t *)output + 8) = *(uint16_t *)(attr + 12);
	return result;
}

static void SetDbgStrInfo(int dev, int index, char *title)
{
	char buf[32];

	memset(buf, 0, sizeof(buf));
	snprintf(buf, sizeof(buf), dev == 0 ? "NearVqe%d_%s" : "FarVqe%d_%s",
		 index, title);
	ak_set_debug_str_info(25, 1, buf, "-------");
}

/*
 * The offsets into aec_attr are those GetAecParam() fills.  Their meaning is
 * taken from the debug titles below.
 */
static void UpdateDebugAecInfo(uint32_t ai_user_id, uint32_t ao_user_id)
{
	uint32_t aec_attr[8];
	const uint8_t *attr = (const uint8_t *)aec_attr;
	char buf[64];
	void *ai_info;
	uint8_t *ao_info;
	int limit;
	int aslc_db;

	if (ai_user_id > 7)
		return;
	ai_info = pstAiVqeInfoList[ai_user_id];
	if (ai_info == NULL)
		return;

	memset(aec_attr, 0, sizeof(aec_attr));
	if (GetAecParam(ai_info, aec_attr) != 0)
		return;

	SetDbgStrInfo(0, ai_user_id, "Aec--");
	SetDbgNumInfo(0, ai_user_id, "AecEnable ",
		      *(const int32_t *)(attr + 8));
	SetDbgNumInfo(0, ai_user_id, "Tail ", *(const uint16_t *)(attr + 4));
	SetDbgNumInfo(0, ai_user_id, "FarBreakdownThresh ",
		      *(const int32_t *)(attr + 12));

	/* The digital gains are scaled by 1024 and shown as a percentage. */
	memset(buf, 0, sizeof(buf));
	/* The stock code clears the buffer twice here. */
	memset(buf, 0, sizeof(buf));
	snprintf(buf, sizeof(buf), "NearVqe%d_AudioOutDigiGain = %d %%",
		 ai_user_id, *(const int16_t *)attr * 100 / 1024);
	ak_debug_info(25, 1, buf);

	memset(buf, 0, sizeof(buf));
	snprintf(buf, sizeof(buf), "NearVqe%d_AudioInDigiGain = %d %%\n",
		 ai_user_id, *(const int16_t *)(attr + 2) * 100 / 1024);
	ak_debug_info(25, 1, buf);

	if (ao_user_id > 1)
		return;
	ao_info = pstAoVqeInfoList[ao_user_id];
	if (ao_info == NULL)
		return;

	limit = 0;
	aslc_db = 0;
	/* The result is not checked: limit stays 0 when the call fails. */
	GetAslcParam(1, *(const int *)(ao_info + 8), &limit, &aslc_db,
		     _SD_Echo_GetFarVolumeParam);
	SetDbgNumInfo(0, ai_user_id, "AslcLimit ", limit);
	SetDbgNumInfo(1, ao_user_id, "AslcLimit ", limit);
}

static int AecStop(int ai_user_id, int ao_user_id)
{
	uint8_t *ao_info = pstAoVqeInfoList[ao_user_id];
	uint8_t *ai_info = pstAiVqeInfoList[ai_user_id];
	uint32_t aec_param[5];
	int result;

	if (ao_info == 0 || ai_info == 0) {
		ak_print(25, 1,
			 "[%s:%d] ERROR: pstAiVqeInfo = %p, pstAoVqeInfo = %p\n",
			 "AecStop", 0x786, ai_info, ao_info);
		return 0x100;
	}

	/* +0x10: loopback thread running flag, +0x14: its thread id. */
	if (*(int *)(ai_info + 0x10) != 0) {
		*(int *)(ai_info + 0x10) = 0;
		/* Vendor bug: tests the fd against 0, not against -1. */
		if (loopback_fd != 0)
			osal_loopback_pause(loopback_fd);
		ak_print(25, 3, "[%s:%d] join loopback thread ...\n",
			 "LoopbackStop", 0x3d8);
		ak_thread_join(*(ak_pthread_t *)(ai_info + 0x14));
		ak_print(25, 3, "[%s:%d] join OK\n", "LoopbackStop", 0x3da);
	} else {
		ak_print(25, 3, "[%s:%d] LoopbackTread not run\n",
			 "LoopbackStop", 0x3dc);
	}

	VqeAmpLoopbackDeinit();
	if (*(void **)(ai_info + 0x18) != 0) {
		ak_mem_free(*(void **)(ai_info + 0x18));
		*(void **)(ai_info + 0x18) = 0;
		*(int *)(ai_info + 0x1c) = 0;
	}

	/* Copy of the 20-byte AEC parameters at +0x28, with word 0 cleared. */
	memset(aec_param, 0, sizeof(aec_param));
	memcpy(aec_param, ai_info + 0x28, sizeof(aec_param));
	aec_param[0] = 0;
	result = VqeAmpWriteData(0, 0x79, aec_param, sizeof(aec_param));
	if (result == 0x19000010) {
		if (_SD_Echo_SetAecParam(*(int *)(ai_info + 8), 1,
					 aec_param) != 1) {
			ak_print(25, 1,
				 "[%s:%d] _SD_Echo_SetAecParam failed\n ",
				 "AecStop", 0x795);
			return 0x19000006;
		}
	} else if (result != 0) {
		ak_print(25, 1, "[%s:%d] ERROR: VqeAmpWriteData failed\n ",
			 "AecStop", 0x799);
	}

	*(int *)(ao_info + 0x30) = -1;
	*(int *)(ai_info + 0x68) = -1;
	UpdateDebugAecInfo(ai_user_id, ao_user_id);
	ak_print(25, 3, "[%s:%d] exit...\n", "AecStop", 0x79f);
	/* Returns the VqeAmpWriteData() result, 0x19000010 included. */
	return result;
}

/* ctx is a per-AEC struct; only its +0x0c and +0x68 fields are visible here.
 * +0x68 holds the AO user id (-1 when none). */
static int DisableAec(uint32_t ai_user_id, void *ctx)
{
	int result;

	ak_print(25, 3, "[%s:%d] entry...\n", "DisableAec", 0x8ff);
	if (*(int *)((uint8_t *)ctx + 0x68) == -1) {
		result = 0;
	} else {
		result = AecStop((int)ai_user_id, *(int *)((uint8_t *)ctx + 0x68));
	}
	*(int *)((uint8_t *)ctx + 0xc) = 0;
	/* stock re-reads +0x68 after AecStop() */
	UpdateDebugAecInfo(ai_user_id, *(uint32_t *)((uint8_t *)ctx + 0x68));
	ak_print(25, 3, "[%s:%d] exit..., s32Ret = %d\n", "DisableAec", 0x907, result);
	return result;
}

static void UpdateDebugFarHsInfo(uint32_t user_id, int echo_handle)
{
	struct ak_audio_hs_attr attr = { 0 };

	/* GetHsParam() fills only the enable word. */
	GetHsParam(1, echo_handle, &attr.enable,
		   _SD_Echo_GetFarHowlingSuppressParam);
	SetDbgStrInfo(1, user_id, "Hs---");
	SetDbgNumInfo(1, user_id, "HsEnable ", attr.enable);
}

static void UpdateDebugFarNrInfo(uint32_t user_id, int echo_handle)
{
	struct ak_audio_nr_attr attr = { 0 };

	GetNrParam(1, echo_handle, &attr, _SD_Echo_GetFarNrParam);
	SetDbgStrInfo(1, user_id, "Nr---");
	SetDbgNumInfo(1, user_id, "NrEnable ", attr.enable);
	SetDbgNumInfo(1, user_id, "NoiseSuppressDb ", attr.noise_suppress_db);
}

static void UpdateDebugFarEqInfo(uint32_t user_id, int echo_handle)
{
	struct ak_audio_eq_attr attr;

	memset(&attr, 0, sizeof(attr));
	/* The result is ignored: on failure the values set so far are shown. */
	GetEqParam(1, echo_handle, &attr, _SD_Echo_GetFarEqParam);
	SetDbgStrInfo(1, user_id, "Eq--");
	SetDbgNumInfo(1, user_id, "EqEnable ", attr.enable);
	SetDbgNumInfo(1, user_id, "EqBandsNum ", attr.bands);
	SetDbgNumInfo(1, user_id, "EqPreGain ", attr.pre_gain);
}

static void UpdateDebugFarAslcInfo(uint32_t user_id, int echo_handle)
{
	struct ak_audio_aslc_attr attr = { 0 };

	GetAslcParam(1, echo_handle, (int *)&attr.limit, (int *)&attr.aslc_db,
		     _SD_Echo_GetFarVolumeParam);
	SetDbgStrInfo(1, user_id, "Aslc---");
	SetDbgNumInfo(1, user_id, "AslcLimit ", attr.limit);
	SetDbgNumInfo(1, user_id, "Volume ", attr.aslc_db);
}

static void UpdateDebugFarInfo(uint32_t ao_user_id, void *info)
{
	UpdateDebugFarAslcInfo(ao_user_id, *(int *)((uint8_t *)info + 8));
	UpdateDebugFarEqInfo(ao_user_id, *(int *)((uint8_t *)info + 8));
	UpdateDebugFarNrInfo(ao_user_id, *(int *)((uint8_t *)info + 8));
	UpdateDebugFarHsInfo(ao_user_id, *(int *)((uint8_t *)info + 8));
}

static void UpdateDebugNearNrInfo(uint32_t user_id, void *info)
{
	struct ak_audio_nr_attr attr = { 0 };

	GetNrParam(0, *(int *)((uint8_t *)info + 8), &attr,
		   _SD_Echo_GetNrParam);
	SetDbgStrInfo(0, user_id, "Nr---");
	SetDbgNumInfo(0, user_id, "NrEnable ", attr.enable);
	SetDbgNumInfo(0, user_id, "NoiseSuppressDb ", attr.noise_suppress_db);
}

static void UpdateDebugAgcInfo(uint32_t user_id, void *info)
{
	struct ak_audio_agc_attr attr = { 0 };

	GetAgcParam(*(int *)((uint8_t *)info + 8), &attr);
	SetDbgStrInfo(0, user_id, "Agc---");
	SetDbgNumInfo(0, user_id, "AgcEnable ", attr.enable);
	SetDbgNumInfo(0, user_id, "AgcLevel ", attr.agc_level);
	SetDbgNumInfo(0, user_id, "AgcMaxGain ", attr.agc_max_gain);
	SetDbgNumInfo(0, user_id, "AgcMinGain ", attr.agc_min_gain);
	SetDbgNumInfo(0, user_id, "NearSensitivity ", attr.near_sensitivity);
}

static void UpdateDebugNearEqInfo(uint32_t user_id, void *info)
{
	struct ak_audio_eq_attr attr;

	memset(&attr, 0, sizeof(attr));
	/* The result is ignored: on failure the values set so far are shown. */
	GetEqParam(0, *(int *)((uint8_t *)info + 8), &attr,
		   _SD_Echo_GetNearEqParam);
	SetDbgStrInfo(0, user_id, "Eq---");
	SetDbgNumInfo(0, user_id, "EqEnable ", attr.enable);
	SetDbgNumInfo(0, user_id, "EqBandsNum ", attr.bands);
	/* Unlike the far-end version, this title has no trailing space. */
	SetDbgNumInfo(0, user_id, "EqPreGain", attr.pre_gain);
}

static void UpdateDebugNearAslcInfo(uint32_t user_id, void *info)
{
	struct ak_audio_aslc_attr attr = { 0 };

	GetAslcParam(0, *(int *)((uint8_t *)info + 8), (int *)&attr.limit,
		     (int *)&attr.aslc_db, _SD_Echo_GetNearVolumeParam);
	SetDbgStrInfo(0, user_id, "Aslc---");
	SetDbgNumInfo(0, user_id, "AslcLimit ", attr.limit);
	SetDbgNumInfo(0, user_id, "Volume ", attr.aslc_db);
}

static void UpdateDebugNearInfo(uint32_t ai_user_id, void *info)
{
	UpdateDebugNearAslcInfo(ai_user_id, info);
	UpdateDebugNearEqInfo(ai_user_id, info);
	UpdateDebugAgcInfo(ai_user_id, info);
	UpdateDebugNearNrInfo(ai_user_id, info);
}

static int AecStart(int ai_user_id, int ao_user_id)
{
	uint8_t *ai_info;
	int ret;

	ak_print(25, 5, "[%s:%d] entry...\n", "AecStart", 0x760);
	ai_info = pstAiVqeInfoList[ai_user_id];
	*(int *)((uint8_t *)pstAoVqeInfoList[ao_user_id] + 0x30) = ai_user_id;
	*(int *)(ai_info + 0x68) = ao_user_id;
	/* The AEC parameters at +0x28 start with the enable word. */
	*(uint32_t *)(ai_info + 0x28) = *(uint32_t *)(ai_info + 0xc);

	ret = VqeAmpWriteData(0, 0x79, ai_info + 0x28, 0x14);
	if (ret == 0x19000010) {
		if (_SD_Echo_SetAecParam(*(int *)(ai_info + 8), 1,
					 ai_info + 0x28) != 1) {
			ak_print(25, 1,
				 "[%s:%d] _SD_Echo_SetAecParam failed\n ",
				 "AecStart", 0x770);
			return 0x19000006;
		}
		UpdateDebugAecInfo(ai_user_id, ao_user_id);
	} else if (ret != 0) {
		ak_print(25, 1, "[%s:%d] ERROR: VqeAmpWriteData failed\n ",
			 "AecStart", 0x776);
	}
	ak_print(25, 3, "[%s:%d] _SD_Echo_SetAecParam success\n",
		 "AecStart", 0x779);

	/*
	 * Inlined LoopbackStart() and loopback_set_param().
	 * +0x10: loopback thread running flag.
	 */
	if (*(int *)(ai_info + 0x10) != 0) {
		ak_print(25, 2, "[%s:%d] loopback start already\n ",
			 "LoopbackStart", 0x3a3);
		ret = 0;
	} else if (*(int *)(ai_info + 0xc) == 0) {
		ak_print(25, 3, "[%s:%d] s32AecEnable =%d\n ",
			 "LoopbackStart", 0x3a8, *(int *)(ai_info + 0xc));
		ret = -1;
	} else {
		/*
		 * 28-byte loopback device parameters: [1] sample rate,
		 * [2] set to 1, [3] set to 16, [4] period bytes, [5] periods.
		 */
		uint32_t dev_par[7] = { 0 };
		uint32_t periods;
		uint32_t period_bytes;
		int rate;

		dev_par[2] = 1;
		if (*(int *)(ai_info + 0x68) == -1) {
			ak_print(25, 2,
				 "[%s:%d] Warning: AiVqeInfo[%d]->s32AecAoIndex = -1\n",
				 "loopback_set_param", 0x38a,
				 *(int *)ai_info);
			periods = *(uint32_t *)(ai_info + 0x20);
		} else {
			uint8_t *ao_info =
				pstAoVqeInfoList[*(int *)(ai_info + 0x68)];
			uint32_t ao_periods = *(uint32_t *)(ao_info + 0x34);

			periods = *(uint32_t *)(ai_info + 0x20);
			if (periods < ao_periods) {
				periods = ao_periods;
				*(uint32_t *)(ai_info + 0x20) = ao_periods;
			}
		}

		rate = *(int *)(ai_info + 0x4c);
		dev_par[5] = periods;
		dev_par[1] = rate;
		dev_par[3] = 16;
		if (rate < 16000)
			period_bytes = 1024;
		else if (rate < 32000)
			period_bytes = 2048;
		else if (rate > 48000)
			period_bytes = 8192;
		else
			period_bytes = 4096;
		dev_par[4] = period_bytes;

		ak_print(25, 5, "[%s:%d] Notice: loopback period_bytes = %d\n",
			 "loopback_set_param", 0x391, period_bytes);
		ak_print(25, 5, "[%s:%d] Notice: loopback periods = %d\n",
			 "loopback_set_param", 0x392, dev_par[5]);

		if (osal_loopback_set_param(loopback_fd, dev_par) != 0) {
			ak_print(25, 1,
				 "[%s:%d] osal_loopback_set_param failed\n ",
				 "loopback_set_param", 0x394);
			ak_print(25, 1, "[%s:%d] loopback_set_param failed\n ",
				 "LoopbackStart", 0x3ae);
			ret = 0x19000008;
		} else {
			if (*(int *)(ai_info + 0x68) == -1) {
				ak_print(25, 2,
					 "[%s:%d] Warning: AiVqeInfo[%d]->s32AecAoIndex = -1\n",
					 "LoopbackStart", 0x3ba,
					 *(int *)ai_info);
			} else {
				uint8_t *ao_info =
					pstAoVqeInfoList[*(int *)(ai_info + 0x68)];
				/* +0x24 (AO: +0x38) is the thread priority. */
				int priority = *(int *)(ao_info + 0x38);

				if (*(int *)(ai_info + 0x24) < priority)
					*(int *)(ai_info + 0x24) = priority;
			}
			VqeAmpLoopbackInit();
			*(int *)(ai_info + 0x10) = 1;
			if (ak_thread_create((ak_pthread_t *)(ai_info + 0x14),
					     LoopbackThread, ai_info, 0x19000,
					     *(int *)(ai_info + 0x24)) == 0) {
				ak_print(25, 5,
					 "[%s:%d] create LoopbackThread thread OK\n",
					 "LoopbackStart", 0x3c7);
				ret = 0;
			} else {
				/* Prints the returned code, not the thread error. */
				ak_print(25, 1,
					 "[%s:%d] create LoopbackThread FAILED, s32Ret=%d\n",
					 "LoopbackStart", 0x3c5, 0x19000007);
				ret = 0x19000007;
			}
		}
	}

	ak_print(25, 5, "[%s:%d] exit..., s32Ret = %d\n", "AecStart", 0x77c,
		 ret);
	return ret;
}

/*
 * Offsets into aec_attr (see CheckAecParam):
 *   0x00 audio_out_digi_gain       (16 bit)
 *   0x02 audio_in_digi_gain        (16 bit)
 *   0x04                           (16 bit)
 *   0x08 aec_enable                (32 bit)
 *   0x0c audio_farBreakdownThresh  (32 bit, cleared when above 32768)
 *   0x18 s32AoDevId                (32 bit)
 *   0x1c s32AoChnId                (32 bit)
 */
static int EnableAec(uint32_t ai_user_id, void *ctx, void *aec_attr)
{
	uint8_t *info = ctx;
	uint8_t *attr = aec_attr;
	uint8_t *ao_info;
	uint32_t thresh;
	int dev_id;
	int chn_id;
	int already_enabled;
	int ao_user_id;
	int owner;
	int ret;

	already_enabled = *(int *)(info + 0xc) == 1;
	if (already_enabled) {
		if (*(int *)(attr + 0x18) != *(int *)(info + 0x60) ||
		    *(int *)(attr + 0x1c) != *(int *)(info + 0x64)) {
			ak_print(25, 1,
				 "[%s:%d] ERROR: AI s32VqeUserId = %d, had enable aec,                 but pstAecAttr use diffrent s32AoDevId s32AoChnId\n",
				 "EnableAec", 0x8bc, ai_user_id);
			return 0x101;
		}
	} else {
		*(int *)(info + 0x60) = *(int *)(attr + 0x18);
		*(int *)(info + 0x64) = *(int *)(attr + 0x1c);
		*(int *)(info + 0xc) = 1;
	}

	/* Inlined SaveAecParamToVqeInfo(). */
	thresh = *(uint32_t *)(attr + 0xc);
	*(uint16_t *)(info + 0x2c) = *(uint16_t *)(attr + 4);
	*(uint32_t *)(info + 0x28) = *(uint32_t *)(attr + 8);
	*(uint16_t *)(info + 0x2e) = *(uint16_t *)attr;
	*(uint16_t *)(info + 0x30) = *(uint16_t *)(attr + 2);
	if (thresh > 32768) {
		ak_print(25, 1,
			 "[%s:%d] audio_farBreakdownThresh must in 0 ~ 32768,if not use default 0 \n ",
			 "SaveAecParamToVqeInfo", 0x7ae);
		thresh = 0;
		*(uint32_t *)(attr + 0xc) = 0;
	}
	*(uint32_t *)(info + 0x38) = thresh;
	*(uint32_t *)(info + 0x34) = 32768;

	if (already_enabled)
		ak_print(25, 3, "[%s:%d] Notice: SaveAecParamToVqeInfo\n",
			 "EnableAec", 0x8b9);

	dev_id = *(int *)(attr + 0x18);
	chn_id = *(int *)(attr + 0x1c);

	/* Find the AO channel; an AO info starts with its dev and chn ids. */
	ao_info = pstAoVqeInfoList[0];
	if (ao_info != 0 && *(int *)ao_info == dev_id &&
	    *(int *)(ao_info + 4) == chn_id) {
		ao_user_id = 0;
	} else {
		ao_info = pstAoVqeInfoList[1];
		if (ao_info != 0 && *(int *)ao_info == dev_id &&
		    *(int *)(ao_info + 4) == chn_id) {
			ao_user_id = 1;
		} else {
			ak_print(25, 3,
				 "[%s:%d] AEC: AO not open, s32AoDevId=%d,s32AoChnId=%d\n",
				 "EnableAec", 0x8e6, dev_id, chn_id);
			return 0;
		}
	}

	if (CheckAecAudioAttr(info, ao_info) != 0) {
		ak_print(25, 1, "[%s:%d] ERROR: CheckAecAudioAttr failed\n",
			 "EnableAec", 0x8cc);
		return 0x101;
	}

	ao_info = pstAoVqeInfoList[ao_user_id];
	*(int *)(info + 0x68) = ao_user_id;
	/* AO +0x30: AI user id running AEC against it, -1 if none. */
	owner = *(int *)(ao_info + 0x30);
	if (owner == -1) {
		*(int *)(ao_info + 0x30) = ai_user_id;
	} else if (owner == *(int *)(info + 4)) {
		ak_print(25, 2, "[%s:%d] WARNING: AiChnId = %d, had enable aec\n",
			 "EnableAec", 0x8d4, owner);
	} else {
		ak_print(25, 1,
			 "[%s:%d] ERROR: AiChnId = %d, had enable aec, only one aec can enable, AiChnId = %d can not enable aec\n",
			 "EnableAec", 0x8d9, owner, *(int *)(info + 4));
		return 0x101;
	}

	ret = AecStart(ai_user_id, *(int *)(info + 0x68));
	if (ret != 0) {
		AecStop(ai_user_id, *(int *)(info + 0x68));
		ak_print(25, 1, "[%s:%d] ERROR: AecStart Failed\n",
			 "EnableAec", 0x8ee);
	}
	return ret;
}

int VqeSetLibPrintLevel(int level)
{
	int result;

	ak_print(25, 5, "[%s:%d] entry...\n",
		 "VqeSetLibPrintLevel", 0x167);
	result = SetCallBackFuns();
	_SD_Echo_SetDebugZones(level);
	ak_print(25, 5, "[%s:%d] exit..., s32Ret = %d\n",
		 "VqeSetLibPrintLevel", 0x16d, result);
	return result;
}

const char *VqeGetVersion(void)
{
	return VqeVersion;
}

char *VqeGetFilterVersion(void)
{
	return _SD_GetAudioFilterVersionInfo();
}

/*
 * conf is a private layout, not the SDK's struct ak_ai_vqe_config (whose
 * members come in another order). The four blocks used here have the field
 * offsets of the public attribute structs; the name of the whole struct and
 * the contents of 0x00-0x1f (AEC) and 0xc8-0xe3 are not known from this
 * function.
 *
 * A failed step is only logged: the function returns 0 unless conf is NULL.
 */
int SetAiAllConfExceptAec(int echo_handle, void *conf)
{
	uint8_t *base = conf;
	struct ak_audio_agc_attr *agc_attr;
	struct ak_audio_aslc_attr *aslc_attr;
	struct ak_audio_eq_attr *eq_attr;
	struct ak_audio_nr_attr *nr_attr;

	ak_print(25, 4, "[%s:%d] entry...\n", "SetAiAllConfExceptAec", 0x948);
	if (base == 0) {
		ak_print(25, 1, "[%s:%d] pstAiVqeInfo is NULL\n",
			 "SetAiAllConfExceptAec", 0x94b);
		return 0x101;
	}

	agc_attr = (struct ak_audio_agc_attr *)(base + 0x20);
	aslc_attr = (struct ak_audio_aslc_attr *)(base + 0x34);
	eq_attr = (struct ak_audio_eq_attr *)(base + 0x40);
	nr_attr = (struct ak_audio_nr_attr *)(base + 0xe4);

	if (nr_attr->enable != 0) {
		if (NrEnable(0, echo_handle, nr_attr->noise_suppress_db,
			     _SD_Echo_SetNrParam) != 0)
			ak_print(25, 1, "[%s:%d] ai nr enable failed\n ",
				 "SetAiAllConfExceptAec", 0x951);
		else
			ak_print(25, 5, "[%s:%d] ai nr enable success\n",
				 "SetAiAllConfExceptAec", 0x953);
	} else {
		if (NrDisable(0, echo_handle, _SD_Echo_GetNrParam,
			      _SD_Echo_SetNrParam) != 0)
			ak_print(25, 1, "[%s:%d] ai nr disable failed\n ",
				 "SetAiAllConfExceptAec", 0x957);
		else
			ak_print(25, 5, "[%s:%d] ai nr disable success\n",
				 "SetAiAllConfExceptAec", 0x959);
	}

	if (agc_attr->enable != 0) {
		if (AgcEnable(echo_handle, agc_attr) != 0)
			ak_print(25, 1, "[%s:%d] ai agc enable failed\n ",
				 "SetAiAllConfExceptAec", 0x95f);
		else
			ak_print(25, 5, "[%s:%d] ai agc enable success\n",
				 "SetAiAllConfExceptAec", 0x961);
	} else {
		if (AgcDisable(echo_handle) != 0)
			ak_print(25, 1, "[%s:%d] ai agc disable failed\n ",
				 "SetAiAllConfExceptAec", 0x965);
		else
			ak_print(25, 5, "[%s:%d] ai agc disable success\n",
				 "SetAiAllConfExceptAec", 0x967);
	}

	if (eq_attr->enable != 0) {
		if (EqEnable(0, echo_handle, eq_attr,
			     _SD_Echo_SetNearEqParam) != 0)
			ak_print(25, 1, "[%s:%d] ai eq enable failed\n",
				 "SetAiAllConfExceptAec", 0x96d);
		else
			ak_print(25, 5, "[%s:%d] ai eq enable success\n",
				 "SetAiAllConfExceptAec", 0x96f);
	} else {
		if (EqDisable(0, echo_handle, _SD_Echo_GetNearEqParam,
			      _SD_Echo_SetNearEqParam) != 0)
			ak_print(25, 1, "[%s:%d] ai eq disable failed\n",
				 "SetAiAllConfExceptAec", 0x973);
		else
			ak_print(25, 5, "[%s:%d] ai eq disable success\n",
				 "SetAiAllConfExceptAec", 0x975);
	}

	if (AslcEnable(0, echo_handle, aslc_attr->limit, aslc_attr->aslc_db,
		       _SD_Echo_SetNearVolumeParam) != 0)
		ak_print(25, 1, "[%s:%d] ai set aslc failed\n",
			 "SetAiAllConfExceptAec", 0x97a);
	else
		ak_print(25, 5, "[%s:%d] ai set aslc success\n",
			 "SetAiAllConfExceptAec", 0x97c);

	ak_print(25, 4, "[%s:%d] exit..., s32Ret = %d\n",
		 "SetAiAllConfExceptAec", 0x97f, 0);
	return 0;
}

/*
 * Every offset read here (0x00, 0x08, 0x0c, 0x88, 0x94, 0x98, 0xa4) matches
 * the SDK's struct ak_ao_vqe_config.
 *
 * A failed step is only logged: the function returns 0 unless conf is NULL.
 */
int SetAoAllConf(int echo_handle, void *conf)
{
	struct ak_ao_vqe_config *vqe_conf = conf;

	ak_print(25, 4, "[%s:%d] entry...\n", "SetAoAllConf", 0x98c);
	if (vqe_conf == 0) {
		ak_print(25, 1, "[%s:%d] pstAoVqeConf is NULL\n",
			 "SetAoAllConf", 0x98f);
		return 0x101;
	}

	if (vqe_conf->nr_attr.enable != 0) {
		if (NrEnable(1, echo_handle,
			     vqe_conf->nr_attr.noise_suppress_db,
			     _SD_Echo_SetFarNrParam) != 0)
			ak_print(25, 1, "[%s:%d] ao nr enable failed\n ",
				 "SetAoAllConf", 0x995);
		else
			ak_print(25, 5, "[%s:%d] ao nr enable success\n",
				 "SetAoAllConf", 0x997);
	} else {
		if (NrDisable(1, echo_handle, _SD_Echo_GetFarNrParam,
			      _SD_Echo_SetFarNrParam) != 0)
			ak_print(25, 1, "[%s:%d] ao nr disable failed\n ",
				 "SetAoAllConf", 0x99b);
		else
			ak_print(25, 5, "[%s:%d] ao nr disable success\n",
				 "SetAoAllConf", 0x99d);
	}

	if (vqe_conf->eq_attr.enable != 0) {
		if (EqEnable(1, echo_handle, &vqe_conf->eq_attr,
			     _SD_Echo_SetFarEqParam) != 0)
			ak_print(25, 1, "[%s:%d] ao eq enable failed\n",
				 "SetAoAllConf", 0x9a3);
		else
			ak_print(25, 5, "[%s:%d] ao eq enable success\n",
				 "SetAoAllConf", 0x9a5);
	} else {
		if (EqDisable(1, echo_handle, _SD_Echo_GetFarEqParam,
			      _SD_Echo_SetFarEqParam) != 0)
			ak_print(25, 1, "[%s:%d] ao eq disable failed\n",
				 "SetAoAllConf", 0x9a9);
		else
			ak_print(25, 5, "[%s:%d] ao eq disable success\n",
				 "SetAoAllConf", 0x9ab);
	}

	if (AslcEnable(1, echo_handle, vqe_conf->aslc_attr.limit,
		       vqe_conf->aslc_attr.aslc_db,
		       _SD_Echo_SetFarVolumeParam) != 0)
		ak_print(25, 1, "[%s:%d] ao set aslc failed\n",
			 "SetAoAllConf", 0x9b0);
	else
		ak_print(25, 5, "[%s:%d] ao set aslc success\n",
			 "SetAoAllConf", 0x9b2);

	/* Howling suppression is only ever enabled here, never disabled. */
	if (vqe_conf->hs_attr.enable != 0) {
		if (HsEnable(1, echo_handle,
			     _SD_Echo_SetFarHowlingSuppressParam) != 0)
			ak_print(25, 1,
				 "[%s:%d] ao howling suppress enable failed\n ",
				 "SetAoAllConf", 0x9b7);
	}

	ak_print(25, 4, "[%s:%d] exit..., s32Ret = %d\n", "SetAoAllConf",
		 0x9c1, 0);
	return 0;
}

/*
 * The compiler split the loop into GetKeyValueAndSetMask.part.24, which holds
 * the entry layout. Returns the sum of the mask results.
 */
int GetKeyValueAndSetMask(void *factory, void *entries, int count)
{
	if (entries == 0 || count == 0)
		return 0;
	return GetKeyValueAndSetMask_000126b0(factory, entries, count);
}

int VqeAiClose(int handle)
{
	uint8_t *info;
	int ret;

	if ((unsigned int)handle > 7) {
		ak_print(25, 1, "[%s:%d] ERROR: AI s32VqeUserId = %d\n",
			 "VqeAiClose", 0xce9, handle);
		return 0x101;
	}
	ak_thread_rwlock_wrlock(&tVqeMux);
	info = pstAiVqeInfoList[handle];
	if (info == 0) {
		ak_print(25, 1,
			 "[%s:%d] ERROR: AI s32VqeUserId = %d, no use\n",
			 "VqeAiClose", 0xced, handle);
		ret = 0x19000005;
	} else {
		ak_print(25, 3, "[%s:%d] NOTICE: s32VqeUserId = %d\n",
			 "VqeAiClose", 0xcf3, handle);
		/* +0x0c: AEC enabled, +0x68: AO user id of the AEC, -1 if none. */
		if (*(int *)(info + 0xc) == 1 && *(int *)(info + 0x68) != -1)
			AecStop(handle, *(int *)(info + 0x68));

		/* Inlined AIDenoiseStop(). +0x74: denoise enabled. */
		if (*(int *)(info + 0x74) != 0) {
			*(int *)(info + 0x74) = 0;
			ak_thread_sem_post((ak_sem_t *)(info + 0x78));
			ak_print(25, 3,
				 "[%s:%d] join AIDenoiseThread thread ...\n",
				 "AIDenoiseStop", 0xbc2);
			ak_thread_join(*(ak_pthread_t *)(info + 0x88));
			ak_print(25, 3, "[%s:%d] join AIDenoiseThread OK\n",
				 "AIDenoiseStop", 0xbc4);
			*(ak_pthread_t *)(info + 0x88) = 0;
			ak_thread_sem_destroy((ak_sem_t *)(info + 0x78));
		}

		ret = VqeAmpAiDeinit();
		if (ret == 0x19000010) {
			/*
			 * +0x08: echo handle. With no handle the 0x19000010
			 * from VqeAmpAiDeinit() is returned to the caller.
			 */
			if (*(int *)(info + 8) != 0) {
				int result = _SD_Echo_Close(*(int *)(info + 8));

				*(int *)(info + 8) = 0;
				ret = 0;
				if (result != 1) {
					ak_print(25, 1,
						 "[%s:%d] ERROR: _SD_Echo_Close ,AI s32VqeUserId = %d, s32Ret = %d\n",
						 "VqeAiClose", 0xd09, handle,
						 result);
					ret = -1;
				}
			}
		} else if (ret != 0) {
			ak_print(25, 1, "[%s:%d] ERROR: VqeAmpAiDeinit failed\n",
				 "VqeAiClose", 0xd10);
		}
		ak_mem_free(info);
		pstAiVqeInfoList[handle] = 0;
	}
	ak_thread_rwlock_unlock(&tVqeMux);
	return ret;
}

int VqeAoClose(unsigned int handle)
{
	uint8_t *info;
	int ret;

	ak_print(25, 3, "[%s:%d] entry...\n", "VqeAoClose", 0xd23);
	if (handle > 1) {
		ak_print(25, 1, "[%s:%d] ERROR: AO s32VqeUserId = %d\n",
			 "VqeAoClose", 0xd24, handle);
		return 0x101;
	}
	ak_thread_rwlock_wrlock(&tVqeMux);
	info = pstAoVqeInfoList[handle];
	if (info == 0) {
		ak_print(25, 1,
			 "[%s:%d] ERROR: AO s32VqeUserId = %d, no use\n",
			 "VqeAoClose", 0xd28, handle);
		ret = 0x19000005;
	} else {
		/* +0x30: AI user id running AEC against this AO, -1 if none. */
		if (*(int *)(info + 0x30) != -1)
			AecStop(*(int *)(info + 0x30), handle);
		ret = 0;
		if (*(int *)(info + 8) != 0) {
			int result = _SD_Echo_Close(*(int *)(info + 8));

			*(int *)(info + 8) = 0;
			if (result != 1) {
				ak_print(25, 1,
					 "[%s:%d] ERROR: _SD_Echo_Close ,AO s32VqeUserId = %d, s32Ret = %d\n",
					 "VqeAoClose", 0xd3c, handle, result);
				ret = -1;
			}
		}
		ak_mem_free(info);
		pstAoVqeInfoList[handle] = 0;
	}
	ak_thread_rwlock_unlock(&tVqeMux);
	ak_print(25, 3, "[%s:%d] exit..., s32Ret = %d\n", "VqeAoClose", 0xd48,
		 ret);
	return ret;
}

int VqeSetAiAec(unsigned int user_id, void *aec_attr)
{
	uint8_t *info;
	int ret;

	ak_print(25, 3, "[%s:%d] entry...\n", "VqeSetAiAec", 0xd55);
	if (aec_attr == 0) {
		ak_print(25, 1, "[%s:%d] ERROR: pstAecAttr is NULL pointer\n",
			 "VqeSetAiAec", 0xd58);
		return -1;
	}
	if (CheckAecParam(aec_attr) != 0) {
		ak_print(25, 1, "[%s:%d] ERROR: CheckAecParam failed\n",
			 "VqeSetAiAec", 0xd5d);
		return 0x101;
	}
	if (user_id > 7) {
		ak_print(25, 1, "[%s:%d] ERROR: AI s32VqeUserId = %d\n",
			 "VqeSetAiAec", 0xd60, user_id);
		return 0x101;
	}
	ak_thread_rwlock_rdlock(&tVqeMux);
	info = pstAiVqeInfoList[user_id];
	if (info == 0) {
		ak_print(25, 1,
			 "[%s:%d] pstAiVqeInfo is NULL! s32VqeUserId = %d\n",
			 "VqeSetAiAec", 0xd63, user_id);
		ret = 0x19000004;
		goto out;
	}
	/* +0x08 of the attributes is aec_enable. */
	if (*(int *)((uint8_t *)aec_attr + 8) == 1) {
		ret = EnableAec(user_id, info, aec_attr);
		if (ret != 0) {
			ak_print(25, 1, "[%s:%d] ERROR: EnableAec failed\n",
				 "VqeSetAiAec", 0xd68);
			goto out;
		}
	} else {
		ret = DisableAec(user_id, info);
		if (ret != 0) {
			ak_print(25, 1, "[%s:%d] ERROR: DisableAec failed\n",
				 "VqeSetAiAec", 0xd6e);
			goto out;
		}
	}
	UpdateDebugAecInfo(user_id, *(uint32_t *)(info + 0x68));
	ret = 0;
out:
	ak_thread_rwlock_unlock(&tVqeMux);
	ak_print(25, 3, "[%s:%d] exit..., s32Ret = %d\n", "VqeSetAiAec", 0xd76,
		 ret);
	return ret;
}

int VqeSetAiNr(uint32_t user_id, struct ak_audio_nr_attr *nr_attr)
{
	void *info;
	int result;

	if (CheckNrParam(nr_attr) != 0)
		return 0x101;
	if (user_id > 7) {
		ak_print(25, 1, "[%s:%d] ERROR: AI s32VqeUserId = %d\n",
			 "VqeSetAiNr", 0xd87, user_id);
		return 0x101;
	}
	ak_thread_rwlock_rdlock(&tVqeMux);
	info = pstAiVqeInfoList[user_id];
	if (info == 0) {
		ak_print(25, 1, "[%s:%d] pstAiVqeInfo is NULL! s32VqeUserId = %d\n",
			 "VqeSetAiNr", 0xd89, user_id);
		result = 0x19000004;
	} else {
		/*
		 * The stock code only logs a failed enable or disable: it
		 * still updates the debug info and returns 0.
		 */
		if (nr_attr->enable != 0) {
			if (NrEnable(0, *(int *)((uint8_t *)info + 8),
				     nr_attr->noise_suppress_db,
				     _SD_Echo_SetNrParam) != 0)
				ak_print(25, 1,
					 "[%s:%d] _SD_Echo_SetNrParam failed\n ",
					 "VqeSetAiNr", 0xd92);
		} else {
			if (NrDisable(0, *(int *)((uint8_t *)info + 8),
				      _SD_Echo_GetNrParam,
				      _SD_Echo_SetNrParam) != 0)
				ak_print(25, 1,
					 "[%s:%d] _SD_Echo_SetNrParam failed\n ",
					 "VqeSetAiNr", 0xd96);
		}
		UpdateDebugNearNrInfo(user_id, info);
		result = 0;
	}
	ak_thread_rwlock_unlock(&tVqeMux);
	return result;
}

int VqeGetAiNr(uint32_t user_id, void *output)
{
	void *info;
	int result;

	if (output == 0) {
		ak_print(25, 1, "[%s:%d] pstNrAttr is NULL\n",
			 "VqeGetAiNr", 0xdac);
		return 0x100;
	}
	if (user_id > 7) {
		ak_print(25, 1, "[%s:%d] ERROR: AI s32VqeUserId = %d\n",
			 "VqeGetAiNr", 0xdaf, user_id);
		return 0x101;
	}
	ak_thread_rwlock_rdlock(&tVqeMux);
	info = pstAiVqeInfoList[user_id];
	if (info == 0) {
		ak_print(25, 1, "[%s:%d] pstAiVqeInfo is NULL! s32VqeUserId = %d\n",
			 "VqeGetAiNr", 0xdb1, user_id);
		result = 0x19000004;
	} else {
		GetNrParam(0, *(int *)((uint8_t *)info + 8), output,
			   _SD_Echo_GetNrParam);
		result = 0;
	}
	ak_thread_rwlock_unlock(&tVqeMux);
	return result;
}

int VqeSetAiAgc(uint32_t user_id, struct ak_audio_agc_attr *agc_attr)
{
	void *info;
	int result;

	if (CheckAgcParam(agc_attr) != 0)
		return 0x101;
	if (user_id > 7) {
		ak_print(25, 1, "[%s:%d] ERROR: AI s32VqeUserId = %d\n",
			 "VqeSetAiAgc", 0xdc7, user_id);
		return 0x101;
	}
	ak_thread_rwlock_rdlock(&tVqeMux);
	info = pstAiVqeInfoList[user_id];
	if (info == 0) {
		ak_print(25, 1, "[%s:%d] pstAiVqeInfo is NULL! s32VqeUserId = %d\n",
			 "VqeSetAiAgc", 0xdc9, user_id);
		result = 0x19000004;
	} else {
		/*
		 * The stock code only logs a failed enable or disable: it
		 * still updates the debug info and returns 0.
		 */
		if (agc_attr->enable != 0) {
			if (AgcEnable(*(int *)((uint8_t *)info + 8),
				      agc_attr) != 0)
				ak_print(25, 1,
					 "[%s:%d] _SD_Echo_SetAgcParam failed\n ",
					 "VqeSetAiAgc", 0xdd2);
		} else {
			if (AgcDisable(*(int *)((uint8_t *)info + 8)) != 0)
				ak_print(25, 1,
					 "[%s:%d] _SD_Echo_SetAgcParam failed\n ",
					 "VqeSetAiAgc", 0xdd6);
		}
		UpdateDebugAgcInfo(user_id, info);
		result = 0;
	}
	ak_thread_rwlock_unlock(&tVqeMux);
	return result;
}

int VqeGetAiAgc(uint32_t user_id, struct ak_audio_agc_attr *agc_attr)
{
	void *info;
	int result;

	if (agc_attr == 0) {
		ak_print(25, 1, "[%s:%d] pstAgcAttr is NULL\n",
			 "VqeGetAiAgc", 0xded);
		return 0x100;
	}
	if (user_id > 7) {
		ak_print(25, 1, "[%s:%d] ERROR: AI s32VqeUserId = %d\n",
			 "VqeGetAiAgc", 0xdf0, user_id);
		return 0x101;
	}
	ak_thread_rwlock_rdlock(&tVqeMux);
	info = pstAiVqeInfoList[user_id];
	if (info == 0) {
		ak_print(25, 1, "[%s:%d] pstAiVqeInfo is NULL! s32VqeUserId = %d\n",
			 "VqeGetAiAgc", 0xdf2, user_id);
		result = 0x19000004;
	} else {
		/* The stock code ignores the result and always returns 0 here. */
		GetAgcParam(*(int *)((uint8_t *)info + 8), agc_attr);
		result = 0;
	}
	ak_thread_rwlock_unlock(&tVqeMux);
	return result;
}

int VqeGetAiAec(uint32_t user_id, void *output)
{
	void *info;
	int result;

	if (output == 0) {
		ak_print(25, 1, "[%s:%d] pstAecAttr is NULL\n",
			 "VqeGetAiAec", 0xe08);
		return 0x100;
	}
	if (user_id > 7) {
		ak_print(25, 1, "[%s:%d] ERROR: AI s32VqeUserId = %d\n",
			 "VqeGetAiAec", 0xe0c, user_id);
		return 0x101;
	}
	ak_thread_rwlock_rdlock(&tVqeMux);
	info = pstAiVqeInfoList[user_id];
	if (info == 0) {
		ak_print(25, 1, "[%s:%d] pstAiVqeInfo is NULL! s32VqeUserId = %d\n",
			 "VqeGetAiAec", 0xe0e, user_id);
		result = 0x19000004;
	} else {
		GetAecParam(info, output);
		result = 0;
	}
	ak_thread_rwlock_unlock(&tVqeMux);
	return result;
}

/*
 * dgain_adjust is stored at offset 0x70 of the AI VQE info. This function does
 * not call it; its type comes from the caller in libplat_ai, which passes
 * AiDGainAdjust().
 */
int VqeSetAiAslc(int vqe_id, struct ak_audio_aslc_attr *aslc_attr,
		 int (*dgain_adjust)(int dev_id, int direction))
{
	uint8_t *info;
	int result;

	if (aslc_attr == 0) {
		ak_print(25, 1, "[%s:%d] pstAslcAttr is NULL\n",
			 "VqeSetAiAslc", 0xe24);
		return 0x100;
	}
	if (CheckAslcParam((const uint32_t *)aslc_attr) != 0)
		return 0x101;
	if ((unsigned int)vqe_id > 7) {
		ak_print(25, 1, "[%s:%d] ERROR: AI s32VqeUserId = %d\n",
			 "VqeSetAiAslc", 0xe2e, vqe_id);
		return 0x101;
	}
	ak_thread_rwlock_rdlock(&tVqeMux);
	info = pstAiVqeInfoList[vqe_id];
	if (info == 0) {
		ak_print(25, 1, "[%s:%d] pstAiVqeInfo is NULL! s32VqeUserId = %d\n",
			 "VqeSetAiAslc", 0xe30, vqe_id);
		result = 0x19000004;
	} else {
		/* A failure of AslcEnable() is only logged: the callback is
		 * still stored and the function returns 0. */
		if (AslcEnable(0, *(int *)(info + 8), aslc_attr->limit,
			       aslc_attr->aslc_db,
			       _SD_Echo_SetNearVolumeParam) != 0)
			ak_print(25, 1, "[%s:%d] AslcEnable failed\n",
				 "VqeSetAiAslc", 0xe33);
		*(int (**)(int, int))(info + 0x70) = dgain_adjust;
		UpdateDebugNearAslcInfo(vqe_id, info);
		result = 0;
	}
	ak_thread_rwlock_unlock(&tVqeMux);
	return result;
}

int VqeGetAiAslc(int vqe_id, struct ak_audio_aslc_attr *aslc_attr)
{
	uint8_t *info;
	int result;

	if (aslc_attr == 0) {
		ak_print(25, 1, "[%s:%d] pstAslcAttr is NULL\n",
			 "VqeGetAiAslc", 0xe4a);
		return 0x100;
	}
	if ((unsigned int)vqe_id > 7) {
		ak_print(25, 1, "[%s:%d] ERROR: AI s32VqeUserId = %d\n",
			 "VqeGetAiAslc", 0xe4e, vqe_id);
		return 0x101;
	}
	ak_thread_rwlock_rdlock(&tVqeMux);
	info = pstAiVqeInfoList[vqe_id];
	if (info == 0) {
		ak_print(25, 1, "[%s:%d] pstAiVqeInfo is NULL! s32VqeUserId = %d\n",
			 "VqeGetAiAslc", 0xe50, vqe_id);
		result = 0x19000004;
	} else {
		result = GetAslcParam(0, *(int *)(info + 8),
				      (int *)&aslc_attr->limit,
				      (int *)&aslc_attr->aslc_db,
				      _SD_Echo_GetNearVolumeParam);
	}
	ak_thread_rwlock_unlock(&tVqeMux);
	return result;
}

int VqeSetAiEq(uint32_t user_id, struct ak_audio_eq_attr *attr)
{
	uint8_t *info;
	int result;

	if (CheckEqParam(attr) != 0)
		return 0x101;
	if (user_id > 7) {
		ak_print(25, 1, "[%s:%d] ERROR: AI s32VqeUserId = %d\n",
			 "VqeSetAiEq", 0xe68, user_id);
		return 0x101;
	}
	ak_thread_rwlock_rdlock(&tVqeMux);
	info = pstAiVqeInfoList[user_id];
	if (info == 0) {
		ak_print(25, 1, "[%s:%d] pstAiVqeInfo is NULL! s32VqeUserId = %d\n",
			 "VqeSetAiEq", 0xe6a, user_id);
		result = 0x19000004;
	} else {
		/* A failed enable/disable is only logged; 0 is returned. */
		if (attr->enable != 0) {
			if (EqEnable(0, *(int *)(info + 8), attr,
				     _SD_Echo_SetNearEqParam) != 0)
				ak_print(25, 1, "[%s:%d] eq_enable failed\n",
					 "VqeSetAiEq", 0xe6e);
		} else {
			if (EqDisable(0, *(int *)(info + 8),
				      _SD_Echo_GetNearEqParam,
				      _SD_Echo_SetNearEqParam) != 0)
				ak_print(25, 1, "[%s:%d] eq_enable failed\n",
					 "VqeSetAiEq", 0xe72);
		}
		UpdateDebugNearEqInfo(user_id, info);
		result = 0;
	}
	ak_thread_rwlock_unlock(&tVqeMux);
	return result;
}

/* stock: pstAiVqeInfoList is at .bss+0x8 and is indexed directly by user id
 * (address .bss+8+id*4), so this is pstAiVqeInfoList[user_id]. */
int VqeGetAiEq(uint32_t user_id, void *output)
{
	void *info;
	int result;

	if (output == 0) {
		ak_print(25, 1, "[%s:%d] pstEqAttr is NULL\n",
			 "VqeGetAiEq", 0xe89);
		return 0x100;
	}
	if (user_id > 7) {
		ak_print(25, 1, "[%s:%d] ERROR: AI s32VqeUserId = %d\n",
			 "VqeGetAiEq", 0xe8d, user_id);
		return 0x101;
	}
	ak_thread_rwlock_rdlock(&tVqeMux);
	info = pstAiVqeInfoList[user_id];
	if (info == 0) {
		ak_print(25, 1, "[%s:%d] pstAiVqeInfo is NULL! s32VqeUserId = %d\n",
			 "VqeGetAiEq", 0xe8f, user_id);
		result = 0x19000004;
	} else {
		GetEqParam(0, *(int *)((uint8_t *)info + 8), output,
			   _SD_Echo_GetNearEqParam);
		result = 0;
	}
	ak_thread_rwlock_unlock(&tVqeMux);
	return result;
}

int VqeSetAiHs(uint32_t user_id, struct ak_audio_hs_attr *hs_attr)
{
	uint8_t *info;
	int result;

	ak_print(25, 3, "[%s:%d] entry...\n", "VqeSetAiHs", 0xea2);
	if (CheckHsParam((const uint32_t *)hs_attr) != 0)
		return 0x101;
	if (user_id > 7) {
		ak_print(25, 1, "[%s:%d] ERROR: AI s32VqeUserId = %d\n",
			 "VqeSetAiHs", 0xea7, user_id);
		return 0x101;
	}
	ak_thread_rwlock_rdlock(&tVqeMux);
	info = pstAiVqeInfoList[user_id];
	if (info == 0) {
		ak_print(25, 1, "[%s:%d] pstAiVqeInfo is NULL! s32VqeUserId = %d\n",
			 "VqeSetAiHs", 0xea9, user_id);
		result = 0x19000004;
	} else {
		struct ak_audio_hs_attr current = { 0 };

		/* A failed enable/disable is only logged: the callback at
		 * info + 0x6c is still updated and 0 is returned. */
		if (hs_attr->enable != 0) {
			if (HsEnable(0, *(int *)(info + 8),
				     _SD_Echo_SetNearHowlingSuppressParam) != 0)
				ak_print(25, 1,
					 "[%s:%d] ai howling suppress enable failed\n ",
					 "VqeSetAiHs", 0xeac);
			*(HS_PROCESS_FUN *)(info + 0x6c) = hs_attr->hs_cb;
		} else {
			if (HsDisable(0, *(int *)(info + 8),
				      _SD_Echo_GetNearHowlingSuppressParam,
				      _SD_Echo_SetNearHowlingSuppressParam) != 0)
				ak_print(25, 1,
					 "[%s:%d] ai howling suppress failed\n ",
					 "VqeSetAiHs", 0xeb2);
			*(HS_PROCESS_FUN *)(info + 0x6c) = 0;
		}

		GetHsParam(0, *(int *)(info + 8), &current.enable,
			   _SD_Echo_GetNearHowlingSuppressParam);
		SetDbgStrInfo(0, user_id, "Hs---");
		SetDbgNumInfo(0, user_id, "HsEnable ", current.enable);
		result = 0;
	}
	ak_thread_rwlock_unlock(&tVqeMux);
	ak_print(25, 3, "[%s:%d] exit..., s32Ret = %d\n", "VqeSetAiHs", 0xebc,
		 result);
	return result;
}

int VqeGetAiHs(uint32_t user_id, struct ak_audio_hs_attr *hs_attr)
{
	uint8_t *info;
	int result;

	if (hs_attr == 0) {
		ak_print(25, 1, "[%s:%d] pstHsAttr is NULL\n",
			 "VqeGetAiHs", 0xecb);
		return 0x100;
	}
	if (user_id > 7) {
		ak_print(25, 1, "[%s:%d] ERROR: AI s32VqeUserId = %d\n",
			 "VqeGetAiHs", 0xece, user_id);
		return 0x101;
	}
	ak_thread_rwlock_rdlock(&tVqeMux);
	info = pstAiVqeInfoList[user_id];
	if (info == 0) {
		ak_print(25, 1, "[%s:%d] pstAiVqeInfo is NULL! s32VqeUserId = %d\n",
			 "VqeGetAiHs", 0xed0, user_id);
		result = 0x19000004;
	} else {
		/* Only the enable word (offset 4) is filled in; a failure
		 * inside GetHsParam() is not reported to the caller. */
		GetHsParam(0, *(int *)(info + 8), &hs_attr->enable,
			   _SD_Echo_GetNearHowlingSuppressParam);
		result = 0;
	}
	ak_thread_rwlock_unlock(&tVqeMux);
	return result;
}

int VqeSetAoNr(uint32_t user_id, struct ak_audio_nr_attr *attr)
{
	uint8_t *info;
	int result;

	/* CheckNrParam() also rejects a NULL attr. */
	if (CheckNrParam(attr) != 0)
		return 0x101;
	if (user_id > 1) {
		ak_print(25, 1, "[%s:%d] ERROR: AO s32VqeUserId = %d\n",
			 "VqeSetAoNr", 0xee8, user_id);
		return 0x101;
	}
	ak_thread_rwlock_rdlock(&tVqeMux);
	info = pstAoVqeInfoList[user_id];
	if (info == 0) {
		ak_print(25, 1, "[%s:%d] pstAoVqeInfo is NULL! s32VqeUserId = %d\n",
			 "VqeSetAoNr", 0xeea, user_id);
		result = 0x19000004;
	} else {
		/* A failure to enable or disable NR is only logged: the
		 * function still returns 0. */
		if (attr->enable != 0) {
			if (NrEnable(1, *(int *)(info + 8),
				     attr->noise_suppress_db,
				     _SD_Echo_SetFarNrParam) != 0)
				ak_print(25, 1, "[%s:%d] ao nr enable failed\n ",
					 "VqeSetAoNr", 0xeee);
		} else {
			if (NrDisable(1, *(int *)(info + 8),
				      _SD_Echo_GetFarNrParam,
				      _SD_Echo_SetFarNrParam) != 0)
				ak_print(25, 1, "[%s:%d] ao nr disable failed\n ",
					 "VqeSetAoNr", 0xef2);
		}
		UpdateDebugFarNrInfo(user_id, *(int *)(info + 8));
		result = 0;
	}
	ak_thread_rwlock_unlock(&tVqeMux);
	return result;
}

int VqeGetAoNr(uint32_t user_id, void *output)
{
	void *info;
	int result;

	if (output == 0) {
		ak_print(25, 1, "[%s:%d] pstNrAttr is NULL\n",
			 "VqeGetAoNr", 0xf08);
		return 0x100;
	}
	if (user_id > 1) {
		ak_print(25, 1, "[%s:%d] ERROR: AO s32VqeUserId = %d\n",
			 "VqeGetAoNr", 0xf0b, user_id);
		return 0x101;
	}
	ak_thread_rwlock_rdlock(&tVqeMux);
	info = pstAoVqeInfoList[user_id];
	if (info == 0) {
		ak_print(25, 1, "[%s:%d] pstAoVqeInfo is NULL! s32VqeUserId = %d\n",
			 "VqeGetAoNr", 0xf0d, user_id);
		result = 0x19000004;
	} else {
		GetNrParam(1, *(int *)((uint8_t *)info + 8), output,
			   _SD_Echo_GetFarNrParam);
		result = 0;
	}
	ak_thread_rwlock_unlock(&tVqeMux);
	return result;
}

int VqeSetAoEq(uint32_t user_id, struct ak_audio_eq_attr *attr)
{
	uint8_t *info;
	int result;

	/* CheckEqParam() also rejects a NULL attr. */
	if (CheckEqParam(attr) != 0)
		return 0x101;
	if (user_id > 1) {
		ak_print(25, 1, "[%s:%d] ERROR: AO s32VqeUserId = %d\n",
			 "VqeSetAoEq", 0xf23, user_id);
		return 0x101;
	}
	ak_thread_rwlock_rdlock(&tVqeMux);
	info = pstAoVqeInfoList[user_id];
	if (info == 0) {
		ak_print(25, 1, "[%s:%d] pstAoVqeInfo is NULL! s32VqeUserId = %d\n",
			 "VqeSetAoEq", 0xf25, user_id);
		result = 0x19000004;
	} else {
		/* A failed enable/disable is only logged; 0 is returned. Both
		 * cases print the same "eq_enable failed" message. */
		if (attr->enable != 0) {
			if (EqEnable(1, *(int *)(info + 8), attr,
				     _SD_Echo_SetFarEqParam) != 0)
				ak_print(25, 1, "[%s:%d] eq_enable failed\n",
					 "VqeSetAoEq", 0xf29);
		} else {
			if (EqDisable(1, *(int *)(info + 8),
				      _SD_Echo_GetFarEqParam,
				      _SD_Echo_SetFarEqParam) != 0)
				ak_print(25, 1, "[%s:%d] eq_enable failed\n",
					 "VqeSetAoEq", 0xf2d);
		}
		UpdateDebugFarEqInfo(user_id, *(int *)(info + 8));
		result = 0;
	}
	ak_thread_rwlock_unlock(&tVqeMux);
	return result;
}

int VqeGetAoEq(uint32_t user_id, void *output)
{
	void *info;
	int result;

	if (output == 0) {
		ak_print(25, 1, "[%s:%d] pstEqAttr is NULL\n",
			 "VqeGetAoEq", 0xf43);
		return 0x100;
	}
	if (user_id > 1) {
		ak_print(25, 1, "[%s:%d] ERROR: AO s32VqeUserId = %d\n",
			 "VqeGetAoEq", 0xf46, user_id);
		return 0x101;
	}
	ak_thread_rwlock_rdlock(&tVqeMux);
	info = pstAoVqeInfoList[user_id];
	if (info == 0) {
		ak_print(25, 1, "[%s:%d] pstAoVqeInfo is NULL! s32VqeUserId = %d\n",
			 "VqeGetAoEq", 0xf48, user_id);
		result = 0x19000004;
	} else {
		GetEqParam(1, *(int *)((uint8_t *)info + 8), output,
			   _SD_Echo_GetFarEqParam);
		result = 0;
	}
	ak_thread_rwlock_unlock(&tVqeMux);
	return result;
}

/*
 * param[0] is the limit and param[1] the gain in dB, as CheckAslcParam()
 * names them.
 *
 * A failed AslcEnable() is only logged. When an AI user is bound to this AO
 * user for AEC, the new limit goes into its AEC parameters and AEC is
 * restarted; an AecStart() failure there does make the function fail.
 */
int VqeSetAoAslc(uint32_t user_id, int *param)
{
	uint8_t *info;
	int ai_user_id;
	int ret;

	ak_print(25, 3, "[%s:%d] entry...\n", "VqeSetAoAslc", 0xf5a);
	if (param == 0) {
		ak_print(25, 1, "[%s:%d] data is NULL\n", "VqeSetAoAslc",
			 0xf5d);
		return 0x100;
	}
	if (user_id > 1) {
		ak_print(25, 1, "[%s:%d] ERROR: AO s32VqeUserId = %d\n",
			 "VqeSetAoAslc", 0xf60, user_id);
		return 0x101;
	}
	if (CheckAslcParam((const uint32_t *)param) != 0)
		return 0x101;

	ak_thread_rwlock_rdlock(&tVqeMux);
	info = pstAoVqeInfoList[user_id];
	if (info == 0) {
		ak_print(25, 1,
			 "[%s:%d] pstAoVqeInfo is NULL! s32VqeUserId = %d\n",
			 "VqeSetAoAslc", 0xf66, user_id);
		ret = 0x19000004;
		goto unlock;
	}

	if (AslcEnable(1, *(int *)(info + 8), param[0], param[1],
		       _SD_Echo_SetFarVolumeParam) != 0)
		ak_print(25, 1, "[%s:%d] AslcEnable failed\n", "VqeSetAoAslc",
			 0xf69);
	UpdateDebugFarAslcInfo(user_id, *(int *)(info + 8));

	/* +0x30: AI user bound by AecStart(), -1 when there is none. */
	ai_user_id = *(int *)(info + 0x30);
	ret = 0;
	if (ai_user_id != -1) {
		/* +0x34 lies in the AEC parameters, which start at +0x28. */
		*(int *)((uint8_t *)pstAiVqeInfoList[ai_user_id] + 0x34) =
			param[0];
		if (AecStart(ai_user_id, user_id) != 0) {
			AecStop(*(int *)(info + 0x30), user_id);
			/* The message names the wrong function, as in stock. */
			ak_print(25, 1,
				 "[%s:%d] _SD_Echo_SetAecParam failed\n ",
				 "VqeSetAoAslc", 0xf73);
			ret = 0x19000006;
		} else {
			UpdateDebugAecInfo(*(int *)(info + 0x30), user_id);
		}
	}

unlock:
	ak_thread_rwlock_unlock(&tVqeMux);
	ak_print(25, 3, "[%s:%d] exit..., s32Ret = %d\n", "VqeSetAoAslc",
		 0xf7d, ret);
	return ret;
}

/*
 * aslc_attr has the layout of struct ak_audio_aslc_attr: [0] is limit, [1] is
 * aslc_db. It is an int pointer to match the declarations in libplat_ao. The
 * crc field at [2] is not written.
 */
int VqeGetAoAslc(unsigned int user_id, int *aslc_attr)
{
	void *info;
	int result;

	if (aslc_attr == 0) {
		ak_print(25, 1, "[%s:%d] aslc_attr is NULL\n",
			 "VqeGetAoAslc", 0xf8c);
		return 0x100;
	}
	if (user_id > 1) {
		ak_print(25, 1, "[%s:%d] ERROR: AO s32VqeUserId = %d\n",
			 "VqeGetAoAslc", 0xf8f, user_id);
		return 0x101;
	}
	ak_thread_rwlock_rdlock(&tVqeMux);
	info = pstAoVqeInfoList[user_id];
	if (info == 0) {
		ak_print(25, 1, "[%s:%d] pstAoVqeInfo is NULL! s32VqeUserId = %d\n",
			 "VqeGetAoAslc", 0xf91, user_id);
		result = 0x19000004;
	} else {
		result = GetAslcParam(1, *(int *)((uint8_t *)info + 8),
				      &aslc_attr[0], &aslc_attr[1],
				      _SD_Echo_GetFarVolumeParam);
	}
	ak_thread_rwlock_unlock(&tVqeMux);
	return result;
}

int VqeSendAdc(unsigned int user_id, void *data, int data_len,
	       uint64_t timestamp)
{
	uint8_t *info;
	int result;

	if (data == 0) {
		ak_print(25, 1, "[%s:%d] data is NULL\n", "VqeSendAdc", 0xfab);
		return 0x100;
	}
	if (data_len == 0) {
		ak_print(25, 1, "[%s:%d] data_len is 0\n", "VqeSendAdc", 0xfaf);
		return 0x101;
	}
	if (user_id > 7) {
		ak_print(25, 1, "[%s:%d] ERROR: AI s32VqeUserId = %d\n",
			 "VqeSendAdc", 0xfb2, user_id);
		return 0x101;
	}
	ak_thread_rwlock_rdlock(&tVqeMux);
	info = pstAiVqeInfoList[user_id];
	if (info == 0) {
		ak_print(25, 1, "[%s:%d] pstAiVqeInfo is NULL! s32VqeUserId = %d\n",
			 "VqeSendAdc", 0xfb4, user_id);
		result = 0x19000004;
	} else {
		result = VqeAmpAiSendData(data, data_len, timestamp);
		if (result == 0x19000010) {
			int sent;

			sent = _SD_Echo_FillAdcStream(*(void **)(info + 8),
						      data, data_len,
						      timestamp, 1);
			result = data_len != sent;
			if (data_len != sent) {
				if (print_count_10523 <= 100) {
					print_count_10523 += result;
				} else {
					int remain;

					remain = _SD_Echo_GetResult(
						*(void **)(info + 8), 0, 0, 0, 1);
					ak_print(25, 2,
						 "[%s:%d] _SD_Echo_FillAdcStream has %d %d byte data need to send\n",
						 "VqeSendAdc", 0xfbf,
						 data_len - sent, sent);
					ak_print(25, 2,
						 "[%s:%d] near jitterBuf remain %d , jitterBuf size %d \n",
						 "VqeSendAdc", 0xfc1, remain,
						 *(int *)(info + 0x58));
					print_count_10523 = 1;
				}
				/*
				 * The stock code passes the constant 0x1900000b
				 * as s32Ret and then returns 0.
				 */
				ak_print(25, 2,
					 "[%s:%d] send_res = %d, u32DataLen = %d, s32Ret=%d\n",
					 "VqeSendAdc", 0xfc7, sent, data_len,
					 0x1900000b);
				result = 0;
			}
		} else if (result != 0) {
			ak_print(25, 1, "[%s:%d] ERROR: VqeAmpAiSendData failed!\n",
				 "VqeSendAdc", 0xfcb);
		}
	}
	ak_thread_rwlock_unlock(&tVqeMux);
	return result;
}

/*
 * Offsets into info:
 *   0x08 echo handle
 */
int VqeGetAdc(uint32_t user_id, uint8_t *data_out, int out_buf_len,
	      int *out_len, uint64_t *ts)
{
	uint8_t *info;
	int result;

	if (data_out == 0 || out_buf_len == 0) {
		ak_print(25, 1, "[%s:%d] pu8DataOut is %p, s32OutBufLen =%d\n",
			 "VqeGetAdc", 0xfe3, data_out, out_buf_len);
		return 0x100;
	}
	if (user_id > 7) {
		ak_print(25, 1, "[%s:%d] ERROR: AI s32VqeUserId = %d\n",
			 "VqeGetAdc", 0xfe8, user_id);
		return 0x101;
	}
	ak_thread_rwlock_rdlock(&tVqeMux);
	info = pstAiVqeInfoList[user_id];
	if (info == 0) {
		ak_print(25, 1, "[%s:%d] pstAiVqeInfo is NULL! s32VqeUserId = %d\n",
			 "VqeGetAdc", 0xfea, user_id);
		result = 0x19000004;
	} else {
		result = VqeAmpAiGetData(data_out, out_len, ts, out_buf_len);
		/* 0x19000010: no remote handler, take the data from the local echo library. */
		if (result == 0x19000010) {
			void *echo = *(void **)(info + 8);

			if (echo == 0) {
				ak_print(25, 1,
					 "[%s:%d] pstAiVqeInfo->pvEchoNearHandle is NULL \n",
					 "VqeGetAdc", 0xfef);
				result = 0x19000001;
			} else {
				int len = _SD_Echo_GetResult(echo, data_out,
							     out_buf_len, ts, 1);

				if (len == 0) {
					*out_len = 0;
					ak_print(25, 5, "[%s:%d] vqe get no data \n",
						 "VqeGetAdc", 0xff9);
					result = 0;
				} else if (len < 0) {
					*out_len = 0;
					ak_print(25, 2,
						 "[%s:%d] vqe get result error \n",
						 "VqeGetAdc", 0xffc);
					result = 0x19000006;
				} else {
					*out_len = len;
					result = 0;
				}
			}
		} else if (result != 0) {
			ak_print(25, 1, "[%s:%d] ERROR: VqeAmpAiGetData faileed\n",
				 "VqeGetAdc", 0x1003);
		}
	}
	ak_thread_rwlock_unlock(&tVqeMux);
	return result;
}

int VqeSendFarPcm(unsigned int handle, unsigned char *data, int len, int *sent)
{
	uint8_t *info;
	int result;

	if (data == 0 || len == 0) {
		ak_print(25, 1, "[%s:%d] pu8Data is %p, s32DataLen =%d\n",
			 "VqeSendFarPcm", 0x101b, data, len);
		return 0x100;
	}
	if (handle > 1) {
		ak_print(25, 1, "[%s:%d] ERROR: AO s32VqeUserId = %d\n",
			 "VqeSendFarPcm", 0x101e, handle);
		return 0x101;
	}
	ak_thread_rwlock_rdlock(&tVqeMux);
	info = pstAoVqeInfoList[handle];
	if (info == 0) {
		ak_print(25, 1, "[%s:%d] pstAoVqeInfo is NULL! s32VqeUserId = %d\n",
			 "VqeSendFarPcm", 0x1020, handle);
		result = 0x19000004;
	} else {
		struct ak_timeval tv = { 0, 0 };

		ak_get_ostime(&tv);
		/* Timestamp in microseconds since boot. */
		result = VqeAmpAoSendData(data, len,
					  (unsigned long long)tv.sec * 1000000 +
					  tv.usec);
		if (result == 0x19000010) {
			/* No amp path: feed the local echo library. */
			*sent = _SD_Echo_FillFarStream(*(void **)(info + 8),
						       data, len, 0, 1);
			if (len == *sent) {
				result = 0;
			} else {
				ak_print(25, 5,
					 "[%s:%d] _SD_Echo_Process has %d byte data need to send\n",
					 "VqeSendFarPcm", 0x102b, len - *sent);
				result = 0x1900000b;
			}
		} else if (result == 0) {
			*sent = len;
		} else {
			ak_print(25, 1, "[%s:%d] ERROR: VqeAmpAoSendData failed!\n",
				 "VqeSendFarPcm", 0x1034);
		}
	}
	ak_thread_rwlock_unlock(&tVqeMux);
	return result;
}

int VqeGetDac(unsigned int handle, void *data, int data_len, int *out_len)
{
	uint8_t *info;
	int result;

	if (data == 0 || data_len == 0) {
		ak_print(25, 1, "[%s:%d] pu8DataOut is %p, u32OutBufLen =%d\n",
			 "VqeGetDac", 0x104e, data, data_len);
		return 0x100;
	}
	if (out_len == 0) {
		ak_print(25, 1, "[%s:%d] ps32OutLen is NULL\n",
			 "VqeGetDac", 0x1053);
		return 0x100;
	}
	if (handle > 1) {
		ak_print(25, 1, "[%s:%d] ERROR: AO s32VqeUserId = %d\n",
			 "VqeGetDac", 0x1057, handle);
		return 0x101;
	}
	ak_thread_rwlock_rdlock(&tVqeMux);
	info = pstAoVqeInfoList[handle];
	if (info == 0) {
		ak_print(25, 1, "[%s:%d] pstAoVqeInfo is NULL! s32VqeUserId = %d\n",
			 "VqeGetDac", 0x105a, handle);
		result = 0x19000004;
	} else {
		uint64_t timestamp = 0;

		result = VqeAmpAoGetData(data, out_len, &timestamp, data_len);
		if (result == 0x19000010) {
			int len;

			len = _SD_Echo_GetDacStream(*(void **)(info + 8), data,
						    data_len, &timestamp, 0);
			if (len == 0) {
				*out_len = 0;
				ak_print(25, 5, "[%s:%d] vqe get no data \n",
					 "VqeGetDac", 0x1064);
				result = 0;
			} else if (len < 0) {
				*out_len = 0;
				ak_print(25, 2, "[%s:%d] vqe get DacStream error \n",
					 "VqeGetDac", 0x1067);
				result = 0x19000006;
			} else {
				*out_len = len;
				result = 0;
			}
		} else if (result != 0) {
			ak_print(25, 1, "[%s:%d] ERROR: VqeAmpAoGetData failed!\n",
				 "VqeGetDac", 0x106e);
		}
		ak_print(25, 5, "[%s:%d] ******ps32OutLen=%d\n",
			 "VqeGetDac", 0x1070, *out_len);
	}
	ak_thread_rwlock_unlock(&tVqeMux);
	return result;
}

/*
 * direction: 0 for AI, anything else for AO.
 *
 * With no open user, the flag goes to s32AecAiEnable or s32AecAoEnable. An
 * open user gets four words in its info block: the enable flag, the user id
 * and copies of the first two words of the block (device and channel id).
 * They start at +0x3c for AI and at +0x0c for AO.
 */
int VqeEnableDump(int direction, uint32_t user_id, int enable)
{
	int *info;

	ak_thread_rwlock_wrlock(&tVqeMux);
	if (direction == 0) {
		if (user_id > 7)
			info = (int *)GetAiVqeUserHandle(user_id);
		else
			info = pstAiVqeInfoList[user_id];

		if (info == 0) {
			s32AecAiEnable = enable;
		} else if (info[0x3c / 4] != enable) {
			info[0x3c / 4] = enable;
			info[0x40 / 4] = user_id;
			info[0x44 / 4] = info[0];
			info[0x48 / 4] = info[1];
		}
	} else {
		/*
		 * Vendor bug: the limit is 2, but pstAoVqeInfoList has two
		 * entries. Stock reads the word after the list for id 2, which
		 * is the print_count static of VqeSendAdc(), as a pointer.
		 */
		if (user_id > 2)
			info = (int *)GetAoVqeUserHandle(user_id);
		else if (user_id == 2)
			info = (int *)print_count_10523;
		else
			info = pstAoVqeInfoList[user_id];

		if (info == 0) {
			s32AecAoEnable = enable;
		} else if (info[0x0c / 4] != enable) {
			info[0x0c / 4] = enable;
			info[0x10 / 4] = user_id;
			info[0x14 / 4] = info[0];
			info[0x18 / 4] = info[1];
		}
	}
	ak_thread_rwlock_unlock(&tVqeMux);
	ak_print(25, 3, "[%s:%d] NOTE: Dump %d\n", "VqeEnableDump", 0x10bd,
		 enable);
	return 0;
}

/*
 * Opens an AI (near) path of the voice quality library.
 *
 * filter_mode receives 2 for the microphone array, 1 for "aec_frame", else 0.
 * mic_num and src_cnt are the microphone number and the source count of the
 * AI device (+8 and +0x30 of the device record in ak_ai_start_capture()).
 *
 * AI info block (0x98 bytes): +0x00 device id, +0x04 channel id, +0x08 echo
 * handle, +0x0c AEC enable, +0x20 DMA period count, +0x24 thread priority,
 * +0x3c dump words (see VqeEnableDump()), +0x4c copy of attr, +0x58 jitter
 * buffer length, +0x5c filter mode, +0x68 AO user id of the AEC, -1 if none,
 * +0x74 AI denoise enable.
 *
 * 0x19000010 from a VqeAmp*() call means that no rpmsg backend is registered;
 * the library is then used in this process.
 *
 * CheckParamInAiVqeOpen() and AiOpenEchoLib() are inlined in stock; the
 * messages keep their names.
 *
 * Uncertain: the members of echo_in are named from the debug titles, the
 * "echo_in.m_mode" message and the callbacks stored in them. The SDK has no
 * definition of the structure; the field_* members are only ever zeroed here.
 */
int VqeAiOpen(int dev_id, int chn_id, struct ak_audio_data_attr *attr,
	      unsigned int actual_rate, char *conf_file, int *filter_mode,
	      int *user_id, int mic_num, int src_cnt, int *dma_attr,
	      int sync_comp)
{
	struct {
		const char *version;			/* 0x00 */
		void *(*cb_alloc)(unsigned int);	/* 0x04 */
		int (*cb_free)(void *);			/* 0x08 */
		void (*cb_print)(const char *, ...);	/* 0x0c */
		uint32_t field_10;
		void (*cb_notify)(int, void *, void *, unsigned char);
		void (*cb_dump)(int, int, int, char *, int *);
		void *cb_notify_param;			/* 0x1c */
		void *cb_dump_param;			/* 0x20 */
		uint8_t path_id;			/* 0x24 */
		uint16_t m_mode;			/* 0x26 */
		int sample_rate;			/* 0x28 */
		uint16_t channels;			/* 0x2c */
		uint16_t sample_bits;			/* 0x2e */
		uint32_t field_30;
		unsigned int hw_sample_rate;		/* 0x34 */
		int jitter_buf_len;			/* 0x38 */
		uint16_t synced_inputs;			/* 0x3c */
		uint16_t sync_buf_len;			/* 0x3e */
		int sync_compensate;			/* 0x40 */
	} echo_in;
	uint32_t aec_attr[8];	/* 32-byte AEC attributes, see EnableAec() */
	char version[128];
	unsigned int version_size;
	uint8_t *info;
	void *factory = NULL;
	int echo_handle = 0;
	int sample_rate;
	int slot;
	int ret;

	memset(aec_attr, 0, sizeof(aec_attr));
	memset(version, 0, sizeof(version));
	SetCallBackFuns();
	ak_set_debug_str_info(25, DBG_TYPE_STAT, "vqe_version",
			      VqeVersion);
	ak_set_debug_str_info(25, DBG_TYPE_STAT, "filter_version",
			      _SD_GetAudioFilterVersionInfo());

	/* CheckParamInAiVqeOpen() */
	if (attr == NULL) {
		ak_print(25, 3, "[%s:%d] ERROR: pstAiAttr is NULL",
			 "CheckParamInAiVqeOpen", 0x87e);
		return 0x100;
	}
	if (filter_mode == NULL) {
		ak_print(25, 3, "[%s:%d] ERROR: ps32FilterMode is NULL",
			 "CheckParamInAiVqeOpen", 0x882);
		return 0x100;
	}
	if (user_id == NULL) {
		ak_print(25, 3, "[%s:%d] ERROR: s32VqeUserId is NULL",
			 "CheckParamInAiVqeOpen", 0x886);
		return 0x100;
	}

	info = ak_mem_alloc_(25, 0x98, "VqeAiOpen",
			     (long)ak_get_os_timestamp());
	if (info == NULL) {
		ak_print(25, 1, "[%s:%d] ERROR: malloc pstAiVqeInfo failed\n",
			 "VqeAiOpen", 0xbfa);
		return 0x102;
	}
	memset(info, 0, 0x98);
	*(int *)(info + 0x68) = -1;
	*(int *)info = dev_id;
	*(int *)(info + 4) = chn_id;

	/* AiOpenEchoLib() */
	memset(&echo_in, 0, sizeof(echo_in));
	sample_rate = attr->sample_rate;
	echo_in.version = "AudioFilter Version V2.03.08";
	echo_in.cb_alloc = FilterAlloc;
	echo_in.cb_free = ak_mem_free;
	echo_in.cb_print = EchoPrintCb;
	echo_in.cb_notify = VqeNotify;
	echo_in.cb_dump = DumpFile;
	echo_in.cb_notify_param = info;
	echo_in.cb_dump_param = info + 0x3c;
	echo_in.path_id = *(int *)(info + 4);
	echo_in.sample_rate = sample_rate;
	echo_in.channels = attr->channel_num;
	echo_in.sample_bits = 16;	/* attr->sample_bits is not used */
	echo_in.hw_sample_rate = actual_rate;
	if (sample_rate < 16000)
		echo_in.jitter_buf_len = 0x2000;
	else if (sample_rate < 32000)
		echo_in.jitter_buf_len = 0x4000;
	else
		echo_in.jitter_buf_len = 0x8000;
	echo_in.synced_inputs = 0;
	echo_in.sync_buf_len = 0x5000;
	echo_in.sync_compensate = sync_comp != 0 ? sync_comp : 0xaa;

	if (conf_file != NULL) {
		/* The section name follows the 256-byte file name. */
		factory = AiGetConfKey(conf_file, conf_file + 0x100,
				       (int *)(info + 0xc), filter_mode, NULL,
				       0, (int *)(info + 0x74));
		if (factory == NULL) {
			ak_print(25, 1, "[%s:%d] AiGetConfKey error\n",
				 "AiOpenEchoLib", 0xaae);
			goto echo_done;
		}
	}
	/* Without a configuration file *filter_mode is not looked at. */
	if (conf_file != NULL && *filter_mode == 1) {
		echo_in.m_mode = 0x20;
	} else if (conf_file != NULL && *filter_mode == 2) {
		echo_in.m_mode = 0x77;
		if (mic_num <= 1) {
			/* Vendor bug: factory is not destroyed here. */
			ak_print(25, 1,
				 "[%s:%d] ERROR: mic array mode, but mic number= %d\n",
				 "AiOpenEchoLib", 0xabb, mic_num);
			goto echo_done;
		}
	} else {
		*filter_mode = 0;
		echo_in.m_mode = 0x37;
		if (src_cnt == 1 && echo_in.channels == 1)
			echo_in.channels = mic_num;
	}
	ak_print(25, 3, "[%s:%d] Notice: AI echo_in.m_mode = 0x%x\n",
		 "AiOpenEchoLib", 0xac9, echo_in.m_mode);

	if (echo_in.m_mode == 0x77 && echo_in.sample_rate != 8000 &&
	    echo_in.sample_rate != 16000) {
		/* Vendor bug: factory is not destroyed here. */
		ak_print(25, 1,
			 "[%s:%d] ERROR: mic array only support 8K or 16K,not support %d\n",
			 "AiOpenEchoLib", 0xacf, echo_in.sample_rate);
		goto echo_done;
	}
	if (echo_in.m_mode != 0x20) {
		_SD_AEC_login(NULL);
		_SD_ASLC_login(NULL);
		_SD_EQ_login(NULL);
		_SD_NR_login(NULL);
		_SD_PcmBuf_login(NULL);
		_SD_HowlingSuppression2_login(NULL);
	}

	ret = VqeAmpAiInit(&echo_in);
	if (ret == 0x19000010) {
		echo_handle = _SD_Echo_Open(&echo_in);
		if (echo_handle == 0) {
			ak_print(25, 1, "[%s:%d] open echo lib error\n",
				 "AiOpenEchoLib", 0xae7);
			if (factory != NULL)
				SD_ParamFactory_Destroy(factory);
			goto echo_done;
		}
		if (conf_file != NULL && factory != NULL &&
		    _SD_Echo_SetNearPathParam(echo_handle, factory) != 1) {
			_SD_Echo_Close(echo_handle);
			SD_ParamFactory_Destroy(factory);
			ak_print(25, 1,
				 "[%s:%d] ERROR: _SD_Echo_SetNearPathParam\n",
				 "AiOpenEchoLib", 0xaf6);
			echo_handle = 0;
			goto echo_done;
		}
		/* Vendor bug: the two branches below leak factory. */
		if (factory != NULL)
			SD_ParamFactory_Destroy(factory);
	} else if (ret == 0) {
		ak_print(25, 4, "[%s:%d] VqeAmpAiInit SUCCESS!\n",
			 "AiOpenEchoLib", 0xb00);
	} else {
		/* Only logged; the open goes on without an echo handle. */
		ak_print(25, 1, "[%s:%d] ERROR: VqeAmpAiInit failed!\n",
			 "AiOpenEchoLib", 0xafe);
	}

	ak_set_debug_num_info(25, DBG_TYPE_STAT, "NearJitterBufLen ",
			      echo_in.jitter_buf_len);
	ak_set_debug_num_info(25, DBG_TYPE_STAT, "NearSampleRate ",
			      attr->sample_rate);
	ak_set_debug_num_info(25, DBG_TYPE_STAT, "NearHwSampleRate ",
			      echo_in.hw_sample_rate);
	ak_set_debug_num_info(25, DBG_TYPE_STAT, "NearSoundMode ",
			      attr->channel_num);
	ak_set_debug_num_info(25, DBG_TYPE_STAT, "NearSampleBits ",
			      attr->sample_bits);
	ak_set_debug_num_info(25, DBG_TYPE_STAT, "NearSyncedInputs ",
			      echo_in.synced_inputs);
	ak_set_debug_num_info(25, DBG_TYPE_STAT, "NearSyncBufLen ",
			      echo_in.sync_buf_len);
	ak_set_debug_num_info(25, DBG_TYPE_STAT, "NearSyncCompensate ",
			      echo_in.sync_compensate);

echo_done:
	*(int *)(info + 8) = echo_handle;

	version_size = sizeof(version);
	/* Command 0x7d is AK_AMP_CMD_ECHO_GET_VERSION. */
	ret = VqeAmpGetParam(0, 0x7d, version, &version_size);
	if (ret == 0x19000010) {
		if (*(int *)(info + 8) == 0) {
			ak_print(25, 1,
				 "[%s:%d] ERROR: pvEchoNearHandle NULL\n",
				 "VqeAiOpen", 0xc0b);
			ak_mem_free(info);
			return 0x1900000d;
		}
	} else if (ret != 0) {
		/* Vendor bug: info and the opened backend are leaked here. */
		ak_print(25, 1, "[%s:%d] ERROR: VqeAmpWriteData failed!\n",
			 "VqeAiOpen", 0xc14);
		return ret;
	} else {
		ak_print(25, 3, "[%s:%d] filter version: %s\n",
			 "VqeAiOpen", 0xc12, version);
	}

	*(int *)(info + 0x20) = dma_attr[0];
	*(int *)(info + 0x24) = dma_attr[1];
	*(int *)(info + 0x5c) = *filter_mode;
	memcpy(info + 0x4c, attr, 0xc);
	sample_rate = attr->sample_rate;
	if (sample_rate < 16000)
		*(int *)(info + 0x58) = 0x2000;
	else if (sample_rate < 32000)
		*(int *)(info + 0x58) = 0x4000;
	else
		*(int *)(info + 0x58) = 0x8000;

	ak_thread_rwlock_wrlock(&tVqeMux);
	for (slot = 0; slot != 8; slot++) {
		if (pstAiVqeInfoList[slot] == NULL)
			break;
	}
	if (slot == 8) {
		ak_print(25, 1,
			 "[%s:%d] ERROR: s32AiDevId = %d, s32AiChnId = %d ,            no extra id\n",
			 "VqeAiOpen", 0xc23, dev_id, chn_id);
		/*
		 * Vendor bug: the clean-up below then shuts down the backend
		 * and clears entry 0, which belongs to another user.
		 */
		slot = 0;
		goto fail;
	}
	pstAiVqeInfoList[slot] = info;
	*user_id = slot;

	if (*(int *)(info + 0xc) != 0) {
		/* A GetAecParam() failure is ignored; aec_attr stays zeroed. */
		GetAecParam(info, aec_attr);
		aec_attr[2] = *(uint32_t *)(info + 0xc);
		if (EnableAec(slot, info, aec_attr) != 0) {
			ak_print(25, 1, "[%s:%d] ERROR: EnableAec Failed\n",
				 "VqeAiOpen", 0xc30);
			goto fail;
		}
	}
	if (*(int *)(info + 0x74) != 0 && AIDenoiseStart(info) != 0) {
		/* Vendor bug: an AEC started above is not stopped. */
		ak_print(25, 1, "[%s:%d] ERROR: Enable AI Denoise Failed\n",
			 "VqeAiOpen", 0xc37);
		goto fail;
	}

	UpdateDebugNearInfo(slot, info);
	ak_thread_rwlock_unlock(&tVqeMux);
	ak_print(25, 3,
		 "[%s:%d] Notice: exit, ps32VqeUserId = %d, EchoNearHandle = %p\n",
		 "VqeAiOpen", 0xc3f, *user_id, (void *)*(int *)(info + 8));
	if (s32AecAiEnable != 0)
		return VqeEnableDump(0, slot, s32AecAiEnable);
	return 0;

fail:
	/*
	 * Vendor bug: the result of the clean-up is returned, not the error
	 * that led here, so a failed open can return 0 (with *user_id -1).
	 */
	ret = VqeAmpAiDeinit();
	if (ret == 0x19000010) {
		if (*(int *)(info + 8) != 0) {
			_SD_Echo_Close(*(int *)(info + 8));
			*(int *)(info + 8) = 0;
		}
	} else if (ret != 0) {
		ak_print(25, 1, "[%s:%d] ERROR: VqeAmpAiDenit failed!\n",
			 "VqeAiOpen", 0xc4d);
	}
	ak_mem_free(info);
	pstAiVqeInfoList[slot] = NULL;
	*user_id = -1;
	ak_thread_rwlock_unlock(&tVqeMux);
	return ret;
}

/*
 * Opens the AO (far) path of the voice quality library.
 *
 * AO info block (0x40 bytes): +0x00 device id, +0x04 channel id, +0x08 echo
 * handle, +0x0c dump words (see VqeEnableDump()), +0x1c copy of attr, +0x28
 * jitter buffer length, +0x2c filter mode, +0x30 AI user id of the AEC, -1 if
 * none, +0x34 DMA period count, +0x38 thread priority.
 * AI info block: +0x0c AEC enable, +0x60 AO device id, +0x64 AO channel id.
 *
 * 0x19000010 from a VqeAmp*() call means that no rpmsg backend is registered;
 * the library is then used in this process.
 *
 * CheckParamInAoVqeOpen(), AoOpenEchoLib() and AoGetAiUserIdAboutAec() are
 * inlined in stock; the messages keep their names.
 *
 * Uncertain: the members of echo_in are named from the debug titles, the
 * "echo_in.m_mode" message and the callbacks stored in them. The SDK has no
 * definition of the structure; the field_* members are only ever zeroed here.
 */
int VqeAoOpen(int dev_id, int chn_id, struct ak_audio_data_attr *attr,
	      unsigned int actual_rate, char *conf_file, int *filter_mode,
	      int *user_id, int *dma_attr, int sync_comp)
{
	struct {
		const char *version;			/* 0x00 */
		void *(*cb_alloc)(unsigned int);	/* 0x04 */
		int (*cb_free)(void *);			/* 0x08 */
		void (*cb_print)(const char *, ...);	/* 0x0c */
		uint32_t field_10;
		void (*cb_notify)(int, void *, void *, unsigned char);
		void (*cb_dump)(int, int, int, char *, int *);
		void *cb_notify_param;			/* 0x1c */
		void *cb_dump_param;			/* 0x20 */
		uint8_t path_id;			/* 0x24 */
		uint16_t m_mode;			/* 0x26 */
		int sample_rate;			/* 0x28 */
		uint16_t channels;			/* 0x2c */
		uint16_t sample_bits;			/* 0x2e */
		uint32_t field_30;
		unsigned int hw_sample_rate;		/* 0x34 */
		int jitter_buf_len;			/* 0x38 */
		uint16_t synced_inputs;			/* 0x3c */
		uint16_t sync_buf_len;			/* 0x3e */
		int sync_compensate;			/* 0x40 */
	} echo_in;
	char version[128];
	uint8_t *info;
	uint8_t *ai_info;
	void *factory = NULL;
	int echo_handle = 0;
	int sample_rate;
	int slot;
	int ai_user_id;
	int ret;

	memset(version, 0, sizeof(version));
	ak_print(25, 3, "[%s:%d] entry...\n", "VqeAoOpen", 0xc75);
	SetCallBackFuns();
	ak_set_debug_str_info(25, DBG_TYPE_STAT, "vqe_version",
			      VqeVersion);
	ak_set_debug_str_info(25, DBG_TYPE_STAT, "filter_version",
			      _SD_GetAudioFilterVersionInfo());

	/* CheckParamInAoVqeOpen() */
	if (attr == NULL) {
		ak_print(25, 3, "[%s:%d] ERROR: pstAoAttr is NULL",
			 "CheckParamInAoVqeOpen", 0x89a);
		goto bad_param;
	}
	if (filter_mode == NULL) {
		ak_print(25, 3, "[%s:%d] ERROR: ps32FilterMode is NULL",
			 "CheckParamInAoVqeOpen", 0x89e);
		goto bad_param;
	}
	if (user_id == NULL) {
		ak_print(25, 3, "[%s:%d] ERROR: s32VqeUserId is NULL",
			 "CheckParamInAoVqeOpen", 0x8a2);
		goto bad_param;
	}

	info = ak_mem_alloc_(25, 0x40, "VqeAoOpen",
			     (long)ak_get_os_timestamp());
	if (info == NULL) {
		ak_print(25, 1, "[%s:%d] malloc pstAoVqeInfo failed\n",
			 "VqeAoOpen", 0xc83);
		ret = 0x102;
		goto out;
	}
	memset(info, 0, 0x40);
	*(int *)(info + 0x34) = dma_attr[0];
	*(int *)(info + 0x38) = dma_attr[1];
	*(int *)(info + 0x30) = -1;
	*(int *)info = dev_id;
	*(int *)(info + 4) = chn_id;

	/* AoOpenEchoLib() */
	memset(&echo_in, 0, sizeof(echo_in));
	sample_rate = attr->sample_rate;
	echo_in.version = "AudioFilter Version V2.03.08";
	echo_in.cb_alloc = FilterAlloc;
	echo_in.cb_free = ak_mem_free;
	echo_in.cb_print = EchoPrintCb;
	echo_in.cb_notify = VqeNotify;
	echo_in.cb_dump = DumpFile;
	echo_in.cb_notify_param = info;
	echo_in.cb_dump_param = info + 0xc;
	echo_in.path_id = 8;		/* AO; AI passes its channel id */
	echo_in.m_mode = 0x801e;
	echo_in.sample_rate = sample_rate;
	echo_in.channels = attr->channel_num;
	echo_in.sample_bits = 16;	/* attr->sample_bits is not used */
	echo_in.hw_sample_rate = actual_rate;
	if (sample_rate < 16000)
		echo_in.jitter_buf_len = 0x2000;
	else if (sample_rate < 32000)
		echo_in.jitter_buf_len = 0x4000;
	else
		echo_in.jitter_buf_len = 0x8000;
	echo_in.synced_inputs = 0;
	echo_in.sync_buf_len = 0x5000;
	echo_in.sync_compensate = sync_comp != 0 ? sync_comp : 0xaa;
	*filter_mode = 0;
	ak_print(25, 3, "[%s:%d] Notice: AO echo_in.m_mode = 0x%x\n",
		 "AoOpenEchoLib", 0xb44, echo_in.m_mode);

	if (conf_file != NULL) {
		/* The section name follows the 256-byte file name. */
		factory = AoGetConfKey(conf_file, conf_file + 0x100, NULL, 0);
		if (factory == NULL) {
			ak_print(25, 1, "[%s:%d] GetConfKey error\n",
				 "AoOpenEchoLib", 0xb48);
			goto echo_done;
		}
	}
	_SD_AEC_login(NULL);
	_SD_ASLC_login(NULL);
	_SD_EQ_login(NULL);
	_SD_HowlingSuppression2_login(NULL);
	_SD_NR_login(NULL);
	_SD_PcmBuf_login(NULL);

	ret = VqeAmpAoInit(&echo_in);
	if (ret == 0x19000010) {
		echo_handle = _SD_Echo_Open(&echo_in);
		if (echo_handle == 0) {
			ak_print(25, 1, "[%s:%d] open echo lib error\n",
				 "AoOpenEchoLib", 0xb59);
			if (factory != NULL)
				SD_ParamFactory_Destroy(factory);
			goto echo_done;
		}
		if (conf_file != NULL && factory != NULL &&
		    _SD_Echo_SetFarPathParam(echo_handle, factory) != 1) {
			_SD_Echo_Close(echo_handle);
			SD_ParamFactory_Destroy(factory);
			ak_print(25, 1,
				 "[%s:%d] ERROR: _SD_Echo_SetFarPathParam\n",
				 "AoOpenEchoLib", 0xb67);
			echo_handle = 0;
			goto echo_done;
		}
	} else if (ret != 0) {
		/* Only logged; the open goes on without an echo handle. */
		ak_print(25, 1, "[%s:%d] ERROR: VqeAmpAoInit failed!\n",
			 "AoOpenEchoLib", 0xb6c);
	}

	ak_set_debug_num_info(25, DBG_TYPE_STAT, "FarJitterBufLen",
			      echo_in.jitter_buf_len);
	ak_set_debug_num_info(25, DBG_TYPE_STAT, "FarSampleRate ",
			      attr->sample_rate);
	ak_set_debug_num_info(25, DBG_TYPE_STAT, "FarHwSampleRate ",
			      echo_in.hw_sample_rate);
	ak_set_debug_num_info(25, DBG_TYPE_STAT, "FarSoundMode",
			      attr->channel_num);
	ak_set_debug_num_info(25, DBG_TYPE_STAT, "FarSampleBits ",
			      attr->sample_bits);
	ak_set_debug_num_info(25, DBG_TYPE_STAT, "FarSyncedInputs ",
			      echo_in.synced_inputs);
	ak_set_debug_num_info(25, DBG_TYPE_STAT, "FarSyncBufLen ",
			      echo_in.sync_buf_len);
	ak_set_debug_num_info(25, DBG_TYPE_STAT, "FarSyncCompensate ",
			      echo_in.sync_compensate);
	if (factory != NULL)
		SD_ParamFactory_Destroy(factory);

echo_done:
	*(int *)(info + 8) = echo_handle;

	/*
	 * Stock uses the write call here, with the get-version command (0x7d)
	 * and a zeroed buffer; VqeAiOpen() uses VqeAmpGetParam(). Any other
	 * error is ignored.
	 */
	ret = VqeAmpWriteData(1, 0x7d, version, sizeof(version));
	if (ret == 0x19000010 && *(int *)(info + 8) == 0) {
		ak_print(25, 1, "[%s:%d] ERROR: pvEchoFarHandle NULL\n",
			 "VqeAoOpen", 0xc9a);
		ak_mem_free(info);
		ret = 0x1900000e;
		goto out;
	}

	*(int *)(info + 0x2c) = *filter_mode;
	memcpy(info + 0x1c, attr, 0xc);
	sample_rate = attr->sample_rate;
	if (sample_rate < 16000)
		*(int *)(info + 0x28) = 0x2000;
	else if (sample_rate < 32000)
		*(int *)(info + 0x28) = 0x4000;
	else
		*(int *)(info + 0x28) = 0x8000;

	ak_thread_rwlock_wrlock(&tVqeMux);
	if (pstAoVqeInfoList[0] == NULL) {
		slot = 0;
	} else if (pstAoVqeInfoList[1] == NULL) {
		slot = 1;
	} else {
		ak_print(25, 1,
			 "[%s:%d] ERROR: s32AoDevId = %d, s32AoChnId = %d ,            no extra id\n",
			 "VqeAoOpen", 0xcab, dev_id, chn_id);
		/*
		 * Vendor bug: the clean-up below then shuts down the backend
		 * and clears entry 0, which belongs to another user.
		 */
		slot = 0;
		goto fail;
	}
	*user_id = slot;
	pstAoVqeInfoList[slot] = info;

	/* AoGetAiUserIdAboutAec(): an AI user with AEC set to this channel. */
	for (ai_user_id = 0; ai_user_id != 8; ai_user_id++) {
		ai_info = pstAiVqeInfoList[ai_user_id];
		if (ai_info != NULL &&
		    *(int *)(ai_info + 0x60) == *(int *)info &&
		    *(int *)(ai_info + 0x64) == *(int *)(info + 4) &&
		    *(int *)(ai_info + 0xc) == 1)
			break;
	}
	if (ai_user_id != 8) {
		ak_print(25, 5,
			 "[%s:%d] There are matching AI, AiChnId = %d\n",
			 "AoGetAiUserIdAboutAec", 0x818, ai_user_id);
		if (CheckAecAudioAttr(pstAiVqeInfoList[ai_user_id], info) != 0)
			goto fail;
		ak_print(25, 3,
			 "[%s:%d] AoGetAiUserIdAboutAec: need open AEC\n",
			 "VqeAoOpen", 0xcb7);
		if (AecStart(ai_user_id, slot) != 0) {
			AecStop(ai_user_id, slot);
			goto fail;
		}
	} else {
		ak_print(25, 3, "[%s:%d] There is no matching AI\n",
			 "AoGetAiUserIdAboutAec", 0x81e);
	}

	UpdateDebugFarInfo(slot, info);
	ak_thread_rwlock_unlock(&tVqeMux);
	ak_print(25, 5, "[%s:%d] Notice: exit, s32VqeUserId = %d\n",
		 "VqeAoOpen", 0xcc5, *user_id);
	if (s32AecAoEnable != 0)
		return VqeEnableDump(1, slot, s32AecAoEnable);
	return 0;

fail:
	/*
	 * Vendor bug: the result of the clean-up is returned, not the error
	 * that led here, so a failed open can return 0 (with *user_id -1).
	 */
	ret = VqeAmpAoDeinit();
	if (ret == 0x19000010) {
		if (*(int *)(info + 8) != 0) {
			_SD_Echo_Close(*(int *)(info + 8));
			*(int *)(info + 8) = 0;
		}
	} else if (ret != 0) {
		ak_print(25, 1, "[%s:%d] ERROR: VqeAmpAoDenit failed!\n",
			 "VqeAoOpen", 0xcd3);
	}
	ak_mem_free(info);
	*user_id = -1;
	pstAoVqeInfoList[slot] = NULL;
	ak_thread_rwlock_unlock(&tVqeMux);
	goto out;

bad_param:
	ak_print(25, 1, "[%s:%d] ERROR: CheckParamInAoVqeOpen\n",
		 "VqeAoOpen", 0xc7d);
	ret = 0x100;
out:
	ak_print(25, 3, "[%s:%d] exit..., s32Ret = %d\n", "VqeAoOpen", 0xcdc,
		 ret);
	return ret;
}

int VqeSetAiJitterbufUpperBound(uint32_t user_id, int upper_bound_ms)
{
	uint8_t *info;
	int result;

	if (user_id > 7) {
		ak_print(25, 1, "[%s:%d] ERROR: AI s32VqeUserId = %d\n",
			 "VqeSetAiJitterbufUpperBound", 0x10cb, user_id);
		return 0x101;
	}
	ak_thread_rwlock_wrlock(&tVqeMux);
	info = pstAiVqeInfoList[user_id];
	if (info == 0) {
		ak_print(25, 1, "[%s:%d] pstAiVqeInfo is NULL! s32VqeUserId = %d\n",
			 "VqeSetAiJitterbufUpperBound", 0x10cd, user_id);
		result = 0x19000004;
	} else {
		struct sd_param_pcmbuf param = { 0 };

		/* info + 0x4c is used as the sample rate; 2 bytes per sample. */
		param.upperBound = (uint32_t)
			((double)(*(uint32_t *)(info + 0x4c) << 1) *
			 (double)upper_bound_ms / 1000.0);

		result = VqeAmpWriteData(0, 0x69, &param, sizeof(param));
		if (result == 0x19000010) {
			/*
			 * Applied locally; the 0x19000010 result from the amp
			 * path is still returned to the caller.
			 */
			_SD_Echo_SetNearJitterBufParam(*(void **)(info + 8), 1,
						       &param);
		} else if (result != 0) {
			ak_print(25, 3, "[%s:%d] ERRROR: VqeAmpWriteData failed!\n",
				 "VqeSetAiJitterbufUpperBound", 0x10d7);
		}
	}
	ak_thread_rwlock_unlock(&tVqeMux);
	return result;
}

int VqeCleanAiBuf(uint32_t user_id)
{
	void *info;
	int result;

	ak_print(25, 3, "[%s:%d] entry...\n", "VqeCleanAiBuf", 0x10e9);
	if (user_id > 7) {
		ak_print(25, 1, "[%s:%d] ERROR: AI s32VqeUserId = %d\n",
			 "VqeCleanAiBuf", 0x10ea, user_id);
		return 0x101;
	}
	ak_thread_rwlock_wrlock(&tVqeMux);
	info = pstAiVqeInfoList[user_id];
	if (info == 0) {
		ak_print(25, 1, "[%s:%d] pstAiVqeInfo is NULL! s32VqeUserId = %d\n",
			 "VqeCleanAiBuf", 0x10ec, user_id);
		result = 0x19000004;
	} else {
		_SD_Echo_Reset(*(void **)((char *)info + 8));
		result = 0;
	}
	ak_thread_rwlock_unlock(&tVqeMux);
	ak_print(25, 3, "[%s:%d] exit..., s32Ret = %d\n",
		 "VqeCleanAiBuf", 0x10f3, result);
	return result;
}

int VqeCleanAoBuf(uint32_t user_id)
{
	void *info;
	int result;

	ak_print(25, 3, "[%s:%d] entry...\n", "VqeCleanAoBuf", 0x1100);
	if (user_id > 1) {
		ak_print(25, 1, "[%s:%d] ERROR: AO s32VqeUserId = %d\n",
			 "VqeCleanAoBuf", 0x1101, user_id);
		return 0x101;
	}
	ak_thread_rwlock_wrlock(&tVqeMux);
	info = pstAoVqeInfoList[user_id];
	if (info == 0) {
		ak_print(25, 1, "[%s:%d] pstAoVqeInfo is NULL! s32VqeUserId = %d\n",
			 "VqeCleanAoBuf", 0x1103, user_id);
		result = 0x19000004;
	} else {
		_SD_Echo_Reset(*(void **)((char *)info + 8));
		result = 0;
	}
	ak_thread_rwlock_unlock(&tVqeMux);
	ak_print(25, 3, "[%s:%d] exit..., s32Ret = %d\n",
		 "VqeCleanAoBuf", 0x110a, result);
	return result;
}

int VqeGetBufStatus(unsigned int handle, int *remain, int *total)
{
	uint8_t *info;
	int result;

	ak_print(25, 3, "[%s:%d] entry...\n", "VqeGetBufStatus", 0x1119);
	if (handle > 1) {
		ak_print(25, 1, "[%s:%d] ERROR: AO s32VqeUserId = %d\n",
			 "VqeGetBufStatus", 0x111a, handle);
		return 0x101;
	}
	ak_thread_rwlock_rdlock(&tVqeMux);
	info = pstAoVqeInfoList[handle];
	if (info == 0) {
		ak_print(25, 1, "[%s:%d] pstAoVqeInfo is NULL! s32VqeUserId = %d\n",
			 "VqeGetBufStatus", 0x111c, handle);
		result = 0x19000004;
	} else {
		result = VqeAmpWriteData(1, 0x77, remain, 4);
		if (result == 0x19000010)
			*remain = _SD_Echo_GetDacStream(*(void **)(info + 8),
							0, 0, 0, 0);
		else if (result != 0)
			ak_print(25, 1, "[%s:%d] ERROR: VqeAmpWriteData failed!\n",
				 "VqeGetBufStatus", 0x1122);
		if (*remain < 0) {
			ak_print(25, 1,
				 "[%s:%d] get dac buffer remain failed, remain = %d \n",
				 "VqeGetBufStatus", 0x1126, *remain);
			if (result == 0)
				result = 0x19000001;
		} else {
			/* Vendor behavior: this discards a failed amp write. */
			result = 0;
		}
		*total = *(int *)(info + 0x28);
	}
	ak_thread_rwlock_unlock(&tVqeMux);
	ak_print(25, 3, "[%s:%d] exit..., s32Ret = %d\n",
		 "VqeGetBufStatus", 0x1132, result);
	return result;
}

int VqeSetAoHs(uint32_t user_id, struct ak_audio_hs_attr *hs_attr)
{
	uint8_t *info;
	int result;

	ak_print(25, 3, "[%s:%d] entry...\n", "VqeSetAoHs", 0x1141);
	/* CheckHsParam() also rejects a NULL hs_attr. */
	if (CheckHsParam((const uint32_t *)hs_attr) != 0)
		return 0x101;
	if (user_id > 1) {
		ak_print(25, 1, "[%s:%d] ERROR: AO s32VqeUserId = %d\n",
			 "VqeSetAoHs", 0x1146, user_id);
		return 0x101;
	}
	ak_thread_rwlock_rdlock(&tVqeMux);
	info = pstAoVqeInfoList[user_id];
	if (info == 0) {
		ak_print(25, 1, "[%s:%d] pstAoVqeInfo is NULL! s32VqeUserId = %d\n",
			 "VqeSetAoHs", 0x1148, user_id);
		result = 0x19000004;
	} else {
		/* A failed enable/disable is only logged: the callback at
		 * info + 0x3c is still updated and 0 is returned. */
		if (hs_attr->enable != 0) {
			if (HsEnable(1, *(int *)(info + 8),
				     _SD_Echo_SetFarHowlingSuppressParam) != 0)
				ak_print(25, 1,
					 "[%s:%d] ao howling suppress enable failed\n ",
					 "VqeSetAoHs", 0x114b);
			*(HS_PROCESS_FUN *)(info + 0x3c) = hs_attr->hs_cb;
		} else {
			if (HsDisable(1, *(int *)(info + 8),
				      _SD_Echo_GetFarHowlingSuppressParam,
				      _SD_Echo_SetFarHowlingSuppressParam) != 0)
				ak_print(25, 1,
					 "[%s:%d] ao howling suppress failed\n ",
					 "VqeSetAoHs", 0x1151);
			*(HS_PROCESS_FUN *)(info + 0x3c) = 0;
		}
		UpdateDebugFarHsInfo(user_id, *(int *)(info + 8));
		result = 0;
	}
	ak_thread_rwlock_unlock(&tVqeMux);
	ak_print(25, 3, "[%s:%d] exit..., s32Ret = %d\n", "VqeSetAoHs", 0x115b,
		 result);
	return result;
}

int VqeGetAoHs(uint32_t user_id, struct ak_audio_hs_attr *hs_attr)
{
	uint8_t *info;
	int result;

	ak_print(25, 6, "[%s:%d] entry...\n", "VqeGetAoHs", 0x1169);
	if (hs_attr == 0) {
		ak_print(25, 1, "[%s:%d] data is NULL\n",
			 "VqeGetAoHs", 0x116b);
		return 0x100;
	}
	if (user_id > 1) {
		ak_print(25, 1, "[%s:%d] ERROR: AO s32VqeUserId = %d\n",
			 "VqeGetAoHs", 0x116e, user_id);
		return 0x101;
	}
	ak_thread_rwlock_rdlock(&tVqeMux);
	info = pstAoVqeInfoList[user_id];
	if (info == 0) {
		ak_print(25, 1, "[%s:%d] pstAoVqeInfo is NULL! s32VqeUserId = %d\n",
			 "VqeGetAoHs", 0x1170, user_id);
		result = 0x19000004;
	} else {
		/* Only the enable word (offset 4) is filled in; a failure
		 * inside GetHsParam() is not reported to the caller. */
		GetHsParam(1, *(int *)(info + 8), &hs_attr->enable,
			   _SD_Echo_GetFarHowlingSuppressParam);
		result = 0;
	}
	ak_thread_rwlock_unlock(&tVqeMux);
	ak_print(25, 6, "[%s:%d] exit..., s32Ret = %d\n",
		 "VqeGetAoHs", 0x1176, result);
	return result;
}

/*
 * Checks one attribute structure; attr_type selects its layout.  Returns the
 * checker's result, or 0x101 for an unknown type.
 *
 * The log text calls the first argument s32UserId, but the code uses it only
 * as the attribute type.  No SDK header names the type values, so they are
 * written as numbers.  No caller was available to confirm the type of attr.
 */
int VqeCheckAttrParams(int attr_type, const void *attr)
{
	switch (attr_type) {
	case 0:
		return CheckNrParam(attr);
	case 1:
		return CheckAgcParam(attr);
	case 2:
		return CheckAecParam(attr);
	case 3:
		return CheckEqParam(attr);
	case 4:
		return CheckAslcParam(attr);
	case 5:
		return CheckHsParam(attr);
	default:
		ak_print(25, 1,
			 "[%s:%d] no support attribute params. s32UserId = %d\n",
			 "VqeCheckAttrParams", 0x119b, attr_type);
		return 0x101;
	}
}

int VqeAoLoadConf(unsigned int user_id, const char *file_name,
		  const char *section, void *entries, int entry_count)
{
	uint8_t *info;
	void *factory;
	int ret;

	ak_print(25, 3, "[%s:%d] entry...\n", "VqeAoLoadConf", 0x11b0);
	if (user_id > 1) {
		ak_print(25, 1, "[%s:%d] ERROR: AO s32VqeUserId = %d\n",
			 "VqeAoLoadConf", 0x11b1, user_id);
		return 0x101;
	}
	if (section == 0 || file_name == 0) {
		ak_print(25, 1,
			 "[%s:%d] pstFileName is %p, pstSection = %p\n",
			 "VqeAoLoadConf", 0x11b5, file_name, section);
		ret = 0x100;
	} else {
		ret = 0;
		ak_thread_rwlock_wrlock(&tVqeMux);
		info = pstAoVqeInfoList[user_id];
		if (info == 0) {
			ak_print(25, 1,
				 "[%s:%d] pstAoVqeInfo is NULL! s32VqeUserId = %d\n",
				 "VqeAoLoadConf", 0x11ba, user_id);
			ret = 0x19000004;
		} else {
			factory = AoGetConfKey(file_name, section, entries,
					       entry_count);
			if (factory == 0) {
				ak_print(25, 1,
					 "[%s:%d] ERROR: AoGetConfKey failed\n",
					 "VqeAoLoadConf", 0x11c7);
				ret = 0x19000006;
			} else if (_SD_Echo_SetFarPathParam(*(int *)(info + 8),
							    factory) != 1) {
				/* Vendor bug: factory is not destroyed here. */
				ret = 0x19000001;
			} else {
				SD_ParamFactory_Destroy(factory);
				UpdateDebugFarInfo(user_id, info);
				/* +0x30: AI user id running AEC on this AO. */
				UpdateDebugAecInfo(*(uint32_t *)(info + 0x30),
						   user_id);
			}
		}
		ak_thread_rwlock_unlock(&tVqeMux);
	}
	ak_print(25, 3, "[%s:%d] exit..., s32Ret = %d\n", "VqeAoLoadConf",
		 0x11d0, ret);
	return ret;
}

int VqeAiLoadConf(unsigned int user_id, const char *file_name,
		  const char *section, void *entries, int entry_count)
{
	int arg4 = 0;		/* filled by AiGetConfKey(), not used here */
	uint32_t aec_attr[8];	/* 32-byte AEC attributes */
	uint8_t *info;
	void *factory;
	int ret;

	memset(aec_attr, 0, sizeof(aec_attr));
	ak_print(25, 3, "[%s:%d] entry...\n", "VqeAiLoadConf", 0x11e5);
	if (user_id > 7) {
		ak_print(25, 1, "[%s:%d] ERROR: AI s32VqeUserId = %d\n",
			 "VqeAiLoadConf", 0x11e6, user_id);
		return 0x101;
	}
	if (section == 0 || file_name == 0) {
		ak_print(25, 1,
			 "[%s:%d] pstFileName is %p, pstSection = %p\n",
			 "VqeAiLoadConf", 0x11ea, file_name, section);
		return 0x100;
	}
	ak_thread_rwlock_wrlock(&tVqeMux);
	info = pstAiVqeInfoList[user_id];
	if (info == 0) {
		ak_print(25, 1,
			 "[%s:%d] pstAiVqeInfo is NULL! s32VqeUserId = %d\n",
			 "VqeAiLoadConf", 0x11ee, user_id);
		ret = 0x19000004;
		goto unlock;
	}
	ak_print(25, 3, "[%s:%d] s32VqeUserId=%d--Handle=%p \n",
		 "VqeAiLoadConf", 0x11f0, user_id,
		 (void *)*(int *)(info + 8));
	/* +0x0c: AEC enable, +0x74: denoise enable. */
	factory = AiGetConfKey(file_name, section, (int *)(info + 0xc), &arg4,
			       entries, entry_count, (int *)(info + 0x74));
	if (factory == 0) {
		ak_print(25, 1, "[%s:%d] ERROR: AiGetConfKey failed\n",
			 "VqeAiLoadConf", 0x11fe);
		ret = 0x19000006;
		goto unlock;
	}
	if (_SD_Echo_SetNearPathParam(*(int *)(info + 8), factory) != 1) {
		/* Vendor bug: factory is not destroyed here. */
		ak_print(25, 1,
			 "[%s:%d] ERROR: _SD_Echo_SetNearPathParam\n",
			 "VqeAiLoadConf", 0x11f7);
		ret = 0x19000001;
		goto unlock;
	}
	SD_ParamFactory_Destroy(factory);

	if (*(int *)(info + 0xc) == 1) {
		/* A GetAecParam() failure is ignored; attr stays zeroed. */
		GetAecParam(info, aec_attr);
		aec_attr[2] = *(uint32_t *)(info + 0xc);
		ret = EnableAec(user_id, info, aec_attr);
		if (ret != 0) {
			ak_print(25, 1, "[%s:%d] ERROR: EnableAec failed\n",
				 "VqeAiLoadConf", 0x1208);
			goto update_near;
		}
	} else {
		ret = DisableAec(user_id, info);
		if (ret != 0) {
			ak_print(25, 1, "[%s:%d] ERROR: DisableAec failed\n",
				 "VqeAiLoadConf", 0x120e);
			goto update_near;
		}
	}
	if (*(int *)(info + 0x74) != 0) {
		ret = AIDenoiseStart(info);
		if (ret != 0) {
			ak_print(25, 1,
				 "[%s:%d] ERROR: Enable AI Denoise Failed\n",
				 "VqeAiLoadConf", 0x1215);
			goto update_near;
		}
	}
	UpdateDebugAecInfo(user_id, *(uint32_t *)(info + 0x68));
	ret = 0;
update_near:
	UpdateDebugNearInfo(user_id, info);
unlock:
	ak_thread_rwlock_unlock(&tVqeMux);
	ak_print(25, 3, "[%s:%d] exit..., s32Ret = %d\n", "VqeAiLoadConf",
		 0x121f, ret);
	return ret;
}

/*
 * Looks up count keys in one section of a configuration file. entries is an
 * array of 40 byte records: key, 32 byte value and a mask flag.
 */
int VqeParseStr(char *file, char *section, void *entries, int count)
{
	struct key_value {
		const char *key;
		char value[32];
		int mask;
	} *entry = entries;
	char *content = NULL;
	void *factory;
	int result;
	int i;

	ak_print(25, 5, "[%s:%d] entry...\n", "VqeParseStr", 0x1234);
	if (file == NULL) {
		ak_print(25, 1, "[%s:%d] pstFileName is NULL!\n",
			 "VqeParseStr", 0x1236);
		return 0x100;
	}
	if (section == NULL) {
		ak_print(25, 1, "[%s:%d] pstSection is NULL!\n",
			 "VqeParseStr", 0x1237);
		return 0x100;
	}
	if (entries == NULL) {
		ak_print(25, 1, "[%s:%d] pstParseStr is NULL!\n",
			 "VqeParseStr", 0x1238);
		return 0x100;
	}
	if (entry->key == NULL) {
		ak_print(25, 1, "[%s:%d] pstParseStr->pchKey is NULL!\n",
			 "VqeParseStr", 0x1239);
		return 0x100;
	}

	SetCallBackFuns();
	ak_thread_rwlock_wrlock(&tVqeMux);
	result = OpenAndReadConfFile(file, &content);
	if (result <= 0) {
		ak_print(25, 1, "[%s:%d] OpenAndReadConfFile error\n",
			 "VqeParseStr", 0x1240);
	} else {
		factory = SD_ParamFactory_Create_ByCfgFile(content, result,
							   section);
		if (factory == NULL) {
			ak_print(25, 1,
				 "[%s:%d] SD_ParamFactory_Create_ByCfgFile error\n",
				 "VqeParseStr", 0x1248);
			result = -1;
		} else {
			for (i = 0; i < count; i++, entry++) {
				const char *value;

				value = SD_ParamFactory_GetValue(factory,
								 entry->key);
				/* Vendor behavior: no length check. */
				strcpy(entry->value,
				       value != NULL ? value : "(null)");
			}
			SD_ParamFactory_Destroy(factory);
			result = 0;
		}
	}
	if (content != NULL) {
		ak_mem_free(content);
		content = NULL;
	}
	ak_thread_rwlock_unlock(&tVqeMux);
	ak_print(25, 5, "[%s:%d] exit..., s32Ret = %d\n",
		 "VqeParseStr", 0x125e, result);
	return result;
}

/*
 * Applies the parameters in the command line string str (str_size bytes) to
 * the far path, and copies the "gain" and "mute" values into the caller's
 * entries whose key contains one of those names.
 */
int VqeAoLoadCmdLine(unsigned int user_id, const char *str, int str_size,
		     void *entries, int entry_count)
{
	struct key_value {
		const char *key;
		char value[32];
		int mask;
	} *entry = entries;
	struct key_value values[2] = {
		{ "gain", "", 0 },
		{ "mute", "", 0 },
	};
	uint8_t *info;
	void *factory;
	int ret;
	int i;

	if (user_id > 1) {
		ak_print(25, 1, "[%s:%d] ERROR: AO s32VqeUserId = %d\n",
			 "VqeAoLoadCmdLine", 0x1277, user_id);
		return 0x101;
	}
	ak_print(25, 3, "[%s:%d] entry...\n", "VqeAoLoadCmdLine", 0x1278);
	if (str == NULL) {
		ak_print(25, 1, "[%s:%d] pstStr is null\n",
			 "VqeAoLoadCmdLine", 0x127a);
		return 0x100;
	}
	if (str_size <= 0) {
		ak_print(25, 1, "[%s:%d] ERROR: s32StrSize = %d\n",
			 "VqeAoLoadCmdLine", 0x127e, str_size);
		return 0x100;
	}

	ak_thread_rwlock_wrlock(&tVqeMux);
	info = pstAoVqeInfoList[user_id];
	if (info == NULL) {
		ak_print(25, 1,
			 "[%s:%d] pstAoVqeInfo is NULL! s32VqeUserId = %d\n",
			 "VqeAoLoadCmdLine", 0x1283, user_id);
		ret = 0x19000004;
		goto unlock;
	}
	factory = SD_ParamFactory_Create_ByCmdLine(str, str_size);
	if (factory == NULL) {
		ak_print(25, 1,
			 "[%s:%d] ERROR: SD_ParamFactory_Create_ByCmdLine\n",
			 "VqeAoLoadCmdLine", 0x129d);
		ret = 0x19000001;
		goto unlock;
	}
	/* The stock code ignores the result here. */
	GetKeyValueAndSetMask_000126b0(factory, values, 2);
	if (_SD_Echo_SetFarPathParam(*(int *)(info + 8), factory) != 1) {
		/* Vendor bug: factory is not destroyed here. */
		ak_print(25, 1, "[%s:%d] ERROR: _SD_Echo_SetFarPathParam\n",
			 "VqeAoLoadCmdLine", 0x128b);
		ret = 0x19000001;
		goto unlock;
	}

	/* Unlike AoGetConfKey(), entries is not checked for NULL. */
	for (i = 0; i < entry_count; i++, entry++) {
		if (entry->key == NULL)
			continue;
		if (strstr(entry->key, "gain") != NULL)
			strncpy(entry->value, values[0].value, 32);
		if (strstr(entry->key, "mute") != NULL)
			strncpy(entry->value, values[1].value, 32);
	}
	SD_ParamFactory_Destroy(factory);
	UpdateDebugFarInfo(user_id, info);
	/* +0x30: AI user id running AEC on this AO. */
	UpdateDebugAecInfo(*(uint32_t *)(info + 0x30), user_id);
	ret = 0;
unlock:
	ak_thread_rwlock_unlock(&tVqeMux);
	ak_print(25, 3, "[%s:%d] exit..., s32Ret = %d\n", "VqeAoLoadCmdLine",
		 0x12a7, ret);
	return ret;
}

/*
 * Applies the parameters in the command line string str (str_size bytes) to
 * the near path, copies the "gain" and "mute" values into the caller's entries
 * whose key contains one of those names, then starts or stops AEC and starts
 * AI denoise as the string asks.
 */
int VqeAiLoadCmdLine(unsigned int user_id, const char *str, int str_size,
		     void *entries, int entry_count)
{
	struct key_value {
		const char *key;
		char value[32];
		int mask;
	} *entry = entries;
	struct key_value values[6] = {
		{ "gain", "", 0 },
		{ "aecEna", "", 1 },
		{ "aecLoad", "", 1 },	/* only masked, the value is not used */
		{ "echoMode", "", 0 },	/* read, but not used here */
		{ "mute", "", 0 },
		{ "aidenoiseEna", "", 0 },
	};
	uint32_t aec_attr[8];	/* 32-byte AEC attributes */
	uint8_t *info;
	void *factory;
	int ret;
	int i;

	memset(aec_attr, 0, sizeof(aec_attr));
	ak_print(25, 3, "[%s:%d] entry...\n", "VqeAiLoadCmdLine", 0x12be);
	if (user_id > 7) {
		ak_print(25, 1, "[%s:%d] ERROR: AI s32VqeUserId = %d\n",
			 "VqeAiLoadCmdLine", 0x12c7, user_id);
		return 0x101;
	}
	if (str == NULL) {
		ak_print(25, 1, "[%s:%d] pstStr is null\n",
			 "VqeAiLoadCmdLine", 0x12ca);
		return 0x100;
	}
	if (str_size <= 0) {
		ak_print(25, 1, "[%s:%d] ERROR: s32StrSize = %d\n",
			 "VqeAiLoadCmdLine", 0x12ce, str_size);
		return 0x100;
	}

	ak_thread_rwlock_wrlock(&tVqeMux);
	info = pstAiVqeInfoList[user_id];
	if (info == NULL) {
		ak_print(25, 1,
			 "[%s:%d] pstAiVqeInfo is NULL! s32VqeUserId = %d\n",
			 "VqeAiLoadCmdLine", 0x12d3, user_id);
		ret = 0x19000004;
		goto unlock;
	}
	factory = SD_ParamFactory_Create_ByCmdLine(str, str_size);
	if (factory == NULL) {
		ak_print(25, 1,
			 "[%s:%d] ERROR: SD_ParamFactory_Create_ByCmdLine\n",
			 "VqeAiLoadCmdLine", 0x12fc);
		ret = 0x19000001;
		goto unlock;
	}
	/* The stock code ignores the result here. */
	GetKeyValueAndSetMask_000126b0(factory, values, 6);
	if (_SD_Echo_SetNearPathParam(*(int *)(info + 8), factory) != 1) {
		/* Vendor bug: factory is not destroyed here. */
		ak_print(25, 1, "[%s:%d] ERROR: _SD_Echo_SetNearPathParam\n",
			 "VqeAiLoadCmdLine", 0x12da);
		ret = 0x19000001;
		goto unlock;
	}

	/* Unlike AiGetConfKey(), entries is not checked for NULL. */
	for (i = 0; i < entry_count; i++, entry++) {
		if (entry->key == NULL)
			continue;
		if (strstr(entry->key, "gain") != NULL)
			strncpy(entry->value, values[0].value, 32);
		if (strstr(entry->key, "mute") != NULL)
			strncpy(entry->value, values[4].value, 32);
	}

	/*
	 * GetKeyValueAndSetMask() stores "(null)" for a key it cannot find.
	 * +0x0c: AEC enable, +0x74: denoise enable.
	 */
	if (strstr(values[1].value, "(null)") != NULL)
		ak_print(25, 3, "[%s:%d] not find aecEna\n",
			 "VqeAiLoadCmdLine", 0x12ea);
	else
		*(int *)(info + 0xc) = atoi(values[1].value);

	if (strstr(values[5].value, "(null)") != NULL) {
		ak_print(25, 3, "[%s:%d] not find s32AIDenoiseEna\n",
			 "VqeAiLoadCmdLine", 0x12f1);
	} else {
		*(int *)(info + 0x74) = atoi(values[5].value);
		ak_print(25, 3, "[%s:%d] s32AIDenoiseEna=%d\n",
			 "VqeAiLoadCmdLine", 0x12f5, *(int *)(info + 0x74));
	}
	SD_ParamFactory_Destroy(factory);

	if (*(int *)(info + 0xc) == 1) {
		/* A GetAecParam() failure is ignored; attr stays zeroed. */
		GetAecParam(info, aec_attr);
		aec_attr[2] = *(uint32_t *)(info + 0xc);
		ret = EnableAec(user_id, info, aec_attr);
		if (ret != 0) {
			ak_print(25, 1, "[%s:%d] ERROR: EnableAec failed\n",
				 "VqeAiLoadCmdLine", 0x1305);
			goto update_near;
		}
	} else {
		ret = DisableAec(user_id, info);
		if (ret != 0) {
			ak_print(25, 1, "[%s:%d] ERROR: DisableAec failed\n",
				 "VqeAiLoadCmdLine", 0x130b);
			goto update_near;
		}
	}
	if (*(int *)(info + 0x74) != 0) {
		ret = AIDenoiseStart(info);
		if (ret != 0) {
			ak_print(25, 1,
				 "[%s:%d] ERROR: Enable AI Denoise Failed\n",
				 "VqeAiLoadCmdLine", 0x1313);
			goto update_near;
		}
	}
	UpdateDebugAecInfo(user_id, *(uint32_t *)(info + 0x68));
	ret = 0;
update_near:
	UpdateDebugNearInfo(user_id, info);
unlock:
	ak_thread_rwlock_unlock(&tVqeMux);
	ak_print(25, 3, "[%s:%d] exit..., s32Ret = %d\n", "VqeAiLoadCmdLine",
		 0x131e, ret);
	return ret;
}

int VqeAoFlush(unsigned int handle, int *flush)
{
	uint8_t *info;
	int result;

	ak_print(25, 3, "[%s:%d] entry...\n", "VqeAoFlush", 0x132c);
	if (handle > 1) {
		ak_print(25, 1, "[%s:%d] ERROR: AO s32VqeUserId = %d\n",
			 "VqeAoFlush", 0x132d, handle);
		return 0x101;
	}
	/*
	 * Vendor bug: the two argument errors below still reach the unlock,
	 * although the lock was never taken.
	 */
	if (flush == 0) {
		/* The binary passes an extra argument to this format. */
		ak_print(25, 1, "[%s:%d] ERROR: hUser is NULL\n",
			 "VqeAoFlush", 0x132f, flush);
		result = 0x100;
	} else if (*flush == 0) {
		ak_print(25, 1, "[%s:%d] ERROR: *hUser=0\n",
			 "VqeAoFlush", 0x1335);
		result = 0x101;
	} else {
		ak_thread_rwlock_rdlock(&tVqeMux);
		info = pstAoVqeInfoList[handle];
		if (info == 0) {
			ak_print(25, 1,
				 "[%s:%d] pstAoVqeInfo is NULL! s32VqeUserId = %d\n",
				 "VqeAoFlush", 0x133c, handle);
			result = 0x19000004;
		} else {
			result = VqeAmpWriteData(1, 0x78, flush, 4);
			if (result == 0x19000010) {
				result = _SD_Echo_Flush(*(void **)(info + 8), *flush);
				if (result == 1)
					result = 0;
				else
					ak_print(25, 5,
						 "[%s:%d] ERROR: _SD_Echo_Flush, s32Ret = %d\n",
						 "VqeAoFlush", 0x1342, result);
			} else if (result != 0) {
				/* The binary passes result to this format too. */
				ak_print(25, 1,
					 "[%s:%d] ERROR: VqeAmpWriteData failed\n",
					 "VqeAoFlush", 0x1347, result);
			}
		}
	}
	ak_thread_rwlock_unlock(&tVqeMux);
	ak_print(25, 3, "[%s:%d] exit..., s32Ret = %d\n",
		 "VqeAoFlush", 0x134d, result);
	return result;
}

int VqeLoopbackOpen(unsigned int dev_id)
{
	if (osal_loopback_open(dev_id, &loopback_fd) == 0) {
		ak_print(25, 3, "[%s:%d] osal_loopback_open\n ",
			 "VqeLoopbackOpen", 0x135f);
		return 0;
	}
	ak_print(25, 1, "[%s:%d] osal_loopback_open failed\n ",
		 "VqeLoopbackOpen", 0x135c);
	return 0x19000008;
}

int VqeLoopbackClose(void)
{
	if (loopback_fd != -1) {
		osal_loopback_close(loopback_fd);
		loopback_fd = -1;
	}
	return 0;
}

int VqeSetDumpCallback(vqe_dump_callback_t callback)
{
	if (callback == 0) {
		ak_print(25, 1, "[%s:%d] dump_cb is NULL\n",
			 "VqeSetDumpCallback", 0x137f);
		return 0x101;
	}
	ak_thread_rwlock_rdlock(&tVqeMux);
	cbDump = callback;
	ak_thread_rwlock_unlock(&tVqeMux);
	return 0;
}

int VqeGetAiUserId(int dev_id, int chn_id, int *user_id)
{
	int *info;
	int result;
	int i;

	if (user_id == 0) {
		ak_print(25, 1, "[%s:%d] s32AiUserId is NULL\n",
			 "VqeGetAiUserId", 0x1399);
		return 0x101;
	}
	result = -1;
	ak_thread_rwlock_rdlock(&tVqeMux);
	for (i = 0; i < 8; i++) {
		info = pstAiVqeInfoList[i];
		if (info != 0 && info[0] == dev_id && info[1] == chn_id) {
			*user_id = i;
			result = 0;
			break;
		}
	}
	ak_thread_rwlock_unlock(&tVqeMux);
	return result;
}

int VqeGetAoUserId(int dev_id, int chn_id, int *user_id)
{
	int *info;
	int result;
	int i;

	if (user_id == 0) {
		/* Vendor bug: the AO lookup reports "s32AiUserId". */
		ak_print(25, 1, "[%s:%d] s32AiUserId is NULL\n",
			 "VqeGetAoUserId", 0x13b9);
		return 0x101;
	}
	result = -1;
	ak_thread_rwlock_rdlock(&tVqeMux);
	for (i = 0; i < 2; i++) {
		info = pstAoVqeInfoList[i];
		if (info != 0 && info[0] == dev_id && info[1] == chn_id) {
			*user_id = i;
			result = 0;
			break;
		}
	}
	ak_thread_rwlock_unlock(&tVqeMux);
	return result;
}

/*
 * Copies the parameter string of an open user to conf_buf, without the
 * terminating NUL, and stores its length in *conf_len. The length is stored
 * even when the string does not fit.
 *
 * direction: 0 for AI (near path), anything else for AO (far path).
 */
int VqeReadConf(int direction, uint32_t user_id, char *conf_buf,
		int conf_buf_len, int *conf_len)
{
	uint8_t *info;
	const char *conf;
	int len;
	int ret;

	if (conf_buf == 0) {
		ak_print(25, 1, "[%s:%d] pchConfStrBuf is NULL\n",
			 "VqeReadConf", 0x13db);
		return 0x101;
	}
	if (conf_len == 0) {
		ak_print(25, 1, "[%s:%d] s32ConfStrLen is NULL\n",
			 "VqeReadConf", 0x13df);
		return 0x101;
	}

	ak_thread_rwlock_rdlock(&tVqeMux);
	if (direction == 0) {
		if (user_id > 7)
			info = (uint8_t *)GetAiVqeUserHandle(user_id);
		else
			info = pstAiVqeInfoList[user_id];

		if (info == 0) {
			ak_print(25, 1,
				 "[%s:%d] pstAiVqeInfo is NULL! s32VqeUserId = %d\n",
				 "VqeReadConf", 0x13e5, user_id);
			ret = 0x19000004;
			goto unlock;
		}
		conf = _SD_Echo_GetNearPathParamString(*(void **)(info + 8));
	} else {
		/*
		 * Vendor bug: the limit is 2, but pstAoVqeInfoList has two
		 * entries. Stock reads the word after the list for id 2, which
		 * is the print_count static of VqeSendAdc(), as a pointer.
		 */
		if (user_id > 2)
			info = (uint8_t *)GetAoVqeUserHandle(user_id);
		else if (user_id == 2)
			info = (uint8_t *)print_count_10523;
		else
			info = pstAoVqeInfoList[user_id];

		if (info == 0) {
			ak_print(25, 1,
				 "[%s:%d] pstAoVqeInfo is NULL! s32VqeUserId = %d\n",
				 "VqeReadConf", 0x13e8, user_id);
			ret = 0x19000004;
			goto unlock;
		}
		conf = _SD_Echo_GetFarPathParamString(*(void **)(info + 8));
	}

	len = strlen(conf);
	*conf_len = len;
	if (len > conf_buf_len || len <= 0) {
		ak_print(25, 1,
			 "[%s:%d] error, s32ConfStrBufLen=%d, s32ConfStrLen=%d\n",
			 "VqeReadConf", 0x13ee, conf_buf_len, len);
		ret = 0x101;
	} else {
		memcpy(conf_buf, conf, len);
		ret = 0;
	}

unlock:
	ak_thread_rwlock_unlock(&tVqeMux);
	return ret;
}

/* conf begins with the AEC attributes; its word at +0x08 is aec_enable. */
int VqeSetAiAllConfig(unsigned int user_id, void *conf)
{
	uint8_t *info;
	int ret;

	ak_print(25, 4, "[%s:%d] entry...\n", "VqeSetAiAllConfig", 0x1402);
	if (user_id > 7) {
		ak_print(25, 1, "[%s:%d] ERROR: AI s32VqeUserId = %d\n",
			 "VqeSetAiAllConfig", 0x1405, user_id);
		return 0x101;
	}
	if (conf == 0) {
		ak_print(25, 1, "[%s:%d] pstAiVqeConf is NULL\n",
			 "VqeSetAiAllConfig", 0x1407);
		return 0x101;
	}
	ak_thread_rwlock_rdlock(&tVqeMux);
	info = pstAiVqeInfoList[user_id];
	if (info == 0) {
		ak_print(25, 1,
			 "[%s:%d] pstAiVqeInfo is NULL! s32VqeUserId = %d\n",
			 "VqeSetAiAllConfig", 0x140b, user_id);
		ret = 0x19000004;
	} else {
		ret = SetAiAllConfExceptAec(*(int *)(info + 8), conf);
		if (ret != 0) {
			ak_print(25, 1,
				 "[%s:%d] SetAiAllConfExceptAec failed\n ",
				 "VqeSetAiAllConfig", 0x140e);
		} else {
			if (*(int *)((uint8_t *)conf + 8) == 1)
				ret = EnableAec(user_id, info, conf);
			else
				ret = DisableAec(user_id, info);
			UpdateDebugNearInfo(user_id, info);
			UpdateDebugAecInfo(user_id, *(uint32_t *)(info + 0x68));
		}
	}
	ak_thread_rwlock_unlock(&tVqeMux);
	ak_print(25, 4, "[%s:%d] exit..., s32Ret = %d\n", "VqeSetAiAllConfig",
		 0x141b, ret);
	return ret;
}

/* The messages that name AI are the stock ones; this is the AO function. */
int VqeSetAoAllConfig(uint32_t user_id, void *conf)
{
	uint8_t *info;
	int ret;

	ak_print(25, 4, "[%s:%d] entry...\n", "VqeSetAoAllConfig", 0x1427);
	/* Stock checks against the AI limit of 7 here, not the AO one. */
	if (user_id > 7) {
		ak_print(25, 1, "[%s:%d] ERROR: AI s32VqeUserId = %d\n",
			 "VqeSetAoAllConfig", 0x1429, user_id);
		return 0x101;
	}
	if (conf == 0) {
		ak_print(25, 1, "[%s:%d] pstAiVqeConf is NULL\n",
			 "VqeSetAoAllConfig", 0x142b);
		return 0x101;
	}

	ak_thread_rwlock_rdlock(&tVqeMux);
	/*
	 * Vendor bug: the limit is 2, but pstAoVqeInfoList has two entries.
	 * Stock reads the word after the list for id 2, which is the
	 * print_count static of VqeSendAdc(), as a pointer.
	 */
	if (user_id > 2)
		info = (uint8_t *)GetAoVqeUserHandle(user_id);
	else if (user_id == 2)
		info = (uint8_t *)print_count_10523;
	else
		info = pstAoVqeInfoList[user_id];

	if (info == 0) {
		ak_print(25, 1,
			 "[%s:%d] pstAoVqeInfo is NULL! s32VqeUserId = %d\n",
			 "VqeSetAoAllConfig", 0x142f, user_id);
		ret = 0x19000004;
	} else {
		ret = SetAoAllConf(*(int *)(info + 8), conf);
		if (ret != 0)
			ak_print(25, 1,
				 "[%s:%d] SetAiAllConfExceptAec failed\n ",
				 "VqeSetAoAllConfig", 0x1432);
		else
			UpdateDebugFarInfo(user_id, info);
	}
	ak_thread_rwlock_unlock(&tVqeMux);
	ak_print(25, 4, "[%s:%d] exit..., s32Ret = %d\n", "VqeSetAoAllConfig",
		 0x1439, ret);
	return ret;
}

const char *ak_vqe_get_version(void)
{
	return VqeVersion;
}

int VqeRegisterRpmsg(int user, int *callbacks)
{
	return VqeAmpRpmsgRegister(user, callbacks);
}

