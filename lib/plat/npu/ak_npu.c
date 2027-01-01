// SPDX-License-Identifier: MIT
/* libplat_npu/ak_npu.c: reconstructed from the machine code of Anyka's AK3918AV130
 * libplat_npu, which is published without its source.
 */
#include "ak_thread.h"
#include "ak_npu.h"
#include <errno.h>
#include <fcntl.h>
#include <string.h>
#include <sys/ioctl.h>
#include "ak_common.h"
#include "ak_log.h"
#include <unistd.h>

/* _IOWR('N', 0x11, int), IOC_NPU_INIT in ak_npu_uapi.h */
#define IOC_NPU_INIT	_IOWR('N', 0x11, int)
/* _IO('N', 0x12), IOC_NPU_DEINIT in ak_npu_uapi.h */
#define IOC_NPU_DEINIT	_IO('N', 0x12)

struct npu_ctrl_info {
	ak_rwlock_t lock;	/* 0x00 */
	int init;		/* 0x20 */
	int fd;			/* 0x24 */
};

const char *ak_npu_get_version(void);
const char *ak_npu_get_nne_version(void);
int ak_npu_init(void);
int ak_npu_deinit(void);
int ak_npu_reset_hw(void);
int ak_npu_command(unsigned long cmd, unsigned long arg);

static const char npu_version[20];
extern const char *NNE_Get_Lib_Version(void);
static struct npu_ctrl_info npu_ctrl;
extern int NNE_Init(void *arg);
extern int NNE_DeInit(void);

/* SDK ak_npu.o .rodata+0x0 (20 bytes) and .bss+0x0 (40 bytes). */
static const char npu_version[20] = "libplat_npu V2.0.05";
static struct npu_ctrl_info npu_ctrl;

const char *ak_npu_get_version(void)
{
	return npu_version;
}

/* stock: tail call (ldr r3, =NNE_Get_Lib_Version; bx r3), r0 passes through */
const char *ak_npu_get_nne_version(void)
{
	return NNE_Get_Lib_Version();
}

int ak_npu_init(void)
{
	int ret = 0;
	int nne_arg[10];

	ak_print(MODULE_ID_NPU, LOG_LEVEL_NOTICE, "[%s:%d] npu_version %s\n",
		 __func__, 67, npu_version);

	if (npu_ctrl.init) {
		ak_print(MODULE_ID_NPU, LOG_LEVEL_ERROR,
			 "[%s:%d] plat npu is already in work\n", __func__, 98);
		return AK_FAILED;
	}

	ak_thread_rwlock_init(&npu_ctrl.lock, NULL);
	ak_thread_rwlock_wrlock(&npu_ctrl.lock);

	npu_ctrl.fd = ak_open("/dev/npu", O_RDWR);
	if (npu_ctrl.fd < 0) {
		ak_print(MODULE_ID_NPU, LOG_LEVEL_ERROR,
			 "[%s:%d] %s device open fail\n", __func__, 74,
			 "/dev/npu");
		ret = ERROR_TYPE_DEV_OPEN_FAILED;
	} else if (ioctl(npu_ctrl.fd, IOC_NPU_INIT, &ret) < 0) {
		/* vendor bug: the fd stays open on this and the later failures */
		ak_print(MODULE_ID_NPU, LOG_LEVEL_ERROR,
			 "[%s:%d] dev npu init ioctl failed error %s\n",
			 __func__, 80, strerror(errno));
		ret = ERROR_NPU_DEV_INIT;
	} else if (ret) {
		ak_print(MODULE_ID_APP, LOG_LEVEL_ERROR,
			 "[%s:%d] ak_npu_init failed\n", __func__, 85);
	} else {
		ret = NNE_Init(nne_arg);
		if (ret == 0)
			npu_ctrl.init = 1;
		else
			ak_print(MODULE_ID_APP, LOG_LEVEL_ERROR,
				 "[%s:%d] NNE_Init failed\n", __func__, 91);
	}

	ak_thread_rwlock_unlock(&npu_ctrl.lock);
	return ret;
}

int ak_npu_deinit(void)
{
	int ret = 0;

	if (!npu_ctrl.init) {
		ak_print(MODULE_ID_NPU, LOG_LEVEL_ERROR,
			 "[%s:%d] npu is already deinit or not init\n",
			 __func__, 145);
		ret = ERROR_NPU_DEV_DEINIT;
		/* vendor bug: unlocks a lock this path never took */
		goto out;
	}

	ak_thread_rwlock_wrlock(&npu_ctrl.lock);

	if (npu_ctrl.fd > 0) {
		if (ioctl(npu_ctrl.fd, IOC_NPU_DEINIT, &ret) < 0) {
			ak_print(MODULE_ID_NPU, LOG_LEVEL_ERROR,
				 "[%s:%d] dev npu deinit ioctl failed error %s\n",
				 __func__, 121, strerror(errno));
			ret = ERROR_NPU_DEV_DEINIT;
			goto out;
		}
		if (ret) {
			ak_print(MODULE_ID_APP, LOG_LEVEL_ERROR,
				 "[%s:%d] ak_npu_deinit failed\n",
				 __func__, 126);
			goto out;
		}
		close(npu_ctrl.fd);
		npu_ctrl.fd = 0;
	}

	ret = NNE_DeInit();
	if (ret) {
		ak_print(MODULE_ID_APP, LOG_LEVEL_ERROR,
			 "[%s:%d] NNE_DeInit failed\n", __func__, 135);
		goto out;
	}

	npu_ctrl.init = 0;
	ak_thread_rwlock_unlock(&npu_ctrl.lock);
	ak_thread_rwlock_destroy(&npu_ctrl.lock);
	return ret;

out:
	ak_thread_rwlock_unlock(&npu_ctrl.lock);
	return ret;
}

int ak_npu_reset_hw(void)
{
	int fd;
	int ret;
	int rc;

	ak_thread_rwlock_rdlock(&npu_ctrl.lock);
	fd = npu_ctrl.fd;
	if (fd > 0) {
		ret = ioctl(fd, 0x4e13);
		if (ret < 0) {
			ak_print(MODULE_ID_NPU, LOG_LEVEL_ERROR,
				 "[%s:%d]  dev npu reset_hw ioctl failed error %s\n",
				 __func__, 167, strerror(errno));
			rc = ERROR_NPU_RESET_HW;
		} else {
			/*
			 * Suspected vendor bug: a successful ioctl also returns
			 * -1 here (stock: mvn r4, #0 on the ret >= 0 path).
			 * Kept as in the binary.
			 */
			rc = -1;
		}
	} else {
		ak_print(MODULE_ID_NPU, LOG_LEVEL_ERROR,
			 "[%s:%d]  device not open \n", __func__, 172);
		rc = ERROR_NPU_DEV_NOT_OPEN;
	}
	ak_thread_rwlock_unlock(&npu_ctrl.lock);
	return rc;
}

/* Not in ak_npu.h. The ioctl request and its argument are passed through. */
int ak_npu_command(unsigned long cmd, unsigned long arg)
{
	int fd;
	int ret;
	int rc;

	ak_thread_rwlock_rdlock(&npu_ctrl.lock);
	fd = npu_ctrl.fd;
	if (fd > 0) {
		ret = ioctl(fd, cmd, arg);
		if (ret < 0) {
			ak_print(MODULE_ID_NPU, LOG_LEVEL_ERROR,
				 "[%s:%d]  device ioctl command failed error code: %s\n",
				 __func__, 196, strerror(errno));
			rc = ERROR_NPU_IOCTL;
		} else {
			rc = 0;
		}
	} else {
		ak_print(MODULE_ID_NPU, LOG_LEVEL_ERROR,
			 "[%s:%d]  device npu not open ,should be npu init\n",
			 __func__, 201);
		rc = ERROR_NPU_DEV_NOT_OPEN;
	}
	ak_thread_rwlock_unlock(&npu_ctrl.lock);
	return rc;
}

