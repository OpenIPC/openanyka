// SPDX-License-Identifier: GPL-2.0
/*
 * ak_ddr for the Anyka AK3918AV130, Linux 4.4.
 * Reconstructed from the machine code of the vendor's ak_ddr.ko, which is
 * published without its source.
 */
#include <linux/cdev.h>
#include <linux/completion.h>
#include <linux/device.h>
#include <linux/err.h>
#include <linux/fs.h>
#include <linux/io.h>
#include <linux/ioport.h>
#include <linux/jiffies.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/platform_device.h>
#include <linux/printk.h>
#include <linux/proc_fs.h>
#include <linux/seq_file.h>
#include <linux/slab.h>
#include <linux/timer.h>
#include <linux/types.h>
#include <linux/module.h>
#include <linux/moduleparam.h>

/* .bss: four proc entries, the dev_t, the class and the cdev. */
u8 ak_ddr_state[0x54] __aligned(4);

const char *const ak_ddr_channel_names[7] = {
	"cpu1", "cnn", "venc", "cpu0", "isp/vicap", "mac/encrypt/usb/l2dma",
	"ddr memory data processor",
};

extern const struct file_operations ak_ddr_chan_fops;
extern struct platform_driver ak_ddr_driver;
extern const struct file_operations ak_ddr_fops;
extern const struct file_operations ak_ddr_info_fops;
extern const struct file_operations ak_ddr_stat_fops;

long ddr_statistic_ioctl(struct file *file, unsigned int cmd, unsigned long arg);
int ak_ddr_remove(struct platform_device *pdev);
int ddr_statistic_open(struct inode *inode, struct file *file);
int ddr_info_open(struct inode *inode, struct file *file);
int ddr_chan_open(struct inode *inode, struct file *file);
int ddr_stat_open(struct inode *inode, struct file *file);
int ddr_proc_show_info(struct seq_file *m, void *v);
int ddr_proc_show_chan(struct seq_file *m, void *v);
ssize_t ddr_chan_write(struct file *file, const char __user *buf, size_t count, loff_t *ppos);
int ddr_proc_show_stat(struct seq_file *m, void *v);
void timer_axi_statistic_proc(void *arg);
int ak_ddr_probe(struct platform_device *pdev);
void ddr_exit(void);
int init_module(void);

/*
 * unlocked_ioctl of the ddr_statistic device. The stock code ignores cmd and
 * arg and returns 0 for every command.
 */
long ddr_statistic_ioctl(struct file *file, unsigned int cmd, unsigned long arg)
{
	return 0;
}

/* .remove of the platform driver. Removes the four proc entries stored at .bss + 0. */
int ak_ddr_remove(struct platform_device *pdev)
{
	proc_remove(*(struct proc_dir_entry **)(ak_ddr_state + 0x0));
	proc_remove(*(struct proc_dir_entry **)(ak_ddr_state + 0x4));
	proc_remove(*(struct proc_dir_entry **)(ak_ddr_state + 0x8));
	proc_remove(*(struct proc_dir_entry **)(ak_ddr_state + 0xc));
	return 0;
}

/* .open of the ddr_statistic device. Only logs the open when pr_debug is enabled. */
int ddr_statistic_open(struct inode *inode, struct file *file)
{
	pr_debug("ddr_statistic Device Opened\n");
	return 0;
}

/* .open of the info proc entry: single_open with the entry's data pointer. */
int ddr_info_open(struct inode *inode, struct file *file)
{
	void *data;

	data = PDE_DATA(inode);
	return single_open(file, ddr_proc_show_info, data);
}

/* .open of the chan proc entry: single_open with the entry's data pointer. */
int ddr_chan_open(struct inode *inode, struct file *file)
{
	void *data;

	data = PDE_DATA(inode);
	return single_open(file, ddr_proc_show_chan, data);
}

/* .open of the stat proc entry: single_open with the entry's data pointer. */
int ddr_stat_open(struct inode *inode, struct file *file)
{
	void *data;

	data = PDE_DATA(inode);
	return single_open(file, ddr_proc_show_stat, data);
}

int ddr_proc_show_info(struct seq_file *m, void *v)
{
	int i;

	for (i = 0; i < 7; i++)
		seq_printf(m, "chan%d:(%s)\n", i, ak_ddr_channel_names[i]);
	return 0;
}

/*
 * single_open show callback. Prints the current channel from the state that
 * m->private points to (offset 0xc).
 */
int ddr_proc_show_chan(struct seq_file *m, void *v)
{
	seq_printf(m, "current select chan:%d\n", *(int *)((char *)m->private + 0xc));
	return 0;
}

/*
 * Proc write handler: selects the current DDR monitor channel (0..6).
 * Values above 6 are reset to channel 0. The channel is stored as a
 * 32-bit word at offset 0xc of the PDE data block.
 * The decompiled pack's pseudo-C omitted the range check; it is taken
 * from the disassembly (cmp #6 / bls at 0x1cc).
 */
ssize_t ddr_chan_write(struct file *file, const char __user *buf,
		       size_t count, loff_t *ppos)
{
	u8 chan = 0;
	void *data;
	int ret;

	data = PDE_DATA(file_inode(file));
	ret = kstrtou8_from_user(buf, count, 10, &chan);
	if (ret)
		return ret;

	if (chan > 6) {
		printk(KERN_INFO "chan limit 0~6\n");
		chan = 0;
	}
	*(u32 *)((char *)data + 0xc) = chan;
	printk(KERN_INFO "set current chan:%d\n", chan);
	return count;
}

/*
 * single_open show callback of the stat proc entry. m->private is the driver
 * state: register base at 0x4, current channel at 0xc, completion at 0x10,
 * timer at 0x1c. Starts one statistic run, waits for it and prints the beat
 * counts.
 */
int ddr_proc_show_stat(struct seq_file *m, void *v)
{
	u8 *ctx = m->private;
	struct timer_list *timer;
	u32 w_beat, r_beat;
	int chan;

	/*
	 * Suspected vendor bug: when bit 3 is already set this only logs and
	 * carries on with the run.
	 */
	if (readl(*(u8 __iomem **)(ctx + 0x4) + 0xcc) & 0x8)
		printk(KERN_ERR "ddr statistic is running, please stop statistic!");
	else
		writel(*(u32 *)(ctx + 0xc),
		       *(u8 __iomem **)(ctx + 0x4) + 0xcc);

	writel(0x3d0901e0, *(u8 __iomem **)(ctx + 0x4) + 0xd0);
	pr_debug("reg51 0x%x\n", readl(*(u8 __iomem **)(ctx + 0x4) + 0xcc));
	pr_debug("reg52 0x%x\n", readl(*(u8 __iomem **)(ctx + 0x4) + 0xd0));

	timer = (struct timer_list *)(ctx + 0x1c);
	init_timer(timer);
	timer->function = (void (*)(unsigned long))timer_axi_statistic_proc;
	timer->expires = jiffies + 100;
	timer->data = (unsigned long)ctx;
	add_timer(timer);

	/* Start the run; the timer waits for bit 3 to clear. */
	writel(readl(*(u8 __iomem **)(ctx + 0x4) + 0xcc) | 0x8,
	       *(u8 __iomem **)(ctx + 0x4) + 0xcc);
	wait_for_completion((struct completion *)(ctx + 0x10));

	ctx = m->private;
	seq_printf(m, "ddrc statistic, cur_chan:%d\n", *(int *)(ctx + 0xc));
	r_beat = readl(*(u8 __iomem **)(ctx + 0x4) + 0xd8);
	w_beat = readl(*(u8 __iomem **)(ctx + 0x4) + 0xd4);
	chan = *(int *)(ctx + 0xc);
	seq_printf(m, "chan%d (%s):\n", chan, ak_ddr_channel_names[chan]);
	seq_printf(m, "w_beat:%d time,baud: %dMBps\n", w_beat,
		   w_beat * 8 / 1000000);
	seq_printf(m, "r_beat:%d time,baud: %dMBps\n", r_beat,
		   r_beat * 8 / 1000000);
	del_timer(timer);
	return 0;
}

/*
 * Waits until the AXI statistic block clears bit 3 of the register at
 * *(arg + 4) + 0xcc, then logs and signals the completion at arg + 0x10.
 * The register is read through a volatile pointer, as the stock loop reloads it.
 */
void timer_axi_statistic_proc(void *arg)
{
	u8 *ctx = arg;
	volatile u32 *reg = (volatile u32 *)(*(u8 **)(ctx + 0x4) + 0xcc);

	while ((*reg & 0x8) != 0)
		;
	pr_debug("statistic finsh\n");
	complete((struct completion *)(ctx + 0x10));
}

/*
 * .probe of the platform driver. The 0x38-byte state holds the register base
 * at 0x4, a completion at 0x10 and a timer at 0x1c.
 */
int ak_ddr_probe(struct platform_device *pdev)
{
	u8 *ctx;
	struct resource *res;
	void __iomem *base;
	int ret;

	ctx = devm_kzalloc(&pdev->dev, 0x38, GFP_KERNEL);
	if (!ctx)
		return -ENOMEM;

	res = platform_get_resource(pdev, IORESOURCE_MEM, 0);
	if (!res) {
		printk(KERN_ERR "%s %d could not get normal resource\n",
		       __func__, 512);
		return -ENOMEM;
	}
	printk("ddr monitor addr  start:0x%x,end:0x%x\n", res->start, res->end);

	base = devm_ioremap_resource(&pdev->dev, res);
	*(void __iomem **)(ctx + 0x4) = base;
	if (IS_ERR(base)) {
		printk(KERN_ERR "%s %d could not get io resource\n",
		       __func__, 518);
		return -ENOMEM;
	}

	*(struct proc_dir_entry **)(ak_ddr_state + 0x0) = proc_mkdir("ddr", NULL);
	if (!*(struct proc_dir_entry **)(ak_ddr_state + 0x0)) {
		printk(KERN_ERR "fail to create proc root ddr\n");
		return 22;	/* suspected vendor bug: positive EINVAL */
	}

	*(struct proc_dir_entry **)(ak_ddr_state + 0x4) =
		proc_create_data("stat", 0644,
				 *(struct proc_dir_entry **)(ak_ddr_state + 0x0),
				 &ak_ddr_stat_fops, ctx);
	if (!*(struct proc_dir_entry **)(ak_ddr_state + 0x4)) {
		printk(KERN_ERR "ddr monitor fail to create proc entry\n");
		goto remove_root;
	}

	*(struct proc_dir_entry **)(ak_ddr_state + 0x8) =
		proc_create_data("chan", 0644,
				 *(struct proc_dir_entry **)(ak_ddr_state + 0x0),
				 &ak_ddr_chan_fops, ctx);
	if (!*(struct proc_dir_entry **)(ak_ddr_state + 0x8)) {
		printk(KERN_ERR "ddr monitor fail to create proc entry\n");
		goto remove_stat;
	}

	*(struct proc_dir_entry **)(ak_ddr_state + 0xc) =
		proc_create_data("info", 0644,
				 *(struct proc_dir_entry **)(ak_ddr_state + 0x0),
				 &ak_ddr_info_fops, ctx);
	if (!*(struct proc_dir_entry **)(ak_ddr_state + 0xc)) {
		printk(KERN_ERR "ddr monitor fail to create proc entry\n");
		proc_remove(*(struct proc_dir_entry **)(ak_ddr_state + 0x8));
		goto remove_stat;
	}

	init_completion((struct completion *)(ctx + 0x10));

	/* The failures below leave the proc entries in place (vendor bug). */
	ret = alloc_chrdev_region((dev_t *)(ak_ddr_state + 0x10), 0, 1,
				  "ddr_statistic");
	if (ret < 0) {
		printk(KERN_DEBUG "Can't register device\n");
		return -1;
	}

	/* The class_create() result is not checked. */
	*(struct class **)(ak_ddr_state + 0x14) =
		class_create(THIS_MODULE, "ddr_statistic");
	cdev_init((struct cdev *)(ak_ddr_state + 0x18), &ak_ddr_fops);
	((struct cdev *)(ak_ddr_state + 0x18))->owner = THIS_MODULE;
	ret = cdev_add((struct cdev *)(ak_ddr_state + 0x18),
		       *(dev_t *)(ak_ddr_state + 0x10), 1);
	/* Suspected vendor bug: only -1 is treated as a failure. */
	if (ret == -1) {
		device_destroy(*(struct class **)(ak_ddr_state + 0x14),
			       *(dev_t *)(ak_ddr_state + 0x10));
		class_destroy(*(struct class **)(ak_ddr_state + 0x14));
		unregister_chrdev_region(*(dev_t *)(ak_ddr_state + 0x10), 1);
		return ret;
	}
	device_create(*(struct class **)(ak_ddr_state + 0x14), NULL,
		      *(dev_t *)(ak_ddr_state + 0x10), NULL, "ddr_statistic");
	printk(KERN_INFO "%s device registered\n", "ddr_statistic");
	return 0;

remove_stat:
	proc_remove(*(struct proc_dir_entry **)(ak_ddr_state + 0x4));
remove_root:
	proc_remove(*(struct proc_dir_entry **)(ak_ddr_state + 0x0));
	*(struct proc_dir_entry **)(ak_ddr_state + 0x0) = NULL;
	return -ENOMEM;
}

void ddr_exit(void)
{
	platform_driver_unregister(&ak_ddr_driver);
	device_destroy(*(struct class **)(ak_ddr_state + 0x14),
		       *(dev_t *)(ak_ddr_state + 0x10));
	class_destroy(*(struct class **)(ak_ddr_state + 0x14));
	cdev_del((struct cdev *)(ak_ddr_state + 0x18));
	unregister_chrdev_region(*(dev_t *)(ak_ddr_state + 0x10), 1);
	printk(KERN_INFO "%s device unregistered\n", "ddr_statistic");
}

int init_module(void)
{
	int ret;

	ret = platform_driver_register(&ak_ddr_driver);
	if (ret != 0)
		printk(KERN_ERR "platform_driver_register err:%d\n", ret);
	return ret;
}

const struct file_operations ak_ddr_stat_fops = {
	.read = seq_read,
	.open = ddr_stat_open,
	.release = seq_release,
};

const struct file_operations ak_ddr_chan_fops = {
	.read = seq_read,
	.write = ddr_chan_write,
	.open = ddr_chan_open,
	.release = seq_release,
};

const struct file_operations ak_ddr_info_fops = {
	.read = seq_read,
	.open = ddr_info_open,
	.release = seq_release,
};

const struct file_operations ak_ddr_fops = {
	.owner = THIS_MODULE,
	.unlocked_ioctl = ddr_statistic_ioctl,
	.open = ddr_statistic_open,
};

static const struct of_device_id ak_ddr_match_device_table[] = {
	{ .compatible = "anyka,ak3918av130-ddr-monitor" },
	{ }
};
MODULE_DEVICE_TABLE(of, ak_ddr_match_device_table);

/* The stock symbol for ddr_exit() is cleanup_module. */
module_exit(ddr_exit);

struct platform_driver ak_ddr_driver = {
	.probe = ak_ddr_probe,
	.remove = ak_ddr_remove,
	.driver = {
		.name = "ak_ddr_monitor",
		.owner = THIS_MODULE,
		.of_match_table = ak_ddr_match_device_table,
	},
};

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Anyka Microelectronic Ltd.");
MODULE_DESCRIPTION("Anyka DDR Monitor Driver.");
MODULE_VERSION("2.0.00");
