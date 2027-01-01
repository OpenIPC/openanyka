// SPDX-License-Identifier: MIT
/*
 * The interface of Anyka's AK3918AV130 libraries, as programs built for the
 * SDK expect it: the declarations of the SDK's ak_common.h without its comments.
 */
#ifndef _AK_COMMON_H_
#define _AK_COMMON_H_

#include <stdio.h>
#include <time.h>
#include "ak_types.h"

#define AK_SUCCESS          0
#define AK_FAILED           -1

#define MODULE_NAME_MEMORY             "MEMORY"
#define	MODULE_NAME_THREAD             "THREAD"
#define	MODULE_NAME_LOG                "LOG"
#define	MODULE_NAME_COMMON             "COMMON"
#define	MODULE_NAME_IPCSRV             "IPCSRV"
#define	MODULE_NAME_AI                 "AI"
#define	MODULE_NAME_AO                 "AO"
#define	MODULE_NAME_VI                 "VI"
#define	MODULE_NAME_VO                 "VO"
#define	MODULE_NAME_TIMER              "TIMER"
#define	MODULE_NAME_VPSS               "VPSS"
#define	MODULE_NAME_DRV                "DRV"
#define MODULE_NAME_TDE                "TDE"
#define MODULE_NAME_UUID			   "UUID"
#define MODULE_NAME_OSAL               "OSAL"
#define MODULE_NAME_DBG                "DBG"
#define MODULE_NAME_AMP_MSG            "AMP_MSG"

#define	MODULE_NAME_VENC               "VENC"
#define	MODULE_NAME_VDEC               "VDEC"
#define	MODULE_NAME_AENC               "AENC"
#define	MODULE_NAME_ADEC               "ADEC"
#define	MODULE_NAME_OSD                "OSD"
#define MODULE_NAME_MUX                "MUX"
#define MODULE_NAME_DEMUX              "DEMUX"
#define MODULE_NAME_SVP                "SVP"
#define MODULE_NAME_SVP2               "SVP2"
#define MODULE_NAME_FR                 "FR"

#define	MODULE_NAME_DVR                "DVR"
#define	MODULE_NAME_MD                 "MD"
#define	MODULE_NAME_GUI                "GUI"
#define	MODULE_NAME_AED                "AED"
#define MODULE_NAME_AUDIO_TOOL         "AUDIO_TOOL"
#define MODULE_NAME_VQE                "VQE"
#define	MODULE_NAME_ITS                "ITS"
#define MODULE_NAME_AUDIO_EFFECT       "AUDIO_EFFECT"
#define MODULE_NAME_AUDIO_DETECT       "AUDIO_DETECT"
#define MODULE_NAME_DUMP_FILE          "DUMP_FILE"
#define MODULE_NAME_NNE                "NNE"

#define	MODULE_NAME_APP_VIDEO          "APP_VIDEO"
#define	MODULE_NAME_APP_AUDIO          "APP_AUDIO"

#define MODULE_NAME_DVR_IDX            "DVR_IDX"
#define MODULE_NAME_NET                "NET"
#define MODULE_NAME_APP_MEM            "APP_MEM"
#define MODULE_NAME_APP_AUDIO          "APP_AUDIO"

#define MODULE_NAME_ATC_ECHO		   "ECHO"
#define MODULE_NAME_ATC_ADEC		   "SD_ADEC"
#define MODULE_NAME_ATC_AENC		   "SD_AENC"
#define	MODULE_NAME_AKV_VENC		   "AKV_VENC"
#define	MODULE_NAME_AKV_VDEC		   "AKV_VDEC"
#define	MODULE_NAME_AKV_MUX			   "AKV_MUX"
#define	MODULE_NAME_AKV_DEMUX		   "AKV_DEMUX"
#define	MODULE_NAME_AKV_CNN			   "AKV_CNN"
#define MODULE_NAME_ATC_FILTER		   "FILTER"

#define MODULE_NAME_APP                "Application"
#define	MODULE_NAME_ALL                "ALL"

enum module_id {
    MODULE_ID_MEMORY                 = 0x0,
    MODULE_ID_THREAD,
    MODULE_ID_LOG,
    MODULE_ID_COMMON,
    MODULE_ID_IPCSRV,
    MODULE_ID_AI,
    MODULE_ID_AO,
    MODULE_ID_VI,
    MODULE_ID_VO,
    MODULE_ID_TIMER,
    MODULE_ID_VPSS,
    MODULE_ID_DRV,
    MODULE_ID_TDE,
    MODULE_ID_VENC,
    MODULE_ID_VDEC,
    MODULE_ID_AENC,
    MODULE_ID_ADEC,
    MODULE_ID_OSD,
    MODULE_ID_MUX,
    MODULE_ID_DEMUX,
    MODULE_ID_DVR,
    MODULE_ID_MD,
    MODULE_ID_GUI,
    MODULE_ID_AED,
    MODULE_ID_AUDIO_TOOL,

    MODULE_ID_VQE,

    MODULE_ID_APP_VIDEO,
    MODULE_ID_DVR_IDX,
    MODULE_ID_NET,
    MODULE_ID_OSAL,
    MODULE_ID_APP_MEM,
    MODULE_ID_APP_AUDIO,
    MODULE_ID_UUID,
    MODULE_ID_ATC_ECHO,
    MODULE_ID_ATC_ADEC,
    MODULE_ID_ATC_AENC,
    MODULE_ID_AKV_VENC,
    MODULE_ID_AKV_VDEC,
    MODULE_ID_AKV_MUX,
    MODULE_ID_AKV_DEMUX,
    MODULE_ID_SVP,
    MODULE_ID_AKV_CNN,
    MODULE_ID_FR,
    MODULE_ID_DBG,
    MODULE_ID_ITS,
    MODULE_ID_NPU,
    MODULE_ID_NNE,
    MODULE_ID_SVP2,
    MODULE_ID_AUDIO_EFFECT,
    MODULE_ID_AUDIO_DETECT,
    MODULE_ID_DUMP_FILE,
    MODULE_ID_ATC_FILTER,
    MODULE_ID_AMP_MSG,

    MODULE_ID_APP                     = 0xFE,
    MODULE_ID_ALL                     = 0xFF,
};

enum ak_error_type {
    ERROR_TYPE_NO_ERROR            = 0,
    ERROR_TYPE_POINTER_NULL        = 0x100,
    ERROR_TYPE_INVALID_ARG,
    ERROR_TYPE_MALLOC_FAILED,
    ERROR_TYPE_PMEM_MALLOC_FAILED,
    ERROR_TYPE_FUNC_NOT_SUPPORT,
    ERROR_TYPE_NOT_INIT,
    ERROR_TYPE_CALL_ORDER_WRONG,
    ERROR_TYPE_DEV_OPEN_FAILED,
    ERROR_TYPE_DEV_INIT_FAILED,
    ERROR_TYPE_DEV_CTRL_FAILED,
    ERROR_TYPE_DEV_READ_FAILED,
    ERROR_TYPE_DEV_WRITE_FAILED,
    ERROR_TYPE_DEV_CLOSE_FAILED,
    ERROR_TYPE_FILE_OPEN_FAILED,
    ERROR_TYPE_FCNTL_FAILED,
    ERROR_TYPE_FILE_READ_FAILED,
    ERROR_TYPE_FILE_WRITE_FAILED,
    ERROR_TYPE_IOCTL_FAILED,
    ERROR_TYPE_CLOSE_FAILED,
    ERROR_TYPE_GET_V4L2_PTR_FAILED,
    ERROR_TYPE_INVALID_USER,
    ERROR_TYPE_THREAD_CREATE_FAILED,
    ERROR_TYPE_POPEN_FAILED,
    ERROR_TYPE_MEDIA_LIB_FAILED,
    ERROR_TYPE_NO_DATA,
    ERROR_TYPE_EBUSY,
    ERROR_TYPE_NO_ENOUGH_RESOURCE,
    ERROR_TYPE_NO_LEFT_SPACE,

    ERROR_TYPE_NUM
};

enum sdk_run_mode {
    SDK_RUN_NORMAL,
    SDK_RUN_DEBUG
};

struct frame {
    unsigned char *data;
    unsigned int len;
    unsigned long long ts;
    unsigned long seq_no;
};

struct ak_timeval {
    unsigned long sec;
    unsigned long usec;
};

struct ak_date {
    int year;
    int month;
    int day;
    int hour;
    int minute;
    int second;
    int timezone;
};

typedef struct _sdk_run_config {
    int mem_trace_flag;
    int dma_mem_trace_flag;
    int audio_tool_server_flag;
    int isp_tool_server_flag;
} sdk_run_config;

const char* ak_common_get_version(void);

void ak_sleep_ms(const int ms);

void ak_get_ostime(struct ak_timeval *tv);

time_t ak_get_os_timestamp(void);

int ak_get_localdate(struct ak_date *date);

int ak_set_localdate(const struct ak_date *date);

long ak_diff_ms_time(const struct ak_timeval *cur_time,
                    const struct ak_timeval *pre_time);

char* ak_seconds_to_string(time_t secs);

int ak_seconds_to_date(time_t seconds, struct ak_date *date);

time_t ak_date_to_seconds(const struct ak_date *date);

int ak_date_to_string(const struct ak_date *date, char *str);

int ak_string_to_date(const char *time_str, struct ak_date *date);

int ak_open(const char *pathname, int flags);

int ak_sdk_init(sdk_run_config *config);

int ak_sdk_exit(void);

const char *ak_get_chip_type(void);

#endif
