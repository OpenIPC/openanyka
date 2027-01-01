// SPDX-License-Identifier: GPL-2.0
/*
 * ak_gpio_keys for the Anyka AK3918AV130, Linux 4.4.
 * Reconstructed from the machine code of the vendor's ak_gpio_keys.ko, which is
 * published without its source.
 */
#include <linux/bitmap.h>
#include <linux/bitops.h>
#include <linux/bug.h>
#include <linux/device.h>
#include <linux/errno.h>
#include <linux/gpio.h>
#include <linux/gpio_keys.h>
#include <linux/input.h>
#include <linux/interrupt.h>
#include <linux/irqflags.h>
#include <linux/jiffies.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/mutex.h>
#include <linux/of.h>
#include <linux/of_gpio.h>
#include <linux/of_irq.h>
#include <linux/platform_device.h>
#include <linux/pm.h>
#include <linux/pm_wakeup.h>
#include <linux/slab.h>
#include <linux/string.h>
#include <linux/sysfs.h>
#include <linux/timer.h>
#include <linux/types.h>
#include <linux/workqueue.h>
#include <linux/module.h>
#include <linux/moduleparam.h>

/* Driver tables recovered from stock data and relocation entries. */

extern struct attribute_group gpio_keys_attr_group;
extern struct platform_driver gpio_keys_platform_driver;

int gpio_keys_open(struct input_dev *input);
void gpio_keys_close(struct input_dev *input);
int ak_gpio_keys_remove(struct platform_device *pdev);
ssize_t gpio_keys_show_keyinfo(struct device *dev, struct device_attribute *attr, char *buf);
void gpio_keys_quiesce_key(void *data);
int gpio_keys_attr_store_helper(void *data, const char *buf, unsigned int type);
ssize_t gpio_keys_store_disabled_switches(struct device *dev, struct device_attribute *attr, const char *buf, size_t count);
ssize_t gpio_keys_store_disabled_keys(struct device *dev, struct device_attribute *attr, const char *buf, size_t count);
int gpio_keys_attr_show_helper(void *data, char *buf, unsigned int type, int only_disabled);
ssize_t gpio_keys_show_disabled_switches(struct device *dev, struct device_attribute *attr, char *buf);
ssize_t gpio_keys_show_disabled_keys(struct device *dev, struct device_attribute *attr, char *buf);
ssize_t gpio_keys_show_switches(struct device *dev, struct device_attribute *attr, char *buf);
ssize_t gpio_keys_show_keys(struct device *dev, struct device_attribute *attr, char *buf);
void gpio_keys_irq_timer(unsigned long data);
irqreturn_t gpio_keys_irq_isr(int irq, void *dev_id);
irqreturn_t gpio_keys_gpio_isr(int irq, void *data);
void gpio_keys_gpio_work_func(struct work_struct *work);
int ak_gpio_keys_probe(struct platform_device *pdev);
int init_module(void);
void cleanup_module(void);

int gpio_keys_open(struct input_dev *input)
{
	int (*open)(void *);
	void *driver_data;

	driver_data = input_get_drvdata(input);
	open = *(int (**)(void *))((char *)*(void **)driver_data + 0x10);
	if (!open)
		return 0;
	return open(input->dev.parent);
}

void gpio_keys_close(struct input_dev *input)
{
	void (*close)(void *);
	void *driver_data;

	driver_data = input_get_drvdata(input);
	close = *(void (**)(void *))((char *)*(void **)driver_data + 0x14);
	if (close)
		close(input->dev.parent);
}

int ak_gpio_keys_remove(struct platform_device *pdev)
{
	sysfs_remove_group(&pdev->dev.kobj, &gpio_keys_attr_group);
	device_init_wakeup(&pdev->dev, false);
	return 0;
}

ssize_t gpio_keys_show_keyinfo(struct device *dev, struct device_attribute *attr, char *buf)
{
	char *data = dev_get_drvdata(dev);
	const struct gpio_keys_platform_data *pdata = *(void **)data;
	int i, len = 0;

	for (i = 0; i < pdata->nbuttons; i++) {
		const struct gpio_keys_button *button = &pdata->buttons[i];
		len += sprintf(buf + len, "gpio_num:%d  debounce-interval:%dms                          report_code:%d  irq_num:%u\n",
			       button->gpio, button->debounce_interval, button->code,
			       *(unsigned int *)(data + 0x78 + i * 0x68));
	}
	buf[len] = '\0';
	return strlen(buf);
}

void gpio_keys_quiesce_key(void *data)
{
	int *key = data;

	if (*(unsigned int *)(*key + 4) < 0x200)
		cancel_delayed_work_sync((struct delayed_work *)((char *)key + 0x28));
	else
		del_timer((struct timer_list *)((char *)key + 8));
}

int gpio_keys_attr_store_helper(void *data, const char *buf, unsigned int type)
{
	char *base = data;
	const struct gpio_keys_platform_data *pdata = *(void **)base;
	unsigned long *bits;
	int n_events, count, i, ret;

	BUG_ON((type & ~4U) != EV_KEY);
	n_events = type == EV_KEY ? 0x300 : 0x10;
	bits = kcalloc(BITS_TO_LONGS(n_events), sizeof(*bits), GFP_KERNEL);
	if (!bits)
		return -ENOMEM;
	ret = bitmap_parselist(buf, bits, n_events);
	if (ret)
		goto out;
	count = pdata->nbuttons;
	if (count > 0) {
		for (i = 0; i != count; i++) {
			const struct gpio_keys_button *button = *(void **)(base + i * 0x68 + 0x18);
			int code = button->code;
			if (button->type == type &&
			    ((bits[code / 32] >> (code & 31)) & 1) &&
			    !button->can_disable)
				break;
		}
		/* Stock returns -EINVAL even when every button passes validation. */
		ret = -EINVAL;
		goto out;
	}
	if (count == 0) {
		ret = -EINVAL;
		goto out;
	}
	mutex_lock((struct mutex *)(base + 8));
	for (i = 0; i < pdata->nbuttons; i++) {
		char *entry = base + i * 0x68;
		const struct gpio_keys_button *button = *(void **)(entry + 0x18);
		int code = button->code;
		bool *disabled = (bool *)(entry + 0x7c);
		unsigned int irq = *(unsigned int *)(entry + 0x78);
		if (button->type != type)
			continue;
		if ((bits[code / 32] >> (code & 31)) & 1) {
			if (!*disabled) {
				disable_irq(irq);
				if ((unsigned int)button->gpio > 0x1ff)
					del_timer((struct timer_list *)(entry + 0x20));
				else
					cancel_delayed_work_sync((struct delayed_work *)(entry + 0x40));
				*disabled = true;
			}
		} else if (*disabled) {
			enable_irq(irq);
			*disabled = false;
		}
	}
	mutex_unlock((struct mutex *)(base + 8));
out:
	kfree(bits);
	return ret;
}

ssize_t gpio_keys_store_disabled_switches(struct device *dev,
					  struct device_attribute *attr,
					  const char *buf, size_t count)
{
	int ret = gpio_keys_attr_store_helper(dev->driver_data, buf, 5);

	return ret == 0 ? count : ret;
}

ssize_t gpio_keys_store_disabled_keys(struct device *dev,
				      struct device_attribute *attr,
				      const char *buf, size_t count)
{
	int ret = gpio_keys_attr_store_helper(dev->driver_data, buf, 1);

	return ret == 0 ? count : ret;
}

int gpio_keys_attr_show_helper(void *data, char *buf, unsigned int type, int only_disabled)
{
	char *base = data;
	const struct gpio_keys_platform_data *pdata = *(void **)base;
	unsigned long *bits;
	int n_events, i, len;

	BUG_ON((type & ~4U) != EV_KEY);
	n_events = type == EV_KEY ? 0x300 : 0x10;
	bits = kcalloc(BITS_TO_LONGS(n_events), sizeof(*bits), GFP_KERNEL);
	if (!bits)
		return -ENOMEM;
	for (i = 0; i < pdata->nbuttons; i++) {
		char *entry = base + i * 0x68;
		const struct gpio_keys_button *button = *(void **)(entry + 0x18);
		if (button->type == type && (!only_disabled || *(bool *)(entry + 0x7c))) {
			int code = button->code;
			bits[code / 32] |= 1U << (code % 32);
		}
	}
	len = scnprintf(buf, 0xfff, "%*pbl", n_events, bits);
	buf[len++] = '\n';
	buf[len] = '\0';
	kfree(bits);
	return len;
}

ssize_t gpio_keys_show_disabled_switches(struct device *dev,
					 struct device_attribute *attr,
					 char *buf)
{
	return gpio_keys_attr_show_helper(dev->driver_data, buf, 5, 1);
}

ssize_t gpio_keys_show_disabled_keys(struct device *dev,
				     struct device_attribute *attr,
				     char *buf)
{
	return gpio_keys_attr_show_helper(dev->driver_data, buf, 1, 1);
}

ssize_t gpio_keys_show_switches(struct device *dev,
				struct device_attribute *attr, char *buf)
{
	return gpio_keys_attr_show_helper(dev->driver_data, buf, 5, 0);
}

ssize_t gpio_keys_show_keys(struct device *dev,
			    struct device_attribute *attr, char *buf)
{
	return gpio_keys_attr_show_helper(dev->driver_data, buf, 1, 0);
}

void gpio_keys_irq_timer(unsigned long data)
{
	char *key = (char *)data;
	struct input_dev *input = *(struct input_dev **)(key + 4);
	void *driver_data = input_get_drvdata(input);
	unsigned long flags;

	local_irq_save(flags);
	if (key[0x65]) {
		input_event(input, EV_KEY, **(unsigned int **)key,
			    *(int *)((char *)driver_data + 0x14));
		input_event(input, EV_SYN, SYN_REPORT, 0);
		key[0x65] = 0;
	}
	local_irq_restore(flags);
}

irqreturn_t gpio_keys_irq_isr(int irq, void *dev_id)
{
	char *data = dev_id;
	unsigned int *button = *(unsigned int **)data;
	struct input_dev *input = *(struct input_dev **)(data + 4);
	char *drvdata = input_get_drvdata(input);
	unsigned long flags;
	unsigned int delay;

	BUG_ON(*(unsigned int *)(data + 0x60) != irq);
	local_irq_save(flags);
	if (!*(bool *)(data + 0x65)) {
		input_event(input, EV_KEY, *button, !*(int *)(drvdata + 0x14));
		input_sync(input);
		delay = *(unsigned int *)(data + 0x24);
		if (!delay) {
			input_event(input, EV_KEY, *button, *(int *)(drvdata + 0x14));
			input_sync(input);
			goto out;
		}
		*(bool *)(data + 0x65) = true;
	} else {
		delay = *(unsigned int *)(data + 0x24);
	}
	if (delay)
		mod_timer((struct timer_list *)(data + 8), jiffies + msecs_to_jiffies(delay));
out:
	local_irq_restore(flags);
	return IRQ_HANDLED;
}

irqreturn_t gpio_keys_gpio_isr(int irq, void *data)
{
	char *key = data;
	unsigned long delay;

	if (*(int *)(key + 0x60) != irq)
		BUG();
	delay = msecs_to_jiffies(*(unsigned int *)(key + 0x5c));
	mod_delayed_work_on(1, system_wq,
			    (struct delayed_work *)(key + 0x28), delay);
	return IRQ_HANDLED;
}

void gpio_keys_gpio_work_func(struct work_struct *work)
{
	char *data = (char *)work - 0x28;
	const struct gpio_keys_button *button = *(void **)data;
	struct input_dev *input = *(void **)(data + 4);
	char *drvdata = input_get_drvdata(input);
	unsigned int type = button->type ?: EV_KEY;
	unsigned int state;
	int value = gpio_get_value(button->gpio);

	if (value < 0) {
		dev_err(input->dev.parent, "failed to get gpio state\n");
		return;
	}
	if (type == EV_ABS) {
		if (value)
			input_event(input, EV_ABS, button->code, button->value);
	} else {
		state = button->active_low ^ !!value;
		pr_debug("%s: event code %d val %d report %d\n",
			 "gpio_keys_gpio_report_event", button->code, state,
			 *(unsigned int *)(drvdata + 0x14) == state);
		input_event(input, type, button->code,
			    *(unsigned int *)(drvdata + 0x14) == state);
	}
	input_sync(input);
}

int ak_gpio_keys_probe(struct platform_device *pdev)
{
	struct device *dev = &pdev->dev;
	struct gpio_keys_platform_data *pdata = dev_get_platdata(dev);
	struct gpio_keys_button *button;
	struct device_node *node, *child;
	struct input_dev *input;
	char *ddata, *key;
	unsigned int *pressed_input;
	unsigned int *irq;
	unsigned long irqflags;
	irq_handler_t handler;
	const char *desc;
	enum of_gpio_flags flags;
	bool wakeup = false;
	bool state;
	int error, i, nbuttons, value;
	/* The mutex_init expansion uses a zero-sized lockdep key in this build. */
	static struct lock_class_key gpio_keys_lock_key;

	if (!pdata) {
		/* stock: ak_mi_platform_device_get_dev_of_node() */
		node = dev->of_node;
		if (!node)
			return -ENODEV;

		nbuttons = 0;
		for_each_child_of_node(node, child)
			nbuttons++;
		if (!nbuttons)
			return -ENODEV;

		pdata = devm_kzalloc(dev, sizeof(*pdata) +
				     nbuttons * sizeof(*button), GFP_KERNEL);
		if (!pdata)
			return -ENOMEM;

		pdata->buttons = (struct gpio_keys_button *)(pdata + 1);
		pdata->nbuttons = nbuttons;
		pdata->rep = !!of_get_property(node, "autorepeat", NULL);

		button = pdata->buttons;
		for_each_child_of_node(node, child) {
			button->gpio = of_get_named_gpio_flags(child, "gpios", 0,
							       &flags);
			if (button->gpio < 0) {
				if (button->gpio != -ENOENT) {
					if (button->gpio != -EPROBE_DEFER)
						dev_err(dev,
							"Failed to get gpio flags, error: %d\n",
							button->gpio);
					/* Stock error paths leave the child reference held. */
					return button->gpio;
				}
			} else {
				button->active_low = !!(flags & OF_GPIO_ACTIVE_LOW);
			}

			button->irq = irq_of_parse_and_map(child, 0);
			if (!gpio_is_valid(button->gpio) && !button->irq) {
				dev_err(dev, "Found button without gpios or irqs\n");
				return -EINVAL;
			}
			if (of_property_read_u32(child, "linux,code", &button->code)) {
				dev_err(dev, "Button without keycode: 0x%x\n",
					button->gpio);
				return -EINVAL;
			}
			button->desc = child->name;
			if (of_property_read_u32(child, "linux,input-type", &button->type))
				button->type = EV_KEY;
			button->wakeup = of_property_read_bool(child, "wakeup-source") ||
					 of_property_read_bool(child, "gpio-key,wakeup");
			button->can_disable = !!of_get_property(child, "linux,can-disable", NULL);
			if (of_property_read_u32(child, "debounce-interval",
						 (u32 *)&button->debounce_interval))
				button->debounce_interval = 5;
			button++;
		}
		if (!pdata->nbuttons)
			return -EINVAL;
	}

	ddata = devm_kzalloc(dev, 0x18 + pdata->nbuttons * 0x68, GFP_KERNEL);
	if (!ddata) {
		dev_err(dev, "failed to allocate state\n");
		return -ENOMEM;
	}
	input = devm_input_allocate_device(dev);
	if (!input) {
		dev_err(dev, "failed to allocate input device\n");
		return -ENOMEM;
	}

	/* stock: ak_mi_platform_device_get_dev_of_node() */
	node = dev->of_node;
	if (!node)
		return -ENODEV;
	pressed_input = (unsigned int *)(ddata + 0x14);
	if (of_property_read_u32(node, "pressed-input", pressed_input))
		*pressed_input = 1;
	else
		*pressed_input = !!*pressed_input;

	*(struct gpio_keys_platform_data **)ddata = pdata;
	*(struct input_dev **)(ddata + 4) = input;
	__mutex_init((struct mutex *)(ddata + 8), "&ddata->disable_lock",
		     &gpio_keys_lock_key);
	platform_set_drvdata(pdev, ddata);
	input_set_drvdata(input, ddata);
	input->name = pdata->name ?: pdev->name;
	input->phys = "gpio-keys/input0";
	input->dev.parent = dev;
	input->open = gpio_keys_open;
	input->close = gpio_keys_close;
	input->id.bustype = BUS_HOST;
	input->id.vendor = 1;
	input->id.product = 1;
	input->id.version = 0x100;
	if (pdata->rep)
		__set_bit(EV_REP, input->evbit);

	for (i = 0; i < pdata->nbuttons; i++) {
		button = &pdata->buttons[i];
		key = ddata + 0x18 + i * 0x68;
		desc = button->desc ?: "gpio_keys";
		*(struct gpio_keys_button **)key = button;
		*(struct input_dev **)(key + 4) = input;
		irq = (unsigned int *)(key + 0x60);

		if (gpio_is_valid(button->gpio)) {
			error = devm_gpio_request_one(dev, button->gpio, GPIOF_IN, desc);
			if (error < 0) {
				dev_err(dev, "Failed to request GPIO %d, error %d\n",
					button->gpio, error);
				return error;
			}
			if (button->debounce_interval) {
				error = gpio_set_debounce(button->gpio,
							  button->debounce_interval * 1000);
				if (error < 0)
					*(unsigned int *)(key + 0x5c) = button->debounce_interval;
			}
			if (button->irq) {
				*irq = button->irq;
			} else {
				error = gpio_to_irq(button->gpio);
				if (error < 0) {
					dev_err(dev, "Unable to get irq number for GPIO %d, error %d\n",
						button->gpio, error);
					return error;
				}
				*irq = error;
			}
			INIT_DELAYED_WORK((struct delayed_work *)(key + 0x28),
					  gpio_keys_gpio_work_func);
			irqflags = IRQF_TRIGGER_RISING | IRQF_TRIGGER_FALLING;
			handler = gpio_keys_gpio_isr;
		} else {
			if (!button->irq) {
				dev_err(dev, "No IRQ specified\n");
				return -EINVAL;
			}
			*irq = button->irq;
			if (button->type && button->type != EV_KEY) {
				dev_err(dev, "Only EV_KEY allowed for IRQ buttons.\n");
				return -EINVAL;
			}
			*(unsigned int *)(key + 0x24) = button->debounce_interval;
			setup_timer((struct timer_list *)(key + 8), gpio_keys_irq_timer,
				    (unsigned long)key);
			irqflags = 0;
			handler = gpio_keys_irq_isr;
		}

		input_set_capability(input, button->type ?: EV_KEY, button->code);
		set_bit(button->code, input->key);
		error = devm_add_action(dev, gpio_keys_quiesce_key, key);
		if (error) {
			dev_err(dev, "failed to register quiesce action, error: %d\n", error);
			return error;
		}
		error = devm_request_any_context_irq(dev, *irq, handler, irqflags, desc, key);
		if (error < 0) {
			dev_err(dev, "Unable to claim irq %d; error %d\n", *irq, error);
			return error;
		}
		if (button->wakeup)
			wakeup = true;
	}

	error = sysfs_create_group(&dev->kobj, &gpio_keys_attr_group);
	if (error) {
		dev_err(dev, "Unable to export keys/switches, error: %d\n", error);
		return error;
	}
	error = input_register_device(input);
	if (error) {
		dev_err(dev, "Unable to register input device, error: %d\n", error);
		sysfs_remove_group(&dev->kobj, &gpio_keys_attr_group);
		return error;
	}

	for (i = 0; i < pdata->nbuttons; i++) {
		key = ddata + 0x18 + i * 0x68;
		button = *(struct gpio_keys_button **)key;
		if (button->type != EV_KEY)
			continue;

		input = *(struct input_dev **)(key + 4);
		pressed_input = (unsigned int *)((char *)input_get_drvdata(input) + 0x14);
		/* Stock also attempts to read the GPIO of an IRQ-only EV_KEY. */
		value = gpio_get_value(button->gpio);
		if (value < 0) {
			dev_err(input->dev.parent, "failed to get gpio state\n");
			continue;
		}
		state = button->active_low ? !value : !!value;
		pr_debug("%s: GPIO#%d: state %d value %d(active_low %d)\n",
			 "gpio_keys_report_event_init", button->gpio, value,
			 state, button->active_low);
		input_event(input, EV_KEY, button->code, *pressed_input == state);
		input_sync(input);
	}
	device_init_wakeup(dev, wakeup);
	return 0;
}

int init_module(void)
{
	return __platform_driver_register(&gpio_keys_platform_driver, THIS_MODULE);
}

void cleanup_module(void)
{
	platform_driver_unregister(&gpio_keys_platform_driver);
}

static struct device_attribute dev_attr_keyinfo =
	__ATTR(keyinfo, 0644, gpio_keys_show_keyinfo, NULL);
static struct device_attribute dev_attr_disabled_switches =
	__ATTR(disabled_switches, 0644, gpio_keys_show_disabled_switches,
	       gpio_keys_store_disabled_switches);
static struct device_attribute dev_attr_disabled_keys =
	__ATTR(disabled_keys, 0644, gpio_keys_show_disabled_keys,
	       gpio_keys_store_disabled_keys);
static struct device_attribute dev_attr_switches =
	__ATTR(switches, 0444, gpio_keys_show_switches, NULL);
static struct device_attribute dev_attr_keys =
	__ATTR(keys, 0444, gpio_keys_show_keys, NULL);
static struct attribute *ak_gpio_keys_attrs[] = {
	&dev_attr_keys.attr,
	&dev_attr_switches.attr,
	&dev_attr_disabled_keys.attr,
	&dev_attr_disabled_switches.attr,
	&dev_attr_keyinfo.attr,
	NULL,
};
struct attribute_group gpio_keys_attr_group = {
	.attrs = ak_gpio_keys_attrs,
};

static const struct dev_pm_ops ak_gpio_keys_pm_ops = { };

struct of_device_id ak_gpio_keys_of_match[] = {
	{ .compatible = "anyka,ak37d-gpiokeys" },
	{ .compatible = "anyka,ak39ev330-gpiokeys" },
	{ .compatible = "anyka,ak37e-gpiokeys" },
	{ .compatible = "anyka,ak3918av100-gpiokeys" },
	{ .compatible = "anyka,ak3918av130-gpiokeys" },
	{ .compatible = "anyka,ak3918ev300l-gpiokeys" },
	{ .compatible = "anyka,km01a-gpiokeys" },
	{ }
};
MODULE_DEVICE_TABLE(of, ak_gpio_keys_of_match);

struct platform_driver gpio_keys_platform_driver = {
	.probe = ak_gpio_keys_probe,
	.remove = ak_gpio_keys_remove,
	.driver = {
		.name = "akgpio-keys",
		.owner = THIS_MODULE,
		.of_match_table = ak_gpio_keys_of_match,
		.pm = &ak_gpio_keys_pm_ops,
	},
};
MODULE_AUTHOR("Anyka Microelectronic");
MODULE_DESCRIPTION("Anyka Keyboard driver for GPIOs");
MODULE_LICENSE("GPL");
MODULE_VERSION("2.0.01");
