// SPDX-License-Identifier: GPL-2.0
/*
 * ak_venc_bridge for the Anyka AK3918AV130, Linux 4.4.
 * Reconstructed from the machine code of the vendor's ak_venc_bridge.ko, which is
 * published without its source.
 */
#include <linux/device.h>
#include <linux/err.h>
#include <linux/errno.h>
#include <linux/fs.h>
#include <linux/init.h>
#include <linux/interrupt.h>
#include <linux/io.h>
#include <linux/ioport.h>
#include <linux/irqflags.h>
#include <linux/kernel.h>
#include <linux/ktime.h>
#include <linux/list.h>
#include <linux/module.h>
#include <linux/of_address.h>
#include <linux/platform_device.h>
#include <linux/printk.h>
#include <linux/proc_fs.h>
#include <linux/ratelimit.h>
#include <linux/seq_file.h>
#include <linux/stddef.h>
#include <linux/string.h>
#include <linux/sysfs.h>
#include <linux/types.h>
#include <linux/vmalloc.h>
#include <linux/module.h>
#include <linux/moduleparam.h>

struct comm_src_image_frame_info;
struct comm_src_image_info;

/* Layout and field names from the vendor header ak_venc_bridge.h. */
struct b2i_quick_start_info {
	int encode_mode[2];
	unsigned int width[2];
	unsigned int height[2];
	unsigned int crop_x0[2];
	unsigned int crop_y0[2];
};

void *bridge_context;
unsigned int bridge_debug_flag;
u8 bridge_frame_seen;
void *bridge_proc_data;
void *bridge_proc_root;

/* Register offsets, in the stock .data under these names. */
u32 all_gate_reg[20] = {
	0x180, 0x184, 0x188, 0x18c, 0x190, 0x194, 0x198, 0x19c,
	0x1a0, 0x1a4, 0x1a8, 0x1ac, 0x1b0, 0x1b4, 0x1b8, 0x1bc,
	0x1c0, 0x1c4, 0x1c8, 0x1cc,
};
u32 all_channel_reg[21] = {
	0x100, 0x104, 0x108, 0x10c, 0x110, 0x114, 0x118, 0x120,
	0x128, 0x12c, 0x130, 0x134, 0x138, 0x13c, 0x140, 0x148,
	0x14c, 0x150, 0x154, 0x158, 0x15c,
};
u32 all_top_reg[8] = {
	0x080, 0x084, 0x088, 0x090, 0x094, 0x098, 0x09c, 0x0a0,
};

extern struct attribute_group ak_bridge_attr_group;
extern int ak_isp_frame_release(struct comm_src_image_frame_info *info);
extern int ak_isp_get_main_channel_capturing_id(void);
extern int ak_isp_register_bridge_callbacks(void *cbs);
extern int ak_isp_unregister_bridge_callbacks(void);
extern struct platform_driver ak_venc_bridge_driver;
extern int ak_venc_encoder_force_end(void *encoder_handle);
extern int ak_venc_encoder_reset_hw(void);
extern int ak_venc_register_bridge_callbacks(void *cbs);
extern int ak_venc_send_frame(void *encoder_handle, struct comm_src_image_info *info);
extern int ak_venc_unregister_bridge_callbacks(void);
extern const struct file_operations bridge_proc_fops;
extern void *encoder_bridge_callbacks[];
extern void *isp_bridge_callbacks[];
extern struct proc_dir_entry *umap_root_dir(void);

static int b2i_exception_slice(const s8 *arg1);
int b2e_hw_encode_finish(u8 *arg1);
static int b2e_encode_start_u2k(void);
static int b2e_encode_finish_u2k(void);
int b2e_set_encode_channel_fps(void *ctx, u32 fps);
static u32 b2e_get_encode_channel_fps(void *arg1);
int b2e_get_number_of_frames(void *ctx);
static int b2e_set_bridge_channel_crop(void *arg1, const u8 *crop);
int ak_venc_bridge_remove(struct platform_device *pdev);
static ssize_t ak_bridge_debug_flag_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t count);
static ssize_t ak_bridge_debug_flag_show(struct device *dev, struct device_attribute *attr, char *buf);
void *b2e_new_bridge_channel(u32 arg1);
void frame_corrupt(u32 arg1);
int b2e_frame_unref(void *ctx, void *frame);
void b2e_frame_requeue(void *ctx, void *obj);
static int ak_venc_bridge_probe(struct platform_device *pdev);
static int b2e_encode_bind_isp_channel(void *bridge_handle, int encode_format, const s8 *info);
void b2e_frame_enqueue(void *ctx, void *entry);
int b2e_encode_finish(void *ctx, void *finish);
void *b2e_get_next_frame(void *ctx, const int *next);
int b2i_pp_chn_init(const s8 *info);
int b2i_capture_finish(struct comm_src_image_info *info);
static int b2i_quick_start_init(struct b2i_quick_start_info *info);
int b2e_delete_bridge_channel(void *bridge_handle);
static int b2e_set_bypass(void *bridge_handle, int enable);
int b2e_get_bridge_channel_state(void *bridge_handle);
static int b2e_gate_init(void *bridge_handle);
void b2e_latch_src_params(void);
static inline void check_irq_status_error(u32 status);
irqreturn_t ak_bridge_interrupt(int irq, void *dev_id);
int b2e_encode_start(void *ctx, void *start);
void b2e_gate_soft_reset(int encode_format);
u32 cal_gate_offset(int arg1, int arg2);
static int bridge_proc_open(struct inode *inode, struct file *file);
int bridge_proc_show(struct seq_file *m, void *v);
int umap_bridge_init(void *bridge);
int umap_bridge_exit(void);
int __init init_module(void);
void __exit cleanup_module(void);

/* .bss+0x0, vmalloc'd bridge buffer */
static int b2i_exception_slice(const s8 *arg1)
{
	int off = arg1[0] * 0x18c + arg1[1] * 0x84;

	*(u32 *)((u8 *)bridge_context + off + 0x80) = *(const u32 *)(arg1 + 8);
	return 0;
}

int b2e_hw_encode_finish(u8 *arg1)
{
	char *mod = bridge_context;
	char *obj;

	if (arg1[0] != 0) {
		obj = *(char **)(mod + 0x4a4);
		if (obj != NULL)
			*(u8 *)(obj + 0x31) = 1;
	}
	if (arg1[1] != 0) {
		obj = *(char **)(mod + 0x4a8);
		if (obj != NULL && *(int *)(obj + 0x78) == *(int *)(obj + 0x58) - 1)
			*(u8 *)(obj + 0x31) = 1;
	}
	return 0;
}

static int b2e_encode_start_u2k(void)
{
	return 0;
}

static int b2e_encode_finish_u2k(void)
{
	return 0;
}

int b2e_set_encode_channel_fps(void *ctx, u32 fps)
{
	unsigned long flags;

	local_irq_save(flags);
	if (*(u32 *)((char *)ctx + 0x18) != fps) {
		*(u32 *)((char *)ctx + 0x18) = fps;
		*(u32 *)((char *)ctx + 0x1c) = 0;
		*(u32 *)((char *)ctx + 0x28) = 0;
		*(u32 *)((char *)ctx + 0x2c) = 0;
	}
	local_irq_restore(flags);
	return 0;
}

static u32 b2e_get_encode_channel_fps(void *arg1)
{
	return *(u32 *)((u8 *)arg1 + 0x18);
}

int b2e_get_number_of_frames(void *ctx)
{
	struct list_head *head = (struct list_head *)((char *)ctx + 0x16c);
	struct list_head *pos;
	int count = 0;

	list_for_each(pos, head)
		count++;
	return count;
}

static int b2e_set_bridge_channel_crop(void *arg1, const u8 *crop)
{
	*((u8 *)arg1 + 0xb8) = crop[0];
	*(u32 *)((u8 *)arg1 + 0xbc) = *(const u32 *)(crop + 4);
	*(u32 *)((u8 *)arg1 + 0xc0) = *(const u32 *)(crop + 8);
	*(u32 *)((u8 *)arg1 + 0xc4) = *(const u32 *)(crop + 0xc);
	*(u32 *)((u8 *)arg1 + 0xc8) = *(const u32 *)(crop + 0x10);
	return 0;
}

/* .bss+0x0, vmalloc'd bridge buffer */
int ak_venc_bridge_remove(struct platform_device *pdev)
{
	ak_isp_unregister_bridge_callbacks();
	ak_venc_unregister_bridge_callbacks();
	sysfs_remove_group(&pdev->dev.kobj, &ak_bridge_attr_group);
	if (bridge_context != NULL) {
		umap_bridge_exit();
		vfree(bridge_context);
		bridge_context = NULL;
	}
	return 0;
}

static ssize_t ak_bridge_debug_flag_store(struct device *dev,
					  struct device_attribute *attr,
					  const char *buf, size_t count)
{
	int val;

	/*
	 * As in the binary, the sscanf() result is not checked. If the input
	 * does not parse, val is left uninitialised and its value is stored.
	 */
	sscanf(buf, "%d", &val);
	bridge_debug_flag = (val != 0);
	return count;
}

static ssize_t ak_bridge_debug_flag_show(struct device *dev,
					 struct device_attribute *attr, char *buf)
{
	return sprintf(buf, "%d\n", bridge_debug_flag);
}

void *b2e_new_bridge_channel(u32 arg1)
{
	char *chn;
	char *mod;

	chn = vmalloc(0x238);
	/* Vendor bug kept: the stock code clears the block before the NULL check. */
	memset(chn, 0, 0x238);
	if (chn == NULL) {
		printk("\0013%s %d fail\n", "b2e_new_bridge_channel", 0x80f);
		return NULL;
	}
	*(u32 *)(chn + 0xc) = arg1;
	*(u8 *)(chn + 1) = 0;
	mod = bridge_context;
	list_add_tail((struct list_head *)(chn + 4), (struct list_head *)(mod + 0x4ac));
	return chn;
}

/* Named from its log strings: the printk calls pass "frame_corrupt" as %s. */
void frame_corrupt(u32 arg1)
{
	char *mod = bridge_context;
	char *blk = *(char **)(mod + 0x4b4);
	u32 bit = arg1 & 0xff;

	/* ARM LSL by a register gives 0 for shifts of 32 or more. */
	*(u32 *)(blk + 0x9c) &= ~(bit < 32 ? (1u << bit) : 0);
	if (arg1 != 0x11) {
		*(u32 *)(blk + 0x80) |= 0x100;
		if (*(char **)(mod + 0x4a4) == NULL) {
			printk("\0013current_h264_265_bridge_handle == NULL fun:%s line:%d\n",
			       "frame_corrupt", 0xa70);
			return;
		}
		ak_venc_encoder_force_end(*(void **)(*(char **)(mod + 0x4a4) + 0xc));
		return;
	}
	*(u32 *)(blk + 0x80) |= 0x200;
	if (*(char **)(mod + 0x4a8) == NULL) {
		printk("\0013current_mjpeg_bridge_handle == NULL fun:%s line:%d\n",
		       "frame_corrupt", 0xa65);
		return;
	}
	ak_venc_encoder_force_end(*(void **)(*(char **)(mod + 0x4a8) + 0xc));
}

/*
 * frame layout as used here: frame[0] is a pointer to the image info,
 * byte +4 is a signed reference count, +8 and +12 are list_head next/prev.
 * ctx+0x48 is the list head, ctx+0x4c its tail pointer.
 * No log string in this function. Name is from its behaviour, not from evidence.
 */
int b2e_frame_unref(void *ctx, void *frame)
{
	char *f = frame;
	struct list_head *node = (struct list_head *)(f + 8);
	struct list_head *head = (struct list_head *)((char *)ctx + 0x48);
	s8 refs;

	refs = (s8)(*(s8 *)(f + 4) - 1);
	*(s8 *)(f + 4) = refs;
	if (refs < 1) {
		list_del(node);
		list_add_tail(node, head);
		*(u8 *)(f + 4) = 0;
		if (*(u8 *)(*(char **)f + 0x44) == 0)
			ak_isp_frame_release(*(struct comm_src_image_frame_info **)f);
	}
	return 0;
}

/* No log string in this function. Name is from its behaviour, not from evidence. */
void b2e_frame_requeue(void *ctx, void *obj)
{
	char *o = obj;
	struct list_head *node = (struct list_head *)(o + 0x20);
	struct list_head *head = (struct list_head *)((char *)ctx + 0x184);

	list_move_tail(node, head);
	b2e_frame_unref(*(void **)((char *)ctx + 0x230), *(void **)(o + 0x1c));
}

/* .bss+0x0, vmalloc'd bridge buffer */
static int ak_venc_bridge_probe(struct platform_device *pdev)
{
	/* stock: ak_mi_platform_device_get_dev_of_node() */
	struct device_node *np = pdev->dev.of_node;
	struct resource res;
	void __iomem *base;
	char *mod;
	int irq;
	int ret;
	int i;

	pr_debug("%s %d\n", __func__, 0xb0c);

	ret = of_address_to_resource(np, 0, &res);
	if (ret) {
		printk("\0013%s %d could not get normal resource\n",
		       __func__, 0xb11);
		return ret;
	}

	base = devm_ioremap_resource(&pdev->dev, &res);
	/* The stock code also tests for NULL here. */
	if (IS_ERR(base) && base != NULL) {
		printk("\0013%s %d could not remap io resource\n",
		       __func__, 0xb17);
		return -ENOMEM;
	}

	bridge_context = vmalloc(0x520);
	if (bridge_context == NULL) {
		printk("\0013%s alloc for ak_bridge fail\n", __func__);
		ret = -ENOMEM;
		goto err_unmap;
	}
	memset(bridge_context, 0, 0x520);
	mod = bridge_context;
	*(void __iomem **)(mod + 0x4b4) = base;

	/* three entries of 0x18c bytes from +0x50, three list heads in each */
	for (i = 0; i < 3; i++) {
		char *slot = mod + 0x50 + i * 0x18c;

		INIT_LIST_HEAD((struct list_head *)slot);
		INIT_LIST_HEAD((struct list_head *)(slot + 0x84));
		INIT_LIST_HEAD((struct list_head *)(slot + 0x108));
	}
	INIT_LIST_HEAD((struct list_head *)(mod + 0x4ac));

	ret = ak_isp_register_bridge_callbacks(isp_bridge_callbacks);
	if (ret) {
		printk("\0013%s register to isp ret=%d fail\n", __func__, ret);
		goto err_free;
	}

	ret = ak_venc_register_bridge_callbacks(encoder_bridge_callbacks);
	if (ret) {
		printk("\0013%s register to vencoder ret=%d fail\n",
		       __func__, ret);
		goto err_unregister_isp;
	}

	irq = platform_get_irq(pdev, 0);
	ret = devm_request_irq(&pdev->dev, irq, ak_bridge_interrupt, 0,
			       "ak_bridge", bridge_context);
	if (ret) {
		printk("\0013could not request irq:%d, ret:%d\n", irq, ret);
		/* Vendor bug kept: the encoder callbacks stay registered. */
		goto err_unregister_isp;
	}

	umap_bridge_init(bridge_context);
	sysfs_create_group(&pdev->dev.kobj, &ak_bridge_attr_group);
	return 0;

err_unregister_isp:
	ak_isp_unregister_bridge_callbacks();
err_free:
	vfree(bridge_context);
	bridge_context = NULL;
err_unmap:
	devm_iounmap(&pdev->dev, base);
	return ret;
}

/* .bss+0x8, one-byte flag */
/*
 * arg3 points to two signed bytes: sensor index and isp channel index.
 * The handle holds four 0x28-byte entries from +0xcc; each one points to a
 * 0x10-byte frame slot in the channel and is queued on the list at +0x184.
 */
static int b2e_encode_bind_isp_channel(void *bridge_handle, int encode_format,
				       const s8 *info)
{
	char *handle = bridge_handle;
	int sensor_index = info[0];
	int isp_chn_index = info[1];
	char *mod;
	char *chn;
	int i;

	printk("\0013%s input#%d,chn#%d\n", __func__, sensor_index,
	       isp_chn_index);

	/* Vendor bug kept: a bad index is only logged, then used anyway. */
	if (sensor_index < 0 || sensor_index > 2)
		printk("\0013%s sensor_index:%d error\n", __func__,
		       sensor_index);
	if (isp_chn_index < 0 || isp_chn_index > 2)
		printk("\0013%s isp_channel_index:%d error\n", __func__,
		       isp_chn_index);

	mod = bridge_context;
	chn = mod + sensor_index * 0x18c + isp_chn_index * 0x84;
	*(u32 *)(chn + 0x5c) = isp_chn_index;
	*(char **)(handle + 0x230) = chn;
	*(u32 *)(handle + 0x10) = encode_format;

	printk("\0013%s encode_format:%d,isp_chn_index:%d\n", __func__,
	       encode_format, isp_chn_index);

	chn = *(char **)(handle + 0x230);
	*(u8 *)handle = 0;
	*(u32 *)(handle + 0x58) = 0;
	*(u32 *)(handle + 0x5c) = 0;
	*(u32 *)(handle + 0x14) = 0;
	INIT_LIST_HEAD((struct list_head *)(handle + 0x16c));
	INIT_LIST_HEAD((struct list_head *)(handle + 0x174));
	INIT_LIST_HEAD((struct list_head *)(handle + 0x17c));
	INIT_LIST_HEAD((struct list_head *)(handle + 0x184));
	*(int *)(handle + 0x60) = -1;
	*(u32 *)(handle + 0x74) = 0;
	*(int *)(handle + 0x54) = -1;
	*(int *)(handle + 0x7c) = -1;
	*(int *)(handle + 0x78) = -1;
	*(int *)(handle + 0x80) = -1;
	*(u8 *)(handle + 0x84) = 0;
	*(int *)(handle + 0x88) = -1;
	*(int *)(handle + 0x8c) = -1;
	*(int *)(handle + 0x90) = -1;
	*(u32 *)(handle + 0x94) = 0;
	*(u32 *)(handle + 0x98) = 0;
	*(u32 *)(handle + 0x9c) = 0;
	*(u32 *)(handle + 0xa0) = 0;
	*(u32 *)(handle + 0xac) = 0;
	*(u32 *)(handle + 0xa4) = 0;
	*(u32 *)(handle + 0xb0) = 0;
	*(u32 *)(handle + 0xb4) = 0;
	*(u32 *)(handle + 0x4c) = 0;
	*(u32 *)(handle + 0x50) = 0;
	*(u32 *)(handle + 0x44) = 0;
	*(u32 *)(handle + 0x48) = 0;
	*(u32 *)(chn + 0x80) = 0;

	for (i = 0; i < 4; i++) {
		char *entry = handle + 0xcc + i * 0x28;

		*(int *)(entry + 4) = -1;
		*(char **)(entry + 0x1c) = chn + i * 0x10;
		list_add_tail((struct list_head *)(entry + 0x20),
			      (struct list_head *)(handle + 0x184));
	}

	if (!bridge_frame_seen)
		bridge_frame_seen = 1;

	list_move_tail((struct list_head *)(handle + 4),
		       (struct list_head *)(mod + sensor_index * 0x18c +
					    isp_chn_index * 0x84 + 0x50));
	return 0;
}

/*
 * No log string in this function. Name is from its behaviour, not from evidence.
 *
 * entry: +0 frame index, +4 slice index, +8 number of blocks, +9 block slot,
 * +0xa/+0xb first/last slice flags, +0xc/+0x10 Y/UV bus address,
 * +0x14/+0x18 Y/UV physical address, +0x1c frame, +0x20 list node.
 * The first word of a frame points to the image info; byte +4 is its reference
 * count. The image info offsets match comm_src_image_info in the vendor
 * header: +8 frame_index, +0xc/+0x10 y/uv_phyaddr, +0x1c/+0x20 y/uv_busaddr,
 * +0x2c/+0x2e block width/height, +0x30 slice_index, +0x32 num_of_slices,
 * +0x34 num_of_blocks, +0x35 block_index.
 *
 * ctx+0x14 is the bridge mode. In the other modes the address fields are left
 * as they were.
 *
 * Uncertain: the physical addresses are offset by block_index, but the bus
 * addresses by the whole slice_index. The stock code does this; whether it is
 * intended is not known.
 */
void b2e_frame_enqueue(void *ctx, void *entry)
{
	char *c = ctx;
	char *e = entry;

	if (*(u32 *)(c + 0x14) == 1) {
		const char *info = **(const char ***)(e + 0x1c);
		int slice_index;

		*(u32 *)e = *(const u32 *)(info + 8);
		slice_index = *(const u16 *)(info + 0x30);
		*(u32 *)(e + 4) = slice_index;
		*(u8 *)(e + 9) = *(const u16 *)(info + 0x30) %
				 *(const u8 *)(info + 0x34);
		*(u8 *)(e + 8) = *(const u8 *)(info + 0x34);
		*(u8 *)(e + 0xa) = (slice_index == 0);
		*(u8 *)(e + 0xb) =
			(slice_index == *(const u16 *)(info + 0x32) - 1);

		/* Y plane: width * height bytes per block; UV plane: half that. */
		*(u32 *)(e + 0x14) = *(const u32 *)(info + 0xc) +
			*(const u16 *)(info + 0x2c) *
			*(const u16 *)(info + 0x2e) *
			*(const u8 *)(info + 0x35);
		*(u32 *)(e + 0x18) = *(const u32 *)(info + 0x10) +
			*(const u16 *)(info + 0x2c) *
			*(const u16 *)(info + 0x2e) *
			*(const u8 *)(info + 0x35) / 2;
		*(u32 *)(e + 0xc) = *(const u32 *)(info + 0x1c) +
			*(const u16 *)(info + 0x2c) *
			*(const u16 *)(info + 0x2e) * slice_index;
		*(u32 *)(e + 0x10) = *(const u32 *)(info + 0x20) +
			*(const u16 *)(info + 0x2c) *
			*(const u16 *)(info + 0x2e) * slice_index / 2;
	}

	list_move_tail((struct list_head *)(e + 0x20),
		       (struct list_head *)(c + 0x16c));
	*(u8 *)(*(char **)(e + 0x1c) + 4) += 1;
}

/*
 * ctx+0x10 is the encode format, ctx+0x14 the bridge mode, ctx+0x230 the
 * per-channel block. List entries have the list node at +0x20 and a frame
 * pointer at +0x1c; the frame's first word points to the image info, where
 * +8 is the frame index. finish+8 is b2e_finish_info.error.
 */
int b2e_encode_finish(void *ctx, void *finish)
{
	char *c = ctx;
	char *chn = *(char **)(c + 0x230);
	struct list_head *pos, *n;
	unsigned long flags;
	u8 error;

	if (bridge_debug_flag)
		printk("\0016[BRG]EFin#%d<%d:%d> encode_format[%d] T[%lld]\n",
		       1953,
		       *(int *)(*(char **)(c + 0x230) + 0x58),
		       *(int *)(*(char **)(c + 0x230) + 0x5c),
		       *(int *)(c + 0x10),
		       ktime_to_ms(ktime_get_boottime()));

	local_irq_save(flags);

	if (*(u32 *)(c + 0x10) != 1 && *(u32 *)(c + 0x14) == 1 &&
	    *(u8 *)(c + 0x84) != 0) {
		u32 frame_index = *(u32 *)(c + 0x90);

		list_for_each_safe(pos, n, (struct list_head *)(c + 0x16c)) {
			char *info = *(char **)*(void **)((char *)pos - 4);

			if (*(u32 *)(info + 8) == frame_index)
				b2e_frame_requeue(ctx, (char *)pos - 0x20);
		}
		list_for_each_safe(pos, n, (struct list_head *)(c + 0x174)) {
			char *info = *(char **)*(void **)((char *)pos - 4);

			if (*(u32 *)(info + 8) == frame_index)
				b2e_frame_requeue(ctx, (char *)pos - 0x20);
		}
		list_for_each_safe(pos, n, (struct list_head *)(c + 0x17c)) {
			char *info = *(char **)*(void **)((char *)pos - 4);

			if (*(u32 *)(info + 8) == frame_index)
				b2e_frame_requeue(ctx, (char *)pos - 0x20);
		}
		if (*(int *)(c + 0x18) > 0 && *(u32 *)(c + 0x1c) != 0)
			*(u32 *)(c + 0x1c) -= 1;
	}

	list_for_each_safe(pos, n, (struct list_head *)(c + 0x174))
		b2e_frame_requeue(ctx, (char *)pos - 0x20);

	*(u32 *)(c + 0x74) = 0;
	*(u32 *)(c + 0x40) += 1;

	if (*(u32 *)(c + 0x14) == 1 &&
	    *(u32 *)(c + 0x78) + 1 == *(u32 *)(chn + 0x6c)) {
		*(u32 *)(c + 0x78) = 0xffffffff;
		*(u32 *)(c + 0x7c) = 0xffffffff;
	}

	local_irq_restore(flags);

	error = *(u8 *)(c + 0x84);
	*(u32 *)((char *)finish + 8) = error;

	chn = *(char **)(c + 0x230);
	if (*(u32 *)(chn + 0x80) != 0) {
		*(u32 *)(chn + 0x80) -= 1;
		*(u32 *)((char *)finish + 8) = 1;
	} else if (!error) {
		*(u32 *)(c + 0xb4) += 1;
		return 0;
	}
	*(u32 *)(c + 0xb0) += 1;
	return 0;
}

/*
 * ctx+0x10 is the encode format (1 = MJPEG), ctx+0x14 the bridge mode.
 * The lists at ctx+0x16c and ctx+0x17c hold entries with the list node at
 * +0x20 and a frame pointer at +0x1c; the frame's first word points to the
 * image info. In the image info, +0x30 is the slice index and +0x48 the
 * encode mode (0 = frame, 1 = slice). next points to the wanted slice index.
 */
void *b2e_get_next_frame(void *ctx, const int *next)
{
	char *c = ctx;
	struct list_head *head = (struct list_head *)(c + 0x16c);
	char *info = NULL;
	unsigned long flags;

	local_irq_save(flags);

	if (*(u32 *)(c + 0x10) == 1) {
		if (*(u32 *)(c + 0x14) == 1) {
			struct list_head *pos, *n;

			list_for_each_safe(pos, n, head) {
				info = *(char **)*(void **)((char *)pos - 4);
				*(u32 *)(info + 0x48) =
					(*(u32 *)(c + 0x14) == 1);
				if (*(u16 *)(info + 0x30) == *next)
					goto out;
				list_move_tail(pos,
					       (struct list_head *)(c + 0x17c));
			}
			info = NULL;
			goto out;
		}
		if (*(u32 *)(c + 0x14) == 2) {
			if (*(u8 *)(c + 0x195) != 0) {
				*(u8 *)(c + 0x195) = 0;
				*(u32 *)(c + 0x22c) = 0;
				info = c + 0x1e4;
			}
			goto out;
		}
	} else if (*(u32 *)(c + 0x14) == 2) {
		if (*(u8 *)(c + 0x194) != 0) {
			*(u8 *)(c + 0x194) = 0;
			*(u32 *)(c + 0x1e0) = 0;
			info = c + 0x198;
		}
		goto out;
	}

	if (!list_empty(head)) {
		info = *(char **)*(void **)((char *)head->next - 4);
		*(u32 *)(info + 0x48) = (*(u32 *)(c + 0x14) == 1);
	}
out:
	local_irq_restore(flags);
	return info;
}

/*
 * info is the image info from the ISP: +0 sensor index, +1 ISP channel index,
 * +2/+4 frame width/height, +0x2c/+0x2e block width/height, +0x32 number of
 * slices, +0x34 number of blocks.
 */
int b2i_pp_chn_init(const s8 *info)
{
	int sensor = info[0];
	int channel = info[1];
	char *chn = (char *)bridge_context + sensor * 0x18c + channel * 0x84;
	struct list_head *frame_list = (struct list_head *)(chn + 0x48);
	u16 block_width;
	int i;

	INIT_LIST_HEAD((struct list_head *)(chn + 0x40));
	INIT_LIST_HEAD(frame_list);

	/* Four 0x10-byte frame slots, each with its list node at +8. */
	for (i = 0; i < 4; i++)
		list_add_tail((struct list_head *)(chn + i * 0x10 + 8),
			      frame_list);

	*(s32 *)(chn + 0x58) = info[0];
	*(s32 *)(chn + 0x5c) = info[1];

	block_width = *(const u16 *)(info + 0x2c);
	if (block_width == 0) {
		*(u32 *)(chn + 0x60) = *(const u16 *)(info + 2);
		*(u32 *)(chn + 0x64) = *(const u16 *)(info + 4);
		*(u32 *)(chn + 0x68) = 0;
		*(u32 *)(chn + 0x6c) = 0;
	} else {
		u16 block_height;

		*(u32 *)(chn + 0x60) = block_width;
		block_height = *(const u16 *)(info + 0x2e);
		*(u32 *)(chn + 0x64) = block_height;
		*(u32 *)(chn + 0x68) = *(const u8 *)(info + 0x34);
		*(u32 *)(chn + 0x6c) = *(const u16 *)(info + 0x32);
		*(s32 *)(chn + 0x78) = block_width * block_height;
		*(s32 *)(chn + 0x7c) = (block_width * block_height) / 2;
	}

	printk("\0016b2i_pp_chn_init chn:%d ,w:%d, h:%d\n",
	       *(s32 *)(chn + 0x5c), *(s32 *)(chn + 0x60),
	       *(s32 *)(chn + 0x64));
	*(u32 *)(chn + 0x74) = 0;
	return 0;
}

/*
 * The stock compiler inlined several static helpers here. Their names survive
 * only as strings: bridge_receive_new_frame_or_slice, avoid_32bits_overflow and
 * bridge_send_first_frame_or_slice_to_encode. They are passed as literals.
 *
 * Image info offsets, from comm_src_image_info in the vendor header:
 * +0 sensor_index, +1 isp_channel_index, +0xc/+0x10 y/uv_phyaddr,
 * +0x14/+0x18 y/uv_viraddr, +0x1c/+0x20 y/uv_busaddr, +0x24 pts,
 * +0x2c block_width (0 = whole frames, else slices), +0x30 slice_index,
 * +0x32 num_of_slices, +0x34 num_of_blocks, +0x35 block_index,
 * +0x40 fps_inverse_us, +0x44 enc_work. Its size is 0x4c.
 *
 * chn is the ISP channel block: 0x10-byte frame slots from +0 (info pointer,
 * signed reference count at +4, list node at +8), used slots on the list at
 * +0x40, bridge handles on the list at +0x50, +0x58 sensor, +0x5c channel.
 *
 * handle is a bridge channel: +0 initialised, +1 bypass, +4 list node,
 * +0xc encoder handle, +0x10 encode format (1 = MJPEG), +0x14 bridge mode,
 * +0x18 wanted frame interval in us, +0x1c frame count, +0x20 previous
 * timestamp, +0x28 start time, +0x30 dropping, +0x230 chn.
 *
 * Uncertain: the meaning of chn+0x70/+0x74, handle+0x34/+0x38 (they look like
 * dropped and sent counters), and register bits 2-3 at +0x28 (compared with the
 * block slot of a queued entry). The field names above that are not in the
 * vendor header come from the log strings and from use.
 */
int b2i_capture_finish(struct comm_src_image_info *info)
{
	static DEFINE_RATELIMIT_STATE(_rs, DEFAULT_RATELIMIT_INTERVAL,
				      DEFAULT_RATELIMIT_BURST);
	char *img = (char *)info;
	int sensor = *(s8 *)img;
	int channel = *(s8 *)(img + 1);
	bool is_slice = *(u16 *)(img + 0x2c) != 0;
	char *chn = (char *)bridge_context + sensor * 0x18c + channel * 0x84;
	struct list_head *handles = (struct list_head *)(chn + 0x50);
	struct list_head *pos;
	char *slot;
	char *cur;
	int index;
	int sent = 0;

	if (is_slice)
		*(u32 *)(chn + 0x70) = (*(u16 *)(img + 0x30) + 1) %
				       *(u16 *)(img + 0x32);

	if (*(u16 *)(img + 0x2c) != 0) {
		int isp_chn_index = *(int *)(chn + 0x5c);

		if (isp_chn_index == 0) {
			*(u32 *)(img + 0x1c) = 0x7f000000;
			*(u32 *)(img + 0x20) = 0x7e000000;
		} else if (isp_chn_index == 1) {
			*(u32 *)(img + 0x1c) = 0x7d000000;
			*(u32 *)(img + 0x20) = 0x7c000000;
		} else {
			*(u32 *)(img + 0x1c) = 0x7b000000;
			*(u32 *)(img + 0x20) = 0x7a000000;
		}
		index = *(u8 *)(img + 0x35);
	} else {
		*(u32 *)(img + 0x1c) = *(u32 *)(img + 0xc);
		*(u32 *)(img + 0x20) = *(u32 *)(img + 0x10);
		index = *(u16 *)(img + 0x30);
	}

	slot = chn + index * 0x10;
	/* A slot that still has references is overwritten; it is only counted. */
	if (*(s8 *)(slot + 4) != 0)
		*(u32 *)(chn + 0x74) += 1;
	*(char **)slot = img;
	list_move_tail((struct list_head *)(slot + 8),
		       (struct list_head *)(chn + 0x40));
	*(s8 *)(slot + 4) = 0;

	cur = *(char **)slot;
	if (cur == NULL) {
		printk("\0013%s info_buf_add fail, sensor:%d, chn%d\n",
		       "bridge_receive_new_frame_or_slice", sensor, channel);
		return 0;
	}

	list_for_each(pos, handles) {
		char *handle = (char *)pos - 4;
		struct list_head *pending = (struct list_head *)(handle + 0x16c);
		char *send_info;
		int send_sensor, send_channel;
		int ret;

		if (bridge_debug_flag)
			printk("\0016FStr#%d<%d:%d> bypass[%d] T[%lld]\n", 1464,
			       *(int *)(*(char **)(handle + 0x230) + 0x58),
			       *(int *)(*(char **)(handle + 0x230) + 0x5c),
			       *(u8 *)(handle + 1),
			       ktime_to_ms(ktime_get_boottime()));

		if (*(u32 *)(handle + 0x14) == 1) {
			struct list_head *encoding =
				(struct list_head *)(handle + 0x174);
			struct list_head *done =
				(struct list_head *)(handle + 0x17c);

			if (!list_empty(encoding)) {
				struct list_head *node = encoding->next;
				void __iomem *regs = *(void __iomem **)
					((char *)bridge_context + 0x4b4);

				/* node - 0x20 is the entry, +9 its block slot */
				if (((__raw_readl(regs + 0x28) >> 2) & 3) !=
				    *(u8 *)((char *)node - 0x20 + 9))
					list_move_tail(node, done);
			}
			if (!list_empty(done))
				b2e_frame_requeue(handle,
						  (char *)done->next - 0x20);
		}

		if (*(u8 *)(handle + 1) != 0)
			continue;

		/* Frame rate control: once per frame, on its first slice. */
		if (!is_slice || *(u16 *)(cur + 0x30) == 0) {
			u64 cur_ts = (s64)*(s32 *)(cur + 0x24) * 1000000 +
				     *(s32 *)(cur + 0x28);
			u64 pre_ts = *(u64 *)(handle + 0x20);
			int interval;
			u64 start_time;
			u32 frame_count;
			int cur_int;

			if (pre_ts != 0 && cur_ts < pre_ts) {
				printk("\0013time rollback\n");
				goto drop;
			}

			interval = *(int *)(handle + 0x18);
			if (interval <= 0)
				goto keep;

			if (interval == *(int *)(cur + 0x40)) {
				/* pre_ts is not updated on this path. */
				*(u64 *)(handle + 0x28) = 0;
				*(u32 *)(handle + 0x1c) += 1;
				goto keep_done;
			}

			start_time = *(u64 *)(handle + 0x28);
			if (start_time == 0) {
				*(u32 *)(handle + 0x1c) = 0;
				goto keep;
			}

			/* After an hour, move the start time on by half an hour. */
			if (cur_ts - start_time > 3599999999ULL) {
				u32 frames;

				pr_debug("%s mod before %llu,%u\n",
					 "avoid_32bits_overflow", start_time,
					 *(u32 *)(handle + 0x1c));
				frames = 1800000000U / *(u32 *)(handle + 0x18);
				start_time = *(u64 *)(handle + 0x28) +
					     1800000000ULL;
				*(u64 *)(handle + 0x28) = start_time;
				if (frames < *(u32 *)(handle + 0x1c))
					*(u32 *)(handle + 0x1c) -= frames;
				else
					*(u32 *)(handle + 0x1c) = 0;
				pr_debug("%s mod after:%llu,%u\n",
					 "avoid_32bits_overflow", start_time,
					 *(u32 *)(handle + 0x1c));
			}

			frame_count = *(u32 *)(handle + 0x1c);
			if (frame_count == 0)
				goto keep;
			start_time = *(u64 *)(handle + 0x28);
			if (start_time == 0)
				goto keep;

			/* 32-bit unsigned division, signed comparison. */
			cur_int = (5000 - (u32)start_time + (u32)cur_ts) /
				  frame_count;
			if (cur_int >= *(int *)(handle + 0x18))
				goto keep;

			pr_debug("[BRG] chn[%d][%d] frame advance, should drop, pre_ts=%llu,cur_ts=%llu, start_time[%llu], frame_count[%d], cur_int=%d interval=%d\n",
				 *(int *)(*(char **)(handle + 0x230) + 0x58),
				 *(int *)(*(char **)(handle + 0x230) + 0x5c),
				 *(u64 *)(handle + 0x20), cur_ts, start_time,
				 frame_count, cur_int, *(int *)(handle + 0x18));
			*(u32 *)(handle + 0x34) += 1;
drop:
			*(u8 *)(handle + 0x30) = 1;
			if (*(u32 *)(handle + 0x14) == 2) {
				int isp_chn_index =
					*(int *)(*(char **)(handle + 0x230) + 0x5c);
				void __iomem *reg;
				u32 offset;

				if (isp_chn_index == 0)
					offset = *(u32 *)(handle + 0x10) == 1 ?
						 0x80 : 0;
				else if (isp_chn_index == 1)
					offset = 0x200;
				else
					offset = 0x400;
				reg = *(void __iomem **)((char *)bridge_context +
							 0x4b4) + offset + 0x184;
				__raw_writel(__raw_readl(reg) | 0x200, reg);
			}
			continue;
keep:
			if (*(u64 *)(handle + 0x28) == 0)
				*(u64 *)(handle + 0x28) = cur_ts;
			*(u32 *)(handle + 0x1c) += 1;
			*(u64 *)(handle + 0x20) = cur_ts;
keep_done:
			*(u8 *)(handle + 0x30) = 0;
		} else if (*(u8 *)(handle + 0x30) != 0) {
			/* The first slice of this frame was dropped. */
			continue;
		}

		if (*(u8 *)handle == 0) {
			char *src = *(char **)(handle + 0x230);
			struct list_head *free_list =
				(struct list_head *)(handle + 0x184);
			int i;

			/* The NULL test comes too late to help; kept from stock. */
			if (img == NULL) {
				*(u32 *)(handle + 0x58) = 0;
				*(u32 *)(handle + 0x5c) = 0;
				*(u32 *)(handle + 0x14) = 0;
			} else {
				u32 num_of_slices = 0;
				u32 num_of_blocks = 0;

				if (*(u16 *)(img + 0x2c) != 0) {
					num_of_slices = *(u16 *)(img + 0x32);
					num_of_blocks = *(u8 *)(img + 0x34);
				}
				*(u8 *)handle = 1;
				*(u32 *)(handle + 0x58) = num_of_slices;
				*(u32 *)(handle + 0x5c) = num_of_blocks;
				/*
				 * Suspected vendor bug kept: mode 1 is always
				 * overwritten with 2 or 0 just below.
				 */
				*(u32 *)(handle + 0x14) = num_of_blocks != 0;
				if (*(u8 *)(img + 0x44) == 1) {
					*(u32 *)(handle + 0x14) = 2;
					if (*(u32 *)(handle + 0x10) == 1) {
						*(u8 *)(handle + 0x195) = 0;
						memset(handle + 0x1e4, 0, 0x4c);
					} else {
						*(u8 *)(handle + 0x194) = 0;
						memset(handle + 0x198, 0, 0x4c);
					}
				} else {
					*(u32 *)(handle + 0x14) = 0;
				}
			}

			INIT_LIST_HEAD((struct list_head *)(handle + 0x16c));
			INIT_LIST_HEAD((struct list_head *)(handle + 0x174));
			INIT_LIST_HEAD((struct list_head *)(handle + 0x17c));
			INIT_LIST_HEAD(free_list);
			*(int *)(handle + 0x60) = -1;
			*(u32 *)(handle + 0x74) = 0;
			*(int *)(handle + 0x54) = -1;
			*(int *)(handle + 0x7c) = -1;
			*(int *)(handle + 0x78) = -1;
			*(int *)(handle + 0x80) = -1;
			*(u8 *)(handle + 0x84) = 0;
			*(int *)(handle + 0x88) = -1;
			*(int *)(handle + 0x8c) = -1;
			*(int *)(handle + 0x90) = -1;
			*(u32 *)(handle + 0x94) = 0;
			*(u32 *)(handle + 0x98) = 0;
			*(u32 *)(handle + 0x9c) = 0;
			*(u32 *)(handle + 0xa0) = 0;
			*(u32 *)(handle + 0xac) = 0;
			*(u32 *)(handle + 0xa4) = 0;
			*(u32 *)(handle + 0xb0) = 0;
			*(u32 *)(handle + 0xb4) = 0;
			*(u32 *)(handle + 0x4c) = 0;
			*(u32 *)(handle + 0x50) = 0;
			*(u32 *)(handle + 0x44) = 0;
			*(u32 *)(handle + 0x48) = 0;
			*(u32 *)(*(char **)(handle + 0x230) + 0x80) = 0;

			for (i = 0; i < 4; i++) {
				char *entry = handle + 0xcc + i * 0x28;

				*(int *)(entry + 4) = -1;
				*(char **)(entry + 0x1c) = src + i * 0x10;
				list_add_tail((struct list_head *)(entry + 0x20),
					      free_list);
			}

			if (!bridge_frame_seen)
				bridge_frame_seen = 1;
		}

		/*
		 * enc_work set: keep a private copy of the info for the encoder,
		 * with all three address pairs set to the fixed bus addresses.
		 */
		if (*(u8 *)(img + 0x44) != 0) {
			char *copy;
			u8 *count;

			if (*(u32 *)(handle + 0x10) == 1) {
				copy = handle + 0x1e4;
				count = (u8 *)(handle + 0x195);
			} else {
				copy = handle + 0x198;
				count = (u8 *)(handle + 0x194);
			}
			memcpy(copy, img, 0x4c);
			*(u32 *)(copy + 0xc) = 0x7f000000;
			*(u32 *)(copy + 0x10) = 0x7e000000;
			*(u32 *)(copy + 0x14) = 0x7f000000;
			*(u32 *)(copy + 0x18) = 0x7e000000;
			*(u32 *)(copy + 0x1c) = 0x7f000000;
			*(u32 *)(copy + 0x20) = 0x7e000000;
			if (*count <= 1)
				*count += 1;
		}

		if (*(u16 *)(img + 0x2c) != 0)
			index = *(u8 *)(img + 0x35);
		else
			index = *(u16 *)(img + 0x30);
		b2e_frame_enqueue(handle, handle + 0xcc + index * 0x28);

		if (*(u32 *)(handle + 0x74) != 0 && is_slice) {
			sent++;
			continue;
		}

		if (list_empty(pending))
			continue;

		/* The newest entry, that is the one just queued. */
		send_info = **(char ***)((char *)pending->prev - 4);
		send_sensor = *(s8 *)send_info;
		send_channel = *(s8 *)(send_info + 1);

		if (*(u32 *)(handle + 0x14) == 1 &&
		    *(u16 *)(send_info + 0x30) != 0 &&
		    *(u32 *)(handle + 0x10) != 1)
			continue;

		if (*(u32 *)(handle + 0x14) == 2) {
			if (bridge_debug_flag)
				printk("\0016send_frame <%d:%d> encode_format[%d] T[%lld]\n",
				       *(int *)(*(char **)(handle + 0x230) + 0x58),
				       *(int *)(*(char **)(handle + 0x230) + 0x5c),
				       *(int *)(handle + 0x10),
				       ktime_to_ms(ktime_get_boottime()));
			send_info = *(u32 *)(handle + 0x10) == 1 ?
				    handle + 0x1e4 : handle + 0x198;
		}
		ret = ak_venc_send_frame(*(void **)(handle + 0xc),
					 (struct comm_src_image_info *)send_info);
		if (ret == 0) {
			*(u32 *)(handle + 0x38) += 1;
			sent++;
		} else {
			if (___ratelimit(&_rs,
					 "bridge_send_first_frame_or_slice_to_encode"))
				printk("%s send frame fail, sensor:%d, chn%d\n",
				       "bridge_send_first_frame_or_slice_to_encode",
				       send_sensor, send_channel);
			/* Counted on failure too, as in the stock code. */
			*(u32 *)(handle + 0x38) += 1;
		}
	}

	if (*(u16 *)(cur + 0x2c) != 0)
		index = *(u8 *)(cur + 0x35);
	else
		index = *(u16 *)(cur + 0x30);
	slot = chn + index * 0x10;

	/* Somebody took the frame and still holds a reference. */
	if (sent != 0 && *(s8 *)(slot + 4) > 0)
		return 0;

	b2e_frame_unref(chn, slot);
	return -EINVAL;
}

static int b2i_quick_start_init(struct b2i_quick_start_info *info)
{
	void __iomem *regs;
	u32 val;

	val = (info->width[0] - 1) | ((info->height[0] - 1) << 16);
	regs = *(void __iomem **)((char *)bridge_context + 0x4b4);
	__raw_writel(val, regs + 0x1c0);
	__raw_writel(val, regs + 0x1c8);
	val = info->crop_x0[0] | (info->crop_y0[0] << 16);
	__raw_writel(val, regs + 0x1c4);
	__raw_writel(val, regs + 0x1cc);
	if (info->encode_mode[0] == 2)
		__raw_writel(0x13, regs + 0x184);
	else if (info->encode_mode[0] == 0)
		__raw_writel(0x10, regs + 0x184);

	val = (info->width[1] - 1) | ((info->height[1] - 1) << 16);
	__raw_writel(val, regs + 0x240);
	__raw_writel(val, regs + 0x248);
	val = info->crop_x0[1] | (info->crop_y0[1] << 16);
	__raw_writel(val, regs + 0x244);
	__raw_writel(val, regs + 0x24c);
	if (info->encode_mode[1] == 2) {
		if ((__raw_readl(regs + 0x20c) >> 16) == 1) {
			__raw_writel(0x423, regs + 0x204);
			__raw_writel(0x123, regs + 0x204);
		} else {
			__raw_writel(0x123, regs + 0x204);
		}
	} else if (info->encode_mode[1] == 0) {
		__raw_writel(0x10, regs + 0x204);
	}
	return 0;
}

int b2e_delete_bridge_channel(void *bridge_handle)
{
	char *c = bridge_handle;
	struct list_head *pos, *n;
	unsigned long flags;
	char *mod;

	printk("\0013%s\n", __func__);

	/* Vendor bug kept: the handle is read before the NULL check. */
	if (*(u32 *)(c + 0x14) == 2 && *(u32 *)(c + 0x10) != 1)
		*(u32 *)(*(char **)((char *)bridge_context + 0x4b4) + 0x184) = 0x10;

	if (c == NULL) {
		printk("\0013%s bridge_handle NULL\n", __func__);
		return -EINVAL;
	}

	/*
	 * Suspected vendor bug kept: a channel found on the global list is
	 * unlinked and freed at once, without the frame and current-handle
	 * cleanup below. That cleanup runs only for a handle not on the list.
	 */
	list_for_each_safe(pos, n,
			   (struct list_head *)((char *)bridge_context + 0x4ac)) {
		if (c == (char *)pos - 4) {
			list_del_init(pos);
			vfree(c);
			return 0;
		}
	}

	list_for_each_safe(pos, n, (struct list_head *)(c + 0x16c))
		b2e_frame_requeue(c, (char *)pos - 0x20);
	list_for_each_safe(pos, n, (struct list_head *)(c + 0x174))
		b2e_frame_requeue(c, (char *)pos - 0x20);
	list_for_each_safe(pos, n, (struct list_head *)(c + 0x17c))
		b2e_frame_requeue(c, (char *)pos - 0x20);

	local_irq_save(flags);
	mod = bridge_context;
	if (c == *(char **)(mod + 0x4a8))
		*(char **)(mod + 0x4a8) = NULL;
	else if (c == *(char **)(mod + 0x4a4))
		*(char **)(mod + 0x4a4) = NULL;
	local_irq_restore(flags);

	printk("\0013%s input#%d,chn#%d\n", __func__,
	       *(int *)(*(char **)(c + 0x230) + 0x58),
	       *(int *)(*(char **)(c + 0x230) + 0x5c));
	*(u32 *)(*(char **)(c + 0x230) + 0x80) = 0;
	list_del_init((struct list_head *)(c + 4));
	vfree(c);
	return 0;
}

static int b2e_set_bypass(void *bridge_handle, int enable)
{
	char *chn = bridge_handle;
	struct list_head *pos;
	struct list_head *n;
	unsigned long flags;

	if (bridge_debug_flag != 0)
		printk(KERN_INFO "[%s][%d] <%d:%d> encode_format[%d] enable[%d]\n",
		       __func__, 2302,
		       *(int *)(*(char **)(chn + 0x230) + 0x58),
		       *(int *)(*(char **)(chn + 0x230) + 0x5c),
		       *(int *)(chn + 0x10), enable);

	if (enable)
		*(int *)(chn + 0x18c) += 1;
	else
		*(int *)(chn + 0x190) += 1;

	local_irq_save(flags);
	*(u8 *)(chn + 1) = enable != 0;
	if (enable) {
		/* Each list node is at +0x20 of its frame object. */
		list_for_each_safe(pos, n, (struct list_head *)(chn + 0x16c))
			b2e_frame_requeue(chn, (char *)pos - 0x20);
		list_for_each_safe(pos, n, (struct list_head *)(chn + 0x174))
			b2e_frame_requeue(chn, (char *)pos - 0x20);
		list_for_each_safe(pos, n, (struct list_head *)(chn + 0x17c))
			b2e_frame_requeue(chn, (char *)pos - 0x20);
		if (*(int *)(*(char **)(chn + 0x230) + 0x5c) == 0 &&
		    *(int *)(chn + 0x14) == 2 && *(int *)(chn + 0x10) != 1)
			__raw_writel(0x10, *(void __iomem **)((char *)bridge_context + 0x4b4) + 0x184);
	} else {
		*(u32 *)(chn + 0x1c) = 0;
		*(u64 *)(chn + 0x28) = 0;
	}
	local_irq_restore(flags);
	return 0;
}

/*
 * ctx+0x10 is the encode format (1 = MJPEG), ctx+0x14 the bridge mode,
 * ctx+0x230 the per-channel block (+0x5c = channel index).
 */
int b2e_get_bridge_channel_state(void *bridge_handle)
{
	char *c = bridge_handle;
	char *regs;
	u32 offset;
	int channel;
	int state;

	if (c == NULL) {
		printk("\0013%s bridge_handle NULL\n", __func__);
		return -EINVAL;
	}

	channel = *(int *)(*(char **)(c + 0x230) + 0x5c);
	if (*(u32 *)(c + 0x10) == 1) {
		regs = *(char **)((char *)bridge_context + 0x4b4);
		if (channel == 0)
			offset = 0x80;
		else if (channel == 1)
			offset = 0x200;
		else
			offset = 0x400;
	} else {
		regs = *(char **)((char *)bridge_context + 0x4b4);
		if (channel == 0)
			offset = 0;
		else if (channel == 1)
			offset = 0x200;
		else
			offset = 0x400;
	}

	/*
	 * Vendor bug kept: state has no value if the register field is outside
	 * 1..10 (the stock code returns whatever r1 held on entry).
	 */
	switch (*(int *)(regs + offset + 0x18c) >> 16) {
	case 1:
		state = 0;
		break;
	case 2:
		state = 1;
		break;
	case 3:
		state = 2;
		break;
	case 4:
		state = 3;
		break;
	case 5:
	case 6:
	case 7:
	case 8:
		state = 4;
		break;
	case 9:
	case 10:
		state = 5;
		break;
	}

	if (*(u32 *)(c + 0x14) != 2)
		return state;

	if (*(u32 *)(c + 0x10) == 1)
		return *(u8 *)(c + 0x195) ? 5 : 3;
	return *(u8 *)(c + 0x194) ? 5 : 3;
}

/* bridge_handle is not used; the type is the vendor B2E_CB_GATE_INIT callback. */
static int b2e_gate_init(void *bridge_handle)
{
	char *mod = bridge_context;
	void __iomem *regs = *(void __iomem **)(mod + 0x4b4);
	u32 val;

	__raw_writel(__raw_readl(regs + 0x184) | 0x400, regs + 0x184);
	__raw_writel(__raw_readl(regs + 0x204) | 0x400, regs + 0x204);
	__raw_writel(0, regs + 0x80);
	__raw_writel(0x80000000, regs + 0x88);
	*(u32 *)(mod + 0x500) = 0;
	__raw_writel(0x00030100, regs + 0x98);
	__raw_writel(0xffffffff, regs + 0x9c);
	__raw_writel(0x7f000000, regs + 0x100);
	__raw_writel(0x7e000000, regs + 0x108);
	__raw_writel(0x7d000000, regs + 0x300);
	__raw_writel(0x7c000000, regs + 0x308);
	__raw_writel(0x7b000000, regs + 0x500);
	__raw_writel(0x7a000000, regs + 0x508);
	__raw_writel(0x01000000, regs + 0x104);
	__raw_writel(0x01000000, regs + 0x10c);
	__raw_writel(0x10, regs + 0x184);
	__raw_writel(0x01000000, regs + 0x304);
	__raw_writel(0x01000000, regs + 0x30c);
	__raw_writel(0x10, regs + 0x384);
	__raw_writel(0x01000000, regs + 0x504);
	__raw_writel(0x01000000, regs + 0x50c);
	__raw_writel(0x10, regs + 0x584);
	__raw_writel(0x10, regs + 0x204);
	__raw_writel((__raw_readl(regs + 0xa0) & ~0x00070000) | 0x00010000,
		     regs + 0xa0);
	__raw_writel(__raw_readl(regs + 0x90), regs + 0x90);

	if (*(u8 *)(mod + 0x51c) != 0) {
		printk(KERN_INFO "[%s][%d] restore\n", __func__, 2485);
		mod = bridge_context;
		*(u8 *)(mod + 0x51c) = 0;
		regs = *(void __iomem **)(mod + 0x4b4);
		__raw_writel(0x00020002, regs + 0x180);
		val = *(u32 *)(mod + 0x50c);
		__raw_writel(val, regs + 0x1c0);
		__raw_writel(val, regs + 0x1c8);
		val = *(u32 *)(mod + 0x514);
		__raw_writel(val, regs + 0x1c4);
		__raw_writel(val, regs + 0x1cc);
		__raw_writel(*(u32 *)(mod + 0x504), regs + 0x184);
		__raw_writel(0x00170007, regs + 0x200);
		val = *(u32 *)(mod + 0x510);
		__raw_writel(val, regs + 0x240);
		__raw_writel(val, regs + 0x248);
		val = *(u32 *)(mod + 0x518);
		__raw_writel(val, regs + 0x244);
		__raw_writel(val, regs + 0x24c);
		__raw_writel(*(u32 *)(mod + 0x508), regs + 0x204);
	}
	return 0;
}

void b2e_latch_src_params(void)
{
	char *ctx;
	char *src;

	ctx = bridge_context;
	*(u8 *)(ctx + 0x51c) = 1;
	src = *(char **)(ctx + 0x4b4);
	*(u32 *)(ctx + 0x504) = *(u32 *)(src + 0x184);
	*(u32 *)(ctx + 0x508) = *(u32 *)(src + 0x204);
	*(u32 *)(ctx + 0x50c) = *(u32 *)(src + 0x1c0);
	*(u32 *)(ctx + 0x510) = *(u32 *)(src + 0x240);
	*(u32 *)(ctx + 0x514) = *(u32 *)(src + 0x1c4);
	*(u32 *)(ctx + 0x518) = *(u32 *)(src + 0x244);
}

/*
 * Inlined into ak_bridge_interrupt in the stock module. Its name is the
 * __func__ string that every rate limit check and log line here passes.
 * bridge+0x4bc..0x4f8 are the event counters, bridge+0x4b4 the registers.
 */
static inline void check_irq_status_error(u32 status)
{
	void __iomem *regs;
	u32 val;

	if (status == 0)
		return;

	if (status & 0x10000000) {
		*(u32 *)((char *)bridge_context + 0x4bc) += 1;
		pr_info_ratelimited("VENC_BRIDGE_FSB_RT_TIMEOUT\n");
	}
	if (status & 0x4000000) {
		*(u32 *)((char *)bridge_context + 0x4c0) += 1;
		pr_info_ratelimited("VENC_BRIDGE_FSB_FW_DROP_FRAME\n");

		regs = *(void __iomem **)((char *)bridge_context + 0x4b4);
		val = __raw_readl(regs + 0x9c);
		if (val & 0x4000000) {
			b2e_latch_src_params();
			ak_venc_encoder_reset_hw();
		}
		regs = *(void __iomem **)((char *)bridge_context + 0x4b4);
		__raw_writel(val & ~0x4000000, regs + 0x9c);
	}
	if (status & 0x2000000) {
		*(u32 *)((char *)bridge_context + 0x4c4) += 1;
		pr_info_ratelimited("VENC_BRIDGE_FSB_FW_DECODE_ERR\n");
	}
	if (status & 0x1000000) {
		*(u32 *)((char *)bridge_context + 0x4c8) += 1;
		pr_info_ratelimited("VENC_BRIDGE_FSB_FW_TIMEOUT\n");
	}
	if (status & 0x100000) {
		*(u32 *)((char *)bridge_context + 0x4cc) += 1;
		pr_info_ratelimited("VENC_BRIDGE_FRAME_CORRUPT_CH3_CORE_1 fun:%s line:%d\n",
				    __func__, 2714);
		frame_corrupt(0x14);
	}
	if (status & 0x40000) {
		*(u32 *)((char *)bridge_context + 0x4d0) += 1;
		pr_info_ratelimited("VENC_BRIDGE_FRAME_CORRUPT_CH2_CORE_1 fun:%s line:%d\n",
				    __func__, 2720);
		frame_corrupt(0x12);
	}
	if (status & 0x20000) {
		*(u32 *)((char *)bridge_context + 0x4d4) += 1;
		pr_info_ratelimited("VENC_BRIDGE_FRAME_CORRUPT_CH1_CORE_2 fun:%s line:%d\n",
				    __func__, 2726);
		frame_corrupt(0x11);
	}
	if (status & 0x10000) {
		*(u32 *)((char *)bridge_context + 0x4d8) += 1;
		pr_info_ratelimited("VENC_BRIDGE_FRAME_CORRUPT_CH1_CORE_1 fun:%s line:%d\n",
				    __func__, 2732);
		frame_corrupt(0x10);
	}
	if (status & 0x1000) {
		*(u32 *)((char *)bridge_context + 0x4dc) += 1;
		pr_info_ratelimited("VENC_BRIDGE_FRAME_MISS_CH3_CORE_1\n");
	}
	if (status & 0x400) {
		*(u32 *)((char *)bridge_context + 0x4e0) += 1;
		pr_info_ratelimited("VENC_BRIDGE_FRAME_MISS_CH2_CORE_1\n");
	}
	if (status & 0x200) {
		*(u32 *)((char *)bridge_context + 0x4e4) += 1;
		pr_info_ratelimited("VENC_BRIDGE_FRAME_MISS_CH1_CORE_2\n");
	}
	if (status & 0x100) {
		*(u32 *)((char *)bridge_context + 0x4e8) += 1;
		pr_info_ratelimited("VENC_BRIDGE_FRAME_MISS_CH1_CORE_1\n");
	}
	if (status & 0x10) {
		*(u32 *)((char *)bridge_context + 0x4ec) += 1;
		pr_info_ratelimited("VENC_BRIDGE_HALTED_CH3_CORE_1\n");
	}
	if (status & 0x4) {
		*(u32 *)((char *)bridge_context + 0x4f0) += 1;
		pr_info_ratelimited("VENC_BRIDGE_HALTED_CH2_CORE_1\n");
	}
	if (status & 0x2) {
		*(u32 *)((char *)bridge_context + 0x4f4) += 1;
		pr_info_ratelimited("VENC_BRIDGE_HALTED_CH1_CORE_2\n");
	}
	if (status & 0x1) {
		*(u32 *)((char *)bridge_context + 0x4f8) += 1;
		pr_info_ratelimited("VENC_BRIDGE_HALTED_CH1_CORE_1\n");
	}

	*(u32 *)((char *)bridge_context + 0x500) = 4;
}

/*
 * Register +0x90 is the normal interrupt status, +0x94 the error status; both
 * are written back at the end to acknowledge them. bridge+0x500 records the
 * last event (4 error, 3 status bits 8-9, 2 status bits 16-17), a later test
 * overwriting an earlier one.
 *
 * Uncertain: the meaning of registers +0x18c and +0x20c. The stock code reads
 * them and drops the values, so the reads are kept as volatile accesses.
 */
irqreturn_t ak_bridge_interrupt(int irq, void *dev_id)
{
	void __iomem *regs = *(void __iomem **)((char *)bridge_context + 0x4b4);
	u32 status;
	u32 error_status;

	status = __raw_readl(regs + 0x90);
	error_status = __raw_readl(regs + 0x94);
	__raw_readl(regs + 0x18c);
	__raw_readl(regs + 0x20c);

	check_irq_status_error(error_status);

	if (status & 0x300)
		*(u32 *)((char *)bridge_context + 0x500) = 3;

	if (status & 0x30000) {
		char *mod = bridge_context;

		*(int *)(mod + 0x4fc) = ak_isp_get_main_channel_capturing_id();
		*(u32 *)((char *)bridge_context + 0x500) = 2;
	}

	regs = *(void __iomem **)((char *)bridge_context + 0x4b4);
	__raw_writel(status, regs + 0x90);
	__raw_writel(error_status, regs + 0x94);
	return IRQ_HANDLED;
}

/*
 * ctx+0x10 is the encode format (1 = MJPEG), ctx+0x14 the bridge mode (the
 * vendor's AK_BridgeMode: 0 bypass, 1 blocking, 2 full control), ctx+0x230 the
 * per-channel block (+0x58 sensor index, +0x5c channel index, +0x60/+0x64 width
 * and height, +0x6c slice count).
 * start points to the vendor's struct b2e_start_info: +0 slice_index,
 * +4 frame_index, +8 missing, +0xc enc_mode.
 * Frames: +0 frame index, +4 slice index, +8 buffer count (u8), +9 buffer
 * index (u8), +0x1c pointer to the image info pointer, +0x20 list node.
 * Lists: +0x16c ready, +0x174 held by the encoder, +0x17c dropped.
 *
 * Uncertain: the field meanings above are inferred from use, as is the vendor's
 * helper structure. The binary inlines at least bridge_hold_block() here; its
 * name comes from the string that the frame index warning passes.
 */
int b2e_encode_start(void *ctx, void *start)
{
	char *c = ctx;
	char *info = start;
	char *chn = *(char **)(c + 0x230);
	int channel = *(int *)(chn + 0x5c);
	struct list_head *pos, *n;
	void __iomem *regs;
	unsigned long flags;
	char *mod;
	u32 off;
	u32 size;
	u32 origin;
	int missing = 0;
	int ret = 0;

	if (bridge_debug_flag)
		printk("\0016[BRG]EStr#%d<%d:%d> encode_format[%d] T[%lld]\n",
		       1758,
		       *(int *)(*(char **)(c + 0x230) + 0x58),
		       *(int *)(*(char **)(c + 0x230) + 0x5c),
		       *(int *)(c + 0x10),
		       ktime_to_ms(ktime_get_boottime()));

	local_irq_save(flags);

	if (*(u8 *)c == 0)
		goto err_missing;

	if (*(u32 *)(c + 0x74) == 0) {
		*(u32 *)(c + 0x74) = 1;
		if (*(u32 *)(c + 0x10) != 1) {
			regs = *(void __iomem **)((char *)bridge_context + 0x4b4);
			if (channel == 0)
				off = 0;
			else if (channel == 1)
				off = 0x200;
			else
				off = 0x400;

			__raw_writel(0x00020002, regs + (off + 0x180));
			chn = *(char **)(c + 0x230);
			size = (*(u32 *)(chn + 0x60) - 1) |
			       ((*(u32 *)(chn + 0x64) - 1) << 16);
			__raw_writel(size, regs + (off + 0x1c0));
			__raw_writel(0, regs + (off + 0x1c4));
			__raw_writel(size, regs + (off + 0x1c8));
			__raw_writel(0, regs + (off + 0x1cc));
			if (*(u32 *)(c + 0x14) == 2)
				__raw_writel(0x13, regs + (off + 0x184));
			else if (*(u32 *)(c + 0x14) == 0)
				__raw_writel(0x10, regs + (off + 0x184));
		} else if (channel == 0) {
			regs = *(void __iomem **)((char *)bridge_context + 0x4b4);
			__raw_writel(0x00170007, regs + 0x200);
			if (*(u8 *)(c + 0xb8) != 0) {
				/* crop: +0xbc left, +0xc0 top, +0xc4 width, +0xc8 height */
				size = (*(u32 *)(c + 0xc4) - 1) |
				       ((*(u32 *)(c + 0xc8) - 1) << 16);
				__raw_writel(size, regs + 0x240);
				origin = *(u32 *)(c + 0xbc) |
					 (*(u32 *)(c + 0xc0) << 16);
				__raw_writel(origin, regs + 0x244);
				__raw_writel(size, regs + 0x248);
				__raw_writel(origin, regs + 0x24c);
			} else {
				chn = *(char **)(c + 0x230);
				size = (*(u32 *)(chn + 0x60) - 1) |
				       ((*(u32 *)(chn + 0x64) - 1) << 16);
				__raw_writel(size, regs + 0x240);
				__raw_writel(0, regs + 0x244);
				__raw_writel(size, regs + 0x248);
				__raw_writel(0, regs + 0x24c);
			}
			if (*(u32 *)(c + 0x14) == 2) {
				if (__raw_readl(regs + 0x20c) >> 16 == 1) {
					__raw_writel(0x423, regs + 0x204);
					__raw_writel(0x123, regs + 0x204);
				} else {
					__raw_writel(0x123, regs + 0x204);
				}
			} else if (*(u32 *)(c + 0x14) == 0) {
				__raw_writel(0x10, regs + 0x204);
			}
		}
	}

	/* Only MJPEG in blocking mode starts from the caller's slice index. */
	if (*(u32 *)(c + 0x10) == 1 && *(u32 *)(c + 0x14) == 1)
		*(int *)(c + 0x78) = *(int *)info - 1;
	else
		*(int *)(c + 0x78) = -1;
	*(u32 *)(c + 0x54) = *(u32 *)(info + 4);

	if (*(u32 *)(c + 0x14) != 2) {
		chn = *(char **)(c + 0x230);
		list_for_each_safe(pos, n, (struct list_head *)(c + 0x16c)) {
			char *frame = (char *)pos - 0x20;

			if (*(u32 *)(c + 0x14) == 1) {
				int next = *(int *)(c + 0x78) + 1;

				if (next == *(int *)(chn + 0x6c))
					break;

				if (next != *(int *)(frame + 4)) {
					/* Not the next slice: drop it. */
					if (*(u8 *)(c + 0x84) == 0 &&
					    *(int *)(c + 0x78) >= 0) {
						*(u8 *)(c + 0x84) = 1;
						*(int *)(c + 0x8c) = next;
						*(u32 *)(c + 0x90) = *(u32 *)(c + 0x54);
						*(u32 *)(c + 0x94) += 1;
						missing = 1;
					}
					list_move_tail(pos, (struct list_head *)(c + 0x17c));
					*(u32 *)(c + 0x4c) += 1;
					continue;
				}

				*(u8 *)(frame + 9) =
					(next + *(int *)(c + 0x64) + 1) %
					*(u8 *)(frame + 8);

				if (*(int *)(c + 0x58) > *(int *)(c + 0x5c) &&
				    *(u32 *)(c + 0x10) != 1 &&
				    *(u8 *)(frame + 9) ==
				    ((__raw_readl(*(void __iomem **)((char *)bridge_context + 0x4b4) +
						  0x28) >> 2) & 3)) {
					/* Probably the buffer the hardware is writing: drop it. */
					if (*(u8 *)(c + 0x84) == 0) {
						*(u8 *)(c + 0x84) = 1;
						*(int *)(c + 0x8c) = *(int *)(c + 0x78) + 1;
						*(u32 *)(c + 0x90) = *(u32 *)(c + 0x54);
						*(u32 *)(c + 0xa0) += 1;
						missing = 1;
					}
					list_move_tail(pos, (struct list_head *)(c + 0x17c));
					*(u32 *)(c + 0x50) += 1;
					continue;
				}

				*(int *)(c + 0x78) += 1;
				*(u32 *)(c + 0x7c) = *(u8 *)(frame + 9);
				*(u32 *)(c + 0x80) = *(u8 *)(frame + 9);
			} else {
				char *image = *(char **)*(void **)(frame + 0x1c);

				if (*(u32 *)(image + 8) != *(u32 *)(c + 0x54))
					printk("\0013%s WARNING frame no frame_index:%u\n",
					       "bridge_hold_block",
					       *(u32 *)(image + 8));
			}

			list_move_tail(pos, (struct list_head *)(c + 0x174));
			*(u32 *)(c + 0x54) = *(u32 *)frame;

			/* Only a non-MJPEG format in blocking mode takes more than one entry. */
			if (*(u32 *)(c + 0x14) != 1 || *(u32 *)(c + 0x10) == 1)
				break;
		}

		if (missing) {
			pr_debug("%s bridge_send_holding_frame_index_to_encode error\n",
				 __func__);
			ret = -EINVAL;
		}
	}

	if (*(u32 *)(c + 0x10) != 1) {
		*(u32 *)(c + 0x74) = 1;
		*(char **)((char *)bridge_context + 0x4a4) = c;
	} else {
		if (*(u32 *)(c + 0x14) != 1)
			*(u32 *)(c + 0x74) = 1;
		*(char **)((char *)bridge_context + 0x4a8) = c;
	}

	if (*(u32 *)(c + 0x14) == 2) {
		mod = bridge_context;
		if ((*(u32 *)(mod + 0x500) != 2 ||
		     *(int *)(mod + 0x4fc) != *(int *)(*(char **)(c + 0x230) + 0x58)) &&
		    *(u32 *)(c + 0x10) != 1)
			goto err_missing;
	}
	goto out;

err_missing:
	missing = 1;
	ret = -EINVAL;
out:
	*(int *)(info + 8) = missing;
	if (missing)
		*(u32 *)(c + 0xa4) += 1;
	*(u32 *)(c + 0x3c) += 1;
	local_irq_restore(flags);

	if (!missing) {
		*(u32 *)(c + 0xa8) = 0;
	} else {
		s64 now = ktime_to_ms(ktime_get_boottime());

		mod = bridge_context;
		printk("\0016[%lld]missing. sm[%d] cap-id[%d]. sensor_index[%d] miss_cnt[%d]\n",
		       now, *(int *)(mod + 0x500), *(int *)(mod + 0x4fc),
		       *(int *)(*(char **)(c + 0x230) + 0x58),
		       *(int *)(c + 0xa8));
		if (*(u32 *)(c + 0xa8) > 3) {
			b2e_latch_src_params();
			ak_venc_encoder_reset_hw();
			*(u32 *)(c + 0xa8) = 0;
		}
		*(u32 *)(c + 0xa8) += 1;
	}

	*(u32 *)(info + 0xc) = *(u32 *)(c + 0x14) == 2;
	return ret;
}

/* encode_format: 1 is MJPEG_ENC_TYPE; the stock code treats all others as HEVC. */
void b2e_gate_soft_reset(int encode_format)
{
	void __iomem *regs;
	char *mod;
	u32 off;
	int clk_bit;
	int reset_bit;

	if (encode_format == 1) {
		pr_info_ratelimited("MJPEG_ENC_TYPE fun:%s line:%d\n",
				    __func__, 2373);
		off = 0x80;
		clk_bit = 9;
		reset_bit = 17;
	} else {
		pr_info_ratelimited("HEVC_ENC_TYPE fun:%s line:%d\n",
				    __func__, 2380);
		off = 0;
		clk_bit = 8;
		reset_bit = 16;
	}

	mod = bridge_context;
	*(u32 *)(mod + 0x500) = 0;
	regs = *(void __iomem **)(mod + 0x4b4);
	__raw_writel(__raw_readl(regs + off + 0x184) | 0x400,
		     regs + off + 0x184);
	__raw_writel(__raw_readl(regs + 0x80) & ~(1 << clk_bit), regs + 0x80);
	__raw_writel(__raw_readl(regs + 0x9c) | (1 << reset_bit), regs + 0x9c);
}

u32 cal_gate_offset(int arg1, int arg2)
{
	if (arg1 == 0) {
		if (arg2 == 1)
			return 0;
		return 0x80;
	}
	if (arg1 == 1)
		return 0x200;
	return 0x400;
}

static int bridge_proc_open(struct inode *inode, struct file *file)
{
	return single_open(file, bridge_proc_show, bridge_proc_data);
}

/*
 * m->private is the bridge object: 3 sensors of 0x18c bytes, each with 3 isp
 * channels of 0x84 bytes. chn+0x50 heads the list of bridge handles, whose node
 * is at handle+4. Handle fields: +1 bypass flag, +0x10 encode format (0 H264,
 * 1 MJPG, 2 H265), +0x16c list of cached frames.
 *
 * Uncertain: the "FrameCtrl,Frame,Drop,FpsUs" fields are known only by their
 * position in the format (+0x18 > 0, +0x1c, +0x34, +0x18).
 */
int bridge_proc_show(struct seq_file *m, void *v)
{
	char *sensor = m->private;
	char *chn;
	char *c;
	char *mod;
	const char *format;
	struct list_head *head, *pos, *frame;
	char buf[30];
	int frame_ctrl;
	int count;
	int i, j, k;

	for (i = 0; i < 3; i++, sensor += 0x18c) {
		for (j = 0, chn = sensor; j < 3; j++, chn += 0x84) {
			head = (struct list_head *)(chn + 0x50);

			if (!list_empty(head)) {
				seq_printf(m, "\n");
				seq_printf(m, "-----------------Bridge Information---------------------------------------\n");
				seq_printf(m, "\n");
				seq_printf(m, "%8s", "ID");
				seq_printf(m, "%s", "  ");
				seq_printf(m, "%8s", "Bypass");
				seq_printf(m, "%s", "  ");
				seq_printf(m, "%42s", "FrameCtrl,Frame,Drop,FpsUs");
				seq_printf(m, "%s", "  ");
				seq_printf(m, "%6s", "Enc");
				seq_printf(m, "%s", "  ");
				seq_printf(m, "%12s", "NotifyCnt");
				seq_printf(m, "%s", "  ");
				seq_printf(m, "%12s", "NumCache");
				seq_printf(m, "%s", "  ");
				seq_printf(m, "%12s", "StartCnt");
				seq_printf(m, "%s", "  ");
				seq_printf(m, "%12s", "FinishCnt");
				seq_printf(m, "%s", "  ");
				seq_printf(m, "%12s", "PFLBrgBlk");
				seq_printf(m, "%s", "  ");
				seq_printf(m, "%12s", "PFLFetchA");
				seq_printf(m, "%s", "  ");
				seq_printf(m, "%12s", "PFLRdyVA");
				seq_printf(m, "%s", "  ");
				seq_printf(m, "%12s", "PFLRdyBrgB");
				seq_printf(m, "%s", "  ");
				seq_printf(m, "%12s", "BypassEN");
				seq_printf(m, "%s", "  ");
				seq_printf(m, "%12s", "BypassDis");
				seq_printf(m, "\n");
			}

			k = 0;
			list_for_each(pos, head) {
				c = (char *)pos - 4;
				frame_ctrl = *(int *)(c + 0x18);

				snprintf(buf, sizeof(buf), "%d,%d,%d", i, j, k);
				seq_printf(m, "%8s", buf);
				seq_printf(m, "%s", "  ");
				seq_printf(m, "%8s", *(u8 *)(c + 1) ? "EN" : "DIS");
				seq_printf(m, "%s", "  ");
				snprintf(buf, sizeof(buf), "%s,%u,%u,%d",
					 frame_ctrl > 0 ? "EN" : "DIS",
					 *(u32 *)(c + 0x1c), *(u32 *)(c + 0x34),
					 *(int *)(c + 0x18));
				seq_printf(m, "%42s", buf);
				seq_printf(m, "%s", "  ");

				switch (*(u32 *)(c + 0x10)) {
				case 0:
					format = "H264";
					break;
				case 1:
					format = "MJPG";
					break;
				case 2:
					format = "H265";
					break;
				default:
					format = "UNKW";
					break;
				}
				seq_printf(m, "%6s", format);
				seq_printf(m, "%s", "  ");
				seq_printf(m, "%12u", *(u32 *)(c + 0x38));
				seq_printf(m, "%s", "  ");

				count = 0;
				list_for_each(frame, (struct list_head *)(c + 0x16c))
					count++;
				seq_printf(m, "%12d", count);
				seq_printf(m, "%s", "  ");
				seq_printf(m, "%12u", *(u32 *)(c + 0x3c));
				seq_printf(m, "%s", "  ");
				seq_printf(m, "%12u", *(u32 *)(c + 0x40));
				seq_printf(m, "%s", "  ");
				seq_printf(m, "%12d", *(int *)(c + 0x64));
				seq_printf(m, "%s", "  ");
				seq_printf(m, "%12x", *(u32 *)(c + 0x68));
				seq_printf(m, "%s", "  ");
				seq_printf(m, "%12x", *(u32 *)(c + 0x6c));
				seq_printf(m, "%s", "  ");
				seq_printf(m, "%12d", *(int *)(c + 0x70));
				seq_printf(m, "%s", "  ");
				seq_printf(m, "%12d", *(int *)(c + 0x18c));
				seq_printf(m, "%s", "  ");
				seq_printf(m, "%12d", *(int *)(c + 0x190));
				seq_printf(m, "\n");
				k++;
			}

			if (!list_empty(head)) {
				seq_printf(m, "\n");
				seq_printf(m, "-----------------Debug Information---------------------------------------\n");
				seq_printf(m, "\n");
				seq_printf(m, "%8s", "ID");
				seq_printf(m, "%s", "  ");
				seq_printf(m, "%20s", "RefErrCnt");
				seq_printf(m, "%s", "  ");
				seq_printf(m, "%20s", "OverwriteCount1");
				seq_printf(m, "%s", "  ");
				seq_printf(m, "%20s", "DangerCount1");
				seq_printf(m, "%s", "  ");
				seq_printf(m, "%20s", "Drop1Count");
				seq_printf(m, "%s", "  ");
				seq_printf(m, "%20s", "Drop2Count");
				seq_printf(m, "%s", "  ");
				seq_printf(m, "%20s", "ImgDataDirty");
				seq_printf(m, "%s", "  ");
				seq_printf(m, "%20s", "ImgDataClean");
				seq_printf(m, "\n");
			}

			k = 0;
			list_for_each(pos, head) {
				c = (char *)pos - 4;

				snprintf(buf, sizeof(buf), "%d,%d,%d", i, j, k);
				seq_printf(m, "%8s", buf);
				seq_printf(m, "%s", "  ");
				/* This count belongs to the isp channel, not the handle. */
				seq_printf(m, "%20u", *(u32 *)(chn + 0x74));
				seq_printf(m, "%s", "  ");
				seq_printf(m, "%20u", *(u32 *)(c + 0x44));
				seq_printf(m, "%s", "  ");
				seq_printf(m, "%20u", *(u32 *)(c + 0x48));
				seq_printf(m, "%s", "  ");
				seq_printf(m, "%20u", *(u32 *)(c + 0x4c));
				seq_printf(m, "%s", "  ");
				seq_printf(m, "%20u", *(u32 *)(c + 0x50));
				seq_printf(m, "%s", "  ");
				seq_printf(m, "%20u", *(u32 *)(c + 0xb0));
				seq_printf(m, "%s", "  ");
				seq_printf(m, "%20u", *(u32 *)(c + 0xb4));
				seq_printf(m, "\n");
				k++;
			}

			if (!list_empty(head)) {
				k = 0;
				list_for_each(pos, head) {
					snprintf(buf, sizeof(buf), "\n ID: %d,%d,%d",
						 i, j, k);
					seq_printf(m, "%8s\n", buf);
					/* A module-wide count, the same for every handle. */
					mod = bridge_proc_data;
					seq_printf(m, "\t%s:\t%u\n", "FsbFwDropFrame",
						   *(u32 *)(mod + 0x4c0));
					k++;
				}
			}

			if (i != 2 && j != 2)
				seq_printf(m, "\n");
		}
	}

	seq_printf(m, "\n");
	seq_printf(m, "-----------------Bridge IrqError---------------------------------------\n");
	seq_printf(m, "\n");
	/* The stock code reloads bridge_proc_data before each line. */
	seq_printf(m, "\t%s:\t%u\n", "FsbRtTimeout",
		   *(u32 *)((char *)bridge_proc_data + 0x4bc));
	seq_printf(m, "\t%s:\t%u\n", "FsbFwDropFrame",
		   *(u32 *)((char *)bridge_proc_data + 0x4c0));
	seq_printf(m, "\t%s:\t%u\n", "FsbFwDecodeERR",
		   *(u32 *)((char *)bridge_proc_data + 0x4c4));
	seq_printf(m, "\t%s:\t%u\n", "FsbFwTimeout",
		   *(u32 *)((char *)bridge_proc_data + 0x4c8));
	seq_printf(m, "\t%s:\t%u\n", "FrameCorruptCH3Core1",
		   *(u32 *)((char *)bridge_proc_data + 0x4cc));
	seq_printf(m, "\t%s:\t%u\n", "FrameCorruptCH2Core1",
		   *(u32 *)((char *)bridge_proc_data + 0x4d0));
	seq_printf(m, "\t%s:\t%u\n", "FrameCorruptCH1Core2",
		   *(u32 *)((char *)bridge_proc_data + 0x4d4));
	seq_printf(m, "\t%s:\t%u\n", "FrameCorruptCH1Core1",
		   *(u32 *)((char *)bridge_proc_data + 0x4d8));
	seq_printf(m, "\t%s:\t%u\n", "FrameMissCH3Core1",
		   *(u32 *)((char *)bridge_proc_data + 0x4dc));
	seq_printf(m, "\t%s:\t%u\n", "FrameMissCH2Core1",
		   *(u32 *)((char *)bridge_proc_data + 0x4e0));
	seq_printf(m, "\t%s:\t%u\n", "FrameMissCH1Core2",
		   *(u32 *)((char *)bridge_proc_data + 0x4e4));
	seq_printf(m, "\t%s:\t%u\n", "FrameMissCH1Core1",
		   *(u32 *)((char *)bridge_proc_data + 0x4e8));
	seq_printf(m, "\t%s:\t%u\n", "HaltedCH3Core1",
		   *(u32 *)((char *)bridge_proc_data + 0x4ec));
	seq_printf(m, "\t%s:\t%u\n", "HaltedCH2Core1",
		   *(u32 *)((char *)bridge_proc_data + 0x4f0));
	seq_printf(m, "\t%s:\t%u\n", "HaltedCH1Core2",
		   *(u32 *)((char *)bridge_proc_data + 0x4f4));
	seq_printf(m, "\t%s:\t%u\n", "HaltedCH1Core1",
		   *(u32 *)((char *)bridge_proc_data + 0x4f8));
	return 0;
}

int umap_bridge_init(void *bridge)
{
	bridge_proc_root = umap_root_dir();
	printk(KERN_ERR "%s\n", __func__);
	if (bridge_proc_root == NULL) {
		printk(KERN_ERR "%s umap_root_dir is NULL\n", __func__);
		return -ENOMEM;
	}
	if (bridge == NULL) {
		printk(KERN_ERR "%s ak_bridge is NULL\n", __func__);
		return -ENOMEM;
	}
	bridge_proc_data = bridge;
	*(struct proc_dir_entry **)((char *)bridge + 0x4b8) =
		proc_create_data("bridge", 0, bridge_proc_root, &bridge_proc_fops, NULL);
	/* The stock code still returns 0 when proc_create fails. */
	if (*(struct proc_dir_entry **)((char *)bridge_proc_data + 0x4b8) == NULL)
		printk(KERN_ERR "%s proc_create fail\n", __func__);
	return 0;
}

int umap_bridge_exit(void)
{
	struct proc_dir_entry *entry;

	if (bridge_proc_data != NULL) {
		entry = *(struct proc_dir_entry **)((char *)bridge_proc_data + 0x4b8);
		if (entry != NULL) {
			proc_remove(entry);
			bridge_proc_root = NULL;
			bridge_proc_data = NULL;
		}
	}
	return 0;
}

int __init init_module(void)
{
	return __platform_driver_register(&ak_venc_bridge_driver, THIS_MODULE);
}

void __exit cleanup_module(void)
{
	platform_driver_unregister(&ak_venc_bridge_driver);
}

/* Handed to ak_isp: index 1 is empty in the stock table. */
void *isp_bridge_callbacks[5] = {
	b2i_pp_chn_init, NULL, b2i_capture_finish, b2i_exception_slice,
	b2i_quick_start_init,
};

/* Handed to ak_venc_adapter. */
void *encoder_bridge_callbacks[17] = {
	b2e_encode_start, b2e_encode_finish, b2e_hw_encode_finish,
	b2e_encode_start_u2k, b2e_encode_finish_u2k, b2e_new_bridge_channel,
	b2e_delete_bridge_channel, b2e_encode_bind_isp_channel,
	b2e_set_encode_channel_fps, b2e_get_encode_channel_fps,
	b2e_get_number_of_frames, b2e_get_next_frame, b2e_set_bypass,
	b2e_set_bridge_channel_crop, b2e_get_bridge_channel_state,
	b2e_gate_soft_reset, b2e_gate_init,
};

static struct device_attribute dev_attr_debug_flag =
	__ATTR(debug_flag, 0644, ak_bridge_debug_flag_show,
	       ak_bridge_debug_flag_store);

static struct attribute *ak_bridge_attrs[] = {
	&dev_attr_debug_flag.attr,
	NULL
};

struct attribute_group ak_bridge_attr_group = {
	.name = "ak_bridge_info",
	.attrs = ak_bridge_attrs,
};

const struct file_operations bridge_proc_fops = {
	.llseek = seq_lseek,
	.read = seq_read,
	.open = bridge_proc_open,
	.release = seq_release,
};

static const struct of_device_id ak_venc_bridge_match_device_table[] = {
	{ .compatible = "anyka,km01a-venc-bridge" },
	{ .compatible = "anyka,ak3918av100-venc-bridge" },
	{ .compatible = "anyka,ak3918ev300l-venc-bridge" },
	{ .compatible = "anyka,ak3918av130-venc-bridge" },
	{ }
};
MODULE_DEVICE_TABLE(of, ak_venc_bridge_match_device_table);

struct platform_driver ak_venc_bridge_driver = {
	.probe = ak_venc_bridge_probe,
	.remove = ak_venc_bridge_remove,
	.driver = {
		.name = "ak_venc_bridge",
		.owner = THIS_MODULE,
		.of_match_table = ak_venc_bridge_match_device_table,
	},
};

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Anyka Microelectronic Ltd.");
MODULE_DESCRIPTION("Anyka venc_bridge driver");
MODULE_VERSION("2.0.08");
