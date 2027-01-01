// SPDX-License-Identifier: GPL-2.0
/*
 * ak_tsensor for the Anyka AK3918AV130, Linux 4.4.
 * Reconstructed from the machine code of the vendor's ak_tsensor.ko, which is
 * published without its source.
 */
#include <linux/bitops.h>
#include <linux/device.h>
#include <linux/err.h>
#include <linux/interrupt.h>
#include <linux/io.h>
#include <linux/kernel.h>
#include <linux/kmod.h>
#include <linux/module.h>
#include <linux/of.h>
#include <linux/platform_device.h>
#include <linux/printk.h>
#include <linux/ratelimit.h>
#include <linux/slab.h>
#include <linux/string.h>
#include <linux/sysfs.h>
#include <linux/types.h>
#include <linux/workqueue.h>
#include <linux/module.h>
#include <linux/moduleparam.h>

/* Globals and driver tables from stock ELF data and relocations. */

char low_threshold_handler_path[128]; /* low threshold handler path */
char high_threshold_handler_path[128]; /* high threshold handler path */
unsigned long threshold_handler_locks; /* threshold event handler lock bits */
u32 tsensor_enable;
int current_chip_tempreture;
int temperature_calibration; /* calibration value */

char *low_handler_argv[2] = { low_threshold_handler_path, NULL };
char *high_handler_argv[2] = { high_threshold_handler_path, NULL };
DEFINE_RATELIMIT_STATE(notify_ratelimit, 60 * HZ, 1);

extern int ak_efuse_read_temp_calibration_val(u32 *value);
extern void ak_tsensor_clear_hw_trimming(void);
extern struct work_struct high_threshold_work;
extern struct work_struct low_threshold_work;
extern struct ratelimit_state notify_ratelimit;
extern const struct attribute_group tsensor_attr_group;
extern struct platform_driver tsensor_platform_driver;

int tsensor_temperature_convert_to_cfgval(int temperature);
void do_low_threshold_handler(struct work_struct *work);
void do_high_threshold_handler(struct work_struct *work);
int ak_tsensor_remove(struct platform_device *pdev);
ssize_t threshold_event_handler_unlock_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t count);
ssize_t threshold_event_handler_lock_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t count);
ssize_t low_threshold_handler_set(struct device *dev, struct device_attribute *attr, const char *buf, size_t count);
ssize_t high_threshold_handler_set(struct device *dev, struct device_attribute *attr, const char *buf, size_t count);
ssize_t low_threshold_handler_show(struct device *dev, struct device_attribute *attr, char *buf);
ssize_t high_threshold_handler_show(struct device *dev, struct device_attribute *attr, char *buf);
ssize_t ak_tsensor_low_threshold_show(struct device *dev, struct device_attribute *attr, char *buf);
ssize_t ak_tsensor_high_threshold_show(struct device *dev, struct device_attribute *attr, char *buf);
ssize_t ak_tsensor_enable_show(struct device *dev, struct device_attribute *attr, char *buf);
ssize_t ak_tsensor_chip_temperature_show(struct device *dev, struct device_attribute *attr, char *buf);
ssize_t ak_tsensor_high_threshold_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t count);
ssize_t ak_tsensor_low_threshold_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t count);
int ak_tsensor_threshold_notify(int high);
int tsensor_sample_convert_to_temperature(int sample);
irqreturn_t ak_tsensor_irq_handler(int irq, void *ctx);
int tsensor_cfg_cyclic_sample_period(void *sensor);
int tsensor_initial(void *ctx);
ssize_t ak_tsensor_enable_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t count);
int ak_tsensor_probe(struct platform_device *pdev);
int init_module(void);
void cleanup_module(void);

int tsensor_temperature_convert_to_cfgval(int temperature)
{
	int value = 0x280a0 - temperature;
	int result = (int)(((s64)value * 0x487ede05LL) >> 37) - (value >> 31);

	if ((unsigned int)result < 0x800)
		return result;
	printk("\0013%s. invalid temperature, tsensor_duty_cyc =%lx\n",
	       "tsensor_temperature_convert_to_cfgval", (unsigned long)result);
	return -22;
}

void do_low_threshold_handler(struct work_struct *work)
{
	pr_debug("enter %s_%d\n", "do_low_threshold_handler", 0xaa);
	call_usermodehelper(low_threshold_handler_path, low_handler_argv, NULL, UMH_WAIT_PROC);
}

void do_high_threshold_handler(struct work_struct *work)
{
	pr_debug("enter %s_%d\n", "do_high_threshold_handler", 0xb2);
	call_usermodehelper(high_threshold_handler_path, high_handler_argv, NULL, UMH_WAIT_PROC);
}

int ak_tsensor_remove(struct platform_device *pdev)
{
	sysfs_remove_group(&pdev->dev.kobj, &tsensor_attr_group);
	return 0;
}

ssize_t threshold_event_handler_unlock_store(struct device *dev,
	struct device_attribute *attr, const char *buf, size_t count)
{
	unsigned int bit;

	sscanf(buf, "%d", &bit);
	bit = bit != 0;
	clear_bit(bit, &threshold_handler_locks);
	return count;
}

ssize_t threshold_event_handler_lock_store(struct device *dev,
	struct device_attribute *attr, const char *buf, size_t count)
{
	unsigned int bit;

	sscanf(buf, "%d", &bit);
	bit = bit != 0;
	set_bit(bit, &threshold_handler_locks);
	return count;
}

ssize_t low_threshold_handler_set(struct device *dev,
	struct device_attribute *attr, const char *buf, size_t count)
{
	char *newline;
	size_t length;

	strncpy(low_threshold_handler_path, buf, 0x80);
	low_threshold_handler_path[0x7f] = '\0';
	newline = strchr(low_threshold_handler_path, '\n');
	if (newline)
		*newline = '\0';
	length = strlen(low_threshold_handler_path);
	if (newline)
		length++;
	return length;
}

ssize_t high_threshold_handler_set(struct device *dev,
	struct device_attribute *attr, const char *buf, size_t count)
{
	char *newline;
	size_t length;

	strncpy(high_threshold_handler_path, buf, 0x80);
	high_threshold_handler_path[0x7f] = '\0';
	newline = strchr(high_threshold_handler_path, '\n');
	if (newline)
		*newline = '\0';
	length = strlen(high_threshold_handler_path);
	if (newline)
		length++;
	return length;
}

ssize_t low_threshold_handler_show(struct device *dev,
	struct device_attribute *attr, char *buf)
{
	strcpy(buf, low_threshold_handler_path);
	memcpy(buf + strlen(buf), "\n", 2);
	return strlen(low_threshold_handler_path) + 1;
}

ssize_t high_threshold_handler_show(struct device *dev,
	struct device_attribute *attr, char *buf)
{
	strcpy(buf, high_threshold_handler_path);
	memcpy(buf + strlen(buf), "\n", 2);
	return strlen(high_threshold_handler_path) + 1;
}

ssize_t ak_tsensor_low_threshold_show(struct device *dev,
		struct device_attribute *attr, char *buf)
{
	return sprintf(buf, "%d\n",
		*(int *)((char *)dev->driver_data + 0x28));
}

ssize_t ak_tsensor_high_threshold_show(struct device *dev,
		struct device_attribute *attr, char *buf)
{
	return sprintf(buf, "%d\n",
		*(int *)((char *)dev->driver_data + 0x24));
}

ssize_t ak_tsensor_enable_show(struct device *dev,
		struct device_attribute *attr, char *buf)
{
	return sprintf(buf, "%d\n", tsensor_enable);
}

ssize_t ak_tsensor_chip_temperature_show(struct device *dev,
		struct device_attribute *attr, char *buf)
{
	int temperature = current_chip_tempreture;
	long whole = temperature / 1000;
	long fraction = temperature - whole * 1000;

	return sprintf(buf, "%ld.%ld ℃\n", whole, fraction);
}

ssize_t ak_tsensor_high_threshold_store(struct device *dev,
	struct device_attribute *attr, const char *buf, size_t count)
{
	char *sensor = dev->driver_data;
	int converted;
	volatile u32 *registers;

	sscanf(buf, "%d", (int *)(sensor + 0x24));
	converted = tsensor_temperature_convert_to_cfgval(
		*(int *)(sensor + 0x24) - temperature_calibration * 10);
	registers = *(volatile u32 **)(sensor + 0x10);
	registers[2] = (registers[2] & 0xfffff800) |
		((u32)converted & 0x7ff);
	registers[3] |= 8;
	return count;
}

ssize_t ak_tsensor_low_threshold_store(struct device *dev,
	struct device_attribute *attr, const char *buf, size_t count)
{
	char *sensor = dev->driver_data;
	int converted;
	volatile u32 *registers;

	sscanf(buf, "%d", (int *)(sensor + 0x28));
	converted = tsensor_temperature_convert_to_cfgval(
		*(int *)(sensor + 0x28) - temperature_calibration * 10);
	registers = *(volatile u32 **)(sensor + 0x10);
	registers[2] = (registers[2] & 0xf800ffff) |
		(((u32)converted & 0x7ff) << 16);
	registers[3] |= 4;
	return count;
}

int ak_tsensor_threshold_notify(int high)
{
	if (!___ratelimit(&notify_ratelimit, "ak_tsensor_threshold_notify"))
		return 0;

	high = high != 0;
	if (high) {
		printk("\0016temperature %s threshold events logged and handled\n",
		       "high");
		if (!test_bit(1, &threshold_handler_locks) && high_threshold_handler_path[0])
			queue_work_on(1, system_wq, &high_threshold_work);
	} else {
		printk("\0016temperature %s threshold events logged and handled\n",
		       "low");
		if (!test_bit(0, &threshold_handler_locks) && low_threshold_handler_path[0])
			queue_work_on(1, system_wq, &low_threshold_work);
	}

	return 0;
}

int tsensor_sample_convert_to_temperature(int sample)
{
	int adjusted = 0x280a0 - sample * 113;
	int whole = (int)(((s64)adjusted * 0x10624dd3LL) >> 38) -
		(adjusted >> 31);

	pr_debug("#got_tempreture = %ld.%ld(℃)\n", (long)whole,
		 (long)(adjusted - whole * 1000));
	return adjusted;
}

irqreturn_t ak_tsensor_irq_handler(int irq, void *ctx)
{
	u8 *p = ctx;
	volatile u32 *regs = *(volatile u32 **)(p + 0x10);
	u32 status = regs[4], sample;
	int i;

	pr_debug("status =0x%lx\n", (unsigned long)status);
	pr_debug("TSENSOR_DATA_SAMPLE_INT. sample_mode =%d         (0=TSENSOR_SINGLE_MODE_ONE_SAMPLE;          1=TSENSOR_SINGLE_MODE_MANY_SAMPLE;          2=TSENSOR_CYCLE_MODE_ONE_SAMPLE;          3=TSENSOR_CYCLE_MODE_MANY_SAMPLE)\n", *(u32 *)(p + 0x14));
	if (status & 1) {
		sample = regs[5] & 0x7ff;
		pr_debug("sample_result = 0x%lx\n", (unsigned long)sample);
		current_chip_tempreture = tsensor_sample_convert_to_temperature(sample);
	} else if (status & 2) {
		sample = 0;
		for (i = 5; i <= 12; i++)
			sample += regs[i] & 0x7ff;
		sample >>= 3;
		pr_debug("sample_result = 0x%lx\n", (unsigned long)sample);
		current_chip_tempreture = tsensor_sample_convert_to_temperature(sample);
		pr_debug("current_chip_tempreture = %ld\n             tsensor_temperature_convert_to_cfgval = 0x%lx\n", (long)current_chip_tempreture, (unsigned long)tsensor_temperature_convert_to_cfgval(current_chip_tempreture));
	}
	current_chip_tempreture += temperature_calibration * 10;
	if (*(u32 *)(p + 0x14) < 2 && tsensor_enable)
		regs[0] |= 1;
	if (status & 8) {
		pr_debug("TSENSOR_HIGH_INT\n");
		ak_tsensor_threshold_notify(1);
	}
	if (status & 4) {
		pr_debug("TSENSOR_LOW_INT\n");
		ak_tsensor_threshold_notify(0);
	}
	return IRQ_HANDLED;
}

int tsensor_cfg_cyclic_sample_period(void *sensor)
{
	volatile u32 *regs = *(volatile u32 **)((char *)sensor + 0x10);
	regs[1] &= 0xffffff87U;
	return 0;
}

int tsensor_initial(void *ctx)
{
	u8 *p = ctx;
	volatile u32 *regs = *(volatile u32 **)(p + 0x10);
	u32 mode = *(u32 *)(p + 0x14);
	u32 value;
	int timeout;

	if (mode < 2)
		regs[0] &= ~2U;
	else if (mode - 2 < 2)
		regs[0] |= 2;
	tsensor_cfg_cyclic_sample_period(ctx);
	regs = *(volatile u32 **)(p + 0x10);
	regs[1] = (regs[1] & ~7U) | (*(u32 *)(p + 0x18) & 7);
	regs[1] = (regs[1] & ~0x7f80U) | ((u32)p[0x20] << 7);
	value = tsensor_temperature_convert_to_cfgval(*(int *)(p + 0x24) - temperature_calibration * 10);
	regs[2] = (regs[2] & ~0x7ffU) | (value & 0x7ff);
	value = tsensor_temperature_convert_to_cfgval(*(int *)(p + 0x28) - temperature_calibration * 10);
	regs[2] = (regs[2] & ~0x07ff0000U) | ((value & 0x7ff) << 16);
	mode = *(u32 *)(p + 0x14) & ~2U;
	if (mode == 0)
		regs[3] |= 1;
	else if (mode == 1)
		regs[3] |= 2;
	timeout = 3000;
	while ((regs[0] & 1) && --timeout)
		;
	if (timeout <= 0)
		printk("\0013start tsensor sample failed\n");
	regs = *(volatile u32 **)(p + 0x10);
	if (!tsensor_enable)
		regs[0] &= ~1U;
	else {
		regs[0] |= 1;
		ak_tsensor_clear_hw_trimming();
	}
	return 0;
}

ssize_t ak_tsensor_enable_store(struct device *dev,
	struct device_attribute *attr, const char *buf, size_t count)
{
	int enabled;
	void *ctx = dev_get_drvdata(dev);

	sscanf(buf, "%d", &enabled);
	tsensor_enable = enabled != 0;
	tsensor_initial(ctx);
	return count;
}

int ak_tsensor_probe(struct platform_device *pdev)
{
	struct device *dev = &pdev->dev;
	struct device_node *node;
	struct resource *resource;
	void __iomem *regs;
	u8 *ctx;
	u32 calibration = 0;
	int irq, ret;

	/* stock: ak_mi_platform_device_get_dev_of_node() */
	if (!pdev->dev.of_node)
		return -ENODEV;
	ctx = devm_kzalloc(dev, 0x2c, GFP_KERNEL);
	if (!ctx) {
		dev_err(dev, "%s alloc memory fail\n", "ak_tsensor_probe");
		return -ENOMEM;
	}
	resource = platform_get_resource(pdev, IORESOURCE_MEM, 0);
	regs = devm_ioremap_resource(dev, resource);
	*(void __iomem **)(ctx + 0x10) = regs;
	if (IS_ERR(regs))
		return PTR_ERR(regs);
	irq = platform_get_irq(pdev, 0);
	*(int *)(ctx + 0x0c) = irq;
	if (irq <= 0) {
		dev_err(dev, "failed to get interrupt resouce.\n");
		return -EINVAL;
	}
	ret = devm_request_irq(dev, irq, ak_tsensor_irq_handler, 0, pdev->name, ctx);
	if (ret) {
		dev_err(dev, "failed to request tsensor interrupt.\n");
		return -2;
	}
	*(struct platform_device **)(ctx + 8) = pdev;
	platform_set_drvdata(pdev, ctx);
	/* stock: ak_mi_platform_device_get_dev_of_node() */
	node = pdev->dev.of_node;
	if (!node) {
		dev_err(dev, "device node not found\n");
	} else {
		ret = of_property_read_u32(node, "cyclic-sample-period", (u32 *)(ctx + 0x14));
		if (ret) {
			*(u32 *)(ctx + 0x14) = 2;
			ctx[0x20] = 0;
		} else if ((*(u32 *)(ctx + 0x14) & ~2U) == 1) {
			ctx[0x20] = 8;
		} else if ((*(u32 *)(ctx + 0x14) & ~2U) == 0) {
			ctx[0x20] = 0;
		}
		*(u32 *)(ctx + 0x18) = 4;
		ret = of_property_read_u32(node, "cyclic-sample-period", (u32 *)(ctx + 0x1c));
		if (ret)
			*(u32 *)(ctx + 0x1c) = 10;
		else if (*(u32 *)(ctx + 0x1c) >= 700)
			*(u32 *)(ctx + 0x1c) = 699;
		*(int *)(ctx + 0x24) = 0x14c08;
		*(int *)(ctx + 0x28) = -20000;
	}
	if (!ak_efuse_read_temp_calibration_val(&calibration))
		temperature_calibration = (s8)calibration * 50;
	else
		temperature_calibration = 0;
	tsensor_initial(ctx);
	sysfs_create_group(&dev->kobj, &tsensor_attr_group);
	return 0;
}

int init_module(void)
{
	return __platform_driver_register(&tsensor_platform_driver, THIS_MODULE);
}

void cleanup_module(void)
{
	platform_driver_unregister(&tsensor_platform_driver);
}

DECLARE_WORK(high_threshold_work, do_high_threshold_handler);
DECLARE_WORK(low_threshold_work, do_low_threshold_handler);

static struct device_attribute dev_attr_chip_temperature =
	__ATTR(chip_temperature, 0444, ak_tsensor_chip_temperature_show, NULL);
static struct device_attribute dev_attr_tsensor_enable =
	__ATTR(tsensor_enable, 0600, ak_tsensor_enable_show, ak_tsensor_enable_store);
static struct device_attribute dev_attr_tsensor_high_threshold =
	__ATTR(tsensor_high_threshold, 0600, ak_tsensor_high_threshold_show, ak_tsensor_high_threshold_store);
static struct device_attribute dev_attr_tsensor_low_threshold =
	__ATTR(tsensor_low_threshold, 0600, ak_tsensor_low_threshold_show, ak_tsensor_low_threshold_store);
static struct device_attribute dev_attr_low_threshold_handler =
	__ATTR(low_threshold_handler, 0600, low_threshold_handler_show, low_threshold_handler_set);
static struct device_attribute dev_attr_high_threshold_handler =
	__ATTR(high_threshold_handler, 0600, high_threshold_handler_show, high_threshold_handler_set);
static struct device_attribute dev_attr_threshold_event_handler_unlock =
	__ATTR(threshold_event_handler_unlock, 0600, NULL, threshold_event_handler_unlock_store);
static struct device_attribute dev_attr_threshold_event_handler_lock =
	__ATTR(threshold_event_handler_lock, 0600, NULL, threshold_event_handler_lock_store);
static struct attribute *tsensor_attrs[] = {
	&dev_attr_chip_temperature.attr,
	&dev_attr_tsensor_enable.attr,
	&dev_attr_tsensor_high_threshold.attr,
	&dev_attr_tsensor_low_threshold.attr,
	&dev_attr_high_threshold_handler.attr,
	&dev_attr_low_threshold_handler.attr,
	&dev_attr_threshold_event_handler_lock.attr,
	&dev_attr_threshold_event_handler_unlock.attr,
	NULL,
};
const struct attribute_group tsensor_attr_group = {
	.attrs = tsensor_attrs,
};

static const struct of_device_id ak_tsensor_match[] = {
	{ .compatible = "anyka,ak3918av100-tsensor" },
	{ .compatible = "anyka,km01a-tsensor" },
	{ .compatible = "anyka,ak3918av130-tsensor" },
	{ }
};
MODULE_DEVICE_TABLE(of, ak_tsensor_match);

struct platform_driver tsensor_platform_driver = {
	.probe = ak_tsensor_probe,
	.remove = ak_tsensor_remove,
	.driver = {
		.name = "ak-tsensor",
		.owner = THIS_MODULE,
		.of_match_table = ak_tsensor_match,
	},
};
MODULE_AUTHOR("Anyka Microelectronic Ltd.");
MODULE_DESCRIPTION("Anyka Temperature Sensor driver");
MODULE_LICENSE("GPL");
MODULE_VERSION("2.0.01");
