// SPDX-License-Identifier: GPL-2.0
/*
 * ak_pcm for the Anyka AK3918AV130, Linux 4.4.
 * Reconstructed from the machine code of the vendor's ak_pcm.ko, which is
 * published without its source.
 */
#include <linux/bitops.h>
#include <linux/cdev.h>
#include <linux/clk-provider.h>
#include <linux/clk.h>
#include <linux/completion.h>
#include <linux/delay.h>
#include <linux/device.h>
#include <linux/dma-mapping.h>
#include <linux/err.h>
#include <linux/errno.h>
#include <linux/fcntl.h>
#include <linux/fs.h>
#include <linux/gpio.h>
#include <linux/init.h>
#include <linux/io.h>
#include <linux/ioctl.h>
#include <linux/ioport.h>
#include <linux/irqflags.h>
#include <linux/kdev_t.h>
#include <linux/kernel.h>
#include <linux/kobject.h>
#include <linux/ktime.h>
#include <linux/list.h>
#include <linux/lockdep.h>
#include <linux/mm.h>
#include <linux/module.h>
#include <linux/mutex.h>
#include <linux/notifier.h>
#include <linux/of.h>
#include <linux/of_gpio.h>
#include <linux/pinctrl/consumer.h>
#include <linux/platform_device.h>
#include <linux/printk.h>
#include <linux/sched.h>
#include <linux/slab.h>
#include <linux/stddef.h>
#include <linux/string.h>
#include <linux/sysfs.h>
#include <linux/time.h>
#include <linux/timekeeping.h>
#include <linux/types.h>
#include <linux/uaccess.h>
#include <linux/vmalloc.h>
#include <linux/wait.h>
#include <linux/workqueue.h>
#include <linux/module.h>
#include <linux/moduleparam.h>

struct akpcm_runtime;

/* The stock g_ak_snd_card: nine card pointers, which the translations index by
 * byte offset. Entries 0 and 1 start as the DAC and ADC cards; entry 8 holds
 * the PCM context. */
union ak_snd_card_table {
	u8 bytes[36];
	void *card[9];
};
extern union ak_snd_card_table g_ak_snd_card;

/* .bss: log rate-limit counters and state, named by offset where unclear. */
static unsigned int playback_isr_log_count;
static unsigned int playback_prev_pending;
static unsigned int playback_silent_count;
static unsigned int playback_write_log_count;
static void *loopback_device;
static unsigned int loopback_copy_log_count;
static unsigned int loopback_read_log_count;
static unsigned int capture_isr_log_count;
static int adc_full_log_count;
static unsigned int capture_read_log_count;
static struct class *akpcm_class;
static unsigned int akpcm_major;
static void *akpcm_context;
static u8 saved_hp_in;

static u32 mixer_out_source = 7;

static const char *const akpcm_node_suffix[3] = { "p", "c", "l" };

extern int ak_notifier_call_chain(unsigned long action, void *data);
extern const struct attribute_group akpcm_attr_group;
extern struct platform_driver akpcm_driver;
extern const struct file_operations akpcm_fops[3];
extern struct notifier_block akpcm_notifier;
extern u8 l2_alloc(int device);
extern void l2_clr_status(u8 buf_id);
extern void l2_combuf_dma(unsigned long ram_addr, u8 buf_id, unsigned int bytes, int dir, int intr);
extern bool l2_combuf_wait_dma_finish(u8 buf_id);
extern void l2_free(int dev_slct);
extern u8 l2_get_status(u8 buf_id);
extern bool l2_set_dma_callback(u8 id, void (*func)(unsigned long data), unsigned long data);
extern int register_ak_notifier(struct notifier_block *block);
extern int unregister_ak_notifier(struct notifier_block *block);

int snd_card_data_direction(unsigned int type);
int snd_card_register(unsigned int type, void *card);
int snd_card_unregister(int type);
int snd_card_init(void *card);
int snd_card_deinit(void);
int snd_card_prepare(unsigned int type);
int snd_card_release(unsigned int type);
int snd_card_open(unsigned int type);
int snd_card_close(unsigned int type);
int snd_card_resume(unsigned int type);
int snd_card_hwparams(unsigned int type, unsigned int cmd, unsigned int who, unsigned int value);
int snd_card_set_format(unsigned int type, u32 *arg2);
int snd_card_dma_xfer(unsigned int type, unsigned long ram_addr, int bytes);
int snd_card_dma_wait_xfer(unsigned int type, unsigned long ram_addr, int bytes);
int snd_card_dma_set_callback(unsigned int type, void *func, unsigned long data);
int snd_card_dma_status(unsigned int type);
static inline void playback_isr_xfer(u8 *rt);
void playback_isr(unsigned long data);
void stop_work_proc(void *arg1);
int playback_pause(void *stream);
static inline int playback_prepare(void *dev);
static inline int set_playback_param(void *dev, unsigned long arg);
static inline void playback_start_dac(void *dev, u32 src);
static inline void playback_start_dma(void *dev);
static inline int playback_resume(void *dev);
static inline int set_playback_source(void *dev, unsigned long arg);
static inline int set_playback_gain(void *dev, unsigned long arg);
static inline void ak_get_status_value(void *dev);
long playback_ioctl(void *dev, unsigned int cmd, unsigned long arg);
static inline unsigned int playback_write_pending(void *dev, u32 *app_off);
ssize_t playback_write(void *dev, const char __user *buf, size_t count, loff_t *ppos, unsigned int f_flags);
int playback_open(void *dev);
static inline void playback_stop_hw(void *dev);
int playback_close(void *dev);
int loopback_contiguous_avail(void *rt, int count);
static inline void set_loopback_timestamp(void *dev, u32 pos);
int copy_to_loopback(u8 *dma_area, u32 offset, unsigned long actual_rate);
int wake_up_loopback(void);
static inline void get_loopback_timestamp(void *dev);
ssize_t loopback_read(void *dev, char __user *buf, size_t count, loff_t *ppos, unsigned int f_flags);
int loopback_open(void *dev);
int loopback_close(void *dev);
static inline int loopback_prepare(void *dev);
long loopback_ioctl(void *dev, unsigned int cmd, unsigned long arg);
void capture_reset_ptrs(void *arg1);
unsigned int capture_get_avail(void *arg1, u32 *pos_28, u32 *pos_2c);
static inline void set_capture_timestamp(u8 *rt, u32 offset, u32 period_bytes);
static inline void handle_adc_buffer_full_locked(u8 *rt);
void capture_isr(unsigned long data);
int capture_start(void *dev);
void capture_pause(void *stream);
static inline int capture_prepare(void *dev);
static inline int set_capture_param(void *dev, unsigned long arg);
static inline int capture_resume(void *dev);
static inline int set_capture_source(void *dev, unsigned long arg);
static inline void set_capture_gain(void *dev, unsigned long arg);
long capture_ioctl(void *dev, unsigned int cmd, unsigned long arg);
ssize_t capture_read(void *dev, char __user *buf, size_t count, loff_t *ppos, unsigned int f_flags);
int capture_open(void *dev);
int capture_close(void *dev);
void *ak_pcm_find_stream(void *ctx, int key);
ssize_t playback_log_print_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t count);
ssize_t loopback_log_print_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t count);
ssize_t capture_log_print_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t count);
ssize_t capture_log_print_show(struct device *dev, struct device_attribute *attr, char *buf);
ssize_t loopback_log_print_show(struct device *dev, struct device_attribute *attr, char *buf);
ssize_t playback_log_print_show(struct device *dev, struct device_attribute *attr, char *buf);
ssize_t capture_cfg_show(struct device *dev, struct device_attribute *attr, char *buf);
ssize_t loopback_cfg_show(struct device *dev, struct device_attribute *attr, char *buf);
ssize_t playback_cfg_show(struct device *dev, struct device_attribute *attr, char *buf);
ssize_t capture_info_show(struct device *dev, struct device_attribute *attr, char *buf);
ssize_t loopback_info_show(struct device *dev, struct device_attribute *attr, char *buf);
ssize_t playback_info_show(struct device *dev, struct device_attribute *attr, char *buf);
int ak_pcm_sys_init(int *arg1);
int ak_pcm_sys_exit(int *arg1);
int akpcm_loopback_close(struct inode *inode, struct file *file);
int akpcm_loopback_open(struct inode *inode, struct file *file);
long akpcm_loopback_ioctl(struct file *file, unsigned int cmd, unsigned long arg);
ssize_t akpcm_loopback_read(struct file *file, char __user *buf, size_t count, loff_t *ppos);
int akpcm_capture_close(struct inode *inode, struct file *file);
int akpcm_capture_open(struct inode *inode, struct file *file);
long akpcm_capture_ioctl(struct file *file, unsigned int cmd, unsigned long arg);
ssize_t akpcm_capture_read(struct file *file, char __user *buf, size_t count, loff_t *ppos);
int akpcm_playback_close(struct inode *inode, struct file *file);
int akpcm_playback_open(struct inode *inode, struct file *file);
long akpcm_playback_ioctl(struct file *file, unsigned int cmd, unsigned long arg);
ssize_t akpcm_playback_write(struct file *file, const char __user *buf, size_t count, loff_t *ppos);
void akpcm_class_destroy(void);
int akpcm_cdev_setup(struct akpcm_runtime *rt, int snd_type, unsigned int minor);
struct akpcm_runtime *akpcm_runtime_register(struct device_node *np, int snd_dev, int snd_type);
int akpcm_runtime_unregister(struct list_head *rt);
int akpcm_runtime_unregister_all(void *ctx);
int akpcm_notifier_call(struct notifier_block *nb, unsigned long action, void *data);
int akpcm_remove(struct platform_device *pdev);
static inline int akpcm_class_setup(void);
int akpcm_probe(struct platform_device *pdev);
u64 get_current_microsecond(void);
int pcm_clk_enable(struct clk *clk);
void pcm_clk_disable(struct clk *clk);
unsigned long pcm_clk_get_rate(struct clk *clk);
int dac_hw_setformat(void *dev, u32 fmt);
int adc_hw_setformat(void *dev, u32 fmt);
int pdm_hw_setformat(void *dev, u32 fmt);
int pdm_set_channel_mode(unsigned int arg1);
int pdm_open(void);
int pdm_close(void);
int codec_pdm_set_format(u32 arg1, u32 *arg2);
int pdm_sethwparam(void);
void adc2_dac_share_open(void *dev);
void set_hp_in(u32 src);
int set_linein_power(int power);
int set_mic_power(int power);
int get_hp_in(void);
int dac_open(void);
int dac_close(void);
int dac_setformat(u32 arg1, u32 *arg2);
int adc_open(void);
int adc_close(void);
int adc_setformat(u32 arg1, u32 *arg2);
int analog_sethwparam(unsigned int type, unsigned int cmd, unsigned int who, unsigned int value);
int __init init_module(void);
void cleanup_module(void);

/*
 * No symbol in the binary; named from its own log string.
 * Maps a card type to the direction l2_combuf_dma() takes:
 * 1 = RAM to L2 buffer (MEM2BUF), 0 = L2 buffer to RAM (BUF2MEM).
 * Type names below are from the vendor header ak_pcm_uapi.h.
 * Uncertain: types 5..7 (I2S0 loopback, I2S1 recv, PDM recv) are reported as
 * unsupported and get 1, although two of them are receive types. That is what
 * the jump table does; it may be a vendor omission.
 */
int snd_card_data_direction(unsigned int type)
{
	switch (type) {
	case 0: /* SND_CARD_DAC_PLAYBACK */
	case 3: /* SND_CARD_I2S0_SEND */
		return 1;
	case 1: /* SND_CARD_ADC_CAPTURE */
	case 4: /* SND_CARD_I2S0_RECV */
		return 0;
	default:
		printk(KERN_ERR "[%llu]:[%s:%d] error! ERR!Unsupport type! \n",
		       (unsigned long long)ktime_to_ms(ktime_get_boottime()),
		       __func__, 0x98);
		return 1;
	}
}

/* .data+0: g_ak_snd_card, 36 bytes; entries 0..7 are pointers indexed by type */
/*
 * Fills an empty slot only. An occupied slot is left alone and still returns 0.
 * Unlike snd_card_open(), the binary does not range-check type here.
 * Uncertain: the signedness of type, taken from snd_card_open().
 */
int snd_card_register(unsigned int type, void *card)
{
	if (*(void **)(g_ak_snd_card.bytes + type * 4) == NULL) {
		*(void **)(g_ak_snd_card.bytes + type * 4) = card;
		/* 0x70 is the vendor's source line number */
		printk(KERN_INFO "[%llu]:[%s:%d]: @snd_dev#%d 0x%p \n",
		       ktime_to_ms(ktime_get_boottime()), __func__, 0x70,
		       type, card);
	}
	return 0;
}

/* .data+0: g_ak_snd_card, 36 bytes; entries 0..7 are pointers indexed by type */
/*
 * Uncertain: whether the index is signed (taken from the "%d" in the log).
 * The binary does not range-check it. 121 is the vendor's source line.
 */
int snd_card_unregister(int type)
{
	*(void **)(g_ak_snd_card.bytes + type * 4) = NULL;
	printk(KERN_INFO "[%llu]:[%s:%d]: @snd_dev#%d \n",
	       ktime_to_ms(ktime_get_boottime()), __func__, 121, type);
	return 0;
}

/* Module-global card record; the pointer is stored at +0x20. */
int snd_card_init(void *card)
{
	if (card == NULL)
		return -EINVAL;
	*(void **)(g_ak_snd_card.bytes + 0x20) = card;
	return 0;
}

int snd_card_deinit(void)
{
	return 0;
}

/*
 * Allocates the L2 buffer of a card and stores the buffer id in byte 0 of the
 * record. The type, ADDR_DAC, ADDR_ADC and BUF_NULL (0xff) names come from
 * vendor headers.
 * Unlike snd_card_release(), the binary does not check the table entry for
 * NULL before writing through it.
 * Uncertain: the prototype of l2_alloc(), which is outside this module. The
 * U-Boot version takes an enum and returns T_U8. The signedness of type is
 * taken from snd_card_open().
 * 0xd6 is the vendor's source line.
 */
int snd_card_prepare(unsigned int type)
{
	u8 buf_id;

	if (type >= 8)
		return -EINVAL;

	switch (type) {
	case 0: /* SND_CARD_DAC_PLAYBACK */
	case 3: /* SND_CARD_I2S0_SEND */
		buf_id = l2_alloc(9); /* ADDR_DAC */
		break;
	case 1: /* SND_CARD_ADC_CAPTURE */
	case 4: /* SND_CARD_I2S0_RECV */
		buf_id = l2_alloc(14); /* ADDR_ADC */
		break;
	default:
		printk(KERN_ERR "[%llu]:[%s:%d] error! ERR!Unsupport type! \n",
		       (unsigned long long)ktime_to_ms(ktime_get_boottime()),
		       __func__, 0xd6);
		return -EBUSY;
	}

	if (buf_id == 0xff) /* BUF_NULL */
		return -EBUSY;

	**(u8 **)(g_ak_snd_card.bytes + type * 4) = buf_id;
	printk(KERN_INFO "[%llu]:[%s]: DEV %d -> L2: %d \n",
	       (unsigned long long)ktime_to_ms(ktime_get_boottime()),
	       __func__, type, buf_id);
	return 0;
}

/*
 * Frees the L2 buffer of a card and marks its buffer id (byte 0 of the
 * record) as 0xff, which is BUF_NULL in the vendor header ak_l2buf.h. The
 * type, ADDR_DAC and ADDR_ADC names come from vendor headers too.
 * An unsupported type is only logged: the id is still set to 0xff and the
 * function returns 0.
 * Uncertain: the prototype of l2_free(). It is outside this module; the
 * U-Boot version takes an enum and returns void, and no result is used here.
 * 0x100 is the vendor's source line.
 */
int snd_card_release(unsigned int type)
{
	if (type >= 8)
		return -EINVAL;
	if (*(u8 **)(g_ak_snd_card.bytes + type * 4) == NULL)
		return -EINVAL;

	switch (type) {
	case 0: /* SND_CARD_DAC_PLAYBACK */
	case 3: /* SND_CARD_I2S0_SEND */
		l2_free(9); /* ADDR_DAC */
		break;
	case 1: /* SND_CARD_ADC_CAPTURE */
	case 4: /* SND_CARD_I2S0_RECV */
		l2_free(14); /* ADDR_ADC */
		break;
	default:
		printk(KERN_ERR "[%llu]:[%s:%d] error! ERR!Unsupport type! \n",
		       (unsigned long long)ktime_to_ms(ktime_get_boottime()),
		       __func__, 0x100);
		break;
	}

	**(u8 **)(g_ak_snd_card.bytes + type * 4) = 0xff;
	return 0;
}

int snd_card_open(unsigned int type)
{
	u8 *card;
	void **ops;
	int ret;

	if (type >= 8)
		return -EINVAL;
	card = *(u8 **)(g_ak_snd_card.bytes + type * 4);
	if (card == NULL)
		return -EINVAL;

	ops = *(void ***)(card + 4);
	ret = ((int (*)(void))ops[0])();
	if (ret)
		return ret;

	l2_clr_status(**(u8 **)(g_ak_snd_card.bytes + type * 4));
	return 0;
}

/* .data+0: g_ak_snd_card, 36 bytes; entries 0..7 are pointers indexed by type */
int snd_card_close(unsigned int type)
{
	u8 *card;
	void **ops;

	if (type >= 8)
		return -EINVAL;
	card = *(u8 **)(g_ak_snd_card.bytes + type * 4);
	if (card == NULL)
		return -EINVAL;

	/* second callback of the table at +4 (close) */
	ops = *(void ***)(card + 4);
	return ((int (*)(void))ops[1])();
}

int snd_card_resume(unsigned int type)
{
	u8 *card;

	if (type >= 8)
		return -EINVAL;
	card = *(u8 **)(g_ak_snd_card.bytes + type * 4);
	if (card == NULL)
		return -EINVAL;
	if (*card == 0xff)
		return -EINVAL;

	l2_clr_status(*card);
	printk(KERN_INFO "[%llu]:[%s]: L2 status 0x%x \n",
	       ktime_to_ms(ktime_get_boottime()), __func__,
	       l2_get_status(**(u8 **)(g_ak_snd_card.bytes + type * 4)));
	return 0;
}

/* .data+0: g_ak_snd_card, 36 bytes; entries 0..7 are pointers indexed by type */
int snd_card_hwparams(unsigned int type, unsigned int cmd, unsigned int who,
		      unsigned int value)
{
	u8 *card;
	void **ops;

	if (type >= 8)
		return -EINVAL;
	card = *(u8 **)(g_ak_snd_card.bytes + type * 4);
	if (card == NULL)
		return -EINVAL;

	/* fourth callback of the table at +4 (sethwparam) */
	ops = *(void ***)(card + 4);
	return ((int (*)(unsigned int, unsigned int, unsigned int,
			 unsigned int))ops[3])(type, cmd, who, value);
}

/* .data+0: g_ak_snd_card, 36 bytes; entries 0..7 are pointers indexed by type */
int snd_card_set_format(unsigned int type, u32 *arg2)
{
	u8 *card;
	void **ops;

	if (type >= 8)
		return -EINVAL;
	card = *(u8 **)(g_ak_snd_card.bytes + type * 4);
	if (card == NULL)
		return -EINVAL;

	/* third callback of the table at +4 (setformat) */
	ops = *(void ***)(card + 4);
	return ((int (*)(unsigned int, u32 *))ops[2])(type, arg2);
}

/* No symbol in the binary; the direction call reads the same type index. */
int snd_card_dma_xfer(unsigned int type, unsigned long ram_addr, int bytes)
{
	int dir;

	if (type >= 8 || bytes < 0)
		return -EINVAL;
	if (*(void **)(g_ak_snd_card.bytes + type * 4) == NULL)
		return -EINVAL;

	dir = snd_card_data_direction(type);
	l2_combuf_dma(ram_addr, **(u8 **)(g_ak_snd_card.bytes + type * 4), bytes, dir, 1);
	return 0;
}

int snd_card_dma_wait_xfer(unsigned int type, unsigned long ram_addr, int bytes)
{
	int dir;

	if (type >= 8 || bytes < 0)
		return -EINVAL;
	if (*(void **)(g_ak_snd_card.bytes + type * 4) == NULL)
		return -EINVAL;

	dir = snd_card_data_direction(type);
	l2_combuf_dma(ram_addr, **(u8 **)(g_ak_snd_card.bytes + type * 4), bytes, dir, 0);
	if (!l2_combuf_wait_dma_finish(**(u8 **)(g_ak_snd_card.bytes + type * 4))) {
		printk(KERN_ERR "%s: l2_combuf_wait_dma_finish failed!\n",
		       "snd_card_dma_wait_xfer");
		return -EINVAL;
	}
	return 0;
}

/*
 * data is not touched here: it stays in r2 and reaches l2_set_dma_callback().
 * The first byte of the card entry is the L2 buffer id, 0xff when there is none.
 * Returns the callee's bool on the success path, -EINVAL otherwise.
 */
int snd_card_dma_set_callback(unsigned int type, void *func, unsigned long data)
{
	u8 *buf_id;

	if (type > 7 || func == NULL)
		return -EINVAL;
	buf_id = *(u8 **)(g_ak_snd_card.bytes + type * 4);
	if (buf_id == NULL)
		return -EINVAL;
	if (*buf_id == 0xff)
		return -EINVAL;
	return l2_set_dma_callback(*buf_id, func, data);
}

int snd_card_dma_status(unsigned int type)
{
	/*
	 * Suspected vendor bug: unlike the other snd_card_* functions, neither
	 * the type range nor the NULL entry is checked.
	 */
	return l2_get_status(**(u8 **)(g_ak_snd_card.bytes + type * 4));
}

/*
 * Starts the DMA for the period at hw_ptr. The binary has this inlined three
 * times in playback_isr() and no function of its own for it, so the name is not
 * the vendor's.
 */
static inline void playback_isr_xfer(u8 *rt)
{
	dma_addr_t dma_addr = *(dma_addr_t *)(rt + 0x48);
	u32 period_bytes = *(u32 *)(rt + 0x1c);
	unsigned long flags;
	u32 offset;

	local_irq_save(flags);
	offset = *(u32 *)(rt + 0x28) % *(u32 *)(rt + 0x3c);
	local_irq_restore(flags);

	dma_sync_single_for_device(*(struct device **)(rt + 0x8),
				   dma_addr + offset, period_bytes,
				   DMA_TO_DEVICE);
	snd_card_dma_xfer(*(u32 *)(rt + 0x328), dma_addr + offset, period_bytes);
}

/*
 * L2 DMA callback of the playback stream, installed by playback_open(). The
 * period at hw_ptr has been played: copies it to the loopback stream, advances
 * hw_ptr, pads the next period with zeros if there is not enough data, and
 * starts the next DMA, or queues stop_work if the stream was stopped.
 *
 * data is the playback runtime. The names come from struct akpcm_runtime in the
 * vendor's ak_pcm_uapi.h, the offsets from the binary:
 *   +0x008 dev, +0x010 rate, +0x018 sample_bits, +0x01c period_bytes
 *   +0x028 hw_ptr, +0x02c app_ptr, +0x03c buffer_bytes, +0x040 boundary
 *   +0x044 dma_area, +0x048 dma_addr, +0x2ec wq, +0x2f4 actual_rate
 *   +0x304 runflag (bit 1 prepared, bit 2 stream, bit 4 pausing)
 *   +0x308 remain_app_bytes (64 bits), +0x328 snd_dev, +0x344 last_isr_count
 *   +0x348 log_print, +0x390 stop_work
 *
 * Suspected vendor bugs, kept as in the binary:
 *   - the divisor of the rate limiter is 0 when a period lasts more than a
 *     second;
 *   - the counters in .bss are shared by all playback streams.
 *
 * Uncertain: the prototype, taken from l2_callback_func_t in the vendor's
 * ak_l2_inner.h as in playback_open(). r0 holds the result of
 * wake_up_loopback() at the return, but nothing sets it on purpose. How the
 * source split this into helpers is not visible either. 403, 413, 441 and 449
 * are the vendor's source lines.
 */
void playback_isr(unsigned long data)
{
	u8 *rt = (u8 *)data;
	unsigned long *runflag = (unsigned long *)(rt + 0x304);
	u32 period_bytes = *(u32 *)(rt + 0x1c);
	/* the period that was just played */
	u32 played = *(u32 *)(rt + 0x28) % *(u32 *)(rt + 0x3c);
	u8 *dma_area = *(u8 **)(rt + 0x44);
	u32 rate = *(u32 *)(rt + 0x10);
	u32 sample_bits = *(u32 *)(rt + 0x18);
	unsigned long flags;
	unsigned int pending;
	u32 size, hw, app;

	copy_to_loopback(dma_area, played, *(unsigned long *)(rt + 0x2f4));

	*(u32 *)(rt + 0x28) += *(u32 *)(rt + 0x1c);
	if (*(u32 *)(rt + 0x28) >= *(u32 *)(rt + 0x40))
		*(u32 *)(rt + 0x28) -= *(u32 *)(rt + 0x40);
	*(s64 *)(rt + 0x308) -= period_bytes;

	/* bytes queued between hw_ptr and app_ptr */
	local_irq_save(flags);
	size = *(u32 *)(rt + 0x3c);
	hw = *(u32 *)(rt + 0x28) % size;
	app = *(u32 *)(rt + 0x2c) % size;
	if (app >= hw)
		pending = app - hw;
	else
		pending = size + app - hw;
	local_irq_restore(flags);

	/* With log_print bit 2 clear, print about once per second of data. */
	if ((*(u32 *)(rt + 0x348) & 4) ||
	    playback_isr_log_count++ % (sample_bits * rate * 2 / (period_bytes * 8)) == 0)
		pr_debug("[%llu]:[%s:%d]: app 0x%x hw 0x%x pend 0x%x \n",
			 (unsigned long long)ktime_to_ms(ktime_get_boottime()),
			 __func__, 403, *(u32 *)(rt + 0x2c),
			 *(u32 *)(rt + 0x28), pending);

	if (pending <= *(u32 *)(rt + 0x1c)) {
		u32 len;

		/* The data has just run out: count the silent periods anew. */
		if (playback_prev_pending != pending && pending == 0)
			playback_silent_count = 0;
		if (pending == 0)
			pr_debug("[%llu]:[%s:%d]: pending %d (app 0x%x hw 0x%x) \n",
				 (unsigned long long)ktime_to_ms(ktime_get_boottime()),
				 __func__, 413, pending, *(u32 *)(rt + 0x2c),
				 *(u32 *)(rt + 0x28));

		/* Fill the rest of the next period with zeros. */
		len = *(u32 *)(rt + 0x1c);
		if (len != pending)
			memset(*(u8 **)(rt + 0x44) +
			       *(u32 *)(rt + 0x28) % *(u32 *)(rt + 0x3c) + pending,
			       0, len - pending);
		*(u32 *)(rt + 0x2c) = *(u32 *)(rt + 0x28) + len;
		if (*(u32 *)(rt + 0x2c) >= *(u32 *)(rt + 0x40))
			*(u32 *)(rt + 0x2c) -= *(u32 *)(rt + 0x40);
	}

	if (test_bit(2, runflag) && pending <= *(u32 *)(rt + 0x3c)) {
		playback_isr_xfer(rt);
	} else if (!test_bit(2, runflag) && test_bit(4, runflag) &&
		   !test_bit(1, runflag) &&
		   (pending != 0 || playback_silent_count++ < 2)) {
		/* Closing: play what is left, then up to two silent periods. */
		if (pending == 0 && playback_silent_count <= 2)
			printk(KERN_INFO "[%llu]:[%s]: closing with fill 0 @%d \n",
			       (unsigned long long)ktime_to_ms(ktime_get_boottime()),
			       __func__, playback_silent_count);
		if (playback_silent_count == 2) {
			clear_bit(4, runflag);
			playback_silent_count++;
		}
		playback_isr_xfer(rt);
	} else if (!test_bit(2, runflag) && test_bit(4, runflag) &&
		   test_bit(1, runflag)) {
		/*
		 * Paused but still prepared: clears the period just played and
		 * sends one more period.
		 */
		pr_debug("[%llu]:[%s:%d]: play_str fill 0 \n",
			 (unsigned long long)ktime_to_ms(ktime_get_boottime()),
			 __func__, 441);
		memset(dma_area + played, 0, period_bytes);
		clear_bit(4, runflag);
		playback_isr_xfer(rt);
	} else {
		schedule_work((struct work_struct *)(rt + 0x390));
		pr_debug("[%llu]:[%s:%d]: playback stopped \n",
			 (unsigned long long)ktime_to_ms(ktime_get_boottime()),
			 __func__, 449);
		playback_isr_log_count = 0;
	}

	playback_prev_pending = pending;
	*(u32 *)(rt + 0x344) += 1;
	wake_up_interruptible((wait_queue_head_t *)(rt + 0x2ec));
	wake_up_loopback();
}

/*
 * Playback stop work, set up by playback_open(). arg1 is the work_struct at
 * runtime + 0x390.
 *
 * Runtime offsets used:
 *   +0x028 hw_ptr, +0x02c app_ptr, +0x2e0 rt_completion
 *   +0x304 runflag (bit 2 stream, 3 DMA), +0x328 snd_dev, +0x33c is_suspended
 */
void stop_work_proc(void *arg1)
{
	u8 *rt = (u8 *)arg1 - 0x390;
	unsigned long *runflag = (unsigned long *)(rt + 0x304);
	unsigned long irq_flags;

	/* busy wait until the DMA is idle */
	while (snd_card_dma_status(*(u32 *)(rt + 0x328)))
		;

	complete((struct completion *)(rt + 0x2e0));

	if (!*(rt + 0x33c)) {
		local_irq_save(irq_flags);
		if (!test_bit(2, runflag)) {
			*(u32 *)(rt + 0x28) = 0;
			*(u32 *)(rt + 0x2c) = 0;
		}
		local_irq_restore(irq_flags);
	}

	clear_bit(3, runflag);
}

/*
 * stream is the playback stream object; its flag word is at +0x304. Bit 3 is
 * tested as "playback working" and is cleared by stop_work_proc(), which also
 * completes the completion at +0x2e0.
 * Uncertain: the names of flag bits 2 and 4, of the byte at +0x33c and of the
 * two positions at +0x28/+0x2c; nothing here names them.
 */
int playback_pause(void *stream)
{
	unsigned long *flags = (unsigned long *)((u8 *)stream + 0x304);
	unsigned long irq_flags;

	if (!test_bit(3, flags)) {
		printk(KERN_ERR "[%llu]:[%s:%d] error! playback is not working now \n",
		       ktime_to_ms(ktime_get_boottime()), __func__, 643);
		return 0;
	}

	printk(KERN_INFO "[%llu]:[%s]: trying... \n",
	       ktime_to_ms(ktime_get_boottime()), __func__);
	clear_bit(2, flags);
	set_bit(4, flags);

	/* Bit 3 is read again: the stop may have finished in the meantime. */
	if (test_bit(3, flags)) {
		wait_for_completion((struct completion *)((u8 *)stream + 0x2e0));
		printk(KERN_INFO "[%llu]:[%s:%d]: wait playback completion ok \n",
		       ktime_to_ms(ktime_get_boottime()), __func__, 656);
	}

	if (*((u8 *)stream + 0x33c) == 0) {
		local_irq_save(irq_flags);
		if (!test_bit(2, flags)) {
			*(u32 *)((u8 *)stream + 0x28) = 0;
			*(u32 *)((u8 *)stream + 0x2c) = 0;
		}
		local_irq_restore(irq_flags);
	}
	return 0;
}

/*
 * Every static function below is inlined in playback_ioctl() in the binary. The
 * names come from the log strings; where exactly each one starts and ends is
 * uncertain. The decimal numbers in the log calls are the vendor's source
 * lines.
 */
/*
 * Allocates and maps the DMA buffer and the cache buffer, unless the size is
 * unchanged, and programs the sample format.
 *
 * Suspected vendor bugs, kept as in the binary:
 *   - nothing stops a running stream before its buffers are freed;
 *   - the prepared bit is not cleared on an error, so after a failed second
 *     prepare it is still set while the buffers are gone;
 *   - the "cache buffer" line prints boundary, not the size of the buffer.
 */
static inline int playback_prepare(void *dev)
{
	u8 *rt = dev;
	unsigned long *runflag = (unsigned long *)(rt + 0x304);
	u8 *old_area = *(u8 **)(rt + 0x44);
	u32 rate = *(u32 *)(rt + 0x10);
	u32 size = *(u32 *)(rt + 0x20) * *(u32 *)(rt + 0x1c);
	u32 format[3]; /* SND_FORMAT: sample_rate, channel, bps */
	unsigned long flags;
	dma_addr_t dma_addr;
	u32 cache_size;
	u32 boundary;
	u8 *dma_area;
	int ret;

	if (old_area != NULL) {
		if (size == *(u32 *)(rt + 0x3c))
			goto set_format;

		dma_unmap_single(*(struct device **)(rt + 0x8),
				 *(dma_addr_t *)(rt + 0x48),
				 *(u32 *)(rt + 0x3c), DMA_TO_DEVICE);
		kfree(old_area);
		*(u8 **)(rt + 0x44) = NULL;
		if (*(void **)(rt + 0x58) != NULL) {
			vfree(*(void **)(rt + 0x58));
			*(void **)(rt + 0x58) = NULL;
		}
	}

	dma_area = kmalloc(size, GFP_KERNEL | GFP_DMA);
	if (dma_area == NULL) {
		printk(KERN_ERR "[%llu]:[%s:%d] error! ERR! hw buffer(0x%x) failed \n",
		       (unsigned long long)ktime_to_ms(ktime_get_boottime()),
		       __func__, 507, size);
		return -ENOMEM;
	}

	dma_addr = dma_map_single(*(struct device **)(rt + 0x8), dma_area, size,
				  DMA_TO_DEVICE);
	if (dma_mapping_error(*(struct device **)(rt + 0x8), dma_addr)) {
		printk(KERN_ERR "[%llu]:[%s:%d] error! ERR! dma map failed \n",
		       (unsigned long long)ktime_to_ms(ktime_get_boottime()),
		       __func__, 513);
		ret = -1;
		goto free_area;
	}

	*(dma_addr_t *)(rt + 0x48) = dma_addr;
	*(u8 **)(rt + 0x44) = dma_area;
	printk(KERN_INFO "[%llu]:[%s]: hw buffer: 0x%p/0x%x \n",
	       (unsigned long long)ktime_to_ms(ktime_get_boottime()), __func__,
	       dma_area, size);

	local_irq_save(flags);
	if (!test_bit(2, runflag)) {
		*(u32 *)(rt + 0x28) = 0;
		*(u32 *)(rt + 0x2c) = 0;
	}
	local_irq_restore(flags);

	/*
	 * Shift size left until its top bit is bit 31. The product can be 0
	 * after an overflow; the boundary is then 0 too.
	 */
	*(u32 *)(rt + 0x3c) = size;
	boundary = 0;
	if (size != 0) {
		int bits;

		for (bits = 1; bits < 32; bits++)
			if ((size >> bits) == 0)
				break;
		boundary = size << (32 - bits);
	}
	*(u32 *)(rt + 0x40) = boundary;

	cache_size = size * 2;
	*(void **)(rt + 0x58) = vmalloc(cache_size);
	if (*(void **)(rt + 0x58) == NULL) {
		printk(KERN_ERR "[%llu]:[%s:%d] error! ERR! cache buffer(0x%x) failed \n",
		       (unsigned long long)ktime_to_ms(ktime_get_boottime()),
		       __func__, 532, cache_size);
		dma_unmap_single(*(struct device **)(rt + 0x8),
				 *(dma_addr_t *)(rt + 0x48),
				 *(u32 *)(rt + 0x3c), DMA_TO_DEVICE);
		ret = -ENOMEM;
		goto free_area;
	}
	memset(*(void **)(rt + 0x58), 0, cache_size);
	printk(KERN_INFO "[%llu]:[%s]: cache buffer: 0x%p/0x%x \n",
	       (unsigned long long)ktime_to_ms(ktime_get_boottime()), __func__,
	       *(void **)(rt + 0x58), *(u32 *)(rt + 0x40));

set_format:
	format[2] = *(u32 *)(rt + 0x18);
	format[1] = *(u32 *)(rt + 0x14);
	format[0] = *(u32 *)(rt + 0x10);
	*(unsigned long *)(rt + 0x2f4) =
		snd_card_set_format(*(u32 *)(rt + 0x328), format);
	printk(KERN_INFO "[%llu]:[%s]: rate %d actual_rate %ld \n",
	       (unsigned long long)ktime_to_ms(ktime_get_boottime()), __func__,
	       rate, *(unsigned long *)(rt + 0x2f4));
	if (*(unsigned long *)(rt + 0x2f4) == 0)
		return -EINVAL;

	set_bit(1, runflag);
	return 0;

free_area:
	kfree(dma_area);
	*(u8 **)(rt + 0x44) = NULL;
	return ret;
}

/*
 * IOC_PREPARE. Suspected vendor bug, kept: cfg is overwritten before the new
 * values are checked.
 */
static inline int set_playback_param(void *dev, unsigned long arg)
{
	u8 *rt = dev;

	if (copy_from_user(rt + 0xc, (void __user *)arg, 28))
		return -EFAULT;

	if (*(u32 *)(rt + 0x20) == 0) {
		printk(KERN_ERR "[%llu]:[%s:%d] error! periods cannot be zero! \n",
		       (unsigned long long)ktime_to_ms(ktime_get_boottime()),
		       __func__, 683);
		return -EINVAL;
	}
	if (*(u32 *)(rt + 0x1c) == 0 || (*(u32 *)(rt + 0x1c) & 0x3f)) {
		printk(KERN_ERR "[%llu]:[%s:%d] error! period_bytes is invalid! \n",
		       (unsigned long long)ktime_to_ms(ktime_get_boottime()),
		       __func__, 688);
		return -EINVAL;
	}
	if (*(u32 *)(rt + 0x10) == 0) {
		printk(KERN_ERR "[%llu]:[%s:%d] error! rate cannot be zero! \n",
		       (unsigned long long)ktime_to_ms(ktime_get_boottime()),
		       __func__, 693);
		return -EINVAL;
	}

	printk(KERN_INFO "[%llu]:[%s]: playback param prds %d prdbyte %d ch %d bit %d rate %d \n",
	       (unsigned long long)ktime_to_ms(ktime_get_boottime()), __func__,
	       *(u32 *)(rt + 0x20), *(u32 *)(rt + 0x1c), *(u32 *)(rt + 0x14),
	       *(u32 *)(rt + 0x18), *(u32 *)(rt + 0x10));
	return playback_prepare(rt);
}

/* Selects the output source. src is a MIXER_OUT_SEL_* mask. */
static inline void playback_start_dac(void *dev, u32 src)
{
	u8 *rt = dev;

	printk(KERN_INFO "[%llu]:[%s:%d]: dstsrc %d \n",
	       (unsigned long long)ktime_to_ms(ktime_get_boottime()), __func__,
	       324, src);
	snd_card_hwparams(*(u32 *)(rt + 0x328), 1, 0, src); /* SND_SET_MUX */
	*(u32 *)(rt + 0x320) = src;
}

/*
 * Starts the DMA for the period at hw_ptr.
 *
 * Suspected vendor bugs, kept as in the binary: if less than a period is
 * queued, the zeros go to the start of the DMA buffer and not to hw_ptr, over
 * any data already there, and app_ptr is not wrapped at boundary.
 */
static inline void playback_start_dma(void *dev)
{
	u8 *rt = dev;
	unsigned long *runflag = (unsigned long *)(rt + 0x304);
	u32 period_bytes = *(u32 *)(rt + 0x1c);
	dma_addr_t dma_addr = *(dma_addr_t *)(rt + 0x48);
	unsigned long flags;
	unsigned int pending;
	u32 size, hw, app;

	local_irq_save(flags);
	size = *(u32 *)(rt + 0x3c);
	hw = *(u32 *)(rt + 0x28) % size;
	app = *(u32 *)(rt + 0x2c) % size;
	if (app >= hw)
		pending = app - hw;
	else
		pending = size + app - hw;
	local_irq_restore(flags);

	if (pending < period_bytes) {
		memset(*(u8 **)(rt + 0x44), 0, period_bytes);
		*(u32 *)(rt + 0x2c) += period_bytes;
	}

	init_completion((struct completion *)(rt + 0x2e0));
	set_bit(2, runflag);
	set_bit(3, runflag);

	dma_sync_single_for_device(*(struct device **)(rt + 0x8), dma_addr + hw,
				   period_bytes, DMA_TO_DEVICE);
	snd_card_dma_xfer(*(u32 *)(rt + 0x328), dma_addr + hw, period_bytes);
	*(s64 *)(rt + 0x308) = 0;

	pr_debug("[%llu]:[%s:%d]: hw 0x%x prd_bytes 0x%x \n",
		 (unsigned long long)ktime_to_ms(ktime_get_boottime()),
		 __func__, 602, hw, period_bytes);
}

/*
 * IOC_RESUME. Suspected vendor bug, kept: the prepared bit is not checked, so
 * without an earlier IOC_PREPARE buffer_bytes is 0 and used as a divisor.
 */
static inline int playback_resume(void *dev)
{
	u8 *rt = dev;

	if (test_bit(3, (unsigned long *)(rt + 0x304)))
		return 0;

	printk(KERN_INFO "[%llu]:[%s:%d]: start again \n",
	       (unsigned long long)ktime_to_ms(ktime_get_boottime()), __func__,
	       622);
	playback_start_dac(rt, *(u32 *)(rt + 0x320));
	playback_start_dma(rt);
	*(u32 *)(rt + 0x340) = 0;
	*(u32 *)(rt + 0x344) = 0;
	return 0;
}

/* IOC_SET_SOURCES */
static inline int set_playback_source(void *dev, unsigned long arg)
{
	u8 *rt = dev;
	unsigned int src;
	int ret;

	ret = get_user(src, (unsigned int __user *)arg);
	if (ret)
		return ret;

	if (src > 7) /* MIXER_OUT_SEL_MAX */
		src = 7;
	if (src == *(u32 *)(rt + 0x320))
		return 0;

	ret = snd_card_hwparams(*(u32 *)(rt + 0x328), 1, 0, src); /* SND_SET_MUX */
	if (ret)
		return ret;

	printk(KERN_INFO "[%llu]:[%s:%d]: playback source:%d -> %d \n",
	       (unsigned long long)ktime_to_ms(ktime_get_boottime()), __func__,
	       748, *(u32 *)(rt + 0x320), src);
	*(u32 *)(rt + 0x320) = src;
	return 0;
}

/*
 * IOC_SET_GAIN. The gain is limited only for card 0, SND_CARD_DAC_PLAYBACK. The
 * new value is stored before snd_card_hwparams() can fail.
 */
static inline int set_playback_gain(void *dev, unsigned long arg)
{
	u8 *rt = dev;
	unsigned int gain;

	if (get_user(gain, (unsigned int __user *)arg))
		return -EINVAL;

	if (*(u32 *)(rt + 0x328) == 0 && gain > 5) /* HEADPHONE_GAIN_MAX */
		gain = 5;

	printk(KERN_INFO "[%llu]:[%s:%d]: playback HP gain:%d \n",
	       (unsigned long long)ktime_to_ms(ktime_get_boottime()), __func__,
	       796, gain);
	if (gain == *(u32 *)(rt + 0x2f8))
		return 0;

	*(u32 *)(rt + 0x2f8) = gain;
	return snd_card_hwparams(*(u32 *)(rt + 0x328), 0, 0, gain); /* SND_SET_GAIN */
}

/*
 * Fills ak_status (struct buf_status) from remain_app_bytes: the bytes still to
 * be played or, when they have run out, the number of zero bytes played since.
 */
static inline void ak_get_status_value(void *dev)
{
	u8 *rt = dev;
	s64 remain;

	*(s64 *)(rt + 0x310) = 0;
	remain = *(s64 *)(rt + 0x308);
	*(u32 *)(rt + 0x318) = remain > 0 ? remain : 0;

	if (*(u32 *)(rt + 0x318) != 0) {
		printk(KERN_INFO "%s line:%d  current buffer valid date bytes:%d\n",
		       __func__, 852, *(u32 *)(rt + 0x318));
	} else {
		*(s64 *)(rt + 0x310) = -remain;
		printk(KERN_INFO "%s line:%d  current buffer transfer completed supply zero bytes:%lld \n",
		       __func__, 856, *(s64 *)(rt + 0x310));
	}
}

/*
 * dev is the playback stream object. The names come from struct akpcm_runtime
 * in the vendor's ak_pcm_uapi.h, the offsets from the binary:
 *   +0x008 dev
 *   +0x00c struct akpcm_pars cfg (28 bytes): +0x010 rate, +0x014 channels,
 *          +0x018 sample_bits, +0x01c period_bytes, +0x020 periods
 *   +0x028 hw_ptr, +0x02c app_ptr, +0x030 io_lock, +0x03c buffer_bytes
 *   +0x040 boundary, +0x044 dma_area, +0x048 dma_addr, +0x058 cache_buff
 *   +0x2e0 rt_completion, +0x2f4 actual_rate, +0x2f8 hp_gain_cur
 *   +0x304 runflag (bit 1 prepared, bit 2 stream, bit 3 DMA)
 *   +0x308 remain_app_bytes (64 bits), +0x310 ak_status (16 bytes)
 *   +0x320 mixer_source, +0x328 snd_dev, +0x340 last_transfer_count
 *   +0x344 last_isr_count
 * The command names are from the vendor's ak_pcm.h; the values are the
 * binary's. An unknown command returns -EINVAL.
 *
 * The masked sections in the binary are the hw_ptr/app_ptr accesses and the
 * set_bit() calls.
 */
long playback_ioctl(void *dev, unsigned int cmd, unsigned long arg)
{
	u8 *rt = dev;
	unsigned long value = 0;
	long ret;

	if (rt == NULL) {
		printk(KERN_ERR "[%llu]:[%s:%d] error! play_rt is NULL \n",
		       (unsigned long long)ktime_to_ms(ktime_get_boottime()),
		       __func__, 882);
		return -1;
	}

	mutex_lock((struct mutex *)(rt + 0x30));

	switch (cmd) {
	case _IOC(_IOC_WRITE, 'P', 0xe0, 28): /* IOC_PREPARE, 0x401c50e0 */
		pr_debug("[%llu]:[%s:%d]: IOC_PREPARE \n",
			 (unsigned long long)ktime_to_ms(ktime_get_boottime()),
			 __func__, 891);
		ret = set_playback_param(rt, arg);
		break;

	case _IO('P', 0xe1): /* IOC_RESUME, 0x50e1 */
		pr_debug("[%llu]:[%s:%d]: IOC_RESUME \n",
			 (unsigned long long)ktime_to_ms(ktime_get_boottime()),
			 __func__, 899);
		ret = playback_resume(rt);
		break;

	case _IO('P', 0xe3): /* IOC_RSTBUF, 0x50e3 */
		printk(KERN_INFO "[%llu]:[%s]: IOC_RSTBUF \n",
		       (unsigned long long)ktime_to_ms(ktime_get_boottime()),
		       __func__);
		playback_pause(rt);
		ret = 0;
		break;

	case _IOC(_IOC_READ, 'P', 0xf2, 28): /* IOC_GET_PARS, 0x801c50f2 */
		pr_debug("[%llu]:[%s:%d]: IOC_GET_PARS \n",
			 (unsigned long long)ktime_to_ms(ktime_get_boottime()),
			 __func__, 910);
		ret = copy_to_user((void __user *)arg, rt + 0xc, 28) ? -EFAULT : 0;
		break;

	case _IOR('P', 0x10, int): /* IOC_GET_SOURCES, 0x80045010 */
		pr_debug("[%llu]:[%s:%d]: IOC_GET_SOURCES \n",
			 (unsigned long long)ktime_to_ms(ktime_get_boottime()),
			 __func__, 920);
		ret = put_user(*(u32 *)(rt + 0x320), (unsigned int __user *)arg);
		break;

	case _IOW('P', 0x10, int): /* IOC_SET_SOURCES, 0x40045010 */
		pr_debug("[%llu]:[%s:%d]: IOC_SET_SOURCES \n",
			 (unsigned long long)ktime_to_ms(ktime_get_boottime()),
			 __func__, 925);
		ret = set_playback_source(rt, arg);
		break;

	case _IOR('P', 0x30, int): /* IOC_GET_GAIN, 0x80045030 */
		pr_debug("[%llu]:[%s:%d]: IOC_GET_GAIN \n",
			 (unsigned long long)ktime_to_ms(ktime_get_boottime()),
			 __func__, 931);
		ret = put_user(*(u32 *)(rt + 0x2f8), (unsigned int __user *)arg);
		break;

	case _IOW('P', 0x30, int): /* IOC_SET_GAIN, 0x40045030 */
		ret = set_playback_gain(rt, arg);
		break;

	case _IOW('P', 0x81, int): /* IOC_SET_SPEAKER, 0x40045081 */
		if (copy_from_user(&value, (void __user *)arg, sizeof(value))) {
			ret = -EFAULT;
			break;
		}
		pr_debug("[%llu]:[%s:%d]: IOC_SET_SPEAKER, value=%lu \n",
			 (unsigned long long)ktime_to_ms(ktime_get_boottime()),
			 __func__, 944, value);
		snd_card_hwparams(*(u32 *)(rt + 0x328), 2, 0, value); /* SND_SPEAKER_CTRL */
		ret = 0;
		break;

	case _IOR('P', 0xe6, unsigned long long): { /* IOC_GETTIMER, 0x800850e6 */
		unsigned long long now = get_current_microsecond();

		ret = copy_to_user((void __user *)arg, &now, sizeof(now)) ? -EFAULT : 0;
		break;
	}

	case _IOC(_IOC_READ, 'P', 0xe7, 16): /* IOC_GET_BUF_STATUS, 0x801050e7 */
		ak_get_status_value(rt);
		ret = copy_to_user((void __user *)arg, rt + 0x310, 16) ? -EFAULT : 0;
		break;

	case _IOR('P', 0xea, unsigned long): /* IOC_GET_ACT_RATE, 0x800450ea */
		ret = copy_to_user((void __user *)arg, rt + 0x2f4, 4) ? -EFAULT : 0;
		break;

	default:
		ret = -EINVAL;
		break;
	}

	mutex_unlock((struct mutex *)(rt + 0x30));
	return ret;
}

/*
 * Bytes queued in the ring buffer: the distance from hw_ptr (+0x28) to app_ptr
 * (+0x2c), both reduced modulo buffer_bytes (+0x3c). Optionally returns the
 * reduced app_ptr. The binary has this inlined five times in playback_write()
 * and no function of its own for it here, so the name is not the vendor's.
 */
static inline unsigned int playback_write_pending(void *dev, u32 *app_off)
{
	unsigned long flags;
	unsigned int pending;
	u32 size, hw, app;

	local_irq_save(flags);
	size = *(u32 *)((u8 *)dev + 0x3c);
	hw = *(u32 *)((u8 *)dev + 0x28) % size;
	app = *(u32 *)((u8 *)dev + 0x2c) % size;
	if (app >= hw)
		pending = app - hw;
	else
		pending = size + app - hw;
	local_irq_restore(flags);

	if (app_off)
		*app_off = app;
	return pending;
}

/*
 * Copies count bytes from user space to the cache buffer, duplicates mono
 * samples to stereo, waits for room in the ring buffer and appends the data.
 *
 * dev is the playback stream object. The offsets match struct akpcm_runtime in
 * the vendor's ak_pcm_uapi.h:
 *   +0x010 cfg.rate, +0x014 cfg.channels, +0x018 cfg.sample_bits,
 *   +0x01c cfg.period_bytes
 *   +0x028 hw_ptr, +0x02c app_ptr, +0x03c buffer_bytes, +0x040 boundary
 *   +0x044 dma_area, +0x058 cache_buff, +0x2ec wq
 *   +0x304 runflag (bit 1: prepared), +0x308 remain_app_bytes (64 bits)
 *   +0x340 last_transfer_count, +0x348 log_print
 *   +0x34c io_trace_in, +0x350 io_trace_out
 *
 * Returns the number of user bytes consumed, -1 if the stream is not prepared
 * or has no cache buffer, -EAGAIN, or -ERESTARTSYS.
 *
 * Suspected vendor bugs, kept as in the binary:
 *   - count is not checked against the size of the cache buffer, neither before
 *     the copy from user space nor before the mono data is doubled in place;
 *   - the result of copy_from_user() is ignored;
 *   - the O_NONBLOCK check uses count before it is doubled for mono, so a mono
 *     write can pass it and still sleep.
 *
 * Uncertain: how the vendor split this into helpers, and the signedness of the
 * counter at .bss + 0xc (the modulo is unsigned either way). The fourth
 * argument is not used.
 */
ssize_t playback_write(void *dev, const char __user *buf, size_t count,
		       loff_t *ppos, unsigned int f_flags)
{
	u8 *rt = dev;
	unsigned long flags;
	unsigned long not_copied;
	unsigned int pending;
	unsigned int room;
	u32 app_off;
	u32 size;
	u8 *cache;
	u8 *dma_area;
	int ret;

	if (!test_bit(1, (unsigned long *)(rt + 0x304)))
		return -1;

	size = *(u32 *)(rt + 0x3c);
	room = size - playback_write_pending(dev, NULL);
	if (count + *(u32 *)(rt + 0x1c) * 2 > room && (f_flags & O_NONBLOCK))
		return -EAGAIN;

	*(u32 *)(rt + 0x34c) += 1;
	if (*(u8 **)(rt + 0x58) == NULL)
		return -1;
	not_copied = copy_from_user(*(u8 **)(rt + 0x58), buf, count);

	if (*(u32 *)(rt + 0x14) == 1) {
		/* Mono: duplicate each 16-bit sample in place, last one first. */
		s16 *samples = *(s16 **)(rt + 0x58);
		int i;

		count *= 2;
		for (i = (int)count / 4 - 1; i >= 0; i--) {
			samples[2 * i + 1] = samples[i];
			samples[2 * i] = samples[i];
		}
	}

	/* Leave at least two periods free after this write. */
	ret = wait_event_interruptible(*(wait_queue_head_t *)(rt + 0x2ec), ({
		size = *(u32 *)(rt + 0x3c);
		room = size - playback_write_pending(dev, NULL);
		count + *(u32 *)(rt + 0x1c) * 2 <= room;
	}));
	if (ret < 0) {
		pr_debug("[%llu]:[%s:%d]: playback write wakeup by signal! \n",
			 (unsigned long long)ktime_to_ms(ktime_get_boottime()),
			 __func__, 0x400);
		return -ERESTARTSYS;
	}

	cache = *(u8 **)(rt + 0x58);
	dma_area = *(u8 **)(rt + 0x44);
	size = *(u32 *)(rt + 0x3c);
	room = size - playback_write_pending(dev, &app_off);
	/* Bytes to append; after the wait above this is normally count. */
	room = min_t(unsigned int, room, count);

	size = *(u32 *)(rt + 0x3c);
	if (app_off + room > size) {
		u32 first = size - app_off;

		memcpy(dma_area + app_off, cache, first);
		memcpy(dma_area, cache + first, room - first);
	} else {
		memcpy(dma_area + app_off, cache, room);
	}

	local_irq_save(flags);
	*(u32 *)(rt + 0x2c) += room;
	if (*(u32 *)(rt + 0x2c) >= *(u32 *)(rt + 0x40))
		*(u32 *)(rt + 0x2c) -= *(u32 *)(rt + 0x40);
	local_irq_restore(flags);

	pending = playback_write_pending(dev, NULL);
	*(s64 *)(rt + 0x308) = pending;

	/* From here on count is again the number of bytes the user passed. */
	if (*(u32 *)(rt + 0x14) == 1)
		count >>= 1;

	/*
	 * Log every write if log_print bit 1 is set, otherwise one in
	 * rate * sample_bits * 2 / (period_bytes * 8).
	 */
	if ((*(u32 *)(rt + 0x348) & 2) ||
	    playback_write_log_count++ % (*(u32 *)(rt + 0x18) * *(u32 *)(rt + 0x10) * 2 /
			    (*(u32 *)(rt + 0x1c) * 8)) == 0)
		pr_debug("[%llu]:[%s:%d]: OUT:app 0x%x hw 0x%x pnd_bytes 0x%x count 0x%x \n",
			 (unsigned long long)ktime_to_ms(ktime_get_boottime()),
			 __func__, 0x416, *(u32 *)(rt + 0x2c),
			 *(u32 *)(rt + 0x28), pending, count);

	*(u32 *)(rt + 0x340) += count;
	*(u32 *)(rt + 0x350) += 1;
	return count;
}

/*
 * Opens the playback stream.
 *
 * Runtime offsets used. The names come from struct akpcm_runtime in the
 * vendor's ak_pcm_uapi.h, the offsets from the binary:
 *   +0x028 hw_ptr, +0x02c app_ptr, +0x030 io_lock, +0x2f8 hp_gain_cur
 *   +0x304 runflag (bit 0 opened, 1 prepared, 2 stream, 3 DMA, 4 pausing)
 *   +0x308 remain_app_bytes (64 bits), +0x320 mixer_source, +0x328 snd_dev
 *   +0x33c is_suspended, +0x34c io_trace_in, +0x350 io_trace_out
 *   +0x390 stop_work
 *
 * Suspected vendor bug, kept as in the binary: when snd_card_open() fails, the
 * L2 buffer taken by snd_card_prepare() is not released.
 *
 * Uncertain: the prototype of playback_isr(), taken from l2_callback_func_t in
 * the vendor's ak_l2_inner.h, and the meaning of the second and third arguments
 * of snd_card_hwparams(). 0x431 and 0x438 are the vendor's source lines.
 */
int playback_open(void *dev)
{
	u8 *rt = dev;
	unsigned long *runflag = (unsigned long *)(rt + 0x304);
	struct mutex *io_lock = (struct mutex *)(rt + 0x30);
	const char *comm = current->comm;
	unsigned long irq_flags;
	int ret;

	/* The binary does test the address of comm, which is never NULL. */
	printk(KERN_INFO "[%llu]:[%s]: [%s@%d] runtime 0x%p \n",
	       (unsigned long long)ktime_to_ms(ktime_get_boottime()), __func__,
	       comm ? comm : "unknow", current->pid, rt);

	mutex_lock(io_lock);

	if (test_bit(0, runflag)) {
		printk(KERN_ERR "[%llu]:[%s:%d] error! ERR! plackback device is already open! \n",
		       (unsigned long long)ktime_to_ms(ktime_get_boottime()),
		       __func__, 0x431);
		mutex_unlock(io_lock);
		return -1;
	}

	if (snd_card_prepare(*(u32 *)(rt + 0x328))) {
		printk(KERN_ERR "[%llu]:[%s:%d] error! ERR! Fail to prepare sndcard \n",
		       (unsigned long long)ktime_to_ms(ktime_get_boottime()),
		       __func__, 0x438);
		mutex_unlock(io_lock);
		return -ENOMEM;
	}

	ret = snd_card_open(*(u32 *)(rt + 0x328));
	if (ret) {
		mutex_unlock(io_lock);
		return ret;
	}

	local_irq_save(irq_flags);
	if (!test_bit(2, runflag)) {
		*(u32 *)(rt + 0x28) = 0;
		*(u32 *)(rt + 0x2c) = 0;
	}
	local_irq_restore(irq_flags);

	*(int *)(rt + 0x320) = 0; /* MIXER_OUT_SEL_MUTE */
	*(s64 *)(rt + 0x308) = 0;
	*(u32 *)(rt + 0x34c) = 0;
	*(u32 *)(rt + 0x350) = 0;
	*(rt + 0x33c) = 0;
	clear_bit(2, runflag);
	clear_bit(3, runflag);
	clear_bit(4, runflag);
	clear_bit(1, runflag);

	INIT_WORK((struct work_struct *)(rt + 0x390),
		  (work_func_t)stop_work_proc);
	snd_card_dma_set_callback(*(u32 *)(rt + 0x328), playback_isr,
				  (unsigned long)rt);

	snd_card_hwparams(*(u32 *)(rt + 0x328), 0, 0, *(u32 *)(rt + 0x2f8));
	snd_card_hwparams(*(u32 *)(rt + 0x328), 1, 0, 0);
	*(int *)(rt + 0x320) = 0; /* MIXER_OUT_SEL_MUTE */

	set_bit(0, runflag);
	mutex_unlock(io_lock);
	return 0;
}

/*
 * Inlined in playback_close(); the name comes from its log string.
 * Uncertain: where it ends. The hwparams call and the reset of mixer_source
 * may belong to the caller.
 */
static inline void playback_stop_hw(void *dev)
{
	u8 *rt = dev;

	snd_card_close(*(u32 *)(rt + 0x328));
	printk(KERN_INFO "[%llu]:[%s:%d]: close hp channel \n",
	       ktime_to_ms(ktime_get_boottime()), __func__, 0x156);
	snd_card_hwparams(*(u32 *)(rt + 0x328), 1, 0, 0); /* SND_SET_MUX */
	if (*(rt + 0x33c) == 0)
		*(int *)(rt + 0x320) = 0;
}

/*
 * Closes the playback stream.
 *
 * Runtime offsets used. The names come from struct akpcm_runtime in the
 * vendor's ak_pcm_uapi.h, the offsets from the binary:
 *   +0x030 io_lock, +0x304 runflag (bit 0 opened, 1 prepared, 2 stream),
 *   +0x320 mixer_source, +0x328 snd_dev, +0x33c is_suspended (bool),
 *   +0x390 stop_work
 *
 * The two masked sections in the binary are the clear_bit() calls. 0x468,
 * 0x46e and 0x156 are the vendor's source lines.
 */
int playback_close(void *dev)
{
	u8 *rt = dev;
	unsigned long *runflag = (unsigned long *)(rt + 0x304);
	struct mutex *io_lock = (struct mutex *)(rt + 0x30);
	const char *comm = current->comm;

	/* The binary does test the address of comm, which is never NULL. */
	printk(KERN_INFO "[%llu]:[%s]: [%s@%d] runtime 0x%p \n",
	       ktime_to_ms(ktime_get_boottime()), __func__,
	       comm ? comm : "unknow", current->pid, rt);

	if (rt == NULL) {
		printk(KERN_ERR "[%llu]:[%s:%d] error! rt is NULL \n",
		       ktime_to_ms(ktime_get_boottime()), __func__, 0x468);
		return -1;
	}

	mutex_lock(io_lock);

	if (!test_bit(0, runflag)) {
		printk(KERN_ERR "[%llu]:[%s:%d] error! ERR! plackback device is not open \n",
		       ktime_to_ms(ktime_get_boottime()), __func__, 0x46e);
		mutex_unlock(io_lock);
		return -1;
	}

	clear_bit(1, runflag);
	cancel_work_sync((struct work_struct *)(rt + 0x390));
	playback_pause(rt);
	snd_card_hwparams(*(u32 *)(rt + 0x328), 2, 0, 0); /* SND_SPEAKER_CTRL */
	if (!test_bit(2, runflag))
		playback_stop_hw(rt);
	snd_card_release(*(u32 *)(rt + 0x328));
	clear_bit(0, runflag);
	mutex_unlock(io_lock);

	printk(KERN_INFO "[%llu]:[%s]: successfully \n",
	       ktime_to_ms(ktime_get_boottime()), __func__);
	return 0;
}

/*
 * FUN_00013df8. No symbol and no strings, so the name is neutral. Its only
 * caller is loopback_read().
 *
 * Returns how many contiguous bytes can be read from the application position,
 * at most count: up to the hardware position, or up to the end of the ring
 * buffer if the hardware position has wrapped. The comparisons are signed, the
 * modulos unsigned.
 *
 * The offsets match struct akpcm_runtime in the vendor ak_pcm_uapi.h: +0x28
 * hw_ptr, +0x2c app_ptr, +0x3c buffer_bytes. loopback_read() logs the first two
 * as "hw" and "app". Uncertain: the original function name.
 */
int loopback_contiguous_avail(void *rt, int count)
{
	u32 buffer_bytes = *(u32 *)((u8 *)rt + 0x3c);
	int app = *(u32 *)((u8 *)rt + 0x2c) % buffer_bytes;
	int hw = *(u32 *)((u8 *)rt + 0x28) % buffer_bytes;
	int avail = hw - app;

	if (avail < 0)
		return min(count, (int)(buffer_bytes - app));
	return min(avail, count);
}

/*
 * Inlined in copy_to_loopback(); the name comes from its debug string. Stores
 * the current time for the period that starts at byte offset pos of the ring
 * buffer. The debug line is printed for the first period of the buffer, or for
 * every period if log_print bit 0 is set.
 *
 * The index is not checked against the 80 entries of timestamp[].
 */
static inline void set_loopback_timestamp(void *dev, u32 pos)
{
	u8 *rt = dev;
	u64 *timestamp = (u64 *)(rt + 0x60);
	u32 index = pos / *(u32 *)(rt + 0x1c);

	timestamp[index] = get_current_microsecond();

	if ((*(u32 *)(rt + 0x348) & 1) || index == 0)
		pr_debug("[%llu]:[%s:%d]: ts[%d]:H %lu L %lu \n",
			 ktime_to_ms(ktime_get_boottime()), __func__, 85, index,
			 (unsigned long)(timestamp[index] >> 32),
			 (unsigned long)timestamp[index]);
}

/*
 * Copies one loopback period from the playback DMA buffer to the ring buffer of
 * the open loopback stream and advances its hardware position. The caller,
 * playback_isr(), passes its DMA buffer, its byte offset in it and its actual
 * rate. Returns 0, or -1 if no loopback stream is running or the period does
 * not fit before the end of the ring buffer.
 *
 * The offsets match struct akpcm_runtime in the vendor ak_pcm_uapi.h:
 *   +0x10 rate, +0x18 sample_bits, +0x1c period_bytes
 *   +0x28 hw_ptr, +0x2c app_ptr, +0x3c buffer_bytes, +0x40 boundary
 *   +0x44 dma_area, +0x60 timestamp[], +0x2f4 actual_rate
 *   +0x304 runflag: bit 1 prepared, bit 3 running
 *   +0x344 last_isr_count, +0x348 log_print
 *
 * rt is loaded again from the global where the binary does so.
 *
 * Suspected vendor bugs, kept as in the binary:
 *   - the size is the loopback period, and nothing here checks it against the
 *     playback buffer the data is read from;
 *   - the divisor for the last debug line is 0 if a period is longer than a
 *     second.
 *
 * Uncertain: the argument names, and the signedness of the counter at
 * .bss+0x14 (the modulo is unsigned either way).
 */
int copy_to_loopback(u8 *dma_area, u32 offset, unsigned long actual_rate)
{
	u8 *rt = loopback_device;
	unsigned long *runflag;
	u32 rate, sample_bits, cfg_period_bytes;
	u32 period_bytes;
	u32 pos;

	if (rt == NULL)
		return -1;
	runflag = (unsigned long *)(rt + 0x304);
	if (!test_bit(1, runflag))
		return -1;
	if (!test_bit(3, runflag))
		return -1;

	rate = *(u32 *)(rt + 0x10);
	sample_bits = *(u32 *)(rt + 0x18);
	cfg_period_bytes = *(u32 *)(rt + 0x1c);

	if (*(unsigned long *)(rt + 0x2f4) != actual_rate) {
		printk(KERN_INFO "[%llu]:[%s]: actual_rate %ld -> %ld \n",
		       ktime_to_ms(ktime_get_boottime()), __func__,
		       *(unsigned long *)((u8 *)loopback_device + 0x2f4), actual_rate);
		*(unsigned long *)((u8 *)loopback_device + 0x2f4) = actual_rate;
	}

	rt = loopback_device;
	period_bytes = *(u32 *)(rt + 0x1c);
	pos = *(u32 *)(rt + 0x28) % *(u32 *)(rt + 0x3c);
	if (pos + period_bytes > *(u32 *)(rt + 0x3c)) {
		printk(KERN_ERR "[%llu]:[%s:%d] error! ERR! loopback over size!(0x%x+0x%x|0x%x) \n",
		       ktime_to_ms(ktime_get_boottime()), __func__, 223, pos,
		       period_bytes, *(u32 *)((u8 *)loopback_device + 0x3c));
		return -1;
	}

	set_loopback_timestamp(rt, pos);

	rt = loopback_device;
	memcpy(*(u8 **)(rt + 0x44) + pos, dma_area + offset, period_bytes);

	*(u32 *)(rt + 0x28) += *(u32 *)(rt + 0x1c);
	if (*(u32 *)(rt + 0x28) >= *(u32 *)(rt + 0x40))
		*(u32 *)(rt + 0x28) -= *(u32 *)(rt + 0x40);

	/* With log_print bit 2 clear, print about once per second of data. */
	if ((*(u32 *)(rt + 0x348) & 4) ||
	    loopback_copy_log_count++ % (sample_bits * rate * 2 / (cfg_period_bytes * 8)) == 0)
		pr_debug("[%llu]:[%s:%d]: app 0x%x hw 0x%x \n",
			 ktime_to_ms(ktime_get_boottime()), __func__, 236,
			 *(u32 *)((u8 *)loopback_device + 0x2c),
			 *(u32 *)((u8 *)loopback_device + 0x28));

	*(u32 *)((u8 *)loopback_device + 0x344) += 1;
	return 0;
}

int wake_up_loopback(void)
{
	u8 *loopback = loopback_device;

	if (loopback == NULL)
		return -1;
	if ((*(unsigned int *)(loopback + 0x304) & 8) == 0)
		return -1;
	__wake_up((wait_queue_head_t *)(loopback + 0x2ec), 1, 1, NULL);
	return 0;
}

/*
 * Inlined in loopback_read(); the name comes from its debug string. Sets ts to
 * the timestamp of the period that holds the last byte read, minus the play
 * time of the bytes that follow it in that period.
 *
 * Suspected vendor bug, kept: the product by 1000000 is 32-bit and overflows
 * when more than 4294 bytes follow.
 */
static inline void get_loopback_timestamp(void *dev)
{
	u8 *rt = dev;
	u32 pos = (*(u32 *)(rt + 0x2c) - 1) % *(u32 *)(rt + 0x3c);
	u32 period_bytes = *(u32 *)(rt + 0x1c);
	u64 ts = *(u64 *)(rt + 0x60 + pos / period_bytes * 8);

	/* The rate comes from the global stream, not from dev. */
	ts -= (period_bytes - pos % period_bytes - 1) * 1000000 /
	      (*(u32 *)((u8 *)loopback_device + 0x2f4) * 2 *
	       (*(u32 *)(rt + 0x18) >> 3));
	*(u64 *)(rt + 0x50) = ts;

	if (*(u32 *)(rt + 0x348) & 5)
		pr_debug("[%llu]:[%s:%d]: ts:H %lu L %lu \n",
			 ktime_to_ms(ktime_get_boottime()), __func__, 173,
			 (unsigned long)(ts >> 32), (unsigned long)ts);
}

/*
 * dev is the loopback stream object. Its offsets match struct akpcm_runtime in
 * the vendor ak_pcm_uapi.h:
 *   +0x10 rate, +0x14 channels, +0x18 sample_bits, +0x1c period_bytes
 *   +0x28 hw_ptr, +0x2c app_ptr, +0x3c buffer_bytes, +0x40 boundary
 *   +0x44 dma_area, +0x50 ts, +0x58 cache_buff, +0x60 timestamp[]
 *   +0x2ec wq, +0x2f4 actual_rate
 *   +0x304 runflag: bit 1 prepared, bit 3 running
 *   +0x340 last_transfer_count, +0x344 last_isr_count, +0x348 log_print
 *   +0x34c io_trace_in, +0x350 io_trace_out
 *
 * The ring buffer is always stereo. For a mono stream twice the size is read
 * and every second 16-bit sample is dropped.
 *
 * Suspected vendor bugs, kept as in the binary:
 *   - for a stream that is not mono, remain starts at count and not at the
 *     clamped size. If count > period_bytes the first memcpy() writes before
 *     the start of cache_buff, by an amount userspace controls;
 *   - count == 0 without O_NONBLOCK blocks until the stream stops;
 *   - the divisor for the "OUT" line is 0 if a period is longer than a second.
 *
 * Uncertain: how the source split this into helpers. The mono conversion may
 * have been an inlined function; only get_loopback_timestamp() left its name.
 */
ssize_t loopback_read(void *dev, char __user *buf, size_t count, loff_t *ppos,
		      unsigned int f_flags)
{
	u8 *rt = dev;
	unsigned long *runflag = (unsigned long *)(rt + 0x304);
	u32 buffer_bytes = *(u32 *)(rt + 0x3c);
	size_t size;
	int remain;
	int avail;

	if (!test_bit(1, runflag))
		return -1;

	/* The first read after a prepare starts the stream. */
	if (!test_bit(3, runflag) && test_bit(1, runflag)) {
		*(u32 *)(rt + 0x340) = 0;
		*(u32 *)(rt + 0x344) = 0;
		set_bit(3, runflag);
	}

	size = min_t(size_t, count, *(u32 *)(rt + 0x1c));
	if (*(u32 *)(rt + 0x14) == 1) {
		size *= 2;
		remain = size;
	} else {
		remain = count;
	}

	if (*(u32 *)(rt + 0x348) & 2)
		pr_debug("[%llu]:[%s:%d]: IN:app 0x%x hw 0x%x count 0x%x \n",
			 ktime_to_ms(ktime_get_boottime()), __func__, 306,
			 *(u32 *)(rt + 0x2c), *(u32 *)(rt + 0x28), size);

	if (loopback_contiguous_avail(rt, remain) == 0 && (f_flags & O_NONBLOCK))
		return -EAGAIN;

	*(u32 *)(rt + 0x34c) += 1;

	do {
		if (wait_event_interruptible(*(wait_queue_head_t *)(rt + 0x2ec),
				(avail = loopback_contiguous_avail(rt, remain)) > 0 ||
				!test_bit(3, runflag))) {
			pr_debug("[%llu]:[%s:%d]: interrupt when wait available_data \n",
				 ktime_to_ms(ktime_get_boottime()), __func__, 323);
			return -ERESTARTSYS;
		}

		if (!test_bit(3, runflag)) {
			printk(KERN_INFO "[%llu]:[%s]: reading but stop happen \n",
			       ktime_to_ms(ktime_get_boottime()), __func__);
			return -1;
		}

		memcpy(*(u8 **)(rt + 0x58) + (size - remain),
		       *(u8 **)(rt + 0x44) + *(u32 *)(rt + 0x2c) % buffer_bytes,
		       avail);

		*(u32 *)(rt + 0x2c) += avail;
		if (*(u32 *)(rt + 0x2c) >= *(u32 *)(rt + 0x40))
			*(u32 *)(rt + 0x2c) -= *(u32 *)(rt + 0x40);

		get_loopback_timestamp(rt);
		remain -= avail;
	} while (remain > 0);

	if (*(u32 *)(rt + 0x14) == 1) {
		s16 *samples = *(s16 **)(rt + 0x58);
		int frames = (int)size / 4;
		int i;

		for (i = 0; i < frames; i++)
			samples[i] = samples[i * 2];
		size /= 2;
	}

	if (copy_to_user(buf, *(void **)(rt + 0x58), size)) {
		printk(KERN_ERR "[%llu]:[%s:%d] error! Err copy to user \n",
		       ktime_to_ms(ktime_get_boottime()), __func__, 343);
		return -EFAULT;
	}

	/* With log_print bit 1 clear, print about once per second of data. */
	if ((*(u32 *)(rt + 0x348) & 2) ||
	    loopback_read_log_count++ % (*(u32 *)(rt + 0x18) * *(u32 *)(rt + 0x10) * 2 /
			    (*(u32 *)(rt + 0x1c) * 8)) == 0)
		pr_debug("[%llu]:[%s:%d]: OUT:app 0x%x hw 0x%x count 0x%x \n",
			 ktime_to_ms(ktime_get_boottime()), __func__, 352,
			 *(u32 *)(rt + 0x2c), *(u32 *)(rt + 0x28), size);

	*(u32 *)(rt + 0x340) += size;
	*(u32 *)(rt + 0x350) += 1;
	return size;
}

/*
 * dev is the loopback stream object (file->private_data in the caller); its
 * flag word is at +0x304. Bit 0 is set while the device is open.
 * Uncertain: the meaning of +0x28/+0x2c, +0x34c/+0x350 and of flag bits 1..4;
 * nothing here names them.
 */
int loopback_open(void *dev)
{
	unsigned long *flags = (unsigned long *)((u8 *)dev + 0x304);

	printk(KERN_INFO "[%llu]:[%s]: [%d] trying... \n",
	       ktime_to_ms(ktime_get_boottime()), __func__, current->pid);

	/* The test and the set_bit() below are separate, so two opens can race. */
	if (test_bit(0, flags)) {
		printk(KERN_ERR "[%llu]:[%s:%d] error! ERR! Already open! \n",
		       ktime_to_ms(ktime_get_boottime()), __func__, 391);
		return -1;
	}

	*(u32 *)((u8 *)dev + 0x28) = 0;
	*(u32 *)((u8 *)dev + 0x2c) = 0;
	loopback_device = dev;
	*(u32 *)((u8 *)dev + 0x34c) = 0;
	*(u32 *)((u8 *)dev + 0x350) = 0;
	clear_bit(2, flags);
	clear_bit(3, flags);
	clear_bit(4, flags);
	clear_bit(0, flags);
	clear_bit(1, flags);
	set_bit(0, flags);
	return 0;
}

/*
 * dev is the loopback stream object (file->private_data in the caller); its
 * flag word is at +0x304. wake_up_loopback() tests bit 3 of the same word.
 * Uncertain: the meaning of +0x28/+0x2c and of flag bits 0, 1 and 3; nothing
 * here names them. The two words are cleared without disabling interrupts.
 */
int loopback_close(void *dev)
{
	unsigned long *flags = (unsigned long *)((u8 *)dev + 0x304);

	*(u32 *)((u8 *)dev + 0x28) = 0;
	*(u32 *)((u8 *)dev + 0x2c) = 0;
	clear_bit(3, flags);
	clear_bit(1, flags);
	clear_bit(0, flags);
	printk(KERN_INFO "[%llu]:[%s]: [%d] successfully \n",
	       ktime_to_ms(ktime_get_boottime()), __func__, current->pid);
	return 0;
}

/*
 * Inlined in loopback_ioctl(); the name comes from its log strings.
 *
 * Suspected vendor bugs, kept as in the binary:
 *   - a failed cache allocation returns 0, so IOC_PREPARE reports success while
 *     the stream stays unprepared;
 *   - the buffers are reused when periods * period_bytes is unchanged. If
 *     period_bytes grew, the old cache_buff (2 * period_bytes) is too small.
 */
static inline int loopback_prepare(void *dev)
{
	u8 *rt = dev;
	unsigned long *runflag = (unsigned long *)(rt + 0x304);
	u32 size = *(u32 *)(rt + 0x20) * *(u32 *)(rt + 0x1c);
	int ret;

	clear_bit(1, runflag);

	if (size != *(u32 *)(rt + 0x3c)) {
		if (*(void **)(rt + 0x44)) {
			vfree(*(void **)(rt + 0x44));
			*(void **)(rt + 0x44) = NULL;
		}
		if (*(void **)(rt + 0x58)) {
			vfree(*(void **)(rt + 0x58));
			*(void **)(rt + 0x58) = NULL;
		}
	}

	if (*(void **)(rt + 0x44) == NULL) {
		u32 boundary = 0;

		/*
		 * Shift size left until its top bit is bit 31. The product can
		 * be 0 after an overflow; the boundary is then 0 too.
		 */
		if (size != 0) {
			int bits;

			for (bits = 1; bits < 32; bits++)
				if ((size >> bits) == 0)
					break;
			boundary = size << (32 - bits);
		}
		*(u32 *)(rt + 0x40) = boundary;
		*(u32 *)(rt + 0x3c) = size;

		*(void **)(rt + 0x44) = vmalloc(size);
		if (*(void **)(rt + 0x44) == NULL) {
			printk(KERN_ERR "[%llu]:[%s:%d] error! ERR! hw buffer(0x%x) failed \n",
			       ktime_to_ms(ktime_get_boottime()), __func__, 461,
			       *(u32 *)(rt + 0x3c));
			ret = -ENOMEM;
			goto free_buffers;
		}
		memset(*(void **)(rt + 0x44), 0, *(u32 *)(rt + 0x3c));
		printk(KERN_INFO "[%llu]:[%s]: hw buffer 0x%p size 0x%x \n",
		       ktime_to_ms(ktime_get_boottime()), __func__,
		       *(void **)(rt + 0x44), *(u32 *)(rt + 0x3c));

		*(void **)(rt + 0x58) = vmalloc(*(u32 *)(rt + 0x1c) * 2);
		if (*(void **)(rt + 0x58) == NULL) {
			printk(KERN_ERR "[%llu]:[%s:%d] error! ERR! app cache alloc(%d) failed \n",
			       ktime_to_ms(ktime_get_boottime()), __func__, 471,
			       *(u32 *)(rt + 0x1c) * 2);
			ret = 0;
			goto free_buffers;
		}
		memset(*(void **)(rt + 0x58), 0, *(u32 *)(rt + 0x1c) * 2);
		printk(KERN_INFO "[%llu]:[%s]: app cache 0x%p size 0x%x \n",
		       ktime_to_ms(ktime_get_boottime()), __func__,
		       *(void **)(rt + 0x58), *(u32 *)(rt + 0x1c) * 2);
	}

	*(u32 *)(rt + 0x2c) = 0;
	*(u32 *)(rt + 0x28) = 0;
	printk(KERN_INFO "[%llu]:[%s]: CH %d PERD %d BYTE %d Total 0x%x bit %d \n",
	       ktime_to_ms(ktime_get_boottime()), __func__,
	       *(u32 *)(rt + 0x14), *(u32 *)(rt + 0x20), *(u32 *)(rt + 0x1c),
	       *(u32 *)(rt + 0x3c), *(u32 *)(rt + 0x18));
	set_bit(1, runflag);
	return 0;

free_buffers:
	if (*(void **)(rt + 0x44)) {
		vfree(*(void **)(rt + 0x44));
		*(void **)(rt + 0x44) = NULL;
	}
	if (*(void **)(rt + 0x58)) {
		vfree(*(void **)(rt + 0x58));
		*(void **)(rt + 0x58) = NULL;
	}
	return ret;
}

/*
 * dev is the loopback stream object. Its offsets match struct akpcm_runtime in
 * the vendor ak_pcm_uapi.h:
 *   +0x0c struct akpcm_pars cfg (28 bytes): +0x10 rate, +0x14 channels,
 *         +0x18 sample_bits, +0x1c period_bytes, +0x20 periods
 *   +0x28 hw_ptr, +0x2c app_ptr, +0x3c buffer_bytes, +0x40 boundary
 *   +0x44 dma_area (vmalloc memory here), +0x50 ts, +0x58 cache_buff
 *   +0x2ec wq, +0x2f4 actual_rate
 *   +0x304 runflag: bit 1 prepared, bit 3 running
 *   +0x348 log_print
 * The command names are from the vendor ak_pcm.h; the values are the binary's.
 *
 * Suspected vendor bug, kept: IOC_PREPARE overwrites cfg before it checks the
 * values and before it clears the prepared bit.
 *
 * Uncertain: IOC_RSTBUF tests the running bit and wakes the queue of the global
 * stream but clears the bit in dev. Both should be the same object.
 */
long loopback_ioctl(void *dev, unsigned int cmd, unsigned long arg)
{
	u8 *rt = dev;

	switch (cmd) {
	case _IOC(_IOC_WRITE, 'P', 0xe0, 28): /* IOC_PREPARE, 0x401c50e0 */
		pr_debug("[%llu]:[%s:%d]: IOC_PREPARE \n",
			 ktime_to_ms(ktime_get_boottime()), __func__, 519);
		if (copy_from_user(rt + 0xc, (void __user *)arg, 28))
			return -EFAULT;
		if (*(u32 *)(rt + 0x20) == 0) {
			printk(KERN_ERR "[%llu]:[%s:%d] error! periods cannot be zero! \n",
			       ktime_to_ms(ktime_get_boottime()), __func__, 525);
			return -EINVAL;
		}
		if (*(u32 *)(rt + 0x1c) == 0) {
			printk(KERN_ERR "[%llu]:[%s:%d] error! period_bytes cannot be zero! \n",
			       ktime_to_ms(ktime_get_boottime()), __func__, 530);
			return -EINVAL;
		}
		if (*(u32 *)(rt + 0x10) == 0) {
			printk(KERN_ERR "[%llu]:[%s:%d] error! rate cannot be zero! \n",
			       ktime_to_ms(ktime_get_boottime()), __func__, 535);
			return -EINVAL;
		}
		return loopback_prepare(rt);

	case _IO('P', 0xe3): /* IOC_RSTBUF, 0x50e3 */
		pr_debug("[%llu]:[%s:%d]: IOC_RSTBUF \n",
			 ktime_to_ms(ktime_get_boottime()), __func__, 541);
		if (test_bit(3, (unsigned long *)((u8 *)loopback_device + 0x304))) {
			clear_bit(3, (unsigned long *)(rt + 0x304));
			wake_up_interruptible((wait_queue_head_t *)((u8 *)loopback_device + 0x2ec));
		}
		return 0;

	case _IOR('P', 0xe6, unsigned long long): { /* IOC_GETTIMER, 0x800850e6 */
		unsigned long long ts = *(u64 *)(rt + 0x50);

		if (*(u32 *)(rt + 0x348) & 1)
			pr_debug("[%llu]:[%s:%d]: ts:H %lu L %lu \n",
				 ktime_to_ms(ktime_get_boottime()), __func__, 552,
				 (unsigned long)(ts >> 32), (unsigned long)ts);
		if (copy_to_user((void __user *)arg, &ts, sizeof(ts)))
			return -EFAULT;
		return 0;
	}

	case _IOR('P', 0xea, unsigned long): /* IOC_GET_ACT_RATE, 0x800450ea */
		if (copy_to_user((void __user *)arg, rt + 0x2f4, 4))
			return -EFAULT;
		return 0;

	default:
		printk(KERN_INFO "[%llu]:[%s]: unknown 0x%x \n",
		       ktime_to_ms(ktime_get_boottime()), __func__, cmd);
		return -ENOTTY;
	}
}

void capture_reset_ptrs(void *arg1)
{
	unsigned long flags;

	local_irq_save(flags);
	*(u32 *)((char *)arg1 + 0x28) = 0;
	*(u32 *)((char *)arg1 + 0x2c) = 0;
	local_irq_restore(flags);
}

/*
 * The function has no symbol and no strings, so its name and the field names
 * are neutral. The fields at +0x28 and +0x2c are free-running positions that
 * are reduced modulo the size at +0x3c. Returns the circular distance from the
 * second position to the first, and optionally both reduced positions.
 * Uncertain: the type of arg1 and what each position tracks.
 */
unsigned int capture_get_avail(void *arg1, u32 *pos_28, u32 *pos_2c)
{
	unsigned long flags;
	unsigned int ret;
	u32 size;
	u32 off_28;
	u32 off_2c;

	local_irq_save(flags);
	size = *(u32 *)((char *)arg1 + 0x3c);
	off_28 = *(u32 *)((char *)arg1 + 0x28) % size;
	off_2c = *(u32 *)((char *)arg1 + 0x2c) % size;
	if (off_28 >= off_2c)
		ret = off_28 - off_2c;
	else
		ret = size + off_28 - off_2c;
	local_irq_restore(flags);

	if (pos_28)
		*pos_28 = off_28;
	if (pos_2c)
		*pos_2c = off_2c;
	return ret;
}

/*
 * Inlined in capture_isr(); the name comes from its debug string. Stores the
 * current time for the period that starts at offset in the ring buffer.
 */
static inline void set_capture_timestamp(u8 *rt, u32 offset, u32 period_bytes)
{
	u64 *timestamp = (u64 *)(rt + 0x60);
	int idx = offset / period_bytes;

	timestamp[idx] = get_current_microsecond();

	if ((*(u32 *)(rt + 0x348) & 1) || idx == 0)
		pr_debug("[%llu]:[%s:%d]: ts[%d]:H %lu L %lu \n",
			 (unsigned long long)ktime_to_ms(ktime_get_boottime()),
			 __func__, 265, idx,
			 (unsigned long)(timestamp[idx] >> 32),
			 (unsigned long)timestamp[idx]);
}

/*
 * Inlined in capture_isr(); the name comes from its log string. The ring
 * buffer is full: drops the oldest data by moving app_ptr to two periods past
 * hw_ptr, less one buffer length. Called with interrupts disabled.
 */
static inline void handle_adc_buffer_full_locked(u8 *rt)
{
	u32 old_app = *(u32 *)(rt + 0x2c);
	unsigned long flags;

	local_irq_save(flags);
	*(u32 *)(rt + 0x2c) = *(u32 *)(rt + 0x28) + 2 * *(u32 *)(rt + 0x1c) -
			      *(u32 *)(rt + 0x3c);
	if (adc_full_log_count % 100 == 0)
		printk(KERN_INFO "[%llu]:[%s]: app 0x%x -> 0x%x/hw 0x%x \n",
		       (unsigned long long)ktime_to_ms(ktime_get_boottime()),
		       __func__, old_app, *(u32 *)(rt + 0x2c),
		       *(u32 *)(rt + 0x28));
	if (*(u32 *)(rt + 0x2c) >= *(u32 *)(rt + 0x40))
		*(u32 *)(rt + 0x2c) -= *(u32 *)(rt + 0x40);
	local_irq_restore(flags);
	adc_full_log_count++;
}

/*
 * L2 DMA callback of the capture stream, installed by capture_open(). One
 * period has arrived at hw_ptr: timestamps it, advances hw_ptr and starts the
 * DMA for the next period, or completes capture_pause() if the stream was
 * stopped.
 *
 * data is the capture runtime. The names come from struct akpcm_runtime in the
 * vendor's ak_pcm_uapi.h, the offsets from the binary:
 *   +0x008 dev, +0x010 rate, +0x018 sample_bits, +0x01c period_bytes
 *   +0x028 hw_ptr, +0x02c app_ptr, +0x03c buffer_bytes, +0x040 boundary
 *   +0x048 dma_addr, +0x060 timestamp[], +0x2e0 rt_completion, +0x2ec wq
 *   +0x304 runflag (bit 2 stream, bit 3 DMA), +0x324 notify_threshold
 *   +0x328 snd_dev, +0x33c is_suspended, +0x344 last_isr_count
 *   +0x348 log_print
 *
 * Suspected vendor bugs, kept as in the binary:
 *   - the divisor of the rate limiter, rate * sample_bits / (period_bytes * 8),
 *     is 0 when a period lasts more than a second;
 *   - when the buffer is full, app_ptr is computed as hw_ptr + 2 * period_bytes
 *     - buffer_bytes, which wraps below zero just after hw_ptr itself has
 *     wrapped at boundary. The >= boundary test then subtracts boundary from
 *     the wrapped value instead of adding it, which is only the same if
 *     boundary is 2^31;
 *   - the interrupt-off section starts after the old app_ptr and the free space
 *     were read, so the decision is not made under it.
 *
 * Uncertain: the prototype, taken from l2_callback_func_t in the vendor's
 * ak_l2_inner.h as in capture_open(); nothing sets r0 for a return value. How
 * the source split the overrun code between this function and
 * handle_adc_buffer_full_locked() is also not visible: "_locked" suggests that
 * the caller masked the interrupts. 347 and 265 are the vendor's source lines.
 */
void capture_isr(unsigned long data)
{
	u8 *rt = (u8 *)data;
	unsigned long *runflag = (unsigned long *)(rt + 0x304);
	u32 period_bytes = *(u32 *)(rt + 0x1c);
	dma_addr_t dma_addr = *(dma_addr_t *)(rt + 0x48);
	unsigned int avail;
	u32 threshold;
	u32 offset;
	bool wakeup;

	/* With log_print bit 2 clear, print about once per second of data. */
	if ((*(u32 *)(rt + 0x348) & 4) ||
	    capture_isr_log_count++ % (*(u32 *)(rt + 0x18) * *(u32 *)(rt + 0x10) /
			    (period_bytes * 8)) == 0)
		pr_debug("[%llu]:[%s:%d]: app 0x%x hw 0x%x free 0x%x \n",
			 (unsigned long long)ktime_to_ms(ktime_get_boottime()),
			 __func__, 347, *(u32 *)(rt + 0x2c),
			 *(u32 *)(rt + 0x28),
			 *(u32 *)(rt + 0x3c) - capture_get_avail(rt, NULL, NULL));

	/* the period that was just filled */
	offset = *(u32 *)(rt + 0x28) % *(u32 *)(rt + 0x3c);
	set_capture_timestamp(rt, offset, period_bytes);
	dma_sync_single_for_cpu(*(struct device **)(rt + 0x8),
				dma_addr + offset, period_bytes,
				DMA_FROM_DEVICE);

	*(u32 *)(rt + 0x28) += *(u32 *)(rt + 0x1c);
	if (*(u32 *)(rt + 0x28) >= *(u32 *)(rt + 0x40))
		*(u32 *)(rt + 0x28) -= *(u32 *)(rt + 0x40);
	offset = *(u32 *)(rt + 0x28) % *(u32 *)(rt + 0x3c);

	if (test_bit(2, runflag)) {
		avail = capture_get_avail(rt, NULL, NULL);
		threshold = *(u32 *)(rt + 0x324);

		if (*(u32 *)(rt + 0x3c) - capture_get_avail(rt, NULL, NULL) <=
		    *(u32 *)(rt + 0x1c)) {
			handle_adc_buffer_full_locked(rt);
			wakeup = true;
		} else {
			wakeup = avail >= threshold;
		}

		dma_sync_single_for_device(*(struct device **)(rt + 0x8),
					   dma_addr + offset, period_bytes,
					   DMA_FROM_DEVICE);
		snd_card_dma_xfer(*(u32 *)(rt + 0x328), dma_addr + offset,
				  period_bytes);
	} else {
		clear_bit(3, runflag);
		complete((struct completion *)(rt + 0x2e0));
		wakeup = !*(bool *)(rt + 0x33c);
		printk(KERN_INFO "[%llu]:[%s]: completion capture \n",
		       (unsigned long long)ktime_to_ms(ktime_get_boottime()),
		       __func__);
		capture_isr_log_count = 0;
	}

	if (wakeup)
		wake_up_interruptible((wait_queue_head_t *)(rt + 0x2ec));
	*(u32 *)(rt + 0x344) += 1;
}

/*
 * Starts the capture stream: selects the ADC input, then hands the first
 * period of the DMA buffer to the L2 DMA.
 *
 * Runtime offsets used. The names come from struct akpcm_runtime in the
 * vendor's ak_pcm_uapi.h, the offsets from the binary:
 *   +0x008 dev, +0x01c period_bytes, +0x048 dma_addr
 *   +0x304 runflag (bit 2 stream, bit 3 DMA), +0x320 mixer_source
 *   +0x328 snd_dev, +0x33c is_suspended
 *
 * The switch is the vendor's start_adc(), inlined here; its name comes from
 * the log strings and the source names from MIXER_IN_SEL_* in ak_pcm.h. 227
 * and 230 are the vendor's source lines.
 *
 * Suspected vendor bug, kept as in the binary: a muted or unknown source is
 * only logged, and the DMA is started anyway.
 *
 * Uncertain: the return type. r0 still holds the result of
 * snd_card_dma_xfer() at the return, but it is reached by an ordinary call and
 * no path sets r0 on purpose, so nothing shows whether the vendor returned it.
 */
int capture_start(void *dev)
{
	u8 *rt = dev;
	unsigned long *runflag = (unsigned long *)(rt + 0x304);
	u32 period_bytes = *(u32 *)(rt + 0x1c);
	dma_addr_t dma_addr = *(dma_addr_t *)(rt + 0x48);

	printk(KERN_INFO "[%llu]:[%s]: starting \n",
	       (unsigned long long)ktime_to_ms(ktime_get_boottime()), __func__);

	/* a stream resumed after a suspend keeps its positions */
	if (*(rt + 0x33c) == 0)
		capture_reset_ptrs(rt);

	switch (*(int *)(rt + 0x320)) {
	case 2: /* MIXER_IN_SEL_MIC */
		snd_card_hwparams(*(u32 *)(rt + 0x328), 1, 1, 2);
		*(int *)(rt + 0x320) = 2;
		break;
	case 4: /* MIXER_IN_SEL_LINEIN */
		snd_card_hwparams(*(u32 *)(rt + 0x328), 1, 1, 4);
		*(int *)(rt + 0x320) = 4;
		break;
	case 0: /* MIXER_IN_SEL_MUTE */
		printk(KERN_INFO "[%llu]:[%s:%d]: source:MUTE\n \n",
		       (unsigned long long)ktime_to_ms(ktime_get_boottime()),
		       "start_adc", 227);
		break;
	default:
		printk(KERN_ERR "[%llu]:[%s:%d] error! unknow mixer souce %d \n",
		       (unsigned long long)ktime_to_ms(ktime_get_boottime()),
		       "start_adc", 230, *(int *)(rt + 0x320));
		break;
	}

	snd_card_resume(*(u32 *)(rt + 0x328));
	set_bit(2, runflag);
	set_bit(3, runflag);

	dma_sync_single_for_device(*(struct device **)(rt + 0x8), dma_addr,
				   period_bytes, DMA_FROM_DEVICE);
	return snd_card_dma_xfer(*(u32 *)(rt + 0x328), dma_addr, period_bytes);
}

/*
 * stream is the capture stream object; its flag word is at +0x304. Bit 3 is
 * tested as "capture working"; the completion is at +0x2e0.
 * Uncertain: the name of flag bit 2, which nothing here gives. The return type
 * is void because r0 is not set on any path and no caller reads it.
 */
void capture_pause(void *stream)
{
	unsigned long *flags = (unsigned long *)((u8 *)stream + 0x304);

	if (!test_bit(3, flags)) {
		pr_debug("[%llu]:[%s:%d]: capture is not working now \n",
			 ktime_to_ms(ktime_get_boottime()), __func__, 515);
		return;
	}

	printk(KERN_INFO "[%llu]:[%s]: pausing \n",
	       ktime_to_ms(ktime_get_boottime()), __func__);
	clear_bit(2, flags);

	/* Bit 3 is read again: the capture may have stopped in the meantime. */
	if (test_bit(3, flags)) {
		wait_for_completion((struct completion *)((u8 *)stream + 0x2e0));
		printk(KERN_INFO "[%llu]:[%s:%d]: wait capture completion ok \n",
		       ktime_to_ms(ktime_get_boottime()), __func__, 525);
	}
}

/*
 * The static inline functions below are inlined in capture_ioctl(). Their names
 * come from its log strings, the numbers in the logs are the vendor's lines.
 */
/*
 * Allocates and maps the DMA buffer when there is none or its size changed.
 *
 * Suspected vendor bugs, kept as in the binary:
 *   - if the new buffer cannot be allocated or mapped, the old one is already
 *     gone, but the prepared bit, buffer_bytes and dma_addr keep their old
 *     values;
 *   - periods * period_bytes can overflow to 0. kmalloc(0) does not return
 *     NULL, so this is not reported as an error.
 */
static inline int capture_prepare(void *dev)
{
	u8 *rt = dev;
	void *dma_area = *(void **)(rt + 0x44);
	u32 size = *(u32 *)(rt + 0x20) * *(u32 *)(rt + 0x1c);
	u32 boundary = 0;
	dma_addr_t dma_addr;

	if (dma_area != NULL) {
		if (size == *(u32 *)(rt + 0x3c))
			goto prepared;

		capture_pause(rt);
		dma_unmap_single(*(struct device **)(rt + 0x8),
				 *(dma_addr_t *)(rt + 0x48),
				 *(u32 *)(rt + 0x3c), DMA_FROM_DEVICE);
		kfree(dma_area);
		*(void **)(rt + 0x44) = NULL;
	}

	dma_area = kmalloc(size, GFP_KERNEL | GFP_DMA);
	if (dma_area == NULL) {
		printk(KERN_ERR "[%llu]:[%s:%d] error! ERR! hw buffer(0x%x) failed \n",
		       ktime_to_ms(ktime_get_boottime()), __func__, 420, size);
		return -ENOMEM;
	}

	dma_addr = dma_map_single(*(struct device **)(rt + 0x8), dma_area, size,
				  DMA_FROM_DEVICE);
	if (dma_mapping_error(*(struct device **)(rt + 0x8), dma_addr)) {
		printk(KERN_ERR "[%llu]:[%s:%d] error! ERR! dma map failed \n",
		       ktime_to_ms(ktime_get_boottime()), __func__, 426);
		kfree(dma_area);
		return -1;
	}

	/* The CPU clears the buffer after it was mapped, as in the binary. */
	memset(dma_area, 0, size);
	*(dma_addr_t *)(rt + 0x48) = dma_addr;
	*(void **)(rt + 0x44) = dma_area;
	printk(KERN_INFO "[%llu]:[%s]: hw buffer: 0x%p/0x%x \n",
	       ktime_to_ms(ktime_get_boottime()), __func__, dma_area, size);

	capture_reset_ptrs(rt);
	*(u32 *)(rt + 0x3c) = size;

	/*
	 * Shift size left until its top bit is bit 31. For size 0 the binary
	 * shifts by 32, which gives 0 on ARM.
	 */
	if (size != 0) {
		int bits;

		for (bits = 1; bits < 32; bits++)
			if ((size >> bits) == 0)
				break;
		boundary = size << (32 - bits);
	}
	*(u32 *)(rt + 0x40) = boundary;

prepared:
	set_bit(1, (unsigned long *)(rt + 0x304));
	printk(KERN_INFO "[%llu]:[%s]: successfully \n",
	       ktime_to_ms(ktime_get_boottime()), __func__);
	return 0;
}

/*
 * Suspected vendor bugs, kept: cfg is overwritten before it is checked, and
 * only 0 from snd_card_set_format() counts as a failure, although it can also
 * return -EINVAL. "Total" in the log is the old buffer size, because
 * capture_prepare() runs later.
 */
static inline int set_capture_param(void *dev, unsigned long arg)
{
	u8 *rt = dev;
	u32 format[3]; /* SND_FORMAT: sample_rate, channel, bps */

	if (copy_from_user(rt + 0xc, (void __user *)arg, 28))
		return -EFAULT;

	if (*(u32 *)(rt + 0x20) > 80) {
		printk(KERN_ERR "[%llu]:[%s:%d] error! periods too large \n",
		       ktime_to_ms(ktime_get_boottime()), __func__, 609);
		return -EINVAL;
	}
	if (*(u32 *)(rt + 0x20) == 0) {
		printk(KERN_ERR "[%llu]:[%s:%d] error! periods cannot be zero! \n",
		       ktime_to_ms(ktime_get_boottime()), __func__, 615);
		return -EINVAL;
	}
	if (*(u32 *)(rt + 0x1c) == 0 || (*(u32 *)(rt + 0x1c) & 63)) {
		printk(KERN_ERR "[%llu]:[%s:%d] error! period_bytes is invalid! \n",
		       ktime_to_ms(ktime_get_boottime()), __func__, 621);
		return -EINVAL;
	}
	if (*(u32 *)(rt + 0x10) == 0) {
		printk(KERN_ERR "[%llu]:[%s:%d] error! rate cannot be zero! \n",
		       ktime_to_ms(ktime_get_boottime()), __func__, 627);
		return -EINVAL;
	}

	format[0] = *(u32 *)(rt + 0x10);
	format[1] = *(u32 *)(rt + 0x14);
	format[2] = *(u32 *)(rt + 0x18);
	*(unsigned long *)(rt + 0x2f4) =
		snd_card_set_format(*(u32 *)(rt + 0x328), format);
	if (*(unsigned long *)(rt + 0x2f4) == 0)
		return -EINVAL;

	msleep(60);
	printk(KERN_INFO "[%llu]:[%s]: CH %d PERD %d BYTE %d Total 0x%x bit %d actual_rate %ld \n",
	       ktime_to_ms(ktime_get_boottime()), __func__,
	       *(u32 *)(rt + 0x14), *(u32 *)(rt + 0x20), *(u32 *)(rt + 0x1c),
	       *(u32 *)(rt + 0x3c), *(u32 *)(rt + 0x18),
	       *(unsigned long *)(rt + 0x2f4));
	return 0;
}

static inline int capture_resume(void *dev)
{
	u8 *rt = dev;

	if (test_bit(3, (unsigned long *)(rt + 0x304)))
		return 0;

	printk(KERN_INFO "[%llu]:[%s]: resume... \n",
	       ktime_to_ms(ktime_get_boottime()), __func__);
	capture_start(rt);
	*(u32 *)(rt + 0x340) = 0;
	*(u32 *)(rt + 0x344) = 0;
	return 0;
}

static inline int set_capture_source(void *dev, unsigned long arg)
{
	u8 *rt = dev;
	unsigned int value;
	int ret;

	ret = get_user(value, (unsigned int __user *)arg);
	if (ret)
		return ret;

	pr_debug("[%llu]:[%s:%d]: IOC_SET_SOURCES value=%d \n",
		 ktime_to_ms(ktime_get_boottime()), __func__, 665, value);
	if (value > 7) /* MIXER_IN_SEL_MAX */
		value = 7;

	if (*(u32 *)(rt + 0x320) != value) {
		pr_debug("[%llu]:[%s:%d]: source=%d, src=%x \n",
			 ktime_to_ms(ktime_get_boottime()), __func__, 675,
			 *(u32 *)(rt + 0x320), value);
		/* SND_SET_MUX, MIXER_IN */
		snd_card_hwparams(*(u32 *)(rt + 0x328), 1, 1, value);
		*(u32 *)(rt + 0x320) = value;
	}
	return 0;
}

/*
 * Suspected vendor bug, kept: when get_user() fails, nothing is set but the
 * ioctl returns 0.
 */
static inline void set_capture_gain(void *dev, unsigned long arg)
{
	u8 *rt = dev;
	unsigned int gain;

	if (*(u32 *)(rt + 0x320) == 2) { /* MIXER_IN_SEL_MIC */
		if (get_user(gain, (unsigned int __user *)arg))
			return;
		if (gain > 7) /* MIC_GAIN_MAX */
			gain = 7;
		pr_debug("[%llu]:[%s:%d]: IOC_SET_GAIN, set MIC gain: %d \n",
			 ktime_to_ms(ktime_get_boottime()), __func__, 555, gain);
		/* SND_SET_GAIN, MIXER_VOL_MIC */
		if (*(u32 *)(rt + 0x300) != gain)
			snd_card_hwparams(*(u32 *)(rt + 0x328), 0, 2, gain);
		*(u32 *)(rt + 0x300) = gain;
	} else {
		if (get_user(gain, (unsigned int __user *)arg))
			return;
		if (gain > 15) /* LINEIN_GAIN_MAX */
			gain = 15;
		pr_debug("[%llu]:[%s:%d]: IOC_SET_GAIN, set LI gain: %d \n",
			 ktime_to_ms(ktime_get_boottime()), __func__, 574, gain);
		/* SND_SET_GAIN, MIXER_VOL_LI */
		if (*(u32 *)(rt + 0x2fc) != gain)
			snd_card_hwparams(*(u32 *)(rt + 0x328), 0, 1, gain);
		*(u32 *)(rt + 0x2fc) = gain;
	}
}

/*
 * dev is the capture stream object. Its offsets match struct akpcm_runtime in
 * the vendor ak_pcm_uapi.h:
 *   +0x008 dev
 *   +0x00c struct akpcm_pars cfg (28 bytes): +0x10 rate, +0x14 channels,
 *          +0x18 sample_bits, +0x1c period_bytes, +0x20 periods
 *   +0x030 io_lock, +0x03c buffer_bytes, +0x040 boundary
 *   +0x044 dma_area, +0x048 dma_addr, +0x050 ts
 *   +0x2f4 actual_rate, +0x2fc linein_gain_cur, +0x300 mic_gain_cur
 *   +0x304 runflag: bit 1 prepared, bit 3 DMA running
 *   +0x320 mixer_source, +0x328 snd_dev
 *   +0x340 last_transfer_count, +0x344 last_isr_count, +0x348 log_print
 * The command names are from the vendor ak_pcm.h; the values are the binary's.
 *
 * Suspected vendor bug, kept: IOC_GET_BUF_STATUS is defined with the 16-byte
 * struct buf_status, but only one 32-bit value is written to its start.
 *
 * Uncertain: which of the inlined helpers held the code without a log line
 * (the runflag test and the counter reset of IOC_RESUME, the copy_from_user of
 * IOC_PREPARE). The behaviour does not depend on it.
 */
long capture_ioctl(void *dev, unsigned int cmd, unsigned long arg)
{
	u8 *rt = dev;
	struct mutex *io_lock = (struct mutex *)(rt + 0x30);
	long ret = 0;

	mutex_lock(io_lock);

	switch (cmd) {
	case _IOC(_IOC_WRITE, 'P', 0xe0, 28): /* IOC_PREPARE, 0x401c50e0 */
		pr_debug("[%llu]:[%s:%d]: IOC_PREPARE \n",
			 ktime_to_ms(ktime_get_boottime()), __func__, 728);
		ret = set_capture_param(rt, arg);
		if (ret == 0)
			ret = capture_prepare(rt);
		break;

	case _IO('P', 0xe1): /* IOC_RESUME, 0x50e1 */
		pr_debug("[%llu]:[%s:%d]: IOC_RESUME \n",
			 ktime_to_ms(ktime_get_boottime()), __func__, 735);
		ret = capture_resume(rt);
		break;

	case _IO('P', 0xe3): /* IOC_RSTBUF, 0x50e3 */
		pr_debug("[%llu]:[%s:%d]: IOC_RSTBUF, reset buf \n",
			 ktime_to_ms(ktime_get_boottime()), __func__, 740);
		capture_pause(rt);
		capture_reset_ptrs(rt);
		break;

	case _IOC(_IOC_READ, 'P', 0xf2, 28): /* IOC_GET_PARS, 0x801c50f2 */
		pr_debug("[%llu]:[%s:%d]: IOC_GET_PARS \n",
			 ktime_to_ms(ktime_get_boottime()), __func__, 748);
		if (copy_to_user((void __user *)arg, rt + 0xc, 28))
			ret = -EFAULT;
		break;

	case _IOR('P', 0x10, int): /* IOC_GET_SOURCES, 0x80045010 */
		ret = put_user(*(u32 *)(rt + 0x320), (unsigned int __user *)arg);
		break;

	case _IOW('P', 0x10, int): /* IOC_SET_SOURCES, 0x40045010 */
		ret = set_capture_source(rt, arg);
		break;

	case _IOR('P', 0x30, int): { /* IOC_GET_GAIN, 0x80045030 */
		unsigned int gain;

		if (*(u32 *)(rt + 0x320) == 2) /* MIXER_IN_SEL_MIC */
			gain = *(u32 *)(rt + 0x300);
		else
			gain = *(u32 *)(rt + 0x2fc);
		ret = put_user(gain, (unsigned int __user *)arg);
		break;
	}

	case _IOW('P', 0x30, int): /* IOC_SET_GAIN, 0x40045030 */
		set_capture_gain(rt, arg);
		break;

	case _IOR('P', 0xe6, unsigned long long): { /* IOC_GETTIMER, 0x800850e6 */
		unsigned long long ts = *(u64 *)(rt + 0x50);

		if (*(u32 *)(rt + 0x348) & 1)
			pr_debug("[%llu]:[%s:%d]: ts:H %lu L %lu \n",
				 ktime_to_ms(ktime_get_boottime()), __func__, 785,
				 (unsigned long)(ts >> 32), (unsigned long)ts);
		if (copy_to_user((void __user *)arg, &ts, sizeof(ts)))
			ret = -EFAULT;
		break;
	}

	case _IOC(_IOC_READ, 'P', 0xe7, 16): { /* IOC_GET_BUF_STATUS, 0x801050e7 */
		unsigned int value = capture_get_avail(rt, NULL, NULL);

		printk(KERN_INFO "[%llu]:[%s:%d]: value:%d \n",
		       ktime_to_ms(ktime_get_boottime()), __func__, 795, value);
		ret = put_user(value, (unsigned int __user *)arg);
		break;
	}

	case _IOR('P', 0xea, unsigned long): /* IOC_GET_ACT_RATE, 0x800450ea */
		if (copy_to_user((void __user *)arg, rt + 0x2f4, 4))
			ret = -EFAULT;
		break;

	default:
		ret = -ENOTTY;
		break;
	}

	mutex_unlock(io_lock);
	return ret;
}

/*
 * Reads captured samples from the DMA ring buffer.
 *
 * Runtime offsets used. The names come from struct akpcm_runtime in the
 * vendor's ak_pcm_uapi.h, the offsets from the binary:
 *   +0x010 rate, +0x018 sample_bits, +0x01c period_bytes
 *   +0x028 hw_ptr, +0x02c app_ptr, +0x03c buffer_bytes, +0x040 boundary
 *   +0x044 dma_area, +0x050 ts, +0x060 timestamp[], +0x2ec wq
 *   +0x2f4 actual_rate, +0x304 runflag (bit 1 prepared, 2 stream, 3 DMA)
 *   +0x324 notify_threshold, +0x340 last_transfer_count, +0x348 log_print
 *   +0x34c io_trace_in, +0x350 io_trace_out
 *
 * Suspected vendor bugs, kept as in the binary:
 *   - count is returned even when fewer bytes are copied. The amount available
 *     is read again after the wait, so it can be smaller if hw_ptr has lapped
 *     app_ptr or the stream was restarted in between;
 *   - the log rate limiter divides by rate * sample_bits / (period_bytes * 8),
 *     which is 0 when a period lasts more than a second;
 *   - the timestamp correction is computed in 32 bits and wraps when 4295 or
 *     more bytes of the period remain. It also ignores the channel count.
 *
 * Uncertain: the signedness of notify_threshold (only compared for equality)
 * and the vendor's local names. 0x382 is the vendor's source line.
 */
ssize_t capture_read(void *dev, char __user *buf, size_t count,
		     loff_t *ppos, unsigned int f_flags)
{
	u8 *rt = dev;
	unsigned int period_bytes = *(u32 *)(rt + 0x1c);
	unsigned long *runflag = (unsigned long *)(rt + 0x304);
	wait_queue_head_t *wq = (wait_queue_head_t *)(rt + 0x2ec);
	unsigned long flags;
	unsigned int avail;
	unsigned int len;
	unsigned int first;
	unsigned int sample_bits;
	u8 *dma_area;
	u32 hw_pos;
	u32 app_pos;
	u32 offset;
	u64 ts;
	int ret;

	if (!test_bit(1, runflag))
		return -1;

	avail = capture_get_avail(rt, NULL, &offset);
	if (avail < count && (f_flags & O_NONBLOCK))
		return -EAGAIN;

	if (count != *(u32 *)(rt + 0x324)) {
		printk(KERN_INFO "[%llu]:[%s]: notify_threshold 0x%x -> 0x%x \n",
		       (unsigned long long)ktime_to_ms(ktime_get_boottime()),
		       __func__, *(u32 *)(rt + 0x324), count);
		*(u32 *)(rt + 0x324) = count;
	}

	*(u32 *)(rt + 0x34c) += 1;

	ret = wait_event_interruptible(*wq,
			capture_get_avail(rt, NULL, &offset) >= count ||
			(!test_bit(2, runflag) && !test_bit(3, runflag)));
	if (ret < 0)
		return -ERESTARTSYS;

	if (!test_bit(2, runflag) && !test_bit(3, runflag)) {
		printk(KERN_INFO "[%llu]:[%s]: reading but stop happen \n",
		       (unsigned long long)ktime_to_ms(ktime_get_boottime()),
		       __func__);
		return -1;
	}

	dma_area = *(u8 **)(rt + 0x44);
	avail = capture_get_avail(rt, &hw_pos, &app_pos);
	len = count < avail ? count : avail;

	if (len + app_pos > *(u32 *)(rt + 0x3c)) {
		/* the data wraps around the end of the ring buffer */
		first = *(u32 *)(rt + 0x3c) - app_pos;
		if (copy_to_user(buf, dma_area + app_pos, first))
			return -EFAULT;
		if (copy_to_user(buf + first, dma_area, len - first))
			return -EFAULT;
	} else {
		if (copy_to_user(buf, dma_area + app_pos, len))
			return -EFAULT;
	}

	local_irq_save(flags);
	*(u32 *)(rt + 0x2c) += len;
	if (*(u32 *)(rt + 0x2c) >= *(u32 *)(rt + 0x40))
		*(u32 *)(rt + 0x2c) -= *(u32 *)(rt + 0x40);
	local_irq_restore(flags);

	/*
	 * Time of the last byte read: the timestamp of its period, less the
	 * time from that byte to the end of the period, in microseconds.
	 */
	offset = (*(u32 *)(rt + 0x2c) - 1) % *(u32 *)(rt + 0x3c);
	ts = *(u64 *)(rt + 0x60 + offset / period_bytes * 8);
	sample_bits = *(u32 *)(rt + 0x18);
	ts -= (period_bytes - offset % period_bytes - 1) * 1000000 /
	      (sample_bits * *(u32 *)(rt + 0x2f4) / 8);
	*(u64 *)(rt + 0x50) = ts;

	/* log_print bit 1 logs every read, otherwise about one a second */
	if ((*(u32 *)(rt + 0x348) & 2) ||
	    capture_read_log_count++ % (sample_bits * *(u32 *)(rt + 0x10) /
			    (period_bytes * 8)) == 0)
		pr_debug("[%llu]:[%s:%d]: OUT:app 0x%x hw 0x%x ts[%d] H %lu L %lu offset_ts %d count %d \n",
			 (unsigned long long)ktime_to_ms(ktime_get_boottime()),
			 __func__, 0x382,
			 *(u32 *)(rt + 0x2c), *(u32 *)(rt + 0x28),
			 offset / period_bytes,
			 (unsigned long)(ts >> 32), (unsigned long)ts,
			 period_bytes - 1 - offset % period_bytes, count);

	*(u32 *)(rt + 0x340) += count;
	*(u32 *)(rt + 0x350) += 1;
	return count;
}

/*
 * Opens the capture stream.
 *
 * Runtime offsets used. The names come from struct akpcm_runtime in the
 * vendor's ak_pcm_uapi.h, the offsets from the binary:
 *   +0x030 io_lock, +0x2e0 rt_completion, +0x2fc linein_gain_cur
 *   +0x300 mic_gain_cur, +0x304 runflag (bit 0 opened, 1 prepared, 2 stream,
 *   3 DMA, 4 pausing), +0x320 mixer_source, +0x328 snd_dev
 *   +0x33c is_suspended, +0x34c io_trace_in, +0x350 io_trace_out
 *
 * Suspected vendor bug, kept as in the binary: when snd_card_open() fails, the
 * L2 buffer taken by snd_card_prepare() is not released.
 *
 * Uncertain: the prototype of capture_isr(), taken from l2_callback_func_t in
 * the vendor's ak_l2_inner.h. 0x39f is the vendor's source line.
 */
int capture_open(void *dev)
{
	u8 *rt = dev;
	unsigned long *runflag = (unsigned long *)(rt + 0x304);
	struct mutex *io_lock = (struct mutex *)(rt + 0x30);
	const char *comm = current->comm;
	int ret;

	/* The binary does test the address of comm, which is never NULL. */
	printk(KERN_INFO "[%llu]:[%s]: [%s@%d] runtime 0x%p \n",
	       (unsigned long long)ktime_to_ms(ktime_get_boottime()), __func__,
	       comm ? comm : "unknow", current->pid, rt);

	mutex_lock(io_lock);

	if (test_bit(0, runflag)) {
		printk(KERN_ERR "[%llu]:[%s:%d] error! ERR! capture device is already open! \n",
		       (unsigned long long)ktime_to_ms(ktime_get_boottime()),
		       __func__, 0x39f);
		ret = -1;
		goto unlock;
	}

	ret = snd_card_prepare(*(u32 *)(rt + 0x328));
	if (ret)
		goto unlock;
	ret = snd_card_open(*(u32 *)(rt + 0x328));
	if (ret)
		goto unlock;

	capture_reset_ptrs(rt);
	init_completion((struct completion *)(rt + 0x2e0));
	*(u32 *)(rt + 0x34c) = 0;
	*(u32 *)(rt + 0x350) = 0;
	*(rt + 0x33c) = 0;
	clear_bit(2, runflag);
	clear_bit(3, runflag);
	clear_bit(4, runflag);
	clear_bit(1, runflag);
	snd_card_dma_set_callback(*(u32 *)(rt + 0x328), capture_isr,
				  (unsigned long)rt);
	set_bit(0, runflag);
	mutex_unlock(io_lock);

	/* the gains and the default input are set after the lock is dropped */
	snd_card_hwparams(*(u32 *)(rt + 0x328), 0, 1, *(u32 *)(rt + 0x2fc));
	snd_card_hwparams(*(u32 *)(rt + 0x328), 0, 2, *(u32 *)(rt + 0x300));
	snd_card_hwparams(*(u32 *)(rt + 0x328), 1, 1, 2);
	*(int *)(rt + 0x320) = 2; /* MIXER_IN_SEL_MIC */

	printk(KERN_INFO "[%llu]:[%s]: successfully \n",
	       (unsigned long long)ktime_to_ms(ktime_get_boottime()), __func__);
	return 0;

unlock:
	mutex_unlock(io_lock);
	return ret;
}

/*
 * Closes the capture stream: stops it, mutes the ADC input and gives the sound
 * card and its L2 buffer back.
 *
 * Runtime offsets used. The names come from struct akpcm_runtime in the
 * vendor's ak_pcm_uapi.h, the offsets from the binary:
 *   +0x030 io_lock, +0x304 runflag (bit 0 opened, 1 prepared)
 *   +0x320 mixer_source, +0x328 snd_dev
 *
 * The results of snd_card_close() and snd_card_release() are ignored, as in the
 * binary.
 *
 * Uncertain: the meaning of the second and third arguments of
 * snd_card_hwparams(), which are read here as MIXER_IN and capture. 0x3e0 is
 * the vendor's source line.
 */
int capture_close(void *dev)
{
	u8 *rt = dev;
	unsigned long *runflag = (unsigned long *)(rt + 0x304);
	struct mutex *io_lock = (struct mutex *)(rt + 0x30);
	const char *comm = current->comm;

	/* The binary does test the address of comm, which is never NULL. */
	printk(KERN_INFO "[%llu]:[%s]: [%s@%d] runtime 0x%p \n",
	       (unsigned long long)ktime_to_ms(ktime_get_boottime()), __func__,
	       comm ? comm : "unknow", current->pid, rt);

	mutex_lock(io_lock);

	if (!test_bit(0, runflag)) {
		printk(KERN_ERR "[%llu]:[%s:%d] error! ERR! capture device is not open! \n",
		       (unsigned long long)ktime_to_ms(ktime_get_boottime()),
		       __func__, 0x3e0);
		mutex_unlock(io_lock);
		return -1;
	}

	capture_pause(rt);

	/* MIXER_IN_SEL_LINEIN (4) or MIXER_IN_SEL_MIC (2) */
	if (*(int *)(rt + 0x320) & 6) {
		snd_card_hwparams(*(u32 *)(rt + 0x328), 1, 1, 0);
		*(int *)(rt + 0x320) = 0; /* MIXER_IN_SEL_MUTE */
	}

	clear_bit(1, runflag);
	snd_card_close(*(u32 *)(rt + 0x328));
	snd_card_release(*(u32 *)(rt + 0x328));
	clear_bit(0, runflag);
	mutex_unlock(io_lock);

	printk(KERN_INFO "[%llu]:[%s]: successfully \n",
	       (unsigned long long)ktime_to_ms(ktime_get_boottime()), __func__);
	return 0;
}

/*
 * No log or assert string in the binary. Walks the circular list whose head
 * is at ctx + 4 and returns the first entry whose key field at +0x32c equals
 * key, or NULL. Each entry links through its first word. The name describes
 * the behaviour only.
 */
void *ak_pcm_find_stream(void *ctx, int key)
{
	struct list_head *head = (struct list_head *)((u8 *)ctx + 4);
	struct list_head *node = head->next;

	if (node == head)
		return NULL;
	if (*(int *)((u8 *)node + 0x32c) == key)
		return node;
	do {
		node = node->next;
		if (node == head)
			return NULL;
	} while (*(int *)((u8 *)node + 0x32c) != key);
	return node;
}

/* Debug attribute store: stream id 0 (playback). Returns count, or the kstrtouint() error. */
ssize_t playback_log_print_store(struct device *dev, struct device_attribute *attr,
				 const char *buf, size_t count)
{
	void *stream = ak_pcm_find_stream(dev->driver_data, 0);
	int ret;

	if (stream == NULL)
		return count;
	ret = kstrtouint(buf, 10, (unsigned int *)((u8 *)stream + 0x348));
	if (ret == 0)
		ret = count;
	return ret;
}

/* Debug attribute store: stream id 2 (loopback). Returns count, or the kstrtouint() error. */
ssize_t loopback_log_print_store(struct device *dev, struct device_attribute *attr,
				 const char *buf, size_t count)
{
	void *stream = ak_pcm_find_stream(dev->driver_data, 2);
	int ret;

	if (stream == NULL)
		return count;
	ret = kstrtouint(buf, 10, (unsigned int *)((u8 *)stream + 0x348));
	if (ret == 0)
		ret = count;
	return ret;
}

/* Debug attribute store: stream id 1 (capture). Returns count, or the kstrtouint() error. */
ssize_t capture_log_print_store(struct device *dev, struct device_attribute *attr,
				const char *buf, size_t count)
{
	void *stream = ak_pcm_find_stream(dev->driver_data, 1);
	int ret;

	if (stream == NULL)
		return count;
	ret = kstrtouint(buf, 10, (unsigned int *)((u8 *)stream + 0x348));
	if (ret == 0)
		ret = count;
	return ret;
}

/* Debug attribute: stream id 1 (capture). Returns scnprintf()'s result. */
ssize_t capture_log_print_show(struct device *dev, struct device_attribute *attr, char *buf)
{
	void *stream = ak_pcm_find_stream(dev->driver_data, 1);

	if (stream == NULL)
		return scnprintf(buf, PAGE_SIZE, "No capture");
	return scnprintf(buf, PAGE_SIZE, "0x%x\n", *(u32 *)((u8 *)stream + 0x348));
}

/* Debug attribute: stream id 2 (loopback). Returns scnprintf()'s result. */
ssize_t loopback_log_print_show(struct device *dev, struct device_attribute *attr, char *buf)
{
	void *stream = ak_pcm_find_stream(dev->driver_data, 2);

	if (stream == NULL)
		return scnprintf(buf, PAGE_SIZE, "No loopback");
	return scnprintf(buf, PAGE_SIZE, "0x%x\n", *(u32 *)((u8 *)stream + 0x348));
}

/* Debug attribute: stream id 0 (playback). Returns scnprintf()'s result. */
ssize_t playback_log_print_show(struct device *dev, struct device_attribute *attr, char *buf)
{
	void *stream = ak_pcm_find_stream(dev->driver_data, 0);

	if (stream == NULL)
		return scnprintf(buf, PAGE_SIZE, "No playback");
	return scnprintf(buf, PAGE_SIZE, "0x%x\n", *(u32 *)((u8 *)stream + 0x348));
}

/* Config attribute: stream id 1 (capture). Returns scnprintf()'s result. */
ssize_t capture_cfg_show(struct device *dev, struct device_attribute *attr, char *buf)
{
	u8 *stream = ak_pcm_find_stream(dev->driver_data, 1);

	if (stream == NULL)
		return scnprintf(buf, PAGE_SIZE, "No capture");
	return scnprintf(buf, PAGE_SIZE,
			 "capture cfg:\nID:%d\nRate:%d channels:%d\nsample_bits:%d\nperiod_bytes:%d periods:%d\n",
			 *(int *)(stream + 0x0c), *(int *)(stream + 0x10),
			 *(int *)(stream + 0x14), *(int *)(stream + 0x18),
			 *(int *)(stream + 0x1c), *(int *)(stream + 0x20));
}

/* Debug attribute: stream id 2 (loopback). Returns scnprintf()'s result. */
ssize_t loopback_cfg_show(struct device *dev, struct device_attribute *attr, char *buf)
{
	void *stream = ak_pcm_find_stream(dev->driver_data, 2);

	if (stream == NULL)
		return scnprintf(buf, PAGE_SIZE, "No loopback");
	return scnprintf(buf, PAGE_SIZE,
			 "loopback cfg:\nID:%d\nRate:%d channels:%d\nsample_bits:%d\nperiod_bytes:%d periods:%d\n",
			 *(u32 *)((u8 *)stream + 0xc),
			 *(u32 *)((u8 *)stream + 0x10),
			 *(u32 *)((u8 *)stream + 0x14),
			 *(u32 *)((u8 *)stream + 0x18),
			 *(u32 *)((u8 *)stream + 0x1c),
			 *(u32 *)((u8 *)stream + 0x20));
}

/* Debug attribute: stream id 0 (playback). Returns scnprintf()'s result. */
ssize_t playback_cfg_show(struct device *dev, struct device_attribute *attr, char *buf)
{
	void *stream = ak_pcm_find_stream(dev->driver_data, 0);

	if (stream == NULL)
		return scnprintf(buf, PAGE_SIZE, "No playback");
	return scnprintf(buf, PAGE_SIZE,
			 "playback cfg:\nID:%d\nRate:%d channels:%d\nsample_bits:%d\nperiod_bytes:%d periods:%d\n",
			 *(u32 *)((u8 *)stream + 0xc),
			 *(u32 *)((u8 *)stream + 0x10),
			 *(u32 *)((u8 *)stream + 0x14),
			 *(u32 *)((u8 *)stream + 0x18),
			 *(u32 *)((u8 *)stream + 0x1c),
			 *(u32 *)((u8 *)stream + 0x20));
}

/* Debug attribute: stream id 1 (capture). Returns scnprintf()'s result. */
ssize_t capture_info_show(struct device *dev, struct device_attribute *attr, char *buf)
{
	void *stream = ak_pcm_find_stream(dev->driver_data, 1);

	if (stream == NULL)
		return scnprintf(buf, PAGE_SIZE, "No capture");
	return scnprintf(buf, PAGE_SIZE,
			 "capture info:\nDMA:0x%p Cache:0x%p Size:%d\nRate:%ld\nlast_read:%d isr:%d\nflag:0x%lx\nio:IN/%d OUT/%d\n",
			 (void *)*(u32 *)((u8 *)stream + 0x44),
			 (void *)*(u32 *)((u8 *)stream + 0x58),
			 *(u32 *)((u8 *)stream + 0x3c),
			 (long)*(u32 *)((u8 *)stream + 0x2f4),
			 *(u32 *)((u8 *)stream + 0x340),
			 *(u32 *)((u8 *)stream + 0x344),
			 (unsigned long)*(u32 *)((u8 *)stream + 0x304),
			 *(u32 *)((u8 *)stream + 0x34c),
			 *(u32 *)((u8 *)stream + 0x350));
}

/* Debug attribute: stream id 2 (loopback). Returns scnprintf()'s result. */
ssize_t loopback_info_show(struct device *dev, struct device_attribute *attr, char *buf)
{
	void *stream = ak_pcm_find_stream(dev->driver_data, 2);

	if (stream == NULL)
		return scnprintf(buf, PAGE_SIZE, "No loopback");
	return scnprintf(buf, PAGE_SIZE,
			 "loopback info:\nDMA:0x%p Cache:0x%p Size:%d\nRate:%ld\nlast_read:%d isr:%d\nflag:0x%lx\nio:IN/%d OUT/%d\n",
			 (void *)*(u32 *)((u8 *)stream + 0x44),
			 (void *)*(u32 *)((u8 *)stream + 0x58),
			 *(u32 *)((u8 *)stream + 0x3c),
			 (long)*(u32 *)((u8 *)stream + 0x2f4),
			 *(u32 *)((u8 *)stream + 0x340),
			 *(u32 *)((u8 *)stream + 0x344),
			 (unsigned long)*(u32 *)((u8 *)stream + 0x304),
			 *(u32 *)((u8 *)stream + 0x34c),
			 *(u32 *)((u8 *)stream + 0x350));
}

/* Debug attribute: stream id 0 (playback). Returns scnprintf()'s result. */
ssize_t playback_info_show(struct device *dev, struct device_attribute *attr, char *buf)
{
	void *stream = ak_pcm_find_stream(dev->driver_data, 0);

	if (stream == NULL)
		return scnprintf(buf, PAGE_SIZE, "No playback");
	return scnprintf(buf, PAGE_SIZE,
			 "playback info:\nDMA:0x%p Cache:0x%p Size:%d\nRate:%ld hp_gain:%d\nlast_write:%d isr:%d\nflag:0x%lx\nio:IN/%d OUT/%d\n",
			 (void *)*(u32 *)((u8 *)stream + 0x44),
			 (void *)*(u32 *)((u8 *)stream + 0x58),
			 *(u32 *)((u8 *)stream + 0x3c),
			 (long)*(u32 *)((u8 *)stream + 0x2f4),
			 *(u32 *)((u8 *)stream + 0x2f8),
			 *(u32 *)((u8 *)stream + 0x340),
			 *(u32 *)((u8 *)stream + 0x344),
			 (unsigned long)*(u32 *)((u8 *)stream + 0x304),
			 *(u32 *)((u8 *)stream + 0x34c),
			 *(u32 *)((u8 *)stream + 0x350));
}

int ak_pcm_sys_init(int *arg1)
{
	return sysfs_create_group((struct kobject *)(*arg1 + 8), &akpcm_attr_group);
}

int ak_pcm_sys_exit(int *arg1)
{
	sysfs_remove_group((struct kobject *)(*arg1 + 8), &akpcm_attr_group);
	return 0;
}

/* stock: ak_mi_file_get_private_data() reads file->private_data */
int akpcm_loopback_close(struct inode *inode, struct file *file)
{
	return loopback_close(file->private_data);
}

/* The device struct embeds the cdev at +0x354, so the device is cdev - 0x354.
 * stock: ak_mi_inode_get_i_cdev() reads inode->i_cdev
 * stock: ak_mi_file_set_private_data() writes file->private_data */
int akpcm_loopback_open(struct inode *inode, struct file *file)
{
	struct cdev *cdev = inode->i_cdev;
	void *dev = (u8 *)cdev - 0x354;

	file->private_data = dev;
	return loopback_open(dev);
}

/* stock: ak_mi_file_get_private_data() reads file->private_data */
long akpcm_loopback_ioctl(struct file *file, unsigned int cmd, unsigned long arg)
{
	return loopback_ioctl(file->private_data, cmd, arg);
}

/* stock: ak_mi_file_get_private_data() reads file->private_data */
ssize_t akpcm_loopback_read(struct file *file, char __user *buf, size_t count,
			    loff_t *ppos)
{
	return loopback_read(file->private_data, buf, count, ppos,
			     file->f_flags);
}

/*
 * The stock code passes ak_mi_file_get_private_data()'s result in r0 to
 * capture_close() and returns capture_close()'s r0 unchanged.
 * stock: ak_mi_file_get_private_data() reads file->private_data
 */
int akpcm_capture_close(struct inode *inode, struct file *file)
{
	return capture_close(file->private_data);
}

/* The device struct embeds the cdev at +0x354, so the device is cdev - 0x354.
 * stock: ak_mi_inode_get_i_cdev() reads inode->i_cdev
 * stock: ak_mi_file_set_private_data() writes file->private_data */
int akpcm_capture_open(struct inode *inode, struct file *file)
{
	struct cdev *cdev = inode->i_cdev;
	void *dev = (u8 *)cdev - 0x354;

	file->private_data = dev;
	return capture_open(dev);
}

/* stock: ak_mi_file_get_private_data() reads file->private_data */
long akpcm_capture_ioctl(struct file *file, unsigned int cmd, unsigned long arg)
{
	return capture_ioctl(file->private_data, cmd, arg);
}

/* stock: ak_mi_file_get_private_data() reads file->private_data */
ssize_t akpcm_capture_read(struct file *file, char __user *buf, size_t count,
			   loff_t *ppos)
{
	return capture_read(file->private_data, buf, count, ppos,
			    file->f_flags);
}

/*
 * The stock code passes ak_mi_file_get_private_data()'s result in r0 to
 * playback_close() and returns playback_close()'s r0 unchanged.
 * stock: ak_mi_file_get_private_data() reads file->private_data
 */
int akpcm_playback_close(struct inode *inode, struct file *file)
{
	return playback_close(file->private_data);
}

/* The device struct embeds the cdev at +0x354, so the device is cdev - 0x354.
 * stock: ak_mi_inode_get_i_cdev() reads inode->i_cdev
 * stock: ak_mi_file_set_private_data() writes file->private_data */
int akpcm_playback_open(struct inode *inode, struct file *file)
{
	struct cdev *cdev = inode->i_cdev;
	void *dev = (u8 *)cdev - 0x354;

	file->private_data = dev;
	return playback_open(dev);
}

/* stock: ak_mi_file_get_private_data() reads file->private_data */
long akpcm_playback_ioctl(struct file *file, unsigned int cmd, unsigned long arg)
{
	return playback_ioctl(file->private_data, cmd, arg);
}

/* stock: ak_mi_file_get_private_data() reads file->private_data */
ssize_t akpcm_playback_write(struct file *file, const char __user *buf,
			     size_t count, loff_t *ppos)
{
	return playback_write(file->private_data, buf, count, ppos,
			      file->f_flags);
}

void akpcm_class_destroy(void)
{
	if (akpcm_class == NULL)
		return;
	class_destroy(akpcm_class);
	akpcm_class = NULL;
}

/*
 * No symbol in the binary; named from its own log string.
 *
 * snd_type is the stream kind: 0 playback, 1 capture, 2 loopback. minor is the
 * snd card type. Runtime offsets used: +0x008 struct device *, +0x354 struct
 * cdev.
 *
 * As in the binary, a failed device_create() leaves the cdev added and the
 * error pointer stored at +0x008.
 *
 * Uncertain: the signedness of snd_type, minor and the major at .bss + 0x2c,
 * and the names card and device, which are read off the C%dD%d in the format.
 * The binary reaches the suffix table as .rodata + 0x344 + 0x144; it is taken
 * to be a separate object because the three file_operations end there.
 * 0x17a is the vendor's source line.
 */
int akpcm_cdev_setup(struct akpcm_runtime *rt, int snd_type, unsigned int minor)
{
	u8 *runtime = (u8 *)rt;
	struct cdev *cdev = (struct cdev *)(runtime + 0x354);
	dev_t devt = MKDEV(akpcm_major, minor);
	struct device *dev;
	int card;
	int device;
	int ret;

	switch (minor) {
	case 3:
	case 4:
	case 5:
		card = 1;
		device = 0;
		break;
	case 6:
		card = 1;
		device = 1;
		break;
	case 7:
		card = 2;
		device = 0;
		break;
	default:
		card = 0;
		device = 0;
		break;
	}

	cdev_init(cdev, &akpcm_fops[snd_type]);
	ret = cdev_add(cdev, devt, 1);
	if (ret)
		return ret;

	dev = device_create(akpcm_class, NULL, devt, rt, "pcmC%dD%d%s",
			    card, device, akpcm_node_suffix[snd_type]);
	*(struct device **)(runtime + 0x8) = dev;
	if (IS_ERR(dev)) {
		printk(KERN_ERR "[%llu]:[%s:%d] error! akpcm: can't create pcmC%dD%d%s \n",
		       (unsigned long long)ktime_to_ms(ktime_get_boottime()),
		       __func__, 0x17a, card, device, akpcm_node_suffix[snd_type]);
		return PTR_ERR(dev);
	}
	return 0;
}

/*
 * Allocates and sets up the runtime of one stream, adds it to the sound card's
 * list and returns it, or NULL on failure.
 *
 * snd_type: 0 playback, 1 capture, 2 loopback. The compiler inlined
 * akpcm_playback_runtime_init(), akpcm_capture_runtime_init() and
 * akpcm_loopback_runtime_init() here; the names are in their log strings.
 *
 * Runtime offsets used. The names come from struct akpcm_runtime in the
 * vendor's ak_pcm_uapi.h, the offsets from the binary:
 *   +0x000 list
 *   +0x010 rate, +0x014 channels, +0x018 sample_bits, +0x01c period_bytes,
 *   +0x020 periods
 *   +0x030 io_lock, +0x03c buffer_bytes, +0x044 dma_area, +0x058 cache_buff
 *   +0x2ec wq, +0x2f8 hp_gain_cur, +0x2fc linein_gain_cur, +0x300 mic_gain_cur
 *   +0x304 runflag (bit 0 opened, 1 prepared, 2 stream, 3 DMA, 4 pausing)
 *   +0x328 snd_dev, +0x32c snd_type
 *
 * Suspected vendor bugs, kept as in the binary:
 *   - in the capture case the node returned by of_get_parent() is neither used
 *     nor released, so its reference leaks;
 *   - the notifier for I2S devices (snd_dev 3, 4 and 6) also runs when the
 *     setup failed;
 *   - after a failed device_create() akpcm_cdev_setup() leaves the cdev added,
 *     and the runtime holding it is freed here.
 *
 * Uncertain: the allocation size. The binary only shows the 1024-byte slab
 * (513 to 1024 bytes). 0x3a0 is the end of the last known member, the
 * work_struct at +0x390.
 * The numbers passed after the function names are the vendor's source lines.
 */
struct akpcm_runtime *akpcm_runtime_register(struct device_node *np,
					     int snd_dev, int snd_type)
{
	static struct lock_class_key playback_wq_key;
	static struct lock_class_key playback_io_lock_key;
	static struct lock_class_key capture_wq_key;
	static struct lock_class_key capture_io_lock_key;
	static struct lock_class_key loopback_wq_key;
	u8 *rt = NULL;
	unsigned long *runflag;
	int ret;

	switch (snd_type) {
	case 0:
		rt = kzalloc(0x3a0, GFP_KERNEL);
		if (!rt) {
			printk(KERN_ERR "[%llu]:[%s:%d] error! playback rt allocate failed \n",
			       (unsigned long long)ktime_to_ms(ktime_get_boottime()),
			       "akpcm_playback_runtime_init", 0x1a1);
			break;
		}
		ret = akpcm_cdev_setup((struct akpcm_runtime *)rt, 0, snd_dev);
		if (ret) {
			printk(KERN_ERR "[%llu]:[%s:%d] error! playback cdev fail %d \n",
			       (unsigned long long)ktime_to_ms(ktime_get_boottime()),
			       "akpcm_playback_runtime_init", 0x1a7, ret);
			kfree(rt);
			rt = NULL;
			break;
		}
		/* init_waitqueue_head(), written out to keep the vendor's name */
		__init_waitqueue_head((wait_queue_head_t *)(rt + 0x2ec),
				      "&(runtime->wq)", &playback_wq_key);
		runflag = (unsigned long *)(rt + 0x304);
		clear_bit(2, runflag);
		clear_bit(3, runflag);
		clear_bit(4, runflag);
		clear_bit(0, runflag);
		clear_bit(1, runflag);
		*(void **)(rt + 0x44) = NULL;
		*(void **)(rt + 0x58) = NULL;
		*(u32 *)(rt + 0x3c) = 0;
		*(u32 *)(rt + 0x10) = 8000;
		*(u32 *)(rt + 0x14) = 2;
		*(u32 *)(rt + 0x18) = 16;
		*(u32 *)(rt + 0x1c) = 0x4000;
		*(u32 *)(rt + 0x20) = 32;
		*(int *)(rt + 0x328) = snd_dev;
		*(int *)(rt + 0x32c) = 0;
		/* mutex_init(), written out to keep the vendor's name */
		__mutex_init((struct mutex *)(rt + 0x30),
			     "&(runtime->io_lock)", &playback_io_lock_key);
		if (of_property_read_u32(np, "hp_gain", (u32 *)(rt + 0x2f8)))
			*(u32 *)(rt + 0x2f8) = 4;
		break;

	case 1:
		of_get_parent(np);
		rt = kzalloc(0x3a0, GFP_KERNEL);
		if (!rt) {
			printk(KERN_ERR "[%llu]:[%s:%d] error! capture rt allocate failed \n",
			       (unsigned long long)ktime_to_ms(ktime_get_boottime()),
			       "akpcm_capture_runtime_init", 0x1e2);
			break;
		}
		ret = akpcm_cdev_setup((struct akpcm_runtime *)rt, 1, snd_dev);
		if (ret) {
			printk(KERN_ERR "[%llu]:[%s:%d] error! capture cdev fail %d \n",
			       (unsigned long long)ktime_to_ms(ktime_get_boottime()),
			       "akpcm_capture_runtime_init", 0x1e8, ret);
			kfree(rt);
			rt = NULL;
			break;
		}
		__init_waitqueue_head((wait_queue_head_t *)(rt + 0x2ec),
				      "&(runtime->wq)", &capture_wq_key);
		runflag = (unsigned long *)(rt + 0x304);
		clear_bit(2, runflag);
		clear_bit(3, runflag);
		clear_bit(4, runflag);
		clear_bit(0, runflag);
		clear_bit(1, runflag);
		*(void **)(rt + 0x44) = NULL;
		*(void **)(rt + 0x58) = NULL;
		*(u32 *)(rt + 0x3c) = 0;
		*(u32 *)(rt + 0x10) = 8000;
		*(u32 *)(rt + 0x14) = 1;
		*(u32 *)(rt + 0x18) = 16;
		*(u32 *)(rt + 0x1c) = 0x4000;
		*(u32 *)(rt + 0x20) = 16;
		*(int *)(rt + 0x328) = snd_dev;
		*(int *)(rt + 0x32c) = 1;
		__mutex_init((struct mutex *)(rt + 0x30),
			     "&(runtime->io_lock)", &capture_io_lock_key);
		if (of_property_read_u32(np, "mic_gain", (u32 *)(rt + 0x300)))
			*(u32 *)(rt + 0x300) = 3;
		if (of_property_read_u32(np, "linein_gain", (u32 *)(rt + 0x2fc)))
			*(u32 *)(rt + 0x2fc) = 3;
		break;

	case 2:
		rt = kzalloc(0x3a0, GFP_KERNEL);
		if (!rt) {
			printk(KERN_ERR "[%llu]:[%s:%d] error! loopback rt allocate failed \n",
			       (unsigned long long)ktime_to_ms(ktime_get_boottime()),
			       "akpcm_loopback_runtime_init", 0x226);
			break;
		}
		ret = akpcm_cdev_setup((struct akpcm_runtime *)rt, 2, snd_dev);
		if (ret) {
			printk(KERN_ERR "[%llu]:[%s:%d] error! loopback cdev fail %d \n",
			       (unsigned long long)ktime_to_ms(ktime_get_boottime()),
			       "akpcm_loopback_runtime_init", 0x22c, ret);
			kfree(rt);
			rt = NULL;
			break;
		}
		/* io_lock and the default format are not set up for loopback */
		__init_waitqueue_head((wait_queue_head_t *)(rt + 0x2ec),
				      "&(runtime->wq)", &loopback_wq_key);
		*(void **)(rt + 0x44) = NULL;
		*(void **)(rt + 0x58) = NULL;
		*(u32 *)(rt + 0x3c) = 0;
		*(int *)(rt + 0x328) = snd_dev;
		*(int *)(rt + 0x32c) = 2;
		runflag = (unsigned long *)(rt + 0x304);
		clear_bit(2, runflag);
		clear_bit(3, runflag);
		clear_bit(4, runflag);
		clear_bit(0, runflag);
		clear_bit(1, runflag);
		break;

	default:
		printk(KERN_ERR "[%llu]:[%s:%d] error! err snd_type@%d \n",
		       (unsigned long long)ktime_to_ms(ktime_get_boottime()),
		       __func__, 0x262, snd_type);
		break;
	}

	if (rt)
		list_add_tail((struct list_head *)rt,
			      (struct list_head *)((u8 *)akpcm_context + 0x4));

	switch (snd_dev) {
	case 3:
	case 4:
	case 6:
		/* hands snd_card_register() to the I2S driver */
		ak_notifier_call_chain(4, snd_card_register);
		break;
	}
	return (struct akpcm_runtime *)rt;
}

/*
 * No symbol in the binary; named from its own log string.
 *
 * rt is the list node at the start of the runtime. Offsets used:
 *   +0x008 struct device * (from device_create)
 *   +0x03c buffer_bytes, +0x044 dma_area, +0x048 dma_addr
 *   +0x058 cache_buff
 *   +0x328 snd_dev (sound card index), also the char device minor
 *   +0x32c snd_type: 0 playback, 1 capture, 2 loopback
 * The field names come from struct akpcm_runtime in the vendor's
 * ak_pcm_uapi.h; the offsets come from the binary.
 *   +0x354 struct cdev
 *
 * Suspected vendor bugs, kept as in the binary:
 *   - snd_dev at +0x328 is read after the runtime has been freed;
 *   - device_destroy() runs before dma_unmap_single() uses the device
 *     pointer at +0x008.
 *
 * Uncertain: the signedness of the major at .bss + 0x2c. It does not change
 * the generated code here.
 */
int akpcm_runtime_unregister(struct list_head *rt)
{
	u8 *runtime = (u8 *)rt;

	device_destroy(akpcm_class,
		       MKDEV(akpcm_major, *(u32 *)(runtime + 0x328)));
	cdev_del((struct cdev *)(runtime + 0x354));

	switch (*(int *)(runtime + 0x32c)) {
	case 0:
		if (*(void **)(runtime + 0x44)) {
			dma_unmap_single(*(struct device **)(runtime + 0x8),
					 *(dma_addr_t *)(runtime + 0x48),
					 *(u32 *)(runtime + 0x3c),
					 DMA_TO_DEVICE);
			kfree(*(void **)(runtime + 0x44));
			*(void **)(runtime + 0x44) = NULL;
		}
		if (*(void **)(runtime + 0x58)) {
			vfree(*(void **)(runtime + 0x58));
			*(void **)(runtime + 0x58) = NULL;
		}
		break;
	case 1:
		if (*(void **)(runtime + 0x44)) {
			dma_unmap_single(*(struct device **)(runtime + 0x8),
					 *(dma_addr_t *)(runtime + 0x48),
					 *(u32 *)(runtime + 0x3c),
					 DMA_FROM_DEVICE);
			kfree(*(void **)(runtime + 0x44));
			*(void **)(runtime + 0x44) = NULL;
		}
		if (*(void **)(runtime + 0x58)) {
			kfree(*(void **)(runtime + 0x58));
			*(void **)(runtime + 0x58) = NULL;
		}
		break;
	case 2:
		if (*(void **)(runtime + 0x58)) {
			vfree(*(void **)(runtime + 0x58));
			*(void **)(runtime + 0x58) = NULL;
		}
		if (*(void **)(runtime + 0x44)) {
			vfree(*(void **)(runtime + 0x44));
			*(void **)(runtime + 0x44) = NULL;
		}
		break;
	default:
		printk(KERN_ERR "[%llu]:[%s:%d] error! err snd_type@%d \n",
		       (unsigned long long)ktime_to_ms(ktime_get_boottime()),
		       __func__, 0x2ac, *(int *)(runtime + 0x32c));
		break;
	}

	list_del_init(rt);
	kfree(runtime);

	/* use after free, as in the stock code */
	switch (*(int *)(runtime + 0x328)) {
	case 3:
	case 4:
	case 6:
		snd_card_unregister(*(int *)(runtime + 0x328));
		break;
	}
	return 0;
}

/*
 * Walks the runtime list at ctx + 4 and unregisters every node.
 * No log string in this function; the name describes its behaviour.
 */
int akpcm_runtime_unregister_all(void *ctx)
{
	struct list_head *head, *pos, *n;

	if (!ctx)
		return -EINVAL;
	head = (struct list_head *)((u8 *)ctx + 4);
	list_for_each_safe(pos, n, head)
		akpcm_runtime_unregister(pos);
	return 0;
}

/*
 * Notifier callback; its address is stored in the notifier block at
 * .data + 0x120. The action holds the group in bits 16-31 and the event in
 * bits 0-15 (AK_NOTIFIER_EVENT_GROUP/VAL in mach/ak_notifier.h):
 *   group 0                  AK_NOTIFIER_EVENT_GROUP_AUDIO
 *   event 2 (SUB_ALIVE)      answers with event 0 (AUDIO_ALIVE) and passes
 *                            akpcm_runtime_register to the sub driver
 *   event 3 (SUB_REMOVE)     data is the runtime to unregister
 *
 * Uncertain: the prototype of akpcm_runtime_register() comes from the vendor
 * header ak_pcm_uapi.h. Only its address is used here, so this function does
 * not confirm it.
 */
int akpcm_notifier_call(struct notifier_block *nb, unsigned long action,
			void *data)
{
	unsigned int group = (action >> 16) & 0xffff;
	unsigned int event = action & 0xffff;

	printk(KERN_INFO "[%llu]:[%s:%d]: akpcm: group#%d event#%d \n",
	       (unsigned long long)ktime_to_ms(ktime_get_boottime()),
	       __func__, 0x51, group, event);

	if (group != 0)
		return NOTIFY_DONE;

	switch (event) {
	case 2:
		ak_notifier_call_chain(0, akpcm_runtime_register);
		break;
	case 3:
		akpcm_runtime_unregister(data);
		break;
	}
	return NOTIFY_OK;
}

/*
 * Platform driver remove callback. pcm is the context akpcm_probe() allocated.
 *
 * Offsets used, named after the clocks akpcm_probe() looks up:
 *   +0x18 "sddac_gclk", +0x1c "sddac_clk", +0x20 "sddachs_clk"
 *   +0x24 "sdadc_gclk", +0x28 "sdadc_clk", +0x2c "sdadchs_clk"
 *   +0x30, +0x34, +0x38 the clocks pdm_open() and pdm_close() use;
 *                       akpcm_probe() releases them on failure but never sets
 *                       them
 *
 * Suspected vendor bug, kept as in the binary: g_ak_snd_card + 0x20 and
 * g_bss_0030 still point to the context after it is freed, because
 * snd_card_deinit() does nothing.
 */
int akpcm_remove(struct platform_device *pdev)
{
	u8 *pcm = platform_get_drvdata(pdev);
	dev_t devt = MKDEV(akpcm_major, 0);

	/* event 1, group 0: AK_NOTIFIER_AUDIO_REMOVE in mach/ak_notifier.h */
	ak_notifier_call_chain(1, NULL);
	unregister_ak_notifier(&akpcm_notifier);

	/* 0x3b6 is the vendor's source line number */
	printk(KERN_INFO "[%llu]:[%s:%d]: akpcm_remove pcm 0x%p \n",
	       (unsigned long long)ktime_to_ms(ktime_get_boottime()),
	       __func__, 0x3b6, pcm);

	ak_pcm_sys_exit((int *)pcm);
	snd_card_deinit();
	akpcm_runtime_unregister_all(pcm);
	unregister_chrdev_region(devt, 3);
	/* destroys the device class */
	akpcm_class_destroy();

	clk_put(*(struct clk **)(pcm + 0x24));
	clk_put(*(struct clk **)(pcm + 0x28));
	clk_put(*(struct clk **)(pcm + 0x2c));
	clk_put(*(struct clk **)(pcm + 0x18));
	clk_put(*(struct clk **)(pcm + 0x1c));
	clk_put(*(struct clk **)(pcm + 0x20));
	clk_put(*(struct clk **)(pcm + 0x30));
	clk_put(*(struct clk **)(pcm + 0x34));
	clk_put(*(struct clk **)(pcm + 0x38));
	kfree(pcm);
	return 0;
}

/*
 * Inlined in akpcm_probe(); the name comes from its log strings. Creates the
 * device class and reserves three char device numbers. The numbers passed after
 * the function name are the vendor's source lines.
 */
static inline int akpcm_class_setup(void)
{
	dev_t devt;
	int ret;

	/* the lock class key of class_create() is at .bss + 0x34 */
	akpcm_class = class_create(THIS_MODULE, "akpcm");
	if (IS_ERR(akpcm_class)) {
		ret = PTR_ERR(akpcm_class);
		printk(KERN_ERR "[%llu]:[%s:%d] error! akpcm: can't register %s\n \n",
		       (unsigned long long)ktime_to_ms(ktime_get_boottime()),
		       __func__, 264, "akpcm");
		/* class_destroy() ignores an error pointer */
		class_destroy(akpcm_class);
		return ret;
	}

	if (akpcm_major) {
		devt = MKDEV(akpcm_major, 0);
		ret = register_chrdev_region(devt, 3, "pcmchar");
		if (ret < 0) {
			printk(KERN_ERR "[%llu]:[%s:%d] error! akpcm: can't alloc chrdev\n \n",
			       (unsigned long long)ktime_to_ms(ktime_get_boottime()),
			       __func__, 272);
			goto destroy;
		}
	} else {
		ret = alloc_chrdev_region(&devt, 0, 3, "pcmchar");
		if (ret < 0) {
			printk(KERN_ERR "[%llu]:[%s:%d] error! akpcm: can't region chrdev\n \n",
			       (unsigned long long)ktime_to_ms(ktime_get_boottime()),
			       __func__, 278);
			goto destroy;
		}
		akpcm_major = MAJOR(devt);
	}

	printk(KERN_INFO "[%llu]:[%s:%d]: akpcm: pcm_major %d \n",
	       (unsigned long long)ktime_to_ms(ktime_get_boottime()),
	       __func__, 284, akpcm_major);
	return 0;

destroy:
	class_destroy(akpcm_class);
	return ret;
}

/*
 * Platform driver probe callback.
 *
 * Offsets in the context it allocates:
 *   +0x00 struct device *, +0x04 list of runtimes
 *   +0x0c the part passed to snd_card_init(), starting with the "speak-gpios"
 *         number; +0x10 its active level, +0x14 "pd-hpvcm" as 0 or 1
 *   +0x18 "sddac_gclk", +0x1c "sddac_clk", +0x20 "sddachs_clk"
 *   +0x24 "sdadc_gclk", +0x28 "sdadc_clk", +0x2c "sdadchs_clk"
 *   +0x30, +0x34, +0x38 clocks released on failure but never set here
 *   +0x3c "analog_ctrl_res" registers, +0x40 "adda_cfg_res" registers
 * In the runtime, +0x328 is snd_dev; 7 is SND_CARD_PDM_RECV in the vendor's
 * ak_pcm_uapi.h.
 *
 * Suspected vendor bugs, kept as in the binary:
 *   - the results of devm_pinctrl_get() and of_clk_get_by_name() are not
 *     checked, so error pointers are stored and later used;
 *   - g_bss_0030 and the driver data still point to the context after a failure
 *     has freed it;
 *   - a failure after akpcm_class_setup() does not release the char device
 *     numbers, and one inside the child loop leaks the child's reference;
 *   - when akpcm_class_setup() fails, g_bss_0028 keeps the destroyed class.
 *
 * Uncertain: the allocation size. The binary only shows the 96-byte slab (65 to
 * 96 bytes); 0x44 is the end of the last member seen. The signedness of the
 * major is not visible either. 767, 798 and 901 are the vendor's source lines.
 */
int akpcm_probe(struct platform_device *pdev)
{
	struct device *dev = &pdev->dev;
	/* stock: ak_mi_platform_device_get_dev_of_node() */
	struct device_node *np = pdev->dev.of_node;
	struct device_node *child;
	struct pinctrl *pinctrl;
	struct pinctrl_state *state;
	struct akpcm_runtime *rt;
	struct resource *res;
	u32 speak_en;
	u32 pd_hpvcm;
	u32 snd_dev;
	u32 snd_type;
	u8 *pcm;
	int ret;

	pinctrl = devm_pinctrl_get(dev);

	pcm = kzalloc(0x44, GFP_KERNEL);
	if (!pcm) {
		dev_err(dev, "akpcm probe alloc memory fail\n");
		return -ENOMEM;
	}
	akpcm_context = pcm;
	INIT_LIST_HEAD((struct list_head *)(pcm + 0x4));

	*(int *)(pcm + 0xc) = of_get_named_gpio_flags(np, "speak-gpios", 0, NULL);
	if (*(int *)(pcm + 0xc) >= 0) {
		if (of_property_read_u32(np, "speak-gpios-en", &speak_en) < 0)
			speak_en = 1;
		*(u32 *)(pcm + 0x10) = speak_en;
	}
	printk(KERN_INFO "[%llu]:[%s:%d]: SPEAKER @%d(lv %d) \n",
	       (unsigned long long)ktime_to_ms(ktime_get_boottime()),
	       __func__, 767, *(int *)(pcm + 0xc), *(u32 *)(pcm + 0x10));

	if (of_property_read_u32(np, "pd-hpvcm", &pd_hpvcm) < 0)
		pd_hpvcm = 1;
	*(u32 *)(pcm + 0x14) = !!pd_hpvcm;

	*(struct device **)pcm = dev;
	platform_set_drvdata(pdev, pcm);

	ret = akpcm_class_setup();
	if (ret) {
		dev_err(dev, "akpcm_class_setup %d\n", ret);
		goto free;
	}

	for_each_child_of_node(np, child) {
		ret = of_property_read_u32(child, "snd-dev", &snd_dev);
		if (ret) {
			dev_err(dev, "bad prop@snd-dev\n");
			goto unregister;
		}
		ret = of_property_read_u32(child, "snd-type", &snd_type);
		if (ret) {
			dev_err(dev, "bad prop@snd-type\n");
			goto unregister;
		}

		rt = akpcm_runtime_register(child, snd_dev, snd_type);
		printk(KERN_INFO "[%llu]:[%s:%d]: rt#0x%p@snd_dev#%d snd_type#%d \n",
		       (unsigned long long)ktime_to_ms(ktime_get_boottime()),
		       __func__, 798, rt, snd_dev, snd_type);
		if (!rt) {
			ret = -ENODEV;
			goto unregister;
		}

		if (*(int *)((u8 *)rt + 0x328) == 7) {
			state = pinctrl_lookup_state(pinctrl, "pdm_pins");
			if (IS_ERR(state)) {
				dev_err(dev, "bad prop@pdm_pins\n");
				ret = -ENODEV;
				goto unregister;
			}
			ret = pinctrl_select_state(pinctrl, state);
			if (ret) {
				dev_err(dev, "fail pinctrl@pdm_pins\n");
				goto unregister;
			}
		}
	}

	res = platform_get_resource(pdev, IORESOURCE_MEM, 0);
	if (!res) {
		dev_err(dev, "no memory resource for analog_ctrl_res\n");
		ret = -ENXIO;
		goto unregister;
	}
	*(void __iomem **)(pcm + 0x3c) = devm_ioremap(dev, res->start,
						      resource_size(res));
	if (!*(void __iomem **)(pcm + 0x3c)) {
		dev_err(dev, "could not remap analog_ctrl_res memory\n");
		ret = -ENXIO;
		goto unregister;
	}

	res = platform_get_resource(pdev, IORESOURCE_MEM, 1);
	if (!res) {
		dev_err(dev, "no memory resource for adda_cfg_res\n");
		ret = -ENXIO;
		goto unregister;
	}
	*(void __iomem **)(pcm + 0x40) = devm_ioremap(dev, res->start,
						      resource_size(res));
	if (!*(void __iomem **)(pcm + 0x40)) {
		dev_err(dev, "could not remap adda_cfg_res memory\n");
		ret = -ENXIO;
		goto unregister;
	}

	*(struct clk **)(pcm + 0x24) = of_clk_get_by_name(np, "sdadc_gclk");
	*(struct clk **)(pcm + 0x28) = of_clk_get_by_name(np, "sdadc_clk");
	*(struct clk **)(pcm + 0x2c) = of_clk_get_by_name(np, "sdadchs_clk");
	*(struct clk **)(pcm + 0x18) = of_clk_get_by_name(np, "sddac_gclk");
	*(struct clk **)(pcm + 0x1c) = of_clk_get_by_name(np, "sddac_clk");
	*(struct clk **)(pcm + 0x20) = of_clk_get_by_name(np, "sddachs_clk");

	ret = snd_card_init(pcm + 0xc);
	if (ret) {
		dev_err(dev, "sound card init fail %d\n", ret);
		goto put_clk;
	}

	/* a sysfs failure is logged but does not fail the probe */
	if (ak_pcm_sys_init((int *)pcm))
		dev_err(dev, "sys fs init fail\n");

	/* event 0, group 0: AK_NOTIFIER_AUDIO_ALIVE in mach/ak_notifier.h */
	ak_notifier_call_chain(0, akpcm_runtime_register);
	register_ak_notifier(&akpcm_notifier);

	printk(KERN_INFO "[%llu]:[%s:%d]: successful! \n",
	       (unsigned long long)ktime_to_ms(ktime_get_boottime()),
	       __func__, 901);
	return 0;

put_clk:
	clk_put(*(struct clk **)(pcm + 0x24));
	clk_put(*(struct clk **)(pcm + 0x28));
	clk_put(*(struct clk **)(pcm + 0x2c));
	clk_put(*(struct clk **)(pcm + 0x18));
	clk_put(*(struct clk **)(pcm + 0x1c));
	clk_put(*(struct clk **)(pcm + 0x20));
	clk_put(*(struct clk **)(pcm + 0x30));
	clk_put(*(struct clk **)(pcm + 0x34));
	clk_put(*(struct clk **)(pcm + 0x38));
unregister:
	akpcm_runtime_unregister_all(pcm);
	/* destroys the device class */
	akpcm_class_destroy();
free:
	kfree(pcm);
	return ret;
}

/*
 * Monotonic time in microseconds. The seconds are truncated to 32 bits
 * (ktime_get_ts() converts to struct timespec) before the signed 64-bit
 * multiply. Uncertain: whether the return type is signed. The callers store the
 * 64-bit value unchanged; u64 follows the timestamp[] array in ak_pcm_uapi.h.
 */
u64 get_current_microsecond(void)
{
	struct timespec ts;

	ktime_get_ts(&ts);
	return (s64)ts.tv_sec * 1000000 + ts.tv_nsec / 1000;
}

int pcm_clk_enable(struct clk *clk)
{
	int ret;

	ret = clk_prepare(clk);
	if (ret)
		return ret;
	ret = clk_enable(clk);
	if (ret == 0)
		return 0;
	clk_unprepare(clk);
	return ret;
}

void pcm_clk_disable(struct clk *clk)
{
	if (IS_ERR_VALUE((unsigned long)clk))
		return;
	if (!__clk_is_enabled(clk))
		return;
	clk_disable(clk);
	clk_unprepare(clk);
}

unsigned long pcm_clk_get_rate(struct clk *clk)
{
	return clk_get_rate(clk);
}

/*
 * Enables the two DAC clocks, sets the first to the rate in fmt and the second
 * to a multiple of 1 MHz looked up from that rate.
 *
 * The log strings show three functions inlined here: dac_set_samplerate() for
 * the clock at dev + 0x10 ("clk_sddac"), dac_set_highspeed() for the clock at
 * dev + 0x14 ("dachs"), and dac_cal_hsclk() for the table lookup. dev is the
 * pointer kept at g_ak_snd_card + 0x20. The %d values are the vendor's source
 * lines.
 *
 * Returns the first clock's resulting rate, or -ENODEV if it could not be
 * enabled. The second clock never affects the result.
 *
 * Suspected vendor bug: an error pointer is only logged. It is still passed to
 * clk_prepare(), which would dereference it.
 *
 * Uncertain: what dac_set_highspeed() returned, since nothing uses it, and the
 * signedness of the return type. fmt is named after the caller's declaration;
 * the function only uses it as a rate in Hz.
 */
int dac_hw_setformat(void *dev, u32 fmt)
{
	struct clk *clk;
	unsigned long rate;
	int ret;

	/* Inlined dac_set_samplerate(). */
	if (IS_ERR(*(struct clk **)((u8 *)dev + 0x10)))
		printk(KERN_ERR "[%llu]:[%s:%d] error! get clk_sddac fail p_clk:%p \n",
		       (unsigned long long)ktime_to_ms(ktime_get_boottime()),
		       "dac_set_samplerate", 0x77,
		       *(struct clk **)((u8 *)dev + 0x10));
	else
		pr_debug("[%llu]:[%s:%d]: get clk_sddac success p_clk:%p \n\n",
			 (unsigned long long)ktime_to_ms(ktime_get_boottime()),
			 "dac_set_samplerate", 0x75,
			 *(struct clk **)((u8 *)dev + 0x10));

	clk = *(struct clk **)((u8 *)dev + 0x10);
	if (clk_prepare_enable(clk)) {
		printk(KERN_ERR "[%llu]:[%s:%d] error! prepare & enable clk_sddac fail p_clk:%p \n",
		       (unsigned long long)ktime_to_ms(ktime_get_boottime()),
		       "dac_set_samplerate", 0x7b,
		       *(struct clk **)((u8 *)dev + 0x10));
		ret = -ENODEV;
	} else {
		pr_debug("[%llu]:[%s:%d]: prepare & enable clk_sddac success p_clk:%p \n\n",
			 (unsigned long long)ktime_to_ms(ktime_get_boottime()),
			 "dac_set_samplerate", 0x7f,
			 *(struct clk **)((u8 *)dev + 0x10));
		clk_set_rate(*(struct clk **)((u8 *)dev + 0x10), fmt);
		rate = clk_get_rate(*(struct clk **)((u8 *)dev + 0x10));
		printk(KERN_INFO "[%llu]:[%s]: sddac_clk:%lu \n",
		       (unsigned long long)ktime_to_ms(ktime_get_boottime()),
		       "dac_set_samplerate", rate);
		ret = rate;
	}

	/* Inlined dac_set_highspeed(). */
	if (IS_ERR(*(struct clk **)((u8 *)dev + 0x14)))
		printk(KERN_ERR "[%llu]:[%s:%d] error! %s get dachs fail p_clk:%p \n",
		       (unsigned long long)ktime_to_ms(ktime_get_boottime()),
		       "dac_set_highspeed", 0xac, "dac_set_highspeed",
		       *(struct clk **)((u8 *)dev + 0x14));
	else
		pr_debug("[%llu]:[%s:%d]: %s get dachssuccess p_clk:%p \n\n",
			 (unsigned long long)ktime_to_ms(ktime_get_boottime()),
			 "dac_set_highspeed", 0xa9, "dac_set_highspeed",
			 *(struct clk **)((u8 *)dev + 0x14));

	clk = *(struct clk **)((u8 *)dev + 0x14);
	if (clk_prepare_enable(clk)) {
		printk(KERN_ERR "[%llu]:[%s:%d] error! %s prepare & enable dachs fail p_clk:%p \n",
		       (unsigned long long)ktime_to_ms(ktime_get_boottime()),
		       "dac_set_highspeed", 0xb0, "dac_set_highspeed",
		       *(struct clk **)((u8 *)dev + 0x14));
	} else {
		/* Inlined dac_cal_hsclk(). The binary copies both tables to the stack. */
		unsigned int max_rate[5] = { 8000, 16000, 24000, 48000, 96000 };
		unsigned int hsclk_mhz[5] = { 6, 12, 18, 36, 72 };
		unsigned long dachs_clk;
		int i;

		for (i = 0; i < ARRAY_SIZE(max_rate); i++) {
			if (fmt <= max_rate[i])
				break;
		}
		/* Rates above 96 kHz use the last entry. */
		if (i == ARRAY_SIZE(max_rate))
			dachs_clk = hsclk_mhz[ARRAY_SIZE(hsclk_mhz) - 1] * 1000000;
		else
			dachs_clk = hsclk_mhz[i] * 1000000;
		printk(KERN_INFO "[%llu]:[%s]: @dac_cal_hsclk, dachs_clk = %lu \n",
		       (unsigned long long)ktime_to_ms(ktime_get_boottime()),
		       "dac_cal_hsclk", dachs_clk);

		printk(KERN_INFO "[%llu]:[%s]: set dachs_clk = %lu \n",
		       (unsigned long long)ktime_to_ms(ktime_get_boottime()),
		       "dac_set_highspeed", dachs_clk);
		clk_set_rate(*(struct clk **)((u8 *)dev + 0x14), dachs_clk);
		rate = clk_get_rate(*(struct clk **)((u8 *)dev + 0x14));
		printk(KERN_INFO "[%llu]:[%s]: get dachs_clk:%lu end \n",
		       (unsigned long long)ktime_to_ms(ktime_get_boottime()),
		       "dac_set_highspeed", rate);
	}
	return ret;
}

/*
 * Enables the two ADC clocks, sets the first to the rate in fmt and the second
 * to a fixed 56 MHz.
 *
 * The log strings show two functions inlined here: adc_set_samplerate() for
 * the clock at dev + 0x1c ("clk_sdadc") and adc_set_highspeed() for the clock
 * at dev + 0x20 ("adchs"). dev is the pointer kept at g_ak_snd_card + 0x20.
 * The %d values are the vendor's source lines.
 *
 * Returns the first clock's resulting rate, or -ENODEV if it could not be
 * enabled. The second clock never affects the result.
 *
 * Suspected vendor bug: an error pointer is only logged. It is still passed to
 * clk_prepare(), which would dereference it.
 *
 * Uncertain: what adc_set_highspeed() returned, since nothing uses it, and the
 * signedness of the return type. fmt is named after the callers' declaration;
 * the function only uses it as a rate in Hz.
 */
int adc_hw_setformat(void *dev, u32 fmt)
{
	struct clk *clk;
	unsigned long rate;
	int ret;

	/* Inlined adc_set_samplerate(). */
	if (IS_ERR(*(struct clk **)((u8 *)dev + 0x1c)))
		printk(KERN_ERR "[%llu]:[%s:%d] error! get clk_sdadc fail p_clk:%p \n",
		       (unsigned long long)ktime_to_ms(ktime_get_boottime()),
		       "adc_set_samplerate", 0x39,
		       *(struct clk **)((u8 *)dev + 0x1c));
	else
		pr_debug("[%llu]:[%s:%d]: get clk_sdadc success p_clk:%p \n\n",
			 (unsigned long long)ktime_to_ms(ktime_get_boottime()),
			 "adc_set_samplerate", 0x37,
			 *(struct clk **)((u8 *)dev + 0x1c));

	clk = *(struct clk **)((u8 *)dev + 0x1c);
	if (clk_prepare_enable(clk)) {
		printk(KERN_ERR "[%llu]:[%s:%d] error! prepare & enable clk_sdadc fail p_clk:%p \n",
		       (unsigned long long)ktime_to_ms(ktime_get_boottime()),
		       "adc_set_samplerate", 0x3d,
		       *(struct clk **)((u8 *)dev + 0x1c));
		ret = -ENODEV;
	} else {
		clk_set_rate(*(struct clk **)((u8 *)dev + 0x1c), fmt);
		rate = clk_get_rate(*(struct clk **)((u8 *)dev + 0x1c));
		printk(KERN_INFO "[%llu]:[%s]: sdadc_clk:%lu \n",
		       (unsigned long long)ktime_to_ms(ktime_get_boottime()),
		       "adc_set_samplerate", rate);
		ret = rate;
	}

	/* Inlined adc_set_highspeed(). */
	if (IS_ERR(*(struct clk **)((u8 *)dev + 0x20)))
		printk(KERN_ERR "[%llu]:[%s:%d] error! get adchs fail p_clk:%p \n",
		       (unsigned long long)ktime_to_ms(ktime_get_boottime()),
		       "adc_set_highspeed", 0x58,
		       *(struct clk **)((u8 *)dev + 0x20));
	else
		pr_debug("[%llu]:[%s:%d]: get adchs success p_clk:%p \n\n",
			 (unsigned long long)ktime_to_ms(ktime_get_boottime()),
			 "adc_set_highspeed", 0x56,
			 *(struct clk **)((u8 *)dev + 0x20));

	clk = *(struct clk **)((u8 *)dev + 0x20);
	if (clk_prepare_enable(clk)) {
		printk(KERN_ERR "[%llu]:[%s:%d] error! prepare & enable adchs fail p_clk:%p \n",
		       (unsigned long long)ktime_to_ms(ktime_get_boottime()),
		       "adc_set_highspeed", 0x5c,
		       *(struct clk **)((u8 *)dev + 0x20));
	} else {
		clk_set_rate(*(struct clk **)((u8 *)dev + 0x20), 56000000);
		rate = clk_get_rate(*(struct clk **)((u8 *)dev + 0x20));
		printk(KERN_INFO "[%llu]:[%s]: adchs_clk:%lu \n",
		       (unsigned long long)ktime_to_ms(ktime_get_boottime()),
		       "adc_set_highspeed", rate);
	}
	return ret;
}

/*
 * Enables the two PDM clocks and sets both to the rate in fmt.
 *
 * The log strings show two functions inlined here: pdm_set_samplerate() for
 * the clock at dev + 0x28 ("pdm_i2sm") and pdm_set_highspeed() for the clock at
 * dev + 0x2c ("pdm_hsclk"). dev is the pointer kept at g_ak_snd_card + 0x20.
 * 0xe0 and 0xf5 are the vendor's source lines.
 *
 * Returns the first clock's resulting rate, -ENODEV if it could not be enabled,
 * or 0 if its pointer is an error value. The second clock never affects the
 * result.
 *
 * Uncertain: what pdm_set_highspeed() returned, since nothing uses it, and the
 * signedness of the return type. fmt is named after the callers' declaration;
 * the function only uses it as a rate in Hz.
 */
int pdm_hw_setformat(void *dev, u32 fmt)
{
	struct clk *clk;
	unsigned long rate;
	int ret;

	/* Inlined pdm_set_samplerate(). */
	clk = *(struct clk **)((u8 *)dev + 0x28);
	if (IS_ERR(clk)) {
		ret = 0;
	} else if (clk_prepare_enable(clk)) {
		printk(KERN_ERR "[%llu]:[%s:%d] error! prepare & enable pdm_i2sm fail p_clk:%p \n",
		       (unsigned long long)ktime_to_ms(ktime_get_boottime()),
		       "pdm_set_samplerate", 0xe0,
		       *(struct clk **)((u8 *)dev + 0x28));
		ret = -ENODEV;
	} else {
		clk_set_rate(*(struct clk **)((u8 *)dev + 0x28), fmt);
		rate = clk_get_rate(*(struct clk **)((u8 *)dev + 0x28));
		printk(KERN_INFO "[%llu]:[%s]: pdm_samplerate:%lu \n",
		       (unsigned long long)ktime_to_ms(ktime_get_boottime()),
		       "pdm_set_samplerate", rate);
		ret = rate;
	}

	/* Inlined pdm_set_highspeed(). It gets the same rate as the first clock. */
	clk = *(struct clk **)((u8 *)dev + 0x2c);
	if (IS_ERR(clk))
		return ret;

	if (clk_prepare_enable(clk)) {
		printk(KERN_ERR "[%llu]:[%s:%d] error! prepare & enable pdm_hsclk fail p_clk:%p \n",
		       (unsigned long long)ktime_to_ms(ktime_get_boottime()),
		       "pdm_set_highspeed", 0xf5,
		       *(struct clk **)((u8 *)dev + 0x2c));
	} else {
		clk_set_rate(*(struct clk **)((u8 *)dev + 0x2c), fmt);
		rate = clk_get_rate(*(struct clk **)((u8 *)dev + 0x2c));
		printk(KERN_INFO "[%llu]:[%s]: pdm_hsclk:%lu \n",
		       (unsigned long long)ktime_to_ms(ktime_get_boottime()),
		       "pdm_set_highspeed", rate);
	}
	return ret;
}

/* Module-global card record; the pointer is stored at +0x20. */
/*
 * Sets the 2-bit field at bits 17-18 from arg1 and clears bits 0, 2, 4, 12,
 * 17 and 18 (mask 0x61015) before setting bit 1. Name is neutral: no strings.
 */
int pdm_set_channel_mode(unsigned int arg1)
{
	u32 *reg;

	reg = *(u32 **)(*(u8 **)(g_ak_snd_card.bytes + 0x20) + 0x38);
	*reg = (*reg & 0xfff9efea) | ((arg1 & 3) << 17) | 2;
	return 0;
}

/* Always returns 0: the result of pcm_clk_enable() is ignored. */
int pdm_open(void)
{
	u8 *dev = *(u8 **)(g_ak_snd_card.bytes + 0x20);

	pcm_clk_enable(*(struct clk **)(dev + 0x24));
	return 0;
}

int pdm_close(void)
{
	u8 *dev = *(u8 **)(g_ak_snd_card.bytes + 0x20);
	u32 *reg = *(u32 **)(dev + 0x38);

	*reg = *reg & 0xfffefffe;
	pcm_clk_disable(*(struct clk **)(dev + 0x24));
	pcm_clk_disable(*(struct clk **)(dev + 0x28));
	pcm_clk_disable(*(struct clk **)(dev + 0x2c));
	pcm_clk_get_rate(*(struct clk **)(dev + 0x28));
	return 0;
}

int codec_pdm_set_format(u32 arg1, u32 *arg2)
{
	u32 *reg;
	int ret;

	ret = pdm_hw_setformat(*(void **)(g_ak_snd_card.bytes + 0x20), *arg2);
	switch (arg2[1]) {
	case 1:
		pdm_set_channel_mode(2);
		break;
	case 2:
		pdm_set_channel_mode(1);
		break;
	default:
		pdm_set_channel_mode(0);
		break;
	}
	reg = *(u32 **)(*(u8 **)(g_ak_snd_card.bytes + 0x20) + 0x38);
	*reg = *reg | 0x10001;
	return ret;
}

int pdm_sethwparam(void)
{
	return 0;
}

/*
 * No symbol in the binary; named from its own log string, which is __func__
 * printed twice. Power-up sequence shared by dac_open, adc_open and
 * analog_sethwparam. Does nothing when bit 1 of the register at +0x9c is
 * already set.
 * dev is the pointer kept at g_ak_snd_card + 0x20. akpcm_probe() maps the
 * "analog_ctrl_res" registers into dev + 0x30 and stores the "pd-hpvcm"
 * device-tree property (0 or 1, default 1) at dev + 8.
 * Uncertain: the meaning of the individual register bits. No caller uses a
 * result, so the return type is void.
 */
void adc2_dac_share_open(void *dev)
{
	u8 *card = dev;
	volatile u32 *reg;

	reg = *(volatile u32 **)(card + 0x30);
	if (reg[0x9c / 4] & 2)
		return;

	printk(KERN_INFO "[%llu]:[%s]: %s\n \n",
	       (unsigned long long)ktime_to_ms(ktime_get_boottime()),
	       __func__, __func__);

	reg = *(volatile u32 **)(card + 0x30);
	reg[0xa4 / 4] = reg[0xa4 / 4] | 0x8000000;
	reg[0xa0 / 4] = (reg[0xa0 / 4] & ~0x3c00) | 0x400;
	reg[0x9c / 4] = reg[0x9c / 4] | 1;
	reg[0x9c / 4] = reg[0x9c / 4] | 4;
	reg[0x9c / 4] = reg[0x9c / 4] | 2;
	reg[0x9c / 4] = reg[0x9c / 4] & ~0x7c0;
	reg[0xa0 / 4] = reg[0xa0 / 4] | 8;
	reg[0xa4 / 4] = reg[0xa4 / 4] | 0x80000000;
	msleep(30);

	reg = *(volatile u32 **)(card + 0x30);
	reg[0xa0 / 4] = reg[0xa0 / 4] & ~8;
	reg[0xa4 / 4] = reg[0xa4 / 4] & ~0x80000000;
	msleep(100);

	reg = *(volatile u32 **)(card + 0x30);
	reg[0x9c / 4] = reg[0x9c / 4] | 0x800000;
	reg[0x9c / 4] = reg[0x9c / 4] | 0x1000000;
	/* bit 22 = pd-hpvcm */
	reg[0xa4 / 4] = (reg[0xa4 / 4] & ~0x400000) |
			((*(u32 *)(card + 8) & 1) << 22);
}

/* .data+0: g_ak_snd_card, 36 bytes; the pointer at +0x20 is the device */
/*
 * No symbol in the binary; named from its own log string.
 * Writes the low three bits of src to bits 14..16 of the register at +0x9c
 * of the block whose base is stored at device +0x30.
 * Uncertain: what each source bit selects, and the parameter's name (the
 * caller logs the value as "src"). The callers ignore any result.
 * 0x2c4 is the vendor's source line.
 */
void set_hp_in(u32 src)
{
	u8 *dev = *(u8 **)(g_ak_snd_card.bytes + 0x20);
	u32 *reg;
	u32 val = 0;

	pr_debug("[%llu]:[%s:%d]: set hp in \n",
		 ktime_to_ms(ktime_get_boottime()), __func__, 0x2c4);

	if (src & 4)
		val |= 4;
	if (src & 2)
		val |= 2;
	if (src & 1)
		val |= 1;

	reg = (u32 *)(*(u8 **)(dev + 0x30) + 0x9c);
	*reg = (*reg & ~(7 << 14)) | ((val & 7) << 14);
}

/* .data+0: g_ak_snd_card, 36 bytes; the pointer at +0x20 is the device */
/*
 * No symbol in the binary; named from its own log string.
 * Sets or clears bit 21 in the register at +0xa0 of the block
 * that dev + 0x30 points to. Always returns 0.
 * Uncertain: the type of power. Every caller passes 0 or 1, so it could be
 * bool; the code is the same either way.
 */
int set_linein_power(int power)
{
	u8 *dev = *(u8 **)(g_ak_snd_card.bytes + 0x20);
	u32 *reg;

	/* 801 is the vendor's source line number */
	pr_debug("[%llu]:[%s:%d]: set linein power %d\n \n",
		 (unsigned long long)ktime_to_ms(ktime_get_boottime()),
		 __func__, 801, power);

	reg = *(u32 **)(dev + 0x30) + 0xa0 / 4;
	if (power)
		*reg = *reg | 0x200000;
	else
		*reg = *reg & ~0x200000;
	return 0;
}

/* .data+0: g_ak_snd_card, 36 bytes; the pointer at +0x20 is the device */
/*
 * No symbol in the binary; named from its own log string.
 * Sets or clears bits 19 and 20 in the register at +0xa0 of the block
 * that dev + 0x30 points to. Always returns 0.
 * Uncertain: the type of power. Every caller passes 0 or 1, so it could be
 * bool; the code is the same either way.
 */
int set_mic_power(int power)
{
	u8 *dev = *(u8 **)(g_ak_snd_card.bytes + 0x20);
	u32 *reg;

	/* 840 is the vendor's source line number */
	pr_debug("[%llu]:[%s:%d]: set mic power %d\n \n",
		 (unsigned long long)ktime_to_ms(ktime_get_boottime()),
		 __func__, 840, power);

	reg = *(u32 **)(dev + 0x30) + 0xa0 / 4;
	if (power)
		*reg = *reg | 0x180000;
	else
		*reg = *reg & ~0x180000;
	return 0;
}

/* .data+0: g_ak_snd_card, 36 bytes; the pointer is stored at +0x20. */
/*
 * No symbol in the binary; named from its own log string.
 *
 * Reads the register at +0x9c of the block whose base pointer is at +0x30 of
 * the card's private data. Returns bit 14 of it in bit 0 and bit 16 in bit 2;
 * the caller stores the value and tests it against 0.
 *
 * Uncertain: what the two bits stand for, beyond "headphone in", and the
 * signedness of the return type. The register is read with a plain ldr and no
 * barrier, so the access is __raw_readl() or a volatile pointer.
 */
int get_hp_in(void)
{
	u8 *priv = *(u8 **)(g_ak_snd_card.bytes + 0x20);
	u32 val;
	int hp_in;

	pr_debug("[%llu]:[%s:%d]: get hp in \n",
		 (unsigned long long)ktime_to_ms(ktime_get_boottime()),
		 __func__, 0x2e2);

	val = *(volatile u32 *)(*(u8 **)(priv + 0x30) + 0x9c) >> 14;
	hp_in = val & 4;
	if (val & 1)
		hp_in |= 1;
	return hp_in;
}

/*
 * Open callback of the DAC playback card. Always returns 0: the result of
 * pcm_clk_enable() is ignored.
 * akpcm_probe() maps "analog_ctrl_res" at dev + 0x30 and "adda_cfg_res" at
 * dev + 0x34, and stores the "sddac_gclk" clock at dev + 0xc.
 * Uncertain: the meaning of the register bits. The caller may pass the card
 * type in r0; the function ignores it.
 */
int dac_open(void)
{
	u8 *dev = *(u8 **)(g_ak_snd_card.bytes + 0x20);
	volatile u32 *analog;
	volatile u32 *adda;

	printk(KERN_INFO "[%llu]:[%s]: opening... \n",
	       (unsigned long long)ktime_to_ms(ktime_get_boottime()),
	       __func__);

	pcm_clk_enable(*(struct clk **)(dev + 0xc));
	adc2_dac_share_open(dev);

	analog = *(volatile u32 **)(dev + 0x30);
	analog[0x9c / 4] = analog[0x9c / 4] & ~0x2000;
	analog[0x9c / 4] = analog[0x9c / 4] | 0x800;
	analog[0x0c / 4] = analog[0x0c / 4] | 0x10000000;
	analog[0x10 / 4] = analog[0x10 / 4] | 0x40000;

	adda = *(volatile u32 **)(dev + 0x34);
	adda[0] = adda[0] | 4;
	adda[0] = adda[0] & ~1;

	/* bits 26 and 28 are set, then cleared again */
	analog[0x20 / 4] = analog[0x20 / 4] | 0x14000000;
	analog[0x20 / 4] = analog[0x20 / 4] & ~0x14000000;

	analog[0x9c / 4] = analog[0x9c / 4] | 0x1000;
	analog[0x9c / 4] = analog[0x9c / 4] | 0x2000;
	analog[0x58 / 4] = analog[0x58 / 4] & ~0x16000000;
	analog[0x58 / 4] = analog[0x58 / 4] | 0x2000000;

	adda[1] = adda[1] & ~0x1f;
	adda[1] = adda[1] | 0x10;
	adda[1] = adda[1] & ~0x20;

	adda[0] = adda[0] | 1;
	adda[0] = adda[0] | 2;
	adda[0] = adda[0] | 0x10;
	adda[0] = adda[0] & ~8;
	adda[0] = adda[0] & ~4;

	analog[0x70 / 4] = analog[0x70 / 4] | 8;
	adda[0] = adda[0] | 1;
	return 0;
}

/*
 * Close callback of the DAC playback card.
 * akpcm_probe() maps "analog_ctrl_res" at dev + 0x30 and "adda_cfg_res" at
 * dev + 0x34, and stores the DAC clocks at dev + 0xc ("sddac_gclk"),
 * dev + 0x10 ("sddac_clk") and dev + 0x14 ("sddachs_clk").
 * Uncertain: the meaning of the register bits. The caller may pass the card
 * type in r0; the function ignores it.
 */
int dac_close(void)
{
	u8 *dev = *(u8 **)(g_ak_snd_card.bytes + 0x20);
	volatile u32 *reg;

	printk(KERN_INFO "[%llu]:[%s]: closing... \n",
	       (unsigned long long)ktime_to_ms(ktime_get_boottime()),
	       __func__);

	reg = *(volatile u32 **)(dev + 0x34);
	reg[0] = reg[0] & ~2;
	reg[0] = reg[0] | 4;
	reg[0] = reg[0] & ~1;

	reg = *(volatile u32 **)(dev + 0x30);
	reg[0x70 / 4] = reg[0x70 / 4] & ~8;

	pcm_clk_disable(*(struct clk **)(dev + 0xc));
	pcm_clk_disable(*(struct clk **)(dev + 0x14));
	pcm_clk_disable(*(struct clk **)(dev + 0x10));
	return 0;
}

int dac_setformat(u32 arg1, u32 *arg2)
{
	return dac_hw_setformat(*(void **)(g_ak_snd_card.bytes + 0x20), *arg2);
}

/*
 * Open callback of the ADC capture card. Always returns 0: the result of
 * pcm_clk_enable() is ignored.
 * akpcm_probe() maps "analog_ctrl_res" at dev + 0x30 and "adda_cfg_res" at
 * dev + 0x34, and stores the "sdadc_gclk" clock at dev + 0x18.
 * The log string names three registers: "ADC2" (adda + 0x8000), "Analog"
 * (analog + 0xa0) and "clkctrl" (analog + 0x10).
 * Uncertain: the meaning of the register bits. The caller may pass the card
 * type in r0; the function ignores it.
 */
int adc_open(void)
{
	u8 *dev = *(u8 **)(g_ak_snd_card.bytes + 0x20);
	volatile u32 *analog;
	volatile u32 *adc2;

	printk(KERN_INFO "[%llu]:[%s]: opening: ADC2 0x%x Analog 0x%x clkctrl 0x%x \n",
	       (unsigned long long)ktime_to_ms(ktime_get_boottime()),
	       __func__,
	       *(volatile u32 *)(*(u8 **)(dev + 0x34) + 0x8000),
	       *(volatile u32 *)(*(u8 **)(dev + 0x30) + 0xa0),
	       *(volatile u32 *)(*(u8 **)(dev + 0x30) + 0x10));

	pcm_clk_enable(*(struct clk **)(dev + 0x18));
	adc2_dac_share_open(dev);

	analog = *(volatile u32 **)(dev + 0x30);
	analog[0x9c / 4] = analog[0x9c / 4] & ~0x7c0;
	analog[0xa0 / 4] = analog[0xa0 / 4] | 0x10000000;
	analog[0xa0 / 4] = analog[0xa0 / 4] | 0x8000000;
	analog[0xa0 / 4] = analog[0xa0 / 4] | 0x4000000;
	analog[0x9c / 4] = analog[0x9c / 4] | 2;
	analog[0x9c / 4] = analog[0x9c / 4] | 4;
	analog[0x9c / 4] = analog[0x9c / 4] | 1;
	analog[0x58 / 4] = analog[0x58 / 4] & ~0x8000000;

	adc2 = (volatile u32 *)(*(u8 **)(dev + 0x34) + 0x8000);
	*adc2 = *adc2 | 1;
	*adc2 = *adc2 | 2;
	*adc2 = *adc2 & ~4;
	*adc2 = *adc2 | 8;
	*adc2 = *adc2 & ~0x10;
	*adc2 = *adc2 & ~0xf00;
	*adc2 = *adc2 | 0xf00;

	analog[0x10 / 4] = analog[0x10 / 4] | 0x100;
	analog[0x10 / 4] = analog[0x10 / 4] | 0x10000000;

	/* bits 27 and 29 are set, then cleared again */
	analog[0x20 / 4] = analog[0x20 / 4] | 0x28000000;
	analog[0x20 / 4] = analog[0x20 / 4] & ~0x28000000;
	return 0;
}

/*
 * Close callback of the ADC capture card (second entry of the callback table
 * at .data + 0x44).
 * akpcm_probe() maps "analog_ctrl_res" at dev + 0x30 and "adda_cfg_res" at
 * dev + 0x34, and stores the ADC clocks at dev + 0x18 ("sdadc_gclk"),
 * dev + 0x1c ("sdadc_clk") and dev + 0x20 ("sdadchs_clk").
 * Bit 3 and then bits 27 and 29 of the register at +0x20 are set and cleared
 * again by separate writes, as in the binary.
 * Uncertain: the meaning of the register bits. The caller may pass the card
 * type in r0; the function ignores it.
 */
int adc_close(void)
{
	u8 *dev = *(u8 **)(g_ak_snd_card.bytes + 0x20);
	volatile u32 *analog;
	volatile u32 *reg;

	printk(KERN_INFO "[%llu]:[%s]: closing... \n",
	       (unsigned long long)ktime_to_ms(ktime_get_boottime()),
	       __func__);

	analog = *(volatile u32 **)(dev + 0x30);
	analog[0x20 / 4] = analog[0x20 / 4] | 8;
	analog[0x20 / 4] = analog[0x20 / 4] & ~8;
	analog[0x1c / 4] = analog[0x1c / 4] | 8;
	analog[0x58 / 4] = analog[0x58 / 4] | 0x8000000;

	reg = (volatile u32 *)(*(u8 **)(dev + 0x34) + 0x8000);
	reg[0] = reg[0] & ~1;
	reg[0] = reg[0] & ~2;
	reg[0] = reg[0] & ~4;

	analog[0x20 / 4] = analog[0x20 / 4] | 0x28000000;
	analog[0x20 / 4] = analog[0x20 / 4] & ~0x28000000;

	pcm_clk_disable(*(struct clk **)(dev + 0x1c));
	pcm_clk_disable(*(struct clk **)(dev + 0x20));
	pcm_clk_disable(*(struct clk **)(dev + 0x18));
	return 0;
}

int adc_setformat(u32 arg1, u32 *arg2)
{
	return adc_hw_setformat(*(void **)(g_ak_snd_card.bytes + 0x20), *arg2);
}

/*
 * Hardware parameter callback of the DAC and ADC cards.
 *   cmd: 0 SND_SET_GAIN, 1 SND_SET_MUX, 2 SND_SPEAKER_CTRL, 3 SND_SET_POWER
 *        (enum snd_hwparams_type in the SDK's ak_pcm_uapi.h)
 *   who: gain:  0 headphone, 1 line in, 2 microphone
 *        mux:   0 MIXER_OUT, 1 MIXER_IN
 *        power: 0 microphone, 1 line in, 2 the block shared by ADC2 and DAC
 *
 * dev + 0 is the "speak-gpios" number (negative when absent), dev + 4 its
 * active level ("speak-gpios-en") and dev + 0x30 the "analog_ctrl_res"
 * registers; akpcm_probe() fills them in.
 *
 * The compiler inlined the vendor's static helpers here. Their names survive
 * in the log strings (set_analog_gain, set_mic_gain, set_linein_gain,
 * set_hp_gain, ak_set_channel_source, set_adc2_in, set_speaker,
 * set_dev_power, adc2_dac_share_close), and the numbers in the debug calls are
 * the vendor's source lines.
 *
 * Uncertain: the meaning of the individual register bits, and the signedness
 * of who. value is unsigned: the gain limits use unsigned comparisons.
 */
int analog_sethwparam(unsigned int type, unsigned int cmd, unsigned int who,
		      unsigned int value)
{
	u8 *dev;
	volatile u32 *reg;
	u32 sel;

	switch (cmd) {
	case 0: /* SND_SET_GAIN */
		printk(KERN_INFO "[%llu]:[%s]: SET_GAIN who %d gain %d \n",
		       (unsigned long long)ktime_to_ms(ktime_get_boottime()),
		       __func__, who, value);
		pr_debug("[%llu]:[%s:%d]: dac set analog gain \n",
			 (unsigned long long)ktime_to_ms(ktime_get_boottime()),
			 "set_analog_gain", 988);

		switch (who) {
		case 0: { /* headphone */
			u32 hp_gain[6] = { 16, 8, 4, 2, 1, 0 };

			dev = *(u8 **)(g_ak_snd_card.bytes + 0x20);
			if (value > 5)
				value = 5;
			pr_debug("[%llu]:[%s:%d]: IOC_SET_HP_GAIN, gain=%lu \n",
				 (unsigned long long)ktime_to_ms(ktime_get_boottime()),
				 "set_hp_gain", 902, (unsigned long)value);
			reg = *(volatile u32 **)(dev + 0x30);
			reg[0x9c / 4] = (reg[0x9c / 4] & ~(0x1f << 18)) |
					((hp_gain[value] & 0x1f) << 18);
			return 0;
		}
		case 1: /* line in */
			dev = *(u8 **)(g_ak_snd_card.bytes + 0x20);
			if (value > 15)
				value = 15;
			pr_debug("[%llu]:[%s:%d]: IOC_SET_LINENIN_GAIN, gain=%lu \n",
				 (unsigned long long)ktime_to_ms(ktime_get_boottime()),
				 "set_linein_gain", 965, (unsigned long)value);
			reg = *(volatile u32 **)(dev + 0x30);
			reg[0xa0 / 4] = (reg[0xa0 / 4] & ~(0xf << 22)) |
					((value & 0xf) << 22);
			return 0;
		case 2: /* microphone */
			dev = *(u8 **)(g_ak_snd_card.bytes + 0x20);
			if (value > 7)
				value = 7;
			pr_debug("[%llu]:[%s:%d]: IOC_SET_MIC_GAIN, gain=%lu \n",
				 (unsigned long long)ktime_to_ms(ktime_get_boottime()),
				 "set_mic_gain", 930, (unsigned long)value);
			/*
			 * The stock mask clears four bits (15..18) while the
			 * value has three. Possibly a vendor bug.
			 */
			reg = *(volatile u32 **)(dev + 0x30);
			reg[0xa0 / 4] = (reg[0xa0 / 4] & ~(0xf << 15)) |
					((value & 7) << 15);
			return 0;
		default:
			return -EINVAL;
		}

	case 1: /* SND_SET_MUX */
		printk(KERN_INFO "[%llu]:[%s]: SET_MUX mixer %d src %d \n",
		       (unsigned long long)ktime_to_ms(ktime_get_boottime()),
		       __func__, who, value);

		dev = *(u8 **)(g_ak_snd_card.bytes + 0x20);
		pr_debug("[%llu]:[%s:%d]: IOC_SET_SOURCE, src=%d \n",
			 (unsigned long long)ktime_to_ms(ktime_get_boottime()),
			 "ak_set_channel_source", 1023, value);
		pr_debug("[%llu]:[%s:%d]: addr=%d, src=%d \n",
			 (unsigned long long)ktime_to_ms(ktime_get_boottime()),
			 "ak_set_channel_source", 1024, who, value);

		switch (who) {
		case 0: /* MIXER_OUT */
			if (value == mixer_out_source) {
				printk(KERN_INFO "[%llu]:[%s]: MIXER_OUT already @%d \n",
				       (unsigned long long)ktime_to_ms(ktime_get_boottime()),
				       "ak_set_channel_source", mixer_out_source);
				return 0;
			}
			mixer_out_source = value;

			/* speaker off while the source changes */
			if (*(int *)dev >= 0)
				gpio_direction_output(*(int *)dev,
						      *(int *)(dev + 4) == 0);
			adc2_dac_share_open(*(void **)(g_ak_snd_card.bytes + 0x20));
			if (*(int *)dev >= 0 && value != 0)
				gpio_direction_output(*(int *)dev,
						      *(int *)(dev + 4));

			set_hp_in(value);
			if (value & 2)
				set_linein_power(1);
			if (value & 1)
				set_mic_power(1);
			return 0;
		case 1: /* MIXER_IN */
			dev = *(u8 **)(g_ak_snd_card.bytes + 0x20);
			pr_debug("[%llu]:[%s:%d]: set adc2 in \n",
				 (unsigned long long)ktime_to_ms(ktime_get_boottime()),
				 "set_adc2_in", 771);

			sel = value & 1;
			if (value & 4)
				sel |= 4;
			if (value & 2)
				sel |= 2;
			reg = *(volatile u32 **)(dev + 0x30);
			reg[0xa0 / 4] = (reg[0xa0 / 4] & ~0xe0000000) |
					(sel << 29);

			/* here bit 2 is line in and bit 1 the microphone */
			set_linein_power((value & 4) != 0);
			set_mic_power((value & 2) != 0);
			return 0;
		default:
			pr_debug("[%llu]:[%s:%d]: Invalid mixer addr! \n",
				 (unsigned long long)ktime_to_ms(ktime_get_boottime()),
				 "ak_set_channel_source", 1073);
			return -EINVAL;
		}

	case 2: /* SND_SPEAKER_CTRL */
		printk(KERN_INFO "[%llu]:[%s]: SPEAKER_CTRL %d \n",
		       (unsigned long long)ktime_to_ms(ktime_get_boottime()),
		       __func__, value);

		dev = *(u8 **)(g_ak_snd_card.bytes + 0x20);
		pr_debug("[%llu]:[%s:%d]: IOC_SET_SPEAKER, value=%d \n",
			 (unsigned long long)ktime_to_ms(ktime_get_boottime()),
			 "set_speaker", 1093, value);

		if (*(int *)dev >= 0) {
			if (value)
				gpio_direction_output(*(int *)dev,
						      *(int *)(dev + 4));
			else
				gpio_direction_output(*(int *)dev,
						      *(int *)(dev + 4) == 0);
		}

		if (value) {
			/* restore the input saved when the speaker went off */
			if (get_hp_in() == 0)
				set_hp_in(saved_hp_in);
		} else {
			/*
			 * get_hp_in() never returns bit 1, so a line-in
			 * selection is lost here. Possibly a vendor bug.
			 */
			saved_hp_in = get_hp_in();
			set_hp_in(0);
		}
		return 0;

	case 3: /* SND_SET_POWER */
		printk(KERN_INFO "[%llu]:[%s]: SET_POWER who %d->%d \n",
		       (unsigned long long)ktime_to_ms(ktime_get_boottime()),
		       __func__, who, value);
		pr_debug("[%llu]:[%s:%d]: set analog power \n",
			 (unsigned long long)ktime_to_ms(ktime_get_boottime()),
			 "set_dev_power", 1129);

		switch (who) {
		case 0:
			return set_mic_power(value != 0);
		case 1:
			return set_linein_power(value != 0);
		case 2:
			dev = *(u8 **)(g_ak_snd_card.bytes + 0x20);
			if (value) {
				adc2_dac_share_open(dev);
				return 0;
			}

			printk(KERN_INFO "[%llu]:[%s]: %s\n \n",
			       (unsigned long long)ktime_to_ms(ktime_get_boottime()),
			       "adc2_dac_share_close", "adc2_dac_share_close");
			/*
			 * Both 0x7c0 writes read the register first and drop
			 * the result, so every other bit is cleared. Possibly
			 * a vendor bug in a read-modify-write mask.
			 */
			reg = *(volatile u32 **)(dev + 0x30);
			(void)reg[0x9c / 4];
			reg[0x9c / 4] = 0x7c0;
			reg[0x9c / 4] = reg[0x9c / 4] | 2;
			reg[0x9c / 4] = reg[0x9c / 4] | 4;
			reg[0x9c / 4] = reg[0x9c / 4] | 1;
			(void)reg[0x9c / 4];
			reg[0x9c / 4] = 0x7c0;
			reg[0x9c / 4] = reg[0x9c / 4] & ~2;
			reg[0x9c / 4] = reg[0x9c / 4] & ~4;
			reg[0x9c / 4] = reg[0x9c / 4] & ~1;
			return 0;
		default:
			return -EINVAL;
		}

	default:
		return -EINVAL;
	}
}

/*
 * The log string gives the source name akpcm_init; the symbol is init_module.
 * 1042 is the vendor's source line.
 */
int __init init_module(void)
{
	printk(KERN_INFO "[%llu]:[%s:%d]: akpcm_init... \n",
	       ktime_to_ms(ktime_get_boottime()), "akpcm_init", 1042);
	return platform_driver_register(&akpcm_driver);
}

void cleanup_module(void)
{
	platform_driver_unregister(&akpcm_driver);
}

/* open, close, set format, set hardware parameters */
static void *dac_ops[4] = { dac_open, dac_close, dac_setformat, analog_sethwparam };
static void *adc_ops[4] = { adc_open, adc_close, adc_setformat, analog_sethwparam };

static struct {
	u8 buf_id;
	void **ops;
} dac_card = { 0xff, dac_ops }, adc_card = { 0xff, adc_ops };

union ak_snd_card_table g_ak_snd_card = { .card = { &dac_card, &adc_card } };

static struct device_attribute dev_attr_playback_info =
	__ATTR(playback_info, 0444, playback_info_show, NULL);
static struct device_attribute dev_attr_loopback_info =
	__ATTR(loopback_info, 0444, loopback_info_show, NULL);
static struct device_attribute dev_attr_capture_info =
	__ATTR(capture_info, 0444, capture_info_show, NULL);
static struct device_attribute dev_attr_playback_cfg =
	__ATTR(playback_cfg, 0444, playback_cfg_show, NULL);
static struct device_attribute dev_attr_loopback_cfg =
	__ATTR(loopback_cfg, 0444, loopback_cfg_show, NULL);
static struct device_attribute dev_attr_capture_cfg =
	__ATTR(capture_cfg, 0444, capture_cfg_show, NULL);
static struct device_attribute dev_attr_playback_log_print =
	__ATTR(playback_log_print, 0644, playback_log_print_show, playback_log_print_store);
static struct device_attribute dev_attr_loopback_log_print =
	__ATTR(loopback_log_print, 0644, loopback_log_print_show, loopback_log_print_store);
static struct device_attribute dev_attr_capture_log_print =
	__ATTR(capture_log_print, 0644, capture_log_print_show, capture_log_print_store);

static struct attribute *akpcm_attrs[] = {
	&dev_attr_playback_info.attr,
	&dev_attr_loopback_info.attr,
	&dev_attr_capture_info.attr,
	&dev_attr_playback_cfg.attr,
	&dev_attr_loopback_cfg.attr,
	&dev_attr_capture_cfg.attr,
	&dev_attr_playback_log_print.attr,
	&dev_attr_loopback_log_print.attr,
	&dev_attr_capture_log_print.attr,
	NULL
};

const struct attribute_group akpcm_attr_group = {
	.name = "pcm",
	.attrs = akpcm_attrs,
};

struct notifier_block akpcm_notifier = {
	.notifier_call = akpcm_notifier_call,
};

/* indexed by card type: playback, capture, loopback */
const struct file_operations akpcm_fops[3] = {
	{
		.owner = THIS_MODULE,
		.write = akpcm_playback_write,
		.unlocked_ioctl = akpcm_playback_ioctl,
		.open = akpcm_playback_open,
		.release = akpcm_playback_close,
	}, {
		.owner = THIS_MODULE,
		.read = akpcm_capture_read,
		.unlocked_ioctl = akpcm_capture_ioctl,
		.open = akpcm_capture_open,
		.release = akpcm_capture_close,
	}, {
		.owner = THIS_MODULE,
		.read = akpcm_loopback_read,
		.unlocked_ioctl = akpcm_loopback_ioctl,
		.open = akpcm_loopback_open,
		.release = akpcm_loopback_close,
	},
};

static const struct of_device_id akpcm_of_ids_device_table[] = {
	{ .compatible = "anyka,ak39ev330-dac" },
	{ .compatible = "anyka,ak39ev330-adc-dac" },
	{ .compatible = "anyka,ak37d-adc-dac" },
	{ .compatible = "anyka,ak37e-adc-dac" },
	{ .compatible = "anyka,ak3918av100-adc-dac" },
	{ .compatible = "anyka,ak3918ev300l-adc-dac" },
	{ .compatible = "anyka,km01a-adc-dac" },
	{ .compatible = "anyka,ak3918av130-adc-dac" },
	{ }
};
MODULE_DEVICE_TABLE(of, akpcm_of_ids_device_table);

struct platform_driver akpcm_driver = {
	.probe = akpcm_probe,
	.remove = akpcm_remove,
	.driver = {
		.name = "ak-codec",
		.of_match_table = akpcm_of_ids_device_table,
	},
};

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Anyka Microelectronic Ltd.");
MODULE_DESCRIPTION("Anyka PCM driver");
MODULE_VERSION("2.0.03");
