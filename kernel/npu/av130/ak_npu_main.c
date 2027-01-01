// SPDX-License-Identifier: GPL-2.0
/*
 * ak_npu for the Anyka AK3918AV130, Linux 4.4.
 * Reconstructed from the machine code of the vendor's ak_npu.ko, which is
 * published without its source.
 */
#include <linux/anon_inodes.h>
#include <linux/clk.h>
#include <linux/compiler.h>
#include <linux/completion.h>
#include <linux/delay.h>
#include <linux/dma-buf.h>
#include <linux/err.h>
#include <linux/errno.h>
#include <linux/fcntl.h>
#include <linux/file.h>
#include <linux/fs.h>
#include <linux/interrupt.h>
#include <linux/io.h>
#include <linux/kernel.h>
#include <linux/list.h>
#include <linux/miscdevice.h>
#include <linux/module.h>
#include <linux/mutex.h>
#include <linux/of.h>
#include <linux/of_irq.h>
#include <linux/platform_device.h>
#include <linux/printk.h>
#include <linux/reset.h>
#include <linux/sched.h>
#include <linux/semaphore.h>
#include <linux/slab.h>
#include <linux/string.h>
#include <linux/syscalls.h>
#include <linux/types.h>
#include <linux/uaccess.h>
#include <linux/vmalloc.h>
#include <uapi/linux/dma-buf.h>
#include <linux/module.h>
#include <linux/moduleparam.h>

struct ion_client;
struct ion_handle;
struct ion_device;

/*
 * The unlocked_ioctl of the NPU device. Command names, structs and the
 * 0x101..0x106 ERROR_NPU_* codes come from the SDK's ak_npu_uapi.h; the command
 * values, struct sizes and offsets match the binary. A call returns 0 when the
 * request was carried out, whatever its outcome: the outcome is an ERROR_NPU_*
 * code or a library result stored through the "ret" pointer of the request.
 *
 * The stock function has all of this inlined. The static functions below are
 * split out for reading. ak_npu_init, alloc_nna_create_chn_info,
 * ak_npu_ioctl_create_chn, ak_npu_ioctl_nna_process and ak_nne_create_ch are
 * names its logs pass; npu_ioctl_* and npu_set_param are not from the binary.
 *
 * g_bss_0000: +0x18 mutex, +0x24 ion client, +0xa0 NNA channel count, +0xac NNE
 * channel list, +0xb4 its count, +0xb8 dma pool in use, +0xc0 flags: bit 0 NPU
 * initialised, bit 1 NNA initialised.
 *
 * Suspected vendor bugs, kept:
 * - IOC_NNA_CREATE_CHN reads a NULL info after any failure to allocate or copy
 *   the request, so a bad user pointer oopses the kernel;
 * - model_num is not checked: 0 makes model_attr ZERO_SIZE_PTR, which
 *   ak_nna_create_chn() then reads, and a large one overflows the size;
 * - handles come from user space as kernel pointers and are used unchecked;
 * - ak_nne_create_ch() leaks its list object on every later failure, and the
 *   loaded model when NNE_Create_CH() fails;
 * - IOC_NNE_GET_MODEL_HEADER copies 48 bytes of which at most 28 are set, and
 *   IOC_NNA_GET_PARAM and IOC_NNA_PROCESS also copy unset memory on failure;
 * - an unknown command returns 0;
 * - the channel lists and counts are used without a lock.
 *
 * Uncertain: the binary shows only the kmalloc cache of the NNE list object (at
 * most 32 bytes). 12 bytes covers the fields used: +0 handle, +4 list node.
 */
#define IOC_NPU_GET_VERSION		0xc0044e10
#define IOC_NPU_INIT			0xc0044e11
#define IOC_NPU_DEINIT			0x00004e12
#define IOC_NPU_HW_RESET		0x00004e13
#define IOC_NNA_CREATE_CHN		0xc0a04e20
#define IOC_NNA_DESTROY_CHN		0xc0084e21
#define IOC_NNA_PROCESS			0xc03c4e22
#define IOC_NNA_GET_PARAM		0xc00c4e24
#define IOC_NNA_SET_PARAM		0xc0144e25
#define IOC_NNE_CREATE_CH		0xc0984e30
#define IOC_NNE_DESTROY_CH		0xc0084e31
#define IOC_NNE_RUN			0xc1f84e32
#define IOC_NNE_GET_MODEL_HEADER	0xc00c4e33
#define IOC_MEM_DMA_POOL_INIT		0xc0044e40
#define IOC_MEM_DMA_POOL_DESTROY	0x00004e41
#define IOC_MEM_DMA_POOL_STATUS		0xc0084e42
/*
 * The stock code widens to double and calls round(). The barrier stops gcc from
 * turning that into roundf(), which the module does not have.
 */
#define ROUND_FLOAT(value)						\
	({								\
		double d_ = (value);					\
									\
		OPTIMIZER_HIDE_VAR(d_);					\
		round(d_);						\
	})
/*
 * Divisors that a table limit or an output count can make 0. The module's
 * libgcc then gives quotient 0 and remainder 0 (__aeabi_idiv0 returns what
 * raise() returns, and raise() logs each time), so both go through the library
 * calls. The divmod calls return the remainder in r1, the high word of a u64.
 */
#define NNE_UREM(a, b)	((u32)(__aeabi_uidivmod(a, b) >> 32))
#define NNE_SREM(a, b)	((u32)(__aeabi_idivmod(a, b) >> 32))
/*
 * Both blocks go by value: op is 16 words, layer is 0x94 bytes. The callees
 * are declared with one u32 per word, which has the same AAPCS layout.
 */
#define OP_WORDS(op) \
	(op)[0], (op)[1], (op)[2], (op)[3], (op)[4], (op)[5], (op)[6], (op)[7], \
	(op)[8], (op)[9], (op)[10], (op)[11], (op)[12], (op)[13], (op)[14], (op)[15]
#define LAYER_WORDS(layer) \
	(layer)[0], (layer)[1], (layer)[2], (layer)[3], (layer)[4], (layer)[5], (layer)[6], (layer)[7], \
	(layer)[8], (layer)[9], (layer)[10], (layer)[11], (layer)[12], (layer)[13], (layer)[14], (layer)[15], \
	(layer)[16], (layer)[17], (layer)[18], (layer)[19], (layer)[20], (layer)[21], (layer)[22], (layer)[23], \
	(layer)[24], (layer)[25], (layer)[26], (layer)[27], (layer)[28], (layer)[29], (layer)[30], (layer)[31], \
	(layer)[32], (layer)[33], (layer)[34], (layer)[35], (layer)[36]
/* The callees take a 16-word op and a 37-word layer block by value. */
#define NNE_OP_PARAMS \
	u32 op0, u32 op1, u32 op2, u32 op3, \
	u32 op4, u32 op5, u32 op6, u32 op7, \
	u32 op8, u32 op9, u32 op10, u32 op11, \
	u32 op12, u32 op13, u32 op14, u32 op15
#define NNE_LAYER_PARAMS \
	u32 layer0, u32 layer1, u32 layer2, u32 layer3, \
	u32 layer4, u32 layer5, u32 layer6, u32 layer7, \
	u32 layer8, u32 layer9, u32 layer10, u32 layer11, \
	u32 layer12, u32 layer13, u32 layer14, u32 layer15, \
	u32 layer16, u32 layer17, u32 layer18, u32 layer19, \
	u32 layer20, u32 layer21, u32 layer22, u32 layer23, \
	u32 layer24, u32 layer25, u32 layer26, u32 layer27, \
	u32 layer28, u32 layer29, u32 layer30, u32 layer31, \
	u32 layer32, u32 layer33, u32 layer34, u32 layer35, \
	u32 layer36
#define NNE_OP_WORDS(o) \
	(o)[0], (o)[1], (o)[2], (o)[3], (o)[4], (o)[5], (o)[6], (o)[7], \
	(o)[8], (o)[9], (o)[10], (o)[11], (o)[12], (o)[13], (o)[14], (o)[15]
#define NNE_LAYER_WORDS(l) \
	(l)[0], (l)[1], (l)[2], (l)[3], (l)[4], (l)[5], (l)[6], (l)[7], \
	(l)[8], (l)[9], (l)[10], (l)[11], (l)[12], (l)[13], (l)[14], (l)[15], \
	(l)[16], (l)[17], (l)[18], (l)[19], (l)[20], (l)[21], (l)[22], (l)[23], \
	(l)[24], (l)[25], (l)[26], (l)[27], (l)[28], (l)[29], (l)[30], (l)[31], \
	(l)[32], (l)[33], (l)[34], (l)[35], (l)[36]
#define BLOB_W(blob)		(*(u16 *)((blob) + 2))
#define BLOB_H(blob)		(*(u16 *)((blob) + 4))
#define BLOB_C(blob)		(*(u16 *)((blob) + 6))
#define BLOB_BUFFER(blob)	(*(u16 *)((blob) + 8))
#define BLOB_SHIFT(blob)	(*(s16 *)((blob) + 0xe))

struct npu_model_attr {
	int env_mode;
	int model_type;
	int param[3];
};
struct npu_create_chn_info {
	struct {
		int model_num;
		struct npu_model_attr *model_attr;
	} attr;
	struct {
		union {
			char conf[128];
			u32 conf_buf[3];
		} conf_type;
		int conf_mode;
	} conf_info;
	void __user * __user *npu_handle;
	void __user * __user *nna_handle;
	unsigned long __user *channel_id;
	int __user *ret;
	unsigned int user_channel_id;
};
struct npu_nne_create_ch_info {
	struct {
		void *pData;
		unsigned long pa;
		unsigned int size;
	} model;
	char model_path[128];
	void * __user *nne_net_handle;
	unsigned long __user *channel_id;
	int __user *ret;
};

/*
 * ak_npu.ko: the objects no single function shows. Values, sizes and order come
 * from the stock .data, .rodata and .bss. The libgcc routines the stock module
 * carries are linked from the compiler's libgcc.
 */
/* Keep the shared helper macros defined for the translations that follow. */

int trace_level = 2;

/* .bss: 0x00, 0xcc, 0xf4 (exported), 0x134 and 0x1b4. */
u8 npu_state[0xcc] __aligned(8);
u32 npu_reg_list_addr[10];
u8 g_npu_dma_pool[0x40] __aligned(4);
char nne_lib_version[0x80];
void *nne_handle;

/*
 * Test frame sizes, under their stock names, and the SSD anchor tables between
 * them (grid sizes, anchor pairs, anchors per feature map).
 */
u16 face_det_anchor_nums[4] = { 3, 2, 2, 3 };
u16 FaceDet_test_frame_w = 320;
u16 FaceDet_test_frame_h = 180;
u16 face_det_grid_w[4] = { 120, 60, 30, 15 };
u16 face_det_grid_h[4] = { 68, 34, 17, 9 };
u16 face_det_anchors[20] = {
	10, 10, 16, 16, 24, 24, 32, 32, 48, 48,
	64, 64, 96, 96, 128, 128, 160, 160, 192, 192,
};
u16 person_face_320_grid_h[4] = { 68, 34, 17, 9 };
u16 person_face_320_grid_w[4] = { 120, 60, 30, 15 };
u16 person_face_320_anchors[36] = {
	12, 28, 28, 12, 10, 10, 16, 16, 24, 24,
	32, 60, 60, 32, 32, 32, 48, 48, 60, 120,
	120, 60, 64, 64, 96, 96, 128, 256, 256, 128,
	128, 128, 160, 160, 192, 192,
};
u16 person_face_320_anchor_nums[4] = { 5, 4, 4, 5 };
u16 person_face_480_grid_h[4] = { 34, 17, 9, 5 };
u16 person_face_480_grid_w[4] = { 60, 30, 15, 8 };
u16 person_face_480_anchors[42] = {
	10, 30, 16, 32, 30, 60, 12, 12, 24, 24,
	36, 36, 32, 96, 48, 96, 60, 120, 48, 48,
	64, 64, 60, 180, 80, 160, 96, 192, 96, 96,
	128, 128, 96, 270, 120, 240, 160, 160, 192, 192,
	256, 256,
};
u16 person_face_480_anchor_nums[4] = { 6, 5, 5, 5 };
u16 person_face_640_grid_h[5] = { 135, 68, 34, 17, 9 };
u16 person_face_640_grid_w[5] = { 240, 120, 60, 30, 15 };
u16 person_face_640_anchors[48] = {
	8, 24, 14, 28, 10, 10, 18, 18, 32, 32,
	28, 84, 40, 80, 56, 112, 48, 48, 64, 64,
	60, 180, 80, 160, 96, 192, 96, 96, 128, 128,
	96, 270, 120, 240, 160, 160, 192, 192, 256, 256,
	120, 360, 160, 320, 320, 320, 480, 480,
};
u16 person_face_640_anchor_nums[5] = { 5, 5, 5, 5, 4 };
u16 pet_person_320_grid_h[4] = { 23, 12, 6, 3 };
u16 pet_person_320_grid_w[4] = { 40, 20, 10, 5 };
u16 pet_person_320_anchors[36] = {
	12, 28, 28, 12, 10, 10, 16, 16, 24, 24,
	32, 60, 60, 32, 32, 32, 48, 48, 60, 120,
	120, 60, 64, 64, 96, 96, 128, 256, 256, 128,
	128, 128, 160, 160, 192, 192,
};
u16 pet_person_320_anchor_nums[4] = { 5, 4, 4, 5 };
u16 model_0a000010_grid_h[4] = { 68, 34, 17, 9 };
u16 model_0a000010_grid_w[4] = { 120, 60, 30, 15 };
u16 model_0a000010_anchors[26] = {
	10, 10, 16, 16, 24, 24, 32, 32, 48, 48,
	75, 30, 64, 64, 96, 96, 150, 60, 128, 128,
	160, 160, 192, 192, 225, 90,
};
u16 model_0a000010_anchor_nums[4] = { 3, 3, 3, 4 };
u16 model_0a000015_grid_h[4] = { 68, 34, 17, 9 };
u16 model_0a000015_grid_w[4] = { 120, 60, 30, 15 };
u16 model_0a000015_anchors[26] = {
	10, 10, 16, 16, 24, 24, 32, 32, 48, 48,
	75, 30, 64, 64, 96, 96, 150, 60, 128, 128,
	160, 160, 192, 192, 225, 90,
};
u16 model_0a000015_anchor_nums[4] = { 3, 3, 3, 4 };
u16 PersonFaceDet320_test_frame_w = 320;
u16 PersonFaceDet320_test_frame_h = 180;
u16 PersonFaceDet480_test_frame_w = 480;
u16 PersonFaceDet480_test_frame_h = 270;
u16 PersonFaceDet640_test_frame_w = 640;
u16 PersonFaceDet640_test_frame_h = 360;
u16 PetPersonDet320_test_frame_w = 320;
u16 PetPersonDet320_test_frame_h = 180;
u16 model_0A000010_test_frame_w = 320;
u16 model_0A000010_test_frame_h = 180;
u16 model_0A000015_test_frame_w = 320;
u16 model_0A000015_test_frame_h = 180;
u16 model_0a000011_grid_h[4] = { 68, 34, 17, 9 };
u16 model_0a000011_grid_w[4] = { 120, 60, 30, 15 };
u16 model_0a000011_anchors[36] = {
	12, 28, 28, 12, 10, 10, 16, 16, 24, 24,
	32, 60, 60, 32, 32, 32, 48, 48, 60, 120,
	120, 60, 64, 64, 96, 96, 128, 256, 256, 128,
	128, 128, 160, 160, 192, 192,
};
u16 model_0a000011_anchor_nums[4] = { 5, 4, 4, 5 };
u16 model_0a000013_grid_h[5] = { 45, 23, 12, 6, 3 };
u16 model_0a000013_grid_w[5] = { 240, 120, 60, 30, 15 };
u16 model_0a000013_anchors[48] = {
	8, 24, 14, 28, 10, 10, 18, 18, 32, 32,
	28, 84, 40, 80, 56, 112, 48, 48, 64, 64,
	60, 180, 80, 160, 96, 192, 96, 96, 128, 128,
	96, 270, 120, 240, 160, 160, 192, 192, 256, 256,
	120, 360, 160, 320, 320, 320, 480, 480,
};
u16 model_0a000013_anchor_nums[5] = { 5, 5, 5, 5, 4 };
u16 model_0a000017_grid_h[5] = { 45, 23, 12, 6, 3 };
u16 model_0a000017_grid_w[5] = { 240, 120, 60, 30, 15 };
u16 model_0a000017_anchors[48] = {
	8, 24, 14, 28, 10, 10, 18, 18, 32, 32,
	28, 84, 40, 80, 56, 112, 48, 48, 64, 64,
	60, 180, 80, 160, 96, 192, 96, 96, 128, 128,
	96, 270, 120, 240, 160, 160, 192, 192, 256, 256,
	120, 360, 160, 320, 320, 320, 480, 480,
};
u16 model_0a000017_anchor_nums[5] = { 5, 5, 5, 5, 4 };
u16 model_0A000011_test_frame_w = 320;
u16 model_0A000011_test_frame_h = 180;
u16 model_0A000013_test_frame_w = 640;
u16 model_0A000013_test_frame_h = 360;
u16 model_0A000017_test_frame_w = 320;
u16 model_0A000017_test_frame_h = 180;
u16 two_class_det_anchor_nums[5] = { 5, 5, 5, 5, 4 };
u16 model_0A00001A_test_frame_w = 640;
u16 model_0A00001A_test_frame_h = 360;
u16 two_class_det_grid_w[5] = { 80, 40, 20, 10, 5 };
u16 two_class_det_grid_h[5] = { 45, 23, 12, 6, 3 };
u16 two_class_det_anchors[48] = {
	8, 12, 12, 8, 8, 8, 12, 12, 18, 18,
	12, 18, 18, 12, 16, 16, 24, 24, 30, 30,
	24, 36, 36, 24, 32, 32, 48, 48, 60, 60,
	48, 72, 72, 48, 64, 64, 96, 96, 120, 120,
	96, 160, 160, 96, 128, 128, 192, 192,
};
u16 model_0A000007_test_frame_w = 640;
u16 model_0A000007_test_frame_h = 384;
u16 model_0A000008_test_frame_w = 640;
u16 model_0A000008_test_frame_h = 384;
u16 model_0A000009_test_frame_w = 416;
u16 model_0A000009_test_frame_h = 256;
u16 model_0A00000A_test_frame_w = 640;
u16 model_0A00000A_test_frame_h = 384;
u16 model_0A00000B_test_frame_w = 320;
u16 model_0A00000B_test_frame_h = 192;
u16 model_0A00000C_test_frame_w = 320;
u16 model_0A00000C_test_frame_h = 192;
u16 model_0A00000D_test_frame_w = 320;
u16 model_0A00000D_test_frame_h = 192;
u16 model_0A00001C_test_frame_w = 320;
u16 model_0A00001C_test_frame_h = 192;
u16 model_0A000021_test_frame_w = 640;
u16 model_0A000021_test_frame_h = 384;
u16 model_0A00000E_test_frame_w = 640;
u16 model_0A00000E_test_frame_h = 384;
u16 model_0A00000F_test_frame_w = 640;
u16 model_0A00000F_test_frame_h = 384;
u16 model_0A000012_test_frame_w = 640;
u16 model_0A000012_test_frame_h = 384;
u16 model_0A000014_test_frame_w = 640;
u16 model_0A000014_test_frame_h = 384;
u16 model_0A000016_test_frame_w = 640;
u16 model_0A000016_test_frame_h = 384;
u16 model_0A000018_test_frame_w = 320;
u16 model_0A000018_test_frame_h = 192;
u16 model_0A00001B_test_frame_w = 640;
u16 model_0A00001B_test_frame_h = 384;
u16 model_0A00001D_test_frame_w = 320;
u16 model_0A00001D_test_frame_h = 192;
u16 model_0A00001E_test_frame_w = 320;
u16 model_0A00001E_test_frame_h = 192;
u16 model_0A000020_test_frame_w = 320;
u16 model_0A000020_test_frame_h = 192;
u16 model_0A000023_test_frame_w = 480;
u16 model_0A000023_test_frame_h = 288;
u16 model_0A000024_test_frame_w = 480;
u16 model_0A000024_test_frame_h = 288;
u16 model_0A000025_test_frame_w = 320;
u16 model_0A000025_test_frame_h = 192;
u16 model_0A000026_test_frame_w = 480;
u16 model_0A000026_test_frame_h = 288;
u16 model_0A000027_test_frame_w = 480;
u16 model_0A000027_test_frame_h = 288;
u16 model_0A000028_test_frame_w = 480;
u16 model_0A000028_test_frame_h = 288;
u16 model_0A000029_test_frame_w = 480;
u16 model_0A000029_test_frame_h = 288;
u16 model_0A00002A_test_frame_w = 480;
u16 model_0A00002A_test_frame_h = 288;
u16 model_0A00002B_test_frame_w = 320;
u16 model_0A00002B_test_frame_h = 192;
u16 model_0A00002C_test_frame_w = 320;
u16 model_0A00002C_test_frame_h = 192;
u16 model_0A00002D_test_frame_w = 320;
u16 model_0A00002D_test_frame_h = 192;
u16 model_0A000031_test_frame_w = 640;
u16 model_0A000031_test_frame_h = 384;
u16 model_0A000032_test_frame_w = 640;
u16 model_0A000032_test_frame_h = 384;
u16 model_0A000033_test_frame_w = 320;
u16 model_0A000033_test_frame_h = 192;
u16 model_0A000022_test_frame_w = 640;
u16 model_0A000022_test_frame_h = 384;
u16 model_0A020002_test_frame_c = 3;
u16 model_0A020002_test_frame_h = 112;
u16 model_0A020002_test_frame_w = 112;
u16 FaceRecognit_test_frame_c = 3;
u16 FaceRecognit_test_frame_h = 224;
u16 FaceRecognit_test_frame_w = 224;
u16 model_0A010007_test_frame_c = 3;
u16 model_0A010007_test_frame_h = 112;
u16 model_0A010007_test_frame_w = 112;
u16 model_0A010006_test_frame_c = 3;
u16 model_0A010006_test_frame_h = 224;
u16 model_0A010006_test_frame_w = 224;
u16 model_0A010005_test_frame_c = 3;
u16 model_0A010005_test_frame_h = 224;
u16 model_0A010005_test_frame_w = 224;
u16 model_0A010004_test_frame_c = 3;
u16 model_0A010004_test_frame_h = 64;
u16 model_0A010004_test_frame_w = 64;
u16 model_0A010003_test_frame_c = 3;
u16 model_0A010003_test_frame_h = 112;
u16 model_0A010003_test_frame_w = 112;
u16 model_0A010002_test_frame_c = 3;
u16 model_0A010002_test_frame_h = 64;
u16 model_0A010002_test_frame_w = 64;
u16 FaceAttrsCls_test_frame_c = 3;
u16 FaceAttrsCls_test_frame_h = 224;
u16 FaceAttrsCls_test_frame_w = 224;
u16 FAS_test_frame_c = 3;
u16 FAS_test_frame_h = 224;
u16 FAS_test_frame_w = 224;
u16 model_0A000033_test_frame_c = 3;
u16 model_0A000032_test_frame_c = 3;
u16 model_0A000031_test_frame_c = 3;
u16 model_0A00002D_test_frame_c = 3;
u16 model_0A00002C_test_frame_c = 3;
u16 model_0A00002B_test_frame_c = 3;
u16 model_0A00002A_test_frame_c = 3;
u16 model_0A000029_test_frame_c = 3;
u16 model_0A000028_test_frame_c = 3;
u16 model_0A000027_test_frame_c = 3;
u16 model_0A000026_test_frame_c = 3;
u16 model_0A000025_test_frame_c = 3;
u16 model_0A000024_test_frame_c = 3;
u16 model_0A000023_test_frame_c = 3;
u16 model_0A000022_test_frame_c = 3;
u16 model_0A000021_test_frame_c = 3;
u16 model_0A000020_test_frame_c = 3;
u16 model_0A00001E_test_frame_c = 3;
u16 model_0A00001D_test_frame_c = 3;
u16 model_0A00001C_test_frame_c = 3;
u16 model_0A00001B_test_frame_c = 3;
u16 model_0A00001A_test_frame_c = 3;
u16 model_0A000018_test_frame_c = 3;
u16 model_0A000017_test_frame_c = 3;
u16 model_0A000016_test_frame_c = 3;
u16 model_0A000015_test_frame_c = 3;
u16 model_0A000014_test_frame_c = 3;
u16 model_0A000013_test_frame_c = 3;
u16 model_0A000012_test_frame_c = 3;
u16 model_0A000011_test_frame_c = 3;
u16 model_0A000010_test_frame_c = 3;
u16 model_0A00000F_test_frame_c = 3;
u16 model_0A00000E_test_frame_c = 3;
u16 model_0A00000D_test_frame_c = 3;
u16 model_0A00000C_test_frame_c = 3;
u16 model_0A00000B_test_frame_c = 3;
u16 model_0A00000A_test_frame_c = 3;
u16 model_0A000009_test_frame_c = 3;
u16 model_0A000008_test_frame_c = 3;
u16 model_0A000007_test_frame_c = 3;
u16 PetPersonDet320_test_frame_c = 3;
u16 FaceDet_test_frame_c = 3;
u16 PersonFaceDet640_test_frame_c = 3;
u16 PersonFaceDet480_test_frame_c = 3;
u16 PersonFaceDet320_test_frame_c = 3;

/* .rodata+0xbc: the two words written to the registers that start a group. */
u32 npu_start_values[2] = { 0x1, 0x3ff00 };

/* .rodata+0x7b0: 64 * 65 / 2 entries, indexed by a pair. */
const u16 nne_kernel_m_pair_table[2080] = {
	333, 343, 354, 353, 365, 376, 362, 375, 387, 398,
	372, 384, 397, 409, 421, 380, 394, 407, 420, 432,
	444, 389, 403, 416, 430, 443, 455, 467, 397, 411,
	425, 439, 453, 466, 478, 490, 404, 419, 434, 448,
	463, 476, 489, 502, 514, 411, 427, 442, 457, 472,
	486, 500, 513, 525, 537, 418, 434, 450, 465, 481,
	495, 509, 523, 536, 548, 560, 424, 441, 457, 473,
	489, 504, 519, 533, 546, 559, 572, 583, 430, 447,
	464, 480, 497, 512, 527, 542, 556, 569, 582, 594,
	606, 435, 453, 470, 487, 504, 520, 536, 551, 565,
	579, 592, 605, 617, 628, 440, 458, 476, 494, 511,
	527, 543, 559, 574, 588, 602, 615, 627, 639, 650,
	445, 463, 482, 500, 517, 534, 551, 566, 582, 596,
	610, 624, 637, 649, 660, 671, 449, 468, 487, 505,
	523, 540, 557, 574, 589, 604, 619, 633, 646, 658,
	670, 681, 691, 453, 473, 492, 510, 528, 546, 564,
	580, 596, 612, 627, 641, 654, 667, 679, 690, 701,
	711, 457, 477, 496, 515, 534, 552, 569, 586, 603,
	619, 634, 648, 662, 675, 687, 699, 710, 720, 729,
	461, 481, 500, 519, 538, 557, 575, 592, 609, 625,
	641, 655, 669, 683, 695, 707, 718, 729, 738, 748,
	464, 484, 504, 524, 543, 562, 580, 598, 615, 631,
	647, 662, 676, 690, 702, 715, 726, 737, 747, 756,
	765, 467, 487, 507, 527, 547, 566, 584, 602, 620,
	637, 653, 668, 682, 696, 709, 722, 733, 744, 754,
	764, 773, 781, 470, 490, 511, 531, 551, 570, 589,
	607, 625, 642, 658, 673, 688, 702, 716, 728, 740,
	751, 762, 771, 780, 789, 797, 472, 493, 514, 534,
	554, 574, 593, 611, 629, 646, 663, 679, 694, 708,
	722, 734, 746, 758, 768, 778, 787, 796, 804, 812,
	474, 496, 516, 537, 557, 577, 596, 615, 633, 651,
	668, 684, 699, 713, 727, 740, 752, 764, 774, 785,
	794, 803, 811, 818, 825, 477, 498, 519, 540, 560,
	580, 600, 619, 637, 655, 672, 688, 703, 718, 732,
	745, 758, 769, 780, 790, 800, 809, 817, 825, 832,
	838, 479, 500, 521, 542, 563, 583, 603, 622, 641,
	658, 676, 692, 708, 723, 737, 750, 763, 774, 785,
	796, 805, 814, 823, 831, 838, 845, 851, 480, 502,
	523, 545, 565, 586, 606, 625, 644, 662, 679, 696,
	712, 727, 741, 754, 767, 779, 790, 801, 811, 820,
	828, 836, 843, 850, 856, 862, 482, 504, 525, 547,
	568, 588, 608, 628, 647, 665, 683, 699, 715, 730,
	745, 759, 771, 783, 795, 805, 815, 825, 833, 841,
	849, 855, 862, 868, 873, 484, 505, 527, 549, 570,
	591, 611, 631, 650, 668, 686, 702, 719, 734, 749,
	762, 775, 787, 799, 810, 820, 829, 838, 846, 853,
	860, 867, 872, 878, 883, 485, 507, 529, 550, 572,
	593, 613, 633, 652, 671, 688, 705, 722, 737, 752,
	766, 779, 791, 803, 814, 824, 833, 842, 850, 858,
	865, 871, 877, 883, 888, 892, 486, 508, 530, 552,
	574, 595, 615, 635, 654, 673, 691, 708, 724, 740,
	755, 769, 782, 795, 806, 817, 827, 837, 846, 854,
	862, 869, 875, 881, 887, 892, 897, 901, 487, 510,
	532, 554, 575, 596, 617, 637, 656, 675, 693, 711,
	727, 743, 758, 772, 785, 798, 809, 820, 831, 840,
	849, 857, 865, 872, 879, 885, 891, 896, 901, 905,
	909, 488, 511, 533, 555, 577, 598, 619, 639, 658,
	677, 695, 713, 729, 745, 760, 774, 788, 800, 812,
	823, 834, 843, 852, 861, 869, 876, 882, 888, 894,
	899, 904, 909, 913, 916, 489, 512, 534, 556, 578,
	599, 620, 640, 660, 679, 697, 715, 732, 748, 763,
	777, 790, 803, 815, 826, 837, 846, 855, 864, 872,
	879, 886, 892, 897, 903, 907, 912, 916, 920, 923,
	490, 513, 535, 557, 579, 601, 622, 642, 662, 681,
	699, 717, 734, 750, 765, 779, 793, 805, 817, 829,
	839, 849, 858, 867, 874, 882, 888, 895, 900, 906,
	911, 915, 919, 923, 926, 930, 491, 514, 536, 558,
	580, 602, 623, 643, 663, 682, 701, 719, 735, 751,
	767, 781, 795, 808, 820, 831, 842, 851, 861, 869,
	877, 884, 891, 897, 903, 908, 913, 918, 922, 926,
	929, 933, 935, 492, 515, 537, 559, 581, 603, 624,
	645, 665, 684, 702, 720, 737, 753, 769, 783, 797,
	810, 822, 833, 844, 854, 863, 871, 879, 887, 894,
	900, 906, 911, 916, 920, 925, 928, 932, 935, 938,
	941, 493, 515, 538, 560, 582, 604, 625, 646, 666,
	685, 704, 722, 739, 755, 770, 785, 799, 811, 824,
	835, 846, 856, 865, 874, 882, 889, 896, 902, 908,
	913, 918, 923, 927, 931, 934, 938, 941, 943, 946,
	493, 516, 539, 561, 583, 605, 626, 647, 667, 686,
	705, 723, 740, 756, 772, 786, 800, 813, 825, 837,
	848, 858, 867, 875, 883, 891, 898, 904, 910, 915,
	920, 925, 929, 933, 937, 940, 943, 946, 948, 950,
	494, 517, 539, 562, 584, 606, 627, 648, 668, 687,
	706, 724, 741, 758, 773, 788, 802, 815, 827, 838,
	849, 859, 869, 877, 885, 893, 900, 906, 912, 917,
	922, 927, 931, 935, 939, 942, 945, 948, 950, 952,
	955, 494, 517, 540, 562, 585, 607, 628, 649, 669,
	688, 707, 725, 742, 759, 774, 789, 803, 816, 828,
	840, 851, 861, 870, 879, 887, 894, 901, 908, 914,
	919, 924, 929, 933, 937, 941, 944, 947, 950, 952,
	954, 957, 958, 495, 518, 540, 563, 585, 607, 629,
	650, 670, 689, 708, 726, 743, 760, 776, 790, 804,
	817, 830, 841, 852, 862, 872, 880, 888, 896, 903,
	909, 915, 921, 926, 930, 935, 939, 942, 946, 949,
	951, 954, 956, 958, 960, 962, 495, 518, 541, 564,
	586, 608, 629, 650, 671, 690, 709, 727, 744, 761,
	777, 791, 805, 819, 831, 843, 853, 864, 873, 882,
	890, 897, 904, 911, 917, 922, 927, 932, 936, 940,
	944, 947, 950, 953, 955, 958, 960, 962, 964, 965,
	495, 519, 541, 564, 587, 609, 630, 651, 671, 691,
	710, 728, 745, 762, 778, 792, 806, 820, 832, 844,
	855, 865, 874, 883, 891, 899, 906, 912, 918, 924,
	929, 933, 938, 942, 945, 948, 952, 954, 957, 959,
	961, 963, 965, 967, 968, 496, 519, 542, 565, 587,
	609, 631, 652, 672, 692, 711, 729, 746, 763, 778,
	793, 807, 821, 833, 845, 856, 866, 875, 884, 892,
	900, 907, 913, 919, 925, 930, 935, 939, 943, 946,
	950, 953, 956, 958, 961, 963, 965, 966, 968, 970,
	971, 496, 519, 542, 565, 587, 610, 631, 652, 673,
	692, 711, 729, 747, 763, 779, 794, 808, 821, 834,
	846, 857, 867, 876, 885, 893, 901, 908, 914, 920,
	926, 931, 936, 940, 944, 948, 951, 954, 957, 959,
	962, 964, 966, 968, 969, 971, 972, 973, 496, 520,
	543, 565, 588, 610, 632, 653, 673, 693, 712, 730,
	748, 764, 780, 795, 809, 822, 835, 847, 857, 868,
	877, 886, 894, 902, 909, 915, 921, 927, 932, 937,
	941, 945, 949, 952, 955, 958, 961, 963, 965, 967,
	969, 970, 972, 973, 975, 976, 497, 520, 543, 566,
	588, 610, 632, 653, 674, 693, 712, 731, 748, 765,
	781, 796, 810, 823, 836, 847, 858, 869, 878, 887,
	895, 903, 910, 916, 922, 928, 933, 938, 942, 946,
	950, 953, 956, 959, 962, 964, 966, 968, 970, 971,
	973, 974, 976, 977, 978, 497, 520, 543, 566, 589,
	611, 632, 654, 674, 694, 713, 731, 749, 765, 781,
	796, 810, 824, 836, 848, 859, 869, 879, 888, 896,
	904, 911, 917, 923, 929, 934, 939, 943, 947, 951,
	954, 957, 960, 962, 965, 967, 969, 971, 972, 974,
	975, 977, 978, 979, 980, 497, 520, 543, 566, 589,
	611, 633, 654, 674, 694, 713, 732, 749, 766, 782,
	797, 811, 824, 837, 849, 860, 870, 880, 888, 897,
	904, 911, 918, 924, 930, 935, 939, 944, 948, 951,
	955, 958, 961, 963, 966, 968, 970, 972, 973, 975,
	976, 977, 979, 980, 981, 981, 497, 521, 544, 567,
	589, 611, 633, 654, 675, 695, 714, 732, 750, 766,
	782, 797, 812, 825, 837, 849, 860, 871, 880, 889,
	897, 905, 912, 919, 925, 930, 935, 940, 945, 949,
	952, 956, 959, 961, 964, 966, 969, 971, 972, 974,
	976, 977, 978, 979, 980, 981, 982, 983, 498, 521,
	544, 567, 589, 612, 633, 655, 675, 695, 714, 733,
	750, 767, 783, 798, 812, 825, 838, 850, 861, 871,
	881, 890, 898, 906, 913, 919, 925, 931, 936, 941,
	945, 949, 953, 956, 959, 962, 965, 967, 969, 971,
	973, 975, 976, 978, 979, 980, 981, 982, 983, 984,
	984, 498, 521, 544, 567, 590, 612, 634, 655, 675,
	695, 715, 733, 750, 767, 783, 798, 812, 826, 838,
	850, 861, 872, 881, 890, 898, 906, 913, 920, 926,
	932, 937, 941, 946, 950, 953, 957, 960, 963, 965,
	968, 970, 972, 974, 975, 977, 978, 980, 981, 982,
	983, 984, 984, 985, 986, 498, 521, 544, 567, 590,
	612, 634, 655, 676, 696, 715, 733, 751, 768, 784,
	799, 813, 826, 839, 851, 862, 872, 882, 891, 899,
	907, 914, 920, 926, 932, 937, 942, 946, 950, 954,
	957, 961, 963, 966, 968, 971, 973, 974, 976, 978,
	979, 980, 981, 982, 983, 984, 985, 986, 986, 987,
	498, 521, 545, 567, 590, 612, 634, 655, 676, 696,
	715, 734, 751, 768, 784, 799, 813, 827, 839, 851,
	862, 873, 882, 891, 899, 907, 914, 921, 927, 933,
	938, 943, 947, 951, 955, 958, 961, 964, 966, 969,
	971, 973, 975, 977, 978, 979, 981, 982, 983, 984,
	985, 986, 986, 987, 988, 988, 498, 521, 545, 568,
	590, 613, 634, 656, 676, 696, 715, 734, 751, 768,
	784, 799, 814, 827, 840, 852, 863, 873, 883, 892,
	900, 908, 915, 921, 927, 933, 938, 943, 947, 951,
	955, 958, 962, 964, 967, 969, 972, 974, 975, 977,
	979, 980, 981, 982, 983, 984, 985, 986, 987, 987,
	988, 989, 989, 498, 522, 545, 568, 590, 613, 635,
	656, 676, 696, 716, 734, 752, 769, 784, 800, 814,
	827, 840, 852, 863, 873, 883, 892, 900, 908, 915,
	922, 928, 933, 939, 943, 948, 952, 955, 959, 962,
	965, 967, 970, 972, 974, 976, 977, 979, 980, 982,
	983, 984, 985, 986, 987, 987, 988, 989, 989, 990,
	990, 498, 522, 545, 568, 591, 613, 635, 656, 677,
	697, 716, 734, 752, 769, 785, 800, 814, 828, 840,
	852, 863, 874, 883, 892, 901, 908, 915, 922, 928,
	934, 939, 944, 948, 952, 956, 959, 962, 965, 968,
	970, 972, 974, 976, 978, 979, 981, 982, 983, 984,
	985, 986, 987, 988, 988, 989, 989, 990, 990, 991,
	499, 522, 545, 568, 591, 613, 635, 656, 677, 697,
	716, 735, 752, 769, 785, 800, 814, 828, 841, 852,
	864, 874, 884, 893, 901, 909, 916, 922, 929, 934,
	939, 944, 948, 953, 956, 960, 963, 966, 968, 971,
	973, 975, 977, 978, 980, 981, 982, 984, 985, 986,
	987, 987, 988, 989, 989, 990, 990, 991, 991, 992,
	499, 522, 545, 568, 591, 613, 635, 656, 677, 697,
	716, 735, 752, 769, 785, 800, 815, 828, 841, 853,
	864, 874, 884, 893, 901, 909, 916, 923, 929, 934,
	940, 944, 949, 953, 957, 960, 963, 966, 969, 971,
	973, 975, 977, 979, 980, 982, 983, 984, 985, 986,
	987, 988, 988, 989, 990, 990, 991, 991, 992, 992,
	992, 499, 522, 545, 568, 591, 613, 635, 656, 677,
	697, 716, 735, 753, 769, 785, 801, 815, 828, 841,
	853, 864, 874, 884, 893, 901, 909, 916, 923, 929,
	935, 940, 945, 949, 953, 957, 960, 963, 966, 969,
	971, 973, 975, 977, 979, 980, 982, 983, 984, 985,
	986, 987, 988, 989, 989, 990, 991, 991, 992, 992,
	992, 993, 993, 499, 522, 545, 568, 591, 613, 635,
	657, 677, 697, 717, 735, 753, 770, 786, 801, 815,
	829, 841, 853, 864, 875, 884, 893, 902, 909, 917,
	923, 929, 935, 940, 945, 949, 953, 957, 961, 964,
	966, 969, 971, 974, 976, 978, 979, 981, 982, 983,
	985, 986, 987, 987, 988, 989, 990, 990, 991, 991,
	992, 992, 993, 993, 993, 994, 499, 522, 545, 568,
	591, 614, 635, 657, 677, 697, 717, 735, 753, 770,
	786, 801, 815, 829, 841, 853, 864, 875, 885, 894,
	902, 910, 917, 923, 930, 935, 940, 945, 950, 954,
	957, 961, 964, 967, 969, 972, 974, 976, 978, 979,
	981, 982, 984, 985, 986, 987, 988, 989, 989, 990,
	991, 991, 992, 992, 992, 993, 993, 994, 994, 994,
};

/* .rodata+0x17f0: logistic(i / 32) in thousandths, i = 0..223. */
const u16 nne_logistic_table[224] = {
	500, 507, 515, 523, 531, 538, 546, 554, 562, 569,
	577, 585, 592, 600, 607, 615, 622, 629, 637, 644,
	651, 658, 665, 672, 679, 685, 692, 699, 705, 712,
	718, 724, 731, 737, 743, 749, 754, 760, 766, 771,
	777, 782, 787, 793, 798, 803, 808, 812, 817, 822,
	826, 831, 835, 839, 843, 847, 851, 855, 859, 863,
	867, 870, 874, 877, 880, 884, 887, 890, 893, 896,
	899, 901, 904, 907, 909, 912, 914, 917, 919, 921,
	924, 926, 928, 930, 932, 934, 936, 938, 939, 941,
	943, 944, 946, 948, 949, 951, 952, 953, 955, 956,
	957, 959, 960, 961, 962, 963, 964, 965, 966, 967,
	968, 969, 970, 971, 972, 973, 974, 974, 975, 976,
	977, 977, 978, 979, 979, 980, 980, 981, 982, 982,
	983, 983, 984, 984, 985, 985, 985, 986, 986, 987,
	987, 987, 988, 988, 989, 989, 989, 989, 990, 990,
	990, 991, 991, 991, 991, 992, 992, 992, 992, 993,
	993, 993, 993, 993, 994, 994, 994, 994, 994, 994,
	995, 995, 995, 995, 995, 995, 995, 996, 996, 996,
	996, 996, 996, 996, 996, 996, 997, 997, 997, 997,
	997, 997, 997, 997, 997, 997, 997, 997, 997, 998,
	998, 998, 998, 998, 998, 998, 998, 998, 998, 998,
	998, 998, 998, 998, 998, 998, 998, 998, 998, 998,
	998, 998, 999, 999,
};

/*
 * .rodata+0x1a88: logit(i / 100), i = 0..99. A confidence that rounds to 100
 * reads one word further, into the next stock table; that word is entry 100.
 */
const float nne_logit_table[101] = {
	-11.5129156f, -4.59411001f, -3.89130998f, -3.47575498f, -3.17779398f,
	-2.94422793f, -2.75135803f, -2.58653593f, -2.44221091f, -2.31351304f,
	-2.19711399f, -2.09063911f, -1.99233496f, -1.90086997f, -1.815207f,
	-1.73452306f, -1.65815401f, -1.58555603f, -1.51628006f, -1.44994497f,
	-1.38623202f, -1.32486498f, -1.26560795f, -1.20825505f, -1.15262496f,
	-1.09855902f, -1.04591703f, -0.994571984f, -0.944411993f, -0.895335019f,
	-0.847249985f, -0.800073028f, -0.753726006f, -0.708140016f, -0.663250029f,
	-0.618995011f, -0.575321019f, -0.532173991f, -0.489506006f, -0.447270006f,
	-0.405422986f, -0.363923997f, -0.322732002f, -0.281809986f, -0.241120994f,
	-0.200629994f, -0.160301998f, -0.120104f, -0.0800030008f, -0.039965f,
	3.9999999e-05f, 0.0400450006f, 0.0800829977f, 0.120183997f, 0.160383001f,
	0.200710997f, 0.241202995f, 0.281892002f, 0.322813988f, 0.364006996f,
	0.405506998f, 0.447353989f, 0.489591002f, 0.532260001f, 0.575407982f,
	0.619082987f, 0.663339019f, 0.708230019f, 0.753817976f, 0.800166011f,
	0.847344995f, 0.895433009f, 0.944510996f, 0.994673014f, 1.04602098f,
	1.09866595f, 1.15273404f, 1.20836794f, 1.26572502f, 1.32498598f,
	1.38635695f, 1.45007503f, 1.516415f, 1.58569801f, 1.65830195f,
	1.73468006f, 1.81537294f, 1.90104699f, 1.99252498f, 2.09084296f,
	2.197335f, 2.31375694f, 2.44248295f, 2.58684301f, 2.75171304f,
	2.94464898f, 3.17831397f, 3.47644305f, 3.89233208f, 4.59613085f,
	4.76441478e-44f,
};

extern int __aeabi_idiv(int num, int den);
extern u64 __aeabi_idivmod(int num, int den);
extern u32 __aeabi_uidiv(u32 num, u32 den);
extern u64 __aeabi_uidivmod(u32 num, u32 den);
extern struct ion_device *ak_ion_get_idev(void);
extern struct platform_driver ak_npu_driver;
extern struct miscdevice ak_npu_miscdev;
extern struct ion_handle *ion_alloc(struct ion_client *client, size_t len, size_t align, unsigned int heap_id_mask, unsigned int flags);
extern struct ion_client *ion_client_create(struct ion_device *dev, const char *name);
extern void ion_client_destroy(struct ion_client *client);
extern void ion_free(struct ion_client *client, struct ion_handle *handle);
extern void *ion_map_kernel(struct ion_client *client, struct ion_handle *handle);
extern int ion_phys(struct ion_client *client, struct ion_handle *handle, unsigned long *addr, size_t *len);
extern int ion_share_dma_buf_fd(struct ion_client *client, struct ion_handle *handle);
extern void ion_unmap_kernel(struct ion_client *client, struct ion_handle *handle);
extern const struct file_operations npu_ion_handle_fops;

int npu_cb_get_chipid(u32 *chipid);
void nna_boxes_to_result(void *ctx, void *input, void *boxes, void *result, int use_crop);
void npu_write_reg_list(u32 *regs, u32 *vals, int count);
int npu_cb_begin_cpu_access(void *addr, long size, long fd);
int npu_cb_timer_finish(void);
void npu_cb_timer_start(void);
void npu_cb_flush_dcache(void);
void npu_cb_write_reg_array(u32 *regs, u32 *vals, int count);
u32 npu_cb_read_reg(u32 reg);
int nna_check_model_param(u32 model_type, u32 *param);
void ak_nna_destroy_chn(void *node);
int ak_nna_deinit(void);
void npu_cb_mutex_delete(struct mutex *mutex);
void npu_cb_free(const void *ptr);
int ak_nne_destroy_ch(u8 *nne_net_handle);
int npu_cb_mutex_lock(struct mutex *mutex);
int npu_cb_mutex_unlock(struct mutex *mutex);
int ak_npu_open(struct inode *inode, struct file *file);
u32 npu_cb_dm_status(int timeout, u32 *regs, u32 *vals, int count);
int npu_cb_bpp_status(int timeout);
void *npu_cb_malloc(size_t size);
void npu_cb_hw_proc(void *reg_value, int reg_value_group);
struct mutex *npu_cb_mutex_create(void);
int npu_cb_end_cpu_access(void *addr, long size, long dma_fd);
int npu_cb_dma_free(void *buf);
void *npu_cb_dma_alloc(u32 size);
int npu_ion_handle_release(struct inode *inode, struct file *file);
void npu_cb_printf(const char *fmt, ...);
int nna_load_and_set_param_face_recognize(void *ctx);
int nna_load_and_set_param_fas(void *ctx);
int nna_load_and_set_param_face_dt_180p(void *ctx);
int nna_load_and_set_param_hd_180p(void *ctx);
int nna_load_and_set_param_hd_360p(void *ctx);
int nna_load_and_set_param_0A000008(void *ctx);
int nna_load_and_set_param_0A000009(void *ctx);
int nna_load_and_set_param_0A00000A(void *ctx);
int nna_load_and_set_param_0A00000B(void *ctx);
int nna_load_and_set_param_0A00000C(void *ctx);
int nna_load_and_set_param_0A00000D(void *ctx);
int nna_load_and_set_param_0A00000E(void *ctx);
int nna_load_and_set_param_0A00000F(void *ctx);
int nna_load_and_set_param_0A000010(void *ctx);
int nna_load_and_set_param_0A000011(void *ctx);
int nna_load_and_set_param_0A000012(void *ctx);
int nna_load_and_set_param_0A000013(void *ctx);
int nna_load_and_set_param_0A000014(void *ctx);
int nna_load_and_set_param_0A000007(void *ctx);
int nna_set_param_hd_360p(void *ctx, int *param);
int nna_set_param_face_dt_180p(void *ctx, int *param);
int nna_set_param_fas(void *ctx, int *param);
int nna_set_param_face_recognize(void *ctx, int *param);
int nna_set_param_0A000007(void *ctx, int *param);
int nna_set_param_0A000008(void *ctx, int *param);
int nna_set_param_0A000009(void *ctx, int *param);
int nna_set_param_0A00000A(void *ctx, int *param);
int nna_set_param_0A00000B(void *ctx, int *param);
int nna_set_param_0A00000C(void *ctx, int *param);
int nna_set_param_0A00000D(void *ctx, int *param);
int nna_set_param_0A00000E(void *ctx, int *param);
int nna_set_param_0A00000F(void *ctx, int *param);
int nna_set_param_0A000010(void *ctx, int *param);
int nna_set_param_0A000011(void *ctx, int *param);
int nna_set_param_0A000012(void *ctx, int *param);
int nna_set_param_0A000013(void *ctx, int *param);
int nna_set_param_0A00001C(void *ctx, int *param);
int nna_set_param_0A00001D(void *ctx, int *param);
int nna_set_param_0A000020(void *ctx, int *param);
int nna_set_param_0A000023(void *ctx, int *param);
int nna_set_param_0A000024(void *ctx, int *param);
int nna_process_by_type(void *ctx);
int nna_process_and_get_result_fas(void *ctx, void *frame, u32 *result, void *arg4, void *arg5);
int nna_process_and_get_result_face_recognize(void *ctx, void *frame, u32 *result, void *arg4, void *arg5);
int nna_process_and_get_result_face_dt_180p(void *ctx, void *input, u32 *result, void *boxes, int use_crop);
int nna_process_and_get_result_hd_180p(void *ctx, void *input, u32 *result, void *boxes, int use_crop);
int nna_process_and_get_result_hd_360p(void *ctx, void *input, u32 *result, void *boxes, int use_crop);
int nna_process_and_get_result_0A000008(void *ctx, void *input, u32 *result, void *boxes, int use_crop);
int nna_process_and_get_result_0A000009(void *ctx, void *input, u32 *result, void *boxes, int use_crop);
int nna_process_and_get_result_0A00000A(void *ctx, void *input, u32 *result, void *boxes, int use_crop);
int nna_process_and_get_result_0A00000B(void *ctx, void *input, u32 *result, void *boxes, int use_crop);
int nna_process_and_get_result_0A00000C(void *ctx, void *input, u32 *result, void *boxes, int use_crop);
int nna_process_and_get_result_0A00000D(void *ctx, void *input, u32 *result, void *boxes, int use_crop);
int nna_process_and_get_result_0A00000E(void *ctx, void *input, u32 *result, void *boxes, int use_crop);
int nna_process_and_get_result_0A00000F(void *ctx, void *input, u32 *result, void *boxes, int use_crop);
int nna_process_and_get_result_0A000007(void *ctx, void *input, u32 *result, void *boxes, int use_crop);
static int nna_run_model(void *ctx, u8 **out, u32 size, const char *process_error, const char *result_error);
static u32 *nna_box_record(void *boxes, int table, int n);
static int nna_get_two_lists(void *ctx, void *input, u32 *result, void *boxes, int use_crop, u32 model, u32 size, int table0, int table1, const char *process_error, const char *result_error);
static int nna_box_table(u32 model, u32 label);
static int nna_box_count_table(u32 model, u32 label);
static int nna_get_labelled_list(void *ctx, void *input, u32 *result, void *boxes, int use_crop, u32 model, u32 size, const char *process_error, const char *result_error);
static int nna_run_and_convert(void *ctx, void *input, u32 *result, void *boxes, int use_crop, u32 model);
int nna_process_and_get_result(void *ctx, void *input, u32 *result, u32 process_type);
int ak_nna_get_param(void *ctx, int *param);
int ak_npu_ioctl_nne_run(unsigned long arg);
int ak_npu_remove(struct platform_device *pdev);
irqreturn_t datamove_int_handler(int irq, void *dev_id);
irqreturn_t npu_int_handler(int irq, void *dev_id);
void print_hex_buf(int level, u8 *buf, u32 len);
int ak_nna_create_chn(void *attr, void *conf, void **handle, u32 user_channel_id);
int fclose(void *stream);
long ftell(void *stream);
void *fopen(const char *filename, const char *modes);
size_t fread(void *ptr, size_t size, size_t n, void *stream);
int fseek(void *stream, long offset, int whence);
int printf(const char *format, ...);
int raise(int sig);
int npu_dma_init(struct ion_client **client);
void npu_dma_deinit(struct ion_client **client);
int ak_npu_deinit(void);
int ak_npu_release(struct inode *inode, struct file *file);
int npu_add_dma_object_list(void *obj);
void npu_del_dma_object_list(void *obj);
void ak_npu_reset_hw(void);
static int ak_npu_init(void);
static struct npu_create_chn_info *alloc_nna_create_chn_info(unsigned long arg);
static long ak_npu_ioctl_create_chn(unsigned long arg);
static long npu_ioctl_destroy_chn(unsigned long arg);
static long ak_npu_ioctl_nna_process(unsigned long arg);
static long npu_ioctl_get_param(unsigned long arg);
static int npu_set_param(void *ctx, int *param);
static long npu_ioctl_set_param(unsigned long arg);
static int ak_nne_create_ch(struct npu_nne_create_ch_info *info, int *handle, int *channel_id);
static long npu_ioctl_nne_create_ch(unsigned long arg);
static long npu_ioctl_nne_destroy_ch(unsigned long arg);
static long npu_ioctl_nne_get_model_header(unsigned long arg);
static long npu_ioctl_dma_pool_init(unsigned long arg);
static long npu_ioctl_dma_pool_destroy(void);
static long npu_ioctl_dma_pool_status(unsigned long arg);
long ak_npu_ioctl(struct file *file, unsigned int cmd, unsigned long arg);
int ak_npu_probe(struct platform_device *pdev);
int yuv420sp_roi_resize_rgbline_version1(u8 *input, u16 in_h, u16 in_w, u16 roi_x, u16 roi_y, u16 roi_h, u16 roi_w, u8 *output, u16 out_h, u16 out_w);
int yuv420sp_roi_resize_rgbline_version2(u8 *input, u16 in_h, u16 in_w, u16 roi_x, u16 roi_y, u16 roi_h, u16 roi_w, u8 *output, u16 out_h, u16 out_w);
int rgbline_roi_resize_rgbline_version1(u8 *input, int in_h, int in_w, int roi_x, u16 roi_y, u16 roi_h, u16 roi_w, u8 *output, u16 out_h, u16 out_w);
int rgbline_roi_resize_rgbline_version2(u8 *input, int in_h, int in_w, int roi_x, u16 roi_y, u16 roi_h, u16 roi_w, u8 *output, u16 out_h, u16 out_w);
double round(double x);
double __ieee754_exp(double x);
double exp(double x);
int npu_dma_pool_init(struct ion_client *client, unsigned long size);
int npu_dma_pool_destroy(void);
unsigned long npu_dma_pool_alloc(unsigned long size);
int npu_dma_pool_free(void *vaddr);
unsigned long npu_dma_pool_get_free_size(void);
unsigned long npu_dma_pool_get_used_size(void);
unsigned long npu_dma_pool_vaddr2paddr(void *vaddr);
int NNA_Check_Model(u32 model_parse_version, u32 header_size, u32 field_08, u32 field_0c, u32 model_size, u32 model_label, u32 field_18, u32 field_1c, u32 field_20, u32 field_24, u32 field_28, u32 field_2c, u32 model_id, int size);
int NNA_DeLoad(void *nna_handle);
int NNA_Load(int model_type, void *model, int model_len, void **nna_handle, void **field_28);
int NNA_SetParam(void *handle, void *param);
int NNA_GetParam(void *handle, void *param);
int NNA_Process(void *nna_handle, void *pFrame);
int NNA_Process_Polling(void *nna_handle, void *pFrame);
int NNA_Process_DM(void *nna_handle, void *pFrame);
int NNA_Process_BPP(void *nna_handle, void *pFrame);
int NNA_Process_BPP_DM(void *nna_handle, void *pFrame);
int NNA_Process_BPP_DM_DynamicMemory(void *nna_handle, void *pFrame);
int NNA_DeLoad_DynamicMemory(u8 *nna_handle);
int NNA_Load_DynamicMemory(int model_type, void *model, int model_len, void **nna_handle, void **field_28);
int NNA_GetResult(void *handle, u32 *result);
char *NNA_GetModelVersion(void *nna_handle);
const char *NNA_GetLibVersion(void);
int get_max_s8_and_index(char *buf, int len, char *max_val, int *max_idx);
float nne_sigmoid(float x);
int nne_get_label_and_confidence(int arg0, int arg1, int arg2, int bits, u8 *dir, u16 *out);
int nne_my_nms_int(void *handle, u8 *boundingBox, u16 *bboxScore, int threshold, u16 count, u16 *out_count);
int FaceDet_post_process(void *nna_handle, void *input_blobs, void *output_blobs);
int FAS_post_process(void *nna_handle, void *input_blobs, void *output_blobs);
int FaceRecognit_post_process(void *nna_handle, void *input_blobs, void *output_blobs);
int model_0A020002_post_process(void *nna_handle, void *input_blobs, void *output_blobs);
int FaceAttrsCls_post_process(void *nna_handle, void *input_blobs, void *output_blobs);
int classify_post_process(void *nna_handle, void *input_blobs, void *output_blobs);
int ssd_detect_post_process(void *nna_handle, void *input_blobs, void *output_blobs);
int ssd_detect_post_process_case2(void *nna_handle, void *input_blobs, void *output_blobs);
int ssd_detect_post_process_2class(void *nna_handle, void *input_blobs, void *output_blobs);
int yolo_detect_post_process(void *nna_handle, void *input_blobs, void *output_blobs);
int yolo_detect_post_process_case2(void *nna_handle, void *input_blobs, void *output_blobs);
int model_0A000022_post_process(void *nna_handle, void *input_blobs, void *output_blobs);
u32 swap_high_low(u32 val);
int NNE_DeInit(void);
int NNE_Check_ChipID(u32 chip_id);
int NNE_Init(u32 *cb);
void *NNE_Get_CallBackFun(void);
void Parse_LibVersion(char *ver, u16 *major, u16 *minor, u16 *patch);
int NNE_Destroy_CH(u8 *nne_net_handle);
int NNE_Create_CH_From_Model_Buffer(void *model_buffer, int *nne_net_handle);
int NNE_Create_CH(char *model_file, int size, int *nne_net_handle, int *ch_id);
int NNE_Run_BPP(u8 *nne_net_handle, void *input_blobs, void *output_blobs);
int NNE_Run_BPP_DM(void *nne_net_handle, void *input_blobs, void *output_blobs);
int NNE_Run_Interrupt(u8 *nne_net_handle, void *input_blobs, void *output_blobs);
int NNE_Run_Interrupt_DM(u8 *nne_net_handle, void *input_blobs, void *output_blobs);
int NNE_Run(u8 *nne_net_handle, void *input_blobs, void *output_blobs);
int NNE_Get_Model_Header(u32 *handle, u32 *header);
const char *NNE_Get_Lib_Version(void);
int NNE_Run_BPP_DM_DynamicMemory(u8 *nne_net_handle, void *input_blobs, void *output_blobs);
int NNE_Destroy_CH_DynamicMemory(u8 *nne_net_handle);
int NNE_Create_CH_From_Model_Buffer_DynamicMemory(void *model_buffer, int *nne_net_handle);
int NNE_Create_CH_DynamicMemory(char *model_file, int size, int *nne_net_handle, int *ch_id);
int set_reg_addr(u32 *dev);
int get_reg_value(u32 conv_kernel_mode, u32 input_image_address, u32 bias_img_w, u32 img_h_ch, u32 input_image_line_address_stride, u32 kernel_address, u32 kernel_m_w_stride, u32 conv_padding, u32 other_kernel_param_address, u32 pooling, u32 pooling_padding, u32 output_image_address, u32 output_image_line_address_stride, u32 axi_ids, u32 irq_start, u32 *regs);
int get_conv_finish_stat(void *ctx);
int wait_for_conv_finish_timer(void *ctx);
int wait_for_conv_finish_counter(void *ctx);
int get_max_kernel_m_table2(u32 n);
int get_max_kernel_m_table3(u32 n);
int get_max_img_ch_table1(u32 n);
int get_reg_value_10(u32 conv_kernel_mode, u32 input_image_address, u32 bias_img_w, u32 img_h_ch, u32 input_image_line_address_stride, u32 kernel_address, u32 kernel_m_w_stride, u32 conv_padding, u32 other_kernel_param_address, u32 pooling, u32 pooling_padding, u32 output_image_address, u32 output_image_line_address_stride, u32 axi_ids, u32 irq_start, u32 *regs);
int get_reg_info_mode_0(void *ctx, u32 op0, u32 op1, u32 op2, u32 op3, u32 op4, u32 op5, u32 op6, u32 op7, u32 op8, u32 op9, u32 op10, u32 op11, u32 op12, u32 op13, u32 op14, u32 op15, u32 layer0, u32 layer1, u32 layer2, u32 layer3, u32 layer4, u32 layer5, u32 layer6, u32 layer7, u32 layer8, u32 layer9, u32 layer10, u32 layer11, u32 layer12, u32 layer13, u32 layer14, u32 layer15, u32 layer16, u32 layer17, u32 layer18, u32 layer19, u32 layer20, u32 layer21, u32 layer22, u32 layer23, u32 layer24, u32 layer25, u32 layer26, u32 layer27, u32 layer28, u32 layer29, u32 layer30, u32 layer31, u32 layer32, u32 layer33, u32 layer34, u32 layer35, u32 layer36, u8 *blob_table, u32 *reg_info);
int get_reg_info_mode_1(void *ctx, u32 op0, u32 op1, u32 op2, u32 op3, u32 op4, u32 op5, u32 op6, u32 op7, u32 op8, u32 op9, u32 op10, u32 op11, u32 op12, u32 op13, u32 op14, u32 op15, u32 layer0, u32 layer1, u32 layer2, u32 layer3, u32 layer4, u32 layer5, u32 layer6, u32 layer7, u32 layer8, u32 layer9, u32 layer10, u32 layer11, u32 layer12, u32 layer13, u32 layer14, u32 layer15, u32 layer16, u32 layer17, u32 layer18, u32 layer19, u32 layer20, u32 layer21, u32 layer22, u32 layer23, u32 layer24, u32 layer25, u32 layer26, u32 layer27, u32 layer28, u32 layer29, u32 layer30, u32 layer31, u32 layer32, u32 layer33, u32 layer34, u32 layer35, u32 layer36, u8 *blob_table, u32 *reg_info);
int get_reg_info_mode_1_opt(void *ctx, u32 op0, u32 op1, u32 op2, u32 op3, u32 op4, u32 op5, u32 op6, u32 op7, u32 op8, u32 op9, u32 op10, u32 op11, u32 op12, u32 op13, u32 op14, u32 op15, u32 layer0, u32 layer1, u32 layer2, u32 layer3, u32 layer4, u32 layer5, u32 layer6, u32 layer7, u32 layer8, u32 layer9, u32 layer10, u32 layer11, u32 layer12, u32 layer13, u32 layer14, u32 layer15, u32 layer16, u32 layer17, u32 layer18, u32 layer19, u32 layer20, u32 layer21, u32 layer22, u32 layer23, u32 layer24, u32 layer25, u32 layer26, u32 layer27, u32 layer28, u32 layer29, u32 layer30, u32 layer31, u32 layer32, u32 layer33, u32 layer34, u32 layer35, u32 layer36, u8 *blob_table, u32 *reg_info);
int get_reg_info_mode_2(void *ctx, u32 op0, u32 op1, u32 op2, u32 op3, u32 op4, u32 op5, u32 op6, u32 op7, u32 op8, u32 op9, u32 op10, u32 op11, u32 op12, u32 op13, u32 op14, u32 op15, u32 layer0, u32 layer1, u32 layer2, u32 layer3, u32 layer4, u32 layer5, u32 layer6, u32 layer7, u32 layer8, u32 layer9, u32 layer10, u32 layer11, u32 layer12, u32 layer13, u32 layer14, u32 layer15, u32 layer16, u32 layer17, u32 layer18, u32 layer19, u32 layer20, u32 layer21, u32 layer22, u32 layer23, u32 layer24, u32 layer25, u32 layer26, u32 layer27, u32 layer28, u32 layer29, u32 layer30, u32 layer31, u32 layer32, u32 layer33, u32 layer34, u32 layer35, u32 layer36, u8 *blob_table, u32 *reg_info);
int get_reg_info_concat_c(void *ctx, u32 op0, u32 op1, u32 op2, u32 op3, u32 op4, u32 op5, u32 op6, u32 op7, u32 op8, u32 op9, u32 op10, u32 op11, u32 op12, u32 op13, u32 op14, u32 op15, u32 layer0, u32 layer1, u32 layer2, u32 layer3, u32 layer4, u32 layer5, u32 layer6, u32 layer7, u32 layer8, u32 layer9, u32 layer10, u32 layer11, u32 layer12, u32 layer13, u32 layer14, u32 layer15, u32 layer16, u32 layer17, u32 layer18, u32 layer19, u32 layer20, u32 layer21, u32 layer22, u32 layer23, u32 layer24, u32 layer25, u32 layer26, u32 layer27, u32 layer28, u32 layer29, u32 layer30, u32 layer31, u32 layer32, u32 layer33, u32 layer34, u32 layer35, u32 layer36, u8 *blob_table, u32 *reg_info);
int get_reg_info_concat_w(void *ctx, u32 op0, u32 op1, u32 op2, u32 op3, u32 op4, u32 op5, u32 op6, u32 op7, u32 op8, u32 op9, u32 op10, u32 op11, u32 op12, u32 op13, u32 op14, u32 op15, u32 layer0, u32 layer1, u32 layer2, u32 layer3, u32 layer4, u32 layer5, u32 layer6, u32 layer7, u32 layer8, u32 layer9, u32 layer10, u32 layer11, u32 layer12, u32 layer13, u32 layer14, u32 layer15, u32 layer16, u32 layer17, u32 layer18, u32 layer19, u32 layer20, u32 layer21, u32 layer22, u32 layer23, u32 layer24, u32 layer25, u32 layer26, u32 layer27, u32 layer28, u32 layer29, u32 layer30, u32 layer31, u32 layer32, u32 layer33, u32 layer34, u32 layer35, u32 layer36, u8 *blob_table, u32 *regs);
int get_reg_info_resize_h(void *ctx, u32 op0, u32 op1, u32 op2, u32 op3, u32 op4, u32 op5, u32 op6, u32 op7, u32 op8, u32 op9, u32 op10, u32 op11, u32 op12, u32 op13, u32 op14, u32 op15, u32 layer0, u32 layer1, u32 layer2, u32 layer3, u32 layer4, u32 layer5, u32 layer6, u32 layer7, u32 layer8, u32 layer9, u32 layer10, u32 layer11, u32 layer12, u32 layer13, u32 layer14, u32 layer15, u32 layer16, u32 layer17, u32 layer18, u32 layer19, u32 layer20, u32 layer21, u32 layer22, u32 layer23, u32 layer24, u32 layer25, u32 layer26, u32 layer27, u32 layer28, u32 layer29, u32 layer30, u32 layer31, u32 layer32, u32 layer33, u32 layer34, u32 layer35, u32 layer36, u8 *blob_table, u32 *reg_info);
int get_reg_info_build_concat_group(void *ctx, u32 op0, u32 op1, u32 op2, u32 op3, u32 op4, u32 op5, u32 op6, u32 op7, u32 op8, u32 op9, u32 op10, u32 op11, u32 op12, u32 op13, u32 op14, u32 op15, u32 layer0, u32 layer1, u32 layer2, u32 layer3, u32 layer4, u32 layer5, u32 layer6, u32 layer7, u32 layer8, u32 layer9, u32 layer10, u32 layer11, u32 layer12, u32 layer13, u32 layer14, u32 layer15, u32 layer16, u32 layer17, u32 layer18, u32 layer19, u32 layer20, u32 layer21, u32 layer22, u32 layer23, u32 layer24, u32 layer25, u32 layer26, u32 layer27, u32 layer28, u32 layer29, u32 layer30, u32 layer31, u32 layer32, u32 layer33, u32 layer34, u32 layer35, u32 layer36, u8 *blob_table, u32 *regs);
int get_reg_info_split_c(void *ctx, u32 op0, u32 op1, u32 op2, u32 op3, u32 op4, u32 op5, u32 op6, u32 op7, u32 op8, u32 op9, u32 op10, u32 op11, u32 op12, u32 op13, u32 op14, u32 op15, u32 layer0, u32 layer1, u32 layer2, u32 layer3, u32 layer4, u32 layer5, u32 layer6, u32 layer7, u32 layer8, u32 layer9, u32 layer10, u32 layer11, u32 layer12, u32 layer13, u32 layer14, u32 layer15, u32 layer16, u32 layer17, u32 layer18, u32 layer19, u32 layer20, u32 layer21, u32 layer22, u32 layer23, u32 layer24, u32 layer25, u32 layer26, u32 layer27, u32 layer28, u32 layer29, u32 layer30, u32 layer31, u32 layer32, u32 layer33, u32 layer34, u32 layer35, u32 layer36, u8 *blob_table, u32 *reg_info);
int get_reg_info_split_w(void *ctx, u32 op0, u32 op1, u32 op2, u32 op3, u32 op4, u32 op5, u32 op6, u32 op7, u32 op8, u32 op9, u32 op10, u32 op11, u32 op12, u32 op13, u32 op14, u32 op15, u32 layer0, u32 layer1, u32 layer2, u32 layer3, u32 layer4, u32 layer5, u32 layer6, u32 layer7, u32 layer8, u32 layer9, u32 layer10, u32 layer11, u32 layer12, u32 layer13, u32 layer14, u32 layer15, u32 layer16, u32 layer17, u32 layer18, u32 layer19, u32 layer20, u32 layer21, u32 layer22, u32 layer23, u32 layer24, u32 layer25, u32 layer26, u32 layer27, u32 layer28, u32 layer29, u32 layer30, u32 layer31, u32 layer32, u32 layer33, u32 layer34, u32 layer35, u32 layer36, u8 *blob_table, u32 *reg_info);
int print_layer_info(void *ctx, u32 op0, u32 op1, u32 op2, u32 op3, u32 op4, u32 op5, u32 op6, u32 op7, u32 op8, u32 op9, u32 op10, u32 op11, u32 op12, u32 op13, u32 op14, u32 op15, u32 layer0, u32 layer1, u32 layer2, u32 layer3, u32 layer4, u32 layer5, u32 layer6, u32 layer7, u32 layer8, u32 layer9, u32 layer10, u32 layer11, u32 layer12, u32 layer13, u32 layer14, u32 layer15, u32 layer16, u32 layer17, u32 layer18, u32 layer19, u32 layer20, u32 layer21, u32 layer22, u32 layer23, u32 layer24, u32 layer25, u32 layer26, u32 layer27, u32 layer28, u32 layer29, u32 layer30, u32 layer31, u32 layer32, u32 layer33, u32 layer34, u32 layer35, u32 layer36, u8 *blob_table);
int print_reg_input_info(void *ctx, u32 w0, u32 w1, u32 w2, u32 w3, u32 w4, u32 w5, u32 w6, u32 w7, u32 w8, u32 w9, u32 w10, u32 w11, u32 w12, u32 w13, u32 w14);
int print_reg_value_array(void *ctx, u32 *vals);
int set_and_get_reg_print(void *ctx, u32 conv_kernel_mode, u32 input_image_address, u32 bias_img_w, u32 img_h_ch, u32 input_image_line_address_stride, u32 kernel_address, u32 kernel_m_w_stride, u32 conv_padding, u32 other_kernel_param_address, u32 pooling, u32 pooling_padding, u32 output_image_address, u32 output_image_line_address_stride, u32 axi_ids, u32 irq_start, u32 op0, u32 op1, u32 op2, u32 op3, u32 op4, u32 op5, u32 op6, u32 op7, u32 op8, u32 op9, u32 op10, u32 op11, u32 op12, u32 op13, u32 op14, u32 op15, u32 layer0, u32 layer1, u32 layer2, u32 layer3, u32 layer4, u32 layer5, u32 layer6, u32 layer7, u32 layer8, u32 layer9, u32 layer10, u32 layer11, u32 layer12, u32 layer13, u32 layer14, u32 layer15, u32 layer16, u32 layer17, u32 layer18, u32 layer19, u32 layer20, u32 layer21, u32 layer22, u32 layer23, u32 layer24, u32 layer25, u32 layer26, u32 layer27, u32 layer28, u32 layer29, u32 layer30, u32 layer31, u32 layer32, u32 layer33, u32 layer34, u32 layer35, u32 layer36, u8 *blob_table);
int cnn_driver_mode_0(void *ctx, u32 op0, u32 op1, u32 op2, u32 op3, u32 op4, u32 op5, u32 op6, u32 op7, u32 op8, u32 op9, u32 op10, u32 op11, u32 op12, u32 op13, u32 op14, u32 op15, u32 layer0, u32 layer1, u32 layer2, u32 layer3, u32 layer4, u32 layer5, u32 layer6, u32 layer7, u32 layer8, u32 layer9, u32 layer10, u32 layer11, u32 layer12, u32 layer13, u32 layer14, u32 layer15, u32 layer16, u32 layer17, u32 layer18, u32 layer19, u32 layer20, u32 layer21, u32 layer22, u32 layer23, u32 layer24, u32 layer25, u32 layer26, u32 layer27, u32 layer28, u32 layer29, u32 layer30, u32 layer31, u32 layer32, u32 layer33, u32 layer34, u32 layer35, u32 layer36, u8 *blob_table);
int cnn_driver_mode_1(void *ctx, u32 op0, u32 op1, u32 op2, u32 op3, u32 op4, u32 op5, u32 op6, u32 op7, u32 op8, u32 op9, u32 op10, u32 op11, u32 op12, u32 op13, u32 op14, u32 op15, u32 layer0, u32 layer1, u32 layer2, u32 layer3, u32 layer4, u32 layer5, u32 layer6, u32 layer7, u32 layer8, u32 layer9, u32 layer10, u32 layer11, u32 layer12, u32 layer13, u32 layer14, u32 layer15, u32 layer16, u32 layer17, u32 layer18, u32 layer19, u32 layer20, u32 layer21, u32 layer22, u32 layer23, u32 layer24, u32 layer25, u32 layer26, u32 layer27, u32 layer28, u32 layer29, u32 layer30, u32 layer31, u32 layer32, u32 layer33, u32 layer34, u32 layer35, u32 layer36, u8 *blob_table);
int cnn_driver_mode_1_opt_case1(void *ctx, u32 op0, u32 op1, u32 op2, u32 op3, u32 op4, u32 op5, u32 op6, u32 op7, u32 op8, u32 op9, u32 op10, u32 op11, u32 op12, u32 op13, u32 op14, u32 op15, u32 layer0, u32 layer1, u32 layer2, u32 layer3, u32 layer4, u32 layer5, u32 layer6, u32 layer7, u32 layer8, u32 layer9, u32 layer10, u32 layer11, u32 layer12, u32 layer13, u32 layer14, u32 layer15, u32 layer16, u32 layer17, u32 layer18, u32 layer19, u32 layer20, u32 layer21, u32 layer22, u32 layer23, u32 layer24, u32 layer25, u32 layer26, u32 layer27, u32 layer28, u32 layer29, u32 layer30, u32 layer31, u32 layer32, u32 layer33, u32 layer34, u32 layer35, u32 layer36, u8 *blob_table);
int cnn_driver_mode_2(void *ctx, u32 op0, u32 op1, u32 op2, u32 op3, u32 op4, u32 op5, u32 op6, u32 op7, u32 op8, u32 op9, u32 op10, u32 op11, u32 op12, u32 op13, u32 op14, u32 op15, u32 layer0, u32 layer1, u32 layer2, u32 layer3, u32 layer4, u32 layer5, u32 layer6, u32 layer7, u32 layer8, u32 layer9, u32 layer10, u32 layer11, u32 layer12, u32 layer13, u32 layer14, u32 layer15, u32 layer16, u32 layer17, u32 layer18, u32 layer19, u32 layer20, u32 layer21, u32 layer22, u32 layer23, u32 layer24, u32 layer25, u32 layer26, u32 layer27, u32 layer28, u32 layer29, u32 layer30, u32 layer31, u32 layer32, u32 layer33, u32 layer34, u32 layer35, u32 layer36, u8 *blob_table);
int cnn_driver(void *ctx, u32 op0, u32 op1, u32 op2, u32 op3, u32 op4, u32 op5, u32 op6, u32 op7, u32 op8, u32 op9, u32 op10, u32 op11, u32 op12, u32 op13, u32 op14, u32 op15, u32 layer0, u32 layer1, u32 layer2, u32 layer3, u32 layer4, u32 layer5, u32 layer6, u32 layer7, u32 layer8, u32 layer9, u32 layer10, u32 layer11, u32 layer12, u32 layer13, u32 layer14, u32 layer15, u32 layer16, u32 layer17, u32 layer18, u32 layer19, u32 layer20, u32 layer21, u32 layer22, u32 layer23, u32 layer24, u32 layer25, u32 layer26, u32 layer27, u32 layer28, u32 layer29, u32 layer30, u32 layer31, u32 layer32, u32 layer33, u32 layer34, u32 layer35, u32 layer36, u8 *blob_table);
int nne_driver_concat_c(void *ctx, u32 op0, u32 op1, u32 op2, u32 op3, u32 op4, u32 op5, u32 op6, u32 op7, u32 op8, u32 op9, u32 op10, u32 op11, u32 op12, u32 op13, u32 op14, u32 op15, u32 layer0, u32 layer1, u32 layer2, u32 layer3, u32 layer4, u32 layer5, u32 layer6, u32 layer7, u32 layer8, u32 layer9, u32 layer10, u32 layer11, u32 layer12, u32 layer13, u32 layer14, u32 layer15, u32 layer16, u32 layer17, u32 layer18, u32 layer19, u32 layer20, u32 layer21, u32 layer22, u32 layer23, u32 layer24, u32 layer25, u32 layer26, u32 layer27, u32 layer28, u32 layer29, u32 layer30, u32 layer31, u32 layer32, u32 layer33, u32 layer34, u32 layer35, u32 layer36, u8 *blob_table);
int nne_driver_concat_w(void *ctx, u32 op0, u32 op1, u32 op2, u32 op3, u32 op4, u32 op5, u32 op6, u32 op7, u32 op8, u32 op9, u32 op10, u32 op11, u32 op12, u32 op13, u32 op14, u32 op15, u32 layer0, u32 layer1, u32 layer2, u32 layer3, u32 layer4, u32 layer5, u32 layer6, u32 layer7, u32 layer8, u32 layer9, u32 layer10, u32 layer11, u32 layer12, u32 layer13, u32 layer14, u32 layer15, u32 layer16, u32 layer17, u32 layer18, u32 layer19, u32 layer20, u32 layer21, u32 layer22, u32 layer23, u32 layer24, u32 layer25, u32 layer26, u32 layer27, u32 layer28, u32 layer29, u32 layer30, u32 layer31, u32 layer32, u32 layer33, u32 layer34, u32 layer35, u32 layer36, u8 *blob_table);
int nne_driver_resize_h(void *ctx, u32 op0, u32 op1, u32 op2, u32 op3, u32 op4, u32 op5, u32 op6, u32 op7, u32 op8, u32 op9, u32 op10, u32 op11, u32 op12, u32 op13, u32 op14, u32 op15, u32 layer0, u32 layer1, u32 layer2, u32 layer3, u32 layer4, u32 layer5, u32 layer6, u32 layer7, u32 layer8, u32 layer9, u32 layer10, u32 layer11, u32 layer12, u32 layer13, u32 layer14, u32 layer15, u32 layer16, u32 layer17, u32 layer18, u32 layer19, u32 layer20, u32 layer21, u32 layer22, u32 layer23, u32 layer24, u32 layer25, u32 layer26, u32 layer27, u32 layer28, u32 layer29, u32 layer30, u32 layer31, u32 layer32, u32 layer33, u32 layer34, u32 layer35, u32 layer36, u8 *blob_table);
int nne_driver_build_concat_group(void *ctx, u32 op0, u32 op1, u32 op2, u32 op3, u32 op4, u32 op5, u32 op6, u32 op7, u32 op8, u32 op9, u32 op10, u32 op11, u32 op12, u32 op13, u32 op14, u32 op15, u32 layer0, u32 layer1, u32 layer2, u32 layer3, u32 layer4, u32 layer5, u32 layer6, u32 layer7, u32 layer8, u32 layer9, u32 layer10, u32 layer11, u32 layer12, u32 layer13, u32 layer14, u32 layer15, u32 layer16, u32 layer17, u32 layer18, u32 layer19, u32 layer20, u32 layer21, u32 layer22, u32 layer23, u32 layer24, u32 layer25, u32 layer26, u32 layer27, u32 layer28, u32 layer29, u32 layer30, u32 layer31, u32 layer32, u32 layer33, u32 layer34, u32 layer35, u32 layer36, u8 *blob_table);
int nne_driver_split_c(void *ctx, u32 op0, u32 op1, u32 op2, u32 op3, u32 op4, u32 op5, u32 op6, u32 op7, u32 op8, u32 op9, u32 op10, u32 op11, u32 op12, u32 op13, u32 op14, u32 op15, u32 layer0, u32 layer1, u32 layer2, u32 layer3, u32 layer4, u32 layer5, u32 layer6, u32 layer7, u32 layer8, u32 layer9, u32 layer10, u32 layer11, u32 layer12, u32 layer13, u32 layer14, u32 layer15, u32 layer16, u32 layer17, u32 layer18, u32 layer19, u32 layer20, u32 layer21, u32 layer22, u32 layer23, u32 layer24, u32 layer25, u32 layer26, u32 layer27, u32 layer28, u32 layer29, u32 layer30, u32 layer31, u32 layer32, u32 layer33, u32 layer34, u32 layer35, u32 layer36, u8 *blob_table);
int nne_driver_split_w(void *ctx, u32 op0, u32 op1, u32 op2, u32 op3, u32 op4, u32 op5, u32 op6, u32 op7, u32 op8, u32 op9, u32 op10, u32 op11, u32 op12, u32 op13, u32 op14, u32 op15, u32 layer0, u32 layer1, u32 layer2, u32 layer3, u32 layer4, u32 layer5, u32 layer6, u32 layer7, u32 layer8, u32 layer9, u32 layer10, u32 layer11, u32 layer12, u32 layer13, u32 layer14, u32 layer15, u32 layer16, u32 layer17, u32 layer18, u32 layer19, u32 layer20, u32 layer21, u32 layer22, u32 layer23, u32 layer24, u32 layer25, u32 layer26, u32 layer27, u32 layer28, u32 layer29, u32 layer30, u32 layer31, u32 layer32, u32 layer33, u32 layer34, u32 layer35, u32 layer36, u8 *blob_table);
int h322d_bpp_process(void *ctx, u32 *instruction, int instruction_num);
int h322d_bpp_process_test(void *ctx, int group, u32 arg3, u32 arg4);
int h322d_bpp_process_test_2(void *handle, u32 arg1, u32 arg2, int arg3, int arg4);
int h322d_dm_resize_w_test2(void *ctx, u32 op0, u32 op1, u32 op2, u32 op3, u32 op4, u32 op5, u32 op6, u32 op7, u32 op8, u32 op9, u32 op10, u32 op11, u32 op12, u32 op13, u32 op14, u32 op15, u32 layer0, u32 layer1, u32 layer2, u32 layer3, u32 layer4, u32 layer5, u32 layer6, u32 layer7, u32 layer8, u32 layer9, u32 layer10, u32 layer11, u32 layer12, u32 layer13, u32 layer14, u32 layer15, u32 layer16, u32 layer17, u32 layer18, u32 layer19, u32 layer20, u32 layer21, u32 layer22, u32 layer23, u32 layer24, u32 layer25, u32 layer26, u32 layer27, u32 layer28, u32 layer29, u32 layer30, u32 layer31, u32 layer32, u32 layer33, u32 layer34, u32 layer35, u32 layer36, u8 *blob_table);
int nne_pre_process(void *ctx, void *handle, void *frame_blobs, void *model_input_blobs);
int nne_pre_process_ForInterrupt(void *ctx, void *handle, void *frame_blobs, void *model_input_blobs);
int nne_pre_process_ForBPP(void *ctx, void *handle, void *frame_blobs, void *model_input_blobs);
int nne_set_layer_info_ext_all(void *ctx, void *ch);
int nne_check_user_input_info(void *handle, void *net_handle);
int nne_fun_global_pool_int(void *ctx, u32 op0, u32 op1, u32 op2, u32 op3, u32 op4, u32 op5, u32 op6, u32 op7, u32 op8, u32 op9, u32 op10, u32 op11, u32 op12, u32 op13, u32 op14, u32 op15, u32 layer0, u32 layer1, u32 layer2, u32 layer3, u32 layer4, u32 layer5, u32 layer6, u32 layer7, u32 layer8, u32 layer9, u32 layer10, u32 layer11, u32 layer12, u32 layer13, u32 layer14, u32 layer15, u32 layer16, u32 layer17, u32 layer18, u32 layer19, u32 layer20, u32 layer21, u32 layer22, u32 layer23, u32 layer24, u32 layer25, u32 layer26, u32 layer27, u32 layer28, u32 layer29, u32 layer30, u32 layer31, u32 layer32, u32 layer33, u32 layer34, u32 layer35, u32 layer36, u8 *blob_table);
int nne_fun_other_pool_int(void *ctx, u32 op0, u32 op1, u32 op2, u32 op3, u32 op4, u32 op5, u32 op6, u32 op7, u32 op8, u32 op9, u32 op10, u32 op11, u32 op12, u32 op13, u32 op14, u32 op15, u32 layer0, u32 layer1, u32 layer2, u32 layer3, u32 layer4, u32 layer5, u32 layer6, u32 layer7, u32 layer8, u32 layer9, u32 layer10, u32 layer11, u32 layer12, u32 layer13, u32 layer14, u32 layer15, u32 layer16, u32 layer17, u32 layer18, u32 layer19, u32 layer20, u32 layer21, u32 layer22, u32 layer23, u32 layer24, u32 layer25, u32 layer26, u32 layer27, u32 layer28, u32 layer29, u32 layer30, u32 layer31, u32 layer32, u32 layer33, u32 layer34, u32 layer35, u32 layer36, u8 *blob_table);
int nne_fun_padding_int(void *ctx, u32 op0, u32 op1, u32 op2, u32 op3, u32 op4, u32 op5, u32 op6, u32 op7, u32 op8, u32 op9, u32 op10, u32 op11, u32 op12, u32 op13, u32 op14, u32 op15, u32 layer0, u32 layer1, u32 layer2, u32 layer3, u32 layer4, u32 layer5, u32 layer6, u32 layer7, u32 layer8, u32 layer9, u32 layer10, u32 layer11, u32 layer12, u32 layer13, u32 layer14, u32 layer15, u32 layer16, u32 layer17, u32 layer18, u32 layer19, u32 layer20, u32 layer21, u32 layer22, u32 layer23, u32 layer24, u32 layer25, u32 layer26, u32 layer27, u32 layer28, u32 layer29, u32 layer30, u32 layer31, u32 layer32, u32 layer33, u32 layer34, u32 layer35, u32 layer36, u8 *blob_table);
int nne_fun_concat_shuffle_split_int(void *ctx, u32 op0, u32 op1, u32 op2, u32 op3, u32 op4, u32 op5, u32 op6, u32 op7, u32 op8, u32 op9, u32 op10, u32 op11, u32 op12, u32 op13, u32 op14, u32 op15, u32 layer0, u32 layer1, u32 layer2, u32 layer3, u32 layer4, u32 layer5, u32 layer6, u32 layer7, u32 layer8, u32 layer9, u32 layer10, u32 layer11, u32 layer12, u32 layer13, u32 layer14, u32 layer15, u32 layer16, u32 layer17, u32 layer18, u32 layer19, u32 layer20, u32 layer21, u32 layer22, u32 layer23, u32 layer24, u32 layer25, u32 layer26, u32 layer27, u32 layer28, u32 layer29, u32 layer30, u32 layer31, u32 layer32, u32 layer33, u32 layer34, u32 layer35, u32 layer36, u8 *blob_table);
int nne_fun_concat_shuffle_int(void *ctx, u32 op0, u32 op1, u32 op2, u32 op3, u32 op4, u32 op5, u32 op6, u32 op7, u32 op8, u32 op9, u32 op10, u32 op11, u32 op12, u32 op13, u32 op14, u32 op15, u32 layer0, u32 layer1, u32 layer2, u32 layer3, u32 layer4, u32 layer5, u32 layer6, u32 layer7, u32 layer8, u32 layer9, u32 layer10, u32 layer11, u32 layer12, u32 layer13, u32 layer14, u32 layer15, u32 layer16, u32 layer17, u32 layer18, u32 layer19, u32 layer20, u32 layer21, u32 layer22, u32 layer23, u32 layer24, u32 layer25, u32 layer26, u32 layer27, u32 layer28, u32 layer29, u32 layer30, u32 layer31, u32 layer32, u32 layer33, u32 layer34, u32 layer35, u32 layer36, u8 *blob_table);
int nne_fun_resize_w_int(void *ctx, u32 op0, u32 op1, u32 op2, u32 op3, u32 op4, u32 op5, u32 op6, u32 op7, u32 op8, u32 op9, u32 op10, u32 op11, u32 op12, u32 op13, u32 op14, u32 op15, u32 layer0, u32 layer1, u32 layer2, u32 layer3, u32 layer4, u32 layer5, u32 layer6, u32 layer7, u32 layer8, u32 layer9, u32 layer10, u32 layer11, u32 layer12, u32 layer13, u32 layer14, u32 layer15, u32 layer16, u32 layer17, u32 layer18, u32 layer19, u32 layer20, u32 layer21, u32 layer22, u32 layer23, u32 layer24, u32 layer25, u32 layer26, u32 layer27, u32 layer28, u32 layer29, u32 layer30, u32 layer31, u32 layer32, u32 layer33, u32 layer34, u32 layer35, u32 layer36, u8 *blob_table);
int nne_fun_reshape_int(void *ctx, u32 op0, u32 op1, u32 op2, u32 op3, u32 op4, u32 op5, u32 op6, u32 op7, u32 op8, u32 op9, u32 op10, u32 op11, u32 op12, u32 op13, u32 op14, u32 op15, u32 layer0, u32 layer1, u32 layer2, u32 layer3, u32 layer4, u32 layer5, u32 layer6, u32 layer7, u32 layer8, u32 layer9, u32 layer10, u32 layer11, u32 layer12, u32 layer13, u32 layer14, u32 layer15, u32 layer16, u32 layer17, u32 layer18, u32 layer19, u32 layer20, u32 layer21, u32 layer22, u32 layer23, u32 layer24, u32 layer25, u32 layer26, u32 layer27, u32 layer28, u32 layer29, u32 layer30, u32 layer31, u32 layer32, u32 layer33, u32 layer34, u32 layer35, u32 layer36, u8 *blob_table);
int nne_fun_slice_int(void *ctx, u32 op0, u32 op1, u32 op2, u32 op3, u32 op4, u32 op5, u32 op6, u32 op7, u32 op8, u32 op9, u32 op10, u32 op11, u32 op12, u32 op13, u32 op14, u32 op15, u32 layer0, u32 layer1, u32 layer2, u32 layer3, u32 layer4, u32 layer5, u32 layer6, u32 layer7, u32 layer8, u32 layer9, u32 layer10, u32 layer11, u32 layer12, u32 layer13, u32 layer14, u32 layer15, u32 layer16, u32 layer17, u32 layer18, u32 layer19, u32 layer20, u32 layer21, u32 layer22, u32 layer23, u32 layer24, u32 layer25, u32 layer26, u32 layer27, u32 layer28, u32 layer29, u32 layer30, u32 layer31, u32 layer32, u32 layer33, u32 layer34, u32 layer35, u32 layer36, u8 *blob_table);
int nne_fun_split_h_int(void *ctx, u32 op0, u32 op1, u32 op2, u32 op3, u32 op4, u32 op5, u32 op6, u32 op7, u32 op8, u32 op9, u32 op10, u32 op11, u32 op12, u32 op13, u32 op14, u32 op15, u32 layer0, u32 layer1, u32 layer2, u32 layer3, u32 layer4, u32 layer5, u32 layer6, u32 layer7, u32 layer8, u32 layer9, u32 layer10, u32 layer11, u32 layer12, u32 layer13, u32 layer14, u32 layer15, u32 layer16, u32 layer17, u32 layer18, u32 layer19, u32 layer20, u32 layer21, u32 layer22, u32 layer23, u32 layer24, u32 layer25, u32 layer26, u32 layer27, u32 layer28, u32 layer29, u32 layer30, u32 layer31, u32 layer32, u32 layer33, u32 layer34, u32 layer35, u32 layer36, u8 *blob_table);
int nne_fun_concat_h_int(void *ctx, u32 op0, u32 op1, u32 op2, u32 op3, u32 op4, u32 op5, u32 op6, u32 op7, u32 op8, u32 op9, u32 op10, u32 op11, u32 op12, u32 op13, u32 op14, u32 op15, u32 layer0, u32 layer1, u32 layer2, u32 layer3, u32 layer4, u32 layer5, u32 layer6, u32 layer7, u32 layer8, u32 layer9, u32 layer10, u32 layer11, u32 layer12, u32 layer13, u32 layer14, u32 layer15, u32 layer16, u32 layer17, u32 layer18, u32 layer19, u32 layer20, u32 layer21, u32 layer22, u32 layer23, u32 layer24, u32 layer25, u32 layer26, u32 layer27, u32 layer28, u32 layer29, u32 layer30, u32 layer31, u32 layer32, u32 layer33, u32 layer34, u32 layer35, u32 layer36, u8 *blob_table);
int nne_fun_transpose_int(void *ctx, u32 op0, u32 op1, u32 op2, u32 op3, u32 op4, u32 op5, u32 op6, u32 op7, u32 op8, u32 op9, u32 op10, u32 op11, u32 op12, u32 op13, u32 op14, u32 op15, u32 layer0, u32 layer1, u32 layer2, u32 layer3, u32 layer4, u32 layer5, u32 layer6, u32 layer7, u32 layer8, u32 layer9, u32 layer10, u32 layer11, u32 layer12, u32 layer13, u32 layer14, u32 layer15, u32 layer16, u32 layer17, u32 layer18, u32 layer19, u32 layer20, u32 layer21, u32 layer22, u32 layer23, u32 layer24, u32 layer25, u32 layer26, u32 layer27, u32 layer28, u32 layer29, u32 layer30, u32 layer31, u32 layer32, u32 layer33, u32 layer34, u32 layer35, u32 layer36, u8 *blob_table);
int nne_fun_concat_w_cpu_int(void *ctx, u32 op0, u32 op1, u32 op2, u32 op3, u32 op4, u32 op5, u32 op6, u32 op7, u32 op8, u32 op9, u32 op10, u32 op11, u32 op12, u32 op13, u32 op14, u32 op15, u32 layer0, u32 layer1, u32 layer2, u32 layer3, u32 layer4, u32 layer5, u32 layer6, u32 layer7, u32 layer8, u32 layer9, u32 layer10, u32 layer11, u32 layer12, u32 layer13, u32 layer14, u32 layer15, u32 layer16, u32 layer17, u32 layer18, u32 layer19, u32 layer20, u32 layer21, u32 layer22, u32 layer23, u32 layer24, u32 layer25, u32 layer26, u32 layer27, u32 layer28, u32 layer29, u32 layer30, u32 layer31, u32 layer32, u32 layer33, u32 layer34, u32 layer35, u32 layer36, u8 *blob_table);
int nne_fun_split_w_cpu_int(void *ctx, u32 op0, u32 op1, u32 op2, u32 op3, u32 op4, u32 op5, u32 op6, u32 op7, u32 op8, u32 op9, u32 op10, u32 op11, u32 op12, u32 op13, u32 op14, u32 op15, u32 layer0, u32 layer1, u32 layer2, u32 layer3, u32 layer4, u32 layer5, u32 layer6, u32 layer7, u32 layer8, u32 layer9, u32 layer10, u32 layer11, u32 layer12, u32 layer13, u32 layer14, u32 layer15, u32 layer16, u32 layer17, u32 layer18, u32 layer19, u32 layer20, u32 layer21, u32 layer22, u32 layer23, u32 layer24, u32 layer25, u32 layer26, u32 layer27, u32 layer28, u32 layer29, u32 layer30, u32 layer31, u32 layer32, u32 layer33, u32 layer34, u32 layer35, u32 layer36, u8 *blob_table);
int nne_data_arrange_hcw2chw_s8(s8 *src, s8 *dst, int w, int h, int c);
int nne_fun_flatten_int(void *ctx, u32 op0, u32 op1, u32 op2, u32 op3, u32 op4, u32 op5, u32 op6, u32 op7, u32 op8, u32 op9, u32 op10, u32 op11, u32 op12, u32 op13, u32 op14, u32 op15, u32 layer0, u32 layer1, u32 layer2, u32 layer3, u32 layer4, u32 layer5, u32 layer6, u32 layer7, u32 layer8, u32 layer9, u32 layer10, u32 layer11, u32 layer12, u32 layer13, u32 layer14, u32 layer15, u32 layer16, u32 layer17, u32 layer18, u32 layer19, u32 layer20, u32 layer21, u32 layer22, u32 layer23, u32 layer24, u32 layer25, u32 layer26, u32 layer27, u32 layer28, u32 layer29, u32 layer30, u32 layer31, u32 layer32, u32 layer33, u32 layer34, u32 layer35, u32 layer36, u8 *blob_table);
int nne_data_arrange_hcw2chw_u8(u8 *src, u8 *dst, int w, int h, int c);
int nne_interrupt_reg_deinit(void *cb, void *net);
int nne_interrupt_reg_init(void *ctx, void *net_handle);
int init_module(void);
void cleanup_module(void);

int npu_cb_get_chipid(u32 *chipid)
{
	if (!chipid)
		return 0;
	*chipid = *(volatile u32 *)0xf00083fc;
	return 1;
}

/*
 * Copy the boxes a model found into the caller's result list, converting them
 * from model input coordinates to picture coordinates.
 *
 * boxes:  nine tables of 0x18-byte records {id, x1, y1, x2, y2, score}, with
 *         room for 100, 100, 50, 50, 50, 20, 50, 50 and 50 records, then the
 *         nine record counts at +0x30c0.
 * result: the total count at +0 (set by the callers), then 0x18-byte records
 *         {label, x1, y1, x2, y2, score}. The label is the table's number;
 *         label 2 is never produced.
 * input:  +0x08/+0x0c picture width/height, +0x10/+0x14 crop x/y,
 *         +0x18/+0x1c crop width/height.
 * use_crop is nonzero when the model ran on the crop, not the whole picture.
 *
 * The stock code spells out all 27 loops (nine tables, three conversions).
 * An unknown model id leaves the model size 0, so unless the picture size is
 * also 0 the coordinates are divided by 0.0f, as in the stock code.
 *
 * Uncertain: x2/y2 are read as corners, not as a size, only because the crop
 * origin is added to them too. The function's real name is unknown.
 */
#define BOX_COUNT(n)	(*(int *)((u8 *)boxes + 0x30c0 + (n) * 4))

#define BOX_BASE_1	BOX_COUNT(0)

#define BOX_BASE_2	(BOX_BASE_1 + BOX_COUNT(1))

#define BOX_BASE_3	(BOX_BASE_2 + BOX_COUNT(2))

#define BOX_BASE_4	(BOX_BASE_3 + BOX_COUNT(3))

#define BOX_BASE_5	(BOX_BASE_4 + BOX_COUNT(4))

#define BOX_BASE_6	(BOX_BASE_5 + BOX_COUNT(5))

#define BOX_BASE_7	(BOX_BASE_6 + BOX_COUNT(6))

#define BOX_BASE_8	(BOX_BASE_7 + BOX_COUNT(7))

/* Append table n, stored at boxes + offset, after the first base records. */
#define PUT_TABLE(n, label, offset, base, X, Y)				\
	do {								\
		src = (u32 *)((u8 *)boxes + (offset));			\
		for (i = 0; i < BOX_COUNT(n); i++) {			\
			dst = (u32 *)((u8 *)result + 4) + ((base) + i) * 6; \
			dst[0] = (label);				\
			dst[1] = X(src[1]);				\
			dst[2] = Y(src[2]);				\
			dst[3] = X(src[3]);				\
			dst[4] = Y(src[4]);				\
			dst[5] = src[5];				\
			src += 6;					\
		}							\
	} while (0)

#define PUT_ALL_TABLES(X, Y)						\
	do {								\
		PUT_TABLE(0, 0, 0x0000, 0, X, Y);			\
		PUT_TABLE(1, 1, 0x0960, BOX_BASE_1, X, Y);		\
		PUT_TABLE(2, 3, 0x12c0, BOX_BASE_2, X, Y);		\
		PUT_TABLE(3, 4, 0x1770, BOX_BASE_3, X, Y);		\
		PUT_TABLE(4, 5, 0x1c20, BOX_BASE_4, X, Y);		\
		PUT_TABLE(5, 6, 0x20d0, BOX_BASE_5, X, Y);		\
		PUT_TABLE(6, 7, 0x22b0, BOX_BASE_6, X, Y);		\
		PUT_TABLE(7, 8, 0x2760, BOX_BASE_7, X, Y);		\
		PUT_TABLE(8, 9, 0x2c10, BOX_BASE_8, X, Y);		\
	} while (0)

#define SAME(v)		(v)

#define SCALE_X(v)	((u32)((float)(v) / (float)model_w * (float)in[2]))

#define SCALE_Y(v)	((u32)((float)(v) / (float)model_h * (float)in[3]))

#define CROP_X(v)	((u32)((float)(v) / (float)model_w * (float)in[6] + \
			       (float)in[4]))

#define CROP_Y(v)	((u32)((float)(v) / (float)model_h * (float)in[7] + \
			       (float)in[5]))

void nna_boxes_to_result(void *ctx, void *input, void *boxes, void *result,
		       int use_crop)
{
	int *in = input;
	u32 *src;
	u32 *dst;
	int model_w;
	int model_h;
	int i;

	/* model id */
	switch (*(u32 *)(*(u8 **)(*(u8 **)ctx + 4) + 4)) {
	case 0:
	case 2:
	case 13:
	case 14:
	case 20:
	case 27:
		model_w = 320;
		model_h = 180;
		break;
	case 1:
	case 18:
		model_w = 640;
		model_h = 360;
		break;
	case 6:
		model_w = 416;
		model_h = 256;
		break;
	case 5:
	case 7:
	case 11:
	case 12:
	case 15:
	case 17:
	case 19:
	case 26:
		model_w = 640;
		model_h = 384;
		break;
	case 8:
	case 9:
	case 10:
	case 28:
	case 31:
	case 32:
	case 33:
	case 34:
	case 39:
	case 45:
	case 46:
	case 47:
	case 53:
		model_w = 320;
		model_h = 192;
		break;
	case 16:
	case 23:
		model_w = 64;
		model_h = 64;
		break;
	case 3:
	case 4:
	case 24:
	case 25:
		model_w = 224;
		model_h = 224;
		break;
	case 21:
	case 22:
		model_w = 112;
		model_h = 112;
		break;
	case 37:
	case 38:
	case 40:
	case 41:
	case 42:
	case 43:
	case 44:
		model_w = 480;
		model_h = 288;
		break;
	default:
		model_w = 0;
		model_h = 0;
		break;
	}

	if (use_crop)
		PUT_ALL_TABLES(CROP_X, CROP_Y);
	else if (model_w == in[2] && model_h == in[3])
		PUT_ALL_TABLES(SAME, SAME);
	else
		PUT_ALL_TABLES(SCALE_X, SCALE_Y);
}

#undef BOX_COUNT

#undef BOX_BASE_1

#undef BOX_BASE_2

#undef BOX_BASE_3

#undef BOX_BASE_4

#undef BOX_BASE_5

#undef BOX_BASE_6

#undef BOX_BASE_7

#undef BOX_BASE_8

#undef PUT_TABLE

#undef PUT_ALL_TABLES

#undef SAME

#undef SCALE_X

#undef SCALE_Y

#undef CROP_X

#undef CROP_Y

void npu_write_reg_list(u32 *regs, u32 *vals, int count)
{
	int i;
	u32 off;

	if (count == 0)
		return;
	for (i = 0; i != count; i++) {
		if (trace_level > 2) {
			off = regs[i] - *(u32 *)(npu_state + 0xc);
			printk("\0013reg:%08x->val:%08x\n",
			       off + *(u32 *)(npu_state + 0x10), vals[i]);
		}
		*(u32 *)regs[i] = vals[i];
	}
}

int npu_cb_begin_cpu_access(void *addr, long size, long fd)
{
	if (trace_level > 2)
		printk("\0013%s: addr 0x%p size %ld fd %ld\n",
		       "npu_cb_begin_cpu_access", addr, size, fd);
	return 0;
}

int npu_cb_timer_finish(void)
{
	if (trace_level > 2)
		printk("\0013%s\n", "npu_cb_timer_finish");
	return 0;
}

void npu_cb_timer_start(void)
{
	if (trace_level < 3)
		return;
	printk("\0013%s\n", "npu_cb_timer_start");
}

void npu_cb_flush_dcache(void)
{
	if (trace_level < 3)
		return;
	printk("\0013%s\n", "npu_cb_flush_dcache");
}

void npu_cb_write_reg_array(u32 *regs, u32 *vals, int count)
{
	int i;
	u32 reg;
	u32 base;
	u32 size;

	if (count == 0)
		return;

	for (i = 0; i != count; i++) {
		reg = regs[i];
		base = *(u32 *)(npu_state + 0x10);
		size = *(u32 *)(npu_state + 0x14);
		if (reg >= base && reg < base + size) {
			*(u32 *)(*(u8 **)(npu_state + 0xc) + (reg - base)) = vals[i];
			if (trace_level > 2)
				printk("\0013reg:%08x<-val:%08x\n", reg, vals[i]);
		} else {
			base = *(u32 *)(npu_state + 0x44);
			size = *(u32 *)(npu_state + 0x48);
			if (reg >= base && reg < base + size) {
				*(u32 *)(*(u8 **)(npu_state + 0x40) + (reg - base)) = vals[i];
				if (trace_level > 2)
					printk("\0013reg:%08lx<-val:%08lx\n",
					       (unsigned long)reg, (unsigned long)vals[i]);
			} else if (trace_level > 0) {
				printk("\0013reg %08lx is invalid!\n", (unsigned long)reg);
			}
		}
	}
}

u32 npu_cb_read_reg(u32 reg)
{
	u32 base;
	u32 size;
	u32 val;

	base = *(u32 *)(npu_state + 0x10);
	size = *(u32 *)(npu_state + 0x14);
	if (reg >= base && reg < base + size) {
		val = *(u32 *)(*(u8 **)(npu_state + 0xc) + (reg - base));
		if (trace_level > 2)
			printk("\0013reg:%08x->val:%08x\n", reg, val);
		return val;
	}

	base = *(u32 *)(npu_state + 0x44);
	size = *(u32 *)(npu_state + 0x48);
	if (reg >= base && reg < base + size) {
		val = *(u32 *)(*(u8 **)(npu_state + 0x40) + (reg - base));
		if (trace_level > 2)
			printk("\0013reg:%08lx->val:%08x\n", (unsigned long)reg, val);
		return val;
	}

	if (trace_level > 0)
		printk("\0013reg %08lx is invalid!\n", (unsigned long)reg);
	return 0;
}

int nna_check_model_param(u32 model_type, u32 *param)
{
	if ((model_type < 0x1d && ((0x1c1e0007 >> model_type) & 1)) ||
	    ((model_type & ~0x20) - 5 < 0xb) ||
	    (model_type - 0x1f < 4) ||
	    model_type == 0x35) {
		if (param[0] > 1000) {
			if (trace_level > 0)
				printk("\0013param model_param->param.hd_param.classify_threshold = %d, it must be in range [0-1000]\n",
				       param[0]);
			return 0x101;
		}
		if (param[1] > 10) {
			if (trace_level > 0)
				printk("\0013param model_param->param.hd_param.IoU_threshold = %d, it must be in range [0-10]\n",
				       param[1]);
			return 0x101;
		}
		if (param[2] <= 9)
			return 0;
		if (trace_level > 0)
			printk("\0013param model_param->param.hd_param.target_type = %d, it must be in range [%d-%d]\n",
			       param[2], 0, 9);
		return 0x101;
	}

	if (model_type < 0x1a && ((0x03200010 >> model_type) & 1)) {
		if (param[0] < 0x3e9)
			return 0;
		if (trace_level > 0)
			printk("\0013param model_param->param.fas_param.confidence_threshold = %d, it must be in range [0-1000]\n",
			       param[0]);
		return 0x101;
	}

	if (model_type == 0x16 || model_type == 3) {
		if (param[0] < 0x3e9)
			return 0;
		if (trace_level > 0)
			printk("\0013param model_param->param.fr_param.cos_distance_threshold = %d, it must be in range [0-1000]\n",
			       param[0]);
		return 0x101;
	}

	if (model_type != 0x17 && model_type != 0x10)
		return 0;
	if (param[0] < 0x3e9)
		return 0;
	if (trace_level > 0)
		printk("\0013param model_param->param.gesture_param.confidence_threshold = %d, it must be in range [0-1000]\n",
		       param[0]);
	return 0x101;
}

void ak_nna_destroy_chn(void *node)
{
	u8 *ctx = node;
	struct list_head *entry;
	int ret;

	if (!ctx)
		return;

	if (*(int *)(npu_state + 0xb8) == 1)
		ret = NNA_DeLoad_DynamicMemory(*(u8 **)(ctx + 0x24));
	else
		ret = NNA_DeLoad(*(void **)(ctx + 0x24));
	if (ret != 0 && trace_level > 0)
		printk("\0013NNA_DeLoad error(%d)\n", ret);

	if ((*(u8 *)(ctx + 0x38) & 1) && *(void **)(ctx + 4)) {
		vfree(*(void **)(ctx + 4));
		*(void **)(ctx + 0xc) = NULL;
		*(void **)(ctx + 4) = NULL;
	}
	if (*(void **)ctx) {
		kfree(*(void **)ctx);
		*(void **)ctx = NULL;
	}
	if (*(void **)(ctx + 0x2c)) {
		kfree(*(void **)(ctx + 0x2c));
		*(void **)(ctx + 0x2c) = NULL;
	}

	entry = (struct list_head *)(ctx + 0x30);
	entry->prev->next = entry->next;
	entry->next->prev = entry->prev;
	entry->next = (struct list_head *)0x100;
	entry->prev = (struct list_head *)0x200;
	kfree(ctx);
	*(int *)(npu_state + 0xa0) -= 1;
}

int ak_nna_deinit(void)
{
	struct list_head *head;
	struct list_head *pos;
	struct list_head *next;

	if (*(u8 *)(npu_state + 0xc0) & 2) {
		head = (struct list_head *)(npu_state + 0x98);
		pos = head->next;
		next = pos->next;
		while (pos != head) {
			ak_nna_destroy_chn((u8 *)pos - 0x30);
			pos = next;
			next = pos->next;
		}
		*(u8 *)(npu_state + 0xc0) &= ~2;
		return 0;
	}
	if (trace_level > 0)
		printk("\0013nna is already deinit\n");
	return 0x109;
}

void npu_cb_mutex_delete(struct mutex *mutex)
{
	kfree(mutex);
}

void npu_cb_free(const void *ptr)
{
	kfree(ptr);
}

int ak_nne_destroy_ch(u8 *nne_net_handle)
{
	struct list_head *head;
	struct list_head *pos;
	u8 *node;
	int ret;

	if (!nne_net_handle) {
		if (trace_level > 0)
			printk("\0013nne_net_handle is NULL!\n");
		return 0x101;
	}
	if (trace_level > 2)
		printk("\0013%s: nne_net_handle %p\n", "ak_nne_destroy_ch",
		       nne_net_handle);

	head = (struct list_head *)(npu_state + 0xac);
	for (pos = head->next; pos != head; pos = pos->next) {
		node = (u8 *)pos - 4;
		if (*(u8 **)node != nne_net_handle)
			continue;
		ret = NNE_Destroy_CH(nne_net_handle);
		if (ret != 0) {
			if (trace_level > 0)
				printk("\0013ak_nne_destroy_ch failed\n");
			return ret;
		}
		list_del(pos);
		kfree(node);
		*(int *)(npu_state + 0xb4) -= 1;
		return 0;
	}

	if (trace_level > 0)
		printk("\0013nne_net_handle %p not found!\n", nne_net_handle);
	return 0x101;
}

int npu_cb_mutex_lock(struct mutex *mutex)
{
	mutex_lock(mutex);
	return 1;
}

int npu_cb_mutex_unlock(struct mutex *mutex)
{
	mutex_unlock(mutex);
	return 1;
}

int ak_npu_open(struct inode *inode, struct file *file)
{
	if (trace_level > 2)
		printk("\0013%s\n", "ak_npu_open");
	/* stock: ak_mi_file_set_private_data() */
	file->private_data = npu_state;
	*(u32 *)npu_state += 1;
	return nonseekable_open(inode, file);
}

u32 npu_cb_dm_status(int timeout, u32 *regs, u32 *vals, int count)
{
	int i;
	int j;
	u32 reg;
	u32 base;
	u32 size;
	unsigned long left;

	*(u32 *)(npu_state + 0xc8) = 1;
	reinit_completion((struct completion *)(npu_state + 0x7c));

	if (count != 0) {
		for (i = 0; i != count; i++) {
			for (j = 0; j != 8; j++) {
				reg = regs[i * 8 + j];
				base = *(u32 *)(npu_state + 0x10);
				size = *(u32 *)(npu_state + 0x14);
				if (reg >= base && reg < base + size) {
					*(u32 *)(*(u8 **)(npu_state + 0xc) + (reg - base)) =
						vals[i * 8 + j];
					if (trace_level > 2)
						printk("\0013reg:%08lx<-val:%08lx\n",
						       (unsigned long)reg,
						       (unsigned long)vals[i * 8 + j]);
				} else {
					base = *(u32 *)(npu_state + 0x44);
					size = *(u32 *)(npu_state + 0x48);
					if (reg >= base && reg < base + size) {
						*(u32 *)(*(u8 **)(npu_state + 0x40) +
							 (reg - base)) = vals[i * 8 + j];
						if (trace_level > 2)
							printk("\0013reg:%08lx<-val:%08lx\n",
							       (unsigned long)reg,
							       (unsigned long)vals[i * 8 + j]);
					}
				}
			}
		}
	}

	left = wait_for_completion_timeout((struct completion *)(npu_state + 0x7c),
					   timeout * 100);
	if (left == 0) {
		if (trace_level > 2)
			printk("\0013%s wait timeout!\n", "npu_cb_dm_status");
		*(u32 *)(npu_state + 0xc8) = 0;
		return 0;
	}
	*(u32 *)(npu_state + 0xc8) = 0;
	return (*(u32 *)(npu_state + 0x88) >> 1) & 1;
}

int npu_cb_bpp_status(int timeout)
{
	unsigned long left;

	*(u32 *)(npu_state + 0xc4) = 1;
	left = wait_for_completion_timeout((struct completion *)(npu_state + 0x6c),
					   timeout * 100);
	if (left == 0) {
		if (trace_level > 2)
			printk("\0013%s wait timeout!\n", "npu_cb_bpp_status");
		*(u32 *)(npu_state + 0xc4) = 0;
		return 1;
	}
	*(u32 *)(npu_state + 0xc4) = 0;
	if ((*(u32 *)(npu_state + 0x78) & 1) == 0)
		return 3;
	return 2;
}

void *npu_cb_malloc(size_t size)
{
	return kmalloc(size, GFP_KERNEL);
}

void npu_cb_hw_proc(void *reg_value, int reg_value_group)
{
	u32 regs[2];
	u32 vals[2];
	u32 idx;
	u32 size;

	if (trace_level > 2)
		printk("\0013%s: reg_value 0x%p reg_value_group %ld\n",
		       "npu_cb_hw_proc", reg_value, (long)reg_value_group);
	if (trace_level > 2)
		printk("\0013%s: reg_value_group=%d\n",
		       "ak_npu_process", reg_value_group);

	mutex_lock((struct mutex *)(npu_state + 0x54));

	size = reg_value_group * 0x28;
	if (reg_value_group == *(int *)(npu_state + 0x90) ||
	    *(int *)(npu_state + 0x90) == 0) {
		if (*(void **)(npu_state + 0x8c) == NULL) {
			*(void **)(npu_state + 0x8c) = kmalloc(size, GFP_KERNEL);
		}
	} else {
		kfree(*(void **)(npu_state + 0x8c));
		*(void **)(npu_state + 0x8c) = NULL;
		*(void **)(npu_state + 0x8c) = kmalloc(size, GFP_KERNEL);
	}

	memcpy(*(void **)(npu_state + 0x8c), reg_value, size);
	*(int *)(npu_state + 0x90) = reg_value_group;
	*(u32 *)(npu_state + 0x94) = 0;

	vals[0] = npu_start_values[0];
	vals[1] = npu_start_values[1];
	regs[0] = *(u32 *)(npu_state + 0xc) + 4;
	regs[1] = *(u32 *)(npu_state + 0xc) + 0x28;
	npu_write_reg_list(regs, vals, 2);

	idx = *(u32 *)(npu_state + 0x94);
	if (idx < *(u32 *)(npu_state + 0x90)) {
		*(u32 *)(npu_state + 0x94) = idx + 1;
		npu_write_reg_list(npu_reg_list_addr,
				  (u32 *)(*(u8 **)(npu_state + 0x8c) + idx * 0x28),
				  10);
		down((struct semaphore *)(npu_state + 0x60));
		mutex_unlock((struct mutex *)(npu_state + 0x54));
	} else {
		if (trace_level > 2)
			printk("\0013start npu process failed!\n");
		mutex_unlock((struct mutex *)(npu_state + 0x54));
	}
}

struct mutex *npu_cb_mutex_create(void)
{
	struct mutex *mutex;

	mutex = kmalloc(sizeof(*mutex), GFP_KERNEL);
	if (mutex) {
		__mutex_init(mutex, "lock",
			     (struct lock_class_key *)g_npu_dma_pool);
		return mutex;
	}
	if (trace_level > 0)
		printk("\0013%s kmalloc failed(%ld)!\n",
		       "npu_cb_mutex_create", 0L);
	return NULL;
}

int npu_cb_end_cpu_access(void *addr, long size, long dma_fd)
{
	struct list_head *head;
	struct list_head *pos;
	struct file *filp;
	struct dma_buf_sync sync;
	mm_segment_t old_fs;
	u8 *obj;
	u32 start;
	u32 end;
	int fd;
	int ret;

	sync.flags = 0;
	sync.u_addr = NULL;
	sync.len = 0;
	if (trace_level > 2)
		printk("\0013%s: addr 0x%p size %ld dma_fd %ld\n",
		       "npu_cb_end_cpu_access", addr, size, dma_fd);

	head = (struct list_head *)(npu_state + 0xa4);
	for (pos = head->next; pos != head; pos = pos->next) {
		obj = (u8 *)pos - 0x18;
		start = *(u32 *)obj;
		end = start + *(u32 *)(obj + 8);
		if ((u32)addr < start || (u32)addr >= end)
			continue;
		if ((u32)addr + (u32)size > end)
			continue;
		if (trace_level > 2)
			printk("\0013%s: found handle 0x%p\n",
			       "npu_cb_end_cpu_access",
			       *(void **)(obj + 0x14));
		fd = ion_share_dma_buf_fd(
			*(struct ion_client **)(npu_state + 0x24),
			*(struct ion_handle **)(obj + 0x14));
		if (fd < 0) {
			if (trace_level > 0)
				printk("\0013%s ion_share_dma_buf_fd failed(%d)\n",
				       "npu_cb_end_cpu_access", fd);
			return 0;
		}
		filp = fget(fd);
		if (filp) {
			sync.flags = DMA_BUF_SYNC_RW | DMA_BUF_SYNC_END |
				     DMA_BUF_SYNC_WITH_USER_VADDR;
			sync.u_addr = addr;
			sync.len = size;
			old_fs = get_fs();
			set_fs(KERNEL_DS);
			ret = filp->f_op->unlocked_ioctl(filp, DMA_BUF_IOCTL_SYNC,
							 (unsigned long)&sync);
			if (ret && trace_level > 0)
				printk("\0013%s ioctl failed(%d)!\n",
				       "npu_cb_end_cpu_access", ret);
			set_fs(old_fs);
			fput(filp);
		}
		sys_close(fd);
		return 0;
	}
	return 0;
}

int npu_cb_dma_free(void *buf)
{
	u8 *obj = buf;
	u32 vaddr;
	u32 size;

	if (!current->files) {
		list_del((struct list_head *)(obj + 0x18));
		kfree(buf);
		return 1;
	}

	if (*(int *)(npu_state + 0xb8) == 1) {
		vaddr = *(u32 *)obj;
		if (vaddr >= *(u32 *)g_npu_dma_pool &&
		    vaddr < *(u32 *)g_npu_dma_pool + *(u32 *)(g_npu_dma_pool + 0x8)) {
			size = *(u32 *)(obj + 0x8) & 0x0fffffff;
			*(u32 *)(obj + 0x8) = size;
			if (trace_level > 2)
				printk("\0013%s:pool pData 0x%p pa 0x%lx fd %ld size %ld\n",
				       "npu_cb_dma_free", *(void **)obj,
				       (unsigned long)*(u32 *)(obj + 0x4),
				       (long)*(u32 *)(obj + 0xc),
				       (long)size);
			if (npu_dma_pool_free(*(void **)obj) != 0) {
				if (trace_level < 1)
					return 0;
				printk("\0013%s npu dma pool free fail\n",
				       "npu_cb_dma_free");
				return 0;
			}
			kfree(buf);
			return 1;
		}
	}

	if (trace_level > 2)
		printk("\0013%s: pData 0x%p pa 0x%lx fd %ld size %ld\n",
		       "npu_cb_dma_free", *(void **)obj,
		       (unsigned long)*(u32 *)(obj + 0x4),
		       (long)*(u32 *)(obj + 0xc),
		       (long)*(u32 *)(obj + 0x8));
	sys_close(*(u32 *)(obj + 0xc));
	sys_close(*(u32 *)(obj + 0x10));
	list_del((struct list_head *)(obj + 0x18));
	kfree(buf);
	return 1;
}

void *npu_cb_dma_alloc(u32 size)
{
	u8 *buf;
	struct ion_client *client;
	struct ion_handle *handle;
	struct file *filp;
	void *vaddr;
	unsigned long paddr;
	size_t len;
	int fd;
	int anon_fd;
	int ret;

	buf = kzalloc(0x20, GFP_KERNEL);
	if (!buf) {
		if (trace_level > 0)
			printk("\0013%s: no memory!\n", "npu_cb_dma_alloc");
		return NULL;
	}

	if ((size >> 28) == 6 && *(int *)(npu_state + 0xb8) == 1) {
		*(u32 *)(buf + 8) = size & 0xfffffff;
		vaddr = (void *)npu_dma_pool_alloc(*(u32 *)(buf + 8));
		*(void **)buf = vaddr;
		if (!vaddr) {
			if (trace_level > 0)
				printk("\0013%s npu dma pool alloc failed\n",
				       "npu_cb_dma_alloc_from_pool");
			goto fail;
		}
		paddr = npu_dma_pool_vaddr2paddr(vaddr);
		*(u32 *)(buf + 4) = paddr;
		if (!paddr) {
			if (trace_level > 0)
				printk("\0013%s buf->pa is 0, invalid paddr\n",
				       "npu_cb_dma_alloc_from_pool");
			npu_dma_pool_free(*(void **)buf);
			goto fail;
		}
		fd = *(int *)(g_npu_dma_pool + 0x38);
		*(int *)(buf + 0xc) = fd;
		if (fd < 0) {
			if (trace_level > 0)
				printk("\0013%s ion_share_dma_buf_fd failed(%ld)\n",
				       "npu_cb_dma_alloc_from_pool", (long)fd);
			npu_dma_pool_free(*(void **)buf);
			goto fail;
		}
		*(void **)(buf + 0x14) = *(void **)(g_npu_dma_pool + 0x34);
		if (trace_level > 2)
			printk("\0013%s: pData 0x%p pa 0x%lx fd %ld size %ld handle 0x%p\n",
			       "npu_cb_dma_alloc_from_pool", *(void **)buf,
			       (unsigned long)paddr, (long)fd,
			       (long)*(u32 *)(buf + 8),
			       *(void **)(buf + 0x14));
		return buf;
	}

	*(u32 *)(buf + 8) = size;
	client = *(struct ion_client **)(npu_state + 0x24);
	handle = ion_alloc(client, size, 0x20, 0xff, 4);
	if (IS_ERR_OR_NULL(handle)) {
		if (trace_level > 0)
			printk("\0013%s ion_alloc failed, size:%ld(%ld)\n",
			       "npu_cb_dma_alloc_from_ion", (long)size,
			       (long)handle);
		goto fail;
	}

	vaddr = ion_map_kernel(client, handle);
	*(void **)buf = vaddr;
	if (IS_ERR_OR_NULL(vaddr)) {
		if (trace_level > 0)
			printk("\0013%s ion_map_kernel failed(%ld)\n",
			       "npu_cb_dma_alloc_from_ion", (long)vaddr);
		goto free_ion;
	}

	ret = ion_phys(client, handle, (unsigned long *)(buf + 4), &len);
	if (ret != 0) {
		if (trace_level > 0)
			printk("\0013%s ion_phys failed(%d)\n",
			       "npu_cb_dma_alloc_from_ion", ret);
		goto unmap_ion;
	}

	fd = ion_share_dma_buf_fd(client, handle);
	*(int *)(buf + 0xc) = fd;
	if (fd < 0) {
		if (trace_level > 0)
			printk("\0013%s ion_share_dma_buf_fd failed(%ld)\n",
			       "npu_cb_dma_alloc_from_ion", (long)fd);
		goto unmap_ion;
	}

	*(struct ion_handle **)(buf + 0x14) = handle;
	if (trace_level > 2)
		printk("\0013%s: pData 0x%p pa 0x%lx fd %ld size %ld handle 0x%p\n",
		       "npu_cb_dma_alloc_from_ion", *(void **)buf,
		       (unsigned long)*(u32 *)(buf + 4), (long)fd,
		       (long)*(u32 *)(buf + 8), handle);

	list_add_tail((struct list_head *)(buf + 0x18),
		      (struct list_head *)(npu_state + 0xa4));

	filp = anon_inode_getfile("npu_ion_handle", &npu_ion_handle_fops, handle, 0);
	if (!IS_ERR(filp)) {
		anon_fd = get_unused_fd_flags(0);
		if (anon_fd >= 0) {
			fd_install(anon_fd, filp);
			*(int *)(buf + 0x10) = anon_fd;
			return buf;
		}
		if (trace_level > 0)
			printk("\0013%s get_unused_fd_flags failed(%d)\n",
			       "npu_cb_dma_alloc_from_ion", anon_fd);
		filp_close(filp, NULL);
	} else if (trace_level > 0) {
		printk("\0013%s anon_inode_getfile failed(%ld)\n",
		       "npu_cb_dma_alloc_from_ion", (long)filp);
	}
	sys_close(*(u32 *)(buf + 0xc));

unmap_ion:
	ion_unmap_kernel(client, handle);
free_ion:
	ion_free(client, handle);
fail:
	kfree(buf);
	if (trace_level > 0)
		printk("\0013npu_cb_dma_alloc failed ! Buffer is NULL\n");
	return NULL;
}

int npu_ion_handle_release(struct inode *inode, struct file *file)
{
	struct ion_handle *handle;
	struct ion_client *client;

	/* stock: ak_mi_file_get_private_data() */
	handle = file->private_data;
	if (trace_level > 2)
		printk("\0013%s: handle %p\n", "npu_ion_handle_release", handle);
	if (handle && !IS_ERR(handle)) {
		client = *(struct ion_client **)(npu_state + 0x24);
		if (client && !IS_ERR(client))
			ion_free(client, handle);
	}
	return 0;
}

void npu_cb_printf(const char *fmt, ...)
{
	va_list args;

	va_start(args, fmt);
	vprintk_emit(0, 6, NULL, 0, fmt, args);
	va_end(args);
}

int nna_load_and_set_param_face_recognize(void *ctx)
{
	u8 *p = ctx;
	u8 *attr;
	u16 param;
	void *buf;
	int ret;

	if (*(int *)(npu_state + 0xb8) == 1)
		ret = NNA_Load_DynamicMemory(0x0a020001, *(void **)(p + 4),
					     *(int *)(p + 0xc),
					     (void **)(p + 0x24),
					     (void **)(p + 0x28));
	else
		ret = NNA_Load(0x0a020001, *(void **)(p + 4),
			       *(int *)(p + 0xc),
			       (void **)(p + 0x24),
			       (void **)(p + 0x28));
	if (ret != 0) {
		if (trace_level > 0)
			printk("\0013Load Face recognize model file failed!\n");
		return 0x105;
	}

	attr = *(u8 **)(*(u8 **)p + 4);
	param = *(u32 *)(attr + 8);
	ret = NNA_SetParam(*(void **)(p + 0x24), &param);
	if (ret != 0) {
		if (trace_level > 0)
			printk("\0013Face recognize NNA_SetParam error\n");
		if (*(int *)(npu_state + 0xb8) == 1)
			NNA_DeLoad_DynamicMemory(*(u8 **)(p + 0x24));
		else
			NNA_DeLoad(*(void **)(p + 0x24));
		return 0x105;
	}

	buf = kzalloc(0x3ea, GFP_KERNEL);
	if (!buf) {
		if (trace_level > 0)
			printk("\0013ALLOC MEM FAILED.\n");
		return 0x102;
	}
	*(void **)(p + 0x2c) = buf;
	return 0;
}

int nna_load_and_set_param_fas(void *ctx)
{
	u8 *p = ctx;
	u8 *attr;
	u16 param;
	void *buf;
	int ret;

	if (*(int *)(npu_state + 0xb8) == 1)
		ret = NNA_Load_DynamicMemory(0x0a010000, *(void **)(p + 4),
					     *(int *)(p + 0xc),
					     (void **)(p + 0x24),
					     (void **)(p + 0x28));
	else
		ret = NNA_Load(0x0a010000, *(void **)(p + 4),
			       *(int *)(p + 0xc),
			       (void **)(p + 0x24),
			       (void **)(p + 0x28));
	if (ret != 0) {
		if (trace_level > 0)
			printk("\0013Load fas model file failed!\n");
		return 0x105;
	}

	attr = *(u8 **)(*(u8 **)p + 4);
	param = *(u32 *)(attr + 8);
	ret = NNA_SetParam(*(void **)(p + 0x24), &param);
	if (ret != 0) {
		if (trace_level > 0)
			printk("\0013FAS NNA_SetParam error\n");
		if (*(int *)(npu_state + 0xb8) == 1)
			NNA_DeLoad_DynamicMemory(*(u8 **)(p + 0x24));
		else
			NNA_DeLoad(*(void **)(p + 0x24));
		return 0x105;
	}

	buf = kzalloc(4, GFP_KERNEL);
	if (!buf) {
		if (trace_level > 0)
			printk("\0013ALLOC MEM FAILED.\n");
		return 0x102;
	}
	*(void **)(p + 0x2c) = buf;
	return 0;
}

int nna_load_and_set_param_face_dt_180p(void *ctx)
{
	u8 *p = ctx;
	u8 *attr;
	u16 param[2];
	void *buf;
	int ret;

	if (*(int *)(npu_state + 0xb8) == 1)
		ret = NNA_Load_DynamicMemory(0x0a000005, *(void **)(p + 4),
					     *(int *)(p + 0xc),
					     (void **)(p + 0x24),
					     (void **)(p + 0x28));
	else
		ret = NNA_Load(0x0a000005, *(void **)(p + 4),
			       *(int *)(p + 0xc),
			       (void **)(p + 0x24),
			       (void **)(p + 0x28));
	if (ret != 0) {
		if (trace_level > 0)
			printk("\0013Load face detect model file failed!\n");
		return 0x105;
	}

	attr = *(u8 **)(*(u8 **)p + 4);
	param[0] = *(u32 *)(attr + 8);
	param[1] = *(u32 *)(attr + 0xc);
	ret = NNA_SetParam(*(void **)(p + 0x24), param);
	if (ret != 0) {
		if (trace_level > 0)
			printk("\0013NNA_SetParam FACE_DT_180P error\n");
		if (*(int *)(npu_state + 0xb8) == 1)
			NNA_DeLoad_DynamicMemory(*(u8 **)(p + 0x24));
		else
			NNA_DeLoad(*(void **)(p + 0x24));
		return 0x105;
	}

	buf = kzalloc(0xcc, GFP_KERNEL);
	if (!buf) {
		if (trace_level > 0)
			printk("\0013ALLOC MEM FAILED.\n");
		return 0x102;
	}
	*(void **)(p + 0x2c) = buf;
	return 0;
}

int nna_load_and_set_param_hd_180p(void *ctx)
{
	u8 *p = ctx;
	u8 *attr;
	u16 param[3];
	void *buf;
	int ret;

	if (*(int *)(npu_state + 0xb8) == 1)
		ret = NNA_Load_DynamicMemory(0x0a000000, *(void **)(p + 4),
					     *(int *)(p + 0xc),
					     (void **)(p + 0x24),
					     (void **)(p + 0x28));
	else
		ret = NNA_Load(0x0a000000, *(void **)(p + 4),
			       *(int *)(p + 0xc),
			       (void **)(p + 0x24),
			       (void **)(p + 0x28));
	if (ret != 0) {
		if (trace_level > 0)
			printk("\0013Load face detect model file failed!\n");
		return 0x105;
	}

	attr = *(u8 **)(*(u8 **)p + 4);
	param[0] = *(u32 *)(attr + 8);
	param[1] = *(u32 *)(attr + 0xc);
	param[2] = *(u32 *)(attr + 0x10);
	ret = NNA_SetParam(*(void **)(p + 0x24), param);
	if (ret != 0) {
		if (trace_level > 0)
			printk("\0013NNA_SetParam HD_180P error\n");
		if (*(int *)(npu_state + 0xb8) == 1)
			NNA_DeLoad_DynamicMemory(*(u8 **)(p + 0x24));
		else
			NNA_DeLoad(*(void **)(p + 0x24));
		return 0x105;
	}

	buf = kzalloc(0x194, GFP_KERNEL);
	if (!buf) {
		if (trace_level > 0)
			printk("\0013ALLOC MEM FAILED.\n");
		return 0x102;
	}
	*(void **)(p + 0x2c) = buf;
	return 0;
}

int nna_load_and_set_param_hd_360p(void *ctx)
{
	u8 *info;
	u16 vals[3];
	void *buf;
	int ret;

	if (*(int *)(npu_state + 0xb8) == 1)
		ret = NNA_Load_DynamicMemory(0x0a000002, *(void **)((u8 *)ctx + 4),
					     *(int *)((u8 *)ctx + 0xc),
					     (void **)((u8 *)ctx + 0x24),
					     (void **)((u8 *)ctx + 0x28));
	else
		ret = NNA_Load(0x0a000002, *(void **)((u8 *)ctx + 4),
			       *(int *)((u8 *)ctx + 0xc),
			       (void **)((u8 *)ctx + 0x24),
			       (void **)((u8 *)ctx + 0x28));
	if (ret != 0) {
		if (trace_level > 0)
			printk("\0013Load face detect model file failed!\n");
		return 0x105;
	}

	info = *(u8 **)(*(u8 **)ctx + 4);
	vals[0] = *(u32 *)(info + 8);
	vals[1] = *(u32 *)(info + 0xc);
	vals[2] = *(u32 *)(info + 0x10);
	ret = NNA_SetParam(*(void **)((u8 *)ctx + 0x24), vals);
	if (ret != 0) {
		if (trace_level > 0)
			printk("\0013NNA_SetParam HD_360P error\n");
		if (*(int *)(npu_state + 0xb8) == 1)
			NNA_DeLoad_DynamicMemory(*(u8 **)((u8 *)ctx + 0x24));
		else
			NNA_DeLoad(*(void **)((u8 *)ctx + 0x24));
		return 0x105;
	}

	buf = kzalloc(0x194, GFP_KERNEL);
	if (!buf) {
		if (trace_level > 0)
			printk("\0013ALLOC MEM FAILED.\n");
		return 0x102;
	}
	*(void **)((u8 *)ctx + 0x2c) = buf;
	return 0;
}

int nna_load_and_set_param_0A000008(void *ctx)
{
	u8 *info;
	float vals[2];
	void *buf;
	int ret;

	if (*(int *)(npu_state + 0xb8) == 1)
		ret = NNA_Load_DynamicMemory(0x0a000008, *(void **)((u8 *)ctx + 4),
					     *(int *)((u8 *)ctx + 0xc),
					     (void **)((u8 *)ctx + 0x24),
					     (void **)((u8 *)ctx + 0x28));
	else
		ret = NNA_Load(0x0a000008, *(void **)((u8 *)ctx + 4),
			       *(int *)((u8 *)ctx + 0xc),
			       (void **)((u8 *)ctx + 0x24),
			       (void **)((u8 *)ctx + 0x28));
	if (ret != 0) {
		if (trace_level > 0)
			printk("\0013Load MODEL_0X0A000008 model file failed!\n");
		return 0x105;
	}

	info = *(u8 **)(*(u8 **)ctx + 4);
	vals[0] = (float)*(int *)(info + 8) / 1000.0f;
	vals[1] = (float)*(int *)(info + 0xc) / 10.0f;
	ret = NNA_SetParam(*(void **)((u8 *)ctx + 0x24), vals);
	if (ret != 0) {
		if (trace_level > 0)
			printk("\0013NNA_SetParam MODEL_0X0A000008 error\n");
		if (*(int *)(npu_state + 0xb8) == 1)
			NNA_DeLoad_DynamicMemory(*(u8 **)((u8 *)ctx + 0x24));
		else
			NNA_DeLoad(*(void **)((u8 *)ctx + 0x24));
		return 0x105;
	}

	buf = kzalloc(0x1e4, GFP_KERNEL);
	if (!buf) {
		if (trace_level > 0)
			printk("\0013ALLOC MEM MODEL_0X0A000008 FAILED.\n");
		return 0x102;
	}
	*(void **)((u8 *)ctx + 0x2c) = buf;
	return 0;
}

int nna_load_and_set_param_0A000009(void *ctx)
{
	u8 *info;
	float vals[2];
	void *buf;
	int ret;

	if (*(int *)(npu_state + 0xb8) == 1)
		ret = NNA_Load_DynamicMemory(0x0a000009, *(void **)((u8 *)ctx + 4),
					     *(int *)((u8 *)ctx + 0xc),
					     (void **)((u8 *)ctx + 0x24),
					     (void **)((u8 *)ctx + 0x28));
	else
		ret = NNA_Load(0x0a000009, *(void **)((u8 *)ctx + 4),
			       *(int *)((u8 *)ctx + 0xc),
			       (void **)((u8 *)ctx + 0x24),
			       (void **)((u8 *)ctx + 0x28));
	if (ret != 0) {
		if (trace_level > 0)
			printk("\0013Load MODEL_0X0A000009 model file failed!\n");
		return 0x105;
	}

	info = *(u8 **)(*(u8 **)ctx + 4);
	vals[0] = (float)*(int *)(info + 8) / 1000.0f;
	vals[1] = (float)*(int *)(info + 0xc) / 10.0f;
	ret = NNA_SetParam(*(void **)((u8 *)ctx + 0x24), vals);
	if (ret != 0) {
		if (trace_level > 0)
			printk("\0013NNA_SetParam MODEL_0X0A000009 error\n");
		if (*(int *)(npu_state + 0xb8) == 1)
			NNA_DeLoad_DynamicMemory(*(u8 **)((u8 *)ctx + 0x24));
		else
			NNA_DeLoad(*(void **)((u8 *)ctx + 0x24));
		return 0x105;
	}

	buf = kzalloc(0x1e4, GFP_KERNEL);
	if (!buf) {
		if (trace_level > 0)
			printk("\0013ALLOC MEM MODEL_0X0A000009 FAILED.\n");
		return 0x102;
	}
	*(void **)((u8 *)ctx + 0x2c) = buf;
	return 0;
}

int nna_load_and_set_param_0A00000A(void *ctx)
{
	u8 *info;
	float vals[2];
	void *buf;
	int ret;

	if (*(int *)(npu_state + 0xb8) == 1)
		ret = NNA_Load_DynamicMemory(0x0a00000a, *(void **)((u8 *)ctx + 4),
					     *(int *)((u8 *)ctx + 0xc),
					     (void **)((u8 *)ctx + 0x24),
					     (void **)((u8 *)ctx + 0x28));
	else
		ret = NNA_Load(0x0a00000a, *(void **)((u8 *)ctx + 4),
			       *(int *)((u8 *)ctx + 0xc),
			       (void **)((u8 *)ctx + 0x24),
			       (void **)((u8 *)ctx + 0x28));
	if (ret != 0) {
		if (trace_level > 0)
			printk("\0013Load MODEL_0X0A00000A model file failed!\n");
		return 0x105;
	}

	info = *(u8 **)(*(u8 **)ctx + 4);
	vals[0] = (float)*(int *)(info + 8) / 1000.0f;
	vals[1] = (float)*(int *)(info + 0xc) / 10.0f;
	ret = NNA_SetParam(*(void **)((u8 *)ctx + 0x24), vals);
	if (ret != 0) {
		if (trace_level > 0)
			printk("\0013NNA_SetParam MODEL_0X0A00000A error\n");
		if (*(int *)(npu_state + 0xb8) == 1)
			NNA_DeLoad_DynamicMemory(*(u8 **)((u8 *)ctx + 0x24));
		else
			NNA_DeLoad(*(void **)((u8 *)ctx + 0x24));
		return 0x105;
	}

	buf = kzalloc(0x1e4, GFP_KERNEL);
	if (!buf) {
		if (trace_level > 0)
			printk("\0013ALLOC MEM MODEL_0X0A00000A FAILED.\n");
		return 0x102;
	}
	*(void **)((u8 *)ctx + 0x2c) = buf;
	return 0;
}

int nna_load_and_set_param_0A00000B(void *ctx)
{
	u8 *info;
	float vals[2];
	void *buf;
	int ret;

	if (*(int *)(npu_state + 0xb8) == 1)
		ret = NNA_Load_DynamicMemory(0x0a00000b, *(void **)((u8 *)ctx + 4),
					     *(int *)((u8 *)ctx + 0xc),
					     (void **)((u8 *)ctx + 0x24),
					     (void **)((u8 *)ctx + 0x28));
	else
		ret = NNA_Load(0x0a00000b, *(void **)((u8 *)ctx + 4),
			       *(int *)((u8 *)ctx + 0xc),
			       (void **)((u8 *)ctx + 0x24),
			       (void **)((u8 *)ctx + 0x28));
	if (ret != 0) {
		if (trace_level > 0)
			printk("\0013Load MODEL_0X0A00000B model file failed!\n");
		return 0x105;
	}

	info = *(u8 **)(*(u8 **)ctx + 4);
	vals[0] = (float)*(int *)(info + 8) / 1000.0f;
	vals[1] = (float)*(int *)(info + 0xc) / 10.0f;
	ret = NNA_SetParam(*(void **)((u8 *)ctx + 0x24), vals);
	if (ret != 0) {
		if (trace_level > 0)
			printk("\0013NNA_SetParam MODEL_0X0A00000B error\n");
		if (*(int *)(npu_state + 0xb8) == 1)
			NNA_DeLoad_DynamicMemory(*(u8 **)((u8 *)ctx + 0x24));
		else
			NNA_DeLoad(*(void **)((u8 *)ctx + 0x24));
		return 0x105;
	}

	buf = kzalloc(0x1e4, GFP_KERNEL);
	if (!buf) {
		if (trace_level > 0)
			printk("\0013ALLOC MEM MODEL_0X0A00000B FAILED.\n");
		return 0x102;
	}
	*(void **)((u8 *)ctx + 0x2c) = buf;
	return 0;
}

int nna_load_and_set_param_0A00000C(void *ctx)
{
	u8 *attr;
	float vals[2];
	void *buf;
	int ret;

	if (*(int *)(npu_state + 0xb8) == 1)
		ret = NNA_Load_DynamicMemory(0x0a00000c,
					     *(void **)((u8 *)ctx + 4),
					     *(int *)((u8 *)ctx + 0xc),
					     (void **)((u8 *)ctx + 0x24),
					     (void **)((u8 *)ctx + 0x28));
	else
		ret = NNA_Load(0x0a00000c, *(void **)((u8 *)ctx + 4),
			       *(int *)((u8 *)ctx + 0xc),
			       (void **)((u8 *)ctx + 0x24),
			       (void **)((u8 *)ctx + 0x28));
	if (ret != 0) {
		if (trace_level > 0)
			printk("\0013Load MODEL_0X0A00000C model file failed!\n");
		return 0x105;
	}

	attr = *(u8 **)(*(u8 **)ctx + 4);
	vals[0] = (float)*(int *)(attr + 8) / 1000.0f;
	vals[1] = (float)*(int *)(attr + 0xc) / 10.0f;
	ret = NNA_SetParam(*(void **)((u8 *)ctx + 0x24), vals);
	if (ret != 0) {
		if (trace_level > 0)
			printk("\0013NNA_SetParam MODEL_0X0A00000C error\n");
		if (*(int *)(npu_state + 0xb8) == 1)
			NNA_DeLoad_DynamicMemory(*(u8 **)((u8 *)ctx + 0x24));
		else
			NNA_DeLoad(*(void **)((u8 *)ctx + 0x24));
		return 0x105;
	}

	buf = kzalloc(0x1e4, GFP_KERNEL);
	if (!buf) {
		if (trace_level > 0)
			printk("\0013ALLOC MEM MODEL_0X0A00000C FAILED.\n");
		return 0x102;
	}
	*(void **)((u8 *)ctx + 0x2c) = buf;
	return 0;
}

int nna_load_and_set_param_0A00000D(void *ctx)
{
	u8 *attr;
	float vals[2];
	void *buf;
	int ret;

	if (*(int *)(npu_state + 0xb8) == 1)
		ret = NNA_Load_DynamicMemory(0x0a00000d,
					     *(void **)((u8 *)ctx + 4),
					     *(int *)((u8 *)ctx + 0xc),
					     (void **)((u8 *)ctx + 0x24),
					     (void **)((u8 *)ctx + 0x28));
	else
		ret = NNA_Load(0x0a00000d, *(void **)((u8 *)ctx + 4),
			       *(int *)((u8 *)ctx + 0xc),
			       (void **)((u8 *)ctx + 0x24),
			       (void **)((u8 *)ctx + 0x28));
	if (ret != 0) {
		if (trace_level > 0)
			printk("\0013Load MODEL_0X0A00000D model file failed!\n");
		return 0x105;
	}

	attr = *(u8 **)(*(u8 **)ctx + 4);
	vals[0] = (float)*(int *)(attr + 8) / 1000.0f;
	vals[1] = (float)*(int *)(attr + 0xc) / 10.0f;
	ret = NNA_SetParam(*(void **)((u8 *)ctx + 0x24), vals);
	if (ret != 0) {
		if (trace_level > 0)
			printk("\0013NNA_SetParam MODEL_0X0A00000D error\n");
		if (*(int *)(npu_state + 0xb8) == 1)
			NNA_DeLoad_DynamicMemory(*(u8 **)((u8 *)ctx + 0x24));
		else
			NNA_DeLoad(*(void **)((u8 *)ctx + 0x24));
		return 0x105;
	}

	buf = kzalloc(0x1e4, GFP_KERNEL);
	if (!buf) {
		if (trace_level > 0)
			printk("\0013ALLOC MEM MODEL_0X0A00000D FAILED.\n");
		return 0x102;
	}
	*(void **)((u8 *)ctx + 0x2c) = buf;
	return 0;
}

int nna_load_and_set_param_0A00000E(void *ctx)
{
	u8 *attr;
	float vals[2];
	void *buf;
	int ret;

	if (*(int *)(npu_state + 0xb8) == 1)
		ret = NNA_Load_DynamicMemory(0x0a00000e,
					     *(void **)((u8 *)ctx + 4),
					     *(int *)((u8 *)ctx + 0xc),
					     (void **)((u8 *)ctx + 0x24),
					     (void **)((u8 *)ctx + 0x28));
	else
		ret = NNA_Load(0x0a00000e, *(void **)((u8 *)ctx + 4),
			       *(int *)((u8 *)ctx + 0xc),
			       (void **)((u8 *)ctx + 0x24),
			       (void **)((u8 *)ctx + 0x28));
	if (ret != 0) {
		if (trace_level > 0)
			printk("\0013Load MODEL_0X0A00000E model file failed!\n");
		return 0x105;
	}

	attr = *(u8 **)(*(u8 **)ctx + 4);
	vals[0] = (float)*(int *)(attr + 8) / 1000.0f;
	vals[1] = (float)*(int *)(attr + 0xc) / 10.0f;
	ret = NNA_SetParam(*(void **)((u8 *)ctx + 0x24), vals);
	if (ret != 0) {
		if (trace_level > 0)
			printk("\0013NNA_SetParam MODEL_0X0A00000E error\n");
		if (*(int *)(npu_state + 0xb8) == 1)
			NNA_DeLoad_DynamicMemory(*(u8 **)((u8 *)ctx + 0x24));
		else
			NNA_DeLoad(*(void **)((u8 *)ctx + 0x24));
		return 0x105;
	}

	buf = kzalloc(0x4b4, GFP_KERNEL);
	if (!buf) {
		if (trace_level > 0)
			printk("\0013ALLOC MEM MODEL_0X0A00000E FAILED.\n");
		return 0x102;
	}
	*(void **)((u8 *)ctx + 0x2c) = buf;
	return 0;
}

int nna_load_and_set_param_0A00000F(void *ctx)
{
	u8 *attr;
	float vals[2];
	void *buf;
	int ret;

	if (*(int *)(npu_state + 0xb8) == 1)
		ret = NNA_Load_DynamicMemory(0x0a00000f,
					     *(void **)((u8 *)ctx + 4),
					     *(int *)((u8 *)ctx + 0xc),
					     (void **)((u8 *)ctx + 0x24),
					     (void **)((u8 *)ctx + 0x28));
	else
		ret = NNA_Load(0x0a00000f, *(void **)((u8 *)ctx + 4),
			       *(int *)((u8 *)ctx + 0xc),
			       (void **)((u8 *)ctx + 0x24),
			       (void **)((u8 *)ctx + 0x28));
	if (ret != 0) {
		if (trace_level > 0)
			printk("\0013Load MODEL_0X0A00000F model file failed!\n");
		return 0x105;
	}

	attr = *(u8 **)(*(u8 **)ctx + 4);
	vals[0] = (float)*(int *)(attr + 8) / 1000.0f;
	vals[1] = (float)*(int *)(attr + 0xc) / 10.0f;
	ret = NNA_SetParam(*(void **)((u8 *)ctx + 0x24), vals);
	if (ret != 0) {
		if (trace_level > 0)
			printk("\0013NNA_SetParam MODEL_0X0A00000F error\n");
		if (*(int *)(npu_state + 0xb8) == 1)
			NNA_DeLoad_DynamicMemory(*(u8 **)((u8 *)ctx + 0x24));
		else
			NNA_DeLoad(*(void **)((u8 *)ctx + 0x24));
		return 0x105;
	}

	buf = kzalloc(0x4b4, GFP_KERNEL);
	if (!buf) {
		if (trace_level > 0)
			printk("\0013ALLOC MEM MODEL_0X0A00000F FAILED.\n");
		return 0x102;
	}
	*(void **)((u8 *)ctx + 0x2c) = buf;
	return 0;
}

int nna_load_and_set_param_0A000010(void *ctx)
{
	u8 *attr;
	u16 vals[3];
	void *buf;
	int ret;

	if (*(int *)(npu_state + 0xb8) == 1)
		ret = NNA_Load_DynamicMemory(0x0a000010,
					     *(void **)((u8 *)ctx + 4),
					     *(int *)((u8 *)ctx + 0xc),
					     (void **)((u8 *)ctx + 0x24),
					     (void **)((u8 *)ctx + 0x28));
	else
		ret = NNA_Load(0x0a000010, *(void **)((u8 *)ctx + 4),
			       *(int *)((u8 *)ctx + 0xc),
			       (void **)((u8 *)ctx + 0x24),
			       (void **)((u8 *)ctx + 0x28));
	if (ret != 0) {
		if (trace_level > 0)
			printk("\0013Load MODEL_0X0A000010 model file failed!\n");
		return 0x105;
	}

	attr = *(u8 **)(*(u8 **)ctx + 4);
	vals[0] = (u16)*(int *)(attr + 8);
	vals[1] = (u16)*(int *)(attr + 0xc);
	vals[2] = (u16)*(int *)(attr + 0x10);
	ret = NNA_SetParam(*(void **)((u8 *)ctx + 0x24), vals);
	if (ret != 0) {
		if (trace_level > 0)
			printk("\0013NNA_SetParam MODEL_0X0A000010 error\n");
		if (*(int *)(npu_state + 0xb8) == 1)
			NNA_DeLoad_DynamicMemory(*(u8 **)((u8 *)ctx + 0x24));
		else
			NNA_DeLoad(*(void **)((u8 *)ctx + 0x24));
		return 0x105;
	}

	buf = kzalloc(0x194, GFP_KERNEL);
	if (!buf) {
		if (trace_level > 0)
			printk("\0013ALLOC MEM MODEL_0X0A000010 FAILED.\n");
		return 0x102;
	}
	*(void **)((u8 *)ctx + 0x2c) = buf;
	return 0;
}

int nna_load_and_set_param_0A000011(void *ctx)
{
	u8 *model_attr;
	u16 param[3];
	void *buf;
	int ret;

	if (*(int *)(npu_state + 0xb8) == 1)
		ret = NNA_Load_DynamicMemory(0x0a000011,
					     *(void **)((u8 *)ctx + 4),
					     *(int *)((u8 *)ctx + 0xc),
					     (void **)((u8 *)ctx + 0x24),
					     (void **)((u8 *)ctx + 0x28));
	else
		ret = NNA_Load(0x0a000011, *(void **)((u8 *)ctx + 4),
			       *(int *)((u8 *)ctx + 0xc),
			       (void **)((u8 *)ctx + 0x24),
			       (void **)((u8 *)ctx + 0x28));
	if (ret != 0) {
		if (trace_level > 0)
			printk("\0013Load MODEL_0X0A000011 model file failed!\n");
		return 0x105;
	}

	model_attr = *(u8 **)(*(u8 **)ctx + 4);
	param[0] = *(u32 *)(model_attr + 8);
	param[1] = *(u32 *)(model_attr + 0xc);
	param[2] = *(u32 *)(model_attr + 0x10);
	ret = NNA_SetParam(*(void **)((u8 *)ctx + 0x24), param);
	if (ret != 0) {
		if (trace_level > 0)
			printk("\0013NNA_SetParam MODEL_0X0A000011 error\n");
		if (*(int *)(npu_state + 0xb8) == 1)
			NNA_DeLoad_DynamicMemory(*(u8 **)((u8 *)ctx + 0x24));
		else
			NNA_DeLoad(*(void **)((u8 *)ctx + 0x24));
		return 0x105;
	}

	buf = kzalloc(0x7d4, GFP_KERNEL);
	if (!buf) {
		if (trace_level > 0)
			printk("\0013ALLOC MEM MODEL_0X0A000011 FAILED.\n");
		return 0x102;
	}
	*(void **)((u8 *)ctx + 0x2c) = buf;
	return 0;
}

int nna_load_and_set_param_0A000012(void *ctx)
{
	u8 *model_attr;
	float param[2];
	void *buf;
	int ret;

	if (*(int *)(npu_state + 0xb8) == 1)
		ret = NNA_Load_DynamicMemory(0x0a000012,
					     *(void **)((u8 *)ctx + 4),
					     *(int *)((u8 *)ctx + 0xc),
					     (void **)((u8 *)ctx + 0x24),
					     (void **)((u8 *)ctx + 0x28));
	else
		ret = NNA_Load(0x0a000012, *(void **)((u8 *)ctx + 4),
			       *(int *)((u8 *)ctx + 0xc),
			       (void **)((u8 *)ctx + 0x24),
			       (void **)((u8 *)ctx + 0x28));
	if (ret != 0) {
		if (trace_level > 0)
			printk("\0013Load MODEL_0X0A000012 model file failed!\n");
		return 0x105;
	}

	model_attr = *(u8 **)(*(u8 **)ctx + 4);
	param[0] = (float)*(int *)(model_attr + 8) / 1000.0f;
	param[1] = (float)*(int *)(model_attr + 0xc) / 10.0f;
	ret = NNA_SetParam(*(void **)((u8 *)ctx + 0x24), param);
	if (ret != 0) {
		if (trace_level > 0)
			printk("\0013NNA_SetParam MODEL_0X0A000012 error\n");
		if (*(int *)(npu_state + 0xb8) == 1)
			NNA_DeLoad_DynamicMemory(*(u8 **)((u8 *)ctx + 0x24));
		else
			NNA_DeLoad(*(void **)((u8 *)ctx + 0x24));
		return 0x105;
	}

	buf = kzalloc(0x4b4, GFP_KERNEL);
	if (!buf) {
		if (trace_level > 0)
			printk("\0013ALLOC MEM MODEL_0X0A000012 FAILED.\n");
		return 0x102;
	}
	*(void **)((u8 *)ctx + 0x2c) = buf;
	return 0;
}

int nna_load_and_set_param_0A000013(void *ctx)
{
	u8 *model_attr;
	u16 param[3];
	void *buf;
	int ret;

	if (*(int *)(npu_state + 0xb8) == 1)
		ret = NNA_Load_DynamicMemory(0x0a000013,
					     *(void **)((u8 *)ctx + 4),
					     *(int *)((u8 *)ctx + 0xc),
					     (void **)((u8 *)ctx + 0x24),
					     (void **)((u8 *)ctx + 0x28));
	else
		ret = NNA_Load(0x0a000013, *(void **)((u8 *)ctx + 4),
			       *(int *)((u8 *)ctx + 0xc),
			       (void **)((u8 *)ctx + 0x24),
			       (void **)((u8 *)ctx + 0x28));
	if (ret != 0) {
		if (trace_level > 0)
			printk("\0013Load MODEL_0X0A000013 model file failed!\n");
		return 0x105;
	}

	model_attr = *(u8 **)(*(u8 **)ctx + 4);
	param[0] = *(u32 *)(model_attr + 8);
	param[1] = *(u32 *)(model_attr + 0xc);
	param[2] = *(u32 *)(model_attr + 0x10);
	ret = NNA_SetParam(*(void **)((u8 *)ctx + 0x24), param);
	if (ret != 0) {
		if (trace_level > 0)
			printk("\0013NNA_SetParam MODEL_0X0A000013 error\n");
		if (*(int *)(npu_state + 0xb8) == 1)
			NNA_DeLoad_DynamicMemory(*(u8 **)((u8 *)ctx + 0x24));
		else
			NNA_DeLoad(*(void **)((u8 *)ctx + 0x24));
		return 0x105;
	}

	buf = kzalloc(0xfa4, GFP_KERNEL);
	if (!buf) {
		if (trace_level > 0)
			printk("\0013ALLOC MEM MODEL_0X0A000013 FAILED.\n");
		return 0x102;
	}
	*(void **)((u8 *)ctx + 0x2c) = buf;
	return 0;
}

int nna_load_and_set_param_0A000014(void *ctx)
{
	u8 *model_attr;
	float param[2];
	void *buf;
	int ret;

	if (*(int *)(npu_state + 0xb8) == 1)
		ret = NNA_Load_DynamicMemory(0x0a000014,
					     *(void **)((u8 *)ctx + 4),
					     *(int *)((u8 *)ctx + 0xc),
					     (void **)((u8 *)ctx + 0x24),
					     (void **)((u8 *)ctx + 0x28));
	else
		ret = NNA_Load(0x0a000014, *(void **)((u8 *)ctx + 4),
			       *(int *)((u8 *)ctx + 0xc),
			       (void **)((u8 *)ctx + 0x24),
			       (void **)((u8 *)ctx + 0x28));
	if (ret != 0) {
		if (trace_level > 0)
			printk("\0013Load MODEL_0X0A000014 model file failed!\n");
		return 0x105;
	}

	model_attr = *(u8 **)(*(u8 **)ctx + 4);
	param[0] = (float)*(int *)(model_attr + 8) / 1000.0f;
	param[1] = (float)*(int *)(model_attr + 0xc) / 10.0f;
	ret = NNA_SetParam(*(void **)((u8 *)ctx + 0x24), param);
	if (ret != 0) {
		if (trace_level > 0)
			printk("\0013NNA_SetParam MODEL_0X0A000014 error\n");
		if (*(int *)(npu_state + 0xb8) == 1)
			NNA_DeLoad_DynamicMemory(*(u8 **)((u8 *)ctx + 0x24));
		else
			NNA_DeLoad(*(void **)((u8 *)ctx + 0x24));
		return 0x105;
	}

	buf = kzalloc(0x4b4, GFP_KERNEL);
	if (!buf) {
		if (trace_level > 0)
			printk("\0013ALLOC MEM MODEL_0X0A000014 FAILED.\n");
		return 0x102;
	}
	*(void **)((u8 *)ctx + 0x2c) = buf;
	return 0;
}

int nna_load_and_set_param_0A000007(void *ctx)
{
	u8 *model_attr;
	float param[2];
	void *buf;
	int ret;

	if (*(int *)(npu_state + 0xb8) == 1)
		ret = NNA_Load_DynamicMemory(0x0a000007,
					     *(void **)((u8 *)ctx + 4),
					     *(int *)((u8 *)ctx + 0xc),
					     (void **)((u8 *)ctx + 0x24),
					     (void **)((u8 *)ctx + 0x28));
	else
		ret = NNA_Load(0x0a000007, *(void **)((u8 *)ctx + 4),
			       *(int *)((u8 *)ctx + 0xc),
			       (void **)((u8 *)ctx + 0x24),
			       (void **)((u8 *)ctx + 0x28));
	if (ret != 0) {
		if (trace_level > 0)
			printk("\0013Load MODEL_0X0A000007 model file failed!\n");
		return 0x105;
	}

	model_attr = *(u8 **)(*(u8 **)ctx + 4);
	param[0] = (float)*(int *)(model_attr + 8) / 1000.0f;
	param[1] = (float)*(int *)(model_attr + 0xc) / 10.0f;
	ret = NNA_SetParam(*(void **)((u8 *)ctx + 0x24), param);
	if (ret != 0) {
		if (trace_level > 0)
			printk("\0013NNA_SetParam MODEL_0X0A000007 error\n");
		if (*(int *)(npu_state + 0xb8) == 1)
			NNA_DeLoad_DynamicMemory(*(u8 **)((u8 *)ctx + 0x24));
		else
			NNA_DeLoad(*(void **)((u8 *)ctx + 0x24));
		return 0x105;
	}

	buf = kzalloc(0x1e4, GFP_KERNEL);
	if (!buf) {
		if (trace_level > 0)
			printk("\0013ALLOC MEM MODEL_0X0A000007 FAILED.\n");
		return 0x102;
	}
	*(void **)((u8 *)ctx + 0x2c) = buf;
	return 0;
}

int nna_set_param_hd_360p(void *ctx, int *param)
{
	u16 vals[3];
	int ret;

	vals[0] = (u16)param[0];
	vals[1] = (u16)param[1];
	vals[2] = (u16)param[2];
	ret = NNA_SetParam(*(void **)((u8 *)ctx + 0x24), vals);
	if (ret != 0) {
		if (trace_level > 0)
			printk("\0013NNA_SetParam HD_360P error\n");
		return 0x106;
	}
	return 0;
}

int nna_set_param_face_dt_180p(void *ctx, int *param)
{
	u16 vals[2];
	int ret;

	vals[0] = (u16)param[0];
	vals[1] = (u16)param[1];
	ret = NNA_SetParam(*(void **)((u8 *)ctx + 0x24), vals);
	if (ret != 0) {
		if (trace_level > 0)
			printk("\0013NNA_SetParam FACE_DT_180P error\n");
		return 0x106;
	}
	return 0;
}

int nna_set_param_fas(void *ctx, int *param)
{
	u16 val;
	int ret;

	val = (u16)*param;
	ret = NNA_SetParam(*(void **)((u8 *)ctx + 0x24), &val);
	if (ret != 0) {
		if (trace_level > 0)
			printk("\0013FAS NNA_SetParam error\n");
		return 0x106;
	}
	return 0;
}

int nna_set_param_face_recognize(void *ctx, int *param)
{
	u16 val;
	int ret;

	val = (u16)*param;
	ret = NNA_SetParam(*(void **)((u8 *)ctx + 0x24), &val);
	if (ret != 0) {
		if (trace_level > 0)
			printk("\0013Face recognize NNA_SetParam error\n");
		return 0x106;
	}
	return 0;
}

int nna_set_param_0A000007(void *ctx, int *param)
{
	float vals[2];
	int ret;

	vals[0] = (float)param[0] / 1000.0f;
	vals[1] = (float)param[1] / 10.0f;
	ret = NNA_SetParam(*(void **)((u8 *)ctx + 0x24), vals);
	if (ret != 0) {
		if (trace_level > 0)
			printk("\0013NNA_SetParam td07_param error\n");
		return 0x106;
	}
	return 0;
}

int nna_set_param_0A000008(void *ctx, int *param)
{
	float vals[2];
	int ret;

	vals[0] = (float)param[0] / 1000.0f;
	vals[1] = (float)param[1] / 10.0f;
	ret = NNA_SetParam(*(void **)((u8 *)ctx + 0x24), vals);
	if (ret != 0) {
		if (trace_level > 0)
			printk("\0013NNA_SetParam td08_param error\n");
		return 0x106;
	}
	return 0;
}

int nna_set_param_0A000009(void *ctx, int *param)
{
	float vals[2];
	int ret;

	vals[0] = (float)param[0] / 1000.0f;
	vals[1] = (float)param[1] / 10.0f;
	ret = NNA_SetParam(*(void **)((u8 *)ctx + 0x24), vals);
	if (ret != 0) {
		if (trace_level > 0)
			printk("\0013NNA_SetParam td09_param error\n");
		return 0x106;
	}
	return 0;
}

int nna_set_param_0A00000A(void *ctx, int *param)
{
	float vals[2];
	int ret;

	vals[0] = (float)param[0] / 1000.0f;
	vals[1] = (float)param[1] / 10.0f;
	ret = NNA_SetParam(*(void **)((u8 *)ctx + 0x24), vals);
	if (ret != 0) {
		if (trace_level > 0)
			printk("\0013NNA_SetParam td0A_param error\n");
		return 0x106;
	}
	return 0;
}

int nna_set_param_0A00000B(void *ctx, int *param)
{
	float vals[2];
	int ret;

	vals[0] = (float)param[0] / 1000.0f;
	vals[1] = (float)param[1] / 10.0f;
	ret = NNA_SetParam(*(void **)((u8 *)ctx + 0x24), vals);
	if (ret != 0) {
		if (trace_level > 0)
			printk("\0013NNA_SetParam td0B_param error\n");
		return 0x106;
	}
	return 0;
}

int nna_set_param_0A00000C(void *ctx, int *param)
{
	float vals[2];
	int ret;

	vals[0] = (float)param[0] / 1000.0f;
	vals[1] = (float)param[1] / 10.0f;
	ret = NNA_SetParam(*(void **)((u8 *)ctx + 0x24), vals);
	if (ret != 0) {
		if (trace_level > 0)
			printk("\0013NNA_SetParam td0C_param error\n");
		return 0x106;
	}
	return 0;
}

int nna_set_param_0A00000D(void *ctx, int *param)
{
	float vals[2];
	int ret;

	vals[0] = (float)param[0] / 1000.0f;
	vals[1] = (float)param[1] / 10.0f;
	ret = NNA_SetParam(*(void **)((u8 *)ctx + 0x24), vals);
	if (ret != 0) {
		if (trace_level > 0)
			printk("\0013NNA_SetParam td0D_param error\n");
		return 0x106;
	}
	return 0;
}

int nna_set_param_0A00000E(void *ctx, int *param)
{
	float vals[2];
	int ret;

	vals[0] = (float)param[0] / 1000.0f;
	vals[1] = (float)param[1] / 10.0f;
	ret = NNA_SetParam(*(void **)((u8 *)ctx + 0x24), vals);
	if (ret != 0) {
		if (trace_level > 0)
			printk("\0013NNA_SetParam td0E_param error\n");
		return 0x106;
	}
	return 0;
}

int nna_set_param_0A00000F(void *ctx, int *param)
{
	float vals[2];
	int ret;

	vals[0] = (float)param[0] / 1000.0f;
	vals[1] = (float)param[1] / 10.0f;
	ret = NNA_SetParam(*(void **)((u8 *)ctx + 0x24), vals);
	if (ret != 0) {
		if (trace_level > 0)
			printk("\0013NNA_SetParam td0F_param error\n");
		return 0x106;
	}
	return 0;
}

int nna_set_param_0A000010(void *ctx, int *param)
{
	u16 vals[3];
	int ret;

	vals[0] = (u16)param[0];
	vals[1] = (u16)param[1];
	vals[2] = (u16)param[2];
	ret = NNA_SetParam(*(void **)((u8 *)ctx + 0x24), vals);
	if (ret != 0) {
		if (trace_level > 0)
			printk("\0013NNA_SetParam td10_param error\n");
		return 0x106;
	}
	return 0;
}

int nna_set_param_0A000011(void *ctx, int *param)
{
	u16 vals[3];
	int ret;

	vals[0] = (u16)param[0];
	vals[1] = (u16)param[1];
	vals[2] = (u16)param[2];
	ret = NNA_SetParam(*(void **)((u8 *)ctx + 0x24), vals);
	if (ret != 0) {
		if (trace_level > 0)
			printk("\0013NNA_SetParam td11_param error\n");
		return 0x106;
	}
	return 0;
}

int nna_set_param_0A000012(void *ctx, int *param)
{
	float vals[2];
	int ret;

	vals[0] = (float)param[0] / 1000.0f;
	vals[1] = (float)param[1] / 10.0f;
	ret = NNA_SetParam(*(void **)((u8 *)ctx + 0x24), vals);
	if (ret != 0) {
		if (trace_level > 0)
			printk("\0013NNA_SetParam td12_param error\n");
		return 0x106;
	}
	return 0;
}

int nna_set_param_0A000013(void *ctx, int *param)
{
	u16 vals[3];
	int ret;

	vals[0] = (u16)param[0];
	vals[1] = (u16)param[1];
	vals[2] = (u16)param[2];
	ret = NNA_SetParam(*(void **)((u8 *)ctx + 0x24), vals);
	if (ret != 0) {
		if (trace_level > 0)
			printk("\0013NNA_SetParam td13_param error\n");
		return 0x106;
	}
	return 0;
}

int nna_set_param_0A00001C(void *ctx, int *param)
{
	float vals[2];
	int ret;

	vals[0] = (float)param[0] / 1000.0f;
	vals[1] = (float)param[1] / 10.0f;
	ret = NNA_SetParam(*(void **)((u8 *)ctx + 0x24), vals);
	if (ret != 0) {
		if (trace_level > 0)
			printk("\0013NNA_SetParam td1C_param error\n");
		return 0x106;
	}
	return 0;
}

int nna_set_param_0A00001D(void *ctx, int *param)
{
	float vals[2];
	int ret;

	vals[0] = (float)param[0] / 1000.0f;
	vals[1] = (float)param[1] / 10.0f;
	ret = NNA_SetParam(*(void **)((u8 *)ctx + 0x24), vals);
	if (ret != 0) {
		if (trace_level > 0)
			printk("\0013NNA_SetParam td1d_param error\n");
		return 0x106;
	}
	return 0;
}

int nna_set_param_0A000020(void *ctx, int *param)
{
	float vals[2];
	int ret;

	vals[0] = (float)param[0] / 1000.0f;
	vals[1] = (float)param[1] / 10.0f;
	ret = NNA_SetParam(*(void **)((u8 *)ctx + 0x24), vals);
	if (ret != 0) {
		if (trace_level > 0)
			printk("\0013NNA_SetParam td20_param error\n");
		return 0x106;
	}
	return 0;
}

int nna_set_param_0A000023(void *ctx, int *param)
{
	float vals[2];
	int ret;

	vals[0] = (float)param[0] / 1000.0f;
	vals[1] = (float)param[1] / 10.0f;
	ret = NNA_SetParam(*(void **)((u8 *)ctx + 0x24), vals);
	if (ret != 0) {
		if (trace_level > 0)
			printk("\0013NNA_SetParam td23_param error\n");
		return 0x106;
	}
	return 0;
}

int nna_set_param_0A000024(void *ctx, int *param)
{
	float vals[2];
	int ret;

	vals[0] = (float)param[0] / 1000.0f;
	vals[1] = (float)param[1] / 10.0f;
	ret = NNA_SetParam(*(void **)((u8 *)ctx + 0x24), vals);
	if (ret != 0) {
		if (trace_level > 0)
			printk("\0013NNA_SetParam td24_param error\n");
		return 0x106;
	}
	return 0;
}

int nna_process_by_type(void *ctx)
{
	u32 process_type;

	if (trace_level > 2)
		printk("\0013process_type %d\n", *(u32 *)((u8 *)ctx + 0x40));

	process_type = *(u32 *)((u8 *)ctx + 0x40);
	switch (process_type) {
	case 0:
		return NNA_Process(*(void **)((u8 *)ctx + 0x24),
				   *(void **)((u8 *)ctx + 0x20));
	case 1:
		return NNA_Process_DM(*(void **)((u8 *)ctx + 0x24),
				      *(void **)((u8 *)ctx + 0x20));
	case 2:
		return NNA_Process_Polling(*(void **)((u8 *)ctx + 0x24),
					   *(void **)((u8 *)ctx + 0x20));
	case 3:
		return NNA_Process_BPP(*(void **)((u8 *)ctx + 0x24),
				       *(void **)((u8 *)ctx + 0x20));
	case 4:
		if (*(int *)(npu_state + 0xb8) == 1)
			return NNA_Process_BPP_DM_DynamicMemory(
				*(void **)((u8 *)ctx + 0x24),
				*(void **)((u8 *)ctx + 0x20));
		return NNA_Process_BPP_DM(*(void **)((u8 *)ctx + 0x24),
					  *(void **)((u8 *)ctx + 0x20));
	default:
		return -1;
	}
}

int nna_process_and_get_result_fas(void *ctx, void *frame, u32 *result, void *arg4, void *arg5)
{
	u16 *out;
	int ret;

	(void)frame;
	(void)arg4;
	(void)arg5;

	out = *(u16 **)((u8 *)ctx + 0x2c);
	memset(out, 0, 4);
	ret = nna_process_by_type(ctx);
	if (ret == 0) {
		ret = NNA_GetResult(*(void **)((u8 *)ctx + 0x24), (u32 *)&out);
		if (ret == 0) {
			result[1] = out[1];
			result[0] = out[0];
			result[0x4b1] = 4;
			return 0;
		}
		if (trace_level > 0)
			printk("\0013FAS NNA_GetResult Error.\n");
		return -1;
	}
	if (trace_level > 0)
		printk("\0013FAS NNA_Process Error.\n");
	return -1;
}

int nna_process_and_get_result_face_recognize(void *ctx, void *frame, u32 *result, void *arg4, void *arg5)
{
	void *out;
	int ret;

	(void)frame;
	(void)arg4;
	(void)arg5;

	out = *(void **)((u8 *)ctx + 0x2c);
	memset(out, 0, 0x3ea);
	ret = nna_process_by_type(ctx);
	if (ret == 0) {
		ret = NNA_GetResult(*(void **)((u8 *)ctx + 0x24), (u32 *)&out);
		if (ret == 0) {
			result[0] = 1000;
			memcpy(result + 1, out, 1000);
			result[0x4b1] = 3;
			return 0;
		}
		if (trace_level > 0)
			printk("\0013FACE RECOGNIT NNA_GetResult Error.\n");
		return -1;
	}
	if (trace_level > 0)
		printk("\0013FACE RECOGNIT NNA_Process Error.\n");
	return -1;
}

int nna_process_and_get_result_face_dt_180p(void *ctx, void *input, u32 *result, void *boxes,
		      int use_crop)
{
	u16 *out;
	u8 *rec;
	u8 *dst;
	u16 count;
	int i;
	int ret;

	out = *(u16 **)((u8 *)ctx + 0x2c);
	memset(out, 0, 0xcc);
	ret = nna_process_by_type(ctx);
	if (ret != 0) {
		if (trace_level > 0)
			printk("\0013Face Detect NNA_Process Error.\n");
		return -1;
	}

	ret = NNA_GetResult(*(void **)((u8 *)ctx + 0x24), (u32 *)&out);
	if (ret != 0) {
		if (trace_level > 0)
			printk("\0013Face Detect NNA_GetResult Error.\n");
		return -1;
	}

	*(u32 *)((u8 *)result + 0x12c4) = 2;
	count = *out;
	*result = count;
	if (count == 0)
		return 0;

	*(u32 *)((u8 *)boxes + 0x30c4) = count;
	rec = (u8 *)out + 4;
	for (i = 0; i < count; i++) {
		dst = (u8 *)boxes + 0x960 + i * 0x18;
		*(u32 *)dst = 1;
		*(u32 *)(dst + 4) = *(u32 *)(rec + 0);
		*(u32 *)(dst + 8) = *(u32 *)(rec + 4);
		*(u32 *)(dst + 12) = *(u32 *)(rec + 8);
		*(u32 *)(dst + 16) = *(u32 *)(rec + 12);
		*(u32 *)(dst + 20) = *(u16 *)(rec + 16);
		rec += 20;
	}
	nna_boxes_to_result(ctx, input, boxes, result, use_crop);
	return 0;
}

/*
 * Raw result: u16 counts n0 and n1, then two lists of ten 20-byte records
 * {x1, y1, x2, y2, u16 score}, at +0x04 and +0xcc. List n goes to box table n.
 */
int nna_process_and_get_result_hd_180p(void *ctx, void *input, u32 *result, void *boxes,
		      int use_crop)
{
	u16 *out;
	u8 *rec;
	u8 *dst;
	u16 n0;
	u16 n1;
	u32 total;
	int i;
	int ret;

	out = *(u16 **)((u8 *)ctx + 0x2c);
	memset(out, 0, 0x194);
	ret = nna_process_by_type(ctx);
	if (ret != 0) {
		if (trace_level > 0)
			printk("\0013Face Detect NNA_Process Error.\n");
		return -1;
	}

	ret = NNA_GetResult(*(void **)((u8 *)ctx + 0x24), (u32 *)&out);
	if (ret != 0) {
		if (trace_level > 0)
			printk("\0013Face Detect NNA_GetResult Error.\n");
		return -1;
	}

	*(u32 *)((u8 *)result + 0x12c4) = 0;
	n1 = out[1];
	n0 = *out;
	total = (u32)n1 + (u32)n0;
	*result = total;
	if (total == 0)
		return 0;

	*(u32 *)((u8 *)boxes + 0x30c4) = n1;
	rec = (u8 *)out + 0xcc;
	for (i = 0; i < n1; i++) {
		dst = (u8 *)boxes + 0x960 + i * 0x18;
		*(u32 *)dst = 1;
		*(u32 *)(dst + 4) = *(u32 *)(rec + 0);
		*(u32 *)(dst + 8) = *(u32 *)(rec + 4);
		*(u32 *)(dst + 12) = *(u32 *)(rec + 8);
		*(u32 *)(dst + 16) = *(u32 *)(rec + 12);
		*(u32 *)(dst + 20) = *(u16 *)(rec + 16);
		rec += 20;
	}

	*(u32 *)((u8 *)boxes + 0x30c0) = n0;
	rec = (u8 *)out + 4;
	for (i = 0; i < n0; i++) {
		dst = (u8 *)boxes + i * 0x18;
		*(u32 *)dst = 0;
		*(u32 *)(dst + 4) = *(u32 *)(rec + 0);
		*(u32 *)(dst + 8) = *(u32 *)(rec + 4);
		*(u32 *)(dst + 12) = *(u32 *)(rec + 8);
		*(u32 *)(dst + 16) = *(u32 *)(rec + 12);
		*(u32 *)(dst + 20) = *(u16 *)(rec + 16);
		rec += 20;
	}
	nna_boxes_to_result(ctx, input, boxes, result, use_crop);
	return 0;
}

/*
 * Raw result: u16 counts n0 and n1, then two lists of ten 20-byte records
 * {x1, y1, x2, y2, u16 score}, at +0x04 and +0xcc. List n goes to box table n.
 */
int nna_process_and_get_result_hd_360p(void *ctx, void *input, u32 *result, void *boxes,
		      int use_crop)
{
	u16 *out;
	u8 *rec;
	u8 *dst;
	u16 n0;
	u16 n1;
	u32 total;
	int i;
	int ret;

	out = *(u16 **)((u8 *)ctx + 0x2c);
	memset(out, 0, 0x194);
	ret = nna_process_by_type(ctx);
	if (ret != 0) {
		if (trace_level > 0)
			printk("\0013Face Detect NNA_Process Error.\n");
		return -1;
	}

	ret = NNA_GetResult(*(void **)((u8 *)ctx + 0x24), (u32 *)&out);
	if (ret != 0) {
		if (trace_level > 0)
			printk("\0013Face Detect NNA_GetResult Error.\n");
		return -1;
	}

	*(u32 *)((u8 *)result + 0x12c4) = 1;
	n1 = out[1];
	n0 = *out;
	total = (u32)n1 + (u32)n0;
	*result = total;
	if (total == 0)
		return 0;

	*(u32 *)((u8 *)boxes + 0x30c4) = n1;
	rec = (u8 *)out + 0xcc;
	for (i = 0; i < n1; i++) {
		dst = (u8 *)boxes + 0x960 + i * 0x18;
		*(u32 *)dst = 1;
		*(u32 *)(dst + 4) = *(u32 *)(rec + 0);
		*(u32 *)(dst + 8) = *(u32 *)(rec + 4);
		*(u32 *)(dst + 12) = *(u32 *)(rec + 8);
		*(u32 *)(dst + 16) = *(u32 *)(rec + 12);
		*(u32 *)(dst + 20) = *(u16 *)(rec + 16);
		rec += 20;
	}

	*(u32 *)((u8 *)boxes + 0x30c0) = n0;
	rec = (u8 *)out + 4;
	for (i = 0; i < n0; i++) {
		dst = (u8 *)boxes + i * 0x18;
		*(u32 *)dst = 0;
		*(u32 *)(dst + 4) = *(u32 *)(rec + 0);
		*(u32 *)(dst + 8) = *(u32 *)(rec + 4);
		*(u32 *)(dst + 12) = *(u32 *)(rec + 8);
		*(u32 *)(dst + 16) = *(u32 *)(rec + 12);
		*(u32 *)(dst + 20) = *(u16 *)(rec + 16);
		rec += 20;
	}
	nna_boxes_to_result(ctx, input, boxes, result, use_crop);
	return 0;
}

/*
 * Run model 0X0A000008 and sort its boxes: label 0 goes to table 0, any other label to table 1.
 *
 * Raw result: u16 count, then from +4 0x18-byte records {u16 label,
 * float score, four box words}. The score is scaled by 1000.
 * boxes: see nna_boxes_to_result().
 */
int nna_process_and_get_result_0A000008(void *ctx, void *input, u32 *result, void *boxes,
		      int use_crop)
{
	u16 *out;
	u8 *rec;
	u8 *dst;
	u16 count;
	int zero_cnt;
	int nonzero_cnt;
	int i;
	int ret;

	out = *(u16 **)((u8 *)ctx + 0x2c);
	memset(out, 0, 0x1e4);
	ret = nna_process_by_type(ctx);
	if (ret != 0) {
		if (trace_level > 0)
			printk("\0013NNA_Process MODEL_0X0A000008 Error.\n");
		return -1;
	}

	ret = NNA_GetResult(*(void **)((u8 *)ctx + 0x24), (u32 *)&out);
	if (ret != 0) {
		if (trace_level > 0)
			printk("\0013NNA_GetResult MODEL_0X0A000008 Error.\n");
		return -1;
	}

	*(u32 *)((u8 *)result + 0x12c4) = 5;
	count = *out;
	zero_cnt = 0;
	nonzero_cnt = 0;
	rec = (u8 *)out;
	for (i = 0; i < count; i++) {
		if (*(u16 *)(rec + 4) == 0)
			zero_cnt++;
		else
			nonzero_cnt++;
		rec += 0x18;
	}
	*result = count;
	if (count == 0)
		return 0;

	*(int *)((u8 *)boxes + 0x30c0) = zero_cnt;
	*(int *)((u8 *)boxes + 0x30c4) = nonzero_cnt;
	zero_cnt = 0;
	nonzero_cnt = 0;
	rec = (u8 *)out;
	for (i = 0; i < (int)*result; i++) {
		if (*(u16 *)(rec + 4) == 0) {
			dst = (u8 *)boxes + zero_cnt * 0x18;
			*(u32 *)dst = 0;
			*(u32 *)(dst + 4) = *(u32 *)(rec + 0xc);
			*(u32 *)(dst + 8) = *(u32 *)(rec + 0x10);
			*(u32 *)(dst + 12) = *(u32 *)(rec + 0x14);
			*(u32 *)(dst + 16) = *(u32 *)(rec + 0x18);
			*(u32 *)(dst + 20) = (u32)(*(float *)(rec + 8) * 1000.0f);
			zero_cnt++;
		} else {
			dst = (u8 *)boxes + 0x960 + nonzero_cnt * 0x18;
			*(u32 *)dst = *(u16 *)(rec + 4);
			*(u32 *)(dst + 4) = *(u32 *)(rec + 0xc);
			*(u32 *)(dst + 8) = *(u32 *)(rec + 0x10);
			*(u32 *)(dst + 12) = *(u32 *)(rec + 0x14);
			*(u32 *)(dst + 16) = *(u32 *)(rec + 0x18);
			*(u32 *)(dst + 20) = (u32)(*(float *)(rec + 8) * 1000.0f);
			nonzero_cnt++;
		}
		rec += 0x18;
	}
	nna_boxes_to_result(ctx, input, boxes, result, use_crop);
	return 0;
}

/*
 * Run model 0X0A000009 and sort its boxes: label 0 goes to table 2, any other label to table 0.
 *
 * Raw result: u16 count, then from +4 0x18-byte records {u16 label,
 * float score, four box words}. The score is scaled by 1000.
 * boxes: see nna_boxes_to_result().
 */
int nna_process_and_get_result_0A000009(void *ctx, void *input, u32 *result, void *boxes,
		      int use_crop)
{
	u16 *out;
	u8 *rec;
	u8 *dst;
	u16 count;
	int zero_cnt;
	int nonzero_cnt;
	int i;
	int ret;

	out = *(u16 **)((u8 *)ctx + 0x2c);
	memset(out, 0, 0x1e4);
	ret = nna_process_by_type(ctx);
	if (ret != 0) {
		if (trace_level > 0)
			printk("\0013NNA_Process MODEL_0X0A000009 Error.\n");
		return -1;
	}

	ret = NNA_GetResult(*(void **)((u8 *)ctx + 0x24), (u32 *)&out);
	if (ret != 0) {
		if (trace_level > 0)
			printk("\0013NNA_GetResult MODEL_0X0A000009 Error.\n");
		return -1;
	}

	*(u32 *)((u8 *)result + 0x12c4) = 6;
	count = *out;
	zero_cnt = 0;
	nonzero_cnt = 0;
	rec = (u8 *)out;
	for (i = 0; i < count; i++) {
		if (*(u16 *)(rec + 4) == 0)
			zero_cnt++;
		else
			nonzero_cnt++;
		rec += 0x18;
	}
	*result = count;
	if (count == 0)
		return 0;

	*(int *)((u8 *)boxes + 0x30c8) = zero_cnt;
	*(int *)((u8 *)boxes + 0x30c0) = nonzero_cnt;
	zero_cnt = 0;
	nonzero_cnt = 0;
	rec = (u8 *)out;
	for (i = 0; i < *out; i++) {
		if (*(u16 *)(rec + 4) == 0) {
			dst = (u8 *)boxes + 0x12c0 + zero_cnt * 0x18;
			*(u32 *)dst = 0;
			*(u32 *)(dst + 4) = *(u32 *)(rec + 0xc);
			*(u32 *)(dst + 8) = *(u32 *)(rec + 0x10);
			*(u32 *)(dst + 12) = *(u32 *)(rec + 0x14);
			*(u32 *)(dst + 16) = *(u32 *)(rec + 0x18);
			*(u32 *)(dst + 20) = (u32)(*(float *)(rec + 8) * 1000.0f);
			zero_cnt++;
		} else {
			dst = (u8 *)boxes + nonzero_cnt * 0x18;
			*(u32 *)dst = *(u16 *)(rec + 4);
			*(u32 *)(dst + 4) = *(u32 *)(rec + 0xc);
			*(u32 *)(dst + 8) = *(u32 *)(rec + 0x10);
			*(u32 *)(dst + 12) = *(u32 *)(rec + 0x14);
			*(u32 *)(dst + 16) = *(u32 *)(rec + 0x18);
			*(u32 *)(dst + 20) = (u32)(*(float *)(rec + 8) * 1000.0f);
			nonzero_cnt++;
		}
		rec += 0x18;
	}
	nna_boxes_to_result(ctx, input, boxes, result, use_crop);
	return 0;
}

/*
 * Run model 0X0A00000A and sort its boxes: label 0 goes to table 0, any other label to table 3.
 *
 * Raw result: u16 count, then from +4 0x18-byte records {u16 label,
 * float score, four box words}. The score is scaled by 1000.
 * boxes: see nna_boxes_to_result().
 */
int nna_process_and_get_result_0A00000A(void *ctx, void *input, u32 *result, void *boxes,
		      int use_crop)
{
	u16 *out;
	u8 *rec;
	u8 *dst;
	u16 count;
	u16 label;
	int zero_n;
	int other_n;
	int i;
	int ret;

	out = *(u16 **)((u8 *)ctx + 0x2c);
	memset(out, 0, 0x1e4);
	ret = nna_process_by_type(ctx);
	if (ret != 0) {
		if (trace_level > 0)
			printk("\0013NNA_Process MODEL_0X0A00000A Error.\n");
		return -1;
	}

	ret = NNA_GetResult(*(void **)((u8 *)ctx + 0x24), (u32 *)&out);
	if (ret != 0) {
		if (trace_level > 0)
			printk("\0013NNA_GetResult MODEL_0X0A00000A Error.\n");
		return -1;
	}

	result[0x4b1] = 7;
	count = *out;
	zero_n = 0;
	other_n = 0;
	rec = (u8 *)out + 4;
	for (i = 0; i < count; i++) {
		if (*(u16 *)rec == 0)
			zero_n++;
		else
			other_n++;
		rec += 0x18;
	}
	*result = count;
	if (count == 0)
		return 0;

	*(int *)((u8 *)boxes + 0x30c0) = zero_n;
	*(int *)((u8 *)boxes + 0x30cc) = other_n;
	zero_n = 0;
	other_n = 0;
	rec = (u8 *)out + 4;
	for (i = 0; i < *out; i++) {
		label = *(u16 *)rec;
		if (label == 0) {
			dst = (u8 *)boxes + zero_n * 0x18;
			*(u32 *)dst = 0;
			*(u32 *)(dst + 4) = *(u32 *)(rec + 8);
			*(u32 *)(dst + 8) = *(u32 *)(rec + 12);
			*(u32 *)(dst + 12) = *(u32 *)(rec + 16);
			*(u32 *)(dst + 16) = *(u32 *)(rec + 20);
			*(u32 *)(dst + 20) = (u32)(*(float *)(rec + 4) * 1000.0f);
			zero_n++;
		} else {
			dst = (u8 *)boxes + 0x1770 + other_n * 0x18;
			*(u32 *)dst = label;
			*(u32 *)(dst + 4) = *(u32 *)(rec + 8);
			*(u32 *)(dst + 8) = *(u32 *)(rec + 12);
			*(u32 *)(dst + 12) = *(u32 *)(rec + 16);
			*(u32 *)(dst + 16) = *(u32 *)(rec + 20);
			*(u32 *)(dst + 20) = (u32)(*(float *)(rec + 4) * 1000.0f);
			other_n++;
		}
		rec += 0x18;
	}
	nna_boxes_to_result(ctx, input, boxes, result, use_crop);
	return 0;
}

/*
 * Run model 0X0A00000B and sort its boxes: label 0 goes to table 0, any other label to table 3.
 *
 * Raw result: u16 count, then from +4 0x18-byte records {u16 label,
 * float score, four box words}. The score is scaled by 1000.
 * boxes: see nna_boxes_to_result().
 */
int nna_process_and_get_result_0A00000B(void *ctx, void *input, u32 *result, void *boxes,
		      int use_crop)
{
	u16 *out;
	u8 *rec;
	u8 *dst;
	u16 count;
	u16 label;
	int zero_n;
	int other_n;
	int i;
	int ret;

	out = *(u16 **)((u8 *)ctx + 0x2c);
	memset(out, 0, 0x1e4);
	ret = nna_process_by_type(ctx);
	if (ret != 0) {
		if (trace_level > 0)
			printk("\0013NNA_Process MODEL_0X0A00000B Error.\n");
		return -1;
	}

	ret = NNA_GetResult(*(void **)((u8 *)ctx + 0x24), (u32 *)&out);
	if (ret != 0) {
		if (trace_level > 0)
			printk("\0013NNA_GetResult MODEL_0X0A00000B Error.\n");
		return -1;
	}

	result[0x4b1] = 8;
	count = *out;
	zero_n = 0;
	other_n = 0;
	rec = (u8 *)out + 4;
	for (i = 0; i < count; i++) {
		if (*(u16 *)rec == 0)
			zero_n++;
		else
			other_n++;
		rec += 0x18;
	}
	*result = count;
	if (count == 0)
		return 0;

	*(int *)((u8 *)boxes + 0x30c0) = zero_n;
	*(int *)((u8 *)boxes + 0x30cc) = other_n;
	zero_n = 0;
	other_n = 0;
	rec = (u8 *)out + 4;
	for (i = 0; i < *out; i++) {
		label = *(u16 *)rec;
		if (label == 0) {
			dst = (u8 *)boxes + zero_n * 0x18;
			*(u32 *)dst = 0;
			*(u32 *)(dst + 4) = *(u32 *)(rec + 8);
			*(u32 *)(dst + 8) = *(u32 *)(rec + 12);
			*(u32 *)(dst + 12) = *(u32 *)(rec + 16);
			*(u32 *)(dst + 16) = *(u32 *)(rec + 20);
			*(u32 *)(dst + 20) = (u32)(*(float *)(rec + 4) * 1000.0f);
			zero_n++;
		} else {
			dst = (u8 *)boxes + 0x1770 + other_n * 0x18;
			*(u32 *)dst = label;
			*(u32 *)(dst + 4) = *(u32 *)(rec + 8);
			*(u32 *)(dst + 8) = *(u32 *)(rec + 12);
			*(u32 *)(dst + 12) = *(u32 *)(rec + 16);
			*(u32 *)(dst + 16) = *(u32 *)(rec + 20);
			*(u32 *)(dst + 20) = (u32)(*(float *)(rec + 4) * 1000.0f);
			other_n++;
		}
		rec += 0x18;
	}
	nna_boxes_to_result(ctx, input, boxes, result, use_crop);
	return 0;
}

/*
 * Run model 0X0A00000C and sort its boxes: label 0 goes to table 2, any other label to table 0.
 *
 * Raw result: u16 count, then from +4 0x18-byte records {u16 label,
 * float score, four box words}. The score is scaled by 1000.
 * boxes: see nna_boxes_to_result().
 */
int nna_process_and_get_result_0A00000C(void *ctx, void *input, u32 *result, void *boxes,
		      int use_crop)
{
	u16 *out;
	u8 *rec;
	u8 *dst;
	u16 count;
	u16 label;
	int zero_n;
	int other_n;
	int i;
	int ret;

	out = *(u16 **)((u8 *)ctx + 0x2c);
	memset(out, 0, 0x1e4);
	ret = nna_process_by_type(ctx);
	if (ret != 0) {
		if (trace_level > 0)
			printk("\0013NNA_Process MODEL_0X0A00000C Error.\n");
		return -1;
	}

	ret = NNA_GetResult(*(void **)((u8 *)ctx + 0x24), (u32 *)&out);
	if (ret != 0) {
		if (trace_level > 0)
			printk("\0013NNA_GetResult MODEL_0X0A00000C Error.\n");
		return -1;
	}

	result[0x4b1] = 9;
	count = *out;
	zero_n = 0;
	other_n = 0;
	rec = (u8 *)out + 4;
	for (i = 0; i < count; i++) {
		if (*(u16 *)rec == 0)
			zero_n++;
		else
			other_n++;
		rec += 0x18;
	}
	*result = count;
	if (count == 0)
		return 0;

	*(int *)((u8 *)boxes + 0x30c8) = zero_n;
	*(int *)((u8 *)boxes + 0x30c0) = other_n;
	zero_n = 0;
	other_n = 0;
	rec = (u8 *)out + 4;
	for (i = 0; i < *out; i++) {
		label = *(u16 *)rec;
		if (label == 0) {
			dst = (u8 *)boxes + 0x12c0 + zero_n * 0x18;
			*(u32 *)dst = 0;
			*(u32 *)(dst + 4) = *(u32 *)(rec + 8);
			*(u32 *)(dst + 8) = *(u32 *)(rec + 12);
			*(u32 *)(dst + 12) = *(u32 *)(rec + 16);
			*(u32 *)(dst + 16) = *(u32 *)(rec + 20);
			*(u32 *)(dst + 20) = (u32)(*(float *)(rec + 4) * 1000.0f);
			zero_n++;
		} else {
			dst = (u8 *)boxes + other_n * 0x18;
			*(u32 *)dst = label;
			*(u32 *)(dst + 4) = *(u32 *)(rec + 8);
			*(u32 *)(dst + 8) = *(u32 *)(rec + 12);
			*(u32 *)(dst + 12) = *(u32 *)(rec + 16);
			*(u32 *)(dst + 16) = *(u32 *)(rec + 20);
			*(u32 *)(dst + 20) = (u32)(*(float *)(rec + 4) * 1000.0f);
			other_n++;
		}
		rec += 0x18;
	}
	nna_boxes_to_result(ctx, input, boxes, result, use_crop);
	return 0;
}

/*
 * Run model 0X0A00000D and sort its boxes: label 0 goes to table 0, any other label to table 1.
 *
 * Raw result: u16 count, then from +4 0x18-byte records {u16 label,
 * float score, four box words}. The score is scaled by 1000.
 * boxes: see nna_boxes_to_result().
 */
int nna_process_and_get_result_0A00000D(void *ctx, void *input, u32 *result, void *boxes,
		      int use_crop)
{
	u16 *out;
	u8 *rec;
	u8 *dst;
	u16 count;
	u16 label;
	int zero_n;
	int other_n;
	int i;
	int ret;

	out = *(u16 **)((u8 *)ctx + 0x2c);
	memset(out, 0, 0x1e4);
	ret = nna_process_by_type(ctx);
	if (ret != 0) {
		if (trace_level > 0)
			printk("\0013NNA_Process MODEL_0X0A00000D Error.\n");
		return -1;
	}

	ret = NNA_GetResult(*(void **)((u8 *)ctx + 0x24), (u32 *)&out);
	if (ret != 0) {
		if (trace_level > 0)
			printk("\0013NNA_GetResult MODEL_0X0A00000D Error.\n");
		return -1;
	}

	result[0x4b1] = 10;
	count = *out;
	zero_n = 0;
	other_n = 0;
	rec = (u8 *)out + 4;
	for (i = 0; i < count; i++) {
		if (*(u16 *)rec == 0)
			zero_n++;
		else
			other_n++;
		rec += 0x18;
	}
	*result = count;
	if (count == 0)
		return 0;

	*(int *)((u8 *)boxes + 0x30c0) = zero_n;
	*(int *)((u8 *)boxes + 0x30c4) = other_n;
	zero_n = 0;
	other_n = 0;
	rec = (u8 *)out + 4;
	for (i = 0; i < *out; i++) {
		label = *(u16 *)rec;
		if (label == 0) {
			dst = (u8 *)boxes + zero_n * 0x18;
			*(u32 *)dst = 0;
			*(u32 *)(dst + 4) = *(u32 *)(rec + 8);
			*(u32 *)(dst + 8) = *(u32 *)(rec + 12);
			*(u32 *)(dst + 12) = *(u32 *)(rec + 16);
			*(u32 *)(dst + 16) = *(u32 *)(rec + 20);
			*(u32 *)(dst + 20) = (u32)(*(float *)(rec + 4) * 1000.0f);
			zero_n++;
		} else {
			dst = (u8 *)boxes + 0x960 + other_n * 0x18;
			*(u32 *)dst = label;
			*(u32 *)(dst + 4) = *(u32 *)(rec + 8);
			*(u32 *)(dst + 8) = *(u32 *)(rec + 12);
			*(u32 *)(dst + 12) = *(u32 *)(rec + 16);
			*(u32 *)(dst + 16) = *(u32 *)(rec + 20);
			*(u32 *)(dst + 20) = (u32)(*(float *)(rec + 4) * 1000.0f);
			other_n++;
		}
		rec += 0x18;
	}
	nna_boxes_to_result(ctx, input, boxes, result, use_crop);
	return 0;
}

/*
 * Run model 0X0A00000E and sort its boxes: label 0 goes to table 2, any other label to table 0.
 *
 * Raw result: u16 count, then from +4 0x18-byte records {u16 label,
 * float score, four box words}. The score is scaled by 1000.
 * boxes: see nna_boxes_to_result().
 */
int nna_process_and_get_result_0A00000E(void *ctx, void *input, u32 *result, void *boxes,
		      int use_crop)
{
	u16 *out;
	u8 *rec;
	u8 *dst;
	u16 count;
	u16 label;
	int zero_n;
	int other_n;
	int i;
	int ret;

	out = *(u16 **)((u8 *)ctx + 0x2c);
	memset(out, 0, 0x4b4);
	ret = nna_process_by_type(ctx);
	if (ret != 0) {
		if (trace_level > 0)
			printk("\0013NNA_Process MODEL_0X0A00000E Error.\n");
		return -1;
	}

	ret = NNA_GetResult(*(void **)((u8 *)ctx + 0x24), (u32 *)&out);
	if (ret != 0) {
		if (trace_level > 0)
			printk("\0013NNA_GetResult MODEL_0X0A00000E Error.\n");
		return -1;
	}

	result[0x4b1] = 0xb;
	count = *out;
	zero_n = 0;
	other_n = 0;
	rec = (u8 *)out + 4;
	for (i = 0; i < count; i++) {
		if (*(u16 *)rec == 0)
			zero_n++;
		else
			other_n++;
		rec += 0x18;
	}
	*result = count;
	if (count == 0)
		return 0;

	*(int *)((u8 *)boxes + 0x30c8) = zero_n;
	*(int *)((u8 *)boxes + 0x30c0) = other_n;
	zero_n = 0;
	other_n = 0;
	rec = (u8 *)out + 4;
	for (i = 0; i < *out; i++) {
		label = *(u16 *)rec;
		if (label == 0) {
			dst = (u8 *)boxes + 0x12c0 + zero_n * 0x18;
			*(u32 *)dst = 0;
			*(u32 *)(dst + 4) = *(u32 *)(rec + 8);
			*(u32 *)(dst + 8) = *(u32 *)(rec + 12);
			*(u32 *)(dst + 12) = *(u32 *)(rec + 16);
			*(u32 *)(dst + 16) = *(u32 *)(rec + 20);
			*(u32 *)(dst + 20) = (u32)(*(float *)(rec + 4) * 1000.0f);
			zero_n++;
		} else {
			dst = (u8 *)boxes + other_n * 0x18;
			*(u32 *)dst = label;
			*(u32 *)(dst + 4) = *(u32 *)(rec + 8);
			*(u32 *)(dst + 8) = *(u32 *)(rec + 12);
			*(u32 *)(dst + 12) = *(u32 *)(rec + 16);
			*(u32 *)(dst + 16) = *(u32 *)(rec + 20);
			*(u32 *)(dst + 20) = (u32)(*(float *)(rec + 4) * 1000.0f);
			other_n++;
		}
		rec += 0x18;
	}
	nna_boxes_to_result(ctx, input, boxes, result, use_crop);
	return 0;
}

/*
 * Run model 0X0A00000F and sort its boxes: label 0 goes to table 0, labels 1 to 3 to table 3, any other label to table 4.
 *
 * Raw result: u16 count, then from +4 0x18-byte records {u16 label,
 * float score, four box words}. The score is scaled by 1000.
 * boxes: see nna_boxes_to_result().
 */
int nna_process_and_get_result_0A00000F(void *ctx, void *input, u32 *result, void *boxes,
		      int use_crop)
{
	u16 *out;
	u8 *rec;
	u8 *dst;
	u16 count;
	u16 label;
	int zero_n;
	int mid_n;
	int other_n;
	int i;
	int ret;

	out = *(u16 **)((u8 *)ctx + 0x2c);
	memset(out, 0, 0x4b4);
	ret = nna_process_by_type(ctx);
	if (ret != 0) {
		if (trace_level > 0)
			printk("\0013NNA_Process MODEL_0X0A00000F Error.\n");
		return -1;
	}

	ret = NNA_GetResult(*(void **)((u8 *)ctx + 0x24), (u32 *)&out);
	if (ret != 0) {
		if (trace_level > 0)
			printk("\0013NNA_GetResult MODEL_0X0A00000F Error.\n");
		return -1;
	}

	result[0x4b1] = 0xc;
	count = *out;
	zero_n = 0;
	mid_n = 0;
	other_n = 0;
	rec = (u8 *)out + 4;
	for (i = 0; i < count; i++) {
		label = *(u16 *)rec;
		if (label == 0)
			zero_n++;
		else if ((u16)(label - 1) < 3)
			mid_n++;
		else
			other_n++;
		rec += 0x18;
	}
	*result = count;
	if (count == 0)
		return 0;

	*(int *)((u8 *)boxes + 0x30c0) = zero_n;
	*(int *)((u8 *)boxes + 0x30cc) = mid_n;
	*(int *)((u8 *)boxes + 0x30d0) = other_n;
	zero_n = 0;
	mid_n = 0;
	other_n = 0;
	rec = (u8 *)out + 4;
	for (i = 0; i < *out; i++) {
		label = *(u16 *)rec;
		if (label == 0) {
			dst = (u8 *)boxes + zero_n * 0x18;
			*(u32 *)dst = 0;
			*(u32 *)(dst + 4) = *(u32 *)(rec + 8);
			*(u32 *)(dst + 8) = *(u32 *)(rec + 12);
			*(u32 *)(dst + 12) = *(u32 *)(rec + 16);
			*(u32 *)(dst + 16) = *(u32 *)(rec + 20);
			*(u32 *)(dst + 20) = (u32)(*(float *)(rec + 4) * 1000.0f);
			zero_n++;
		} else if ((u16)(label - 1) < 3) {
			dst = (u8 *)boxes + 0x1770 + mid_n * 0x18;
			*(u32 *)dst = label;
			*(u32 *)(dst + 4) = *(u32 *)(rec + 8);
			*(u32 *)(dst + 8) = *(u32 *)(rec + 12);
			*(u32 *)(dst + 12) = *(u32 *)(rec + 16);
			*(u32 *)(dst + 16) = *(u32 *)(rec + 20);
			*(u32 *)(dst + 20) = (u32)(*(float *)(rec + 4) * 1000.0f);
			mid_n++;
		} else {
			dst = (u8 *)boxes + 0x1c20 + other_n * 0x18;
			*(u32 *)dst = label;
			*(u32 *)(dst + 4) = *(u32 *)(rec + 8);
			*(u32 *)(dst + 8) = *(u32 *)(rec + 12);
			*(u32 *)(dst + 12) = *(u32 *)(rec + 16);
			*(u32 *)(dst + 16) = *(u32 *)(rec + 20);
			*(u32 *)(dst + 20) = (u32)(*(float *)(rec + 4) * 1000.0f);
			other_n++;
		}
		rec += 0x18;
	}
	nna_boxes_to_result(ctx, input, boxes, result, use_crop);
	return 0;
}

int nna_process_and_get_result_0A000007(void *ctx, void *input, u32 *result, void *boxes,
		      int use_crop)
{
	u16 *out;
	u8 *rec;
	u8 *dst;
	u16 count;
	int i;
	int ret;

	out = *(u16 **)((u8 *)ctx + 0x2c);
	memset(out, 0, 0x1e4);
	ret = nna_process_by_type(ctx);
	if (ret != 0) {
		if (trace_level > 0)
			printk("\0013NNA_Process MODEL_0X0A000007 Error.\n");
		return -1;
	}

	ret = NNA_GetResult(*(void **)((u8 *)ctx + 0x24), (u32 *)&out);
	if (ret != 0) {
		if (trace_level > 0)
			printk("\0013NNA_GetResult MODEL_0X0A000007 Error.\n");
		return -1;
	}

	*(u32 *)((u8 *)result + 0x12c4) = 0xf;
	count = *out;
	*result = count;
	if (count == 0)
		return 0;

	*(u32 *)((u8 *)boxes + 0x30d4) = count;
	rec = (u8 *)out + 4;
	for (i = 0; i < count; i++) {
		dst = (u8 *)boxes + 0x20d0 + i * 0x18;
		*(u32 *)dst = 6;
		*(u32 *)(dst + 4) = *(u32 *)(rec + 8);
		*(u32 *)(dst + 8) = *(u32 *)(rec + 12);
		*(u32 *)(dst + 12) = *(u32 *)(rec + 16);
		*(u32 *)(dst + 16) = *(u32 *)(rec + 20);
		*(u32 *)(dst + 20) = (u32)(*(float *)(rec + 4) * 1000.0f);
		rec += 24;
	}
	nna_boxes_to_result(ctx, input, boxes, result, use_crop);
	return 0;
}

/* Run the model and point *out at its raw result, size bytes at most. */
static int nna_run_model(void *ctx, u8 **out, u32 size,
			 const char *process_error, const char *result_error)
{
	*out = *(u8 **)((u8 *)ctx + 0x2c);
	memset(*out, 0, size);

	if (nna_process_by_type(ctx) != 0) {
		if (trace_level > 0)
			printk(process_error);
		return -1;
	}
	if (NNA_GetResult(*(void **)((u8 *)ctx + 0x24), (u32 *)out) != 0) {
		if (trace_level > 0)
			printk(result_error);
		return -1;
	}
	return 0;
}

/* Record n of a table in the boxes buffer. */
static u32 *nna_box_record(void *boxes, int table, int n)
{
	static const u16 table_offset[9] = {
		0x0000, 0x0960, 0x12c0, 0x1770, 0x1c20,
		0x20d0, 0x22b0, 0x2760, 0x2c10,
	};

	return (u32 *)((u8 *)boxes + table_offset[table] + n * 0x18);
}

/*
 * Models whose raw result is two lists of 20-byte records {x1, y1, x2, y2,
 * u16 score}: two u16 counts, then the lists, each with room for the same
 * number of records. table0 and table1 are the box tables the lists go to.
 */
static int nna_get_two_lists(void *ctx, void *input, u32 *result, void *boxes,
			     int use_crop, u32 model, u32 size,
			     int table0, int table1,
			     const char *process_error, const char *result_error)
{
	const int table[2] = { table0, table1 };
	const u8 *rec;
	u32 *box;
	u8 *out;
	int list;
	int count;
	int i;

	if (nna_run_model(ctx, &out, size, process_error, result_error) != 0)
		return -1;

	result[0x4b1] = model;
	result[0] = *(u16 *)out + *(u16 *)(out + 2);
	if (result[0] == 0)
		return 0;

	for (list = 0; list < 2; list++) {
		count = *(u16 *)(out + list * 2);
		*(int *)((u8 *)boxes + 0x30c0 + table[list] * 4) = count;
		rec = out + 4 + list * ((size - 4) / 2);
		for (i = 0; i < count; i++) {
			box = nna_box_record(boxes, table[list], i);
			box[0] = table[list];
			box[1] = *(u32 *)rec;
			box[2] = *(u32 *)(rec + 4);
			box[3] = *(u32 *)(rec + 8);
			box[4] = *(u32 *)(rec + 12);
			box[5] = *(u16 *)(rec + 16);
			rec += 20;
		}
	}
	nna_boxes_to_result(ctx, input, boxes, result, use_crop);
	return 0;
}

/* The box table for a label of a model, or -1 to drop the box. */
static int nna_box_table(u32 model, u32 label)
{
	switch (model) {
	case 17:
		if (label == 0)
			return 0;
		return label <= 3 ? 3 : 4;
	case 34:
	case 40:
		if (label == 0)
			return 0;
		return label <= 3 || label == 5 ? 3 : 4;
	case 44:
	case 45:
		if (label == 0)
			return 0;
		if (label <= 3 || label == 5)
			return 3;
		return label == 6 ? 7 : 4;
	case 26:
	case 28:
		return label == 0 ? 0 : 1;
	case 43:
	case 46:
		if (label == 0)
			return 2;
		if (label == 1)
			return 0;
		return label == 2 ? 5 : 7;
	case 19:
	case 33:
		return 6;
	case 32:
	case 39:
	case 42:
	case 47:
		return 5;
	case 53:
		return 2;
	case 31:
		return label == 0 ? 7 : 8;
	case 37:
		return label == 0 ? 0 : 1;
	case 38:
		return label <= 1 ? label : -1;
	case 41:
		return label == 0 ? 2 : 0;
	default:
		return -1;
	}
}

/*
 * The table whose count goes up for a label, or -1 for none. The same as
 * nna_box_table() but for what look like three vendor bugs.
 */
static int nna_box_count_table(u32 model, u32 label)
{
	if ((model == 26 || model == 28) && label > 1)
		return 3;
	if (model == 34 && label == 5)
		return 4;
	if ((model == 43 || model == 46) && label > 3)
		return -1;
	return nna_box_table(model, label);
}

/*
 * Models whose raw result is one list of 24-byte records {u16 label, float
 * score, x1, y1, x2, y2} after a u16 count at +0.
 */
static int nna_get_labelled_list(void *ctx, void *input, u32 *result,
				 void *boxes, int use_crop, u32 model, u32 size,
				 const char *process_error,
				 const char *result_error)
{
	int stored[10] = { 0 };
	int *counts;
	const u8 *rec;
	u32 *box;
	u32 label;
	u8 *out;
	int count;
	int table;
	int slot;
	int i;

	if (nna_run_model(ctx, &out, size, process_error, result_error) != 0)
		return -1;

	result[0x4b1] = model;
	count = *(u16 *)out;
	result[0] = count;
	if (count == 0)
		return 0;

	counts = (int *)((u8 *)boxes + 0x30c0);
	for (i = 0; i < count; i++) {
		rec = out + 4 + i * 24;
		table = nna_box_count_table(model, *(u16 *)rec);
		if (table >= 0)
			counts[table]++;
	}

	for (i = 0; i < count; i++) {
		rec = out + 4 + i * 24;
		label = *(u16 *)rec;
		table = nna_box_table(model, label);
		if (table < 0)
			continue;

		/* These have an index of their own, but in the same table. */
		slot = table;
		if ((model == 26 || model == 28) && label > 1)
			slot = 9;
		box = nna_box_record(boxes, table, stored[slot]);
		stored[slot]++;

		if (model == 32 || model == 39 || model == 42 || model == 47)
			label = 6;
		else if (model == 53)
			label = 3;
		box[0] = label;
		box[1] = *(u32 *)(rec + 8);
		box[2] = *(u32 *)(rec + 12);
		box[3] = *(u32 *)(rec + 16);
		box[4] = *(u32 *)(rec + 20);
		box[5] = (u32)(*(float *)(rec + 4) * 1000.0f);
	}
	nna_boxes_to_result(ctx, input, boxes, result, use_crop);
	return 0;
}

/* Run the model of ctx. boxes is NULL for the models that need no boxes. */
static int nna_run_and_convert(void *ctx, void *input, u32 *result, void *boxes,
			       int use_crop, u32 model)
{
	u8 *out;
	int ret;

	switch (model) {
	case 0:
		return nna_process_and_get_result_hd_180p(ctx, input, result, boxes,
					 use_crop);
	case 1:
		return nna_process_and_get_result_hd_360p(ctx, input, result, boxes,
					 use_crop);
	case 2:
		return nna_process_and_get_result_face_dt_180p(ctx, input, result, boxes,
					 use_crop);
	case 3:
		return nna_process_and_get_result_face_recognize(ctx, input, result, boxes,
					 (void *)(long)use_crop);
	case 4:
		return nna_process_and_get_result_fas(ctx, input, result, boxes,
					 (void *)(long)use_crop);
	case 5:
		return nna_process_and_get_result_0A000008(ctx, input, result, boxes,
					 use_crop);
	case 6:
		return nna_process_and_get_result_0A000009(ctx, input, result, boxes,
					 use_crop);
	case 7:
		return nna_process_and_get_result_0A00000A(ctx, input, result, boxes,
					 use_crop);
	case 8:
		return nna_process_and_get_result_0A00000B(ctx, input, result, boxes,
					 use_crop);
	case 9:
		return nna_process_and_get_result_0A00000C(ctx, input, result, boxes,
					 use_crop);
	case 10:
		return nna_process_and_get_result_0A00000D(ctx, input, result, boxes,
					 use_crop);
	case 11:
		return nna_process_and_get_result_0A00000E(ctx, input, result, boxes,
					 use_crop);
	case 12:
		return nna_process_and_get_result_0A00000F(ctx, input, result, boxes,
					 use_crop);
	case 15:
		return nna_process_and_get_result_0A000007(ctx, input, result, boxes,
					 use_crop);
	case 13:
		return nna_get_two_lists(ctx, input, result, boxes, use_crop,
			13, 0x194, 1, 0,
			"\0013Face Detect NNA_Process Error.\n",
			"\0013Face Detect NNA_GetResult Error.\n");
	case 14:
		return nna_get_two_lists(ctx, input, result, boxes, use_crop,
			14, 0x7d4, 0, 1,
			"\0013NNA_Process MODEL_0X0A000011 Error.\n",
			"\0013NNA_GetResult MODEL_0X0A000011 Error.\n");
	case 18:
		return nna_get_two_lists(ctx, input, result, boxes, use_crop,
			18, 0xfa4, 0, 1,
			"\0013NNA_Process MODEL_0X0A000013 Error.\n",
			"\0013NNA_GetResult MODEL_0X0A000013 Error.\n");
	case 20:
		return nna_get_two_lists(ctx, input, result, boxes, use_crop,
			20, 0x194, 1, 0,
			"\0013NNA_Process MODEL_0X0A000015 Error.\n",
			"\0013NNA_GetResult MODEL_0X0A000015 Error.\n");
	case 27:
		return nna_get_two_lists(ctx, input, result, boxes, use_crop,
			27, 0xfa4, 0, 1,
			"\0013NNA_Process MODEL_0X0A000017 Error.\n",
			"\0013NNA_GetResult MODEL_0X0A000017 Error.\n");
	case 17:
		return nna_get_labelled_list(ctx, input, result, boxes, use_crop,
			17, 0x4b4,
			"\0013NNA_Process MODEL_0X0A000012 Error.\n",
			"\0013NNA_GetResult MODEL_0X0A000012 Error.\n");
	case 19:
		return nna_get_labelled_list(ctx, input, result, boxes, use_crop,
			19, 0x4b4,
			"\0013NNA_Process MODEL_0X0A000014 Error.\n",
			"\0013NNA_GetResult MODEL_0X0A000014 Error.\n");
	case 26:
		return nna_get_labelled_list(ctx, input, result, boxes, use_crop,
			26, 0xe14,
			"\0013NNA_Process MODEL_0X0A000016 Error.\n",
			"\0013NNA_GetResult MODEL_0X0A000016 Error.\n");
	case 28:
		return nna_get_labelled_list(ctx, input, result, boxes, use_crop,
			28, 0xe14,
			"\0013NNA_Process MODEL_0X0A000018 Error.\n",
			"\0013NNA_GetResult MODEL_0X0A000018 Error.\n");
	case 31:
		return nna_get_labelled_list(ctx, input, result, boxes, use_crop,
			31, 0x4b4,
			"\0013NNA_Process MODEL_0X0A00001D Error.\n",
			"\0013NNA_GetResult MODEL_0X0A00001D Error.\n");
	case 32:
		return nna_get_labelled_list(ctx, input, result, boxes, use_crop,
			32, 0x4b4,
			"\0013NNA_Process MODEL_0X0A00001C Error.\n",
			"\0013NNA_GetResult MODEL_0X0A00001C Error.\n");
	case 33:
		return nna_get_labelled_list(ctx, input, result, boxes, use_crop,
			33, 0x4b4,
			"\0013NNA_Process MODEL_0X0A00001E Error.\n",
			"\0013NNA_GetResult MODEL_0X0A00001E Error.\n");
	case 34:
		return nna_get_labelled_list(ctx, input, result, boxes, use_crop,
			34, 0x4b4,
			"\0013NNA_Process MODEL_0X0A000020 Error.\n",
			"\0013NNA_GetResult MODEL_0X0A000020 Error.\n");
	case 37:
		return nna_get_labelled_list(ctx, input, result, boxes, use_crop,
			37, 0x4b4,
			"\0013NNA_Process MODEL_0X0A000023 Error.\n",
			"\0013NNA_GetResult MODEL_0X0A000023 Error.\n");
	case 38:
		return nna_get_labelled_list(ctx, input, result, boxes, use_crop,
			38, 0x4b4,
			"\0013NNA_Process MODEL_0X0A000024 Error.\n",
			"\0013NNA_GetResult MODEL_0X0A000024 Error.\n");
	case 39:
		return nna_get_labelled_list(ctx, input, result, boxes, use_crop,
			39, 0x4b4,
			"\0013NNA_Process MODEL_0X0A000025 Error.\n",
			"\0013NNA_GetResult MODEL_0X0A000025 Error.\n");
	case 40:
		return nna_get_labelled_list(ctx, input, result, boxes, use_crop,
			40, 0x4b4,
			"\0013NNA_Process MODEL_0X0A000026 Error.\n",
			"\0013NNA_GetResult MODEL_0X0A000026 Error.\n");
	case 41:
		return nna_get_labelled_list(ctx, input, result, boxes, use_crop,
			41, 0x4b4,
			"\0013NNA_Process MODEL_0X0A000027 Error.\n",
			"\0013NNA_GetResult MODEL_0X0A000027 Error.\n");
	case 42:
		return nna_get_labelled_list(ctx, input, result, boxes, use_crop,
			42, 0x4b4,
			"\0013NNA_Process MODEL_0X0A000028 Error.\n",
			"\0013NNA_GetResult MODEL_0X0A000028 Error.\n");
	case 43:
		return nna_get_labelled_list(ctx, input, result, boxes, use_crop,
			43, 0x4b4,
			"\0013NNA_Process MODEL_0X0A000029 Error.\n",
			"\0013NNA_GetResult MODEL_0X0A000029 Error.\n");
	case 44:
		return nna_get_labelled_list(ctx, input, result, boxes, use_crop,
			44, 0x4b4,
			"\0013NNA_Process MODEL_0X0A00002A Error.\n",
			"\0013NNA_GetResult MODEL_0X0A00002A Error.\n");
	case 45:
		return nna_get_labelled_list(ctx, input, result, boxes, use_crop,
			45, 0x4b4,
			"\0013NNA_Process MODEL_0X0A00002B Error.\n",
			"\0013NNA_GetResult MODEL_0X0A00002B Error.\n");
	case 46:
		return nna_get_labelled_list(ctx, input, result, boxes, use_crop,
			46, 0x4b4,
			"\0013NNA_Process MODEL_0X0A00002C Error.\n",
			"\0013NNA_GetResult MODEL_0X0A00002C Error.\n");
	case 47:
		return nna_get_labelled_list(ctx, input, result, boxes, use_crop,
			47, 0x4b4,
			"\0013NNA_Process MODEL_0X0A00002D Error.\n",
			"\0013NNA_GetResult MODEL_0X0A00002D Error.\n");
	case 53:
		return nna_get_labelled_list(ctx, input, result, boxes, use_crop,
			53, 0x4b4,
			"\0013NNA_Process MODEL_0X0A000033 Error.\n",
			"\0013NNA_GetResult MODEL_0X0A000033 Error.\n");
	case 16:
		ret = nna_run_model(ctx, &out, 8,
				    "\0013NNA_Process MODEL_0X0A010002 Error.\n",
				    "\0013NNA_GetResult MODEL_0X0A010002 Error.\n");
		if (ret)
			return ret;
		result[0x4b1] = 16;
		result[0] = *(u16 *)out;
		result[1] = (int)(*(float *)(out + 4) * 1000.0f);
		return 0;
	case 21:
		ret = nna_run_model(ctx, &out, 8,
				    "\0013FAS 10003 NNA_Process Error.\n",
				    "\0013FAS 10003 NNA_GetResult Error.\n");
		if (ret)
			return ret;
		result[0x4b1] = 21;
		result[0] = *(u16 *)out;
		result[1] = (u32)(*(float *)(out + 4) * 1000.0f);
		return 0;
	case 22:
		ret = nna_run_model(ctx, &out, 0x3ea,
				    "\001320002 NNA_Process Error.\n",
				    "\001320002 NNA_GetResult Error.\n");
		if (ret)
			return ret;
		result[0] = 1000;
		memcpy(result + 1, out, 1000);
		result[0x4b1] = 22;
		return 0;
	case 23:
		ret = nna_run_model(ctx, &out, 0x44,
				    "\0013NNA_Process MODEL_0X0A010004 Error.\n",
				    "\0013NNA_GetResult MODEL_0X0A010004 Error.\n");
		if (ret)
			return ret;
		result[0x4b1] = 23;
		result[0] = *(u16 *)out;
		result[1] = (int)(*(float *)(out + 4) * 1000.0f);
		return 0;
	case 24:
		ret = nna_run_model(ctx, &out, 8,
				    "\0013NNA_Process MODEL_0X0A010005 Error.\n",
				    "\0013NNA_GetResult MODEL_0X0A010005 Error.\n");
		if (ret)
			return ret;
		result[0x4b1] = 24;
		result[0] = *(u16 *)out;
		result[1] = (u32)(*(float *)(out + 4) * 1000.0f);
		return 0;
	case 25:
		ret = nna_run_model(ctx, &out, 8,
				    "\0013NNA_Process MODEL_0X0A010006 Error.\n",
				    "\0013NNA_GetResult MODEL_0X0A010006 Error.\n");
		if (ret)
			return ret;
		result[0x4b1] = 25;
		result[0] = *(u16 *)out;
		result[1] = (u32)(*(float *)(out + 4) * 1000.0f);
		return 0;
	default:
		return -1;
	}
}

int nna_process_and_get_result(void *ctx, void *input, u32 *result, u32 process_type)
{
	u32 in[11];
	const u32 *arg = input;
	u32 *buffer;
	void *frame;
	void *boxes;
	u32 model;
	u32 model_w;
	u32 model_h;
	u32 left;
	u32 top;
	u32 roi_w;
	u32 roi_h;
	int use_crop;
	int ret;

	memset(in, 0, sizeof(in));
	if (!input || !result)
		return 0x101;
	if (!ctx) {
		if (trace_level > 0)
			printk("\0013npu_handle is NULL!\n");
		return 0x101;
	}
	if (process_type > 4) {
		if (trace_level > 0)
			printk("\0013process type %d is NULL!\n", process_type);
		return 0x101;
	}
	if (arg[1] > 1) {
		if (trace_level > 0)
			printk("\0013input->img_type only support %d-AK_NNA_IMG_YUV420SP or             %d-AK_NNA_IMG_RGB_LI, not support %d\n",
			       0, 1, arg[1]);
		return 0x101;
	}
	if (arg[2] - 1 >= 0x4000) {
		if (trace_level > 0)
			printk("\0013input->width = %d,            it must be in range [1-%d]\n",
			       arg[2], 0x4000);
		return 0x101;
	}
	if (arg[3] - 1 >= 0x4000) {
		if (trace_level > 0)
			printk("\0013input->height = %d,            it must be in range [1-%d]\n",
			       arg[3], 0x4000);
		return 0x101;
	}
	if (arg[4] > 0x4000) {
		if (trace_level > 0)
			printk("\0013input->pos_info.left             = %d,it must be in range [0-%d]\n",
			       arg[4], 0x4000);
		return 0x101;
	}
	if (arg[5] > 0x4000) {
		if (trace_level > 0)
			printk("\0013input->pos_info.top             = %d,it must be in range [0-%d]\n",
			       arg[5], 0x4000);
		return 0x101;
	}
	if (arg[6] > 0x4000 || arg[4] + arg[6] > 0x4000) {
		if (trace_level > 0)
			printk("\0013input->pos_info.width             = %d,it must be in range [0-%d]\n",
			       arg[6], 0x4000);
		return 0x101;
	}
	if (arg[7] > 0x4000 || arg[5] + arg[7] > 0x4000) {
		if (trace_level > 0)
			printk("\0013param input->pos_info.height            = %d,it must be in range [0-%d]\n",
			       arg[7], 0x4000);
		return 0x101;
	}
	if (!(npu_state[0xc0] & 2)) {
		if (trace_level > 0)
			printk("\0013This module should be init first\n");
		return 0x103;
	}

	memcpy(in, input, sizeof(in));

	switch (*(u32 *)(*(u8 **)(*(u8 **)ctx + 4) + 4)) {
	case 0:
	case 2:
	case 13:
	case 14:
		model_w = 320;
		model_h = 180;
		break;
	case 1:
	case 18:
		model_w = 640;
		model_h = 360;
		break;
	case 3:
	case 4:
		model_w = 224;
		model_h = 224;
		break;
	case 6:
		model_w = 416;
		model_h = 256;
		break;
	case 5:
	case 7:
	case 11:
	case 12:
	case 15:
	case 17:
		model_w = 640;
		model_h = 384;
		break;
	case 8:
	case 9:
	case 10:
	case 28:
	case 31:
	case 32:
	case 33:
	case 34:
	case 39:
	case 45:
	case 46:
	case 47:
	case 53:
		model_w = 320;
		model_h = 192;
		break;
	case 16:
	case 23:
		model_w = 64;
		model_h = 64;
		break;
	case 37:
	case 38:
	case 40:
	case 41:
	case 42:
	case 43:
	case 44:
		model_w = 480;
		model_h = 288;
		break;
	default:
		model_w = 0;
		model_h = 0;
		break;
	}

	if (in[9] == 0 && in[8] != 0)
		in[9] = in[8] + 0x40000000;	/* physical to virtual */

	use_crop = in[4] != 0 || in[5] != 0 || in[2] != in[6] || in[3] != in[7];
	if (!use_crop && in[1] == 1 && in[2] == model_w && in[3] == model_h) {
		/* Already what the model wants: process the caller's buffer. */
		buffer = (u32 *)((u8 *)ctx + 0x10);
		buffer[2] = model_w * model_h * 3;
		buffer[0] = in[9];
		buffer[1] = in[8];
		buffer[3] = in[10];
		*(void **)((u8 *)ctx + 0x20) = buffer;
	} else {
		frame = npu_cb_dma_alloc(model_w * model_h * 3);
		*(void **)((u8 *)ctx + 0x20) = frame;
		if (!frame) {
			if (trace_level > 0)
				printk("\0013DMA ALLOC FAILED!\n");
			return 0x10a;
		}
		if (use_crop) {
			left = in[4];
			top = in[5];
			roi_w = in[6];
			roi_h = in[7];
		} else {
			left = 0;
			top = 0;
			roi_w = in[2];
			roi_h = in[3];
		}
		if (in[1] == 0)
			yuv420sp_roi_resize_rgbline_version2((u8 *)in[9], in[3], in[2],
							     left, top, roi_h, roi_w,
							     *(u8 **)frame,
							     model_h, model_w);
		else if (in[1] == 1)
			rgbline_roi_resize_rgbline_version2((u8 *)in[9], (u16)in[3],
							    (u16)in[2], (u16)left,
							    top, roi_h, roi_w,
							    *(u8 **)frame,
							    model_h, model_w);
	}

	*(u32 *)((u8 *)ctx + 0x40) = process_type;
	model = *(u32 *)(*(u8 **)(*(u8 **)ctx + 4) + 4);
	boxes = NULL;
	ret = 0;
	if (model != 3 && model != 4 && model != 16 && model != 23) {
		boxes = kzalloc(0x30e4, GFP_KERNEL);
		if (!boxes) {
			if (trace_level > 0)
				printk("\0013%s: alloc AK_NNA_RESULT_T failed\n",
				       "nna_process_and_get_result");
			ret = 0x102;
		}
	}
	if (ret == 0) {
		ret = nna_run_and_convert(ctx, in, result, boxes, use_crop, model);
		if (boxes)
			kfree(boxes);
		if (ret != 0)
			ret = -1;
	}
	if (ret != 0 && trace_level > 0)
		printk("\0013NNA process and get result FAILED !\n");

	if (!use_crop && in[1] == 1 && in[2] == model_w && in[3] == model_h)
		memset((u8 *)ctx + 0x10, 0, 0x10);
	else
		npu_cb_dma_free(*(void **)((u8 *)ctx + 0x20));
	*(void **)((u8 *)ctx + 0x20) = NULL;
	return ret;
}

/*
 * Reads the thresholds of a model back for IOC_NNA_GET_PARAM. ctx is the
 * npu_handle. The model type is AK_NNA_MODEL_E in the SDK's ak_npu_uapi.h, and
 * param is its AK_NNA_MODEL_PARAM_T: classify_threshold, IoU_threshold and
 * target_type for detection models, one threshold for the others. Returns 0 or
 * an ERROR_NPU_* code: 0x100 null pointer, 0x101 invalid argument, 0x103 not
 * initialised, 0x107 get-param failure.
 *
 * The stock code is one if/else chain that repeats the same body per type.
 * Here the switch picks the message and the layout of the library's parameters
 * and the body is written once. Types without a message return the raw
 * NNA_GetParam() result and log nothing. param is written even on failure.
 *
 * Uncertain: only the SDK header, not this binary, names the types and fields.
 */
int ak_nna_get_param(void *ctx, int *param)
{
	enum {
		LAYOUT_U16X3,
		LAYOUT_U16X2,
		LAYOUT_U16,
		LAYOUT_FLOATX2,
		LAYOUT_FLOAT,
	} layout;
	union {
		u32 words[2];
		u16 half[4];
		float real[2];
	} raw;
	const char *err_msg = NULL;
	u32 model_type;
	int ret;

	if (!ctx) {
		if (trace_level > 0)
			printk(KERN_ERR "npu_handle is NULL!\n");
		return 0x101;
	}
	if (!param) {
		if (trace_level > 0)
			printk(KERN_ERR "threshold pointer is NULL.\n");
		return 0x100;
	}
	if ((*(u8 *)(npu_state + 0xc0) & 2) == 0) {
		if (trace_level > 0)
			printk(KERN_ERR "This module should be init first\n");
		return 0x103;
	}

	model_type = *(u32 *)(*(u8 **)(*(u8 **)ctx + 4) + 4);
	switch (model_type) {
	case 0:	/* AK_NNA_MODEL_HD_180P */
		layout = LAYOUT_U16X3;
		err_msg = KERN_ERR "NNA_GetParam HD_180P error\n";
		break;
	case 1:	/* AK_NNA_MODEL_HD_360P */
		layout = LAYOUT_U16X3;
		err_msg = KERN_ERR "NNA_GetParam HD_360P error\n";
		break;
	case 2:	/* AK_NNA_MODEL_FACE_DT_180P */
		layout = LAYOUT_U16X2;
		err_msg = KERN_ERR "NNA_GetParam FACE_DT_180P error\n";
		break;
	case 3:	/* AK_NNA_MODEL_FACE_RECOGNIZE */
		layout = LAYOUT_U16;
		err_msg = KERN_ERR "Face recognize NNA_GetParam error\n";
		break;
	case 4:	/* AK_NNA_MODEL_FAS */
		layout = LAYOUT_U16;
		err_msg = KERN_ERR "FAS NNA_GetParam error\n";
		break;
	case 5:	/* AK_NNA_MODEL_0X0A000008 */
		layout = LAYOUT_FLOATX2;
		err_msg = KERN_ERR "NNA_GetParam td08_param error\n";
		break;
	case 6:	/* AK_NNA_MODEL_0X0A000009 */
		layout = LAYOUT_FLOATX2;
		err_msg = KERN_ERR "NNA_GetParam td09_param error\n";
		break;
	case 7:	/* AK_NNA_MODEL_0X0A00000A */
		layout = LAYOUT_FLOATX2;
		err_msg = KERN_ERR "NNA_GetParam td0A_param error\n";
		break;
	case 8:	/* AK_NNA_MODEL_0X0A00000B */
		layout = LAYOUT_FLOATX2;
		err_msg = KERN_ERR "NNA_GetParam td0B_param error\n";
		break;
	case 9:	/* AK_NNA_MODEL_0X0A00000C */
		layout = LAYOUT_FLOATX2;
		err_msg = KERN_ERR "NNA_GetParam td0C_param error\n";
		break;
	case 10:	/* AK_NNA_MODEL_0X0A00000D */
		layout = LAYOUT_FLOATX2;
		err_msg = KERN_ERR "NNA_GetParam td0D_param error\n";
		break;
	case 11:	/* AK_NNA_MODEL_0X0A00000E */
		layout = LAYOUT_FLOATX2;
		err_msg = KERN_ERR "NNA_GetParam td0E_param error\n";
		break;
	case 12:	/* AK_NNA_MODEL_0X0A00000F */
		layout = LAYOUT_FLOATX2;
		err_msg = KERN_ERR "NNA_GetParam td0F_param error\n";
		break;
	case 13:	/* AK_NNA_MODEL_0X0A000010 */
		layout = LAYOUT_U16X3;
		err_msg = KERN_ERR "NNA_GetParam td10_param error\n";
		break;
	case 14:	/* AK_NNA_MODEL_0X0A000011 */
		layout = LAYOUT_U16X3;
		err_msg = KERN_ERR "NNA_GetParam td11_param error\n";
		break;
	case 15:	/* AK_NNA_MODEL_0X0A000007 */
		layout = LAYOUT_FLOATX2;
		err_msg = KERN_ERR "NNA_GetParam td07_param error\n";
		break;
	case 16:	/* AK_NNA_MODEL_0X0A010002 */
		layout = LAYOUT_FLOAT;
		err_msg = KERN_ERR "NNA_GetParam td02_param error\n";
		break;
	case 17:	/* AK_NNA_MODEL_0X0A000012 */
		layout = LAYOUT_FLOATX2;
		err_msg = KERN_ERR "NNA_GetParam td12_param error\n";
		break;
	case 18:	/* AK_NNA_MODEL_0X0A000013 */
		layout = LAYOUT_U16X3;
		err_msg = KERN_ERR "NNA_GetParam td13_param error\n";
		break;
	case 19:	/* AK_NNA_MODEL_0X0A000014 */
		layout = LAYOUT_FLOATX2;
		break;
	case 20:	/* AK_NNA_MODEL_0X0A000015 */
		layout = LAYOUT_U16X3;
		break;
	case 21:	/* AK_NNA_MODEL_0X0A010003 */
		layout = LAYOUT_FLOAT;
		break;
	case 22:	/* AK_NNA_MODEL_0X0A020002 */
		layout = LAYOUT_U16;
		break;
	case 23:	/* AK_NNA_MODEL_0X0A010004 */
		layout = LAYOUT_FLOAT;
		break;
	case 24:	/* AK_NNA_MODEL_0X0A010005 */
		layout = LAYOUT_FLOAT;
		break;
	case 25:	/* AK_NNA_MODEL_0X0A010006 */
		layout = LAYOUT_FLOAT;
		break;
	case 26:	/* AK_NNA_MODEL_0X0A000016 */
		layout = LAYOUT_FLOATX2;
		break;
	case 27:	/* AK_NNA_MODEL_0X0A000017 */
		layout = LAYOUT_U16X3;
		break;
	case 28:	/* AK_NNA_MODEL_0X0A000018 */
		layout = LAYOUT_FLOATX2;
		break;
	case 31:	/* AK_NNA_MODEL_0X0A00001D */
		layout = LAYOUT_FLOATX2;
		err_msg = KERN_ERR "NNA_GetParam td1d_param error\n";
		break;
	case 32:	/* AK_NNA_MODEL_0X0A00001C */
		layout = LAYOUT_FLOATX2;
		err_msg = KERN_ERR "NNA_GetParam td1C_param error\n";
		break;
	case 33:	/* AK_NNA_MODEL_0X0A00001E */
		layout = LAYOUT_FLOATX2;
		break;
	case 34:	/* AK_NNA_MODEL_0X0A000020 */
		layout = LAYOUT_FLOATX2;
		err_msg = KERN_ERR "NNA_GetParam td20_param error\n";
		break;
	case 37:	/* AK_NNA_MODEL_0X0A000023 */
		layout = LAYOUT_FLOATX2;
		err_msg = KERN_ERR "NNA_GetParam td23_param error\n";
		break;
	case 38:	/* AK_NNA_MODEL_0X0A000024 */
		layout = LAYOUT_FLOATX2;
		break;
	case 39:	/* AK_NNA_MODEL_0X0A000025 */
		layout = LAYOUT_FLOATX2;
		err_msg = KERN_ERR "NNA_GetParam td25_param error\n";
		break;
	case 40:	/* AK_NNA_MODEL_0X0A000026 */
		layout = LAYOUT_FLOATX2;
		err_msg = KERN_ERR "NNA_GetParam td26_param error\n";
		break;
	case 41:	/* AK_NNA_MODEL_0X0A000027 */
		layout = LAYOUT_FLOATX2;
		err_msg = KERN_ERR "NNA_GetParam td27_param error\n";
		break;
	case 42:	/* AK_NNA_MODEL_0X0A000028 */
		layout = LAYOUT_FLOATX2;
		err_msg = KERN_ERR "NNA_GetParam td28_param error\n";
		break;
	case 43:	/* AK_NNA_MODEL_0X0A000029 */
		layout = LAYOUT_FLOATX2;
		err_msg = KERN_ERR "NNA_GetParam td29_param error\n";
		break;
	case 44:	/* AK_NNA_MODEL_0X0A00002A */
		layout = LAYOUT_FLOATX2;
		err_msg = KERN_ERR "NNA_GetParam td2A_param error\n";
		break;
	case 45:	/* AK_NNA_MODEL_0X0A00002B */
		layout = LAYOUT_FLOATX2;
		err_msg = KERN_ERR "NNA_GetParam td2B_param error\n";
		break;
	case 46:	/* AK_NNA_MODEL_0X0A00002C */
		layout = LAYOUT_FLOATX2;
		err_msg = KERN_ERR "NNA_GetParam td2C_param error\n";
		break;
	case 47:	/* AK_NNA_MODEL_0X0A00002D */
		layout = LAYOUT_FLOATX2;
		err_msg = KERN_ERR "NNA_GetParam td2D_param error\n";
		break;
	case 53:	/* AK_NNA_MODEL_0X0A000033 */
		layout = LAYOUT_FLOATX2;
		err_msg = KERN_ERR "NNA_GetParam td33_param error\n";
		break;
	default:
		return 0;
	}

	raw.words[0] = 0;
	raw.words[1] = 0;
	ret = NNA_GetParam(*(void **)((u8 *)ctx + 0x24), &raw);

	switch (layout) {
	case LAYOUT_U16X3:
		param[0] = raw.half[0];
		param[1] = raw.half[1];
		param[2] = raw.half[2];
		break;
	case LAYOUT_U16X2:
		param[0] = raw.half[0];
		param[1] = raw.half[1];
		break;
	case LAYOUT_U16:
		param[0] = raw.half[0];
		break;
	case LAYOUT_FLOATX2:
		param[0] = (int)(raw.real[0] * 1000.0f);
		param[1] = (int)(raw.real[1] * 10.0f);
		break;
	case LAYOUT_FLOAT:
		param[0] = (int)(raw.real[0] * 1000.0f);
		break;
	}

	if (ret != 0 && err_msg) {
		if (trace_level > 0)
			printk(err_msg);
		return 0x107;
	}
	return ret;
}

/*
 * IOC_NNE_RUN: runs a network on the input blobs, then gives user space the
 * output blobs, the dma-buf fd of the buffer holding each one, and the result.
 * An output VirAddr inside a buffer of the dma object list (g_bss_0000 + 0xa4)
 * is replaced by its offset in that buffer. List objects: +0 kernel address,
 * +8 size, +0xc fd, +0x18 list node.
 *
 * The function has no symbol; the name is the one its log calls pass. The
 * structs are AK_NNE_BLOB_INFO_T, AK_NNE_BLOB_VECTOR_T and AK_NNE_RUN_INFO_T of
 * the SDK's ak_npu_uapi.h. Their sizes (0x28, 0x1e4, 0x1f8) and the offsets
 * used here match the binary.
 *
 * Suspected vendor bugs, kept:
 * - the requested type is ignored, every run is AK_NNE_RUN_BPP_DM;
 * - output_fds is not initialised, so entries without a matching buffer copy
 *   kernel stack to user space;
 * - blob_cnt is not checked against the 12 array entries;
 * - both logs of memory_type always read blob 0;
 * - the list is walked without a lock.
 *
 * Uncertain: data_type and data_arrange_type are not used here, so only the
 * header names them. The meaning of list object +4 is not visible here.
 */
int ak_npu_ioctl_nne_run(unsigned long arg)
{
	struct blob_info {
		void *VirAddr;
		unsigned long PhyAddr;
		unsigned long size;
		unsigned long w;
		unsigned long h;
		unsigned long c;
		unsigned long scale;
		unsigned long data_type;
		unsigned long data_arrange_type;
		unsigned long memory_type;
	};
	struct blob_vector {
		unsigned long blob_cnt;
		struct blob_info array_blobs[12];
	};
	struct {
		void *nne_net_handle;
		struct blob_vector input_blobs;
		int type;
		struct blob_vector __user *output_blobs;
		unsigned int __user *output_fds;
		int __user *ret;
	} info;
	struct blob_vector *output_blobs;
	struct blob_info *blob;
	struct list_head *head;
	struct list_head *pos;
	unsigned int output_fds[12];
	u32 vaddr;
	u8 *obj;
	int run_ret;
	int ret;
	u32 i;

	if (trace_level > 2)
		printk(KERN_ERR "IOC_NNE_RUN\n");

	if (copy_from_user(&info, (const void __user *)arg, sizeof(info))) {
		if (trace_level > 0)
			printk(KERN_ERR "%s: IOC_NNE_RUN copy_from_user failed!",
			       "ak_npu_ioctl_nne_run");
		return -EFAULT;
	}

	output_blobs = kzalloc(sizeof(*output_blobs), GFP_KERNEL);
	if (!output_blobs) {
		if (trace_level > 0)
			printk(KERN_ERR "%s: IOC_NNE_RUN no memory\n",
			       "ak_npu_ioctl_nne_run");
		return -ENOMEM;
	}

	if (trace_level > 2)
		printk(KERN_ERR "nne_net_handle %p\n", info.nne_net_handle);
	if (trace_level > 2)
		printk(KERN_ERR "type %d\n", info.type);
	if (trace_level > 2)
		printk(KERN_ERR "input_blobs.blob_cnt %ld\n", info.input_blobs.blob_cnt);
	if (trace_level > 2)
		printk(KERN_ERR "output_blobs 0x%p\n", info.output_blobs);
	if (trace_level > 2)
		printk(KERN_ERR "ret 0x%p\n", info.ret);

	for (i = 0; i < info.input_blobs.blob_cnt; i++) {
		blob = &info.input_blobs.array_blobs[i];
		if (trace_level > 2)
			printk(KERN_ERR "input_blobs.array_blobs[%d].VirAddr 0x%p\n",
			       i, blob->VirAddr);
		if (trace_level > 2)
			printk(KERN_ERR "input_blobs.array_blobs[%d].PhyAddr 0x%lx\n",
			       i, blob->PhyAddr);
		if (trace_level > 2)
			printk(KERN_ERR "input_blobs.array_blobs[%d].size %ld\n",
			       i, blob->size);
		if (trace_level > 2)
			printk(KERN_ERR "input_blobs.array_blobs[%d].w %ld\n",
			       i, blob->w);
		if (trace_level > 2)
			printk(KERN_ERR "input_blobs.array_blobs[%d].h %ld\n",
			       i, blob->h);
		if (trace_level > 2)
			printk(KERN_ERR "input_blobs.array_blobs[%d].c %ld\n",
			       i, blob->c);
		if (trace_level > 2)
			printk(KERN_ERR "input_blobs.array_blobs[%d].scale %ld\n",
			       i, blob->scale);
		if (trace_level > 2)
			printk(KERN_ERR "input_blobs.array_blobs[%d].memory_type %ld\n",
			       i, info.input_blobs.array_blobs[0].memory_type);
	}

	info.type = 2;	/* AK_NNE_RUN_BPP_DM */
	if (!info.nne_net_handle) {
		if (trace_level > 0)
			printk(KERN_ERR "nne_net_handle is NULL!\n");
		run_ret = 0x101;
	} else {
		if (trace_level > 2)
			printk(KERN_ERR "type %d\n", info.type);
		run_ret = NNE_Run_BPP_DM(info.nne_net_handle, &info.input_blobs,
					 output_blobs);
	}

	head = (struct list_head *)(npu_state + 0xa4);
	for (i = 0; i < output_blobs->blob_cnt; i++) {
		blob = &output_blobs->array_blobs[i];
		vaddr = (u32)blob->VirAddr;
		obj = NULL;
		list_for_each(pos, head) {
			u8 *entry = (u8 *)pos - 0x18;

			if (vaddr >= *(u32 *)entry &&
			    vaddr < *(u32 *)entry + *(u32 *)(entry + 8)) {
				obj = entry;
				break;
			}
		}
		if (!obj) {
			if (trace_level > 0)
				printk(KERN_ERR "output_blobs VirAddr 0x%p not found!\n",
				       (void *)vaddr);
			continue;
		}

		if (trace_level > 2)
			printk(KERN_ERR "vaddr 0x%p pData 0x%p size %ld\n",
			       (void *)vaddr, *(void **)obj,
			       *(unsigned long *)(obj + 8));
		blob->VirAddr = (void *)(vaddr - *(u32 *)obj);
		output_fds[i] = *(u32 *)(obj + 0xc);
		if (trace_level > 2)
			printk(KERN_ERR "VirAddr 0x%p fd %d\n",
			       blob->VirAddr, output_fds[i]);
	}

	if (trace_level > 2)
		printk(KERN_ERR "output_blobs.blob_cnt %ld\n", output_blobs->blob_cnt);
	for (i = 0; i < output_blobs->blob_cnt; i++) {
		blob = &output_blobs->array_blobs[i];
		if (trace_level > 2)
			printk(KERN_ERR "output_blobs.array_blobs[%d].VirAddr 0x%p\n",
			       i, blob->VirAddr);
		if (trace_level > 2)
			printk(KERN_ERR "output_blobs.array_blobs[%d].PhyAddr 0x%lx\n",
			       i, blob->PhyAddr);
		if (trace_level > 2)
			printk(KERN_ERR "output_blobs.array_blobs[%d].size %ld\n",
			       i, blob->size);
		if (trace_level > 2)
			printk(KERN_ERR "output_blobs.array_blobs[%d].w %ld\n",
			       i, blob->w);
		if (trace_level > 2)
			printk(KERN_ERR "output_blobs.array_blobs[%d].h %ld\n",
			       i, blob->h);
		if (trace_level > 2)
			printk(KERN_ERR "output_blobs.array_blobs[%d].c %ld\n",
			       i, blob->c);
		if (trace_level > 2)
			printk(KERN_ERR "output_blobs.array_blobs[%d].scale %ld\n",
			       i, blob->scale);
		if (trace_level > 2)
			printk(KERN_ERR "output_blobs.array_blobs[%d].memory_type %ld\n",
			       i, output_blobs->array_blobs[0].memory_type);
	}

	ret = 0;
	if (copy_to_user(info.output_blobs, output_blobs, sizeof(*output_blobs))) {
		if (trace_level > 0)
			printk(KERN_ERR "%s: IOC_NNE_RUN_INTERRUPT copy_to_user failed!",
			       "ak_npu_ioctl_nne_run");
		ret = -EFAULT;
	} else if (copy_to_user(info.output_fds, output_fds, sizeof(output_fds))) {
		if (trace_level > 0)
			printk(KERN_ERR "%s: IOC_NNE_RUN_INTERRUPT copy_to_user failed!",
			       "ak_npu_ioctl_nne_run");
		ret = -EFAULT;
	} else if (put_user(run_ret, info.ret)) {
		if (trace_level > 0)
			printk(KERN_ERR "%s: IOC_NNE_RUN_INTERRUPT put_user failed!",
			       "ak_npu_ioctl_nne_run");
		ret = -EFAULT;
	}

	kfree(output_blobs);
	return ret;
}

int ak_npu_remove(struct platform_device *pdev)
{
	struct clk *clk;

	if (reset_control_assert(*(struct reset_control **)(npu_state + 0x28))) {
		if (trace_level > 0)
			printk("\0013unable to reset_control_assert\n");
	}

	udelay(1);

	if (reset_control_deassert(*(struct reset_control **)(npu_state + 0x28))) {
		if (trace_level > 0)
			printk("\0013unable to reset_control_deassert\n");
	}

	if (*(int *)(npu_state + 0x4c) > 0)
		free_irq(*(unsigned int *)(npu_state + 0x4c), npu_state);

	if (*(void **)(npu_state + 0x40))
		iounmap(*(void __iomem **)(npu_state + 0x40));

	if (*(int *)(npu_state + 4) > 0)
		free_irq(*(unsigned int *)(npu_state + 4), npu_state);

	if (*(int *)(npu_state + 8) > 0)
		free_irq(*(unsigned int *)(npu_state + 8), npu_state);

	misc_deregister(&ak_npu_miscdev);

	if (*(void **)(npu_state + 0xc))
		iounmap(*(void __iomem **)(npu_state + 0xc));

	clk = *(struct clk **)(npu_state + 0x2c);
	if (clk) {
		clk_disable(clk);
		clk_unprepare(clk);
		clk_set_rate(*(struct clk **)(npu_state + 0x2c), 0);
		clk_put(*(struct clk **)(npu_state + 0x2c));
	}

	if (*(struct reset_control **)(npu_state + 0x28))
		reset_control_put(*(struct reset_control **)(npu_state + 0x28));

	printk("\0016anyka npu remove successful\n");
	return 0;
}

irqreturn_t datamove_int_handler(int irq, void *dev_id)
{
	u8 *dev = dev_id;
	void *regs;
	u32 status;

	regs = *(void **)(dev + 0x40);
	status = *(volatile u32 *)((u8 *)regs + 0x38);
	if (trace_level > 2)
		printk("\0013datamove int 0x%x\n", status);
	if (status & 2) {
		*(volatile u32 *)((u8 *)regs + 0x38) = 2;
		*(u32 *)(dev + 0x88) = status;
		complete((struct completion *)(dev + 0x7c));
	}
	*(u32 *)(dev + 0x50) += 1;
	return IRQ_HANDLED;
}

irqreturn_t npu_int_handler(int irq, void *dev_id)
{
	u8 *dev = dev_id;
	u32 status;
	u32 val;
	u32 idx;

	status = *(u32 *)(*(u8 **)(dev + 0x38) + 0x130);
	if (trace_level > 2)
		printk("\0013bpp int 0x%x\n", status);

	if (status & 0x101) {
		if (status & 0x100)
			*(u32 *)(*(u8 **)(dev + 0x38) + 0x124) = 1;
		*(u32 *)(*(u8 **)(dev + 0x38) + 0x130) = 0x103;
		*(u32 *)(dev + 0x78) = 0x103 & status;
		complete((struct completion *)(dev + 0x6c));
	} else {
		val = *(u32 *)(*(u8 **)(dev + 0xc) + 4);
		if (trace_level > 2) {
			printk("\0013reg:%08x->val:%08x\n",
			       *(u32 *)(dev + 0x10) + 4, val);
			if (trace_level > 2)
				printk("\0013reg_group_idx=%d reg_group_total=%d\n",
				       *(u32 *)(dev + 0x94), *(u32 *)(dev + 0x90));
		}
		if ((*(u8 *)(dev + 0xc0) & 4) == 0) {
			idx = *(u32 *)(dev + 0x94);
			if (idx < *(u32 *)(dev + 0x90)) {
				*(u32 *)(dev + 0x94) = idx + 1;
				npu_write_reg_list(npu_reg_list_addr,
						  (u32 *)(*(u8 **)(dev + 0x8c) + idx * 0x28),
						  10);
			} else {
				if (trace_level > 2)
					printk("\0013release npu_process_sem reg_group_idx=%d reg_group_total=%d\n",
					       idx, *(u32 *)(dev + 0x90));
				up((struct semaphore *)(dev + 0x60));
			}
		}
	}

	*(u32 *)(dev + 0x34) += 1;
	return IRQ_HANDLED;
}

void print_hex_buf(int level, u8 *buf, u32 len)
{
	char line[54];
	u32 i;
	int pos;
	u8 byte;
	u8 nibble;

	i = 0;
	pos = 0;
	while (i != len) {
		byte = buf[i];
		nibble = byte >> 4;
		if (nibble < 10)
			line[pos] = nibble + '0';
		else
			line[pos] = nibble + 0x37;
		nibble = byte & 0xf;
		if (nibble < 10)
			line[pos + 1] = nibble + '0';
		else
			line[pos + 1] = nibble + 0x37;
		line[pos + 2] = ' ';
		i++;
		pos += 3;
		if ((i & 0xf) == 0) {
			line[pos] = '\0';
			if (trace_level >= level)
				printk("\0013%s\n", line);
			pos = 0;
		}
	}
}

/*
 * Opens an NNA channel for IOC_NNA_CREATE_CHN: checks the attributes, loads the
 * model file (or takes a model already in memory), hands it to the NNA library
 * and adds the channel to the list. If user_channel_id is already open, returns
 * that channel. The function has no symbol; the name is the one its logs pass.
 *
 * attr is AK_NNA_CHN_ATTR_T and conf is AK_NNA_CONF_INFO_T of the SDK's
 * ak_npu_uapi.h. The local structs copy them, and the case numbers are its
 * AK_NNA_MODEL_E. Returns 0 or an ERROR_NPU_* code from there: 0x101 invalid
 * argument, 0x102 out of memory, 0x103 not initialised, 0x104 read failure,
 * 0x105 handle error.
 *
 * Channel object: +0x00 copy of attr, +0x04 model address, +0x08 its physical
 * address, +0x0c its size, +0x24 nna handle, +0x28 second NNA_Load() output,
 * +0x2c raw result buffer, +0x30 list node, +0x38 bit 0 model was vmalloc()ed,
 * +0x3c user channel id, +0x40 process type.
 * g_bss_0000: +0x98 channel list, +0xa0 channel count, +0xb8 dma pool in use,
 * +0xc0 bit 1 NNA initialised.
 *
 * The stock code repeats the load body inline for each model that has no
 * loader function of its own. Here the switch picks the constants and the body
 * is written once.
 *
 * Suspected vendor bugs, kept:
 * - when the model file cannot be opened, the function returns 0 (success) and
 *   leaves *handle NULL;
 * - the file is not closed when vmalloc() fails;
 * - "model_path" logs conf as a string even in buffer mode, where it starts
 *   with a pointer;
 * - the version log calls models 16 and 21 to 25 "dt_model", because only types
 *   3 and 4 reach the test for the other two names;
 * - the "init first" test comes right after the flag is set, so it never fires;
 * - the channel list is used without a lock.
 *
 * Uncertain:
 * - The binary shows only the kmalloc cache, not the exact size. The object is
 *   65 to 96 bytes; 0x44 covers every field seen. The result buffer sizes are
 *   those nna_process_and_get_result() clears, and all fit the stock cache.
 */
int ak_nna_create_chn(void *attr, void *conf, void **handle, u32 user_channel_id)
{
	struct model_attr {
		u32 env_mode;
		u32 model_type;
		int param[3];
	};
	struct chn_attr {
		int model_num;
		struct model_attr *model_attr;
	};
	struct conf_info {
		union {
			char path[128];
			struct {
				void *pData;
				unsigned long pa;
				unsigned int size;
			} buf;
		} conf_type;
		int conf_mode;	/* 0: path, 1: buffer */
	};
	enum {
		LAYOUT_U16X3,
		LAYOUT_U16,
		LAYOUT_FLOATX2,
		LAYOUT_FLOAT,
		LAYOUT_FLOAT_UNSCALED,
	} layout = LAYOUT_U16X3;
	union {
		u16 half[4];
		float real[2];
	} param;
	struct chn_attr *chn = attr;
	struct conf_info *info = conf;
	struct model_attr *model;
	struct chn_attr *copy;
	struct list_head *head;
	struct list_head *pos;
	struct file *file;
	mm_segment_t old_fs;
	const char *load_error = NULL;
	const char *param_error = NULL;
	const char *alloc_error = NULL;
	u32 result_size = 0;
	u32 model_id = 0;
	size_t attr_size;
	loff_t file_pos;
	loff_t size;
	void *result;
	u8 *ctx;
	int ret;
	int err;

	*handle = NULL;

	if (!chn) {
		if (trace_level > 0)
			printk("\0013%s: attr is NULL\n", "ak_nna_create_chn");
		return 0x101;
	}
	model = chn->model_attr;
	if (model->env_mode > 1) {
		if (trace_level > 0)
			printk("\0013attr->env_mode         only support %d-AK_NNA_DAY_MODE or %d-AK_NNA_NIGHT_MODE,         not support %d\n",
			       0, 1, model->env_mode);
		return 0x101;
	}
	if (model->model_type > 54) {
		if (trace_level > 0)
			printk("\0013model_type not support should be [0 %d]", 53);
		return 0x101;
	}
	if (nna_check_model_param(model->model_type, (u32 *)model->param) != 0) {
		if (trace_level > 0)
			printk("\0013model param check failed\n");
		return 0x101;
	}
	if (!info) {
		if (trace_level > 0)
			printk("\0013%s: conf_info is NULL\n", "ak_nna_create_chn");
		return 0x101;
	}
	if (info->conf_mode == 0) {
		/* Never true: the stock code tests it again here. */
		if (!conf) {
			if (trace_level > 0)
				printk("\0013The path of model conf is NULL\n");
			return 0x101;
		}
	} else if (info->conf_mode == 1) {
		if (!info->conf_type.buf.pData) {
			if (trace_level > 0)
				printk("\0013conf->conf_type.conf_buf is NULL\n");
			return 0x101;
		}
	} else {
		if (trace_level > 0)
			printk("\0013param conf->conf_mode = %d, it must be in range [0-1]\n",
			       info->conf_mode);
		return 0x101;
	}

	if (!(npu_state[0xc0] & 2)) {
		if (trace_level > 1)
			printk("\0013nna_version %s\n", NNA_GetLibVersion());
		if (trace_level > 1)
			printk("\0013nne_version %s\n", NNE_Get_Lib_Version());
		npu_state[0xc0] |= 2;
	}
	if (!(npu_state[0xc0] & 2)) {
		if (trace_level > 0)
			printk("\0013%s: This module should be init first\n",
			       "ak_nna_create_chn");
		return 0x103;
	}

	head = (struct list_head *)(npu_state + 0x98);
	list_for_each(pos, head) {
		ctx = (u8 *)pos - 0x30;
		if (*(u32 *)(ctx + 0x3c) == user_channel_id) {
			*handle = ctx;
			return 0;
		}
	}

	ctx = kzalloc(0x44, GFP_KERNEL);
	if (!ctx) {
		if (trace_level > 0)
			printk("\0013%s: alloc nna_channel failed\n",
			       "ak_nna_create_chn");
		err = 0x102;
		goto fail;
	}

	if (chn->model_num)
		attr_size = chn->model_num * sizeof(struct model_attr);
	else
		attr_size = sizeof(struct model_attr);
	copy = kmalloc(sizeof(*copy) + attr_size, GFP_KERNEL);
	*(struct chn_attr **)ctx = copy;
	if (!copy) {
		if (trace_level > 0)
			printk("\0013%s: alloc failed\n", "ak_nna_create_chn");
		err = 0x102;
		goto fail;
	}
	memcpy(copy, chn, sizeof(*copy));
	copy->model_attr = (struct model_attr *)(copy + 1);
	memcpy(copy->model_attr, chn->model_attr, attr_size);

	if (info->conf_mode == 0) {
		file_pos = 0;
		if (trace_level > 2)
			printk("\0013load model from %s\n", info->conf_type.path);
		file = filp_open(info->conf_type.path, O_RDONLY, 0);
		if (IS_ERR_OR_NULL(file)) {
			if (trace_level > 0)
				printk("\0013%s: open file %s failed(%ld)!\n",
				       "ak_nna_create_chn", info->conf_type.path,
				       (long)file);
			err = 0;
			goto fail;
		}
		size = file_inode(file)->i_size;
		*(u32 *)(ctx + 0xc) = size;
		if (trace_level > 2)
			printk("\0013file size %lld\n", size);
		*(void **)(ctx + 4) = vmalloc(*(u32 *)(ctx + 0xc));
		if (!*(void **)(ctx + 4)) {
			if (trace_level > 0)
				printk("\0013%s: ALLOC FAILED!\n",
				       "ak_nna_create_chn");
			err = 0x102;
			goto fail;
		}

		ret = 0;	/* not set in stock; an empty file fails in vmalloc() */
		old_fs = get_fs();
		set_fs(KERNEL_DS);
		while (file_pos < size) {
			ret = __vfs_read(file,
					 (char __user *)(*(u8 **)(ctx + 4) +
							 (u32)file_pos),
					 (u32)size - (u32)file_pos, &file_pos);
			if (ret < 0) {
				if (trace_level > 0)
					printk("\0013%s: read file failed(%d)!\n",
					       "ak_nna_create_chn", ret);
				break;
			}
			if (ret == 0)
				break;
		}
		set_fs(old_fs);
		filp_close(file, NULL);
		if (ret < 0) {
			err = 0x104;
			goto fail;
		}
		if (trace_level > 2)
			print_hex_buf(3, *(u8 **)(ctx + 4),
					  size > 512 ? 512 : (u32)size);
		ctx[0x38] |= 1;
	} else {
		*(u32 *)(ctx + 0xc) = info->conf_type.buf.size;
		*(void **)(ctx + 4) = info->conf_type.buf.pData;
		*(unsigned long *)(ctx + 8) = info->conf_type.buf.pa;
		ctx[0x38] &= ~1;
	}
	*(u32 *)(ctx + 0x3c) = user_channel_id;

	model = copy->model_attr;
	err = -1;
	switch (model->model_type) {
	case 0:
		err = nna_load_and_set_param_hd_180p(ctx);
		break;
	case 1:
		err = nna_load_and_set_param_hd_360p(ctx);
		break;
	case 2:
		err = nna_load_and_set_param_face_dt_180p(ctx);
		break;
	case 3:
		err = nna_load_and_set_param_face_recognize(ctx);
		break;
	case 4:
		err = nna_load_and_set_param_fas(ctx);
		break;
	case 5:
		err = nna_load_and_set_param_0A000008(ctx);
		break;
	case 6:
		err = nna_load_and_set_param_0A000009(ctx);
		break;
	case 7:
		err = nna_load_and_set_param_0A00000A(ctx);
		break;
	case 8:
		err = nna_load_and_set_param_0A00000B(ctx);
		break;
	case 9:
		err = nna_load_and_set_param_0A00000C(ctx);
		break;
	case 10:
		err = nna_load_and_set_param_0A00000D(ctx);
		break;
	case 11:
		err = nna_load_and_set_param_0A00000E(ctx);
		break;
	case 12:
		err = nna_load_and_set_param_0A00000F(ctx);
		break;
	case 13:
		err = nna_load_and_set_param_0A000010(ctx);
		break;
	case 14:
		err = nna_load_and_set_param_0A000011(ctx);
		break;
	case 15:
		err = nna_load_and_set_param_0A000007(ctx);
		break;
	case 16:
		model_id = 0x0a010002;
		layout = LAYOUT_FLOAT;
		result_size = 0x8;
		load_error = "\0013Load MODEL_0X0A010002 model file failed!\n";
		param_error = "\0013NNA_SetParam MODEL_0X0A010002 error\n";
		alloc_error = "\0013ALLOC MEM MODEL_0X0A010002 FAILED.\n";
		break;
	case 17:
		err = nna_load_and_set_param_0A000012(ctx);
		break;
	case 18:
		err = nna_load_and_set_param_0A000013(ctx);
		break;
	case 19:
		err = nna_load_and_set_param_0A000014(ctx);
		break;
	case 20:
		model_id = 0x0a000015;
		layout = LAYOUT_U16X3;
		result_size = 0x194;
		load_error = "\0013Load MODEL_0X0A000015 model file failed!\n";
		param_error = "\0013NNA_SetParam MODEL_0X0A000015 error\n";
		alloc_error = "\0013ALLOC MEM MODEL_0X0A000015 FAILED.\n";
		break;
	case 21:
		model_id = 0x0a010003;
		layout = LAYOUT_FLOAT;
		result_size = 0x8;
		load_error = "\0013Load MODEL_0X0A010003 model file failed!\n";
		param_error = "\0013NNA_SetParam MODEL_0X0A010003 error\n";
		alloc_error = "\0013ALLOC MEM MODEL_0X0A010003 FAILED.\n";
		break;
	case 22:
		model_id = 0x0a020002;
		layout = LAYOUT_U16;
		result_size = 0x3ea;
		load_error = "\0013Load NNA_MODEL_0A020002 Face recognize model file failed!\n";
		param_error = "\0013NNA_MODEL_0A020002 Face recognize NNA_SetParam error\n";
		alloc_error = "\0013ALLOC MEM FAILED.\n";
		break;
	case 23:
		model_id = 0x0a010004;
		layout = LAYOUT_FLOAT;
		result_size = 0x44;
		load_error = "\0013Load MODEL_0X0A010004 model file failed!\n";
		param_error = "\0013NNA_SetParam MODEL_0X0A010004 error\n";
		alloc_error = "\0013ALLOC MEM MODEL_0X0A010004 FAILED.\n";
		break;
	case 24:
		model_id = 0x0a010005;
		layout = LAYOUT_FLOAT_UNSCALED;
		result_size = 0x8;
		load_error = "\0013Load NNA_MODEL_0A010005 file failed!\n";
		param_error = "\0013NNA_MODEL_0A010005 NNA_SetParam error\n";
		alloc_error = "\0013ALLOC MEM FAILED.\n";
		break;
	case 25:
		model_id = 0x0a010006;
		layout = LAYOUT_FLOAT_UNSCALED;
		result_size = 0x8;
		load_error = "\0013Load NNA_MODEL_0A010006 file failed!\n";
		param_error = "\0013NNA_MODEL_0A010006 NNA_SetParam error\n";
		alloc_error = "\0013ALLOC MEM FAILED.\n";
		break;
	case 26:
		model_id = 0x0a000016;
		layout = LAYOUT_FLOATX2;
		result_size = 0xe14;
		load_error = "\0013Load MODEL_0X0A000016 model file failed!\n";
		param_error = "\0013NNA_SetParam MODEL_0X0A000016 error\n";
		alloc_error = "\0013ALLOC MEM MODEL_0X0A000016 FAILED.\n";
		break;
	case 27:
		model_id = 0x0a000017;
		layout = LAYOUT_U16X3;
		result_size = 0xfa4;
		load_error = "\0013Load MODEL_0X0A000017 model file failed!\n";
		param_error = "\0013NNA_SetParam MODEL_0X0A000017 error\n";
		alloc_error = "\0013ALLOC MEM MODEL_0X0A000017 FAILED.\n";
		break;
	case 28:
		model_id = 0x0a000018;
		layout = LAYOUT_FLOATX2;
		result_size = 0xe14;
		load_error = "\0013Load NNA_MODEL_0A000018 model file failed!\n";
		param_error = "\0013NNA_SetParam NNA_MODEL_0A000018 error\n";
		alloc_error = "\0013ALLOC MEM NNA_MODEL_0A000018 FAILED.\n";
		break;
	case 31:
		model_id = 0x0a00001d;
		layout = LAYOUT_FLOATX2;
		result_size = 0x4b4;
		load_error = "\0013Load NNA_MODEL_0A00001D model file failed! error num :%d\n";
		param_error = "\0013NNA_SetParam NNA_MODEL_0A00001D error\n";
		alloc_error = "\0013ALLOC MEM NNA_MODEL_0A00001D FAILED.\n";
		break;
	case 32:
		model_id = 0x0a00001c;
		layout = LAYOUT_FLOATX2;
		result_size = 0x4b4;
		load_error = "\0013Load MODEL_0X0A00001C model file failed!\n";
		param_error = "\0013NNA_SetParam MODEL_0X0A00001C error\n";
		alloc_error = "\0013ALLOC MEM MODEL_0X0A00001C FAILED.\n";
		break;
	case 33:
		model_id = 0x0a00001e;
		layout = LAYOUT_FLOATX2;
		result_size = 0x4b4;
		load_error = "\0013Load MODEL_0X0A00001E model file failed!\n";
		param_error = "\0013NNA_SetParam MODEL_0X0A00001E error\n";
		alloc_error = "\0013ALLOC MEM MODEL_0X0A00001E FAILED.\n";
		break;
	case 34:
		model_id = 0x0a000020;
		layout = LAYOUT_FLOATX2;
		result_size = 0x4b4;
		load_error = "\0013Load MODEL_0X0A000020 model file failed!\n";
		param_error = "\0013NNA_SetParam MODEL_0X0A000020 error\n";
		alloc_error = "\0013ALLOC MEM MODEL_0X0A000020 FAILED.\n";
		break;
	case 37:
		model_id = 0x0a000023;
		layout = LAYOUT_FLOATX2;
		result_size = 0x4b4;
		load_error = "\0013Load MODEL_0X0A000023 model file failed!\n";
		param_error = "\0013NNA_SetParam MODEL_0X0A000023 error\n";
		alloc_error = "\0013ALLOC MEM MODEL_0X0A000023 FAILED.\n";
		break;
	case 38:
		model_id = 0x0a000024;
		layout = LAYOUT_FLOATX2;
		result_size = 0x4b4;
		load_error = "\0013Load NNA_MODEL_0A000024 model file failed!\n";
		param_error = "\0013NNA_SetParam NNA_MODEL_0A000024 error\n";
		alloc_error = "\0013ALLOC MEM NNA_MODEL_0A000024 FAILED.\n";
		break;
	case 39:
		model_id = 0x0a000025;
		layout = LAYOUT_FLOATX2;
		result_size = 0x4b4;
		load_error = "\0013Load MODEL_0X0A000025 model file failed!\n";
		param_error = "\0013NNA_SetParam MODEL_0X0A000025 error\n";
		alloc_error = "\0013ALLOC MEM MODEL_0X0A000025 FAILED.\n";
		break;
	case 40:
		model_id = 0x0a000026;
		layout = LAYOUT_FLOATX2;
		result_size = 0x4b4;
		load_error = "\0013Load MODEL_0X0A000026 model file failed!\n";
		param_error = "\0013NNA_SetParam MODEL_0X0A000026 error\n";
		alloc_error = "\0013ALLOC MEM MODEL_0X0A000026 FAILED.\n";
		break;
	case 41:
		model_id = 0x0a000027;
		layout = LAYOUT_FLOATX2;
		result_size = 0x4b4;
		load_error = "\0013Load MODEL_0X0A000027 model file failed!\n";
		param_error = "\0013NNA_SetParam MODEL_0X0A000027 error\n";
		alloc_error = "\0013ALLOC MEM MODEL_0X0A000027 FAILED.\n";
		break;
	case 42:
		model_id = 0x0a000028;
		layout = LAYOUT_FLOATX2;
		result_size = 0x4b4;
		load_error = "\0013Load MODEL_0X0A000028 model file failed!\n";
		param_error = "\0013NNA_SetParam MODEL_0X0A000028 error\n";
		alloc_error = "\0013ALLOC MEM MODEL_0X0A000028 FAILED.\n";
		break;
	case 43:
		model_id = 0x0a000029;
		layout = LAYOUT_FLOATX2;
		result_size = 0x4b4;
		load_error = "\0013Load MODEL_0X0A000029 model file failed!\n";
		param_error = "\0013NNA_SetParam MODEL_0X0A000029 error\n";
		alloc_error = "\0013ALLOC MEM MODEL_0X0A000029 FAILED.\n";
		break;
	case 44:
		model_id = 0x0a00002a;
		layout = LAYOUT_FLOATX2;
		result_size = 0x4b4;
		load_error = "\0013Load MODEL_0X0A00002A model file failed!\n";
		param_error = "\0013NNA_SetParam MODEL_0X0A00002A error\n";
		alloc_error = "\0013ALLOC MEM MODEL_0X0A00002A FAILED.\n";
		break;
	case 45:
		model_id = 0x0a00002b;
		layout = LAYOUT_FLOATX2;
		result_size = 0x4b4;
		load_error = "\0013Load MODEL_0X0A00002B model file failed!\n";
		param_error = "\0013NNA_SetParam MODEL_0X0A00002B error\n";
		alloc_error = "\0013ALLOC MEM MODEL_0X0A00002B FAILED.\n";
		break;
	case 46:
		model_id = 0x0a00002c;
		layout = LAYOUT_FLOATX2;
		result_size = 0x4b4;
		load_error = "\0013Load MODEL_0X0A00002C model file failed!\n";
		param_error = "\0013NNA_SetParam MODEL_0X0A00002C error\n";
		alloc_error = "\0013ALLOC MEM MODEL_0X0A00002C FAILED.\n";
		break;
	case 47:
		model_id = 0x0a00002d;
		layout = LAYOUT_FLOATX2;
		result_size = 0x4b4;
		load_error = "\0013Load MODEL_0X0A00002D model file failed!\n";
		param_error = "\0013NNA_SetParam MODEL_0X0A00002D error\n";
		alloc_error = "\0013ALLOC MEM MODEL_0X0A00002D FAILED.\n";
		break;
	case 53:
		model_id = 0x0a000033;
		layout = LAYOUT_FLOATX2;
		result_size = 0x4b4;
		load_error = "\0013Load MODEL_0X0A000033 model file failed!\n";
		param_error = "\0013NNA_SetParam MODEL_0X0A000033 error\n";
		alloc_error = "\0013ALLOC MEM MODEL_0X0A000033 FAILED.\n";
		break;
	}

	if (model_id) {
		if (*(int *)(npu_state + 0xb8) == 1)
			ret = NNA_Load_DynamicMemory(model_id, *(void **)(ctx + 4),
						     *(int *)(ctx + 0xc),
						     (void **)(ctx + 0x24),
						     (void **)(ctx + 0x28));
		else
			ret = NNA_Load(model_id, *(void **)(ctx + 4),
				       *(int *)(ctx + 0xc),
				       (void **)(ctx + 0x24),
				       (void **)(ctx + 0x28));
		if (ret != 0) {
			/* Only the message of model 31 prints ret. */
			if (trace_level > 0)
				printk(load_error, ret);
			err = 0x105;
			goto loaded;
		}

		switch (layout) {
		case LAYOUT_U16X3:
			param.half[0] = model->param[0];
			param.half[1] = model->param[1];
			param.half[2] = model->param[2];
			break;
		case LAYOUT_U16:
			param.half[0] = model->param[0];
			break;
		case LAYOUT_FLOATX2:
			param.real[0] = (float)model->param[0] / 1000.0f;
			param.real[1] = (float)model->param[1] / 10.0f;
			break;
		case LAYOUT_FLOAT:
			param.real[0] = (float)model->param[0] / 1000.0f;
			break;
		case LAYOUT_FLOAT_UNSCALED:
			param.real[0] = (float)model->param[0];
			break;
		}
		ret = NNA_SetParam(*(void **)(ctx + 0x24), &param);
		if (ret != 0) {
			if (trace_level > 0)
				printk(param_error);
			if (*(int *)(npu_state + 0xb8) == 1)
				NNA_DeLoad_DynamicMemory(*(u8 **)(ctx + 0x24));
			else
				NNA_DeLoad(*(void **)(ctx + 0x24));
			err = 0x105;
			goto loaded;
		}

		/* stock: a constant size per model, so kmem_cache_alloc() */
		result = kzalloc(result_size, GFP_KERNEL);
		if (!result) {
			if (trace_level > 0)
				printk(alloc_error);
			err = 0x102;
			goto loaded;
		}
		*(void **)(ctx + 0x2c) = result;
		err = 0;
	}

loaded:
	if (err != 0) {
		if (trace_level > 0)
			printk("\0013nna_load_and_set_param failed!\n");
		err = 0x105;
		goto fail;
	}

	list_add_tail((struct list_head *)(ctx + 0x30), head);
	*handle = ctx;
	*(int *)(npu_state + 0xa0) += 1;
	if (*(void **)(ctx + 4) && info->conf_mode == 0) {
		vfree(*(void **)(ctx + 4));
		*(void **)(ctx + 4) = NULL;
		*(u32 *)(ctx + 0xc) = 0;
		ctx[0x38] &= ~1;
	}

	{
		char line[64] = { 0 };
		u32 type;

		memset(line, 0, sizeof(line));
		snprintf(line, sizeof(line), "model_path=%s", info->conf_type.path);
		if (trace_level > 2)
			printk("\0013%s\n", line);

		memset(line, 0, sizeof(line));
		type = copy->model_attr->model_type;
		if (type == 3)
			snprintf(line, sizeof(line), "re_model version=%s",
				 NNA_GetModelVersion(*(void **)(ctx + 0x24)));
		else if (type == 4)
			snprintf(line, sizeof(line), "fas_model version=%s",
				 NNA_GetModelVersion(*(void **)(ctx + 0x24)));
		else
			snprintf(line, sizeof(line), "dt_model version=%s",
				 NNA_GetModelVersion(*(void **)(ctx + 0x24)));
		if (trace_level > 2)
			printk("\0013%s\n", line);

		memset(line, 0, sizeof(line));
		snprintf(line, sizeof(line), "env_mode=%d",
			 copy->model_attr->env_mode);
		if (trace_level > 2)
			printk("\0013%s\n", line);

		memset(line, 0, sizeof(line));
		snprintf(line, sizeof(line), "model_type=%d",
			 copy->model_attr->model_type);
		if (trace_level > 2)
			printk("\0013%s\n", line);

		type = copy->model_attr->model_type;
		if (type == 3 || type == 16 || type == 22 || type == 23) {
			memset(line, 0, sizeof(line));
			snprintf(line, sizeof(line), "cos_distance_thres=%d",
				 copy->model_attr->param[0]);
			if (trace_level > 2)
				printk("\0013%s\n", line);
		} else if (type == 4 || type == 21 || type == 24 || type == 25) {
			memset(line, 0, sizeof(line));
			snprintf(line, sizeof(line), "confidence_thres=%d",
				 copy->model_attr->param[0]);
			if (trace_level > 2)
				printk("\0013%s\n", line);
		} else {
			memset(line, 0, sizeof(line));
			snprintf(line, sizeof(line), "target_type=%d",
				 copy->model_attr->param[2]);
			if (trace_level > 2)
				printk("\0013%s\n", line);

			memset(line, 0, sizeof(line));
			snprintf(line, sizeof(line), "classify_thres=%d",
				 copy->model_attr->param[0]);
			if (trace_level > 2)
				printk("\0013%s\n", line);

			memset(line, 0, sizeof(line));
			snprintf(line, sizeof(line), "iou_thres=%d",
				 copy->model_attr->param[1]);
			if (trace_level > 2)
				printk("\0013%s\n", line);
		}
	}
	return 0;

fail:
	if (ctx) {
		if (*(void **)(ctx + 4) && info->conf_mode == 0) {
			vfree(*(void **)(ctx + 4));
			*(void **)(ctx + 4) = NULL;
			*(u32 *)(ctx + 0xc) = 0;
		}
		if (*(void **)ctx) {
			kfree(*(void **)ctx);
			*(void **)ctx = NULL;
		}
		if (*(void **)(ctx + 0x2c)) {
			kfree(*(void **)(ctx + 0x2c));
			*(void **)(ctx + 0x2c) = NULL;
		}
		kfree(ctx);
	}
	if (*(int *)(npu_state + 0xa0) == 0)
		ak_nna_deinit();
	return err;
}

int fclose(void *stream)
{
	if (trace_level > 0)
		printk("\0013%s not supported!\n", "fclose");
	return 0;
}

long ftell(void *stream)
{
	if (trace_level > 0)
		printk("\0013%s not supported!\n", "ftell");
	return 0;
}

void *fopen(const char *filename, const char *modes)
{
	if (trace_level > 0)
		printk("\0013%s not supported!\n", "fopen");
	return NULL;
}

size_t fread(void *ptr, size_t size, size_t n, void *stream)
{
	if (trace_level > 0)
		printk("\0013%s not supported!\n", "fread");
	return 0;
}

int fseek(void *stream, long offset, int whence)
{
	if (trace_level > 0)
		printk("\0013%s not supported!\n", "fseek");
	return 0;
}

int printf(const char *format, ...)
{
	if (trace_level > 0)
		printk("\0013%s not supported!\n", "printf");
	return 0;
}

int raise(int sig)
{
	if (trace_level > 0)
		printk("\0013%s not supported!\n", "raise");
	return 0;
}

int npu_dma_init(struct ion_client **client)
{
	struct ion_device *idev;
	struct ion_client *c;

	idev = ak_ion_get_idev();
	if (!idev) {
		if (trace_level > 0)
			printk("\0013ak_ion_get_idev failed(%ld)!\n", 0L);
		return -EINVAL;
	}
	c = ion_client_create(idev, "NPU");
	*client = c;
	if (!IS_ERR_OR_NULL(c))
		return 0;
	if (trace_level > 0)
		printk("\0013ion_client_create failed(%ld)!\n", (long)c);
	return -EINVAL;
}

void npu_dma_deinit(struct ion_client **client)
{
	if (!*client)
		return;
	if (IS_ERR(*client))
		return;
	ion_client_destroy(*client);
	*client = NULL;
}

int ak_npu_deinit(void)
{
	int ret;

	if (*(u8 *)(npu_state + 0xc0) & 1) {
		if (*(int *)(npu_state + 0xa0) != 0) {
			if (trace_level > 0)
				printk("\0013NPU is currently in use, nna chn is not 0, cannot deinit.\n");
			return -1;
		}
		if (*(int *)(npu_state + 0xb4) != 0) {
			if (trace_level > 0)
				printk("\0013NPU is currently in use, nne chn is not 0, cannot deinit.\n");
			return -1;
		}
		mutex_lock((struct mutex *)(npu_state + 0x18));
		ret = NNE_DeInit();
		if (ret != 0) {
			mutex_unlock((struct mutex *)(npu_state + 0x18));
			if (trace_level > 0)
				printk("\0013%s: NNE_DeInit error\n", "ak_npu_deinit");
			return -1;
		}
		npu_dma_deinit((struct ion_client **)(npu_state + 0x24));
		*(u8 *)(npu_state + 0xc0) &= ~1;
		mutex_unlock((struct mutex *)(npu_state + 0x18));
		return 0;
	}

	if (*(int *)(npu_state + 0xa0) != 0) {
		if (trace_level > 0)
			printk("\0013NPU is currently in use, nna chn is not 0, cannot deinit.\n");
		return -1;
	}
	if (*(int *)(npu_state + 0xb4) != 0) {
		if (trace_level > 0)
			printk("\0013NPU is currently in use, nne chn is not 0, cannot deinit.\n");
		return -1;
	}
	if (trace_level > 0)
		printk("\0013npu is already deinit\n");
	return 0;
}

int ak_npu_release(struct inode *inode, struct file *file)
{
	u8 *priv;
	struct list_head *head;
	struct list_head *pos;
	struct list_head *next;

	(void)inode;
	/* stock: ak_mi_file_get_private_data() */
	priv = file->private_data;
	*(int *)priv -= 1;
	if (trace_level > 2)
		printk("\0013%s refcount %d\n", "ak_npu_release", *(int *)priv);
	if (*(int *)priv == 0) {
		if (*(int *)(priv + 0xb8) != 0) {
			npu_dma_pool_destroy();
			*(int *)(priv + 0xb8) = 0;
		}
		ak_nna_deinit();
		head = (struct list_head *)(npu_state + 0xac);
		pos = head->next;
		next = pos->next;
		while (pos != head) {
			ak_nne_destroy_ch(*(u8 **)((u8 *)pos - 4));
			pos = next;
			next = pos->next;
		}
		if (*(u8 *)(priv + 0xc0) & 1)
			ak_npu_deinit();
	}
	return 0;
}

int npu_add_dma_object_list(void *obj)
{
	if (obj) {
		list_add_tail((struct list_head *)((u8 *)obj + 0x18),
			      (struct list_head *)(npu_state + 0xa4));
		return 0;
	}
	if (trace_level > 0)
		printk("\0013%s: npu_add_dma_object_list: obj is NULL\n",
		       "npu_add_dma_object_list");
	return -EINVAL;
}

void npu_del_dma_object_list(void *obj)
{
	u32 *next;
	u32 *prev;

	if (obj) {
		next = *(u32 **)((u8 *)obj + 0x1c);
		prev = *(u32 **)((u8 *)obj + 0x18);
		*(u32 **)((u8 *)prev + 4) = next;
		*next = (u32)prev;
		*(u32 *)((u8 *)obj + 0x18) = 0x100;
		*(u32 *)((u8 *)obj + 0x1c) = 0x200;
		return;
	}
	if (trace_level > 0)
		printk("\0013%s: npu_del_dma_object_list: obj is NULL\n",
		       "npu_del_dma_object_list");
}

void ak_npu_reset_hw(void)
{
	if (reset_control_assert(*(struct reset_control **)(npu_state + 0x28))) {
		if (trace_level > 0)
			printk("\0013unable to reset_control_assert\n");
		return;
	}

	udelay(1);

	if (reset_control_deassert(*(struct reset_control **)(npu_state + 0x28))) {
		if (trace_level > 0)
			printk("\0013unable to reset_control_deassert\n");
	}

	*(u32 *)(*(u8 **)(npu_state + 0x38) + 0x138) = 0x101;
	*(u32 *)(*(u8 **)(npu_state + 0x38) + 0x130) = 0x103;
	*(u32 *)(*(u8 **)(npu_state + 0x40) + 0x3c) = 2;
	*(u32 *)(*(u8 **)(npu_state + 0x40) + 0x38) = 0xf;
}

static int ak_npu_init(void)
{
	u32 cb[20];
	int ret;

	if (npu_state[0xc0] & 1) {
		if (trace_level > 0)
			printk("\0013%s: npu is already in work\n", "ak_npu_init");
		return 0;
	}

	mutex_lock((struct mutex *)(npu_state + 0x18));
	if (*(struct ion_client **)(npu_state + 0x24)) {
		if (trace_level > 0)
			printk("\0013%s: npu_info.client not empty!\n",
			       "ak_npu_init");
	}
	ret = npu_dma_init((struct ion_client **)(npu_state + 0x24));
	if (ret != 0) {
		mutex_unlock((struct mutex *)(npu_state + 0x18));
		if (trace_level > 0)
			printk("\0013%s: npu_dma_init failed(%d)!\n",
			       "ak_npu_init", ret);
		return -1;
	}

	cb[0] = (u32)npu_cb_printf;
	cb[1] = (u32)npu_cb_malloc;
	cb[2] = (u32)npu_cb_free;
	cb[3] = (u32)npu_cb_read_reg;
	cb[4] = (u32)npu_cb_write_reg_array;
	cb[5] = (u32)npu_cb_dma_alloc;
	cb[6] = (u32)npu_cb_dma_free;
	cb[7] = (u32)npu_cb_flush_dcache;
	cb[8] = (u32)npu_cb_timer_start;
	cb[9] = (u32)npu_cb_timer_finish;
	cb[10] = (u32)npu_cb_begin_cpu_access;
	cb[11] = (u32)npu_cb_end_cpu_access;
	cb[12] = (u32)npu_cb_mutex_create;
	cb[13] = (u32)npu_cb_mutex_delete;
	cb[14] = (u32)npu_cb_mutex_lock;
	cb[15] = (u32)npu_cb_mutex_unlock;
	cb[16] = (u32)npu_cb_hw_proc;
	cb[17] = (u32)npu_cb_bpp_status;
	cb[18] = (u32)npu_cb_dm_status;
	cb[19] = (u32)npu_cb_get_chipid;
	ret = NNE_Init(cb);
	if (ret != 0) {
		if (trace_level > 0)
			printk("\0013%s: NNE_Init error\n", "ak_npu_init");
		ret = -1;
	} else {
		npu_state[0xc0] |= 1;
	}
	mutex_unlock((struct mutex *)(npu_state + 0x18));
	return ret;
}

static struct npu_create_chn_info *alloc_nna_create_chn_info(unsigned long arg)
{
	struct npu_create_chn_info *info;
	struct npu_model_attr *model_attr;
	size_t size;

	info = kzalloc(sizeof(*info), GFP_KERNEL);
	if (!info) {
		if (trace_level > 0)
			printk("\0013%s: alloc AK_NNA_CREATE_CHN_INFO_T failed!",
			       "alloc_nna_create_chn_info");
		return NULL;
	}
	if (copy_from_user(info, (const void __user *)arg, sizeof(*info))) {
		if (trace_level > 0)
			printk("\0013%s: copy_from_user AK_NNA_CREATE_CHN_INFO_T failed!",
			       "alloc_nna_create_chn_info");
		kfree(info);
		return NULL;
	}
	if (trace_level > 2)
		printk("\0013conf_info.conf_type.conf %s\n",
		       info->conf_info.conf_type.conf);
	if (trace_level > 2)
		printk("\0013conf_info.conf_mode %d\n", info->conf_info.conf_mode);
	if (trace_level > 2)
		printk("\0013attr.model_num %d\n", info->attr.model_num);
	if (trace_level > 2)
		printk("\0013attr.model_attr 0x%p\n", info->attr.model_attr);
	if (trace_level > 2)
		printk("\0013ret 0x%p\n", info->ret);
	if (trace_level > 2)
		printk("\0013npu_handle 0x%p\n", info->npu_handle);
	if (trace_level > 2)
		printk("\0013nna_handle 0x%p\n", info->nna_handle);
	if (trace_level > 2)
		printk("\0013channel_id 0x%p\n", info->channel_id);
	if (trace_level > 2)
		printk("\0013user_channel_id %d\n", info->user_channel_id);

	size = info->attr.model_num * sizeof(*model_attr);
	model_attr = kzalloc(size, GFP_KERNEL);
	if (!model_attr) {
		if (trace_level > 0)
			printk("\0013%s: alloc %d*AK_NNA_MODEL_ATTR_T failed!",
			       "alloc_nna_create_chn_info", info->attr.model_num);
		kfree(info);
		return NULL;
	}
	/* The request still holds the user pointer to the attributes. */
	if (copy_from_user(model_attr,
			   (const void __user *)info->attr.model_attr, size)) {
		if (trace_level > 0)
			printk("\0013%s: copy_from_user AK_NNA_MODEL_ATTR_T failed!",
			       "alloc_nna_create_chn_info");
		kfree(model_attr);
		kfree(info);
		return NULL;
	}
	info->attr.model_attr = model_attr;
	if (trace_level > 2)
		printk("\0013attr.model_attr.env_mode %d\n", model_attr->env_mode);
	if (trace_level > 2)
		printk("\0013attr.model_attr.model_type %d\n",
		       model_attr->model_type);
	if (trace_level > 2)
		printk("\0013attr.model_attr.model_param.param.hd_param.classify_threshold %d\n",
		       model_attr->param[0]);
	if (trace_level > 2)
		printk("\0013attr.model_attr.model_param.param.hd_param.IoU_threshold %d\n",
		       model_attr->param[1]);
	return info;
}

static long ak_npu_ioctl_create_chn(unsigned long arg)
{
	struct npu_create_chn_info *info;
	void *handle;
	long ret = 0;
	int err;

	info = alloc_nna_create_chn_info(arg);
	if (info) {
		err = ak_nna_create_chn(&info->attr, &info->conf_info, &handle,
					info->user_channel_id);
		if (put_user((void __user *)handle, info->npu_handle) ||
		    put_user(err, info->ret)) {
			if (trace_level > 0)
				printk("\0013%s: IOC_NNA_CREATE_CHN put_user failed!",
				       "ak_npu_ioctl_create_chn");
			ret = -EFAULT;
		}
	}
	/* Stock reads info here even when it is NULL. */
	if (info->attr.model_attr)
		kfree(info->attr.model_attr);
	kfree(info);
	return ret;
}

static long npu_ioctl_destroy_chn(unsigned long arg)
{
	struct {
		void *npu_handle;
		int __user *ret;
	} info;
	int err;

	if (copy_from_user(&info, (const void __user *)arg, sizeof(info))) {
		if (trace_level > 0)
			printk("\0013%s: IOC_NNA_DESTROY_CHN copy_from_user failed!",
			       "ak_npu_ioctl");
		return -EFAULT;
	}
	if (!info.npu_handle) {
		if (trace_level > 0)
			printk("\0013npu_handle is NULL!\n");
		err = 0x101;
	} else if (!(npu_state[0xc0] & 2)) {
		if (trace_level > 0)
			printk("\0013This module should be init first\n");
		err = 0x103;
	} else {
		ak_nna_destroy_chn(info.npu_handle);
		if (*(int *)(npu_state + 0xa0) == 0)
			ak_nna_deinit();
		err = 0;
	}
	if (put_user(err, info.ret)) {
		if (trace_level > 0)
			printk("\0013%s: IOC_NNA_DESTROY_CHN put_user failed!",
			       "ak_npu_ioctl");
		return -EFAULT;
	}
	return 0;
}

static long ak_npu_ioctl_nna_process(unsigned long arg)
{
	struct {
		void *npu_handle;
		struct {
			int model_index;
			int img_type;
			int width;
			int height;
			int left;
			int top;
			int pos_width;
			int pos_height;
			unsigned long phy_addr;
			void *vir_addr;
			unsigned int fd;
		} input;
		int type;
		void __user *output;
		int __user *ret;
	} info;
	u32 *output;
	long ret;
	int err;

	if (copy_from_user(&info, (const void __user *)arg, sizeof(info))) {
		if (trace_level > 0)
			printk("\0013%s: IOC_NNA_PROCESS copy_from_user failed!",
			       "ak_npu_ioctl_nna_process");
		return -EFAULT;
	}
	output = kmalloc(0x12cc, GFP_KERNEL);	/* AK_NNA_OUTPUT_T */
	if (!output) {
		if (trace_level > 0)
			printk("\0013%s: IOC_NNA_PROCESS no memory\n",
			       "ak_npu_ioctl_nna_process");
		return -ENOMEM;
	}
	if (trace_level > 2)
		printk("\0013npu_handle 0x%p\n", info.npu_handle);
	if (trace_level > 2)
		printk("\0013input.model_index %d\n", info.input.model_index);
	if (trace_level > 2)
		printk("\0013input.img_type %d\n", info.input.img_type);
	if (trace_level > 2)
		printk("\0013input.width %d\n", info.input.width);
	if (trace_level > 2)
		printk("\0013input.height %d\n", info.input.height);
	if (trace_level > 2)
		printk("\0013input.pos_info.left %d\n", info.input.left);
	if (trace_level > 2)
		printk("\0013input.pos_info.top %d\n", info.input.top);
	if (trace_level > 2)
		printk("\0013input.pos_info.width %d\n", info.input.pos_width);
	if (trace_level > 2)
		printk("\0013input.pos_info.height %d\n", info.input.pos_height);
	if (trace_level > 2)
		printk("\0013input.fd %d\n", info.input.fd);
	if (trace_level > 2)
		printk("\0013type %d\n", info.type);
	if (trace_level > 2)
		printk("\0013output 0x%p\n", info.output);
	if (trace_level > 2)
		printk("\0013ret 0x%p\n", info.ret);

	err = nna_process_and_get_result(info.npu_handle, &info.input, output,
					 info.type);
	ret = 0;
	if (copy_to_user(info.output, output, 0x12cc)) {
		if (trace_level > 0)
			printk("\0013%s: IOC_NNA_PROCESS copy_to_user failed!",
			       "ak_npu_ioctl_nna_process");
		ret = -EFAULT;
	} else if (put_user(err, info.ret)) {
		if (trace_level > 0)
			printk("\0013%s: IOC_NNA_PROCESS put_user failed!",
			       "ak_npu_ioctl_nna_process");
		ret = -EFAULT;
	}
	kfree(output);
	return ret;
}

static long npu_ioctl_get_param(unsigned long arg)
{
	struct {
		void *npu_handle;
		int __user *model_param;
		int __user *ret;
	} info;
	int param[3];
	int err;

	if (copy_from_user(&info, (const void __user *)arg, sizeof(info))) {
		if (trace_level > 0)
			printk("\0013%s: IOC_NNA_GET_PARAM copy_from_user failed!",
			       "ak_npu_ioctl");
		return -EFAULT;
	}
	err = ak_nna_get_param(info.npu_handle, param);
	if (copy_to_user(info.model_param, param, sizeof(param))) {
		if (trace_level > 0)
			printk("\0013%s: IOC_NNA_GET_PARAM copy_to_user failed!",
			       "ak_npu_ioctl");
		return -EFAULT;
	}
	if (put_user(err, info.ret)) {
		if (trace_level > 0)
			printk("\0013%s: IOC_NNA_GET_PARAM put_user failed!",
			       "ak_npu_ioctl");
		return -EFAULT;
	}
	return 0;
}

/*
 * param is AK_NNA_MODEL_PARAM_T. Models without a case here are accepted and
 * ignored, with 0 as the result.
 */
static int npu_set_param(void *ctx, int *param)
{
	union {
		u16 half[4];
		float real[2];
	} raw;
	const char *error;
	u32 model_type;

	if (!ctx) {
		if (trace_level > 0)
			printk("\0013npu_handle is NULL!\n");
		return 0x101;
	}
	model_type = *(u32 *)(*(u8 **)(*(u8 **)ctx + 4) + 4);
	if (nna_check_model_param(model_type, (u32 *)param) != 0) {
		if (trace_level > 0)
			printk("\0013model param check failed\n");
		return 0x101;
	}
	if (!(npu_state[0xc0] & 2)) {
		if (trace_level > 0)
			printk("\0013This module should be init first\n");
		return 0x103;
	}

	model_type = *(u32 *)(*(u8 **)(*(u8 **)ctx + 4) + 4);
	switch (model_type) {
	case 0:
		error = "\0013NNA_SetParam HD_180P error\n";
		break;
	case 1:
		return nna_set_param_hd_360p(ctx, param);
	case 2:
		return nna_set_param_face_dt_180p(ctx, param);
	case 3:
		return nna_set_param_face_recognize(ctx, param);
	case 4:
		return nna_set_param_fas(ctx, param);
	case 5:
		return nna_set_param_0A000008(ctx, param);
	case 6:
		return nna_set_param_0A000009(ctx, param);
	case 7:
		return nna_set_param_0A00000A(ctx, param);
	case 8:
		return nna_set_param_0A00000B(ctx, param);
	case 9:
		return nna_set_param_0A00000C(ctx, param);
	case 10:
		return nna_set_param_0A00000D(ctx, param);
	case 11:
		return nna_set_param_0A00000E(ctx, param);
	case 12:
		return nna_set_param_0A00000F(ctx, param);
	case 13:
		return nna_set_param_0A000010(ctx, param);
	case 14:
		return nna_set_param_0A000011(ctx, param);
	case 15:
		return nna_set_param_0A000007(ctx, param);
	case 16:
		error = "\0013NNA_SetParam td02_param error\n";
		break;
	case 17:
		return nna_set_param_0A000012(ctx, param);
	case 18:
		return nna_set_param_0A000013(ctx, param);
	case 23:
		error = "\0013NNA_SetParam td04_param error\n";
		break;
	case 31:
		return nna_set_param_0A00001D(ctx, param);
	case 32:
		return nna_set_param_0A00001C(ctx, param);
	case 34:
		return nna_set_param_0A000020(ctx, param);
	case 37:
		return nna_set_param_0A000023(ctx, param);
	case 38:
		return nna_set_param_0A000024(ctx, param);
	case 39:
		error = "\0013NNA_SetParam td25_param error\n";
		break;
	case 40:
		error = "\0013NNA_SetParam td26_param error\n";
		break;
	case 41:
		error = "\0013NNA_SetParam td27_param error\n";
		break;
	case 42:
		error = "\0013NNA_SetParam td28_param error\n";
		break;
	case 43:
		error = "\0013NNA_SetParam td29_param error\n";
		break;
	case 44:
		error = "\0013NNA_SetParam td2A_param error\n";
		break;
	case 45:
		error = "\0013NNA_SetParam td2B_param error\n";
		break;
	case 46:
		error = "\0013NNA_SetParam td2C_param error\n";
		break;
	case 47:
		error = "\0013NNA_SetParam td2D_param error\n";
		break;
	case 53:
		error = "\0013NNA_SetParam td33_param error\n";
		break;
	default:
		return 0;
	}

	if (model_type == 0) {
		raw.half[0] = param[0];
		raw.half[1] = param[1];
		raw.half[2] = param[2];
	} else {
		raw.real[0] = (float)param[0] / 1000.0f;
		if (model_type != 16 && model_type != 23)
			raw.real[1] = (float)param[1] / 10.0f;
	}
	if (NNA_SetParam(*(void **)((u8 *)ctx + 0x24), &raw) != 0) {
		if (trace_level > 0)
			printk(error);
		return 0x106;
	}
	return 0;
}

static long npu_ioctl_set_param(unsigned long arg)
{
	struct {
		void *npu_handle;
		int model_param[3];
		int __user *ret;
	} info;
	int err;

	if (copy_from_user(&info, (const void __user *)arg, sizeof(info))) {
		if (trace_level > 0)
			printk("\0013%s: IOC_NNA_SET_PARAM copy_from_user failed!",
			       "ak_npu_ioctl");
		return -EFAULT;
	}
	err = npu_set_param(info.npu_handle, info.model_param);
	if (put_user(err, info.ret)) {
		if (trace_level > 0)
			printk("\0013%s: IOC_NNA_SET_PARAM put_user failed!",
			       "ak_npu_ioctl");
		return -EFAULT;
	}
	return 0;
}

/* Takes the model from the file model_path or, if that is empty, from model. */
static int ak_nne_create_ch(struct npu_nne_create_ch_info *info, int *handle,
			    int *channel_id)
{
	struct file *file;
	mm_segment_t old_fs;
	loff_t pos = 0;
	size_t size;
	void *model;
	void *obj;
	int ret;

	if (info->model_path[0] == '\0') {
		if (!info->model.pData && !info->model.pa) {
			if (trace_level > 0)
				printk("\0013model is NULL!\n");
			return 0x101;
		}
		if (info->model.size == 0) {
			if (trace_level > 0)
				printk("\0013size must > 0!\n");
			return 0x101;
		}
	}

	obj = kzalloc(0xc, GFP_KERNEL);
	if (!obj) {
		if (trace_level > 0)
			printk("\0013%s: alloc nne_object failed\n",
			       "ak_nne_create_ch");
		return 0x102;
	}

	if (info->model_path[0] != '\0') {
		if (trace_level > 2)
			printk("\0013load model from %s\n", info->model_path);
		file = filp_open(info->model_path, O_RDONLY, 0);
		if (IS_ERR_OR_NULL(file)) {
			if (trace_level > 0)
				printk("\0013%s: open file %s failed(%ld)!\n",
				       "ak_nne_create_ch", info->model_path,
				       (long)file);
			return 0x104;
		}
		size = file_inode(file)->i_size;
		if (trace_level > 2)
			printk("\0013file size %d\n", size);
		model = vmalloc(size);
		if (!model) {
			if (trace_level > 0)
				printk("\0013%s: ALLOC FAILED!\n",
				       "ak_nne_create_ch");
			filp_close(file, NULL);
			return 0x102;
		}

		ret = 0;	/* not set in stock; an empty file fails in vmalloc() */
		old_fs = get_fs();
		set_fs(KERNEL_DS);
		while (pos < size) {
			ret = __vfs_read(file,
					 (char __user *)((u8 *)model + (u32)pos),
					 size - (u32)pos, &pos);
			if (ret < 0) {
				if (trace_level > 0)
					printk("\0013%s: read file failed(%d)!\n",
					       "ak_nne_create_ch", ret);
				break;
			}
			if (ret == 0)
				break;
		}
		set_fs(old_fs);
		filp_close(file, NULL);
		if (ret < 0) {
			vfree(model);
			return 0x104;
		}
		if (trace_level > 2)
			print_hex_buf(3, model, size < 512 ? size : 512);
	} else {
		if (!info->model.pData)	/* physical to virtual */
			info->model.pData = (void *)(info->model.pa + 0x40000000);
		model = info->model.pData;
		size = info->model.size;
	}

	ret = NNE_Create_CH(model, size, handle, channel_id);
	if (ret != 0) {
		if (trace_level > 0)
			printk("\0013ak_nne_create_ch failed\n");
		return ret;
	}
	*(int *)obj = *handle;
	list_add_tail((struct list_head *)((u8 *)obj + 4),
		      (struct list_head *)(npu_state + 0xac));
	if (trace_level > 2)
		printk("\0013%s: nne_net_handle %p\n", "ak_nne_create_ch",
		       *(void **)obj);
	if (info->model_path[0] != '\0')
		vfree(model);
	*(int *)(npu_state + 0xb4) += 1;
	return 0;
}

static long npu_ioctl_nne_create_ch(unsigned long arg)
{
	struct npu_nne_create_ch_info info;
	int nne_net_handle = 0;
	int channel_id = 0;
	int err;

	if (trace_level > 2)
		printk("\0013IOC_NNE_CREATE_CH\n");
	if (copy_from_user(&info, (const void __user *)arg, sizeof(info))) {
		if (trace_level > 0)
			printk("\0013%s: IOC_NNE_CREATE_CH copy_from_user failed!",
			       "ak_npu_ioctl");
		return -EFAULT;
	}
	if (trace_level > 2)
		printk("\0013info.model_path %s\n", info.model_path);
	if (trace_level > 2)
		printk("\0013info.model.pData 0x%p\n", info.model.pData);
	if (trace_level > 2)
		printk("\0013info.model.pa 0x%lx\n", info.model.pa);
	if (trace_level > 2)
		printk("\0013info.model.size %d\n", info.model.size);
	if (trace_level > 2)
		printk("\0013info.nne_net_handle 0x%p\n", info.nne_net_handle);
	if (trace_level > 2)
		printk("\0013info.channel_id 0x%p\n", info.channel_id);
	if (trace_level > 2)
		printk("\0013info.ret 0x%p\n", info.ret);

	err = ak_nne_create_ch(&info, &nne_net_handle, &channel_id);
	if (trace_level > 2)
		printk("\0013nne_net_handle 0x%p\n", (void *)nne_net_handle);
	if (trace_level > 2)
		printk("\0013channel_id %ld\n", (long)channel_id);

	if (put_user((void *)nne_net_handle, info.nne_net_handle) ||
	    put_user((unsigned long)channel_id, info.channel_id) ||
	    put_user(err, info.ret)) {
		if (trace_level > 0)
			printk("\0013%s: IOC_NNE_CREATE_CH put_user failed!",
			       "ak_npu_ioctl");
		return -EFAULT;
	}
	return 0;
}

static long npu_ioctl_nne_destroy_ch(unsigned long arg)
{
	struct {
		void *nne_net_handle;
		int __user *ret;
	} info;
	int err;

	if (copy_from_user(&info, (const void __user *)arg, sizeof(info))) {
		if (trace_level > 0)
			printk("\0013%s: IOC_NNE_DESTROY_CH copy_from_user failed!",
			       "ak_npu_ioctl");
		return -EFAULT;
	}
	if (trace_level > 2)
		printk("\0013info.nne_net_handle 0x%p\n", info.nne_net_handle);
	if (trace_level > 2)
		printk("\0013info.ret 0x%p\n", info.ret);
	err = ak_nne_destroy_ch(info.nne_net_handle);
	if (put_user(err, info.ret)) {
		if (trace_level > 0)
			printk("\0013%s: IOC_NNE_DESTROY_CH put_user failed!",
			       "ak_npu_ioctl");
		return -EFAULT;
	}
	return 0;
}

static long npu_ioctl_nne_get_model_header(unsigned long arg)
{
	struct {
		void *nne_net_handle;
		void __user *header;
		int __user *ret;
	} info;
	u32 header[12];
	int err;

	if (copy_from_user(&info, (const void __user *)arg, sizeof(info))) {
		if (trace_level > 0)
			printk("\0013%s: IOC_NNE_GET_MODEL_HEADER copy_from_user failed!",
			       "ak_npu_ioctl");
		return -EFAULT;
	}
	if (trace_level > 2)
		printk("\0013info.nne_net_handle 0x%p\n", info.nne_net_handle);
	if (trace_level > 2)
		printk("\0013info.header 0x%p\n", info.header);
	if (trace_level > 2)
		printk("\0013info.ret 0x%p\n", info.ret);

	if (!info.nne_net_handle) {
		if (trace_level > 0)
			printk("\0013nne_net_handle is NULL!\n");
		err = 0x101;
	} else {
		err = NNE_Get_Model_Header(info.nne_net_handle, header);
	}
	if (copy_to_user(info.header, header, sizeof(header))) {
		if (trace_level > 0)
			printk("\0013%s: IOC_NNE_GET_MODEL_HEADER copy_to_user failed!",
			       "ak_npu_ioctl");
		return -EFAULT;
	}
	if (put_user(err, info.ret)) {
		if (trace_level > 0)
			printk("\0013%s: IOC_NNE_GET_MODEL_HEADER put_user failed!",
			       "ak_npu_ioctl");
		return -EFAULT;
	}
	return 0;
}

static long npu_ioctl_dma_pool_init(unsigned long arg)
{
	unsigned long size;

	if (copy_from_user(&size, (const void __user *)arg, sizeof(size))) {
		if (trace_level > 0)
			printk("\0013%s: IOC_MEM_DMA_POOL_INIT copy_from_user failed!\n",
			       "ak_npu_ioctl");
		return -EFAULT;
	}
	if (*(int *)(npu_state + 0xa0) != 0) {
		if (trace_level > 0)
			printk("\0013%s:NNA is already init. Can't create dma pool!\n",
			       "ak_npu_ioctl");
		return -EFAULT;
	}
	if (*(int *)(npu_state + 0xb8) != 0) {
		if (trace_level > 0)
			printk("\0013%s:DMA Pool is already Created!\n",
			       "ak_npu_ioctl");
		return -EFAULT;
	}
	if (npu_dma_pool_init(*(struct ion_client **)(npu_state + 0x24), size)) {
		if (trace_level > 0)
			printk("\0013%s: IOC_MEM_DMA_POOL_INIT npu_dma_pool_init failed!\n",
			       "ak_npu_ioctl");
		return -EFAULT;
	}
	*(int *)(npu_state + 0xb8) = 1;
	return 0;
}

static long npu_ioctl_dma_pool_destroy(void)
{
	if (*(int *)(npu_state + 0xb8) != 1) {
		if (trace_level > 0)
			printk("\0013%s: IOC_MEM_DMA_POOL_DESTROY dma pool is not init!",
			       "ak_npu_ioctl");
		return -EFAULT;
	}
	if (npu_dma_pool_destroy() != 0) {
		if (trace_level > 0)
			printk("\0013%s: IOC_MEM_DMA_POOL_DESTROY npu_dma_pool_destroy failed!",
			       "ak_npu_ioctl");
		return -EFAULT;
	}
	*(int *)(npu_state + 0xb8) = 0;
	return 0;
}

static long npu_ioctl_dma_pool_status(unsigned long arg)
{
	struct {
		unsigned long free_size;
		unsigned long used_size;
	} status;

	if (copy_from_user(&status, (const void __user *)arg, sizeof(status))) {
		if (trace_level > 0)
			printk("\0013%s: IOC_MEM_DMA_POOL_STATUS copy_from_user failed!",
			       "ak_npu_ioctl");
		return -EFAULT;
	}
	status.free_size = npu_dma_pool_get_free_size();
	status.used_size = npu_dma_pool_get_used_size();
	if (copy_to_user((void __user *)arg, &status, sizeof(status))) {
		if (trace_level > 0)
			printk("\0013%s: IOC_MEM_DMA_POOL_STATUS copy_to_user failed!",
			       "ak_npu_ioctl");
		return -EFAULT;
	}
	return 0;
}

long ak_npu_ioctl(struct file *file, unsigned int cmd, unsigned long arg)
{
	int ret;

	switch (cmd) {
	case IOC_NPU_GET_VERSION:
		if (trace_level > 2)
			printk("\0013IOC_NPU_GET_VERSION\n");
		if (copy_to_user((void __user *)arg, "V1.0.01", 8)) {
			if (trace_level > 0)
				printk("\0013%s: IOC_NPU_GET_VERSION copy_to_user failed!",
				       "ak_npu_ioctl");
			return -EFAULT;
		}
		return 0;
	case IOC_NPU_INIT:
		if (trace_level > 2)
			printk("\0013IOC_NPU_INIT\n");
		ret = ak_npu_init();
		if (put_user(ret, (int __user *)arg)) {
			if (trace_level > 0)
				printk("\0013%s: IOC_NPU_INIT put_user failed!",
				       "ak_npu_ioctl");
			return -EFAULT;
		}
		return 0;
	case IOC_NPU_DEINIT:
		if (trace_level > 2)
			printk("\0013IOC_NPU_DEINIT\n");
		ret = ak_npu_deinit();
		if (put_user(ret, (int __user *)arg)) {
			if (trace_level > 0)
				printk("\0013%s: IOC_NPU_DEINIT put_user failed!",
				       "ak_npu_ioctl");
			return -EFAULT;
		}
		return 0;
	case IOC_NPU_HW_RESET:
		if (trace_level > 2)
			printk("\0013IOC_NPU_HW_RESET\n");
		ak_npu_reset_hw();
		return 0;
	case IOC_NNA_CREATE_CHN:
		if (trace_level > 2)
			printk("\0013IOC_NNA_CREATE_CHN\n");
		return ak_npu_ioctl_create_chn(arg);
	case IOC_NNA_DESTROY_CHN:
		if (trace_level > 2)
			printk("\0013IOC_NNA_DESTROY_CHN\n");
		return npu_ioctl_destroy_chn(arg);
	case IOC_NNA_PROCESS:
		if (trace_level > 2)
			printk("\0013IOC_NNA_PROCESS\n");
		return ak_npu_ioctl_nna_process(arg);
	case IOC_NNA_GET_PARAM:
		if (trace_level > 2)
			printk("\0013IOC_NNA_GET_PARAM\n");
		return npu_ioctl_get_param(arg);
	case IOC_NNA_SET_PARAM:
		if (trace_level > 2)
			printk("\0013IOC_NNA_SET_PARAM\n");
		return npu_ioctl_set_param(arg);
	case IOC_NNE_CREATE_CH:
		return npu_ioctl_nne_create_ch(arg);
	case IOC_NNE_DESTROY_CH:
		if (trace_level > 2)
			printk("\0013IOC_NNE_DESTROY_CH\n");
		return npu_ioctl_nne_destroy_ch(arg);
	case IOC_NNE_RUN:
		return ak_npu_ioctl_nne_run(arg);
	case IOC_NNE_GET_MODEL_HEADER:
		if (trace_level > 2)
			printk("\0013IOC_NNE_GET_MODEL_HEADER\n");
		return npu_ioctl_nne_get_model_header(arg);
	case IOC_MEM_DMA_POOL_INIT:
		if (trace_level > 2)
			printk("\0013IOC_MEM_DMA_POOL_INIT\n");
		return npu_ioctl_dma_pool_init(arg);
	case IOC_MEM_DMA_POOL_DESTROY:
		return npu_ioctl_dma_pool_destroy();
	case IOC_MEM_DMA_POOL_STATUS:
		return npu_ioctl_dma_pool_status(arg);
	default:
		if (trace_level > 0)
			printk("\0013ioctl cmd 0x%x is not supported!\n", cmd);
		return 0;
	}
}

/*
 * The device-tree half was a separate static function in the vendor source,
 * ak_get_resource_from_dts() (its name survives in the two pr_debug
 * descriptors). gcc inlined it here, up to the resource_error label.
 *
 * Fields of the npu state at .bss+0: 0x00 open count, 0x04 cnn irq, 0x08 bpp
 * irq, 0x0c registers, 0x10/0x14 their physical address and size, 0x28 reset,
 * 0x2c clock, 0x30 clock rate, 0x38/0x3c bpp registers (virtual, physical),
 * 0x40 datamove registers, 0x44/0x48 their physical address and size, 0x4c
 * datamove irq.
 *
 * Suspected vendor bugs, kept as they are:
 * - when the datamove node has no "reg" property, the npu node's registers are
 *   used for datamove instead of failing;
 * - the resource_error path does not put the device nodes it holds.
 *
 * Lists: 0x98 the npu (NNA) handles, 0xa4 the DMA objects, 0xac the NNE network
 * handles, as their users in this module walk them.
 *
 * Uncertain: where the inlined function ended, and whether the vendor cleared
 * its node pointers after of_node_put(). Only the resulting behaviour is known.
 */
int ak_npu_probe(struct platform_device *pdev)
{
	static struct lock_class_key npu_mutex_key;
	static struct lock_class_key npu_process_mutex_key;
	u8 *npu = npu_state;
	struct device_node *npu_node;
	struct device_node *datamove_node;
	struct reset_control *reset;
	struct property *prop;
	const __be32 *reg;
	void __iomem *base;
	struct clk *clk;
	u32 clk_rate;
	u32 count;
	u32 i;
	u32 va;
	int len;
	int irq;
	int ret;

	npu_node = of_find_node_by_name(NULL, "npu");
	if (!npu_node)
		goto resource_error;

	prop = of_find_property(npu_node, "reg", &len);
	if (!prop)
		goto resource_error;
	reg = prop->value;
	count = len / sizeof(u32);
	for (i = 0; i != count; i++)
		pr_debug("register %d : 0x%08x\n", i, be32_to_cpu(reg[i]));
	if (!reg)
		goto resource_error;
	*(u32 *)(npu + 0x10) = be32_to_cpu(reg[0]);
	*(u32 *)(npu + 0x14) = be32_to_cpu(reg[1]);

	irq = of_irq_get(npu_node, 0);
	*(int *)(npu + 4) = irq;
	if (irq < 0)
		goto resource_error;
	irq = of_irq_get(npu_node, 1);
	*(int *)(npu + 8) = irq;
	if (irq < 0)
		goto resource_error;
	*(u32 *)(npu + 0x3c) = *(u32 *)(npu + 0x10) + 0x10000;

	datamove_node = of_find_node_by_name(NULL, "datamove");
	if (!datamove_node)
		goto resource_error;

	prop = of_find_property(datamove_node, "reg", &len);
	if (prop) {
		reg = prop->value;
		count = len / sizeof(u32);
		for (i = 0; i != count; i++)
			pr_debug("register %d : 0x%08x\n", i,
				 be32_to_cpu(reg[i]));
		if (!reg)
			goto resource_error;
	}
	*(u32 *)(npu + 0x44) = be32_to_cpu(reg[0]);
	*(u32 *)(npu + 0x48) = be32_to_cpu(reg[1]);

	irq = of_irq_get(datamove_node, 0);
	*(int *)(npu + 0x4c) = irq;
	if (irq < 0)
		goto resource_error;

	reset = of_reset_control_get(npu_node, "npu");
	*(struct reset_control **)(npu + 0x28) = reset;
	if (IS_ERR_OR_NULL(reset)) {
		if (trace_level > 0)
			printk(KERN_ERR "No reset controller specified\n");
		goto put_nodes;
	}

	clk = of_clk_get_by_name(npu_node, "pll2_npu");
	*(struct clk **)(npu + 0x2c) = clk;
	if (IS_ERR_OR_NULL(clk)) {
		if (trace_level > 0)
			printk(KERN_ERR "get npu clk failed!\n");
		goto put_reset;
	}
	clk_prepare_enable(clk);

	/* The stock code stores the value before it checks the result. */
	ret = of_property_read_u32_array(npu_node, "clock-frequency",
					 &clk_rate, 1);
	*(u32 *)(npu + 0x30) = clk_rate;
	if (ret < 0) {
		if (trace_level > 1)
			printk(KERN_ERR "can not get clock-frequency property\n");
		*(u32 *)(npu + 0x30) = 400000000;
	}
	clk_set_rate(*(struct clk **)(npu + 0x2c), *(u32 *)(npu + 0x30));
	*(u32 *)(npu + 0x30) = clk_get_rate(*(struct clk **)(npu + 0x2c));

	of_node_put(npu_node);
	npu_node = NULL;
	of_node_put(datamove_node);
	datamove_node = NULL;

	base = ioremap(*(u32 *)(npu + 0x10), *(u32 *)(npu + 0x14));
	*(void __iomem **)(npu + 0xc) = base;
	if (IS_ERR_OR_NULL(base)) {
		printk(KERN_ERR "ioremap failed %ld\n", PTR_ERR(base));
		goto put_clk;
	}
	*(void __iomem **)(npu + 0x38) = base + 0x10000;

	base = ioremap(*(u32 *)(npu + 0x44), *(u32 *)(npu + 0x48));
	*(void __iomem **)(npu + 0x40) = base;
	if (IS_ERR_OR_NULL(base)) {
		printk(KERN_ERR "ioremap failed %ld\n", PTR_ERR(base));
		goto unmap_npu;
	}

	*(int *)npu = 0;
	/* npu_process_sem, released by npu_int_handler() */
	sema_init((struct semaphore *)(npu + 0x60), 0);

	/* Register addresses that npu_write_reg_list() writes a group to. */
	va = *(u32 *)(npu + 0xc);
	npu_reg_list_addr[0] = va;
	npu_reg_list_addr[1] = va + 0x08;
	npu_reg_list_addr[2] = va + 0x0c;
	npu_reg_list_addr[3] = va + 0x10;
	npu_reg_list_addr[4] = va + 0x14;
	npu_reg_list_addr[5] = va + 0x18;
	npu_reg_list_addr[6] = va + 0x1c;
	npu_reg_list_addr[7] = va + 0x20;
	npu_reg_list_addr[8] = va + 0x24;
	npu_reg_list_addr[9] = va;

	/* mutex_init(), written out to keep the vendor's names */
	__mutex_init((struct mutex *)(npu + 0x18), "&(npu->npu_mutex)",
		     &npu_mutex_key);
	__mutex_init((struct mutex *)(npu + 0x54), "&(npu->npu_process_mutex)",
		     &npu_process_mutex_key);
	INIT_LIST_HEAD((struct list_head *)(npu + 0x98));
	INIT_LIST_HEAD((struct list_head *)(npu + 0xa4));
	INIT_LIST_HEAD((struct list_head *)(npu + 0xac));

	ret = misc_register(&ak_npu_miscdev);
	if (ret != 0) {
		printk(KERN_ERR "%s register miscdev failed %d\n",
		       "ak_npu_probe", ret);
		goto unmap_datamove;
	}

	if (*(int *)(npu + 4) > 0) {
		ret = request_irq(*(int *)(npu + 4), npu_int_handler, 0,
				  "cnn", npu);
		if (ret != 0) {
			printk(KERN_ERR "failed to request npu interrupt %d\n",
			       ret);
			goto deregister;
		}
	}
	if (*(int *)(npu + 8) > 0) {
		/* Vendor bug: the cnn irq is not freed when this fails. */
		ret = request_irq(*(int *)(npu + 8), npu_int_handler, 0,
				  "bpp", npu);
		if (ret != 0) {
			printk(KERN_ERR "failed to request npu interrupt %d\n",
			       ret);
			goto deregister;
		}
	}
	if (*(int *)(npu + 0x4c) > 0) {
		ret = request_irq(*(int *)(npu + 0x4c), datamove_int_handler, 0,
				  "datamove", npu);
		if (ret != 0) {
			printk(KERN_ERR "failed to request datamove interrupt %d\n",
			       ret);
			if (*(int *)(npu + 4) > 0)
				free_irq(*(int *)(npu + 4), npu);
			if (*(int *)(npu + 8) > 0)
				free_irq(*(int *)(npu + 8), npu);
			goto deregister;
		}
	}

	init_completion((struct completion *)(npu + 0x6c));
	init_completion((struct completion *)(npu + 0x7c));
	ak_npu_reset_hw();

	printk(KERN_INFO "pa_datamove_start 0x%x pa_datamove_len 0x%x irq_datamove %d va_datamove_start 0x%p\n",
	       *(u32 *)(npu + 0x44), *(u32 *)(npu + 0x48),
	       *(int *)(npu + 0x4c), *(void **)(npu + 0x40));
	printk(KERN_INFO "clk_rate=%ld pa_start=0x%x pa_len=0x%x irq=%d irq_bpp=%d va_start=0x%x\n",
	       *(long *)(npu + 0x30), *(u32 *)(npu + 0x10),
	       *(u32 *)(npu + 0x14), *(int *)(npu + 4), *(int *)(npu + 8),
	       *(u32 *)(npu + 0xc));
	printk(KERN_INFO "anyka npu init successful\n");
	return 0;

deregister:
	misc_deregister(&ak_npu_miscdev);
unmap_datamove:
	if (*(void __iomem **)(npu + 0x40))
		iounmap(*(void __iomem **)(npu + 0x40));
unmap_npu:
	/* Reached with 0xc valid; the stock code tests it anyway. */
	if (*(void __iomem **)(npu + 0xc))
		iounmap(*(void __iomem **)(npu + 0xc));
put_clk:
	clk = *(struct clk **)(npu + 0x2c);
	if (clk) {
		clk_disable_unprepare(clk);
		clk_put(*(struct clk **)(npu + 0x2c));
	}
put_reset:
	if (*(struct reset_control **)(npu + 0x28))
		reset_control_put(*(struct reset_control **)(npu + 0x28));
put_nodes:
	if (npu_node)
		of_node_put(npu_node);
	if (datamove_node)
		of_node_put(datamove_node);
	return -ENODEV;

resource_error:
	printk(KERN_ERR "get resource from dts failed %d\n", -EINVAL);
	return -EINVAL;
}

/*
 * Crops a ROI from a semi-planar YUV420 image and resizes it (nearest
 * neighbour) to RGB, stored per line as dst_w bytes R, dst_w bytes G,
 * dst_w bytes B. Returns 0 or -1.
 *
 * Nothing in the module calls this version. The names come from the error
 * strings and from the sibling yuv420sp_roi_resize_rgbline_version2, whose
 * caller zero-extends the first three size arguments from 16 bits; the code
 * here also treats them as non-negative (width / 2 is a logical shift).
 * The R/G/B naming assumes chroma byte 0 is U and byte 1 is V.
 *
 * Suspected vendor bug, kept: the clamp is one unsigned comparison
 * (cmp #255; movcs), so a negative component becomes 255 and not 0.
 */
int yuv420sp_roi_resize_rgbline_version1(u8 *input, u16 in_h, u16 in_w, u16 roi_x,
					 u16 roi_y, u16 roi_h, u16 roi_w,
					 u8 *output, u16 out_h, u16 out_w)
{
	u16 *x_map;
	u16 *y_map;
	u8 *src;
	u8 *dst;
	u8 *uv;
	u32 acc;
	u32 step;
	u32 val;
	int uv_base;
	int uv_row;
	int luma;
	int u;
	int v;
	int x;
	int y;

	if (output == NULL || input == NULL) {
		if (trace_level > 0)
			printk("\0013input/output is null\n");
		return -1;
	}
	if ((in_w | in_h) & 1) {
		if (trace_level > 0)
			printk("\0013yuv420sp size error.\n");
		return -1;
	}
	if (roi_x + roi_w > in_w || roi_y + roi_h > in_h) {
		if (trace_level > 0)
			printk("\0013roi: out of border.\n");
		return -1;
	}

	uv_base = in_h * in_w;

	if (roi_w == out_w && roi_h == out_h) {
		src = input + in_w * roi_y + roi_x;
		dst = output;
		for (y = 0; y < out_h; y++) {
			uv_row = (y + roi_y) / 2 * (in_w / 2);
			for (x = 0; x < out_w; x++) {
				uv = input + uv_base + (uv_row + (roi_x + x) / 2) * 2;
				luma = src[x];
				v = uv[1] - 128;
				u = uv[0] - 128;

				val = luma + ((v * 45) >> 5);
				dst[x] = val >= 255 ? 255 : val;
				val = luma - ((u * 11 + v * 23) >> 5);
				dst[out_w + x] = val >= 255 ? 255 : val;
				val = luma + ((u * 455) >> 8);
				dst[out_w * 2 + x] = val >= 255 ? 255 : val;
			}
			src += in_w;
			dst += out_w * 3;
		}
		return 0;
	}

	x_map = kmalloc(out_w * 2, GFP_KERNEL);
	if (x_map == NULL)
		return -1;
	y_map = kmalloc(out_h * 2, GFP_KERNEL);
	if (y_map == NULL) {
		kfree(x_map);
		return -1;
	}

	/* 16.16 steps; stock divides before testing out_w and out_h for 0 */
	step = __aeabi_idiv((u32)roi_w << 16, out_w);
	acc = 0;
	for (x = 0; x < out_w; x++) {
		if ((acc >> 16) < roi_w)
			x_map[x] = acc >> 16;
		else
			x_map[x] = roi_w - 1;
		acc += step;
	}

	step = __aeabi_idiv((u32)roi_h << 16, out_h);
	acc = 0;
	for (y = 0; y < out_h; y++) {
		if ((acc >> 16) < roi_h)
			y_map[y] = acc >> 16;
		else
			y_map[y] = roi_h - 1;
		acc += step;
	}

	dst = output;
	for (y = 0; y < out_h; y++) {
		src = input + (y_map[y] + roi_y) * in_w + roi_x;
		uv_row = (y_map[y] + roi_y) / 2 * (in_w / 2);
		for (x = 0; x < out_w; x++) {
			uv = input + uv_base +
			     (uv_row + ((x_map[x] + roi_x) >> 1)) * 2;
			luma = src[x_map[x]];
			v = uv[1] - 128;
			u = uv[0] - 128;

			val = luma + ((v * 45) >> 5);
			dst[x] = val >= 255 ? 255 : val;
			val = luma - ((u * 11 + v * 23) >> 5);
			dst[out_w + x] = val >= 255 ? 255 : val;
			val = luma + ((u * 455) >> 8);
			dst[out_w * 2 + x] = val >= 255 ? 255 : val;
		}
		dst += out_w * 3;
	}

	kfree(x_map);
	kfree(y_map);
	return 0;
}

/*
 * Crop a region of a YUV420 semi-planar (NV12, U first) image, convert it to
 * RGB and scale it by nearest neighbour. Each output line is stored as out_w
 * bytes of R, then out_w bytes of G, then out_w bytes of B.
 *
 * in_h, in_w and roi_x arrive in registers and are used at full width here.
 * They are declared u16 because the only caller zero-extends them from 16 bits.
 *
 * Suspected vendor bugs, kept as they are:
 * - the clamp is one unsigned compare, so a negative result becomes 255, not 0;
 * - the unscaled path writes 2x2 blocks, so an odd out_w or out_h writes past
 *   the end of the line or image;
 * - both index maps leak when out_w is not a multiple of 4.
 */
int yuv420sp_roi_resize_rgbline_version2(u8 *input, u16 in_h, u16 in_w, u16 roi_x,
					 u16 roi_y, u16 roi_h, u16 roi_w,
					 u8 *output, u16 out_h, u16 out_w)
{
	u16 *x_map;
	u16 *y_map;
	u8 *src;
	u8 *dst;
	u8 *uv;
	u32 *r_dst;
	u32 *g_dst;
	u32 *b_dst;
	u32 r_word;
	u32 g_word;
	u32 b_word;
	u32 acc;
	int step;
	int y_size;
	int uv_row;
	int src_y;
	int luma;
	int u;
	int v;
	int r_add;
	int g_sub;
	int b_add;
	int words;
	int x;
	int y;
	int k;

	if (output == NULL || input == NULL) {
		if (trace_level > 0)
			printk(KERN_ERR "input/output is null .\n");
		return -1;
	}
	if (((in_w | in_h) & 1) != 0) {
		if (trace_level > 0)
			printk(KERN_ERR "yuv420sp size error.\n");
		return -1;
	}
	if (roi_x + roi_w > in_w || roi_y + roi_h > in_h) {
		if (trace_level > 0)
			printk(KERN_ERR "roi: out of border .\n");
		return -1;
	}

	y_size = in_h * in_w;

	if (roi_w == out_w && roi_h == out_h) {
		/* No scaling: each U/V pair covers a 2x2 block of pixels. */
		src = input + in_w * roi_y + roi_x;
		dst = output;
		for (y = 0; y < out_h; y += 2) {
			uv_row = ((y + roi_y) / 2) * (in_w >> 1);
			for (x = 0; x < out_w; x += 2) {
				uv = input + y_size +
				     (uv_row + (x + roi_x) / 2) * 2;
				u = uv[0] - 128;
				v = uv[1] - 128;
				r_add = (v * 45) >> 5;
				g_sub = (u * 11 + v * 23) >> 5;
				b_add = (u * 455) >> 8;

				/* Read all four first, as the binary does. */
				{
					int y00 = src[x];
					int y01 = src[x + 1];
					int y10 = src[in_w + x];
					int y11 = src[in_w + x + 1];

					dst[x] = min_t(u32, y00 + r_add, 255);
					dst[out_w + x] =
						min_t(u32, y00 - g_sub, 255);
					dst[out_w * 2 + x] =
						min_t(u32, y00 + b_add, 255);

					dst[x + 1] = min_t(u32, y01 + r_add, 255);
					dst[out_w + x + 1] =
						min_t(u32, y01 - g_sub, 255);
					dst[out_w * 2 + x + 1] =
						min_t(u32, y01 + b_add, 255);

					dst[out_w * 3 + x] =
						min_t(u32, y10 + r_add, 255);
					dst[out_w * 4 + x] =
						min_t(u32, y10 - g_sub, 255);
					dst[out_w * 5 + x] =
						min_t(u32, y10 + b_add, 255);

					dst[out_w * 3 + x + 1] =
						min_t(u32, y11 + r_add, 255);
					dst[out_w * 4 + x + 1] =
						min_t(u32, y11 - g_sub, 255);
					dst[out_w * 5 + x + 1] =
						min_t(u32, y11 + b_add, 255);
				}
			}
			src += in_w * 2;
			dst += out_w * 6;
		}
		return 0;
	}

	x_map = kmalloc(out_w * 2, GFP_KERNEL);
	if (x_map == NULL)
		return -1;
	y_map = kmalloc(out_h * 2, GFP_KERNEL);
	if (y_map == NULL) {
		kfree(x_map);
		return -1;
	}

	/* 16.16 fixed-point source positions; the division is signed. */
	step = __aeabi_idiv((u32)roi_w << 16, out_w);
	acc = 0;
	for (x = 0; x < out_w; x++) {
		if ((acc >> 16) < roi_w)
			x_map[x] = acc >> 16;
		else
			x_map[x] = roi_w - 1;
		acc += step;
	}

	step = __aeabi_idiv((u32)roi_h << 16, out_h);
	acc = 0;
	for (y = 0; y < out_h; y++) {
		if ((acc >> 16) < roi_h)
			y_map[y] = acc >> 16;
		else
			y_map[y] = roi_h - 1;
		acc += step;
	}

	if ((out_w & 3) != 0)
		return -1;

	words = out_w >> 2;
	r_dst = (u32 *)output;
	for (y = 0; y < out_h; y++) {
		src_y = y_map[y] + roi_y;
		src = input + src_y * in_w + roi_x;
		uv_row = (src_y / 2) * (in_w >> 1);
		g_dst = r_dst + words;
		b_dst = r_dst + words * 2;

		/* Four pixels per word, first pixel in the lowest byte. */
		for (x = 0; x < words; x++) {
			r_word = 0;
			g_word = 0;
			b_word = 0;
			for (k = 0; k < 4; k++) {
				int src_x = x_map[x * 4 + k];

				luma = src[src_x];
				uv = input + y_size +
				     (uv_row + ((src_x + roi_x) >> 1)) * 2;
				u = uv[0] - 128;
				v = uv[1] - 128;
				r_add = (v * 45) >> 5;
				g_sub = (u * 11 + v * 23) >> 5;
				b_add = (u * 455) >> 8;

				r_word |= min_t(u32, luma + r_add, 255) << (k * 8);
				g_word |= min_t(u32, luma - g_sub, 255) << (k * 8);
				b_word |= min_t(u32, luma + b_add, 255) << (k * 8);
			}
			r_dst[x] = r_word;
			g_dst[x] = g_word;
			b_dst[x] = b_word;
		}
		r_dst += words * 3;
	}

	kfree(x_map);
	kfree(y_map);
	return 0;
}

int rgbline_roi_resize_rgbline_version1(u8 *input, int in_h, int in_w, int roi_x,
					u16 roi_y, u16 roi_h, u16 roi_w,
					u8 *output, u16 out_h, u16 out_w)
{
	u16 *x_map;
	u16 *y_map;
	u8 *src;
	u8 *dst;
	u32 acc;
	u32 step;
	u32 i;
	int y;
	int p;
	u32 x;

	if (output == NULL || input == NULL) {
		if (trace_level > 0)
			printk("\0013input/output is null.\n");
		return -1;
	}
	if (in_w < roi_x + roi_w || in_h < roi_y + roi_h) {
		if (trace_level > 0)
			printk("\0013roi: out of border.\n");
		return -1;
	}

	if (roi_w == out_w && roi_h == out_h) {
		src = input + roi_y * in_w * 3 + roi_x;
		if (out_h == 0)
			return 0;
		dst = output;
		for (y = 0; y < out_h; y++) {
			for (p = 0; p < 3; p++) {
				memcpy(dst, src + p * in_w, out_w);
				dst += out_w;
			}
			src += in_w * 3;
		}
		return 0;
	}

	x_map = kmalloc(out_w * 2, GFP_KERNEL);
	if (x_map == NULL)
		return -1;
	y_map = kmalloc(out_h * 2, GFP_KERNEL);
	if (y_map == NULL) {
		kfree(x_map);
		return -1;
	}

	step = (u32)__aeabi_idiv((u32)roi_w << 16, out_w);
	if (out_w != 0) {
		acc = 0;
		for (i = 0; i < out_w; i++) {
			if ((acc >> 16) < roi_w)
				x_map[i] = acc >> 16;
			else
				x_map[i] = roi_w - 1;
			acc += step;
		}
	}

	step = (u32)__aeabi_idiv((u32)roi_h << 16, out_h);
	if (out_h != 0) {
		acc = 0;
		for (i = 0; i < out_h; i++) {
			if ((acc >> 16) < roi_h)
				y_map[i] = acc >> 16;
			else
				y_map[i] = roi_h - 1;
			acc += step;
		}

		dst = output;
		for (y = 0; y < out_h; y++) {
			src = input + (y_map[y] + roi_y) * in_w * 3 + roi_x;
			if (out_w != 0) {
				for (i = 0; i < out_w; i++) {
					x = x_map[i];
					dst[i] = src[x];
					dst[out_w + i] = src[in_w + x];
					dst[out_w * 2 + i] = src[in_w * 2 + x];
				}
			}
			dst += out_w * 3;
		}
	}

	kfree(x_map);
	kfree(y_map);
	return 0;
}

int rgbline_roi_resize_rgbline_version2(u8 *input, int in_h, int in_w, int roi_x,
					u16 roi_y, u16 roi_h, u16 roi_w,
					u8 *output, u16 out_h, u16 out_w)
{
	u16 *x_map;
	u16 *y_map;
	u8 *src;
	u8 *dst;
	u8 *row0;
	u8 *row1;
	u8 *row2;
	u32 acc;
	u32 step;
	u32 i;
	u32 n;
	u32 x0;
	u32 x1;
	u32 x2;
	u32 x3;
	int y;
	int p;

	if (output == NULL || input == NULL) {
		if (trace_level > 0)
			printk("\0013input/output is null.\n");
		return -1;
	}
	if (in_w < roi_x + roi_w || in_h < roi_y + roi_h) {
		if (trace_level > 0)
			printk("\0013roi: out of border.\n");
		return -1;
	}

	if (roi_w == out_w && roi_h == out_h) {
		src = input + roi_y * in_w * 3 + roi_x;
		if (out_h == 0)
			return 0;
		dst = output;
		for (y = 0; y < out_h; y++) {
			for (p = 0; p < 3; p++) {
				memcpy(dst, src + p * in_w, out_w);
				dst += out_w;
			}
			src += in_w * 3;
		}
		return 0;
	}

	x_map = kmalloc(out_w * 2, GFP_KERNEL);
	if (x_map == NULL)
		return -1;
	y_map = kmalloc(out_h * 2, GFP_KERNEL);
	if (y_map == NULL) {
		kfree(x_map);
		return -1;
	}

	step = __aeabi_idiv((u32)roi_w << 16, out_w);
	acc = 0;
	for (i = 0; i < out_w; i++) {
		if ((acc >> 16) < roi_w)
			x_map[i] = acc >> 16;
		else
			x_map[i] = roi_w - 1;
		acc += step;
	}

	step = __aeabi_idiv((u32)roi_h << 16, out_h);
	if (out_h == 0) {
		if ((out_w & 3) != 0)
			return -1;
	} else {
		acc = 0;
		for (i = 0; i < out_h; i++) {
			if ((acc >> 16) < roi_h)
				y_map[i] = acc >> 16;
			else
				y_map[i] = roi_h - 1;
			acc += step;
		}
		if ((out_w & 3) != 0)
			return -1;

		n = out_w >> 2;
		dst = output;
		for (y = 0; y < out_h; y++) {
			src = input + (y_map[y] + roi_y) * in_w * 3 + roi_x;
			row0 = src;
			row1 = src + in_w;
			row2 = src + in_w * 2;
			for (i = 0; i < n; i++) {
				x0 = x_map[i * 4];
				x1 = x_map[i * 4 + 1];
				x2 = x_map[i * 4 + 2];
				x3 = x_map[i * 4 + 3];
				*(u32 *)(dst + i * 4) =
					row0[x0] | (row0[x1] << 8) |
					(row0[x2] << 16) | (row0[x3] << 24);
				*(u32 *)(dst + n * 4 + i * 4) =
					row1[x0] | (row1[x1] << 8) |
					(row1[x2] << 16) | (row1[x3] << 24);
				*(u32 *)(dst + n * 8 + i * 4) =
					row2[x0] | (row2[x1] << 8) |
					(row2[x2] << 16) | (row2[x3] << 24);
			}
			dst += n * 12;
		}
	}

	kfree(x_map);
	kfree(y_map);
	return 0;
}

/*
 * round() from libm (the fdlibm algorithm): rounds to the nearest integer,
 * halves away from zero.
 *
 * The "huge + x > 0.0" tests raise the inexact flag in the original library.
 * They are always true for the values that reach them (|x| < 2^52), but the
 * binary makes the calls, so they are kept.
 */
double round(double x)
{
	static const double huge = 1.0e300;	/* 0x7e37e43c8800759c */
	union {
		double value;
		struct {
			u32 lo;
			u32 hi;
		} word;
	} u;
	u32 hi;
	u32 lo;
	u32 frac_mask;
	u32 sum;
	int exponent;

	u.value = x;
	hi = u.word.hi;
	lo = u.word.lo;
	exponent = (int)((hi >> 20) & 0x7ff) - 0x3ff;

	if (exponent < 20) {
		if (exponent < 0) {
			/* |x| < 1: the result is +-0 or +-1 */
			if (huge + x > 0.0) {
				hi &= 0x80000000;
				if (exponent == -1)
					hi |= 0x3ff00000;
				lo = 0;
			}
		} else {
			frac_mask = 0x000fffff >> exponent;
			if (((hi & frac_mask) | lo) == 0)
				return x;
			if (huge + x > 0.0) {
				hi += 0x00080000 >> exponent;
				hi &= ~frac_mask;
				lo = 0;
			}
		}
	} else if (exponent > 51) {
		if (exponent == 0x400)
			return x + x;	/* infinity or NaN */
		return x;
	} else {
		frac_mask = 0xffffffff >> (exponent - 20);
		if ((lo & frac_mask) == 0)
			return x;
		if (huge + x > 0.0) {
			sum = lo + (1U << (51 - exponent));
			if (sum < lo)
				hi += 1;
			lo = sum;
		}
		lo &= ~frac_mask;
	}

	u.word.hi = hi;
	u.word.lo = lo;
	return u.value;
}

/*
 * exp(x) from fdlibm (e_exp.c). The kernel builds it with soft-float, so every
 * operation is a libgcc call. The constants were compared with the literal pool
 * and with the three tables at .rodata + 0x6d8; the helper names (hi, lo, k) are
 * those of fdlibm.
 *
 * One difference from the published source: for x below u_threshold the binary
 * returns 0.0 directly instead of computing twom1000 * twom1000.
 */
double __ieee754_exp(double x)
{
	static const double ln2_hi[2] = {
		6.93147180369123816490e-01,	/* 0x3fe62e42 0xfee00000 */
		-6.93147180369123816490e-01,
	};
	static const double ln2_lo[2] = {
		1.90821492927058770002e-10,	/* 0x3dea39ef 0x35793c76 */
		-1.90821492927058770002e-10,
	};
	static const double half[2] = { 0.5, -0.5 };
	const double huge_val = 1.0e+300;	/* 0x7e37e43c 0x8800759c */
	const double twom1000 = 9.33263618503218878990e-302;	/* 2^-1000 */
	const double o_threshold = 7.09782712893383973096e+02;	/* 0x40862e42 0xfefa39ef */
	const double u_threshold = -7.45133219101941108420e+02;	/* 0xc0874910 0xd52d3051 */
	const double inv_ln2 = 1.44269504088896338700e+00;	/* 0x3ff71547 0x652b82fe */
	const double p1 = 1.66666666666666019037e-01;	/* 0x3fc55555 0x5555553e */
	const double p2 = -2.77777777770155933842e-03;	/* 0xbf66c16c 0x16bebd93 */
	const double p3 = 6.61375632143793436117e-05;	/* 0x3f11566a 0xaf25de2c */
	const double p4 = -1.65339022054652515390e-06;	/* 0xbebbbd41 0xc5d26bf1 */
	const double p5 = 4.13813679705723846039e-08;	/* 0x3e663769 0x72bea4d0 */
	union {
		double d;
		u32 w[2];	/* little endian: w[1] has the sign and exponent */
	} u;
	double hi = 0.0;
	double lo = 0.0;
	double c;
	double t;
	double y;
	int k = 0;
	int sign;
	u32 hx;

	u.d = x;
	hx = u.w[1];
	sign = hx >> 31;
	hx &= 0x7fffffff;

	/* overflow, underflow, infinity and NaN */
	if (hx >= 0x40862e42) {
		if (hx >= 0x7ff00000) {
			if (((hx & 0xfffff) | u.w[0]) != 0)
				return x + x;
			return sign == 0 ? x : 0.0;
		}
		if (x > o_threshold)
			return huge_val * huge_val;
		if (x < u_threshold)
			return 0.0;
	}

	/* reduce x to [-0.5 * ln2, 0.5 * ln2] */
	if (hx > 0x3fd62e42) {
		if (hx < 0x3ff0a2b2) {
			hi = x - ln2_hi[sign];
			lo = ln2_lo[sign];
			k = 1 - sign - sign;
		} else {
			k = (int)(inv_ln2 * x + half[sign]);
			t = k;
			hi = x - t * ln2_hi[0];
			lo = t * ln2_lo[0];
		}
		x = hi - lo;
	} else if (hx < 0x3e300000) {
		if (huge_val + x > 1.0)
			return 1.0 + x;
	}

	t = x * x;
	c = x - t * (p1 + t * (p2 + t * (p3 + t * (p4 + t * p5))));
	if (k == 0)
		return 1.0 - ((x * c) / (c - 2.0) - x);

	y = 1.0 - ((lo - (x * c) / (2.0 - c)) - hi);

	/* add k to the exponent of y */
	u.d = y;
	if (k >= -1021) {
		u.w[1] += (u32)k << 20;
		return u.d;
	}
	u.w[1] += (u32)(k + 1000) << 20;
	return u.d * twom1000;
}

double exp(double x)
{
	return __ieee754_exp(x);
}

/*
 * g_npu_dma_pool (0x40 bytes): +0x0 vaddr, +0x4 paddr, +0x8 total size,
 * +0xc free size, +0x10 free list, +0x18 used list, +0x20 mutex,
 * +0x2c initialised flag, +0x30 ion client, +0x34 ion handle,
 * +0x38 dma-buf fd, +0x3c dma object (0x20 bytes).
 * Free-list node (0x14 bytes): +0x0 size, +0x4 start, +0x8 end, +0xc list.
 *
 * Suspected vendor bugs, kept:
 * - vaddr and free_node are uninitialised when ion_alloc() fails, and free_node
 *   also when any step before its kmalloc() fails. The stock error path tests
 *   and frees whatever the caller left in r8 and r9.
 *   Both start as NULL here, a deliberate difference from stock: with this
 *   compiler the leftover value was stack data, which kfree() would take.
 * - when the dma object cannot be allocated, the function returns with the pool
 *   mutex held.
 * - when ion_map_kernel() returns an ERR_PTR, the error path still calls
 *   ion_unmap_kernel().
 * - the error path clears the pool, including the locked mutex, and then
 *   unlocks it. The dma-buf fd is not closed.
 *
 * Uncertain: alloc_data is a 28-byte local that the stock fills and never
 * reads. Its type is unknown; only its first four words are set.
 */
int npu_dma_pool_init(struct ion_client *client, unsigned long size)
{
	static struct lock_class_key pool_mutex_key;
	struct ion_handle *handle;
	void *vaddr = NULL;
	u8 *free_node = NULL;
	u8 *obj;
	unsigned long paddr;
	size_t len;
	u32 alloc_data[7];
	int fd;

	if (client == NULL) {
		if (trace_level > 0)
			printk("\0013%s: invalid client parameter!\n",
			       "npu_dma_pool_init");
		return -EINVAL;
	}
	if (size == 0 || *(u32 *)(g_npu_dma_pool + 0x2c) != 0) {
		if (trace_level > 0)
			printk("\0013%s: npu dma pool is already initialized or size is 0!\n",
			       "npu_dma_pool_init");
		return -1;
	}

	memset(g_npu_dma_pool, 0, 0x40);
	memset(alloc_data, 0, sizeof(alloc_data));
	__mutex_init((struct mutex *)(g_npu_dma_pool + 0x20),
		     "&g_npu_dma_pool.pool_mutex", &pool_mutex_key);
	mutex_lock((struct mutex *)(g_npu_dma_pool + 0x20));
	INIT_LIST_HEAD((struct list_head *)(g_npu_dma_pool + 0x10));
	INIT_LIST_HEAD((struct list_head *)(g_npu_dma_pool + 0x18));

	obj = kzalloc(0x20, GFP_KERNEL);
	*(u8 **)(g_npu_dma_pool + 0x3c) = obj;
	if (obj == NULL) {
		if (trace_level > 0)
			printk("\0013%s: failed to allocate g_npu_dma_pool.obj\n",
			       "npu_dma_pool_init");
		return -1;
	}

	size &= ~0x1fUL;
	if (trace_level > 2)
		printk("\0013size: %lu\n", size);

	alloc_data[0] = size;
	alloc_data[1] = 0x20;
	alloc_data[2] = 0xff;
	alloc_data[3] = 4;
	handle = ion_alloc(client, size, 0x20, 0xff, 4);
	if (IS_ERR_OR_NULL(handle)) {
		if (trace_level > 0)
			printk("\0013%s: ion_alloc failed!\n",
			       "npu_dma_pool_init");
		goto fail;
	}

	vaddr = ion_map_kernel(client, handle);
	if (IS_ERR_OR_NULL(vaddr)) {
		if (trace_level > 0)
			printk("\0013%s: ion_map_kernel failed!\n",
			       "npu_dma_pool_init");
		goto fail;
	}

	if (ion_phys(client, handle, &paddr, &len) != 0) {
		if (trace_level > 0)
			printk("\0013%s: ion_phys failed!\n",
			       "npu_dma_pool_init");
		goto fail;
	}
	if ((paddr & 0x1f) != 0) {
		if (trace_level > 0)
			printk("\0013%s: physical address not 32-byte aligned: 0x%lx!\n",
			       "npu_dma_pool_init", paddr);
		goto fail;
	}
	if (trace_level > 0)
		printk("\0013******************************\n");

	fd = ion_share_dma_buf_fd(client, handle);
	*(int *)(g_npu_dma_pool + 0x38) = fd;
	if (fd < 0) {
		if (trace_level > 0)
			printk("\0013%s ion_share_dma_buf_fd failed(%d)\n",
			       "npu_dma_pool_init", fd);
		goto fail;
	}

	*(void **)g_npu_dma_pool = vaddr;
	*(u32 *)(g_npu_dma_pool + 0x4) = paddr;
	*(u32 *)(g_npu_dma_pool + 0x8) = size;
	*(u32 *)(g_npu_dma_pool + 0xc) = size;
	*(struct ion_handle **)(g_npu_dma_pool + 0x34) = handle;
	*(struct ion_client **)(g_npu_dma_pool + 0x30) = client;

	obj = *(u8 **)(g_npu_dma_pool + 0x3c);
	*(struct ion_handle **)(obj + 0x14) = handle;
	*(void **)obj = vaddr;
	*(u32 *)(obj + 0x4) = paddr;
	*(u32 *)(obj + 0x8) = size;
	*(int *)(obj + 0xc) = *(int *)(g_npu_dma_pool + 0x38);

	free_node = kmalloc(0x14, GFP_KERNEL);
	if (free_node == NULL) {
		if (trace_level > 0)
			printk("\0013%s: npu dma pool drv_malloc free_node failed!\n",
			       "npu_dma_pool_init");
		*(u32 *)(g_npu_dma_pool + 0x2c) = 0;
		goto fail;
	}
	*(u32 *)(free_node + 0x4) = 0;
	*(u32 *)(free_node + 0x8) = size;
	*(u32 *)free_node = size;
	list_add_tail((struct list_head *)(free_node + 0xc),
		      (struct list_head *)(g_npu_dma_pool + 0x10));

	if (npu_add_dma_object_list(*(void **)(g_npu_dma_pool + 0x3c)) != 0) {
		if (trace_level > 0)
			printk("\0013%s: failed to register dma object\n",
			       "npu_dma_pool_init");
		goto fail;
	}

	*(u32 *)(g_npu_dma_pool + 0x2c) = 1;
	mutex_unlock((struct mutex *)(g_npu_dma_pool + 0x20));
	if (trace_level > 2)
		printk("\0013%s: npu dma pool initialized with size=%lu bytes, vaddr=%p, paddr=0x%lx\n",
		       "npu_dma_pool_init", size, *(void **)g_npu_dma_pool,
		       (unsigned long)*(u32 *)(g_npu_dma_pool + 0x4));
	return 0;

fail:
	if (*(void **)(g_npu_dma_pool + 0x3c) != NULL) {
		kfree(*(void **)(g_npu_dma_pool + 0x3c));
		*(void **)(g_npu_dma_pool + 0x3c) = NULL;
	}
	if (free_node != NULL)
		kfree(free_node);
	if (vaddr != NULL && !IS_ERR_OR_NULL(handle))
		ion_unmap_kernel(client, handle);
	if (!IS_ERR_OR_NULL(handle))
		ion_free(client, handle);
	memset(g_npu_dma_pool, 0, 0x40);
	mutex_unlock((struct mutex *)(g_npu_dma_pool + 0x20));
	return -1;
}

int npu_dma_pool_destroy(void)
{
	struct list_head *head;
	struct list_head *pos;
	struct list_head *next;
	u8 *node;

	if (*(u32 *)(g_npu_dma_pool + 0x2c) == 0) {
		if (trace_level > 0)
			printk("\0013%s: npu dma pool is not initialized!\n",
			       "npu_dma_pool_destroy");
		return -1;
	}
	if (*(u32 *)g_npu_dma_pool == 0 &&
	    *(u32 *)(g_npu_dma_pool + 0x34) == 0) {
		if (trace_level > 0)
			printk("\0013%s: npu dma pool already cleaned up!\n",
			       "npu_dma_pool_destroy");
		return 0;
	}

	mutex_lock((struct mutex *)(g_npu_dma_pool + 0x20));

	head = (struct list_head *)(g_npu_dma_pool + 0x18);
	pos = head->next;
	while (pos != head) {
		next = pos->next;
		node = (u8 *)pos - 0x18;
		list_del(pos);
		kfree(node);
		pos = next;
	}

	head = (struct list_head *)(g_npu_dma_pool + 0x10);
	pos = head->next;
	while (pos != head) {
		next = pos->next;
		node = (u8 *)pos - 0xc;
		list_del(pos);
		kfree(node);
		pos = next;
	}

	npu_del_dma_object_list(*(void **)(g_npu_dma_pool + 0x3c));
	kfree(*(void **)(g_npu_dma_pool + 0x3c));

	if (*(u32 *)(g_npu_dma_pool + 0x34) != 0 &&
	    *(u32 *)(g_npu_dma_pool + 0x30) != 0) {
		if (*(u32 *)g_npu_dma_pool != 0)
			ion_unmap_kernel(
				*(struct ion_client **)(g_npu_dma_pool + 0x30),
				*(struct ion_handle **)(g_npu_dma_pool + 0x34));
		ion_free(*(struct ion_client **)(g_npu_dma_pool + 0x30),
			 *(struct ion_handle **)(g_npu_dma_pool + 0x34));
		*(u32 *)(g_npu_dma_pool + 0x34) = 0;
		*(u32 *)(g_npu_dma_pool + 0x30) = 0;
		*(u32 *)g_npu_dma_pool = 0;
		*(u32 *)(g_npu_dma_pool + 0x4) = 0;
	}

	mutex_unlock((struct mutex *)(g_npu_dma_pool + 0x20));
	if (trace_level > 1)
		printk("\0013%s: npu dma pool destroyed\n",
		       "npu_dma_pool_destroy");
	memset(g_npu_dma_pool, 0, 0x40);
	return 0;
}

unsigned long npu_dma_pool_alloc(unsigned long size)
{
	struct list_head *head;
	struct list_head *pos;
	u8 *best;
	u8 *node;
	u8 *used;
	u32 aligned;
	u32 block_size;
	u32 offset;
	u32 end;
	u32 split_off;
	u32 rest;
	u32 vaddr;
	u32 paddr;

	if (*(u32 *)(g_npu_dma_pool + 0x2c) == 0) {
		if (trace_level > 0)
			printk("\0013%s: npu dma pool is not initialized!\n",
			       "npu_dma_pool_alloc");
		return 0;
	}
	if (size == 0) {
		if (trace_level > 0)
			printk("\0013%s: size is 0!\n", "npu_dma_pool_alloc");
		return 0;
	}
	if (*(u32 *)g_npu_dma_pool == 0) {
		if (trace_level > 0)
			printk("\0013%s: npu dma pool virtual address is NULL!\n",
			       "npu_dma_pool_alloc");
		return 0;
	}
	if (*(u32 *)(g_npu_dma_pool + 0x30) == 0) {
		if (trace_level > 0)
			printk("\0013%s: npu dma pool client is NULL!\n",
			       "npu_dma_pool_alloc");
		return 0;
	}

	aligned = (size + 0x1f) & ~0x1f;
	if (aligned == 0 || aligned > *(u32 *)(g_npu_dma_pool + 0x8)) {
		if (trace_level > 0)
			printk("\0013%s: invalid aligned size %lu (original %lu, pool size %lu)!\n",
			       "npu_dma_pool_alloc", (unsigned long)aligned, size,
			       (unsigned long)*(u32 *)(g_npu_dma_pool + 0x8));
		return 0;
	}

	mutex_lock((struct mutex *)(g_npu_dma_pool + 0x20));
	head = (struct list_head *)(g_npu_dma_pool + 0x10);
	best = NULL;
	pos = head->next;
	while (pos != head) {
		node = (u8 *)pos - 0xc;
		block_size = *(u32 *)node;
		if (aligned <= block_size &&
		    (best == NULL || block_size < *(u32 *)best)) {
			best = node;
			if (aligned == block_size)
				break;
		}
		pos = pos->next;
	}
	if (best == NULL) {
		if (trace_level > 0)
			printk("\0013%s: npu dma pool alloc failed! requested size=%lu bytes, free_size=%lu bytes\n",
			       "npu_dma_pool_alloc", size,
			       (unsigned long)*(u32 *)(g_npu_dma_pool + 0xc));
		mutex_unlock((struct mutex *)(g_npu_dma_pool + 0x20));
		return 0;
	}

	list_del((struct list_head *)(best + 0xc));
	offset = *(u32 *)(best + 4);
	end = *(u32 *)(best + 8);
	block_size = *(u32 *)best;
	if (block_size > aligned + 0x54) {
		node = kmalloc(0x14, GFP_KERNEL);
		if (node) {
			split_off = (offset + 0x1f + aligned) & ~0x1f;
			rest = end - split_off;
			if (rest < 0x15) {
				kfree(node);
			} else {
				memset(node, 0, 0x14);
				*(u32 *)(node + 4) = split_off;
				*(u32 *)(node + 8) = end;
				*(u32 *)node = rest;
				if (rest == 0) {
					kfree(node);
				} else {
					list_add_tail((struct list_head *)(node + 0xc),
						      head);
					block_size = split_off - offset;
					end = split_off;
				}
			}
		}
	}

	used = kmalloc(0x20, GFP_KERNEL);
	if (used == NULL) {
		if (trace_level > 0)
			printk("\0013%s: npu dma pool create pool object failed!\n",
			       "npu_dma_pool_alloc");
		node = kmalloc(0x14, GFP_KERNEL);
		if (node) {
			*(u32 *)(node + 4) = offset;
			*(u32 *)(node + 8) = end;
			*(u32 *)node = block_size;
			list_add_tail((struct list_head *)(node + 0xc), head);
		}
		mutex_unlock((struct mutex *)(g_npu_dma_pool + 0x20));
		return 0;
	}

	memset(used, 0, 0x20);
	*(u32 *)used = aligned;
	vaddr = *(u32 *)g_npu_dma_pool + offset;
	paddr = *(u32 *)(g_npu_dma_pool + 4) + offset;
	*(u32 *)(used + 8) = vaddr;
	*(u32 *)(used + 4) = paddr;
	*(u32 *)(used + 0xc) = vaddr;
	used[0x10] = 1;
	used[0x11] = 0;
	*(u32 *)(used + 0x14) = 0;
	if ((vaddr & 0x1f) != 0) {
		if (trace_level < 1)
			goto insert_used;
		/* stock omits the %p argument */
		printk("\0013%s: allocated virtual address not 32-byte aligned: %p!\n",
		       "npu_dma_pool_alloc", (void *)(unsigned long)vaddr);
	}
	if ((paddr & 0x1f) != 0 && trace_level > 0)
		/* stock omits the 0x%lx argument */
		printk("\0013%s: allocated physical address not 32-byte aligned: 0x%lx!\n",
		       "npu_dma_pool_alloc", (unsigned long)paddr);

insert_used:
	list_add_tail((struct list_head *)(used + 0x18),
		      (struct list_head *)(g_npu_dma_pool + 0x18));
	*(u32 *)(g_npu_dma_pool + 0xc) -= aligned;
	kfree(best);
	mutex_unlock((struct mutex *)(g_npu_dma_pool + 0x20));
	if (trace_level > 2)
		printk("\0013%s: allocated %lu bytes at vaddr=%p, paddr=0x%lx, offset=0x%lx, total_size=%lu, free_size=%lu\n",
		       "npu_dma_pool_alloc", (unsigned long)aligned,
		       (void *)(unsigned long)vaddr, (unsigned long)paddr,
		       (unsigned long)offset,
		       (unsigned long)*(u32 *)(g_npu_dma_pool + 0x8),
		       (unsigned long)*(u32 *)(g_npu_dma_pool + 0xc));
	return vaddr;
}

int npu_dma_pool_free(void *vaddr)
{
	struct list_head *used_head;
	struct list_head *free_head;
	struct list_head *pos;
	u8 *used;
	u8 *node;
	u8 *other;
	u32 offset;
	int found;

	if (vaddr == NULL || *(u32 *)(g_npu_dma_pool + 0x2c) == 0) {
		if (trace_level > 0)
			printk("\0013%s: npu dma pool is not initialized or vaddr is NULL!\n",
			       "npu_dma_pool_free");
		return -1;
	}
	if (*(u32 *)g_npu_dma_pool == 0) {
		if (trace_level > 0)
			printk("\0013%s: npu dma pool virtual address is NULL!\n",
			       "npu_dma_pool_free");
		return -1;
	}

	mutex_lock((struct mutex *)(g_npu_dma_pool + 0x20));
	used_head = (struct list_head *)(g_npu_dma_pool + 0x18);
	found = 0;
	used = NULL;
	pos = used_head->next;
	while (pos != used_head) {
		used = (u8 *)pos - 0x18;
		if (*(void **)(used + 8) == vaddr) {
			found = 1;
			break;
		}
		pos = pos->next;
	}
	if (!found) {
		if (trace_level > 0)
			printk("\0013%s: cannot find vaddr %p in used list! free_size=%lu bytes\n",
			       "npu_dma_pool_free", vaddr,
			       (unsigned long)*(u32 *)(g_npu_dma_pool + 0xc));
		mutex_unlock((struct mutex *)(g_npu_dma_pool + 0x20));
		return -1;
	}

	list_del((struct list_head *)(used + 0x18));
	*(u32 *)(g_npu_dma_pool + 0xc) += *(u32 *)used;

	node = kmalloc(0x14, GFP_KERNEL);
	if (node == NULL) {
		list_add_tail((struct list_head *)(used + 0x18), used_head);
		*(u32 *)(g_npu_dma_pool + 0xc) -= *(u32 *)used;
		mutex_unlock((struct mutex *)(g_npu_dma_pool + 0x20));
		return -1;
	}

	memset(node, 0, 0x14);
	offset = (u32)(unsigned long)vaddr - *(u32 *)g_npu_dma_pool;
	*(u32 *)(node + 4) = offset;
	*(u32 *)(node + 8) = *(u32 *)used + offset;
	*(u32 *)node = *(u32 *)used;
	free_head = (struct list_head *)(g_npu_dma_pool + 0x10);
	list_add_tail((struct list_head *)(node + 0xc), free_head);

	for (;;) {
		int merged = 0;

		pos = free_head->next;
		if (pos != free_head) {
			other = (u8 *)pos - 0xc;
			if (*(u32 *)(other + 8) == *(u32 *)(node + 4)) {
				*(u32 *)(other + 8) = *(u32 *)(node + 8);
				*(u32 *)other = *(u32 *)(other + 8) - *(u32 *)(other + 4);
				list_del((struct list_head *)(node + 0xc));
				kfree(node);
				node = other;
				merged = 1;
			} else {
				pos = pos->next;
				while (pos != free_head) {
					other = (u8 *)pos - 0xc;
					if (*(u32 *)(other + 8) == *(u32 *)(node + 4)) {
						*(u32 *)(other + 8) = *(u32 *)(node + 8);
						*(u32 *)other = *(u32 *)(other + 8) -
								*(u32 *)(other + 4);
						list_del((struct list_head *)(node + 0xc));
						kfree(node);
						node = other;
						merged = 1;
						break;
					}
					pos = pos->next;
				}
			}
		}
		if (merged)
			continue;

		pos = free_head->next;
		if (pos != free_head) {
			other = (u8 *)pos - 0xc;
			if (*(u32 *)(other + 4) == *(u32 *)(node + 8)) {
				*(u32 *)(node + 8) = *(u32 *)(other + 8);
				*(u32 *)node = *(u32 *)(node + 8) - *(u32 *)(node + 4);
				list_del((struct list_head *)(other + 0xc));
				kfree(other);
				merged = 1;
			} else {
				pos = pos->next;
				while (pos != free_head) {
					other = (u8 *)pos - 0xc;
					if (*(u32 *)(other + 4) == *(u32 *)(node + 8)) {
						*(u32 *)(node + 8) = *(u32 *)(other + 8);
						*(u32 *)node = *(u32 *)(node + 8) -
							       *(u32 *)(node + 4);
						list_del((struct list_head *)(other + 0xc));
						kfree(other);
						merged = 1;
						break;
					}
					pos = pos->next;
				}
			}
		}
		if (!merged)
			break;
	}

	if (trace_level > 2)
		printk("\0013%s: freed memory at vaddr=%p, size=%lu bytes, offset=0x%lx, total_size=%lu, free_size=%lu\n",
		       "npu_dma_pool_free", vaddr, (unsigned long)*(u32 *)used,
		       (unsigned long)offset,
		       (unsigned long)*(u32 *)(g_npu_dma_pool + 0x8),
		       (unsigned long)*(u32 *)(g_npu_dma_pool + 0xc));
	kfree(used);
	mutex_unlock((struct mutex *)(g_npu_dma_pool + 0x20));
	return 0;
}

unsigned long npu_dma_pool_get_free_size(void)
{
	unsigned long free_size;

	if (*(u32 *)(g_npu_dma_pool + 0x2c) == 0) {
		if (trace_level > 0)
			printk("\0013%s: npu dma pool is not initialized!\n",
			       "npu_dma_pool_get_free_size");
		return 0;
	}
	mutex_lock((struct mutex *)(g_npu_dma_pool + 0x20));
	free_size = *(u32 *)(g_npu_dma_pool + 0xc);
	mutex_unlock((struct mutex *)(g_npu_dma_pool + 0x20));
	if (trace_level > 2)
		printk("\0013%s: free_size=%lu bytes, total_size=%lu bytes, vaddr=%p, paddr=0x%lx\n",
		       "npu_dma_pool_get_free_size", free_size,
		       (unsigned long)*(u32 *)(g_npu_dma_pool + 0x8),
		       *(void **)g_npu_dma_pool, (unsigned long)*(u32 *)(g_npu_dma_pool + 0x4));
	return free_size;
}

unsigned long npu_dma_pool_get_used_size(void)
{
	unsigned long used_size;

	if (*(u32 *)(g_npu_dma_pool + 0x2c) == 0) {
		if (trace_level > 0)
			printk("\0013%s: npu dma pool is not initialized!\n",
			       "npu_dma_pool_get_used_size");
		return 0;
	}
	mutex_lock((struct mutex *)(g_npu_dma_pool + 0x20));
	used_size = *(u32 *)(g_npu_dma_pool + 0x8) - *(u32 *)(g_npu_dma_pool + 0xc);
	mutex_unlock((struct mutex *)(g_npu_dma_pool + 0x20));
	if (trace_level > 2)
		printk("\0013%s: used_size=%lu bytes, total_size=%lu bytes, free_size=%lu bytes, vaddr=%p, paddr=0x%lx\n",
		       "npu_dma_pool_get_used_size", used_size,
		       (unsigned long)*(u32 *)(g_npu_dma_pool + 0x8),
		       (unsigned long)*(u32 *)(g_npu_dma_pool + 0xc), *(void **)g_npu_dma_pool,
		       (unsigned long)*(u32 *)(g_npu_dma_pool + 0x4));
	return used_size;
}

unsigned long npu_dma_pool_vaddr2paddr(void *vaddr)
{
	struct list_head *head;
	struct list_head *pos;
	u8 *node;
	unsigned long paddr;

	if (*(u32 *)(g_npu_dma_pool + 0x2c) == 0) {
		if (trace_level > 0)
			printk("\0013%s: npu dma pool is not initialized!\n",
			       "npu_dma_pool_vaddr2paddr");
		return 0;
	}
	if (!vaddr) {
		if (trace_level > 0)
			printk("\0013%s: vaddr is NULL!\n",
			       "npu_dma_pool_vaddr2paddr");
		return 0;
	}

	mutex_lock((struct mutex *)(g_npu_dma_pool + 0x20));
	head = (struct list_head *)(g_npu_dma_pool + 0x18);
	pos = head->next;
	while (pos != head) {
		node = (u8 *)pos - 0x18;
		if (*(void **)(node + 8) == vaddr) {
			paddr = *(u32 *)(node + 4);
			mutex_unlock((struct mutex *)(g_npu_dma_pool + 0x20));
			if (paddr) {
				if (trace_level > 2)
					printk("\0013%s: vaddr=%p, paddr=0x%lx\n",
					       "npu_dma_pool_vaddr2paddr",
					       vaddr, paddr);
				return paddr;
			}
			goto not_found;
		}
		pos = pos->next;
	}
	mutex_unlock((struct mutex *)(g_npu_dma_pool + 0x20));
not_found:
	if (trace_level > 0)
		printk("\0013%s: cannot find vaddr %p in used list!\n",
		       "npu_dma_pool_vaddr2paddr", vaddr);
	return 0;
}

int NNA_Check_Model(u32 model_parse_version, u32 header_size, u32 field_08,
		    u32 field_0c, u32 model_size, u32 model_label, u32 field_18,
		    u32 field_1c, u32 field_20, u32 field_24, u32 field_28,
		    u32 field_2c, u32 model_id, int size)
{
	void **cb;
	void (*log)(const char *fmt, ...);

	(void)field_08;
	(void)field_0c;
	(void)field_18;
	(void)field_1c;
	(void)field_20;
	(void)field_24;
	(void)field_28;
	(void)field_2c;

	cb = NNE_Get_CallBackFun();
	if (cb) {
		log = (void (*)(const char *, ...))cb[0];
		if (model_parse_version == 2) {
			if (header_size == 0x30) {
				if (model_size == (u32)size) {
					if (model_label == model_id)
						return 0;
					log("NNA_Check_Model: model_id[0x%08x] and header.model_label[0x%08x] conflict.\n",
					    model_id, model_label);
					return -1;
				}
				log("NNA_Check_Model: (header.model_size != model_size)\n");
			} else {
				log("NNA_Check_Model: (header.header_size != sizeof(NNE_MODEL_HEADER))\n");
			}
		} else {
			log("NNA_Check_Model: (header.model_parse_version != %d)\n", 2);
		}
	}
	return -1;
}

int NNA_DeLoad(void *nna_handle)
{
	void **cb;
	void (*log)(const char *fmt, ...);
	void (*free_fn)(void *ptr);
	u8 *handle = nna_handle;

	cb = NNE_Get_CallBackFun();
	if (cb) {
		log = (void (*)(const char *, ...))cb[0];
		free_fn = (void (*)(void *))cb[2];
		if (!handle) {
			log("NNA_Deload: (nna_handle==NULL)\n");
		} else {
			if (*(void **)(handle + 0xc)) {
				if (NNE_Destroy_CH(*(u8 **)(handle + 0xc)) != 0) {
					log("NNA_DeLoad: NNE_Destroy_CH error.\n");
					return -1;
				}
				*(void **)(handle + 0xc) = NULL;
			}
			if (*(void **)(handle + 0x10)) {
				free_fn(*(void **)(handle + 0x10));
				*(void **)(handle + 0x10) = NULL;
			}
			if (*(void **)(handle + 0x14)) {
				free_fn(*(void **)(handle + 0x14));
				*(void **)(handle + 0x14) = NULL;
			}
			free_fn(handle);
			return 0;
		}
	}
	return -1;
}

/*
 * Creates the network channel for a model and allocates its parameter and
 * result buffers, with default parameters.
 *
 * nna_handle (0x48 bytes): +0 callback table (log, malloc, free), +4 channel id,
 * +8 model id, +0xc network handle, +0x10 input parameters, +0x14 output
 * result, +0x18 model header (0x30 bytes).
 *
 * The stock code repeats the two allocations for every model id. They are
 * grouped here by buffer sizes and defaults; the order of the calls
 * and stores is the same.
 *
 * The parameter names come from the messages of NNA_SetParam. The float
 * defaults are stored as their bit patterns, as in the stock code.
 *
 * Model 0x0a00001a gets confidence threshold 0 here, but 300 in
 * NNA_Load_DynamicMemory. Both match the stock code.
 *
 * Uncertain: the layouts of the result buffers are not known here, only sizes.
 */
int NNA_Load(int model_type, void *model, int model_len,
	     void **nna_handle, void **field_28)
{
	enum {
		PARAM_U16_DETECT_OBJECT,	/* confidence, iou, object */
		PARAM_U16_DETECT,		/* confidence, iou */
		PARAM_U16_CONFIDENCE,
		PARAM_U16_COS_DISTANCE,
		PARAM_U16_CONFIDENCE_X6,
		PARAM_FLOAT_DETECT,		/* confidence, iou */
		PARAM_FLOAT_CONFIDENCE,
	} param_kind;
	void **cb;
	void (*log)(const char *fmt, ...);
	void *(*malloc_fn)(u32 size);
	const char *no_param = "NNA_Load:\t(handle->net_input_param==NULL)\n";
	const char *no_result = "NNA_Load:\t(handle->net_output_result==NULL)\n";
	u8 *handle;
	u32 *header;
	void *param;
	void *result;
	u32 param_size;
	u32 result_size;
	int ch_id;
	int i;

	cb = NNE_Get_CallBackFun();
	if (!cb)
		return -1;

	log = (void (*)(const char *, ...))cb[0];
	malloc_fn = (void *(*)(u32))cb[1];

	if (*nna_handle) {
		log("NNA_Load: (*nna_handle != NULL)\n");
		return -1;
	}
	/* The message says "<=0", but only 0 is rejected here. */
	if (!model || model_len == 0) {
		log("NNA_Load: ((model_buffer == NULL)||(model_size<=0))\n");
		return -1;
	}

	handle = malloc_fn(0x48);
	if (!handle) {
		log("NNA_Load: handle malloc error!\n");
		return -1;
	}
	memset(handle, 0, 0x48);

	if (NNE_Create_CH(model, model_len, (int *)(handle + 0xc), &ch_id) != 0) {
		log("NNA_Load: NNE_Create_CH error!\n");
		goto fail;
	}
	if (!*(void **)(handle + 0xc)) {
		log("NNA_Load: (nna_handle->net_handle == NULL)\n");
		goto fail;
	}

	header = (u32 *)(handle + 0x18);
	NNE_Get_Model_Header(*(u32 **)(handle + 0xc), header);
	if (NNA_Check_Model(header[0], header[1], header[2], header[3],
			    header[4], header[5], header[6], header[7],
			    header[8], header[9], header[10], header[11],
			    model_type, model_len) != 0) {
		log("NNA_Load: NNA_Check_Model fail! Please check model file.\n");
		goto fail;
	}

	*(void ***)handle = cb;
	*(int *)(handle + 8) = model_type;
	*(int *)(handle + 4) = ch_id;

	switch (model_type) {
	case 0x0a000000:
	case 0x0a000001:
	case 0x0a000002:
	case 0x0a000006:
	case 0x0a000010:
	case 0x0a000015:
		param_kind = PARAM_U16_DETECT_OBJECT;
		param_size = 6;
		result_size = 0x194;
		break;
	case 0x0a000011:
		param_kind = PARAM_U16_DETECT_OBJECT;
		param_size = 6;
		result_size = 0x7d4;
		break;
	case 0x0a000013:
	case 0x0a000017:
		param_kind = PARAM_U16_DETECT_OBJECT;
		param_size = 6;
		result_size = 0xfa4;
		break;
	case 0x0a000005:
		param_kind = PARAM_U16_DETECT;
		param_size = 4;
		result_size = 0xcc;
		break;
	case 0x0a00001a:
		param_kind = PARAM_U16_DETECT;
		param_size = 4;
		result_size = 0x3ec;
		break;
	case 0x0a000007:
	case 0x0a000008:
	case 0x0a000009:
	case 0x0a00000a:
	case 0x0a00000b:
	case 0x0a00000c:
	case 0x0a00000d:
		param_kind = PARAM_FLOAT_DETECT;
		param_size = 8;
		result_size = 0x1e4;
		break;
	case 0x0a00000e:
	case 0x0a00000f:
	case 0x0a000012:
	case 0x0a000014:
	case 0x0a00001b:
	case 0x0a00001c:
	case 0x0a00001d:
	case 0x0a00001e:
	case 0x0a000020:
	case 0x0a000021:
	case 0x0a000022:
	case 0x0a000023:
	case 0x0a000024:
	case 0x0a000025:
	case 0x0a000026:
	case 0x0a000027:
	case 0x0a000028:
	case 0x0a000029:
	case 0x0a00002a:
	case 0x0a00002b:
	case 0x0a00002c:
	case 0x0a00002d:
	case 0x0a000031:
	case 0x0a000032:
	case 0x0a000033:
		param_kind = PARAM_FLOAT_DETECT;
		param_size = 8;
		result_size = 0x4b4;
		break;
	case 0x0a000016:
	case 0x0a000018:
		param_kind = PARAM_FLOAT_DETECT;
		param_size = 8;
		result_size = 0xe14;
		break;
	case 0x0a010000:
		no_param = "NNA_Load:\t(handle->FAS_param==NULL)\n";
		param_kind = PARAM_U16_CONFIDENCE;
		param_size = 2;
		result_size = 4;
		break;
	case 0x0a010001:
		param_kind = PARAM_U16_CONFIDENCE_X6;
		param_size = 0xc;
		result_size = 0x18;
		break;
	case 0x0a010002:
	case 0x0a010003:
	case 0x0a010005:
	case 0x0a010006:
		param_kind = PARAM_FLOAT_CONFIDENCE;
		param_size = 4;
		result_size = 8;
		break;
	case 0x0a010004:
		param_kind = PARAM_FLOAT_CONFIDENCE;
		param_size = 4;
		result_size = 0x44;
		break;
	case 0x0a010007:
		param_kind = PARAM_FLOAT_CONFIDENCE;
		param_size = 4;
		result_size = 0x1c;
		break;
	case 0x0a020001:
	case 0x0a020002:
		param_kind = PARAM_U16_COS_DISTANCE;
		param_size = 2;
		result_size = 0x3ea;
		break;
	default:
		log("NNA_Load: model_id error.\n");
		goto fail;
	}

	param = malloc_fn(param_size);
	*(void **)(handle + 0x10) = param;
	if (!param) {
		log(no_param);
		goto fail;
	}

	switch (param_kind) {
	case PARAM_U16_DETECT_OBJECT:
		((u16 *)param)[0] = 300;
		((u16 *)param)[1] = 3;
		((u16 *)param)[2] = 2;
		break;
	case PARAM_U16_DETECT:
		((u16 *)param)[0] = model_type == 0x0a00001a ? 0 : 300;
		((u16 *)param)[1] = 3;
		break;
	case PARAM_U16_CONFIDENCE:
	case PARAM_U16_COS_DISTANCE:
		((u16 *)param)[0] = 800;
		break;
	case PARAM_U16_CONFIDENCE_X6:
		for (i = 0; i < 6; i++)
			((u16 *)param)[i] = 500;
		break;
	case PARAM_FLOAT_DETECT:
		((u32 *)param)[0] = 0x3e800000;	/* 0.25f */
		((u32 *)param)[1] = 0x3f000000;	/* 0.5f */
		break;
	case PARAM_FLOAT_CONFIDENCE:
		((u32 *)param)[0] = 0x3e800000;	/* 0.25f */
		break;
	}

	result = malloc_fn(result_size);
	*(void **)(handle + 0x14) = result;
	if (!result) {
		log(no_result);
		goto fail;
	}
	memset(result, 0, result_size);

	*nna_handle = handle;
	*(int *)field_28 = ch_id;
	return 0;

fail:
	NNA_DeLoad(handle);
	return -1;
}

/*
 * Checks the user's thresholds for the loaded model and copies them to the
 * handle's input parameters (handle + 0x10). Handle layout: see NNA_Load.
 *
 * The stock code repeats the whole body for every model id. The ids are
 * grouped here by identical bodies; checks, messages and stores are the same.
 *
 * Suspected vendor bugs, kept as they are:
 * - models 0x0a010007, 0x0a00001a and 0x0a00001b ignore param. Their branches
 *   are a copy of the allocation code of NNA_Load: they replace the parameter
 *   and result buffers without freeing the old ones and store the defaults. If
 *   an allocation fails, NNA_DeLoad() frees the handle that the caller still
 *   holds;
 * - for model 0x0a010001 the message gets the param pointer instead of the bad
 *   value, and the values before the bad one are already stored.
 *
 * A NaN threshold passes the float checks, as in the stock code.
 */
int NNA_SetParam(void *handle, void *param)
{
	u8 *nna_handle = handle;
	void **cb;
	void (*log)(const char *fmt, ...);
	void *(*malloc_fn)(u32 size);
	const u16 *in16 = param;
	const float *in_float = param;
	u16 *net_param16;
	float *net_param_float;
	void *result;
	u32 param_size;
	u32 result_size;
	int model_id;
	int i;

	if (!nna_handle)
		return -1;

	cb = *(void ***)nna_handle;
	log = (void (*)(const char *, ...))cb[0];
	model_id = *(int *)(nna_handle + 8);
	if (!param) {
		log("NNA_SetParam: (param==NULL)\n");
		return -1;
	}

	net_param16 = *(u16 **)(nna_handle + 0x10);
	net_param_float = *(float **)(nna_handle + 0x10);

	switch (model_id) {
	/* u16 confidence, iou, object */
	case 0x0a000000:
	case 0x0a000001:
	case 0x0a000002:
	case 0x0a000006:
	case 0x0a000010:
	case 0x0a000011:
	case 0x0a000013:
	case 0x0a000015:
	case 0x0a000017:
		if (in16[0] > 1000) {
			log("NNA_SetParam: confidence_threshold=%d support:[0,1000]\n",
			    in16[0]);
			return -1;
		}
		if (in16[1] > 10) {
			log("NNA_SetParam: iou_threshold=%d support:[0,10]\n",
			    in16[1]);
			return -1;
		}
		if (in16[2] > 2) {
			log("NNA_SetParam: object=%d support:[0,2]\n", in16[2]);
			return -1;
		}
		net_param16[0] = in16[0];
		net_param16[1] = in16[1];
		net_param16[2] = in16[2];
		return 0;

	/* u16 confidence, iou */
	case 0x0a000005:
		if (in16[0] > 1000) {
			log("NNA_SetParam: confidence_threshold=%d support:[0,1000]\n",
			    in16[0]);
			return -1;
		}
		if (in16[1] > 10) {
			log("NNA_SetParam: iou_threshold=%d support:[0,10]\n",
			    in16[1]);
			return -1;
		}
		net_param16[0] = in16[0];
		net_param16[1] = in16[1];
		return 0;

	/* u16 confidence */
	case 0x0a010000:
		if (in16[0] > 1000) {
			log("NNA_SetParam: confidence_threshold=%d support:[0,1000]\n",
			    in16[0]);
			return -1;
		}
		net_param16[0] = in16[0];
		return 0;

	/* six u16 confidence values */
	case 0x0a010001:
		for (i = 0; i < 6; i++) {
			if (in16[i] > 1000) {
				log("NNA_SetParam: confidence_threshold=%d support:[0,1000]\n",
				    param);
				return -1;
			}
			net_param16[i] = in16[i];
		}
		return 0;

	/* u16 cosine distance */
	case 0x0a020001:
	case 0x0a020002:
		if (in16[0] > 1000) {
			log("NNA_SetParam: cos_distance_threshold=%d support:[0,1000]\n",
			    in16[0]);
			return -1;
		}
		net_param16[0] = in16[0];
		return 0;

	/* float confidence */
	case 0x0a010002:
	case 0x0a010003:
	case 0x0a010004:
	case 0x0a010005:
	case 0x0a010006:
		if (in_float[0] < 0.0f || in_float[0] > 1.0f) {
			log("NNA_SetParam: confidence_threshold=%f support:[0,1]\n",
			    in_float[0]);
			return -1;
		}
		net_param_float[0] = in_float[0];
		return 0;

	/* float confidence, iou */
	case 0x0a000007:
	case 0x0a000008:
	case 0x0a000009:
	case 0x0a00000a:
	case 0x0a00000b:
	case 0x0a00000c:
	case 0x0a00000d:
	case 0x0a00000e:
	case 0x0a00000f:
	case 0x0a000012:
	case 0x0a000014:
	case 0x0a000016:
	case 0x0a000018:
	case 0x0a00001c:
	case 0x0a00001d:
	case 0x0a00001e:
	case 0x0a000020:
	case 0x0a000021:
	case 0x0a000022:
	case 0x0a000023:
	case 0x0a000024:
	case 0x0a000025:
	case 0x0a000026:
	case 0x0a000027:
	case 0x0a000028:
	case 0x0a000029:
	case 0x0a00002a:
	case 0x0a00002b:
	case 0x0a00002c:
	case 0x0a00002d:
	case 0x0a000031:
	case 0x0a000032:
	case 0x0a000033:
		if (in_float[0] < 0.0f || in_float[0] > 1.0f) {
			log("NNA_SetParam: confidence_threshold=%f support:[0,1]\n",
			    in_float[0]);
			return -1;
		}
		if (in_float[1] < 0.0f || in_float[1] > 1.0f) {
			log("NNA_SetParam: iou_threshold=%f support:[0,1]\n",
			    in_float[1]);
			return -1;
		}
		net_param_float[0] = in_float[0];
		net_param_float[1] = in_float[1];
		return 0;

	/* new buffers with the default parameters */
	case 0x0a010007:
		param_size = 4;
		result_size = 0x1c;
		break;
	case 0x0a00001a:
		param_size = 4;
		result_size = 0x3ec;
		break;
	case 0x0a00001b:
		param_size = 8;
		result_size = 0x4b4;
		break;

	default:
		log("NNA_SetParam: handle->model_id error.\n");
		return -1;
	}

	malloc_fn = (void *(*)(u32))cb[1];
	net_param16 = malloc_fn(param_size);
	*(void **)(nna_handle + 0x10) = net_param16;
	if (!net_param16) {
		log("NNA_Load:\t(handle->net_input_param==NULL)\n");
		NNA_DeLoad(nna_handle);
		return -1;
	}

	if (model_id == 0x0a00001a) {
		net_param16[0] = 300;
		net_param16[1] = 3;
	} else {
		net_param_float = (float *)net_param16;
		net_param_float[0] = 0.25f;
		if (model_id == 0x0a00001b)
			net_param_float[1] = 0.5f;
	}

	result = malloc_fn(result_size);
	*(void **)(nna_handle + 0x14) = result;
	if (!result) {
		log("NNA_Load:\t(handle->net_output_result==NULL)\n");
		NNA_DeLoad(nna_handle);
		return -1;
	}
	memset(result, 0, result_size);
	return 0;
}

int NNA_GetParam(void *handle, void *param)
{
	u32 model_id;
	size_t n;

	if (!handle)
		return -1;

	model_id = *(u32 *)((u8 *)handle + 8);
	if (model_id - 0x0a000000 <= 2) {
		n = 6;
	} else if (model_id == 0x0a000005) {
		n = 4;
	} else if (model_id == 0x0a010000 || model_id == 0x0a020001) {
		n = 2;
	} else if (model_id == 0x0a000006) {
		n = 6;
	} else if (model_id == 0x0a010001) {
		n = 12;
	} else if (model_id - 0x0a010002 <= 5) {
		n = 4;
	} else if (model_id - 0x0a000007 <= 8) {
		n = 8;
	} else if (model_id - 0x0a000010 <= 1) {
		n = 6;
	} else if (model_id == 0x0a000012) {
		n = 8;
	} else if (model_id == 0x0a000013) {
		n = 6;
	} else if (model_id == 0x0a000014) {
		n = 8;
	} else if (model_id == 0x0a000015) {
		n = 6;
	} else if (model_id == 0x0a000016) {
		n = 8;
	} else if (model_id == 0x0a000017) {
		n = 6;
	} else if (model_id == 0x0a000018) {
		n = 8;
	} else if (model_id == 0x0a00001a) {
		n = 4;
	} else if (model_id - 0x0a00001b <= 24 &&
		   ((0x01c7ffefu >> (model_id - 0x0a00001b)) & 1)) {
		n = 8;
	} else if (model_id == 0x0a020002) {
		n = 2;
	} else {
		((void (*)(const char *))**(void ***)handle)(
			"NNA_GetParam: model_id error.\n");
		return -1;
	}

	memcpy(param, *(void **)((u8 *)handle + 0x10), n);
	return 0;
}

/*
 * Runs one frame through the network of nna_handle on the interrupt path, then
 * calls the post-processing function of its model.
 *
 * Layouts read from the disassembly:
 *   nna_handle    +0x00 table {log, alloc, free}, +0x08 model_id,
 *                 +0x0c handle for NNE_Run_Interrupt()
 *   pFrame        +0x00 pData, +0x04 pa, +0x08 size
 *   both blobs    0x1e4 bytes: count +0x00, then 40-byte blobs from +0x04:
 *                 data +0x00, pa +0x04, size +0x08, width +0x0c, height +0x10,
 *                 channels +0x14, scale +0x18, memory_type +0x24
 * The size and memory_type names come from nne_pre_process_ForInterrupt(),
 * which checks the size against w * h * c.
 * The other words of the input blob are not initialised, as in the stock code.
 *
 * The stock code repeats the size setup, the NNE_Run_Interrupt() call and the
 * post-processing once per model id. The 55 copies differ only in the size
 * variables, the post-processing function and its message, so they are merged
 * here.
 *
 * Suspected vendor bugs, kept: model 0x0a000020 has a branch, but the check at
 * the top rejects its id, so the branch is never reached. The messages for
 * 0x0a000022, 0x0a000023, 0x0a000025, 0x0a000028 and 0x0a00002d name
 * yolo_detect_post_process(), which is not the function that failed.
 *
 * Uncertain: that blob +0x18 is a scale in the input blob too, as it is in the
 * output blobs.
 */
int NNA_Process(void *nna_handle, void *pFrame)
{
	u32 input_blobs[0x1e4 / 4];
	u32 output_blobs[0x1e4 / 4];
	void (*log)(const char *fmt, ...);
	int model_id;
	u32 pData;
	u32 pa;

	if (!nna_handle)
		return -1;
	log = **(void (***)(const char *, ...))nna_handle;
	model_id = *(int *)((u8 *)nna_handle + 8);

	if (!pFrame || *(u32 *)pFrame == 0 ||
	    *(u32 *)((u8 *)pFrame + 4) % 4 != 0) {
		log("NNA_Process: ((pFrame == NULL) || (pFrame->pData == NULL) || (pFrame->pa % 4 != 0))\n");
		return -1;
	}
	pData = *(u32 *)pFrame;
	pa = *(u32 *)((u8 *)pFrame + 4);

	switch (model_id) {
	case 0x0a000000 ... 0x0a000002:
	case 0x0a000005 ... 0x0a000018:
	case 0x0a00001a ... 0x0a00001e:
	case 0x0a000021 ... 0x0a00002d:
	case 0x0a000031 ... 0x0a000033:
	case 0x0a010000 ... 0x0a010007:
	case 0x0a020001 ... 0x0a020002:
		break;
	default:
		log("NNA_Process: nna_handle->model_id error.\n");
		return -1;
	}

	input_blobs[0] = 1;
	input_blobs[1] = pData;
	input_blobs[2] = pa;
	input_blobs[3] = *(u32 *)((u8 *)pFrame + 8);
	input_blobs[7] = 1;
	input_blobs[10] = 0;

	switch (model_id) {
	case 0x0a000000:
		input_blobs[4] = PersonFaceDet320_test_frame_w;
		input_blobs[5] = PersonFaceDet320_test_frame_h;
		input_blobs[6] = PersonFaceDet320_test_frame_c;
		break;
	case 0x0a000001:
		input_blobs[4] = PersonFaceDet480_test_frame_w;
		input_blobs[5] = PersonFaceDet480_test_frame_h;
		input_blobs[6] = PersonFaceDet480_test_frame_c;
		break;
	case 0x0a000002:
		input_blobs[4] = PersonFaceDet640_test_frame_w;
		input_blobs[5] = PersonFaceDet640_test_frame_h;
		input_blobs[6] = PersonFaceDet640_test_frame_c;
		break;
	case 0x0a000005:
		input_blobs[4] = FaceDet_test_frame_w;
		input_blobs[5] = FaceDet_test_frame_h;
		input_blobs[6] = FaceDet_test_frame_c;
		break;
	case 0x0a000006:
		input_blobs[4] = PetPersonDet320_test_frame_w;
		input_blobs[5] = PetPersonDet320_test_frame_h;
		input_blobs[6] = PetPersonDet320_test_frame_c;
		break;
	case 0x0a000007:
		input_blobs[4] = model_0A000007_test_frame_w;
		input_blobs[5] = model_0A000007_test_frame_h;
		input_blobs[6] = model_0A000007_test_frame_c;
		break;
	case 0x0a000008:
		input_blobs[4] = model_0A000008_test_frame_w;
		input_blobs[5] = model_0A000008_test_frame_h;
		input_blobs[6] = model_0A000008_test_frame_c;
		break;
	case 0x0a000009:
		input_blobs[4] = model_0A000009_test_frame_w;
		input_blobs[5] = model_0A000009_test_frame_h;
		input_blobs[6] = model_0A000009_test_frame_c;
		break;
	case 0x0a00000a:
		input_blobs[4] = model_0A00000A_test_frame_w;
		input_blobs[5] = model_0A00000A_test_frame_h;
		input_blobs[6] = model_0A00000A_test_frame_c;
		break;
	case 0x0a00000b:
		input_blobs[4] = model_0A00000B_test_frame_w;
		input_blobs[5] = model_0A00000B_test_frame_h;
		input_blobs[6] = model_0A00000B_test_frame_c;
		break;
	case 0x0a00000c:
		input_blobs[4] = model_0A00000C_test_frame_w;
		input_blobs[5] = model_0A00000C_test_frame_h;
		input_blobs[6] = model_0A00000C_test_frame_c;
		break;
	case 0x0a00000d:
		input_blobs[4] = model_0A00000D_test_frame_w;
		input_blobs[5] = model_0A00000D_test_frame_h;
		input_blobs[6] = model_0A00000D_test_frame_c;
		break;
	case 0x0a00000e:
		input_blobs[4] = model_0A00000E_test_frame_w;
		input_blobs[5] = model_0A00000E_test_frame_h;
		input_blobs[6] = model_0A00000E_test_frame_c;
		break;
	case 0x0a00000f:
		input_blobs[4] = model_0A00000F_test_frame_w;
		input_blobs[5] = model_0A00000F_test_frame_h;
		input_blobs[6] = model_0A00000F_test_frame_c;
		break;
	case 0x0a000010:
		input_blobs[4] = model_0A000010_test_frame_w;
		input_blobs[5] = model_0A000010_test_frame_h;
		input_blobs[6] = model_0A000010_test_frame_c;
		break;
	case 0x0a000011:
		input_blobs[4] = model_0A000011_test_frame_w;
		input_blobs[5] = model_0A000011_test_frame_h;
		input_blobs[6] = model_0A000011_test_frame_c;
		break;
	case 0x0a000012:
		input_blobs[4] = model_0A000012_test_frame_w;
		input_blobs[5] = model_0A000012_test_frame_h;
		input_blobs[6] = model_0A000012_test_frame_c;
		break;
	case 0x0a000013:
		input_blobs[4] = model_0A000013_test_frame_w;
		input_blobs[5] = model_0A000013_test_frame_h;
		input_blobs[6] = model_0A000013_test_frame_c;
		break;
	case 0x0a000014:
		input_blobs[4] = model_0A000014_test_frame_w;
		input_blobs[5] = model_0A000014_test_frame_h;
		input_blobs[6] = model_0A000014_test_frame_c;
		break;
	case 0x0a000015:
		input_blobs[4] = model_0A000015_test_frame_w;
		input_blobs[5] = model_0A000015_test_frame_h;
		input_blobs[6] = model_0A000015_test_frame_c;
		break;
	case 0x0a000016:
		input_blobs[4] = model_0A000016_test_frame_w;
		input_blobs[5] = model_0A000016_test_frame_h;
		input_blobs[6] = model_0A000016_test_frame_c;
		break;
	case 0x0a000017:
		input_blobs[4] = model_0A000017_test_frame_w;
		input_blobs[5] = model_0A000017_test_frame_h;
		input_blobs[6] = model_0A000017_test_frame_c;
		break;
	case 0x0a000018:
		input_blobs[4] = model_0A000018_test_frame_w;
		input_blobs[5] = model_0A000018_test_frame_h;
		input_blobs[6] = model_0A000018_test_frame_c;
		break;
	case 0x0a00001a:
		input_blobs[4] = model_0A00001A_test_frame_w;
		input_blobs[5] = model_0A00001A_test_frame_h;
		input_blobs[6] = model_0A00001A_test_frame_c;
		break;
	case 0x0a00001b:
		input_blobs[4] = model_0A00001B_test_frame_w;
		input_blobs[5] = model_0A00001B_test_frame_h;
		input_blobs[6] = model_0A00001B_test_frame_c;
		break;
	case 0x0a00001c:
		input_blobs[4] = model_0A00001C_test_frame_w;
		input_blobs[5] = model_0A00001C_test_frame_h;
		input_blobs[6] = model_0A00001C_test_frame_c;
		break;
	case 0x0a00001d:
		input_blobs[4] = model_0A00001D_test_frame_w;
		input_blobs[5] = model_0A00001D_test_frame_h;
		input_blobs[6] = model_0A00001D_test_frame_c;
		break;
	case 0x0a00001e:
		input_blobs[4] = model_0A00001E_test_frame_w;
		input_blobs[5] = model_0A00001E_test_frame_h;
		input_blobs[6] = model_0A00001E_test_frame_c;
		break;
	case 0x0a000020:
		input_blobs[4] = model_0A000020_test_frame_w;
		input_blobs[5] = model_0A000020_test_frame_h;
		input_blobs[6] = model_0A000020_test_frame_c;
		break;
	case 0x0a000021:
		input_blobs[4] = model_0A000021_test_frame_w;
		input_blobs[5] = model_0A000021_test_frame_h;
		input_blobs[6] = model_0A000021_test_frame_c;
		break;
	case 0x0a000022:
		input_blobs[4] = model_0A000022_test_frame_w;
		input_blobs[5] = model_0A000022_test_frame_h;
		input_blobs[6] = model_0A000022_test_frame_c;
		break;
	case 0x0a000023:
		input_blobs[4] = model_0A000023_test_frame_w;
		input_blobs[5] = model_0A000023_test_frame_h;
		input_blobs[6] = model_0A000023_test_frame_c;
		break;
	case 0x0a000024:
		input_blobs[4] = model_0A000024_test_frame_w;
		input_blobs[5] = model_0A000024_test_frame_h;
		input_blobs[6] = model_0A000024_test_frame_c;
		break;
	case 0x0a000025:
		input_blobs[4] = model_0A000025_test_frame_w;
		input_blobs[5] = model_0A000025_test_frame_h;
		input_blobs[6] = model_0A000025_test_frame_c;
		break;
	case 0x0a000026:
		input_blobs[4] = model_0A000026_test_frame_w;
		input_blobs[5] = model_0A000026_test_frame_h;
		input_blobs[6] = model_0A000026_test_frame_c;
		break;
	case 0x0a000027:
		input_blobs[4] = model_0A000027_test_frame_w;
		input_blobs[5] = model_0A000027_test_frame_h;
		input_blobs[6] = model_0A000027_test_frame_c;
		break;
	case 0x0a000028:
		input_blobs[4] = model_0A000028_test_frame_w;
		input_blobs[5] = model_0A000028_test_frame_h;
		input_blobs[6] = model_0A000028_test_frame_c;
		break;
	case 0x0a000029:
		input_blobs[4] = model_0A000029_test_frame_w;
		input_blobs[5] = model_0A000029_test_frame_h;
		input_blobs[6] = model_0A000029_test_frame_c;
		break;
	case 0x0a00002a:
		input_blobs[4] = model_0A00002A_test_frame_w;
		input_blobs[5] = model_0A00002A_test_frame_h;
		input_blobs[6] = model_0A00002A_test_frame_c;
		break;
	case 0x0a00002b:
		input_blobs[4] = model_0A00002B_test_frame_w;
		input_blobs[5] = model_0A00002B_test_frame_h;
		input_blobs[6] = model_0A00002B_test_frame_c;
		break;
	case 0x0a00002c:
		input_blobs[4] = model_0A00002C_test_frame_w;
		input_blobs[5] = model_0A00002C_test_frame_h;
		input_blobs[6] = model_0A00002C_test_frame_c;
		break;
	case 0x0a00002d:
		input_blobs[4] = model_0A00002D_test_frame_w;
		input_blobs[5] = model_0A00002D_test_frame_h;
		input_blobs[6] = model_0A00002D_test_frame_c;
		break;
	case 0x0a000031:
		input_blobs[4] = model_0A000031_test_frame_w;
		input_blobs[5] = model_0A000031_test_frame_h;
		input_blobs[6] = model_0A000031_test_frame_c;
		break;
	case 0x0a000032:
		input_blobs[4] = model_0A000032_test_frame_w;
		input_blobs[5] = model_0A000032_test_frame_h;
		input_blobs[6] = model_0A000032_test_frame_c;
		break;
	case 0x0a000033:
		input_blobs[4] = model_0A000033_test_frame_w;
		input_blobs[5] = model_0A000033_test_frame_h;
		input_blobs[6] = model_0A000033_test_frame_c;
		break;
	case 0x0a010000:
		input_blobs[4] = FAS_test_frame_w;
		input_blobs[5] = FAS_test_frame_h;
		input_blobs[6] = FAS_test_frame_c;
		break;
	case 0x0a010001:
		input_blobs[4] = FaceAttrsCls_test_frame_w;
		input_blobs[5] = FaceAttrsCls_test_frame_h;
		input_blobs[6] = FaceAttrsCls_test_frame_c;
		break;
	case 0x0a010002:
		input_blobs[4] = model_0A010002_test_frame_w;
		input_blobs[5] = model_0A010002_test_frame_h;
		input_blobs[6] = model_0A010002_test_frame_c;
		break;
	case 0x0a010003:
		input_blobs[4] = model_0A010003_test_frame_w;
		input_blobs[5] = model_0A010003_test_frame_h;
		input_blobs[6] = model_0A010003_test_frame_c;
		break;
	case 0x0a010004:
		input_blobs[4] = model_0A010004_test_frame_w;
		input_blobs[5] = model_0A010004_test_frame_h;
		input_blobs[6] = model_0A010004_test_frame_c;
		break;
	case 0x0a010005:
		input_blobs[4] = model_0A010005_test_frame_w;
		input_blobs[5] = model_0A010005_test_frame_h;
		input_blobs[6] = model_0A010005_test_frame_c;
		break;
	case 0x0a010006:
		input_blobs[4] = model_0A010006_test_frame_w;
		input_blobs[5] = model_0A010006_test_frame_h;
		input_blobs[6] = model_0A010006_test_frame_c;
		break;
	case 0x0a010007:
		input_blobs[4] = model_0A010007_test_frame_w;
		input_blobs[5] = model_0A010007_test_frame_h;
		input_blobs[6] = model_0A010007_test_frame_c;
		break;
	case 0x0a020001:
		input_blobs[4] = FaceRecognit_test_frame_w;
		input_blobs[5] = FaceRecognit_test_frame_h;
		input_blobs[6] = FaceRecognit_test_frame_c;
		break;
	case 0x0a020002:
		input_blobs[4] = model_0A020002_test_frame_w;
		input_blobs[5] = model_0A020002_test_frame_h;
		input_blobs[6] = model_0A020002_test_frame_c;
		break;
	default:
		log("NNA_Process: model_id error.\n");
		return -1;
	}

	if (NNE_Run_Interrupt(*(u8 **)((u8 *)nna_handle + 0xc), input_blobs,
			      output_blobs) != 0) {
		log("NNA_Process: model_id[0x%08x] NNE_Run_Interrupt return error.\n",
		    model_id);
		return -1;
	}

	switch (model_id) {
	case 0x0a000000 ... 0x0a000002:
	case 0x0a000006:
	case 0x0a000010:
	case 0x0a000015:
		if (ssd_detect_post_process(nna_handle, input_blobs,
					    output_blobs) == 0)
			return 0;
		log("NNA_Process: model_id[0x%08x] ssd_detect_post_process return error.\n",
		    model_id);
		return -1;
	case 0x0a000005:
		if (FaceDet_post_process(nna_handle, input_blobs,
					 output_blobs) == 0)
			return 0;
		log("NNA_Process: FaceDet_post_process return error.\n");
		return -1;
	case 0x0a000007 ... 0x0a00000d:
	case 0x0a00001c:
	case 0x0a000021:
		if (yolo_detect_post_process(nna_handle, input_blobs,
					     output_blobs) == 0)
			return 0;
		log("NNA_Process: model_id[0x%08x] yolo_detect_post_process return error.\n",
		    model_id);
		return -1;
	case 0x0a00000e ... 0x0a00000f:
	case 0x0a000012:
	case 0x0a000014:
	case 0x0a000016:
	case 0x0a000018:
	case 0x0a00001b:
	case 0x0a00001d ... 0x0a00001e:
	case 0x0a000020:
	case 0x0a000024:
	case 0x0a000026 ... 0x0a000027:
	case 0x0a000029 ... 0x0a00002c:
	case 0x0a000031 ... 0x0a000033:
		if (yolo_detect_post_process_case2(nna_handle, input_blobs,
						   output_blobs) == 0)
			return 0;
		log("NNA_Process: model_id[0x%08x] yolo_detect_post_process_case2 return error.\n",
		    model_id);
		return -1;
	case 0x0a000011:
	case 0x0a000013:
	case 0x0a000017:
		if (ssd_detect_post_process_case2(nna_handle, input_blobs,
						  output_blobs) == 0)
			return 0;
		log("NNA_Process: model_id[0x%08x] ssd_detect_post_process_case2 return error.\n",
		    model_id);
		return -1;
	case 0x0a00001a:
		if (ssd_detect_post_process_2class(nna_handle, input_blobs,
						   output_blobs) == 0)
			return 0;
		log("NNA_Process: model_id[0x%08x] ssd_detect_post_process_2class return error.\n",
		    model_id);
		return -1;
	case 0x0a000022:
		if (model_0A000022_post_process(nna_handle, input_blobs,
						output_blobs) == 0)
			return 0;
		log("NNA_Process: model_id[0x%08x] yolo_detect_post_process return error.\n",
		    model_id);
		return -1;
	case 0x0a000023:
	case 0x0a000025:
	case 0x0a000028:
	case 0x0a00002d:
		if (yolo_detect_post_process_case2(nna_handle, input_blobs,
						   output_blobs) == 0)
			return 0;
		log("NNA_Process: model_id[0x%08x] yolo_detect_post_process return error.\n",
		    model_id);
		return -1;
	case 0x0a010000:
		if (FAS_post_process(nna_handle, input_blobs,
				     output_blobs) == 0)
			return 0;
		log("NNA_Process: FAS_post_process return error.\n");
		return -1;
	case 0x0a010001:
		if (FaceAttrsCls_post_process(nna_handle, input_blobs,
					      output_blobs) == 0)
			return 0;
		log("NNA_Process: FaceAttrsCls_post_process return error.\n");
		return -1;
	case 0x0a010002 ... 0x0a010007:
		if (classify_post_process(nna_handle, input_blobs,
					  output_blobs) == 0)
			return 0;
		log("NNA_Process: classify_post_process return error.\n");
		return -1;
	case 0x0a020001:
		if (FaceRecognit_post_process(nna_handle, input_blobs,
					      output_blobs) == 0)
			return 0;
		log("NNA_Process: FaceRecognit_post_process return error.\n");
		return -1;
	case 0x0a020002:
		if (model_0A020002_post_process(nna_handle, input_blobs,
						output_blobs) == 0)
			return 0;
		log("NNA_Process: model_0A020002_post_process return error.\n");
		return -1;
	default:
		/* not reached: the switch above handled every other id */
		return -1;
	}
}

/*
 * Runs one frame through the network of nna_handle by polling, then
 * calls the post-processing function of its model.
 *
 * Layouts read from the disassembly:
 *   nna_handle    +0x00 table {log, alloc, free}, +0x08 model_id,
 *                 +0x0c handle for NNE_Run()
 *   pFrame        +0x00 pData, +0x04 pa, +0x08 size
 *   both blobs    0x1e4 bytes: count +0x00, then 40-byte blobs from +0x04:
 *                 data +0x00, pa +0x04, size +0x08, width +0x0c, height +0x10,
 *                 channels +0x14, scale +0x18, memory_type +0x24
 * The other words of the input blob are not initialised, as in the stock code.
 *
 * The stock code repeats the size setup, the NNE_Run() call and
 * the post-processing once per model id. The 55 copies differ only in the size
 * variables, the post-processing function and the messages, so they are merged
 * here.
 *
 * Unlike NNA_Process(), this function accepts model 0x0a000020.
 *
 * Suspected vendor bugs, kept: the messages for 0x0a000022, 0x0a000023,
 * 0x0a000025, 0x0a000028 and 0x0a00002d name yolo_detect_post_process(), which
 * is not the function that failed.
 *
 * Uncertain: that blob +0x18 is a scale in the input blob too, as it is in the
 * output blobs, and the size and memory_type names, which come from
 * nne_pre_process_ForInterrupt().
 */
int NNA_Process_Polling(void *nna_handle, void *pFrame)
{
	u32 input_blobs[0x1e4 / 4];
	u32 output_blobs[0x1e4 / 4];
	void (*log)(const char *fmt, ...);
	int model_id;
	u32 pData;
	u32 pa;

	if (!nna_handle)
		return -1;
	log = **(void (***)(const char *, ...))nna_handle;
	model_id = *(int *)((u8 *)nna_handle + 8);

	if (!pFrame || *(u32 *)pFrame == 0 ||
	    *(u32 *)((u8 *)pFrame + 4) % 4 != 0) {
		log("NNA_Process_Polling: ((pFrame == NULL) || (pFrame->pData == NULL) || (pFrame->pa % 4 != 0))\n");
		return -1;
	}
	pData = *(u32 *)pFrame;
	pa = *(u32 *)((u8 *)pFrame + 4);

	switch (model_id) {
	case 0x0a000000 ... 0x0a000002:
	case 0x0a000005 ... 0x0a000018:
	case 0x0a00001a ... 0x0a00001e:
	case 0x0a000020 ... 0x0a00002d:
	case 0x0a000031 ... 0x0a000033:
	case 0x0a010000 ... 0x0a010007:
	case 0x0a020001 ... 0x0a020002:
		break;
	default:
		log("NNA_Process_Polling: nna_handle->model_id error.\n");
		return -1;
	}

	input_blobs[0] = 1;
	input_blobs[1] = pData;
	input_blobs[2] = pa;
	input_blobs[3] = *(u32 *)((u8 *)pFrame + 8);
	input_blobs[7] = 1;
	input_blobs[10] = 0;

	switch (model_id) {
	case 0x0a000000:
		input_blobs[4] = PersonFaceDet320_test_frame_w;
		input_blobs[5] = PersonFaceDet320_test_frame_h;
		input_blobs[6] = PersonFaceDet320_test_frame_c;
		break;
	case 0x0a000001:
		input_blobs[4] = PersonFaceDet480_test_frame_w;
		input_blobs[5] = PersonFaceDet480_test_frame_h;
		input_blobs[6] = PersonFaceDet480_test_frame_c;
		break;
	case 0x0a000002:
		input_blobs[4] = PersonFaceDet640_test_frame_w;
		input_blobs[5] = PersonFaceDet640_test_frame_h;
		input_blobs[6] = PersonFaceDet640_test_frame_c;
		break;
	case 0x0a000005:
		input_blobs[4] = FaceDet_test_frame_w;
		input_blobs[5] = FaceDet_test_frame_h;
		input_blobs[6] = FaceDet_test_frame_c;
		break;
	case 0x0a000006:
		input_blobs[4] = PetPersonDet320_test_frame_w;
		input_blobs[5] = PetPersonDet320_test_frame_h;
		input_blobs[6] = PetPersonDet320_test_frame_c;
		break;
	case 0x0a000007:
		input_blobs[4] = model_0A000007_test_frame_w;
		input_blobs[5] = model_0A000007_test_frame_h;
		input_blobs[6] = model_0A000007_test_frame_c;
		break;
	case 0x0a000008:
		input_blobs[4] = model_0A000008_test_frame_w;
		input_blobs[5] = model_0A000008_test_frame_h;
		input_blobs[6] = model_0A000008_test_frame_c;
		break;
	case 0x0a000009:
		input_blobs[4] = model_0A000009_test_frame_w;
		input_blobs[5] = model_0A000009_test_frame_h;
		input_blobs[6] = model_0A000009_test_frame_c;
		break;
	case 0x0a00000a:
		input_blobs[4] = model_0A00000A_test_frame_w;
		input_blobs[5] = model_0A00000A_test_frame_h;
		input_blobs[6] = model_0A00000A_test_frame_c;
		break;
	case 0x0a00000b:
		input_blobs[4] = model_0A00000B_test_frame_w;
		input_blobs[5] = model_0A00000B_test_frame_h;
		input_blobs[6] = model_0A00000B_test_frame_c;
		break;
	case 0x0a00000c:
		input_blobs[4] = model_0A00000C_test_frame_w;
		input_blobs[5] = model_0A00000C_test_frame_h;
		input_blobs[6] = model_0A00000C_test_frame_c;
		break;
	case 0x0a00000d:
		input_blobs[4] = model_0A00000D_test_frame_w;
		input_blobs[5] = model_0A00000D_test_frame_h;
		input_blobs[6] = model_0A00000D_test_frame_c;
		break;
	case 0x0a00000e:
		input_blobs[4] = model_0A00000E_test_frame_w;
		input_blobs[5] = model_0A00000E_test_frame_h;
		input_blobs[6] = model_0A00000E_test_frame_c;
		break;
	case 0x0a00000f:
		input_blobs[4] = model_0A00000F_test_frame_w;
		input_blobs[5] = model_0A00000F_test_frame_h;
		input_blobs[6] = model_0A00000F_test_frame_c;
		break;
	case 0x0a000010:
		input_blobs[4] = model_0A000010_test_frame_w;
		input_blobs[5] = model_0A000010_test_frame_h;
		input_blobs[6] = model_0A000010_test_frame_c;
		break;
	case 0x0a000011:
		input_blobs[4] = model_0A000011_test_frame_w;
		input_blobs[5] = model_0A000011_test_frame_h;
		input_blobs[6] = model_0A000011_test_frame_c;
		break;
	case 0x0a000012:
		input_blobs[4] = model_0A000012_test_frame_w;
		input_blobs[5] = model_0A000012_test_frame_h;
		input_blobs[6] = model_0A000012_test_frame_c;
		break;
	case 0x0a000013:
		input_blobs[4] = model_0A000013_test_frame_w;
		input_blobs[5] = model_0A000013_test_frame_h;
		input_blobs[6] = model_0A000013_test_frame_c;
		break;
	case 0x0a000014:
		input_blobs[4] = model_0A000014_test_frame_w;
		input_blobs[5] = model_0A000014_test_frame_h;
		input_blobs[6] = model_0A000014_test_frame_c;
		break;
	case 0x0a000015:
		input_blobs[4] = model_0A000015_test_frame_w;
		input_blobs[5] = model_0A000015_test_frame_h;
		input_blobs[6] = model_0A000015_test_frame_c;
		break;
	case 0x0a000016:
		input_blobs[4] = model_0A000016_test_frame_w;
		input_blobs[5] = model_0A000016_test_frame_h;
		input_blobs[6] = model_0A000016_test_frame_c;
		break;
	case 0x0a000017:
		input_blobs[4] = model_0A000017_test_frame_w;
		input_blobs[5] = model_0A000017_test_frame_h;
		input_blobs[6] = model_0A000017_test_frame_c;
		break;
	case 0x0a000018:
		input_blobs[4] = model_0A000018_test_frame_w;
		input_blobs[5] = model_0A000018_test_frame_h;
		input_blobs[6] = model_0A000018_test_frame_c;
		break;
	case 0x0a00001a:
		input_blobs[4] = model_0A00001A_test_frame_w;
		input_blobs[5] = model_0A00001A_test_frame_h;
		input_blobs[6] = model_0A00001A_test_frame_c;
		break;
	case 0x0a00001b:
		input_blobs[4] = model_0A00001B_test_frame_w;
		input_blobs[5] = model_0A00001B_test_frame_h;
		input_blobs[6] = model_0A00001B_test_frame_c;
		break;
	case 0x0a00001c:
		input_blobs[4] = model_0A00001C_test_frame_w;
		input_blobs[5] = model_0A00001C_test_frame_h;
		input_blobs[6] = model_0A00001C_test_frame_c;
		break;
	case 0x0a00001d:
		input_blobs[4] = model_0A00001D_test_frame_w;
		input_blobs[5] = model_0A00001D_test_frame_h;
		input_blobs[6] = model_0A00001D_test_frame_c;
		break;
	case 0x0a00001e:
		input_blobs[4] = model_0A00001E_test_frame_w;
		input_blobs[5] = model_0A00001E_test_frame_h;
		input_blobs[6] = model_0A00001E_test_frame_c;
		break;
	case 0x0a000020:
		input_blobs[4] = model_0A000020_test_frame_w;
		input_blobs[5] = model_0A000020_test_frame_h;
		input_blobs[6] = model_0A000020_test_frame_c;
		break;
	case 0x0a000021:
		input_blobs[4] = model_0A000021_test_frame_w;
		input_blobs[5] = model_0A000021_test_frame_h;
		input_blobs[6] = model_0A000021_test_frame_c;
		break;
	case 0x0a000022:
		input_blobs[4] = model_0A000022_test_frame_w;
		input_blobs[5] = model_0A000022_test_frame_h;
		input_blobs[6] = model_0A000022_test_frame_c;
		break;
	case 0x0a000023:
		input_blobs[4] = model_0A000023_test_frame_w;
		input_blobs[5] = model_0A000023_test_frame_h;
		input_blobs[6] = model_0A000023_test_frame_c;
		break;
	case 0x0a000024:
		input_blobs[4] = model_0A000024_test_frame_w;
		input_blobs[5] = model_0A000024_test_frame_h;
		input_blobs[6] = model_0A000024_test_frame_c;
		break;
	case 0x0a000025:
		input_blobs[4] = model_0A000025_test_frame_w;
		input_blobs[5] = model_0A000025_test_frame_h;
		input_blobs[6] = model_0A000025_test_frame_c;
		break;
	case 0x0a000026:
		input_blobs[4] = model_0A000026_test_frame_w;
		input_blobs[5] = model_0A000026_test_frame_h;
		input_blobs[6] = model_0A000026_test_frame_c;
		break;
	case 0x0a000027:
		input_blobs[4] = model_0A000027_test_frame_w;
		input_blobs[5] = model_0A000027_test_frame_h;
		input_blobs[6] = model_0A000027_test_frame_c;
		break;
	case 0x0a000028:
		input_blobs[4] = model_0A000028_test_frame_w;
		input_blobs[5] = model_0A000028_test_frame_h;
		input_blobs[6] = model_0A000028_test_frame_c;
		break;
	case 0x0a000029:
		input_blobs[4] = model_0A000029_test_frame_w;
		input_blobs[5] = model_0A000029_test_frame_h;
		input_blobs[6] = model_0A000029_test_frame_c;
		break;
	case 0x0a00002a:
		input_blobs[4] = model_0A00002A_test_frame_w;
		input_blobs[5] = model_0A00002A_test_frame_h;
		input_blobs[6] = model_0A00002A_test_frame_c;
		break;
	case 0x0a00002b:
		input_blobs[4] = model_0A00002B_test_frame_w;
		input_blobs[5] = model_0A00002B_test_frame_h;
		input_blobs[6] = model_0A00002B_test_frame_c;
		break;
	case 0x0a00002c:
		input_blobs[4] = model_0A00002C_test_frame_w;
		input_blobs[5] = model_0A00002C_test_frame_h;
		input_blobs[6] = model_0A00002C_test_frame_c;
		break;
	case 0x0a00002d:
		input_blobs[4] = model_0A00002D_test_frame_w;
		input_blobs[5] = model_0A00002D_test_frame_h;
		input_blobs[6] = model_0A00002D_test_frame_c;
		break;
	case 0x0a000031:
		input_blobs[4] = model_0A000031_test_frame_w;
		input_blobs[5] = model_0A000031_test_frame_h;
		input_blobs[6] = model_0A000031_test_frame_c;
		break;
	case 0x0a000032:
		input_blobs[4] = model_0A000032_test_frame_w;
		input_blobs[5] = model_0A000032_test_frame_h;
		input_blobs[6] = model_0A000032_test_frame_c;
		break;
	case 0x0a000033:
		input_blobs[4] = model_0A000033_test_frame_w;
		input_blobs[5] = model_0A000033_test_frame_h;
		input_blobs[6] = model_0A000033_test_frame_c;
		break;
	case 0x0a010000:
		input_blobs[4] = FAS_test_frame_w;
		input_blobs[5] = FAS_test_frame_h;
		input_blobs[6] = FAS_test_frame_c;
		break;
	case 0x0a010001:
		input_blobs[4] = FaceAttrsCls_test_frame_w;
		input_blobs[5] = FaceAttrsCls_test_frame_h;
		input_blobs[6] = FaceAttrsCls_test_frame_c;
		break;
	case 0x0a010002:
		input_blobs[4] = model_0A010002_test_frame_w;
		input_blobs[5] = model_0A010002_test_frame_h;
		input_blobs[6] = model_0A010002_test_frame_c;
		break;
	case 0x0a010003:
		input_blobs[4] = model_0A010003_test_frame_w;
		input_blobs[5] = model_0A010003_test_frame_h;
		input_blobs[6] = model_0A010003_test_frame_c;
		break;
	case 0x0a010004:
		input_blobs[4] = model_0A010004_test_frame_w;
		input_blobs[5] = model_0A010004_test_frame_h;
		input_blobs[6] = model_0A010004_test_frame_c;
		break;
	case 0x0a010005:
		input_blobs[4] = model_0A010005_test_frame_w;
		input_blobs[5] = model_0A010005_test_frame_h;
		input_blobs[6] = model_0A010005_test_frame_c;
		break;
	case 0x0a010006:
		input_blobs[4] = model_0A010006_test_frame_w;
		input_blobs[5] = model_0A010006_test_frame_h;
		input_blobs[6] = model_0A010006_test_frame_c;
		break;
	case 0x0a010007:
		input_blobs[4] = model_0A010007_test_frame_w;
		input_blobs[5] = model_0A010007_test_frame_h;
		input_blobs[6] = model_0A010007_test_frame_c;
		break;
	case 0x0a020001:
		input_blobs[4] = FaceRecognit_test_frame_w;
		input_blobs[5] = FaceRecognit_test_frame_h;
		input_blobs[6] = FaceRecognit_test_frame_c;
		break;
	case 0x0a020002:
		input_blobs[4] = model_0A020002_test_frame_w;
		input_blobs[5] = model_0A020002_test_frame_h;
		input_blobs[6] = model_0A020002_test_frame_c;
		break;
	default:
		log("NNA_Process_Polling: model_id error.\n");
		return -1;
	}

	if (NNE_Run(*(u8 **)((u8 *)nna_handle + 0xc), input_blobs,
		    output_blobs) != 0) {
		log("NNA_Process_Polling: model_id[0x%08x] NNE_Run return error.\n",
		    model_id);
		return -1;
	}

	switch (model_id) {
	case 0x0a000000 ... 0x0a000002:
	case 0x0a000006:
	case 0x0a000010:
	case 0x0a000015:
		if (ssd_detect_post_process(nna_handle, input_blobs,
					    output_blobs) == 0)
			return 0;
		log("NNA_Process_Polling: model_id[0x%08x] ssd_detect_post_process return error.\n",
		    model_id);
		return -1;
	case 0x0a000005:
		if (FaceDet_post_process(nna_handle, input_blobs,
					 output_blobs) == 0)
			return 0;
		log("NNA_Process_Polling: FaceDet_post_process return error.\n");
		return -1;
	case 0x0a000007 ... 0x0a00000d:
	case 0x0a00001c:
	case 0x0a000021:
		if (yolo_detect_post_process(nna_handle, input_blobs,
					     output_blobs) == 0)
			return 0;
		log("NNA_Process_Polling: model_id[0x%08x] yolo_detect_post_process return error.\n",
		    model_id);
		return -1;
	case 0x0a00000e ... 0x0a00000f:
	case 0x0a000012:
	case 0x0a000014:
	case 0x0a000016:
	case 0x0a000018:
	case 0x0a00001b:
	case 0x0a00001d ... 0x0a00001e:
	case 0x0a000020:
	case 0x0a000024:
	case 0x0a000026 ... 0x0a000027:
	case 0x0a000029 ... 0x0a00002c:
	case 0x0a000031 ... 0x0a000033:
		if (yolo_detect_post_process_case2(nna_handle, input_blobs,
						   output_blobs) == 0)
			return 0;
		log("NNA_Process_Polling: model_id[0x%08x] yolo_detect_post_process_case2 return error.\n",
		    model_id);
		return -1;
	case 0x0a000011:
	case 0x0a000013:
	case 0x0a000017:
		if (ssd_detect_post_process_case2(nna_handle, input_blobs,
						  output_blobs) == 0)
			return 0;
		log("NNA_Process_Polling: model_id[0x%08x] ssd_detect_post_process_case2 return error.\n",
		    model_id);
		return -1;
	case 0x0a00001a:
		if (ssd_detect_post_process_2class(nna_handle, input_blobs,
						   output_blobs) == 0)
			return 0;
		log("NNA_Process_Polling: model_id[0x%08x] ssd_detect_post_process_2class return error.\n",
		    model_id);
		return -1;
	case 0x0a000022:
		if (model_0A000022_post_process(nna_handle, input_blobs,
						output_blobs) == 0)
			return 0;
		log("NNA_Process_Polling: model_id[0x%08x] yolo_detect_post_process return error.\n",
		    model_id);
		return -1;
	case 0x0a000023:
	case 0x0a000025:
	case 0x0a000028:
	case 0x0a00002d:
		if (yolo_detect_post_process_case2(nna_handle, input_blobs,
						   output_blobs) == 0)
			return 0;
		log("NNA_Process_Polling: model_id[0x%08x] yolo_detect_post_process return error.\n",
		    model_id);
		return -1;
	case 0x0a010000:
		if (FAS_post_process(nna_handle, input_blobs,
				     output_blobs) == 0)
			return 0;
		log("NNA_Process_Polling: FAS_post_process return error.\n");
		return -1;
	case 0x0a010001:
		if (FaceAttrsCls_post_process(nna_handle, input_blobs,
					      output_blobs) == 0)
			return 0;
		log("NNA_Process_Polling: FaceAttrsCls_post_process return error.\n");
		return -1;
	case 0x0a010002 ... 0x0a010007:
		if (classify_post_process(nna_handle, input_blobs,
					  output_blobs) == 0)
			return 0;
		log("NNA_Process_Polling: classify_post_process return error.\n");
		return -1;
	case 0x0a020001:
		if (FaceRecognit_post_process(nna_handle, input_blobs,
					      output_blobs) == 0)
			return 0;
		log("NNA_Process_Polling: FaceRecognit_post_process return error.\n");
		return -1;
	case 0x0a020002:
		if (model_0A020002_post_process(nna_handle, input_blobs,
						output_blobs) == 0)
			return 0;
		log("NNA_Process_Polling: model_0A020002_post_process return error.\n");
		return -1;
	default:
		/* not reached: the switch above handled every other id */
		return -1;
	}
}

/*
 * Runs one frame through the network of nna_handle with NNE_Run_Interrupt_DM(), then
 * calls the post-processing function of its model.
 *
 * Layouts read from the disassembly:
 *   nna_handle    +0x00 table {log, alloc, free}, +0x08 model_id,
 *                 +0x0c handle for NNE_Run_Interrupt_DM()
 *   pFrame        +0x00 pData, +0x04 pa, +0x08 size
 *   both blobs    0x1e4 bytes: count +0x00, then 40-byte blobs from +0x04:
 *                 data +0x00, pa +0x04, size +0x08, width +0x0c, height +0x10,
 *                 channels +0x14, scale +0x18, memory_type +0x24
 * The other words of the input blob are not initialised, as in the stock code.
 *
 * The stock code repeats the size setup, the NNE_Run_Interrupt_DM() call and
 * the post-processing once per model id. The 55 copies differ only in the size
 * variables, the post-processing function and the messages, so they are merged
 * here.
 *
 * Unlike NNA_Process(), this function accepts model 0x0a000020.
 *
 * Suspected vendor bugs, kept:
 *   - the messages for 0x0a000022, 0x0a000023, 0x0a000025, 0x0a000028 and
 *     0x0a00002d name yolo_detect_post_process(), which is not the function
 *     that failed;
 *   - the messages for 0x0a00001a, 0x0a00001b, 0x0a000021, 0x0a000022 and
 *     0x0a010007 start with "NNA_Process_Polling";
 *   - the run error for 0x0a000001 says "NNE_Run_Interrupt_DM_Interrupt_DM".
 *
 * Uncertain: that blob +0x18 is a scale in the input blob too, as it is in the
 * output blobs, and the size and memory_type names, which come from
 * nne_pre_process_ForInterrupt().
 */
int NNA_Process_DM(void *nna_handle, void *pFrame)
{
	u32 input_blobs[0x1e4 / 4];
	u32 output_blobs[0x1e4 / 4];
	void (*log)(const char *fmt, ...);
	int model_id;
	u32 pData;
	u32 pa;

	if (!nna_handle)
		return -1;
	log = **(void (***)(const char *, ...))nna_handle;
	model_id = *(int *)((u8 *)nna_handle + 8);

	if (!pFrame || *(u32 *)pFrame == 0 ||
	    *(u32 *)((u8 *)pFrame + 4) % 4 != 0) {
		log("NNA_Process_DM: ((pFrame == NULL) || (pFrame->pData == NULL) || (pFrame->pa % 4 != 0))\n");
		return -1;
	}
	pData = *(u32 *)pFrame;
	pa = *(u32 *)((u8 *)pFrame + 4);

	switch (model_id) {
	case 0x0a000000 ... 0x0a000002:
	case 0x0a000005 ... 0x0a000018:
	case 0x0a00001a ... 0x0a00001e:
	case 0x0a000020 ... 0x0a00002d:
	case 0x0a000031 ... 0x0a000033:
	case 0x0a010000 ... 0x0a010007:
	case 0x0a020001 ... 0x0a020002:
		break;
	default:
		log("NNA_Process_DM: nna_handle->model_id error.\n");
		return -1;
	}

	input_blobs[0] = 1;
	input_blobs[1] = pData;
	input_blobs[2] = pa;
	input_blobs[3] = *(u32 *)((u8 *)pFrame + 8);
	input_blobs[7] = 1;
	input_blobs[10] = 0;

	switch (model_id) {
	case 0x0a000000:
		input_blobs[4] = PersonFaceDet320_test_frame_w;
		input_blobs[5] = PersonFaceDet320_test_frame_h;
		input_blobs[6] = PersonFaceDet320_test_frame_c;
		break;
	case 0x0a000001:
		input_blobs[4] = PersonFaceDet480_test_frame_w;
		input_blobs[5] = PersonFaceDet480_test_frame_h;
		input_blobs[6] = PersonFaceDet480_test_frame_c;
		break;
	case 0x0a000002:
		input_blobs[4] = PersonFaceDet640_test_frame_w;
		input_blobs[5] = PersonFaceDet640_test_frame_h;
		input_blobs[6] = PersonFaceDet640_test_frame_c;
		break;
	case 0x0a000005:
		input_blobs[4] = FaceDet_test_frame_w;
		input_blobs[5] = FaceDet_test_frame_h;
		input_blobs[6] = FaceDet_test_frame_c;
		break;
	case 0x0a000006:
		input_blobs[4] = PetPersonDet320_test_frame_w;
		input_blobs[5] = PetPersonDet320_test_frame_h;
		input_blobs[6] = PetPersonDet320_test_frame_c;
		break;
	case 0x0a000007:
		input_blobs[4] = model_0A000007_test_frame_w;
		input_blobs[5] = model_0A000007_test_frame_h;
		input_blobs[6] = model_0A000007_test_frame_c;
		break;
	case 0x0a000008:
		input_blobs[4] = model_0A000008_test_frame_w;
		input_blobs[5] = model_0A000008_test_frame_h;
		input_blobs[6] = model_0A000008_test_frame_c;
		break;
	case 0x0a000009:
		input_blobs[4] = model_0A000009_test_frame_w;
		input_blobs[5] = model_0A000009_test_frame_h;
		input_blobs[6] = model_0A000009_test_frame_c;
		break;
	case 0x0a00000a:
		input_blobs[4] = model_0A00000A_test_frame_w;
		input_blobs[5] = model_0A00000A_test_frame_h;
		input_blobs[6] = model_0A00000A_test_frame_c;
		break;
	case 0x0a00000b:
		input_blobs[4] = model_0A00000B_test_frame_w;
		input_blobs[5] = model_0A00000B_test_frame_h;
		input_blobs[6] = model_0A00000B_test_frame_c;
		break;
	case 0x0a00000c:
		input_blobs[4] = model_0A00000C_test_frame_w;
		input_blobs[5] = model_0A00000C_test_frame_h;
		input_blobs[6] = model_0A00000C_test_frame_c;
		break;
	case 0x0a00000d:
		input_blobs[4] = model_0A00000D_test_frame_w;
		input_blobs[5] = model_0A00000D_test_frame_h;
		input_blobs[6] = model_0A00000D_test_frame_c;
		break;
	case 0x0a00000e:
		input_blobs[4] = model_0A00000E_test_frame_w;
		input_blobs[5] = model_0A00000E_test_frame_h;
		input_blobs[6] = model_0A00000E_test_frame_c;
		break;
	case 0x0a00000f:
		input_blobs[4] = model_0A00000F_test_frame_w;
		input_blobs[5] = model_0A00000F_test_frame_h;
		input_blobs[6] = model_0A00000F_test_frame_c;
		break;
	case 0x0a000010:
		input_blobs[4] = model_0A000010_test_frame_w;
		input_blobs[5] = model_0A000010_test_frame_h;
		input_blobs[6] = model_0A000010_test_frame_c;
		break;
	case 0x0a000011:
		input_blobs[4] = model_0A000011_test_frame_w;
		input_blobs[5] = model_0A000011_test_frame_h;
		input_blobs[6] = model_0A000011_test_frame_c;
		break;
	case 0x0a000012:
		input_blobs[4] = model_0A000012_test_frame_w;
		input_blobs[5] = model_0A000012_test_frame_h;
		input_blobs[6] = model_0A000012_test_frame_c;
		break;
	case 0x0a000013:
		input_blobs[4] = model_0A000013_test_frame_w;
		input_blobs[5] = model_0A000013_test_frame_h;
		input_blobs[6] = model_0A000013_test_frame_c;
		break;
	case 0x0a000014:
		input_blobs[4] = model_0A000014_test_frame_w;
		input_blobs[5] = model_0A000014_test_frame_h;
		input_blobs[6] = model_0A000014_test_frame_c;
		break;
	case 0x0a000015:
		input_blobs[4] = model_0A000015_test_frame_w;
		input_blobs[5] = model_0A000015_test_frame_h;
		input_blobs[6] = model_0A000015_test_frame_c;
		break;
	case 0x0a000016:
		input_blobs[4] = model_0A000016_test_frame_w;
		input_blobs[5] = model_0A000016_test_frame_h;
		input_blobs[6] = model_0A000016_test_frame_c;
		break;
	case 0x0a000017:
		input_blobs[4] = model_0A000017_test_frame_w;
		input_blobs[5] = model_0A000017_test_frame_h;
		input_blobs[6] = model_0A000017_test_frame_c;
		break;
	case 0x0a000018:
		input_blobs[4] = model_0A000018_test_frame_w;
		input_blobs[5] = model_0A000018_test_frame_h;
		input_blobs[6] = model_0A000018_test_frame_c;
		break;
	case 0x0a00001a:
		input_blobs[4] = model_0A00001A_test_frame_w;
		input_blobs[5] = model_0A00001A_test_frame_h;
		input_blobs[6] = model_0A00001A_test_frame_c;
		break;
	case 0x0a00001b:
		input_blobs[4] = model_0A00001B_test_frame_w;
		input_blobs[5] = model_0A00001B_test_frame_h;
		input_blobs[6] = model_0A00001B_test_frame_c;
		break;
	case 0x0a00001c:
		input_blobs[4] = model_0A00001C_test_frame_w;
		input_blobs[5] = model_0A00001C_test_frame_h;
		input_blobs[6] = model_0A00001C_test_frame_c;
		break;
	case 0x0a00001d:
		input_blobs[4] = model_0A00001D_test_frame_w;
		input_blobs[5] = model_0A00001D_test_frame_h;
		input_blobs[6] = model_0A00001D_test_frame_c;
		break;
	case 0x0a00001e:
		input_blobs[4] = model_0A00001E_test_frame_w;
		input_blobs[5] = model_0A00001E_test_frame_h;
		input_blobs[6] = model_0A00001E_test_frame_c;
		break;
	case 0x0a000020:
		input_blobs[4] = model_0A000020_test_frame_w;
		input_blobs[5] = model_0A000020_test_frame_h;
		input_blobs[6] = model_0A000020_test_frame_c;
		break;
	case 0x0a000021:
		input_blobs[4] = model_0A000021_test_frame_w;
		input_blobs[5] = model_0A000021_test_frame_h;
		input_blobs[6] = model_0A000021_test_frame_c;
		break;
	case 0x0a000022:
		input_blobs[4] = model_0A000022_test_frame_w;
		input_blobs[5] = model_0A000022_test_frame_h;
		input_blobs[6] = model_0A000022_test_frame_c;
		break;
	case 0x0a000023:
		input_blobs[4] = model_0A000023_test_frame_w;
		input_blobs[5] = model_0A000023_test_frame_h;
		input_blobs[6] = model_0A000023_test_frame_c;
		break;
	case 0x0a000024:
		input_blobs[4] = model_0A000024_test_frame_w;
		input_blobs[5] = model_0A000024_test_frame_h;
		input_blobs[6] = model_0A000024_test_frame_c;
		break;
	case 0x0a000025:
		input_blobs[4] = model_0A000025_test_frame_w;
		input_blobs[5] = model_0A000025_test_frame_h;
		input_blobs[6] = model_0A000025_test_frame_c;
		break;
	case 0x0a000026:
		input_blobs[4] = model_0A000026_test_frame_w;
		input_blobs[5] = model_0A000026_test_frame_h;
		input_blobs[6] = model_0A000026_test_frame_c;
		break;
	case 0x0a000027:
		input_blobs[4] = model_0A000027_test_frame_w;
		input_blobs[5] = model_0A000027_test_frame_h;
		input_blobs[6] = model_0A000027_test_frame_c;
		break;
	case 0x0a000028:
		input_blobs[4] = model_0A000028_test_frame_w;
		input_blobs[5] = model_0A000028_test_frame_h;
		input_blobs[6] = model_0A000028_test_frame_c;
		break;
	case 0x0a000029:
		input_blobs[4] = model_0A000029_test_frame_w;
		input_blobs[5] = model_0A000029_test_frame_h;
		input_blobs[6] = model_0A000029_test_frame_c;
		break;
	case 0x0a00002a:
		input_blobs[4] = model_0A00002A_test_frame_w;
		input_blobs[5] = model_0A00002A_test_frame_h;
		input_blobs[6] = model_0A00002A_test_frame_c;
		break;
	case 0x0a00002b:
		input_blobs[4] = model_0A00002B_test_frame_w;
		input_blobs[5] = model_0A00002B_test_frame_h;
		input_blobs[6] = model_0A00002B_test_frame_c;
		break;
	case 0x0a00002c:
		input_blobs[4] = model_0A00002C_test_frame_w;
		input_blobs[5] = model_0A00002C_test_frame_h;
		input_blobs[6] = model_0A00002C_test_frame_c;
		break;
	case 0x0a00002d:
		input_blobs[4] = model_0A00002D_test_frame_w;
		input_blobs[5] = model_0A00002D_test_frame_h;
		input_blobs[6] = model_0A00002D_test_frame_c;
		break;
	case 0x0a000031:
		input_blobs[4] = model_0A000031_test_frame_w;
		input_blobs[5] = model_0A000031_test_frame_h;
		input_blobs[6] = model_0A000031_test_frame_c;
		break;
	case 0x0a000032:
		input_blobs[4] = model_0A000032_test_frame_w;
		input_blobs[5] = model_0A000032_test_frame_h;
		input_blobs[6] = model_0A000032_test_frame_c;
		break;
	case 0x0a000033:
		input_blobs[4] = model_0A000033_test_frame_w;
		input_blobs[5] = model_0A000033_test_frame_h;
		input_blobs[6] = model_0A000033_test_frame_c;
		break;
	case 0x0a010000:
		input_blobs[4] = FAS_test_frame_w;
		input_blobs[5] = FAS_test_frame_h;
		input_blobs[6] = FAS_test_frame_c;
		break;
	case 0x0a010001:
		input_blobs[4] = FaceAttrsCls_test_frame_w;
		input_blobs[5] = FaceAttrsCls_test_frame_h;
		input_blobs[6] = FaceAttrsCls_test_frame_c;
		break;
	case 0x0a010002:
		input_blobs[4] = model_0A010002_test_frame_w;
		input_blobs[5] = model_0A010002_test_frame_h;
		input_blobs[6] = model_0A010002_test_frame_c;
		break;
	case 0x0a010003:
		input_blobs[4] = model_0A010003_test_frame_w;
		input_blobs[5] = model_0A010003_test_frame_h;
		input_blobs[6] = model_0A010003_test_frame_c;
		break;
	case 0x0a010004:
		input_blobs[4] = model_0A010004_test_frame_w;
		input_blobs[5] = model_0A010004_test_frame_h;
		input_blobs[6] = model_0A010004_test_frame_c;
		break;
	case 0x0a010005:
		input_blobs[4] = model_0A010005_test_frame_w;
		input_blobs[5] = model_0A010005_test_frame_h;
		input_blobs[6] = model_0A010005_test_frame_c;
		break;
	case 0x0a010006:
		input_blobs[4] = model_0A010006_test_frame_w;
		input_blobs[5] = model_0A010006_test_frame_h;
		input_blobs[6] = model_0A010006_test_frame_c;
		break;
	case 0x0a010007:
		input_blobs[4] = model_0A010007_test_frame_w;
		input_blobs[5] = model_0A010007_test_frame_h;
		input_blobs[6] = model_0A010007_test_frame_c;
		break;
	case 0x0a020001:
		input_blobs[4] = FaceRecognit_test_frame_w;
		input_blobs[5] = FaceRecognit_test_frame_h;
		input_blobs[6] = FaceRecognit_test_frame_c;
		break;
	case 0x0a020002:
		input_blobs[4] = model_0A020002_test_frame_w;
		input_blobs[5] = model_0A020002_test_frame_h;
		input_blobs[6] = model_0A020002_test_frame_c;
		break;
	default:
		log("NNA_Process_DM: model_id error.\n");
		return -1;
	}

	if (NNE_Run_Interrupt_DM(*(u8 **)((u8 *)nna_handle + 0xc), input_blobs,
				 output_blobs) != 0) {
		switch (model_id) {
		case 0x0a000001:
			log("NNA_Process_DM: model_id[0x%08x] NNE_Run_Interrupt_DM_Interrupt_DM return error.\n",
			    model_id);
			break;
		case 0x0a00001a ... 0x0a00001b:
		case 0x0a000021 ... 0x0a000022:
		case 0x0a010007:
			log("NNA_Process_Polling: model_id[0x%08x] NNE_Run_Interrupt_DM return error.\n",
			    model_id);
			break;
		default:
			log("NNA_Process_DM: model_id[0x%08x] NNE_Run_Interrupt_DM return error.\n",
			    model_id);
			break;
		}
		return -1;
	}

	switch (model_id) {
	case 0x0a000000 ... 0x0a000002:
	case 0x0a000006:
	case 0x0a000010:
	case 0x0a000015:
		if (ssd_detect_post_process(nna_handle, input_blobs,
					    output_blobs) == 0)
			return 0;
		log("NNA_Process_DM: model_id[0x%08x] ssd_detect_post_process return error.\n",
		    model_id);
		return -1;
	case 0x0a000005:
		if (FaceDet_post_process(nna_handle, input_blobs,
					 output_blobs) == 0)
			return 0;
		log("NNA_Process_DM: FaceDet_post_process return error.\n");
		return -1;
	case 0x0a000007 ... 0x0a00000d:
	case 0x0a00001c:
		if (yolo_detect_post_process(nna_handle, input_blobs,
					     output_blobs) == 0)
			return 0;
		log("NNA_Process_DM: model_id[0x%08x] yolo_detect_post_process return error.\n",
		    model_id);
		return -1;
	case 0x0a000021:
		if (yolo_detect_post_process(nna_handle, input_blobs,
					     output_blobs) == 0)
			return 0;
		log("NNA_Process_Polling: model_id[0x%08x] yolo_detect_post_process return error.\n",
		    model_id);
		return -1;
	case 0x0a00000e ... 0x0a00000f:
	case 0x0a000012:
	case 0x0a000014:
	case 0x0a000016:
	case 0x0a000018:
	case 0x0a00001d ... 0x0a00001e:
	case 0x0a000020:
	case 0x0a000024:
	case 0x0a000026 ... 0x0a000027:
	case 0x0a000029 ... 0x0a00002c:
	case 0x0a000031 ... 0x0a000033:
		if (yolo_detect_post_process_case2(nna_handle, input_blobs,
						   output_blobs) == 0)
			return 0;
		log("NNA_Process_DM: model_id[0x%08x] yolo_detect_post_process_case2 return error.\n",
		    model_id);
		return -1;
	case 0x0a00001b:
		if (yolo_detect_post_process_case2(nna_handle, input_blobs,
						   output_blobs) == 0)
			return 0;
		log("NNA_Process_Polling: model_id[0x%08x] yolo_detect_post_process_case2 return error.\n",
		    model_id);
		return -1;
	case 0x0a000011:
	case 0x0a000013:
	case 0x0a000017:
		if (ssd_detect_post_process_case2(nna_handle, input_blobs,
						  output_blobs) == 0)
			return 0;
		log("NNA_Process_DM: model_id[0x%08x] ssd_detect_post_process_case2 return error.\n",
		    model_id);
		return -1;
	case 0x0a00001a:
		if (ssd_detect_post_process_2class(nna_handle, input_blobs,
						   output_blobs) == 0)
			return 0;
		log("NNA_Process_Polling: model_id[0x%08x] ssd_detect_post_process_2class return error.\n",
		    model_id);
		return -1;
	case 0x0a000022:
		if (model_0A000022_post_process(nna_handle, input_blobs,
						output_blobs) == 0)
			return 0;
		log("NNA_Process_Polling: model_id[0x%08x] yolo_detect_post_process return error.\n",
		    model_id);
		return -1;
	case 0x0a000023:
	case 0x0a000025:
	case 0x0a000028:
	case 0x0a00002d:
		if (yolo_detect_post_process_case2(nna_handle, input_blobs,
						   output_blobs) == 0)
			return 0;
		log("NNA_Process_DM: model_id[0x%08x] yolo_detect_post_process return error.\n",
		    model_id);
		return -1;
	case 0x0a010000:
		if (FAS_post_process(nna_handle, input_blobs,
				     output_blobs) == 0)
			return 0;
		log("NNA_Process_DM: FAS_post_process return error.\n");
		return -1;
	case 0x0a010001:
		if (FaceAttrsCls_post_process(nna_handle, input_blobs,
					      output_blobs) == 0)
			return 0;
		log("NNA_Process_DM: FaceAttrsCls_post_process return error.\n");
		return -1;
	case 0x0a010002 ... 0x0a010006:
		if (classify_post_process(nna_handle, input_blobs,
					  output_blobs) == 0)
			return 0;
		log("NNA_Process_DM: classify_post_process return error.\n");
		return -1;
	case 0x0a010007:
		if (classify_post_process(nna_handle, input_blobs,
					  output_blobs) == 0)
			return 0;
		log("NNA_Process_Polling: classify_post_process return error.\n");
		return -1;
	case 0x0a020001:
		if (FaceRecognit_post_process(nna_handle, input_blobs,
					      output_blobs) == 0)
			return 0;
		log("NNA_Process_DM: FaceRecognit_post_process return error.\n");
		return -1;
	case 0x0a020002:
		if (model_0A020002_post_process(nna_handle, input_blobs,
						output_blobs) == 0)
			return 0;
		log("NNA_Process_DM: model_0A020002_post_process return error.\n");
		return -1;
	default:
		/* not reached: the switch above handled every other id */
		return -1;
	}
}

/*
 * Runs one frame through the network of nna_handle with NNE_Run_BPP(), then
 * calls the post-processing function of its model.
 *
 * Layouts read from the disassembly:
 *   nna_handle    +0x00 table {log, alloc, free}, +0x08 model_id,
 *                 +0x0c handle for NNE_Run_BPP()
 *   pFrame        +0x00 pData, +0x04 pa, +0x08 size
 *   both blobs    0x1e4 bytes: count +0x00, then 40-byte blobs from +0x04:
 *                 data +0x00, pa +0x04, size +0x08, width +0x0c, height +0x10,
 *                 channels +0x14, scale +0x18, memory_type +0x24
 * The size and memory_type names come from nne_pre_process_ForBPP(), which
 * checks the size against w * h * c.
 * The other words of the input blob are not initialised, as in the stock code.
 *
 * The stock code repeats the size setup, the NNE_Run_BPP() call and the
 * post-processing once per model id. The 55 copies differ only in the size
 * variables, the post-processing function and the messages, so they are merged
 * here.
 *
 * Suspected vendor bugs, kept (messages only):
 * - the bad-frame message names NNA_Process_DM();
 * - for 0x0a000001 the run failure names NNE_Run_BPP_Interrupt_DM();
 * - 0x0a00001a, 0x0a00001b, 0x0a000021, 0x0a000022 and 0x0a010007 log as
 *   NNA_Process_Polling;
 * - 0x0a000022, 0x0a000023, 0x0a000025, 0x0a000028 and 0x0a00002d name
 *   yolo_detect_post_process(), which is not the function that failed.
 *
 * Uncertain: that blob +0x18 is a scale in the input blob too, as it is in the
 * output blobs.
 */
int NNA_Process_BPP(void *nna_handle, void *pFrame)
{
	u32 input_blobs[0x1e4 / 4];
	u32 output_blobs[0x1e4 / 4];
	void (*log)(const char *fmt, ...);
	int model_id;
	u32 pData;
	u32 pa;

	if (!nna_handle)
		return -1;
	log = **(void (***)(const char *, ...))nna_handle;
	model_id = *(int *)((u8 *)nna_handle + 8);

	if (!pFrame || *(u32 *)pFrame == 0 ||
	    *(u32 *)((u8 *)pFrame + 4) % 4 != 0) {
		log("NNA_Process_DM: ((pFrame == NULL) || (pFrame->pData == NULL) || (pFrame->pa % 4 != 0))\n");
		return -1;
	}
	pData = *(u32 *)pFrame;
	pa = *(u32 *)((u8 *)pFrame + 4);

	switch (model_id) {
	case 0x0a000000 ... 0x0a000002:
	case 0x0a000005 ... 0x0a000018:
	case 0x0a00001a ... 0x0a00001e:
	case 0x0a000020 ... 0x0a00002d:
	case 0x0a000031 ... 0x0a000033:
	case 0x0a010000 ... 0x0a010007:
	case 0x0a020001 ... 0x0a020002:
		break;
	default:
		log("NNA_Process_BPP: nna_handle->model_id error.\n");
		return -1;
	}

	input_blobs[0] = 1;
	input_blobs[1] = pData;
	input_blobs[2] = pa;
	input_blobs[3] = *(u32 *)((u8 *)pFrame + 8);
	input_blobs[7] = 1;
	input_blobs[10] = 0;

	switch (model_id) {
	case 0x0a000000:
		input_blobs[4] = PersonFaceDet320_test_frame_w;
		input_blobs[5] = PersonFaceDet320_test_frame_h;
		input_blobs[6] = PersonFaceDet320_test_frame_c;
		break;
	case 0x0a000001:
		input_blobs[4] = PersonFaceDet480_test_frame_w;
		input_blobs[5] = PersonFaceDet480_test_frame_h;
		input_blobs[6] = PersonFaceDet480_test_frame_c;
		break;
	case 0x0a000002:
		input_blobs[4] = PersonFaceDet640_test_frame_w;
		input_blobs[5] = PersonFaceDet640_test_frame_h;
		input_blobs[6] = PersonFaceDet640_test_frame_c;
		break;
	case 0x0a000005:
		input_blobs[4] = FaceDet_test_frame_w;
		input_blobs[5] = FaceDet_test_frame_h;
		input_blobs[6] = FaceDet_test_frame_c;
		break;
	case 0x0a000006:
		input_blobs[4] = PetPersonDet320_test_frame_w;
		input_blobs[5] = PetPersonDet320_test_frame_h;
		input_blobs[6] = PetPersonDet320_test_frame_c;
		break;
	case 0x0a000007:
		input_blobs[4] = model_0A000007_test_frame_w;
		input_blobs[5] = model_0A000007_test_frame_h;
		input_blobs[6] = model_0A000007_test_frame_c;
		break;
	case 0x0a000008:
		input_blobs[4] = model_0A000008_test_frame_w;
		input_blobs[5] = model_0A000008_test_frame_h;
		input_blobs[6] = model_0A000008_test_frame_c;
		break;
	case 0x0a000009:
		input_blobs[4] = model_0A000009_test_frame_w;
		input_blobs[5] = model_0A000009_test_frame_h;
		input_blobs[6] = model_0A000009_test_frame_c;
		break;
	case 0x0a00000a:
		input_blobs[4] = model_0A00000A_test_frame_w;
		input_blobs[5] = model_0A00000A_test_frame_h;
		input_blobs[6] = model_0A00000A_test_frame_c;
		break;
	case 0x0a00000b:
		input_blobs[4] = model_0A00000B_test_frame_w;
		input_blobs[5] = model_0A00000B_test_frame_h;
		input_blobs[6] = model_0A00000B_test_frame_c;
		break;
	case 0x0a00000c:
		input_blobs[4] = model_0A00000C_test_frame_w;
		input_blobs[5] = model_0A00000C_test_frame_h;
		input_blobs[6] = model_0A00000C_test_frame_c;
		break;
	case 0x0a00000d:
		input_blobs[4] = model_0A00000D_test_frame_w;
		input_blobs[5] = model_0A00000D_test_frame_h;
		input_blobs[6] = model_0A00000D_test_frame_c;
		break;
	case 0x0a00000e:
		input_blobs[4] = model_0A00000E_test_frame_w;
		input_blobs[5] = model_0A00000E_test_frame_h;
		input_blobs[6] = model_0A00000E_test_frame_c;
		break;
	case 0x0a00000f:
		input_blobs[4] = model_0A00000F_test_frame_w;
		input_blobs[5] = model_0A00000F_test_frame_h;
		input_blobs[6] = model_0A00000F_test_frame_c;
		break;
	case 0x0a000010:
		input_blobs[4] = model_0A000010_test_frame_w;
		input_blobs[5] = model_0A000010_test_frame_h;
		input_blobs[6] = model_0A000010_test_frame_c;
		break;
	case 0x0a000011:
		input_blobs[4] = model_0A000011_test_frame_w;
		input_blobs[5] = model_0A000011_test_frame_h;
		input_blobs[6] = model_0A000011_test_frame_c;
		break;
	case 0x0a000012:
		input_blobs[4] = model_0A000012_test_frame_w;
		input_blobs[5] = model_0A000012_test_frame_h;
		input_blobs[6] = model_0A000012_test_frame_c;
		break;
	case 0x0a000013:
		input_blobs[4] = model_0A000013_test_frame_w;
		input_blobs[5] = model_0A000013_test_frame_h;
		input_blobs[6] = model_0A000013_test_frame_c;
		break;
	case 0x0a000014:
		input_blobs[4] = model_0A000014_test_frame_w;
		input_blobs[5] = model_0A000014_test_frame_h;
		input_blobs[6] = model_0A000014_test_frame_c;
		break;
	case 0x0a000015:
		input_blobs[4] = model_0A000015_test_frame_w;
		input_blobs[5] = model_0A000015_test_frame_h;
		input_blobs[6] = model_0A000015_test_frame_c;
		break;
	case 0x0a000016:
		input_blobs[4] = model_0A000016_test_frame_w;
		input_blobs[5] = model_0A000016_test_frame_h;
		input_blobs[6] = model_0A000016_test_frame_c;
		break;
	case 0x0a000017:
		input_blobs[4] = model_0A000017_test_frame_w;
		input_blobs[5] = model_0A000017_test_frame_h;
		input_blobs[6] = model_0A000017_test_frame_c;
		break;
	case 0x0a000018:
		input_blobs[4] = model_0A000018_test_frame_w;
		input_blobs[5] = model_0A000018_test_frame_h;
		input_blobs[6] = model_0A000018_test_frame_c;
		break;
	case 0x0a00001a:
		input_blobs[4] = model_0A00001A_test_frame_w;
		input_blobs[5] = model_0A00001A_test_frame_h;
		input_blobs[6] = model_0A00001A_test_frame_c;
		break;
	case 0x0a00001b:
		input_blobs[4] = model_0A00001B_test_frame_w;
		input_blobs[5] = model_0A00001B_test_frame_h;
		input_blobs[6] = model_0A00001B_test_frame_c;
		break;
	case 0x0a00001c:
		input_blobs[4] = model_0A00001C_test_frame_w;
		input_blobs[5] = model_0A00001C_test_frame_h;
		input_blobs[6] = model_0A00001C_test_frame_c;
		break;
	case 0x0a00001d:
		input_blobs[4] = model_0A00001D_test_frame_w;
		input_blobs[5] = model_0A00001D_test_frame_h;
		input_blobs[6] = model_0A00001D_test_frame_c;
		break;
	case 0x0a00001e:
		input_blobs[4] = model_0A00001E_test_frame_w;
		input_blobs[5] = model_0A00001E_test_frame_h;
		input_blobs[6] = model_0A00001E_test_frame_c;
		break;
	case 0x0a000020:
		input_blobs[4] = model_0A000020_test_frame_w;
		input_blobs[5] = model_0A000020_test_frame_h;
		input_blobs[6] = model_0A000020_test_frame_c;
		break;
	case 0x0a000021:
		input_blobs[4] = model_0A000021_test_frame_w;
		input_blobs[5] = model_0A000021_test_frame_h;
		input_blobs[6] = model_0A000021_test_frame_c;
		break;
	case 0x0a000022:
		input_blobs[4] = model_0A000022_test_frame_w;
		input_blobs[5] = model_0A000022_test_frame_h;
		input_blobs[6] = model_0A000022_test_frame_c;
		break;
	case 0x0a000023:
		input_blobs[4] = model_0A000023_test_frame_w;
		input_blobs[5] = model_0A000023_test_frame_h;
		input_blobs[6] = model_0A000023_test_frame_c;
		break;
	case 0x0a000024:
		input_blobs[4] = model_0A000024_test_frame_w;
		input_blobs[5] = model_0A000024_test_frame_h;
		input_blobs[6] = model_0A000024_test_frame_c;
		break;
	case 0x0a000025:
		input_blobs[4] = model_0A000025_test_frame_w;
		input_blobs[5] = model_0A000025_test_frame_h;
		input_blobs[6] = model_0A000025_test_frame_c;
		break;
	case 0x0a000026:
		input_blobs[4] = model_0A000026_test_frame_w;
		input_blobs[5] = model_0A000026_test_frame_h;
		input_blobs[6] = model_0A000026_test_frame_c;
		break;
	case 0x0a000027:
		input_blobs[4] = model_0A000027_test_frame_w;
		input_blobs[5] = model_0A000027_test_frame_h;
		input_blobs[6] = model_0A000027_test_frame_c;
		break;
	case 0x0a000028:
		input_blobs[4] = model_0A000028_test_frame_w;
		input_blobs[5] = model_0A000028_test_frame_h;
		input_blobs[6] = model_0A000028_test_frame_c;
		break;
	case 0x0a000029:
		input_blobs[4] = model_0A000029_test_frame_w;
		input_blobs[5] = model_0A000029_test_frame_h;
		input_blobs[6] = model_0A000029_test_frame_c;
		break;
	case 0x0a00002a:
		input_blobs[4] = model_0A00002A_test_frame_w;
		input_blobs[5] = model_0A00002A_test_frame_h;
		input_blobs[6] = model_0A00002A_test_frame_c;
		break;
	case 0x0a00002b:
		input_blobs[4] = model_0A00002B_test_frame_w;
		input_blobs[5] = model_0A00002B_test_frame_h;
		input_blobs[6] = model_0A00002B_test_frame_c;
		break;
	case 0x0a00002c:
		input_blobs[4] = model_0A00002C_test_frame_w;
		input_blobs[5] = model_0A00002C_test_frame_h;
		input_blobs[6] = model_0A00002C_test_frame_c;
		break;
	case 0x0a00002d:
		input_blobs[4] = model_0A00002D_test_frame_w;
		input_blobs[5] = model_0A00002D_test_frame_h;
		input_blobs[6] = model_0A00002D_test_frame_c;
		break;
	case 0x0a000031:
		input_blobs[4] = model_0A000031_test_frame_w;
		input_blobs[5] = model_0A000031_test_frame_h;
		input_blobs[6] = model_0A000031_test_frame_c;
		break;
	case 0x0a000032:
		input_blobs[4] = model_0A000032_test_frame_w;
		input_blobs[5] = model_0A000032_test_frame_h;
		input_blobs[6] = model_0A000032_test_frame_c;
		break;
	case 0x0a000033:
		input_blobs[4] = model_0A000033_test_frame_w;
		input_blobs[5] = model_0A000033_test_frame_h;
		input_blobs[6] = model_0A000033_test_frame_c;
		break;
	case 0x0a010000:
		input_blobs[4] = FAS_test_frame_w;
		input_blobs[5] = FAS_test_frame_h;
		input_blobs[6] = FAS_test_frame_c;
		break;
	case 0x0a010001:
		input_blobs[4] = FaceAttrsCls_test_frame_w;
		input_blobs[5] = FaceAttrsCls_test_frame_h;
		input_blobs[6] = FaceAttrsCls_test_frame_c;
		break;
	case 0x0a010002:
		input_blobs[4] = model_0A010002_test_frame_w;
		input_blobs[5] = model_0A010002_test_frame_h;
		input_blobs[6] = model_0A010002_test_frame_c;
		break;
	case 0x0a010003:
		input_blobs[4] = model_0A010003_test_frame_w;
		input_blobs[5] = model_0A010003_test_frame_h;
		input_blobs[6] = model_0A010003_test_frame_c;
		break;
	case 0x0a010004:
		input_blobs[4] = model_0A010004_test_frame_w;
		input_blobs[5] = model_0A010004_test_frame_h;
		input_blobs[6] = model_0A010004_test_frame_c;
		break;
	case 0x0a010005:
		input_blobs[4] = model_0A010005_test_frame_w;
		input_blobs[5] = model_0A010005_test_frame_h;
		input_blobs[6] = model_0A010005_test_frame_c;
		break;
	case 0x0a010006:
		input_blobs[4] = model_0A010006_test_frame_w;
		input_blobs[5] = model_0A010006_test_frame_h;
		input_blobs[6] = model_0A010006_test_frame_c;
		break;
	case 0x0a010007:
		input_blobs[4] = model_0A010007_test_frame_w;
		input_blobs[5] = model_0A010007_test_frame_h;
		input_blobs[6] = model_0A010007_test_frame_c;
		break;
	case 0x0a020001:
		input_blobs[4] = FaceRecognit_test_frame_w;
		input_blobs[5] = FaceRecognit_test_frame_h;
		input_blobs[6] = FaceRecognit_test_frame_c;
		break;
	case 0x0a020002:
		input_blobs[4] = model_0A020002_test_frame_w;
		input_blobs[5] = model_0A020002_test_frame_h;
		input_blobs[6] = model_0A020002_test_frame_c;
		break;
	default:
		/* not reached: the check above accepts only the ids listed here */
		log("NNA_Process_BPP: model_id error.\n");
		return -1;
	}

	if (NNE_Run_BPP(*(u8 **)((u8 *)nna_handle + 0xc), input_blobs,
			output_blobs) != 0) {
		switch (model_id) {
		case 0x0a000001:
			log("NNA_Process_BPP: model_id[0x%08x] NNE_Run_BPP_Interrupt_DM return error.\n",
			    model_id);
			break;
		case 0x0a00001a ... 0x0a00001b:
		case 0x0a000021 ... 0x0a000022:
		case 0x0a010007:
			log("NNA_Process_Polling: model_id[0x%08x] NNE_Run_BPP return error.\n",
			    model_id);
			break;
		default:
			log("NNA_Process_BPP: model_id[0x%08x] NNE_Run_BPP return error.\n",
			    model_id);
			break;
		}
		return -1;
	}

	switch (model_id) {
	case 0x0a000000 ... 0x0a000002:
	case 0x0a000006:
	case 0x0a000010:
	case 0x0a000015:
		if (ssd_detect_post_process(nna_handle, input_blobs,
					    output_blobs) == 0)
			return 0;
		log("NNA_Process_BPP: model_id[0x%08x] ssd_detect_post_process return error.\n",
		    model_id);
		return -1;
	case 0x0a000005:
		if (FaceDet_post_process(nna_handle, input_blobs,
					 output_blobs) == 0)
			return 0;
		log("NNA_Process_BPP: FaceDet_post_process return error.\n");
		return -1;
	case 0x0a000007 ... 0x0a00000d:
	case 0x0a00001c:
		if (yolo_detect_post_process(nna_handle, input_blobs,
					     output_blobs) == 0)
			return 0;
		log("NNA_Process_BPP: model_id[0x%08x] yolo_detect_post_process return error.\n",
		    model_id);
		return -1;
	case 0x0a00000e ... 0x0a00000f:
	case 0x0a000012:
	case 0x0a000014:
	case 0x0a000016:
	case 0x0a000018:
	case 0x0a00001d ... 0x0a00001e:
	case 0x0a000020:
	case 0x0a000024:
	case 0x0a000026 ... 0x0a000027:
	case 0x0a000029 ... 0x0a00002c:
	case 0x0a000031 ... 0x0a000033:
		if (yolo_detect_post_process_case2(nna_handle, input_blobs,
						   output_blobs) == 0)
			return 0;
		log("NNA_Process_BPP: model_id[0x%08x] yolo_detect_post_process_case2 return error.\n",
		    model_id);
		return -1;
	case 0x0a000011:
	case 0x0a000013:
	case 0x0a000017:
		if (ssd_detect_post_process_case2(nna_handle, input_blobs,
						  output_blobs) == 0)
			return 0;
		log("NNA_Process_BPP: model_id[0x%08x] ssd_detect_post_process_case2 return error.\n",
		    model_id);
		return -1;
	case 0x0a00001a:
		if (ssd_detect_post_process_2class(nna_handle, input_blobs,
						   output_blobs) == 0)
			return 0;
		log("NNA_Process_Polling: model_id[0x%08x] ssd_detect_post_process_2class return error.\n",
		    model_id);
		return -1;
	case 0x0a00001b:
		if (yolo_detect_post_process_case2(nna_handle, input_blobs,
						   output_blobs) == 0)
			return 0;
		log("NNA_Process_Polling: model_id[0x%08x] yolo_detect_post_process_case2 return error.\n",
		    model_id);
		return -1;
	case 0x0a000021:
		if (yolo_detect_post_process(nna_handle, input_blobs,
					     output_blobs) == 0)
			return 0;
		log("NNA_Process_Polling: model_id[0x%08x] yolo_detect_post_process return error.\n",
		    model_id);
		return -1;
	case 0x0a000022:
		if (model_0A000022_post_process(nna_handle, input_blobs,
						output_blobs) == 0)
			return 0;
		log("NNA_Process_Polling: model_id[0x%08x] yolo_detect_post_process return error.\n",
		    model_id);
		return -1;
	case 0x0a000023:
	case 0x0a000025:
	case 0x0a000028:
	case 0x0a00002d:
		if (yolo_detect_post_process_case2(nna_handle, input_blobs,
						   output_blobs) == 0)
			return 0;
		log("NNA_Process_BPP: model_id[0x%08x] yolo_detect_post_process return error.\n",
		    model_id);
		return -1;
	case 0x0a010000:
		if (FAS_post_process(nna_handle, input_blobs,
				     output_blobs) == 0)
			return 0;
		log("NNA_Process_BPP: FAS_post_process return error.\n");
		return -1;
	case 0x0a010001:
		if (FaceAttrsCls_post_process(nna_handle, input_blobs,
					      output_blobs) == 0)
			return 0;
		log("NNA_Process_BPP: FaceAttrsCls_post_process return error.\n");
		return -1;
	case 0x0a010002 ... 0x0a010006:
		if (classify_post_process(nna_handle, input_blobs,
					  output_blobs) == 0)
			return 0;
		log("NNA_Process_BPP: classify_post_process return error.\n");
		return -1;
	case 0x0a010007:
		if (classify_post_process(nna_handle, input_blobs,
					  output_blobs) == 0)
			return 0;
		log("NNA_Process_Polling: classify_post_process return error.\n");
		return -1;
	case 0x0a020001:
		if (FaceRecognit_post_process(nna_handle, input_blobs,
					      output_blobs) == 0)
			return 0;
		log("NNA_Process_BPP: FaceRecognit_post_process return error.\n");
		return -1;
	case 0x0a020002:
		if (model_0A020002_post_process(nna_handle, input_blobs,
						output_blobs) == 0)
			return 0;
		log("NNA_Process_BPP: model_0A020002_post_process return error.\n");
		return -1;
	default:
		/* not reached: the switch above handled every other id */
		return -1;
	}
}

/*
 * Runs one frame through the network of nna_handle with NNE_Run_BPP_DM(), then
 * calls the post-processing function of its model.
 *
 * Layouts read from the disassembly:
 *   nna_handle    +0x00 table {log, alloc, free}, +0x08 model_id,
 *                 +0x0c handle for NNE_Run_BPP_DM()
 *   pFrame        +0x00 pData, +0x04 pa, +0x08 size
 *   both blobs    0x1e4 bytes: count +0x00, then 40-byte blobs from +0x04:
 *                 data +0x00, pa +0x04, size +0x08, width +0x0c, height +0x10,
 *                 channels +0x14, scale +0x18, memory_type +0x24
 * The size and memory_type names come from nne_pre_process_ForBPP(), which
 * checks the size against w * h * c.
 * The other words of the input blob are not initialised, as in the stock code.
 *
 * The stock code repeats the size setup, the NNE_Run_BPP_DM() call and the
 * post-processing once per model id. The 55 copies differ only in the size
 * variables, the post-processing function and the messages, so they are merged
 * here.
 *
 * Suspected vendor bugs, kept (messages only):
 * - for 0x0a000001 the run failure names NNE_Run_BPP_Interrupt_DM();
 * - 0x0a00001a, 0x0a00001b, 0x0a000021, 0x0a000022 and 0x0a010007 log as
 *   NNA_Process_Polling;
 * - 0x0a000022, 0x0a000023, 0x0a000025, 0x0a000028 and 0x0a00002d name
 *   yolo_detect_post_process(), which is not the function that failed.
 *
 * Uncertain: that blob +0x18 is a scale in the input blob too, as it is in the
 * output blobs.
 */
int NNA_Process_BPP_DM(void *nna_handle, void *pFrame)
{
	u32 input_blobs[0x1e4 / 4];
	u32 output_blobs[0x1e4 / 4];
	void (*log)(const char *fmt, ...);
	int model_id;
	u32 pData;
	u32 pa;

	if (!nna_handle)
		return -1;
	log = **(void (***)(const char *, ...))nna_handle;
	model_id = *(int *)((u8 *)nna_handle + 8);

	if (!pFrame || *(u32 *)pFrame == 0 ||
	    *(u32 *)((u8 *)pFrame + 4) % 4 != 0) {
		log("NNA_Process_BPP_DM: ((pFrame == NULL) || (pFrame->pData == NULL) || (pFrame->pa % 4 != 0))\n");
		return -1;
	}
	pData = *(u32 *)pFrame;
	pa = *(u32 *)((u8 *)pFrame + 4);

	switch (model_id) {
	case 0x0a000000 ... 0x0a000002:
	case 0x0a000005 ... 0x0a000018:
	case 0x0a00001a ... 0x0a00001e:
	case 0x0a000020 ... 0x0a00002d:
	case 0x0a000031 ... 0x0a000033:
	case 0x0a010000 ... 0x0a010007:
	case 0x0a020001 ... 0x0a020002:
		break;
	default:
		log("NNA_Process_BPP_DM: nna_handle->model_id error.\n");
		return -1;
	}

	input_blobs[0] = 1;
	input_blobs[1] = pData;
	input_blobs[2] = pa;
	input_blobs[3] = *(u32 *)((u8 *)pFrame + 8);
	input_blobs[7] = 1;
	input_blobs[10] = 0;

	switch (model_id) {
	case 0x0a000000:
		input_blobs[4] = PersonFaceDet320_test_frame_w;
		input_blobs[5] = PersonFaceDet320_test_frame_h;
		input_blobs[6] = PersonFaceDet320_test_frame_c;
		break;
	case 0x0a000001:
		input_blobs[4] = PersonFaceDet480_test_frame_w;
		input_blobs[5] = PersonFaceDet480_test_frame_h;
		input_blobs[6] = PersonFaceDet480_test_frame_c;
		break;
	case 0x0a000002:
		input_blobs[4] = PersonFaceDet640_test_frame_w;
		input_blobs[5] = PersonFaceDet640_test_frame_h;
		input_blobs[6] = PersonFaceDet640_test_frame_c;
		break;
	case 0x0a000005:
		input_blobs[4] = FaceDet_test_frame_w;
		input_blobs[5] = FaceDet_test_frame_h;
		input_blobs[6] = FaceDet_test_frame_c;
		break;
	case 0x0a000006:
		input_blobs[4] = PetPersonDet320_test_frame_w;
		input_blobs[5] = PetPersonDet320_test_frame_h;
		input_blobs[6] = PetPersonDet320_test_frame_c;
		break;
	case 0x0a000007:
		input_blobs[4] = model_0A000007_test_frame_w;
		input_blobs[5] = model_0A000007_test_frame_h;
		input_blobs[6] = model_0A000007_test_frame_c;
		break;
	case 0x0a000008:
		input_blobs[4] = model_0A000008_test_frame_w;
		input_blobs[5] = model_0A000008_test_frame_h;
		input_blobs[6] = model_0A000008_test_frame_c;
		break;
	case 0x0a000009:
		input_blobs[4] = model_0A000009_test_frame_w;
		input_blobs[5] = model_0A000009_test_frame_h;
		input_blobs[6] = model_0A000009_test_frame_c;
		break;
	case 0x0a00000a:
		input_blobs[4] = model_0A00000A_test_frame_w;
		input_blobs[5] = model_0A00000A_test_frame_h;
		input_blobs[6] = model_0A00000A_test_frame_c;
		break;
	case 0x0a00000b:
		input_blobs[4] = model_0A00000B_test_frame_w;
		input_blobs[5] = model_0A00000B_test_frame_h;
		input_blobs[6] = model_0A00000B_test_frame_c;
		break;
	case 0x0a00000c:
		input_blobs[4] = model_0A00000C_test_frame_w;
		input_blobs[5] = model_0A00000C_test_frame_h;
		input_blobs[6] = model_0A00000C_test_frame_c;
		break;
	case 0x0a00000d:
		input_blobs[4] = model_0A00000D_test_frame_w;
		input_blobs[5] = model_0A00000D_test_frame_h;
		input_blobs[6] = model_0A00000D_test_frame_c;
		break;
	case 0x0a00000e:
		input_blobs[4] = model_0A00000E_test_frame_w;
		input_blobs[5] = model_0A00000E_test_frame_h;
		input_blobs[6] = model_0A00000E_test_frame_c;
		break;
	case 0x0a00000f:
		input_blobs[4] = model_0A00000F_test_frame_w;
		input_blobs[5] = model_0A00000F_test_frame_h;
		input_blobs[6] = model_0A00000F_test_frame_c;
		break;
	case 0x0a000010:
		input_blobs[4] = model_0A000010_test_frame_w;
		input_blobs[5] = model_0A000010_test_frame_h;
		input_blobs[6] = model_0A000010_test_frame_c;
		break;
	case 0x0a000011:
		input_blobs[4] = model_0A000011_test_frame_w;
		input_blobs[5] = model_0A000011_test_frame_h;
		input_blobs[6] = model_0A000011_test_frame_c;
		break;
	case 0x0a000012:
		input_blobs[4] = model_0A000012_test_frame_w;
		input_blobs[5] = model_0A000012_test_frame_h;
		input_blobs[6] = model_0A000012_test_frame_c;
		break;
	case 0x0a000013:
		input_blobs[4] = model_0A000013_test_frame_w;
		input_blobs[5] = model_0A000013_test_frame_h;
		input_blobs[6] = model_0A000013_test_frame_c;
		break;
	case 0x0a000014:
		input_blobs[4] = model_0A000014_test_frame_w;
		input_blobs[5] = model_0A000014_test_frame_h;
		input_blobs[6] = model_0A000014_test_frame_c;
		break;
	case 0x0a000015:
		input_blobs[4] = model_0A000015_test_frame_w;
		input_blobs[5] = model_0A000015_test_frame_h;
		input_blobs[6] = model_0A000015_test_frame_c;
		break;
	case 0x0a000016:
		input_blobs[4] = model_0A000016_test_frame_w;
		input_blobs[5] = model_0A000016_test_frame_h;
		input_blobs[6] = model_0A000016_test_frame_c;
		break;
	case 0x0a000017:
		input_blobs[4] = model_0A000017_test_frame_w;
		input_blobs[5] = model_0A000017_test_frame_h;
		input_blobs[6] = model_0A000017_test_frame_c;
		break;
	case 0x0a000018:
		input_blobs[4] = model_0A000018_test_frame_w;
		input_blobs[5] = model_0A000018_test_frame_h;
		input_blobs[6] = model_0A000018_test_frame_c;
		break;
	case 0x0a00001a:
		input_blobs[4] = model_0A00001A_test_frame_w;
		input_blobs[5] = model_0A00001A_test_frame_h;
		input_blobs[6] = model_0A00001A_test_frame_c;
		break;
	case 0x0a00001b:
		input_blobs[4] = model_0A00001B_test_frame_w;
		input_blobs[5] = model_0A00001B_test_frame_h;
		input_blobs[6] = model_0A00001B_test_frame_c;
		break;
	case 0x0a00001c:
		input_blobs[4] = model_0A00001C_test_frame_w;
		input_blobs[5] = model_0A00001C_test_frame_h;
		input_blobs[6] = model_0A00001C_test_frame_c;
		break;
	case 0x0a00001d:
		input_blobs[4] = model_0A00001D_test_frame_w;
		input_blobs[5] = model_0A00001D_test_frame_h;
		input_blobs[6] = model_0A00001D_test_frame_c;
		break;
	case 0x0a00001e:
		input_blobs[4] = model_0A00001E_test_frame_w;
		input_blobs[5] = model_0A00001E_test_frame_h;
		input_blobs[6] = model_0A00001E_test_frame_c;
		break;
	case 0x0a000020:
		input_blobs[4] = model_0A000020_test_frame_w;
		input_blobs[5] = model_0A000020_test_frame_h;
		input_blobs[6] = model_0A000020_test_frame_c;
		break;
	case 0x0a000021:
		input_blobs[4] = model_0A000021_test_frame_w;
		input_blobs[5] = model_0A000021_test_frame_h;
		input_blobs[6] = model_0A000021_test_frame_c;
		break;
	case 0x0a000022:
		input_blobs[4] = model_0A000022_test_frame_w;
		input_blobs[5] = model_0A000022_test_frame_h;
		input_blobs[6] = model_0A000022_test_frame_c;
		break;
	case 0x0a000023:
		input_blobs[4] = model_0A000023_test_frame_w;
		input_blobs[5] = model_0A000023_test_frame_h;
		input_blobs[6] = model_0A000023_test_frame_c;
		break;
	case 0x0a000024:
		input_blobs[4] = model_0A000024_test_frame_w;
		input_blobs[5] = model_0A000024_test_frame_h;
		input_blobs[6] = model_0A000024_test_frame_c;
		break;
	case 0x0a000025:
		input_blobs[4] = model_0A000025_test_frame_w;
		input_blobs[5] = model_0A000025_test_frame_h;
		input_blobs[6] = model_0A000025_test_frame_c;
		break;
	case 0x0a000026:
		input_blobs[4] = model_0A000026_test_frame_w;
		input_blobs[5] = model_0A000026_test_frame_h;
		input_blobs[6] = model_0A000026_test_frame_c;
		break;
	case 0x0a000027:
		input_blobs[4] = model_0A000027_test_frame_w;
		input_blobs[5] = model_0A000027_test_frame_h;
		input_blobs[6] = model_0A000027_test_frame_c;
		break;
	case 0x0a000028:
		input_blobs[4] = model_0A000028_test_frame_w;
		input_blobs[5] = model_0A000028_test_frame_h;
		input_blobs[6] = model_0A000028_test_frame_c;
		break;
	case 0x0a000029:
		input_blobs[4] = model_0A000029_test_frame_w;
		input_blobs[5] = model_0A000029_test_frame_h;
		input_blobs[6] = model_0A000029_test_frame_c;
		break;
	case 0x0a00002a:
		input_blobs[4] = model_0A00002A_test_frame_w;
		input_blobs[5] = model_0A00002A_test_frame_h;
		input_blobs[6] = model_0A00002A_test_frame_c;
		break;
	case 0x0a00002b:
		input_blobs[4] = model_0A00002B_test_frame_w;
		input_blobs[5] = model_0A00002B_test_frame_h;
		input_blobs[6] = model_0A00002B_test_frame_c;
		break;
	case 0x0a00002c:
		input_blobs[4] = model_0A00002C_test_frame_w;
		input_blobs[5] = model_0A00002C_test_frame_h;
		input_blobs[6] = model_0A00002C_test_frame_c;
		break;
	case 0x0a00002d:
		input_blobs[4] = model_0A00002D_test_frame_w;
		input_blobs[5] = model_0A00002D_test_frame_h;
		input_blobs[6] = model_0A00002D_test_frame_c;
		break;
	case 0x0a000031:
		input_blobs[4] = model_0A000031_test_frame_w;
		input_blobs[5] = model_0A000031_test_frame_h;
		input_blobs[6] = model_0A000031_test_frame_c;
		break;
	case 0x0a000032:
		input_blobs[4] = model_0A000032_test_frame_w;
		input_blobs[5] = model_0A000032_test_frame_h;
		input_blobs[6] = model_0A000032_test_frame_c;
		break;
	case 0x0a000033:
		input_blobs[4] = model_0A000033_test_frame_w;
		input_blobs[5] = model_0A000033_test_frame_h;
		input_blobs[6] = model_0A000033_test_frame_c;
		break;
	case 0x0a010000:
		input_blobs[4] = FAS_test_frame_w;
		input_blobs[5] = FAS_test_frame_h;
		input_blobs[6] = FAS_test_frame_c;
		break;
	case 0x0a010001:
		input_blobs[4] = FaceAttrsCls_test_frame_w;
		input_blobs[5] = FaceAttrsCls_test_frame_h;
		input_blobs[6] = FaceAttrsCls_test_frame_c;
		break;
	case 0x0a010002:
		input_blobs[4] = model_0A010002_test_frame_w;
		input_blobs[5] = model_0A010002_test_frame_h;
		input_blobs[6] = model_0A010002_test_frame_c;
		break;
	case 0x0a010003:
		input_blobs[4] = model_0A010003_test_frame_w;
		input_blobs[5] = model_0A010003_test_frame_h;
		input_blobs[6] = model_0A010003_test_frame_c;
		break;
	case 0x0a010004:
		input_blobs[4] = model_0A010004_test_frame_w;
		input_blobs[5] = model_0A010004_test_frame_h;
		input_blobs[6] = model_0A010004_test_frame_c;
		break;
	case 0x0a010005:
		input_blobs[4] = model_0A010005_test_frame_w;
		input_blobs[5] = model_0A010005_test_frame_h;
		input_blobs[6] = model_0A010005_test_frame_c;
		break;
	case 0x0a010006:
		input_blobs[4] = model_0A010006_test_frame_w;
		input_blobs[5] = model_0A010006_test_frame_h;
		input_blobs[6] = model_0A010006_test_frame_c;
		break;
	case 0x0a010007:
		input_blobs[4] = model_0A010007_test_frame_w;
		input_blobs[5] = model_0A010007_test_frame_h;
		input_blobs[6] = model_0A010007_test_frame_c;
		break;
	case 0x0a020001:
		input_blobs[4] = FaceRecognit_test_frame_w;
		input_blobs[5] = FaceRecognit_test_frame_h;
		input_blobs[6] = FaceRecognit_test_frame_c;
		break;
	case 0x0a020002:
		input_blobs[4] = model_0A020002_test_frame_w;
		input_blobs[5] = model_0A020002_test_frame_h;
		input_blobs[6] = model_0A020002_test_frame_c;
		break;
	default:
		/* not reached: the check above accepts only the ids listed here */
		log("NNA_Process_BPP_DM: model_id error.\n");
		return -1;
	}

	if (NNE_Run_BPP_DM(*(void **)((u8 *)nna_handle + 0xc), input_blobs,
			   output_blobs) != 0) {
		switch (model_id) {
		case 0x0a000001:
			log("NNA_Process_BPP_DM: model_id[0x%08x] NNE_Run_BPP_Interrupt_DM return error.\n",
			    model_id);
			break;
		case 0x0a00001a ... 0x0a00001b:
		case 0x0a000021 ... 0x0a000022:
		case 0x0a010007:
			log("NNA_Process_Polling: model_id[0x%08x] NNE_Run_BPP_DM return error.\n",
			    model_id);
			break;
		default:
			log("NNA_Process_BPP_DM: model_id[0x%08x] NNE_Run_BPP_DM return error.\n",
			    model_id);
			break;
		}
		return -1;
	}

	switch (model_id) {
	case 0x0a000000 ... 0x0a000002:
	case 0x0a000006:
	case 0x0a000010:
	case 0x0a000015:
		if (ssd_detect_post_process(nna_handle, input_blobs,
					    output_blobs) == 0)
			return 0;
		log("NNA_Process_BPP_DM: model_id[0x%08x] ssd_detect_post_process return error.\n",
		    model_id);
		return -1;
	case 0x0a000005:
		if (FaceDet_post_process(nna_handle, input_blobs,
					 output_blobs) == 0)
			return 0;
		log("NNA_Process_BPP_DM: FaceDet_post_process return error.\n");
		return -1;
	case 0x0a000007 ... 0x0a00000d:
	case 0x0a00001c:
		if (yolo_detect_post_process(nna_handle, input_blobs,
					     output_blobs) == 0)
			return 0;
		log("NNA_Process_BPP_DM: model_id[0x%08x] yolo_detect_post_process return error.\n",
		    model_id);
		return -1;
	case 0x0a00000e ... 0x0a00000f:
	case 0x0a000012:
	case 0x0a000014:
	case 0x0a000016:
	case 0x0a000018:
	case 0x0a00001d ... 0x0a00001e:
	case 0x0a000020:
	case 0x0a000024:
	case 0x0a000026 ... 0x0a000027:
	case 0x0a000029 ... 0x0a00002c:
	case 0x0a000031 ... 0x0a000033:
		if (yolo_detect_post_process_case2(nna_handle, input_blobs,
						   output_blobs) == 0)
			return 0;
		log("NNA_Process_BPP_DM: model_id[0x%08x] yolo_detect_post_process_case2 return error.\n",
		    model_id);
		return -1;
	case 0x0a000011:
	case 0x0a000013:
	case 0x0a000017:
		if (ssd_detect_post_process_case2(nna_handle, input_blobs,
						  output_blobs) == 0)
			return 0;
		log("NNA_Process_BPP_DM: model_id[0x%08x] ssd_detect_post_process_case2 return error.\n",
		    model_id);
		return -1;
	case 0x0a00001a:
		if (ssd_detect_post_process_2class(nna_handle, input_blobs,
						   output_blobs) == 0)
			return 0;
		log("NNA_Process_Polling: model_id[0x%08x] ssd_detect_post_process_2class return error.\n",
		    model_id);
		return -1;
	case 0x0a00001b:
		if (yolo_detect_post_process_case2(nna_handle, input_blobs,
						   output_blobs) == 0)
			return 0;
		log("NNA_Process_Polling: model_id[0x%08x] yolo_detect_post_process_case2 return error.\n",
		    model_id);
		return -1;
	case 0x0a000021:
		if (yolo_detect_post_process(nna_handle, input_blobs,
					     output_blobs) == 0)
			return 0;
		log("NNA_Process_Polling: model_id[0x%08x] yolo_detect_post_process return error.\n",
		    model_id);
		return -1;
	case 0x0a000022:
		if (model_0A000022_post_process(nna_handle, input_blobs,
						output_blobs) == 0)
			return 0;
		log("NNA_Process_Polling: model_id[0x%08x] yolo_detect_post_process return error.\n",
		    model_id);
		return -1;
	case 0x0a000023:
	case 0x0a000025:
	case 0x0a000028:
	case 0x0a00002d:
		if (yolo_detect_post_process_case2(nna_handle, input_blobs,
						   output_blobs) == 0)
			return 0;
		log("NNA_Process_BPP_DM: model_id[0x%08x] yolo_detect_post_process return error.\n",
		    model_id);
		return -1;
	case 0x0a010000:
		if (FAS_post_process(nna_handle, input_blobs,
				     output_blobs) == 0)
			return 0;
		log("NNA_Process_BPP_DM: FAS_post_process return error.\n");
		return -1;
	case 0x0a010001:
		if (FaceAttrsCls_post_process(nna_handle, input_blobs,
					      output_blobs) == 0)
			return 0;
		log("NNA_Process_BPP_DM: FaceAttrsCls_post_process return error.\n");
		return -1;
	case 0x0a010002 ... 0x0a010006:
		if (classify_post_process(nna_handle, input_blobs,
					  output_blobs) == 0)
			return 0;
		log("NNA_Process_BPP_DM: classify_post_process return error.\n");
		return -1;
	case 0x0a010007:
		if (classify_post_process(nna_handle, input_blobs,
					  output_blobs) == 0)
			return 0;
		log("NNA_Process_Polling: classify_post_process return error.\n");
		return -1;
	case 0x0a020001:
		if (FaceRecognit_post_process(nna_handle, input_blobs,
					      output_blobs) == 0)
			return 0;
		log("NNA_Process_BPP_DM: FaceRecognit_post_process return error.\n");
		return -1;
	case 0x0a020002:
		if (model_0A020002_post_process(nna_handle, input_blobs,
						output_blobs) == 0)
			return 0;
		log("NNA_Process_BPP_DM: model_0A020002_post_process return error.\n");
		return -1;
	default:
		/* not reached: the switch above handled every other id */
		return -1;
	}
}

/*
 * Runs one frame through the network of nna_handle on the BPP engine, with
 * feature memory that is allocated for this call only, then calls the
 * post-processing function of its model.
 *
 * Layouts read from the disassembly:
 *   nna_handle    +0x00 table {log, alloc, free}, +0x08 model_id,
 *                 +0x0c handle for NNE_Run_BPP_DM_DynamicMemory()
 *   pFrame        +0x00 pData, +0x04 pa, +0x08 size
 *   both blobs    0x1e4 bytes: count +0x00, then 40-byte blobs from +0x04:
 *                 data +0x00, pa +0x04, size +0x08, width +0x0c, height +0x10,
 *                 channels +0x14, scale +0x18, memory_type +0x24
 * The blob field names are those of NNA_Process(), which fills the same words.
 * The other words of the input blob are not initialised, as in the stock code.
 *
 * The stock code repeats the size setup, the NNE_Run_BPP_DM_DynamicMemory()
 * call and the post-processing once per model id. The 55 copies differ only in
 * the size variables, the post-processing function and the messages, so they
 * are merged here.
 *
 * Suspected vendor bugs, kept. All of them are wrong names in messages:
 * - every message names NNA_Process_BPP_DM() or NNA_Process_Polling() instead
 *   of this function;
 * - for 0x0a000001 the message names NNE_Run_BPP_Interrupt_DM(), but the call
 *   is the same as for the other models;
 * - for 0x0a000022, 0x0a000023, 0x0a000025, 0x0a000028 and 0x0a00002d the
 *   message names yolo_detect_post_process(), which is not the function that
 *   failed.
 *
 * Uncertain: that blob +0x18 is a scale in the input blob too, as it is in the
 * output blobs.
 */
int NNA_Process_BPP_DM_DynamicMemory(void *nna_handle, void *pFrame)
{
	u32 input_blobs[0x1e4 / 4];
	u32 output_blobs[0x1e4 / 4];
	void (*log)(const char *fmt, ...);
	int model_id;
	u32 pData;
	u32 pa;

	if (!nna_handle)
		return -1;
	log = **(void (***)(const char *, ...))nna_handle;
	model_id = *(int *)((u8 *)nna_handle + 8);

	if (!pFrame || *(u32 *)pFrame == 0 ||
	    *(u32 *)((u8 *)pFrame + 4) % 4 != 0) {
		log("NNA_Process_BPP_DM: ((pFrame == NULL) || (pFrame->pData == NULL) || (pFrame->pa % 4 != 0))\n");
		return -1;
	}
	pData = *(u32 *)pFrame;
	pa = *(u32 *)((u8 *)pFrame + 4);

	switch (model_id) {
	case 0x0a000000 ... 0x0a000002:
	case 0x0a000005 ... 0x0a000018:
	case 0x0a00001a ... 0x0a00001e:
	case 0x0a000020 ... 0x0a00002d:
	case 0x0a000031 ... 0x0a000033:
	case 0x0a010000 ... 0x0a010007:
	case 0x0a020001 ... 0x0a020002:
		break;
	default:
		log("NNA_Process_BPP_DM: nna_handle->model_id error.\n");
		return -1;
	}

	input_blobs[0] = 1;
	input_blobs[1] = pData;
	input_blobs[2] = pa;
	input_blobs[3] = *(u32 *)((u8 *)pFrame + 8);
	input_blobs[7] = 1;
	input_blobs[10] = 0;

	switch (model_id) {
	case 0x0a000000:
		input_blobs[4] = PersonFaceDet320_test_frame_w;
		input_blobs[5] = PersonFaceDet320_test_frame_h;
		input_blobs[6] = PersonFaceDet320_test_frame_c;
		break;
	case 0x0a000001:
		input_blobs[4] = PersonFaceDet480_test_frame_w;
		input_blobs[5] = PersonFaceDet480_test_frame_h;
		input_blobs[6] = PersonFaceDet480_test_frame_c;
		break;
	case 0x0a000002:
		input_blobs[4] = PersonFaceDet640_test_frame_w;
		input_blobs[5] = PersonFaceDet640_test_frame_h;
		input_blobs[6] = PersonFaceDet640_test_frame_c;
		break;
	case 0x0a000005:
		input_blobs[4] = FaceDet_test_frame_w;
		input_blobs[5] = FaceDet_test_frame_h;
		input_blobs[6] = FaceDet_test_frame_c;
		break;
	case 0x0a000006:
		input_blobs[4] = PetPersonDet320_test_frame_w;
		input_blobs[5] = PetPersonDet320_test_frame_h;
		input_blobs[6] = PetPersonDet320_test_frame_c;
		break;
	case 0x0a000007:
		input_blobs[4] = model_0A000007_test_frame_w;
		input_blobs[5] = model_0A000007_test_frame_h;
		input_blobs[6] = model_0A000007_test_frame_c;
		break;
	case 0x0a000008:
		input_blobs[4] = model_0A000008_test_frame_w;
		input_blobs[5] = model_0A000008_test_frame_h;
		input_blobs[6] = model_0A000008_test_frame_c;
		break;
	case 0x0a000009:
		input_blobs[4] = model_0A000009_test_frame_w;
		input_blobs[5] = model_0A000009_test_frame_h;
		input_blobs[6] = model_0A000009_test_frame_c;
		break;
	case 0x0a00000a:
		input_blobs[4] = model_0A00000A_test_frame_w;
		input_blobs[5] = model_0A00000A_test_frame_h;
		input_blobs[6] = model_0A00000A_test_frame_c;
		break;
	case 0x0a00000b:
		input_blobs[4] = model_0A00000B_test_frame_w;
		input_blobs[5] = model_0A00000B_test_frame_h;
		input_blobs[6] = model_0A00000B_test_frame_c;
		break;
	case 0x0a00000c:
		input_blobs[4] = model_0A00000C_test_frame_w;
		input_blobs[5] = model_0A00000C_test_frame_h;
		input_blobs[6] = model_0A00000C_test_frame_c;
		break;
	case 0x0a00000d:
		input_blobs[4] = model_0A00000D_test_frame_w;
		input_blobs[5] = model_0A00000D_test_frame_h;
		input_blobs[6] = model_0A00000D_test_frame_c;
		break;
	case 0x0a00000e:
		input_blobs[4] = model_0A00000E_test_frame_w;
		input_blobs[5] = model_0A00000E_test_frame_h;
		input_blobs[6] = model_0A00000E_test_frame_c;
		break;
	case 0x0a00000f:
		input_blobs[4] = model_0A00000F_test_frame_w;
		input_blobs[5] = model_0A00000F_test_frame_h;
		input_blobs[6] = model_0A00000F_test_frame_c;
		break;
	case 0x0a000010:
		input_blobs[4] = model_0A000010_test_frame_w;
		input_blobs[5] = model_0A000010_test_frame_h;
		input_blobs[6] = model_0A000010_test_frame_c;
		break;
	case 0x0a000011:
		input_blobs[4] = model_0A000011_test_frame_w;
		input_blobs[5] = model_0A000011_test_frame_h;
		input_blobs[6] = model_0A000011_test_frame_c;
		break;
	case 0x0a000012:
		input_blobs[4] = model_0A000012_test_frame_w;
		input_blobs[5] = model_0A000012_test_frame_h;
		input_blobs[6] = model_0A000012_test_frame_c;
		break;
	case 0x0a000013:
		input_blobs[4] = model_0A000013_test_frame_w;
		input_blobs[5] = model_0A000013_test_frame_h;
		input_blobs[6] = model_0A000013_test_frame_c;
		break;
	case 0x0a000014:
		input_blobs[4] = model_0A000014_test_frame_w;
		input_blobs[5] = model_0A000014_test_frame_h;
		input_blobs[6] = model_0A000014_test_frame_c;
		break;
	case 0x0a000015:
		input_blobs[4] = model_0A000015_test_frame_w;
		input_blobs[5] = model_0A000015_test_frame_h;
		input_blobs[6] = model_0A000015_test_frame_c;
		break;
	case 0x0a000016:
		input_blobs[4] = model_0A000016_test_frame_w;
		input_blobs[5] = model_0A000016_test_frame_h;
		input_blobs[6] = model_0A000016_test_frame_c;
		break;
	case 0x0a000017:
		input_blobs[4] = model_0A000017_test_frame_w;
		input_blobs[5] = model_0A000017_test_frame_h;
		input_blobs[6] = model_0A000017_test_frame_c;
		break;
	case 0x0a000018:
		input_blobs[4] = model_0A000018_test_frame_w;
		input_blobs[5] = model_0A000018_test_frame_h;
		input_blobs[6] = model_0A000018_test_frame_c;
		break;
	case 0x0a00001a:
		input_blobs[4] = model_0A00001A_test_frame_w;
		input_blobs[5] = model_0A00001A_test_frame_h;
		input_blobs[6] = model_0A00001A_test_frame_c;
		break;
	case 0x0a00001b:
		input_blobs[4] = model_0A00001B_test_frame_w;
		input_blobs[5] = model_0A00001B_test_frame_h;
		input_blobs[6] = model_0A00001B_test_frame_c;
		break;
	case 0x0a00001c:
		input_blobs[4] = model_0A00001C_test_frame_w;
		input_blobs[5] = model_0A00001C_test_frame_h;
		input_blobs[6] = model_0A00001C_test_frame_c;
		break;
	case 0x0a00001d:
		input_blobs[4] = model_0A00001D_test_frame_w;
		input_blobs[5] = model_0A00001D_test_frame_h;
		input_blobs[6] = model_0A00001D_test_frame_c;
		break;
	case 0x0a00001e:
		input_blobs[4] = model_0A00001E_test_frame_w;
		input_blobs[5] = model_0A00001E_test_frame_h;
		input_blobs[6] = model_0A00001E_test_frame_c;
		break;
	case 0x0a000020:
		input_blobs[4] = model_0A000020_test_frame_w;
		input_blobs[5] = model_0A000020_test_frame_h;
		input_blobs[6] = model_0A000020_test_frame_c;
		break;
	case 0x0a000021:
		input_blobs[4] = model_0A000021_test_frame_w;
		input_blobs[5] = model_0A000021_test_frame_h;
		input_blobs[6] = model_0A000021_test_frame_c;
		break;
	case 0x0a000022:
		input_blobs[4] = model_0A000022_test_frame_w;
		input_blobs[5] = model_0A000022_test_frame_h;
		input_blobs[6] = model_0A000022_test_frame_c;
		break;
	case 0x0a000023:
		input_blobs[4] = model_0A000023_test_frame_w;
		input_blobs[5] = model_0A000023_test_frame_h;
		input_blobs[6] = model_0A000023_test_frame_c;
		break;
	case 0x0a000024:
		input_blobs[4] = model_0A000024_test_frame_w;
		input_blobs[5] = model_0A000024_test_frame_h;
		input_blobs[6] = model_0A000024_test_frame_c;
		break;
	case 0x0a000025:
		input_blobs[4] = model_0A000025_test_frame_w;
		input_blobs[5] = model_0A000025_test_frame_h;
		input_blobs[6] = model_0A000025_test_frame_c;
		break;
	case 0x0a000026:
		input_blobs[4] = model_0A000026_test_frame_w;
		input_blobs[5] = model_0A000026_test_frame_h;
		input_blobs[6] = model_0A000026_test_frame_c;
		break;
	case 0x0a000027:
		input_blobs[4] = model_0A000027_test_frame_w;
		input_blobs[5] = model_0A000027_test_frame_h;
		input_blobs[6] = model_0A000027_test_frame_c;
		break;
	case 0x0a000028:
		input_blobs[4] = model_0A000028_test_frame_w;
		input_blobs[5] = model_0A000028_test_frame_h;
		input_blobs[6] = model_0A000028_test_frame_c;
		break;
	case 0x0a000029:
		input_blobs[4] = model_0A000029_test_frame_w;
		input_blobs[5] = model_0A000029_test_frame_h;
		input_blobs[6] = model_0A000029_test_frame_c;
		break;
	case 0x0a00002a:
		input_blobs[4] = model_0A00002A_test_frame_w;
		input_blobs[5] = model_0A00002A_test_frame_h;
		input_blobs[6] = model_0A00002A_test_frame_c;
		break;
	case 0x0a00002b:
		input_blobs[4] = model_0A00002B_test_frame_w;
		input_blobs[5] = model_0A00002B_test_frame_h;
		input_blobs[6] = model_0A00002B_test_frame_c;
		break;
	case 0x0a00002c:
		input_blobs[4] = model_0A00002C_test_frame_w;
		input_blobs[5] = model_0A00002C_test_frame_h;
		input_blobs[6] = model_0A00002C_test_frame_c;
		break;
	case 0x0a00002d:
		input_blobs[4] = model_0A00002D_test_frame_w;
		input_blobs[5] = model_0A00002D_test_frame_h;
		input_blobs[6] = model_0A00002D_test_frame_c;
		break;
	case 0x0a000031:
		input_blobs[4] = model_0A000031_test_frame_w;
		input_blobs[5] = model_0A000031_test_frame_h;
		input_blobs[6] = model_0A000031_test_frame_c;
		break;
	case 0x0a000032:
		input_blobs[4] = model_0A000032_test_frame_w;
		input_blobs[5] = model_0A000032_test_frame_h;
		input_blobs[6] = model_0A000032_test_frame_c;
		break;
	case 0x0a000033:
		input_blobs[4] = model_0A000033_test_frame_w;
		input_blobs[5] = model_0A000033_test_frame_h;
		input_blobs[6] = model_0A000033_test_frame_c;
		break;
	case 0x0a010000:
		input_blobs[4] = FAS_test_frame_w;
		input_blobs[5] = FAS_test_frame_h;
		input_blobs[6] = FAS_test_frame_c;
		break;
	case 0x0a010001:
		input_blobs[4] = FaceAttrsCls_test_frame_w;
		input_blobs[5] = FaceAttrsCls_test_frame_h;
		input_blobs[6] = FaceAttrsCls_test_frame_c;
		break;
	case 0x0a010002:
		input_blobs[4] = model_0A010002_test_frame_w;
		input_blobs[5] = model_0A010002_test_frame_h;
		input_blobs[6] = model_0A010002_test_frame_c;
		break;
	case 0x0a010003:
		input_blobs[4] = model_0A010003_test_frame_w;
		input_blobs[5] = model_0A010003_test_frame_h;
		input_blobs[6] = model_0A010003_test_frame_c;
		break;
	case 0x0a010004:
		input_blobs[4] = model_0A010004_test_frame_w;
		input_blobs[5] = model_0A010004_test_frame_h;
		input_blobs[6] = model_0A010004_test_frame_c;
		break;
	case 0x0a010005:
		input_blobs[4] = model_0A010005_test_frame_w;
		input_blobs[5] = model_0A010005_test_frame_h;
		input_blobs[6] = model_0A010005_test_frame_c;
		break;
	case 0x0a010006:
		input_blobs[4] = model_0A010006_test_frame_w;
		input_blobs[5] = model_0A010006_test_frame_h;
		input_blobs[6] = model_0A010006_test_frame_c;
		break;
	case 0x0a010007:
		input_blobs[4] = model_0A010007_test_frame_w;
		input_blobs[5] = model_0A010007_test_frame_h;
		input_blobs[6] = model_0A010007_test_frame_c;
		break;
	case 0x0a020001:
		input_blobs[4] = FaceRecognit_test_frame_w;
		input_blobs[5] = FaceRecognit_test_frame_h;
		input_blobs[6] = FaceRecognit_test_frame_c;
		break;
	case 0x0a020002:
		input_blobs[4] = model_0A020002_test_frame_w;
		input_blobs[5] = model_0A020002_test_frame_h;
		input_blobs[6] = model_0A020002_test_frame_c;
		break;
	default:
		log("NNA_Process_BPP_DM: model_id error.\n");
		return -1;
	}

	if (NNE_Run_BPP_DM_DynamicMemory(*(u8 **)((u8 *)nna_handle + 0xc),
					 input_blobs, output_blobs) != 0) {
		switch (model_id) {
		case 0x0a000001:
			log("NNA_Process_BPP_DM: model_id[0x%08x] NNE_Run_BPP_Interrupt_DM return error.\n",
			    model_id);
			break;
		case 0x0a00001a ... 0x0a00001b:
		case 0x0a000021 ... 0x0a000022:
		case 0x0a010007:
			log("NNA_Process_Polling: model_id[0x%08x] NNE_Run_BPP_DM_DynamicMemory return error.\n",
			    model_id);
			break;
		default:
			log("NNA_Process_BPP_DM: model_id[0x%08x] NNE_Run_BPP_DM_DynamicMemory return error.\n",
			    model_id);
			break;
		}
		return -1;
	}

	switch (model_id) {
	case 0x0a000000 ... 0x0a000002:
	case 0x0a000006:
	case 0x0a000010:
	case 0x0a000015:
		if (ssd_detect_post_process(nna_handle, input_blobs,
					    output_blobs) == 0)
			return 0;
		log("NNA_Process_BPP_DM: model_id[0x%08x] ssd_detect_post_process return error.\n",
		    model_id);
		return -1;
	case 0x0a000005:
		if (FaceDet_post_process(nna_handle, input_blobs,
					 output_blobs) == 0)
			return 0;
		log("NNA_Process_BPP_DM: FaceDet_post_process return error.\n");
		return -1;
	case 0x0a000007 ... 0x0a00000d:
	case 0x0a00001c:
		if (yolo_detect_post_process(nna_handle, input_blobs,
					     output_blobs) == 0)
			return 0;
		log("NNA_Process_BPP_DM: model_id[0x%08x] yolo_detect_post_process return error.\n",
		    model_id);
		return -1;
	case 0x0a000021:
		if (yolo_detect_post_process(nna_handle, input_blobs,
					     output_blobs) == 0)
			return 0;
		log("NNA_Process_Polling: model_id[0x%08x] yolo_detect_post_process return error.\n",
		    model_id);
		return -1;
	case 0x0a00000e ... 0x0a00000f:
	case 0x0a000012:
	case 0x0a000014:
	case 0x0a000016:
	case 0x0a000018:
	case 0x0a00001d ... 0x0a00001e:
	case 0x0a000020:
	case 0x0a000024:
	case 0x0a000026 ... 0x0a000027:
	case 0x0a000029 ... 0x0a00002c:
	case 0x0a000031 ... 0x0a000033:
		if (yolo_detect_post_process_case2(nna_handle, input_blobs,
						   output_blobs) == 0)
			return 0;
		log("NNA_Process_BPP_DM: model_id[0x%08x] yolo_detect_post_process_case2 return error.\n",
		    model_id);
		return -1;
	case 0x0a00001b:
		if (yolo_detect_post_process_case2(nna_handle, input_blobs,
						   output_blobs) == 0)
			return 0;
		log("NNA_Process_Polling: model_id[0x%08x] yolo_detect_post_process_case2 return error.\n",
		    model_id);
		return -1;
	case 0x0a000011:
	case 0x0a000013:
	case 0x0a000017:
		if (ssd_detect_post_process_case2(nna_handle, input_blobs,
						  output_blobs) == 0)
			return 0;
		log("NNA_Process_BPP_DM: model_id[0x%08x] ssd_detect_post_process_case2 return error.\n",
		    model_id);
		return -1;
	case 0x0a00001a:
		if (ssd_detect_post_process_2class(nna_handle, input_blobs,
						   output_blobs) == 0)
			return 0;
		log("NNA_Process_Polling: model_id[0x%08x] ssd_detect_post_process_2class return error.\n",
		    model_id);
		return -1;
	case 0x0a000022:
		if (model_0A000022_post_process(nna_handle, input_blobs,
						output_blobs) == 0)
			return 0;
		log("NNA_Process_Polling: model_id[0x%08x] yolo_detect_post_process return error.\n",
		    model_id);
		return -1;
	case 0x0a000023:
	case 0x0a000025:
	case 0x0a000028:
	case 0x0a00002d:
		if (yolo_detect_post_process_case2(nna_handle, input_blobs,
						   output_blobs) == 0)
			return 0;
		log("NNA_Process_BPP_DM: model_id[0x%08x] yolo_detect_post_process return error.\n",
		    model_id);
		return -1;
	case 0x0a010000:
		if (FAS_post_process(nna_handle, input_blobs,
				     output_blobs) == 0)
			return 0;
		log("NNA_Process_BPP_DM: FAS_post_process return error.\n");
		return -1;
	case 0x0a010001:
		if (FaceAttrsCls_post_process(nna_handle, input_blobs,
					      output_blobs) == 0)
			return 0;
		log("NNA_Process_BPP_DM: FaceAttrsCls_post_process return error.\n");
		return -1;
	case 0x0a010002 ... 0x0a010006:
		if (classify_post_process(nna_handle, input_blobs,
					  output_blobs) == 0)
			return 0;
		log("NNA_Process_BPP_DM: classify_post_process return error.\n");
		return -1;
	case 0x0a010007:
		if (classify_post_process(nna_handle, input_blobs,
					  output_blobs) == 0)
			return 0;
		log("NNA_Process_Polling: classify_post_process return error.\n");
		return -1;
	case 0x0a020001:
		if (FaceRecognit_post_process(nna_handle, input_blobs,
					      output_blobs) == 0)
			return 0;
		log("NNA_Process_BPP_DM: FaceRecognit_post_process return error.\n");
		return -1;
	case 0x0a020002:
		if (model_0A020002_post_process(nna_handle, input_blobs,
						output_blobs) == 0)
			return 0;
		log("NNA_Process_BPP_DM: model_0A020002_post_process return error.\n");
		return -1;
	default:
		/* not reached: the switch above handled every other id */
		return -1;
	}
}

int NNA_DeLoad_DynamicMemory(u8 *nna_handle)
{
	void **cb;
	void (*log)(const char *msg);
	void (*free_fn)(void *ptr);
	int ret;

	cb = NNE_Get_CallBackFun();
	if (!cb)
		return -1;

	if (!nna_handle) {
		log = cb[0];
		log("NNA_DeLoad_DynamicMemory: (nna_handle==NULL)\n");
		return -1;
	}

	if (*(void **)(nna_handle + 0xc)) {
		ret = NNE_Destroy_CH_DynamicMemory(*(u8 **)(nna_handle + 0xc));
		if (ret != 0) {
			log = cb[0];
			log("NNA_DeLoad_DynamicMemory: NNE_Destroy_CH error.\n");
			return -1;
		}
		*(void **)(nna_handle + 0xc) = NULL;
	}

	free_fn = cb[2];
	if (*(void **)(nna_handle + 0x10)) {
		free_fn(*(void **)(nna_handle + 0x10));
		*(void **)(nna_handle + 0x10) = NULL;
	}
	if (*(void **)(nna_handle + 0x14)) {
		free_fn(*(void **)(nna_handle + 0x14));
		*(void **)(nna_handle + 0x14) = NULL;
	}
	free_fn(nna_handle);
	return 0;
}

/*
 * Creates the network channel for a model and allocates its parameter and
 * result buffers, with default parameters.
 *
 * nna_handle (0x48 bytes): +0 callback table (log, malloc, free), +4 channel id,
 * +8 model id, +0xc network handle, +0x10 input parameters, +0x14 output
 * result, +0x18 model header (0x30 bytes).
 *
 * The stock code repeats the two allocations for every model id. They are
 * grouped here by buffer sizes, defaults and messages; the order of the calls
 * and stores is the same.
 *
 * The parameter names come from the messages of NNA_SetParam. The float
 * defaults are stored as their bit patterns, as in the stock code.
 *
 * Models 0x0a000026 to 0x0a00002c and 0x0a000031 to 0x0a000033 log their
 * allocation failures as "NNA_Load:", as in the stock code. Model 0x0a00001a
 * gets confidence threshold 300 here, but 0 in NNA_Load.
 *
 * Uncertain: the layouts of the result buffers are not known here, only sizes.
 */
int NNA_Load_DynamicMemory(int model_type, void *model, int model_len,
			   void **nna_handle, void **field_28)
{
	enum {
		PARAM_U16_DETECT_OBJECT,	/* confidence, iou, object */
		PARAM_U16_DETECT,		/* confidence, iou */
		PARAM_U16_CONFIDENCE,
		PARAM_U16_COS_DISTANCE,
		PARAM_U16_CONFIDENCE_X6,
		PARAM_FLOAT_DETECT,		/* confidence, iou */
		PARAM_FLOAT_CONFIDENCE,
	} param_kind;
	void **cb;
	void (*log)(const char *fmt, ...);
	void *(*malloc_fn)(u32 size);
	const char *no_param = "NNA_Load_DynamicMemory:\t(handle->net_input_param==NULL)\n";
	const char *no_result = "NNA_Load_DynamicMemory:\t(handle->net_output_result==NULL)\n";
	u8 *handle;
	u32 *header;
	void *param;
	void *result;
	u32 param_size;
	u32 result_size;
	int ch_id;
	int i;

	cb = NNE_Get_CallBackFun();
	if (!cb)
		return -1;

	log = (void (*)(const char *, ...))cb[0];
	malloc_fn = (void *(*)(u32))cb[1];

	if (*nna_handle) {
		log("NNA_Load_DynamicMemory: (*nna_handle != NULL)\n");
		return -1;
	}
	/* The message says "<=0", but only 0 is rejected here. */
	if (!model || model_len == 0) {
		log("NNA_Load_DynamicMemory: ((model_buffer == NULL)||(model_size<=0))\n");
		return -1;
	}

	handle = malloc_fn(0x48);
	if (!handle) {
		log("NNA_Load_DynamicMemory: handle malloc error!\n");
		return -1;
	}
	memset(handle, 0, 0x48);

	if (NNE_Create_CH_DynamicMemory(model, model_len, (int *)(handle + 0xc), &ch_id) != 0) {
		log("NNA_Load_DynamicMemory: NNE_Create_CH error!\n");
		goto fail;
	}
	if (!*(void **)(handle + 0xc)) {
		log("NNA_Load_DynamicMemory: (nna_handle->net_handle == NULL)\n");
		goto fail;
	}

	header = (u32 *)(handle + 0x18);
	NNE_Get_Model_Header(*(u32 **)(handle + 0xc), header);
	if (NNA_Check_Model(header[0], header[1], header[2], header[3],
			    header[4], header[5], header[6], header[7],
			    header[8], header[9], header[10], header[11],
			    model_type, model_len) != 0) {
		log("NNA_Load_DynamicMemory: NNA_Check_Model fail! Please check model file.\n");
		goto fail;
	}

	*(void ***)handle = cb;
	*(int *)(handle + 8) = model_type;
	*(int *)(handle + 4) = ch_id;

	switch (model_type) {
	case 0x0a000000:
	case 0x0a000001:
	case 0x0a000002:
	case 0x0a000006:
	case 0x0a000010:
	case 0x0a000015:
		param_kind = PARAM_U16_DETECT_OBJECT;
		param_size = 6;
		result_size = 0x194;
		break;
	case 0x0a000011:
		param_kind = PARAM_U16_DETECT_OBJECT;
		param_size = 6;
		result_size = 0x7d4;
		break;
	case 0x0a000013:
	case 0x0a000017:
		param_kind = PARAM_U16_DETECT_OBJECT;
		param_size = 6;
		result_size = 0xfa4;
		break;
	case 0x0a000005:
		param_kind = PARAM_U16_DETECT;
		param_size = 4;
		result_size = 0xcc;
		break;
	case 0x0a00001a:
		param_kind = PARAM_U16_DETECT;
		param_size = 4;
		result_size = 0x3ec;
		break;
	case 0x0a000007:
	case 0x0a000008:
	case 0x0a000009:
	case 0x0a00000a:
	case 0x0a00000b:
	case 0x0a00000c:
	case 0x0a00000d:
		param_kind = PARAM_FLOAT_DETECT;
		param_size = 8;
		result_size = 0x1e4;
		break;
	case 0x0a00000e:
	case 0x0a00000f:
	case 0x0a000012:
	case 0x0a000014:
	case 0x0a00001b:
	case 0x0a00001c:
	case 0x0a00001d:
	case 0x0a00001e:
	case 0x0a000020:
	case 0x0a000021:
	case 0x0a000022:
	case 0x0a000023:
	case 0x0a000024:
	case 0x0a000025:
	case 0x0a00002d:
		param_kind = PARAM_FLOAT_DETECT;
		param_size = 8;
		result_size = 0x4b4;
		break;
	case 0x0a000026:
	case 0x0a000027:
	case 0x0a000028:
	case 0x0a000029:
	case 0x0a00002a:
	case 0x0a00002b:
	case 0x0a00002c:
	case 0x0a000031:
	case 0x0a000032:
	case 0x0a000033:
		no_param = "NNA_Load:\t(handle->net_input_param==NULL)\n";
		no_result = "NNA_Load:\t(handle->net_output_result==NULL)\n";
		param_kind = PARAM_FLOAT_DETECT;
		param_size = 8;
		result_size = 0x4b4;
		break;
	case 0x0a000016:
	case 0x0a000018:
		param_kind = PARAM_FLOAT_DETECT;
		param_size = 8;
		result_size = 0xe14;
		break;
	case 0x0a010000:
		no_param = "NNA_Load_DynamicMemory:\t(handle->FAS_param==NULL)\n";
		param_kind = PARAM_U16_CONFIDENCE;
		param_size = 2;
		result_size = 4;
		break;
	case 0x0a010001:
		param_kind = PARAM_U16_CONFIDENCE_X6;
		param_size = 0xc;
		result_size = 0x18;
		break;
	case 0x0a010002:
	case 0x0a010003:
	case 0x0a010005:
	case 0x0a010006:
		param_kind = PARAM_FLOAT_CONFIDENCE;
		param_size = 4;
		result_size = 8;
		break;
	case 0x0a010004:
		param_kind = PARAM_FLOAT_CONFIDENCE;
		param_size = 4;
		result_size = 0x44;
		break;
	case 0x0a010007:
		param_kind = PARAM_FLOAT_CONFIDENCE;
		param_size = 4;
		result_size = 0x1c;
		break;
	case 0x0a020001:
	case 0x0a020002:
		param_kind = PARAM_U16_COS_DISTANCE;
		param_size = 2;
		result_size = 0x3ea;
		break;
	default:
		log("NNA_Load_DynamicMemory: model_id error.\n");
		goto fail;
	}

	param = malloc_fn(param_size);
	*(void **)(handle + 0x10) = param;
	if (!param) {
		log(no_param);
		goto fail;
	}

	switch (param_kind) {
	case PARAM_U16_DETECT_OBJECT:
		((u16 *)param)[0] = 300;
		((u16 *)param)[1] = 3;
		((u16 *)param)[2] = 2;
		break;
	case PARAM_U16_DETECT:
		((u16 *)param)[0] = 300;
		((u16 *)param)[1] = 3;
		break;
	case PARAM_U16_CONFIDENCE:
	case PARAM_U16_COS_DISTANCE:
		((u16 *)param)[0] = 800;
		break;
	case PARAM_U16_CONFIDENCE_X6:
		for (i = 0; i < 6; i++)
			((u16 *)param)[i] = 500;
		break;
	case PARAM_FLOAT_DETECT:
		((u32 *)param)[0] = 0x3e800000;	/* 0.25f */
		((u32 *)param)[1] = 0x3f000000;	/* 0.5f */
		break;
	case PARAM_FLOAT_CONFIDENCE:
		((u32 *)param)[0] = 0x3e800000;	/* 0.25f */
		break;
	}

	result = malloc_fn(result_size);
	*(void **)(handle + 0x14) = result;
	if (!result) {
		log(no_result);
		goto fail;
	}
	memset(result, 0, result_size);

	*nna_handle = handle;
	*(int *)field_28 = ch_id;
	return 0;

fail:
	NNA_DeLoad_DynamicMemory(handle);
	return -1;
}

int NNA_GetResult(void *handle, u32 *result)
{
	if (!handle)
		return -1;
	*result = *(u32 *)((u8 *)handle + 0x14);
	return 0;
}

char *NNA_GetModelVersion(void *nna_handle)
{
	u32 header[7];
	u32 version;
	const char *msg;

	if (!nna_handle) {
		msg = "NNA_GetModelVersion: NULL == nna_handle\n";
	} else if (*(void **)((u8 *)nna_handle + 0xc)) {
		NNE_Get_Model_Header(*(u32 **)((u8 *)nna_handle + 0xc), header);
		version = header[6];
		sprintf(nne_lib_version, "model_0x%08X_V%d.%02d.%02d",
			header[5], version >> 24, (version >> 16) & 0xff,
			(version >> 8) & 0xff);
		return nne_lib_version;
	} else {
		msg = "NNA_GetModelVersion: NULL == nna_handle->net_handle\n";
	}
	strcpy(nne_lib_version, msg);
	return nne_lib_version;
}

const char *NNA_GetLibVersion(void)
{
	return "libak_nna_h322ls_V1.00.09";
}

int get_max_s8_and_index(char *buf, int len, char *max_val, int *max_idx)
{
	int i;
	int idx;
	s8 max;

	/* stock compares signed bytes (ldrsb); plain char is unsigned here */
	if (!buf)
		return -1;
	max = (s8)buf[0];
	idx = 0;
	for (i = 1; i < len; i++) {
		if (max < (s8)buf[i]) {
			max = (s8)buf[i];
			idx = i;
		}
	}
	*max_val = max;
	*max_idx = idx;
	return 0;
}

/*
 * Logistic sigmoid, 1 / (1 + exp(-x)). Soft-float: x and the result travel in
 * r0. The three yolo-style post-process functions call it.
 *
 * Uncertain: the function has no symbol and no strings, so its original name is
 * unknown.
 */
float nne_sigmoid(float x)
{
	return (float)(1.0 / (exp(-x) + 1.0));
}

int nne_get_label_and_confidence(int arg0, int arg1, int arg2, int bits, u8 *dir, u16 *out)
{
	u32 scale;
	u32 a;
	u32 b;
	u32 idx;
	int delta_a;
	int delta_b;

	scale = __aeabi_uidiv(32, bits);
	if (bits != 32 && (((u32)bits - 8) & ~8u) != 0)
		return -1;

	if (arg2 < arg1) {
		*dir = 1;
		delta_a = arg1 - arg0;
	} else {
		*dir = 2;
		delta_a = arg2 - arg0;
	}

	if (arg2 < arg1)
		delta_b = arg1 - arg2;
	else
		delta_b = arg2 - arg1;

	a = (scale * (u32)delta_a) / 3;
	if (a >= 0x3f)
		a = 0x3f;
	b = ((u32)delta_b * scale) / 3;
	if (b >= 0x3f)
		b = 0x3f;

	if (a < b)
		idx = a + (((b + 1) * b) >> 1);
	else
		idx = b + (((a + 1) * a) >> 1);

	*out = nne_kernel_m_pair_table[idx];
	return 0;
}

int nne_my_nms_int(void *handle, u8 *boundingBox, u16 *bboxScore,
		   int threshold, u16 count, u16 *out_count)
{
	void (*log)(const char *msg);
	void *(*alloc)(u32 size);
	void (*free_fn)(void *ptr);
	u16 *heros;
	u8 *bbox;
	u8 *hero;
	u8 *other;
	u16 n;
	u16 kept;
	u16 i;
	u16 j;
	u16 score;
	u16 score_next;
	u16 idx;
	s16 box_idx;
	int x1;
	int y1;
	int width;
	int height;
	int inter;
	u32 remain;

	log = *(void (**)(const char *))(u8 *)handle;
	if (boundingBox == NULL) {
		log("nne_my_nms_int error! (NULL == boundingBox_)\n");
		return -1;
	}
	if (bboxScore == NULL) {
		log("nne_my_nms_int error! (NULL == bboxScore_)\n");
		return -1;
	}
	if (count < 2) {
		*out_count = count;
		return 0;
	}

	alloc = *(void *(**)(u32))((u8 *)handle + 4);
	free_fn = *(void (**)(void *))((u8 *)handle + 8);
	heros = alloc(400);
	if (heros == NULL) {
		log("nne_my_nms_int error! (heros==NULL)\n");
		return -1;
	}

	bbox = alloc(0x15e0);
	if (bbox == NULL) {
		log("nne_my_nms_int error! (bbox==NULL)\n");
		free_fn(heros);
		return -1;
	}

	n = count;
	while (--n != 0) {
		for (i = 0; i < n; i++) {
			score = bboxScore[i * 2];
			score_next = bboxScore[i * 2 + 2];
			if (score > score_next) {
				idx = bboxScore[i * 2 + 1];
				bboxScore[i * 2] = score_next;
				bboxScore[i * 2 + 2] = score;
				bboxScore[i * 2 + 1] = bboxScore[i * 2 + 3];
				bboxScore[i * 2 + 3] = idx;
			}
		}
	}

	kept = 0;
	remain = count;
	do {
		box_idx = (s16)bboxScore[remain * 2 - 1];
		remain = (remain - 1) & 0xffff;
		if (box_idx >= 0) {
			heros[kept] = (u16)box_idx;
			kept = (kept + 1) & 0xffff;
			hero = boundingBox + box_idx * 0x1c;
			*(u32 *)(hero + 0x18) = 0;
			other = boundingBox;
			for (i = 0; (i & 0xffff) < count; i++) {
				if (*(u32 *)(other + 0x18) == 1) {
					x1 = *(int *)(other + 4);
					if (x1 <= *(int *)(hero + 4))
						x1 = *(int *)(hero + 4);
					if (*(int *)(other + 0xc) < *(int *)(hero + 0xc))
						width = *(int *)(other + 0xc) - x1;
					else
						width = *(int *)(hero + 0xc) - x1;
					y1 = *(int *)(other + 8);
					if (y1 <= *(int *)(hero + 8))
						y1 = *(int *)(hero + 8);
					if (*(int *)(other + 0x10) < *(int *)(hero + 0x10))
						height = *(int *)(other + 0x10) - y1;
					else
						height = *(int *)(hero + 0x10) - y1;
					if (width < 0)
						width = 0;
					if (height < 0)
						height = 0;
					inter = width * height;
					if (inter * (threshold + 10) -
					    (*(int *)(other + 0x14) + *(int *)(hero + 0x14)) *
					    threshold > 0) {
						*(u32 *)(other + 0x18) = 0;
						for (j = 0; j < remain; j = (j + 1) & 0xffff) {
							if ((s16)bboxScore[j * 2 + 1] == i) {
								bboxScore[j * 2 + 1] = 0xffff;
								break;
							}
						}
					}
				}
				other += 0x1c;
			}
		}
	} while (remain != 0);

	for (i = 0; i != kept; i = (i + 1) & 0xffff)
		*(u32 *)(boundingBox + (s16)heros[i] * 0x1c + 0x18) = 1;

	memset(bbox, 0, kept * 0x1c);
	for (i = 0; (i & 0xffff) < kept; i++)
		memcpy(bbox + i * 0x1c,
		       boundingBox + (s16)heros[i] * 0x1c, 0x1c);
	memset(boundingBox, 0, 0x15e0);
	for (i = 0; (i & 0xffff) < kept; i++)
		memcpy(boundingBox + i * 0x1c, bbox + i * 0x1c, 0x1c);
	*out_count = kept;
	free_fn(heros);
	free_fn(bbox);
	return 0;
}

/*
 * Decodes the eight SSD output blobs of model 0x0a000005 (four feature maps, one
 * class blob and one box blob each) into boxes, runs NMS, and writes at most 10
 * boxes to the result. The class blobs may come before or after the box blobs;
 * the channel counts tell which.
 *
 * Layouts read from the disassembly:
 *   nna_handle    +0x00 table {log, alloc, free}, +0x08 model_id,
 *                 +0x10 u16 {score * 1000, NMS} thresholds, +0x14 result
 *   output_blobs  +0x00 not read here, then 40-byte blobs from +0x04: data
 *                 +0x00, width +0x0c, height +0x10, channels +0x14, scale +0x18
 *   boundingBox   28-byte entries: class +0x00, score * 1000 +0x02, x1 +0x04,
 *                 y1 +0x08, x2 +0x0c, y2 +0x10, area +0x14, valid +0x18
 *   result        count +0x00, then 20-byte entries from +0x04: x1, y1, x2, y2,
 *                 u16 score * 1000 at +0x10
 *
 * Tables: face_det_anchor_nums anchors per feature map, face_det_grid_w and face_det_grid_h grid
 * width and height, face_det_anchors anchor width/height pairs for a 960x540 frame,
 * g_rodata_17f0 the logistic of i / 32 in thousandths for i = 0..223.
 *
 * Suspected vendor bug, kept: boxes are scaled to 960x540 but clamped to
 * FaceDet_test_frame_w/h, which are initialised to 320x180.
 *
 * Uncertain: the struct field names, and that the u16 at boundingBox +0x00
 * (always 1 here) is a class index, as it is in the yolo functions. The second
 * formal argument is never read.
 */
int FaceDet_post_process(void *nna_handle, void *input_blobs,
			 void *output_blobs)
{
	void *const *ops;
	void (*log)(const char *fmt, ...);
	void *(*alloc)(u32 size);
	void (*free_fn)(void *ptr);
	const u16 *thresholds;
	const u16 *anchors;
	const u16 *anchor;
	u8 *boundingBox;
	u16 *bboxScore;
	u8 *blobs;
	u8 *cls_blob;
	u8 *box_blob;
	u8 *box;
	u8 *result;
	u8 *out;
	const s8 *cls_data;
	const s8 *box_data;
	const s8 *cls;
	const s8 *loc;
	u32 cls_scale;
	u32 box_scale;
	u32 score_idx;
	u32 cls_channels;
	u32 box_channels;
	u16 score_thresh;
	u16 nms_thresh;
	u16 frame_w;
	u16 frame_h;
	u16 grid_w;
	u16 grid_h;
	u16 blob_w;
	u16 blob_h;
	u16 anchor_num;
	u16 score;
	u16 box_num;
	u16 out_count;
	u16 count;
	int anchor_start;
	int cell;
	bool box_first;
	float scale;
	float anchor_w, anchor_h;
	float cx, cy;
	float half_w, half_h;
	double exp_w, exp_h;
	double left, top, right, bottom;
	int x1, y1, x2, y2;
	int layer, row, col, a, i;
	int ret = -1;

	if (!nna_handle)
		return -1;
	ops = *(void *const **)nna_handle;
	log = ops[0];
	alloc = ops[1];
	free_fn = ops[2];
	if (*(int *)((u8 *)nna_handle + 8) != 0x0a000005) {
		log("FaceDet_post_process: nna_handle->model_id error.\n");
		return -1;
	}

	boundingBox = alloc(0x15e0);
	if (!boundingBox) {
		log("FaceDet_post_process: (boundingBox_face==NULL)\n");
		return -1;
	}
	bboxScore = alloc(800);
	if (!bboxScore) {
		log("FaceDet_post_process: (bboxScore_face==NULL)\n");
		goto out_free;
	}

	blobs = (u8 *)output_blobs + 4;
	box_first = false;
	for (i = 0; i < 4; i++) {
		cls_channels = *(u32 *)(blobs + i * 40 + 0x14);
		box_channels = *(u32 *)(blobs + (i + 4) * 40 + 0x14);
		if (cls_channels != face_det_anchor_nums[i] * 2 ||
		    box_channels != face_det_anchor_nums[i] * 4) {
			box_first = true;
			break;
		}
	}
	for (i = 0; i < 4; i++) {
		cls_blob = blobs + (box_first ? i + 4 : i) * 40;
		box_blob = blobs + (box_first ? i : i + 4) * 40;
		if (*(u32 *)(cls_blob + 0x14) != face_det_anchor_nums[i] * 2 ||
		    *(u32 *)(box_blob + 0x14) != face_det_anchor_nums[i] * 4) {
			log("ssd_detect_post_process: output blob size error!\n");
			goto out_free;
		}
	}

	thresholds = *(const u16 **)((u8 *)nna_handle + 0x10);
	score_thresh = thresholds[0];
	nms_thresh = thresholds[1];
	frame_w = FaceDet_test_frame_w;
	frame_h = FaceDet_test_frame_h;

	box_num = 0;
	anchor_start = 0;
	for (layer = 0; layer < 4; layer++) {
		if (layer > 0)
			anchor_start += face_det_anchor_nums[layer - 1] * 2;
		anchors = &face_det_anchors[anchor_start];
		grid_w = face_det_grid_w[layer];
		grid_h = face_det_grid_h[layer];

		cls_blob = blobs + (box_first ? layer + 4 : layer) * 40;
		box_blob = blobs + (box_first ? layer : layer + 4) * 40;
		cls_data = *(const s8 **)cls_blob;
		blob_w = *(u32 *)(cls_blob + 0xc);
		blob_h = *(u32 *)(cls_blob + 0x10);
		anchor_num = *(u32 *)(cls_blob + 0x14) >> 1;
		cls_scale = *(u32 *)(cls_blob + 0x18);
		box_data = *(const s8 **)box_blob;
		box_scale = *(u32 *)(box_blob + 0x18);

		for (row = 0; row < blob_h; row++) {
			for (col = 0; col < blob_w; col++) {
				cell = blob_w * row * anchor_num;
				for (a = 0; a < anchor_num; a++) {
					cls = cls_data + cell * 2 + col + a * blob_w * 2;
					loc = box_data + cell * 4 + col + a * blob_w * 4;
					anchor = &anchors[a * 2];

					/* background beats the object */
					if (cls[0] > cls[blob_w])
						continue;
					if (cls_scale != 8 && cls_scale != 16 &&
					    cls_scale != 32) {
						log("FaceDet_post_process: nne_get_label_and_confidence_2class: score_scale=%d\n",
						    cls_scale);
						goto out_free;
					}
					score_idx = (cls[blob_w] - cls[0]) *
						    (32 / cls_scale);
					if (score_idx > 223)
						score_idx = 223;
					score = nne_logistic_table[score_idx];
					if (score < score_thresh)
						continue;

					scale = (float)box_scale;
					anchor_w = (float)anchor[0] / 960.0f;
					anchor_h = (float)anchor[1] / 540.0f;
					cx = (float)loc[0] / scale * 0.1f * anchor_w +
					     ((float)col + 0.5f) / (float)grid_w;
					cy = (float)loc[blob_w] / scale * 0.1f * anchor_h +
					     ((float)row + 0.5f) / (float)grid_h;
					exp_w = exp((float)loc[blob_w * 2] / scale * 0.2f);
					exp_h = exp((float)loc[blob_w * 3] / scale * 0.2f);
					half_w = (float)(anchor_w * exp_w) * 0.5f;
					half_h = (float)(anchor_h * exp_h) * 0.5f;

					left = ROUND_FLOAT((cx - half_w) * 960.0f);
					top = ROUND_FLOAT((cy - half_h) * 540.0f);
					right = ROUND_FLOAT((cx + half_w) * 960.0f);
					bottom = ROUND_FLOAT((cy + half_h) * 540.0f);

					/* clamp to the frame */
					x1 = min(max((int)left, 0), frame_w - 1);
					y1 = min(max((int)top, 0), frame_h - 1);
					x2 = min(max((int)right, 0), frame_w - 1);
					y2 = min(max((int)bottom, 0), frame_h - 1);
					if (y1 >= y2 || x1 >= x2)
						continue;

					box = boundingBox + box_num * 0x1c;
					*(u16 *)box = 1;
					*(u16 *)(box + 2) = score;
					*(int *)(box + 4) = x1;
					*(int *)(box + 8) = y1;
					*(int *)(box + 0xc) = x2;
					*(int *)(box + 0x10) = y2;
					*(int *)(box + 0x14) = (y2 - y1) * (x2 - x1);
					*(int *)(box + 0x18) = 1;
					bboxScore[box_num * 2] = score;
					bboxScore[box_num * 2 + 1] = box_num;
					box_num++;
					/* nne_my_nms_int() has room for 200 */
					if (box_num >= 200)
						goto decoded;
				}
			}
		}
	}

decoded:
	result = *(u8 **)((u8 *)nna_handle + 0x14);
	if (box_num < 2) {
		*(u16 *)result = box_num;
	} else {
		ret = nne_my_nms_int((void *)ops, boundingBox, bboxScore,
				     nms_thresh, box_num, &out_count);
		if (ret < 0) {
			log("FaceDet_post_process: nne_my_nms_int error.\n");
			goto out_free;
		}
		if (out_count > 10)
			out_count = 10;
		*(u16 *)result = out_count;
	}

	count = *(u16 *)result;
	for (i = 0; i < count; i++) {
		box = boundingBox + i * 0x1c;
		out = result + 4 + i * 20;
		*(int *)out = *(int *)(box + 4);
		*(int *)(out + 4) = *(int *)(box + 8);
		*(int *)(out + 8) = *(int *)(box + 0xc);
		*(int *)(out + 0xc) = *(int *)(box + 0x10);
		*(u16 *)(out + 0x10) = *(u16 *)(box + 2);
	}
	ret = 0;

out_free:
	free_fn(boundingBox);
	if (bboxScore)
		free_fn(bboxScore);
	return ret;
}

/*
 * Two-class score: the difference of the two signed 8-bit outputs, divided by
 * the blob's scale, goes through a logistic and is stored in thousandths.
 *
 * Uncertain: the names of the output fields. The word at output_blobs + 0x1c
 * is used as the scale here; the sibling post-process functions copy it to
 * their result unchanged. The second formal argument is never read.
 */
int FAS_post_process(void *nna_handle, void *input_blobs, void *output_blobs)
{
	const s8 *score;
	u16 *dest;
	float diff;

	if (!nna_handle)
		return -1;
	if (*(u32 *)((u8 *)nna_handle + 8) != 0x0a010000) {
		((void (*)(const char *))**(void ***)nna_handle)(
			"FAS_post_process: nna_handle->model_id error.\n");
		return -1;
	}
	if (!output_blobs || *(u32 *)output_blobs != 1) {
		((void (*)(const char *))**(void ***)nna_handle)(
			"FAS_post_process: ((output_blobs == NULL)||(output_blobs->blob_cnt != 1)||(nna_handle == NULL))\n");
		return -1;
	}

	score = *(const s8 **)((u8 *)output_blobs + 4);
	dest = *(u16 **)((u8 *)nna_handle + 0x14);
	diff = (float)(score[0] - score[1]) /
	       (float)*(u32 *)((u8 *)output_blobs + 0x1c);
	dest[0] = 1;
	dest[1] = (u32)((float)(1.0 / (exp(diff) + 1.0)) * 1000.0f);
	return 0;
}

int FaceRecognit_post_process(void *nna_handle, void *input_blobs,
			      void *output_blobs)
{
	void *dest;

	if (!nna_handle)
		return -1;
	if (*(u32 *)((u8 *)nna_handle + 8) != 0x0a020001) {
		/* vendor bug: message names FAS_post_process */
		((void (*)(const char *))**(void ***)nna_handle)(
			"FAS_post_process: nna_handle->model_id error.\n");
	}
	if (!output_blobs || *(u32 *)output_blobs != 1) {
		((void (*)(const char *))**(void ***)nna_handle)(
			"FaceRecognit_post_process: ((output_blobs == NULL)||(output_blobs->blob_cnt != 1)||(nna_handle == NULL))\n");
		return -1;
	}
	dest = *(void **)((u8 *)nna_handle + 0x14);
	*(u16 *)((u8 *)dest + 1000) = *(u32 *)((u8 *)output_blobs + 0x1c);
	memcpy(dest, *(void **)((u8 *)output_blobs + 4), 1000);
	return 0;
}

int model_0A020002_post_process(void *nna_handle, void *input_blobs,
				void *output_blobs)
{
	void *dest;

	if (!nna_handle)
		return -1;
	if (*(u32 *)((u8 *)nna_handle + 8) != 0x0a020002) {
		((void (*)(const char *))**(void ***)nna_handle)(
			"model_0A020002_post_process: nna_handle->model_id error.\n");
	}
	if (!output_blobs || *(u32 *)output_blobs != 1) {
		((void (*)(const char *))**(void ***)nna_handle)(
			"model_0A020002_post_process: ((output_blobs == NULL)||(output_blobs->blob_cnt != 1)||(nna_handle == NULL))\n");
		return -1;
	}
	dest = *(void **)((u8 *)nna_handle + 0x14);
	*(u16 *)((u8 *)dest + 1000) = *(u32 *)((u8 *)output_blobs + 0x1c);
	memcpy(dest, *(void **)((u8 *)output_blobs + 4), 1000);
	return 0;
}

/*
 * Six two-class attributes, one 40-byte output blob each: the difference of the
 * two signed 8-bit outputs, divided by the blob's scale, goes through a logistic
 * and is stored in thousandths, rounded.
 *
 * Result layout: u16 [6] at +0x00, always set to 1, then u16 [6] scores at +0x0c.
 *
 * Suspected vendor bug, kept: a wrong model_id is only logged, and the function
 * carries on (FAS_post_process returns -1 there).
 *
 * Uncertain: the names of the output fields, and what the six words set to 1
 * mean. The second formal argument is never read.
 */
int FaceAttrsCls_post_process(void *nna_handle, void *input_blobs,
			      void *output_blobs)
{
	const s8 *score;
	const u8 *blob;
	u16 *dest;
	float diff;
	double permille;
	int i;

	if (!nna_handle)
		return -1;
	if (*(u32 *)((u8 *)nna_handle + 8) != 0x0a010001) {
		((void (*)(const char *))**(void ***)nna_handle)(
			"FaceAttrsCls_post_process: nna_handle->model_id error.\n");
	}
	if (!output_blobs || *(u32 *)output_blobs != 6) {
		((void (*)(const char *, ...))**(void ***)nna_handle)(
			"FAS_post_process: ((output_blobs == NULL)||(output_blobs->blob_cnt != %d)||(nna_handle == NULL))\n",
			6);
		return -1;
	}

	dest = *(u16 **)((u8 *)nna_handle + 0x14);
	for (i = 0; i < 6; i++) {
		blob = (const u8 *)output_blobs + 4 + i * 40;
		score = *(const s8 **)blob;
		diff = (float)(score[0] - score[1]) /
		       (float)*(const u32 *)(blob + 0x18);
		permille = (float)(1.0 / (exp(diff) + 1.0)) * 1000.0f;
		/* keeps gcc from turning round() into roundf(), which the module lacks */
		OPTIMIZER_HIDE_VAR(permille);
		dest[6 + i] = (u32)round(permille);
		dest[i] = 1;
	}
	return 0;
}

/*
 * Softmax over the signed 8-bit outputs of a single-blob classifier, model ids
 * 0x0a010002..0x0a010007. Stores the index of the largest output and its
 * probability; models 0x0a010004 and 0x0a010007 also get every probability.
 *
 * Layouts read from the disassembly:
 *   nna_handle    +0x00 table {log, alloc, free}, +0x08 model_id, +0x14 result
 *   output_blobs  +0x00 blob_cnt, +0x04 data, +0x0c class count, +0x1c scale
 *   result        +0x00 u16 class index, +0x04 float probability,
 *                 +0x08 float probability of each class
 *
 * For model 0x0a010004, when class 14 wins with a probability below 0.8, the
 * runner-up is reported instead, with the sum of both probabilities.
 *
 * Uncertain: the names of the fields and the meaning of class 14. The second
 * formal argument is never read.
 */
int classify_post_process(void *nna_handle, void *input_blobs,
			  void *output_blobs)
{
	void **ops;
	const s8 *data;
	float *exps;
	float *probs;
	u8 *dest;
	float sum = 0.0f;
	float best_prob;
	float second_prob;
	float prob;
	u32 model_id;
	u32 count;
	u32 scale;
	u32 best = 0;
	u32 i;
	u16 second;
	s8 max;

	if (!nna_handle)
		return -1;
	ops = *(void ***)nna_handle;
	if (!output_blobs || *(u32 *)output_blobs != 1) {
		((void (*)(const char *))ops[0])(
			"classify_post_process: ((output_blobs == NULL)||(output_blobs->blob_cnt != 1))\n");
		return -1;
	}
	model_id = *(u32 *)((u8 *)nna_handle + 8);
	if (model_id - 0x0a010002 > 5) {
		((void (*)(const char *, ...))ops[0])(
			"classify_post_process: nna_handle->model_id[0x%08x] error!\n",
			model_id);
		return -1;
	}

	count = *(u32 *)((u8 *)output_blobs + 0xc);
	scale = *(u32 *)((u8 *)output_blobs + 0x1c);
	data = *(const s8 **)((u8 *)output_blobs + 4);
	exps = ((void *(*)(u32))ops[1])(count * sizeof(*exps));
	if (!exps) {
		((void (*)(const char *))**(void ***)nna_handle)(
			"classify_post_process: malloc error.\n");
		return -1;
	}

	max = data[0];
	for (i = 0; i != count; i++) {
		exps[i] = (float)exp((double)data[i] / (double)scale);
		sum += exps[i];
		if (max < data[i]) {
			max = data[i];
			best = i;
		}
	}

	switch (*(u32 *)((u8 *)nna_handle + 8)) {
	case 0x0a010002:
	case 0x0a010003:
	case 0x0a010005:
	case 0x0a010006:
		best_prob = exps[best] / sum;
		dest = *(u8 **)((u8 *)nna_handle + 0x14);
		*(u16 *)dest = best;
		*(float *)(dest + 4) = best_prob;
		break;
	case 0x0a010004:
		best_prob = exps[best] / sum;
		dest = *(u8 **)((u8 *)nna_handle + 0x14);
		best = (u16)best;
		*(u16 *)dest = best;
		*(float *)(dest + 4) = best_prob;
		if (best_prob < 0.8) {
			second = 0xffff;
			second_prob = 0.0f;
			for (i = 0; i != count; i++) {
				if (i == best)
					continue;
				prob = exps[i] / sum;
				if (second_prob <= prob) {
					second = i;
					second_prob = prob;
				}
			}
			if (best == 14) {
				*(u16 *)dest = second;
				*(float *)(dest + 4) = second_prob + best_prob;
			}
		}
		probs = (float *)(dest + 8);
		for (i = 0; i != count; i++)
			probs[i] = exps[i] / sum;
		break;
	case 0x0a010007:
		best_prob = exps[best] / sum;
		dest = *(u8 **)((u8 *)nna_handle + 0x14);
		*(float *)(dest + 4) = best_prob;
		*(u16 *)dest = best;
		probs = (float *)(dest + 8);
		for (i = 0; i != count; i++)
			probs[i] = exps[i] / sum;
		break;
	}

	((void (*)(void *))(*(void ***)nna_handle)[2])(exps);
	return 0;
}

/*
 * Decodes the SSD output blobs of the two-class models (four or five feature
 * maps, one class blob and one box blob each) into boxes, runs NMS per class,
 * and writes at most 10 boxes of each class to the result. The class blobs may
 * come before or after the box blobs; the channel counts tell which.
 *
 * Layouts read from the disassembly:
 *   nna_handle    +0x00 table {log, alloc, free}, +0x08 model_id, +0x10 u16
 *                 {score * 1000, NMS, class selection}, +0x14 result
 *   output_blobs  +0x00 not read here, then 40-byte blobs from +0x04: data
 *                 +0x00, width +0x0c, height +0x10, channels +0x14, scale +0x18
 *   boundingBox   28-byte entries: class +0x00, score * 1000 +0x02, x1 +0x04,
 *                 y1 +0x08, x2 +0x0c, y2 +0x10, area +0x14, valid +0x18
 *   result        u16 count of class 1 +0x00 and of class 2 +0x02, then ten
 *                 20-byte entries for class 1 from +0x04 and ten for class 2
 *                 from +0xcc: x1, y1, x2, y2, u16 score * 1000 at +0x10
 *
 * Class selection 0 keeps class 1 only, 1 keeps class 2 only, and any other
 * value keeps both.
 *
 * The four .data tables of each model hold the grid heights, the grid widths,
 * the anchor width/height pairs, and the anchor count per feature map.
 *
 * The stock code repeats the result copy once per model id. The six copies are
 * identical, so they are merged here.
 *
 * Uncertain: the struct field names, and what the two classes stand for. The
 * second formal argument is never read.
 */
int ssd_detect_post_process(void *nna_handle, void *input_blobs,
			    void *output_blobs)
{
	void *const *ops;
	void (*log)(const char *fmt, ...);
	void *(*alloc)(u32 size);
	void (*free_fn)(void *ptr);
	int model_id;
	const u16 *thresholds;
	const u16 *grid_hs;
	const u16 *grid_ws;
	const u16 *anchor_table;
	const u16 *anchor_nums;
	const u16 *anchors;
	const u16 *anchor;
	u8 *boundingBox_label_1;
	u16 *bboxScore_label_1;
	u8 *boundingBox_label_2 = NULL;
	u16 *bboxScore_label_2 = NULL;
	u8 *blobs;
	u8 *cls_blob;
	u8 *box_blob;
	u8 *box;
	u8 *result;
	u8 *out;
	const s8 *cls_data;
	const s8 *box_data;
	const s8 *cls;
	const s8 *loc;
	u32 cls_scale;
	u32 box_scale;
	u32 cls_channels;
	u32 box_channels;
	u32 net_w;
	u32 net_h;
	u16 score_thresh;
	u16 nms_thresh;
	u16 class_sel;
	u16 frame_w;
	u16 frame_h;
	u16 grid_w;
	u16 grid_h;
	u16 blob_w;
	u16 blob_h;
	u16 anchor_num;
	u16 score;
	u16 box_num_1;
	u16 box_num_2;
	u16 out_count_1;
	u16 out_count_2;
	u8 label;
	int layer_num;
	int anchor_start;
	int cell;
	int count;
	bool box_first;
	float scale;
	float anchor_w, anchor_h;
	float cx, cy;
	float half_w, half_h;
	double exp_w, exp_h;
	double left, top, right, bottom;
	int x1, y1, x2, y2;
	int layer, row, col, a, i;
	int ret = -1;

	if (!nna_handle)
		return -1;
	ops = *(void *const **)nna_handle;
	log = ops[0];
	alloc = ops[1];
	free_fn = ops[2];
	model_id = *(int *)((u8 *)nna_handle + 8);

	boundingBox_label_1 = alloc(0x15e0);
	if (!boundingBox_label_1) {
		log("ssd_detect_post_process: (boundingBox_label_1==NULL)\n");
		return -1;
	}
	bboxScore_label_1 = alloc(800);
	if (!bboxScore_label_1) {
		log("ssd_detect_post_process: (bboxScore_label_1==NULL)\n");
		goto out_free;
	}
	boundingBox_label_2 = alloc(0x15e0);
	if (!boundingBox_label_2) {
		log("ssd_detect_post_process: (boundingBox_label_2==NULL)\n");
		goto out_free;
	}
	bboxScore_label_2 = alloc(800);
	if (!bboxScore_label_2) {
		log("ssd_detect_post_process: (bboxScore_label_2==NULL)\n");
		goto out_free;
	}

	switch (model_id) {
	case 0x0a000000:
		frame_w = PersonFaceDet320_test_frame_w;
		frame_h = PersonFaceDet320_test_frame_h;
		grid_hs = person_face_320_grid_h;
		grid_ws = person_face_320_grid_w;
		anchor_table = person_face_320_anchors;
		anchor_nums = person_face_320_anchor_nums;
		layer_num = 4;
		net_w = 960;
		net_h = 540;
		break;
	case 0x0a000001:
		frame_w = PersonFaceDet480_test_frame_w;
		frame_h = PersonFaceDet480_test_frame_h;
		grid_hs = person_face_480_grid_h;
		grid_ws = person_face_480_grid_w;
		anchor_table = person_face_480_anchors;
		anchor_nums = person_face_480_anchor_nums;
		layer_num = 4;
		net_w = 480;
		net_h = 270;
		break;
	case 0x0a000002:
		frame_w = PersonFaceDet640_test_frame_w;
		frame_h = PersonFaceDet640_test_frame_h;
		grid_hs = person_face_640_grid_h;
		grid_ws = person_face_640_grid_w;
		anchor_table = person_face_640_anchors;
		anchor_nums = person_face_640_anchor_nums;
		layer_num = 5;
		net_w = 1920;
		net_h = 1080;
		break;
	case 0x0a000006:
		frame_w = PetPersonDet320_test_frame_w;
		frame_h = PetPersonDet320_test_frame_h;
		grid_hs = pet_person_320_grid_h;
		grid_ws = pet_person_320_grid_w;
		anchor_table = pet_person_320_anchors;
		anchor_nums = pet_person_320_anchor_nums;
		layer_num = 4;
		net_w = 320;
		net_h = 180;
		break;
	case 0x0a000010:
		frame_w = model_0A000010_test_frame_w;
		frame_h = model_0A000010_test_frame_h;
		grid_hs = model_0a000010_grid_h;
		grid_ws = model_0a000010_grid_w;
		anchor_table = model_0a000010_anchors;
		anchor_nums = model_0a000010_anchor_nums;
		layer_num = 4;
		net_w = 960;
		net_h = 540;
		break;
	case 0x0a000015:
		frame_w = model_0A000015_test_frame_w;
		frame_h = model_0A000015_test_frame_h;
		grid_hs = model_0a000015_grid_h;
		grid_ws = model_0a000015_grid_w;
		anchor_table = model_0a000015_anchors;
		anchor_nums = model_0a000015_anchor_nums;
		layer_num = 4;
		net_w = 960;
		net_h = 540;
		break;
	default:
		log("ssd_detect_post_process: model_id error.\n");
		goto out_free;
	}
	thresholds = *(const u16 **)((u8 *)nna_handle + 0x10);
	score_thresh = thresholds[0];
	nms_thresh = thresholds[1];
	class_sel = thresholds[2];

	blobs = (u8 *)output_blobs + 4;
	box_first = false;
	for (i = 0; i < layer_num; i++) {
		cls_channels = *(u32 *)(blobs + i * 40 + 0x14);
		box_channels = *(u32 *)(blobs + (i + layer_num) * 40 + 0x14);
		if (cls_channels != anchor_nums[i] * 3 ||
		    box_channels != anchor_nums[i] * 4) {
			box_first = true;
			break;
		}
	}
	for (i = 0; i < layer_num; i++) {
		cls_blob = blobs + (box_first ? i + layer_num : i) * 40;
		box_blob = blobs + (box_first ? i : i + layer_num) * 40;
		if (*(u32 *)(cls_blob + 0x14) != anchor_nums[i] * 3 ||
		    *(u32 *)(box_blob + 0x14) != anchor_nums[i] * 4) {
			log("ssd_detect_post_process: output blob size error!\n");
			goto out_free;
		}
	}

	box_num_1 = 0;
	box_num_2 = 0;
	anchor_start = 0;
	for (layer = 0; layer < layer_num; layer++) {
		if (layer > 0)
			anchor_start += anchor_nums[layer - 1] * 2;
		anchors = &anchor_table[anchor_start];
		grid_w = grid_ws[layer];
		grid_h = grid_hs[layer];

		cls_blob = blobs + (box_first ? layer + layer_num : layer) * 40;
		box_blob = blobs + (box_first ? layer : layer + layer_num) * 40;
		cls_data = *(const s8 **)cls_blob;
		blob_w = *(u32 *)(cls_blob + 0xc);
		blob_h = *(u32 *)(cls_blob + 0x10);
		anchor_num = *(u32 *)(cls_blob + 0x14) / 3;
		cls_scale = *(u32 *)(cls_blob + 0x18);
		box_data = *(const s8 **)box_blob;
		box_scale = *(u32 *)(box_blob + 0x18);

		for (row = 0; row < blob_h; row++) {
			for (col = 0; col < blob_w; col++) {
				cell = blob_w * row * anchor_num;
				for (a = 0; a < anchor_num; a++) {
					cls = cls_data + cell * 3 + col + a * blob_w * 3;
					loc = box_data + cell * 4 + col + a * blob_w * 4;
					anchor = &anchors[a * 2];

					if (cls[0] > cls[blob_w] &&
					    cls[0] > cls[blob_w * 2]) {
						/* background */
						label = 0;
						score = 0;
					} else {
						ret = nne_get_label_and_confidence(cls[0], cls[blob_w],
									cls[blob_w * 2],
									cls_scale,
									&label, &score);
						if (ret != 0) {
							log("ssd_detect_post_process: nne_get_label_and_confidence: score_scale=%d\n",
							    cls_scale);
							goto out_free;
						}
					}
					if (label == 0 || score < score_thresh)
						continue;
					if (class_sel == 0 && label == 2)
						continue;
					/* nne_my_nms_int() has room for 200 */
					if (label == 1 &&
					    (class_sel == 1 || box_num_1 >= 200))
						continue;
					if (label == 2 && box_num_2 >= 200)
						continue;

					scale = (float)box_scale;
					anchor_w = (float)anchor[0] / (float)net_w;
					anchor_h = (float)anchor[1] / (float)net_h;
					cx = (float)loc[0] / scale * 0.1f * anchor_w +
					     ((float)col + 0.5f) / (float)grid_w;
					cy = (float)loc[blob_w] / scale * 0.1f * anchor_h +
					     ((float)row + 0.5f) / (float)grid_h;
					exp_w = exp((float)loc[blob_w * 2] / scale * 0.2f);
					exp_h = exp((float)loc[blob_w * 3] / scale * 0.2f);
					half_w = (float)(anchor_w * exp_w) * 0.5f;
					half_h = (float)(anchor_h * exp_h) * 0.5f;

					left = ROUND_FLOAT((cx - half_w) * (float)net_w);
					top = ROUND_FLOAT((cy - half_h) * (float)net_h);
					right = ROUND_FLOAT((cx + half_w) * (float)net_w);
					bottom = ROUND_FLOAT((cy + half_h) * (float)net_h);

					/* clamp to the frame */
					x1 = min(max((int)left, 0), frame_w - 1);
					y1 = min(max((int)top, 0), frame_h - 1);
					x2 = min(max((int)right, 0), frame_w - 1);
					y2 = min(max((int)bottom, 0), frame_h - 1);
					if (x1 >= x2 || y1 >= y2)
						continue;

					if (label == 1) {
						box = boundingBox_label_1 + box_num_1 * 0x1c;
						bboxScore_label_1[box_num_1 * 2] = score;
						bboxScore_label_1[box_num_1 * 2 + 1] = box_num_1;
						box_num_1++;
					} else {
						box = boundingBox_label_2 + box_num_2 * 0x1c;
						bboxScore_label_2[box_num_2 * 2] = score;
						bboxScore_label_2[box_num_2 * 2 + 1] = box_num_2;
						box_num_2++;
					}
					*(u16 *)box = label;
					*(u16 *)(box + 2) = score;
					*(int *)(box + 4) = x1;
					*(int *)(box + 8) = y1;
					*(int *)(box + 0xc) = x2;
					*(int *)(box + 0x10) = y2;
					*(int *)(box + 0x14) = (y2 - y1) * (x2 - x1);
					*(int *)(box + 0x18) = 1;
				}
			}
		}
	}

	if (box_num_1 < 2) {
		out_count_1 = box_num_1;
	} else {
		ret = nne_my_nms_int((void *)ops, boundingBox_label_1,
				     bboxScore_label_1, nms_thresh, box_num_1,
				     &out_count_1);
		if (ret < 0) {
			log("ssd_detect_post_process: nne_my_nms_int error.\n");
			goto out_free;
		}
	}
	if (box_num_2 < 2) {
		out_count_2 = box_num_2;
	} else {
		ret = nne_my_nms_int((void *)ops, boundingBox_label_2,
				     bboxScore_label_2, nms_thresh, box_num_2,
				     &out_count_2);
		if (ret < 0) {
			log("ssd_detect_post_process: nne_my_nms_int error.\n");
			goto out_free;
		}
	}

	result = *(u8 **)((u8 *)nna_handle + 0x14);
	memset(result, 0, 0x194);
	count = min_t(int, out_count_1, 10);
	*(u16 *)result = count;
	for (i = 0; i < count; i++) {
		box = boundingBox_label_1 + i * 0x1c;
		out = result + 4 + i * 20;
		*(int *)out = *(int *)(box + 4);
		*(int *)(out + 4) = *(int *)(box + 8);
		*(int *)(out + 8) = *(int *)(box + 0xc);
		*(int *)(out + 0xc) = *(int *)(box + 0x10);
		*(u16 *)(out + 0x10) = *(u16 *)(box + 2);
	}
	count = min_t(int, out_count_2, 10);
	*(u16 *)(result + 2) = count;
	for (i = 0; i < count; i++) {
		box = boundingBox_label_2 + i * 0x1c;
		out = result + 0xcc + i * 20;
		*(int *)out = *(int *)(box + 4);
		*(int *)(out + 4) = *(int *)(box + 8);
		*(int *)(out + 8) = *(int *)(box + 0xc);
		*(int *)(out + 0xc) = *(int *)(box + 0x10);
		*(u16 *)(out + 0x10) = *(u16 *)(box + 2);
	}
	ret = 0;

out_free:
	free_fn(boundingBox_label_1);
	if (bboxScore_label_1)
		free_fn(bboxScore_label_1);
	if (boundingBox_label_2)
		free_fn(boundingBox_label_2);
	if (bboxScore_label_2)
		free_fn(bboxScore_label_2);
	return ret;
}

/*
 * Decodes the SSD output blobs of the two-label models 0x0a000011 (four feature
 * maps), 0x0a000013 and 0x0a000017 (five each) into boxes, runs NMS on each
 * label by itself, and writes both lists to the result. Each feature map has
 * one class blob and one box blob; the class blobs may come before or after the
 * box blobs, and the channel counts tell which.
 *
 * Layouts read from the disassembly:
 *   nna_handle    +0x00 table {log, alloc, free}, +0x08 model_id,
 *                 +0x10 u16 {score, NMS, label choice}, +0x14 result
 *   label choice  0 keeps label 1 only, 1 keeps label 2 only, else both
 *   output_blobs  +0x00 not read here, then 40-byte blobs from +0x04: data
 *                 +0x00, width +0x0c, height +0x10, channels +0x14, scale +0x18
 *   boundingBox   28-byte entries: label +0x00, score +0x02, x1 +0x04, y1 +0x08,
 *                 x2 +0x0c, y2 +0x10, area +0x14, valid +0x18
 *   result        u16 count of label 1 +0x00, of label 2 +0x02, then 20-byte
 *                 entries from +0x04 (x1, y1, x2, y2, u16 score at +0x10): 50
 *                 for each label for 0x0a000011, 100 for the others
 *
 * Tables, one set per model: grid height, grid width, anchor width/height
 * pairs, anchors per feature map.
 *
 * Suspected vendor bugs, kept:
 * - up to 500 boxes per label go to nne_my_nms_int(), whose work buffers hold
 *   200, so more than 200 surviving boxes overflow them
 * - boxes are scaled to 960x540 or 1920x360 but clamped to the test_frame
 *   sizes, which are initialised to 320x180, 640x360 and 320x180
 *
 * Uncertain: the struct field names, and what labels 1 and 2 stand for. The
 * second formal argument is never read.
 */
int ssd_detect_post_process_case2(void *nna_handle, void *input_blobs,
				  void *output_blobs)
{
	void *const *ops;
	void (*log)(const char *fmt, ...);
	void *(*alloc)(u32 size);
	void (*free_fn)(void *ptr);
	int model_id;
	const u16 *thresholds;
	const u16 *anchor_nums;
	const u16 *grid_ws;
	const u16 *grid_hs;
	const u16 *anchors;
	const u16 *anchor;
	u8 *boundingBox_label_1;
	u16 *bboxScore_label_1;
	u8 *boundingBox_label_2 = NULL;
	u16 *bboxScore_label_2 = NULL;
	u8 *blobs;
	u8 *cls_blob;
	u8 *box_blob;
	u8 *box;
	u8 *result;
	u8 *out;
	const s8 *cls_data;
	const s8 *box_data;
	const s8 *cls;
	const s8 *loc;
	u32 cls_scale;
	u32 box_scale;
	u16 score_thresh;
	u16 nms_thresh;
	u16 label_choice;
	u16 frame_w;
	u16 frame_h;
	u16 blob_w;
	u16 blob_h;
	u16 anchor_num;
	u16 score;
	u16 box_num_1;
	u16 box_num_2;
	u16 out_count_1;
	u16 out_count_2;
	u8 label;
	int layer_num;
	int ref_w;
	int ref_h;
	int max_out;
	int cell;
	bool box_first;
	float scale;
	float anchor_w, anchor_h;
	float cx, cy;
	float half_w, half_h;
	double exp_w, exp_h;
	double left, top, right, bottom;
	int x1, y1, x2, y2;
	int layer, row, col, a, i;
	int ret = -1;

	if (!nna_handle)
		return -1;
	ops = *(void *const **)nna_handle;
	log = ops[0];
	alloc = ops[1];
	free_fn = ops[2];
	model_id = *(int *)((u8 *)nna_handle + 8);

	boundingBox_label_1 = alloc(0x36b0);
	if (!boundingBox_label_1) {
		log("model_0A000011_post_process: (boundingBox_label_1==NULL)\n");
		return -1;
	}
	bboxScore_label_1 = alloc(2000);
	if (!bboxScore_label_1) {
		log("model_0A000011_post_process: (bboxScore_label_1==NULL)\n");
		goto out_free;
	}
	boundingBox_label_2 = alloc(0x36b0);
	if (!boundingBox_label_2) {
		log("model_0A000011_post_process: (boundingBox_label_2==NULL)\n");
		goto out_free;
	}
	bboxScore_label_2 = alloc(2000);
	if (!bboxScore_label_2) {
		log("model_0A000011_post_process: (bboxScore_label_2==NULL)\n");
		goto out_free;
	}

	switch (model_id) {
	case 0x0a000011:
		grid_hs = model_0a000011_grid_h;
		grid_ws = model_0a000011_grid_w;
		anchors = model_0a000011_anchors;
		anchor_nums = model_0a000011_anchor_nums;
		frame_w = model_0A000011_test_frame_w;
		frame_h = model_0A000011_test_frame_h;
		layer_num = 4;
		ref_w = 960;
		ref_h = 540;
		max_out = 50;
		break;
	case 0x0a000013:
		grid_hs = model_0a000013_grid_h;
		grid_ws = model_0a000013_grid_w;
		anchors = model_0a000013_anchors;
		anchor_nums = model_0a000013_anchor_nums;
		frame_w = model_0A000013_test_frame_w;
		frame_h = model_0A000013_test_frame_h;
		layer_num = 5;
		ref_w = 1920;
		ref_h = 360;
		max_out = 100;
		break;
	case 0x0a000017:
		grid_hs = model_0a000017_grid_h;
		grid_ws = model_0a000017_grid_w;
		anchors = model_0a000017_anchors;
		anchor_nums = model_0a000017_anchor_nums;
		frame_w = model_0A000017_test_frame_w;
		frame_h = model_0A000017_test_frame_h;
		layer_num = 5;
		ref_w = 1920;
		ref_h = 360;
		max_out = 100;
		break;
	default:
		log("ssd_detect_post_process_case2: model_id error.\n");
		goto out_free;
	}
	thresholds = *(const u16 **)((u8 *)nna_handle + 0x10);
	score_thresh = thresholds[0];
	nms_thresh = thresholds[1];
	label_choice = thresholds[2];

	blobs = (u8 *)output_blobs + 4;
	box_first = false;
	for (i = 0; i < layer_num; i++) {
		if (*(u32 *)(blobs + i * 40 + 0x14) != anchor_nums[i] * 3 ||
		    *(u32 *)(blobs + (i + layer_num) * 40 + 0x14) != anchor_nums[i] * 4) {
			box_first = true;
			break;
		}
	}
	for (i = 0; i < layer_num; i++) {
		cls_blob = blobs + (box_first ? i + layer_num : i) * 40;
		box_blob = blobs + (box_first ? i : i + layer_num) * 40;
		if (*(u32 *)(cls_blob + 0x14) != anchor_nums[i] * 3 ||
		    *(u32 *)(box_blob + 0x14) != anchor_nums[i] * 4) {
			log("ssd_detect_post_process: output blob size error!\n");
			goto out_free;
		}
	}

	box_num_1 = 0;
	box_num_2 = 0;
	for (layer = 0; layer < layer_num; layer++) {
		if (layer > 0)
			anchors += anchor_nums[layer - 1] * 2;

		cls_blob = blobs + (box_first ? layer + layer_num : layer) * 40;
		box_blob = blobs + (box_first ? layer : layer + layer_num) * 40;
		cls_data = *(const s8 **)cls_blob;
		blob_w = *(u32 *)(cls_blob + 0xc);
		blob_h = *(u32 *)(cls_blob + 0x10);
		anchor_num = *(u32 *)(cls_blob + 0x14) / 3;
		cls_scale = *(u32 *)(cls_blob + 0x18);
		box_data = *(const s8 **)box_blob;
		box_scale = *(u32 *)(box_blob + 0x18);

		for (row = 0; row < blob_h; row++) {
			for (col = 0; col < blob_w; col++) {
				cell = blob_w * row * anchor_num;
				for (a = 0; a < anchor_num; a++) {
					cls = cls_data + cell * 3 + col + a * blob_w * 3;
					loc = box_data + cell * 4 + col + a * blob_w * 4;
					anchor = &anchors[a * 2];

					/* background beats both labels */
					if (cls[0] > cls[blob_w] &&
					    cls[0] > cls[blob_w * 2])
						continue;
					ret = nne_get_label_and_confidence(cls[0], cls[blob_w],
								cls[blob_w * 2],
								cls_scale, &label, &score);
					if (ret) {
						log("ssd_detect_post_process_case2: nne_get_label_and_confidence: score_scale=%d\n",
						    cls_scale);
						goto out_free;
					}
					/* label is 1 or 2 from here on */
					if (score < score_thresh)
						continue;
					if (label_choice == 0 && label == 2)
						continue;
					if (label_choice == 1 && label == 1)
						continue;
					if (label == 1 && box_num_1 >= 500)
						continue;
					if (label == 2 && box_num_2 >= 500)
						continue;

					scale = (float)box_scale;
					anchor_w = (float)anchor[0] / (float)ref_w;
					anchor_h = (float)anchor[1] / (float)ref_h;
					cx = (float)loc[0] / scale * 0.1f * anchor_w +
					     ((float)col + 0.5f) / (float)grid_ws[layer];
					cy = (float)loc[blob_w] / scale * 0.1f * anchor_h +
					     ((float)row + 0.5f) / (float)grid_hs[layer];
					exp_w = exp((float)loc[blob_w * 2] / scale * 0.2f);
					exp_h = exp((float)loc[blob_w * 3] / scale * 0.2f);
					half_w = (float)(anchor_w * exp_w) * 0.5f;
					half_h = (float)(anchor_h * exp_h) * 0.5f;

					left = ROUND_FLOAT((cx - half_w) * (float)ref_w);
					top = ROUND_FLOAT((cy - half_h) * (float)ref_h);
					right = ROUND_FLOAT((cx + half_w) * (float)ref_w);
					bottom = ROUND_FLOAT((cy + half_h) * (float)ref_h);

					/* clamp to the frame */
					x1 = min(max((int)left, 0), frame_w - 1);
					y1 = min(max((int)top, 0), frame_h - 1);
					x2 = min(max((int)right, 0), frame_w - 1);
					y2 = min(max((int)bottom, 0), frame_h - 1);
					if (y1 >= y2 || x1 >= x2)
						continue;

					if (label == 1) {
						box = boundingBox_label_1 + box_num_1 * 0x1c;
						bboxScore_label_1[box_num_1 * 2] = score;
						bboxScore_label_1[box_num_1 * 2 + 1] = box_num_1;
						box_num_1++;
					} else {
						box = boundingBox_label_2 + box_num_2 * 0x1c;
						bboxScore_label_2[box_num_2 * 2] = score;
						bboxScore_label_2[box_num_2 * 2 + 1] = box_num_2;
						box_num_2++;
					}
					*(u16 *)box = label;
					*(u16 *)(box + 2) = score;
					*(int *)(box + 4) = x1;
					*(int *)(box + 8) = y1;
					*(int *)(box + 0xc) = x2;
					*(int *)(box + 0x10) = y2;
					*(int *)(box + 0x14) = (y2 - y1) * (x2 - x1);
					*(int *)(box + 0x18) = 1;
				}
			}
		}
	}

	if (box_num_1 < 2) {
		out_count_1 = box_num_1;
	} else {
		ret = nne_my_nms_int((void *)ops, boundingBox_label_1,
				     bboxScore_label_1, nms_thresh, box_num_1,
				     &out_count_1);
		if (ret < 0)
			goto nms_error;
	}
	if (box_num_2 < 2) {
		out_count_2 = box_num_2;
	} else {
		ret = nne_my_nms_int((void *)ops, boundingBox_label_2,
				     bboxScore_label_2, nms_thresh, box_num_2,
				     &out_count_2);
		if (ret < 0)
			goto nms_error;
	}

	/* stock has one copy of this per model */
	result = *(u8 **)((u8 *)nna_handle + 0x14);
	memset(result, 0, 4 + max_out * 2 * 20);
	if (out_count_1 > max_out)
		out_count_1 = max_out;
	*(u16 *)result = out_count_1;
	if (out_count_2 > max_out)
		out_count_2 = max_out;
	*(u16 *)(result + 2) = out_count_2;
	for (i = 0; i < out_count_1; i++) {
		box = boundingBox_label_1 + i * 0x1c;
		out = result + 4 + i * 20;
		*(int *)out = *(int *)(box + 4);
		*(int *)(out + 4) = *(int *)(box + 8);
		*(int *)(out + 8) = *(int *)(box + 0xc);
		*(int *)(out + 0xc) = *(int *)(box + 0x10);
		*(u16 *)(out + 0x10) = *(u16 *)(box + 2);
	}
	for (i = 0; i < out_count_2; i++) {
		box = boundingBox_label_2 + i * 0x1c;
		out = result + 4 + (max_out + i) * 20;
		*(int *)out = *(int *)(box + 4);
		*(int *)(out + 4) = *(int *)(box + 8);
		*(int *)(out + 8) = *(int *)(box + 0xc);
		*(int *)(out + 0xc) = *(int *)(box + 0x10);
		*(u16 *)(out + 0x10) = *(u16 *)(box + 2);
	}
	ret = 0;
	goto out_free;

nms_error:
	log("ssd_detect_post_process_case2: nne_my_nms_int error.\n");
out_free:
	free_fn(boundingBox_label_1);
	if (bboxScore_label_1)
		free_fn(bboxScore_label_1);
	if (boundingBox_label_2)
		free_fn(boundingBox_label_2);
	if (bboxScore_label_2)
		free_fn(bboxScore_label_2);
	return ret;
}

/*
 * Decodes the ten SSD output blobs of model 0x0a00001a (five feature maps, one
 * class blob and one box blob each) into boxes, runs NMS, and writes at most 50
 * boxes to the result. The class blobs may come before or after the box blobs;
 * the channel counts tell which.
 *
 * Layouts read from the disassembly:
 *   nna_handle    +0x00 table {log, alloc, free}, +0x08 model_id,
 *                 +0x10 u16 {score * 1000, NMS} thresholds, +0x14 result
 *   output_blobs  +0x00 not read here, then 40-byte blobs from +0x04: data
 *                 +0x00, width +0x0c, height +0x10, channels +0x14, scale +0x18
 *   boundingBox   28-byte entries: class +0x00, score * 1000 +0x02, x1 +0x04,
 *                 y1 +0x08, x2 +0x0c, y2 +0x10, area +0x14, valid +0x18
 *   result        count +0x00, then 20-byte entries from +0x04: x1, y1, x2, y2,
 *                 u16 score * 1000 at +0x10
 *
 * Tables: two_class_det_anchor_nums anchors per feature map, two_class_det_grid_w and two_class_det_grid_h grid
 * width and height, two_class_det_anchors anchor width/height pairs for a 640x360 frame,
 * g_rodata_17f0 the logistic of i / 32 in thousandths for i = 0..223.
 *
 * Uncertain: the struct field names, and that the u16 at boundingBox +0x00
 * (always 1 here) is a class index, as it is in the yolo functions. The second
 * formal argument is never read.
 */
int ssd_detect_post_process_2class(void *nna_handle, void *input_blobs,
				   void *output_blobs)
{
	void *const *ops;
	void (*log)(const char *fmt, ...);
	void *(*alloc)(u32 size);
	void (*free_fn)(void *ptr);
	int model_id;
	const u16 *thresholds;
	const u16 *anchors;
	const u16 *anchor;
	u8 *boundingBox;
	u16 *bboxScore;
	u8 *blobs;
	u8 *cls_blob;
	u8 *box_blob;
	u8 *box;
	u8 *result;
	u8 *out;
	const s8 *cls_data;
	const s8 *box_data;
	const s8 *cls;
	const s8 *loc;
	u32 cls_scale;
	u32 box_scale;
	u32 score_idx;
	u32 cls_channels;
	u32 box_channels;
	u16 score_thresh;
	u16 nms_thresh;
	u16 frame_w;
	u16 frame_h;
	u16 grid_w;
	u16 grid_h;
	u16 blob_w;
	u16 blob_h;
	u16 anchor_num;
	u16 score;
	u16 box_num;
	u16 out_count;
	int anchor_start;
	int cell;
	bool box_first;
	float scale;
	float anchor_w, anchor_h;
	float cx, cy;
	float half_w, half_h;
	double exp_w, exp_h;
	double left, top, right, bottom;
	int x1, y1, x2, y2;
	int layer, row, col, a, i;
	int ret = -1;

	if (!nna_handle)
		return -1;
	ops = *(void *const **)nna_handle;
	log = ops[0];
	alloc = ops[1];
	free_fn = ops[2];
	model_id = *(int *)((u8 *)nna_handle + 8);

	boundingBox = alloc(0x36b0);
	if (!boundingBox) {
		log("post_process: (boundingBox_label==NULL)\n");
		return -1;
	}
	bboxScore = alloc(2000);
	if (!bboxScore) {
		log("post_process: (bboxScore_label==NULL)\n");
		goto out_free;
	}
	if (model_id != 0x0a00001a) {
		log("ssd_detect_post_process_2class: model_id error.\n");
		goto out_free;
	}

	blobs = (u8 *)output_blobs + 4;
	box_first = false;
	for (i = 0; i < 5; i++) {
		cls_channels = *(u32 *)(blobs + i * 40 + 0x14);
		box_channels = *(u32 *)(blobs + (i + 5) * 40 + 0x14);
		if (cls_channels != two_class_det_anchor_nums[i] * 2 ||
		    box_channels != two_class_det_anchor_nums[i] * 4) {
			box_first = true;
			break;
		}
	}
	for (i = 0; i < 5; i++) {
		cls_blob = blobs + (box_first ? i + 5 : i) * 40;
		box_blob = blobs + (box_first ? i : i + 5) * 40;
		if (*(u32 *)(cls_blob + 0x14) != two_class_det_anchor_nums[i] * 2 ||
		    *(u32 *)(box_blob + 0x14) != two_class_det_anchor_nums[i] * 4) {
			log("ssd_detect_post_process: output blob size error!\n");
			goto out_free;
		}
	}

	thresholds = *(const u16 **)((u8 *)nna_handle + 0x10);
	score_thresh = thresholds[0];
	nms_thresh = thresholds[1];
	frame_w = model_0A00001A_test_frame_w;
	frame_h = model_0A00001A_test_frame_h;

	box_num = 0;
	anchor_start = 0;
	for (layer = 0; layer < 5; layer++) {
		if (layer > 0)
			anchor_start += two_class_det_anchor_nums[layer - 1] * 2;
		anchors = &two_class_det_anchors[anchor_start];
		grid_w = two_class_det_grid_w[layer];
		grid_h = two_class_det_grid_h[layer];

		cls_blob = blobs + (box_first ? layer + 5 : layer) * 40;
		box_blob = blobs + (box_first ? layer : layer + 5) * 40;
		cls_data = *(const s8 **)cls_blob;
		blob_w = *(u32 *)(cls_blob + 0xc);
		blob_h = *(u32 *)(cls_blob + 0x10);
		anchor_num = *(u32 *)(cls_blob + 0x14) >> 1;
		cls_scale = *(u32 *)(cls_blob + 0x18);
		box_data = *(const s8 **)box_blob;
		box_scale = *(u32 *)(box_blob + 0x18);

		for (row = 0; row < blob_h; row++) {
			for (col = 0; col < blob_w; col++) {
				cell = blob_w * row * anchor_num;
				for (a = 0; a < anchor_num; a++) {
					cls = cls_data + cell * 2 + col + a * blob_w * 2;
					loc = box_data + cell * 4 + col + a * blob_w * 4;
					anchor = &anchors[a * 2];

					/* background beats the object */
					if (cls[0] > cls[blob_w])
						continue;
					if (cls_scale != 8 && cls_scale != 16 &&
					    cls_scale != 32) {
						log("ssd_detect_post_process_2class: nne_get_label_and_confidence: score_scale=%d\n",
						    cls_scale);
						goto out_free;
					}
					score_idx = (cls[blob_w] - cls[0]) *
						    (32 / cls_scale);
					if (score_idx > 223)
						score_idx = 223;
					score = nne_logistic_table[score_idx];
					if (score < score_thresh)
						continue;

					scale = (float)box_scale;
					anchor_w = (float)anchor[0] / 640.0f;
					anchor_h = (float)anchor[1] / 360.0f;
					cx = (float)loc[0] / scale * 0.1f * anchor_w +
					     ((float)col + 0.5f) / (float)grid_w;
					cy = (float)loc[blob_w] / scale * 0.1f * anchor_h +
					     ((float)row + 0.5f) / (float)grid_h;
					exp_w = exp((float)loc[blob_w * 2] / scale * 0.2f);
					exp_h = exp((float)loc[blob_w * 3] / scale * 0.2f);
					half_w = (float)(anchor_w * exp_w) * 0.5f;
					half_h = (float)(anchor_h * exp_h) * 0.5f;

					left = ROUND_FLOAT((cx - half_w) * 640.0f);
					top = ROUND_FLOAT((cy - half_h) * 360.0f);
					right = ROUND_FLOAT((cx + half_w) * 640.0f);
					bottom = ROUND_FLOAT((cy + half_h) * 360.0f);

					/* clamp to the frame */
					x1 = min(max((int)left, 0), frame_w - 1);
					y1 = min(max((int)top, 0), frame_h - 1);
					x2 = min(max((int)right, 0), frame_w - 1);
					y2 = min(max((int)bottom, 0), frame_h - 1);
					if (y1 >= y2 || x1 >= x2)
						continue;

					box = boundingBox + box_num * 0x1c;
					*(u16 *)box = 1;
					*(u16 *)(box + 2) = score;
					*(int *)(box + 4) = x1;
					*(int *)(box + 8) = y1;
					*(int *)(box + 0xc) = x2;
					*(int *)(box + 0x10) = y2;
					*(int *)(box + 0x14) = (y2 - y1) * (x2 - x1);
					*(int *)(box + 0x18) = 1;
					bboxScore[box_num * 2] = score;
					bboxScore[box_num * 2 + 1] = box_num;
					box_num++;
					/* nne_my_nms_int() has room for 200 */
					if (box_num >= 200)
						goto decoded;
				}
			}
		}
	}

decoded:
	if (box_num < 2) {
		out_count = box_num;
	} else {
		ret = nne_my_nms_int((void *)ops, boundingBox, bboxScore,
				     nms_thresh, box_num, &out_count);
		if (ret < 0) {
			log("ssd_detect_post_process_case2: nne_my_nms_int error.\n");
			goto out_free;
		}
	}

	result = *(u8 **)((u8 *)nna_handle + 0x14);
	if (out_count > 50)
		out_count = 50;
	*(u16 *)result = out_count;
	for (i = 0; i < out_count; i++) {
		box = boundingBox + i * 0x1c;
		out = result + 4 + i * 20;
		*(int *)out = *(int *)(box + 4);
		*(int *)(out + 4) = *(int *)(box + 8);
		*(int *)(out + 8) = *(int *)(box + 0xc);
		*(int *)(out + 0xc) = *(int *)(box + 0x10);
		*(u16 *)(out + 0x10) = *(u16 *)(box + 2);
	}
	ret = 0;

out_free:
	free_fn(boundingBox);
	if (bboxScore)
		free_fn(bboxScore);
	return ret;
}

/*
 * Decodes the three anchor-based output blobs of the yolo detection models into
 * boxes, runs NMS, and writes the boxes to the result. Each anchor has
 * class_num + 5 rows of channels: x, y, w, h, objectness, then the classes.
 *
 * Layouts read from the disassembly:
 *   nna_handle    +0x00 table {log, alloc, free}, +0x08 model_id,
 *                 +0x10 float {confidence, nms} thresholds, +0x14 result
 *   output_blobs  +0x00 blob_cnt, then 40-byte blobs from +0x04: data +0x00,
 *                 width +0x0c, height +0x10, channels +0x14, scale +0x18
 *   boundingBox   28-byte entries: class +0x00, score * 1000 +0x02, x1 +0x04,
 *                 y1 +0x08, x2 +0x0c, y2 +0x10, area +0x14, valid +0x18
 *   result        count +0x00, then 24-byte entries from +0x04: class +0x00,
 *                 float score +0x04, x1 +0x08, y1 +0x0c, x2 +0x10, y2 +0x14
 *
 * g_rodata_1a88 is logit(i / 100) for i = 0..99, so the raw outputs can be
 * compared before the sigmoid. A confidence threshold that rounds to 100 reads
 * one entry past the table; the stock code does not check for it.
 *
 * The stock code repeats the result copy once per model id, probably because
 * each model has its own result type. Only the size and the limit differ, so
 * the copies are merged here: 20 boxes (0x1e4 bytes), or 50 (0x4b4) for
 * 0x0a00001c and 0x0a000021.
 *
 * Uncertain: the struct field names.
 */
int yolo_detect_post_process(void *nna_handle, void *input_blobs,
			     void *output_blobs)
{
	/* .rodata+0x1cb4 and .rodata+0x19b0: blob widths descend */
	static const int strides_desc[3] = { 8, 16, 32 };
	static const int anchors_desc[3][3][2] = {
		{ { 10, 13 }, { 16, 30 }, { 33, 23 } },
		{ { 30, 61 }, { 62, 45 }, { 59, 119 } },
		{ { 116, 90 }, { 156, 198 }, { 373, 326 } },
	};
	/* .rodata+0x1c60, with .rodata+0x19f8 or .rodata+0x1a40: they ascend */
	static const int strides_asc[3] = { 32, 16, 8 };
	static const int anchors_asc_21[3][3][2] = {
		{ { 32, 53 }, { 46, 64 }, { 72, 106 } },
		{ { 22, 25 }, { 20, 36 }, { 30, 40 } },
		{ { 9, 14 }, { 13, 20 }, { 15, 27 } },
	};
	static const int anchors_asc[3][3][2] = {
		{ { 116, 90 }, { 156, 198 }, { 373, 326 } },
		{ { 30, 61 }, { 62, 45 }, { 59, 119 } },
		{ { 10, 13 }, { 16, 30 }, { 33, 23 } },
	};
	int strides[3];
	int anchors[3][3][2];
	int blob_w0, blob_w1, blob_w2;
	int class_num;
	int max_count;
	u32 result_size;
	void *const *ops;
	void (*log)(const char *fmt, ...);
	void *(*alloc)(u32 size);
	void (*free_fn)(void *ptr);
	const float *thresholds;
	int model_id;
	u8 *boundingBox;
	u16 *bboxScore;
	s8 *class_conf;
	s8 max_conf;
	int class_idx;
	u16 nms_thresh;
	u16 out_count;
	u16 score_int;
	int frame_w;
	int frame_h;
	float conf_thresh;
	float logit_thresh;
	float scale;
	float score;
	float tx, ty, tw, th;
	float cx, cy, box_w, box_h;
	float left, top, right, bottom;
	double val;
	u8 *blob;
	s8 *data;
	s8 *cell;
	u8 *box;
	u8 *result;
	u8 *out;
	int blob_w, blob_h, blob_c;
	int raw_thresh;
	int box_num;
	int row;
	int obj;
	int s, x, y, a, i;
	int x1, y1, x2, y2;
	int count;
	int ret = -1;

	if (!nna_handle)
		return -1;
	ops = *(void *const **)nna_handle;
	log = ops[0];
	alloc = ops[1];
	free_fn = ops[2];
	model_id = *(int *)((u8 *)nna_handle + 8);

	boundingBox = alloc(0x15e0);
	if (!boundingBox) {
		log("yolo_detect_post_process: (boundingBox==NULL)\n");
		return -1;
	}
	bboxScore = alloc(800);
	if (!bboxScore) {
		log("yolo_detect_post_process: (bboxScore==NULL)\n");
		goto out_free;
	}
	if (*(int *)output_blobs != 3) {
		log("yolo_detect_post_process: (output_blobs->blob_cnt!=%d)\n", 3);
		goto out_free;
	}

	blob_w0 = *(int *)((u8 *)output_blobs + 0x10);
	blob_w1 = *(int *)((u8 *)output_blobs + 0x38);
	blob_w2 = *(int *)((u8 *)output_blobs + 0x60);
	if (blob_w0 > blob_w1 && blob_w1 > blob_w2) {
		memcpy(strides, strides_desc, sizeof(strides));
		memcpy(anchors, anchors_desc, sizeof(anchors));
	} else if (blob_w0 < blob_w1 && blob_w1 < blob_w2) {
		memcpy(strides, strides_asc, sizeof(strides));
		if (model_id == 0x0a000021)
			memcpy(anchors, anchors_asc_21, sizeof(anchors));
		else
			memcpy(anchors, anchors_asc, sizeof(anchors));
	} else {
		log("yolo_detect_post_process: (output_blobs_w:[%d,%d,%d])\n",
		    blob_w0, blob_w1, blob_w2);
		goto out_free;
	}

	switch (model_id) {
	case 0x0a000007:
		frame_w = model_0A000007_test_frame_w;
		frame_h = model_0A000007_test_frame_h;
		class_num = 1;
		break;
	case 0x0a000008:
		frame_w = model_0A000008_test_frame_w;
		frame_h = model_0A000008_test_frame_h;
		class_num = 2;
		break;
	case 0x0a000009:
		frame_w = model_0A000009_test_frame_w;
		frame_h = model_0A000009_test_frame_h;
		class_num = 2;
		break;
	case 0x0a00000a:
		frame_w = model_0A00000A_test_frame_w;
		frame_h = model_0A00000A_test_frame_h;
		class_num = 4;
		break;
	case 0x0a00000b:
		frame_w = model_0A00000B_test_frame_w;
		frame_h = model_0A00000B_test_frame_h;
		class_num = 4;
		break;
	case 0x0a00000c:
		frame_w = model_0A00000C_test_frame_w;
		frame_h = model_0A00000C_test_frame_h;
		class_num = 2;
		break;
	case 0x0a00000d:
		frame_w = model_0A00000D_test_frame_w;
		frame_h = model_0A00000D_test_frame_h;
		class_num = 2;
		break;
	case 0x0a00001c:
		frame_w = model_0A00001C_test_frame_w;
		frame_h = model_0A00001C_test_frame_h;
		class_num = 1;
		break;
	case 0x0a000021:
		frame_w = model_0A000021_test_frame_w;
		frame_h = model_0A000021_test_frame_h;
		class_num = 1;
		break;
	default:
		log("yolo_detect_post_process: model_id=%d error\n", model_id);
		goto out_free;
	}

	thresholds = *(const float **)((u8 *)nna_handle + 0x10);
	conf_thresh = thresholds[0];
	logit_thresh = nne_logit_table[(int)ROUND_FLOAT(conf_thresh * 100.0f)];
	nms_thresh = (int)ROUND_FLOAT(thresholds[1] * 10.0f);

	class_conf = alloc(class_num);
	if (!class_conf) {
		log("yolo_detect_post_process: (all_class_conf==NULL)\n");
		goto out_free;
	}

	box_num = 0;
	for (s = 0; s < 3; s++) {
		blob = (u8 *)output_blobs + 4 + s * 40;
		data = *(s8 **)blob;
		blob_w = *(int *)(blob + 0xc);
		blob_h = *(int *)(blob + 0x10);
		blob_c = *(int *)(blob + 0x14);
		scale = (float)*(int *)(blob + 0x18);
		raw_thresh = (int)ROUND_FLOAT(logit_thresh * scale);

		for (y = 0; y < blob_h; y++) {
			for (x = 0; x < blob_w; x++) {
				for (a = 0; a < 3; a++) {
					cell = data + y * blob_w * blob_c + x;
					row = a * (class_num + 5);
					obj = cell[(row + 4) * blob_w];
					if (obj < raw_thresh)
						continue;

					for (i = 0; i < class_num; i++)
						class_conf[i] = cell[(row + 5 + i) * blob_w];
					get_max_s8_and_index((char *)class_conf, class_num,
							  (char *)&max_conf, &class_idx);
					if (max_conf < raw_thresh)
						continue;

					score = nne_sigmoid((float)obj / scale);
					score *= nne_sigmoid((float)max_conf / scale);
					if (conf_thresh > score)
						continue;

					tx = 2.0f * nne_sigmoid((float)cell[row * blob_w] / scale);
					ty = 2.0f * nne_sigmoid((float)cell[(row + 1) * blob_w] / scale);
					tw = 2.0f * nne_sigmoid((float)cell[(row + 2) * blob_w] / scale);
					th = 2.0f * nne_sigmoid((float)cell[(row + 3) * blob_w] / scale);

					cx = (tx - 0.5 + (float)x) * strides[s];
					box_w = (double)tw * tw * anchors[s][a][0];
					cy = (ty - 0.5 + (float)y) * strides[s];
					box_h = (double)th * th * anchors[s][a][1];
					left = cx - box_w * 0.5;
					top = cy - box_h * 0.5;
					right = cx + box_w * 0.5;
					bottom = cy + box_h * 0.5;

					/* round, then clamp to the frame */
					val = ROUND_FLOAT(left);
					if (val < 0)
						val = 0;
					x1 = val < frame_w - 1 ? (int)val : frame_w - 1;
					val = ROUND_FLOAT(top);
					if (val < 0)
						val = 0;
					y1 = val < frame_h - 1 ? (int)val : frame_h - 1;
					val = ROUND_FLOAT(right);
					if (val < 0)
						val = 0;
					x2 = val < frame_w - 1 ? (int)val : frame_w - 1;
					val = ROUND_FLOAT(bottom);
					if (val < 0)
						val = 0;
					y2 = val < frame_h - 1 ? (int)val : frame_h - 1;
					if (x1 >= x2 || y1 >= y2)
						continue;

					/* shift each class apart so NMS never mixes them */
					x1 += class_idx * frame_w;
					x2 += class_idx * frame_w;
					y1 += class_idx * frame_h;
					y2 += class_idx * frame_h;
					score_int = (u16)(score * 1000.0f);

					box = boundingBox + box_num * 0x1c;
					*(u16 *)box = class_idx;
					*(u16 *)(box + 2) = score_int;
					*(int *)(box + 4) = x1;
					*(int *)(box + 8) = y1;
					*(int *)(box + 0xc) = x2;
					*(int *)(box + 0x10) = y2;
					*(int *)(box + 0x14) = (x2 - x1) * (y2 - y1);
					*(int *)(box + 0x18) = 1;
					bboxScore[box_num * 2] = score_int;
					bboxScore[box_num * 2 + 1] = box_num;
					box_num++;
					if (box_num >= 200) {
						/* full: end all four loops */
						a = 3;
						s = 3;
						x = blob_w;
						y = blob_h;
					}
				}
			}
		}
	}

	out_count = 0;
	ret = nne_my_nms_int((void *)ops, boundingBox, bboxScore, nms_thresh,
			     box_num, &out_count);
	if (ret != 0) {
		log("yolo_detect_post_process: nne_my_nms_int error.\n");
	} else {
		if (model_id == 0x0a00001c || model_id == 0x0a000021) {
			result_size = 0x4b4;
			max_count = 50;
		} else {
			result_size = 0x1e4;
			max_count = 20;
		}
		result = *(u8 **)((u8 *)nna_handle + 0x14);
		memset(result, 0, result_size);
		count = out_count;
		if (count > max_count)
			count = max_count;
		*(u16 *)result = count;
		for (i = 0; i < count; i++) {
			box = boundingBox + i * 0x1c;
			out = result + 4 + i * 24;
			class_idx = *(u16 *)box;
			*(int *)(out + 8) = *(int *)(box + 4) - class_idx * frame_w;
			*(int *)(out + 0xc) = *(int *)(box + 8) - class_idx * frame_h;
			*(int *)(out + 0x10) = *(int *)(box + 0xc) - class_idx * frame_w;
			*(int *)(out + 0x14) = *(int *)(box + 0x10) - class_idx * frame_h;
			*(float *)(out + 4) = *(u16 *)(box + 2) / 1000.0;
			*(u16 *)out = class_idx;
		}
	}
	free_fn(class_conf);

out_free:
	free_fn(boundingBox);
	if (bboxScore)
		free_fn(bboxScore);
	return ret;
}

/* Round a coordinate and limit it to 0..limit - 1. */
#define ROUND_CLIP(dst, value, limit)					\
	do {								\
		double r_ = ROUND_FLOAT(value);				\
		double low_ = r_ < 0.0 ? 0.0 : r_;			\
									\
		if (low_ < (double)((limit) - 1))			\
			(dst) = r_ < 0.0 ? 0 : (int)r_;			\
		else							\
			(dst) = (limit) - 1;				\
	} while (0)

/*
 * Decode the three YOLOv5-style output blobs, run NMS and store the result.
 *
 * nna_handle: +0x00 callbacks (log, alloc, free), +0x08 model id,
 *	+0x10 float[2] {confidence threshold, nms threshold}, +0x14 result.
 * output_blobs: +0x00 blob count, then 0x28 bytes per blob from +0x04:
 *	+0x00 s8 data, +0x0c width, +0x10 height, +0x14 channels, +0x18 scale.
 *	The value at (channel, y, x) is data[(y * channels + channel) * w + x].
 * boundingBox, 0x1c bytes per box: +0x00 u16 class, +0x02 u16 score * 1000,
 *	+0x04 left, +0x08 top, +0x0c right, +0x10 bottom, +0x14 area,
 *	+0x18 valid. The class times the frame size is added to the corners so
 *	that NMS never merges boxes of different classes.
 * result: +0x00 u16 count, then 0x18 bytes per box from +0x04: +0x00 u16
 *	class, +0x04 float score, +0x08 left, +0x0c top, +0x10 right,
 *	+0x14 bottom.
 *
 * The stock code repeats the result loop once for each model id. The copies
 * differ only in the size of the result (50 or 150 boxes), so they are one
 * loop here.
 *
 * Suspected vendor bug, kept: up to 500 candidates are passed to
 * nne_my_nms_int(), whose work buffers hold 200.
 *
 * Uncertain: the names of the struct fields come from their use. No symbol
 * names them. The "channels" and "scale" fields are the least certain.
 */
int yolo_detect_post_process_case2(void *nna_handle, void *input_blobs,
				   void *output_blobs)
{
	void **ops;
	void (*log)(const char *fmt, ...);
	void *(*alloc)(u32 size);
	void (*free_fn)(void *ptr);
	u32 model_id;
	u8 *boundingBox;
	u16 *bboxScore;
	s8 *all_class_conf;
	int blob_w0, blob_w1, blob_w2;
	int frame_w, frame_h;
	int num_classes;
	int max_result;
	float conf_threshold;
	float logit_threshold;
	u16 nms_threshold;
	int box_num;
	u16 out_count;
	u8 *result;
	u8 *box;
	int blob_idx, x, y, a, c, i;
	int count;
	int ret;

	if (!nna_handle)
		return -1;

	ops = *(void ***)nna_handle;
	log = ops[0];
	alloc = ops[1];
	free_fn = ops[2];
	model_id = *(u32 *)((u8 *)nna_handle + 8);

	boundingBox = alloc(500 * 0x1c);
	if (!boundingBox) {
		log("yolo_detect_post_process_case2: (boundingBox==NULL)\n");
		return -1;
	}
	bboxScore = alloc(500 * 4);
	if (!bboxScore) {
		log("yolo_detect_post_process_case2: (bboxScore==NULL)\n");
		ret = -1;
		goto free_boxes;
	}
	if (*(int *)output_blobs != 3) {
		log("yolo_detect_post_process_case2: (output_blobs->blob_cnt!=%d)\n",
		    3);
		ret = -1;
		goto free_boxes;
	}

	blob_w0 = *(int *)((u8 *)output_blobs + 0x10);
	blob_w1 = *(int *)((u8 *)output_blobs + 0x38);
	blob_w2 = *(int *)((u8 *)output_blobs + 0x60);

	{
		int strides[3];
		int anchors[3][3][2];

		if (blob_w0 > blob_w1 && blob_w1 > blob_w2) {
			static const int down_strides[3] = { 8, 16, 32 };
			static const int down_anchors[3][3][2] = {
				{ { 10, 13 }, { 16, 30 }, { 33, 23 } },
				{ { 30, 61 }, { 62, 45 }, { 59, 119 } },
				{ { 116, 90 }, { 156, 198 }, { 373, 326 } },
			};

			memcpy(strides, down_strides, sizeof(strides));
			memcpy(anchors, down_anchors, sizeof(anchors));
		} else if (blob_w0 < blob_w1 && blob_w1 < blob_w2) {
			static const int up_strides[3] = { 32, 16, 8 };
			static const int anchors_0A000025[3][3][2] = {
				{ { 34, 48 }, { 44, 64 }, { 72, 96 } },
				{ { 18, 32 }, { 26, 30 }, { 24, 42 } },
				{ { 7, 10 }, { 9, 15 }, { 12, 18 } },
			};
			static const int anchors_0A00002D[3][3][2] = {
				{ { 59, 119 }, { 116, 90 }, { 156, 198 } },
				{ { 18, 32 }, { 26, 30 }, { 32, 60 } },
				{ { 6, 10 }, { 12, 18 }, { 16, 24 } },
			};
			static const int up_anchors[3][3][2] = {
				{ { 116, 90 }, { 156, 198 }, { 373, 326 } },
				{ { 30, 61 }, { 62, 45 }, { 59, 119 } },
				{ { 10, 13 }, { 16, 30 }, { 33, 23 } },
			};

			memcpy(strides, up_strides, sizeof(strides));
			if (model_id == 0x0a000025)
				memcpy(anchors, anchors_0A000025,
				       sizeof(anchors));
			else if (model_id == 0x0a00002d)
				memcpy(anchors, anchors_0A00002D,
				       sizeof(anchors));
			else
				memcpy(anchors, up_anchors, sizeof(anchors));
		} else {
			log("yolo_detect_post_process_case2: (output_blobs_w:[%d,%d,%d])\n",
			    blob_w0, blob_w1, blob_w2);
			ret = -1;
			goto free_boxes;
		}

		max_result = 50;
		switch (model_id) {
		case 0x0a00000e:
			frame_w = model_0A00000E_test_frame_w;
			frame_h = model_0A00000E_test_frame_h;
			num_classes = 2;
			break;
		case 0x0a00000f:
			frame_w = model_0A00000F_test_frame_w;
			frame_h = model_0A00000F_test_frame_h;
			num_classes = 7;
			break;
		case 0x0a000012:
			frame_w = model_0A000012_test_frame_w;
			frame_h = model_0A000012_test_frame_h;
			num_classes = 6;
			break;
		case 0x0a000014:
			frame_w = model_0A000014_test_frame_w;
			frame_h = model_0A000014_test_frame_h;
			num_classes = 1;
			break;
		case 0x0a000016:
			frame_w = model_0A000016_test_frame_w;
			frame_h = model_0A000016_test_frame_h;
			num_classes = 3;
			max_result = 150;
			break;
		case 0x0a000018:
			frame_w = model_0A000018_test_frame_w;
			frame_h = model_0A000018_test_frame_h;
			num_classes = 3;
			max_result = 150;
			break;
		case 0x0a00001b:
			frame_w = model_0A00001B_test_frame_w;
			frame_h = model_0A00001B_test_frame_h;
			num_classes = 2;
			break;
		case 0x0a00001d:
			frame_w = model_0A00001D_test_frame_w;
			frame_h = model_0A00001D_test_frame_h;
			num_classes = 2;
			break;
		case 0x0a00001e:
			frame_w = model_0A00001E_test_frame_w;
			frame_h = model_0A00001E_test_frame_h;
			num_classes = 1;
			break;
		case 0x0a000020:
			frame_w = model_0A000020_test_frame_w;
			frame_h = model_0A000020_test_frame_h;
			num_classes = 6;
			break;
		case 0x0a000023:
			frame_w = model_0A000023_test_frame_w;
			frame_h = model_0A000023_test_frame_h;
			num_classes = 2;
			break;
		case 0x0a000024:
			frame_w = model_0A000024_test_frame_w;
			frame_h = model_0A000024_test_frame_h;
			num_classes = 3;
			break;
		case 0x0a000025:
			frame_w = model_0A000025_test_frame_w;
			frame_h = model_0A000025_test_frame_h;
			num_classes = 1;
			break;
		case 0x0a000026:
			frame_w = model_0A000026_test_frame_w;
			frame_h = model_0A000026_test_frame_h;
			num_classes = 6;
			break;
		case 0x0a000027:
			frame_w = model_0A000027_test_frame_w;
			frame_h = model_0A000027_test_frame_h;
			num_classes = 2;
			break;
		case 0x0a000028:
			frame_w = model_0A000028_test_frame_w;
			frame_h = model_0A000028_test_frame_h;
			num_classes = 1;
			break;
		case 0x0a000029:
			frame_w = model_0A000029_test_frame_w;
			frame_h = model_0A000029_test_frame_h;
			num_classes = 4;
			break;
		case 0x0a00002a:
			frame_w = model_0A00002A_test_frame_w;
			frame_h = model_0A00002A_test_frame_h;
			num_classes = 7;
			break;
		case 0x0a00002b:
			frame_w = model_0A00002B_test_frame_w;
			frame_h = model_0A00002B_test_frame_h;
			num_classes = 7;
			break;
		case 0x0a00002c:
			frame_w = model_0A00002C_test_frame_w;
			frame_h = model_0A00002C_test_frame_h;
			num_classes = 4;
			break;
		case 0x0a00002d:
			frame_w = model_0A00002D_test_frame_w;
			frame_h = model_0A00002D_test_frame_h;
			num_classes = 1;
			break;
		case 0x0a000031:
			frame_w = model_0A000031_test_frame_w;
			frame_h = model_0A000031_test_frame_h;
			num_classes = 7;
			break;
		case 0x0a000032:
			frame_w = model_0A000032_test_frame_w;
			frame_h = model_0A000032_test_frame_h;
			num_classes = 4;
			break;
		case 0x0a000033:
			frame_w = model_0A000033_test_frame_w;
			frame_h = model_0A000033_test_frame_h;
			num_classes = 1;
			break;
		default:
			log("yolo_detect_post_process_case2: model_id=%d error\n",
			    model_id);
			ret = -1;
			goto free_boxes;
		}

		conf_threshold = (*(float **)((u8 *)nna_handle + 0x10))[0];
		logit_threshold =
			nne_logit_table[(int)ROUND_FLOAT(conf_threshold * 100.0f)];
		nms_threshold = (u16)(int)ROUND_FLOAT(
			(*(float **)((u8 *)nna_handle + 0x10))[1] * 10.0f);

		all_class_conf = alloc(num_classes);
		if (!all_class_conf) {
			log("yolo_detect_post_process_case2: (all_class_conf==NULL)\n");
			ret = -1;
			goto free_boxes;
		}

		box_num = 0;
		for (blob_idx = 0; blob_idx < 3; blob_idx++) {
			u8 *blob = (u8 *)output_blobs + 4 + blob_idx * 0x28;
			s8 *data = *(s8 **)blob;
			int w = *(int *)(blob + 0xc);
			int h = *(int *)(blob + 0x10);
			int channels = *(int *)(blob + 0x14);
			float scale = (float)*(int *)(blob + 0x18);
			int obj_threshold =
				(int)ROUND_FLOAT(logit_threshold * scale);

			for (y = 0; y < h; y++) {
				for (x = 0; x < w; x++) {
					for (a = 0; a < 3; a++) {
						s8 *cell;
						s8 obj_conf;
						s8 max_conf;
						int class_idx;
						float score;
						float tx, ty, tw, th;
						float cx, cy, bw, bh;
						float x1, y1, x2, y2;
						int left, top, right, bottom;
						u16 score_int;

						cell = data + x +
						       y * w * channels +
						       a * (num_classes + 5) * w;
						obj_conf = cell[4 * w];
						if (obj_conf < obj_threshold)
							continue;

						for (c = 0; c < num_classes; c++)
							all_class_conf[c] =
								cell[(5 + c) * w];
						get_max_s8_and_index(
							(char *)all_class_conf,
							num_classes,
							(char *)&max_conf,
							&class_idx);
						if (max_conf < obj_threshold)
							continue;

						score = nne_sigmoid(
								obj_conf / scale) *
							nne_sigmoid(
								max_conf / scale);
						if (conf_threshold > score)
							continue;

						tx = nne_sigmoid(
							cell[0] / scale);
						ty = nne_sigmoid(
							cell[w] / scale);
						tw = nne_sigmoid(
							cell[2 * w] / scale);
						th = nne_sigmoid(
							cell[3 * w] / scale);

						cx = (float)((tx * 2.0f - 0.5 +
							      (float)x) *
							     strides[blob_idx]);
						cy = (float)((ty * 2.0f - 0.5 +
							      (float)y) *
							     strides[blob_idx]);
						bw = (float)((double)(tw * 2.0f) *
							     (double)(tw * 2.0f) *
							     anchors[blob_idx][a][0]);
						bh = (float)((double)(th * 2.0f) *
							     (double)(th * 2.0f) *
							     anchors[blob_idx][a][1]);

						x1 = (float)(cx - bw * 0.5);
						y1 = (float)(cy - bh * 0.5);
						x2 = (float)(cx + bw * 0.5);
						y2 = (float)(cy + bh * 0.5);

						ROUND_CLIP(left, x1, frame_w);
						ROUND_CLIP(top, y1, frame_h);
						ROUND_CLIP(right, x2, frame_w);
						ROUND_CLIP(bottom, y2, frame_h);
						if (left >= right || top >= bottom)
							continue;

						left += class_idx * frame_w;
						right += class_idx * frame_w;
						top += class_idx * frame_h;
						bottom += class_idx * frame_h;
						score_int = (u16)(u32)(score * 1000.0f);

						box = boundingBox + box_num * 0x1c;
						*(u16 *)box = (u16)class_idx;
						*(u16 *)(box + 2) = score_int;
						*(int *)(box + 4) = left;
						*(int *)(box + 8) = top;
						*(int *)(box + 0xc) = right;
						*(int *)(box + 0x10) = bottom;
						*(int *)(box + 0x14) =
							(bottom - top) *
							(right - left);
						*(int *)(box + 0x18) = 1;
						bboxScore[box_num * 2] = score_int;
						bboxScore[box_num * 2 + 1] =
							(u16)box_num;

						box_num++;
						if (box_num >= 500) {
							/* Full: leave all loops. */
							a = 3;
							x = w;
							y = h;
							blob_idx = 3;
						}
					}
				}
			}
		}
	}

	out_count = 0;
	ret = nne_my_nms_int(ops, boundingBox, bboxScore, nms_threshold,
			     (u16)box_num, &out_count);
	if (ret) {
		log("yolo_detect_post_process_case2: nne_my_nms_int error.\n");
		goto free_conf;
	}

	result = *(u8 **)((u8 *)nna_handle + 0x14);
	memset(result, 0, 4 + max_result * 0x18);
	count = out_count;
	if (count > max_result)
		count = max_result;
	*(u16 *)result = (u16)count;

	box = boundingBox;
	for (i = 0; i < count; i++) {
		u8 *entry = result + 4 + i * 0x18;
		int off_x = *(u16 *)box * frame_w;
		int off_y = *(u16 *)box * frame_h;

		*(int *)(entry + 8) = *(int *)(box + 4) - off_x;
		*(int *)(entry + 0xc) = *(int *)(box + 8) - off_y;
		*(int *)(entry + 0x10) = *(int *)(box + 0xc) - off_x;
		*(int *)(entry + 0x14) = *(int *)(box + 0x10) - off_y;
		*(float *)(entry + 4) = (float)(*(u16 *)(box + 2) / 1000.0);
		*(u16 *)entry = *(u16 *)box;
		box += 0x1c;
	}

free_conf:
	free_fn(all_class_conf);
free_boxes:
	free_fn(boundingBox);
	if (bboxScore)
		free_fn(bboxScore);
	return ret;
}

#undef ROUND_CLIP

/*
 * Decodes the three anchor-based output blobs of model 0x0a000022 into boxes,
 * runs NMS, and writes at most 50 boxes to the result. Each anchor has 15 rows
 * of channels: x, y, w, h, objectness, eight this function never reads, and two
 * class scores.
 *
 * Layouts read from the disassembly:
 *   nna_handle    +0x00 table {log, alloc, free}, +0x08 model_id,
 *                 +0x10 float {confidence, nms} thresholds, +0x14 result
 *   output_blobs  +0x00 blob_cnt, then 40-byte blobs from +0x04: data +0x00,
 *                 width +0x0c, height +0x10, channels +0x14, scale +0x18
 *   boundingBox   28-byte entries: class +0x00, score * 1000 +0x02, x1 +0x04,
 *                 y1 +0x08, x2 +0x0c, y2 +0x10, area +0x14, valid +0x18
 *   result        count +0x00, then 24-byte entries from +0x04: class +0x00,
 *                 float score +0x04, x1 +0x08, y1 +0x0c, x2 +0x10, y2 +0x14
 *
 * g_rodata_1a88 is logit(i / 100) for i = 0..99, so the raw outputs can be
 * compared before the sigmoid. A confidence threshold that rounds to 100 reads
 * one entry past the table; the stock code does not check for it.
 *
 * Suspected vendor bug, kept: up to 500 boxes are collected, but
 * nne_my_nms_int() allocates and clears room for only 200, so more than 200
 * surviving boxes overflow its buffers.
 *
 * Uncertain: the struct field names and what the eight unread rows hold.
 */
int model_0A000022_post_process(void *nna_handle, void *input_blobs,
				void *output_blobs)
{
	/* initialisers at .rodata+0x1cb4 and .rodata+0x1cc0 */
	const int strides[3] = { 8, 16, 32 };
	const int anchors[3][3][2] = {
		{ { 27, 10 }, { 40, 15 }, { 80, 29 } },
		{ { 85, 50 }, { 128, 48 }, { 108, 76 } },
		{ { 186, 78 }, { 242, 58 }, { 144, 100 } },
	};
	void *const *ops;
	void (*log)(const char *fmt, ...);
	void *(*alloc)(u32 size);
	void (*free_fn)(void *ptr);
	const float *thresholds;
	int model_id;
	u8 *boundingBox;
	u16 *bboxScore;
	s8 *class_conf;
	s8 max_conf;
	int class_idx;
	u16 nms_thresh;
	u16 out_count;
	u16 score_int;
	int frame_w;
	int frame_h;
	float conf_thresh;
	float logit_thresh;
	float scale;
	float score;
	float tx, ty, tw, th;
	float cx, cy, box_w, box_h;
	float left, top, right, bottom;
	double val;
	u8 *blob;
	s8 *data;
	s8 *cell;
	u8 *box;
	u8 *result;
	u8 *out;
	int blob_w, blob_h, blob_c;
	int raw_thresh;
	int box_num;
	int row;
	int obj;
	int s, x, y, a, i;
	int x1, y1, x2, y2;
	int count;
	int ret = -1;

	if (!nna_handle)
		return -1;
	ops = *(void *const **)nna_handle;
	log = ops[0];
	alloc = ops[1];
	free_fn = ops[2];
	model_id = *(int *)((u8 *)nna_handle + 8);

	boundingBox = alloc(0x36b0);
	if (!boundingBox) {
		log("model_0A000022_post_process: (boundingBox==NULL)\n");
		return -1;
	}
	bboxScore = alloc(2000);
	if (!bboxScore) {
		log("model_0A000022_post_process: (bboxScore==NULL)\n");
		goto out_free;
	}
	if (*(int *)output_blobs != 3) {
		log("v: (output_blobs->blob_cnt!=%d)\n", 3);
		goto out_free;
	}
	if (model_id != 0x0a000022) {
		log("model_0A000022_post_process: model_id=%d error\n", model_id);
		goto out_free;
	}

	frame_w = model_0A000022_test_frame_w;
	frame_h = model_0A000022_test_frame_h;
	thresholds = *(const float **)((u8 *)nna_handle + 0x10);
	conf_thresh = thresholds[0];
	logit_thresh = nne_logit_table[(int)ROUND_FLOAT(conf_thresh * 100.0f)];
	nms_thresh = (int)ROUND_FLOAT(thresholds[1] * 10.0f);

	class_conf = alloc(2);
	if (!class_conf) {
		log("yolo_detect_post_process_case2: (all_class_conf==NULL)\n");
		goto out_free;
	}

	box_num = 0;
	for (s = 0; s < 3; s++) {
		blob = (u8 *)output_blobs + 4 + s * 40;
		data = *(s8 **)blob;
		blob_w = *(int *)(blob + 0xc);
		blob_h = *(int *)(blob + 0x10);
		blob_c = *(int *)(blob + 0x14);
		scale = (float)*(int *)(blob + 0x18);
		raw_thresh = (int)ROUND_FLOAT(logit_thresh * scale);

		for (y = 0; y < blob_h; y++) {
			for (x = 0; x < blob_w; x++) {
				for (a = 0; a < 3; a++) {
					cell = data + y * blob_w * blob_c + x;
					row = a * 15;
					obj = cell[(row + 4) * blob_w];
					if (obj < raw_thresh)
						continue;

					class_conf[0] = cell[(row + 13) * blob_w];
					class_conf[1] = cell[(row + 14) * blob_w];
					get_max_s8_and_index((char *)class_conf, 2,
							  (char *)&max_conf, &class_idx);
					if (max_conf < raw_thresh)
						continue;

					score = nne_sigmoid((float)obj / scale);
					score *= nne_sigmoid((float)max_conf / scale);
					if (conf_thresh > score)
						continue;

					tx = 2.0f * nne_sigmoid((float)cell[row * blob_w] / scale);
					ty = 2.0f * nne_sigmoid((float)cell[(row + 1) * blob_w] / scale);
					tw = 2.0f * nne_sigmoid((float)cell[(row + 2) * blob_w] / scale);
					th = 2.0f * nne_sigmoid((float)cell[(row + 3) * blob_w] / scale);

					cx = (tx - 0.5 + (float)x) * strides[s];
					box_w = (double)tw * tw * anchors[s][a][0];
					cy = (ty - 0.5 + (float)y) * strides[s];
					box_h = (double)th * th * anchors[s][a][1];
					left = cx - box_w * 0.5;
					top = cy - box_h * 0.5;
					right = cx + box_w * 0.5;
					bottom = cy + box_h * 0.5;

					/* round, then clamp to the frame */
					val = ROUND_FLOAT(left);
					if (val < 0)
						val = 0;
					x1 = val < frame_w - 1 ? (int)val : frame_w - 1;
					val = ROUND_FLOAT(top);
					if (val < 0)
						val = 0;
					y1 = val < frame_h - 1 ? (int)val : frame_h - 1;
					val = ROUND_FLOAT(right);
					if (val < 0)
						val = 0;
					x2 = val < frame_w - 1 ? (int)val : frame_w - 1;
					val = ROUND_FLOAT(bottom);
					if (val < 0)
						val = 0;
					y2 = val < frame_h - 1 ? (int)val : frame_h - 1;
					if (x1 >= x2 || y1 >= y2)
						continue;

					/* shift each class apart so NMS never mixes them */
					x1 += class_idx * frame_w;
					x2 += class_idx * frame_w;
					y1 += class_idx * frame_h;
					y2 += class_idx * frame_h;
					score_int = (u16)(score * 1000.0f);

					box = boundingBox + box_num * 0x1c;
					*(u16 *)box = class_idx;
					*(u16 *)(box + 2) = score_int;
					*(int *)(box + 4) = x1;
					*(int *)(box + 8) = y1;
					*(int *)(box + 0xc) = x2;
					*(int *)(box + 0x10) = y2;
					*(int *)(box + 0x14) = (x2 - x1) * (y2 - y1);
					*(int *)(box + 0x18) = 1;
					bboxScore[box_num * 2] = score_int;
					bboxScore[box_num * 2 + 1] = box_num;
					box_num++;
					if (box_num >= 500) {
						/* full: end all four loops */
						a = 3;
						s = 3;
						x = blob_w;
						y = blob_h;
					}
				}
			}
		}
	}

	out_count = 0;
	ret = nne_my_nms_int((void *)ops, boundingBox, bboxScore, nms_thresh,
			     box_num, &out_count);
	if (ret != 0) {
		log("model_0A000022_post_process: nne_my_nms_int error.\n");
	} else {
		result = *(u8 **)((u8 *)nna_handle + 0x14);
		memset(result, 0, 0x4b4);
		count = out_count;
		if (count > 50)
			count = 50;
		*(u16 *)result = count;
		for (i = 0; i < count; i++) {
			box = boundingBox + i * 0x1c;
			out = result + 4 + i * 24;
			class_idx = *(u16 *)box;
			*(int *)(out + 8) = *(int *)(box + 4) - class_idx * frame_w;
			*(int *)(out + 0xc) = *(int *)(box + 8) - class_idx * frame_h;
			*(int *)(out + 0x10) = *(int *)(box + 0xc) - class_idx * frame_w;
			*(int *)(out + 0x14) = *(int *)(box + 0x10) - class_idx * frame_h;
			*(float *)(out + 4) = *(u16 *)(box + 2) / 1000.0;
			*(u16 *)out = class_idx;
		}
	}
	free_fn(class_conf);

out_free:
	free_fn(boundingBox);
	if (bboxScore)
		free_fn(bboxScore);
	return ret;
}

u32 swap_high_low(u32 val)
{
	return (val >> 16) | (val << 16);
}

int NNE_DeInit(void)
{
	u8 *handle = nne_handle;
	void (*log)(const char *msg);
	void (*free_handle)(void *ptr);
	void (*mutex_destroy)(void *mutex);
	void (*mutex_lock)(void *mutex);
	void (*mutex_unlock)(void *mutex);
	void *mutex;
	int ref_cnt;

	if (!handle)
		return 0;

	if (handle != *(u8 **)handle)
		return -1;

	log = *(void (**)(const char *))(handle + 8);
	free_handle = *(void (**)(void *))(handle + 0x10);
	mutex_destroy = *(void (**)(void *))(handle + 0x3c);
	mutex_lock = *(void (**)(void *))(handle + 0x40);
	mutex_unlock = *(void (**)(void *))(handle + 0x44);
	mutex = *(void **)(handle + 0x58);

	mutex_lock(mutex);
	ref_cnt = *(int *)(handle + 4);
	if (ref_cnt == 1) {
		mutex_unlock(mutex);
		mutex_destroy(mutex);
		*(void **)(handle + 0x58) = NULL;
		free_handle(handle);
		nne_handle = NULL;
	} else if ((u32)ref_cnt < 1) {
		log("NNE_DeInit: (handle->ref_cnt < 1)\n");
		mutex_unlock(mutex);
		return -1;
	} else {
		log("NNE_DeInit: g_nne_handle will not be free! (ref_cnt>1)\n");
		*(int *)(handle + 4) = *(int *)(handle + 4) - 1;
		mutex_unlock(mutex);
	}
	return 0;
}

int NNE_Check_ChipID(u32 chip_id)
{
	u8 *handle = nne_handle;
	int (*get_chipid)(u32 *chipid);
	void (*log)(const char *msg);
	u32 got;
	int ret;

	if (!handle)
		return 0;

	get_chipid = *(int (**)(u32 *))(handle + 0x54);
	if (!get_chipid) {
		log = *(void (**)(const char *))(handle + 8);
		if (log)
			log("NNE_Check_ChipID: ak_FunGetChipid is NULL\n");
		return 0;
	}

	got = 0;
	ret = get_chipid(&got);
	if (!ret) {
		/* stock calls the log callback at +8 without a NULL check */
		log = *(void (**)(const char *))(handle + 8);
		log("reg_value error\n");
		return 0;
	}

	return (got >> 8) == (chip_id >> 8);
}

int NNE_Init(u32 *cb)
{
	u8 *handle;
	u8 *exist;
	void *(*malloc_fn)(u32 size);
	void (*log)(const char *msg);
	void (*free_fn)(void *ptr);
	void *(*mutex_create)(int arg);
	void (*mutex_destroy)(void *mutex);
	void (*mutex_lock)(void *mutex);
	void (*mutex_unlock)(void *mutex);
	void *mutex;

	if (!cb)
		return -1;

	exist = nne_handle;
	if (exist) {
		mutex_lock = *(void (**)(void *))(exist + 0x40);
		mutex = *(void **)(exist + 0x58);
		mutex_lock(mutex);
		*(int *)(exist + 4) = *(int *)(exist + 4) + 1;
		mutex_unlock = *(void (**)(void *))(exist + 0x44);
		mutex = *(void **)(exist + 0x58);
		mutex_unlock(mutex);
		return 0;
	}

	malloc_fn = (void *(*)(u32))cb[1];
	handle = malloc_fn(0x90);
	if (!handle) {
		log = (void (*)(const char *))cb[0];
		log("NNE_Init:\tNULL == handle\n");
		return -1;
	}

	mutex_create = (void *(*)(int))cb[0xc];
	mutex = mutex_create(0);
	*(void **)(handle + 0x58) = mutex;
	if (!mutex) {
		log = (void (*)(const char *))cb[0];
		log("NNE_Init:\tak_FunMutexCreate error!\n");
		free_fn = (void (*)(void *))cb[2];
		free_fn(handle);
		return -1;
	}

	*(u8 **)handle = handle;
	*(int *)(handle + 4) = 1;
	*(u32 *)(handle + 0x08) = cb[0];
	*(u32 *)(handle + 0x0c) = cb[1];
	*(u32 *)(handle + 0x10) = cb[2];
	*(u32 *)(handle + 0x14) = cb[3];
	*(u32 *)(handle + 0x18) = cb[4];
	*(u32 *)(handle + 0x1c) = cb[5];
	*(u32 *)(handle + 0x20) = cb[6];
	*(u32 *)(handle + 0x24) = cb[7];
	*(u32 *)(handle + 0x28) = cb[8];
	*(u32 *)(handle + 0x2c) = cb[9];
	*(u32 *)(handle + 0x30) = cb[10];
	*(u32 *)(handle + 0x34) = cb[11];
	*(u32 *)(handle + 0x54) = cb[0x13];
	*(u32 *)(handle + 0x38) = cb[0xc];
	*(u32 *)(handle + 0x3c) = cb[0xd];
	*(u32 *)(handle + 0x40) = cb[0xe];
	*(u32 *)(handle + 0x44) = cb[0xf];
	*(u32 *)(handle + 0x48) = cb[0x10];
	*(u32 *)(handle + 0x4c) = cb[0x11];
	*(u32 *)(handle + 0x50) = cb[0x12];

	if (set_reg_addr((u32 *)handle) < 0) {
		log = *(void (**)(const char *))(handle + 8);
		log("NNE_Init:\tset_reg_addr error.\n");
	} else {
		*(u32 *)(handle + 0x8c) = 0;
		/* stock publishes the handle before the chip-id check */
		nne_handle = handle;
		if (NNE_Check_ChipID(0x56573500))
			return 0;
		log = *(void (**)(const char *))(handle + 8);
		log("NNE_Init:\tNNE is not compatible with this device!\n");
	}

	mutex_destroy = (void (*)(void *))cb[0xd];
	mutex = *(void **)(handle + 0x58);
	mutex_destroy(mutex);
	free_fn = (void (*)(void *))cb[2];
	free_fn(handle);
	return -1;
}

void *NNE_Get_CallBackFun(void)
{
	u8 *handle = nne_handle;

	if (handle)
		return handle + 8;
	return handle;
}

void Parse_LibVersion(char *ver, u16 *major, u16 *minor, u16 *patch)
{
	char *v;
	int maj;
	int min;
	int pat;

	v = strchr(ver, 'V');
	if (!v || sscanf(v, "V%d.%d.%d", &maj, &min, &pat) != 3) {
		*patch = 0;
		*minor = 0;
		*major = 0;
	} else {
		*major = maj;
		*minor = min;
		*patch = pat;
	}
}

int NNE_Destroy_CH(u8 *nne_net_handle)
{
	u8 *net_handle = nne_handle;
	void (*log)(const char *msg);
	void (*free_fn)(void *ptr);
	void (*dma_free)(void *ptr);
	void (*mutex_destroy)(void *mutex);
	void (*mutex_lock)(void *mutex);
	void (*mutex_unlock)(void *mutex);
	void *mutex;
	void *ptr;
	u8 *node;
	u8 *next;

	if (!net_handle || net_handle != *(u8 **)net_handle)
		return -6;

	log = *(void (**)(const char *))(net_handle + 8);
	if (!nne_net_handle) {
		log("NNE_Destroy_CH:\t(NULL == nne_net_handle)\n");
		return -6;
	}
	if (nne_net_handle != *(u8 **)nne_net_handle) {
		log("NNE_Destroy_CH:\t(nne_net_handle != net_handle->self_addr)\n");
		return -6;
	}

	free_fn = *(void (**)(void *))(net_handle + 0x10);
	dma_free = *(void (**)(void *))(net_handle + 0x20);
	mutex_destroy = *(void (**)(void *))(net_handle + 0x3c);
	mutex_lock = *(void (**)(void *))(net_handle + 0x40);
	mutex_unlock = *(void (**)(void *))(net_handle + 0x44);
	mutex = *(void **)(nne_net_handle + 4);

	mutex_lock(mutex);
	*(u32 *)nne_net_handle = 0;

	ptr = *(void **)(nne_net_handle + 0x74);
	if (ptr) {
		free_fn(ptr);
		*(void **)(nne_net_handle + 0x74) = NULL;
	}
	ptr = *(void **)(nne_net_handle + 0x78);
	if (ptr) {
		free_fn(ptr);
		*(void **)(nne_net_handle + 0x78) = NULL;
	}
	ptr = *(void **)(nne_net_handle + 0x7c);
	if (ptr) {
		free_fn(ptr);
		*(void **)(nne_net_handle + 0x7c) = NULL;
	}
	ptr = *(void **)(nne_net_handle + 0x80);
	if (ptr) {
		free_fn(ptr);
		*(void **)(nne_net_handle + 0x80) = NULL;
	}
	ptr = *(void **)(nne_net_handle + 0x84);
	if (ptr) {
		free_fn(ptr);
		*(void **)(nne_net_handle + 0x84) = NULL;
	}
	ptr = *(void **)(nne_net_handle + 0x88);
	if (ptr) {
		dma_free(ptr);
		*(void **)(nne_net_handle + 0x88) = NULL;
	}
	ptr = *(void **)(nne_net_handle + 0x8c);
	if (ptr) {
		free_fn(ptr);
		*(void **)(nne_net_handle + 0x8c) = NULL;
	}
	ptr = *(void **)(nne_net_handle + 0x90);
	if (ptr) {
		free_fn(ptr);
		*(void **)(nne_net_handle + 0x90) = NULL;
	}
	ptr = *(void **)(nne_net_handle + 0x94);
	if (ptr) {
		free_fn(ptr);
		*(void **)(nne_net_handle + 0x94) = NULL;
	}
	ptr = *(void **)(nne_net_handle + 0x98);
	if (ptr) {
		free_fn(ptr);
		*(void **)(nne_net_handle + 0x98) = NULL;
	}
	ptr = *(void **)(nne_net_handle + 0x9c);
	if (ptr) {
		free_fn(ptr);
		*(void **)(nne_net_handle + 0x9c) = NULL;
	}
	ptr = *(void **)(nne_net_handle + 0xa0);
	if (ptr) {
		free_fn(ptr);
		*(void **)(nne_net_handle + 0xa0) = NULL;
	}
	ptr = *(void **)(nne_net_handle + 0xa4);
	if (ptr) {
		dma_free(ptr);
		*(void **)(nne_net_handle + 0xa4) = NULL;
	}
	ptr = *(void **)(nne_net_handle + 0xa8);
	if (ptr) {
		free_fn(ptr);
		*(void **)(nne_net_handle + 0xa8) = NULL;
	}
	ptr = *(void **)(nne_net_handle + 0xac);
	if (ptr) {
		free_fn(ptr);
		*(void **)(nne_net_handle + 0xac) = NULL;
	}
	ptr = *(void **)(nne_net_handle + 0xb0);
	if (ptr) {
		free_fn(ptr);
		*(void **)(nne_net_handle + 0xb0) = NULL;
	}
	ptr = *(void **)(nne_net_handle + 0xb4);
	if (ptr) {
		free_fn(ptr);
		*(void **)(nne_net_handle + 0xb4) = NULL;
	}
	ptr = *(void **)(nne_net_handle + 0xb8);
	if (ptr) {
		free_fn(ptr);
		*(void **)(nne_net_handle + 0xb8) = NULL;
	}
	ptr = *(void **)(nne_net_handle + 0x488);
	if (ptr) {
		free_fn(ptr);
		*(void **)(nne_net_handle + 0x488) = NULL;
	}
	ptr = *(void **)(nne_net_handle + 0x48c);
	if (ptr) {
		free_fn(ptr);
		*(void **)(nne_net_handle + 0x48c) = NULL;
	}
	ptr = *(void **)(nne_net_handle + 0x494);
	if (ptr) {
		free_fn(ptr);
		*(void **)(nne_net_handle + 0x494) = NULL;
	}
	ptr = *(void **)(nne_net_handle + 0x498);
	if (ptr) {
		free_fn(ptr);
		*(void **)(nne_net_handle + 0x498) = NULL;
	}
	ptr = *(void **)(nne_net_handle + 0x49c);
	if (ptr) {
		free_fn(ptr);
		*(void **)(nne_net_handle + 0x49c) = NULL;
	}
	ptr = *(void **)(nne_net_handle + 0x4a0);
	if (ptr) {
		(*(void (**)(void *))(net_handle + 0x10))(ptr);
		*(void **)(nne_net_handle + 0x4a0) = NULL;
	}
	ptr = *(void **)(nne_net_handle + 0x4a4);
	if (ptr) {
		(*(void (**)(void *))(net_handle + 0x10))(ptr);
		*(void **)(nne_net_handle + 0x4a4) = NULL;
	}

	node = *(u8 **)(nne_net_handle + 0x4c8);
	if (node) {
		do {
			next = *(u8 **)(node + 0x18);
			ptr = *(void **)node;
			if (ptr) {
				(*(void (**)(void *))(net_handle + 0x20))(ptr);
				*(void **)node = NULL;
			}
			ptr = *(void **)(node + 4);
			if (ptr) {
				(*(void (**)(void *))(net_handle + 0x20))(ptr);
				*(void **)(node + 4) = NULL;
			}
			(*(void (**)(void *))(net_handle + 0x10))(node);
			node = next;
		} while (next);
		*(void **)(nne_net_handle + 0x4c8) = NULL;
	}

	mutex_unlock(mutex);
	mutex_destroy(mutex);
	*(void **)(nne_net_handle + 4) = NULL;
	free_fn(nne_net_handle);
	return 0;
}

#define NNE_LAYER_ARGS							\
	ctx,								\
	op[0], op[1], op[2], op[3], op[4], op[5], op[6], op[7],		\
	op[8], op[9], op[10], op[11], op[12], op[13], op[14], op[15],	\
	ext[0], ext[1], ext[2], ext[3], ext[4], ext[5], ext[6], ext[7],	\
	ext[8], ext[9], ext[10], ext[11], ext[12], ext[13], ext[14],	\
	ext[15], ext[16], ext[17], ext[18], ext[19], ext[20], ext[21],	\
	ext[22], ext[23], ext[24], ext[25], ext[26], ext[27], ext[28],	\
	ext[29], ext[30], ext[31], ext[32], ext[33], ext[34], ext[35],	\
	ext[36], *(u8 **)(net_handle + 0x78)

/*
 * Parses a model file image, builds the network handle (0x4cc bytes) with its
 * feature and parameter memory, computes the register blocks of every hardware
 * layer and packs them into BPP jobs.
 * NNE_Create_CH_From_Model_Buffer_DynamicMemory() does the first half without
 * the feature memory, and NNE_Run_BPP_DM_DynamicMemory() does the rest.
 *
 * The function has no symbol. The name comes from its log strings and from the
 * call in NNE_Create_CH(). nne_interrupt_reg_init() is inlined in it.
 *
 * ctx (g_bss_01b4): +0x08 printf, +0x0c malloc, +0x10 free, +0x1c dma_malloc,
 * +0x20 dma_free, +0x30 begin_cpu_access, +0x34 end_cpu_access, +0x38
 * mutex_create.
 *
 * Model image: 0x30-byte header, five counts, 0x14 or 0x28 bytes of further
 * header (the longer form when the chip id word is not 0), then the tables
 * buffer sizes, blobs (0x10 bytes each), layers (0x40 bytes each), input blob
 * ids and output blob ids, then the weights.
 *
 * Handle: +0 self pointer, +4 mutex, +8 model header (+0xc header_size, +0x10
 * network_size, +0x14 param_size, +0x24 chip id), +0x38 buffer count, +0x3c
 * blob count, +0x40 layer count, +0x44 input count, +0x48 output count,
 * +0x4c/+0x50/+0x54 input size, +0x74 buffer_size_all, +0x78 blob_info_all,
 * +0x7c layer_info_all, +0x80 input_blob_idx, +0x84 output_blob_idx, +0x88
 * hw_feature_buffer {virtual address, physical address, size, fd}, +0x8c
 * hw_buffer_addr, +0x90 sw_buffer_addr, +0x94 hw_input_addr, +0x98
 * hw_output_addr, +0x9c sw_input_addr, +0xa0 sw_output_addr, +0xa4
 * hw_param_buffer (as +0x88), +0xa8 hw_kernel_addr, +0xac
 * hw_other_kernel_addr, +0xb0 sw_kernel_addr, +0xb4 sw_other_kernel_addr, +0xb8
 * layer_info_ext_all, +0xbc input and +0x2a0 output blob vector (count, then
 * 0x28-byte blobs), +0x484 number of entries in +0x488
 * receive_frame_layer_idx_all and +0x48c receive_frame_layer_input_idx, +0x490
 * number of cpu groups, +0x494 cpu_start_idx_all, +0x498 cpu_end_idx_all,
 * +0x49c reg_group_per_layer, +0x4a0 p_net_reg_value, +0x4a4
 * p_net_reg_IsInputAddr, +0x4a8 register block count, +0x4ac/+0x4b0 input frame
 * address, +0x4c8 job list.
 *
 * Blob: +2 w, +4 h, +6 ch, +8 buffer id, +0xa kind, +0xe quantisation shift.
 * Layer: +2 op type, +4 input count, +6 output count, +8 s16 input ids[8],
 * +0x18 s16 output ids[8], +0x28 op parameters. For a convolution (type 0):
 * +0x28 conv_mode, +0x29 conv_kw, +0x2a conv_kch, +0x2c conv_kn, +0x30 kernel
 * size, +0x35..+0x38 left, right, top and bottom padding, +0x3a has_pool.
 * Job (node_bpp, 0x1c bytes): {bpp_instruction_buf, bpp_respose_buf,
 * instruction size, response size, block count, group, next}.
 *
 * Suspected vendor bugs, kept as they are:
 * - when a get_reg_info_*() call fails, the function returns -1 without
 *   destroying the handle, so all its memory leaks;
 * - ctx is not checked for NULL, and no count of the model file is checked. More
 *   than 12 input or output blobs overrun their vector, and a model without
 *   layers makes last_layer wrap;
 * - the cpu groups assume that layer 0 is a cpu layer. If it is not, and the
 *   first cpu layer is layer 2 or later, cpu_end_idx_all gets fewer entries
 *   than the group count and its last one stays uninitialised.
 *
 * Uncertain: the header words from +0x58, blob kind 1 (taken to be a received
 * frame, from the array names), the 0x10000 flag in the scale of an output blob,
 * the meaning of the BPP instruction words (0x4, 0x40008, 0x10000, 1), and the 0
 * passed to the mutex callback. The stock code passes the layer records by
 * value; here they are plain words.
 */
int NNE_Create_CH_From_Model_Buffer(void *model_buffer, int *nne_net_handle)
{
	/* Register offsets, in the order the BPP engine writes them. */
	static const u32 reg_offset[12] = {
		0x00, 0x04, 0x08, 0x0c, 0x10, 0x14,
		0x18, 0x1c, 0x20, 0x24, 0x28, 0x00,
	};
	u8 *ctx = nne_handle;
	u8 *model = model_buffer;
	void (*log)(const char *fmt, ...);
	void *(*malloc_fn)(u32 size);
	void (*free_fn)(void *ptr);
	void *(*dma_malloc)(u32 size);
	void (*dma_free)(void *ptr);
	void (*begin_cpu_access)(u32 vir_addr, u32 size, u32 fd);
	void (*end_cpu_access)(u32 vir_addr, u32 size, u32 fd);
	void *(*mutex_create)(u32 arg);
	const char *err;
	u32 op[16];
	u32 ext[37];
	u8 *net_handle;
	u8 *blobs;
	u8 *layer;
	u8 *blob;
	u8 *device_all;
	u32 *feature_buffer;
	u32 *param_buffer;
	u32 *buffer_offset;
	u32 *weight_offset;
	u32 *vec;
	u32 *regs;
	u32 *job;
	u32 **job_link;
	u32 *instr;
	u32 *buf;
	u32 *p;
	u16 *reg_group;
	u16 *cpu_group_cnt;
	s16 *in_idx;
	s16 *out_idx;
	void *mutex;
	void *ptr;
	u32 chip_id;
	u32 buffer_cnt;
	u32 blob_cnt;
	u32 layer_cnt;
	u32 input_cnt;
	u32 output_cnt;
	u32 last_layer;
	u32 offset;
	u32 total;
	u32 size;
	u32 kernel_size;
	u32 other_size;
	u32 limit;
	u32 limit2;
	u32 lines;
	u32 rest;
	u32 cnt;
	u32 pos;
	u32 idx;
	u32 base;
	u32 done;
	u32 blocks;
	u32 words;
	u32 instr_total;
	u32 respose_total;
	u32 i;
	u16 op_type;
	u16 in_cnt;
	u16 out_cnt;
	u16 conv_kn;
	u16 groups;
	u16 ch;
	u16 max_ch;
	u16 w;
	u16 h;
	u16 last_cpu;
	u16 job_first;
	u16 job_last;
	int conv_size;
	int scale;
	int shift;
	int job_group;
	int group;
	int j;
	int k;
	int ret;

	log = *(void (**)(const char *, ...))(ctx + 0x08);
	malloc_fn = *(void *(**)(u32))(ctx + 0x0c);
	free_fn = *(void (**)(void *))(ctx + 0x10);
	dma_malloc = *(void *(**)(u32))(ctx + 0x1c);
	dma_free = *(void (**)(void *))(ctx + 0x20);
	begin_cpu_access = *(void (**)(u32, u32, u32))(ctx + 0x30);
	end_cpu_access = *(void (**)(u32, u32, u32))(ctx + 0x34);
	mutex_create = *(void *(**)(u32))(ctx + 0x38);

	net_handle = malloc_fn(0x4cc);
	if (!net_handle) {
		log("NNE_Create_CH_From_Model_Buffer:\t(net_handle == NULL)\n");
		return -2;
	}
	memset(net_handle, 0, 0x4cc);
	*(u8 **)net_handle = net_handle;

	mutex = mutex_create(0);
	*(void **)(net_handle + 4) = mutex;
	if (!mutex) {
		log("NNE_Create_CH_From_Model_Buffer:\ta(net_handle->pMutex == NULL)\n");
		free_fn(net_handle);
		return -1;
	}

	memcpy(net_handle + 8, model, 0x30);
	if (*(u32 *)(net_handle + 8) != 2) {
		log("NNE_Create_CH_From_Model_Buffer:\tmodel_parse_version!=%d\n",
		    2);
		ret = -8;
		goto fail;
	}

	chip_id = *(u32 *)(net_handle + 0x24);
	if (chip_id != 0 &&
	    NNE_Check_ChipID((chip_id >> 16) | (chip_id << 16)) == 0) {
		log("NNE_Create_CH_From_Model_Buffer: Model file is not compatible with this device!\n");
		ret = -1;
		goto fail;
	}

	buffer_cnt = *(u32 *)(model + 0x30);
	blob_cnt = *(u32 *)(model + 0x34);
	layer_cnt = *(u32 *)(model + 0x38);
	input_cnt = *(u32 *)(model + 0x3c);
	output_cnt = *(u32 *)(model + 0x40);
	*(u32 *)(net_handle + 0x38) = buffer_cnt;
	*(u32 *)(net_handle + 0x3c) = blob_cnt;
	*(u32 *)(net_handle + 0x40) = layer_cnt;
	*(u32 *)(net_handle + 0x44) = input_cnt;
	*(u32 *)(net_handle + 0x48) = output_cnt;
	if (chip_id == 0) {
		memcpy(net_handle + 0x4c, model + 0x44, 0x14);
		offset = 0x58;
	} else {
		memcpy(net_handle + 0x4c, model + 0x44, 0x28);
		offset = 0x6c;
	}

	size = buffer_cnt * 4;
	ptr = malloc_fn(size);
	*(void **)(net_handle + 0x74) = ptr;
	if (!ptr) {
		log("NNE_Create_CH_From_Model_Buffer:\t(net_handle->buffer_size_all == NULL).\n");
		ret = -2;
		goto fail;
	}
	memcpy(ptr, model + offset, size);
	offset += size;

	size = blob_cnt * 0x10;
	ptr = malloc_fn(size);
	*(void **)(net_handle + 0x78) = ptr;
	if (!ptr) {
		log("NNE_Create_CH_From_Model_Buffer:\t(net_handle->blob_info_all == NULL).\n");
		ret = -2;
		goto fail;
	}
	memcpy(ptr, model + offset, size);
	offset += size;

	size = layer_cnt * 0x40;
	ptr = malloc_fn(size);
	*(void **)(net_handle + 0x7c) = ptr;
	if (!ptr) {
		log("NNE_Create_CH_From_Model_Buffer:\t(net_handle->layer_info_all == NULL).\n");
		ret = -2;
		goto fail;
	}
	memcpy(ptr, model + offset, size);
	offset += size;

	size = input_cnt * 4;
	ptr = malloc_fn(size);
	*(void **)(net_handle + 0x80) = ptr;
	if (!ptr) {
		log("NNE_Create_CH_From_Model_Buffer:\t(net_handle->input_blob_idx != NULL).\n");
		ret = -2;
		goto fail;
	}
	memcpy(ptr, model + offset, size);
	offset += size;

	size = output_cnt * 4;
	ptr = malloc_fn(size);
	*(void **)(net_handle + 0x84) = ptr;
	if (!ptr) {
		log("NNE_Create_CH_From_Model_Buffer:\t(net_handle->output_blob_idx != NULL).\n");
		ret = -2;
		goto fail;
	}
	memcpy(ptr, model + offset, size);
	offset += size;

	if (offset != *(u32 *)(net_handle + 0xc) + *(u32 *)(net_handle + 0x10)) {
		log("NNE_Create_CH_From_Model_Buffer:\t(offset != (net_handle->model_header.header_size + net_handle->model_header.network_size)).\n");
		ret = -1;
		goto fail;
	}

	/* offsets of the feature buffers, each size rounded up to 4 */
	size = buffer_cnt * 4;
	buffer_offset = malloc_fn(size);
	if (!buffer_offset) {
		log("NNE_Create_CH_From_Model_Buffer:\t(buffer_offset == NULL)\n");
		ret = -1;
		goto fail;
	}
	total = 0;
	for (i = 0; i != buffer_cnt; i++) {
		buffer_offset[i] = total;
		total += ALIGN((*(u32 **)(net_handle + 0x74))[i], 4);
	}
	feature_buffer = dma_malloc(total);
	*(u32 **)(net_handle + 0x88) = feature_buffer;
	if (!feature_buffer) {
		log("NNE_Create_CH_From_Model_Buffer:\t(net_handle->hw_feature_buffer == NULL).\n");
		free_fn(buffer_offset);
		ret = -1;
		goto fail;
	}
	memset((void *)feature_buffer[0], 0, total);
	ptr = malloc_fn(size);
	*(void **)(net_handle + 0x8c) = ptr;
	if (!ptr) {
		log("NNE_Create_CH_From_Model_Buffer:\t(net_handle->hw_buffer_addr == NULL).\n");
		free_fn(buffer_offset);
		ret = -1;
		goto fail;
	}
	ptr = malloc_fn(size);
	*(void **)(net_handle + 0x90) = ptr;
	if (!ptr) {
		log("NNE_Create_CH_From_Model_Buffer:\t(net_handle->sw_buffer_addr == NULL).\n");
		free_fn(buffer_offset);
		ret = -1;
		goto fail;
	}
	for (i = 0; i != buffer_cnt; i++) {
		(*(u32 **)(net_handle + 0x8c))[i] =
			feature_buffer[1] + buffer_offset[i];
		(*(u32 **)(net_handle + 0x90))[i] =
			feature_buffer[0] + buffer_offset[i];
	}
	free_fn(buffer_offset);

	/* eight input and eight output addresses per layer */
	size = layer_cnt * 0x20;
	ptr = malloc_fn(size);
	*(void **)(net_handle + 0x94) = ptr;
	if (!ptr) {
		log("NNE_Create_CH_From_Model_Buffer:\t(net_handle->hw_input_addr == NULL).\n");
		ret = -2;
		goto fail;
	}
	memset(ptr, 0, size);
	ptr = malloc_fn(size);
	*(void **)(net_handle + 0x98) = ptr;
	if (!ptr) {
		log("NNE_Create_CH_From_Model_Buffer:\t(net_handle->hw_output_addr == NULL).\n");
		ret = -2;
		goto fail;
	}
	memset(ptr, 0, size);
	ptr = malloc_fn(size);
	*(void **)(net_handle + 0x9c) = ptr;
	if (!ptr) {
		log("NNE_Create_CH_From_Model_Buffer:\t(net_handle->sw_input_addr == NULL).\n");
		ret = -2;
		goto fail;
	}
	memset(ptr, 0, size);
	ptr = malloc_fn(size);
	*(void **)(net_handle + 0xa0) = ptr;
	if (!ptr) {
		log("NNE_Create_CH_From_Model_Buffer:\t(net_handle->sw_output_addr == NULL).\n");
		ret = -2;
		goto fail;
	}
	memset(ptr, 0, size);

	blobs = *(u8 **)(net_handle + 0x78);
	for (i = 0; i != layer_cnt; i++) {
		layer = *(u8 **)(net_handle + 0x7c) + i * 0x40;
		in_cnt = *(u16 *)(layer + 4);
		out_cnt = *(u16 *)(layer + 6);
		in_idx = (s16 *)(layer + 8);
		out_idx = (s16 *)(layer + 0x18);
		for (j = 0; j < in_cnt; j++) {
			idx = *(u16 *)(blobs + in_idx[j] * 0x10 + 8);
			(*(u32 **)(net_handle + 0x94))[i * 8 + j] =
				(*(u32 **)(net_handle + 0x8c))[idx];
			(*(u32 **)(net_handle + 0x9c))[i * 8 + j] =
				(*(u32 **)(net_handle + 0x90))[idx];
		}
		for (j = 0; j < out_cnt; j++) {
			idx = *(u16 *)(blobs + out_idx[j] * 0x10 + 8);
			(*(u32 **)(net_handle + 0x98))[i * 8 + j] =
				(*(u32 **)(net_handle + 0x8c))[idx];
			(*(u32 **)(net_handle + 0xa0))[i * 8 + j] =
				(*(u32 **)(net_handle + 0x90))[idx];
		}
	}

	size = layer_cnt * 4;
	ptr = malloc_fn(size);
	*(void **)(net_handle + 0xa8) = ptr;
	if (!ptr) {
		log("NNE_Create_CH_From_Model_Buffer:\t(net_handle->hw_kernel_addr == NULL).\n");
		ret = -2;
		goto fail;
	}
	ptr = malloc_fn(size);
	*(void **)(net_handle + 0xac) = ptr;
	if (!ptr) {
		log("NNE_Create_CH_From_Model_Buffer:\t(net_handle->hw_other_kernel_addr == NULL).\n");
		ret = -2;
		goto fail;
	}
	ptr = malloc_fn(size);
	*(void **)(net_handle + 0xb0) = ptr;
	if (!ptr) {
		log("NNE_Create_CH_From_Model_Buffer:\t(net_handle->sw_kernel_addr == NULL).\n");
		ret = -2;
		goto fail;
	}
	ptr = malloc_fn(size);
	*(void **)(net_handle + 0xb4) = ptr;
	if (!ptr) {
		log("NNE_Create_CH_From_Model_Buffer:\t(net_handle->sw_other_kernel_addr == NULL).\n");
		ret = -2;
		goto fail;
	}

	/* per layer: offset of the kernels, offset of the other kernel parameters */
	weight_offset = malloc_fn(layer_cnt * 8);
	if (!weight_offset) {
		log("NNE_Create_CH_From_Model_Buffer:\t(weight_offset == NULL).\n");
		ret = -2;
		goto fail;
	}
	total = 0;
	for (i = 0; i != layer_cnt; i++) {
		layer = *(u8 **)(net_handle + 0x7c) + i * 0x40;
		op_type = *(u16 *)(layer + 2);
		in_cnt = *(u16 *)(layer + 4);
		out_cnt = *(u16 *)(layer + 6);
		in_idx = (s16 *)(layer + 8);
		out_idx = (s16 *)(layer + 0x18);

		switch (op_type) {
		case 0:
			/* signed: a negative size is not rounded */
			conv_size = *(int *)(layer + 0x30);
			if (conv_size % 4 > 0)
				conv_size = (conv_size / 4 + 1) * 4;
			kernel_size = conv_size;
			other_size = ALIGN(*(u16 *)(layer + 0x2c) * 9, 4);
			break;
		case 7:
			max_ch = *(u16 *)(blobs + in_idx[0] * 0x10 + 6);
			for (j = 1; j < in_cnt; j++) {
				ch = *(u16 *)(blobs + in_idx[j] * 0x10 + 6);
				if (max_ch < ch)
					max_ch = ch;
			}
			kernel_size = ALIGN((u32)max_ch, 4);
			other_size = ALIGN((u32)max_ch * 9, 4);
			break;
		case 9:
			ch = *(u16 *)(blobs + in_idx[0] * 0x10 + 6);
			kernel_size = ALIGN((u32)ch, 4);
			other_size = ALIGN((u32)ch * 9, 4);
			break;
		case 14:
			ch = *(u16 *)(blobs + in_idx[0] * 0x10 + 6);
			cnt = __aeabi_idiv(ch, out_cnt) + NNE_SREM(ch, out_cnt);
			kernel_size = ALIGN(cnt, 4);
			other_size = ALIGN(cnt * 9, 4);
			break;
		case 16:
			max_ch = *(u16 *)(blobs + out_idx[0] * 0x10 + 6);
			for (j = 1; j < out_cnt; j++) {
				ch = *(u16 *)(blobs + out_idx[j] * 0x10 + 6);
				if (max_ch < ch)
					max_ch = ch;
			}
			kernel_size = ALIGN((u32)max_ch, 4);
			other_size = ALIGN((u32)max_ch * 9, 4);
			break;
		case 18:
		case 20:
			kernel_size = 4;
			other_size = 12;
			break;
		default:
			kernel_size = 0;
			other_size = 0;
			break;
		}
		weight_offset[i * 2] = total;
		weight_offset[i * 2 + 1] = total + kernel_size;
		total += kernel_size + other_size;
	}

	if (*(u32 *)(net_handle + 0x14) != total) {
		log("NNE_Create_CH_From_Model_Buffer: (total_size != model_header.param_size)\n");
		free_fn(weight_offset);
		ret = -8;
		goto fail;
	}
	param_buffer = dma_malloc(total);
	*(u32 **)(net_handle + 0xa4) = param_buffer;
	if (!param_buffer) {
		log("NNE_Create_CH_From_Model_Buffer:\t(net_handle->hw_param_buffer == NULL).\n");
		free_fn(weight_offset);
		ret = -3;
		goto fail;
	}
	memcpy((void *)param_buffer[0],
	       model + *(u32 *)(net_handle + 0xc) + *(u32 *)(net_handle + 0x10),
	       *(u32 *)(net_handle + 0x14));
	for (i = 0; i != layer_cnt; i++) {
		(*(u32 **)(net_handle + 0xa8))[i] =
			param_buffer[1] + weight_offset[i * 2];
		(*(u32 **)(net_handle + 0xac))[i] =
			param_buffer[1] + weight_offset[i * 2 + 1];
		(*(u32 **)(net_handle + 0xb0))[i] =
			param_buffer[0] + weight_offset[i * 2];
		(*(u32 **)(net_handle + 0xb4))[i] =
			param_buffer[0] + weight_offset[i * 2 + 1];
	}
	free_fn(weight_offset);

	/* input blob vector */
	cnt = *(u32 *)(net_handle + 0x44);
	*(u32 *)(net_handle + 0xbc) = cnt;
	vec = (u32 *)(net_handle + 0xc0);
	for (i = 0; i != cnt; i++) {
		blob = blobs + (*(u32 **)(net_handle + 0x80))[i] * 0x10;
		idx = *(u16 *)(blob + 8);
		vec[0] = (*(u32 **)(net_handle + 0x90))[idx];
		vec[1] = (*(u32 **)(net_handle + 0x8c))[idx];
		vec[2] = *(u32 *)(net_handle + 0x4c) *
			 *(u32 *)(net_handle + 0x50) *
			 *(u32 *)(net_handle + 0x54);
		vec[3] = *(u32 *)(net_handle + 0x4c);
		vec[4] = *(u32 *)(net_handle + 0x50);
		vec[5] = *(u32 *)(net_handle + 0x54);
		vec[6] = 1;
		vec[7] = 0;
		vec[8] = 2;
		vec[9] = 0;
		vec += 10;
	}

	/* output blob vector, in the feature memory itself */
	cnt = *(u32 *)(net_handle + 0x48);
	*(u32 *)(net_handle + 0x2a0) = cnt;
	vec = (u32 *)(net_handle + 0x2a4);
	for (i = 0; i != cnt; i++) {
		blob = blobs + (*(u32 **)(net_handle + 0x84))[i] * 0x10;
		w = *(u16 *)(blob + 2);
		h = *(u16 *)(blob + 4);
		ch = *(u16 *)(blob + 6);
		idx = *(u16 *)(blob + 8);
		shift = *(s16 *)(blob + 0xe);
		if (shift < 0)
			scale = (1 << -shift) + 0x10000;
		else
			scale = 1 << shift;
		vec[0] = (*(u32 **)(net_handle + 0x90))[idx];
		vec[1] = (*(u32 **)(net_handle + 0x8c))[idx];
		vec[2] = (u32)w * h * ch;
		vec[3] = w;
		vec[4] = h;
		vec[5] = ch;
		vec[6] = scale;
		vec[7] = 1;
		vec[8] = 2;
		vec[9] = 0;
		vec += 10;
	}

	ret = nne_check_user_input_info(ctx, net_handle);
	if (ret < 0) {
		log("set_my_info_all: nne_check_user_input_info() error.\n");
		goto fail;
	}

	/* conv_mode 1 becomes 0 for an input of at most 5 lines */
	for (i = 0; i < *(u32 *)(net_handle + 0x40); i++) {
		layer = *(u8 **)(net_handle + 0x7c) + i * 0x40;
		if (*(u16 *)(layer + 2) != 0)
			continue;
		blob = *(u8 **)(net_handle + 0x78) + *(s16 *)(layer + 8) * 0x10;
		if (*(u16 *)(blob + 4) <= 5 && layer[0x28] == 1)
			layer[0x28] = 0;
	}

	ptr = malloc_fn(layer_cnt * 0x94);
	*(void **)(net_handle + 0xb8) = ptr;
	if (!ptr) {
		log("NNE_Create_CH_From_Model_Buffer:\t(net_handle->layer_info_ext_all == NULL).\n");
		ret = -2;
		goto fail;
	}
	ret = nne_set_layer_info_ext_all(ctx, net_handle);
	if (ret < 0) {
		log("NNE_Create_CH_From_Model_Buffer:\tnne_set_layer_info_ext_all error.\n");
		goto fail;
	}

	/* the layer inputs that take a received frame */
	cnt = 0;
	for (i = 0; i < *(u32 *)(net_handle + 0x40); i++) {
		layer = *(u8 **)(net_handle + 0x7c) + i * 0x40;
		in_idx = (s16 *)(layer + 8);
		for (j = 0; j < *(u16 *)(layer + 4); j++) {
			blob = *(u8 **)(net_handle + 0x78) + in_idx[j] * 0x10;
			if (*(u16 *)(blob + 0xa) == 1)
				cnt++;
		}
	}
	*(u32 *)(net_handle + 0x484) = cnt;
	ptr = malloc_fn(cnt * 4);
	*(void **)(net_handle + 0x488) = ptr;
	if (!ptr) {
		log("NNE_Create_CH_From_Model_Buffer:\t(net_handle->receive_frame_layer_idx_all == NULL)\n");
		ret = -2;
		goto fail;
	}
	ptr = malloc_fn(cnt * 4);
	*(void **)(net_handle + 0x48c) = ptr;
	if (!ptr) {
		log("NNE_Create_CH_From_Model_Buffer:\t(net_handle->receive_frame_layer_input_idx == NULL)\n");
		ret = -2;
		goto fail;
	}
	cnt = 0;
	for (i = 0; i < *(u32 *)(net_handle + 0x40); i++) {
		layer = *(u8 **)(net_handle + 0x7c) + i * 0x40;
		in_idx = (s16 *)(layer + 8);
		for (j = 0; j < *(u16 *)(layer + 4); j++) {
			blob = *(u8 **)(net_handle + 0x78) + in_idx[j] * 0x10;
			if (*(u16 *)(blob + 0xa) == 1) {
				(*(u32 **)(net_handle + 0x488))[cnt] = i;
				(*(u32 **)(net_handle + 0x48c))[cnt] = j;
				cnt++;
			}
		}
	}

	/* the first blob of kind 1 holds the input frame */
	for (i = 0; i != *(u32 *)(net_handle + 0x3c); i++) {
		blob = *(u8 **)(net_handle + 0x78) + i * 0x10;
		if (*(u16 *)(blob + 0xa) == 1) {
			idx = *(u16 *)(blob + 8);
			*(u32 *)(net_handle + 0x4ac) =
				(*(u32 **)(net_handle + 0x8c))[idx];
			*(u32 *)(net_handle + 0x4b0) =
				*(u32 *)(net_handle + 0x4ac);
			break;
		}
	}

	/* 1 for a layer that runs on the cpu */
	device_all = malloc_fn(layer_cnt);
	if (!device_all) {
		log("NNE_Create_CH_From_Model_Buffer:\t(device_all == NULL)\n");
		ret = -2;
		goto fail;
	}
	for (i = 0; i != layer_cnt; i++) {
		layer = *(u8 **)(net_handle + 0x7c) + i * 0x40;
		switch (*(u16 *)(layer + 2)) {
		case 1:
		case 2:
		case 3:
		case 4:
		case 5:
		case 6:
		case 8:
		case 10:
		case 12:
		case 15:
		case 17:
		case 19:
		case 21:
		case 22:
		case 23:
			device_all[i] = 1;
			break;
		default:
			device_all[i] = 0;
			break;
		}
	}

	/* group 0 always starts at layer 0; runs of cpu layers give the others */
	last_layer = layer_cnt - 1;
	cpu_group_cnt = (u16 *)(net_handle + 0x490);
	*cpu_group_cnt = 1;
	for (i = 1; i < last_layer; i++) {
		if (device_all[i] == 0 && device_all[i + 1] == 1)
			(*cpu_group_cnt)++;
	}
	ptr = malloc_fn(*cpu_group_cnt * 2);
	*(void **)(net_handle + 0x494) = ptr;
	if (!ptr) {
		log("NNE_Create_CH_From_Model_Buffer:\t(net_handle->cpu_start_idx_all == NULL)\n");
		free_fn(device_all);
		ret = -2;
		goto fail;
	}
	ptr = malloc_fn(*cpu_group_cnt * 2);
	*(void **)(net_handle + 0x498) = ptr;
	if (!ptr) {
		log("NNE_Create_CH_From_Model_Buffer:\t(net_handle->cpu_end_idx_all == NULL)\n");
		free_fn(device_all);
		ret = -2;
		goto fail;
	}

	(*(u16 **)(net_handle + 0x494))[0] = 0;
	cnt = 1;
	for (i = 1; i < last_layer; i++) {
		if (device_all[i] == 0 && device_all[i + 1] == 1)
			(*(u16 **)(net_handle + 0x494))[cnt++] = i + 1;
	}
	cnt = 0;
	for (i = 0; i < last_layer; i++) {
		if (device_all[i] == 1 && device_all[i + 1] == 0)
			(*(u16 **)(net_handle + 0x498))[cnt++] = i;
	}
	if (device_all[last_layer] == 1)
		(*(u16 **)(net_handle + 0x498))[cnt] = last_layer;
	free_fn(device_all);

	/* number of register blocks each layer needs */
	reg_group = malloc_fn(layer_cnt * 2);
	*(u16 **)(net_handle + 0x49c) = reg_group;
	if (!reg_group) {
		log("NNE_Create_CH_From_Model_Buffer:\t(net_handle->reg_group_per_layer == NULL)\n");
		ret = -2;
		goto fail;
	}
	blobs = *(u8 **)(net_handle + 0x78);
	for (i = 0; i != layer_cnt; i++) {
		layer = *(u8 **)(net_handle + 0x7c) + i * 0x40;
		op_type = *(u16 *)(layer + 2);
		in_cnt = *(u16 *)(layer + 4);
		out_cnt = *(u16 *)(layer + 6);
		in_idx = (s16 *)(layer + 8);
		out_idx = (s16 *)(layer + 0x18);
		blob = blobs + in_idx[0] * 0x10;

		switch (op_type) {
		case 0:
			conv_kn = *(u16 *)(layer + 0x2c);
			if (layer[0x28] == 0) {
				groups = conv_kn / 512;
				rest = conv_kn % 512;
			} else if (layer[0x28] == 1) {
				/* w + conv_pad_left */
				w = *(u16 *)(blob + 2) + layer[0x35];
				h = *(u16 *)(blob + 4);
				limit2 = get_max_kernel_m_table2(*(u16 *)(layer + 0x2a));
				limit = get_max_kernel_m_table3(w);
				if (limit2 < limit)
					limit = limit2;
				if (layer[0x29] == 1 && layer[0x35] == 0 &&
				    layer[0x36] == 0 && layer[0x37] == 0 &&
				    layer[0x38] == 0 && layer[0x3a] == 0 &&
				    conv_kn > limit && conv_kn <= 512) {
					/* conv_mode 0 blocks of 5 lines */
					groups = h / 5;
					rest = h % 5;
				} else {
					groups = __aeabi_uidiv(conv_kn, limit);
					rest = NNE_UREM(conv_kn, limit);
				}
			} else {
				w = *(u16 *)(blob + 2) + layer[0x35];
				ch = *(u16 *)(blob + 6);
				limit = get_max_img_ch_table1(w);
				groups = __aeabi_uidiv(ch, limit);
				rest = NNE_UREM(ch, limit);
			}
			reg_group[i] = groups;
			if (rest != 0)
				reg_group[i]++;
			break;
		case 7:
			blob = blobs + out_idx[0] * 0x10;
			limit = get_max_img_ch_table1(*(u16 *)(blob + 2));
			reg_group[i] = 0;
			for (j = 0; j < in_cnt; j++) {
				ch = *(u16 *)(blobs + in_idx[j] * 0x10 + 6);
				reg_group[i] += __aeabi_uidiv(ch, limit);
				if (NNE_UREM(ch, limit) != 0)
					reg_group[i]++;
			}
			break;
		case 20:
			reg_group[i] = 0;
			for (j = 0; j < in_cnt; j++) {
				blob = blobs + in_idx[j] * 0x10;
				lines = (u32)*(u16 *)(blob + 4) *
					*(u16 *)(blob + 6);
				reg_group[i] += lines / 2048;
				if (lines % 2048 != 0)
					reg_group[i]++;
			}
			break;
		case 16:
			limit = get_max_img_ch_table1(*(u16 *)(blob + 2));
			reg_group[i] = 0;
			for (j = 0; j < out_cnt; j++) {
				ch = *(u16 *)(blobs + out_idx[j] * 0x10 + 6);
				reg_group[i] += __aeabi_uidiv(ch, limit);
				if (NNE_UREM(ch, limit) != 0)
					reg_group[i]++;
			}
			break;
		case 18:
			/* 0 for no outputs or for more than 2048 */
			limit = out_cnt * __aeabi_idiv(2048, out_cnt);
			lines = (u32)*(u16 *)(blob + 4) * *(u16 *)(blob + 6);
			groups = __aeabi_uidiv(lines, limit);
			if (NNE_UREM(lines, limit) != 0)
				groups++;
			reg_group[i] = groups * out_cnt;
			break;
		case 9:
			ch = *(u16 *)(blob + 6);
			limit = get_max_img_ch_table1(*(u16 *)(blob + 2));
			groups = __aeabi_uidiv(ch, limit);
			if (NNE_UREM(ch, limit) != 0)
				groups++;
			reg_group[i] = groups * 2;
			break;
		case 14:
			reg_group[i] = in_cnt * out_cnt;
			break;
		default:
			reg_group[i] = 0;
			break;
		}
	}

	/* nne_interrupt_reg_init(): register blocks, 0x28 bytes each */
	total = 0;
	for (i = 0; i != *(u32 *)(net_handle + 0x40); i++)
		total += reg_group[i];
	*(u32 *)(net_handle + 0x4a8) = total;
	ptr = malloc_fn(total * 0x28);
	*(void **)(net_handle + 0x4a0) = ptr;
	if (!ptr) {
		log("nne_interrupt_reg_init: (net_handle->p_net_reg_value == NULL)\n");
		ret = -2;
		goto fail;
	}
	ptr = malloc_fn(total);
	*(void **)(net_handle + 0x4a4) = ptr;
	if (!ptr) {
		log("nne_interrupt_reg_init: (net_handle->p_net_reg_IsInputAddr == NULL)\n");
		ret = -2;
		goto fail;
	}
	memset(ptr, 0, total);

	/* mark the blocks of the layers that read the input frame */
	pos = 0;
	for (i = 0; i < *(u32 *)(net_handle + 0x40); i++) {
		cnt = reg_group[i];
		for (j = 0; j < *(int *)(net_handle + 0x484); j++) {
			if ((*(u32 **)(net_handle + 0x488))[j] != i)
				continue;
			for (k = 0; k < (int)cnt; k++)
				(*(u8 **)(net_handle + 0x4a4))[pos + k] = 1;
		}
		pos += cnt;
	}

	regs = *(u32 **)(net_handle + 0x4a0);
	for (i = 0; i < *(u32 *)(net_handle + 0x40); i++) {
		layer = *(u8 **)(net_handle + 0x7c) + i * 0x40;
		memcpy(op, layer, 0x40);
		memcpy(ext, *(u8 **)(net_handle + 0xb8) + i * 0x94, 0x94);

		switch (*(u16 *)(layer + 2)) {
		case 0:
			if (layer[0x28] == 0) {
				ret = get_reg_info_mode_0(NNE_LAYER_ARGS, regs);
				err = "nne_interrupt_reg_init:get_reg_info_mode_0 return error\n";
				break;
			}
			if (layer[0x28] != 1) {
				ret = get_reg_info_mode_2(NNE_LAYER_ARGS, regs);
				err = "nne_interrupt_reg_init:get_reg_info_mode_2 return error\n";
				break;
			}
			conv_kn = *(u16 *)(layer + 0x2c);
			blob = *(u8 **)(net_handle + 0x78) +
			       *(s16 *)(layer + 8) * 0x10;
			w = *(u16 *)(blob + 2) + layer[0x35];
			limit2 = get_max_kernel_m_table2(*(u16 *)(layer + 0x2a));
			limit = get_max_kernel_m_table3(w);
			if (limit2 < limit)
				limit = limit2;
			/* 1x1 kernel, no padding, no pooling, several passes */
			if (layer[0x29] == 1 && layer[0x35] == 0 &&
			    layer[0x36] == 0 && layer[0x37] == 0 &&
			    layer[0x38] == 0 && layer[0x3a] == 0 &&
			    conv_kn > limit && conv_kn <= 512) {
				ret = get_reg_info_mode_1_opt(NNE_LAYER_ARGS, regs);
				err = "nne_interrupt_reg_init:get_reg_info_mode_1_opt return error\n";
				break;
			}
			ret = get_reg_info_mode_1(NNE_LAYER_ARGS, regs);
			err = "nne_interrupt_reg_init:get_reg_info_mode_1 return error\n";
			break;
		case 7:
			ret = get_reg_info_concat_c(NNE_LAYER_ARGS, regs);
			err = "nne_interrupt_reg_init:get_reg_info_concat_c return error\n";
			break;
		case 20:
			ret = get_reg_info_concat_w(NNE_LAYER_ARGS, regs);
			err = "nne_interrupt_reg_init:get_reg_info_concat_w return error\n";
			break;
		case 16:
			ret = get_reg_info_split_c(NNE_LAYER_ARGS, regs);
			err = "nne_interrupt_reg_init:get_reg_info_split_c return error\n";
			break;
		case 18:
			ret = get_reg_info_split_w(NNE_LAYER_ARGS, regs);
			err = "nne_interrupt_reg_init:get_reg_info_split_w return error\n";
			break;
		case 9:
			ret = get_reg_info_resize_h(NNE_LAYER_ARGS, regs);
			err = "nne_interrupt_reg_init:get_reg_info_resize_h return error\n";
			break;
		case 14:
			ret = get_reg_info_build_concat_group(NNE_LAYER_ARGS, regs);
			err = "nne_interrupt_reg_init:get_reg_info_build_concat_group return error\n";
			break;
		default:
			/* a cpu layer: no register blocks */
			continue;
		}
		if (ret != 0) {
			log(err);
			nne_interrupt_reg_deinit(ctx, net_handle);
			return -1;
		}
		regs += reg_group[i] * 10;
	}

	/*
	 * Jobs: the register blocks of the layers between two cpu groups, at
	 * most 0x249 blocks in each.
	 */
	job_link = (u32 **)(net_handle + 0x4c8);
	*job_link = NULL;
	base = 0;
	job_group = 0;
	for (group = 0; group < *cpu_group_cnt; group++) {
		last_cpu = (*(u16 **)(net_handle + 0x498))[group];
		if (group < *cpu_group_cnt - 1) {
			job_last = (*(u16 **)(net_handle + 0x494))[group + 1] - 1;
		} else {
			if (last_cpu >= *(u32 *)(net_handle + 0x40) - 1)
				break;
			job_last = *(u32 *)(net_handle + 0x40) - 1;
		}
		job_first = last_cpu + 1;

		total = 0;
		for (j = job_first; j <= job_last; j++)
			total += reg_group[j];
		if (total == 0)
			continue;

		done = 0;
		do {
			blocks = total - done;
			if (blocks >= 0x249)
				blocks = 0x249;

			job = malloc_fn(0x1c);
			if (!job) {
				log("NNE_Create_CH_From_Model_Buffer: Failed to allocate node_bpp\n");
				ret = -2;
				goto fail;
			}
			memset(job, 0, 0x1c);
			job[2] = (blocks * 28 + 2) * 4;
			job[3] = blocks * 8;
			job[4] = blocks;
			job[5] = job_group;
			job[0] = (u32)dma_malloc(job[2]);
			if (!job[0]) {
				log("NNE_Create_CH_From_Model_Buffer: Failed to allocate bpp_instruction_buf\n");
				free_fn(job);
				ret = -3;
				goto fail;
			}
			job[1] = (u32)dma_malloc(job[3]);
			if (!job[1]) {
				log("NNE_Create_CH_From_Model_Buffer: Failed to allocate bpp_respose_buf\n");
				dma_free((void *)job[0]);
				free_fn(job);
				ret = -3;
				goto fail;
			}
			*job_link = job;
			job_link = (u32 **)&job[6];

			words = job[2] / 4;
			instr = malloc_fn(words * 4);
			if (!instr) {
				log("NNE_Create_CH_From_Model_Buffer: (reg_value_all == NULL)\n");
				ret = -1;
				goto fail;
			}
			instr[0] = 0;
			p = instr + 1;
			for (i = base + done; i != base + done + blocks; i++) {
				u32 *reg = *(u32 **)(net_handle + 0x4a0) + i * 10;
				u32 value[12];

				value[0] = reg[0];
				value[1] = 0;
				value[2] = reg[1];
				value[3] = reg[2];
				value[4] = reg[3];
				value[5] = reg[4];
				value[6] = reg[5];
				value[7] = reg[6];
				value[8] = reg[7];
				value[9] = reg[8];
				value[10] = 0x3ff00;
				value[11] = reg[9];
				for (k = 0; k != 12; k++) {
					p[k * 2] = reg_offset[k] << 16 | 4;
					p[k * 2 + 1] = value[k];
				}
				p[24] = 0x40008;
				p[25] = 0x10000;
				p[26] = 0x10000;
				/* the number of the block, from 1 */
				p[27] = 0xffff0000 | (u16)(i + 1);
				p += 28;
			}
			cnt = blocks * 28 + 1;
			if (job[2] & 7)
				instr[cnt++] = 0;
			instr[cnt++] = 1;
			if (cnt != words) {
				/* the message names another function */
				log("h322d_bpp_process: (cnt!=instruction_num) for node %p\n",
				    job);
				free_fn(instr);
				ret = -1;
				goto fail;
			}

			buf = (u32 *)job[0];
			begin_cpu_access(buf[0], buf[2], buf[3]);
			memcpy((void *)buf[0], instr, words * 4);
			end_cpu_access(buf[0], buf[2], buf[3]);
			free_fn(instr);
			done += blocks;
		} while (done < total);
		job_group++;
		base += total;
	}

	*nne_net_handle = (int)net_handle;

	instr_total = 0;
	respose_total = 0;
	for (job = *(u32 **)(net_handle + 0x4c8); job; job = (u32 *)job[6]) {
		instr_total += job[2];
		respose_total += job[3];
	}
	log("net_handle->hw_feature_buffer->size=%d\n",
	    (*(u32 **)(net_handle + 0x88))[2]);
	log("net_handle->hw_param_buffer->size=%d\n",
	    (*(u32 **)(net_handle + 0xa4))[2]);
	log("total bpp_instruction_buf->size=%d\n", instr_total);
	log("total bpp_respose_buf->size=%d\n", respose_total);
	return 0;

fail:
	NNE_Destroy_CH(net_handle);
	return ret;
}

#undef NNE_LAYER_ARGS

int NNE_Create_CH(char *model_file, int size, int *nne_net_handle, int *ch_id)
{
	u8 *handle = nne_handle;
	void (*log)(const char *fmt, ...);
	void *(*malloc_fn)(u32 size);
	void (*free_fn)(void *ptr);
	void (*mutex_lock)(void *mutex);
	void (*mutex_unlock)(void *mutex);
	void *stream;
	void *model_buffer;
	long buffer_size;
	size_t read_len;
	int ret;

	if (!handle || handle != *(u8 **)handle)
		return -6;

	log = *(void (**)(const char *, ...))(handle + 8);
	if (!model_file) {
		log("NNE_Create_CH:\t(model_file == NULL).\n");
		return -6;
	}
	if (*nne_net_handle != 0) {
		log("NNE_Create_CH:\t(*nne_net_handle != NULL).\n");
		return -7;
	}

	if (size != 0) {
		if (size < 1) {
			log("NNE_Create_CH:\tsize error!\n");
			return -9;
		}
		ret = NNE_Create_CH_From_Model_Buffer(model_file, nne_net_handle);
		if (ret != 0) {
			log("NNE_Create_CH:\tNNE_Create_CH_From_Model_Buffer error!\n");
			return -2;
		}
	} else {
		/* the module's fopen() is a stub, so this path always fails */
		stream = fopen(model_file, "rb");
		if (!stream) {
			log("NNE_Create_CH:\tfail to open %s\n", model_file);
			return -4;
		}
		fseek(stream, 0, 2);
		buffer_size = ftell(stream);
		fseek(stream, 0, 0);
		if (buffer_size == 0) {
			/* stock leaves the file open */
			log("NNE_Create_CH:\tmodel file (%s) is null.\n", model_file);
			return -4;
		}
		malloc_fn = *(void *(**)(u32))(handle + 0xc);
		model_buffer = malloc_fn(buffer_size);
		if (!model_buffer) {
			/* stock leaves the file open */
			log("NNE_Create_CH:\t(model_buffer == NULL)!\n");
			return -2;
		}
		read_len = fread(model_buffer, 1, buffer_size, stream);
		if (read_len != (size_t)buffer_size) {
			/* stock leaves the file open and the buffer allocated */
			log("NNE_Create_CH:\t(read_len != buffer_size) error!\n");
			return -4;
		}
		fclose(stream);
		ret = NNE_Create_CH_From_Model_Buffer(model_buffer, nne_net_handle);
		free_fn = *(void (**)(void *))(handle + 0x10);
		if (ret != 0) {
			log("NNE_Create_CH:\tNNE_Create_CH_From_Model_Buffer error!\n");
			free_fn(model_buffer);
			return -2;
		}
		free_fn(model_buffer);
	}

	mutex_lock = *(void (**)(void *))(handle + 0x40);
	mutex_lock(*(void **)(handle + 0x58));
	*ch_id = *(int *)(handle + 0x8c);
	*(int *)(handle + 0x8c) = *(int *)(handle + 0x8c) + 1;
	mutex_unlock = *(void (**)(void *))(handle + 0x44);
	mutex_unlock(*(void **)(handle + 0x58));
	return 0;
}

/*
 * Run a network on the BPP engine: for each group, first the CPU layers, then
 * the list of hardware jobs.
 *
 * ctx (g_bss_01b4) callbacks: +0x08 printf, +0x30 begin_cpu_access, +0x34
 * end_cpu_access, +0x40 mutex_lock, +0x44 mutex_unlock; +0x58 is its mutex.
 * nne_net_handle: +0x04 mutex, +0x78 blob table, +0x7c 0x40-byte op records
 * (u16 type at +2), +0x88 DMA buffer {addr, phys, size, fd}, +0xb8 0x94-byte
 * layer records, +0xbc input blobs, +0x2a0 output blobs, +0x490 group count,
 * +0x494/+0x498 first and last layer of each group (u16), +0x4c8 job list.
 * Job: {src buffer, dst buffer, arg3, arg4, record count, group, next}; the
 * names src and dst are a guess from the argument order.
 *
 * The stock code passes the op and layer records to the nne_fun_* functions
 * by value; here they are spelled out as words to match those functions.
 *
 * Vendor bugs, kept: when layer types 21 to 23 fail, or the type is unknown,
 * the function unlocks the ctx mutex, which it does not hold, and returns
 * with the net handle's mutex locked. A failure of types 21 to 23 also skips
 * end_cpu_access.
 */
#define BEGIN_CPU_ACCESS()						\
	do {								\
		buf = *(u32 **)(handle + 0x88);				\
		begin_cpu_access(buf[0], buf[2], buf[3]);		\
	} while (0)

#define END_CPU_ACCESS()						\
	do {								\
		buf = *(u32 **)(handle + 0x88);				\
		end_cpu_access(buf[0], buf[2], buf[3]);			\
	} while (0)

#define LAYER_ARGS							\
	ctx,								\
	op[0], op[1], op[2], op[3],				\
	op[4], op[5], op[6], op[7],				\
	op[8], op[9], op[10], op[11],				\
	op[12], op[13], op[14], op[15],				\
	layer[0], layer[1], layer[2], layer[3],	\
	layer[4], layer[5], layer[6], layer[7],	\
	layer[8], layer[9], layer[10], layer[11],	\
	layer[12], layer[13], layer[14], layer[15],	\
	layer[16], layer[17], layer[18], layer[19],	\
	layer[20], layer[21], layer[22], layer[23],	\
	layer[24], layer[25], layer[26], layer[27],	\
	layer[28], layer[29], layer[30], layer[31],	\
	layer[32], layer[33], layer[34], layer[35],	\
	layer[36],	\
	*(u8 **)(handle + 0x78)

int NNE_Run_BPP(u8 *nne_net_handle, void *input_blobs, void *output_blobs)
{
	u8 *ctx = nne_handle;
	u8 *handle = nne_net_handle;
	int (*log)(const char *fmt, ...);
	void (*begin_cpu_access)(u32 addr, u32 size, u32 fd);
	void (*end_cpu_access)(u32 addr, u32 size, u32 fd);
	void (*mutex_lock)(void *mutex);
	void (*mutex_unlock)(void *mutex);
	u32 op[16];
	u32 layer[37];
	u32 *buf;
	u32 *job;
	u32 *out;
	u32 *blob;
	u32 job_group;
	u32 blob_cnt;
	u32 n;
	int group;
	int last;
	int i;
	int ret;

	if (!ctx || ctx != *(u8 **)ctx)
		return -6;

	log = *(int (**)(const char *, ...))(ctx + 0x08);
	if (!input_blobs || !output_blobs) {
		log("NNE_Run_BPP: ((input_blobs == NULL) || (output_blobs == NULL))\n");
		return -6;
	}
	if (!handle) {
		log("NNE_Run_BPP: NULL == nne_net_handle.\n");
		return -6;
	}
	if (handle != *(u8 **)handle) {
		log("NNE_Run_BPP: net_handle->self_addr error .\n");
		return -6;
	}

	begin_cpu_access = *(void (**)(u32, u32, u32))(ctx + 0x30);
	end_cpu_access = *(void (**)(u32, u32, u32))(ctx + 0x34);
	mutex_lock = *(void (**)(void *))(ctx + 0x40);
	mutex_unlock = *(void (**)(void *))(ctx + 0x44);

	mutex_lock(*(void **)(handle + 4));
	ret = nne_pre_process_ForBPP(ctx, handle, input_blobs, handle + 0xbc);
	if (ret < 0) {
		log("NNE_Run_BPP: nne_pre_process error.\n");
		goto unlock;
	}
	BEGIN_CPU_ACCESS();
	END_CPU_ACCESS();

	job = *(u32 **)(handle + 0x4c8);
	for (group = 0; group < *(u16 *)(handle + 0x490); group++) {
		last = (*(u16 **)(handle + 0x498))[group];
		for (i = (*(u16 **)(handle + 0x494))[group]; i <= last; i++) {
			memcpy(op, *(u8 **)(handle + 0x7c) + i * 0x40, 0x40);
			memcpy(layer, *(u8 **)(handle + 0xb8) + i * 0x94, 0x94);

			switch (op[0] >> 16) {
			case 1:
				/* not a CPU layer */
				continue;
			case 2:
				BEGIN_CPU_ACCESS();
				ret = nne_fun_global_pool_int(LAYER_ARGS);
				if (ret < 0) {
					log("NNE_Run_BPP Error: cpu_group_%d_%d nne_fun_global_pool_int_opt() error.\n",
					    group, i);
					goto layer_error;
				}
				break;
			case 3:
				BEGIN_CPU_ACCESS();
				ret = nne_fun_other_pool_int(LAYER_ARGS);
				if (ret < 0) {
					log("NNE_Run_BPP Error: cpu_group_%d_%d nne_fun_other_pool_int() error.\n",
					    group, i);
					goto layer_error;
				}
				break;
			case 4:
				BEGIN_CPU_ACCESS();
				ret = nne_fun_flatten_int(LAYER_ARGS);
				if (ret < 0) {
					log("NNE_Run_BPP Error: cpu_group_%d_%d nne_fun_flatten_int() error.\n",
					    group, i);
					goto layer_error;
				}
				break;
			case 5:
				BEGIN_CPU_ACCESS();
				ret = nne_fun_concat_shuffle_split_int(LAYER_ARGS);
				if (ret < 0) {
					log("NNE_Run_BPP Error: cpu_group_%d_%d nne_fun_concat_shuffle_split_int() error.\n",
					    group, i);
					goto layer_error;
				}
				break;
			case 6:
				BEGIN_CPU_ACCESS();
				ret = nne_fun_concat_shuffle_int(LAYER_ARGS);
				if (ret < 0) {
					log("NNE_Run_BPP Error: cpu_group_%d_%d nne_fun_concat_shuffle_int() error.\n",
					    group, i);
					goto layer_error;
				}
				break;
			case 19:
				BEGIN_CPU_ACCESS();
				ret = nne_fun_concat_h_int(LAYER_ARGS);
				if (ret < 0) {
					log("NNE_Run_BPP Error: cpu_group_%d_%d nne_driver_concat_h() error.\n",
					    group, i);
					goto layer_error;
				}
				break;
			case 8:
				BEGIN_CPU_ACCESS();
				ret = nne_fun_resize_w_int(LAYER_ARGS);
				if (ret < 0) {
					log("NNE_Run_BPP Error: cpu_group_%d_%d nne_fun_resize_w_int() error.\n",
					    group, i);
					goto layer_error;
				}
				break;
			case 10:
				BEGIN_CPU_ACCESS();
				ret = nne_fun_reshape_int(LAYER_ARGS);
				if (ret < 0) {
					log("NNE_Run_BPP Error: cpu_group_%d_%d nne_fun_reshape_int() error.\n",
					    group, i);
					goto layer_error;
				}
				break;
			case 12:
				BEGIN_CPU_ACCESS();
				ret = nne_fun_padding_int(LAYER_ARGS);
				if (ret < 0) {
					log("NNE_Run_BPP Error: cpu_group_%d_%d nne_fun_padding_int() error.\n",
					    group, i);
					goto layer_error;
				}
				break;
			case 15:
				BEGIN_CPU_ACCESS();
				ret = nne_fun_slice_int(LAYER_ARGS);
				if (ret < 0) {
					log("NNE_Run_BPP Error: cpu_group_%d_%d nne_fun_slice_int() error.\n",
					    group, i);
					goto layer_error;
				}
				break;
			case 17:
				BEGIN_CPU_ACCESS();
				ret = nne_fun_split_h_int(LAYER_ARGS);
				if (ret < 0) {
					log("NNE_Run_BPP Error: cpu_group_%d_%d nne_fun_split_h_int() error.\n",
					    group, i);
					goto layer_error;
				}
				break;
			case 21:
				BEGIN_CPU_ACCESS();
				ret = nne_fun_transpose_int(LAYER_ARGS);
				if (ret < 0) {
					log("NNE_Run_Interrupt Error: layer[%d] nne_fun_transpose_int() error.\n",
					    group);
					goto wrong_unlock;
				}
				break;
			case 22:
				BEGIN_CPU_ACCESS();
				ret = nne_fun_split_w_cpu_int(LAYER_ARGS);
				if (ret < 0) {
					log("NNE_Run_Interrupt Error: layer[%d] nne_fun_split_w_cpu_int() error.\n",
					    group);
					goto wrong_unlock;
				}
				break;
			case 23:
				BEGIN_CPU_ACCESS();
				ret = nne_fun_concat_w_cpu_int(LAYER_ARGS);
				if (ret < 0) {
					log("NNE_Run_Interrupt Error: layer[%d] nne_fun_concat_w_cpu_int() error.\n",
					    group);
					goto wrong_unlock;
				}
				break;
			default:
				log("NNE_Run_Interrupt Error: layer[%d] op_type error.\n",
				    group);
				ret = -1;
				goto wrong_unlock;
			}
			END_CPU_ACCESS();
		}

		/* Run the jobs that share the first one's group number. */
		mutex_lock(*(void **)(ctx + 0x58));
		if (job) {
			job_group = job[5];
			do {
				if (job[5] != job_group)
					break;
				if (!job[0] || !job[1]) {
					log("NNE_Run_BPP_DM Error: buffer is NULL.\n");
					mutex_unlock(*(void **)(ctx + 0x58));
					ret = -1;
					goto unlock;
				}
				ret = h322d_bpp_process_test_2(ctx,
							       ((u32 *)job[0])[1],
							       ((u32 *)job[1])[1],
							       job[2], job[3]);
				if (ret != 0) {
					log("NNE_Run_BPP Error: cpu_group_%d h322d_bpp_process_test() error.\n",
					    group);
					mutex_unlock(*(void **)(ctx + 0x58));
					goto unlock;
				}
				job = (u32 *)job[6];
			} while (job);
		}
		mutex_unlock(*(void **)(ctx + 0x58));
	}

	/* Blob vector: the count, then 0x28-byte blobs with memory_type last. */
	blob_cnt = *(u32 *)(handle + 0x2a0);
	*(u32 *)output_blobs = blob_cnt;
	out = (u32 *)output_blobs + 1;
	blob = (u32 *)(handle + 0x2a4);
	for (n = 0; n != blob_cnt; n++) {
		out[0] = blob[0];
		out[1] = blob[1];
		out[3] = blob[3];
		out[4] = blob[4];
		out[5] = blob[5];
		out[2] = blob[2];
		out[6] = blob[6];
		out[7] = blob[7];
		out[8] = blob[8];
		out[9] = 0;
		out += 10;
		blob += 10;
	}
	ret = 0;
	goto unlock;

layer_error:
	END_CPU_ACCESS();
unlock:
	mutex_unlock(*(void **)(handle + 4));
	return ret;

wrong_unlock:
	mutex_unlock(*(void **)(ctx + 0x58));
	return ret;
}

#undef BEGIN_CPU_ACCESS

#undef END_CPU_ACCESS

#undef LAYER_ARGS

/*
 * nne_net_handle: +0 self pointer, +4 mutex, +0x78 blob table, +0x7c op table
 * (0x40 bytes each), +0x88 cache object, +0xb8 layer table (0x94 bytes each),
 * +0xbc model input blobs, +0x2a0 model output blobs, +0x490 number of cpu
 * groups, +0x494/+0x498 first/last layer of each group, +0x4c8 BPP node list.
 * Blob vectors hold blob_cnt at +0, then 0x28-byte blobs.
 *
 * Suspected vendor bugs, kept as they are:
 * - when transpose, split_w_cpu or concat_w_cpu fails, or on an unknown op
 *   type, the code unlocks the context mutex (ctx+0x58), which is not held
 *   there, and returns with the net handle's mutex still locked;
 * - when the resize op fails, the context mutex stays locked.
 *
 * Uncertain: the meaning of BPP node words +8 and +0xc, passed through as is.
 */
int NNE_Run_BPP_DM(void *nne_net_handle, void *input_blobs, void *output_blobs)
{
	u8 *ctx = nne_handle;
	u8 *net_handle = nne_net_handle;
	void (*log)(const char *, ...);
	void (*cache_op)(u32, u32, u32);
	void (*mutex_lock)(void *);
	void (*mutex_unlock)(void *);
	const char *msg;
	u32 op[16];
	u32 layer[37];
	u32 *cache;
	u32 *op_src;
	u32 *src;
	u32 *dst;
	u8 *node;
	u8 *in_obj;
	u8 *out_obj;
	u8 *blob_table;
	u32 blob_cnt;
	u32 i;
	u16 op_type;
	int group_id;
	int group;
	int last;
	int idx;
	int ret;

	if (ctx == NULL || *(void **)ctx != ctx)
		return -6;

	log = *(void (**)(const char *, ...))(ctx + 8);
	if (input_blobs == NULL || output_blobs == NULL) {
		log("NNE_Run_BPP_DM: ((input_blobs == NULL) || (output_blobs == NULL))\n");
		return -6;
	}
	if (net_handle == NULL) {
		log("NNE_Run_BPP_DM: NULL == nne_net_handle.\n");
		return -6;
	}
	if (*(void **)net_handle != net_handle) {
		log("NNE_Run_BPP_DM: net_handle->self_addr error .\n");
		return -6;
	}

	mutex_lock = *(void (**)(void *))(ctx + 0x40);
	mutex_unlock = *(void (**)(void *))(ctx + 0x44);
	mutex_lock(*(void **)(net_handle + 4));

	ret = nne_pre_process_ForBPP(ctx, net_handle, input_blobs,
				     net_handle + 0xbc);
	if (ret < 0) {
		log("NNE_Run_BPP_DM: nne_pre_process error.\n");
		goto out_unlock;
	}

	cache = *(u32 **)(net_handle + 0x88);
	cache_op = *(void (**)(u32, u32, u32))(ctx + 0x30);
	cache_op(cache[0], cache[2], cache[3]);
	cache = *(u32 **)(net_handle + 0x88);
	cache_op = *(void (**)(u32, u32, u32))(ctx + 0x34);
	cache_op(cache[0], cache[2], cache[3]);

	node = *(u8 **)(net_handle + 0x4c8);
	for (group = 0; group < *(u16 *)(net_handle + 0x490); group++) {
		last = (*(u16 **)(net_handle + 0x498))[group];
		for (idx = (*(u16 **)(net_handle + 0x494))[group]; idx <= last;
		     idx++) {
			op_src = (u32 *)(*(u8 **)(net_handle + 0x7c) + idx * 0x40);
			memcpy(op, op_src, sizeof(op));
			op_type = *(u16 *)((u8 *)op_src + 2);
			memcpy(layer, *(u8 **)(net_handle + 0xb8) + idx * 0x94,
			       sizeof(layer));

			if (op_type == 1)
				continue;

			if (op_type == 8) {
				mutex_lock(*(void **)(ctx + 0x58));
				blob_table = *(u8 **)(net_handle + 0x78);
				ret = h322d_dm_resize_w_test2(ctx, OP_WORDS(op),
							      LAYER_WORDS(layer),
							      blob_table);
				if (ret < 0) {
					log("NNE_Run_BPP_DM Error: cpu_group_%d_%d h322d_dm_resize_w() error.\n",
					    group, idx);
					goto out_unlock;
				}
				mutex_unlock(*(void **)(ctx + 0x58));
				continue;
			}

			switch (op_type) {
			case 2:
			case 3:
			case 4:
			case 5:
			case 6:
			case 19:
			case 10:
			case 12:
			case 15:
			case 17:
			case 21:
			case 22:
			case 23:
				cache = *(u32 **)(net_handle + 0x88);
				cache_op = *(void (**)(u32, u32, u32))(ctx + 0x30);
				cache_op(cache[0], cache[2], cache[3]);
				break;
			default:
				log("NNE_Run_BPP_DM Error: layer[%d] op_type error.\n",
				    group);
				mutex_unlock(*(void **)(ctx + 0x58));
				return -1;
			}

			blob_table = *(u8 **)(net_handle + 0x78);
			switch (op_type) {
			case 2:
				ret = nne_fun_global_pool_int(ctx, OP_WORDS(op),
					LAYER_WORDS(layer), blob_table);
				msg = "NNE_Run_BPP_DM Error: cpu_group_%d_%d nne_fun_global_pool_int_opt() error.\n";
				break;
			case 3:
				ret = nne_fun_other_pool_int(ctx, OP_WORDS(op),
					LAYER_WORDS(layer), blob_table);
				msg = "NNE_Run_BPP_DM Error: cpu_group_%d_%d nne_fun_other_pool_int() error.\n";
				break;
			case 4:
				ret = nne_fun_flatten_int(ctx, OP_WORDS(op),
					LAYER_WORDS(layer), blob_table);
				msg = "NNE_Run_BPP_DM Error: cpu_group_%d_%d nne_fun_flatten_int() error.\n";
				break;
			case 5:
				ret = nne_fun_concat_shuffle_split_int(ctx, OP_WORDS(op),
					LAYER_WORDS(layer), blob_table);
				msg = "NNE_Run_BPP_DM Error: cpu_group_%d_%d nne_fun_concat_shuffle_split_int() error.\n";
				break;
			case 6:
				ret = nne_fun_concat_shuffle_int(ctx, OP_WORDS(op),
					LAYER_WORDS(layer), blob_table);
				msg = "NNE_Run_BPP_DM Error: cpu_group_%d_%d nne_fun_concat_shuffle_int() error.\n";
				break;
			case 19:
				ret = nne_fun_concat_h_int(ctx, OP_WORDS(op),
					LAYER_WORDS(layer), blob_table);
				msg = "NNE_Run_BPP_DM Error: cpu_group_%d_%d nne_driver_concat_h() error.\n";
				break;
			case 10:
				ret = nne_fun_reshape_int(ctx, OP_WORDS(op),
					LAYER_WORDS(layer), blob_table);
				msg = "NNE_Run_BPP_DM Error: cpu_group_%d_%d nne_fun_reshape_int() error.\n";
				break;
			case 12:
				ret = nne_fun_padding_int(ctx, OP_WORDS(op),
					LAYER_WORDS(layer), blob_table);
				msg = "NNE_Run_BPP_DM Error: cpu_group_%d_%d nne_fun_padding_int() error.\n";
				break;
			case 15:
				ret = nne_fun_slice_int(ctx, OP_WORDS(op),
					LAYER_WORDS(layer), blob_table);
				msg = "NNE_Run_BPP_DM Error: cpu_group_%d_%d nne_fun_slice_int() error.\n";
				break;
			case 17:
				ret = nne_fun_split_h_int(ctx, OP_WORDS(op),
					LAYER_WORDS(layer), blob_table);
				msg = "NNE_Run_BPP_DM Error: cpu_group_%d_%d nne_fun_split_h_int() error.\n";
				break;
			case 21:
				ret = nne_fun_transpose_int(ctx, OP_WORDS(op),
					LAYER_WORDS(layer), blob_table);
				msg = "NNE_Run_BPP_DM Error: layer[%d] nne_fun_transpose_int() error.\n";
				break;
			case 22:
				ret = nne_fun_split_w_cpu_int(ctx, OP_WORDS(op),
					LAYER_WORDS(layer), blob_table);
				msg = "NNE_Run_BPP_DM Error: layer[%d] nne_fun_split_w_cpu_int() error.\n";
				break;
			default: /* 23 */
				ret = nne_fun_concat_w_cpu_int(ctx, OP_WORDS(op),
					LAYER_WORDS(layer), blob_table);
				msg = "NNE_Run_BPP_DM Error: layer[%d] nne_fun_concat_w_cpu_int() error.\n";
				break;
			}
			if (ret < 0) {
				if (op_type >= 21) {
					/* stock passes the group, not the layer */
					log(msg, group);
					mutex_unlock(*(void **)(ctx + 0x58));
					return ret;
				}
				log(msg, group, idx);
				cache = *(u32 **)(net_handle + 0x88);
				cache_op = *(void (**)(u32, u32, u32))(ctx + 0x34);
				cache_op(cache[0], cache[2], cache[3]);
				goto out_unlock;
			}

			cache = *(u32 **)(net_handle + 0x88);
			cache_op = *(void (**)(u32, u32, u32))(ctx + 0x34);
			cache_op(cache[0], cache[2], cache[3]);
		}

		/* the node list is consumed one run of equal +0x14 ids per group */
		mutex_lock(*(void **)(ctx + 0x58));
		if (node != NULL) {
			group_id = *(int *)(node + 0x14);
			while (node != NULL && *(int *)(node + 0x14) == group_id) {
				in_obj = *(u8 **)node;
				out_obj = *(u8 **)(node + 4);
				if (in_obj == NULL || out_obj == NULL) {
					log("NNE_Run_BPP_DM Error: buffer is NULL.\n");
					mutex_unlock(*(void **)(ctx + 0x58));
					ret = -1;
					goto out_unlock;
				}
				ret = h322d_bpp_process_test_2(ctx,
						*(u32 *)(in_obj + 4),
						*(u32 *)(out_obj + 4),
						*(int *)(node + 8),
						*(int *)(node + 0xc));
				if (ret != 0) {
					log("NNE_Run_BPP_DM Error: cpu_group_%d h322d_bpp_process_test() error.\n",
					    group);
					mutex_unlock(*(void **)(ctx + 0x58));
					goto out_unlock;
				}
				node = *(u8 **)(node + 0x18);
			}
		}
		mutex_unlock(*(void **)(ctx + 0x58));
	}

	/* copy the output blobs; the last word (memory_type) is cleared */
	blob_cnt = *(u32 *)(net_handle + 0x2a0);
	*(u32 *)output_blobs = blob_cnt;
	for (i = 0; i != blob_cnt; i++) {
		src = (u32 *)(net_handle + 0x2a4 + i * 0x28);
		dst = (u32 *)((u8 *)output_blobs + 4 + i * 0x28);
		dst[0] = src[0];
		dst[1] = src[1];
		dst[3] = src[3];
		dst[4] = src[4];
		dst[5] = src[5];
		dst[2] = src[2];
		dst[6] = src[6];
		dst[7] = src[7];
		dst[8] = src[8];
		dst[9] = 0;
	}
	ret = 0;

out_unlock:
	mutex_unlock(*(void **)(net_handle + 4));
	return ret;
}

/*
 * Runs the network as alternating groups: the layers of CPU group i, then the
 * register sets of the hardware layers up to the next CPU group.
 *
 * nne_net_handle: +0x40 layer count, +0x78 blob table, +0x7c ops (0x40 bytes
 * each), +0x88 DMA buffer (+0 address, +8 size, +0xc fd), +0xb8 layer blocks
 * (0x94 bytes each), +0xbc input blobs, +0x2a0 output blobs, +0x490 CPU group
 * count, +0x494 cpu_start_idx_all and +0x498 cpu_end_idx_all (first and last
 * layer of each group), +0x49c reg_group_per_layer (register sets per layer),
 * +0x4a0 p_net_reg_value (0x28 bytes per set).
 * The callback names come from the npu_cb_* functions given to NNE_Init.
 *
 * Between two groups the hardware range starts after the group's first layer,
 * not its last. That adds nothing: NNE_Create_CH_From_Model_Buffer sets +0x49c
 * to 0 for every CPU op type.
 *
 * Suspected vendor bug, kept: a failure of op type 0x15, 0x16 or 0x17, and an
 * unknown op type, unlock the global mutex, which is not held here, and leave
 * the channel mutex locked. The three failures also skip end_cpu_access.
 *
 * The op types below are exactly those in the CPU mask 0xea957e with which that
 * function builds the groups.
 *
 * Uncertain: type 1 does nothing here and its name is not known.
 */
int NNE_Run_Interrupt(u8 *nne_net_handle, void *input_blobs, void *output_blobs)
{
	u8 *ctx = nne_handle;
	void (*log)(const char *fmt, ...);
	int (*begin_cpu_access)(void *addr, long size, long fd);
	int (*end_cpu_access)(void *addr, long size, long fd);
	int (*mutex_lock)(void *mutex);
	int (*mutex_unlock)(void *mutex);
	void (*hw_proc)(void *reg_value, int reg_value_group);
	u32 op[16];
	u32 layer_info[37];
	u32 *dma;
	u8 *blob_table;
	u8 *reg_value;
	u8 *src;
	u8 *dst;
	u16 op_type;
	u16 group_first;
	u16 group_last;
	u16 hw_first;
	u16 hw_last;
	u32 blob_cnt;
	u32 n;
	int reg_value_group;
	int group;
	int layer;
	int ret;

	if (!ctx || ctx != *(u8 **)ctx)
		return -6;

	log = *(void (**)(const char *, ...))(ctx + 8);
	if (!input_blobs || !output_blobs) {
		log("NNE_Run_Interrupt: ((input_blobs == NULL) || (output_blobs == NULL))\n");
		return -6;
	}
	if (!nne_net_handle) {
		log("NNE_Run_Interrupt: NULL == nne_net_handle.\n");
		return -6;
	}
	if (nne_net_handle != *(u8 **)nne_net_handle) {
		log("NNE_Run_Interrupt: net_handle->self_addr error .\n");
		return -6;
	}

	begin_cpu_access = *(int (**)(void *, long, long))(ctx + 0x30);
	end_cpu_access = *(int (**)(void *, long, long))(ctx + 0x34);
	mutex_lock = *(int (**)(void *))(ctx + 0x40);
	mutex_unlock = *(int (**)(void *))(ctx + 0x44);
	hw_proc = *(void (**)(void *, int))(ctx + 0x48);

	mutex_lock(*(void **)(nne_net_handle + 4));

	ret = nne_pre_process_ForInterrupt(ctx, nne_net_handle, input_blobs,
					   nne_net_handle + 0xbc);
	if (ret < 0) {
		log("NNE_Run_Interrupt: nne_pre_process error.\n");
		goto unlock;
	}

	dma = *(u32 **)(nne_net_handle + 0x88);
	begin_cpu_access((void *)dma[0], dma[2], dma[3]);
	end_cpu_access((void *)dma[0], dma[2], dma[3]);

	blob_table = *(u8 **)(nne_net_handle + 0x78);
	reg_value = *(u8 **)(nne_net_handle + 0x4a0);

	for (group = 0; group < *(u16 *)(nne_net_handle + 0x490); group++) {
		group_first = (*(u16 **)(nne_net_handle + 0x494))[group];
		group_last = (*(u16 **)(nne_net_handle + 0x498))[group];

		for (layer = group_first; layer <= group_last; layer++) {
			src = *(u8 **)(nne_net_handle + 0x7c) + layer * 0x40;
			memcpy(op, src, sizeof(op));
			op_type = *(u16 *)(src + 2);
			memcpy(layer_info,
			       *(u8 **)(nne_net_handle + 0xb8) + layer * 0x94,
			       sizeof(layer_info));

			switch (op_type) {
			case 1:
				continue;
			case 2:
				begin_cpu_access((void *)dma[0], dma[2], dma[3]);
				ret = nne_fun_global_pool_int(ctx, NNE_OP_WORDS(op),
							      NNE_LAYER_WORDS(layer_info),
							      blob_table);
				if (ret < 0) {
					log("NNE_Run_Interrupt Error: layer[%d] nne_fun_global_pool_int_opt() error.\n",
					    group);
					goto end_access;
				}
				break;
			case 3:
				begin_cpu_access((void *)dma[0], dma[2], dma[3]);
				ret = nne_fun_other_pool_int(ctx, NNE_OP_WORDS(op),
							     NNE_LAYER_WORDS(layer_info),
							     blob_table);
				if (ret < 0) {
					log("NNE_Run_Interrupt Error: layer[%d] nne_fun_other_pool_int() error.\n",
					    group);
					goto end_access;
				}
				break;
			case 4:
				begin_cpu_access((void *)dma[0], dma[2], dma[3]);
				ret = nne_fun_flatten_int(ctx, NNE_OP_WORDS(op),
							  NNE_LAYER_WORDS(layer_info),
							  blob_table);
				if (ret < 0) {
					log("NNE_Run_Interrupt Error: layer[%d] nne_fun_flatten_int() error.\n",
					    group);
					goto end_access;
				}
				break;
			case 5:
				begin_cpu_access((void *)dma[0], dma[2], dma[3]);
				ret = nne_fun_concat_shuffle_split_int(ctx, NNE_OP_WORDS(op),
								       NNE_LAYER_WORDS(layer_info),
								       blob_table);
				if (ret < 0) {
					log("NNE_Run_Interrupt Error: layer[%d] nne_fun_concat_shuffle_split_int() error.\n",
					    group);
					goto end_access;
				}
				break;
			case 6:
				begin_cpu_access((void *)dma[0], dma[2], dma[3]);
				ret = nne_fun_concat_shuffle_int(ctx, NNE_OP_WORDS(op),
								 NNE_LAYER_WORDS(layer_info),
								 blob_table);
				if (ret < 0) {
					log("NNE_Run_Interrupt Error: layer[%d] nne_fun_concat_shuffle_int() error.\n",
					    group);
					goto end_access;
				}
				break;
			case 0x13:
				begin_cpu_access((void *)dma[0], dma[2], dma[3]);
				ret = nne_fun_concat_h_int(ctx, NNE_OP_WORDS(op),
							   NNE_LAYER_WORDS(layer_info),
							   blob_table);
				if (ret < 0) {
					log("NNE_Run_Interrupt Error: layer[%d] nne_driver_concat_h() error.\n",
					    group);
					goto end_access;
				}
				break;
			case 8:
				begin_cpu_access((void *)dma[0], dma[2], dma[3]);
				ret = nne_fun_resize_w_int(ctx, NNE_OP_WORDS(op),
							   NNE_LAYER_WORDS(layer_info),
							   blob_table);
				if (ret < 0) {
					log("NNE_Run_Interrupt Error: layer[%d] nne_fun_resize_w_int() error.\n",
					    group);
					goto end_access;
				}
				break;
			case 0xa:
				begin_cpu_access((void *)dma[0], dma[2], dma[3]);
				ret = nne_fun_reshape_int(ctx, NNE_OP_WORDS(op),
							  NNE_LAYER_WORDS(layer_info),
							  blob_table);
				if (ret < 0) {
					log("NNE_Run_Interrupt Error: layer[%d] nne_fun_reshape_int() error.\n",
					    group);
					goto end_access;
				}
				break;
			case 0xc:
				begin_cpu_access((void *)dma[0], dma[2], dma[3]);
				ret = nne_fun_padding_int(ctx, NNE_OP_WORDS(op),
							  NNE_LAYER_WORDS(layer_info),
							  blob_table);
				if (ret < 0) {
					log("NNE_Run_Interrupt Error: layer[%d] nne_fun_padding_int() error.\n",
					    group);
					goto end_access;
				}
				break;
			case 0xf:
				begin_cpu_access((void *)dma[0], dma[2], dma[3]);
				ret = nne_fun_slice_int(ctx, NNE_OP_WORDS(op),
							NNE_LAYER_WORDS(layer_info),
							blob_table);
				if (ret < 0) {
					log("NNE_Run_Interrupt Error: layer[%d] nne_fun_slice_int() error.\n",
					    group);
					goto end_access;
				}
				break;
			case 0x11:
				begin_cpu_access((void *)dma[0], dma[2], dma[3]);
				ret = nne_fun_split_h_int(ctx, NNE_OP_WORDS(op),
							  NNE_LAYER_WORDS(layer_info),
							  blob_table);
				if (ret < 0) {
					log("NNE_Run_Interrupt Error: layer[%d] nne_fun_split_h_int() error.\n",
					    group);
					goto end_access;
				}
				break;
			case 0x15:
				begin_cpu_access((void *)dma[0], dma[2], dma[3]);
				ret = nne_fun_transpose_int(ctx, NNE_OP_WORDS(op),
							    NNE_LAYER_WORDS(layer_info),
							    blob_table);
				if (ret < 0) {
					log("NNE_Run_Interrupt Error: layer[%d] nne_fun_transpose_int() error.\n",
					    group);
					goto unlock_global;
				}
				break;
			case 0x16:
				begin_cpu_access((void *)dma[0], dma[2], dma[3]);
				ret = nne_fun_split_w_cpu_int(ctx, NNE_OP_WORDS(op),
							      NNE_LAYER_WORDS(layer_info),
							      blob_table);
				if (ret < 0) {
					log("NNE_Run_Interrupt Error: layer[%d] nne_fun_split_w_cpu_int() error.\n",
					    group);
					goto unlock_global;
				}
				break;
			case 0x17:
				begin_cpu_access((void *)dma[0], dma[2], dma[3]);
				ret = nne_fun_concat_w_cpu_int(ctx, NNE_OP_WORDS(op),
							       NNE_LAYER_WORDS(layer_info),
							       blob_table);
				if (ret < 0) {
					log("NNE_Run_Interrupt Error: layer[%d] nne_fun_concat_w_cpu_int() error.\n",
					    group);
					goto unlock_global;
				}
				break;
			default:
				log("NNE_Run_Interrupt Error: layer[%d] op_type error.\n",
				    group);
				ret = -1;
				goto unlock_global;
			}
			end_cpu_access((void *)dma[0], dma[2], dma[3]);
		}

		if (group < *(u16 *)(nne_net_handle + 0x490) - 1) {
			hw_first = group_first + 1;
			hw_last = (*(u16 **)(nne_net_handle + 0x494))[group + 1] - 1;
		} else {
			if (group_last >= *(u32 *)(nne_net_handle + 0x40) - 1)
				break;
			hw_first = group_last + 1;
			hw_last = *(u32 *)(nne_net_handle + 0x40) - 1;
		}

		reg_value_group = 0;
		for (layer = hw_first; layer <= hw_last; layer++)
			reg_value_group += (*(u16 **)(nne_net_handle + 0x49c))[layer];

		mutex_lock(*(void **)(ctx + 0x58));
		hw_proc(reg_value, reg_value_group);
		mutex_unlock(*(void **)(ctx + 0x58));
		reg_value += reg_value_group * 0x28;
	}

	blob_cnt = *(u32 *)(nne_net_handle + 0x2a0);
	*(u32 *)output_blobs = blob_cnt;
	for (n = 0; n != blob_cnt; n++) {
		src = nne_net_handle + 0x2a4 + n * 0x28;
		dst = (u8 *)output_blobs + 4 + n * 0x28;
		*(u32 *)dst = *(u32 *)src;
		*(u32 *)(dst + 4) = *(u32 *)(src + 4);
		*(u32 *)(dst + 0xc) = *(u32 *)(src + 0xc);
		*(u32 *)(dst + 0x10) = *(u32 *)(src + 0x10);
		*(u32 *)(dst + 0x14) = *(u32 *)(src + 0x14);
		*(u32 *)(dst + 8) = *(u32 *)(src + 8);
		*(u32 *)(dst + 0x18) = *(u32 *)(src + 0x18);
		*(u32 *)(dst + 0x1c) = *(u32 *)(src + 0x1c);
		*(u32 *)(dst + 0x20) = *(u32 *)(src + 0x20);
		*(u32 *)(dst + 0x24) = 0;
	}
	ret = 0;
	goto unlock;

end_access:
	end_cpu_access((void *)dma[0], dma[2], dma[3]);
unlock:
	mutex_unlock(*(void **)(nne_net_handle + 4));
	return ret;

unlock_global:
	mutex_unlock(*(void **)(ctx + 0x58));
	return ret;
}

/*
 * NNE_Run_Interrupt() with one difference: op type 8 (resize_w) runs on the
 * data mover, under the global mutex and without begin/end_cpu_access. The log
 * strings are the ones of NNE_Run_Interrupt. See that function for the offsets
 * of nne_net_handle and for the hardware range between two groups.
 *
 * Suspected vendor bugs, kept:
 * - A failure of op type 0x15, 0x16 or 0x17, and an unknown op type, unlock the
 *   global mutex, which is not held here, and leave the channel mutex locked.
 *   The three failures also skip end_cpu_access.
 * - A failure of op type 8 leaves the global mutex locked.
 *
 * Uncertain: type 1 does nothing here and its name is not known.
 */
int NNE_Run_Interrupt_DM(u8 *nne_net_handle, void *input_blobs, void *output_blobs)
{
	u8 *ctx = nne_handle;
	void (*log)(const char *fmt, ...);
	int (*begin_cpu_access)(void *addr, long size, long fd);
	int (*end_cpu_access)(void *addr, long size, long fd);
	int (*mutex_lock)(void *mutex);
	int (*mutex_unlock)(void *mutex);
	void (*hw_proc)(void *reg_value, int reg_value_group);
	u32 op[16];
	u32 layer_info[37];
	u32 *dma;
	u8 *blob_table;
	u8 *reg_value;
	u8 *src;
	u8 *dst;
	u16 op_type;
	u16 group_first;
	u16 group_last;
	u16 hw_first;
	u16 hw_last;
	u32 blob_cnt;
	u32 n;
	int reg_value_group;
	int group;
	int layer;
	int ret;

	if (!ctx || ctx != *(u8 **)ctx)
		return -6;

	log = *(void (**)(const char *, ...))(ctx + 8);
	if (!input_blobs || !output_blobs) {
		log("NNE_Run_Interrupt: ((input_blobs == NULL) || (output_blobs == NULL))\n");
		return -6;
	}
	if (!nne_net_handle) {
		log("NNE_Run_Interrupt: NULL == nne_net_handle.\n");
		return -6;
	}
	if (nne_net_handle != *(u8 **)nne_net_handle) {
		log("NNE_Run_Interrupt: net_handle->self_addr error .\n");
		return -6;
	}

	begin_cpu_access = *(int (**)(void *, long, long))(ctx + 0x30);
	end_cpu_access = *(int (**)(void *, long, long))(ctx + 0x34);
	mutex_lock = *(int (**)(void *))(ctx + 0x40);
	mutex_unlock = *(int (**)(void *))(ctx + 0x44);
	hw_proc = *(void (**)(void *, int))(ctx + 0x48);

	mutex_lock(*(void **)(nne_net_handle + 4));

	ret = nne_pre_process_ForInterrupt(ctx, nne_net_handle, input_blobs,
					   nne_net_handle + 0xbc);
	if (ret < 0) {
		log("NNE_Run_Interrupt: nne_pre_process error.\n");
		goto unlock;
	}

	dma = *(u32 **)(nne_net_handle + 0x88);
	begin_cpu_access((void *)dma[0], dma[2], dma[3]);
	end_cpu_access((void *)dma[0], dma[2], dma[3]);

	blob_table = *(u8 **)(nne_net_handle + 0x78);
	reg_value = *(u8 **)(nne_net_handle + 0x4a0);

	for (group = 0; group < *(u16 *)(nne_net_handle + 0x490); group++) {
		group_first = (*(u16 **)(nne_net_handle + 0x494))[group];
		group_last = (*(u16 **)(nne_net_handle + 0x498))[group];

		for (layer = group_first; layer <= group_last; layer++) {
			src = *(u8 **)(nne_net_handle + 0x7c) + layer * 0x40;
			memcpy(op, src, sizeof(op));
			op_type = *(u16 *)(src + 2);
			memcpy(layer_info,
			       *(u8 **)(nne_net_handle + 0xb8) + layer * 0x94,
			       sizeof(layer_info));

			switch (op_type) {
			case 1:
				continue;
			case 2:
				begin_cpu_access((void *)dma[0], dma[2], dma[3]);
				ret = nne_fun_global_pool_int(ctx, NNE_OP_WORDS(op),
							      NNE_LAYER_WORDS(layer_info),
							      blob_table);
				if (ret < 0) {
					log("NNE_Run_Interrupt Error: layer[%d] nne_fun_global_pool_int_opt() error.\n",
					    group);
					goto end_access;
				}
				break;
			case 3:
				begin_cpu_access((void *)dma[0], dma[2], dma[3]);
				ret = nne_fun_other_pool_int(ctx, NNE_OP_WORDS(op),
							     NNE_LAYER_WORDS(layer_info),
							     blob_table);
				if (ret < 0) {
					log("NNE_Run_Interrupt Error: layer[%d] nne_fun_other_pool_int() error.\n",
					    group);
					goto end_access;
				}
				break;
			case 4:
				begin_cpu_access((void *)dma[0], dma[2], dma[3]);
				ret = nne_fun_flatten_int(ctx, NNE_OP_WORDS(op),
							  NNE_LAYER_WORDS(layer_info),
							  blob_table);
				if (ret < 0) {
					log("NNE_Run_Interrupt Error: layer[%d] nne_fun_flatten_int() error.\n",
					    group);
					goto end_access;
				}
				break;
			case 5:
				begin_cpu_access((void *)dma[0], dma[2], dma[3]);
				ret = nne_fun_concat_shuffle_split_int(ctx, NNE_OP_WORDS(op),
								       NNE_LAYER_WORDS(layer_info),
								       blob_table);
				if (ret < 0) {
					log("NNE_Run_Interrupt Error: layer[%d] nne_fun_concat_shuffle_split_int() error.\n",
					    group);
					goto end_access;
				}
				break;
			case 6:
				begin_cpu_access((void *)dma[0], dma[2], dma[3]);
				ret = nne_fun_concat_shuffle_int(ctx, NNE_OP_WORDS(op),
								 NNE_LAYER_WORDS(layer_info),
								 blob_table);
				if (ret < 0) {
					log("NNE_Run_Interrupt Error: layer[%d] nne_fun_concat_shuffle_int() error.\n",
					    group);
					goto end_access;
				}
				break;
			case 0x13:
				begin_cpu_access((void *)dma[0], dma[2], dma[3]);
				ret = nne_fun_concat_h_int(ctx, NNE_OP_WORDS(op),
							   NNE_LAYER_WORDS(layer_info),
							   blob_table);
				if (ret < 0) {
					log("NNE_Run_Interrupt Error: layer[%d] nne_driver_concat_h() error.\n",
					    group);
					goto end_access;
				}
				break;
			case 8:
				mutex_lock(*(void **)(ctx + 0x58));
				ret = h322d_dm_resize_w_test2(ctx, NNE_OP_WORDS(op),
							      NNE_LAYER_WORDS(layer_info),
							      blob_table);
				if (ret < 0) {
					log("NNE_Run_Interrupt_DM Error: cpu_group_%d_%d h322d_dm_resize_w() error.\n",
					    group, layer);
					goto unlock;
				}
				mutex_unlock(*(void **)(ctx + 0x58));
				continue;
			case 0xa:
				begin_cpu_access((void *)dma[0], dma[2], dma[3]);
				ret = nne_fun_reshape_int(ctx, NNE_OP_WORDS(op),
							  NNE_LAYER_WORDS(layer_info),
							  blob_table);
				if (ret < 0) {
					log("NNE_Run_Interrupt Error: layer[%d] nne_fun_reshape_int() error.\n",
					    group);
					goto end_access;
				}
				break;
			case 0xc:
				begin_cpu_access((void *)dma[0], dma[2], dma[3]);
				ret = nne_fun_padding_int(ctx, NNE_OP_WORDS(op),
							  NNE_LAYER_WORDS(layer_info),
							  blob_table);
				if (ret < 0) {
					log("NNE_Run_Interrupt Error: layer[%d] nne_fun_padding_int() error.\n",
					    group);
					goto end_access;
				}
				break;
			case 0xf:
				begin_cpu_access((void *)dma[0], dma[2], dma[3]);
				ret = nne_fun_slice_int(ctx, NNE_OP_WORDS(op),
							NNE_LAYER_WORDS(layer_info),
							blob_table);
				if (ret < 0) {
					log("NNE_Run_Interrupt Error: layer[%d] nne_fun_slice_int() error.\n",
					    group);
					goto end_access;
				}
				break;
			case 0x11:
				begin_cpu_access((void *)dma[0], dma[2], dma[3]);
				ret = nne_fun_split_h_int(ctx, NNE_OP_WORDS(op),
							  NNE_LAYER_WORDS(layer_info),
							  blob_table);
				if (ret < 0) {
					log("NNE_Run_Interrupt Error: layer[%d] nne_fun_split_h_int() error.\n",
					    group);
					goto end_access;
				}
				break;
			case 0x15:
				begin_cpu_access((void *)dma[0], dma[2], dma[3]);
				ret = nne_fun_transpose_int(ctx, NNE_OP_WORDS(op),
							    NNE_LAYER_WORDS(layer_info),
							    blob_table);
				if (ret < 0) {
					log("NNE_Run_Interrupt Error: layer[%d] nne_fun_transpose_int() error.\n",
					    group);
					goto unlock_global;
				}
				break;
			case 0x16:
				begin_cpu_access((void *)dma[0], dma[2], dma[3]);
				ret = nne_fun_split_w_cpu_int(ctx, NNE_OP_WORDS(op),
							      NNE_LAYER_WORDS(layer_info),
							      blob_table);
				if (ret < 0) {
					log("NNE_Run_Interrupt Error: layer[%d] nne_fun_split_w_cpu_int() error.\n",
					    group);
					goto unlock_global;
				}
				break;
			case 0x17:
				begin_cpu_access((void *)dma[0], dma[2], dma[3]);
				ret = nne_fun_concat_w_cpu_int(ctx, NNE_OP_WORDS(op),
							       NNE_LAYER_WORDS(layer_info),
							       blob_table);
				if (ret < 0) {
					log("NNE_Run_Interrupt Error: layer[%d] nne_fun_concat_w_cpu_int() error.\n",
					    group);
					goto unlock_global;
				}
				break;
			default:
				log("NNE_Run_Interrupt Error: layer[%d] op_type error.\n",
				    group);
				ret = -1;
				goto unlock_global;
			}
			end_cpu_access((void *)dma[0], dma[2], dma[3]);
		}

		if (group < *(u16 *)(nne_net_handle + 0x490) - 1) {
			hw_first = group_first + 1;
			hw_last = (*(u16 **)(nne_net_handle + 0x494))[group + 1] - 1;
		} else {
			if (group_last >= *(u32 *)(nne_net_handle + 0x40) - 1)
				break;
			hw_first = group_last + 1;
			hw_last = *(u32 *)(nne_net_handle + 0x40) - 1;
		}

		reg_value_group = 0;
		for (layer = hw_first; layer <= hw_last; layer++)
			reg_value_group += (*(u16 **)(nne_net_handle + 0x49c))[layer];

		mutex_lock(*(void **)(ctx + 0x58));
		hw_proc(reg_value, reg_value_group);
		mutex_unlock(*(void **)(ctx + 0x58));
		reg_value += reg_value_group * 0x28;
	}

	blob_cnt = *(u32 *)(nne_net_handle + 0x2a0);
	*(u32 *)output_blobs = blob_cnt;
	for (n = 0; n != blob_cnt; n++) {
		src = nne_net_handle + 0x2a4 + n * 0x28;
		dst = (u8 *)output_blobs + 4 + n * 0x28;
		*(u32 *)dst = *(u32 *)src;
		*(u32 *)(dst + 4) = *(u32 *)(src + 4);
		*(u32 *)(dst + 0xc) = *(u32 *)(src + 0xc);
		*(u32 *)(dst + 0x10) = *(u32 *)(src + 0x10);
		*(u32 *)(dst + 0x14) = *(u32 *)(src + 0x14);
		*(u32 *)(dst + 8) = *(u32 *)(src + 8);
		*(u32 *)(dst + 0x18) = *(u32 *)(src + 0x18);
		*(u32 *)(dst + 0x1c) = *(u32 *)(src + 0x1c);
		*(u32 *)(dst + 0x20) = *(u32 *)(src + 0x20);
		*(u32 *)(dst + 0x24) = 0;
	}
	ret = 0;
	goto unlock;

end_access:
	end_cpu_access((void *)dma[0], dma[2], dma[3]);
unlock:
	mutex_unlock(*(void **)(nne_net_handle + 4));
	return ret;

unlock_global:
	mutex_unlock(*(void **)(ctx + 0x58));
	return ret;
}

/*
 * Runs every layer of the network in order, hardware and CPU ones alike, then
 * copies the output blob descriptors out.
 *
 * nne_net_handle: +0x00 self address, +0x04 channel mutex, +0x40 layer count,
 * +0x78 blob table, +0x7c ops (0x40 bytes each, u16 type at +2), +0x88 DMA
 * buffer (+0 address, +8 size, +0xc fd), +0xb8 layer blocks (0x94 bytes each),
 * +0xbc input blobs, +0x2a0 output blob count, then 0x28-byte blobs.
 * The callback names come from the npu_cb_* functions given to NNE_Init.
 *
 * Suspected vendor bugs, kept:
 * - a failed type 2 (global pool) is logged, but the run goes on and can still
 *   return 0; end_cpu_access is called twice for that layer
 * - type 0xc (padding) calls end_cpu_access twice, whether it fails or not
 * - a failure of type 0x15, 0x16 or 0x17 unlocks the global mutex at ctx +0x58,
 *   which this function never takes, leaves the channel mutex locked, and skips
 *   end_cpu_access
 *
 * Uncertain: type 1 does nothing here and its name is not known.
 */
int NNE_Run(u8 *nne_net_handle, void *input_blobs, void *output_blobs)
{
	u8 *ctx = nne_handle;
	void (*log)(const char *fmt, ...);
	int (*begin_cpu_access)(void *addr, long size, long fd);
	int (*end_cpu_access)(void *addr, long size, long fd);
	int (*mutex_lock)(void *mutex);
	int (*mutex_unlock)(void *mutex);
	u32 layer_info[37];
	const u32 *op;
	const u8 *layer_src;
	u32 *dma;
	u8 *blob_table;
	u8 *src;
	u8 *dst;
	u32 layer;
	u32 blob_cnt;
	u32 n;
	int ret;

	if (!ctx || ctx != *(u8 **)ctx)
		return -6;

	log = *(void (**)(const char *, ...))(ctx + 8);
	if (!input_blobs || !output_blobs) {
		log("NNE_Run: ((input_blobs == NULL) || (output_blobs == NULL))\n");
		return -6;
	}
	if (!nne_net_handle) {
		log("NNE_Run: NULL == nne_net_handle.\n");
		return -6;
	}
	if (nne_net_handle != *(u8 **)nne_net_handle) {
		log("NNE_Run: net_handle->self_addr error .\n");
		return -6;
	}

	begin_cpu_access = *(int (**)(void *, long, long))(ctx + 0x30);
	end_cpu_access = *(int (**)(void *, long, long))(ctx + 0x34);
	mutex_lock = *(int (**)(void *))(ctx + 0x40);
	mutex_unlock = *(int (**)(void *))(ctx + 0x44);

	mutex_lock(*(void **)(nne_net_handle + 4));

	ret = nne_pre_process(ctx, nne_net_handle, input_blobs,
			      nne_net_handle + 0xbc);
	if (ret < 0) {
		log("NNE_Run: nne_pre_process error.\n");
		goto unlock;
	}

	dma = *(u32 **)(nne_net_handle + 0x88);
	begin_cpu_access((void *)dma[0], dma[2], dma[3]);
	end_cpu_access((void *)dma[0], dma[2], dma[3]);

	blob_table = *(u8 **)(nne_net_handle + 0x78);

	for (layer = 0; layer < *(u32 *)(nne_net_handle + 0x40); layer++) {
		op = (const u32 *)(*(u8 **)(nne_net_handle + 0x7c) + layer * 0x40);
		layer_src = *(u8 **)(nne_net_handle + 0xb8) + layer * 0x94;

		switch (*(const u16 *)((const u8 *)op + 2)) {
		case 1:
			continue;

		/* hardware layers */
		case 0:
			memcpy(layer_info, layer_src, sizeof(layer_info));
			ret = cnn_driver(ctx, NNE_OP_WORDS(op),
				NNE_LAYER_WORDS(layer_info), blob_table);
			if (ret < 0) {
				log("NNE_Run Error: layer[%d] cnn_driver() error.\n",
				    layer);
				goto unlock;
			}
			continue;
		case 7:
			memcpy(layer_info, layer_src, sizeof(layer_info));
			ret = nne_driver_concat_c(ctx, NNE_OP_WORDS(op),
				NNE_LAYER_WORDS(layer_info), blob_table);
			if (ret < 0) {
				log("NNE_Run Error: layer[%d] nne_driver_concat_c() error.\n",
				    layer);
				goto unlock;
			}
			continue;
		case 0x14:
			memcpy(layer_info, layer_src, sizeof(layer_info));
			ret = nne_driver_concat_w(ctx, NNE_OP_WORDS(op),
				NNE_LAYER_WORDS(layer_info), blob_table);
			if (ret < 0) {
				log("NNE_Run Error: layer[%d] nne_driver_concat_w() error.\n",
				    layer);
				goto unlock;
			}
			continue;
		case 9:
			memcpy(layer_info, layer_src, sizeof(layer_info));
			ret = nne_driver_resize_h(ctx, NNE_OP_WORDS(op),
				NNE_LAYER_WORDS(layer_info), blob_table);
			if (ret < 0) {
				log("NNE_Run Error: layer[%d] nne_driver_resize_h() error.\n",
				    layer);
				goto unlock;
			}
			continue;
		case 0xe:
			memcpy(layer_info, layer_src, sizeof(layer_info));
			ret = nne_driver_build_concat_group(ctx, NNE_OP_WORDS(op),
				NNE_LAYER_WORDS(layer_info), blob_table);
			if (ret < 0) {
				log("NNE_Run Error: layer[%d] nne_driver_build_concat_group() error.\n",
				    layer);
				goto unlock;
			}
			continue;
		case 0x10:
			memcpy(layer_info, layer_src, sizeof(layer_info));
			ret = nne_driver_split_c(ctx, NNE_OP_WORDS(op),
				NNE_LAYER_WORDS(layer_info), blob_table);
			if (ret < 0) {
				log("NNE_Run Error: layer[%d] nne_driver_split_c() error.\n",
				    layer);
				goto unlock;
			}
			continue;
		case 0x12:
			memcpy(layer_info, layer_src, sizeof(layer_info));
			ret = nne_driver_split_w(ctx, NNE_OP_WORDS(op),
				NNE_LAYER_WORDS(layer_info), blob_table);
			if (ret < 0) {
				log("NNE_Run Error: layer[%d] nne_driver_split_w() error.\n",
				    layer);
				goto unlock;
			}
			continue;

		/* CPU layers */
		case 2:
			begin_cpu_access((void *)dma[0], dma[2], dma[3]);
			memcpy(layer_info, layer_src, sizeof(layer_info));
			ret = nne_fun_global_pool_int(ctx, NNE_OP_WORDS(op),
				NNE_LAYER_WORDS(layer_info), blob_table);
			if (ret < 0) {
				log("NNE_Run Error: layer[%d] nne_fun_global_pool_int_opt() error.\n",
				    layer);
				/* no exit here, unlike every other type */
				end_cpu_access((void *)dma[0], dma[2], dma[3]);
			}
			break;
		case 3:
			begin_cpu_access((void *)dma[0], dma[2], dma[3]);
			memcpy(layer_info, layer_src, sizeof(layer_info));
			ret = nne_fun_other_pool_int(ctx, NNE_OP_WORDS(op),
				NNE_LAYER_WORDS(layer_info), blob_table);
			if (ret < 0) {
				log("NNE_Run Error: layer[%d] nne_fun_other_pool_int() error.\n",
				    layer);
				goto end_access;
			}
			break;
		case 4:
			begin_cpu_access((void *)dma[0], dma[2], dma[3]);
			memcpy(layer_info, layer_src, sizeof(layer_info));
			ret = nne_fun_flatten_int(ctx, NNE_OP_WORDS(op),
				NNE_LAYER_WORDS(layer_info), blob_table);
			if (ret < 0) {
				log("NNE_Run Error: layer[%d] nne_fun_flatten_int() error.\n",
				    layer);
				goto end_access;
			}
			break;
		case 5:
			begin_cpu_access((void *)dma[0], dma[2], dma[3]);
			memcpy(layer_info, layer_src, sizeof(layer_info));
			ret = nne_fun_concat_shuffle_split_int(ctx, NNE_OP_WORDS(op),
				NNE_LAYER_WORDS(layer_info), blob_table);
			if (ret < 0) {
				log("NNE_Run Error: layer[%d] nne_fun_concat_shuffle_split_int() error.\n",
				    layer);
				goto end_access;
			}
			break;
		case 6:
			begin_cpu_access((void *)dma[0], dma[2], dma[3]);
			memcpy(layer_info, layer_src, sizeof(layer_info));
			ret = nne_fun_concat_shuffle_int(ctx, NNE_OP_WORDS(op),
				NNE_LAYER_WORDS(layer_info), blob_table);
			if (ret < 0) {
				log("NNE_Run Error: layer[%d] nne_fun_concat_shuffle_int() error.\n",
				    layer);
				goto end_access;
			}
			break;
		case 0x13:
			begin_cpu_access((void *)dma[0], dma[2], dma[3]);
			memcpy(layer_info, layer_src, sizeof(layer_info));
			ret = nne_fun_concat_h_int(ctx, NNE_OP_WORDS(op),
				NNE_LAYER_WORDS(layer_info), blob_table);
			if (ret < 0) {
				log("NNE_Run Error: layer[%d] nne_driver_concat_h() error.\n",
				    layer);
				goto end_access;
			}
			break;
		case 8:
			begin_cpu_access((void *)dma[0], dma[2], dma[3]);
			memcpy(layer_info, layer_src, sizeof(layer_info));
			ret = nne_fun_resize_w_int(ctx, NNE_OP_WORDS(op),
				NNE_LAYER_WORDS(layer_info), blob_table);
			if (ret < 0) {
				log("NNE_Run Error: layer[%d] nne_fun_resize_w_int() error.\n",
				    layer);
				goto end_access;
			}
			break;
		case 0xa:
			begin_cpu_access((void *)dma[0], dma[2], dma[3]);
			memcpy(layer_info, layer_src, sizeof(layer_info));
			ret = nne_fun_reshape_int(ctx, NNE_OP_WORDS(op),
				NNE_LAYER_WORDS(layer_info), blob_table);
			if (ret < 0) {
				log("NNE_Run Error: layer[%d] nne_fun_reshape_int() error.\n",
				    layer);
				goto end_access;
			}
			break;
		case 0xc:
			begin_cpu_access((void *)dma[0], dma[2], dma[3]);
			memcpy(layer_info, layer_src, sizeof(layer_info));
			ret = nne_fun_padding_int(ctx, NNE_OP_WORDS(op),
				NNE_LAYER_WORDS(layer_info), blob_table);
			end_cpu_access((void *)dma[0], dma[2], dma[3]);
			if (ret < 0) {
				log("NNE_Run Error: layer[%d] nne_fun_padding_int() error.\n",
				    layer);
				goto end_access;
			}
			break;
		case 0xf:
			begin_cpu_access((void *)dma[0], dma[2], dma[3]);
			memcpy(layer_info, layer_src, sizeof(layer_info));
			ret = nne_fun_slice_int(ctx, NNE_OP_WORDS(op),
				NNE_LAYER_WORDS(layer_info), blob_table);
			if (ret < 0) {
				log("NNE_Run Error: layer[%d] nne_fun_slice_int() error.\n",
				    layer);
				goto end_access;
			}
			break;
		case 0x11:
			begin_cpu_access((void *)dma[0], dma[2], dma[3]);
			memcpy(layer_info, layer_src, sizeof(layer_info));
			ret = nne_fun_split_h_int(ctx, NNE_OP_WORDS(op),
				NNE_LAYER_WORDS(layer_info), blob_table);
			if (ret < 0) {
				log("NNE_Run Error: layer[%d] nne_fun_split_h_int() error.\n",
				    layer);
				goto end_access;
			}
			break;
		case 0x15:
			begin_cpu_access((void *)dma[0], dma[2], dma[3]);
			memcpy(layer_info, layer_src, sizeof(layer_info));
			ret = nne_fun_transpose_int(ctx, NNE_OP_WORDS(op),
				NNE_LAYER_WORDS(layer_info), blob_table);
			if (ret < 0) {
				log("NNE_Run Error: layer[%d] nne_fun_transpose_int() error.\n",
				    layer);
				goto unlock_global;
			}
			break;
		case 0x16:
			begin_cpu_access((void *)dma[0], dma[2], dma[3]);
			memcpy(layer_info, layer_src, sizeof(layer_info));
			ret = nne_fun_split_w_cpu_int(ctx, NNE_OP_WORDS(op),
				NNE_LAYER_WORDS(layer_info), blob_table);
			if (ret < 0) {
				log("NNE_Run Error: layer[%d] nne_fun_split_w_cpu_int() error.\n",
				    layer);
				goto unlock_global;
			}
			break;
		case 0x17:
			begin_cpu_access((void *)dma[0], dma[2], dma[3]);
			memcpy(layer_info, layer_src, sizeof(layer_info));
			ret = nne_fun_concat_w_cpu_int(ctx, NNE_OP_WORDS(op),
				NNE_LAYER_WORDS(layer_info), blob_table);
			if (ret < 0) {
				log("NNE_Run Error: layer[%d] nne_fun_concat_w_cpu_int() error.\n",
				    layer);
				goto unlock_global;
			}
			break;

		default:
			log("NNE_Run Error: layer[%d] op_type error.\n",
			    layer);
			ret = -1;
			goto unlock;
		}
		end_cpu_access((void *)dma[0], dma[2], dma[3]);
	}

	blob_cnt = *(u32 *)(nne_net_handle + 0x2a0);
	*(u32 *)output_blobs = blob_cnt;
	for (n = 0; n != blob_cnt; n++) {
		src = nne_net_handle + 0x2a4 + n * 0x28;
		dst = (u8 *)output_blobs + 4 + n * 0x28;
		*(u32 *)dst = *(u32 *)src;
		*(u32 *)(dst + 4) = *(u32 *)(src + 4);
		*(u32 *)(dst + 0xc) = *(u32 *)(src + 0xc);
		*(u32 *)(dst + 0x10) = *(u32 *)(src + 0x10);
		*(u32 *)(dst + 0x14) = *(u32 *)(src + 0x14);
		*(u32 *)(dst + 8) = *(u32 *)(src + 8);
		*(u32 *)(dst + 0x18) = *(u32 *)(src + 0x18);
		*(u32 *)(dst + 0x1c) = *(u32 *)(src + 0x1c);
		*(u32 *)(dst + 0x20) = *(u32 *)(src + 0x20);
		*(u32 *)(dst + 0x24) = 0;
	}
	ret = 0;
	goto unlock;

end_access:
	end_cpu_access((void *)dma[0], dma[2], dma[3]);
unlock:
	mutex_unlock(*(void **)(nne_net_handle + 4));
	return ret;

unlock_global:
	mutex_unlock(*(void **)(ctx + 0x58));
	return ret;
}

int NNE_Get_Model_Header(u32 *handle, u32 *header)
{
	if (!handle || handle != (u32 *)handle[0])
		return -6;
	header[0] = handle[2];
	header[1] = handle[3];
	header[2] = handle[4];
	header[3] = handle[5];
	header[4] = handle[6];
	header[5] = handle[7];
	header[6] = handle[8];
	return 0;
}

const char *NNE_Get_Lib_Version(void)
{
	return "libak_nne_h322ls_V1.01.04";
}

#define DM_LAYER_ARGS							\
	ctx,								\
	op[0], op[1], op[2], op[3], op[4], op[5], op[6], op[7],		\
	op[8], op[9], op[10], op[11], op[12], op[13], op[14], op[15],	\
	layer[0], layer[1], layer[2], layer[3], layer[4], layer[5],	\
	layer[6], layer[7], layer[8], layer[9], layer[10], layer[11],	\
	layer[12], layer[13], layer[14], layer[15], layer[16], layer[17], \
	layer[18], layer[19], layer[20], layer[21], layer[22], layer[23], \
	layer[24], layer[25], layer[26], layer[27], layer[28], layer[29], \
	layer[30], layer[31], layer[32], layer[33], layer[34], layer[35], \
	layer[36], *(u8 **)(handle + 0x78)

#define DM_BEGIN_CPU_ACCESS(buf)					\
	do {								\
		u32 *buf_ = (buf);					\
									\
		(*(void (**)(u32, u32, u32))(ctx + 0x30))(buf_[0],	\
						buf_[2], buf_[3]);	\
	} while (0)

#define DM_END_CPU_ACCESS(buf)						\
	do {								\
		u32 *buf_ = (buf);					\
									\
		(*(void (**)(u32, u32, u32))(ctx + 0x34))(buf_[0],	\
						buf_[2], buf_[3]);	\
	} while (0)

#define DM_FREE_FIELD(free_cb, offset)					\
	do {								\
		if (*(void **)(handle + (offset))) {			\
			free_cb(*(void **)(handle + (offset)));		\
			*(void **)(handle + (offset)) = NULL;		\
		}							\
	} while (0)

/*
 * Run a network on the BPP engine with feature memory that lives only for this
 * call: allocate the buffers, build the register blocks and the BPP jobs, run
 * the groups as NNE_Run_BPP() does, copy the outputs out, free everything.
 *
 * ctx (g_bss_01b4): +0x08 printf, +0x0c malloc, +0x10 free, +0x1c dma_malloc,
 * +0x20 dma_free, +0x30 begin_cpu_access, +0x34 end_cpu_access, +0x40
 * mutex_lock, +0x44 mutex_unlock, +0x58 its mutex.
 *
 * Handle (built by NNE_Create_CH_From_Model_Buffer_DynamicMemory()): +0x38
 * buffer count, +0x3c blob count, +0x40 layer count, +0x44 input count,
 * +0x4c/+0x50/+0x54 input size, +0x78 blob table, +0x7c layer table, +0x80
 * input and +0x84 output blob ids, +0x88 hw_feature_buffer {virtual address,
 * physical address, size, fd}, +0x8c hw_buffer_addr, +0x90 sw_buffer_addr,
 * +0x94 hw_input_addr, +0x98 hw_output_addr, +0x9c sw_input_addr, +0xa0
 * sw_output_addr, +0xb8 layer_info_ext_all, +0xbc input blobs, +0x2a0 output
 * blobs, +0x484 count and +0x488 list of the layers that read the input frame,
 * +0x490 group count, +0x494/+0x498 first and last cpu layer of each group,
 * +0x49c register blocks per layer, +0x4a0 p_net_reg_value, +0x4a4
 * p_net_reg_IsInputAddr, +0x4a8 register block count, +0x4ac/+0x4b0 input
 * frame address, +0x4b4 feature buffer size, +0x4b8 buffer offsets, +0x4c8 job
 * list.
 *
 * Job (node_bpp, 0x1c bytes): {bpp_instruction_buf, bpp_respose_buf,
 * instruction size, response size, block count, group, next}.
 *
 * The stock code passes the layer records by value, and writes back fields of
 * its copy that have not changed; here they are plain words.
 *
 * Vendor bugs, kept:
 * - when a get_reg_info_*() call fails, or a layer type is unknown while
 *   running, the function returns -1 without freeing the buffers. The first
 *   case also leaves the ctx mutex locked;
 * - when layer types 21 to 23 fail, the buffers are not freed either, and
 *   end_cpu_access is skipped;
 * - when the job list has ended, each further group unlocks the ctx mutex, and
 *   so does a job without buffers; the exit path then unlocks it again.
 *
 * Uncertain: the meaning of the BPP instruction words (0x4, 0x40008, 0x10000,
 * 1) and of the 0x60000000 flag in the size given to dma_malloc.
 */
int NNE_Run_BPP_DM_DynamicMemory(u8 *nne_net_handle, void *input_blobs,
				 void *output_blobs)
{
	/* Register offsets, in the order the BPP engine writes them. */
	static const u32 reg_offset[12] = {
		0x00, 0x04, 0x08, 0x0c, 0x10, 0x14,
		0x18, 0x1c, 0x20, 0x24, 0x28, 0x00,
	};
	u8 *ctx = nne_handle;
	u8 *handle = nne_net_handle;
	int (*log)(const char *fmt, ...);
	void *(*malloc_fn)(u32 size);
	void (*free_fn)(void *ptr);
	void *(*dma_malloc)(u32 size);
	void (*dma_free)(void *ptr);
	void (*mutex_unlock)(void *mutex);
	const char *err;
	u32 op[16];
	u32 layer[37];
	u8 *opb = (u8 *)op;
	u8 *blob_table;
	u8 *blob;
	u32 *buf;
	u32 *regs;
	u32 *job;
	u32 **job_link;
	u32 *instr;
	u32 *p;
	u32 *out;
	u32 *in_blob;
	u32 *out_blob;
	u32 size;
	u32 total;
	u32 base;
	u32 done;
	u32 blocks;
	u32 words;
	u32 cnt;
	u32 pos;
	u32 idx;
	u32 max_m2;
	u32 max_m3;
	u32 max_m;
	u32 n;
	u32 l;
	u16 in_cnt;
	u16 out_cnt;
	u16 conv_kn;
	u16 img_w;
	u16 first_layer;
	u16 last_layer;
	u16 last_cpu;
	int job_group;
	int group;
	int last;
	int i;
	int j;
	int k;
	int ret;

	if (!ctx || ctx != *(u8 **)ctx)
		return -6;

	log = *(int (**)(const char *, ...))(ctx + 0x08);
	if (!input_blobs || !output_blobs) {
		log("NNE_Run_BPP_DM_DynamicMemory: ((input_blobs == NULL) || (output_blobs == NULL))\n");
		return -6;
	}
	if (!handle) {
		log("NNE_Run_BPP_DM_DynamicMemory: NULL == nne_net_handle.\n");
		return -6;
	}
	if (handle != *(u8 **)handle) {
		log("NNE_Run_BPP_DM_DynamicMemory: net_handle->self_addr error .\n");
		return -6;
	}

	malloc_fn = *(void *(**)(u32))(ctx + 0x0c);
	free_fn = *(void (**)(void *))(ctx + 0x10);
	dma_malloc = *(void *(**)(u32))(ctx + 0x1c);
	dma_free = *(void (**)(void *))(ctx + 0x20);
	mutex_unlock = *(void (**)(void *))(ctx + 0x44);

	(*(void (**)(void *))(ctx + 0x40))(*(void **)(ctx + 0x58));

	/* Feature memory and the address of every buffer in it. */
	size = *(u32 *)(handle + 0x4b4);
	if (size >> 28) {
		log("NNE_Run_BPP_DM_DynamicMemory: buffer_total_size is too large.\n");
		ret = -1;
		goto cleanup;
	}
	buf = dma_malloc(size | 0x60000000);
	*(u32 **)(handle + 0x88) = buf;
	if (!buf) {
		log("NNE_Run_BPP_DM_DynamicMemory:\t(net_handle->hw_feature_buffer == NULL).\n");
		ret = -1;
		goto cleanup;
	}
	memset((void *)buf[0], 0, *(u32 *)(handle + 0x4b4));

	*(u32 **)(handle + 0x8c) = malloc_fn(*(u32 *)(handle + 0x38) * 4);
	if (!*(u32 **)(handle + 0x8c)) {
		log("NNE_Run_BPP_DM_DynamicMemory:\t(net_handle->hw_buffer_addr == NULL).\n");
		ret = -1;
		goto cleanup;
	}
	*(u32 **)(handle + 0x90) = malloc_fn(*(u32 *)(handle + 0x38) * 4);
	if (!*(u32 **)(handle + 0x90)) {
		log("NNE_Run_BPP_DM_DynamicMemory:\t(net_handle->sw_buffer_addr == NULL).\n");
		ret = -1;
		goto cleanup;
	}
	for (n = 0; n < *(u32 *)(handle + 0x38); n++) {
		(*(u32 **)(handle + 0x8c))[n] =
			(*(u32 **)(handle + 0x4b8))[n] +
			(*(u32 **)(handle + 0x88))[1];
		(*(u32 **)(handle + 0x90))[n] =
			(*(u32 **)(handle + 0x88))[0] +
			(*(u32 **)(handle + 0x4b8))[n];
	}

	/* Addresses of the inputs and outputs of each layer, eight per layer. */
	*(u32 **)(handle + 0x94) = malloc_fn(*(u32 *)(handle + 0x40) * 0x20);
	if (!*(u32 **)(handle + 0x94)) {
		log("NNE_Run_BPP_DM_DynamicMemory:\t(net_handle->hw_input_addr == NULL).\n");
		ret = -2;
		goto cleanup;
	}
	memset(*(void **)(handle + 0x94), 0, *(u32 *)(handle + 0x40) * 0x20);
	*(u32 **)(handle + 0x98) = malloc_fn(*(u32 *)(handle + 0x40) * 0x20);
	if (!*(u32 **)(handle + 0x98)) {
		log("NNE_Run_BPP_DM_DynamicMemory:\t(net_handle->hw_output_addr == NULL).\n");
		ret = -2;
		goto cleanup;
	}
	memset(*(void **)(handle + 0x98), 0, *(u32 *)(handle + 0x40) * 0x20);
	*(u32 **)(handle + 0x9c) = malloc_fn(*(u32 *)(handle + 0x40) * 0x20);
	if (!*(u32 **)(handle + 0x9c)) {
		log("NNE_Run_BPP_DM_DynamicMemory:\t(net_handle->sw_input_addr == NULL).\n");
		ret = -2;
		goto cleanup;
	}
	memset(*(void **)(handle + 0x9c), 0, *(u32 *)(handle + 0x40) * 0x20);
	*(u32 **)(handle + 0xa0) = malloc_fn(*(u32 *)(handle + 0x40) * 0x20);
	if (!*(u32 **)(handle + 0xa0)) {
		log("NNE_Run_BPP_DM_DynamicMemory:\t(net_handle->sw_output_addr == NULL).\n");
		ret = -2;
		goto cleanup;
	}
	memset(*(void **)(handle + 0xa0), 0, *(u32 *)(handle + 0x40) * 0x20);

	for (l = 0; l < *(u32 *)(handle + 0x40); l++) {
		memcpy(op, *(u8 **)(handle + 0x7c) + l * 0x40, 0x40);
		in_cnt = *(u16 *)(opb + 4);
		out_cnt = *(u16 *)(opb + 6);
		blob_table = *(u8 **)(handle + 0x78);
		for (j = 0; j < in_cnt; j++) {
			blob = blob_table + ((s16 *)(opb + 8))[j] * 0x10;
			idx = *(u16 *)(blob + 8);
			(*(u32 **)(handle + 0x94))[l * 8 + j] =
				(*(u32 **)(handle + 0x8c))[idx];
			(*(u32 **)(handle + 0x9c))[l * 8 + j] =
				(*(u32 **)(handle + 0x90))[idx];
		}
		for (j = 0; j < out_cnt; j++) {
			blob = blob_table + ((s16 *)(opb + 0x18))[j] * 0x10;
			idx = *(u16 *)(blob + 8);
			(*(u32 **)(handle + 0x98))[l * 8 + j] =
				(*(u32 **)(handle + 0x8c))[idx];
			(*(u32 **)(handle + 0xa0))[l * 8 + j] =
				(*(u32 **)(handle + 0x90))[idx];
		}
	}

	*(void **)(handle + 0xb8) = malloc_fn(*(u32 *)(handle + 0x40) * 0x94);
	if (!*(void **)(handle + 0xb8)) {
		log("NNE_Run_BPP_DM_DynamicMemory:\t(net_handle->layer_info_ext_all == NULL).\n");
		ret = -2;
		goto cleanup;
	}
	ret = nne_set_layer_info_ext_all(ctx, handle);
	if (ret < 0) {
		log("NNE_Create_CH_From_Model_Buffer:\tnne_set_layer_info_ext_all error.\n");
		goto cleanup;
	}

	/* Input blob vector: the count, then 0x28-byte blobs. */
	cnt = *(u32 *)(handle + 0x44);
	*(u32 *)(handle + 0xbc) = cnt;
	in_blob = (u32 *)(handle + 0xc0);
	for (n = 0; n != cnt; n++) {
		blob = *(u8 **)(handle + 0x78) +
		       (*(u32 **)(handle + 0x80))[n] * 0x10;
		idx = *(u16 *)(blob + 8);
		in_blob[0] = (*(u32 **)(handle + 0x90))[idx];
		in_blob[1] = (*(u32 **)(handle + 0x8c))[idx];
		in_blob[2] = *(u32 *)(handle + 0x4c) * *(u32 *)(handle + 0x50) *
			     *(u32 *)(handle + 0x54);
		in_blob[3] = *(u32 *)(handle + 0x4c);
		in_blob[4] = *(u32 *)(handle + 0x50);
		in_blob[5] = *(u32 *)(handle + 0x54);
		in_blob[6] = 1;
		in_blob[7] = 0;
		in_blob[8] = 2;
		in_blob[9] = 0;
		in_blob += 10;
	}

	/* The first blob of kind 1 holds the input frame. */
	for (n = 0; n != *(u32 *)(handle + 0x3c); n++) {
		blob = *(u8 **)(handle + 0x78) + n * 0x10;
		if (*(u16 *)(blob + 0xa) == 1) {
			idx = *(u16 *)(blob + 8);
			*(u32 *)(handle + 0x4ac) =
				(*(u32 **)(handle + 0x8c))[idx];
			*(u32 *)(handle + 0x4b0) = *(u32 *)(handle + 0x4ac);
			break;
		}
	}

	/* Register blocks, 0x28 bytes each. */
	total = 0;
	for (n = 0; n != *(u32 *)(handle + 0x40); n++)
		total += (*(u16 **)(handle + 0x49c))[n];
	*(u32 *)(handle + 0x4a8) = total;
	*(u32 **)(handle + 0x4a0) = malloc_fn(total * 0x28);
	if (!*(u32 **)(handle + 0x4a0)) {
		log("nne_interrupt_reg_init: (net_handle->p_net_reg_value == NULL)\n");
		ret = -2;
		goto cleanup;
	}
	*(u8 **)(handle + 0x4a4) = malloc_fn(total);
	if (!*(u8 **)(handle + 0x4a4)) {
		log("nne_interrupt_reg_init: (net_handle->p_net_reg_IsInputAddr == NULL)\n");
		ret = -2;
		goto cleanup;
	}
	memset(*(u8 **)(handle + 0x4a4), 0, total);

	/* Mark the blocks of the layers that read the input frame. */
	pos = 0;
	for (l = 0; l < *(u32 *)(handle + 0x40); l++) {
		cnt = (*(u16 **)(handle + 0x49c))[l];
		for (j = 0; j < *(int *)(handle + 0x484); j++) {
			if ((*(u32 **)(handle + 0x488))[j] != l)
				continue;
			for (k = 0; k < (int)cnt; k++)
				(*(u8 **)(handle + 0x4a4))[pos + k] = 1;
		}
		pos += cnt;
	}

	regs = *(u32 **)(handle + 0x4a0);
	for (l = 0; l < *(u32 *)(handle + 0x40); l++) {
		memcpy(op, *(u8 **)(handle + 0x7c) + l * 0x40, 0x40);
		memcpy(layer, *(u8 **)(handle + 0xb8) + l * 0x94, 0x94);

		switch (*(u16 *)(opb + 2)) {
		case 0:
			if (opb[40] == 0) {
				ret = get_reg_info_mode_0(DM_LAYER_ARGS, regs);
				err = "nne_interrupt_reg_init:get_reg_info_mode_0 return error\n";
				break;
			}
			if (opb[40] != 1) {
				ret = get_reg_info_mode_2(DM_LAYER_ARGS, regs);
				err = "nne_interrupt_reg_init:get_reg_info_mode_2 return error\n";
				break;
			}
			conv_kn = *(u16 *)(opb + 44);
			blob_table = *(u8 **)(handle + 0x78);
			img_w = *(u16 *)(blob_table + *(s16 *)(opb + 8) * 16 + 2);
			max_m2 = get_max_kernel_m_table2(*(u16 *)(opb + 42));
			max_m3 = get_max_kernel_m_table3((u16)(img_w + opb[53]));
			max_m = (u16)(max_m2 < max_m3 ? max_m2 : max_m3);
			/* 1x1 kernel, no padding, no pooling, several passes */
			if (opb[41] == 1 && opb[53] == 0 && opb[54] == 0 &&
			    opb[55] == 0 && opb[56] == 0 && opb[58] == 0 &&
			    max_m < conv_kn && conv_kn <= 0x200) {
				ret = get_reg_info_mode_1_opt(DM_LAYER_ARGS, regs);
				err = "nne_interrupt_reg_init:get_reg_info_mode_1_opt return error\n";
				break;
			}
			ret = get_reg_info_mode_1(DM_LAYER_ARGS, regs);
			err = "nne_interrupt_reg_init:get_reg_info_mode_1 return error\n";
			break;
		case 7:
			ret = get_reg_info_concat_c(DM_LAYER_ARGS, regs);
			err = "nne_interrupt_reg_init:get_reg_info_concat_c return error\n";
			break;
		case 20:
			ret = get_reg_info_concat_w(DM_LAYER_ARGS, regs);
			err = "nne_interrupt_reg_init:get_reg_info_concat_w return error\n";
			break;
		case 16:
			ret = get_reg_info_split_c(DM_LAYER_ARGS, regs);
			err = "nne_interrupt_reg_init:get_reg_info_split_c return error\n";
			break;
		case 18:
			ret = get_reg_info_split_w(DM_LAYER_ARGS, regs);
			err = "nne_interrupt_reg_init:get_reg_info_split_w return error\n";
			break;
		case 9:
			ret = get_reg_info_resize_h(DM_LAYER_ARGS, regs);
			err = "nne_interrupt_reg_init:get_reg_info_resize_h return error\n";
			break;
		case 14:
			ret = get_reg_info_build_concat_group(DM_LAYER_ARGS, regs);
			err = "nne_interrupt_reg_init:get_reg_info_build_concat_group return error\n";
			break;
		default:
			/* no register blocks, the output does not advance */
			continue;
		}
		if (ret != 0) {
			log(err);
			nne_interrupt_reg_deinit(ctx, handle);
			return -1;
		}
		regs += (*(u16 **)(handle + 0x49c))[l] * 10;
	}

	/*
	 * Jobs: the register blocks of the layers between two cpu groups, at
	 * most 0x249 blocks in each.
	 */
	job_link = (u32 **)(handle + 0x4c8);
	*job_link = NULL;
	base = 0;
	job_group = 0;
	for (group = 0; group < *(u16 *)(handle + 0x490); group++) {
		last_cpu = (*(u16 **)(handle + 0x498))[group];
		if (group < *(u16 *)(handle + 0x490) - 1) {
			last_layer = (*(u16 **)(handle + 0x494))[group + 1] - 1;
		} else {
			if (last_cpu >= *(u32 *)(handle + 0x40) - 1)
				break;
			last_layer = *(u32 *)(handle + 0x40) - 1;
		}
		first_layer = last_cpu + 1;

		total = 0;
		for (i = first_layer; i <= last_layer; i++)
			total += (*(u16 **)(handle + 0x49c))[i];
		if (total == 0)
			continue;

		done = 0;
		do {
			blocks = total - done;
			if (blocks >= 0x249)
				blocks = 0x249;

			job = malloc_fn(0x1c);
			if (!job) {
				log("NNE_Create_CH_From_Model_Buffer_DynamicMemory: Failed to allocate node_bpp\n");
				ret = -2;
				goto cleanup;
			}
			memset(job, 0, 0x1c);
			job[2] = (blocks * 28 + 2) * 4;
			job[3] = blocks * 8;
			job[4] = blocks;
			job[5] = job_group;
			job[0] = (u32)dma_malloc(job[2]);
			if (!job[0]) {
				log("NNE_Create_CH_From_Model_Buffer_DynamicMemory: Failed to allocate bpp_instruction_buf\n");
				free_fn(job);
				ret = -3;
				goto cleanup;
			}
			job[1] = (u32)dma_malloc(job[3]);
			if (!job[1]) {
				log("NNE_Create_CH_From_Model_Buffer_DynamicMemory: Failed to allocate bpp_respose_buf\n");
				dma_free((void *)job[0]);
				free_fn(job);
				ret = -3;
				goto cleanup;
			}
			*job_link = job;
			job_link = (u32 **)&job[6];

			words = job[2] / 4;
			instr = malloc_fn(words * 4);
			if (!instr) {
				log("NNE_Create_CH_From_Model_Buffer_DynamicMemory: (reg_value_all == NULL)\n");
				ret = -1;
				goto cleanup;
			}
			instr[0] = 0;
			p = instr + 1;
			for (n = base + done; n != base + done + blocks; n++) {
				u32 *reg = *(u32 **)(handle + 0x4a0) + n * 10;
				u32 value[12];

				value[0] = reg[0];
				value[1] = 0;
				value[2] = reg[1];
				value[3] = reg[2];
				value[4] = reg[3];
				value[5] = reg[4];
				value[6] = reg[5];
				value[7] = reg[6];
				value[8] = reg[7];
				value[9] = reg[8];
				value[10] = 0x3ff00;
				value[11] = reg[9];
				for (k = 0; k != 12; k++) {
					p[k * 2] = reg_offset[k] << 16 | 4;
					p[k * 2 + 1] = value[k];
				}
				p[24] = 0x40008;
				p[25] = 0x10000;
				p[26] = 0x10000;
				/* the number of the block, from 1 */
				p[27] = 0xffff0000 | (u16)(n + 1);
				p += 28;
			}
			cnt = blocks * 28 + 1;
			if (job[2] & 7)
				instr[cnt++] = 0;
			instr[cnt++] = 1;
			if (cnt != words) {
				log("NNE_Create_CH_From_Model_Buffer_DynamicMemory: (cnt!=instruction_num) for node %p\n",
				    job);
				free_fn(instr);
				ret = -1;
				goto cleanup;
			}

			DM_BEGIN_CPU_ACCESS((u32 *)job[0]);
			memcpy(*(void **)job[0], instr, words * 4);
			DM_END_CPU_ACCESS((u32 *)job[0]);
			free_fn(instr);
			done += blocks;
		} while (done < total);
		job_group++;
		base += total;
	}

	ret = nne_pre_process_ForBPP(ctx, handle, input_blobs, handle + 0xbc);
	if (ret < 0) {
		log("NNE_Run_BPP_DM_DynamicMemory: nne_pre_process error.\n");
		goto cleanup;
	}
	DM_BEGIN_CPU_ACCESS(*(u32 **)(handle + 0x88));
	DM_END_CPU_ACCESS(*(u32 **)(handle + 0x88));

	/* Each group: its cpu layers, then the jobs that follow them. */
	job = *(u32 **)(handle + 0x4c8);
	for (group = 0; group < *(u16 *)(handle + 0x490); group++) {
		last = (*(u16 **)(handle + 0x498))[group];
		for (i = (*(u16 **)(handle + 0x494))[group]; i <= last; i++) {
			memcpy(op, *(u8 **)(handle + 0x7c) + i * 0x40, 0x40);
			memcpy(layer, *(u8 **)(handle + 0xb8) + i * 0x94, 0x94);

			switch (*(u16 *)(opb + 2)) {
			case 1:
				/* not a cpu layer */
				continue;
			case 2:
				DM_BEGIN_CPU_ACCESS(*(u32 **)(handle + 0x88));
				ret = nne_fun_global_pool_int(DM_LAYER_ARGS);
				break;
			case 3:
				DM_BEGIN_CPU_ACCESS(*(u32 **)(handle + 0x88));
				ret = nne_fun_other_pool_int(DM_LAYER_ARGS);
				break;
			case 4:
				DM_BEGIN_CPU_ACCESS(*(u32 **)(handle + 0x88));
				ret = nne_fun_flatten_int(DM_LAYER_ARGS);
				break;
			case 5:
				DM_BEGIN_CPU_ACCESS(*(u32 **)(handle + 0x88));
				ret = nne_fun_concat_shuffle_split_int(DM_LAYER_ARGS);
				break;
			case 6:
				DM_BEGIN_CPU_ACCESS(*(u32 **)(handle + 0x88));
				ret = nne_fun_concat_shuffle_int(DM_LAYER_ARGS);
				break;
			case 19:
				DM_BEGIN_CPU_ACCESS(*(u32 **)(handle + 0x88));
				ret = nne_fun_concat_h_int(DM_LAYER_ARGS);
				break;
			case 8:
				/* done by hardware, no cpu access */
				ret = h322d_dm_resize_w_test2(DM_LAYER_ARGS);
				if (ret < 0) {
					log("NNE_Run_BPP_DM_DynamicMemory Error: cpu_group_%d_%d h322d_dm_resize_w() error.\n",
					    group, i);
					goto cleanup;
				}
				continue;
			case 10:
				DM_BEGIN_CPU_ACCESS(*(u32 **)(handle + 0x88));
				ret = nne_fun_reshape_int(DM_LAYER_ARGS);
				break;
			case 12:
				DM_BEGIN_CPU_ACCESS(*(u32 **)(handle + 0x88));
				ret = nne_fun_padding_int(DM_LAYER_ARGS);
				break;
			case 15:
				DM_BEGIN_CPU_ACCESS(*(u32 **)(handle + 0x88));
				ret = nne_fun_slice_int(DM_LAYER_ARGS);
				break;
			case 17:
				DM_BEGIN_CPU_ACCESS(*(u32 **)(handle + 0x88));
				ret = nne_fun_split_h_int(DM_LAYER_ARGS);
				break;
			case 21:
				DM_BEGIN_CPU_ACCESS(*(u32 **)(handle + 0x88));
				ret = nne_fun_transpose_int(DM_LAYER_ARGS);
				if (ret < 0)
					goto unlock;
				break;
			case 22:
				DM_BEGIN_CPU_ACCESS(*(u32 **)(handle + 0x88));
				ret = nne_fun_split_w_cpu_int(DM_LAYER_ARGS);
				if (ret < 0)
					goto unlock;
				break;
			case 23:
				DM_BEGIN_CPU_ACCESS(*(u32 **)(handle + 0x88));
				ret = nne_fun_concat_w_cpu_int(DM_LAYER_ARGS);
				if (ret < 0) {
					log("NNE_Run_BPP_DM_DynamicMemory Error: layer[%d] nne_fun_concat_w_cpu_int() error.\n",
					    group);
					goto unlock;
				}
				break;
			default:
				log("NNE_Run_BPP_DM_DynamicMemory Error: layer[%d] op_type error.\n",
				    group);
				ret = -1;
				goto unlock;
			}
			DM_END_CPU_ACCESS(*(u32 **)(handle + 0x88));
			if (ret < 0)
				goto cleanup;
		}

		if (!job) {
			mutex_unlock(*(void **)(ctx + 0x58));
			continue;
		}
		/* Run the jobs that share the first one's group number. */
		job_group = job[5];
		do {
			if (job[5] != job_group)
				break;
			if (!job[0] || !job[1]) {
				log("NNE_Run_BPP_DM Error: buffer is NULL.\n");
				mutex_unlock(*(void **)(ctx + 0x58));
				ret = -1;
				goto cleanup;
			}
			ret = h322d_bpp_process_test_2(ctx, ((u32 *)job[0])[1],
						       ((u32 *)job[1])[1],
						       job[2], job[3]);
			if (ret != 0) {
				log("NNE_Run_BPP_DM_DynamicMemory Error: cpu_group_%d h322d_bpp_process_test() error.\n",
				    group);
				goto cleanup;
			}
			job = (u32 *)job[6];
		} while (job);
	}

	/*
	 * Copy each output from the feature memory to its own buffer. Blob
	 * vector: the count, then 0x28-byte blobs with memory_type last.
	 */
	*(u32 *)output_blobs = *(u32 *)(handle + 0x2a0);
	out = (u32 *)output_blobs + 1;
	out_blob = (u32 *)(handle + 0x2a4);
	for (n = 0; n < *(u32 *)output_blobs; n++) {
		void *src;

		blob = *(u8 **)(handle + 0x78) +
		       (*(u32 **)(handle + 0x84))[n] * 0x10;
		src = (void *)(*(u32 **)(handle + 0x90))[*(u16 *)(blob + 8)];
		DM_BEGIN_CPU_ACCESS(*(u32 **)(handle + 0x88));
		memcpy((void *)out_blob[0], src, out_blob[2]);
		DM_END_CPU_ACCESS(*(u32 **)(handle + 0x88));
		out[0] = out_blob[0];
		out[1] = out_blob[1];
		out[2] = out_blob[2];
		out[3] = out_blob[3];
		out[4] = out_blob[4];
		out[5] = out_blob[5];
		out[6] = out_blob[6];
		out[7] = out_blob[7];
		out[8] = out_blob[8];
		out[9] = 1;
		out += 10;
		out_blob += 10;
	}
	ret = 0;

cleanup:
	DM_FREE_FIELD(dma_free, 0x88);
	DM_FREE_FIELD(free_fn, 0x8c);
	DM_FREE_FIELD(free_fn, 0x90);
	DM_FREE_FIELD(free_fn, 0x94);
	DM_FREE_FIELD(free_fn, 0x98);
	DM_FREE_FIELD(free_fn, 0x9c);
	DM_FREE_FIELD(free_fn, 0xa0);
	DM_FREE_FIELD(free_fn, 0xb8);
	job = *(u32 **)(handle + 0x4c8);
	if (job) {
		do {
			u32 *next = (u32 *)job[6];

			if (job[0]) {
				dma_free((void *)job[0]);
				job[0] = 0;
			}
			if (job[1]) {
				dma_free((void *)job[1]);
				job[1] = 0;
			}
			free_fn(job);
			job = next;
		} while (job);
		*(u32 **)(handle + 0x4c8) = NULL;
	}
	DM_FREE_FIELD(free_fn, 0x4a0);
	DM_FREE_FIELD(free_fn, 0x4a4);
unlock:
	mutex_unlock(*(void **)(ctx + 0x58));
	return ret;
}

#undef DM_LAYER_ARGS

#undef DM_BEGIN_CPU_ACCESS

#undef DM_END_CPU_ACCESS

#undef DM_FREE_FIELD

int NNE_Destroy_CH_DynamicMemory(u8 *nne_net_handle)
{
	u8 *net_handle = nne_handle;
	void (*log)(const char *msg);
	void (*free_fn)(void *ptr);
	void (*dma_free)(void *ptr);
	void (*mutex_destroy)(void *mutex);
	void (*mutex_lock)(void *mutex);
	void (*mutex_unlock)(void *mutex);
	void *mutex;
	void *ptr;
	u32 i;
	u32 output_cnt;
	u8 *blob;

	if (!net_handle || net_handle != *(u8 **)net_handle)
		return -6;

	log = *(void (**)(const char *))(net_handle + 8);
	if (!nne_net_handle) {
		log("NNE_Destroy_CH_DynamicMemory:\t(NULL == nne_net_handle)\n");
		return -6;
	}
	if (nne_net_handle != *(u8 **)nne_net_handle) {
		log("NNE_Destroy_CH_DynamicMemory:\t(nne_net_handle != net_handle->self_addr)\n");
		return -6;
	}

	free_fn = *(void (**)(void *))(net_handle + 0x10);
	dma_free = *(void (**)(void *))(net_handle + 0x20);
	mutex_destroy = *(void (**)(void *))(net_handle + 0x3c);
	mutex_lock = *(void (**)(void *))(net_handle + 0x40);
	mutex_unlock = *(void (**)(void *))(net_handle + 0x44);
	mutex = *(void **)(nne_net_handle + 4);

	mutex_lock(mutex);
	*(u32 *)nne_net_handle = 0;

	ptr = *(void **)(nne_net_handle + 0x74);
	if (ptr) {
		free_fn(ptr);
		*(void **)(nne_net_handle + 0x74) = NULL;
	}
	ptr = *(void **)(nne_net_handle + 0x78);
	if (ptr) {
		free_fn(ptr);
		*(void **)(nne_net_handle + 0x78) = NULL;
	}
	ptr = *(void **)(nne_net_handle + 0x7c);
	if (ptr) {
		free_fn(ptr);
		*(void **)(nne_net_handle + 0x7c) = NULL;
	}
	ptr = *(void **)(nne_net_handle + 0x80);
	if (ptr) {
		free_fn(ptr);
		*(void **)(nne_net_handle + 0x80) = NULL;
	}
	ptr = *(void **)(nne_net_handle + 0x84);
	if (ptr) {
		free_fn(ptr);
		*(void **)(nne_net_handle + 0x84) = NULL;
	}
	ptr = *(void **)(nne_net_handle + 0x4b8);
	if (ptr) {
		free_fn(ptr);
		*(void **)(nne_net_handle + 0x4b8) = NULL;
	}
	ptr = *(void **)(nne_net_handle + 0x4bc);
	if (ptr) {
		free_fn(ptr);
		*(void **)(nne_net_handle + 0x4bc) = NULL;
	}
	ptr = *(void **)(nne_net_handle + 0x4c0);
	if (ptr) {
		free_fn(ptr);
		*(void **)(nne_net_handle + 0x4c0) = NULL;
	}
	ptr = *(void **)(nne_net_handle + 0xa4);
	if (ptr) {
		dma_free(ptr);
		*(void **)(nne_net_handle + 0xa4) = NULL;
	}
	ptr = *(void **)(nne_net_handle + 0xa8);
	if (ptr) {
		free_fn(ptr);
		*(void **)(nne_net_handle + 0xa8) = NULL;
	}
	ptr = *(void **)(nne_net_handle + 0xac);
	if (ptr) {
		free_fn(ptr);
		*(void **)(nne_net_handle + 0xac) = NULL;
	}
	ptr = *(void **)(nne_net_handle + 0xb0);
	if (ptr) {
		free_fn(ptr);
		*(void **)(nne_net_handle + 0xb0) = NULL;
	}
	ptr = *(void **)(nne_net_handle + 0xb4);
	if (ptr) {
		free_fn(ptr);
		*(void **)(nne_net_handle + 0xb4) = NULL;
	}
	ptr = *(void **)(nne_net_handle + 0x488);
	if (ptr) {
		free_fn(ptr);
		*(void **)(nne_net_handle + 0x488) = NULL;
	}
	ptr = *(void **)(nne_net_handle + 0x48c);
	if (ptr) {
		free_fn(ptr);
		*(void **)(nne_net_handle + 0x48c) = NULL;
	}
	ptr = *(void **)(nne_net_handle + 0x494);
	if (ptr) {
		free_fn(ptr);
		*(void **)(nne_net_handle + 0x494) = NULL;
	}
	ptr = *(void **)(nne_net_handle + 0x498);
	if (ptr) {
		free_fn(ptr);
		*(void **)(nne_net_handle + 0x498) = NULL;
	}
	ptr = *(void **)(nne_net_handle + 0x49c);
	if (ptr) {
		free_fn(ptr);
		*(void **)(nne_net_handle + 0x49c) = NULL;
	}

	output_cnt = *(u32 *)(nne_net_handle + 0x48);
	blob = nne_net_handle;
	for (i = 0; i < output_cnt; i++) {
		ptr = *(void **)(blob + 0x2a4);
		if (ptr) {
			free_fn(ptr);
			*(void **)(blob + 0x2a4) = NULL;
		}
		blob += 0x28;
	}

	mutex_unlock(mutex);
	mutex_destroy(mutex);
	*(void **)(nne_net_handle + 4) = NULL;
	free_fn(nne_net_handle);
	return 0;
}

/*
 * Parses a model file image and builds the network handle (0x4cc bytes). This
 * variant allocates no feature memory: it only records the size it needs.
 *
 * Model image: 0x30-byte header, five counts, 0x14 or 0x28 bytes of further
 * header (the longer form when the chip id word is not 0), then the tables
 * buffer sizes, blobs (0x10 bytes each), layers (0x40 bytes each), input blob
 * ids and output blob ids, then the weights.
 *
 * Handle: +0 self pointer, +4 mutex, +8 model header (+0xc header_size, +0x10
 * network_size, +0x14 param_size, +0x24 chip id), +0x38 buffer count, +0x3c
 * blob count, +0x40 layer count, +0x44 input count, +0x48 output count, +0x74
 * buffer_size_all, +0x78 blob_info_all, +0x7c layer_info_all, +0x80
 * input_blob_idx, +0x84 output_blob_idx, +0xa4 hw_param_buffer (virtual
 * address, physical address, size), +0xa8 hw_kernel_addr, +0xac
 * hw_other_kernel_addr, +0xb0 sw_kernel_addr, +0xb4 sw_other_kernel_addr,
 * +0x2a0 output_blob_vector (count, then 0x28-byte blobs), +0x484 number of
 * entries in +0x488 receive_frame_layer_idx_all and +0x48c
 * receive_frame_layer_input_idx, +0x490 number of cpu groups, +0x494
 * cpu_start_idx_all, +0x498 cpu_end_idx_all, +0x49c reg_group_per_layer, +0x4b4
 * total feature buffer size, +0x4b8 buffer_addr_offset, +0x4bc
 * input_addr_offset, +0x4c0 output_addr_offset.
 *
 * Blob: +2 w, +4 h, +6 ch, +8 buffer id, +0xa kind, +0xe quantisation shift.
 * Layer: +2 op type, +4 input count, +6 output count, +8 s16 input ids[8],
 * +0x18 s16 output ids[8], +0x28 op parameters. For a convolution (type 0):
 * +0x28 conv_mode, +0x29 conv_kw, +0x2a conv_kch, +0x2c conv_kn, +0x30 kernel
 * size, +0x35..+0x38 left, right, top and bottom padding, +0x3a has_pool.
 *
 * Suspected vendor bugs, kept as they are:
 * - no count of the model file is checked. More than 12 output blobs overrun
 *   output_blob_vector, and a model without layers makes last_layer wrap;
 * - the divisions by a table limit or by an output count are not guarded; the
 *   tables return 0 above their range;
 * - the cpu groups assume that layer 0 is a cpu layer. If it is not, and the
 *   first cpu layer is layer 2 or later, cpu_end_idx_all gets fewer entries
 *   than the group count and its last one stays uninitialised.
 *
 * Uncertain: the header words from +0x4c, blob kind 1 (taken to be a received
 * frame, from the array names), the 0x10000 flag in the scale of an output blob,
 * and the 0 passed to the mutex callback.
 */
int NNE_Create_CH_From_Model_Buffer_DynamicMemory(void *model_buffer,
						 int *nne_net_handle)
{
	u8 *ctx = nne_handle;
	u8 *model = model_buffer;
	void (*log)(const char *fmt, ...);
	void *(*malloc_fn)(u32 size);
	void (*free_fn)(void *ptr);
	void *(*dma_malloc)(u32 size);
	void *(*mutex_create)(u32 arg);
	u8 *net_handle;
	u8 *blobs;
	u8 *layer;
	u8 *blob;
	u8 *out;
	u8 *device_all;
	u32 *param_buffer;
	u32 *weight_offset;
	u16 *reg_group;
	u16 *cpu_group_cnt;
	s16 *in_idx;
	s16 *out_idx;
	void *mutex;
	void *ptr;
	u32 chip_id;
	u32 buffer_cnt;
	u32 blob_cnt;
	u32 layer_cnt;
	u32 input_cnt;
	u32 output_cnt;
	u32 last_layer;
	u32 offset;
	u32 total;
	u32 size;
	u32 kernel_size;
	u32 other_size;
	u32 limit;
	u32 limit2;
	u32 lines;
	u32 rest;
	u32 cnt;
	u32 i;
	u16 op_type;
	u16 in_cnt;
	u16 out_cnt;
	u16 conv_kn;
	u16 groups;
	u16 ch;
	u16 max_ch;
	u16 w;
	u16 h;
	int conv_size;
	int scale;
	int shift;
	int j;
	int ret;

	log = *(void (**)(const char *, ...))(ctx + 8);
	malloc_fn = *(void *(**)(u32))(ctx + 0xc);
	free_fn = *(void (**)(void *))(ctx + 0x10);
	dma_malloc = *(void *(**)(u32))(ctx + 0x1c);
	mutex_create = *(void *(**)(u32))(ctx + 0x38);

	net_handle = malloc_fn(0x4cc);
	if (!net_handle) {
		log("NNE_Create_CH_From_Model_Buffer_DynamicMemory:\t(net_handle == NULL)\n");
		return -2;
	}
	memset(net_handle, 0, 0x4cc);
	*(u8 **)net_handle = net_handle;

	mutex = mutex_create(0);
	*(void **)(net_handle + 4) = mutex;
	if (!mutex) {
		log("NNE_Create_CH_From_Model_Buffer_DynamicMemory:\ta(net_handle->pMutex == NULL)\n");
		free_fn(net_handle);
		return -1;
	}

	memcpy(net_handle + 8, model, 0x30);
	if (*(u32 *)(net_handle + 8) != 2) {
		log("NNE_Create_CH_From_Model_Buffer_DynamicMemory:\tmodel_parse_version!=%d\n",
		    2);
		ret = -8;
		goto fail;
	}

	chip_id = *(u32 *)(net_handle + 0x24);
	if (chip_id != 0 &&
	    NNE_Check_ChipID((chip_id >> 16) | (chip_id << 16)) == 0) {
		log("NNE_Create_CH_From_Model_Buffer_DynamicMemory: Model file is not compatible with this device!\n");
		ret = -1;
		goto fail;
	}

	buffer_cnt = *(u32 *)(model + 0x30);
	blob_cnt = *(u32 *)(model + 0x34);
	layer_cnt = *(u32 *)(model + 0x38);
	input_cnt = *(u32 *)(model + 0x3c);
	output_cnt = *(u32 *)(model + 0x40);
	*(u32 *)(net_handle + 0x38) = buffer_cnt;
	*(u32 *)(net_handle + 0x3c) = blob_cnt;
	*(u32 *)(net_handle + 0x40) = layer_cnt;
	*(u32 *)(net_handle + 0x44) = input_cnt;
	*(u32 *)(net_handle + 0x48) = output_cnt;
	if (chip_id == 0) {
		memcpy(net_handle + 0x4c, model + 0x44, 0x14);
		offset = 0x58;
	} else {
		memcpy(net_handle + 0x4c, model + 0x44, 0x28);
		offset = 0x6c;
	}

	size = buffer_cnt * 4;
	ptr = malloc_fn(size);
	*(void **)(net_handle + 0x74) = ptr;
	if (!ptr) {
		log("NNE_Create_CH_From_Model_Buffer_DynamicMemory:\t(net_handle->buffer_size_all == NULL).\n");
		ret = -2;
		goto fail;
	}
	memcpy(ptr, model + offset, size);
	offset += size;

	size = blob_cnt * 0x10;
	ptr = malloc_fn(size);
	*(void **)(net_handle + 0x78) = ptr;
	if (!ptr) {
		log("NNE_Create_CH_From_Model_Buffer_DynamicMemory:\t(net_handle->blob_info_all == NULL).\n");
		ret = -2;
		goto fail;
	}
	memcpy(ptr, model + offset, size);
	offset += size;

	size = layer_cnt * 0x40;
	ptr = malloc_fn(size);
	*(void **)(net_handle + 0x7c) = ptr;
	if (!ptr) {
		log("NNE_Create_CH_From_Model_Buffer_DynamicMemory:\t(net_handle->layer_info_all == NULL).\n");
		ret = -2;
		goto fail;
	}
	memcpy(ptr, model + offset, size);
	offset += size;

	size = input_cnt * 4;
	ptr = malloc_fn(size);
	*(void **)(net_handle + 0x80) = ptr;
	if (!ptr) {
		log("NNE_Create_CH_From_Model_Buffer_DynamicMemory:\t(net_handle->input_blob_idx != NULL).\n");
		ret = -2;
		goto fail;
	}
	memcpy(ptr, model + offset, size);
	offset += size;

	size = output_cnt * 4;
	ptr = malloc_fn(size);
	*(void **)(net_handle + 0x84) = ptr;
	if (!ptr) {
		log("NNE_Create_CH_From_Model_Buffer_DynamicMemory:\t(net_handle->output_blob_idx != NULL).\n");
		ret = -2;
		goto fail;
	}
	memcpy(ptr, model + offset, size);
	offset += size;

	if (offset != *(u32 *)(net_handle + 0xc) + *(u32 *)(net_handle + 0x10)) {
		log("NNE_Create_CH_From_Model_Buffer_DynamicMemory:\t(offset != (net_handle->model_header.header_size + net_handle->model_header.network_size)).\n");
		ret = -1;
		goto fail;
	}

	/* offsets of the feature buffers, each size rounded up to 4 */
	size = buffer_cnt * 4;
	ptr = malloc_fn(size);
	*(void **)(net_handle + 0x4b8) = ptr;
	if (!ptr) {
		log("NNE_Create_CH_From_Model_Buffer_DynamicMemory:\t(net_handle->buffer_addr_offset == NULL)\n");
		ret = -1;
		goto fail;
	}
	memset(ptr, 0, size);
	total = 0;
	for (i = 0; i != buffer_cnt; i++) {
		(*(u32 **)(net_handle + 0x4b8))[i] = total;
		total += ALIGN((*(u32 **)(net_handle + 0x74))[i], 4);
	}
	*(u32 *)(net_handle + 0x4b4) = total;

	*(u32 *)(net_handle + 0x88) = 0;
	*(u32 *)(net_handle + 0x8c) = 0;
	*(u32 *)(net_handle + 0x90) = 0;
	*(u32 *)(net_handle + 0x94) = 0;
	*(u32 *)(net_handle + 0x98) = 0;
	*(u32 *)(net_handle + 0x9c) = 0;
	*(u32 *)(net_handle + 0xa0) = 0;

	/* eight input and eight output offsets per layer */
	size = layer_cnt * 0x20;
	ptr = malloc_fn(size);
	*(void **)(net_handle + 0x4bc) = ptr;
	if (!ptr) {
		log("NNE_Create_CH_From_Model_Buffer_DynamicMemory:\t(net_handle->input_addr_offset == NULL)\n");
		ret = -1;
		goto fail;
	}
	memset(ptr, 0, size);
	ptr = malloc_fn(size);
	*(void **)(net_handle + 0x4c0) = ptr;
	if (!ptr) {
		log("NNE_Create_CH_From_Model_Buffer_DynamicMemory:\t(net_handle->output_addr_offset == NULL)\n");
		ret = -1;
		goto fail;
	}
	memset(ptr, 0, size);

	blobs = *(u8 **)(net_handle + 0x78);
	for (i = 0; i != layer_cnt; i++) {
		layer = *(u8 **)(net_handle + 0x7c) + i * 0x40;
		in_cnt = *(u16 *)(layer + 4);
		out_cnt = *(u16 *)(layer + 6);
		in_idx = (s16 *)(layer + 8);
		out_idx = (s16 *)(layer + 0x18);
		for (j = 0; j < in_cnt; j++)
			(*(u32 **)(net_handle + 0x4bc))[i * 8 + j] =
				(*(u32 **)(net_handle + 0x4b8))
				[*(u16 *)(blobs + in_idx[j] * 0x10 + 8)];
		for (j = 0; j < out_cnt; j++)
			(*(u32 **)(net_handle + 0x4c0))[i * 8 + j] =
				(*(u32 **)(net_handle + 0x4b8))
				[*(u16 *)(blobs + out_idx[j] * 0x10 + 8)];
	}

	size = layer_cnt * 4;
	ptr = malloc_fn(size);
	*(void **)(net_handle + 0xa8) = ptr;
	if (!ptr) {
		log("NNE_Create_CH_From_Model_Buffer_DynamicMemory:\t(net_handle->hw_kernel_addr == NULL).\n");
		ret = -2;
		goto fail;
	}
	ptr = malloc_fn(size);
	*(void **)(net_handle + 0xac) = ptr;
	if (!ptr) {
		log("NNE_Create_CH_From_Model_Buffer_DynamicMemory:\t(net_handle->hw_other_kernel_addr == NULL).\n");
		ret = -2;
		goto fail;
	}
	ptr = malloc_fn(size);
	*(void **)(net_handle + 0xb0) = ptr;
	if (!ptr) {
		log("NNE_Create_CH_From_Model_Buffer_DynamicMemory:\t(net_handle->sw_kernel_addr == NULL).\n");
		ret = -2;
		goto fail;
	}
	ptr = malloc_fn(size);
	*(void **)(net_handle + 0xb4) = ptr;
	if (!ptr) {
		log("NNE_Create_CH_From_Model_Buffer_DynamicMemory:\t(net_handle->sw_other_kernel_addr == NULL).\n");
		ret = -2;
		goto fail;
	}

	/* per layer: offset of the kernels, offset of the other kernel parameters */
	weight_offset = malloc_fn(layer_cnt * 8);
	if (!weight_offset) {
		log("NNE_Create_CH_From_Model_Buffer_DynamicMemory:\t(weight_offset == NULL).\n");
		ret = -2;
		goto fail;
	}
	total = 0;
	for (i = 0; i != layer_cnt; i++) {
		layer = *(u8 **)(net_handle + 0x7c) + i * 0x40;
		op_type = *(u16 *)(layer + 2);
		in_cnt = *(u16 *)(layer + 4);
		out_cnt = *(u16 *)(layer + 6);
		in_idx = (s16 *)(layer + 8);
		out_idx = (s16 *)(layer + 0x18);

		switch (op_type) {
		case 0:
			/* signed: a negative size is not rounded */
			conv_size = *(int *)(layer + 0x30);
			if (conv_size % 4 > 0)
				conv_size = (conv_size / 4 + 1) * 4;
			kernel_size = conv_size;
			other_size = ALIGN(*(u16 *)(layer + 0x2c) * 9, 4);
			break;
		case 7:
			max_ch = *(u16 *)(blobs + in_idx[0] * 0x10 + 6);
			for (j = 1; j < in_cnt; j++) {
				ch = *(u16 *)(blobs + in_idx[j] * 0x10 + 6);
				if (max_ch < ch)
					max_ch = ch;
			}
			kernel_size = ALIGN((u32)max_ch, 4);
			other_size = ALIGN((u32)max_ch * 9, 4);
			break;
		case 9:
			ch = *(u16 *)(blobs + in_idx[0] * 0x10 + 6);
			kernel_size = ALIGN((u32)ch, 4);
			other_size = ALIGN((u32)ch * 9, 4);
			break;
		case 14:
			ch = *(u16 *)(blobs + in_idx[0] * 0x10 + 6);
			cnt = __aeabi_idiv(ch, out_cnt) + NNE_SREM(ch, out_cnt);
			kernel_size = ALIGN(cnt, 4);
			other_size = ALIGN(cnt * 9, 4);
			break;
		case 16:
			max_ch = *(u16 *)(blobs + out_idx[0] * 0x10 + 6);
			for (j = 1; j < out_cnt; j++) {
				ch = *(u16 *)(blobs + out_idx[j] * 0x10 + 6);
				if (max_ch < ch)
					max_ch = ch;
			}
			kernel_size = ALIGN((u32)max_ch, 4);
			other_size = ALIGN((u32)max_ch * 9, 4);
			break;
		case 18:
		case 20:
			kernel_size = 4;
			other_size = 12;
			break;
		default:
			kernel_size = 0;
			other_size = 0;
			break;
		}
		weight_offset[i * 2] = total;
		weight_offset[i * 2 + 1] = total + kernel_size;
		total += kernel_size + other_size;
	}

	if (*(u32 *)(net_handle + 0x14) != total) {
		log("NNE_Create_CH_From_Model_Buffer_DynamicMemory: (total_size != model_header.param_size)\n");
		free_fn(weight_offset);
		ret = -8;
		goto fail;
	}
	param_buffer = dma_malloc(total);
	*(u32 **)(net_handle + 0xa4) = param_buffer;
	if (!param_buffer) {
		log("NNE_Create_CH_From_Model_Buffer_DynamicMemory:\t(net_handle->hw_param_buffer == NULL).\n");
		free_fn(weight_offset);
		ret = -3;
		goto fail;
	}
	memcpy((void *)param_buffer[0],
	       model + *(u32 *)(net_handle + 0xc) + *(u32 *)(net_handle + 0x10),
	       *(u32 *)(net_handle + 0x14));
	for (i = 0; i != layer_cnt; i++) {
		(*(u32 **)(net_handle + 0xa8))[i] =
			param_buffer[1] + weight_offset[i * 2];
		(*(u32 **)(net_handle + 0xac))[i] =
			param_buffer[1] + weight_offset[i * 2 + 1];
		(*(u32 **)(net_handle + 0xb0))[i] =
			param_buffer[0] + weight_offset[i * 2];
		(*(u32 **)(net_handle + 0xb4))[i] =
			param_buffer[0] + weight_offset[i * 2 + 1];
	}
	free_fn(weight_offset);

	*(u32 *)(net_handle + 0x2a0) = *(u32 *)(net_handle + 0x48);
	for (i = 0; i < *(u32 *)(net_handle + 0x48); i++) {
		blob = blobs + (*(u32 **)(net_handle + 0x84))[i] * 0x10;
		w = *(u16 *)(blob + 2);
		h = *(u16 *)(blob + 4);
		ch = *(u16 *)(blob + 6);
		shift = *(s16 *)(blob + 0xe);
		if (shift < 0)
			scale = (1 << -shift) + 0x10000;
		else
			scale = 1 << shift;
		size = (u32)w * h * ch;

		out = net_handle + 0x2a4 + i * 0x28;
		*(u32 *)(out + 4) = 0;
		ptr = malloc_fn(size);
		*(void **)out = ptr;
		if (!ptr) {
			log("NNE_Create_CH_From_Model_Buffer_DynamicMemory:\t(net_handle->output_blob_vector.array_blobs[i].VirAddr == NULL).\n");
			ret = -3;
			goto fail;
		}
		*(u32 *)(out + 8) = size;
		*(u32 *)(out + 0xc) = w;
		*(u32 *)(out + 0x10) = h;
		*(u32 *)(out + 0x14) = ch;
		*(int *)(out + 0x18) = scale;
		*(u32 *)(out + 0x1c) = 1;
		*(u32 *)(out + 0x20) = 2;
		*(u32 *)(out + 0x24) = 1;
	}

	ret = nne_check_user_input_info(ctx, net_handle);
	if (ret < 0) {
		log("set_my_info_all: nne_check_user_input_info() error.\n");
		goto fail;
	}

	/* conv_mode 1 becomes 0 for an input of at most 5 lines */
	for (i = 0; i < *(u32 *)(net_handle + 0x40); i++) {
		layer = *(u8 **)(net_handle + 0x7c) + i * 0x40;
		if (*(u16 *)(layer + 2) != 0)
			continue;
		blob = *(u8 **)(net_handle + 0x78) + *(s16 *)(layer + 8) * 0x10;
		if (*(u16 *)(blob + 4) <= 5 && layer[0x28] == 1)
			layer[0x28] = 0;
	}

	/* the layer inputs that take a received frame */
	*(u32 *)(net_handle + 0xb8) = 0;
	cnt = 0;
	for (i = 0; i != *(u32 *)(net_handle + 0x40); i++) {
		layer = *(u8 **)(net_handle + 0x7c) + i * 0x40;
		in_idx = (s16 *)(layer + 8);
		for (j = 0; j < *(u16 *)(layer + 4); j++) {
			blob = *(u8 **)(net_handle + 0x78) + in_idx[j] * 0x10;
			if (*(u16 *)(blob + 0xa) == 1)
				cnt++;
		}
	}
	*(u32 *)(net_handle + 0x484) = cnt;
	ptr = malloc_fn(cnt * 4);
	*(void **)(net_handle + 0x488) = ptr;
	if (!ptr) {
		log("NNE_Create_CH_From_Model_Buffer_DynamicMemory:\t(net_handle->receive_frame_layer_idx_all == NULL)\n");
		ret = -2;
		goto fail;
	}
	ptr = malloc_fn(cnt * 4);
	*(void **)(net_handle + 0x48c) = ptr;
	if (!ptr) {
		log("NNE_Create_CH_From_Model_Buffer_DynamicMemory:\t(net_handle->receive_frame_layer_input_idx == NULL)\n");
		ret = -2;
		goto fail;
	}
	cnt = 0;
	for (i = 0; i < *(u32 *)(net_handle + 0x40); i++) {
		layer = *(u8 **)(net_handle + 0x7c) + i * 0x40;
		in_idx = (s16 *)(layer + 8);
		for (j = 0; j < *(u16 *)(layer + 4); j++) {
			blob = *(u8 **)(net_handle + 0x78) + in_idx[j] * 0x10;
			if (*(u16 *)(blob + 0xa) == 1) {
				(*(u32 **)(net_handle + 0x488))[cnt] = i;
				(*(u32 **)(net_handle + 0x48c))[cnt] = j;
				cnt++;
			}
		}
	}

	/* 1 for a layer that runs on the cpu */
	device_all = malloc_fn(layer_cnt);
	if (!device_all) {
		log("NNE_Create_CH_From_Model_Buffer_DynamicMemory:\t(device_all == NULL)\n");
		ret = -2;
		goto fail;
	}
	for (i = 0; i != layer_cnt; i++) {
		layer = *(u8 **)(net_handle + 0x7c) + i * 0x40;
		switch (*(u16 *)(layer + 2)) {
		case 1:
		case 2:
		case 3:
		case 4:
		case 5:
		case 6:
		case 8:
		case 10:
		case 12:
		case 15:
		case 17:
		case 19:
		case 21:
		case 22:
		case 23:
			device_all[i] = 1;
			break;
		default:
			device_all[i] = 0;
			break;
		}
	}

	/* group 0 always starts at layer 0; runs of cpu layers give the others */
	last_layer = layer_cnt - 1;
	cpu_group_cnt = (u16 *)(net_handle + 0x490);
	*cpu_group_cnt = 1;
	for (i = 1; i < last_layer; i++) {
		if (device_all[i] == 0 && device_all[i + 1] == 1)
			(*cpu_group_cnt)++;
	}
	ptr = malloc_fn(*cpu_group_cnt * 2);
	*(void **)(net_handle + 0x494) = ptr;
	if (!ptr) {
		log("NNE_Create_CH_From_Model_Buffer_DynamicMemory:\t(net_handle->cpu_start_idx_all == NULL)\n");
		free_fn(device_all);
		ret = -2;
		goto fail;
	}
	ptr = malloc_fn(*cpu_group_cnt * 2);
	*(void **)(net_handle + 0x498) = ptr;
	if (!ptr) {
		log("NNE_Create_CH_From_Model_Buffer_DynamicMemory:\t(net_handle->cpu_end_idx_all == NULL)\n");
		free_fn(device_all);
		ret = -2;
		goto fail;
	}

	(*(u16 **)(net_handle + 0x494))[0] = 0;
	cnt = 1;
	for (i = 1; i < last_layer; i++) {
		if (device_all[i] == 0 && device_all[i + 1] == 1)
			(*(u16 **)(net_handle + 0x494))[cnt++] = i + 1;
	}
	cnt = 0;
	for (i = 0; i < last_layer; i++) {
		if (device_all[i] == 1 && device_all[i + 1] == 0)
			(*(u16 **)(net_handle + 0x498))[cnt++] = i;
	}
	if (device_all[last_layer] == 1)
		(*(u16 **)(net_handle + 0x498))[cnt] = last_layer;
	free_fn(device_all);

	/* number of register blocks each layer needs */
	reg_group = malloc_fn(layer_cnt * 2);
	*(u16 **)(net_handle + 0x49c) = reg_group;
	if (!reg_group) {
		log("NNE_Create_CH_From_Model_Buffer_DynamicMemory:\t(net_handle->reg_group_per_layer == NULL)\n");
		ret = -2;
		goto fail;
	}
	blobs = *(u8 **)(net_handle + 0x78);
	for (i = 0; i != layer_cnt; i++) {
		layer = *(u8 **)(net_handle + 0x7c) + i * 0x40;
		op_type = *(u16 *)(layer + 2);
		in_cnt = *(u16 *)(layer + 4);
		out_cnt = *(u16 *)(layer + 6);
		in_idx = (s16 *)(layer + 8);
		out_idx = (s16 *)(layer + 0x18);
		blob = blobs + in_idx[0] * 0x10;

		switch (op_type) {
		case 0:
			conv_kn = *(u16 *)(layer + 0x2c);
			if (layer[0x28] == 0) {
				groups = conv_kn / 512;
				rest = conv_kn % 512;
			} else if (layer[0x28] == 1) {
				/* w + conv_pad_left */
				w = *(u16 *)(blob + 2) + layer[0x35];
				h = *(u16 *)(blob + 4);
				limit2 = get_max_kernel_m_table2(*(u16 *)(layer + 0x2a));
				limit = get_max_kernel_m_table3(w);
				if (limit2 < limit)
					limit = limit2;
				if (layer[0x29] == 1 && layer[0x35] == 0 &&
				    layer[0x36] == 0 && layer[0x37] == 0 &&
				    layer[0x38] == 0 && layer[0x3a] == 0 &&
				    conv_kn > limit && conv_kn <= 512) {
					/* conv_mode 0 blocks of 5 lines */
					groups = h / 5;
					rest = h % 5;
				} else {
					groups = __aeabi_uidiv(conv_kn, limit);
					rest = NNE_UREM(conv_kn, limit);
				}
			} else {
				w = *(u16 *)(blob + 2) + layer[0x35];
				ch = *(u16 *)(blob + 6);
				limit = get_max_img_ch_table1(w);
				groups = __aeabi_uidiv(ch, limit);
				rest = NNE_UREM(ch, limit);
			}
			reg_group[i] = groups;
			if (rest != 0)
				reg_group[i]++;
			break;
		case 7:
			blob = blobs + out_idx[0] * 0x10;
			limit = get_max_img_ch_table1(*(u16 *)(blob + 2));
			reg_group[i] = 0;
			for (j = 0; j < in_cnt; j++) {
				ch = *(u16 *)(blobs + in_idx[j] * 0x10 + 6);
				reg_group[i] += __aeabi_uidiv(ch, limit);
				if (NNE_UREM(ch, limit) != 0)
					reg_group[i]++;
			}
			break;
		case 20:
			reg_group[i] = 0;
			for (j = 0; j < in_cnt; j++) {
				blob = blobs + in_idx[j] * 0x10;
				lines = (u32)*(u16 *)(blob + 4) *
					*(u16 *)(blob + 6);
				reg_group[i] += lines / 2048;
				if (lines % 2048 != 0)
					reg_group[i]++;
			}
			break;
		case 16:
			limit = get_max_img_ch_table1(*(u16 *)(blob + 2));
			reg_group[i] = 0;
			for (j = 0; j < out_cnt; j++) {
				ch = *(u16 *)(blobs + out_idx[j] * 0x10 + 6);
				reg_group[i] += __aeabi_uidiv(ch, limit);
				if (NNE_UREM(ch, limit) != 0)
					reg_group[i]++;
			}
			break;
		case 18:
			/* 0 for no outputs or for more than 2048 */
			limit = out_cnt * __aeabi_idiv(2048, out_cnt);
			lines = (u32)*(u16 *)(blob + 4) * *(u16 *)(blob + 6);
			groups = __aeabi_uidiv(lines, limit);
			if (NNE_UREM(lines, limit) != 0)
				groups++;
			reg_group[i] = groups * out_cnt;
			break;
		case 9:
			ch = *(u16 *)(blob + 6);
			limit = get_max_img_ch_table1(*(u16 *)(blob + 2));
			groups = __aeabi_uidiv(ch, limit);
			if (NNE_UREM(ch, limit) != 0)
				groups++;
			reg_group[i] = groups * 2;
			break;
		case 14:
			reg_group[i] = in_cnt * out_cnt;
			break;
		default:
			reg_group[i] = 0;
			break;
		}
	}

	*nne_net_handle = (int)net_handle;
	log("net_handle->hw_feature_buffer->size=%d\n",
	    *(u32 *)(net_handle + 0x4b4));
	log("net_handle->hw_param_buffer->size=%d\n",
	    (*(u32 **)(net_handle + 0xa4))[2]);
	return 0;

fail:
	NNE_Destroy_CH_DynamicMemory(net_handle);
	return ret;
}

/*
 * Create a channel from a model. size == 0: model_file is a path and the file
 * is read here. size > 0: model_file is the model already in memory.
 */
int NNE_Create_CH_DynamicMemory(char *model_file, int size, int *nne_net_handle,
				int *ch_id)
{
	u8 *ctx = nne_handle;
	void (*log)(const char *fmt, ...);
	void *(*malloc_fn)(u32 size);
	void (*free_fn)(void *ptr);
	void (*mutex_lock)(void *mutex);
	void (*mutex_unlock)(void *mutex);
	void *stream;
	void *model_buffer;
	long buffer_size;
	size_t read_len;
	int ret;

	if (!ctx || ctx != *(u8 **)ctx)
		return -6;

	log = *(void (**)(const char *, ...))(ctx + 8);
	if (!model_file) {
		log("NNE_Create_CH_DynamicMemory:\t(model_file == NULL).\n");
		return -6;
	}
	if (*nne_net_handle != 0) {
		log("NNE_Create_CH_DynamicMemory:\t(*nne_net_handle != NULL).\n");
		return -7;
	}

	if (size != 0) {
		if (size < 1) {
			log("NNE_Create_CH_DynamicMemory:\tsize error!\n");
			return -9;
		}
		ret = NNE_Create_CH_From_Model_Buffer_DynamicMemory(model_file,
								   nne_net_handle);
		if (ret != 0) {
			log("NNE_Create_CH_DynamicMemory:\tNNE_Create_CH_From_Model_Buffer_DynamicMemory error!\n");
			return -2;
		}
	} else {
		stream = fopen(model_file, "rb");
		if (!stream) {
			log("NNE_Create_CH_DynamicMemory:\tfail to open %s\n",
			    model_file);
			return -4;
		}
		fseek(stream, 0, 2);
		buffer_size = ftell(stream);
		fseek(stream, 0, 0);
		if (buffer_size == 0) {
			/* stock leaves the file open */
			log("NNE_Create_CH_DynamicMemory:\tmodel file (%s) is null.\n",
			    model_file);
			return -4;
		}
		malloc_fn = *(void *(**)(u32))(ctx + 0xc);
		model_buffer = malloc_fn(buffer_size);
		if (!model_buffer) {
			/* stock leaves the file open */
			log("NNE_Create_CH_DynamicMemory:\t(model_buffer == NULL)!\n");
			return -2;
		}
		read_len = fread(model_buffer, 1, buffer_size, stream);
		if (read_len != (size_t)buffer_size) {
			/* stock leaves the file open and the buffer allocated */
			log("NNE_Create_CH_DynamicMemory:\t(read_len != buffer_size) error!\n");
			return -4;
		}
		fclose(stream);
		ret = NNE_Create_CH_From_Model_Buffer_DynamicMemory(model_buffer,
								   nne_net_handle);
		if (ret != 0) {
			log("NNE_Create_CH_DynamicMemory:\tNNE_Create_CH_From_Model_Buffer_DynamicMemory error!\n");
			free_fn = *(void (**)(void *))(ctx + 0x10);
			free_fn(model_buffer);
			return -2;
		}
		free_fn = *(void (**)(void *))(ctx + 0x10);
		free_fn(model_buffer);
	}

	mutex_lock = *(void (**)(void *))(ctx + 0x40);
	mutex_lock(*(void **)(ctx + 0x58));
	*ch_id = *(int *)(ctx + 0x8c);
	*(int *)(ctx + 0x8c) = *(int *)(ctx + 0x8c) + 1;
	mutex_unlock = *(void (**)(void *))(ctx + 0x44);
	mutex_unlock(*(void **)(ctx + 0x58));
	return 0;
}

int set_reg_addr(u32 *dev)
{
	u32 base;

	if (!dev || dev != (u32 *)dev[0])
		return -1;
	base = 0x21300004;
	dev[0x18] = base;
	dev[0x19] = base + 4;
	dev[0x1a] = base + 8;
	dev[0x1b] = base + 0xc;
	dev[0x1c] = base + 0x10;
	dev[0x1d] = base + 0x14;
	dev[0x1e] = base + 0x18;
	dev[0x1f] = base + 0x1c;
	dev[0x20] = base + 0x20;
	dev[0x17] = 0x21300000;
	dev[0x21] = base + 0x24;
	dev[0x22] = 0x21300000;
	return 0;
}

int get_reg_value(u32 conv_kernel_mode, u32 input_image_address,
		  u32 bias_img_w, u32 img_h_ch,
		  u32 input_image_line_address_stride, u32 kernel_address,
		  u32 kernel_m_w_stride, u32 conv_padding,
		  u32 other_kernel_param_address, u32 pooling,
		  u32 pooling_padding, u32 output_image_address,
		  u32 output_image_line_address_stride, u32 axi_ids,
		  u32 irq_start, u32 *regs)
{
	u32 flags;

	if (!regs)
		return -1;

	flags = ((bias_img_w & 1) << 18) |
		(((irq_start >> 16) & 1) << 19) |
		((irq_start >> 24) & 1) |
		(((conv_kernel_mode >> 8) & 1) << 17) |
		(((pooling >> 8) & 1) << 16) |
		((pooling_padding & 1) << 15) |
		(((pooling_padding >> 8) & 1) << 14) |
		(((pooling >> 24) & 3) << 12) |
		(((pooling >> 16) & 3) << 10) |
		((pooling & 1) << 9) |
		(((conv_padding >> 8) & 1) << 8) |
		((conv_padding & 1) << 7) |
		(((conv_padding >> 24) & 1) << 6) |
		(((conv_padding >> 16) & 1) << 5) |
		(((kernel_m_w_stride >> 24) & 3) << 3) |
		((conv_kernel_mode & 3) << 1);

	regs[0] = flags;
	regs[1] = 0;
	regs[2] = ((bias_img_w >> 16) & 0x7ff) |
		  ((img_h_ch >> 16) << 22) |
		  ((img_h_ch & 0x7ff) << 11);
	regs[3] = input_image_address;
	regs[4] = ((kernel_m_w_stride >> 16) & 3) |
		  ((kernel_m_w_stride & 0x7ff) << 2);
	regs[5] = kernel_address;
	regs[6] = other_kernel_param_address;
	regs[7] = output_image_address;
	regs[8] = input_image_line_address_stride;
	regs[9] = output_image_line_address_stride;
	regs[10] = (((axi_ids >> 8) & 0x1f) << 8) |
		   ((axi_ids & 0x1f) << 13) |
		   ((axi_ids >> 24) & 0xf) |
		   (((axi_ids >> 16) & 0xf) << 4);
	regs[11] = flags + 1;
	return 0;
}

int get_conv_finish_stat(void *ctx)
{
	u32 val;

	val = (*(u32 (**)(u32))((u8 *)ctx + 0x14))(*(u32 *)((u8 *)ctx + 0x60));
	return (val & 0x10000) >> 16;
}

int wait_for_conv_finish_timer(void *ctx)
{
	int stat;

	(*(void (**)(int))((u8 *)ctx + 0x28))(2);
	for (;;) {
		stat = get_conv_finish_stat(ctx);
		if (stat < 0)
			return -1;
		if (stat == 1)
			return 1;
		if ((*(int (**)(void))((u8 *)ctx + 0x2c))() == 1)
			return 0;
	}
}

int wait_for_conv_finish_counter(void *ctx)
{
	int timeout;
	int stat;

	timeout = 0xf4240;
	for (;;) {
		stat = get_conv_finish_stat(ctx);
		if (stat < 0)
			return -1;
		if (stat == 1)
			return 1;
		timeout--;
		if (timeout == 0)
			return 0;
	}
}

int get_max_kernel_m_table2(u32 n)
{
	if (n < 5)
		return 0x200;
	if (n < 9)
		return 0x100;
	if (n < 0x11)
		return 0x80;
	if (n < 0x21)
		return 0x40;
	if (n < 0x41)
		return 0x20;
	if (n < 0x81)
		return 0x10;
	if (n < 0x101)
		return 8;
	if (n < 0x201)
		return 4;
	return 0;
}

int get_max_kernel_m_table3(u32 n)
{
	if (n < 9)
		return 0x200;
	if (n < 0x11)
		return 0x100;
	if (n < 0x21)
		return 0x80;
	if (n < 0x41)
		return 0x40;
	if (n < 0x81)
		return 0x20;
	if (n < 0x101)
		return 0x10;
	if (n < 0x201)
		return 8;
	if (n < 0x401)
		return 4;
	return 0;
}

/*
 * Not in the queue: in the binary this is a single branch to
 * get_max_kernel_m_table3(), which Ghidra did not list as a function.
 */
int get_max_img_ch_table1(u32 n)
{
	return get_max_kernel_m_table3(n);
}

int get_reg_value_10(u32 conv_kernel_mode, u32 input_image_address,
		     u32 bias_img_w, u32 img_h_ch,
		     u32 input_image_line_address_stride, u32 kernel_address,
		     u32 kernel_m_w_stride, u32 conv_padding,
		     u32 other_kernel_param_address, u32 pooling,
		     u32 pooling_padding, u32 output_image_address,
		     u32 output_image_line_address_stride, u32 axi_ids,
		     u32 irq_start, u32 *regs)
{
	u32 flags;

	(void)axi_ids;

	if (!regs)
		return -1;

	flags = ((bias_img_w & 1) << 18) |
		(((irq_start >> 16) & 1) << 19) |
		((irq_start >> 24) & 1) |
		(((conv_kernel_mode >> 8) & 1) << 17) |
		(((pooling >> 8) & 1) << 16) |
		((pooling_padding & 1) << 15) |
		(((pooling_padding >> 8) & 1) << 14) |
		(((pooling >> 24) & 3) << 12) |
		(((pooling >> 16) & 3) << 10) |
		((pooling & 1) << 9) |
		(((conv_padding >> 8) & 1) << 8) |
		((conv_padding & 1) << 7) |
		(((conv_padding >> 24) & 1) << 6) |
		(((conv_padding >> 16) & 1) << 5) |
		(((kernel_m_w_stride >> 24) & 3) << 3) |
		((conv_kernel_mode & 3) << 1);

	regs[0] = flags;
	regs[1] = ((bias_img_w >> 16) & 0x7ff) |
		  ((img_h_ch >> 16) << 22) |
		  ((img_h_ch & 0x7ff) << 11);
	regs[2] = input_image_address;
	regs[3] = ((kernel_m_w_stride >> 16) & 3) |
		  ((kernel_m_w_stride & 0x7ff) << 2);
	regs[4] = kernel_address;
	regs[5] = other_kernel_param_address;
	regs[6] = output_image_address;
	regs[7] = input_image_line_address_stride;
	regs[8] = output_image_line_address_stride;
	regs[9] = flags + 1;
	return 0;
}

/*
 * Builds the register blocks (0x28 bytes each) for a conv_mode 0 layer, one
 * per 512 kernels, and stores them back to back in reg_info.
 *
 * op is 16 words and layer 0x94 bytes, both passed by value; field names come
 * from print_layer_info() and print_reg_input_info(). Blob: +2 w, +4 h, +6 ch.
 *
 * The stock code leaves the AXI bytes, int_status and int_mask of the register
 * input block uninitialised. get_reg_value_10() ignores them; they are 0 here.
 *
 * Uncertain: layer13 and layer29 have no name in the binary's strings. They are
 * read as input_addr_phy[0] and output_addr_phy[0] from their use as the image
 * addresses and their position after the *_vir arrays.
 */
int get_reg_info_mode_0(void *ctx,
			u32 op0, u32 op1, u32 op2, u32 op3,
			u32 op4, u32 op5, u32 op6, u32 op7,
			u32 op8, u32 op9, u32 op10, u32 op11,
			u32 op12, u32 op13, u32 op14, u32 op15,
			u32 layer0, u32 layer1, u32 layer2, u32 layer3,
			u32 layer4, u32 layer5, u32 layer6, u32 layer7,
			u32 layer8, u32 layer9, u32 layer10, u32 layer11,
			u32 layer12, u32 layer13, u32 layer14, u32 layer15,
			u32 layer16, u32 layer17, u32 layer18, u32 layer19,
			u32 layer20, u32 layer21, u32 layer22, u32 layer23,
			u32 layer24, u32 layer25, u32 layer26, u32 layer27,
			u32 layer28, u32 layer29, u32 layer30, u32 layer31,
			u32 layer32, u32 layer33, u32 layer34, u32 layer35,
			u32 layer36, u8 *blob_table, u32 *reg_info)
{
	u32 regs[10];
	void (*printfn)(const char *, ...);
	u8 *in_blob;
	u8 *out_blob;
	u8 conv_mode = (u8)op10;
	u8 conv_kw = (u8)(op10 >> 8);
	u16 conv_kch = (u16)(op10 >> 16);
	u16 conv_kn = (u16)op11;
	u8 conv_stride = (u8)op13;
	u32 input_addr = layer13;
	u32 output_addr = layer29;
	u32 kernel_addr = layer2;
	u32 other_kernel_addr = layer4;
	u32 bias_img_w;
	u32 img_h_ch;
	u32 kernel_w_stride;
	u32 conv_padding;
	u32 pooling;
	u32 pooling_padding;
	u32 out_w;
	u32 kernel_step;
	u32 output_step;
	u32 line_stride;
	int full;
	int rest;
	int i;

	in_blob = blob_table + (s16)op2 * 16;
	out_blob = blob_table + (s16)op6 * 16;

	if (!ctx || ctx != *(void **)ctx)
		return -1;

	if (conv_mode != 0) {
		printfn = *(void (**)(const char *, ...))((u8 *)ctx + 8);
		printfn("Error: get_reg_info_mode_0(): input conv mode\n");
		return -1;
	}

	/* img_bias_en, img_w_minus1 */
	bias_img_w = ((layer0 >> 8) & 0xff) |
		     ((u32)(u16)(*(u16 *)(in_blob + 2) - 1) << 16);
	/* img_h_minus1, img_ch_minus1 */
	img_h_ch = (u16)(*(u16 *)(in_blob + 4) - 1) |
		   ((u32)(u16)(*(u16 *)(in_blob + 6) - 1) << 16);
	/* kernel_w, conv_stride; kernel_m_minus1 is or-ed in per block */
	kernel_w_stride = ((u32)conv_kw << 16) | ((u32)conv_stride << 24);
	/* left, right, top (op bytes 53..55), bottom (op byte 56) */
	conv_padding = (op13 >> 8) | (op14 << 24);
	/* has_pool, pool_type (op bytes 58, 59), pool_kw, pool_stride (60, 61) */
	pooling = (op14 >> 16) | (op15 << 16);
	/* pool_pad_right, pool_pad_bottom (op bytes 62, 63) */
	pooling_padding = op15 >> 16;

	out_w = *(u16 *)(out_blob + 2);
	full = conv_kn >> 9;
	rest = conv_kn & 0x1ff;

	if (full == 0 || (full == 1 && rest == 0)) {
		get_reg_value_10(0, input_addr, bias_img_w, img_h_ch, 0,
				 kernel_addr,
				 (u16)(conv_kn - 1) | kernel_w_stride,
				 conv_padding, other_kernel_addr, pooling,
				 pooling_padding, output_addr, 0, 0, 0, regs);
		memcpy(reg_info, regs, 0x28);
		return 0;
	}

	kernel_step = conv_kw * conv_kw * conv_kch * 512;
	output_step = out_w * 512;
	line_stride = (conv_kn - 512) * out_w;

	for (i = 0; i < full; i++) {
		get_reg_value_10(0, input_addr, bias_img_w, img_h_ch, 0,
				 kernel_addr + i * kernel_step,
				 0x1ff | kernel_w_stride, conv_padding,
				 other_kernel_addr + i * 0x1200, pooling,
				 pooling_padding, output_addr + i * output_step,
				 line_stride, 0, 0, regs);
		memcpy(reg_info + i * 10, regs, 0x28);
	}
	reg_info += full * 10;

	if (rest == 0)
		return 0;

	line_stride = full * output_step;
	get_reg_value_10(0, input_addr, bias_img_w, img_h_ch, 0,
			 kernel_addr + full * kernel_step,
			 (u16)(rest - 1) | kernel_w_stride, conv_padding,
			 other_kernel_addr + full * 0x1200, pooling,
			 pooling_padding, output_addr + line_stride,
			 line_stride, 0, 0, regs);
	memcpy(reg_info, regs, 0x28);
	return 0;
}

/*
 * Builds the register blocks (0x28 bytes each) for a conv_mode 1 layer, one
 * per kernel_m kernels, and stores them back to back in reg_info. kernel_m is
 * the smaller of the limits for the kernel channels and the padded width.
 *
 * op is 16 words and layer 0x94 bytes, both passed by value; field names come
 * from print_layer_info() and print_reg_input_info(). Blob: +2 w, +4 h, +6 ch.
 *
 * The stock code leaves the AXI bytes, int_status, int_mask and the padding of
 * the register input block uninitialised. get_reg_value_10() ignores them; they
 * are 0 here.
 *
 * Suspected vendor bug: both table functions return 0 above their range (more
 * than 512 kernel channels, or a padded width over 1024), and the division by
 * kernel_m is not guarded. Unlike get_reg_info_mode_0(), ctx is not checked.
 *
 * Uncertain: layer13 and layer29 have no name in the binary's strings. They are
 * read as input_addr_phy[0] and output_addr_phy[0] from their use as the image
 * addresses and their position after the *_vir arrays.
 */
int get_reg_info_mode_1(void *ctx,
			u32 op0, u32 op1, u32 op2, u32 op3,
			u32 op4, u32 op5, u32 op6, u32 op7,
			u32 op8, u32 op9, u32 op10, u32 op11,
			u32 op12, u32 op13, u32 op14, u32 op15,
			u32 layer0, u32 layer1, u32 layer2, u32 layer3,
			u32 layer4, u32 layer5, u32 layer6, u32 layer7,
			u32 layer8, u32 layer9, u32 layer10, u32 layer11,
			u32 layer12, u32 layer13, u32 layer14, u32 layer15,
			u32 layer16, u32 layer17, u32 layer18, u32 layer19,
			u32 layer20, u32 layer21, u32 layer22, u32 layer23,
			u32 layer24, u32 layer25, u32 layer26, u32 layer27,
			u32 layer28, u32 layer29, u32 layer30, u32 layer31,
			u32 layer32, u32 layer33, u32 layer34, u32 layer35,
			u32 layer36, u8 *blob_table, u32 *reg_info)
{
	u32 regs[10];
	void (*printfn)(const char *, ...);
	u8 *in_blob = blob_table + (s16)op2 * 16;
	u8 *out_blob = blob_table + (s16)op6 * 16;
	u8 conv_mode = (u8)op10;
	u8 conv_kw = (u8)(op10 >> 8);
	u16 conv_kch = (u16)(op10 >> 16);
	u16 conv_kn = (u16)op11;
	u8 conv_stride = (u8)op13;
	u8 conv_pad_left = (u8)(op13 >> 8);
	u16 img_w = *(u16 *)(in_blob + 2);
	u32 out_w = *(u16 *)(out_blob + 2);
	u32 input_addr = layer13;
	u32 output_addr = layer29;
	u32 kernel_addr = layer2;
	u32 other_kernel_addr = layer4;
	u32 bias_img_w;
	u32 img_h_ch;
	u32 kernel_w_stride;
	u32 conv_padding;
	u32 pooling;
	u32 pooling_padding;
	u32 max_m2;
	u32 max_m3;
	u32 kernel_step;
	u32 output_step;
	u32 line_stride;
	u16 kernel_m;
	u16 full;
	u16 rest;
	int i;

	if (conv_mode != 1) {
		printfn = *(void (**)(const char *, ...))((u8 *)ctx + 8);
		printfn("Error: get_reg_info_mode_1(): input conv mode\n");
		return -1;
	}

	/* img_bias_en, img_w_minus1 */
	bias_img_w = ((layer0 >> 8) & 0xff) | ((u32)(u16)(img_w - 1) << 16);
	/* img_h_minus1, img_ch_minus1 */
	img_h_ch = (u16)(*(u16 *)(in_blob + 4) - 1) |
		   ((u32)(u16)(*(u16 *)(in_blob + 6) - 1) << 16);
	/* kernel_w, conv_stride; kernel_m_minus1 is or-ed in per block */
	kernel_w_stride = ((u32)conv_kw << 16) | ((u32)conv_stride << 24);
	/* left, right, top (op bytes 53..55), bottom (op byte 56) */
	conv_padding = (op13 >> 8) | (op14 << 24);
	/* has_pool, pool_type (op bytes 58, 59), pool_kw, pool_stride (60, 61) */
	pooling = (op14 >> 16) | (op15 << 16);
	/* pool_pad_right, pool_pad_bottom (op bytes 62, 63) */
	pooling_padding = op15 >> 16;

	max_m2 = get_max_kernel_m_table2(conv_kch);
	max_m3 = get_max_kernel_m_table3((u16)(img_w + conv_pad_left));
	kernel_m = max_m2 < max_m3 ? max_m2 : max_m3;
	full = __aeabi_uidiv(conv_kn, kernel_m);
	rest = NNE_UREM(conv_kn, kernel_m);

	/* conv_mode 1, kernel_mode 0 in every block */
	if (full == 0 || (full == 1 && rest == 0)) {
		get_reg_value_10(1, input_addr, bias_img_w, img_h_ch, 0,
				 kernel_addr,
				 (u16)(conv_kn - 1) | kernel_w_stride,
				 conv_padding, other_kernel_addr, pooling,
				 pooling_padding, output_addr, 0, 0, 0, regs);
		memcpy(reg_info, regs, 0x28);
		return 0;
	}

	kernel_step = (u32)conv_kw * conv_kw * conv_kch * kernel_m;
	output_step = kernel_m * out_w;
	line_stride = (conv_kn - kernel_m) * out_w;

	for (i = 0; i < full; i++) {
		get_reg_value_10(1, input_addr, bias_img_w, img_h_ch, 0,
				 kernel_addr + i * kernel_step,
				 (u16)(kernel_m - 1) | kernel_w_stride,
				 conv_padding,
				 other_kernel_addr + i * kernel_m * 9, pooling,
				 pooling_padding, output_addr + i * output_step,
				 line_stride, 0, 0, regs);
		memcpy(reg_info + i * 10, regs, 0x28);
	}
	reg_info += full * 10;

	if (rest == 0)
		return 0;

	line_stride = full * output_step;
	get_reg_value_10(1, input_addr, bias_img_w, img_h_ch, 0,
			 kernel_addr + full * kernel_step,
			 (u16)(rest - 1) | kernel_w_stride, conv_padding,
			 other_kernel_addr + full * kernel_m * 9, pooling,
			 pooling_padding, output_addr + line_stride,
			 line_stride, 0, 0, regs);
	memcpy(reg_info, regs, 0x28);
	return 0;
}

/*
 * Variant of get_reg_info_mode_1() for a 1x1 kernel without padding or pooling.
 * Instead of splitting the kernels, it splits the image into strips of 5 lines
 * and runs all kernels on each. Builds one register block (0x28 bytes) per
 * strip and stores them back to back in reg_info. It accepts only layers whose
 * kernel count exceeds the conv_mode 1 limit but not 512, and more than 5 lines.
 *
 * The blocks are programmed with conv_mode 0, although the layer must have
 * conv_mode 1. This is what the binary does: it stores 0 in both mode bytes.
 *
 * op is 16 words and layer 0x94 bytes, both passed by value; field names come
 * from print_layer_info() and print_reg_input_info(). Blob: +2 w, +4 h, +6 ch.
 *
 * The stock code leaves the AXI bytes, int_status, int_mask and the padding of
 * the register input block uninitialised. get_reg_value_10() ignores them; they
 * are 0 here. Unlike get_reg_info_mode_0(), ctx is not checked.
 *
 * Uncertain: layer13 and layer29 have no name in the binary's strings. They are
 * read as input_addr_phy[0] and output_addr_phy[0] from their use as the image
 * addresses and their position after the *_vir arrays.
 */
int get_reg_info_mode_1_opt(void *ctx,
			    u32 op0, u32 op1, u32 op2, u32 op3,
			    u32 op4, u32 op5, u32 op6, u32 op7,
			    u32 op8, u32 op9, u32 op10, u32 op11,
			    u32 op12, u32 op13, u32 op14, u32 op15,
			    u32 layer0, u32 layer1, u32 layer2, u32 layer3,
			    u32 layer4, u32 layer5, u32 layer6, u32 layer7,
			    u32 layer8, u32 layer9, u32 layer10, u32 layer11,
			    u32 layer12, u32 layer13, u32 layer14, u32 layer15,
			    u32 layer16, u32 layer17, u32 layer18, u32 layer19,
			    u32 layer20, u32 layer21, u32 layer22, u32 layer23,
			    u32 layer24, u32 layer25, u32 layer26, u32 layer27,
			    u32 layer28, u32 layer29, u32 layer30, u32 layer31,
			    u32 layer32, u32 layer33, u32 layer34, u32 layer35,
			    u32 layer36, u8 *blob_table, u32 *reg_info)
{
	u32 regs[10];
	void (*printfn)(const char *, ...);
	u8 *in_blob = blob_table + (s16)op2 * 16;
	u8 *out_blob = blob_table + (s16)op6 * 16;
	u8 conv_mode = (u8)op10;
	u8 conv_kw = (u8)(op10 >> 8);
	u16 conv_kch = (u16)(op10 >> 16);
	u16 conv_kn = (u16)op11;
	u8 conv_stride = (u8)op13;
	u8 conv_pad_left = (u8)(op13 >> 8);
	u8 conv_pad_right = (u8)(op13 >> 16);
	u8 conv_pad_top = (u8)(op13 >> 24);
	u8 conv_pad_bottom = (u8)op14;
	u8 has_pool = (u8)(op14 >> 16);
	u16 img_w = *(u16 *)(in_blob + 2);
	u16 img_h = *(u16 *)(in_blob + 4);
	u16 img_ch = *(u16 *)(in_blob + 6);
	u16 out_w = *(u16 *)(out_blob + 2);
	u16 out_ch = *(u16 *)(out_blob + 6);
	u32 input_addr = layer13;
	u32 output_addr = layer29;
	u32 kernel_addr = layer2;
	u32 other_kernel_addr = layer4;
	u32 bias_img_w;
	u32 img_ch_minus1;
	u32 kernel_m_w_stride;
	u32 conv_padding;
	u32 pooling;
	u32 pooling_padding;
	u32 max_m2;
	u32 max_m3;
	u32 input_step;
	u32 output_step;
	u16 kernel_m;
	u16 full;
	u16 rest;
	int i;

	if (conv_mode != 1) {
		printfn = *(void (**)(const char *, ...))((u8 *)ctx + 8);
		printfn("Error: get_reg_info_mode_1_opt(): input conv mode\n");
		return -1;
	}

	max_m2 = get_max_kernel_m_table2(conv_kch);
	max_m3 = get_max_kernel_m_table3((u16)(img_w + conv_pad_left));
	kernel_m = max_m2 < max_m3 ? max_m2 : max_m3;

	if (conv_kw != 1 || conv_pad_left || conv_pad_right || conv_pad_top ||
	    conv_pad_bottom || has_pool || conv_kn <= kernel_m || img_h <= 5 ||
	    conv_kn > 0x200) {
		printfn = *(void (**)(const char *, ...))((u8 *)ctx + 8);
		printfn("Error: get_reg_info_mode_1_opt(): kw!=1 or padding!=0 or pool_en!=0 or img_h<=5 or km<=MAX\n");
		return -1;
	}

	/* img_bias_en, img_w_minus1 */
	bias_img_w = ((layer0 >> 8) & 0xff) | ((u32)(u16)(img_w - 1) << 16);
	/* img_h_minus1 is or-ed in per block */
	img_ch_minus1 = (u32)(u16)(img_ch - 1) << 16;
	/* kernel_m_minus1, kernel_w, conv_stride */
	kernel_m_w_stride = (u16)(conv_kn - 1) | ((u32)conv_kw << 16) |
			    ((u32)conv_stride << 24);
	/* left, right, top (op bytes 53..55), bottom (op byte 56); all 0 here */
	conv_padding = (op13 >> 8) | (op14 << 24);
	/* has_pool (0 here), pool_type (op byte 59), pool_kw, pool_stride (60, 61) */
	pooling = (op14 >> 16) | (op15 << 16);
	/* pool_pad_right, pool_pad_bottom (op bytes 62, 63) */
	pooling_padding = op15 >> 16;

	full = img_h / 5;
	rest = img_h % 5;
	input_step = (u32)img_w * img_ch * 5;
	output_step = (u32)out_w * out_ch * 5;

	/* conv_mode 0, kernel_mode 0 in every block */
	for (i = 0; i < full; i++) {
		get_reg_value_10(0, input_addr + i * input_step, bias_img_w,
				 4 | img_ch_minus1, 0, kernel_addr,
				 kernel_m_w_stride, conv_padding,
				 other_kernel_addr, pooling, pooling_padding,
				 output_addr + i * output_step, 0, 0, 0, regs);
		memcpy(reg_info + i * 10, regs, 0x28);
	}
	reg_info += full * 10;

	if (rest == 0)
		return 0;

	get_reg_value_10(0, input_addr + full * input_step, bias_img_w,
			 (u16)(rest - 1) | img_ch_minus1, 0, kernel_addr,
			 kernel_m_w_stride, conv_padding, other_kernel_addr,
			 pooling, pooling_padding,
			 output_addr + full * output_step, 0, 0, 0, regs);
	memcpy(reg_info, regs, 0x28);
	return 0;
}

/*
 * Builds the register blocks (0x28 bytes each) for a conv_mode 2 layer and
 * stores them back to back in reg_info. The layer is split by channel: each
 * block takes max_m input channels and the same number of kernels, max_m being
 * the limit for the padded width.
 *
 * op is 16 words and layer 0x94 bytes, both passed by value; field names come
 * from print_layer_info() and print_reg_input_info(). Blob: +2 w, +4 h, +6 ch.
 *
 * The stock code leaves the AXI bytes, int_status, int_mask and the padding of
 * the register input block uninitialised. get_reg_value_10() ignores them; they
 * are 0 here.
 *
 * Suspected vendor bug: get_max_kernel_m_table3() returns 0 for a padded width
 * over 1024, and the division by max_m is not guarded. The block count comes
 * from the input channels only; conv_kn is never checked against them. Unlike
 * get_reg_info_mode_0(), ctx is not checked.
 *
 * Uncertain: layer13 and layer29 have no name in the binary's strings. They are
 * read as input_addr_phy[0] and output_addr_phy[0] from their use as the image
 * addresses and their position after the *_vir arrays.
 */
int get_reg_info_mode_2(void *ctx,
			u32 op0, u32 op1, u32 op2, u32 op3,
			u32 op4, u32 op5, u32 op6, u32 op7,
			u32 op8, u32 op9, u32 op10, u32 op11,
			u32 op12, u32 op13, u32 op14, u32 op15,
			u32 layer0, u32 layer1, u32 layer2, u32 layer3,
			u32 layer4, u32 layer5, u32 layer6, u32 layer7,
			u32 layer8, u32 layer9, u32 layer10, u32 layer11,
			u32 layer12, u32 layer13, u32 layer14, u32 layer15,
			u32 layer16, u32 layer17, u32 layer18, u32 layer19,
			u32 layer20, u32 layer21, u32 layer22, u32 layer23,
			u32 layer24, u32 layer25, u32 layer26, u32 layer27,
			u32 layer28, u32 layer29, u32 layer30, u32 layer31,
			u32 layer32, u32 layer33, u32 layer34, u32 layer35,
			u32 layer36, u8 *blob_table, u32 *reg_info)
{
	u32 regs[10];
	void (*printfn)(const char *, ...);
	u8 *in_blob = blob_table + (s16)op2 * 16;
	u8 *out_blob = blob_table + (s16)op6 * 16;
	u8 conv_mode = (u8)op10;
	u8 conv_kw = (u8)(op10 >> 8);
	u16 conv_kn = (u16)op11;
	u8 conv_stride = (u8)op13;
	u8 conv_pad_left = (u8)(op13 >> 8);
	u32 img_w = *(u16 *)(in_blob + 2);
	u16 img_h_minus1;
	u32 img_ch = *(u16 *)(in_blob + 6);
	u32 out_w = *(u16 *)(out_blob + 2);
	u32 input_addr = layer13;
	u32 output_addr = layer29;
	u32 kernel_addr = layer2;
	u32 other_kernel_addr = layer4;
	u32 bias_img_w;
	u32 kernel_w_stride;
	u32 conv_padding;
	u32 pooling;
	u32 pooling_padding;
	u32 max_m;
	u32 kernel_size;
	u32 in_line_stride;
	u32 out_line_stride;
	u16 m_minus1;
	u16 full;
	u16 rest;
	u32 i;

	if (conv_mode != 2) {
		printfn = *(void (**)(const char *, ...))((u8 *)ctx + 8);
		printfn("Error: get_reg_info_mode_2(): input conv mode\n");
		return -1;
	}

	/* img_bias_en, img_w_minus1 */
	bias_img_w = ((layer0 >> 8) & 0xff) | ((u32)(u16)(img_w - 1) << 16);
	/* img_ch_minus1 is or-ed in per block */
	img_h_minus1 = *(u16 *)(in_blob + 4) - 1;
	/* kernel_w, conv_stride; kernel_m_minus1 is or-ed in per block */
	kernel_w_stride = ((u32)conv_kw << 16) | ((u32)conv_stride << 24);
	/* left, right, top (op bytes 53..55), bottom (op byte 56) */
	conv_padding = (op13 >> 8) | (op14 << 24);
	/* has_pool, pool_type (op bytes 58, 59), pool_kw, pool_stride (60, 61) */
	pooling = (op14 >> 16) | (op15 << 16);
	/* pool_pad_right, pool_pad_bottom (op bytes 62, 63) */
	pooling_padding = op15 >> 16;

	max_m = get_max_kernel_m_table3((u16)(img_w + conv_pad_left));
	full = __aeabi_uidiv(img_ch, max_m);
	rest = NNE_UREM(img_ch, max_m);

	/* conv_mode 2, kernel_mode 0 in every block */
	if (full == 0 || (full == 1 && rest == 0)) {
		get_reg_value_10(2, input_addr, bias_img_w,
				 img_h_minus1 | ((u32)(u16)(img_ch - 1) << 16),
				 0, kernel_addr,
				 (u16)(conv_kn - 1) | kernel_w_stride,
				 conv_padding, other_kernel_addr, pooling,
				 pooling_padding, output_addr, 0, 0, 0, regs);
		memcpy(reg_info, regs, 0x28);
		return 0;
	}

	m_minus1 = max_m - 1;
	kernel_size = (u32)conv_kw * conv_kw;
	in_line_stride = (img_ch - max_m) * img_w;
	out_line_stride = (conv_kn - max_m) * out_w;

	for (i = 0; i < full; i++) {
		get_reg_value_10(2, input_addr + i * max_m * img_w, bias_img_w,
				 img_h_minus1 | ((u32)m_minus1 << 16),
				 in_line_stride,
				 kernel_addr + i * max_m * kernel_size,
				 m_minus1 | kernel_w_stride, conv_padding,
				 other_kernel_addr + i * max_m * 9, pooling,
				 pooling_padding,
				 output_addr + i * max_m * out_w,
				 out_line_stride, 0, 0, regs);
		memcpy(reg_info + i * 10, regs, 0x28);
	}
	reg_info += full * 10;

	if (rest == 0)
		return 0;

	m_minus1 = rest - 1;
	in_line_stride = max_m * full * img_w;
	out_line_stride = max_m * full * out_w;
	get_reg_value_10(2, input_addr + in_line_stride, bias_img_w,
			 img_h_minus1 | ((u32)m_minus1 << 16), in_line_stride,
			 kernel_addr + max_m * full * kernel_size,
			 m_minus1 | kernel_w_stride, conv_padding,
			 other_kernel_addr + max_m * full * 9, pooling,
			 pooling_padding, output_addr + out_line_stride,
			 out_line_stride, 0, 0, regs);
	memcpy(reg_info, regs, 0x28);
	return 0;
}

/*
 * Builds the register blocks (0x28 bytes each) that concatenate the inputs of a
 * layer along the channel axis. Each input is copied with 1x1 mode 2
 * convolutions of at most kernel_m channels, and lands after the channels of
 * the inputs before it. Blocks are stored back to back in reg_info.
 *
 * op is 16 words and layer 0x94 bytes, both passed by value; field names come
 * from print_layer_info() and print_reg_input_info(). Blob: +2 w, +4 h, +6 ch.
 *
 * ctx is not used. The width and height come from the output blob; those of the
 * inputs are not compared with it, and neither is the sum of their channels.
 *
 * The stock code leaves the AXI bytes, int_status, int_mask and the padding of
 * the register input block uninitialised (concat_w and resize_h set the AXI
 * bytes to 0x1f1f). get_reg_value_10() ignores them; they are 0 here.
 *
 * Suspected vendor bug: get_max_kernel_m_table3() returns 0 for a width over
 * 1024, and the division by kernel_m is not guarded. The input count is not
 * checked against the 8 entries of the index and address arrays.
 *
 * Uncertain: layer13.. and layer29 have no name in the binary's strings. They
 * are read as input_addr_phy[] and output_addr_phy[0] from their use as image
 * addresses and their position after the *_vir arrays.
 */
int get_reg_info_concat_c(void *ctx,
			  u32 op0, u32 op1, u32 op2, u32 op3,
			  u32 op4, u32 op5, u32 op6, u32 op7,
			  u32 op8, u32 op9, u32 op10, u32 op11,
			  u32 op12, u32 op13, u32 op14, u32 op15,
			  u32 layer0, u32 layer1, u32 layer2, u32 layer3,
			  u32 layer4, u32 layer5, u32 layer6, u32 layer7,
			  u32 layer8, u32 layer9, u32 layer10, u32 layer11,
			  u32 layer12, u32 layer13, u32 layer14, u32 layer15,
			  u32 layer16, u32 layer17, u32 layer18, u32 layer19,
			  u32 layer20, u32 layer21, u32 layer22, u32 layer23,
			  u32 layer24, u32 layer25, u32 layer26, u32 layer27,
			  u32 layer28, u32 layer29, u32 layer30, u32 layer31,
			  u32 layer32, u32 layer33, u32 layer34, u32 layer35,
			  u32 layer36, u8 *blob_table, u32 *reg_info)
{
	u32 op[16] = {
		op0, op1, op2, op3, op4, op5, op6, op7,
		op8, op9, op10, op11, op12, op13, op14, op15
	};
	/* layer + 0x34 up to the end of the layer block */
	u32 input_addr_phy[24] = {
		layer13, layer14, layer15, layer16,
		layer17, layer18, layer19, layer20,
		layer21, layer22, layer23, layer24,
		layer25, layer26, layer27, layer28,
		layer29, layer30, layer31, layer32,
		layer33, layer34, layer35, layer36
	};
	u32 regs[10];
	u16 input_num = *(u16 *)((u8 *)op + 4);
	s16 *input_blob_idx = (s16 *)((u8 *)op + 8);
	u8 *out_blob = blob_table + (s16)op6 * 16;
	u32 img_w = *(u16 *)(out_blob + 2);
	u32 img_h = *(u16 *)(out_blob + 4);
	u32 out_ch = *(u16 *)(out_blob + 6);
	u32 output_addr = layer29;
	u32 kernel_addr = layer2;
	u32 other_kernel_addr = layer4;
	u32 bias_img_w;
	u32 kernel_m;
	u32 in_ch;
	u32 ch_offset;
	u32 ch_minus1;
	u32 input;
	u32 output;
	int full;
	u32 rest;
	int i;
	int j;

	/* img_bias_en = 0, img_w_minus1 */
	bias_img_w = (u32)(u16)(img_w - 1) << 16;
	kernel_m = get_max_kernel_m_table3(img_w);

	ch_offset = 0;
	for (i = 0; i < input_num; i++) {
		in_ch = *(u16 *)(blob_table + input_blob_idx[i] * 16 + 6);
		input = input_addr_phy[i];
		output = output_addr + img_w * ch_offset;
		ch_offset += in_ch;

		full = (u16)__aeabi_uidiv(in_ch, kernel_m);
		rest = full ? (u16)NNE_UREM(in_ch, kernel_m) : 0;

		if (full == 0 || (full == 1 && rest == 0)) {
			/* one block holds the whole input: input stride 0 */
			rest = in_ch;
		} else {
			ch_minus1 = (u16)(kernel_m - 1);
			for (j = 0; j < full; j++) {
				/* conv_mode 2, kernel_w 1, conv_stride 1 */
				get_reg_value_10(2,
						 input + j * kernel_m * img_w,
						 bias_img_w,
						 (u16)(img_h - 1) |
						 (ch_minus1 << 16),
						 img_w * (in_ch - kernel_m),
						 kernel_addr,
						 ch_minus1 | 0x01010000, 0,
						 other_kernel_addr, 0, 0,
						 output + j * kernel_m * img_w,
						 img_w * (out_ch - kernel_m),
						 0, 0, regs);
				memcpy(reg_info + j * 10, regs, 0x28);
			}
			reg_info += full * 10;
			if (rest == 0)
				continue;
			input += full * kernel_m * img_w;
			output += full * kernel_m * img_w;
		}

		ch_minus1 = (u16)(rest - 1);
		get_reg_value_10(2, input, bias_img_w,
				 (u16)(img_h - 1) | (ch_minus1 << 16),
				 img_w * (in_ch - rest), kernel_addr,
				 ch_minus1 | 0x01010000, 0, other_kernel_addr,
				 0, 0, output, img_w * (out_ch - rest), 0, 0,
				 regs);
		memcpy(reg_info, regs, 0x28);
		reg_info += 10;
	}

	return 0;
}

/*
 * Builds the register blocks (10 words each) that concatenate the inputs of a
 * layer along the +2 dimension of the blob table. The inputs are written side
 * by side: input i starts at output + i * width, and the output line stride is
 * width * (count - 1). An input of more than 2048 lines is split into blocks
 * of 2048.
 *
 * ctx is unused. op (16 words) and layer (0x94 bytes) are passed by value;
 * two of the callers were checked and copy exactly these sizes. Offsets used:
 *   op    +0x04 u16 input count, +0x08 s16 input blob indices
 *   layer +0x08 kernel address, +0x10 other kernel parameter address,
 *         +0x34 input addresses, +0x74 output address
 *   blob_table entries are 0x10 bytes, with u16 dimensions at +2, +4 and +6
 *
 * Uncertain: the stock passes the first 15 arguments of get_reg_value_10 as a
 * 60-byte block and leaves its padding bytes (+2, +3, +9, +0x2a, +0x2b)
 * uninitialised. get_reg_value_10 never reads them; they are 0 here.
 *
 * Suspected vendor bug: the line count is the product of the +4 and +6
 * dimensions truncated to 16 bits. The input count and the return value of
 * get_reg_value_10 are not checked.
 */
int get_reg_info_concat_w(void *ctx,
			  u32 op0, u32 op1, u32 op2, u32 op3,
			  u32 op4, u32 op5, u32 op6, u32 op7,
			  u32 op8, u32 op9, u32 op10, u32 op11,
			  u32 op12, u32 op13, u32 op14, u32 op15,
			  u32 layer0, u32 layer1, u32 layer2, u32 layer3,
			  u32 layer4, u32 layer5, u32 layer6, u32 layer7,
			  u32 layer8, u32 layer9, u32 layer10, u32 layer11,
			  u32 layer12, u32 layer13, u32 layer14, u32 layer15,
			  u32 layer16, u32 layer17, u32 layer18, u32 layer19,
			  u32 layer20, u32 layer21, u32 layer22, u32 layer23,
			  u32 layer24, u32 layer25, u32 layer26, u32 layer27,
			  u32 layer28, u32 layer29, u32 layer30, u32 layer31,
			  u32 layer32, u32 layer33, u32 layer34, u32 layer35,
			  u32 layer36, u8 *blob_table, u32 *regs)
{
	u32 op[16];
	u32 layer[37];
	u32 block_regs[10];
	const u8 *blob;
	u32 count;
	u32 width;
	u32 blocks;
	u32 rest;
	u32 bias_img_w;
	u32 line_stride;
	u32 input;
	u32 output;
	u32 i;
	u32 k;
	u16 lines;
	s16 index;

	(void)ctx;

	op[0] = op0;
	op[1] = op1;
	op[2] = op2;
	op[3] = op3;
	op[4] = op4;
	op[5] = op5;
	op[6] = op6;
	op[7] = op7;
	op[8] = op8;
	op[9] = op9;
	op[10] = op10;
	op[11] = op11;
	op[12] = op12;
	op[13] = op13;
	op[14] = op14;
	op[15] = op15;

	layer[0] = layer0;
	layer[1] = layer1;
	layer[2] = layer2;
	layer[3] = layer3;
	layer[4] = layer4;
	layer[5] = layer5;
	layer[6] = layer6;
	layer[7] = layer7;
	layer[8] = layer8;
	layer[9] = layer9;
	layer[10] = layer10;
	layer[11] = layer11;
	layer[12] = layer12;
	layer[13] = layer13;
	layer[14] = layer14;
	layer[15] = layer15;
	layer[16] = layer16;
	layer[17] = layer17;
	layer[18] = layer18;
	layer[19] = layer19;
	layer[20] = layer20;
	layer[21] = layer21;
	layer[22] = layer22;
	layer[23] = layer23;
	layer[24] = layer24;
	layer[25] = layer25;
	layer[26] = layer26;
	layer[27] = layer27;
	layer[28] = layer28;
	layer[29] = layer29;
	layer[30] = layer30;
	layer[31] = layer31;
	layer[32] = layer32;
	layer[33] = layer33;
	layer[34] = layer34;
	layer[35] = layer35;
	layer[36] = layer36;

	count = *(u16 *)((u8 *)op + 0x4);

	for (i = 0; i < count; i++) {
		index = *(s16 *)((u8 *)op + 0x8 + i * 2);
		blob = blob_table + index * 0x10;
		width = *(const u16 *)(blob + 2);
		lines = *(const u16 *)(blob + 4) * *(const u16 *)(blob + 6);
		bias_img_w = (width - 1) << 16;
		line_stride = width * (count - 1);
		input = *(u32 *)((u8 *)layer + 0x34 + i * 4);
		output = *(u32 *)((u8 *)layer + 0x74) + i * width;

		blocks = lines >> 11;
		rest = lines & 0x7ff;
		if (blocks == 0 || (blocks == 1 && rest == 0)) {
			/* one block holds the whole input */
			rest = lines;
		} else {
			for (k = 0; k < blocks; k++) {
				get_reg_value_10(2, input + k * width * 0x800,
						 bias_img_w, 0x7ff, 0,
						 layer[0x8 / 4], 0x01010000, 0,
						 layer[0x10 / 4], 0, 0,
						 output + k * width * count * 0x800,
						 line_stride, 0x1f1f, 0,
						 block_regs);
				memcpy(regs + k * 10, block_regs, 0x28);
			}
			regs += blocks * 10;
			if (rest == 0)
				continue;
			input += blocks * width * 0x800;
			output += blocks * width * count * 0x800;
		}

		/* the line field is 16 bits, so 0 lines would give 0xffff */
		get_reg_value_10(2, input, bias_img_w, (u16)(rest - 1), 0,
				 layer[0x8 / 4], 0x01010000, 0, layer[0x10 / 4],
				 0, 0, output, line_stride, 0x1f1f, 0,
				 block_regs);
		memcpy(regs, block_regs, 0x28);
		regs += 10;
	}

	return 0;
}

/*
 * Builds the register blocks (0x28 bytes each) that double the height of a blob.
 * Every run of at most kernel_m channels is copied twice with a 1x1 mode 2
 * convolution: once to the output and once w * ch bytes further, with an output
 * stride that skips the other copy. Blocks are stored back to back in reg_info.
 *
 * op is 16 words and layer 0x94 bytes, both passed by value; field names come
 * from print_layer_info() and print_reg_input_info(). Blob: +2 w, +4 h, +6 ch.
 *
 * The error string calls this function nne_driver_resize_h(); the symbol is
 * get_reg_info_resize_h. ctx is not checked, unlike in get_reg_info_mode_0().
 *
 * The stock code leaves the padding of the register input block uninitialised
 * (upper half of conv_kernel_mode, second byte of bias_img_w, upper half of
 * pooling_padding). get_reg_value_10() ignores it; it is 0 here.
 *
 * Suspected vendor bug: get_max_kernel_m_table3() returns 0 for a width over
 * 1024, and the division by kernel_m is not guarded.
 *
 * Uncertain: layer13 and layer29 have no name in the binary's strings. They are
 * read as input_addr_phy[0] and output_addr_phy[0] from their use as the image
 * addresses and their position after the *_vir arrays.
 */
int get_reg_info_resize_h(void *ctx,
			  u32 op0, u32 op1, u32 op2, u32 op3,
			  u32 op4, u32 op5, u32 op6, u32 op7,
			  u32 op8, u32 op9, u32 op10, u32 op11,
			  u32 op12, u32 op13, u32 op14, u32 op15,
			  u32 layer0, u32 layer1, u32 layer2, u32 layer3,
			  u32 layer4, u32 layer5, u32 layer6, u32 layer7,
			  u32 layer8, u32 layer9, u32 layer10, u32 layer11,
			  u32 layer12, u32 layer13, u32 layer14, u32 layer15,
			  u32 layer16, u32 layer17, u32 layer18, u32 layer19,
			  u32 layer20, u32 layer21, u32 layer22, u32 layer23,
			  u32 layer24, u32 layer25, u32 layer26, u32 layer27,
			  u32 layer28, u32 layer29, u32 layer30, u32 layer31,
			  u32 layer32, u32 layer33, u32 layer34, u32 layer35,
			  u32 layer36, u8 *blob_table, u32 *reg_info)
{
	/* awchn_outstanding_max = archn_outstanding_max = 31, awid = arid = 0 */
	const u32 axi_ids = 0x1f1f;
	u32 regs[10];
	void (*printfn)(const char *, ...);
	u8 *in_blob = blob_table + (s16)op2 * 16;
	u8 *out_blob = blob_table + (s16)op6 * 16;
	u32 img_w = *(u16 *)(in_blob + 2);
	u32 img_h = *(u16 *)(in_blob + 4);
	u32 img_ch = *(u16 *)(in_blob + 6);
	u32 input = layer13;
	u32 output = layer29;
	u32 kernel_addr = layer2;
	u32 other_kernel_addr = layer4;
	u32 bias_img_w;
	u32 img_h_ch;
	u32 kernel_m_w_stride;
	u32 input_stride;
	u32 output_stride;
	u32 line_size;
	u32 run_size;
	u32 kernel_m;
	u32 full;
	u32 rest;
	u32 i;

	if (*(u16 *)(out_blob + 4) != img_h * 2 ||
	    *(u16 *)(out_blob + 6) != img_ch ||
	    *(u16 *)(out_blob + 2) != img_w) {
		printfn = *(void (**)(const char *, ...))((u8 *)ctx + 8);
		printfn("Error: nne_driver_resize_h(): (((ih * 2) != oh) || (iw != ow) || (ic != oc))!\n");
		return -1;
	}

	/* img_bias_en = 0, img_w_minus1 */
	bias_img_w = (u32)(u16)(img_w - 1) << 16;
	kernel_m = get_max_kernel_m_table3(img_w);
	line_size = img_ch * img_w;
	full = (u16)__aeabi_uidiv(img_ch, kernel_m);
	rest = (u16)NNE_UREM(img_ch, kernel_m);

	if (full == 0 || (full == 1 && rest == 0)) {
		/* one run holds all channels: input stride 0 */
		rest = img_ch;
	} else {
		/* img_h_minus1, img_ch_minus1 */
		img_h_ch = (u16)(img_h - 1) |
			   ((u32)(u16)(kernel_m - 1) << 16);
		/* kernel_m_minus1, kernel_w = 1, conv_stride = 1 */
		kernel_m_w_stride = (u16)(kernel_m - 1) | 0x01010000;
		input_stride = (img_ch - kernel_m) * img_w;
		output_stride = img_w * (img_ch + (img_ch - kernel_m));
		run_size = kernel_m * img_w;

		for (i = 0; i < full; i++) {
			get_reg_value_10(2, input, bias_img_w, img_h_ch,
					 input_stride, kernel_addr,
					 kernel_m_w_stride, 0,
					 other_kernel_addr, 0, 0, output,
					 output_stride, axi_ids, 0, regs);
			memcpy(reg_info, regs, 0x28);
			get_reg_value_10(2, input, bias_img_w, img_h_ch,
					 input_stride, kernel_addr,
					 kernel_m_w_stride, 0,
					 other_kernel_addr, 0, 0,
					 output + line_size, output_stride,
					 axi_ids, 0, regs);
			memcpy(reg_info + 10, regs, 0x28);
			reg_info += 20;
			input += run_size;
			output += run_size;
		}
		if (rest == 0)
			return 0;
	}

	img_h_ch = (u16)(img_h - 1) | ((u32)(u16)(rest - 1) << 16);
	kernel_m_w_stride = (u16)(rest - 1) | 0x01010000;
	input_stride = (img_ch - rest) * img_w;
	output_stride = img_w * (img_ch + (img_ch - rest));

	get_reg_value_10(2, input, bias_img_w, img_h_ch, input_stride,
			 kernel_addr, kernel_m_w_stride, 0, other_kernel_addr,
			 0, 0, output, output_stride, axi_ids, 0, regs);
	memcpy(reg_info, regs, 0x28);
	get_reg_value_10(2, input, bias_img_w, img_h_ch, input_stride,
			 kernel_addr, kernel_m_w_stride, 0, other_kernel_addr,
			 0, 0, output + line_size, output_stride, axi_ids, 0,
			 regs);
	memcpy(reg_info + 10, regs, 0x28);
	return 0;
}

/*
 * Build the register blocks for a "concat group" layer: output n takes the
 * next c/2 channels of every input blob and stacks them along the channel axis.
 * One 10-word register block is written to regs per (output, input) pair.
 *
 * op0..op15 are the 0x40-byte operator descriptor and layer0..layer36 the
 * 0x94-byte layer descriptor, both passed by value (field names from
 * print_layer_info). A blob_table entry is 16 bytes: width at +2, height at +4,
 * channels at +6.
 *
 * Uncertain:
 * - ctx is never read, so its type comes from the callers only.
 * - The physical address arrays are taken to have 8 entries, like the virtual
 *   ones print_layer_info prints. Neither the binary nor this code checks
 *   input_num and output_num against that.
 * - The stock code leaves the padding bytes of the register descriptor
 *   uninitialised (upper half of conv_kernel_mode, second byte of bias_img_w,
 *   upper half of pooling_padding). They are 0 here; get_reg_value_10 ignores
 *   them.
 */
int get_reg_info_build_concat_group(void *ctx,
				    u32 op0, u32 op1, u32 op2, u32 op3,
				    u32 op4, u32 op5, u32 op6, u32 op7,
				    u32 op8, u32 op9, u32 op10, u32 op11,
				    u32 op12, u32 op13, u32 op14, u32 op15,
				    u32 layer0, u32 layer1, u32 layer2, u32 layer3,
				    u32 layer4, u32 layer5, u32 layer6, u32 layer7,
				    u32 layer8, u32 layer9, u32 layer10, u32 layer11,
				    u32 layer12, u32 layer13, u32 layer14, u32 layer15,
				    u32 layer16, u32 layer17, u32 layer18, u32 layer19,
				    u32 layer20, u32 layer21, u32 layer22, u32 layer23,
				    u32 layer24, u32 layer25, u32 layer26, u32 layer27,
				    u32 layer28, u32 layer29, u32 layer30, u32 layer31,
				    u32 layer32, u32 layer33, u32 layer34, u32 layer35,
				    u32 layer36, u8 *blob_table,
				    u32 *regs)
{
	u32 op[16] = {
		op0, op1, op2, op3, op4, op5, op6, op7,
		op8, op9, op10, op11, op12, op13, op14, op15
	};
	/* layer + 0x34 and layer + 0x74 */
	u32 input_addr_phy[8] = {
		layer13, layer14, layer15, layer16,
		layer17, layer18, layer19, layer20
	};
	u32 output_addr_phy[8] = {
		layer29, layer30, layer31, layer32,
		layer33, layer34, layer35, layer36
	};
	u32 reg_values[10];
	u16 input_num = *(u16 *)((u8 *)op + 4);
	u16 output_num = *(u16 *)((u8 *)op + 6);
	s16 *input_blob_idx = (s16 *)((u8 *)op + 8);
	s16 *output_blob_idx = (s16 *)((u8 *)op + 24);
	u32 kernel_addr_phy = layer2;
	u32 other_kernel_addr_phy = layer4;
	u8 *blob;
	u32 img_w;
	u32 img_h;
	u32 img_ch;
	u32 half_ch;
	u32 ch_offset;
	u32 out_size;
	int i;
	int j;

	blob = blob_table + input_blob_idx[0] * 16;
	img_w = *(u16 *)(blob + 2);
	img_h = *(u16 *)(blob + 4);
	img_ch = *(u16 *)(blob + 6);

	ch_offset = 0;
	for (i = 0; i < output_num; i++) {
		blob = blob_table + output_blob_idx[i] * 16;
		half_ch = *(u16 *)(blob + 6) >> 1;
		out_size = half_ch * img_w;

		for (j = 0; j < input_num; j++) {
			get_reg_value_10(2, /* conv_mode 2, kernel_mode 0 */
					 input_addr_phy[j] + img_w * ch_offset,
					 /* bias off, width - 1 */
					 ((img_w - 1) & 0xffff) << 16,
					 /* height - 1, channels - 1 */
					 ((img_h - 1) & 0xffff) |
					 (((half_ch - 1) & 0xffff) << 16),
					 img_w * (img_ch - half_ch),
					 kernel_addr_phy,
					 /* kernel_m - 1, kernel_w 1, stride 1 */
					 ((half_ch - 1) & 0xffff) | 0x01010000,
					 0,
					 other_kernel_addr_phy,
					 0,
					 0,
					 output_addr_phy[i] + j * out_size,
					 out_size,
					 0x1f1f, /* aw/ar outstanding max 31 */
					 0,
					 reg_values);
			memcpy(regs, reg_values, 0x28);
			regs += 10;
		}
		ch_offset += half_ch;
	}

	return 0;
}

/*
 * Builds the register blocks (0x28 bytes each) that split a blob along the
 * channel axis: output i takes the next c channels of the input, c being the
 * channel count of its own blob. An output with more channels than
 * get_max_kernel_m_table3() allows for the image width is copied in several
 * runs. Blocks are stored back to back in reg_info.
 *
 * op is 16 words and layer 0x94 bytes, both passed by value; field names come
 * from print_layer_info() and print_reg_input_info(). Blob: +2 w, +4 h, +6 ch.
 *
 * ctx is not used or checked. For a width above 1024 the table returns 0 and
 * the stock code still divides by it; libgcc's division then returns 0, which
 * selects the single-run branch.
 *
 * Uncertain:
 * - layer13 and layer29..36 have no name in the binary's strings. They are read
 *   as input_addr_phy[0] and output_addr_phy[] from their use as image
 *   addresses. The stock code does not limit output_num to the 8 entries.
 * - The stock code leaves the padding bytes of the register descriptor
 *   uninitialised (upper half of conv_kernel_mode, second byte of bias_img_w,
 *   upper half of pooling_padding). They are 0 here; get_reg_value_10 ignores
 *   them.
 */
int get_reg_info_split_c(void *ctx,
			 u32 op0, u32 op1, u32 op2, u32 op3,
			 u32 op4, u32 op5, u32 op6, u32 op7,
			 u32 op8, u32 op9, u32 op10, u32 op11,
			 u32 op12, u32 op13, u32 op14, u32 op15,
			 u32 layer0, u32 layer1, u32 layer2, u32 layer3,
			 u32 layer4, u32 layer5, u32 layer6, u32 layer7,
			 u32 layer8, u32 layer9, u32 layer10, u32 layer11,
			 u32 layer12, u32 layer13, u32 layer14, u32 layer15,
			 u32 layer16, u32 layer17, u32 layer18, u32 layer19,
			 u32 layer20, u32 layer21, u32 layer22, u32 layer23,
			 u32 layer24, u32 layer25, u32 layer26, u32 layer27,
			 u32 layer28, u32 layer29, u32 layer30, u32 layer31,
			 u32 layer32, u32 layer33, u32 layer34, u32 layer35,
			 u32 layer36, u8 *blob_table, u32 *reg_info)
{
	/* kernel_w = 1, conv_stride = 1; kernel_m_minus1 is the low half */
	const u32 kernel_w_stride = 0x01010000;
	/* awchn_outstanding_max = archn_outstanding_max = 31, awid = arid = 0 */
	const u32 axi_ids = 0x1f1f;
	u32 op[16] = {
		op0, op1, op2, op3, op4, op5, op6, op7,
		op8, op9, op10, op11, op12, op13, op14, op15,
	};
	/* layer + 0x74 */
	u32 output_addr[8] = {
		layer29, layer30, layer31, layer32,
		layer33, layer34, layer35, layer36,
	};
	u32 regs[10];
	u16 output_num = *(u16 *)((u8 *)op + 6);
	s16 *output_blob_idx = (s16 *)((u8 *)op + 24);
	u8 *in_blob = blob_table + *(s16 *)((u8 *)op + 8) * 16;
	u32 input_addr = layer13;
	u32 kernel_addr = layer2;
	u32 other_kernel_addr = layer4;
	u32 img_w = *(u16 *)(in_blob + 2);
	u32 in_ch = *(u16 *)(in_blob + 6);
	u32 img_h_minus1 = (u16)(*(u16 *)(in_blob + 4) - 1);
	/* img_bias_en = 0, img_w_minus1 */
	u32 bias_img_w = (u32)(u16)(img_w - 1) << 16;
	u32 ch_offset = 0;
	u32 max_m;
	u32 run_size;
	u32 out_ch;
	u32 full;
	u32 rest;
	u32 m_minus1;
	u32 i;
	u32 j;

	max_m = get_max_kernel_m_table3(img_w);
	run_size = img_w * max_m;

	for (i = 0; i < output_num; i++) {
		out_ch = *(u16 *)(blob_table + output_blob_idx[i] * 16 + 6);
		full = (u16)__aeabi_uidiv(out_ch, max_m);
		rest = full ? (u16)NNE_UREM(out_ch, max_m) : 0;

		if (full == 0 || (full == 1 && rest == 0)) {
			m_minus1 = (u16)(out_ch - 1);
			get_reg_value_10(2, input_addr + img_w * ch_offset,
					 bias_img_w,
					 img_h_minus1 | (m_minus1 << 16),
					 img_w * (in_ch - out_ch), kernel_addr,
					 m_minus1 | kernel_w_stride, 0,
					 other_kernel_addr, 0, 0,
					 output_addr[i], 0, axi_ids, 0, regs);
			memcpy(reg_info, regs, 0x28);
			reg_info += 10;
			ch_offset += out_ch;
			continue;
		}

		m_minus1 = (u16)(max_m - 1);
		for (j = 0; j < full; j++) {
			get_reg_value_10(2,
					 input_addr + img_w * ch_offset +
					 j * run_size,
					 bias_img_w,
					 img_h_minus1 | (m_minus1 << 16),
					 img_w * (in_ch - max_m), kernel_addr,
					 m_minus1 | kernel_w_stride, 0,
					 other_kernel_addr, 0, 0,
					 output_addr[i] + j * run_size,
					 img_w * (out_ch - max_m), axi_ids, 0,
					 regs);
			memcpy(reg_info + j * 10, regs, 0x28);
		}
		reg_info += full * 10;

		if (rest != 0) {
			m_minus1 = (u16)(rest - 1);
			get_reg_value_10(2,
					 input_addr +
					 img_w * (ch_offset + max_m * full),
					 bias_img_w,
					 img_h_minus1 | (m_minus1 << 16),
					 img_w * (in_ch - rest), kernel_addr,
					 m_minus1 | kernel_w_stride, 0,
					 other_kernel_addr, 0, 0,
					 output_addr[i] + full * run_size,
					 img_w * (out_ch - rest), axi_ids, 0,
					 regs);
			memcpy(reg_info, regs, 0x28);
			reg_info += 10;
		}
		ch_offset += out_ch;
	}
	return 0;
}

/*
 * Builds the register blocks (0x28 bytes each) that split a blob along w into
 * output_num equal parts. Each part is copied with a 1x1 mode 2 convolution in
 * runs of at most 2048 lines (h * ch lines in total). Blocks are stored back to
 * back in reg_info.
 *
 * op is 16 words and layer 0x94 bytes, both passed by value; field names come
 * from print_layer_info() and print_reg_input_info(). Blob: +2 w, +4 h, +6 ch.
 *
 * ctx is not used or checked, unlike in get_reg_info_mode_0(). The stock code
 * indexes layer29.. by output number without a limit; more than 8 outputs would
 * run past the layer block (into blob_table there, past output_addr[] here).
 *
 * Uncertain: layer13 and layer29..36 have no name in the binary's strings. They
 * are read as input_addr_phy[0] and output_addr_phy[] from their use as image
 * addresses and their position after the *_vir arrays.
 */
int get_reg_info_split_w(void *ctx,
			 u32 op0, u32 op1, u32 op2, u32 op3,
			 u32 op4, u32 op5, u32 op6, u32 op7,
			 u32 op8, u32 op9, u32 op10, u32 op11,
			 u32 op12, u32 op13, u32 op14, u32 op15,
			 u32 layer0, u32 layer1, u32 layer2, u32 layer3,
			 u32 layer4, u32 layer5, u32 layer6, u32 layer7,
			 u32 layer8, u32 layer9, u32 layer10, u32 layer11,
			 u32 layer12, u32 layer13, u32 layer14, u32 layer15,
			 u32 layer16, u32 layer17, u32 layer18, u32 layer19,
			 u32 layer20, u32 layer21, u32 layer22, u32 layer23,
			 u32 layer24, u32 layer25, u32 layer26, u32 layer27,
			 u32 layer28, u32 layer29, u32 layer30, u32 layer31,
			 u32 layer32, u32 layer33, u32 layer34, u32 layer35,
			 u32 layer36, u8 *blob_table, u32 *reg_info)
{
	/* kernel_m_minus1 = 0, kernel_w = 1, conv_stride = 1 */
	const u32 kernel_m_w_stride = 0x01010000;
	/* awchn_outstanding_max = archn_outstanding_max = 31, awid = arid = 0 */
	const u32 axi_ids = 0x1f1f;
	u32 regs[10];
	u32 output_addr[8] = {
		layer29, layer30, layer31, layer32,
		layer33, layer34, layer35, layer36,
	};
	u8 *in_blob = blob_table + (s16)op2 * 16;
	u16 output_num = (u16)(op1 >> 16);
	u32 input_addr = layer13;
	u32 kernel_addr = layer2;
	u32 other_kernel_addr = layer4;
	u32 bias_img_w;
	u32 line_stride;
	u32 lines;
	u32 run_size;
	int part_w;
	int full;
	int rest;
	int i;
	int j;

	part_w = __aeabi_idiv(*(u16 *)(in_blob + 2), output_num);
	lines = *(u16 *)(in_blob + 4) * *(u16 *)(in_blob + 6);

	/* img_bias_en = 0, img_w_minus1 */
	bias_img_w = (u32)(u16)(part_w - 1) << 16;
	line_stride = part_w * (output_num - 1);
	full = (u16)(lines >> 11);
	rest = lines & 0x7ff;

	if (full == 0 || (full == 1 && rest == 0)) {
		for (i = 0; i < output_num; i++) {
			get_reg_value_10(2, input_addr + i * part_w, bias_img_w,
					 (u16)(lines - 1), line_stride,
					 kernel_addr, kernel_m_w_stride, 0,
					 other_kernel_addr, 0, 0,
					 output_addr[i], 0, axi_ids, 0, regs);
			memcpy(reg_info + i * 10, regs, 0x28);
		}
		return 0;
	}

	run_size = part_w * 2048;
	for (i = 0; i < output_num; i++) {
		for (j = 0; j < full; j++) {
			get_reg_value_10(2,
					 input_addr + i * part_w +
					 j * run_size * output_num,
					 bias_img_w, 0x7ff, line_stride,
					 kernel_addr, kernel_m_w_stride, 0,
					 other_kernel_addr, 0, 0,
					 output_addr[i] + j * run_size, 0,
					 axi_ids, 0, regs);
			memcpy(reg_info + j * 10, regs, 0x28);
		}
		reg_info += full * 10;

		if (rest != 0) {
			get_reg_value_10(2,
					 input_addr + i * part_w +
					 full * run_size * output_num,
					 bias_img_w, (u16)(rest - 1), line_stride,
					 kernel_addr, kernel_m_w_stride, 0,
					 other_kernel_addr, 0, 0,
					 output_addr[i] + full * run_size, 0,
					 axi_ids, 0, regs);
			memcpy(reg_info, regs, 0x28);
			reg_info += 10;
		}
	}
	return 0;
}

int print_layer_info(void *ctx,
		     u32 op0, u32 op1, u32 op2, u32 op3,
		     u32 op4, u32 op5, u32 op6, u32 op7,
		     u32 op8, u32 op9, u32 op10, u32 op11,
		     u32 op12, u32 op13, u32 op14, u32 op15,
		     u32 layer0, u32 layer1, u32 layer2, u32 layer3,
		     u32 layer4, u32 layer5, u32 layer6, u32 layer7,
		     u32 layer8, u32 layer9, u32 layer10, u32 layer11,
		     u32 layer12, u32 layer13, u32 layer14, u32 layer15,
		     u32 layer16, u32 layer17, u32 layer18, u32 layer19,
		     u32 layer20, u32 layer21, u32 layer22, u32 layer23,
		     u32 layer24, u32 layer25, u32 layer26, u32 layer27,
		     u32 layer28, u32 layer29, u32 layer30, u32 layer31,
		     u32 layer32, u32 layer33, u32 layer34, u32 layer35,
		     u32 layer36, u8 *blob_table)
{
	u32 op[16];
	u32 layer[37];
	u8 *opb;
	u8 *lb;
	u8 *blob;
	u16 op_type;
	u16 input_num;
	u32 i;
	void (*printfn)(const char *, ...);

	op[0] = op0;
	op[1] = op1;
	op[2] = op2;
	op[3] = op3;
	op[4] = op4;
	op[5] = op5;
	op[6] = op6;
	op[7] = op7;
	op[8] = op8;
	op[9] = op9;
	op[10] = op10;
	op[11] = op11;
	op[12] = op12;
	op[13] = op13;
	op[14] = op14;
	op[15] = op15;
	layer[0] = layer0;
	layer[1] = layer1;
	layer[2] = layer2;
	layer[3] = layer3;
	layer[4] = layer4;
	layer[5] = layer5;
	layer[6] = layer6;
	layer[7] = layer7;
	layer[8] = layer8;
	layer[9] = layer9;
	layer[10] = layer10;
	layer[11] = layer11;
	layer[12] = layer12;
	layer[13] = layer13;
	layer[14] = layer14;
	layer[15] = layer15;
	layer[16] = layer16;
	layer[17] = layer17;
	layer[18] = layer18;
	layer[19] = layer19;
	layer[20] = layer20;
	layer[21] = layer21;
	layer[22] = layer22;
	layer[23] = layer23;
	layer[24] = layer24;
	layer[25] = layer25;
	layer[26] = layer26;
	layer[27] = layer27;
	layer[28] = layer28;
	layer[29] = layer29;
	layer[30] = layer30;
	layer[31] = layer31;
	layer[32] = layer32;
	layer[33] = layer33;
	layer[34] = layer34;
	layer[35] = layer35;
	layer[36] = layer36;

	opb = (u8 *)op;
	lb = (u8 *)layer;
	printfn = *(void (**)(const char *, ...))((u8 *)ctx + 8);

	printfn("\n");
	printfn("layer_idx\t=%d\n", *(u16 *)(opb + 0));
	printfn("op_type\t\t=%d\n", *(u16 *)(opb + 2));
	printfn("input_num\t=%d\n", *(u16 *)(opb + 4));
	printfn("output_num\t=%d\n", *(u16 *)(opb + 6));
	printfn("input_blob_idx[%d]={\n", 8);
	for (i = 0; i < 8; i++)
		printfn("%d,", *(s16 *)(opb + 8 + i * 2));
	printfn("}\n");
	printfn("output_blob_idx[%d]={\n", 8);
	for (i = 0; i < 8; i++)
		printfn("%d,", *(s16 *)(opb + 24 + i * 2));
	printfn("}\n");

	input_num = *(u16 *)(opb + 4);
	for (i = 0; i < input_num; i++) {
		blob = blob_table + *(u16 *)(opb + 8 + i * 2) * 16;
		printfn("blob_[%d]: w[%d] h[%d] c[%d] is_input[%d] is_output[%d] quan_shift[%d]\n",
			*(u16 *)(opb + 8 + i * 2),
			*(u16 *)(blob + 2), *(u16 *)(blob + 4), *(u16 *)(blob + 6),
			*(u16 *)(blob + 10), *(u16 *)(blob + 12),
			*(s16 *)(blob + 14));
	}

	op_type = *(u16 *)(opb + 2);
	if (op_type == 0) {
		printfn("conv_mode\t\t=%d\n", opb[40]);
		printfn("conv_kw\t\t\t=%d\n", opb[41]);
		printfn("conv_kch\t\t\t=%d\n", *(u16 *)(opb + 42));
		printfn("conv_kn\t\t\t=%d\n", *(u16 *)(opb + 44));
		printfn("conv_bias_size\t=%d\n", *(u16 *)(opb + 46));
		printfn("conv_kernel_size\t=%d\n", *(u32 *)(opb + 48));
		printfn("conv_stride\t\t=%d\n", opb[52]);
		printfn("conv_pad_left\t=%d\n", opb[53]);
		printfn("conv_pad_right\t=%d\n", opb[54]);
		printfn("conv_pad_top\t\t=%d\n", opb[55]);
		printfn("conv_pad_bottom\t=%d\n", opb[56]);
		printfn("xrelu_type\t\t=%d\n", opb[57]);
		printfn("has_pool\t\t\t=%d\n", opb[58]);
		printfn("pool_type\t\t=%d\n", opb[59]);
		printfn("pool_kw\t\t\t=%d\n", opb[60]);
		printfn("pool_stride\t\t=%d\n", opb[61]);
		printfn("pool_pad_right\t=%d\n", opb[62]);
		printfn("pool_pad_bottom\t=%d\n", opb[63]);
	} else if ((u16)(op_type - 2) < 2) {
		printfn("pool_kw\t\t\t=%d\n", *(u16 *)(opb + 40));
		printfn("pool_kh\t\t\t=%d\n", *(u16 *)(opb + 42));
		printfn("pool_stride_w\t=%d\n", *(u16 *)(opb + 44));
		printfn("pool_stride_h\t=%d\n", *(u16 *)(opb + 46));
		printfn("pool_type\t\t=%d\n", opb[48]);
		printfn("pool_pad_left\t=%d\n", opb[49]);
		printfn("pool_pad_right\t=%d\n", opb[50]);
		printfn("pool_pad_top\t\t=%d\n", opb[51]);
		printfn("pool_pad_bottom\t=%d\n", opb[52]);
		printfn("pool_ceil_mode\t=%d\n", opb[53]);
		printfn("pool_count_include_pad=%d\n", opb[54]);
		printfn("non_negative\t\t=%d\n", opb[55]);
	} else if (op_type == 12) {
		printfn("pad_left\t\t=%d\n", *(u16 *)(opb + 40));
		printfn("pad_right\t=%d\n", *(u16 *)(opb + 42));
		printfn("pad_top\t\t=%d\n", *(u16 *)(opb + 44));
		printfn("pad_bottom\t=%d\n", *(u16 *)(opb + 46));
		printfn("c_begin\t\t=%d\n", *(u16 *)(opb + 48));
		printfn("c_end\t\t=%d\n", *(u16 *)(opb + 50));
	} else if (op_type == 15) {
		printfn("start_c\t=%d\n", *(u16 *)(opb + 40));
		printfn("start_h\t=%d\n", *(u16 *)(opb + 42));
		printfn("start_w\t=%d\n", *(u16 *)(opb + 44));
		printfn("step_c\t=%d\n", *(u16 *)(opb + 46));
		printfn("step_h\t=%d\n", *(u16 *)(opb + 48));
		printfn("step_w\t=%d\n", *(u16 *)(opb + 50));
		printfn("end_c\t=%d\n", *(u32 *)(opb + 52));
		printfn("end_h\t=%d\n", *(u32 *)(opb + 56));
		printfn("end_w\t=%d\n", *(u32 *)(opb + 60));
	}

	printfn("img_bias_en\t\t\t=%d\n", lb[1]);
	printfn("kernel_addr_vir\t\t=%x\n", *(u32 *)(lb + 4));
	printfn("kernel_addr_phy\t\t=%x\n", *(u32 *)(lb + 8));
	printfn("other_kernel_addr_vir=%x\n", *(u32 *)(lb + 12));
	printfn("other_kernel_addr_phy=%x\n", *(u32 *)(lb + 16));
	printfn("input_addr_vir[%d]={\n", 8);
	for (i = 0; i < 8; i++)
		printfn("%x,", *(u32 *)(lb + 0x14 + i * 4));
	printfn("}\n");
	printfn("output_addr_vir[%d]={\n", 8);
	for (i = 0; i < 8; i++)
		printfn("%x,", *(u32 *)(lb + 0x54 + i * 4));
	printfn("}\n");
	return 0;
}

int print_reg_input_info(void *ctx, u32 w0, u32 w1, u32 w2, u32 w3, u32 w4,
			 u32 w5, u32 w6, u32 w7, u32 w8, u32 w9, u32 w10,
			 u32 w11, u32 w12, u32 w13, u32 w14)
{
	u32 words[15];
	u8 *info;
	void (*printfn)(const char *, ...);

	words[0] = w0;
	words[1] = w1;
	words[2] = w2;
	words[3] = w3;
	words[4] = w4;
	words[5] = w5;
	words[6] = w6;
	words[7] = w7;
	words[8] = w8;
	words[9] = w9;
	words[10] = w10;
	words[11] = w11;
	words[12] = w12;
	words[13] = w13;
	words[14] = w14;
	info = (u8 *)words;

	printfn = *(void (**)(const char *, ...))((u8 *)ctx + 8);
	printfn("reg_input_info:\n");
	printfn("conv_mode=%d\n", info[0]);
	printfn("kernel_mode=%d\n", info[1]);
	printfn("input_image_address=%x\n", *(u32 *)(info + 4));
	printfn("input_image_bias_en=%d\n", info[8]);
	printfn("img_w_minus1=%d\n", *(u16 *)(info + 10));
	printfn("img_h_minus1=%d\n", *(u16 *)(info + 12));
	printfn("img_ch_minus1=%d\n", *(u16 *)(info + 14));
	printfn("input_image_line_address_stride=%x\n", *(u32 *)(info + 16));
	printfn("kernel_address=%x\n", *(u32 *)(info + 20));
	printfn("kernel_m_minus1=%d\n", *(u16 *)(info + 24));
	printfn("kernel_w=%d\n", info[26]);
	printfn("conv_stride=%d\n", info[27]);
	printfn("conv_left_padding=%d\n", info[28]);
	printfn("conv_right_padding=%d\n", info[29]);
	printfn("conv_top_padding=%d\n", info[30]);
	printfn("conv_bottom_padding=%d\n", info[31]);
	printfn("other_kernel_param_address=%x\n", *(u32 *)(info + 32));
	printfn("pooling_en=%d\n", info[36]);
	printfn("pooling_mode=%d\n", info[37]);
	printfn("pooling_w=%d\n", info[38]);
	printfn("pooling_stride=%d\n", info[39]);
	printfn("pooling_right_padding=%d\n", info[40]);
	printfn("pooling_bottom_padding=%d\n", info[41]);
	printfn("output_image_address=%x\n", *(u32 *)(info + 44));
	printfn("output_image_line_address_stride=%d\n", *(u32 *)(info + 48));
	printfn("awchn_outstanding_max=%d\n", info[52]);
	printfn("archn_outstanding_max=%d\n", info[53]);
	printfn("awid=%d\n", info[54]);
	printfn("arid=%d\n", info[55]);
	printfn("int_status=%d\n", info[56]);
	printfn("int_mask=%d\n", info[57]);
	printfn("start=%d\n", info[59]);
	printfn("mem_icg_bypass=%d\n\n", info[58]);
	return 0;
}

int print_reg_value_array(void *ctx, u32 *vals)
{
	void (*printfn)(const char *, ...);

	printfn = *(void (**)(const char *, ...))((u8 *)ctx + 8);
	printfn("reg_output_info:\n");
	printfn("reg_addr[0]=[%x]\treg_value[0]=[%x]\n",
		*(u32 *)((u8 *)ctx + 0x5c), vals[0]);
	printfn("reg_addr[1]=[%x]\treg_value[1]=[%x]\n",
		*(u32 *)((u8 *)ctx + 0x60), vals[1]);
	printfn("reg_addr[2]=[%x]\treg_value[2]=[%x]\n",
		*(u32 *)((u8 *)ctx + 0x64), vals[2]);
	printfn("reg_addr[3]=[%x]\treg_value[3]=[%x]\n",
		*(u32 *)((u8 *)ctx + 0x68), vals[3]);
	printfn("reg_addr[4]=[%x]\treg_value[4]=[%x]\n",
		*(u32 *)((u8 *)ctx + 0x6c), vals[4]);
	printfn("reg_addr[5]=[%x]\treg_value[5]=[%x]\n",
		*(u32 *)((u8 *)ctx + 0x70), vals[5]);
	printfn("reg_addr[6]=[%x]\treg_value[6]=[%x]\n",
		*(u32 *)((u8 *)ctx + 0x74), vals[6]);
	printfn("reg_addr[7]=[%x]\treg_value[7]=[%x]\n",
		*(u32 *)((u8 *)ctx + 0x78), vals[7]);
	printfn("reg_addr[8]=[%x]\treg_value[8]=[%x]\n",
		*(u32 *)((u8 *)ctx + 0x7c), vals[8]);
	printfn("reg_addr[9]=[%x]\treg_value[9]=[%x]\n",
		*(u32 *)((u8 *)ctx + 0x80), vals[9]);
	printfn("reg_addr[10]=[%x]\treg_value[10]=[%x]\n\n",
		*(u32 *)((u8 *)ctx + 0x84), vals[10]);
	return 0;
}

int set_and_get_reg_print(void *ctx,
			  u32 conv_kernel_mode, u32 input_image_address,
			  u32 bias_img_w, u32 img_h_ch,
			  u32 input_image_line_address_stride, u32 kernel_address,
			  u32 kernel_m_w_stride, u32 conv_padding,
			  u32 other_kernel_param_address, u32 pooling,
			  u32 pooling_padding, u32 output_image_address,
			  u32 output_image_line_address_stride, u32 axi_ids,
			  u32 irq_start,
			  u32 op0, u32 op1, u32 op2, u32 op3,
			  u32 op4, u32 op5, u32 op6, u32 op7,
			  u32 op8, u32 op9, u32 op10, u32 op11,
			  u32 op12, u32 op13, u32 op14, u32 op15,
			  u32 layer0, u32 layer1, u32 layer2, u32 layer3,
			  u32 layer4, u32 layer5, u32 layer6, u32 layer7,
			  u32 layer8, u32 layer9, u32 layer10, u32 layer11,
			  u32 layer12, u32 layer13, u32 layer14, u32 layer15,
			  u32 layer16, u32 layer17, u32 layer18, u32 layer19,
			  u32 layer20, u32 layer21, u32 layer22, u32 layer23,
			  u32 layer24, u32 layer25, u32 layer26, u32 layer27,
			  u32 layer28, u32 layer29, u32 layer30, u32 layer31,
			  u32 layer32, u32 layer33, u32 layer34, u32 layer35,
			  u32 layer36, u8 *blob_table)
{
	u32 regs[12];
	u32 layer_copy[37];
	const void *volatile layer_src;
	void (*printfn)(const char *, ...);
	void (*write_fn)(void *dst, void *src, int n);
	void (*lock_fn)(void *arg);
	void (*unlock_fn)(void *arg);
	int ret;

	if (!ctx)
		return -1;

	lock_fn = *(void (**)(void *))((u8 *)ctx + 0x40);
	lock_fn(*(void **)((u8 *)ctx + 0x58));
	if (ctx != *(void **)ctx)
		return -1;

	get_reg_value(conv_kernel_mode, input_image_address, bias_img_w, img_h_ch,
		      input_image_line_address_stride, kernel_address,
		      kernel_m_w_stride, conv_padding, other_kernel_param_address,
		      pooling, pooling_padding, output_image_address,
		      output_image_line_address_stride, axi_ids, irq_start, regs);
	write_fn = *(void (**)(void *, void *, int))((u8 *)ctx + 0x18);
	write_fn((u8 *)ctx + 0x5c, regs, 12);

	ret = wait_for_conv_finish_counter(ctx);
	printfn = *(void (**)(const char *, ...))((u8 *)ctx + 8);
	unlock_fn = *(void (**)(void *))((u8 *)ctx + 0x44);
	if (ret < 0) {
		printfn("Error: wait_for_conv_finish()\n");
		unlock_fn(*(void **)((u8 *)ctx + 0x58));
		return -1;
	}
	if (ret != 0) {
		unlock_fn(*(void **)((u8 *)ctx + 0x58));
		return 0;
	}

	printfn("\n--------------- conv overtime! (Counter)---------------\n");
	layer_src = &layer0;
	memcpy(layer_copy, (const void *)layer_src, 0x94);

	ret = print_layer_info(ctx, op0, op1, op2, op3, op4, op5, op6, op7,
			       op8, op9, op10, op11, op12, op13, op14, op15,
			       layer_copy[0], layer_copy[1], layer_copy[2],
			       layer_copy[3], layer_copy[4], layer_copy[5],
			       layer_copy[6], layer_copy[7], layer_copy[8],
			       layer_copy[9], layer_copy[10], layer_copy[11],
			       layer_copy[12], layer_copy[13], layer_copy[14],
			       layer_copy[15], layer_copy[16], layer_copy[17],
			       layer_copy[18], layer_copy[19], layer_copy[20],
			       layer_copy[21], layer_copy[22], layer_copy[23],
			       layer_copy[24], layer_copy[25], layer_copy[26],
			       layer_copy[27], layer_copy[28], layer_copy[29],
			       layer_copy[30], layer_copy[31], layer_copy[32],
			       layer_copy[33], layer_copy[34], layer_copy[35],
			       layer_copy[36], blob_table);
	if (ret != 0)
		printfn("Error: print_layer_info()\n");

	ret = print_reg_input_info(ctx, conv_kernel_mode, input_image_address,
				   bias_img_w, img_h_ch,
				   input_image_line_address_stride, kernel_address,
				   kernel_m_w_stride, conv_padding,
				   other_kernel_param_address, pooling,
				   pooling_padding, output_image_address,
				   output_image_line_address_stride, axi_ids,
				   irq_start);
	if (ret != 0)
		printfn("Error: print_reg_input_info()\n");

	ret = print_reg_value_array(ctx, regs);
	if (ret != 0)
		printfn("Error: print_reg_value_array()\n");

	unlock_fn(*(void **)((u8 *)ctx + 0x58));
	return -1;
}

/*
 * Runs a conv_mode 0 layer on the hardware, one register block per 512
 * kernels. Hardware counterpart of get_reg_info_mode_0().
 *
 * op is 16 words and layer 0x94 bytes, both passed by value; field names come
 * from print_layer_info() and print_reg_input_info(). Blob: +2 w, +4 h, +6 ch.
 *
 * The stock code leaves the padding bytes of the register input block
 * uninitialised (upper half of conv_kernel_mode, second byte of bias_img_w,
 * upper half of pooling_padding). They are 0 here; get_reg_value() and
 * print_reg_input_info() ignore them.
 *
 * Uncertain: layer13 and layer29 have no name in the binary's strings. They are
 * read as input_addr_phy[0] and output_addr_phy[0] from their use as the image
 * addresses and their position after the *_vir arrays.
 */
int cnn_driver_mode_0(void *ctx,
		      u32 op0, u32 op1, u32 op2, u32 op3,
		      u32 op4, u32 op5, u32 op6, u32 op7,
		      u32 op8, u32 op9, u32 op10, u32 op11,
		      u32 op12, u32 op13, u32 op14, u32 op15,
		      u32 layer0, u32 layer1, u32 layer2, u32 layer3,
		      u32 layer4, u32 layer5, u32 layer6, u32 layer7,
		      u32 layer8, u32 layer9, u32 layer10, u32 layer11,
		      u32 layer12, u32 layer13, u32 layer14, u32 layer15,
		      u32 layer16, u32 layer17, u32 layer18, u32 layer19,
		      u32 layer20, u32 layer21, u32 layer22, u32 layer23,
		      u32 layer24, u32 layer25, u32 layer26, u32 layer27,
		      u32 layer28, u32 layer29, u32 layer30, u32 layer31,
		      u32 layer32, u32 layer33, u32 layer34, u32 layer35,
		      u32 layer36, u8 *blob_table)
{
	u32 layer[37] = {
		layer0, layer1, layer2, layer3, layer4, layer5,
		layer6, layer7, layer8, layer9, layer10, layer11,
		layer12, layer13, layer14, layer15, layer16, layer17,
		layer18, layer19, layer20, layer21, layer22, layer23,
		layer24, layer25, layer26, layer27, layer28, layer29,
		layer30, layer31, layer32, layer33, layer34, layer35,
		layer36,
	};
	u32 layer_copy[37];
	void (*printfn)(const char *, ...);
	u8 *in_blob = blob_table + (s16)op2 * 16;
	u8 *out_blob = blob_table + (s16)op6 * 16;
	u8 conv_mode = (u8)op10;
	u8 conv_kw = (u8)(op10 >> 8);
	u16 conv_kch = (u16)(op10 >> 16);
	u16 conv_kn = (u16)op11;
	u8 conv_stride = (u8)op13;
	u32 input_addr = layer13;
	u32 output_addr = layer29;
	u32 kernel_addr = layer2;
	u32 other_kernel_addr = layer4;
	u32 kernel_m_minus1;
	u32 bias_img_w;
	u32 img_h_ch;
	u32 kernel_w_stride;
	u32 conv_padding;
	u32 pooling;
	u32 pooling_padding;
	u32 out_w;
	u32 kernel_step;
	u32 output_step;
	u32 line_stride;
	int full;
	int rest;
	int ret;
	int i;

	if (conv_mode != 0) {
		printfn = *(void (**)(const char *, ...))((u8 *)ctx + 8);
		printfn("Error: cnn_driver_mode_0(): input conv mode\n");
		return -1;
	}

	/* img_bias_en, img_w_minus1 */
	bias_img_w = ((layer0 >> 8) & 0xff) |
		     ((u32)(u16)(*(u16 *)(in_blob + 2) - 1) << 16);
	/* img_h_minus1, img_ch_minus1 */
	img_h_ch = (u16)(*(u16 *)(in_blob + 4) - 1) |
		   ((u32)(u16)(*(u16 *)(in_blob + 6) - 1) << 16);
	/* kernel_w, conv_stride; kernel_m_minus1 is or-ed in per block */
	kernel_w_stride = ((u32)conv_kw << 16) | ((u32)conv_stride << 24);
	/* left, right, top (op bytes 53..55), bottom (op byte 56) */
	conv_padding = (op13 >> 8) | (op14 << 24);
	/* has_pool, pool_type (op bytes 58, 59), pool_kw, pool_stride (60, 61) */
	pooling = (op14 >> 16) | (op15 << 16);
	/* pool_pad_right, pool_pad_bottom (op bytes 62, 63) */
	pooling_padding = op15 >> 16;

	out_w = *(u16 *)(out_blob + 2);
	full = conv_kn >> 9;
	rest = conv_kn & 0x1ff;

	if (full == 0 || (full == 1 && rest == 0)) {
		kernel_m_minus1 = (u16)(conv_kn - 1);
		line_stride = 0;
	} else {
		kernel_step = (u32)conv_kw * conv_kw * conv_kch * 512;
		output_step = out_w * 512;
		line_stride = (conv_kn - 512) * out_w;

		for (i = 0; i < full; i++) {
			memcpy(layer_copy, layer, 0x94);
			ret = set_and_get_reg_print(ctx,
						    0, input_addr, bias_img_w, img_h_ch, 0,
						    kernel_addr + i * kernel_step,
						    0x1ff | kernel_w_stride, conv_padding,
						    other_kernel_addr + i * 0x1200,
						    pooling, pooling_padding,
						    output_addr + i * output_step,
						    line_stride, 0x1f1f, 0,
						    op0, op1, op2, op3, op4, op5, op6, op7,
						    op8, op9, op10, op11, op12, op13, op14, op15,
						    layer_copy[0], layer_copy[1], layer_copy[2],
						    layer_copy[3], layer_copy[4], layer_copy[5],
						    layer_copy[6], layer_copy[7], layer_copy[8],
						    layer_copy[9], layer_copy[10], layer_copy[11],
						    layer_copy[12], layer_copy[13], layer_copy[14],
						    layer_copy[15], layer_copy[16], layer_copy[17],
						    layer_copy[18], layer_copy[19], layer_copy[20],
						    layer_copy[21], layer_copy[22], layer_copy[23],
						    layer_copy[24], layer_copy[25], layer_copy[26],
						    layer_copy[27], layer_copy[28], layer_copy[29],
						    layer_copy[30], layer_copy[31], layer_copy[32],
						    layer_copy[33], layer_copy[34], layer_copy[35],
						    layer_copy[36],
						    blob_table);
			if (ret != 0)
				goto err;
		}
		if (rest == 0)
			return 0;

		kernel_m_minus1 = rest - 1;
		line_stride = full * output_step;
		kernel_addr += full * kernel_step;
		other_kernel_addr += full * 0x1200;
		output_addr += line_stride;
	}

	memcpy(layer_copy, layer, 0x94);
	ret = set_and_get_reg_print(ctx,
				    0, input_addr, bias_img_w, img_h_ch, 0,
				    kernel_addr, kernel_m_minus1 | kernel_w_stride,
				    conv_padding, other_kernel_addr,
				    pooling, pooling_padding, output_addr,
				    line_stride, 0x1f1f, 0,
				    op0, op1, op2, op3, op4, op5, op6, op7,
				    op8, op9, op10, op11, op12, op13, op14, op15,
				    layer_copy[0], layer_copy[1], layer_copy[2],
				    layer_copy[3], layer_copy[4], layer_copy[5],
				    layer_copy[6], layer_copy[7], layer_copy[8],
				    layer_copy[9], layer_copy[10], layer_copy[11],
				    layer_copy[12], layer_copy[13], layer_copy[14],
				    layer_copy[15], layer_copy[16], layer_copy[17],
				    layer_copy[18], layer_copy[19], layer_copy[20],
				    layer_copy[21], layer_copy[22], layer_copy[23],
				    layer_copy[24], layer_copy[25], layer_copy[26],
				    layer_copy[27], layer_copy[28], layer_copy[29],
				    layer_copy[30], layer_copy[31], layer_copy[32],
				    layer_copy[33], layer_copy[34], layer_copy[35],
				    layer_copy[36],
				    blob_table);
	if (ret != 0)
		goto err;
	return 0;

err:
	printfn = *(void (**)(const char *, ...))((u8 *)ctx + 8);
	printfn("Error: cnn_driver_mode_0: set_and_get_reg_print\n");
	return -1;
}

/*
 * Runs a conv_mode 1 layer on the hardware, one register block per kernel_m
 * kernels. kernel_m is the smaller of the limits for the kernel channels and the
 * padded width. Hardware counterpart of get_reg_info_mode_1().
 *
 * op is 16 words and layer 0x94 bytes, both passed by value; field names come
 * from print_layer_info() and print_reg_input_info(). Blob: +2 w, +4 h, +6 ch.
 *
 * The stock code leaves the padding bytes of the register input block
 * uninitialised (upper half of conv_kernel_mode, second byte of bias_img_w,
 * upper half of pooling_padding). They are 0 here; get_reg_value() and
 * print_reg_input_info() ignore them.
 *
 * Suspected vendor bug, kept: both table functions return 0 above their range
 * (more than 512 kernel channels, or a padded width over 1024), and the division
 * by kernel_m is not guarded.
 *
 * Uncertain: layer13 and layer29 have no name in the binary's strings. They are
 * read as input_addr_phy[0] and output_addr_phy[0] from their use as the image
 * addresses and their position after the *_vir arrays.
 */
int cnn_driver_mode_1(void *ctx,
		      u32 op0, u32 op1, u32 op2, u32 op3,
		      u32 op4, u32 op5, u32 op6, u32 op7,
		      u32 op8, u32 op9, u32 op10, u32 op11,
		      u32 op12, u32 op13, u32 op14, u32 op15,
		      u32 layer0, u32 layer1, u32 layer2, u32 layer3,
		      u32 layer4, u32 layer5, u32 layer6, u32 layer7,
		      u32 layer8, u32 layer9, u32 layer10, u32 layer11,
		      u32 layer12, u32 layer13, u32 layer14, u32 layer15,
		      u32 layer16, u32 layer17, u32 layer18, u32 layer19,
		      u32 layer20, u32 layer21, u32 layer22, u32 layer23,
		      u32 layer24, u32 layer25, u32 layer26, u32 layer27,
		      u32 layer28, u32 layer29, u32 layer30, u32 layer31,
		      u32 layer32, u32 layer33, u32 layer34, u32 layer35,
		      u32 layer36, u8 *blob_table)
{
	u32 layer[37] = {
		layer0, layer1, layer2, layer3, layer4, layer5,
		layer6, layer7, layer8, layer9, layer10, layer11,
		layer12, layer13, layer14, layer15, layer16, layer17,
		layer18, layer19, layer20, layer21, layer22, layer23,
		layer24, layer25, layer26, layer27, layer28, layer29,
		layer30, layer31, layer32, layer33, layer34, layer35,
		layer36,
	};
	u32 layer_copy[37];
	void (*printfn)(const char *, ...);
	u8 *in_blob = blob_table + (s16)op2 * 16;
	u8 *out_blob = blob_table + (s16)op6 * 16;
	u8 conv_mode = (u8)op10;
	u8 conv_kw = (u8)(op10 >> 8);
	u16 conv_kch = (u16)(op10 >> 16);
	u16 conv_kn = (u16)op11;
	u8 conv_stride = (u8)op13;
	u8 conv_pad_left = (u8)(op13 >> 8);
	u16 img_w = *(u16 *)(in_blob + 2);
	u32 out_w = *(u16 *)(out_blob + 2);
	u32 input_addr = layer13;
	u32 output_addr = layer29;
	u32 kernel_addr = layer2;
	u32 other_kernel_addr = layer4;
	u32 kernel_m_minus1;
	u32 bias_img_w;
	u32 img_h_ch;
	u32 kernel_w_stride;
	u32 conv_padding;
	u32 pooling;
	u32 pooling_padding;
	u32 max_m2;
	u32 max_m3;
	u32 kernel_step;
	u32 output_step;
	u32 line_stride;
	u16 kernel_m;
	u16 full;
	u16 rest;
	int ret;
	int i;

	if (conv_mode != 1) {
		printfn = *(void (**)(const char *, ...))((u8 *)ctx + 8);
		printfn("Error: cnn_driver_mode_1(): input conv mode\n");
		return -1;
	}

	/* img_bias_en, img_w_minus1 */
	bias_img_w = ((layer0 >> 8) & 0xff) |
		     ((u32)(u16)(img_w - 1) << 16);
	/* img_h_minus1, img_ch_minus1 */
	img_h_ch = (u16)(*(u16 *)(in_blob + 4) - 1) |
		   ((u32)(u16)(*(u16 *)(in_blob + 6) - 1) << 16);
	/* kernel_w, conv_stride; kernel_m_minus1 is or-ed in per block */
	kernel_w_stride = ((u32)conv_kw << 16) | ((u32)conv_stride << 24);
	/* left, right, top (op bytes 53..55), bottom (op byte 56) */
	conv_padding = (op13 >> 8) | (op14 << 24);
	/* has_pool, pool_type (op bytes 58, 59), pool_kw, pool_stride (60, 61) */
	pooling = (op14 >> 16) | (op15 << 16);
	/* pool_pad_right, pool_pad_bottom (op bytes 62, 63) */
	pooling_padding = op15 >> 16;

	max_m2 = get_max_kernel_m_table2(conv_kch);
	max_m3 = get_max_kernel_m_table3((u16)(img_w + conv_pad_left));
	kernel_m = max_m2 < max_m3 ? max_m2 : max_m3;
	full = __aeabi_uidiv(conv_kn, kernel_m);
	rest = full ? NNE_UREM(conv_kn, kernel_m) : 0;

	if (full == 0 || (full == 1 && rest == 0)) {
		kernel_m_minus1 = (u16)(conv_kn - 1);
		line_stride = 0;
	} else {
		kernel_step = (u32)conv_kw * conv_kw * conv_kch * kernel_m;
		output_step = kernel_m * out_w;
		line_stride = (conv_kn - kernel_m) * out_w;

		for (i = 0; i < full; i++) {
			memcpy(layer_copy, layer, 0x94);
			ret = set_and_get_reg_print(ctx,
						    1, input_addr, bias_img_w, img_h_ch, 0,
						    kernel_addr + i * kernel_step,
						    (u16)(kernel_m - 1) | kernel_w_stride, conv_padding,
						    other_kernel_addr + i * kernel_m * 9,
						    pooling, pooling_padding,
						    output_addr + i * output_step,
						    line_stride, 0x1f1f, 0,
						    op0, op1, op2, op3, op4, op5, op6, op7,
						    op8, op9, op10, op11, op12, op13, op14, op15,
						    layer_copy[0], layer_copy[1], layer_copy[2],
						    layer_copy[3], layer_copy[4], layer_copy[5],
						    layer_copy[6], layer_copy[7], layer_copy[8],
						    layer_copy[9], layer_copy[10], layer_copy[11],
						    layer_copy[12], layer_copy[13], layer_copy[14],
						    layer_copy[15], layer_copy[16], layer_copy[17],
						    layer_copy[18], layer_copy[19], layer_copy[20],
						    layer_copy[21], layer_copy[22], layer_copy[23],
						    layer_copy[24], layer_copy[25], layer_copy[26],
						    layer_copy[27], layer_copy[28], layer_copy[29],
						    layer_copy[30], layer_copy[31], layer_copy[32],
						    layer_copy[33], layer_copy[34], layer_copy[35],
						    layer_copy[36],
						    blob_table);
			if (ret != 0)
				goto err;
		}
		if (rest == 0)
			return 0;

		kernel_m_minus1 = rest - 1;
		line_stride = full * output_step;
		kernel_addr += full * kernel_step;
		other_kernel_addr += full * kernel_m * 9;
		output_addr += line_stride;
	}

	memcpy(layer_copy, layer, 0x94);
	ret = set_and_get_reg_print(ctx,
				    1, input_addr, bias_img_w, img_h_ch, 0,
				    kernel_addr, kernel_m_minus1 | kernel_w_stride,
				    conv_padding, other_kernel_addr,
				    pooling, pooling_padding, output_addr,
				    line_stride, 0x1f1f, 0,
				    op0, op1, op2, op3, op4, op5, op6, op7,
				    op8, op9, op10, op11, op12, op13, op14, op15,
				    layer_copy[0], layer_copy[1], layer_copy[2],
				    layer_copy[3], layer_copy[4], layer_copy[5],
				    layer_copy[6], layer_copy[7], layer_copy[8],
				    layer_copy[9], layer_copy[10], layer_copy[11],
				    layer_copy[12], layer_copy[13], layer_copy[14],
				    layer_copy[15], layer_copy[16], layer_copy[17],
				    layer_copy[18], layer_copy[19], layer_copy[20],
				    layer_copy[21], layer_copy[22], layer_copy[23],
				    layer_copy[24], layer_copy[25], layer_copy[26],
				    layer_copy[27], layer_copy[28], layer_copy[29],
				    layer_copy[30], layer_copy[31], layer_copy[32],
				    layer_copy[33], layer_copy[34], layer_copy[35],
				    layer_copy[36],
				    blob_table);
	if (ret != 0)
		goto err;
	return 0;

err:
	printfn = *(void (**)(const char *, ...))((u8 *)ctx + 8);
	printfn("Error: cnn_driver_mode_1: set_and_get_reg_print\n");
	return -1;
}

/*
 * Runs a conv_mode 1 layer with a 1x1 kernel, no padding and no pooling as
 * conv_mode 0 register blocks: all kernels (at most 512) at once, 5 image lines
 * per block. cnn_driver() picks it when cnn_driver_mode_1() would have to split
 * the kernels into several blocks.
 *
 * op is 16 words and layer 0x94 bytes, both passed by value; field names come
 * from print_layer_info() and print_reg_input_info(). Blob: +2 w, +4 h, +6 ch.
 *
 * The stock code leaves the padding bytes of the register input block
 * uninitialised (upper half of conv_kernel_mode, second byte of bias_img_w,
 * upper half of pooling_padding). They are 0 here; get_reg_value() and
 * print_reg_input_info() ignore them.
 *
 * Suspected vendor bug, kept: cnn_driver() does not check img_h before it calls
 * this function, so such a layer with 5 lines or fewer fails here instead of
 * going to cnn_driver_mode_1().
 *
 * Uncertain: layer13 and layer29 have no name in the binary's strings. They are
 * read as input_addr_phy[0] and output_addr_phy[0] from their use as the image
 * addresses and their position after the *_vir arrays.
 */
int cnn_driver_mode_1_opt_case1(void *ctx,
				u32 op0, u32 op1, u32 op2, u32 op3,
				u32 op4, u32 op5, u32 op6, u32 op7,
				u32 op8, u32 op9, u32 op10, u32 op11,
				u32 op12, u32 op13, u32 op14, u32 op15,
				u32 layer0, u32 layer1, u32 layer2, u32 layer3,
				u32 layer4, u32 layer5, u32 layer6, u32 layer7,
				u32 layer8, u32 layer9, u32 layer10, u32 layer11,
				u32 layer12, u32 layer13, u32 layer14, u32 layer15,
				u32 layer16, u32 layer17, u32 layer18, u32 layer19,
				u32 layer20, u32 layer21, u32 layer22, u32 layer23,
				u32 layer24, u32 layer25, u32 layer26, u32 layer27,
				u32 layer28, u32 layer29, u32 layer30, u32 layer31,
				u32 layer32, u32 layer33, u32 layer34, u32 layer35,
				u32 layer36, u8 *blob_table)
{
	u32 layer[37] = {
		layer0, layer1, layer2, layer3, layer4, layer5,
		layer6, layer7, layer8, layer9, layer10, layer11,
		layer12, layer13, layer14, layer15, layer16, layer17,
		layer18, layer19, layer20, layer21, layer22, layer23,
		layer24, layer25, layer26, layer27, layer28, layer29,
		layer30, layer31, layer32, layer33, layer34, layer35,
		layer36,
	};
	u32 layer_copy[37];
	void (*printfn)(const char *, ...);
	u8 *in_blob = blob_table + (s16)op2 * 16;
	u8 *out_blob = blob_table + (s16)op6 * 16;
	u8 conv_mode = (u8)op10;
	u8 conv_kw = (u8)(op10 >> 8);
	u16 conv_kch = (u16)(op10 >> 16);
	u16 conv_kn = (u16)op11;
	u8 conv_stride = (u8)op13;
	u8 conv_pad_left = (u8)(op13 >> 8);
	u8 conv_pad_right = (u8)(op13 >> 16);
	u8 conv_pad_top = (u8)(op13 >> 24);
	u8 conv_pad_bottom = (u8)op14;
	u8 has_pool = (u8)(op14 >> 16);
	u32 img_w = *(u16 *)(in_blob + 2);
	u32 img_h = *(u16 *)(in_blob + 4);
	u32 img_ch = *(u16 *)(in_blob + 6);
	u32 out_w = *(u16 *)(out_blob + 2);
	u32 out_ch = *(u16 *)(out_blob + 6);
	u32 input_addr = layer13;
	u32 output_addr = layer29;
	u32 bias_img_w;
	u32 img_ch_minus1;
	u32 kernel_m_w_stride;
	u32 pooling;
	u32 pooling_padding;
	u32 max_m2;
	u32 max_m3;
	u32 input_step;
	u32 output_step;
	u16 kernel_m;
	u16 full;
	u16 rest;
	u32 i;
	int ret;

	if (conv_mode != 1) {
		printfn = *(void (**)(const char *, ...))((u8 *)ctx + 8);
		printfn("Error: cnn_driver_mode_1_opt_case1(): input conv mode\n");
		return -1;
	}

	max_m2 = get_max_kernel_m_table2(conv_kch);
	max_m3 = get_max_kernel_m_table3((u16)(img_w + conv_pad_left));
	kernel_m = max_m2 < max_m3 ? max_m2 : max_m3;

	if (conv_kw != 1 || conv_pad_left != 0 || conv_pad_right != 0 ||
	    conv_pad_top != 0 || conv_pad_bottom != 0 || has_pool != 0 ||
	    img_h <= 5 || conv_kn <= kernel_m || conv_kn > 512) {
		printfn = *(void (**)(const char *, ...))((u8 *)ctx + 8);
		printfn("Error: cnn_driver_mode_1_opt_case1(): kw!=1 or padding!=0 or pool_en!=0 or img_h<=5 or km<=MAX\n");
		return -1;
	}

	/* img_bias_en, img_w_minus1 */
	bias_img_w = ((layer0 >> 8) & 0xff) | ((u32)(u16)(img_w - 1) << 16);
	/* upper half of img_h_ch; img_h_minus1 is or-ed in per block */
	img_ch_minus1 = (u32)(u16)(img_ch - 1) << 16;
	/* kernel_m_minus1, kernel_w = 1, conv_stride */
	kernel_m_w_stride = (u16)(conv_kn - 1) | 0x10000 |
			    ((u32)conv_stride << 24);
	/* has_pool = 0, pool_type (op byte 59), pool_kw, pool_stride (60, 61) */
	pooling = (op14 >> 16) | (op15 << 16);
	/* pool_pad_right, pool_pad_bottom (op bytes 62, 63) */
	pooling_padding = op15 >> 16;

	full = img_h / 5;
	input_step = img_w * img_ch * 5;
	output_step = out_w * out_ch * 5;

	for (i = 0; i < full; i++) {
		memcpy(layer_copy, layer, 0x94);
		ret = set_and_get_reg_print(ctx,
					    0, input_addr + i * input_step, bias_img_w,
					    img_ch_minus1 | 4, 0, layer2,
					    kernel_m_w_stride, 0, layer4,
					    pooling, pooling_padding,
					    output_addr + i * output_step, 0, 0x1f1f, 0,
					    op0, op1, op2, op3, op4, op5, op6, op7,
					    op8, op9, op10, op11, op12, op13, op14, op15,
					    layer_copy[0], layer_copy[1], layer_copy[2],
					    layer_copy[3], layer_copy[4], layer_copy[5],
					    layer_copy[6], layer_copy[7], layer_copy[8],
					    layer_copy[9], layer_copy[10], layer_copy[11],
					    layer_copy[12], layer_copy[13], layer_copy[14],
					    layer_copy[15], layer_copy[16], layer_copy[17],
					    layer_copy[18], layer_copy[19], layer_copy[20],
					    layer_copy[21], layer_copy[22], layer_copy[23],
					    layer_copy[24], layer_copy[25], layer_copy[26],
					    layer_copy[27], layer_copy[28], layer_copy[29],
					    layer_copy[30], layer_copy[31], layer_copy[32],
					    layer_copy[33], layer_copy[34], layer_copy[35],
					    layer_copy[36], blob_table);
		if (ret != 0)
			goto err;
	}

	rest = img_h % 5;
	if (rest == 0)
		return 0;

	memcpy(layer_copy, layer, 0x94);
	ret = set_and_get_reg_print(ctx,
				    0, input_addr + full * input_step, bias_img_w,
				    img_ch_minus1 | (u16)(rest - 1), 0, layer2,
				    kernel_m_w_stride, 0, layer4,
				    pooling, pooling_padding,
				    output_addr + full * output_step, 0, 0x1f1f, 0,
				    op0, op1, op2, op3, op4, op5, op6, op7,
				    op8, op9, op10, op11, op12, op13, op14, op15,
				    layer_copy[0], layer_copy[1], layer_copy[2],
				    layer_copy[3], layer_copy[4], layer_copy[5],
				    layer_copy[6], layer_copy[7], layer_copy[8],
				    layer_copy[9], layer_copy[10], layer_copy[11],
				    layer_copy[12], layer_copy[13], layer_copy[14],
				    layer_copy[15], layer_copy[16], layer_copy[17],
				    layer_copy[18], layer_copy[19], layer_copy[20],
				    layer_copy[21], layer_copy[22], layer_copy[23],
				    layer_copy[24], layer_copy[25], layer_copy[26],
				    layer_copy[27], layer_copy[28], layer_copy[29],
				    layer_copy[30], layer_copy[31], layer_copy[32],
				    layer_copy[33], layer_copy[34], layer_copy[35],
				    layer_copy[36], blob_table);
	if (ret != 0)
		goto err;
	return 0;

err:
	printfn = *(void (**)(const char *, ...))((u8 *)ctx + 8);
	printfn("Error: cnn_driver_mode_1_opt_case1: set_and_get_reg_print\n");
	return -1;
}

/*
 * Runs a conv_mode 2 layer on the hardware. The layer is split by channel: each
 * register block takes kernel_m input channels and the same number of kernels,
 * kernel_m being the limit for the padded width. The kernel count must equal the
 * input channel count and conv_kch must be 1. Hardware counterpart of
 * get_reg_info_mode_2().
 *
 * op is 16 words and layer 0x94 bytes, both passed by value; field names come
 * from print_layer_info() and print_reg_input_info(). Blob: +2 w, +4 h, +6 ch.
 *
 * The stock code leaves the padding bytes of the register input block
 * uninitialised (upper half of conv_kernel_mode, second byte of bias_img_w,
 * upper half of pooling_padding). They are 0 here; get_reg_value() and
 * print_reg_input_info() ignore them.
 *
 * Suspected vendor bug, kept: get_max_kernel_m_table3() returns 0 for a padded
 * width over 1024 and the stock code still divides by it. The module's own
 * libgcc division returns 0 for a zero divisor (through raise(), which can log
 * "not supported"), so the stock code then sends the layer as one block. A
 * plain C division does not keep that result, hence the libgcc calls.
 *
 * Uncertain: layer13 and layer29 have no name in the binary's strings. They are
 * read as input_addr_phy[0] and output_addr_phy[0] from their use as the image
 * addresses and their position after the *_vir arrays.
 */
int cnn_driver_mode_2(void *ctx,
		      u32 op0, u32 op1, u32 op2, u32 op3,
		      u32 op4, u32 op5, u32 op6, u32 op7,
		      u32 op8, u32 op9, u32 op10, u32 op11,
		      u32 op12, u32 op13, u32 op14, u32 op15,
		      u32 layer0, u32 layer1, u32 layer2, u32 layer3,
		      u32 layer4, u32 layer5, u32 layer6, u32 layer7,
		      u32 layer8, u32 layer9, u32 layer10, u32 layer11,
		      u32 layer12, u32 layer13, u32 layer14, u32 layer15,
		      u32 layer16, u32 layer17, u32 layer18, u32 layer19,
		      u32 layer20, u32 layer21, u32 layer22, u32 layer23,
		      u32 layer24, u32 layer25, u32 layer26, u32 layer27,
		      u32 layer28, u32 layer29, u32 layer30, u32 layer31,
		      u32 layer32, u32 layer33, u32 layer34, u32 layer35,
		      u32 layer36, u8 *blob_table)
{
	u32 layer[37] = {
		layer0, layer1, layer2, layer3, layer4, layer5,
		layer6, layer7, layer8, layer9, layer10, layer11,
		layer12, layer13, layer14, layer15, layer16, layer17,
		layer18, layer19, layer20, layer21, layer22, layer23,
		layer24, layer25, layer26, layer27, layer28, layer29,
		layer30, layer31, layer32, layer33, layer34, layer35,
		layer36,
	};
	u32 layer_copy[37];
	void (*printfn)(const char *, ...);
	u8 *in_blob = blob_table + (s16)op2 * 16;
	u8 *out_blob = blob_table + (s16)op6 * 16;
	u8 conv_mode = (u8)op10;
	u8 conv_kw = (u8)(op10 >> 8);
	u16 conv_kch = (u16)(op10 >> 16);
	u16 conv_kn = (u16)op11;
	u8 conv_stride = (u8)op13;
	u8 conv_pad_left = (u8)(op13 >> 8);
	u32 img_w = *(u16 *)(in_blob + 2);
	u32 img_h = *(u16 *)(in_blob + 4);
	u32 img_ch = *(u16 *)(in_blob + 6);
	u32 out_w = *(u16 *)(out_blob + 2);
	u32 input_addr = layer13;
	u32 output_addr = layer29;
	u32 kernel_addr = layer2;
	u32 other_kernel_addr = layer4;
	u32 bias_img_w;
	u32 img_h_minus1;
	u32 kernel_w_stride;
	u32 conv_padding;
	u32 pooling;
	u32 pooling_padding;
	u32 kernel_m;
	u32 input_step;
	u32 kernel_step;
	u32 output_step;
	u32 input_stride;
	u32 output_stride;
	u16 ch_minus1;
	u16 m_minus1;
	u16 full;
	u16 rest;
	u32 i;
	int ret;

	if (conv_mode != 2) {
		printfn = *(void (**)(const char *, ...))((u8 *)ctx + 8);
		printfn("Error: cnn_driver_mode_2(): Please check input conv mode\n");
		return -1;
	}
	if (conv_kn != img_ch || conv_kch != 1) {
		printfn = *(void (**)(const char *, ...))((u8 *)ctx + 8);
		printfn("Error: cnn_driver_mode_2(): Please check kernel_ch/kernel_m/img_ch\n");
		return -1;
	}

	/* img_bias_en, img_w_minus1 */
	bias_img_w = ((layer0 >> 8) & 0xff) |
		     ((u32)(u16)(img_w - 1) << 16);
	img_h_minus1 = (u16)(img_h - 1);
	/* kernel_w, conv_stride; kernel_m_minus1 is or-ed in per block */
	kernel_w_stride = ((u32)conv_kw << 16) | ((u32)conv_stride << 24);
	/* left, right, top (op bytes 53..55), bottom (op byte 56) */
	conv_padding = (op13 >> 8) | (op14 << 24);
	/* has_pool, pool_type (op bytes 58, 59), pool_kw, pool_stride (60, 61) */
	pooling = (op14 >> 16) | (op15 << 16);
	/* pool_pad_right, pool_pad_bottom (op bytes 62, 63) */
	pooling_padding = op15 >> 16;

	kernel_m = get_max_kernel_m_table3((u16)(img_w + conv_pad_left));
	full = __aeabi_uidiv(img_ch, kernel_m);
	rest = full ? NNE_UREM(img_ch, kernel_m) : 0;

	if (full == 0 || (full == 1 && rest == 0)) {
		/* one block holds the whole layer */
		ch_minus1 = img_ch - 1;
		m_minus1 = conv_kn - 1;
		input_stride = 0;
		output_stride = 0;
	} else {
		ch_minus1 = kernel_m - 1;
		m_minus1 = kernel_m - 1;
		input_step = kernel_m * img_w;
		kernel_step = kernel_m * (conv_kw * conv_kw);
		output_step = kernel_m * out_w;
		input_stride = (img_ch - kernel_m) * img_w;
		output_stride = (conv_kn - kernel_m) * out_w;

		for (i = 0; i < full; i++) {
			memcpy(layer_copy, layer, 0x94);
			ret = set_and_get_reg_print(ctx,
						    conv_mode, input_addr + i * input_step,
						    bias_img_w,
						    img_h_minus1 | ((u32)ch_minus1 << 16),
						    input_stride,
						    kernel_addr + i * kernel_step,
						    m_minus1 | kernel_w_stride, conv_padding,
						    other_kernel_addr + i * kernel_m * 9,
						    pooling, pooling_padding,
						    output_addr + i * output_step,
						    output_stride, 0x1f1f, 0,
						    op0, op1, op2, op3, op4, op5, op6, op7,
						    op8, op9, op10, op11, op12, op13, op14, op15,
						    layer_copy[0], layer_copy[1], layer_copy[2],
						    layer_copy[3], layer_copy[4], layer_copy[5],
						    layer_copy[6], layer_copy[7], layer_copy[8],
						    layer_copy[9], layer_copy[10], layer_copy[11],
						    layer_copy[12], layer_copy[13], layer_copy[14],
						    layer_copy[15], layer_copy[16], layer_copy[17],
						    layer_copy[18], layer_copy[19], layer_copy[20],
						    layer_copy[21], layer_copy[22], layer_copy[23],
						    layer_copy[24], layer_copy[25], layer_copy[26],
						    layer_copy[27], layer_copy[28], layer_copy[29],
						    layer_copy[30], layer_copy[31], layer_copy[32],
						    layer_copy[33], layer_copy[34], layer_copy[35],
						    layer_copy[36],
						    blob_table);
			if (ret != 0)
				goto err;
		}
		if (rest == 0)
			return 0;

		ch_minus1 = rest - 1;
		m_minus1 = rest - 1;
		/* the channels already done, which equals (img_ch - rest) */
		input_stride = full * input_step;
		output_stride = full * output_step;
		input_addr += input_stride;
		kernel_addr += full * kernel_step;
		other_kernel_addr += full * kernel_m * 9;
		output_addr += output_stride;
	}

	memcpy(layer_copy, layer, 0x94);
	ret = set_and_get_reg_print(ctx,
				    conv_mode, input_addr, bias_img_w,
				    img_h_minus1 | ((u32)ch_minus1 << 16),
				    input_stride, kernel_addr,
				    m_minus1 | kernel_w_stride, conv_padding,
				    other_kernel_addr, pooling, pooling_padding,
				    output_addr, output_stride, 0x1f1f, 0,
				    op0, op1, op2, op3, op4, op5, op6, op7,
				    op8, op9, op10, op11, op12, op13, op14, op15,
				    layer_copy[0], layer_copy[1], layer_copy[2],
				    layer_copy[3], layer_copy[4], layer_copy[5],
				    layer_copy[6], layer_copy[7], layer_copy[8],
				    layer_copy[9], layer_copy[10], layer_copy[11],
				    layer_copy[12], layer_copy[13], layer_copy[14],
				    layer_copy[15], layer_copy[16], layer_copy[17],
				    layer_copy[18], layer_copy[19], layer_copy[20],
				    layer_copy[21], layer_copy[22], layer_copy[23],
				    layer_copy[24], layer_copy[25], layer_copy[26],
				    layer_copy[27], layer_copy[28], layer_copy[29],
				    layer_copy[30], layer_copy[31], layer_copy[32],
				    layer_copy[33], layer_copy[34], layer_copy[35],
				    layer_copy[36],
				    blob_table);
	if (ret != 0)
		goto err;
	return 0;

err:
	printfn = *(void (**)(const char *, ...))((u8 *)ctx + 8);
	printfn("Error: cnn_driver_mode_2: set_and_get_reg_print\n");
	return -1;
}

int cnn_driver(void *ctx,
	       u32 op0, u32 op1, u32 op2, u32 op3,
	       u32 op4, u32 op5, u32 op6, u32 op7,
	       u32 op8, u32 op9, u32 op10, u32 op11,
	       u32 op12, u32 op13, u32 op14, u32 op15,
	       u32 layer0, u32 layer1, u32 layer2, u32 layer3,
	       u32 layer4, u32 layer5, u32 layer6, u32 layer7,
	       u32 layer8, u32 layer9, u32 layer10, u32 layer11,
	       u32 layer12, u32 layer13, u32 layer14, u32 layer15,
	       u32 layer16, u32 layer17, u32 layer18, u32 layer19,
	       u32 layer20, u32 layer21, u32 layer22, u32 layer23,
	       u32 layer24, u32 layer25, u32 layer26, u32 layer27,
	       u32 layer28, u32 layer29, u32 layer30, u32 layer31,
	       u32 layer32, u32 layer33, u32 layer34, u32 layer35,
	       u32 layer36, u8 *blob_table)
{
	u32 op[16];
	u32 layer_copy[37];
	const void *volatile layer_src;
	u8 *opb;
	u8 *in_blob;
	u8 conv_mode;
	u8 conv_kw;
	u16 conv_kch;
	u16 conv_kn;
	u8 conv_pad_left;
	u8 conv_pad_right;
	u8 conv_pad_top;
	u8 conv_pad_bottom;
	u8 has_pool;
	u16 blob_w;
	u32 max_m2;
	u32 max_m3;
	u32 max_m;

	op[0] = op0;
	op[1] = op1;
	op[2] = op2;
	op[3] = op3;
	op[4] = op4;
	op[5] = op5;
	op[6] = op6;
	op[7] = op7;
	op[8] = op8;
	op[9] = op9;
	op[10] = op10;
	op[11] = op11;
	op[12] = op12;
	op[13] = op13;
	op[14] = op14;
	op[15] = op15;
	opb = (u8 *)op;
	conv_mode = opb[40];

	if (conv_mode == 0) {
		layer_src = &layer0;
		memcpy(layer_copy, (const void *)layer_src, 0x94);
		return cnn_driver_mode_0(ctx, op0, op1, op2, op3, op4, op5, op6, op7,
					 op8, op9, op10, op11, op12, op13, op14, op15,
					 layer_copy[0], layer_copy[1], layer_copy[2],
					 layer_copy[3], layer_copy[4], layer_copy[5],
					 layer_copy[6], layer_copy[7], layer_copy[8],
					 layer_copy[9], layer_copy[10], layer_copy[11],
					 layer_copy[12], layer_copy[13], layer_copy[14],
					 layer_copy[15], layer_copy[16], layer_copy[17],
					 layer_copy[18], layer_copy[19], layer_copy[20],
					 layer_copy[21], layer_copy[22], layer_copy[23],
					 layer_copy[24], layer_copy[25], layer_copy[26],
					 layer_copy[27], layer_copy[28], layer_copy[29],
					 layer_copy[30], layer_copy[31], layer_copy[32],
					 layer_copy[33], layer_copy[34], layer_copy[35],
					 layer_copy[36], blob_table);
	}

	if (conv_mode == 1) {
		conv_kw = opb[41];
		conv_kch = *(u16 *)(opb + 42);
		conv_kn = *(u16 *)(opb + 44);
		conv_pad_left = opb[53];
		conv_pad_right = opb[54];
		conv_pad_top = opb[55];
		conv_pad_bottom = opb[56];
		has_pool = opb[58];
		in_blob = blob_table + *(s16 *)&op[2] * 16;
		blob_w = *(u16 *)(in_blob + 2);
		max_m2 = get_max_kernel_m_table2(conv_kch);
		max_m3 = get_max_kernel_m_table3((u16)(blob_w + conv_pad_left));
		if (conv_kw == 1 && conv_pad_left == 0 &&
		    conv_pad_right == 0 && conv_pad_top == 0 &&
		    conv_pad_bottom == 0 && has_pool == 0) {
			max_m = max_m2;
			if (max_m2 >= max_m3)
				max_m = max_m3;
			max_m &= 0xffff;
			if (conv_kn <= 0x200 && max_m < conv_kn) {
				layer_src = &layer0;
				memcpy(layer_copy, (const void *)layer_src, 0x94);
				return cnn_driver_mode_1_opt_case1(ctx, op0, op1, op2, op3,
								   op4, op5, op6, op7,
								   op8, op9, op10, op11,
								   op12, op13, op14, op15,
								   layer_copy[0], layer_copy[1],
								   layer_copy[2], layer_copy[3],
								   layer_copy[4], layer_copy[5],
								   layer_copy[6], layer_copy[7],
								   layer_copy[8], layer_copy[9],
								   layer_copy[10], layer_copy[11],
								   layer_copy[12], layer_copy[13],
								   layer_copy[14], layer_copy[15],
								   layer_copy[16], layer_copy[17],
								   layer_copy[18], layer_copy[19],
								   layer_copy[20], layer_copy[21],
								   layer_copy[22], layer_copy[23],
								   layer_copy[24], layer_copy[25],
								   layer_copy[26], layer_copy[27],
								   layer_copy[28], layer_copy[29],
								   layer_copy[30], layer_copy[31],
								   layer_copy[32], layer_copy[33],
								   layer_copy[34], layer_copy[35],
								   layer_copy[36], blob_table);
			}
		}
		layer_src = &layer0;
		memcpy(layer_copy, (const void *)layer_src, 0x94);
		return cnn_driver_mode_1(ctx, op0, op1, op2, op3, op4, op5, op6, op7,
					 op8, op9, op10, op11, op12, op13, op14, op15,
					 layer_copy[0], layer_copy[1], layer_copy[2],
					 layer_copy[3], layer_copy[4], layer_copy[5],
					 layer_copy[6], layer_copy[7], layer_copy[8],
					 layer_copy[9], layer_copy[10], layer_copy[11],
					 layer_copy[12], layer_copy[13], layer_copy[14],
					 layer_copy[15], layer_copy[16], layer_copy[17],
					 layer_copy[18], layer_copy[19], layer_copy[20],
					 layer_copy[21], layer_copy[22], layer_copy[23],
					 layer_copy[24], layer_copy[25], layer_copy[26],
					 layer_copy[27], layer_copy[28], layer_copy[29],
					 layer_copy[30], layer_copy[31], layer_copy[32],
					 layer_copy[33], layer_copy[34], layer_copy[35],
					 layer_copy[36], blob_table);
	}

	layer_src = &layer0;
	memcpy(layer_copy, (const void *)layer_src, 0x94);
	return cnn_driver_mode_2(ctx, op0, op1, op2, op3, op4, op5, op6, op7,
				 op8, op9, op10, op11, op12, op13, op14, op15,
				 layer_copy[0], layer_copy[1], layer_copy[2],
				 layer_copy[3], layer_copy[4], layer_copy[5],
				 layer_copy[6], layer_copy[7], layer_copy[8],
				 layer_copy[9], layer_copy[10], layer_copy[11],
				 layer_copy[12], layer_copy[13], layer_copy[14],
				 layer_copy[15], layer_copy[16], layer_copy[17],
				 layer_copy[18], layer_copy[19], layer_copy[20],
				 layer_copy[21], layer_copy[22], layer_copy[23],
				 layer_copy[24], layer_copy[25], layer_copy[26],
				 layer_copy[27], layer_copy[28], layer_copy[29],
				 layer_copy[30], layer_copy[31], layer_copy[32],
				 layer_copy[33], layer_copy[34], layer_copy[35],
				 layer_copy[36], blob_table);
}

/*
 * Concatenates the inputs of a layer along the channels on the hardware, with
 * 1x1 mode 2 convolutions. Each input has its own channel count and is copied in
 * blocks of at most kernel_m channels, the limit for the output width. Reverse
 * of nne_driver_split_c(), hardware counterpart of get_reg_info_concat_c().
 *
 * op is 16 words and layer 0x94 bytes, both passed by value; field names come
 * from print_layer_info() and print_reg_input_info(). op: +4 input_num, +8
 * input_blob_idx[], +24 output_blob_idx[0]. Blob: +2 w, +4 h, +6 ch. The width
 * and height always come from the output blob.
 *
 * The stock code leaves the padding bytes of the register input block
 * uninitialised (upper half of conv_kernel_mode, second byte of bias_img_w,
 * upper half of pooling_padding). They are 0 here; get_reg_value() and
 * print_reg_input_info() ignore them.
 *
 * Suspected vendor bugs, kept: get_max_kernel_m_table3() returns 0 for a width
 * over 1024 and the stock code still divides by it; input_num is not checked
 * against the 8 entries of the input arrays; the input channel counts are not
 * checked against the output's. The module's own libgcc division returns 0 for
 * a zero divisor (through raise(), which can log "not supported"), so the stock
 * code then sends the input as one block. A plain C division does not keep that
 * result, hence the libgcc calls.
 *
 * Uncertain: layer13.. and layer29 have no name in the binary's strings. They
 * are read as input_addr_phy[] and output_addr_phy[0] from their use as image
 * addresses and their position after the *_vir arrays.
 */
int nne_driver_concat_c(void *ctx,
			u32 op0, u32 op1, u32 op2, u32 op3,
			u32 op4, u32 op5, u32 op6, u32 op7,
			u32 op8, u32 op9, u32 op10, u32 op11,
			u32 op12, u32 op13, u32 op14, u32 op15,
			u32 layer0, u32 layer1, u32 layer2, u32 layer3,
			u32 layer4, u32 layer5, u32 layer6, u32 layer7,
			u32 layer8, u32 layer9, u32 layer10, u32 layer11,
			u32 layer12, u32 layer13, u32 layer14, u32 layer15,
			u32 layer16, u32 layer17, u32 layer18, u32 layer19,
			u32 layer20, u32 layer21, u32 layer22, u32 layer23,
			u32 layer24, u32 layer25, u32 layer26, u32 layer27,
			u32 layer28, u32 layer29, u32 layer30, u32 layer31,
			u32 layer32, u32 layer33, u32 layer34, u32 layer35,
			u32 layer36, u8 *blob_table)
{
	u32 op[16] = {
		op0, op1, op2, op3, op4, op5, op6, op7,
		op8, op9, op10, op11, op12, op13, op14, op15,
	};
	u32 layer[37] = {
		layer0, layer1, layer2, layer3, layer4, layer5,
		layer6, layer7, layer8, layer9, layer10, layer11,
		layer12, layer13, layer14, layer15, layer16, layer17,
		layer18, layer19, layer20, layer21, layer22, layer23,
		layer24, layer25, layer26, layer27, layer28, layer29,
		layer30, layer31, layer32, layer33, layer34, layer35,
		layer36,
	};
	u32 layer_copy[37];
	/* kernel_w = 1, conv_stride = 1; kernel_m_minus1 is or-ed in per block */
	const u32 kernel_w_stride = 0x01010000;
	/* awchn_outstanding_max = archn_outstanding_max = 31, awid = arid = 0 */
	const u32 axi_ids = 0x1f1f;
	void (*printfn)(const char *, ...);
	s16 *input_blob_idx = (s16 *)((u8 *)op + 8);
	u32 *input_addr_phy = &layer[13];
	u8 *out_blob = blob_table + (s16)op6 * 16;
	u16 input_num = (u16)op1;
	u32 img_w = *(u16 *)(out_blob + 2);
	u32 img_h = *(u16 *)(out_blob + 4);
	u32 out_ch = *(u16 *)(out_blob + 6);
	u32 output_addr_phy = layer29;
	u32 kernel_addr = layer2;
	u32 other_kernel_addr = layer4;
	u32 bias_img_w;
	u32 img_h_minus1;
	u32 kernel_m;
	u32 block_size;
	u32 ch_done = 0;
	u32 in_ch;
	u32 input_addr;
	u32 output_addr;
	u16 m_minus1;
	u16 full;
	u16 rest;
	int i;
	int k;
	int ret;

	/* img_bias_en = 0, img_w_minus1 */
	bias_img_w = (u32)(u16)(img_w - 1) << 16;
	img_h_minus1 = (u16)(img_h - 1);
	kernel_m = get_max_kernel_m_table3(img_w);
	block_size = img_w * kernel_m;

	for (i = 0; i < input_num; i++) {
		in_ch = *(u16 *)(blob_table + input_blob_idx[i] * 16 + 6);
		input_addr = input_addr_phy[i];
		output_addr = output_addr_phy + img_w * ch_done;
		full = __aeabi_uidiv(in_ch, kernel_m);
		rest = full ? NNE_UREM(in_ch, kernel_m) : 0;

		if (full == 0 || (full == 1 && rest == 0)) {
			/*
			 * One block holds the whole input. The 16-bit channel
			 * fields hold 0xffff if in_ch is 0.
			 */
			m_minus1 = in_ch - 1;
			memcpy(layer_copy, layer, 0x94);
			ret = set_and_get_reg_print(ctx,
						    2, input_addr, bias_img_w,
						    img_h_minus1 | ((u32)m_minus1 << 16),
						    0, kernel_addr,
						    m_minus1 | kernel_w_stride, 0,
						    other_kernel_addr, 0, 0, output_addr,
						    img_w * (out_ch - in_ch), axi_ids, 0,
						    op0, op1, op2, op3, op4, op5, op6, op7,
						    op8, op9, op10, op11, op12, op13, op14, op15,
						    layer_copy[0], layer_copy[1], layer_copy[2],
						    layer_copy[3], layer_copy[4], layer_copy[5],
						    layer_copy[6], layer_copy[7], layer_copy[8],
						    layer_copy[9], layer_copy[10], layer_copy[11],
						    layer_copy[12], layer_copy[13], layer_copy[14],
						    layer_copy[15], layer_copy[16], layer_copy[17],
						    layer_copy[18], layer_copy[19], layer_copy[20],
						    layer_copy[21], layer_copy[22], layer_copy[23],
						    layer_copy[24], layer_copy[25], layer_copy[26],
						    layer_copy[27], layer_copy[28], layer_copy[29],
						    layer_copy[30], layer_copy[31], layer_copy[32],
						    layer_copy[33], layer_copy[34], layer_copy[35],
						    layer_copy[36],
						    blob_table);
			if (ret != 0) {
				printfn = *(void (**)(const char *, ...))((u8 *)ctx + 8);
				printfn("Error: nne_driver_concat_c: set_and_get_reg_print\n");
				return -1;
			}
			goto next;
		}

		m_minus1 = kernel_m - 1;
		for (k = 0; k < full; k++) {
			memcpy(layer_copy, layer, 0x94);
			ret = set_and_get_reg_print(ctx,
						    2, input_addr + k * block_size, bias_img_w,
						    img_h_minus1 | ((u32)m_minus1 << 16),
						    img_w * (in_ch - kernel_m), kernel_addr,
						    m_minus1 | kernel_w_stride, 0,
						    other_kernel_addr, 0, 0,
						    output_addr + k * block_size,
						    img_w * (out_ch - kernel_m), axi_ids, 0,
						    op0, op1, op2, op3, op4, op5, op6, op7,
						    op8, op9, op10, op11, op12, op13, op14, op15,
						    layer_copy[0], layer_copy[1], layer_copy[2],
						    layer_copy[3], layer_copy[4], layer_copy[5],
						    layer_copy[6], layer_copy[7], layer_copy[8],
						    layer_copy[9], layer_copy[10], layer_copy[11],
						    layer_copy[12], layer_copy[13], layer_copy[14],
						    layer_copy[15], layer_copy[16], layer_copy[17],
						    layer_copy[18], layer_copy[19], layer_copy[20],
						    layer_copy[21], layer_copy[22], layer_copy[23],
						    layer_copy[24], layer_copy[25], layer_copy[26],
						    layer_copy[27], layer_copy[28], layer_copy[29],
						    layer_copy[30], layer_copy[31], layer_copy[32],
						    layer_copy[33], layer_copy[34], layer_copy[35],
						    layer_copy[36],
						    blob_table);
			if (ret != 0)
				goto err_input2;
		}

		if (rest != 0) {
			m_minus1 = rest - 1;
			memcpy(layer_copy, layer, 0x94);
			ret = set_and_get_reg_print(ctx,
						    2, input_addr + full * block_size, bias_img_w,
						    img_h_minus1 | ((u32)m_minus1 << 16),
						    img_w * (in_ch - rest), kernel_addr,
						    m_minus1 | kernel_w_stride, 0,
						    other_kernel_addr, 0, 0,
						    output_addr + full * block_size,
						    img_w * (out_ch - rest), axi_ids, 0,
						    op0, op1, op2, op3, op4, op5, op6, op7,
						    op8, op9, op10, op11, op12, op13, op14, op15,
						    layer_copy[0], layer_copy[1], layer_copy[2],
						    layer_copy[3], layer_copy[4], layer_copy[5],
						    layer_copy[6], layer_copy[7], layer_copy[8],
						    layer_copy[9], layer_copy[10], layer_copy[11],
						    layer_copy[12], layer_copy[13], layer_copy[14],
						    layer_copy[15], layer_copy[16], layer_copy[17],
						    layer_copy[18], layer_copy[19], layer_copy[20],
						    layer_copy[21], layer_copy[22], layer_copy[23],
						    layer_copy[24], layer_copy[25], layer_copy[26],
						    layer_copy[27], layer_copy[28], layer_copy[29],
						    layer_copy[30], layer_copy[31], layer_copy[32],
						    layer_copy[33], layer_copy[34], layer_copy[35],
						    layer_copy[36],
						    blob_table);
			if (ret != 0)
				goto err_input2;
		}
next:
		ch_done += in_ch;
	}
	return 0;

err_input2:
	printfn = *(void (**)(const char *, ...))((u8 *)ctx + 8);
	printfn("Error: nne_driver_concat_c_input2: set_and_get_reg_print\n");
	return -1;
}

/*
 * Concatenates the inputs of a layer along w on the hardware, with 1x1 mode 2
 * convolutions. Input i goes to output + i * width, and the output line stride
 * is width * (input_num - 1). An input of more than 2048 lines (h * ch) runs in
 * blocks of 2048. Hardware counterpart of get_reg_info_concat_w().
 *
 * op is 16 words and layer 0x94 bytes, both passed by value; field names come
 * from print_layer_info() and print_reg_input_info(). Blob: +2 w, +4 h, +6 ch.
 *
 * The stock code leaves the padding bytes of the register input block
 * uninitialised (upper half of conv_kernel_mode, second byte of bias_img_w,
 * upper half of pooling_padding). They are 0 here; get_reg_value() and
 * print_reg_input_info() ignore them.
 *
 * Suspected vendor bugs, kept: h * ch is truncated to 16 bits, and input_num is
 * not checked against the 8 entries of the blob index and address arrays.
 *
 * Uncertain: layer13.. and layer29 have no name in the binary's strings. They
 * are read as input_addr_phy[] and output_addr_phy[0] from their use as image
 * addresses and their position after the *_vir arrays.
 */
int nne_driver_concat_w(void *ctx,
			u32 op0, u32 op1, u32 op2, u32 op3,
			u32 op4, u32 op5, u32 op6, u32 op7,
			u32 op8, u32 op9, u32 op10, u32 op11,
			u32 op12, u32 op13, u32 op14, u32 op15,
			u32 layer0, u32 layer1, u32 layer2, u32 layer3,
			u32 layer4, u32 layer5, u32 layer6, u32 layer7,
			u32 layer8, u32 layer9, u32 layer10, u32 layer11,
			u32 layer12, u32 layer13, u32 layer14, u32 layer15,
			u32 layer16, u32 layer17, u32 layer18, u32 layer19,
			u32 layer20, u32 layer21, u32 layer22, u32 layer23,
			u32 layer24, u32 layer25, u32 layer26, u32 layer27,
			u32 layer28, u32 layer29, u32 layer30, u32 layer31,
			u32 layer32, u32 layer33, u32 layer34, u32 layer35,
			u32 layer36, u8 *blob_table)
{
	u32 op[16] = {
		op0, op1, op2, op3, op4, op5, op6, op7,
		op8, op9, op10, op11, op12, op13, op14, op15,
	};
	u32 layer[37] = {
		layer0, layer1, layer2, layer3, layer4, layer5,
		layer6, layer7, layer8, layer9, layer10, layer11,
		layer12, layer13, layer14, layer15, layer16, layer17,
		layer18, layer19, layer20, layer21, layer22, layer23,
		layer24, layer25, layer26, layer27, layer28, layer29,
		layer30, layer31, layer32, layer33, layer34, layer35,
		layer36,
	};
	u32 layer_copy[37];
	/* kernel_m_minus1 = 0, kernel_w = 1, conv_stride = 1 */
	const u32 kernel_m_w_stride = 0x01010000;
	/* awchn_outstanding_max = archn_outstanding_max = 31, awid = arid = 0 */
	const u32 axi_ids = 0x1f1f;
	void (*printfn)(const char *, ...);
	s16 *input_blob_idx = (s16 *)((u8 *)op + 8);
	u32 *input_addr_phy = &layer[13];
	u16 input_num = (u16)op1;
	u32 kernel_addr = layer2;
	u32 other_kernel_addr = layer4;
	u8 *blob;
	u32 width;
	u32 lines;
	u32 full;
	u32 rest;
	u32 bias_img_w;
	u32 line_stride;
	u32 input_addr;
	u32 output_addr;
	u32 i;
	u32 k;
	int ret;

	for (i = 0; i < input_num; i++) {
		blob = blob_table + input_blob_idx[i] * 16;
		width = *(u16 *)(blob + 2);
		lines = (u16)((u32)*(u16 *)(blob + 4) * *(u16 *)(blob + 6));
		/* img_bias_en = 0, img_w_minus1 */
		bias_img_w = (width - 1) << 16;
		line_stride = width * (input_num - 1);
		input_addr = input_addr_phy[i];
		output_addr = layer29 + i * width;
		full = lines >> 11;
		rest = lines & 0x7ff;

		if (full == 0 || (full == 1 && rest == 0)) {
			/* one block holds the whole input */
			rest = lines;
		} else {
			for (k = 0; k < full; k++) {
				memcpy(layer_copy, layer, 0x94);
				ret = set_and_get_reg_print(ctx,
							    2, input_addr + k * width * 2048,
							    bias_img_w, 0x7ff, 0, kernel_addr,
							    kernel_m_w_stride, 0, other_kernel_addr, 0, 0,
							    output_addr + k * width * input_num * 2048,
							    line_stride, axi_ids, 0,
							    op0, op1, op2, op3, op4, op5, op6, op7,
							    op8, op9, op10, op11, op12, op13, op14, op15,
							    layer_copy[0], layer_copy[1], layer_copy[2],
							    layer_copy[3], layer_copy[4], layer_copy[5],
							    layer_copy[6], layer_copy[7], layer_copy[8],
							    layer_copy[9], layer_copy[10], layer_copy[11],
							    layer_copy[12], layer_copy[13], layer_copy[14],
							    layer_copy[15], layer_copy[16], layer_copy[17],
							    layer_copy[18], layer_copy[19], layer_copy[20],
							    layer_copy[21], layer_copy[22], layer_copy[23],
							    layer_copy[24], layer_copy[25], layer_copy[26],
							    layer_copy[27], layer_copy[28], layer_copy[29],
							    layer_copy[30], layer_copy[31], layer_copy[32],
							    layer_copy[33], layer_copy[34], layer_copy[35],
							    layer_copy[36],
							    blob_table);
				if (ret != 0)
					goto err;
			}
			if (rest == 0)
				continue;
			input_addr += full * width * 2048;
			output_addr += full * width * input_num * 2048;
		}

		/* the line field is 16 bits, so 0 lines gives 0xffff */
		memcpy(layer_copy, layer, 0x94);
		ret = set_and_get_reg_print(ctx,
					    2, input_addr, bias_img_w, (u16)(rest - 1), 0,
					    kernel_addr, kernel_m_w_stride, 0,
					    other_kernel_addr, 0, 0, output_addr,
					    line_stride, axi_ids, 0,
					    op0, op1, op2, op3, op4, op5, op6, op7,
					    op8, op9, op10, op11, op12, op13, op14, op15,
					    layer_copy[0], layer_copy[1], layer_copy[2],
					    layer_copy[3], layer_copy[4], layer_copy[5],
					    layer_copy[6], layer_copy[7], layer_copy[8],
					    layer_copy[9], layer_copy[10], layer_copy[11],
					    layer_copy[12], layer_copy[13], layer_copy[14],
					    layer_copy[15], layer_copy[16], layer_copy[17],
					    layer_copy[18], layer_copy[19], layer_copy[20],
					    layer_copy[21], layer_copy[22], layer_copy[23],
					    layer_copy[24], layer_copy[25], layer_copy[26],
					    layer_copy[27], layer_copy[28], layer_copy[29],
					    layer_copy[30], layer_copy[31], layer_copy[32],
					    layer_copy[33], layer_copy[34], layer_copy[35],
					    layer_copy[36],
					    blob_table);
		if (ret != 0)
			goto err;
	}
	return 0;

err:
	printfn = *(void (**)(const char *, ...))((u8 *)ctx + 8);
	printfn("Error: nne_driver_concat_w: set_and_get_reg_print\n");
	return -1;
}

/*
 * Doubles the height of the first input of a layer on the hardware by writing
 * every image line twice, with 1x1 mode 2 convolutions. Pass 0 writes the even
 * output lines and pass 1 the odd ones. A line is ch * w bytes. If ch is over the
 * kernel_m limit for the width, it is split into blocks of that many channels.
 *
 * op is 16 words and layer 0x94 bytes, both passed by value; field names come
 * from print_layer_info() and print_reg_input_info(). Blob: +2 w, +4 h, +6 ch.
 *
 * The stock code writes the two passes out for the unsplit case, the full
 * blocks and the last block. They are loops here; the order and the arguments of
 * the calls are the same.
 *
 * The stock code leaves the padding bytes of the register input block
 * uninitialised (upper half of conv_kernel_mode, second byte of bias_img_w,
 * upper half of pooling_padding). They are 0 here; get_reg_value() and
 * print_reg_input_info() ignore them.
 *
 * Suspected vendor bug, kept: get_max_kernel_m_table3() returns 0 for a width
 * over 1024, and the division by it is not guarded.
 *
 * Uncertain: layer13 and layer29 have no name in the binary's strings. They are
 * read as input_addr_phy[0] and output_addr_phy[0] from their use as the image
 * addresses and their position after the *_vir arrays.
 */
int nne_driver_resize_h(void *ctx,
			u32 op0, u32 op1, u32 op2, u32 op3,
			u32 op4, u32 op5, u32 op6, u32 op7,
			u32 op8, u32 op9, u32 op10, u32 op11,
			u32 op12, u32 op13, u32 op14, u32 op15,
			u32 layer0, u32 layer1, u32 layer2, u32 layer3,
			u32 layer4, u32 layer5, u32 layer6, u32 layer7,
			u32 layer8, u32 layer9, u32 layer10, u32 layer11,
			u32 layer12, u32 layer13, u32 layer14, u32 layer15,
			u32 layer16, u32 layer17, u32 layer18, u32 layer19,
			u32 layer20, u32 layer21, u32 layer22, u32 layer23,
			u32 layer24, u32 layer25, u32 layer26, u32 layer27,
			u32 layer28, u32 layer29, u32 layer30, u32 layer31,
			u32 layer32, u32 layer33, u32 layer34, u32 layer35,
			u32 layer36, u8 *blob_table)
{
	u32 layer[37] = {
		layer0, layer1, layer2, layer3, layer4, layer5,
		layer6, layer7, layer8, layer9, layer10, layer11,
		layer12, layer13, layer14, layer15, layer16, layer17,
		layer18, layer19, layer20, layer21, layer22, layer23,
		layer24, layer25, layer26, layer27, layer28, layer29,
		layer30, layer31, layer32, layer33, layer34, layer35,
		layer36,
	};
	u32 layer_copy[37];
	/* kernel_w = 1, conv_stride = 1; kernel_m_minus1 is or-ed in per block */
	const u32 kernel_w_stride = 0x01010000;
	/* awchn_outstanding_max = archn_outstanding_max = 31, awid = arid = 0 */
	const u32 axi_ids = 0x1f1f;
	void (*printfn)(const char *, ...);
	u8 *in_blob = blob_table + (s16)op2 * 16;
	u8 *out_blob = blob_table + (s16)op6 * 16;
	u32 img_w = *(u16 *)(in_blob + 2);
	u32 img_h = *(u16 *)(in_blob + 4);
	u32 img_ch = *(u16 *)(in_blob + 6);
	u32 input_addr = layer13;
	u32 output_addr = layer29;
	u32 line_size;
	u32 bias_img_w;
	u32 img_h_minus1;
	u32 max_m;
	u32 full;
	u32 rest;
	u32 offset;
	u32 i;
	u32 pass;
	int ret;

	if (*(u16 *)(out_blob + 4) != img_h * 2 ||
	    *(u16 *)(out_blob + 6) != img_ch ||
	    *(u16 *)(out_blob + 2) != img_w) {
		printfn = *(void (**)(const char *, ...))((u8 *)ctx + 8);
		printfn("Error: nne_driver_resize_h(): (((ih * 2) != oh) || (iw != ow) || (ic != oc))!\n");
		return -1;
	}

	/* img_bias_en = 0, img_w_minus1 */
	bias_img_w = (img_w - 1) << 16;
	img_h_minus1 = (u16)(img_h - 1);
	line_size = img_ch * img_w;

	max_m = get_max_kernel_m_table3(img_w);
	full = (u16)__aeabi_uidiv(img_ch, max_m);
	rest = full ? (u16)NNE_UREM(img_ch, max_m) : 0;

	if (full == 0 || (full == 1 && rest == 0)) {
		/* one block holds all channels */
		full = 0;
		rest = img_ch;
	}

	for (i = 0; i < full; i++) {
		offset = i * max_m * img_w;
		for (pass = 0; pass < 2; pass++) {
			memcpy(layer_copy, layer, 0x94);
			ret = set_and_get_reg_print(ctx,
						    2, input_addr + offset, bias_img_w,
						    ((max_m - 1) << 16) | img_h_minus1,
						    (img_ch - max_m) * img_w, layer2,
						    kernel_w_stride | (u16)(max_m - 1), 0,
						    layer4, 0, 0,
						    output_addr + offset + pass * line_size,
						    (img_ch + img_ch - max_m) * img_w,
						    axi_ids, 0,
						    op0, op1, op2, op3, op4, op5, op6, op7,
						    op8, op9, op10, op11, op12, op13, op14, op15,
						    layer_copy[0], layer_copy[1], layer_copy[2],
						    layer_copy[3], layer_copy[4], layer_copy[5],
						    layer_copy[6], layer_copy[7], layer_copy[8],
						    layer_copy[9], layer_copy[10], layer_copy[11],
						    layer_copy[12], layer_copy[13], layer_copy[14],
						    layer_copy[15], layer_copy[16], layer_copy[17],
						    layer_copy[18], layer_copy[19], layer_copy[20],
						    layer_copy[21], layer_copy[22], layer_copy[23],
						    layer_copy[24], layer_copy[25], layer_copy[26],
						    layer_copy[27], layer_copy[28], layer_copy[29],
						    layer_copy[30], layer_copy[31], layer_copy[32],
						    layer_copy[33], layer_copy[34], layer_copy[35],
						    layer_copy[36], blob_table);
			if (ret != 0)
				goto err;
		}
	}
	if (full != 0 && rest == 0)
		return 0;

	/* the channel fields are 16 bits, so 0 channels gives 0xffff */
	offset = full * max_m * img_w;
	for (pass = 0; pass < 2; pass++) {
		memcpy(layer_copy, layer, 0x94);
		ret = set_and_get_reg_print(ctx,
					    2, input_addr + offset, bias_img_w,
					    ((rest - 1) << 16) | img_h_minus1,
					    (img_ch - rest) * img_w, layer2,
					    kernel_w_stride | (u16)(rest - 1), 0,
					    layer4, 0, 0,
					    output_addr + offset + pass * line_size,
					    (img_ch + img_ch - rest) * img_w,
					    axi_ids, 0,
					    op0, op1, op2, op3, op4, op5, op6, op7,
					    op8, op9, op10, op11, op12, op13, op14, op15,
					    layer_copy[0], layer_copy[1], layer_copy[2],
					    layer_copy[3], layer_copy[4], layer_copy[5],
					    layer_copy[6], layer_copy[7], layer_copy[8],
					    layer_copy[9], layer_copy[10], layer_copy[11],
					    layer_copy[12], layer_copy[13], layer_copy[14],
					    layer_copy[15], layer_copy[16], layer_copy[17],
					    layer_copy[18], layer_copy[19], layer_copy[20],
					    layer_copy[21], layer_copy[22], layer_copy[23],
					    layer_copy[24], layer_copy[25], layer_copy[26],
					    layer_copy[27], layer_copy[28], layer_copy[29],
					    layer_copy[30], layer_copy[31], layer_copy[32],
					    layer_copy[33], layer_copy[34], layer_copy[35],
					    layer_copy[36], blob_table);
		if (ret != 0)
			goto err;
	}
	return 0;

err:
	printfn = *(void (**)(const char *, ...))((u8 *)ctx + 8);
	printfn("Error: nne_driver_resize_h: set_and_get_reg_print\n");
	return -1;
}

int nne_driver_build_concat_group(void *ctx,
				  u32 op0, u32 op1, u32 op2, u32 op3,
				  u32 op4, u32 op5, u32 op6, u32 op7,
				  u32 op8, u32 op9, u32 op10, u32 op11,
				  u32 op12, u32 op13, u32 op14, u32 op15,
				  u32 layer0, u32 layer1, u32 layer2, u32 layer3,
				  u32 layer4, u32 layer5, u32 layer6, u32 layer7,
				  u32 layer8, u32 layer9, u32 layer10, u32 layer11,
				  u32 layer12, u32 layer13, u32 layer14, u32 layer15,
				  u32 layer16, u32 layer17, u32 layer18, u32 layer19,
				  u32 layer20, u32 layer21, u32 layer22, u32 layer23,
				  u32 layer24, u32 layer25, u32 layer26, u32 layer27,
				  u32 layer28, u32 layer29, u32 layer30, u32 layer31,
				  u32 layer32, u32 layer33, u32 layer34, u32 layer35,
				  u32 layer36, u8 *blob_table)
{
	u32 op[16];
	u32 layer[37];
	u32 layer_copy[37];
	const void *volatile layer_src;
	const u16 *op_half;
	const s16 *input_blob_idx;
	const s16 *output_blob_idx;
	const u32 *input_addr_phy;
	const u32 *output_addr_phy;
	const u8 *blob;
	void (*printfn)(const char *, ...);
	u32 in_w;
	u32 in_c;
	u32 bias_img_w;
	u32 img_h;
	u32 half_c;
	u32 half_size;
	u32 c_begin;
	u32 out_offset;
	int i;
	int j;
	int ret;

	op[0] = op0;
	op[1] = op1;
	op[2] = op2;
	op[3] = op3;
	op[4] = op4;
	op[5] = op5;
	op[6] = op6;
	op[7] = op7;
	op[8] = op8;
	op[9] = op9;
	op[10] = op10;
	op[11] = op11;
	op[12] = op12;
	op[13] = op13;
	op[14] = op14;
	op[15] = op15;
	layer[0] = layer0;
	layer[1] = layer1;
	layer[2] = layer2;
	layer[3] = layer3;
	layer[4] = layer4;
	layer[5] = layer5;
	layer[6] = layer6;
	layer[7] = layer7;
	layer[8] = layer8;
	layer[9] = layer9;
	layer[10] = layer10;
	layer[11] = layer11;
	layer[12] = layer12;
	layer[13] = layer13;
	layer[14] = layer14;
	layer[15] = layer15;
	layer[16] = layer16;
	layer[17] = layer17;
	layer[18] = layer18;
	layer[19] = layer19;
	layer[20] = layer20;
	layer[21] = layer21;
	layer[22] = layer22;
	layer[23] = layer23;
	layer[24] = layer24;
	layer[25] = layer25;
	layer[26] = layer26;
	layer[27] = layer27;
	layer[28] = layer28;
	layer[29] = layer29;
	layer[30] = layer30;
	layer[31] = layer31;
	layer[32] = layer32;
	layer[33] = layer33;
	layer[34] = layer34;
	layer[35] = layer35;
	layer[36] = layer36;

	op_half = (const u16 *)op;
	input_blob_idx = (const s16 *)((const u8 *)op + 8);
	output_blob_idx = (const s16 *)((const u8 *)op + 24);
	input_addr_phy = (const u32 *)((const u8 *)layer + 0x34);
	output_addr_phy = (const u32 *)((const u8 *)layer + 0x74);

	/* All inputs are taken to have the size of the first one. */
	blob = blob_table + input_blob_idx[0] * 16;
	in_w = *(const u16 *)(blob + 2);
	in_c = *(const u16 *)(blob + 6);
	bias_img_w = (in_w - 1) << 16;
	img_h = (u16)(*(const u16 *)(blob + 4) - 1);

	c_begin = 0;
	for (i = 0; i < op_half[3]; i++) {
		blob = blob_table + output_blob_idx[i] * 16;
		half_c = *(const u16 *)(blob + 6) >> 1;
		half_size = in_w * half_c;
		out_offset = 0;

		for (j = 0; j < op_half[2]; j++) {
			layer_src = layer;
			memcpy(layer_copy, (const void *)layer_src, 0x94);
			ret = set_and_get_reg_print(ctx,
					2,
					input_addr_phy[j] + in_w * c_begin,
					bias_img_w,
					((half_c - 1) << 16) | img_h,
					in_w * (in_c - half_c),
					layer[2],
					0x01010000 | (u16)(half_c - 1),
					0,
					layer[4],
					0,
					0,
					output_addr_phy[i] + out_offset,
					half_size,
					0x1f1f,
					0,
					op0, op1, op2, op3, op4, op5, op6, op7,
					op8, op9, op10, op11, op12, op13, op14, op15,
					layer_copy[0], layer_copy[1], layer_copy[2],
					layer_copy[3], layer_copy[4], layer_copy[5],
					layer_copy[6], layer_copy[7], layer_copy[8],
					layer_copy[9], layer_copy[10], layer_copy[11],
					layer_copy[12], layer_copy[13], layer_copy[14],
					layer_copy[15], layer_copy[16], layer_copy[17],
					layer_copy[18], layer_copy[19], layer_copy[20],
					layer_copy[21], layer_copy[22], layer_copy[23],
					layer_copy[24], layer_copy[25], layer_copy[26],
					layer_copy[27], layer_copy[28], layer_copy[29],
					layer_copy[30], layer_copy[31], layer_copy[32],
					layer_copy[33], layer_copy[34], layer_copy[35],
					layer_copy[36], blob_table);
			out_offset += half_size;
			if (ret != 0) {
				printfn = *(void (**)(const char *, ...))((u8 *)ctx + 8);
				printfn("Error: nne_driver_build_concat_group: set_and_get_reg_print\n");
				return -1;
			}
		}
		c_begin += half_c;
	}

	return 0;
}

/*
 * Splits the first input of a layer along the channels into output_num blobs on
 * the hardware, with 1x1 mode 2 convolutions. Each output has its own channel
 * count and is filled in blocks of at most kernel_m channels, the limit for the
 * input width.
 *
 * op is 16 words and layer 0x94 bytes, both passed by value; field names come
 * from print_layer_info() and print_reg_input_info(). op: +6 output_num, +8
 * input_blob_idx[0], +24 output_blob_idx[]. Blob: +2 w, +4 h, +6 ch.
 *
 * The stock code leaves the padding bytes of the register input block
 * uninitialised (upper half of conv_kernel_mode, second byte of bias_img_w,
 * upper half of pooling_padding). They are 0 here; get_reg_value() and
 * print_reg_input_info() ignore them.
 *
 * Suspected vendor bugs, kept: get_max_kernel_m_table3() returns 0 for a width
 * over 1024 and the division by kernel_m is not guarded; output_num is not
 * checked against the 8 entries of the output arrays; the output channel counts
 * are not checked against the input's.
 *
 * Uncertain: layer13 and layer29.. have no name in the binary's strings. They
 * are read as input_addr_phy[0] and output_addr_phy[] from their use as image
 * addresses and their position after the *_vir arrays.
 */
int nne_driver_split_c(void *ctx,
		       u32 op0, u32 op1, u32 op2, u32 op3,
		       u32 op4, u32 op5, u32 op6, u32 op7,
		       u32 op8, u32 op9, u32 op10, u32 op11,
		       u32 op12, u32 op13, u32 op14, u32 op15,
		       u32 layer0, u32 layer1, u32 layer2, u32 layer3,
		       u32 layer4, u32 layer5, u32 layer6, u32 layer7,
		       u32 layer8, u32 layer9, u32 layer10, u32 layer11,
		       u32 layer12, u32 layer13, u32 layer14, u32 layer15,
		       u32 layer16, u32 layer17, u32 layer18, u32 layer19,
		       u32 layer20, u32 layer21, u32 layer22, u32 layer23,
		       u32 layer24, u32 layer25, u32 layer26, u32 layer27,
		       u32 layer28, u32 layer29, u32 layer30, u32 layer31,
		       u32 layer32, u32 layer33, u32 layer34, u32 layer35,
		       u32 layer36, u8 *blob_table)
{
	u32 layer[37] = {
		layer0, layer1, layer2, layer3, layer4, layer5,
		layer6, layer7, layer8, layer9, layer10, layer11,
		layer12, layer13, layer14, layer15, layer16, layer17,
		layer18, layer19, layer20, layer21, layer22, layer23,
		layer24, layer25, layer26, layer27, layer28, layer29,
		layer30, layer31, layer32, layer33, layer34, layer35,
		layer36,
	};
	u32 layer_copy[37];
	/* output_blob_idx[8], op bytes 24..39 */
	u32 out_idx[4] = { op6, op7, op8, op9 };
	s16 *output_blob_idx = (s16 *)out_idx;
	/* kernel_w = 1, conv_stride = 1; kernel_m_minus1 is or-ed in per block */
	const u32 kernel_w_stride = 0x01010000;
	/* awchn_outstanding_max = archn_outstanding_max = 31, awid = arid = 0 */
	const u32 axi_ids = 0x1f1f;
	void (*printfn)(const char *, ...);
	u32 *output_addr_phy = &layer[29];
	u8 *in_blob = blob_table + (s16)op2 * 16;
	u16 output_num = op1 >> 16;
	u32 img_w = *(u16 *)(in_blob + 2);
	u32 img_h = *(u16 *)(in_blob + 4);
	u32 img_ch = *(u16 *)(in_blob + 6);
	u32 input_addr_phy = layer13;
	u32 kernel_addr = layer2;
	u32 other_kernel_addr = layer4;
	u32 bias_img_w;
	u32 img_h_minus1;
	u32 kernel_m;
	u32 block_size;
	u32 ch_done = 0;
	u32 out_ch;
	u32 input_addr;
	u32 output_addr;
	u32 output_stride;
	u16 m_minus1;
	u16 full;
	u16 rest;
	u32 i;
	u32 k;
	int ret;

	/* img_bias_en = 0, img_w_minus1 */
	bias_img_w = (u32)(u16)(img_w - 1) << 16;
	img_h_minus1 = (u16)(img_h - 1);
	kernel_m = get_max_kernel_m_table3(img_w);
	block_size = img_w * kernel_m;

	for (i = 0; i < output_num; i++) {
		out_ch = *(u16 *)(blob_table + output_blob_idx[i] * 16 + 6);
		input_addr = input_addr_phy + img_w * ch_done;
		output_addr = output_addr_phy[i];
		full = __aeabi_uidiv(out_ch, kernel_m);
		rest = full ? NNE_UREM(out_ch, kernel_m) : 0;

		if (full == 0 || (full == 1 && rest == 0)) {
			/* one block holds the whole output */
			rest = out_ch;
			output_stride = 0;
		} else {
			m_minus1 = kernel_m - 1;

			for (k = 0; k < full; k++) {
				memcpy(layer_copy, layer, 0x94);
				ret = set_and_get_reg_print(ctx,
							    2, input_addr + k * block_size, bias_img_w,
							    img_h_minus1 | ((u32)m_minus1 << 16),
							    (img_ch - kernel_m) * img_w, kernel_addr,
							    m_minus1 | kernel_w_stride, 0,
							    other_kernel_addr, 0, 0,
							    output_addr + k * block_size,
							    img_w * (out_ch - kernel_m), axi_ids, 0,
							    op0, op1, op2, op3, op4, op5, op6, op7,
							    op8, op9, op10, op11, op12, op13, op14, op15,
							    layer_copy[0], layer_copy[1], layer_copy[2],
							    layer_copy[3], layer_copy[4], layer_copy[5],
							    layer_copy[6], layer_copy[7], layer_copy[8],
							    layer_copy[9], layer_copy[10], layer_copy[11],
							    layer_copy[12], layer_copy[13], layer_copy[14],
							    layer_copy[15], layer_copy[16], layer_copy[17],
							    layer_copy[18], layer_copy[19], layer_copy[20],
							    layer_copy[21], layer_copy[22], layer_copy[23],
							    layer_copy[24], layer_copy[25], layer_copy[26],
							    layer_copy[27], layer_copy[28], layer_copy[29],
							    layer_copy[30], layer_copy[31], layer_copy[32],
							    layer_copy[33], layer_copy[34], layer_copy[35],
							    layer_copy[36],
							    blob_table);
				if (ret != 0)
					goto err;
			}
			if (rest == 0)
				goto next;

			input_addr += full * block_size;
			output_addr += full * block_size;
			output_stride = img_w * (out_ch - rest);
		}

		/* the 16-bit channel fields hold 0xffff if out_ch is 0 */
		m_minus1 = rest - 1;
		memcpy(layer_copy, layer, 0x94);
		ret = set_and_get_reg_print(ctx,
					    2, input_addr, bias_img_w,
					    img_h_minus1 | ((u32)m_minus1 << 16),
					    (img_ch - rest) * img_w, kernel_addr,
					    m_minus1 | kernel_w_stride, 0,
					    other_kernel_addr, 0, 0, output_addr,
					    output_stride, axi_ids, 0,
					    op0, op1, op2, op3, op4, op5, op6, op7,
					    op8, op9, op10, op11, op12, op13, op14, op15,
					    layer_copy[0], layer_copy[1], layer_copy[2],
					    layer_copy[3], layer_copy[4], layer_copy[5],
					    layer_copy[6], layer_copy[7], layer_copy[8],
					    layer_copy[9], layer_copy[10], layer_copy[11],
					    layer_copy[12], layer_copy[13], layer_copy[14],
					    layer_copy[15], layer_copy[16], layer_copy[17],
					    layer_copy[18], layer_copy[19], layer_copy[20],
					    layer_copy[21], layer_copy[22], layer_copy[23],
					    layer_copy[24], layer_copy[25], layer_copy[26],
					    layer_copy[27], layer_copy[28], layer_copy[29],
					    layer_copy[30], layer_copy[31], layer_copy[32],
					    layer_copy[33], layer_copy[34], layer_copy[35],
					    layer_copy[36],
					    blob_table);
		if (ret != 0)
			goto err;
next:
		ch_done += out_ch;
	}
	return 0;

err:
	printfn = *(void (**)(const char *, ...))((u8 *)ctx + 8);
	printfn("Error: nne_driver_split_c: set_and_get_reg_print\n");
	return -1;
}

/*
 * Splits the first input of a layer along w into output_num equal parts on the
 * hardware, with 1x1 mode 2 convolutions. Part i is read from input + i * width
 * with a line stride of width * (output_num - 1). More than 2048 lines (h * ch)
 * run in blocks of 2048. Reverse of nne_driver_concat_w().
 *
 * op is 16 words and layer 0x94 bytes, both passed by value; field names come
 * from print_layer_info() and print_reg_input_info(). op: +6 output_num, +8
 * input_blob_idx[0]. Blob: +2 w, +4 h, +6 ch.
 *
 * The stock code leaves the padding bytes of the register input block
 * uninitialised (upper half of conv_kernel_mode, second byte of bias_img_w,
 * upper half of pooling_padding). They are 0 here; get_reg_value() and
 * print_reg_input_info() ignore them.
 *
 * Suspected vendor bugs, kept: output_num is not checked against 0 before the
 * division or against the 8 entries of the output address array, and a width
 * that is not a multiple of output_num is rounded down.
 *
 * Uncertain: layer13 and layer29.. have no name in the binary's strings. They
 * are read as input_addr_phy[0] and output_addr_phy[] from their use as image
 * addresses and their position after the *_vir arrays.
 */
int nne_driver_split_w(void *ctx,
		       u32 op0, u32 op1, u32 op2, u32 op3,
		       u32 op4, u32 op5, u32 op6, u32 op7,
		       u32 op8, u32 op9, u32 op10, u32 op11,
		       u32 op12, u32 op13, u32 op14, u32 op15,
		       u32 layer0, u32 layer1, u32 layer2, u32 layer3,
		       u32 layer4, u32 layer5, u32 layer6, u32 layer7,
		       u32 layer8, u32 layer9, u32 layer10, u32 layer11,
		       u32 layer12, u32 layer13, u32 layer14, u32 layer15,
		       u32 layer16, u32 layer17, u32 layer18, u32 layer19,
		       u32 layer20, u32 layer21, u32 layer22, u32 layer23,
		       u32 layer24, u32 layer25, u32 layer26, u32 layer27,
		       u32 layer28, u32 layer29, u32 layer30, u32 layer31,
		       u32 layer32, u32 layer33, u32 layer34, u32 layer35,
		       u32 layer36, u8 *blob_table)
{
	u32 layer[37] = {
		layer0, layer1, layer2, layer3, layer4, layer5,
		layer6, layer7, layer8, layer9, layer10, layer11,
		layer12, layer13, layer14, layer15, layer16, layer17,
		layer18, layer19, layer20, layer21, layer22, layer23,
		layer24, layer25, layer26, layer27, layer28, layer29,
		layer30, layer31, layer32, layer33, layer34, layer35,
		layer36,
	};
	u32 layer_copy[37];
	/* kernel_m_minus1 = 0, kernel_w = 1, conv_stride = 1 */
	const u32 kernel_m_w_stride = 0x01010000;
	/* awchn_outstanding_max = archn_outstanding_max = 31, awid = arid = 0 */
	const u32 axi_ids = 0x1f1f;
	void (*printfn)(const char *, ...);
	u32 *output_addr_phy = &layer[29];
	u16 output_num = op1 >> 16;
	u32 input_addr_phy = layer13;
	u32 kernel_addr = layer2;
	u32 other_kernel_addr = layer4;
	u8 *blob;
	u32 width;
	u32 lines;
	u32 full;
	u32 rest;
	u32 bias_img_w;
	u32 line_stride;
	u32 input_addr;
	u32 output_addr;
	int i;
	u32 k;
	int ret;

	blob = blob_table + (s16)op2 * 16;
	width = __aeabi_idiv(*(u16 *)(blob + 2), output_num);
	lines = (u32)*(u16 *)(blob + 4) * *(u16 *)(blob + 6);
	/* img_bias_en = 0, img_w_minus1 */
	bias_img_w = (width - 1) << 16;
	line_stride = (output_num - 1) * width;
	full = (u16)(lines >> 11);
	rest = lines & 0x7ff;

	if (full == 0 || (full == 1 && rest == 0)) {
		/* one block holds the whole output */
		full = 0;
		rest = lines;
	}

	for (i = 0; i < output_num; i++) {
		input_addr = input_addr_phy + i * width;
		output_addr = output_addr_phy[i];

		for (k = 0; k < full; k++) {
			memcpy(layer_copy, layer, 0x94);
			ret = set_and_get_reg_print(ctx,
						    2, input_addr + k * width * output_num * 2048,
						    bias_img_w, 0x7ff, line_stride, kernel_addr,
						    kernel_m_w_stride, 0, other_kernel_addr, 0, 0,
						    output_addr + k * width * 2048, 0, axi_ids, 0,
						    op0, op1, op2, op3, op4, op5, op6, op7,
						    op8, op9, op10, op11, op12, op13, op14, op15,
						    layer_copy[0], layer_copy[1], layer_copy[2],
						    layer_copy[3], layer_copy[4], layer_copy[5],
						    layer_copy[6], layer_copy[7], layer_copy[8],
						    layer_copy[9], layer_copy[10], layer_copy[11],
						    layer_copy[12], layer_copy[13], layer_copy[14],
						    layer_copy[15], layer_copy[16], layer_copy[17],
						    layer_copy[18], layer_copy[19], layer_copy[20],
						    layer_copy[21], layer_copy[22], layer_copy[23],
						    layer_copy[24], layer_copy[25], layer_copy[26],
						    layer_copy[27], layer_copy[28], layer_copy[29],
						    layer_copy[30], layer_copy[31], layer_copy[32],
						    layer_copy[33], layer_copy[34], layer_copy[35],
						    layer_copy[36], blob_table);
			if (ret != 0)
				goto err;
		}
		if (full != 0 && rest == 0)
			continue;

		/* the line field is 16 bits, so 0 lines gives 0xffff */
		memcpy(layer_copy, layer, 0x94);
		ret = set_and_get_reg_print(ctx,
					    2, input_addr + full * width * output_num * 2048,
					    bias_img_w, (u16)(rest - 1), line_stride,
					    kernel_addr, kernel_m_w_stride, 0,
					    other_kernel_addr, 0, 0,
					    output_addr + full * width * 2048, 0, axi_ids, 0,
					    op0, op1, op2, op3, op4, op5, op6, op7,
					    op8, op9, op10, op11, op12, op13, op14, op15,
					    layer_copy[0], layer_copy[1], layer_copy[2],
					    layer_copy[3], layer_copy[4], layer_copy[5],
					    layer_copy[6], layer_copy[7], layer_copy[8],
					    layer_copy[9], layer_copy[10], layer_copy[11],
					    layer_copy[12], layer_copy[13], layer_copy[14],
					    layer_copy[15], layer_copy[16], layer_copy[17],
					    layer_copy[18], layer_copy[19], layer_copy[20],
					    layer_copy[21], layer_copy[22], layer_copy[23],
					    layer_copy[24], layer_copy[25], layer_copy[26],
					    layer_copy[27], layer_copy[28], layer_copy[29],
					    layer_copy[30], layer_copy[31], layer_copy[32],
					    layer_copy[33], layer_copy[34], layer_copy[35],
					    layer_copy[36], blob_table);
		if (ret != 0)
			goto err;
	}
	return 0;

err:
	printfn = *(void (**)(const char *, ...))((u8 *)ctx + 8);
	printfn("Error: nne_driver_split_w: set_and_get_reg_print\n");
	return -1;
}

int h322d_bpp_process(void *ctx, u32 *instruction, int instruction_num)
{
	void *(*dma_alloc)(u32 size);
	void (*dma_free)(void *buf);
	void *(*alloc)(u32 size);
	void (*free_fn)(void *ptr);
	void (*log)(const char *fmt, ...);
	void (*write_regs)(u32 *reg, u32 *val, int count);
	void (*dma_sync)(void *vir, u32 field_8, u32 field_c);
	int (*bpp_status)(int timeout);
	u32 *instruction_buf;
	u32 *response_buf;
	u32 *reg_value_all;
	u32 cmd_bytes;
	u32 nwords;
	u32 nbytes;
	u32 response_bytes;
	u32 offsets[12];
	u32 values[12];
	u32 packed[28];
	u32 reg;
	u32 val;
	u32 i;
	u32 j;
	u32 cnt;
	int flag_bpp_state;
	int ret;

	dma_alloc = *(void *(**)(u32))((u8 *)ctx + 0x1c);
	cmd_bytes = (u32)instruction_num * 0x70;
	instruction_buf = dma_alloc(cmd_bytes);
	if (!instruction_buf) {
		log = *(void (**)(const char *, ...))((u8 *)ctx + 8);
		log("instruction_buf == NULL");
		return -1;
	}

	response_bytes = (u32)instruction_num << 3;
	response_buf = dma_alloc(response_bytes);
	if (!response_buf) {
		log = *(void (**)(const char *, ...))((u8 *)ctx + 8);
		log("respose_buf == NULL");
		ret = -1;
		goto out_free_instruction;
	}

	nwords = cmd_bytes >> 2;
	nbytes = nwords << 2;
	alloc = *(void *(**)(u32))((u8 *)ctx + 0xc);
	reg_value_all = alloc(nbytes);
	if (!reg_value_all) {
		log = *(void (**)(const char *, ...))((u8 *)ctx + 8);
		log("h322d_bpp_process: (reg_value_all == NULL)\n");
		ret = -1;
		goto out_free_dma;
	}

	offsets[0] = 0;
	offsets[1] = 4;
	offsets[2] = 8;
	offsets[3] = 0xc;
	offsets[4] = 0x10;
	offsets[5] = 0x14;
	offsets[6] = 0x18;
	offsets[7] = 0x1c;
	offsets[8] = 0x20;
	offsets[9] = 0x24;
	offsets[10] = 0x28;
	offsets[11] = 0;

	cnt = 0;
	while (cnt != (u32)instruction_num) {
		values[0] = instruction[0];
		values[1] = 0;
		values[2] = instruction[1];
		values[3] = instruction[2];
		values[4] = instruction[3];
		values[5] = instruction[4];
		values[6] = instruction[5];
		values[7] = instruction[6];
		values[8] = instruction[7];
		values[9] = instruction[8];
		values[10] = 0x3ff00;
		values[11] = instruction[9];
		for (j = 0; j < 12; j++) {
			packed[j * 2] = (offsets[j] << 16) | 4;
			packed[j * 2 + 1] = values[j];
		}
		cnt++;
		packed[24] = 0x40008;
		packed[25] = 0x10000;
		packed[26] = 0x10000;
		packed[27] = ~((~(cnt << 16)) >> 16);
		for (i = 0; i < 28; i++)
			reg_value_all[(cnt - 1) * 28 + i] = packed[i];
		instruction += 10;
	}

	if (nwords != cnt * 0x1c) {
		log = *(void (**)(const char *, ...))((u8 *)ctx + 8);
		log("h322d_bpp_process: if(cnt!=instruction_num)\n");
		ret = -1;
		goto out_free_all;
	}

	dma_sync = *(void (**)(void *, u32, u32))((u8 *)ctx + 0x30);
	dma_sync((void *)instruction_buf[0], instruction_buf[2],
		 instruction_buf[3]);
	memcpy((void *)instruction_buf[0], reg_value_all, nbytes);
	dma_sync = *(void (**)(void *, u32, u32))((u8 *)ctx + 0x34);
	dma_sync((void *)instruction_buf[0], instruction_buf[2],
		 instruction_buf[3]);

	write_regs = *(void (**)(u32 *, u32 *, int))((u8 *)ctx + 0x18);
	reg = 0x21310160;
	val = instruction_buf[1];
	write_regs(&reg, &val, 1);
	reg = 0x21310164;
	val = cmd_bytes << 16;
	write_regs(&reg, &val, 1);
	reg = 0x21310170;
	val = response_buf[1];
	write_regs(&reg, &val, 1);
	reg = 0x21310174;
	val = response_bytes << 16;
	write_regs(&reg, &val, 1);
	reg = 0x21310124;
	val = 2;
	write_regs(&reg, &val, 1);
	reg = 0x21310140;
	val = 1;
	write_regs(&reg, &val, 1);

	bpp_status = *(int (**)(int))((u8 *)ctx + 0x4c);
	flag_bpp_state = bpp_status(0x46);
	if (flag_bpp_state == 1) {
		log = *(void (**)(const char *, ...))((u8 *)ctx + 8);
		log("h322d_bpp_process: ak_FunBPPStatus timeout!\n");
		ret = -1;
	} else if (flag_bpp_state == 2) {
		ret = 0;
	} else if (flag_bpp_state == 3) {
		log = *(void (**)(const char *, ...))((u8 *)ctx + 8);
		log("h322d_bpp_process: cnn poll timeout!\n");
		ret = -1;
	} else {
		log = *(void (**)(const char *, ...))((u8 *)ctx + 8);
		log("h322d_bpp_process: ak_FunBPPStatus return error(flag_bpp_state=%d)\n",
		    flag_bpp_state);
		ret = -1;
	}

out_free_all:
	free_fn = *(void (**)(void *))((u8 *)ctx + 0x10);
	free_fn(reg_value_all);
out_free_dma:
	dma_free = *(void (**)(void *))((u8 *)ctx + 0x20);
	dma_free(instruction_buf);
	if (response_buf)
		dma_free(response_buf);
	return ret;
out_free_instruction:
	dma_free = *(void (**)(void *))((u8 *)ctx + 0x20);
	dma_free(instruction_buf);
	return ret;
}

int h322d_bpp_process_test(void *ctx, int group, u32 arg3, u32 arg4)
{
	u32 regs[6];
	u32 vals[6];
	int status;
	void (*log)(const char *, ...);
	void (*write_regs)(u32 *regs, u32 *vals, int count);
	int (*bpp_status)(int timeout);

	regs[0] = 0x21310160;
	regs[1] = 0x21310164;
	regs[2] = 0x21310170;
	regs[3] = 0x21310174;
	regs[4] = 0x21310124;
	regs[5] = 0x21310140;
	vals[0] = arg3;
	vals[1] = group * 0x700000;
	vals[2] = arg4;
	vals[3] = group << 19;
	vals[4] = 2;
	vals[5] = 1;

	write_regs = *(void (**)(u32 *, u32 *, int))((u8 *)ctx + 0x18);
	write_regs(regs, vals, 6);

	bpp_status = *(int (**)(int))((u8 *)ctx + 0x4c);
	status = bpp_status(0x46);
	if (status == 1) {
		log = *(void (**)(const char *, ...))((u8 *)ctx + 8);
		log("h322d_bpp_process: ak_FunBPPStatus timeout!\n");
		return -1;
	}
	if (status == 2)
		return 0;

	log = *(void (**)(const char *, ...))((u8 *)ctx + 8);
	if (status != 3) {
		log("h322d_bpp_process: ak_FunBPPStatus return error(flag_bpp_state=%d)\n",
		    status);
		return -1;
	}
	log("h322d_bpp_process: cnn poll timeout!\n");
	return -1;
}

int h322d_bpp_process_test_2(void *handle, u32 arg1, u32 arg2, int arg3,
			     int arg4)
{
	u32 regs[6];
	u32 vals[6];
	int flag_bpp_state;
	void (*write_regs)(u32 *reg, u32 *val, int count);
	int (*bpp_status)(int timeout);
	void (*log)(const char *msg);

	regs[0] = 0x21310160;
	regs[1] = 0x21310164;
	regs[2] = 0x21310170;
	regs[3] = 0x21310174;
	regs[4] = 0x21310124;
	regs[5] = 0x21310140;
	vals[0] = arg1;
	vals[1] = arg3 << 16;
	vals[2] = arg2;
	vals[3] = arg4 << 16;
	vals[4] = 2;
	vals[5] = 1;

	write_regs = *(void (**)(u32 *, u32 *, int))((u8 *)handle + 0x18);
	write_regs(regs, vals, 6);

	bpp_status = *(int (**)(int))((u8 *)handle + 0x4c);
	flag_bpp_state = bpp_status(0x46);
	log = *(void (**)(const char *))((u8 *)handle + 8);
	if (flag_bpp_state == 1) {
		log("h322d_bpp_process_test_2: ak_FunBPPStatus timeout!\n");
		return -1;
	}
	if (flag_bpp_state == 2)
		return 0;
	if (flag_bpp_state != 3) {
		/* stock: format expects flag_bpp_state, but it is not passed */
		log("h322d_bpp_process_test_2: ak_FunBPPStatus return error(flag_bpp_state=%d)\n");
		return -1;
	}
	log("h322d_bpp_process_test_2: cnn poll timeout!\n");
	return -1;
}

/*
 * op is 16 words. layer is the 0x94-byte block the callers memcpy
 * into the outgoing argument area; blob_table sits immediately after it.
 * ctx+0x50 is the DM-status callback (timeout, regs, vals, count).
 */
int h322d_dm_resize_w_test2(void *ctx,
			    u32 op0, u32 op1, u32 op2, u32 op3,
			    u32 op4, u32 op5, u32 op6, u32 op7,
			    u32 op8, u32 op9, u32 op10, u32 op11,
			    u32 op12, u32 op13, u32 op14, u32 op15,
			    u32 layer0, u32 layer1, u32 layer2, u32 layer3,
			    u32 layer4, u32 layer5, u32 layer6, u32 layer7,
			    u32 layer8, u32 layer9, u32 layer10, u32 layer11,
			    u32 layer12, u32 layer13, u32 layer14, u32 layer15,
			    u32 layer16, u32 layer17, u32 layer18, u32 layer19,
			    u32 layer20, u32 layer21, u32 layer22, u32 layer23,
			    u32 layer24, u32 layer25, u32 layer26, u32 layer27,
			    u32 layer28, u32 layer29, u32 layer30, u32 layer31,
			    u32 layer32, u32 layer33, u32 layer34, u32 layer35,
			    u32 layer36, u8 *blob_table)
{
	u32 op[16];
	u32 layer[37];
	u32 regs[8];
	u32 vals[8];
	u8 *blob;
	u32 size;
	u32 stat;
	int (*dm_status)(int, u32 *, u32 *, int);
	u32 (*read_reg)(u32);
	void (*printfn)(const char *, ...);
	void (*write_reg_array)(u32 *, u32 *, int);

	op[0] = op0;
	op[1] = op1;
	op[2] = op2;
	op[3] = op3;
	op[4] = op4;
	op[5] = op5;
	op[6] = op6;
	op[7] = op7;
	op[8] = op8;
	op[9] = op9;
	op[10] = op10;
	op[11] = op11;
	op[12] = op12;
	op[13] = op13;
	op[14] = op14;
	op[15] = op15;
	layer[0] = layer0;
	layer[1] = layer1;
	layer[2] = layer2;
	layer[3] = layer3;
	layer[4] = layer4;
	layer[5] = layer5;
	layer[6] = layer6;
	layer[7] = layer7;
	layer[8] = layer8;
	layer[9] = layer9;
	layer[10] = layer10;
	layer[11] = layer11;
	layer[12] = layer12;
	layer[13] = layer13;
	layer[14] = layer14;
	layer[15] = layer15;
	layer[16] = layer16;
	layer[17] = layer17;
	layer[18] = layer18;
	layer[19] = layer19;
	layer[20] = layer20;
	layer[21] = layer21;
	layer[22] = layer22;
	layer[23] = layer23;
	layer[24] = layer24;
	layer[25] = layer25;
	layer[26] = layer26;
	layer[27] = layer27;
	layer[28] = layer28;
	layer[29] = layer29;
	layer[30] = layer30;
	layer[31] = layer31;
	layer[32] = layer32;
	layer[33] = layer33;
	layer[34] = layer34;
	layer[35] = layer35;
	layer[36] = layer36;

	blob = blob_table + *(s16 *)&op[2] * 16;
	size = *(u16 *)(blob + 6) * *(u16 *)(blob + 4) * *(u16 *)(blob + 2);

	regs[0] = 0x21120034;
	regs[1] = 0x21120034;
	regs[2] = 0x21120034;
	regs[3] = 0x21120034;
	regs[4] = 0x21120034;
	regs[5] = 0x21120034;
	regs[6] = 0x2112003c;
	regs[7] = 0x21120030;
	vals[0] = 0x24;
	vals[1] = *(u32 *)((u8 *)layer + 0x74);
	vals[2] = 0;
	vals[3] = size;
	vals[4] = *(u32 *)((u8 *)layer + 0x34);
	vals[5] = 0;
	vals[6] = 2;
	vals[7] = 1;

	dm_status = *(int (**)(int, u32 *, u32 *, int))((u8 *)ctx + 0x50);
	if (dm_status(3, regs, vals, 8) == 1)
		return 0;

	read_reg = *(u32 (**)(u32))((u8 *)ctx + 0x14);
	stat = read_reg(0x21120038);
	printfn = *(void (**)(const char *, ...))((u8 *)ctx + 8);
	printfn("h322ls_dm_resize_w_test2: ak_FunDMStatus return overtime!\n");
	printfn("h322ls_dm_resize_w_test2: (DM_INT_REG)=0x%08x\n", stat);
	regs[0] = 0x21120038;
	vals[0] = 0xf;
	write_reg_array = *(void (**)(u32 *, u32 *, int))((u8 *)ctx + 0x18);
	write_reg_array(regs, vals, 1);
	return -1;
}

/*
 * frame_blobs and model_input_blobs are blob vectors: blob_cnt at +0,
 * then 0x28-byte blobs. Blob +0 VirAddr, +4 PhyAddr, +8 size, +0xc w,
 * +0x10 h, +0x14 c, +0x24 memory_type (1 = copy).
 * handle +0x4c/+0x50/+0x54 are input_w/h/c; +0x88 is the cache object.
 */
int nne_pre_process(void *ctx, void *handle, void *frame_blobs,
		    void *model_input_blobs)
{
	void (*log)(const char *);
	void (*cache_op)(u32, u32, u32);
	u8 *cache;
	u8 *frame_blob;
	u8 *model_blob;
	u8 *info;
	u32 blob_cnt;
	u32 input_w;
	u32 input_h;
	u32 input_c;
	u32 i;
	u32 j;
	u32 slot;
	u32 layer;
	u32 vir;
	u32 phy;
	u32 size;

	log = *(void (**)(const char *))((u8 *)ctx + 8);
	if (frame_blobs == NULL || model_input_blobs == NULL) {
		log("nne_pre_process: ((frame_blobs == NULL) || (model_input_blobs==NULL))\n");
		return -6;
	}

	blob_cnt = *(u32 *)frame_blobs;
	if (blob_cnt != *(u32 *)model_input_blobs) {
		log("nne_pre_process: (frame_blobs->blob_cnt != model_input_blobs->blob_cnt).\n");
		return -8;
	}

	input_w = *(u32 *)((u8 *)handle + 0x4c);
	input_h = *(u32 *)((u8 *)handle + 0x50);
	input_c = *(u32 *)((u8 *)handle + 0x54);

	for (i = 0; i < blob_cnt; i++) {
		frame_blob = (u8 *)frame_blobs + 4 + i * 0x28;
		model_blob = (u8 *)model_input_blobs + 4 + i * 0x28;
		if (input_w != *(u32 *)(frame_blob + 0xc)) {
			log("nne_pre_process: w != input_cfg.input_w.\n");
			return -8;
		}
		if (input_h != *(u32 *)(frame_blob + 0x10)) {
			log("nne_pre_process: h != input_cfg.input_h.\n");
			return -8;
		}
		if (input_c != *(u32 *)(frame_blob + 0x14)) {
			log("nne_pre_process: c != input_cfg.input_c.\n");
			return -8;
		}
		size = *(u32 *)(frame_blob + 8);
		if (size != input_w * input_h * input_c) {
			log("nne_pre_process: size != (w*h*c).\n");
			return -8;
		}
		vir = *(u32 *)frame_blob;
		if (vir == 0) {
			log("nne_pre_process: VirAddr == NULL.\n");
			return -8;
		}
		phy = *(u32 *)(frame_blob + 4);
		if (*(u32 *)(frame_blob + 0x24) == 1) {
			cache = *(u8 **)((u8 *)handle + 0x88);
			cache_op = *(void (**)(u32, u32, u32))((u8 *)ctx + 0x30);
			cache_op(*(u32 *)cache, *(u32 *)(cache + 8),
				 *(u32 *)(cache + 0xc));
			memcpy(*(void **)model_blob, (void *)vir, size);
			cache = *(u8 **)((u8 *)handle + 0x88);
			cache_op = *(void (**)(u32, u32, u32))((u8 *)ctx + 0x34);
			cache_op(*(u32 *)cache, *(u32 *)(cache + 8),
				 *(u32 *)(cache + 0xc));
		} else {
			for (j = 0; (int)j < *(int *)((u8 *)handle + 0x484); j++) {
				slot = *(u32 *)(*(u8 **)((u8 *)handle + 0x48c) + j * 4);
				layer = *(u32 *)(*(u8 **)((u8 *)handle + 0x488) + j * 4);
				info = *(u8 **)((u8 *)handle + 0xb8) + layer * 0x94;
				*(u32 *)(info + slot * 4 + 0x34) = phy;
				*(u32 *)(info + slot * 4 + 0x14) = vir;
			}
			*(u32 *)(model_blob + 4) = phy;
			*(u32 *)model_blob = vir;
		}
	}
	return 0;
}

/*
 * frame_blobs and model_input_blobs are blob vectors: blob_cnt at +0,
 * then 0x28-byte blobs. Blob +0 VirAddr, +4 PhyAddr, +8 size, +0xc w,
 * +0x10 h, +0x14 c, +0x24 memory_type (1 = copy).
 * handle +0x4c/+0x50/+0x54 are input_w/h/c; +0x88 is the cache object.
 * On the no-copy path, +0x4b0/+0x4ac hold the new/old PhyAddr and each
 * flagged 0x28-byte entry at +0x4a0 has its +8 field relocated.
 */
int nne_pre_process_ForInterrupt(void *ctx, void *handle, void *frame_blobs,
				 void *model_input_blobs)
{
	void (*log)(const char *);
	void (*cache_op)(u32, u32, u32);
	u8 *cache;
	u8 *frame_blob;
	u8 *model_blob;
	u8 *info;
	u8 *entry;
	u32 blob_cnt;
	u32 input_w;
	u32 input_h;
	u32 input_c;
	u32 i;
	u32 j;
	u32 slot;
	u32 layer;
	u32 vir;
	u32 phy;
	u32 size;
	int delta;

	log = *(void (**)(const char *))((u8 *)ctx + 8);
	if (frame_blobs == NULL || model_input_blobs == NULL) {
		log("nne_pre_process: ((frame_blobs == NULL) || (model_input_blobs==NULL))\n");
		return -6;
	}

	blob_cnt = *(u32 *)frame_blobs;
	if (blob_cnt != *(u32 *)model_input_blobs) {
		log("nne_pre_process: (frame_blobs->blob_cnt != model_input_blobs->blob_cnt).\n");
		return -8;
	}

	input_w = *(u32 *)((u8 *)handle + 0x4c);
	input_h = *(u32 *)((u8 *)handle + 0x50);
	input_c = *(u32 *)((u8 *)handle + 0x54);

	for (i = 0; i < blob_cnt; i++) {
		frame_blob = (u8 *)frame_blobs + 4 + i * 0x28;
		model_blob = (u8 *)model_input_blobs + 4 + i * 0x28;
		if (input_w != *(u32 *)(frame_blob + 0xc)) {
			log("nne_pre_process: w != input_cfg.input_w.\n");
			return -8;
		}
		if (input_h != *(u32 *)(frame_blob + 0x10)) {
			log("nne_pre_process: h != input_cfg.input_h.\n");
			return -8;
		}
		if (input_c != *(u32 *)(frame_blob + 0x14)) {
			log("nne_pre_process: c != input_cfg.input_c.\n");
			return -8;
		}
		size = *(u32 *)(frame_blob + 8);
		if (size != input_w * input_h * input_c) {
			log("nne_pre_process: size != (w*h*c).\n");
			return -8;
		}
		vir = *(u32 *)frame_blob;
		if (vir == 0) {
			log("nne_pre_process: VirAddr == NULL.\n");
			return -8;
		}
		phy = *(u32 *)(frame_blob + 4);
		if (*(u32 *)(frame_blob + 0x24) == 1) {
			cache = *(u8 **)((u8 *)handle + 0x88);
			cache_op = *(void (**)(u32, u32, u32))((u8 *)ctx + 0x30);
			cache_op(*(u32 *)cache, *(u32 *)(cache + 8),
				 *(u32 *)(cache + 0xc));
			memcpy(*(void **)model_blob, (void *)vir, size);
			cache = *(u8 **)((u8 *)handle + 0x88);
			cache_op = *(void (**)(u32, u32, u32))((u8 *)ctx + 0x34);
			cache_op(*(u32 *)cache, *(u32 *)(cache + 8),
				 *(u32 *)(cache + 0xc));
		} else {
			for (j = 0; (int)j < *(int *)((u8 *)handle + 0x484); j++) {
				slot = *(u32 *)(*(u8 **)((u8 *)handle + 0x48c) + j * 4);
				layer = *(u32 *)(*(u8 **)((u8 *)handle + 0x488) + j * 4);
				info = *(u8 **)((u8 *)handle + 0xb8) + layer * 0x94;
				*(u32 *)(info + slot * 4 + 0x34) = phy;
				*(u32 *)(info + slot * 4 + 0x14) = vir;
			}
			*(u32 *)(model_blob + 4) = phy;
			*(u32 *)model_blob = vir;
			*(u32 *)((u8 *)handle + 0x4b0) = phy;
			for (j = 0; j < *(u32 *)((u8 *)handle + 0x4a8); j++) {
				if (*(*(u8 **)((u8 *)handle + 0x4a4) + j) == 1) {
					entry = *(u8 **)((u8 *)handle + 0x4a0) + j * 0x28;
					delta = *(int *)((u8 *)handle + 0x4b0) -
						*(int *)((u8 *)handle + 0x4ac);
					*(int *)(entry + 8) += delta;
				}
			}
			*(u32 *)((u8 *)handle + 0x4ac) =
				*(u32 *)((u8 *)handle + 0x4b0);
		}
	}
	return 0;
}

/*
 * frame_blobs and model_input_blobs are blob vectors: blob_cnt at +0,
 * then 0x28-byte blobs. Blob +0 VirAddr, +4 PhyAddr, +8 size, +0xc w,
 * +0x10 h, +0x14 c, +0x24 memory_type (1 = copy).
 * handle +0x4c/+0x50/+0x54 are input_w/h/c; +0x88 is the cache object.
 * On the no-copy path, walk the list at +0x4c8: node +0 cache object,
 * +0x10 count, +0x18 next. Each 0x70-byte record has a relocatable +0x20.
 */
int nne_pre_process_ForBPP(void *ctx, void *handle, void *frame_blobs,
			   void *model_input_blobs)
{
	void (*log)(const char *);
	void (*cache_op)(u32, u32, u32);
	u8 *cache;
	u8 *frame_blob;
	u8 *model_blob;
	u8 *info;
	u8 *node;
	u8 *rec;
	u32 blob_cnt;
	u32 input_w;
	u32 input_h;
	u32 input_c;
	u32 i;
	u32 j;
	u32 k;
	u32 slot;
	u32 layer;
	u32 vir;
	u32 phy;
	u32 size;
	u32 flag_off;
	u16 count;
	int delta;

	log = *(void (**)(const char *))((u8 *)ctx + 8);
	if (frame_blobs == NULL || model_input_blobs == NULL) {
		log("nne_pre_process: ((frame_blobs == NULL) || (model_input_blobs==NULL))\n");
		return -6;
	}

	blob_cnt = *(u32 *)frame_blobs;
	if (blob_cnt != *(u32 *)model_input_blobs) {
		log("nne_pre_process: (frame_blobs->blob_cnt != model_input_blobs->blob_cnt).\n");
		return -8;
	}

	input_w = *(u32 *)((u8 *)handle + 0x4c);
	input_h = *(u32 *)((u8 *)handle + 0x50);
	input_c = *(u32 *)((u8 *)handle + 0x54);

	for (i = 0; i < blob_cnt; i++) {
		frame_blob = (u8 *)frame_blobs + 4 + i * 0x28;
		model_blob = (u8 *)model_input_blobs + 4 + i * 0x28;
		if (input_w != *(u32 *)(frame_blob + 0xc)) {
			log("nne_pre_process: w != input_cfg.input_w.\n");
			return -8;
		}
		if (input_h != *(u32 *)(frame_blob + 0x10)) {
			log("nne_pre_process: h != input_cfg.input_h.\n");
			return -8;
		}
		if (input_c != *(u32 *)(frame_blob + 0x14)) {
			log("nne_pre_process: c != input_cfg.input_c.\n");
			return -8;
		}
		size = *(u32 *)(frame_blob + 8);
		if (size != input_w * input_h * input_c) {
			log("nne_pre_process: size != (w*h*c).\n");
			return -8;
		}
		vir = *(u32 *)frame_blob;
		if (vir == 0) {
			log("nne_pre_process: VirAddr == NULL.\n");
			return -8;
		}
		phy = *(u32 *)(frame_blob + 4);
		if (*(u32 *)(frame_blob + 0x24) == 1) {
			cache = *(u8 **)((u8 *)handle + 0x88);
			cache_op = *(void (**)(u32, u32, u32))((u8 *)ctx + 0x30);
			cache_op(*(u32 *)cache, *(u32 *)(cache + 8),
				 *(u32 *)(cache + 0xc));
			memcpy(*(void **)model_blob, (void *)vir, size);
			cache = *(u8 **)((u8 *)handle + 0x88);
			cache_op = *(void (**)(u32, u32, u32))((u8 *)ctx + 0x34);
			cache_op(*(u32 *)cache, *(u32 *)(cache + 8),
				 *(u32 *)(cache + 0xc));
		} else {
			for (j = 0; (int)j < *(int *)((u8 *)handle + 0x484); j++) {
				slot = *(u32 *)(*(u8 **)((u8 *)handle + 0x48c) + j * 4);
				layer = *(u32 *)(*(u8 **)((u8 *)handle + 0x488) + j * 4);
				info = *(u8 **)((u8 *)handle + 0xb8) + layer * 0x94;
				*(u32 *)(info + slot * 4 + 0x34) = phy;
				*(u32 *)(info + slot * 4 + 0x14) = vir;
			}
			*(u32 *)(model_blob + 4) = phy;
			*(u32 *)model_blob = vir;
			*(u32 *)((u8 *)handle + 0x4b0) = phy;
			flag_off = 0;
			node = *(u8 **)((u8 *)handle + 0x4c8);
			while (node != NULL) {
				cache = *(u8 **)node;
				cache_op = *(void (**)(u32, u32, u32))((u8 *)ctx + 0x30);
				cache_op(*(u32 *)cache, *(u32 *)(cache + 8),
					 *(u32 *)(cache + 0xc));
				count = *(u16 *)(node + 0x10);
				rec = *(u8 **)cache;
				for (k = 0; (int)k < (int)count; k++) {
					if (*(*(u8 **)((u8 *)handle + 0x4a4) +
					      k + flag_off) == 1) {
						delta = *(int *)((u8 *)handle + 0x4b0) -
							*(int *)((u8 *)handle + 0x4ac);
						*(int *)(rec + 0x20) += delta;
					}
					rec += 0x70;
				}
				cache = *(u8 **)node;
				cache_op = *(void (**)(u32, u32, u32))((u8 *)ctx + 0x34);
				cache_op(*(u32 *)cache, *(u32 *)(cache + 8),
					 *(u32 *)(cache + 0xc));
				flag_off = (flag_off + count) & 0xffff;
				node = *(u8 **)(node + 0x18);
			}
			*(u32 *)((u8 *)handle + 0x4ac) =
				*(u32 *)((u8 *)handle + 0x4b0);
		}
	}
	return 0;
}

int nne_set_layer_info_ext_all(void *ctx, void *ch)
{
	u8 *handle;
	u8 *op;
	u8 *info;
	u32 i;
	u32 j;
	u32 count;
	u16 n_in;
	u16 n_out;
	s16 blob_idx;
	s16 flag;

	if (ctx == NULL)
		return -6;
	handle = ch;
	if (*(void **)ctx != ctx || handle == NULL || *(void **)handle != handle)
		return -6;

	count = *(u32 *)(handle + 0x40);
	memset(*(void **)(handle + 0xb8), 0, count * 0x94);

	for (i = 0; i < count; i++) {
		op = *(u8 **)(handle + 0x7c) + i * 0x40;
		flag = *(s16 *)(op + 2);
		n_in = *(u16 *)(op + 4);
		n_out = *(u16 *)(op + 6);
		blob_idx = *(s16 *)(op + 8);
		info = *(u8 **)(handle + 0xb8) + i * 0x94;

		for (j = 0; (int)j < (int)n_in; j++) {
			*(u32 *)(info + 0x14 + j * 4) =
				*(u32 *)(*(u8 **)(handle + 0x9c) + (j + i * 8) * 4);
			*(u32 *)(info + 0x34 + j * 4) =
				*(u32 *)(*(u8 **)(handle + 0x94) + (j + i * 8) * 4);
		}
		for (j = 0; (int)j < (int)n_out; j++) {
			*(u32 *)(info + 0x54 + j * 4) =
				*(u32 *)(*(u8 **)(handle + 0xa0) + (j + i * 8) * 4);
			*(u32 *)(info + 0x74 + j * 4) =
				*(u32 *)(*(u8 **)(handle + 0x98) + (j + i * 8) * 4);
		}

		*(u32 *)(info + 8) = *(u32 *)(*(u8 **)(handle + 0xa8) + i * 4);
		*(u32 *)(info + 4) = *(u32 *)(*(u8 **)(handle + 0xb0) + i * 4);
		*(u32 *)(info + 0x10) = *(u32 *)(*(u8 **)(handle + 0xac) + i * 4);
		*(u32 *)(info + 0xc) = *(u32 *)(*(u8 **)(handle + 0xb4) + i * 4);

		if (flag == 0) {
			flag = *(s16 *)(*(u8 **)(handle + 0x78) + blob_idx * 16 + 10);
			info[0] = 0;
			if (flag == 1)
				info[1] = 1;
			else
				info[1] = 0;
		} else {
			info[0] = 0;
			info[1] = 0;
		}
	}
	return 0;
}

/*
 * handle +8 is the log callback. net_handle: +0x38 buffer count, +0x3c blob
 * count, +0x40 layer count, +0x78 blob table (0x10 bytes each), +0x7c op table
 * (0x40 bytes each). Op: +0 index, +2 type, +4 input count, +6 output count,
 * +8 input blob indices, +0x18 output blob indices (s16), +0x28 on: operator
 * parameters, laid out per type.
 *
 * Stock works on a 0x40-byte stack copy of the op; nothing changes the table
 * in between, so this reads the table directly.
 *
 * Uncertain: the parameter names of the pooling op follow from how the output
 * size is computed. ceil_mode has no name in the binary. The binary does not
 * say which side each padding op word belongs to.
 *
 * Suspected vendor bugs, kept as they are:
 * - a convolution padding error is logged but does not fail the check;
 * - the concat_w shift error logs the concat_c message;
 * - the blob table is read before the blob index is range checked;
 * - strides of a pooling op are not checked for zero before the division.
 */
int nne_check_user_input_info(void *handle, void *net_handle)
{
	u8 *net = net_handle;
	void (*log)(const char *, ...);
	u8 *blobs;
	u8 *op;
	u8 *in0;
	u8 *in1;
	u8 *out0;
	u8 *out1;
	u8 *blob;
	s16 *in_idx;
	s16 *out_idx;
	int buffer_num;
	int blob_num;
	u32 type;
	u32 input_num;
	u32 output_num;
	u32 sum;
	u32 buf;
	u32 i;
	int idx;
	int j;

	if (handle == NULL)
		return -6;
	if (*(void **)handle != handle || net == NULL || *(void **)net != net)
		return -6;

	log = *(void (**)(const char *, ...))((u8 *)handle + 8);
	buffer_num = *(int *)(net + 0x38);
	blob_num = *(int *)(net + 0x3c);

	for (i = 0; i < *(u32 *)(net + 0x40); i++) {
		op = *(u8 **)(net + 0x7c) + i * 0x40;
		type = *(u16 *)(op + 2);
		input_num = *(u16 *)(op + 4);
		output_num = *(u16 *)(op + 6);
		in_idx = (s16 *)(op + 8);
		out_idx = (s16 *)(op + 0x18);

		if (*(u16 *)op != i) {
			log("nne_check_user_input_info error: layer_idx\n");
			return -8;
		}

		/* number of inputs */
		switch (type) {
		case 1:
			if (input_num != 0) {
				log("Error!\t[layer_line_%d]\top_type=%d\tinput_num=%d\tSupport:0\n",
				    i, type, input_num);
				return -8;
			}
			break;
		case 5:
		case 6:
		case 14:
			if (input_num != 2) {
				log("Error!\t[layer_line_%d]\top_type=%d\tinput_num=%d\tSupport:2\n",
				    i, type, input_num);
				return -8;
			}
			break;
		case 7:
		case 19:
		case 20:
		case 23:
			if (input_num < 2 || input_num > 8) {
				log("Error!\t[layer_line_%d]\top_type=%d\tinput_num=%d\tSupport:[2,%d]\n",
				    i, type, input_num, 8);
				return -8;
			}
			break;
		default:
			if (input_num != 1) {
				log("Error!\t[layer_line_%d]\top_type=%d\tinput_num=%d\tSupport:1\n",
				    i, type, input_num);
				return -8;
			}
			break;
		}

		/* number of outputs */
		switch (type) {
		case 5:
			if (output_num != 2) {
				log("Error!\t[layer_line_%d]\top_type=%d\toutput_num=%d\tSupport:2\n",
				    i, type, output_num);
				return -8;
			}
			break;
		case 14:
		case 16:
		case 17:
		case 18:
		case 22:
			if (output_num < 2 || output_num > 8) {
				log("Error!\t[layer_line_%d]\top_type=%d\toutput_num=%d\tSupport:[2,%d]\n",
				    i, type, output_num, 8);
				return -8;
			}
			break;
		default:
			if (output_num != 1) {
				log("Error!\t[layer_line_%d]\top_type=%d\toutput_num=%d\tSupport:1\n",
				    i, type, output_num);
				return -8;
			}
			break;
		}

		for (j = 0; j < (int)input_num; j++) {
			idx = in_idx[j];
			buf = BLOB_BUFFER(*(u8 **)(net + 0x78) + idx * 0x10);
			if (idx < 0 || (u32)idx >= *(u32 *)(net + 0x3c)) {
				log("Error!\t[layer_line_%d]\tinput_blob_idx[%d]=%d\tSupport:[0,%d]\n",
				    i, j, idx, *(u32 *)(net + 0x3c) - 1);
				return -8;
			}
			if (buf >= *(u32 *)(net + 0x38)) {
				log("Error!\t[layer_line_%d]\tinput_buffer_idx[%d]=%d\tSupport:[0,%d]\n",
				    i, j, buf, *(u32 *)(net + 0x38) - 1);
				return -8;
			}
		}
		for (j = 0; j < (int)output_num; j++) {
			idx = out_idx[j];
			buf = BLOB_BUFFER(*(u8 **)(net + 0x78) + idx * 0x10);
			if (idx < 0 || idx >= blob_num) {
				log("Error!\t[layer_line_%d]\toutput_blob_idx[%d]=%d\tSupport:[0,%d]\n",
				    i, j, idx, blob_num - 1);
				return -8;
			}
			if ((int)buf >= buffer_num) {
				log("Error!\t[layer_line_%d]\toutput_buffer_idx[%d]=%d\tSupport:[0,%d]\n",
				    i, j, buf, buffer_num - 1);
				return -8;
			}
		}

		if (type == 1)
			continue;

		blobs = *(u8 **)(net + 0x78);
		in0 = blobs + in_idx[0] * 0x10;
		out0 = blobs + out_idx[0] * 0x10;
		sum = 0;

		switch (type) {
		case 6:
			in1 = blobs + in_idx[1] * 0x10;
			if (BLOB_W(in0) != BLOB_W(in1) ||
			    BLOB_H(in0) != BLOB_H(in1) ||
			    BLOB_C(in0) != BLOB_C(in1)) {
				log("Error!\t[usr_info_%d]\top_type=NNE_OP_TYPE_Concat_Shuffle input_mat[0] and input_mat[1] have different size\n",
				    i);
				return -8;
			}
			if (BLOB_W(out0) != BLOB_W(in1) ||
			    BLOB_H(out0) != BLOB_H(in1) ||
			    BLOB_C(out0) != BLOB_C(in1) + BLOB_C(in0)) {
				log("Error!\t[usr_info_%d]\top_type=NNE_OP_TYPE_Concat_Shuffle output_mat[0] has wrong size\n",
				    i);
				return -8;
			}
			break;

		case 5:
			in1 = blobs + in_idx[1] * 0x10;
			out1 = blobs + out_idx[1] * 0x10;
			if (BLOB_W(in1) != BLOB_W(in0) ||
			    BLOB_H(in1) != BLOB_H(in0) ||
			    BLOB_C(in1) != BLOB_C(in0)) {
				log("Error!\t[usr_info_%d]\top_type=NNE_OP_TYPE_Concat_Shuffle_Split input_mat[0] and input_mat[1] have different size\n",
				    i);
				return -8;
			}
			if (BLOB_W(out1) != BLOB_W(out0) ||
			    BLOB_H(out1) != BLOB_H(out0) ||
			    BLOB_C(out1) != BLOB_C(out0)) {
				log("Error!\t[usr_info_%d]\top_type=NNE_OP_TYPE_Concat_Shuffle_Split output_mat[0] and output_mat[1] have different size\n",
				    i);
				return -8;
			}
			if (BLOB_W(out0) != BLOB_W(in0) ||
			    BLOB_H(out0) != BLOB_H(in0) ||
			    BLOB_C(out0) != BLOB_C(in0)) {
				log("Error!\t[usr_info_%d]\top_type=NNE_OP_TYPE_Concat_Shuffle_Split output_mat and output_mat have different size\n",
				    i);
				return -8;
			}
			break;

		case 7:
			for (j = 0; j != (int)input_num; j++) {
				blob = blobs + in_idx[j] * 0x10;
				if (BLOB_W(blob) != BLOB_W(out0) ||
				    BLOB_H(blob) != BLOB_H(out0)) {
					log("Error!\t[usr_info_%d]\top_type=NNE_OP_TYPE_Concat_C input_mats have different w/h\n",
					    i);
					return -8;
				}
				sum += BLOB_C(blob);
				if (BLOB_SHIFT(blob) != BLOB_SHIFT(in0)) {
					log("Error!\t[usr_info_%d]\top_type=NNE_OP_TYPE_Concat_C input_shift error.\n",
					    i);
					return -8;
				}
			}
			if (sum != BLOB_C(out0)) {
				log("Error!\t[usr_info_%d]\top_type=NNE_OP_TYPE_Concat_C input/output size error.\n",
				    i);
				return -8;
			}
			break;

		case 19:
			for (j = 0; j != (int)input_num; j++) {
				blob = blobs + in_idx[j] * 0x10;
				if (BLOB_W(blob) != BLOB_W(out0) ||
				    BLOB_C(blob) != BLOB_C(out0)) {
					log("Error!\t[usr_info_%d]\top_type=NNE_OP_TYPE_Concat_H input_mats have different w/c\n",
					    i);
					return -8;
				}
				sum += BLOB_H(blob);
				if (BLOB_SHIFT(blob) != BLOB_SHIFT(out0)) {
					log("Error!\t[usr_info_%d]\top_type=NNE_OP_TYPE_Concat_H input/output shift error.\n",
					    i);
					return -8;
				}
			}
			if (sum != BLOB_H(out0)) {
				log("Error!\t[usr_info_%d]\top_type=NNE_OP_TYPE_Concat_H input/output size error.\n",
				    i);
				return -8;
			}
			break;

		case 20:
		case 23:
			for (j = 0; j != (int)input_num; j++) {
				blob = blobs + in_idx[j] * 0x10;
				if (BLOB_C(blob) != BLOB_C(out0) ||
				    BLOB_H(blob) != BLOB_H(out0)) {
					log("Error!\t[usr_info_%d]\top_type=NNE_OP_TYPE_Concat_W input_mats have different h/c\n",
					    i);
					return -8;
				}
				sum += BLOB_W(blob);
				if (BLOB_SHIFT(blob) != BLOB_SHIFT(in0)) {
					log("Error!\t[usr_info_%d]\top_type=NNE_OP_TYPE_Concat_C input_shift error.\n",
					    i);
					return -8;
				}
			}
			if (sum != BLOB_W(out0)) {
				log("Error!\t[usr_info_%d]\top_type=NNE_OP_TYPE_Concat_W input/output size error.\n",
				    i);
				return -8;
			}
			break;

		case 8:
			if (BLOB_C(in0) != BLOB_C(out0) ||
			    BLOB_H(in0) != BLOB_H(out0) ||
			    BLOB_W(out0) != BLOB_W(in0) * 2) {
				log("Error!\t[usr_info_%d]\top_type=NNE_OP_TYPE_Resize_W input/output size error\n",
				    i);
				return -8;
			}
			break;

		case 9:
			if (BLOB_W(out0) != BLOB_W(in0) ||
			    BLOB_C(out0) != BLOB_C(in0) ||
			    BLOB_H(out0) != BLOB_H(in0) * 2) {
				log("Error!\t[usr_info_%d]\top_type=NNE_OP_TYPE_Resize_H input/output size error\n",
				    i);
				return -8;
			}
			if (BLOB_C(in0) == 0) {
				log("Error!\t[usr_info_%d]\top_type=NNE_OP_TYPE_Resize_H input_c=%d\n",
				    i, BLOB_C(in0));
				return -8;
			}
			if ((u16)(BLOB_W(in0) - 1) > 0x3ff) {
				log("Error!\t[usr_info_%d]\top_type=NNE_OP_TYPE_Resize_H input_w=%d\n",
				    i, BLOB_W(in0));
				return -8;
			}
			if ((u16)(BLOB_H(in0) - 1) > 0x7ff) {
				log("Error!\t[usr_info_%d]\top_type=NNE_OP_TYPE_Resize_H input_h=%d\n",
				    i, BLOB_H(in0));
				return -8;
			}
			break;

		case 4:
			if (BLOB_W(out0) != 1 || BLOB_H(out0) != 1 ||
			    (u32)BLOB_W(in0) * BLOB_H(in0) * BLOB_C(in0) != BLOB_C(out0)) {
				log("Error!\t[usr_info_%d]\top_type=NNE_OP_TYPE_Flatten\toutput_mat size error\n",
				    i);
				return -8;
			}
			break;

		case 2:
			if (BLOB_W(out0) != 1 || BLOB_H(out0) != 1 ||
			    BLOB_C(in0) != BLOB_C(out0)) {
				log("Error!\t[usr_info_%d]\top_type=NNE_OP_TYPE_Global_Pooling\toutput_mat size error\n",
				    i);
				return -8;
			}
			break;

		case 3: {
			int stride_w = *(u16 *)(op + 0x2c);
			int stride_h = *(u16 *)(op + 0x2e);
			int ceil_mode = *(op + 0x35);
			int span_w = BLOB_W(in0) - *(u16 *)(op + 0x28) +
				     *(op + 0x31) + *(op + 0x32);
			int span_h = BLOB_H(in0) - *(u16 *)(op + 0x2a) +
				     *(op + 0x33) + *(op + 0x34);
			int pool_out_w;
			int pool_out_h;

			if (ceil_mode && NNE_SREM(span_w, stride_w) != 0)
				pool_out_w = __aeabi_idiv(span_w, stride_w) + 2;
			else
				pool_out_w = __aeabi_idiv(span_w, stride_w) + 1;
			if (ceil_mode && NNE_SREM(span_h, stride_h) != 0)
				pool_out_h = __aeabi_idiv(span_h, stride_h) + 2;
			else
				pool_out_h = __aeabi_idiv(span_h, stride_h) + 1;

			if (pool_out_w != BLOB_W(out0) || pool_out_h != BLOB_H(out0) ||
			    BLOB_C(in0) != BLOB_C(out0)) {
				log("Error!\t[usr_info_%d]\top_type=NNE_OP_TYPE_Other_Pooling\tinput/output size error\n",
				    i);
				return -8;
			}
			break;
		}

		case 0: {
			u32 conv_mode = *(op + 0x28);
			int conv_kw = *(op + 0x29);
			u32 conv_kch = *(u16 *)(op + 0x2a);
			u32 conv_kn = *(u16 *)(op + 0x2c);
			int conv_stride = *(op + 0x34);
			u32 conv_pad_left = *(op + 0x35);
			u32 conv_pad_right = *(op + 0x36);
			u32 conv_pad_top = *(op + 0x37);
			u32 conv_pad_bottom = *(op + 0x38);
			u32 has_pool = *(op + 0x3a);
			u32 pool_mode = *(op + 0x3b);
			int pool_w = *(op + 0x3c);
			int pool_stride = *(op + 0x3d);
			u32 pool_right_pad = *(op + 0x3e);
			u32 pool_bottom_pad = *(op + 0x3f);
			u32 in_c = BLOB_C(in0);
			int conv_w_padded;
			int span_w;
			int span_h;
			int conv_out_w;
			int conv_out_h;
			int max_img_ch;

			if (has_pool > 1) {
				log("Error!\t[layer_line_%d]\thas_pool=%d\tSupport:[0,1]\n",
				    i, has_pool);
				return -8;
			}
			if (conv_mode - 1 > 1) {
				log("Error!\t[layer_line_%d]\tconv_mode=%d\tSupport:[1,2]\n",
				    i, conv_mode);
				return -8;
			}
			conv_w_padded = BLOB_W(in0) + conv_pad_left;
			if ((u32)(conv_w_padded - 1) > 0x3ff) {
				log("Error!\t[usr_info_%d]\tconv_w_padded=%d\n",
				    i, conv_w_padded);
				return -8;
			}
			span_w = conv_w_padded + conv_pad_right;
			if (span_w < conv_kw) {
				log("Error!\t[usr_info_%d]\tinput_w+conv_pad_left+conv_pad_right < conv_kw \n",
				    i);
				return -8;
			}
			if ((u16)(BLOB_H(in0) - 1) > 0x7ff) {
				log("Error!\t[usr_info_%d]\tinput_h=%d\n",
				    i, BLOB_H(in0));
				return -8;
			}
			span_h = BLOB_H(in0) + conv_pad_top + conv_pad_bottom;
			if (span_h < conv_kw) {
				log("Error!\t[usr_info_%d]\tinput_h+conv_pad_top+conv_pad_bottom < conv_kw \n",
				    i);
				return -8;
			}

			/* only used in mode 1, but stock always calls it */
			max_img_ch = get_max_img_ch_table1((u16)conv_w_padded);
			if (conv_mode == 1) {
				if (in_c == 0 || (int)in_c > max_img_ch) {
					log("Error!\t[usr_info_%d]\t(in_0.c < MIN_IMG_CH) || (in_0.c > max_img_ch)\n",
					    i);
					return -8;
				}
				if (in_c != conv_kch) {
					log("Error!\t[usr_info_%d]\t(conv_kch != in_0.c)\n",
					    i);
					return -8;
				}
			} else {
				if (in_c == 0) {
					log("Error!\t[usr_info_%d]\t(in_0.c < MIN_IMG_CH)\n",
					    i);
					return -8;
				}
				if (conv_kch != 1) {
					log("Error!\t[usr_info_%d]\tds_conv,conv_kch shold be 1\n",
					    i);
					return -8;
				}
			}
			if ((u32)(conv_kw - 1) > 2) {
				log("Error!\t[usr_info_%d]\tconv_kw shold between [1,3]\n",
				    i);
				return -8;
			}
			if (conv_kn == 0) {
				log("Error!\t[usr_info_%d]\tconv_kn shold >=1 \n",
				    i);
				return -8;
			}
			if (conv_kw == 1) {
				if (conv_pad_left != 0 || conv_stride != 1 ||
				    conv_pad_right != 0 || conv_pad_top != 0 ||
				    conv_pad_bottom != 0) {
					log("Error!\t[usr_info_%d]\tWhen kernel_w==1, please set conv_stride=1, covn_pad=0\n",
					    i);
					return -8;
				}
			} else {
				if ((u32)(conv_stride - 1) > 1) {
					log("Error!\t[usr_info_%d]\tconv_stride shold between [1,2]\n",
					    i);
					return -8;
				}
				if (conv_pad_left > 1) {
					log("Error!\t[usr_info_%d]\tconv_pad_left shold between [0,1]\n",
					    i);
					return -8;
				}
				if (conv_pad_right > 1) {
					log("Error!\t[usr_info_%d]\tconv_pad_right shold between [0,1]\n",
					    i);
					return -8;
				}
				if (conv_pad_top > 1) {
					log("Error!\t[usr_info_%d]\tconv_pad_top shold between [0,1]\n",
					    i);
					return -8;
				}
				if (conv_pad_bottom > 1) {
					log("Error!\t[usr_info_%d]\tconv_pad_bottom shold between [0,1]\n",
					    i);
					return -8;
				}
			}

			span_w -= conv_kw;
			span_h -= conv_kw;
			/* stock logs these two and carries on */
			if (span_w % conv_stride != 0)
				log("Error!\t[usr_info_%d]\tconv padding error\n", i);
			if (span_h % conv_stride != 0)
				log("Error!\t[usr_info_%d]\tconv padding error\n", i);
			conv_out_w = span_w / conv_stride + 1;
			conv_out_h = span_h / conv_stride + 1;

			if (has_pool == 1) {
				if (pool_mode > 1) {
					log("Error!\t[usr_info_%d]\tpool_mode shold between [0,1]\n",
					    i);
					return -8;
				}
				if ((u32)(pool_w - 2) > 1) {
					log("Error!\t[usr_info_%d]\tpool_w shold between [2,3]\n",
					    i);
					return -8;
				}
				if (conv_out_w < pool_w || conv_out_h < pool_w) {
					log("Error!\t[usr_info_%d]\tmin(conv_out_w,conv_out_h) shold >= pool_w.\n",
					    i);
					return -8;
				}
				/* the message says pool_w, the value is the stride */
				if ((u32)(pool_stride - 1) > 1) {
					log("Error!\t[usr_info_%d]\tpool_w shold between [1,2]\n",
					    i);
					return -8;
				}
				span_w = conv_out_w - pool_w + pool_right_pad;
				if (span_w % pool_stride != 0) {
					log("Error!\t[usr_info_%d]\tplease check pool_right_pad\n",
					    i);
					return -8;
				}
				span_h = conv_out_h - pool_w + pool_bottom_pad;
				if (span_h % pool_stride != 0) {
					log("Error!\t[usr_info_%d]\tplease check pool_bottom_pad\n",
					    i);
					return -8;
				}
				conv_out_h = span_h / pool_stride + 1;
				conv_out_w = span_w / pool_stride + 1;
			}
			if (conv_out_w != BLOB_W(out0) || conv_out_h != BLOB_H(out0) ||
			    conv_kn != BLOB_C(out0)) {
				log("Error!\t[usr_info_%d]\tplease check output size\n",
				    i);
				return -8;
			}
			break;
		}

		case 10:
			if ((u32)BLOB_W(in0) * BLOB_H(in0) * BLOB_C(in0) !=
			    (u32)BLOB_W(out0) * BLOB_H(out0) * BLOB_C(out0)) {
				log("Error!\t[usr_info_%d]\top_type=NNE_OP_TYPE_Reshape input/output size error\n",
				    i);
				return -8;
			}
			break;

		case 12:
			if (BLOB_W(in0) + *(u16 *)(op + 0x28) + *(u16 *)(op + 0x2a) !=
			    BLOB_W(out0) ||
			    BLOB_H(in0) + *(u16 *)(op + 0x2c) + *(u16 *)(op + 0x2e) !=
			    BLOB_H(out0) ||
			    BLOB_C(in0) + *(u16 *)(op + 0x30) + *(u16 *)(op + 0x32) !=
			    BLOB_C(out0)) {
				log("Error!\t[usr_info_%d]\top_type=NNE_OP_TYPE_Padding\toutput size error\n",
				    i);
				return -8;
			}
			break;

		case 14:
			in1 = blobs + in_idx[1] * 0x10;
			if (BLOB_H(in1) != BLOB_H(in0) ||
			    BLOB_W(in1) != BLOB_W(in0) ||
			    BLOB_C(in1) != BLOB_C(in0)) {
				log("Error!\t[usr_info_%d]\top_type=NNE_OP_TYPE_Build_Concat_Group input_mat[0] and input_mat[1] have different size\n",
				    i);
				return -8;
			}
			if (BLOB_SHIFT(in0) != BLOB_SHIFT(in1)) {
				log("Error!\t[usr_info_%d]\top_type=NNE_OP_TYPE_Build_Concat_Group input_mat[0] and input_mat[1] have different shift\n",
				    i);
				return -8;
			}
			for (j = 0; j != (int)output_num; j++) {
				blob = blobs + out_idx[j] * 0x10;
				if (BLOB_H(blob) != BLOB_H(in0) ||
				    BLOB_W(blob) != BLOB_W(in0)) {
					log("Error!\t[usr_info_%d]\top_type=NNE_OP_TYPE_Build_Concat_Group output size error.\n",
					    i);
					return -8;
				}
				sum += BLOB_C(blob);
				if (BLOB_SHIFT(blob) != BLOB_SHIFT(in0)) {
					log("Error!\t[usr_info_%d]\top_type=NNE_OP_TYPE_Build_Concat_Group output shift error.\n",
					    i);
					return -8;
				}
			}
			if (sum != BLOB_C(in0) * 2) {
				log("Error!\t[usr_info_%d]\top_type=NNE_OP_TYPE_Build_Concat_Group output size error\n",
				    i);
				return -8;
			}
			break;

		case 15: /* slice: no size check */
			break;

		case 16:
			for (j = 0; j != (int)output_num; j++) {
				blob = blobs + out_idx[j] * 0x10;
				if (BLOB_W(blob) != BLOB_W(in0) ||
				    BLOB_H(blob) != BLOB_H(in0)) {
					log("Error!\t[usr_info_%d]\top_type=NNE_OP_TYPE_Split_C output size error!\n",
					    i);
					return -8;
				}
				sum += BLOB_C(blob);
				if (BLOB_SHIFT(blob) != BLOB_SHIFT(in0)) {
					log("Error!\t[usr_info_%d]\top_type=NNE_OP_TYPE_Split_C output shift error!\n",
					    i);
					return -8;
				}
			}
			if (sum != BLOB_C(in0)) {
				log("Error!\t[usr_info_%d]\top_type=NNE_OP_TYPE_Split_C output size error!\n",
				    i);
				return -8;
			}
			break;

		case 17:
			for (j = 0; j != (int)output_num; j++) {
				blob = blobs + out_idx[j] * 0x10;
				if (BLOB_W(blob) != BLOB_W(in0) ||
				    BLOB_C(blob) != BLOB_C(in0)) {
					log("Error!\t[usr_info_%d]\top_type=NNE_OP_TYPE_Split_H output size error!\n",
					    i);
					return -8;
				}
				sum += BLOB_H(blob);
				if (BLOB_SHIFT(blob) != BLOB_SHIFT(in0)) {
					log("Error!\t[usr_info_%d]\top_type=NNE_OP_TYPE_Split_H output shift error!\n",
					    i);
					return -8;
				}
			}
			if (sum != BLOB_H(in0)) {
				log("Error!\t[usr_info_%d]\top_type=NNE_OP_TYPE_Split_H output size error!\n",
				    i);
				return -8;
			}
			break;

		case 18:
			for (j = 0; j != (int)output_num; j++) {
				blob = blobs + out_idx[j] * 0x10;
				if (BLOB_C(blob) != BLOB_C(in0) ||
				    BLOB_H(blob) != BLOB_H(in0)) {
					log("Error!\t[usr_info_%d]\top_type=NNE_OP_TYPE_Split_W output size error!\n",
					    i);
					return -8;
				}
				sum += BLOB_W(blob);
				if (BLOB_SHIFT(blob) != BLOB_SHIFT(in0)) {
					log("Error!\t[usr_info_%d]\top_type=NNE_OP_TYPE_Split_W output shift error!\n",
					    i);
					return -8;
				}
			}
			if (sum != BLOB_W(in0)) {
				log("Error!\t[usr_info_%d]\top_type=NNE_OP_TYPE_Split_W output size error!\n",
				    i);
				return -8;
			}
			break;

		case 22:
			for (j = 0; j != (int)output_num; j++) {
				blob = blobs + out_idx[j] * 0x10;
				if (BLOB_C(blob) != BLOB_C(in0) ||
				    BLOB_H(blob) != BLOB_H(in0)) {
					log("Error!\t[usr_info_%d]\top_type=NNE_OP_TYPE_Split_W_CPU output size error!\n",
					    i);
					return -8;
				}
				sum += BLOB_W(blob);
				if (BLOB_SHIFT(blob) != BLOB_SHIFT(in0)) {
					log("Error!\t[usr_info_%d]\top_type=NNE_OP_TYPE_Split_W_CPU output shift error!\n",
					    i);
					return -8;
				}
			}
			if (sum != BLOB_W(in0)) {
				log("Error!\t[usr_info_%d]\top_type=NNE_OP_TYPE_Split_W_CPU output size error!\n",
				    i);
				return -8;
			}
			break;

		case 21:
			if ((u32)BLOB_W(in0) * BLOB_H(in0) * BLOB_C(in0) !=
			    (u32)BLOB_W(out0) * BLOB_H(out0) * BLOB_C(out0)) {
				log("Error!\t[usr_info_%d]\top_type=NNE_OP_TYPE_Transpose input/output size error\n",
				    i);
				return -8;
			}
			break;

		default:
			log("Error!\t[usr_info_%d]\tUnsupported op_type\n",
			    i);
			return -8;
		}
	}
	return 0;
}

/*
 * op is 16 words. layer is the 0x94-byte block the callers memcpy
 * into the outgoing argument area; blob_table sits immediately after it.
 * Field offsets stay numeric: +0x14 source, +0x54 destination.
 * Blob +2/+4/+6 are W/H/C; +0xe is the shift. Tensors are stored HCW.
 * op[12] low byte selects average pooling when nonzero, otherwise max.
 */
int nne_fun_global_pool_int(void *ctx,
			    u32 op0, u32 op1, u32 op2, u32 op3,
			    u32 op4, u32 op5, u32 op6, u32 op7,
			    u32 op8, u32 op9, u32 op10, u32 op11,
			    u32 op12, u32 op13, u32 op14, u32 op15,
			    u32 layer0, u32 layer1, u32 layer2, u32 layer3,
			    u32 layer4, u32 layer5, u32 layer6, u32 layer7,
			    u32 layer8, u32 layer9, u32 layer10, u32 layer11,
			    u32 layer12, u32 layer13, u32 layer14, u32 layer15,
			    u32 layer16, u32 layer17, u32 layer18, u32 layer19,
			    u32 layer20, u32 layer21, u32 layer22, u32 layer23,
			    u32 layer24, u32 layer25, u32 layer26, u32 layer27,
			    u32 layer28, u32 layer29, u32 layer30, u32 layer31,
			    u32 layer32, u32 layer33, u32 layer34, u32 layer35,
			    u32 layer36, u8 *blob_table)
{
	u32 op[16];
	u32 layer[37];
	u8 *in_blob;
	u8 *out_blob;
	s8 *src;
	s8 *dst;
	s8 *src_c;
	s8 *src_h;
	s8 *row;
	u32 w;
	u32 h;
	u32 c;
	u32 iw;
	u32 ih;
	u32 ic;
	u32 area;
	s16 in_shift;
	s16 out_shift;
	s8 maxv;
	s8 val;
	int sum;
	int scaled;
	int rounded;

	op[0] = op0;
	op[1] = op1;
	op[2] = op2;
	op[3] = op3;
	op[4] = op4;
	op[5] = op5;
	op[6] = op6;
	op[7] = op7;
	op[8] = op8;
	op[9] = op9;
	op[10] = op10;
	op[11] = op11;
	op[12] = op12;
	op[13] = op13;
	op[14] = op14;
	op[15] = op15;
	layer[0] = layer0;
	layer[1] = layer1;
	layer[2] = layer2;
	layer[3] = layer3;
	layer[4] = layer4;
	layer[5] = layer5;
	layer[6] = layer6;
	layer[7] = layer7;
	layer[8] = layer8;
	layer[9] = layer9;
	layer[10] = layer10;
	layer[11] = layer11;
	layer[12] = layer12;
	layer[13] = layer13;
	layer[14] = layer14;
	layer[15] = layer15;
	layer[16] = layer16;
	layer[17] = layer17;
	layer[18] = layer18;
	layer[19] = layer19;
	layer[20] = layer20;
	layer[21] = layer21;
	layer[22] = layer22;
	layer[23] = layer23;
	layer[24] = layer24;
	layer[25] = layer25;
	layer[26] = layer26;
	layer[27] = layer27;
	layer[28] = layer28;
	layer[29] = layer29;
	layer[30] = layer30;
	layer[31] = layer31;
	layer[32] = layer32;
	layer[33] = layer33;
	layer[34] = layer34;
	layer[35] = layer35;
	layer[36] = layer36;

	in_blob = blob_table + *(s16 *)&op[2] * 16;
	out_blob = blob_table + *(s16 *)&op[6] * 16;
	iw = *(u16 *)(in_blob + 2);
	ih = *(u16 *)(in_blob + 4);
	ic = *(u16 *)(in_blob + 6);
	in_shift = *(s16 *)(in_blob + 0xe);
	out_shift = *(s16 *)(out_blob + 0xe);
	if (out_shift < in_shift) {
		(*(void (**)(const char *))((u8 *)ctx + 8))(
			"nne_fun_global_pool_int_opt:\t(out_shift < in_shift)\n");
		return -8;
	}

	src = *(s8 **)((u8 *)layer + 0x14);
	dst = *(s8 **)((u8 *)layer + 0x54);
	area = iw * ih;
	if ((u8)op[12] == 0) {
		if (in_shift != out_shift) {
			(*(void (**)(const char *))((u8 *)ctx + 8))(
				"nne_fun_global_pool_int_opt:\t(in_shift != out_shift)\n");
			return -8;
		}
		src_c = src;
		for (c = 0; (int)c < (int)ic; c++) {
			/*
			 * stock seeds the max from src[c * W * H], which is
			 * not the HCW channel start for c > 0.
			 */
			maxv = src[c * area];
			src_h = src_c;
			for (h = 0; (int)h < (int)ih; h++) {
				row = src_h;
				for (w = 0; (int)w < (int)iw; w++) {
					val = *row++;
					if (maxv < val)
						maxv = val;
				}
				src_h += iw * ic;
			}
			dst[c] = maxv;
			src_c += iw;
		}
	} else {
		src_c = src;
		for (c = 0; (int)c < (int)ic; c++) {
			sum = 0;
			src_h = src_c;
			for (h = 0; (int)h < (int)ih; h++) {
				row = src_h;
				for (w = 0; (int)w < (int)iw; w++)
					sum += *row++;
				src_h += iw * ic;
			}
			scaled = sum * (1 << (out_shift - in_shift));
			if (sum < 0)
				rounded = scaled * 2 - area;
			else
				rounded = area + scaled * 2;
			rounded = __aeabi_idiv(rounded, area * 2);
			if (rounded > 127)
				rounded = 127;
			else if (rounded < -128)
				rounded = -128;
			dst[c] = (s8)rounded;
			src_c += iw;
		}
	}
	return 0;
}

/*
 * op is 16 words. layer is the 0x94-byte block the callers memcpy
 * into the outgoing argument area; blob_table sits immediately after it.
 * Field offsets stay numeric: +0x14 source, +0x54 destination.
 * Blob +2/+4/+6 are W/H/C; +0xe is the shift. Tensors are stored HCW.
 * ctx +8 is the log callback, +0xc the allocator, +0x10 the free callback.
 *
 * op[10] is kernel W | H << 16, op[11] is stride W | H << 16. The bytes of
 * op[12] are the pool type (0 max, 1 average) and the left, right and top
 * padding; byte 0 of op[13] is the bottom padding.
 *
 * Uncertain: byte 2 of op[13] has no name in the binary. When it is nonzero,
 * average pooling also counts the zero padding, hence count_pad. W/H of the
 * kernel, stride and padding follow from which blob dimension they are used
 * with. A type above 1 takes the average shift check and then the max path.
 */
int nne_fun_other_pool_int(void *ctx,
			   u32 op0, u32 op1, u32 op2, u32 op3,
			   u32 op4, u32 op5, u32 op6, u32 op7,
			   u32 op8, u32 op9, u32 op10, u32 op11,
			   u32 op12, u32 op13, u32 op14, u32 op15,
			   u32 layer0, u32 layer1, u32 layer2, u32 layer3,
			   u32 layer4, u32 layer5, u32 layer6, u32 layer7,
			   u32 layer8, u32 layer9, u32 layer10, u32 layer11,
			   u32 layer12, u32 layer13, u32 layer14, u32 layer15,
			   u32 layer16, u32 layer17, u32 layer18, u32 layer19,
			   u32 layer20, u32 layer21, u32 layer22, u32 layer23,
			   u32 layer24, u32 layer25, u32 layer26, u32 layer27,
			   u32 layer28, u32 layer29, u32 layer30, u32 layer31,
			   u32 layer32, u32 layer33, u32 layer34, u32 layer35,
			   u32 layer36, u8 *blob_table)
{
	u32 op[16];
	u32 layer[37];
	u8 *in_blob;
	u8 *out_blob;
	s8 *src;
	s8 *dst;
	s8 *pmid;
	s8 *mid_row;
	s8 *row;
	void (*log)(const char *);
	void *(*alloc)(u32);
	void (*free_fn)(void *);
	u8 type;
	u8 count_pad;
	bool allocated;
	int iw, ih, c;
	int ow, oh;
	int kw, kh;
	int sw, sh;
	int left, right, top, bottom;
	int pw, ph;
	int in_shift, out_shift;
	int copy_w, copy_h;
	int mult;
	int check_cnt;
	int cnt;
	int sum;
	int val;
	int x, y, ic, kx, ky;
	s8 maxv = 0;

	op[0] = op0;
	op[1] = op1;
	op[2] = op2;
	op[3] = op3;
	op[4] = op4;
	op[5] = op5;
	op[6] = op6;
	op[7] = op7;
	op[8] = op8;
	op[9] = op9;
	op[10] = op10;
	op[11] = op11;
	op[12] = op12;
	op[13] = op13;
	op[14] = op14;
	op[15] = op15;
	layer[0] = layer0;
	layer[1] = layer1;
	layer[2] = layer2;
	layer[3] = layer3;
	layer[4] = layer4;
	layer[5] = layer5;
	layer[6] = layer6;
	layer[7] = layer7;
	layer[8] = layer8;
	layer[9] = layer9;
	layer[10] = layer10;
	layer[11] = layer11;
	layer[12] = layer12;
	layer[13] = layer13;
	layer[14] = layer14;
	layer[15] = layer15;
	layer[16] = layer16;
	layer[17] = layer17;
	layer[18] = layer18;
	layer[19] = layer19;
	layer[20] = layer20;
	layer[21] = layer21;
	layer[22] = layer22;
	layer[23] = layer23;
	layer[24] = layer24;
	layer[25] = layer25;
	layer[26] = layer26;
	layer[27] = layer27;
	layer[28] = layer28;
	layer[29] = layer29;
	layer[30] = layer30;
	layer[31] = layer31;
	layer[32] = layer32;
	layer[33] = layer33;
	layer[34] = layer34;
	layer[35] = layer35;
	layer[36] = layer36;

	in_blob = blob_table + *(s16 *)&op[2] * 16;
	out_blob = blob_table + *(s16 *)&op[6] * 16;
	iw = *(u16 *)(in_blob + 2);
	ih = *(u16 *)(in_blob + 4);
	c = *(u16 *)(in_blob + 6);
	ow = *(u16 *)(out_blob + 2);
	oh = *(u16 *)(out_blob + 4);
	kw = op[10] & 0xffff;
	kh = op[10] >> 16;
	sw = op[11] & 0xffff;
	sh = op[11] >> 16;
	type = op[12] & 0xff;
	left = (op[12] >> 8) & 0xff;
	right = (op[12] >> 16) & 0xff;
	top = op[12] >> 24;
	bottom = op[13] & 0xff;
	count_pad = (op[13] >> 16) & 0xff;
	in_shift = *(s16 *)(in_blob + 0xe);
	out_shift = *(s16 *)(out_blob + 0xe);
	log = *(void (**)(const char *))((u8 *)ctx + 8);

	/* padded input size that the output size implies */
	pw = kw + (ow - 1) * sw;
	ph = kh + (oh - 1) * sh;

	if (type == 0) {
		if (in_shift != out_shift) {
			log("nne_fun_other_pool_int error!\tNNE_POOL_TYPE_MAX:(in_shift != out_shift)\n");
			return -1;
		}
		mult = 1;
	} else {
		if (in_shift > out_shift) {
			log("nne_fun_other_pool_int error!\tNNE_POOL_TYPE_AVG:(in_shift > out_shift)\n");
			return -1;
		}
		mult = 1 << (out_shift - in_shift);
	}

	src = *(s8 **)((u8 *)layer + 0x14);
	dst = *(s8 **)((u8 *)layer + 0x54);
	pmid = src;
	allocated = false;
	if (iw != pw || ih != ph) {
		/* copy the input into a zero-filled buffer with the padding */
		alloc = *(void *(**)(u32))((u8 *)ctx + 0xc);
		pmid = alloc(pw * ph * c);
		if (pmid == NULL) {
			log("nne_fun_other_pool_int error!\t(pmid == NULL)\n");
			return -1;
		}
		memset(pmid, 0, pw * ph * c);
		copy_w = pw - left < iw ? pw - left : iw;
		copy_h = ph - top < ih ? ph - top : ih;
		for (y = 0; y < copy_h; y++) {
			row = pmid + (top + y) * pw * c + left;
			for (ic = 0; ic < c; ic++) {
				memcpy(row, src + ic * iw, copy_w);
				row += pw;
			}
			src += iw * c;
		}
		allocated = true;
	}

	if (type == 1) {
		check_cnt = 0;
		for (y = 0; y <= (oh - 1) * sh; y += sh) {
			for (ic = 0; ic < c; ic++) {
				mid_row = pmid + y * pw * c + ic * pw;
				for (x = 0; x <= (ow - 1) * sw; x += sw) {
					cnt = 0;
					sum = 0;
					row = mid_row;
					for (ky = y; ky - y < kh && ky < ph; ky++) {
						for (kx = x; kx - x < kw && kx < pw; kx++) {
							if (count_pad ||
							    (ky >= top && ky < ph - bottom &&
							     kx >= left && kx < pw - right)) {
								cnt++;
								sum += row[kx];
							}
						}
						row += pw * c;
					}
					if (cnt == 0)
						goto err_cnt;
					/* round to nearest, halves away from zero */
					if (sum < 0)
						val = sum * mult * 2 - cnt;
					else
						val = sum * mult * 2 + cnt;
					val /= cnt * 2;
					if (val > 127)
						val = 127;
					else if (val < -128)
						val = -128;
					*dst++ = val;
					check_cnt++;
				}
			}
		}
		if (check_cnt != ow * oh * c) {
			log("nne_fun_other_pool_int error!\t(check_cnt != (ow*oh*c))\n");
			goto err_free;
		}
	} else {
		/* stock makes no check_cnt test here and ignores count_pad */
		for (y = 0; y <= (oh - 1) * sh; y += sh) {
			for (ic = 0; ic < c; ic++) {
				mid_row = pmid + y * pw * c + ic * pw;
				for (x = 0; x <= (ow - 1) * sw; x += sw) {
					cnt = 0;
					row = mid_row;
					for (ky = y; ky - y < kh && ky < ph; ky++) {
						for (kx = x; kx - x < kw && kx < pw; kx++) {
							if (ky >= top && ky < ph - bottom &&
							    kx >= left && kx < pw - right) {
								if (cnt == 0 || row[kx] > maxv)
									maxv = row[kx];
								cnt++;
							}
						}
						row += pw * c;
					}
					if (cnt == 0)
						goto err_cnt;
					*dst++ = maxv;
				}
			}
		}
	}

	if (pmid != NULL && allocated) {
		free_fn = *(void (**)(void *))((u8 *)ctx + 0x10);
		free_fn(pmid);
	}
	return 0;

err_cnt:
	log("nne_fun_other_pool_int error!\t(cnt == 0)\n");
err_free:
	if (pmid != NULL && allocated) {
		free_fn = *(void (**)(void *))((u8 *)ctx + 0x10);
		free_fn(pmid);
	}
	return -1;
}

/*
 * op is 16 words. layer is the 0x94-byte block the callers memcpy
 * into the outgoing argument area; blob_table sits immediately after it.
 * Field offsets stay numeric: +0x14 source pointer, +0x54 destination.
 */
int nne_fun_padding_int(void *ctx,
			u32 op0, u32 op1, u32 op2, u32 op3,
			u32 op4, u32 op5, u32 op6, u32 op7,
			u32 op8, u32 op9, u32 op10, u32 op11,
			u32 op12, u32 op13, u32 op14, u32 op15,
			u32 layer0, u32 layer1, u32 layer2, u32 layer3,
			u32 layer4, u32 layer5, u32 layer6, u32 layer7,
			u32 layer8, u32 layer9, u32 layer10, u32 layer11,
			u32 layer12, u32 layer13, u32 layer14, u32 layer15,
			u32 layer16, u32 layer17, u32 layer18, u32 layer19,
			u32 layer20, u32 layer21, u32 layer22, u32 layer23,
			u32 layer24, u32 layer25, u32 layer26, u32 layer27,
			u32 layer28, u32 layer29, u32 layer30, u32 layer31,
			u32 layer32, u32 layer33, u32 layer34, u32 layer35,
			u32 layer36, u8 *blob_table)
{
	u32 op[16];
	u32 layer[37];
	u8 *in_blob;
	u8 *out_blob;
	u8 *src;
	u8 *dst;
	u16 iw;
	u16 ih;
	u16 ic;
	u16 ow;
	u16 oh;
	u16 oc;
	u16 left;
	u16 right;
	u16 top;
	u16 bottom;
	u16 c_begin;
	u16 c_end;
	int h;
	int c;
	void (*printfn)(const char *, ...);

	op[0] = op0;
	op[1] = op1;
	op[2] = op2;
	op[3] = op3;
	op[4] = op4;
	op[5] = op5;
	op[6] = op6;
	op[7] = op7;
	op[8] = op8;
	op[9] = op9;
	op[10] = op10;
	op[11] = op11;
	op[12] = op12;
	op[13] = op13;
	op[14] = op14;
	op[15] = op15;
	layer[0] = layer0;
	layer[1] = layer1;
	layer[2] = layer2;
	layer[3] = layer3;
	layer[4] = layer4;
	layer[5] = layer5;
	layer[6] = layer6;
	layer[7] = layer7;
	layer[8] = layer8;
	layer[9] = layer9;
	layer[10] = layer10;
	layer[11] = layer11;
	layer[12] = layer12;
	layer[13] = layer13;
	layer[14] = layer14;
	layer[15] = layer15;
	layer[16] = layer16;
	layer[17] = layer17;
	layer[18] = layer18;
	layer[19] = layer19;
	layer[20] = layer20;
	layer[21] = layer21;
	layer[22] = layer22;
	layer[23] = layer23;
	layer[24] = layer24;
	layer[25] = layer25;
	layer[26] = layer26;
	layer[27] = layer27;
	layer[28] = layer28;
	layer[29] = layer29;
	layer[30] = layer30;
	layer[31] = layer31;
	layer[32] = layer32;
	layer[33] = layer33;
	layer[34] = layer34;
	layer[35] = layer35;
	layer[36] = layer36;

	in_blob = blob_table + *(s16 *)&op[2] * 16;
	out_blob = blob_table + *(s16 *)&op[6] * 16;
	iw = *(u16 *)(in_blob + 2);
	ih = *(u16 *)(in_blob + 4);
	ic = *(u16 *)(in_blob + 6);
	ow = *(u16 *)(out_blob + 2);
	oh = *(u16 *)(out_blob + 4);
	oc = *(u16 *)(out_blob + 6);
	left = op[10] & 0xffff;
	right = op[10] >> 16;
	top = op[11] & 0xffff;
	bottom = op[11] >> 16;
	c_begin = op[12] & 0xffff;
	c_end = op[12] >> 16;

	printfn = *(void (**)(const char *, ...))((u8 *)ctx + 8);
	if (ow != iw + left + right ||
	    oh != ih + top + bottom ||
	    oc != ic + c_begin + c_end) {
		printfn("nne_fun_padding_int error!\t((iw + left + right != ow) || (ih + top + bottom != oh)||(ic+c_begin+c_end!=oc))\n");
		return -1;
	}
	if (*(s16 *)(in_blob + 0xe) != *(s16 *)(out_blob + 0xe)) {
		printfn("nne_fun_padding_int error!\t(in_shift != out_shift)\n");
		return -1;
	}

	dst = *(u8 **)((u8 *)layer + 0x54);
	src = *(u8 **)((u8 *)layer + 0x14);
	memset(dst, 0, oc * ow * oh);
	for (h = 0; h < ih; h++) {
		for (c = 0; c < ic; c++) {
			memcpy(dst + left + ow * (c_begin + c) + ow * oc * (top + h),
			       src + iw * c + iw * ic * h, iw);
		}
	}
	return 0;
}

/*
 * op is 16 words. layer is the 0x94-byte block the callers memcpy
 * into the outgoing argument area; blob_table sits immediately after it.
 * Field offsets stay numeric: +0x18/+0x1c sources, +0x54/+0x58 destinations.
 * Blob +2/+4/+6 are W/C/H. Both inputs and both outputs must share W/C/H,
 * and H must be even. Each output row is one row from input 0 then input 1;
 * output 0 takes the first H/2 rows, output 1 the rest.
 */
int nne_fun_concat_shuffle_split_int(void *ctx,
				     u32 op0, u32 op1, u32 op2, u32 op3,
				     u32 op4, u32 op5, u32 op6, u32 op7,
				     u32 op8, u32 op9, u32 op10, u32 op11,
				     u32 op12, u32 op13, u32 op14, u32 op15,
				     u32 layer0, u32 layer1, u32 layer2, u32 layer3,
				     u32 layer4, u32 layer5, u32 layer6, u32 layer7,
				     u32 layer8, u32 layer9, u32 layer10, u32 layer11,
				     u32 layer12, u32 layer13, u32 layer14, u32 layer15,
				     u32 layer16, u32 layer17, u32 layer18, u32 layer19,
				     u32 layer20, u32 layer21, u32 layer22, u32 layer23,
				     u32 layer24, u32 layer25, u32 layer26, u32 layer27,
				     u32 layer28, u32 layer29, u32 layer30, u32 layer31,
				     u32 layer32, u32 layer33, u32 layer34, u32 layer35,
				     u32 layer36, u8 *blob_table)
{
	u32 op[16];
	u32 layer[37];
	u8 *in0_blob;
	u8 *in1_blob;
	u8 *out0_blob;
	u8 *out1_blob;
	u8 *in0;
	u8 *in1;
	u8 *out0;
	u8 *out1;
	u8 *src;
	u8 *dst;
	u32 w;
	u32 cdim;
	u32 h;
	u32 half;
	u32 c;
	u32 i;
	u32 plane;

	op[0] = op0;
	op[1] = op1;
	op[2] = op2;
	op[3] = op3;
	op[4] = op4;
	op[5] = op5;
	op[6] = op6;
	op[7] = op7;
	op[8] = op8;
	op[9] = op9;
	op[10] = op10;
	op[11] = op11;
	op[12] = op12;
	op[13] = op13;
	op[14] = op14;
	op[15] = op15;
	layer[0] = layer0;
	layer[1] = layer1;
	layer[2] = layer2;
	layer[3] = layer3;
	layer[4] = layer4;
	layer[5] = layer5;
	layer[6] = layer6;
	layer[7] = layer7;
	layer[8] = layer8;
	layer[9] = layer9;
	layer[10] = layer10;
	layer[11] = layer11;
	layer[12] = layer12;
	layer[13] = layer13;
	layer[14] = layer14;
	layer[15] = layer15;
	layer[16] = layer16;
	layer[17] = layer17;
	layer[18] = layer18;
	layer[19] = layer19;
	layer[20] = layer20;
	layer[21] = layer21;
	layer[22] = layer22;
	layer[23] = layer23;
	layer[24] = layer24;
	layer[25] = layer25;
	layer[26] = layer26;
	layer[27] = layer27;
	layer[28] = layer28;
	layer[29] = layer29;
	layer[30] = layer30;
	layer[31] = layer31;
	layer[32] = layer32;
	layer[33] = layer33;
	layer[34] = layer34;
	layer[35] = layer35;
	layer[36] = layer36;

	in0_blob = blob_table + *(s16 *)&op[2] * 16;
	in1_blob = blob_table + *((s16 *)&op[2] + 1) * 16;
	out0_blob = blob_table + *(s16 *)&op[6] * 16;
	out1_blob = blob_table + *((s16 *)&op[6] + 1) * 16;
	w = *(u16 *)(in0_blob + 2);
	cdim = *(u16 *)(in0_blob + 4);
	h = *(u16 *)(in0_blob + 6);
	if (*(u16 *)(in1_blob + 6) != h ||
	    *(u16 *)(in1_blob + 4) != cdim ||
	    *(u16 *)(in1_blob + 2) != w ||
	    *(u16 *)(out0_blob + 6) != *(u16 *)(out1_blob + 6) ||
	    *(u16 *)(out0_blob + 4) != *(u16 *)(out1_blob + 4) ||
	    *(u16 *)(out0_blob + 2) != *(u16 *)(out1_blob + 2) ||
	    h != *(u16 *)(out0_blob + 6) ||
	    cdim != *(u16 *)(out0_blob + 4) ||
	    w != *(u16 *)(out0_blob + 2) ||
	    (h & 1)) {
		(*(void (**)(const char *))((u8 *)ctx + 8))(
			"nne_fun_concat_shuffle_split_int error\n");
		return -8;
	}

	in0 = *(u8 **)((u8 *)layer + 0x14);
	in1 = *(u8 **)((u8 *)layer + 0x18);
	out0 = *(u8 **)((u8 *)layer + 0x54);
	out1 = *(u8 **)((u8 *)layer + 0x58);
	half = h >> 1;
	plane = h * w;
	for (c = 0; (int)c < (int)cdim; c++) {
		src = in0;
		dst = out0;
		for (i = 0; i != half; i++) {
			memcpy(dst, src, w);
			memcpy(dst + w, in1 + (src - in0), w);
			dst += w * 2;
			src += w;
		}
		in0 += plane;
		in1 += plane;
		out0 += plane;
	}
	in1 = *(u8 **)((u8 *)layer + 0x18);
	in0 = *(u8 **)((u8 *)layer + 0x14);
	for (c = 0; (int)c < (int)cdim; c++) {
		src = in0 + half * w;
		dst = out1;
		for (i = 0; i != half; i++) {
			memcpy(dst, src, w);
			memcpy(dst + w, in1 + (src - in0), w);
			dst += w * 2;
			src += w;
		}
		in0 += plane;
		in1 += plane;
		out1 += plane;
	}
	return 0;
}

/*
 * op is 16 words. layer is the 0x94-byte block the callers memcpy
 * into the outgoing argument area; blob_table sits immediately after it.
 * Field offsets stay numeric: +0x14 first source, +0x18 second source,
 * +0x54 destination.
 */
int nne_fun_concat_shuffle_int(void *ctx,
			       u32 op0, u32 op1, u32 op2, u32 op3,
			       u32 op4, u32 op5, u32 op6, u32 op7,
			       u32 op8, u32 op9, u32 op10, u32 op11,
			       u32 op12, u32 op13, u32 op14, u32 op15,
			       u32 layer0, u32 layer1, u32 layer2, u32 layer3,
			       u32 layer4, u32 layer5, u32 layer6, u32 layer7,
			       u32 layer8, u32 layer9, u32 layer10, u32 layer11,
			       u32 layer12, u32 layer13, u32 layer14, u32 layer15,
			       u32 layer16, u32 layer17, u32 layer18, u32 layer19,
			       u32 layer20, u32 layer21, u32 layer22, u32 layer23,
			       u32 layer24, u32 layer25, u32 layer26, u32 layer27,
			       u32 layer28, u32 layer29, u32 layer30, u32 layer31,
			       u32 layer32, u32 layer33, u32 layer34, u32 layer35,
			       u32 layer36, u8 *blob_table)
{
	u32 op[16];
	u32 layer[37];
	u8 *blob0;
	u8 *blob1;
	u8 *blob_out;
	u8 *src0;
	u8 *src1;
	u8 *dst;
	u8 *src;
	u8 *out;
	s16 idx0;
	s16 idx1;
	s16 idx_out;
	u16 dim2;
	u16 dim4;
	u16 dim6;
	u16 dim6_1;
	u16 dim2_out;
	u16 dim6_out;
	int delta;
	int ic;
	int ih;
	void (*log)(const char *msg);

	op[0] = op0;
	op[1] = op1;
	op[2] = op2;
	op[3] = op3;
	op[4] = op4;
	op[5] = op5;
	op[6] = op6;
	op[7] = op7;
	op[8] = op8;
	op[9] = op9;
	op[10] = op10;
	op[11] = op11;
	op[12] = op12;
	op[13] = op13;
	op[14] = op14;
	op[15] = op15;
	layer[0] = layer0;
	layer[1] = layer1;
	layer[2] = layer2;
	layer[3] = layer3;
	layer[4] = layer4;
	layer[5] = layer5;
	layer[6] = layer6;
	layer[7] = layer7;
	layer[8] = layer8;
	layer[9] = layer9;
	layer[10] = layer10;
	layer[11] = layer11;
	layer[12] = layer12;
	layer[13] = layer13;
	layer[14] = layer14;
	layer[15] = layer15;
	layer[16] = layer16;
	layer[17] = layer17;
	layer[18] = layer18;
	layer[19] = layer19;
	layer[20] = layer20;
	layer[21] = layer21;
	layer[22] = layer22;
	layer[23] = layer23;
	layer[24] = layer24;
	layer[25] = layer25;
	layer[26] = layer26;
	layer[27] = layer27;
	layer[28] = layer28;
	layer[29] = layer29;
	layer[30] = layer30;
	layer[31] = layer31;
	layer[32] = layer32;
	layer[33] = layer33;
	layer[34] = layer34;
	layer[35] = layer35;
	layer[36] = layer36;

	idx0 = (s16)(op[2] & 0xffff);
	idx1 = (s16)(op[2] >> 16);
	idx_out = *(s16 *)&op[6];
	blob0 = blob_table + idx0 * 16;
	blob1 = blob_table + idx1 * 16;
	blob_out = blob_table + idx_out * 16;
	dim2 = *(u16 *)(blob0 + 2);
	dim4 = *(u16 *)(blob0 + 4);
	dim6 = *(u16 *)(blob0 + 6);
	dim6_1 = *(u16 *)(blob1 + 6);
	dim2_out = *(u16 *)(blob_out + 2);
	dim6_out = *(u16 *)(blob_out + 6);

	if (*(u16 *)(blob1 + 4) != dim4 || *(u16 *)(blob1 + 2) != dim2 ||
	    *(u16 *)(blob_out + 4) != dim4 || dim2_out != dim2 ||
	    dim6_1 != dim6 || (u32)dim6_out != (u32)dim6 + dim6_1) {
		log = *(void (**)(const char *))((u8 *)ctx + 8);
		log("nne_fun_concat_shuffle_int error\n");
		return -8;
	}

	src0 = *(u8 **)((u8 *)layer + 0x14);
	src1 = *(u8 **)((u8 *)layer + 0x18);
	dst = *(u8 **)((u8 *)layer + 0x54);
	delta = src1 - src0;
	for (ic = 0; ic < (int)dim4; ic++) {
		src = src0;
		out = dst;
		for (ih = 0; ih < (int)dim6; ih++) {
			memcpy(out, src, dim2);
			memcpy(out + dim2, src + delta, dim2);
			out += dim2 * 2;
			src += dim2;
		}
		dst += (u32)dim6_out * dim2_out;
		src0 += (u32)dim6 * dim2;
	}
	return 0;
}

/*
 * op is 16 words. layer is the 0x94-byte block the callers memcpy
 * into the outgoing argument area; blob_table sits immediately after it.
 * Field offsets stay numeric: +0x18 source, +0x54 destination.
 * Blob +2/+4/+6 are W/C/H. Output W must be twice input W; C and H match.
 * Each input byte is written twice along W.
 */
int nne_fun_resize_w_int(void *ctx,
			 u32 op0, u32 op1, u32 op2, u32 op3,
			 u32 op4, u32 op5, u32 op6, u32 op7,
			 u32 op8, u32 op9, u32 op10, u32 op11,
			 u32 op12, u32 op13, u32 op14, u32 op15,
			 u32 layer0, u32 layer1, u32 layer2, u32 layer3,
			 u32 layer4, u32 layer5, u32 layer6, u32 layer7,
			 u32 layer8, u32 layer9, u32 layer10, u32 layer11,
			 u32 layer12, u32 layer13, u32 layer14, u32 layer15,
			 u32 layer16, u32 layer17, u32 layer18, u32 layer19,
			 u32 layer20, u32 layer21, u32 layer22, u32 layer23,
			 u32 layer24, u32 layer25, u32 layer26, u32 layer27,
			 u32 layer28, u32 layer29, u32 layer30, u32 layer31,
			 u32 layer32, u32 layer33, u32 layer34, u32 layer35,
			 u32 layer36, u8 *blob_table)
{
	u32 op[16];
	u32 layer[37];
	u8 *in_blob;
	u8 *out_blob;
	u8 *src;
	u8 *dst;
	u8 *src_plane;
	u8 *dst_plane;
	u8 *src_row;
	u8 *dst_row;
	u32 iw;
	u32 ic;
	u32 ih;
	u32 ow;
	u32 oc;
	u32 oh;
	u32 c;
	u32 h;
	u32 x;
	u32 plane;

	op[0] = op0;
	op[1] = op1;
	op[2] = op2;
	op[3] = op3;
	op[4] = op4;
	op[5] = op5;
	op[6] = op6;
	op[7] = op7;
	op[8] = op8;
	op[9] = op9;
	op[10] = op10;
	op[11] = op11;
	op[12] = op12;
	op[13] = op13;
	op[14] = op14;
	op[15] = op15;
	layer[0] = layer0;
	layer[1] = layer1;
	layer[2] = layer2;
	layer[3] = layer3;
	layer[4] = layer4;
	layer[5] = layer5;
	layer[6] = layer6;
	layer[7] = layer7;
	layer[8] = layer8;
	layer[9] = layer9;
	layer[10] = layer10;
	layer[11] = layer11;
	layer[12] = layer12;
	layer[13] = layer13;
	layer[14] = layer14;
	layer[15] = layer15;
	layer[16] = layer16;
	layer[17] = layer17;
	layer[18] = layer18;
	layer[19] = layer19;
	layer[20] = layer20;
	layer[21] = layer21;
	layer[22] = layer22;
	layer[23] = layer23;
	layer[24] = layer24;
	layer[25] = layer25;
	layer[26] = layer26;
	layer[27] = layer27;
	layer[28] = layer28;
	layer[29] = layer29;
	layer[30] = layer30;
	layer[31] = layer31;
	layer[32] = layer32;
	layer[33] = layer33;
	layer[34] = layer34;
	layer[35] = layer35;
	layer[36] = layer36;

	in_blob = blob_table + *(s16 *)&op[2] * 16;
	out_blob = blob_table + *(s16 *)&op[6] * 16;
	iw = *(u16 *)(in_blob + 2);
	ic = *(u16 *)(in_blob + 4);
	ih = *(u16 *)(in_blob + 6);
	ow = *(u16 *)(out_blob + 2);
	oc = *(u16 *)(out_blob + 4);
	oh = *(u16 *)(out_blob + 6);
	if (ow != iw * 2 || ih != oh || ic != oc) {
		(*(void (**)(const char *))((u8 *)ctx + 8))(
			"nne_fun_resize_w_int_cpu_v2:\t(((iw * 2) != ow) || (ih != oh) || (ic != oc))\n");
		return -8;
	}

	src = *(u8 **)((u8 *)layer + 0x14);
	dst = *(u8 **)((u8 *)layer + 0x54);
	plane = iw * ih;
	if ((ow & 3) == 0) {
		src_plane = src;
		for (c = 0; (int)c < (int)ic; c++) {
			src_row = src_plane;
			for (h = 0; (int)h < (int)ih; h++) {
				for (x = 0; (int)x < (int)(ow >> 2); x++) {
					*(u32 *)(dst + (((src_row - src) >> 1) << 2) +
						 x * 4) =
						((u32)src_row[x * 2 + 1] << 16) |
						((u32)src_row[x * 2 + 1] << 24) |
						((u32)src_row[x * 2] << 8) |
						(u32)src_row[x * 2];
				}
				src_row += iw;
			}
			src_plane += plane;
		}
	} else {
		src_plane = src;
		dst_plane = dst;
		for (c = 0; (int)c < (int)ic; c++) {
			src_row = src_plane;
			dst_row = dst_plane;
			for (h = 0; (int)h < (int)ih; h++) {
				for (x = 0; (int)x < (int)iw; x++) {
					dst_row[x * 2] = src_row[x];
					dst_row[x * 2 + 1] = src_row[x];
				}
				src_row += iw;
				dst_row += ow;
			}
			src_plane += plane;
			dst_plane += plane * 2;
		}
	}
	return 0;
}

/*
 * op is 16 words. layer is the 0x94-byte block the callers memcpy
 * into the outgoing argument area; blob_table sits immediately after it.
 * Field offsets stay numeric: +0x14 source, +0x54 destination.
 * Blob +2/+4/+6 are W/H/C; +0xe is the shift. Tensors are stored HCW.
 */
int nne_fun_reshape_int(void *ctx,
			u32 op0, u32 op1, u32 op2, u32 op3,
			u32 op4, u32 op5, u32 op6, u32 op7,
			u32 op8, u32 op9, u32 op10, u32 op11,
			u32 op12, u32 op13, u32 op14, u32 op15,
			u32 layer0, u32 layer1, u32 layer2, u32 layer3,
			u32 layer4, u32 layer5, u32 layer6, u32 layer7,
			u32 layer8, u32 layer9, u32 layer10, u32 layer11,
			u32 layer12, u32 layer13, u32 layer14, u32 layer15,
			u32 layer16, u32 layer17, u32 layer18, u32 layer19,
			u32 layer20, u32 layer21, u32 layer22, u32 layer23,
			u32 layer24, u32 layer25, u32 layer26, u32 layer27,
			u32 layer28, u32 layer29, u32 layer30, u32 layer31,
			u32 layer32, u32 layer33, u32 layer34, u32 layer35,
			u32 layer36, u8 *blob_table)
{
	u32 op[16];
	u32 layer[37];
	u8 *in_blob;
	u8 *out_blob;
	s8 *src;
	s8 *dst;
	s8 *dst_h;
	s8 *dst_c;
	int *idx_vec;
	int *idx_p;
	void *(*alloc)(u32);
	void (*free_fn)(void *);
	u32 iw;
	u32 ih;
	u32 ic;
	u32 ow;
	u32 oh;
	u32 oc;
	u32 n;
	u32 c;
	u32 h;
	u32 w;
	u32 base;
	u32 idx_h;
	u32 idx_c;

	op[0] = op0;
	op[1] = op1;
	op[2] = op2;
	op[3] = op3;
	op[4] = op4;
	op[5] = op5;
	op[6] = op6;
	op[7] = op7;
	op[8] = op8;
	op[9] = op9;
	op[10] = op10;
	op[11] = op11;
	op[12] = op12;
	op[13] = op13;
	op[14] = op14;
	op[15] = op15;
	layer[0] = layer0;
	layer[1] = layer1;
	layer[2] = layer2;
	layer[3] = layer3;
	layer[4] = layer4;
	layer[5] = layer5;
	layer[6] = layer6;
	layer[7] = layer7;
	layer[8] = layer8;
	layer[9] = layer9;
	layer[10] = layer10;
	layer[11] = layer11;
	layer[12] = layer12;
	layer[13] = layer13;
	layer[14] = layer14;
	layer[15] = layer15;
	layer[16] = layer16;
	layer[17] = layer17;
	layer[18] = layer18;
	layer[19] = layer19;
	layer[20] = layer20;
	layer[21] = layer21;
	layer[22] = layer22;
	layer[23] = layer23;
	layer[24] = layer24;
	layer[25] = layer25;
	layer[26] = layer26;
	layer[27] = layer27;
	layer[28] = layer28;
	layer[29] = layer29;
	layer[30] = layer30;
	layer[31] = layer31;
	layer[32] = layer32;
	layer[33] = layer33;
	layer[34] = layer34;
	layer[35] = layer35;
	layer[36] = layer36;

	in_blob = blob_table + *(s16 *)&op[2] * 16;
	out_blob = blob_table + *(s16 *)&op[6] * 16;
	iw = *(u16 *)(in_blob + 2);
	ih = *(u16 *)(in_blob + 4);
	ic = *(u16 *)(in_blob + 6);
	ow = *(u16 *)(out_blob + 2);
	oh = *(u16 *)(out_blob + 4);
	oc = *(u16 *)(out_blob + 6);
	n = iw * ih * ic;
	if (n != ow * oh * oc) {
		(*(void (**)(const char *))((u8 *)ctx + 8))(
			"nne_fun_reshape_int:\t((iw*ih*ic) != (ow*oh*oc))\n");
		return -8;
	}
	if (*(s16 *)(in_blob + 0xe) != *(s16 *)(out_blob + 0xe)) {
		(*(void (**)(const char *))((u8 *)ctx + 8))(
			"nne_fun_reshape_int:\t(in_shift != out_shift)\n");
		return -8;
	}

	src = *(s8 **)((u8 *)layer + 0x14);
	dst = *(s8 **)((u8 *)layer + 0x54);
	if ((ic == 1 && (ih == 1 || iw == 1)) ||
	    (ih == 1 && (oh == 1 || iw == 1)) ||
	    (oc == 1 && ic == 1)) {
		memcpy(dst, src, n);
		return 0;
	}

	alloc = *(void *(**)(u32))((u8 *)ctx + 0xc);
	idx_vec = alloc(n * 4);
	if (idx_vec == NULL) {
		(*(void (**)(const char *))((u8 *)ctx + 8))(
			"nne_fun_reshape_int:\t(idx_vec == NULL)\n");
		return -2;
	}

	idx_p = idx_vec;
	base = 0;
	for (c = 0; (int)c < (int)ic; c++) {
		h = base;
		for (w = 0; (int)w < (int)ih; w++) {
			for (idx_h = 0; (int)idx_h < (int)iw; idx_h++)
				idx_p[idx_h] = h + idx_h;
			idx_p += iw;
			h += iw * ic;
		}
		base += iw;
	}

	dst_h = dst;
	idx_h = 0;
	for (h = 0; (int)h < (int)oh; h++) {
		dst_c = dst_h;
		idx_c = 0;
		for (c = 0; (int)c < (int)oc; c++) {
			for (w = 0; (int)w < (int)ow; w++)
				dst_c[w] = src[idx_vec[idx_h + idx_c + w]];
			idx_c += ow * oh;
			dst_c += ow;
		}
		dst_h += ow * oc;
		idx_h += ow;
	}

	free_fn = *(void (**)(void *))((u8 *)ctx + 0x10);
	free_fn(idx_vec);
	return 0;
}

/*
 * op is 16 words. layer is the 0x94-byte block the callers memcpy
 * into the outgoing argument area; blob_table sits immediately after it.
 * Field offsets stay numeric: +0x18 source, +0x54 destination.
 * Blob +2/+4/+6 are W/C/H; +0xe is the shift compared before the copy.
 * Slice window: dim0 op[11] low .. op[15] step op[12] high,
 * dim1 op[10] low .. op[13] step op[11] high,
 * dim2 op[10] high .. op[14] step op[12] low.
 */
int nne_fun_slice_int(void *ctx,
		      u32 op0, u32 op1, u32 op2, u32 op3,
		      u32 op4, u32 op5, u32 op6, u32 op7,
		      u32 op8, u32 op9, u32 op10, u32 op11,
		      u32 op12, u32 op13, u32 op14, u32 op15,
		      u32 layer0, u32 layer1, u32 layer2, u32 layer3,
		      u32 layer4, u32 layer5, u32 layer6, u32 layer7,
		      u32 layer8, u32 layer9, u32 layer10, u32 layer11,
		      u32 layer12, u32 layer13, u32 layer14, u32 layer15,
		      u32 layer16, u32 layer17, u32 layer18, u32 layer19,
		      u32 layer20, u32 layer21, u32 layer22, u32 layer23,
		      u32 layer24, u32 layer25, u32 layer26, u32 layer27,
		      u32 layer28, u32 layer29, u32 layer30, u32 layer31,
		      u32 layer32, u32 layer33, u32 layer34, u32 layer35,
		      u32 layer36, u8 *blob_table)
{
	u32 op[16];
	u32 layer[37];
	u8 *in_blob;
	u8 *out_blob;
	u8 *src;
	u8 *dst;
	u8 *plane;
	u8 *row;
	u32 in_w;
	u32 in_h;
	u32 ow;
	u32 oc;
	u32 oh;
	u32 start0;
	u32 start1;
	u32 start2;
	u32 step0;
	u32 step1;
	u32 step2;
	u32 end0;
	u32 end1;
	u32 end2;
	u32 i0;
	u32 i1;
	u32 i2;
	u32 cnt;

	op[0] = op0;
	op[1] = op1;
	op[2] = op2;
	op[3] = op3;
	op[4] = op4;
	op[5] = op5;
	op[6] = op6;
	op[7] = op7;
	op[8] = op8;
	op[9] = op9;
	op[10] = op10;
	op[11] = op11;
	op[12] = op12;
	op[13] = op13;
	op[14] = op14;
	op[15] = op15;
	layer[0] = layer0;
	layer[1] = layer1;
	layer[2] = layer2;
	layer[3] = layer3;
	layer[4] = layer4;
	layer[5] = layer5;
	layer[6] = layer6;
	layer[7] = layer7;
	layer[8] = layer8;
	layer[9] = layer9;
	layer[10] = layer10;
	layer[11] = layer11;
	layer[12] = layer12;
	layer[13] = layer13;
	layer[14] = layer14;
	layer[15] = layer15;
	layer[16] = layer16;
	layer[17] = layer17;
	layer[18] = layer18;
	layer[19] = layer19;
	layer[20] = layer20;
	layer[21] = layer21;
	layer[22] = layer22;
	layer[23] = layer23;
	layer[24] = layer24;
	layer[25] = layer25;
	layer[26] = layer26;
	layer[27] = layer27;
	layer[28] = layer28;
	layer[29] = layer29;
	layer[30] = layer30;
	layer[31] = layer31;
	layer[32] = layer32;
	layer[33] = layer33;
	layer[34] = layer34;
	layer[35] = layer35;
	layer[36] = layer36;

	in_blob = blob_table + *(s16 *)&op[2] * 16;
	out_blob = blob_table + *(s16 *)&op[6] * 16;
	ow = *(u16 *)(out_blob + 2);
	oc = *(u16 *)(out_blob + 4);
	oh = *(u16 *)(out_blob + 6);
	if (*(s16 *)(in_blob + 0xe) != *(s16 *)(out_blob + 0xe)) {
		/* stock string names nne_fun_reshape_int */
		(*(void (**)(const char *))((u8 *)ctx + 8))(
			"nne_fun_reshape_int:\t(in_shift != out_shift)\n");
		return -8;
	}

	in_w = *(u16 *)(in_blob + 2);
	in_h = *(u16 *)(in_blob + 6);
	start1 = op[10] & 0xffff;
	start2 = op[10] >> 16;
	start0 = op[11] & 0xffff;
	step1 = op[11] >> 16;
	step2 = op[12] & 0xffff;
	step0 = op[12] >> 16;
	end1 = op[13];
	end2 = op[14];
	end0 = op[15];
	/* input_addr_vir[0], at +0x14 */
	src = *(u8 **)((u8 *)layer + 0x14);
	dst = *(u8 **)((u8 *)layer + 0x54);
	plane = src + start2 * in_w * in_h + start1 * in_w;
	cnt = 0;
	for (i2 = start2; i2 < end2; i2 += step2) {
		row = plane;
		for (i1 = start1; i1 < end1; i1 += step1) {
			for (i0 = start0; i0 < end0; i0 += step0) {
				*dst++ = row[i0];
				cnt++;
			}
			row += step1 * in_w;
		}
		plane += step2 * in_w * in_h;
	}
	if (cnt == ow * oc * oh)
		return 0;
	(*(void (**)(const char *))((u8 *)ctx + 8))(
		"nne_fun_slice_int: (cnt_out != (ow*oh*oc))\n");
	return -1;
}

/*
 * op is 16 words. layer is the 0x94-byte block the callers memcpy
 * into the outgoing argument area; blob_table sits immediately after it.
 * Field offsets stay numeric: +0x14 source, +0x54 destination pointer array.
 */
int nne_fun_split_h_int(void *ctx,
			u32 op0, u32 op1, u32 op2, u32 op3,
			u32 op4, u32 op5, u32 op6, u32 op7,
			u32 op8, u32 op9, u32 op10, u32 op11,
			u32 op12, u32 op13, u32 op14, u32 op15,
			u32 layer0, u32 layer1, u32 layer2, u32 layer3,
			u32 layer4, u32 layer5, u32 layer6, u32 layer7,
			u32 layer8, u32 layer9, u32 layer10, u32 layer11,
			u32 layer12, u32 layer13, u32 layer14, u32 layer15,
			u32 layer16, u32 layer17, u32 layer18, u32 layer19,
			u32 layer20, u32 layer21, u32 layer22, u32 layer23,
			u32 layer24, u32 layer25, u32 layer26, u32 layer27,
			u32 layer28, u32 layer29, u32 layer30, u32 layer31,
			u32 layer32, u32 layer33, u32 layer34, u32 layer35,
			u32 layer36, u8 *blob_table)
{
	u32 op[16];
	u32 layer[37];
	s16 *index;
	void **dst;
	u8 *src;
	u8 *blob;
	u32 count;
	u32 i;
	u32 nbytes;

	(void)ctx;
	op[0] = op0;
	op[1] = op1;
	op[2] = op2;
	op[3] = op3;
	op[4] = op4;
	op[5] = op5;
	op[6] = op6;
	op[7] = op7;
	op[8] = op8;
	op[9] = op9;
	op[10] = op10;
	op[11] = op11;
	op[12] = op12;
	op[13] = op13;
	op[14] = op14;
	op[15] = op15;
	layer[0] = layer0;
	layer[1] = layer1;
	layer[2] = layer2;
	layer[3] = layer3;
	layer[4] = layer4;
	layer[5] = layer5;
	layer[6] = layer6;
	layer[7] = layer7;
	layer[8] = layer8;
	layer[9] = layer9;
	layer[10] = layer10;
	layer[11] = layer11;
	layer[12] = layer12;
	layer[13] = layer13;
	layer[14] = layer14;
	layer[15] = layer15;
	layer[16] = layer16;
	layer[17] = layer17;
	layer[18] = layer18;
	layer[19] = layer19;
	layer[20] = layer20;
	layer[21] = layer21;
	layer[22] = layer22;
	layer[23] = layer23;
	layer[24] = layer24;
	layer[25] = layer25;
	layer[26] = layer26;
	layer[27] = layer27;
	layer[28] = layer28;
	layer[29] = layer29;
	layer[30] = layer30;
	layer[31] = layer31;
	layer[32] = layer32;
	layer[33] = layer33;
	layer[34] = layer34;
	layer[35] = layer35;
	layer[36] = layer36;

	count = op[1] >> 16;
	index = (s16 *)&op[6];
	dst = (void **)((u8 *)layer + 0x54);
	src = *(u8 **)((u8 *)layer + 0x14);
	for (i = 0; (int)i < (int)count; i++) {
		blob = blob_table + index[i] * 16;
		nbytes = *(u16 *)(blob + 6) * *(u16 *)(blob + 4) *
			 *(u16 *)(blob + 2);
		memcpy(dst[i], src, nbytes);
		src += nbytes;
	}
	return 0;
}

/*
 * op is 16 words. layer is the 0x94-byte block the callers memcpy
 * into the outgoing argument area; blob_table sits immediately after it.
 * Field offsets stay numeric: +0x14 source pointer array, +0x54 destination.
 */
int nne_fun_concat_h_int(void *ctx,
			u32 op0, u32 op1, u32 op2, u32 op3,
			u32 op4, u32 op5, u32 op6, u32 op7,
			u32 op8, u32 op9, u32 op10, u32 op11,
			u32 op12, u32 op13, u32 op14, u32 op15,
			u32 layer0, u32 layer1, u32 layer2, u32 layer3,
			u32 layer4, u32 layer5, u32 layer6, u32 layer7,
			u32 layer8, u32 layer9, u32 layer10, u32 layer11,
			u32 layer12, u32 layer13, u32 layer14, u32 layer15,
			u32 layer16, u32 layer17, u32 layer18, u32 layer19,
			u32 layer20, u32 layer21, u32 layer22, u32 layer23,
			u32 layer24, u32 layer25, u32 layer26, u32 layer27,
			u32 layer28, u32 layer29, u32 layer30, u32 layer31,
			u32 layer32, u32 layer33, u32 layer34, u32 layer35,
			u32 layer36, u8 *blob_table)
{
	u32 op[16];
	u32 layer[37];
	s16 *index;
	void **src;
	u8 *dst;
	u8 *blob;
	u32 count;
	u32 i;
	u32 nbytes;
	u32 offset;

	(void)ctx;
	op[0] = op0;
	op[1] = op1;
	op[2] = op2;
	op[3] = op3;
	op[4] = op4;
	op[5] = op5;
	op[6] = op6;
	op[7] = op7;
	op[8] = op8;
	op[9] = op9;
	op[10] = op10;
	op[11] = op11;
	op[12] = op12;
	op[13] = op13;
	op[14] = op14;
	op[15] = op15;
	layer[0] = layer0;
	layer[1] = layer1;
	layer[2] = layer2;
	layer[3] = layer3;
	layer[4] = layer4;
	layer[5] = layer5;
	layer[6] = layer6;
	layer[7] = layer7;
	layer[8] = layer8;
	layer[9] = layer9;
	layer[10] = layer10;
	layer[11] = layer11;
	layer[12] = layer12;
	layer[13] = layer13;
	layer[14] = layer14;
	layer[15] = layer15;
	layer[16] = layer16;
	layer[17] = layer17;
	layer[18] = layer18;
	layer[19] = layer19;
	layer[20] = layer20;
	layer[21] = layer21;
	layer[22] = layer22;
	layer[23] = layer23;
	layer[24] = layer24;
	layer[25] = layer25;
	layer[26] = layer26;
	layer[27] = layer27;
	layer[28] = layer28;
	layer[29] = layer29;
	layer[30] = layer30;
	layer[31] = layer31;
	layer[32] = layer32;
	layer[33] = layer33;
	layer[34] = layer34;
	layer[35] = layer35;
	layer[36] = layer36;

	count = op[1] & 0xffff;
	index = (s16 *)&op[2];
	src = (void **)((u8 *)layer + 0x14);
	dst = *(u8 **)((u8 *)layer + 0x54);
	offset = 0;
	for (i = 0; (int)i < (int)count; i++) {
		blob = blob_table + index[i] * 16;
		nbytes = *(u16 *)(blob + 6) * *(u16 *)(blob + 4) *
			 *(u16 *)(blob + 2);
		memcpy(dst + offset, src[i], nbytes);
		offset += nbytes;
	}
	return 0;
}

/*
 * op is 16 words. layer is the 0x94-byte block the callers memcpy
 * into the outgoing argument area; blob_table sits immediately after it.
 * Field offsets stay numeric: +0x14 source, +0x54 destination.
 * Blob +2/+4/+6 are W/H/C; +0xe is the shift. Tensors are stored HCW.
 * Permutation bytes sit at op[10].
 */
int nne_fun_transpose_int(void *ctx,
			  u32 op0, u32 op1, u32 op2, u32 op3,
			  u32 op4, u32 op5, u32 op6, u32 op7,
			  u32 op8, u32 op9, u32 op10, u32 op11,
			  u32 op12, u32 op13, u32 op14, u32 op15,
			  u32 layer0, u32 layer1, u32 layer2, u32 layer3,
			  u32 layer4, u32 layer5, u32 layer6, u32 layer7,
			  u32 layer8, u32 layer9, u32 layer10, u32 layer11,
			  u32 layer12, u32 layer13, u32 layer14, u32 layer15,
			  u32 layer16, u32 layer17, u32 layer18, u32 layer19,
			  u32 layer20, u32 layer21, u32 layer22, u32 layer23,
			  u32 layer24, u32 layer25, u32 layer26, u32 layer27,
			  u32 layer28, u32 layer29, u32 layer30, u32 layer31,
			  u32 layer32, u32 layer33, u32 layer34, u32 layer35,
			  u32 layer36, u8 *blob_table)
{
	u32 op[16];
	u32 layer[37];
	u8 *in_blob;
	u8 *out_blob;
	s8 *src;
	s8 *dst;
	s8 *dst_p;
	s8 *src_p;
	u32 iw;
	u32 ih;
	u32 ic;
	u32 n;
	u32 w;
	u32 h;
	u32 c;
	u8 perm0;
	u8 perm1;
	u8 perm2;
	void (*printfn)(const char *, ...);

	op[0] = op0;
	op[1] = op1;
	op[2] = op2;
	op[3] = op3;
	op[4] = op4;
	op[5] = op5;
	op[6] = op6;
	op[7] = op7;
	op[8] = op8;
	op[9] = op9;
	op[10] = op10;
	op[11] = op11;
	op[12] = op12;
	op[13] = op13;
	op[14] = op14;
	op[15] = op15;
	layer[0] = layer0;
	layer[1] = layer1;
	layer[2] = layer2;
	layer[3] = layer3;
	layer[4] = layer4;
	layer[5] = layer5;
	layer[6] = layer6;
	layer[7] = layer7;
	layer[8] = layer8;
	layer[9] = layer9;
	layer[10] = layer10;
	layer[11] = layer11;
	layer[12] = layer12;
	layer[13] = layer13;
	layer[14] = layer14;
	layer[15] = layer15;
	layer[16] = layer16;
	layer[17] = layer17;
	layer[18] = layer18;
	layer[19] = layer19;
	layer[20] = layer20;
	layer[21] = layer21;
	layer[22] = layer22;
	layer[23] = layer23;
	layer[24] = layer24;
	layer[25] = layer25;
	layer[26] = layer26;
	layer[27] = layer27;
	layer[28] = layer28;
	layer[29] = layer29;
	layer[30] = layer30;
	layer[31] = layer31;
	layer[32] = layer32;
	layer[33] = layer33;
	layer[34] = layer34;
	layer[35] = layer35;
	layer[36] = layer36;

	if (!ctx || ctx != *(void **)ctx)
		return -6;

	printfn = *(void (**)(const char *, ...))((u8 *)ctx + 8);
	if ((op[0] >> 16) != 0x15) {
		printfn("nne_fun_transpose_int:\tinfo.op_type != NNE_OP_TYPE_Transpose\n");
		return -8;
	}

	in_blob = blob_table + *(s16 *)&op[2] * 16;
	out_blob = blob_table + *(s16 *)&op[6] * 16;
	iw = *(u16 *)(in_blob + 2);
	ih = *(u16 *)(in_blob + 4);
	ic = *(u16 *)(in_blob + 6);
	n = iw * ih * ic;
	if (n != (u32)*(u16 *)(out_blob + 2) * *(u16 *)(out_blob + 4) *
		 *(u16 *)(out_blob + 6)) {
		printfn("nne_fun_transpose_int:\t((iw*ih*ic) != (ow*oh*oc))\n");
		return -8;
	}
	if (*(s16 *)(in_blob + 0xe) != *(s16 *)(out_blob + 0xe)) {
		printfn("nne_fun_transpose_int:\t(in_shift != out_shift)\n");
		return -8;
	}

	src = *(s8 **)((u8 *)layer + 0x14);
	dst = *(s8 **)((u8 *)layer + 0x54);
	perm0 = *((u8 *)&op[10] + 0);
	perm1 = *((u8 *)&op[10] + 1);
	perm2 = *((u8 *)&op[10] + 2);

	if (perm0 == 2 && perm2 == 0) {
		if (ic == 1 || iw == 1) {
			memcpy(dst, src, n);
			return 0;
		}
	} else if (perm0 == 0) {
		if (perm2 == 1 && perm1 == 2) {
			for (w = 0; (int)w < (int)iw; w++) {
				dst_p = dst;
				for (c = 0; (int)c < (int)ic; c++) {
					for (h = 0; (int)h < (int)ih; h++)
						dst_p[h] = src[w + c * iw + h * iw * ic];
					dst_p += ih;
				}
				dst += ih * ic;
			}
			return 0;
		}
		goto bad_perm;
	}

	if (perm0 == 1) {
		if (perm2 == 2 && perm1 == 0) {
			for (c = 0; (int)c < (int)ic; c++) {
				dst_p = dst;
				src_p = src;
				for (h = 0; (int)h < (int)ih; h++) {
					for (w = 0; (int)w < (int)iw; w++)
						dst_p[w] = src_p[w];
					src_p += iw * ic;
					dst_p += iw;
				}
				src += iw;
				dst += iw * ih;
			}
		} else {
			if (perm1 != 2 || perm2 != 0)
				goto bad_perm;
			for (w = 0; (int)w < (int)iw; w++) {
				dst_p = dst;
				for (h = 0; (int)h < (int)ih; h++) {
					for (c = 0; (int)c < (int)ic; c++)
						dst_p[c] = src[w + c * iw + h * iw * ic];
					dst_p += ic;
				}
				dst += ic * ih;
			}
		}
	} else {
		if (perm0 != 2)
			goto bad_perm;
		if (perm2 == 1 && perm1 == 0) {
			for (c = 0; (int)c < (int)ic; c++) {
				for (w = 0; (int)w < (int)iw; w++) {
					dst_p = dst;
					for (h = 0; (int)h < (int)ih; h++)
						dst_p[h] = src[w + c * iw + h * iw * ic];
					dst += ih;
				}
			}
		} else {
			if (perm1 != 1 || perm2 != 0)
				goto bad_perm;
			for (h = 0; (int)h < (int)ih; h++) {
				for (w = 0; (int)w < (int)iw; w++) {
					dst_p = dst;
					for (c = 0; (int)c < (int)ic; c++)
						dst_p[c] = src[w + c * iw + h * iw * ic];
					dst += ic;
				}
			}
		}
	}
	return 0;

bad_perm:
	/* stock passes only the format string, not the perm values */
	printfn("\tError!  nne_fun_transpose_int: perm=[%d,%d,%d]\n");
	return -1;
}

/*
 * op is 16 words. layer is the 0x94-byte block the callers memcpy
 * into the outgoing argument area; blob_table sits immediately after it.
 * Field offsets stay numeric: +0x18 first source pointer, +0x54 destination.
 * Blob +2/+4/+6 are W/C/H. Each input contributes its W bytes along dest W.
 */
int nne_fun_concat_w_cpu_int(void *ctx,
			     u32 op0, u32 op1, u32 op2, u32 op3,
			     u32 op4, u32 op5, u32 op6, u32 op7,
			     u32 op8, u32 op9, u32 op10, u32 op11,
			     u32 op12, u32 op13, u32 op14, u32 op15,
			     u32 layer0, u32 layer1, u32 layer2, u32 layer3,
			     u32 layer4, u32 layer5, u32 layer6, u32 layer7,
			     u32 layer8, u32 layer9, u32 layer10, u32 layer11,
			     u32 layer12, u32 layer13, u32 layer14, u32 layer15,
			     u32 layer16, u32 layer17, u32 layer18, u32 layer19,
			     u32 layer20, u32 layer21, u32 layer22, u32 layer23,
			     u32 layer24, u32 layer25, u32 layer26, u32 layer27,
			     u32 layer28, u32 layer29, u32 layer30, u32 layer31,
			     u32 layer32, u32 layer33, u32 layer34, u32 layer35,
			     u32 layer36, u8 *blob_table)
{
	u32 op[16];
	u32 layer[37];
	s16 *index;
	void **src;
	u8 *dst;
	u8 *blob;
	u8 *in;
	u8 *row;
	u8 *s;
	u32 count;
	u32 i;
	u32 c;
	u32 h;
	u32 n;
	u32 ow;
	u32 oc;
	u32 oh;
	u32 offset;

	op[0] = op0;
	op[1] = op1;
	op[2] = op2;
	op[3] = op3;
	op[4] = op4;
	op[5] = op5;
	op[6] = op6;
	op[7] = op7;
	op[8] = op8;
	op[9] = op9;
	op[10] = op10;
	op[11] = op11;
	op[12] = op12;
	op[13] = op13;
	op[14] = op14;
	op[15] = op15;
	layer[0] = layer0;
	layer[1] = layer1;
	layer[2] = layer2;
	layer[3] = layer3;
	layer[4] = layer4;
	layer[5] = layer5;
	layer[6] = layer6;
	layer[7] = layer7;
	layer[8] = layer8;
	layer[9] = layer9;
	layer[10] = layer10;
	layer[11] = layer11;
	layer[12] = layer12;
	layer[13] = layer13;
	layer[14] = layer14;
	layer[15] = layer15;
	layer[16] = layer16;
	layer[17] = layer17;
	layer[18] = layer18;
	layer[19] = layer19;
	layer[20] = layer20;
	layer[21] = layer21;
	layer[22] = layer22;
	layer[23] = layer23;
	layer[24] = layer24;
	layer[25] = layer25;
	layer[26] = layer26;
	layer[27] = layer27;
	layer[28] = layer28;
	layer[29] = layer29;
	layer[30] = layer30;
	layer[31] = layer31;
	layer[32] = layer32;
	layer[33] = layer33;
	layer[34] = layer34;
	layer[35] = layer35;
	layer[36] = layer36;

	if (!ctx || *(void **)ctx != ctx)
		return -6;

	blob = blob_table + *(s16 *)&op[6] * 16;
	ow = *(u16 *)(blob + 2);
	oc = *(u16 *)(blob + 4);
	oh = *(u16 *)(blob + 6);
	count = op[1] & 0xffff;
	index = (s16 *)&op[2];
	src = (void **)((u8 *)layer + 0x14);
	dst = *(u8 **)((u8 *)layer + 0x54);
	offset = 0;
	for (i = 0; (int)i < (int)count; i++) {
		blob = blob_table + index[i] * 16;
		n = *(u16 *)(blob + 2);
		in = src[i];
		for (c = 0; (int)c < (int)oc; c++) {
			row = dst + offset + c * oh * ow;
			s = in;
			for (h = 0; (int)h < (int)oh; h++) {
				memcpy(row, s, n);
				s += n;
				row += ow;
			}
			in += n * oh;
		}
		offset += n;
	}
	return 0;
}

/*
 * op is 16 words. layer is the 0x94-byte block the callers memcpy
 * into the outgoing argument area; blob_table sits immediately after it.
 * Field offsets stay numeric: +0x14 source, +0x54 destination pointer array.
 */
int nne_fun_split_w_cpu_int(void *ctx,
			    u32 op0, u32 op1, u32 op2, u32 op3,
			    u32 op4, u32 op5, u32 op6, u32 op7,
			    u32 op8, u32 op9, u32 op10, u32 op11,
			    u32 op12, u32 op13, u32 op14, u32 op15,
			    u32 layer0, u32 layer1, u32 layer2, u32 layer3,
			    u32 layer4, u32 layer5, u32 layer6, u32 layer7,
			    u32 layer8, u32 layer9, u32 layer10, u32 layer11,
			    u32 layer12, u32 layer13, u32 layer14, u32 layer15,
			    u32 layer16, u32 layer17, u32 layer18, u32 layer19,
			    u32 layer20, u32 layer21, u32 layer22, u32 layer23,
			    u32 layer24, u32 layer25, u32 layer26, u32 layer27,
			    u32 layer28, u32 layer29, u32 layer30, u32 layer31,
			    u32 layer32, u32 layer33, u32 layer34, u32 layer35,
			    u32 layer36, u8 *blob_table)
{
	u32 op[16];
	u32 layer[37];
	s16 *index;
	void **dsts;
	u8 *src;
	u8 *blob;
	u8 *dst;
	u8 *row_src;
	u8 *row_dst;
	u16 in_dim2;
	u16 in_dim4;
	u16 in_dim6;
	u32 count;
	u32 i;
	u32 ic;
	u32 ih;
	u32 nbytes;
	u32 src_off;
	u32 plane_off;

	op[0] = op0;
	op[1] = op1;
	op[2] = op2;
	op[3] = op3;
	op[4] = op4;
	op[5] = op5;
	op[6] = op6;
	op[7] = op7;
	op[8] = op8;
	op[9] = op9;
	op[10] = op10;
	op[11] = op11;
	op[12] = op12;
	op[13] = op13;
	op[14] = op14;
	op[15] = op15;
	layer[0] = layer0;
	layer[1] = layer1;
	layer[2] = layer2;
	layer[3] = layer3;
	layer[4] = layer4;
	layer[5] = layer5;
	layer[6] = layer6;
	layer[7] = layer7;
	layer[8] = layer8;
	layer[9] = layer9;
	layer[10] = layer10;
	layer[11] = layer11;
	layer[12] = layer12;
	layer[13] = layer13;
	layer[14] = layer14;
	layer[15] = layer15;
	layer[16] = layer16;
	layer[17] = layer17;
	layer[18] = layer18;
	layer[19] = layer19;
	layer[20] = layer20;
	layer[21] = layer21;
	layer[22] = layer22;
	layer[23] = layer23;
	layer[24] = layer24;
	layer[25] = layer25;
	layer[26] = layer26;
	layer[27] = layer27;
	layer[28] = layer28;
	layer[29] = layer29;
	layer[30] = layer30;
	layer[31] = layer31;
	layer[32] = layer32;
	layer[33] = layer33;
	layer[34] = layer34;
	layer[35] = layer35;
	layer[36] = layer36;

	if (!ctx || ctx != *(void **)ctx)
		return -6;

	blob = blob_table + *(s16 *)&op[2] * 16;
	in_dim2 = *(u16 *)(blob + 2);
	in_dim6 = *(u16 *)(blob + 6);
	in_dim4 = *(u16 *)(blob + 4);
	src = *(u8 **)((u8 *)layer + 0x14);
	count = op[1] >> 16;
	index = (s16 *)&op[6];
	dsts = (void **)((u8 *)layer + 0x54);
	src_off = 0;
	for (i = 0; i < count; i++) {
		nbytes = *(u16 *)(blob_table + index[i] * 16 + 2);
		dst = dsts[i];
		plane_off = 0;
		for (ic = 0; ic < in_dim4; ic++) {
			row_src = src + src_off + plane_off;
			row_dst = dst;
			for (ih = 0; ih < in_dim6; ih++) {
				memcpy(row_dst, row_src, nbytes);
				row_src += in_dim2;
				row_dst += nbytes;
			}
			dst += nbytes * in_dim6;
			plane_off += (u32)in_dim6 * in_dim2;
		}
		src_off += nbytes;
	}
	return 0;
}

int nne_data_arrange_hcw2chw_s8(s8 *src, s8 *dst, int w, int h, int c)
{
	s8 *src_c;
	s8 *dst_c;
	s8 *src_h;
	s8 *dst_h;
	int ic;
	int ih;
	int iw;

	if (!src || !dst || src == dst)
		return -6;

	for (ic = 0; ic < c; ic++) {
		src_c = src;
		dst_c = dst;
		for (ih = 0; ih < h; ih++) {
			src_h = src_c;
			dst_h = dst_c;
			for (iw = 0; iw < w; iw++)
				*dst_h++ = *src_h++;
			src_c += w * c;
			dst_c += w;
		}
		src += w;
		dst += w * h;
	}
	return 0;
}

int nne_fun_flatten_int(void *ctx,
			u32 op0, u32 op1, u32 op2, u32 op3,
			u32 op4, u32 op5, u32 op6, u32 op7,
			u32 op8, u32 op9, u32 op10, u32 op11,
			u32 op12, u32 op13, u32 op14, u32 op15,
			u32 layer0, u32 layer1, u32 layer2, u32 layer3,
			u32 layer4, u32 layer5, u32 layer6, u32 layer7,
			u32 layer8, u32 layer9, u32 layer10, u32 layer11,
			u32 layer12, u32 layer13, u32 layer14, u32 layer15,
			u32 layer16, u32 layer17, u32 layer18, u32 layer19,
			u32 layer20, u32 layer21, u32 layer22, u32 layer23,
			u32 layer24, u32 layer25, u32 layer26, u32 layer27,
			u32 layer28, u32 layer29, u32 layer30, u32 layer31,
			u32 layer32, u32 layer33, u32 layer34, u32 layer35,
			u32 layer36, u8 *blob_table)
{
	u32 op[16];
	u32 layer[37];
	u8 *in_blob;
	u8 *out_blob;
	s8 *src;
	s8 *dst;
	u32 iw;
	u32 ih;
	u32 ic;
	u32 ow;
	u32 oh;
	u32 oc;
	int ret;
	void (*log)(const char *msg);

	op[0] = op0;
	op[1] = op1;
	op[2] = op2;
	op[3] = op3;
	op[4] = op4;
	op[5] = op5;
	op[6] = op6;
	op[7] = op7;
	op[8] = op8;
	op[9] = op9;
	op[10] = op10;
	op[11] = op11;
	op[12] = op12;
	op[13] = op13;
	op[14] = op14;
	op[15] = op15;
	layer[0] = layer0;
	layer[1] = layer1;
	layer[2] = layer2;
	layer[3] = layer3;
	layer[4] = layer4;
	layer[5] = layer5;
	layer[6] = layer6;
	layer[7] = layer7;
	layer[8] = layer8;
	layer[9] = layer9;
	layer[10] = layer10;
	layer[11] = layer11;
	layer[12] = layer12;
	layer[13] = layer13;
	layer[14] = layer14;
	layer[15] = layer15;
	layer[16] = layer16;
	layer[17] = layer17;
	layer[18] = layer18;
	layer[19] = layer19;
	layer[20] = layer20;
	layer[21] = layer21;
	layer[22] = layer22;
	layer[23] = layer23;
	layer[24] = layer24;
	layer[25] = layer25;
	layer[26] = layer26;
	layer[27] = layer27;
	layer[28] = layer28;
	layer[29] = layer29;
	layer[30] = layer30;
	layer[31] = layer31;
	layer[32] = layer32;
	layer[33] = layer33;
	layer[34] = layer34;
	layer[35] = layer35;
	layer[36] = layer36;

	in_blob = blob_table + *(s16 *)&op[2] * 16;
	out_blob = blob_table + *(s16 *)&op[6] * 16;
	iw = *(u16 *)(in_blob + 2);
	ih = *(u16 *)(in_blob + 4);
	ic = *(u16 *)(in_blob + 6);
	ow = *(u16 *)(out_blob + 2);
	oh = *(u16 *)(out_blob + 4);
	oc = *(u16 *)(out_blob + 6);
	log = *(void (**)(const char *))((u8 *)ctx + 8);

	if (ow != 1 || oh != 1 || iw * ih * ic != ow * oh * oc) {
		log("fun_flatten_int:\tsize error\n");
		return -8;
	}

	src = *(s8 **)((u8 *)layer + 0x14);
	dst = *(s8 **)((u8 *)layer + 0x54);
	ret = nne_data_arrange_hcw2chw_s8(src, dst, iw, ih, ic);
	if (ret < 0) {
		log("fun_flatten_int:\tsize error\n");
		return ret;
	}
	return 0;
}

int nne_data_arrange_hcw2chw_u8(u8 *src, u8 *dst, int w, int h, int c)
{
	int ic;
	int ih;
	int iw;
	u8 *s;
	u8 *d;
	u8 *row_s;
	u8 *row_d;

	if (dst == NULL || src == dst || src == NULL)
		return -6;

	for (ic = 0; ic < c; ic++) {
		s = src;
		d = dst;
		for (ih = 0; ih < h; ih++) {
			row_s = s;
			row_d = d;
			for (iw = 0; iw < w; iw++)
				*row_d++ = *row_s++;
			s += w * c;
			d += w;
		}
		src += w;
		dst += w * h;
	}
	return 0;
}

int nne_interrupt_reg_deinit(void *cb, void *net)
{
	void *buf;

	buf = *(void **)((u8 *)net + 0x4a0);
	if (!buf)
		return 0;
	(*(void (**)(void *))((u8 *)cb + 0x10))(buf);
	*(void **)((u8 *)net + 0x4a0) = NULL;
	return 0;
}

/*
 * Allocates the register blocks (0x28 bytes each) for the whole network and
 * fills them layer by layer for the interrupt-driven run. Returns 0, -2 when
 * the allocation fails, or -1 when a builder fails (the buffer is freed).
 *
 * ctx callbacks: +8 printf, +0xc malloc. net_handle: +0x40 layer count, +0x78
 * blob table (0x10 bytes each, +2 w), +0x7c op table (0x40 bytes each), +0xb8
 * layer table (0x94 bytes each), +0x49c u16 number of register blocks per
 * layer, +0x4a0 p_net_reg_value.
 * op: +2 type, +8 input blob index, +40 conv_mode, +41 conv_kw, +42 conv_kch,
 * +44 conv_kn, +53..56 conv padding (left, right, top, bottom), +58 has_pool.
 *
 * Layers of any other type have no register blocks built and do not advance
 * the output pointer, even if their count at +0x49c is not zero.
 *
 * The stock code copies the layer again before each call, for the by-value
 * argument; one copy per layer is equivalent.
 */
int nne_interrupt_reg_init(void *ctx, void *net_handle)
{
	u8 *net = net_handle;
	void (*printfn)(const char *, ...);
	void *(*alloc)(u32 size);
	const char *err;
	u32 op[16];
	u32 layer[37];
	u8 *opb = (u8 *)op;
	u8 *blob_table;
	u32 *regs;
	u32 layer_cnt;
	u32 total;
	u32 max_m2;
	u32 max_m3;
	u32 max_m;
	u32 i;
	u16 conv_kn;
	u16 img_w;
	int ret;

	total = 0;
	layer_cnt = *(u32 *)(net + 0x40);
	for (i = 0; i != layer_cnt; i++)
		total += (*(u16 **)(net + 0x49c))[i];

	alloc = *(void *(**)(u32))((u8 *)ctx + 0xc);
	regs = alloc(total * 0x28);
	*(u32 **)(net + 0x4a0) = regs;
	if (regs == NULL) {
		printfn = *(void (**)(const char *, ...))((u8 *)ctx + 8);
		printfn("nne_interrupt_reg_init: (net_handle->p_net_reg_value == NULL)\n");
		return -2;
	}

	for (i = 0; i < *(u32 *)(net + 0x40); i++) {
		memcpy(op, *(u8 **)(net + 0x7c) + i * 0x40, 0x40);
		memcpy(layer, *(u8 **)(net + 0xb8) + i * 0x94, 0x94);
		blob_table = *(u8 **)(net + 0x78);

		switch (*(u16 *)(opb + 2)) {
		case 0:
			if (opb[40] == 0) {
				ret = get_reg_info_mode_0(ctx, OP_WORDS(op),
						LAYER_WORDS(layer),
						blob_table, regs);
				err = "nne_interrupt_reg_init:get_reg_info_mode_0 return error\n";
				break;
			}
			if (opb[40] != 1) {
				ret = get_reg_info_mode_2(ctx, OP_WORDS(op),
						LAYER_WORDS(layer),
						blob_table, regs);
				err = "nne_interrupt_reg_init:get_reg_info_mode_2 return error\n";
				break;
			}

			conv_kn = *(u16 *)(opb + 44);
			img_w = *(u16 *)(blob_table + *(s16 *)(opb + 8) * 16 + 2);
			max_m2 = get_max_kernel_m_table2(*(u16 *)(opb + 42));
			max_m3 = get_max_kernel_m_table3((u16)(img_w + opb[53]));
			max_m = (u16)(max_m2 < max_m3 ? max_m2 : max_m3);
			/* 1x1 kernel, no padding, no pooling, several passes */
			if (opb[41] == 1 && opb[53] == 0 && opb[54] == 0 &&
			    opb[55] == 0 && opb[56] == 0 && opb[58] == 0 &&
			    max_m < conv_kn && conv_kn <= 0x200) {
				ret = get_reg_info_mode_1_opt(ctx, OP_WORDS(op),
						LAYER_WORDS(layer),
						blob_table, regs);
				err = "nne_interrupt_reg_init:get_reg_info_mode_1_opt return error\n";
				break;
			}
			ret = get_reg_info_mode_1(ctx, OP_WORDS(op),
					LAYER_WORDS(layer),
					blob_table, regs);
			err = "nne_interrupt_reg_init:get_reg_info_mode_1 return error\n";
			break;
		case 7:
			ret = get_reg_info_concat_c(ctx, OP_WORDS(op),
					LAYER_WORDS(layer),
					blob_table, regs);
			err = "nne_interrupt_reg_init:get_reg_info_concat_c return error\n";
			break;
		case 0x14:
			ret = get_reg_info_concat_w(ctx, OP_WORDS(op),
					LAYER_WORDS(layer),
					blob_table, regs);
			err = "nne_interrupt_reg_init:get_reg_info_concat_w return error\n";
			break;
		case 0x10:
			ret = get_reg_info_split_c(ctx, OP_WORDS(op),
					LAYER_WORDS(layer),
					blob_table, regs);
			err = "nne_interrupt_reg_init:get_reg_info_split_c return error\n";
			break;
		case 0x12:
			ret = get_reg_info_split_w(ctx, OP_WORDS(op),
					LAYER_WORDS(layer),
					blob_table, regs);
			err = "nne_interrupt_reg_init:get_reg_info_split_w return error\n";
			break;
		case 9:
			ret = get_reg_info_resize_h(ctx, OP_WORDS(op),
					LAYER_WORDS(layer),
					blob_table, regs);
			err = "nne_interrupt_reg_init:get_reg_info_resize_h return error\n";
			break;
		case 0xe:
			ret = get_reg_info_build_concat_group(ctx, OP_WORDS(op),
					LAYER_WORDS(layer),
					blob_table, regs);
			err = "nne_interrupt_reg_init:get_reg_info_build_concat_group return error\n";
			break;
		default:
			continue;
		}

		if (ret != 0) {
			printfn = *(void (**)(const char *, ...))((u8 *)ctx + 8);
			printfn(err);
			nne_interrupt_reg_deinit(ctx, net_handle);
			return -1;
		}
		regs += (*(u16 **)(net + 0x49c))[i] * 10;
	}
	return 0;
}

int init_module(void)
{
	printk("anyka npu driver\n");
	return __platform_driver_register(&ak_npu_driver, THIS_MODULE);
}

void cleanup_module(void)
{
	platform_driver_unregister(&ak_npu_driver);
}

EXPORT_SYMBOL(g_npu_dma_pool);

const struct file_operations npu_ion_handle_fops = {
	.release = npu_ion_handle_release,
};

static const struct file_operations ak_npu_fops = {
	.owner = THIS_MODULE,
	.unlocked_ioctl = ak_npu_ioctl,
	.open = ak_npu_open,
	.release = ak_npu_release,
};

struct miscdevice ak_npu_miscdev = {
	.minor = MISC_DYNAMIC_MINOR,
	.name = "npu",
	.fops = &ak_npu_fops,
};

static const struct of_device_id ak_npu_of_ids[] = {
	{ .compatible = "anyka,ak3918av100-uio-cnn" },
	{ .compatible = "anyka,km01a-npu" },
	{ .compatible = "anyka,ak3918av130-npu" },
	{ }
};
MODULE_DEVICE_TABLE(of, ak_npu_of_ids);

struct platform_driver ak_npu_driver = {
	.probe = ak_npu_probe,
	.remove = ak_npu_remove,
	.driver = {
		.name = "ak_npu",
		.owner = THIS_MODULE,
		.of_match_table = ak_npu_of_ids,
	},
};

module_param(trace_level, int, 0600);
MODULE_PARM_DESC(trace_level, "npu trace level. 1 - error, 2 - info, 3 - debug");

MODULE_VERSION("2.0.25");
MODULE_AUTHOR("Anyka Microelectronic");
MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("ANYKA NPU driver");
