// SPDX-License-Identifier: GPL-2.0
/*
 * ak_i2c for the Anyka AK3918AV130, Linux 4.4.
 * Reconstructed from the machine code of the vendor's ak_i2c.ko, which is
 * published without its source.
 */
#include <linux/clk.h>
#include <linux/delay.h>
#include <linux/device.h>
#include <linux/err.h>
#include <linux/errno.h>
#include <linux/fs.h>
#include <linux/i2c.h>
#include <linux/interrupt.h>
#include <linux/io.h>
#include <linux/irqflags.h>
#include <linux/lockdep.h>
#include <linux/module.h>
#include <linux/mutex.h>
#include <linux/of.h>
#include <linux/platform_device.h>
#include <linux/printk.h>
#include <linux/proc_fs.h>
#include <linux/reset.h>
#include <linux/seq_file.h>
#include <linux/slab.h>
#include <linux/string.h>
#include <linux/types.h>
#include <linux/wait.h>
#include <linux/module.h>
#include <linux/moduleparam.h>

/* Driver tables and module parameter from the stock ELF data and relocations. */

int combined_format = 1;
struct lock_class_key i2c_wait_lock_key;

extern const struct i2c_algorithm ak_i2c_algo;
extern struct platform_driver ak_i2c_driver;
extern const struct file_operations i2c_proc_fops;

u32 ak_i2c_func(struct i2c_adapter *adap);
bool ak_poll_status(void *i2c);
int _xfer_read(void *i2c, u8 *buf, u32 len, int is_last);
int xfer_read(void *i2c, u8 *buf, int len);
int wait_xfer_write(void *i2c, unsigned int value, int last);
int xfer_write(void *i2c, const u8 *buf, int len);
int ak_i2c_xfer_in_irqctx(struct i2c_adapter *adapter, struct i2c_msg *msgs, int num);
int ak_i2c_remove(struct platform_device *pdev);
int i2c_proc_open(struct inode *inode, struct file *file);
int i2c_proc_show(struct seq_file *m, void *v);
int ak_i2c_xfer(struct i2c_adapter *adapter, struct i2c_msg *msgs, int num);
int ak_i2c_probe(struct platform_device *pdev);
int init_module(void);
void cleanup_module(void);

u32 ak_i2c_func(struct i2c_adapter *adap)
{
	(void)adap;
	return 0x0eff000d;
}

bool ak_poll_status(void *i2c)
{
	void __iomem *regs = *(void __iomem **)((char *)i2c + 4);
	int count = 0x30d40;

	do {
		if (readl(regs + 0x0c) & 0x2000)
			break;
		if (!count) {
			count = -1;
			break;
		}
		count--;
	} while (1);

	if (count == -1) {
		printk(KERN_INFO "%s timeout\n", "ak_poll_status");
		return false;
	}

	writel(0x2000, regs + 0x0c);
	return true;
}

int _xfer_read(void *i2c, u8 *buf, u32 len, int is_last)
{
	char *host = i2c;
	volatile u32 *regs = *(volatile u32 **)(host + 4);
	int length = (int)len;
	int chunks, words, i, j;
	u32 control, tail;

	pr_debug("enter %s, length=%d,is_last_data=%d\n", "_xfer_read", len, is_last);
	if (length >= 16)
		length = 16;
	control = (*regs & 0xfff07fff) | ((u32)length << 15) | 0x700000;
	if ((!combined_format && is_last != 0) ||
	    (combined_format && is_last == 1 && *(int *)(host + 0x4c)))
		control = (control & ~0x800000) | 0x1000000;
	else
		control = (control & ~0x1000000) | 0x800000;
	*regs = control;
	chunks = length / 16;
	words = (length % 16) / 4;
	if (chunks > 0 || words > 0 || (length & 3)) {
		if (!ak_poll_status(i2c)) {
			dev_err((struct device *)(host + 0x88), "RXRDY timeout\n");
			return -ETIMEDOUT;
		}
		regs = *(volatile u32 **)(host + 4);
	}
	for (i = 0; i < chunks; i++) {
		for (j = 0; j < 4; j++)
			((u32 *)buf)[j] = regs[9 + j];
		buf += 16;
	}
	for (i = 0; i < words; i++)
		((u32 *)buf)[i] = regs[9 + i];
	buf += words > 0 ? words * 4 : 0;
	if (length & 3) {
		/* A negative length also reads the register, but copies no bytes. */
		tail = regs[9 + (words > 0 ? words : 0)];
		for (i = 0; i < length % 4; i++)
			buf[i] = tail >> (i * 8);
	}
	if (regs[3] & 0x4000) {
		pr_debug("%s: Write i2c addr,NACK\n", "_xfer_read");
		return -ETIMEDOUT;
	}
	return 0;
}

int xfer_read(void *i2c, u8 *buf, int len)
{
	u32 chunks = len / 16;
	int remainder = len % 16;
	int result;

	pr_debug("enter %s, length=%d\n", "xfer_read", len);
	while (chunks) {
		chunks--;
		result = _xfer_read(i2c, buf, 16, !chunks && !remainder);
		buf += 16;
	}
	if (remainder)
		result = _xfer_read(i2c, buf, remainder, 1);
	/* Stock returns the final chunk's status, undefined for zero length. */
	return result;
}

int wait_xfer_write(void *i2c, unsigned int value, int last)
{
	char *host = i2c;
	volatile u32 *regs = *(volatile u32 **)(host + 4);
	u32 control = (*regs & 0xfff07fff) | (value << 15) | 0x200000;
	u32 status;

	if (!combined_format) {
		if (!last)
			control |= 0x800000;
		else
			control &= ~0x800000;
	} else if (last == 1 && *(int *)(host + 0x4c)) {
		control &= ~0x800000;
	} else {
		control |= 0x800000;
	}
	*regs = control & ~0x100000;
	if (!ak_poll_status(i2c)) {
		dev_info((struct device *)(host + 0x88), "TXRDY timeout\n");
		return -ETIMEDOUT;
	}
	regs = *(volatile u32 **)(host + 4);
	status = regs[3];
	if (status & 0x4000) {
		regs[3] = status;
		printk(KERN_INFO "%s: NACK\n", "wait_xfer_write");
		return -ECONNREFUSED;	/* stock: -111 */
	}
	return 0;
}

int xfer_write(void *i2c, const u8 *buf, int len)
{
	char *host = i2c;
	const u32 *words = (const u32 *)buf;
	int chunks = len / 16;
	int remainder = len % 16;
	int left = chunks;
	int result;
	int i;

	pr_debug("enter %s, length=%d\n", "xfer_write", len);
	if (left) {
		do {
			volatile u32 *regs = *(volatile u32 **)(host + 4);
			left--;
			for (i = 0; i < 4; i++)
				regs[9 + i] = *words++;
			result = wait_xfer_write(i2c, 16, remainder == 0 && left == 0);
		} while (left);
	}
	if (remainder > 0) {
		volatile u32 *regs = *(volatile u32 **)(host + 4);
		for (i = 0; i < remainder; i += 4)
			regs[9 + i / 4] = *words++;
		result = wait_xfer_write(i2c, remainder, 1);
	}
	/* Stock returns an uninitialized value for a zero-length transfer. */
	return result;
}

int ak_i2c_xfer_in_irqctx(struct i2c_adapter *adapter, struct i2c_msg *msgs, int num)
{
	char *host = adapter->algo_data;
	unsigned int addr;
	int i, ret = 0;

	local_irq_disable();
	addr = (msgs->addr & 0x7f) << 1;
	for (i = 0; i < num; i++, msgs++) {
		bool read = msgs->flags & I2C_M_RD;
		volatile u32 *regs;

		if (read)
			addr |= 1;
		if (msgs->flags & I2C_M_REV_DIR_ADDR)
			addr ^= 1;
		*(u32 *)(host + 0x4c) = (i == num - 1);
		regs = *(volatile u32 **)(host + 4);
		regs[5] = addr | 0x300;
		if (!msgs->len || !msgs->buf) {
			if (read)
				ret = _xfer_read(host, NULL, 0, 1);
			else
				ret = wait_xfer_write(host, 0, 1);
		} else if (read) {
			ret = xfer_read(host, msgs->buf, msgs->len);
		} else {
			ret = xfer_write(host, msgs->buf, msgs->len);
		}
		if (ret)
			break;
		pr_debug("transfer complete\n");
	}
	if (i == num && num > 0)
		ret = num;
	local_irq_enable();
	return ret == -ETIMEDOUT ? -EREMOTEIO : ret;
}

EXPORT_SYMBOL(ak_i2c_xfer_in_irqctx);

int ak_i2c_remove(struct platform_device *pdev)
{
	char *i2c = platform_get_drvdata(pdev);
	struct proc_dir_entry *proc = *(struct proc_dir_entry **)(i2c + 0x18);
	struct clk *clk = *(struct clk **)(i2c + 8);

	if (proc)
		proc_remove(proc);
	i2c_del_adapter((struct i2c_adapter *)(i2c + 0x60));
	clk_disable(clk);
	clk_unprepare(clk);
	return 0;
}

int i2c_proc_open(struct inode *inode, struct file *file)
{
	return single_open(file, i2c_proc_show, PDE_DATA(inode));
}

int i2c_proc_show(struct seq_file *m, void *v)
{
	char *host = m->private;
	struct i2c_adapter *adapter = (struct i2c_adapter *)(host + 0x60);
	int row, addr;
	u8 data;
	struct i2c_msg msg;

	/* stock: ak_mi_i2c_adapter_get_nr() */
	seq_printf(m, "work-mode: host\nclockrate: %dKHZ\nbus-id: %d\ni2c-devs: \n",
		   *(int *)(host + 0x40), adapter->nr);
	seq_printf(m, "     0  1  2  3  4  5  6  7  8  9  a  b  c  d  e  f\n");
	for (row = 0; row < 0x80; row += 0x10) {
		seq_printf(m, "%02x: ", row);
		for (addr = row; addr < row + 0x10; addr++) {
			msg.addr = addr;
			msg.flags = 0x11;
			msg.len = 1;
			msg.buf = &data;
			if (i2c_transfer(adapter, &msg, 1) < 0)
				seq_printf(m, "-- ");
			else
				seq_printf(m, "%02x ", addr);
		}
		seq_printf(m, "\n");
	}
	return 0;
}

int ak_i2c_xfer(struct i2c_adapter *adapter, struct i2c_msg *msgs, int num)
{
	char *host = adapter->algo_data;
	struct mutex *lock = (struct mutex *)(host + 0x50);
	int retry, i, ret;

	mutex_lock(lock);
	for (retry = 0; retry < adapter->retries; retry++) {
		unsigned int addr = (msgs[0].addr & 0x7f) << 1;

		if (num < 1) {
			ret = 0;
			goto out;
		}
		for (i = 0; i < num; i++) {
			struct i2c_msg *msg = &msgs[i];
			bool read = msg->flags & I2C_M_RD;
			volatile u32 *regs = *(volatile u32 **)(host + 4);

			if (read)
				addr |= 1;
			if (msg->flags & I2C_M_REV_DIR_ADDR)
				addr ^= 1;
			*(int *)(host + 0x4c) = i == num - 1;
			regs[5] = addr | 0x300;
			if (!msg->len || !msg->buf) {
				if (read)
					ret = _xfer_read(host, NULL, 0, 1);
				else
					ret = wait_xfer_write(host, 0, 1);
			} else if (read) {
				ret = xfer_read(host, msg->buf, msg->len);
			} else {
				ret = xfer_write(host, msg->buf, msg->len);
			}
			if (ret)
				goto check_retry;
			pr_debug("transfer complete\n");
		}
		ret = num;
check_retry:
		if (ret != -ETIMEDOUT)
			goto out;
		dev_dbg(*(struct device **)host, "Retrying transmission (%d)\n", retry);
		udelay(100);
	}
	ret = -EREMOTEIO;
out:
	mutex_unlock(lock);
	return ret;
}

int ak_i2c_probe(struct platform_device *pdev)
{
	struct device *dev = &pdev->dev;
	/* stock: ak_mi_platform_device_get_dev_of_node() */
	struct device_node *node = dev->of_node;
	struct i2c_adapter *adapter;
	struct resource *resource;
	struct reset_control *reset;
	struct clk *clk;
	volatile u32 *regs;
	char *host;
	char proc_name[9] = { 0 };
	u32 bus_khz, clk_khz, sda, control;
	int nr, ret;

	pdev->id = of_alias_get_id(node, "i2c");
	host = devm_kzalloc(dev, 0x1b8, GFP_KERNEL);
	if (!host)
		return -ENOMEM;
	platform_set_drvdata(pdev, host);
	*(struct device **)host = dev;
	*(int *)(host + 0x10) = pdev->id;
	*(int *)(host + 0x1c) = 0;
	__init_waitqueue_head((wait_queue_head_t *)(host + 0x20), "&x->wait", &i2c_wait_lock_key);
	resource = platform_get_resource(pdev, IORESOURCE_MEM, 0);
	regs = devm_ioremap_resource(dev, resource);
	*(volatile u32 **)(host + 4) = regs;
	if (IS_ERR((void *)regs))
		return PTR_ERR((void *)regs);
	clk = devm_clk_get(dev, NULL);
	*(struct clk **)(host + 8) = clk;
	if (IS_ERR(clk)) {
		dev_err(dev, "Could not get clock\n");
		return PTR_ERR(clk);
	}
	ret = clk_prepare(clk);
	if (ret)
		goto clock_error;
	ret = clk_enable(clk);
	if (ret) {
		clk_unprepare(clk);
		goto clock_error;
	}
	reset = devm_reset_control_get(dev, node->name);
	*(struct reset_control **)(host + 0xc) = reset;
	if (IS_ERR(reset)) {
		dev_err(dev, "No reset controller specified\n");
		return PTR_ERR(reset);
	}
	if (reset) {
		ret = reset_control_assert(reset);
		if (ret) {
			dev_err(dev, "unable to reset_control_assert\n");
			return ret;
		}
		udelay(1);
		ret = reset_control_deassert(reset);
		if (ret) {
			dev_err(dev, "unable to reset_control_deassert\n");
			return ret;
		}
	}
	if (of_property_read_u32(node, "clock-frequency", (u32 *)(host + 0x40)) < 0) {
		dev_warn(dev, "Could not read clock-frequency property\n");
		*(u32 *)(host + 0x40) = 100000;
	}
	if (of_property_read_u32(node, "sda-delay", (u32 *)(host + 0x44)) < 0)
		dev_warn(dev, "sda-delay property is not exist\n");
	if (of_property_read_u32(node, "interval_scale", (u32 *)(host + 0x48)) < 0) {
		dev_warn(dev, "interval_scale property is not exist\n");
		*(u32 *)(host + 0x48) = 1;
	}
	pr_debug("i2c_dev->bus_clk_rate=%d\n", *(u32 *)(host + 0x40));
	pr_debug("i2c_dev->sda_delay=%d\n", *(u32 *)(host + 0x44));
	pr_debug("i2c_dev->interval_scale=%d\n", *(u32 *)(host + 0x48));
	resource = platform_get_resource(pdev, IORESOURCE_IRQ, 0);
	if (!resource) {
		dev_err(dev, "No IRQ resource\n");
		return -ENODEV;
	}
	*(int *)(host + 0x14) = resource->start;
	adapter = (struct i2c_adapter *)(host + 0x60);
	dev_set_drvdata(&adapter->dev, host);
	adapter->owner = THIS_MODULE;
	adapter->class = 0x81;
	/* stock: ak_mi_i2c_adapter_get_name() */
	strlcpy(adapter->name, "ak-i2c", sizeof(adapter->name));
	adapter->algo = &ak_i2c_algo;
	adapter->algo_data = host;
	adapter->retries = 2;
	adapter->dev.parent = dev;
	adapter->dev.of_node = node;
	nr = of_alias_get_id(node, "i2c");
	/* stock: ak_mi_i2c_adapter_set_nr() */
	adapter->nr = nr;
	regs[0] = 0x400000;
	regs[4] = 2;
	clk_khz = clk_get_rate(clk) / 1000;
	dev_dbg(dev, "pdata desired frequency %u\n", *(u32 *)(host + 0x40));
	bus_khz = *(u32 *)(host + 0x40) / 1000;
	control = (regs[0] & 0xffffe000) | ((clk_khz / bus_khz >> 1) - 1);
	regs[0] = control;
	if (!*(u32 *)(host + 0x44))
		sda = 3;
	else {
		sda = ((clk_khz * *(u32 *)(host + 0x44) / 1000000) + 4) / 5;
		if (sda > 3)
			sda = 3;
	}
	pr_debug("regiter_bit sda_delay=%d, clkin=%lu, actual sda_delay=%lu\n",
		 sda, (unsigned long)clk_khz, (unsigned long)(sda * 5000000 / clk_khz));
	regs[0] = control | (sda << 13);
	if ((int)(*(u32 *)(host + 0x48) - 1) > 0)
		regs[2] = (*(u32 *)(host + 0x48) - 1) & 0xfff;
	*(u32 *)(host + 0x40) = bus_khz;
	dev_dbg(dev, "bus frequency set to %d KHz\n", bus_khz);
	__mutex_init((struct mutex *)(host + 0x50), "&i2c_dev->xfer_lock", &i2c_wait_lock_key);
	ret = i2c_add_numbered_adapter(adapter);
	if (ret < 0) {
		free_irq(*(int *)(host + 0x14), host);
		dev_err(dev, "failed to add bus to i2c core\n");
	}
	printk(KERN_INFO "%s:  AK I2C adapter\n", dev_name(&adapter->dev));
	/* The stock buffer can overflow for a sufficiently large alias ID. */
	sprintf(proc_name, "i2c%d", nr);
	*(struct proc_dir_entry **)(host + 0x18) =
		proc_create_data(proc_name, 0, NULL, &i2c_proc_fops, host);
	return ret;
clock_error:
	dev_err(dev, "failed to enable clock source.\n");
	return ret;
}

int init_module(void)
{
	return __platform_driver_register(&ak_i2c_driver, THIS_MODULE);
}

void cleanup_module(void)
{
	platform_driver_unregister(&ak_i2c_driver);
}

const struct i2c_algorithm ak_i2c_algo = {
	.master_xfer = ak_i2c_xfer,
	.functionality = ak_i2c_func,
};

const struct file_operations i2c_proc_fops = {
	.llseek = seq_lseek,
	.read = seq_read,
	.open = i2c_proc_open,
	.release = seq_release,
};

static const struct of_device_id ak_i2c_match_device_table[] = {
	{ .compatible = "anyka,ak37d-i2c0" },
	{ .compatible = "anyka,ak37d-i2c1" },
	{ .compatible = "anyka,ak37d-i2c2" },
	{ .compatible = "anyka,ak37d-i2c3" },
	{ .compatible = "anyka,ak39ev330-i2c0" },
	{ .compatible = "anyka,ak39ev330-i2c1" },
	{ .compatible = "anyka,ak39ev330-i2c2" },
	{ .compatible = "anyka,ak37e-i2c0" },
	{ .compatible = "anyka,ak37e-i2c1" },
	{ .compatible = "anyka,ak37e-i2c2" },
	{ .compatible = "anyka,ak37e-i2c3" },
	{ .compatible = "anyka,ak3918av100-i2c0" },
	{ .compatible = "anyka,ak3918av100-i2c1" },
	{ .compatible = "anyka,ak3918av100-i2c2" },
	{ .compatible = "anyka,ak3918ev300l-i2c0" },
	{ .compatible = "anyka,ak3918ev300l-i2c1" },
	{ .compatible = "anyka,ak3918ev300l-i2c2" },
	{ .compatible = "anyka,ak3918av130-i2c0" },
	{ .compatible = "anyka,ak3918av130-i2c1" },
	{ .compatible = "anyka,ak3918av130-i2c2" },
	{ .compatible = "anyka,km01a-i2c0" },
	{ .compatible = "anyka,km01a-i2c1" },
	{ .compatible = "anyka,km01a-i2c2" },
	{ }
};
MODULE_DEVICE_TABLE(of, ak_i2c_match_device_table);

struct platform_driver ak_i2c_driver = {
	.probe = ak_i2c_probe,
	.remove = ak_i2c_remove,
	.driver = {
		.name = "ak-i2c",
		.owner = THIS_MODULE,
		.of_match_table = ak_i2c_match_device_table,
	},
};

module_param(combined_format, int, 0644);
MODULE_AUTHOR("Anyka Microelectronic");
MODULE_DESCRIPTION("Anyka I2C driver");
MODULE_LICENSE("GPL");
MODULE_VERSION("2.0.01");
