// SPDX-License-Identifier: GPL-2.0
/*
 * ak_saradc for the Anyka AK3918AV130, Linux 4.4.
 * Reconstructed from the machine code of the vendor's ak_saradc.ko, which is
 * published without its source.
 */
#include <linux/clk.h>
#include <linux/delay.h>
#include <linux/device.h>
#include <linux/err.h>
#include <linux/errno.h>
#include <linux/iio/iio.h>
#include <linux/io.h>
#include <linux/irqflags.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/mutex.h>
#include <linux/of.h>
#include <linux/of_device.h>
#include <linux/platform_device.h>
#include <linux/printk.h>
#include <linux/sysfs.h>
#include <linux/types.h>
#include <mach/ak_module_interface.h>
#include <linux/module.h>
#include <linux/moduleparam.h>

#define SARADC_REG(offset) (*(volatile u32 *)(0xf0008000U + (offset)))

/* Globals and IIO match data recovered from stock ELF sections. */
/* AKMI_SIZEOF: the SDK's iio.h pulls this in, other kernels' do not. */

u32 vref_select; /* vref-select */
u32 sampling_num; /* sampling-num */
u32 battery_divider; /* battery-divider */

extern struct platform_driver anyka_saradc_driver;
extern const struct iio_info anyka_saradc_info;
extern const struct of_device_id anyka_saradc_match[];
extern const struct attribute_group saradc_group;

ssize_t adc_info_show(struct device *dev, struct device_attribute *attr, char *buf);
int anyka_saradc_remove(struct platform_device *pdev);
int anyka_saradc_probe(struct platform_device *pdev);
unsigned int adc_get_sample_val(unsigned int channel);
void adc_close_channel(int channel);
void adc_config_threshold(u32 channel);
int adc_config_channel(int divider, int channel);
void adc_open_channel(int channel);
int adc_open_init(int channel);
unsigned int adc1_read_channel(int channel);
int anyka_saradc_read_raw(struct iio_dev *indio_dev, const struct iio_chan_spec *chan, int *val, int *val2, long mask);
int init_module(void);
void cleanup_module(void);

ssize_t adc_info_show(struct device *dev, struct device_attribute *attr,
		      char *buf)
{
	const char *vref;

	if (vref_select == 0)
		vref = "3.3V";
	else if (vref_select == 1)
		vref = "3.0V";
	else
		vref = NULL;

	return sprintf(buf,
		       "Work clock: %dHz\nReference voltage: %s\n             Battery divider: %u\nSampling number: %u\n",
		       4000000, vref, battery_divider, sampling_num);
}

int anyka_saradc_remove(struct platform_device *pdev)
{
	struct iio_dev *indio_dev = pdev->dev.driver_data;
	struct clk *clk = *(struct clk **)((char *)iio_priv(indio_dev) + 8);

	sysfs_remove_group(&pdev->dev.kobj, &saradc_group);
	iio_device_unregister(indio_dev);
	clk_disable(clk);
	clk_unprepare(clk);
	return 0;
}

int anyka_saradc_probe(struct platform_device *pdev)
{
	struct device *dev = &pdev->dev;
	struct device_node *node = dev->of_node; /* stock: ak_mi_platform_device_get_dev_of_node() */
	struct iio_dev *indio_dev;
	const struct of_device_id *match;
	const void *data;
	char *priv;
	struct clk *clk;
	void __iomem *base;
	int ret;

	if (!node)
		return -ENODEV;
	indio_dev = devm_iio_device_alloc(dev, 0x28);
	if (!indio_dev) {
		dev_err(dev, "failed allocating iio device\n");
		return -ENOMEM;
	}
	priv = (char *)indio_dev + ((AKMI_SIZEOF(iio_dev) + 31) & ~31U);
	match = of_match_device(anyka_saradc_match, dev);
	data = match->data;
	*(const void **)(priv + 0x20) = data;
	base = devm_ioremap_resource(dev, platform_get_resource(pdev, IORESOURCE_MEM, 0));
	*(void __iomem **)priv = base;
	if (IS_ERR(base))
		return PTR_ERR(base);
	clk = devm_clk_get(dev, NULL);
	*(struct clk **)(priv + 8) = clk;
	if (IS_ERR(clk)) {
		dev_err(dev, "failed to get adc clock\n");
		return PTR_ERR(clk);
	}
	ret = clk_set_rate(clk, *(const u32 *)((const char *)data + 0xc));
	if (ret < 0) {
		dev_err(dev, "failed to set adc clk rate, %d\n", ret);
		return ret;
	}
	ret = clk_prepare_enable(clk);
	if (ret < 0) {
		dev_err(dev, "failed to enable converter clock\n");
		goto disable_clk;
	}
	platform_set_drvdata(pdev, indio_dev);
	if (of_property_read_u32(node, "vref-select", &vref_select) < 0)
		dev_warn(dev, "Could not read vref-select property\n");
	if (of_property_read_u32(node, "battery-divider", &battery_divider) < 0)
		dev_warn(dev, "Could not read battery-divider property\n");
	if (of_property_read_u32(node, "sampling-num", &sampling_num) < 0)
		dev_warn(dev, "Could not read battery-divider property\n");
	indio_dev->name = dev_name(dev);
	indio_dev->dev.parent = dev;
	indio_dev->dev.of_node = node; /* stock: ak_mi_device_set_of_node() */
	indio_dev->info = &anyka_saradc_info;
	indio_dev->modes = INDIO_DIRECT_MODE;
	indio_dev->channels = *(const struct iio_chan_spec *const *)((const char *)data + 4);
	indio_dev->num_channels = *(const int *)((const char *)data + 8);
	ret = iio_device_register(indio_dev);
	if (!ret) {
		sysfs_create_group(&dev->kobj, &saradc_group);
		return 0;
	}
disable_clk:
	clk_disable_unprepare(clk);
	return ret;
}

unsigned int adc_get_sample_val(unsigned int channel)
{
	volatile u32 *regs = (volatile u32 *)0xf0008000;
	int remaining = 2000;
	unsigned int shift = (channel + 1) & 0xff;

	regs[0x5c / 4] &= ~1U;
	regs[0x6c / 4] &= ~1U;
	regs[0x6c / 4] |= (shift < 32 ? 1U << shift : 0);
	regs[0x5c / 4] |= 1;
	while (!(regs[0x6c / 4] & 1)) {
		if (remaining-- == 0)
			break;
		__const_udelay(0x066665b0);
		pr_debug("sample NOT done.\n");
	}
	if (remaining == -1)
		printk("\0013ch%d sample timeout!\n", channel);
	regs[0x5c / 4] &= ~1U;
	if (channel < 2)
		return (regs[0x68 / 4] >> (channel * 12)) & 0xfff;
	if (channel == 2)
		return regs[0x6c / 4] >> 20;
	return 0;
}

void adc_close_channel(int channel)
{
	u32 channel_bit = 1U << (channel + 5);
	u32 was_enabled;
	u32 reg;

	if (!(channel_bit & SARADC_REG(0x5c)))
		pr_debug("this channel already close.\n");

	was_enabled = SARADC_REG(0x5c) & 1;
	SARADC_REG(0x5c) &= ~1U;
	SARADC_REG(0x6c) &= ~((1U << (channel + 1)) | 1U);
	SARADC_REG(0x5c) &= ~channel_bit;
	if (channel == 2)
		SARADC_REG(0xa0) &= ~0x80U;
	reg = SARADC_REG(0x5c);
	SARADC_REG(0x5c) = was_enabled | reg;
}

void adc_config_threshold(u32 channel)
{
	u32 shift;
	u32 bit;

	if (channel < 2) {
		shift = channel * 12;
		SARADC_REG(0x64) &= ~(0xfffU << shift);
		SARADC_REG(0x64) |= 100U << shift;
	}
	if (channel == 2) {
		SARADC_REG(0x6c) &= 0xfff000ffU;
		SARADC_REG(0x6c) |= 0x6400U;
	}
	bit = 1U << (channel + 11);
	SARADC_REG(0x5c) &= ~bit;
	SARADC_REG(0x5c) |= bit;
	bit = 1U << (channel + 2);
	SARADC_REG(0x5c) &= ~bit;
	SARADC_REG(0x5c) |= bit;
}

int adc_config_channel(int divider, int channel)
{
	volatile u32 *regs = (volatile u32 *)0xf0008000;
	unsigned int cycle, minimum;
	unsigned int shift = ((unsigned int)channel + 5) & 0xff;

	if (regs[0xa0 / 4] & 1)
		pr_debug("saradc is power down, please initial first.\n");
	regs[0x5c / 4] &= ~1U;
	(void)regs[0x6c / 4];
	regs[0x6c / 4] = 0;
	regs[0x5c / 4] |= (shift < 32 ? 1U << shift : 0);
	cycle = 24000000U / ((unsigned int)divider + 1);
	minimum = channel < 3 ? 25 : 29;
	cycle /= channel < 3 ? 5000 : 20000;
	if (cycle < minimum || cycle >= 65536) {
		printk("\0013Sardac cycle time must higher than %ld                  and  lower than 65536!\n", (long)minimum);
	} else {
		regs[0x5c / 4] &= ~0x3fc000U;
		regs[0x5c / 4] |= 0x8000;
		(void)regs[0x60 / 4];
		regs[0x60 / 4] = 0;
		(void)regs[0x60 / 4];
		regs[0x60 / 4] = cycle | 0x180000;
		regs[0x5c / 4] &= ~0x700U;
		regs[0x5c / 4] |= sampling_num << 8;
		adc_config_threshold(channel);
		if (channel == 2) {
			if (battery_divider == 0)
				regs[0xa0 / 4] &= ~0x80U;
			else if (battery_divider == 1)
				regs[0xa0 / 4] |= 0x80;
		}
		regs[0x5c / 4] &= ~2U;
		regs[0x5c / 4] = regs[0x5c / 4];
	}
	return 0;
}

void adc_open_channel(int channel)
{
	u32 channel_bit;
	u32 previous_enable;
	u32 reg;

	if (SARADC_REG(0xa0) & 1)
		pr_debug("saradc is power down, please initial first.\n");

	channel_bit = 1U << (channel + 5);
	if (channel_bit & ~SARADC_REG(0x5c)) {
		previous_enable = SARADC_REG(0x5c);
		SARADC_REG(0x5c) &= ~1U;
		SARADC_REG(0x6c) &= ~((1U << (channel + 1)) | 1U);
		SARADC_REG(0x5c) |= channel_bit;
		reg = SARADC_REG(0x5c);
		SARADC_REG(0x5c) = (previous_enable & 1U) | reg;
		return;
	}
	pr_debug("this channel already open.\n");
}

int adc_open_init(int channel)
{
	volatile u32 *regs = (volatile u32 *)0xf0008000;
	u32 enabled, channels;

	regs[0x20 / 4] |= 0x40000000;
	enabled = regs[0x5c / 4];
	channels = regs[0x5c / 4];
	regs[0x5c / 4] &= ~1U;
	regs[0x5c / 4] &= ~0xe0U;
	regs[0x0c / 4] &= ~8U;
	regs[0x0c / 4] &= ~7U;
	regs[0x0c / 4] |= 5;
	regs[0x0c / 4] |= 8;
	regs[0x5c / 4] = (enabled & 1) | (channels & 0xe0) | regs[0x5c / 4];
	regs[0x20 / 4] &= ~0x40000000U;
	regs[0x5c / 4] &= ~0xe1U;
	(void)regs[0x6c / 4];
	regs[0x6c / 4] = 0;
	regs[0x5c / 4] &= ~0x1eU;
	regs[0xa0 / 4] |= 1;
	regs[0xa0 / 4] &= ~2U;
	regs[0xa0 / 4] |= 2;
	if (vref_select == 0) {
		regs[0xa0 / 4] |= 8;
		regs[0xa4 / 4] |= 0x08000000;
	} else if (vref_select == 1) {
		regs[0xa0 / 4] |= 8;
		regs[0xa4 / 4] &= ~0x08000000U;
	}
	regs[0x5c / 4] &= ~1U;
	adc_close_channel(channel);
	adc_config_channel(5, channel);
	adc_open_channel(channel);
	return 0;
}

unsigned int adc1_read_channel(int channel)
{
	unsigned long flags;
	u32 value, sample, min, max, sum, reference, vref;
	int count;
	volatile u32 *control = (volatile u32 *)0xf00080a0;

	adc_open_init(channel);
	local_irq_save(flags);
	if (channel == 2) {
		sum = min = max = 0;
		for (count = 1; count <= 10; count++) {
			sample = adc_get_sample_val(2);
			if (count == 1)
				min = max = sample;
			else {
				if (max < sample)
					max = sample;
				if (sample <= min)
					min = sample;
			}
			sum += sample;
		}
		reference = (sum - max - min) >> 3;
		sum = min = max = 0;
		for (count = 0; count < 20; count++) {
			sample = adc_get_sample_val(2);
			if ((int)(reference - sample) > 10 ||
			    (int)(sample - reference) > 10) {
				count--;
				continue;
			}
			if (count == 0)
				min = max = sample;
			if (max < sample)
				max = sample;
			if (sample <= min)
				min = sample;
			sum += sample;
		}
		value = (sum - max - min) / 18;
	} else {
		value = adc_get_sample_val(channel);
	}
	vref = vref_select == 0 ? 3300 : vref_select == 1 ? 3000 : 0;
	pr_debug("value is %ld \n", (unsigned long)value);
	if (channel == 2) {
		if (battery_divider == 0) {
			value = (value * vref) / 4095;
			pr_debug(" battery val is %ld mv\n", (unsigned long)value);
		} else if (battery_divider == 1) {
			value = (value * 2 * vref) / 4095;
			pr_debug(" battery val is %ld mv\n", (unsigned long)value);
		}
	} else {
		value = (value * vref) / 4095;
	}
	adc_close_channel(channel);
	*control &= ~1U;
	local_irq_restore(flags);
	return value;
}

EXPORT_SYMBOL_GPL(adc1_read_channel);

int anyka_saradc_read_raw(struct iio_dev *indio_dev,
			 const struct iio_chan_spec *chan,
			 int *val, int *val2, long mask)
{
	int vref;

	switch (mask) {
	case IIO_CHAN_INFO_RAW:
		mutex_lock(&indio_dev->mlock);
		*val = adc1_read_channel(chan->channel);
		if (*val < 0) {
			mutex_unlock(&indio_dev->mlock);
			return *val;
		}
		mutex_unlock(&indio_dev->mlock);
		return IIO_VAL_INT;
	case IIO_CHAN_INFO_SCALE:
		vref = vref_select == 0 ? 3300 : vref_select == 1 ? 2970 : 0;
		*val = vref / 1000;
		*val2 = **(u32 **)((char *)iio_priv(indio_dev) + 0x20);
		return IIO_VAL_FRACTIONAL_LOG2;
	default:
		return -EINVAL;
	}
}

int init_module(void)
{
	return __platform_driver_register(&anyka_saradc_driver, THIS_MODULE);
}

void cleanup_module(void)
{
	platform_driver_unregister(&anyka_saradc_driver);
}

static struct device_attribute dev_attr_adc_info =
	__ATTR(adc_info, 0400, adc_info_show, NULL);
static struct attribute *saradc_attrs[] = {
	&dev_attr_adc_info.attr,
	NULL,
};
const struct attribute_group saradc_group = {
	.attrs = saradc_attrs,
};

const struct iio_info anyka_saradc_info = {
	.driver_module = THIS_MODULE,
	.read_raw = anyka_saradc_read_raw,
};

#define AK_ADC_CHANNEL(number, label) { \
	.type = IIO_VOLTAGE, \
	.channel = (number), \
	.indexed = 1, \
	.info_mask_separate = BIT(IIO_CHAN_INFO_RAW), \
	.info_mask_shared_by_type = BIT(IIO_CHAN_INFO_SCALE), \
	.datasheet_name = (label), \
}

static const struct iio_chan_spec ak_adc_channels[] = {
	AK_ADC_CHANNEL(0, "adc0"),
	AK_ADC_CHANNEL(1, "adc1"),
	AK_ADC_CHANNEL(2, "adc2"),
};

static const struct {
	unsigned int resolution;
	const struct iio_chan_spec *channels;
	unsigned int num_channels;
	unsigned int clock_rate;
} saradc_data = {
	.resolution = 12,
	.channels = ak_adc_channels,
	.num_channels = ARRAY_SIZE(ak_adc_channels),
	.clock_rate = 3000000,
};

const struct of_device_id anyka_saradc_match[] = {
	{ .compatible = "anyka,ak37d-sar-adc", .data = &saradc_data },
	{ .compatible = "anyka,ak39ev330-sar-adc", .data = &saradc_data },
	{ .compatible = "anyka,ak37e-sar-adc", .data = &saradc_data },
	{ .compatible = "anyka,ak3918av100-sar-adc", .data = &saradc_data },
	{ .compatible = "anyka,km01a-sar-adc", .data = &saradc_data },
	{ .compatible = "anyka,ak3918ev300l-sar-adc", .data = &saradc_data },
	{ .compatible = "anyka,ak3918av130-sar-adc", .data = &saradc_data },
	{ }
};
MODULE_DEVICE_TABLE(of, anyka_saradc_match);

struct platform_driver anyka_saradc_driver = {
	.probe = anyka_saradc_probe,
	.remove = anyka_saradc_remove,
	.driver = {
		.name = "anyka-saradc",
		.owner = THIS_MODULE,
		.of_match_table = anyka_saradc_match,
	},
};
MODULE_AUTHOR("Anyka Microelectronic Ltd.");
MODULE_DESCRIPTION("Anyka Sar adc driver");
MODULE_LICENSE("GPL");
MODULE_VERSION("2.0.01");
