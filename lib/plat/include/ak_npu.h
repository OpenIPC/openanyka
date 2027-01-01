// SPDX-License-Identifier: MIT
/*
 * The interface of Anyka's AK3918AV130 libraries, as programs built for the
 * SDK expect it: the declarations of the SDK's ak_npu.h without its comments.
 */
#ifndef _AK_NPU_H_
#define _AK_NPU_H_

#include "ak_common.h"

enum ak_npu_error_type {
    ERROR_NPU_DEV_INIT = (MODULE_ID_NPU << 24) + 0,
    ERROR_NPU_DEV_DEINIT,
    ERROR_NPU_RESET_HW,
    ERROR_NPU_COMMAND,
    ERROR_NPU_DEV_NOT_OPEN,
    ERROR_NPU_IOCTL,
};

const char* ak_npu_get_version(void);

int ak_npu_init(void);

int ak_npu_deinit(void);

int ak_npu_reset_hw(void);

const char* ak_npu_get_nne_version(void);

#endif
