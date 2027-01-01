// SPDX-License-Identifier: GPL-2.0
/*
 * ak_pwm_char for the Anyka AK3918AV130, Linux 4.4.
 * Reconstructed from the machine code of the vendor's ak_pwm_char.ko, which is
 * published without its source.
 */
#include <linux/device.h>
#include <linux/err.h>
#include <linux/errno.h>
#include <linux/kernel.h>
#include <linux/math64.h>
#include <linux/module.h>
#include <linux/of.h>
#include <linux/pinctrl/consumer.h>
#include <linux/platform_device.h>
#include <linux/pwm.h>
#include <linux/slab.h>
#include <linux/sysfs.h>
#include <linux/types.h>
#include <linux/module.h>
#include <linux/moduleparam.h>

/* Driver tables recovered from stock data and relocation entries. */

unsigned int pwm_isp = 1;

extern struct platform_driver ak_pwm_driver;
extern const struct attribute_group ak_pwm_group;
extern const struct pwm_ops ak_pwm_ops;

int ak_pwm_set_polarity(struct pwm_chip *chip, struct pwm_device *pwm, enum pwm_polarity polarity);
int ak_pwm_enable(struct pwm_chip *chip, struct pwm_device *pwm);
void ak_pwm_disable(struct pwm_chip *chip, struct pwm_device *pwm);
int ak_pwm_remove(struct platform_device *pdev);
ssize_t pwm_status_show(struct device *dev, struct device_attribute *attr, char *buf);
int ak_pwm_config(struct pwm_chip *chip, struct pwm_device *pwm, unsigned long long duty_ns, unsigned long long period_ns);
int ak_pwm_probe(struct platform_device *pdev);
ssize_t pwm_info_show(struct device *dev, struct device_attribute *attr, char *buf);
int init_module(void);
void cleanup_module(void);

int ak_pwm_set_polarity(struct pwm_chip *chip, struct pwm_device *pwm,
			enum pwm_polarity polarity)
{
	volatile u32 *control = *(volatile u32 **)((char *)chip + 0x28);
	u32 value = control[2];

	if (polarity == PWM_POLARITY_NORMAL)
		value &= ~2U;
	else if (polarity == PWM_POLARITY_INVERSED)
		value |= 2U;
	control[2] = value;
	return 0;
}

int ak_pwm_enable(struct pwm_chip *chip, struct pwm_device *pwm)
{
	volatile u32 *control = *(volatile u32 **)((char *)chip + 0x28);
	int *enable_count = (int *)((char *)chip + 0x30);

	control[2] |= 1U;
	++*enable_count;
	return 0;
}

void ak_pwm_disable(struct pwm_chip *chip, struct pwm_device *pwm)
{
	volatile u32 *control = *(volatile u32 **)((char *)chip + 0x28);
	int *enable_count = (int *)((char *)chip + 0x30);

	control[2] &= ~1U;
	if (*enable_count != 0)
		--*enable_count;
}

int ak_pwm_remove(struct platform_device *pdev)
{
	struct pwm_chip *chip = platform_get_drvdata(pdev);

	pwm_disable(chip->pwms);
	sysfs_remove_group(&pdev->dev.kobj, &ak_pwm_group);
	return pwmchip_remove(chip);
}

ssize_t pwm_status_show(struct device *dev, struct device_attribute *attr,
			char *buf)
{
	void *driver_data = dev->driver_data;
	volatile u32 *control = *(volatile u32 **)((char *)driver_data + 0x28);
	const char *status = (control[2] & 1U) ? "ENABLE" : "DISABLE";

	return sprintf(buf, "Running Status: %s\n", status);
}

int ak_pwm_config(struct pwm_chip *chip, struct pwm_device *pwm,
		  unsigned long long duty_ns, unsigned long long period_ns)
{
	u32 *regs = *(u32 **)((char *)chip + 0x28);
	u32 control = regs[2];
	unsigned int div, actual_freq, total;
	int high, low;

	if (!duty_ns) {
		control = (control & ~0x08U) | 0x14;
		div = 1;
		high = 1;
		low = 0;
	} else if (duty_ns == period_ns) {
		control = (control & ~0x10U) | 0x0c;
		div = 1;
		high = 0;
		low = 1;
	} else {
		/* The stock driver truncates the scaled time to 32 bits. */
		u32 duty_scaled = (u32)duty_ns * 12U;
		u32 period_scaled = (u32)period_ns * 12U;
		bool ascending = period_ns <= 9999999ULL;

		div = ascending ? 1 : 256;
		for (;;) {
			u32 divisor = 1000 * div;
			u64 duty = duty_scaled;
			u64 period = period_scaled;
			u32 remainder;

			remainder = do_div(duty, divisor);
			high = (u32)duty;
			if (remainder > divisor / 2)
				++high;
			do_div(period, divisor);
			low = (int)(u32)period - high;

			if (high < 1)
				high = 1;
			if (low < 1)
				low = 1;
			/* Zero encodes a full 16-bit counter period. */
			if (high > 0xffff)
				high = 0;
			if (low > 0xffff)
				low = 0;

			if (high <= 0x10000 && low <= 0x10000)
				break;
			if (ascending) {
				if (div == 256)
					break;
				++div;
			} else {
				if (div == 1)
					break;
				--div;
			}
		}
		if (div > 255)
			div = 0;
		control = (control & ~0x18U) | 4;
	}

	regs = *(u32 **)((char *)chip + 0x28);
	regs[2] = control;
	actual_freq = div ? 12000000U / div : 46875U;
	total = high + low;
	if (!total)
		total = 0x20000;
	actual_freq /= total;
	printk(KERN_INFO "div:%u, h:%u, l:%u, act_f:%d\n",
	       div, high, low, actual_freq);

	regs = *(u32 **)((char *)chip + 0x28);
	regs[0] = high & 0xffff;
	regs[1] = low & 0xffff;
	regs[2] = (regs[2] & ~0x1fe0U) | (div << 5);
	return 0;
}

int ak_pwm_probe(struct platform_device *pdev)
{
	/* stock: ak_mi_platform_device_get_dev_of_node() */
	struct device_node *np = pdev->dev.of_node;
	struct device *dev = &pdev->dev;
	struct pwm_chip *chip;
	struct device_node *pins;
	struct pinctrl *pinctrl;
	struct pinctrl_state *state;
	u32 period_ns, duty_ns, enable;
	u32 **regs;
	u32 *pin;
	int ret;

	chip = devm_kzalloc(dev, 0x4c, GFP_KERNEL);
	if (!chip)
		return -ENOMEM;

	*(int *)((char *)chip + 0x30) = 0;
	pdev->id = of_alias_get_id(np, "pwm");
	*(int *)((char *)chip + 0x2c) = pdev->id;
	regs = (u32 **)((char *)chip + 0x28);
	switch (pdev->id) {
	case 0:
		*regs = (u32 *)0xf0008310;
		break;
	case 1:
		*regs = (u32 *)0xf0008330;
		break;
	case 2:
		*regs = (u32 *)0xf0008350;
		break;
	case 3:
		*regs = (u32 *)0xf0008370;
		break;
	case 4:
		*regs = (u32 *)0xf0008390;
		break;
	default:
		printk(KERN_ERR "Error,Could not read pwm id\n");
		break;
	}

	/* Stock warns and continues even if a property leaves a local unset. */
	if (of_property_read_u32_array(np, "period-ns", &period_ns, 1) < 0)
		dev_warn(dev, "Could not read pwm-frequency property\n");
	if (of_property_read_u32_array(np, "duty-ns", &duty_ns, 1) < 0)
		dev_warn(dev, "Could not read pwm-duty property\n");
	if (of_property_read_u32_array(np, "pwm-enable", &enable, 1) < 0)
		dev_warn(dev, "Could not read pwm-enable property\n");

	pin = (u32 *)((char *)chip + 0x3c);
	pins = of_parse_phandle(np, "pinctrl-0", 0);
	if (!IS_ERR(pins)) {
		if (of_property_read_u32_array(pins, "anyka,pins", pin, 1) < 0)
			dev_warn(dev, "Could not read anyka,pins property\n");
	} else {
		dev_warn(dev, "Could not of_parse_phandle\n");
		*pin = -1;
	}

	pinctrl = devm_pinctrl_get(dev);
	*(struct pinctrl **)((char *)chip + 0x40) = pinctrl;
	if (!IS_ERR(pinctrl)) {
		state = pinctrl_lookup_state(pinctrl, "default");
		*(struct pinctrl_state **)((char *)chip + 0x44) = state;
		if (IS_ERR(state))
			dev_warn(dev, "%s no default state\n", __func__);

		state = pinctrl_lookup_state(pinctrl, "idle");
		*(struct pinctrl_state **)((char *)chip + 0x48) = state;
		if (IS_ERR(state))
			dev_warn(dev, "%s no idle state\n", __func__);
	}

	platform_set_drvdata(pdev, chip);
	chip->dev = dev;
	chip->ops = &ak_pwm_ops;
	chip->base = pdev->id;
	chip->npwm = 1;
	chip->can_sleep = true;
	ret = pwmchip_add(chip);
	if (ret < 0) {
		dev_err(dev, "failed to add PWM chip: %d\n", ret);
		return ret;
	}

	ak_pwm_disable(chip, NULL);
	pwm_config(chip->pwms, duty_ns, period_ns);
	if (enable)
		pwm_enable(chip->pwms);
	else
		pwm_disable(chip->pwms);
	sysfs_create_group(&dev->kobj, &ak_pwm_group);
	return ret;
}

ssize_t pwm_info_show(struct device *dev, struct device_attribute *attr,
		      char *buf)
{
	volatile u32 *regs = *(volatile u32 **)((char *)dev->driver_data + 0x28);
	u32 duty_high, duty_low, high, low, pre_div, freq, duty;

	duty_high = regs[0] & 0xffff;
	if (!duty_high)
		duty_high = 0x10000;
	duty_low = regs[1] & 0xffff;
	if (!duty_low)
		duty_low = 0x10000;
	high = regs[0] & 0xffff;
	if (!high)
		high = 0x10000;
	low = regs[1] & 0xffff;
	if (!low)
		low = 0x10000;
	pre_div = (regs[2] & 0x1fe0) >> 5;
	if (!pre_div)
		pre_div = 0x100;
	freq = (12000000U / pre_div) / (high + low);
	dev_err(dev, "freq=%u, pre_div=%u, high=%u, low=%u\n",
		freq, pre_div, high, low);
	duty = duty_high * 100 / (duty_high + duty_low);
	return sprintf(buf, "pwm frequency: %uHz\npwm duty: %u%%\n", freq, duty);
}

int init_module(void)
{
	return __platform_driver_register(&ak_pwm_driver, THIS_MODULE);
}

void cleanup_module(void)
{
	platform_driver_unregister(&ak_pwm_driver);
}

static struct device_attribute dev_attr_pwm_status =
	__ATTR(running_status, 0400, pwm_status_show, NULL);
static struct device_attribute dev_attr_pwm_info =
	__ATTR(freq_duty, 0400, pwm_info_show, NULL);

static struct attribute *ak_pwm_attrs[] = {
	&dev_attr_pwm_info.attr,
	&dev_attr_pwm_status.attr,
	NULL,
};

const struct attribute_group ak_pwm_group = {
	.attrs = ak_pwm_attrs,
};

const struct pwm_ops ak_pwm_ops = {
	.config = ak_pwm_config,
	.set_polarity = ak_pwm_set_polarity,
	.enable = ak_pwm_enable,
	.disable = ak_pwm_disable,
	.owner = THIS_MODULE,
};

static const struct of_device_id ak_pwm_of_ids[] = {
	{ .compatible = "anyka,ak37d-pwm0" },
	{ .compatible = "anyka,ak37d-pwm1" },
	{ .compatible = "anyka,ak37d-pwm2" },
	{ .compatible = "anyka,ak37d-pwm3" },
	{ .compatible = "anyka,ak37d-pwm4" },
	{ .compatible = "anyka,ak39ev330-pwm0" },
	{ .compatible = "anyka,ak39ev330-pwm1" },
	{ .compatible = "anyka,ak39ev330-pwm2" },
	{ .compatible = "anyka,ak39ev330-pwm3" },
	{ .compatible = "anyka,ak39ev330-pwm4" },
	{ .compatible = "anyka,ak37e-pwm0" },
	{ .compatible = "anyka,ak37e-pwm1" },
	{ .compatible = "anyka,ak37e-pwm2" },
	{ .compatible = "anyka,ak37e-pwm3" },
	{ .compatible = "anyka,ak37e-pwm4" },
	{ .compatible = "anyka,ak37e-pwm5" },
	{ .compatible = "anyka,ak3918av100-pwm0" },
	{ .compatible = "anyka,ak3918av100-pwm1" },
	{ .compatible = "anyka,ak3918av100-pwm2" },
	{ .compatible = "anyka,ak3918av100-pwm3" },
	{ .compatible = "anyka,ak3918av100-pwm4" },
	{ .compatible = "anyka,ak3918ev300l-pwm0" },
	{ .compatible = "anyka,ak3918ev300l-pwm1" },
	{ .compatible = "anyka,ak3918ev300l-pwm2" },
	{ .compatible = "anyka,ak3918ev300l-pwm3" },
	{ .compatible = "anyka,ak3918ev300l-pwm4" },
	{ .compatible = "anyka,km01a-pwm0" },
	{ .compatible = "anyka,km01a-pwm1" },
	{ .compatible = "anyka,km01a-pwm2" },
	{ .compatible = "anyka,km01a-pwm3" },
	{ .compatible = "anyka,km01a-pwm4" },
	{ .compatible = "anyka,ak3918av130-pwm0" },
	{ .compatible = "anyka,ak3918av130-pwm1" },
	{ .compatible = "anyka,ak3918av130-pwm2" },
	{ .compatible = "anyka,ak3918av130-pwm3" },
	{ .compatible = "anyka,ak3918av130-pwm4" },
	{ }
};
MODULE_DEVICE_TABLE(of, ak_pwm_of_ids);

struct platform_driver ak_pwm_driver = {
	.probe = ak_pwm_probe,
	.remove = ak_pwm_remove,
	.driver = {
		.name = "ak-pwm",
		.owner = THIS_MODULE,
		.of_match_table = ak_pwm_of_ids,
	},
};

module_param(pwm_isp, uint, 0444);
MODULE_AUTHOR("Anyka Microelectronic Ltd.");
MODULE_DESCRIPTION("Anyka PWM driver");
MODULE_LICENSE("GPL");
MODULE_VERSION("2.0.01");
