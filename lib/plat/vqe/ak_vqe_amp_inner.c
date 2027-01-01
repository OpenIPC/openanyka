// SPDX-License-Identifier: MIT
/* libplat_vqe/ak_vqe_amp_inner.c: reconstructed from the machine code of Anyka's AK3918AV130
 * libplat_vqe, which is published without its source.
 */
#include <stdint.h>
#include <string.h>
#include <stdio.h>
#include "ak_mem.h"
#include "ak_common.h"
#include "ak_log.h"

typedef int (*vqe_amp_write_t)(int fd, int command, void *data, int size);
typedef int (*vqe_amp_copy_t)(void *destination, int element_size,
			      int element_count, const void *source);
typedef int (*generic_write_t)(const void *source, int element_size,
			       int element_count, void *destination);

int memcpy_adapter(void *destination, int element_size, int element_count, const void *source);
size_t fwrite_adapter(const void *ptr, size_t size, size_t count, FILE *stream);
static int VqeAmpDeinit(void *result, uint32_t fill, uint32_t state, int *data_fd, int *attr_fd);
static int VqeAmpInit(void *funs, void *fill, void *state, int data_channel, int attr_channel, void *user, int *data_fd, int *attr_fd);
static int VqeAmpSendData(uint32_t *write_slot, void *fill, void *result, uint32_t *w_index, int fd, const void *data, uint32_t len, uint64_t timestamp, int command);
static int VqeAmpGetData(uint32_t amp_enable, void *rpmsg_ion, int *r_index, int out_buf_len, void *data_out, int *out_len, uint64_t *ts, vqe_amp_copy_t copy);
int generic_write(void *destination, int element_size, int element_count, const void *source, generic_write_t write);
int VqeAmpAiInit(void *user);
int VqeAmpAiDeinit(void);
int VqeAmpAiSendData(void *data, int len, uint64_t timestamp);
int VqeAmpAiGetData(void *data_out, int *out_len, uint64_t *ts, int out_buf_len);
int VqeAmpAoInit(void *user);
int VqeAmpAoDeinit(void);
int VqeAmpAoSendData(unsigned char *data, int len, unsigned long long ts);
int VqeAmpAoGetData(void *data_out, int *out_len, uint64_t *ts, int out_buf_len);
int VqeAmpLoopbackInit(void);
int VqeAmpLoopbackDeinit(void);
int VqeAmpLoopbackSendData(void *data, int len, uint64_t timestamp);
int VqeAmpDumpInit(const uint32_t *values);
int VqeAmpDumpDeinit(void);
int VqeAmpDumpGetData(FILE *stream, int *len, uint64_t *ts, int index, int size);
int VqeAmpRpmsgRegister(int user, int *callbacks);
int VqeAmpGetParam(int amp, int command, void *param, unsigned int *size);
int VqeAmpWriteData(int amp, int command, void *data, int size);

static int RpmsgWriteErrFlay;
static uint64_t pre_ts;
static void *RpmsgIonAiResult;
static void *RpmsgIonAiFill;
static uint32_t adc_rpmsg_fun[8];
static uint32_t RpmsgIonAiWIndex;
static int RpmsgIonAiRIndex;
static void *RpmsgIonAoResult;
static void *RpmsgIonAoFill;
static uint32_t dac_rpmsg_fun[8];
static uint32_t RpmsgIonAoWIndex;
static int RpmsgIonAoRIndex;
static void *RpmsgIonLoopbackFill;
static uint32_t RpmsgIonLoopbackWIndex;
static void *DumpRbIon[17];
static int dump_ion_r_index[17];
static int VqeAmpInit(void *result, void *fill, void *state, int direction,
		       int channel, void *user, int *data_fd, int *attr_fd);
static int RpmsgAdcAttrChFd;
static int RpmsgAdcDataChFd;
static int VqeAmpDeinit(void *result, uint32_t fill, uint32_t state,
			int *data_fd, int *attr_fd);
static int VqeAmpSendData(uint32_t *write_slot, void *fill, void *result,
			  uint32_t *w_index, int fd, const void *data,
			  uint32_t len, uint64_t timestamp, int command);
static int VqeAmpGetData(uint32_t amp_enable, void *rpmsg_ion, int *r_index,
			 int out_buf_len, void *data_out, int *out_len,
			 uint64_t *ts, vqe_amp_copy_t copy);
extern int memcpy_adapter(void *destination, int element_size,
			  int element_count, const void *source);
static int RpmsgDacAttrChFd;
static int RpmsgDacDataChFd;
extern size_t fwrite_adapter(const void *ptr, size_t size, size_t count,
			     FILE *stream);

/* SDK ak_vqe_amp_inner.o .data */
static int RpmsgAdcAttrChFd = -1;
static int RpmsgAdcDataChFd = -1;
static int RpmsgDacAttrChFd = -1;
static int RpmsgDacDataChFd = -1;
static int RpmsgWriteErrFlay;
static uint64_t pre_ts;
static void *RpmsgIonAiResult;
static void *RpmsgIonAiFill;
static uint32_t adc_rpmsg_fun[8];
static uint32_t RpmsgIonAiWIndex;
static int RpmsgIonAiRIndex;
static void *RpmsgIonAoResult;
static void *RpmsgIonAoFill;
static uint32_t dac_rpmsg_fun[8];
static uint32_t RpmsgIonAoWIndex;
static int RpmsgIonAoRIndex;
static void *RpmsgIonLoopbackFill;
static uint32_t RpmsgIonLoopbackWIndex;
static void *DumpRbIon[17];
static int dump_ion_r_index[17];

int memcpy_adapter(void *destination, int element_size, int element_count,
		   const void *source)
{
	int length = element_count * element_size;

	memcpy(destination, source, length);
	return length;
}

size_t fwrite_adapter(const void *ptr, size_t size, size_t count, FILE *stream)
{
	return fwrite(ptr, size, count, stream);
}

static int VqeAmpDeinit(void *result, uint32_t fill, uint32_t state,
                 int *data_fd, int *attr_fd)
{
    uint32_t *ops = result;
    int (*write_data)(int, int, void *, int) =
        (int (*)(int, int, void *, int))(uintptr_t)ops[6];
    int (*close_channel)(int);
    int (*deinit)(void);
    uint32_t message[2] = { 0x68, 0x61 };
    int status;

    if (write_data)
        write_data(*data_fd, 0x61, message, sizeof(message));
    if (fill)
        ak_mem_dma_free((void *)(uintptr_t)fill);
    if (state)
        ak_mem_dma_free((void *)(uintptr_t)state);
    close_channel = (int (*)(int))(uintptr_t)ops[4];
    if (close_channel) {
        close_channel(*data_fd);
        close_channel = (int (*)(int))(uintptr_t)ops[4];
        close_channel(*attr_fd);
    }
    deinit = (int (*)(void))(uintptr_t)ops[2];
    status = deinit ? deinit() : 0x19000010;
    *data_fd = -1;
    *attr_fd = -1;
    return status;
}

/*
 * funs is an rpmsg function table of eight entries:
 *   1 amp_msg_enable, 2 amp disable, 3 create channel fd,
 *   4 destroy channel, 6 write
 * fill and state are the addresses of the ion buffer pointers
 * (RpmsgIonA*Fill and RpmsgIonA*Result).
 */
static int VqeAmpInit(void *funs, void *fill, void *state, int data_channel,
	       int attr_channel, void *user, int *data_fd, int *attr_fd)
{
	uint32_t *ops = funs;
	void **fill_slot = fill;
	void **result_slot = state;
	int attempt;
	int result;

	if (*data_fd != -1 || *attr_fd != -1) {
		ak_print(25, 6, "[%s:%d] ERROR: Amp already open!\n",
			 "VqeAmpInit", 0xbc);
		return 0x19000010;
	}

	/* RetryOpenAmp(), inlined in the stock binary. */
	if (!ops[1]) {
		ak_print(25, 6,
			 "[%s:%d] ERROR: amp_msg_enable function is NULL\n",
			 "RetryOpenAmp", 0x63);
		return 0x19000010;
	}
	((int (*)(int))(uintptr_t)ops[4])(*data_fd);
	((int (*)(int))(uintptr_t)ops[4])(*attr_fd);
	((int (*)(void))(uintptr_t)ops[2])();
	for (attempt = 1; attempt != 6; attempt++) {
		if (((int (*)(void))(uintptr_t)ops[1])() != 0) {
			ak_print(25, 1,
				 "[%s:%d] amp_msg_enable failed (attempt %d/%d)\n",
				 "RetryOpenAmp", 0x74, attempt, 5);
			ak_sleep_ms(100);
			continue;
		}
		ak_print(25, 3, "[%s:%d] VQE AMP open success!\n",
			 "RetryOpenAmp", 0x78);
		if (((int (*)(int *, int))(uintptr_t)ops[3])(data_fd,
							    data_channel) != 0 ||
		    *data_fd == -1) {
			ak_print(25, 1,
				 "[%s:%d] ak_rpmsg_create_chFd failed (attempt %d/%d)\n",
				 "RetryOpenAmp", 0x7e, attempt, 5);
			if (ops[2])
				((int (*)(void))(uintptr_t)ops[2])();
			ak_sleep_ms(100);
			continue;
		}
		if (((int (*)(int *, int))(uintptr_t)ops[3])(attr_fd,
							    attr_channel) != 0 ||
		    *attr_fd == -1) {
			ak_print(25, 1,
				 "[%s:%d] ak_rpmsg_create_chFd failed (attempt %d/%d)\n",
				 "RetryOpenAmp", 0x8b, attempt, 5);
			if (ops[4]) {
				((int (*)(int))(uintptr_t)ops[4])(*data_fd);
				*data_fd = -1;
			}
			if (ops[2])
				((int (*)(void))(uintptr_t)ops[2])();
			ak_sleep_ms(100);
			continue;
		}
		break;
	}
	if (attempt == 6) {
		ak_print(25, 1,
			 "[%s:%d] VQE AMP init failed after %d attempts\n",
			 "RetryOpenAmp", 0x9e, 5);
		return 0x1900000f;
	}

	if (!ops[6]) {
		ak_print(25, 1,
			 "[%s:%d] ERRROR: amp_write function is NULL\n",
			 "VqeAmpInit", 0xc9);
		result = 0x19000010;
		goto fail;
	}
	result = ((int (*)(int, int, void *, int))(uintptr_t)ops[6])(
			*data_fd, 0x60, user, 0x44);
	if (result != 0) {
		/* The message says "amp_read" although this is the write. */
		ak_print(25, 1, "[%s:%d] ERRROR: amp_read function timeout\n",
			 "VqeAmpInit", 0xce);
		goto fail;
	}

	*fill_slot = ak_mem_dma_alloc_(25, 0x5024, "VqeAmpInit",
				       ak_get_os_timestamp());
	if (!*fill_slot) {
		/* Both messages say "adc", also for the DAC side. */
		ak_print(25, 1, "[%s:%d] ERRROR: adc RpmsgIonFill is NULL\n",
			 "VqeAmpInit", 0xd6);
		result = 0x102;
		goto fail;
	}
	*result_slot = ak_mem_dma_alloc_(25, 0x5024, "VqeAmpInit",
					 ak_get_os_timestamp());
	if (!*result_slot) {
		ak_print(25, 1, "[%s:%d] ERRROR: adc RpmsgIonResult is NULL\n",
			 "VqeAmpInit", 0xdd);
		result = 0x102;
		goto fail;
	}
	return result;

fail:
	if (!ops[4]) {
		ak_print(25, 1,
			 "[%s:%d] ERRROR: amp_destroy_ch function is NULL\n",
			 "VqeAmpInit", 0xef);
		/* Replaces the original error code. */
		result = 0x19000010;
	} else {
		if (*data_fd != -1) {
			((int (*)(int))(uintptr_t)ops[4])(*data_fd);
			*data_fd = -1;
		}
		if (*attr_fd != -1) {
			((int (*)(int))(uintptr_t)ops[4])(*attr_fd);
			*attr_fd = -1;
		}
	}
	/* Vendor bug: the freed buffer pointers are not cleared. */
	if (*fill_slot)
		ak_mem_dma_free(*fill_slot);
	if (*result_slot)
		ak_mem_dma_free(*result_slot);
	return result;
}

/*
 * write_slot points at the write callback entry (index 6) of an rpmsg
 * function table. fill is a ring of 0x5024 bytes; *w_index is its write
 * position. result may be NULL.
 */
static int VqeAmpSendData(uint32_t *write_slot, void *fill, void *result,
		   uint32_t *w_index, int fd, const void *data, uint32_t len,
		   uint64_t timestamp, int command)
{
	struct {
		uint32_t fill_paddr;
		uint32_t result_paddr;
		uint32_t len;
		uint32_t field_c;
		uint64_t timestamp;
	} message;
	unsigned long paddr;
	int ret;

	if (*write_slot == 0)
		return 0x19000010;
	if (fill == 0) {
		ak_print(25, 1,
			 "[%s:%d] NULL == RpmsgIonFill, RpmsgChFd=%d, cmd_id=%d\n",
			 "VqeAmpSendData", 0x164, fd, command);
		return 0x100;
	}

	if (len + *w_index > 0x5024)
		*w_index = 0;
	memcpy((uint8_t *)fill + *w_index, data, len);

	paddr = 0;
	ak_mem_dma_vaddr2paddr(fill, &paddr);
	message.fill_paddr = paddr + *w_index;
	message.result_paddr = 0;
	message.len = len;
	message.field_c = 0;
	message.timestamp = timestamp;
	if (result != 0) {
		/* Vendor bug: on failure paddr still holds the fill address. */
		ak_mem_dma_vaddr2paddr(result, &paddr);
		message.result_paddr = paddr;
	}
	*w_index += len;

	ret = ((vqe_amp_write_t)(uintptr_t)*write_slot)(fd, command, &message,
							sizeof(message));
	if (ret != 0) {
		RpmsgWriteErrFlay = 1;
		ak_print(25, 1, "[%s:%d] ERROR: amp_msg_write error, ret =%d\n",
			 "VqeAmpSendData", 0x169, ret);
		return ret;
	}
	RpmsgWriteErrFlay = 0;
	return 0;
}

/*
 * Takes one packet from a 0x5024 byte ion ring. A packet is a 2 byte state
 * (0x11 valid), an 8 byte timestamp, a 4 byte length and the data.
 */
static int VqeAmpGetData(uint32_t amp_enable, void *rpmsg_ion, int *r_index,
		  int out_buf_len, void *data_out, int *out_len, uint64_t *ts,
		  vqe_amp_copy_t copy)
{
	const uint8_t *ion = rpmsg_ion;
	uint16_t stat = 0;
	int index;
	int end;
	int line;

	if (!amp_enable)
		return 0x19000010;
	index = *r_index;
	if (!rpmsg_ion) {
		ak_print(25, 1, "[%s:%d] RpmsgIon is NULL \n",
			 "VqeAmpGetData", 0x1f0);
		*r_index = index;
		return 0;
	}

	if (index > 0x5016) {
		end = 14;
		index = 0;
	} else {
		end = index + 14;
	}
	if (out_buf_len + end > 0x5024) {
		ak_print(25, 3,
			 "[%s:%d] RpmsgIon_r_index_ai=%d, s32OutBufLen=%d\n",
			 "VqeAmpGetData", 0x192, index, out_buf_len);
		index = 0;
	}

	memcpy(&stat, ion + index, 2);
	if (stat == 0xff) {
		ak_print(25, 2, "[%s:%d] 0xFF == ion_stat \n",
			 "VqeAmpGetData", 0x198);
		goto no_packet;
	}
	if (stat != 0x11) {
		ak_print(25, 4,
			 "[%s:%d] ion_stat =%x, RpmsgIon_r_index_ai=%d\n",
			 "VqeAmpGetData", 0x1e5, stat, index);
		goto no_packet;
	}

	memcpy(ts, ion + index + 2, 8);
	memcpy(out_len, ion + index + 10, 4);
	if ((uint32_t)(*out_len - 1) <= 0xfff) {
		if (pre_ts == 0) {
			pre_ts = *ts;
		} else if (*ts <= pre_ts) {
			*out_len = 0;
			*r_index = index;
			return 0;
		}
		copy(data_out, 1, *out_len, ion + index + 14);
		index += 14 + *out_len;
		pre_ts = *ts;
		*r_index = index;
		return 0;
	}

	/* Bad length: restart from the beginning of the ring. */
	ak_print(25, 2, "[%s:%d] wrong len=%d, RpmsgIon_r_index_ai=%d \n",
		 "VqeAmpGetData", 0x1b7, *out_len, index);
	memcpy(&stat, ion, 2);
	if (stat == 0xff)
		goto restart_empty;
	if (stat == 0x11) {
		memcpy(ts, ion + 2, 8);
		memcpy(out_len, ion + 10, 4);
		if ((uint32_t)(*out_len - 1) <= 0xfff) {
			if (pre_ts == 0)
				pre_ts = *ts;
			else if (*ts <= pre_ts)
				goto restart_empty;
			copy(data_out, 1, *out_len, ion + 14);
			index = *out_len + 14;
			pre_ts = *ts;
			*r_index = index;
			return 0;
		}
		line = 0x1d7;
	} else {
		line = 0x1de;
	}
	*out_len = 0;
	ak_print(25, 1, "[%s:%d] err------ \n", "VqeAmpGetData", line);
	*r_index = 0;
	return 0;

restart_empty:
	*out_len = 0;
	*r_index = 0;
	return 0;

no_packet:
	*out_len = 0;
	*r_index = index;
	return RpmsgWriteErrFlay != 0 ? 0x1900000f : 0;
}

/*
 * Calls write with the first and fourth arguments exchanged and returns its
 * result. It turns the (destination, size, count, source) order of the ring
 * copy callbacks into the fwrite() order. Nothing in the SDK archives
 * references this function.
 */
int generic_write(void *destination, int element_size, int element_count,
		  const void *source, generic_write_t write)
{
	return write(source, element_size, element_count, destination);
}

int VqeAmpAiInit(void *user)
{
	return VqeAmpInit(adc_rpmsg_fun, &RpmsgIonAiFill, &RpmsgIonAiResult,
		   0, 1, user, &RpmsgAdcDataChFd, &RpmsgAdcAttrChFd);
}

int VqeAmpAiDeinit(void)
{
	int result = VqeAmpDeinit(adc_rpmsg_fun, (uint32_t)RpmsgIonAiFill,
			  (uint32_t)RpmsgIonAiResult,
			  &RpmsgAdcDataChFd, &RpmsgAdcAttrChFd);
	RpmsgIonAiFill = 0;
	RpmsgIonAiResult = 0;
	return result;
}

int VqeAmpAiSendData(void *data, int len, uint64_t timestamp)
{
	(void)&RpmsgWriteErrFlay; /* Stock section anchor. */
	(void)&RpmsgAdcAttrChFd; /* Stock section anchor. */
	return VqeAmpSendData(&adc_rpmsg_fun[6], RpmsgIonAiFill,
			      RpmsgIonAiResult, &RpmsgIonAiWIndex,
			      RpmsgAdcDataChFd, data, len, timestamp, 0x74);
}

int VqeAmpAiGetData(void *data_out, int *out_len, uint64_t *ts,
		    int out_buf_len)
{
	(void)&RpmsgWriteErrFlay; /* Stock section anchor. */
	/* Entry 1 (amp_msg_enable) is only tested for presence. */
	return VqeAmpGetData(adc_rpmsg_fun[1], RpmsgIonAiResult,
			     &RpmsgIonAiRIndex, out_buf_len, data_out, out_len,
			     ts, memcpy_adapter);
}

int VqeAmpAoInit(void *user)
{
	return VqeAmpInit(dac_rpmsg_fun, &RpmsgIonAoFill, &RpmsgIonAoResult,
		   2, 3, user, &RpmsgDacDataChFd, &RpmsgDacAttrChFd);
}

int VqeAmpAoDeinit(void)
{
	int result = VqeAmpDeinit(dac_rpmsg_fun, (uint32_t)RpmsgIonAoFill,
			  (uint32_t)RpmsgIonAoResult,
			  &RpmsgDacDataChFd, &RpmsgDacAttrChFd);
	RpmsgIonAoFill = 0;
	RpmsgIonAoResult = 0;
	return result;
}

int VqeAmpAoSendData(unsigned char *data, int len, unsigned long long ts)
{
	(void)&RpmsgWriteErrFlay; /* Stock section anchor. */
	(void)&RpmsgAdcAttrChFd; /* Stock section anchor. */
	return VqeAmpSendData(&dac_rpmsg_fun[6], RpmsgIonAoFill,
			      RpmsgIonAoResult, &RpmsgIonAoWIndex,
			      RpmsgDacDataChFd, data, len, ts, 0x75);
}

int VqeAmpAoGetData(void *data_out, int *out_len, uint64_t *ts,
		    int out_buf_len)
{
	(void)&RpmsgWriteErrFlay; /* Stock section anchor. */
	/* Entry 1 (amp_msg_enable) is only tested for presence. */
	return VqeAmpGetData(dac_rpmsg_fun[1], RpmsgIonAoResult,
			     &RpmsgIonAoRIndex, out_buf_len, data_out, out_len,
			     ts, memcpy_adapter);
}

int VqeAmpLoopbackInit(void)
{
	RpmsgIonLoopbackFill = ak_mem_dma_alloc_(25, 0x5024,
						"VqeAmpLoopbackInit",
						ak_get_os_timestamp());
	if (RpmsgIonLoopbackFill == 0) {
		ak_print(25, 1, "[%s:%d] Loopback RpmsgIonFill is NULL\n",
			 "VqeAmpLoopbackInit", 0x278);
		return -1;
	}
	return 0;
}

int VqeAmpLoopbackDeinit(void)
{
	if (RpmsgIonLoopbackFill != 0) {
		ak_mem_dma_free(RpmsgIonLoopbackFill);
		RpmsgIonLoopbackFill = 0;
	}
	return 0;
}

int VqeAmpLoopbackSendData(void *data, int len, uint64_t timestamp)
{
	(void)&RpmsgWriteErrFlay; /* Stock section anchor. */
	(void)&RpmsgAdcAttrChFd; /* Stock section anchor. */
	return VqeAmpSendData(&adc_rpmsg_fun[6], RpmsgIonLoopbackFill, 0,
			      &RpmsgIonLoopbackWIndex, RpmsgAdcDataChFd,
			      data, len, timestamp, 0x76);
}

int VqeAmpDumpInit(const uint32_t *values)
{
    uint32_t message[34];
    int (*write_data)(int, int, void *, int);
    unsigned int i;

    (void)&RpmsgWriteErrFlay; /* Stock section anchor. */
    memset(message, 0, sizeof(message));
    if (!adc_rpmsg_fun[6]) {
        ak_print(25, 1, "[%s:%d] ERRROR: amp_write function is NULL\n",
                 "VqeAmpDumpInit", 0x2ab);
        return 0x19000010;
    }
    for (i = 0; i < 17; ++i) {
        DumpRbIon[i] = ak_mem_dma_alloc_(25, 0x5024, "VqeAmpDumpInit",
                                         ak_get_os_timestamp());
        if (!DumpRbIon[i])
            ak_print(25, 1, "[%s:%d] DumpRbIon[%d] is NULL\n",
                     "VqeAmpDumpInit", 0x2b5, i);
        message[i] = values[i];
        message[17 + i] = (uint32_t)(uintptr_t)DumpRbIon[i];
    }
    write_data =
        (int (*)(int, int, void *, int))(uintptr_t)adc_rpmsg_fun[6];
    return write_data(RpmsgAdcDataChFd, 0x7b, message, sizeof(message));
}

int VqeAmpDumpDeinit(void)
{
    uint8_t message[136];
    int (*write_data)(int, int, void *, int) =
        (int (*)(int, int, void *, int))(uintptr_t)adc_rpmsg_fun[6];
    int result;
    unsigned int i;

    (void)&RpmsgWriteErrFlay; /* Stock section anchor. */
    memset(message, 0, sizeof(message));
    if (!write_data) {
        ak_print(25, 1, "[%s:%d] ERRROR: amp_write function is NULL\n",
                 "VqeAmpDumpDeinit", 0x2cf);
        return 0x19000010;
    }
    result = write_data(RpmsgAdcDataChFd, 0x7c, message, sizeof(message));
    for (i = 0; i < 17; ++i)
        if (DumpRbIon[i])
            ak_mem_dma_free(DumpRbIon[i]);
    return result;
}

int VqeAmpDumpGetData(FILE *stream, int *len, uint64_t *ts, int index,
		      int size)
{
	(void)&RpmsgWriteErrFlay; /* Stock section anchor. */
	/*
	 * Vendor bug: the copy callback gets (stream, 1, len, data), but
	 * fwrite_adapter passes that straight to fwrite(), which takes the
	 * data first and the stream last.
	 */
	return VqeAmpGetData(adc_rpmsg_fun[1], DumpRbIon[index],
			     &dump_ion_r_index[index], size, stream, len, ts,
			     (vqe_amp_copy_t)(uintptr_t)fwrite_adapter);
}

int VqeAmpRpmsgRegister(int user, int *callbacks)
{
    (void)&RpmsgWriteErrFlay; /* Stock section anchor. */
    if (!callbacks) {
        ak_print(25, 1, "[%s:%d] ERROR: amp_reg is NULL\n",
                 "VqeAmpRpmsgRegister", 0x2f7);
        return 0x100;
    }
    if (!callbacks[0] || !callbacks[1] || !callbacks[2] || !callbacks[3] ||
        !callbacks[4] || !callbacks[5] || !callbacks[6] || !callbacks[7]) {
        ak_print(25, 1, "[%s:%d] ERROR: amp_reg member is NULL\n",
                 "VqeAmpRpmsgRegister", 0x302);
        return 0x100;
    }
    if (user == 0) {
        adc_rpmsg_fun[0] = callbacks[0];
        adc_rpmsg_fun[1] = callbacks[1];
        adc_rpmsg_fun[2] = callbacks[2];
        adc_rpmsg_fun[3] = callbacks[3];
        adc_rpmsg_fun[4] = callbacks[4];
        adc_rpmsg_fun[5] = callbacks[5];
        adc_rpmsg_fun[6] = callbacks[6];
        adc_rpmsg_fun[7] = callbacks[7];
    } else {
        dac_rpmsg_fun[0] = callbacks[0];
        dac_rpmsg_fun[1] = callbacks[1];
        dac_rpmsg_fun[2] = callbacks[2];
        dac_rpmsg_fun[3] = callbacks[3];
        dac_rpmsg_fun[4] = callbacks[4];
        dac_rpmsg_fun[5] = callbacks[5];
        dac_rpmsg_fun[6] = callbacks[6];
        dac_rpmsg_fun[7] = callbacks[7];
    }
    return 0;
}

int VqeAmpGetParam(int amp, int command, void *param, unsigned int *size)
{
    uint32_t *ops = amp ? dac_rpmsg_fun : adc_rpmsg_fun;
    int (*get_param)(int, int, void *, unsigned int *) =
        (int (*)(int, int, void *, unsigned int *))(uintptr_t)ops[7];
    (void)&RpmsgWriteErrFlay; /* Stock section anchor. */
    if (!get_param)
        return 0x19000010;
    return get_param(amp ? RpmsgDacAttrChFd : RpmsgAdcAttrChFd,
                     command, param, size);
}

int VqeAmpWriteData(int amp, int command, void *data, int size)
{
    uint32_t *ops = amp ? dac_rpmsg_fun : adc_rpmsg_fun;
    int (*write_data)(int, int, void *, int) =
        (int (*)(int, int, void *, int))(uintptr_t)ops[6];
    (void)&RpmsgWriteErrFlay; /* Stock section anchor. */
    if (!write_data)
        return 0x19000010;
    return write_data(amp ? RpmsgDacDataChFd : RpmsgAdcDataChFd,
                      command, data, size);
}

