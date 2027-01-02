// SPDX-License-Identifier: MIT
/* libak_nne/ak_nne.c: reconstructed from the machine code of Anyka's AK3918AV130
 * libak_nne, which is published without its source.
 */
#include "ak_common.h"
#include "ak_mem.h"
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include "ak_log.h"
#include <stdint.h>
#include "ak_thread.h"
#include "ak_npu.h"
#include <stddef.h>

static void *nne_cb_alloc(unsigned int size);
static void *nne_cb_dma_alloc(unsigned int size);
static void nne_print_normal(const char *format, ...);
int nne_osal_fb_munmap_viraddr(void);
int NNE_Init(void);
int NNE_DeInit(void);
void *NNE_Get_CallBackFun(void);
int NNE_Create_CH(char *model, int size, int *nne_net_handle, int *channel_id);
int NNE_Destroy_CH(unsigned char *nne_net_handle);
int NNE_Run_Interrupt(void *handle, void *input_blobs, void *output_blobs);
int NNE_Run(void *handle, void *input_blobs, void *output_blobs);
int NNE_Get_Model_Header(void *handle, void *header);
const char *NNE_Get_Lib_Version(void);

extern void *ak_cache_dma_alloc(int module_id, unsigned int size);
extern int osal_fb_munmap_viraddr(void *viraddr, unsigned int length);
static int g_init_cb_fun;
static int mmpAddr[];
static void nne_print_normal(const char *format, ...);
static void *nne_cb_alloc(unsigned int size);
static void *nne_cb_dma_alloc(unsigned int size);
extern int ak_cache_dma_free(void **cache);
extern void *ak_cb_mutex_init(int lock_on_init);
extern int ak_cb_mutex_destroy(ak_mutex_t *mutex);
extern unsigned int ak_cb_mutex_lock(ak_mutex_t *mutex);
extern unsigned int ak_cb_mutex_unlock(ak_mutex_t *mutex);
extern int ak_npu_command(unsigned long cmd, unsigned long arg);
extern int nne_osal_fb_munmap_viraddr(void);
extern void *osal_fb_mmap_viraddr(size_t length, int fd);
extern int NNE_Run_Interrupt(void *handle, void *input_blobs, void *output_blobs);
static const char nne_version[];

/* SDK ak_nne.o .bss: twelve mappings of { address, size, offset }. */
static int mmpAddr[36];
static int g_init_cb_fun;
/* SDK ak_nne.o .rodata+0xa0 */
static const char nne_version[] = "libplat_nne V1.1.05";

static void *nne_cb_alloc(unsigned int size)
{
	return ak_mem_alloc_(0x2e, size, __FUNCTION__,
			     (long)ak_get_os_timestamp());
}

static void *nne_cb_dma_alloc(unsigned int size)
{
	return ak_cache_dma_alloc(0x2e, size);
}

static void nne_print_normal(const char *format, ...)
{
	char buffer[1024];
	va_list ap;

	memset(buffer, 0, sizeof(buffer));
	va_start(ap, format);
	vsnprintf(buffer, sizeof(buffer), format, ap);
	va_end(ap);
	ak_print(0x2e, 4, buffer);
}

int nne_osal_fb_munmap_viraddr(void)
{
	int i;

	(void)&g_init_cb_fun;
	for (i = 0; mmpAddr[i * 3] != 0; ++i) {
		if (osal_fb_munmap_viraddr((void *)(unsigned long)mmpAddr[i * 3],
					   (unsigned int)(mmpAddr[i * 3 + 1] +
							  mmpAddr[i * 3 + 2])) < 0) {
			ak_print(0x2e, 1,
				 "[%s:%d] osal_fb_munmap_viraddr failed i = %d\n",
				 "nne_osal_fb_munmap_viraddr", 0x54, i);
			return -1;
		}
	}
	return 0;
}

int NNE_Init(void)
{
	uintptr_t *callbacks = (uintptr_t *)(unsigned long)g_init_cb_fun;
	(void)&mmpAddr;
	if (!callbacks) {
		callbacks = ak_mem_alloc_(0x2e, 0x24, __FUNCTION__,
					  (long)ak_get_os_timestamp());
		g_init_cb_fun = (int)(uintptr_t)callbacks;
		if (!callbacks) {
			ak_print(0x2e, 1, "[%s:%d] ak_mem_alloc g_init_cb_fun failed \n", __func__, 0x68);
			return -1;
		}
	}
	callbacks[0] = (uintptr_t)nne_print_normal;
	callbacks[1] = (uintptr_t)nne_cb_alloc;
	callbacks[2] = (uintptr_t)ak_mem_free;
	callbacks[3] = (uintptr_t)nne_cb_dma_alloc;
	callbacks[4] = (uintptr_t)ak_cache_dma_free;
	callbacks[5] = (uintptr_t)ak_cb_mutex_init;
	callbacks[6] = (uintptr_t)ak_cb_mutex_destroy;
	callbacks[7] = (uintptr_t)ak_cb_mutex_lock;
	callbacks[8] = (uintptr_t)ak_cb_mutex_unlock;
	return 0;
}

int NNE_DeInit(void)
{
	if (g_init_cb_fun != 0) {
		ak_mem_free((void *)(unsigned long)g_init_cb_fun);
		g_init_cb_fun = 0;
	}
	return 0;
}

void *NNE_Get_CallBackFun(void)
{
	return (void *)(unsigned long)g_init_cb_fun;
}

int NNE_Create_CH(char *model, int size, int *nne_net_handle, int *channel_id)
{
	struct create_request {
		void *virtual_address;
		unsigned long physical_address;
		unsigned long size;
		char model_path[128];
		int *handle;
		int *channel;
		int *result;
	} *request;
	unsigned long physical_address;
	int result = 0;
	size_t path_length;

	ak_print(0x2e, 5, "[%s:%d]  enter .. \n", __func__, 0xa3);
	if (!model) {
		ak_print(0x2e, 1, "[%s:%d]  model is NULL \n", __func__, 0xa8);
		return -1;
	}
	if (size < 0) {
		ak_print(0x2e, 1, "[%s:%d]  size should be greater than zero \n", __func__, 0xad);
		return -1;
	}
	request = ak_mem_alloc_(0x2e, 0x98, __FUNCTION__, (long)ak_get_os_timestamp());
	if (!request) {
		ak_print(0x2e, 1, "[%s:%d] ak_mem_alloc nne_crt_chn_info failed \n", __func__, 0xb3);
		return -1;
	}
	request->result = &result;
	request->handle = nne_net_handle;
	request->channel = channel_id;
	memset(request->model_path, 0, sizeof(request->model_path));
	if (size == 0) {
		path_length = strlen(model) + 1;
		if (path_length > sizeof(request->model_path)) {
			/* The stock implementation leaks request on this path. */
			ak_print(0x2e, 1, "[%s:%d] ERROR: Model path is too long!\n", __func__, 0xbf);
			return -1;
		}
		memcpy(request->model_path, model, path_length);
	} else {
		request->virtual_address = model;
		request->size = size;
		ak_mem_dma_vaddr2paddr(model, &physical_address);
		if (!physical_address) {
			ak_print(0x2e, 1, "[%s:%d] ak_mem_dma_vaddr2paddr  failed \n", __func__, 0xca);
			result = -1;
			goto out;
		}
		request->virtual_address = NULL;
		request->physical_address = physical_address;
	}
	if (ak_npu_command(0xc0984e30UL, (unsigned long)request) != 0) {
		ak_print(0x2e, 1, "[%s:%d] ak_npu_command failed \n", __func__, 0xd3);
		result = -1;
	} else if (result != 0) {
		ak_print(0x2e, 1, "[%s:%d] ret = %d NPU_NNE_CREATE_CH failed \n", __func__, 0xd6, result);
		result = -1;
	}
out:
	ak_mem_free(request);
	return result;
}

int NNE_Destroy_CH(unsigned char *nne_net_handle)
{
	int ret;
	int unmapped;
	unsigned char *handle = nne_net_handle;
	int *result = &unmapped;
	struct {
		unsigned char *handle;
		int *result;
	} request;

	ak_print(0x2e, 5, "[%s:%d]  enter .. \n", __func__, 0xee);
	unmapped = 0;
	request.handle = handle;
	request.result = result;
	ret = ak_npu_command(0xc0084e31UL, (unsigned long)&request.handle);
	if (ret != 0) {
		ak_print(0x2e, 1, "[%s:%d] ak_npu_command failed \n",
			 __func__, 0xf4);
		unmapped = -1;
		nne_osal_fb_munmap_viraddr();
		return unmapped;
	}
	if (unmapped != 0) {
		ak_print(0x2e, 1,
			 "[%s:%d] ret = %d NPU_NNE_DESTROY_CH failed \n",
			 __func__, 0xf7, unmapped);
		unmapped = -1;
	}
	nne_osal_fb_munmap_viraddr();
	return unmapped;
}

int NNE_Run_Interrupt(void *handle, void *input_blobs, void *output_blobs)
{
	struct blob_vector {
		uint32_t count;
		uint32_t blobs[12][10];
	} output, *input = input_blobs, *destination = output_blobs;
	struct run_request {
		void *handle;
		struct blob_vector input;
		int type;
		struct blob_vector *output;
		unsigned int *fds;
		int *result;
	} request;
	unsigned int fds[12];
	int result = 0;
	unsigned int i;

	request.input.count = input->count;
	memcpy(request.input.blobs, input->blobs, input->count * 40);
	request.handle = handle;
	request.type = 0;
	request.output = &output;
	request.fds = fds;
	request.result = &result;
	if (ak_npu_command  (0xc1f84e32UL, (unsigned long)&request) != 0) {
		ak_print(0x2e, 1, "[%s:%d] ak_npu_command failed \n", __func__, 0x125);
		result = -1;
	} else if (result != 0) {
		ak_print(0x2e, 1, "[%s:%d] ret = %d IOC_NNE_RUN_INTERRUPT failed \n", __func__, 0x128, result);
		result = -1;
	}
	nne_osal_fb_munmap_viraddr();
	destination->count = output.count;
	for (i = 0; i < output.count; ++i) {
		uint32_t offset = output.blobs[i][0];
		uint32_t size = output.blobs[i][2];
		void *mapping;
		mmpAddr[i * 3 + 2] = offset;
		mmpAddr[i * 3 + 1] = size;
		mapping = osal_fb_mmap_viraddr(offset + size, fds[i]);
		output.blobs[i][0] = (uint32_t)(uintptr_t)mapping + offset;
		mmpAddr[i * 3] = (int)(uintptr_t)mapping;
		memcpy(destination->blobs[i], output.blobs[i], 40);
	}
	return result;
}

int NNE_Run(void *handle, void *input_blobs, void *output_blobs)
{
	return NNE_Run_Interrupt(handle, input_blobs, output_blobs);
}

int NNE_Get_Model_Header(void *handle, void *header)
{
	int result = 0;
	struct {
		void *handle;
		void *header;
		int *result;
	} request;

	if (!handle || !header) {
		ak_print(0x2e, 1, "[%s:%d] input param is NULL \n", __func__, 0x14e);
		return -1;
	}
	request.handle = handle;
	request.header = header;
	request.result = &result;
	if (ak_npu_command(0xc00c4e33UL, (unsigned long)&request) != 0) {
		ak_print(0x2e, 1, "[%s:%d] ak_npu_command failed \n", __func__, 0x155);
		return -1;
	}
	if (result != 0) {
		ak_print(0x2e, 1, "[%s:%d] ret = %d IOC_NNE_GET_MODEL_HEADER failed \n", __func__, 0x158, result);
		return -1;
	}
	return 0;
}

const char *NNE_Get_Lib_Version(void)
{
	return nne_version;
}

