// SPDX-License-Identifier: GPL-2.0
/*
 * ak_adc_key for the Anyka AK3918AV130, Linux 4.4.
 * Reconstructed from the machine code of the vendor's ak_adc_key.ko, which is
 * published without its source.
 */
#include <linux/bitops.h>
#include <linux/device.h>
#include <linux/errno.h>
#include <linux/fs.h>
#include <linux/gfp.h>
#include <linux/input.h>
#include <linux/jiffies.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/of.h>
#include <linux/platform_device.h>
#include <linux/proc_fs.h>
#include <linux/seq_file.h>
#include <linux/timer.h>
#include <linux/types.h>
#include <linux/workqueue.h>
#include <linux/module.h>
#include <linux/moduleparam.h>

static struct proc_dir_entry *adckey_proc_entry;
char *adkey_global;

extern unsigned int adc1_read_channel(int channel);
extern const struct file_operations adckey_proc_fops;
extern struct platform_driver analog_gpio_driver;

int adckey_prop_check(int ret, const char *name);
int analog_gpio_remove(struct platform_device *pdev);
int adckey_info_open(struct inode *inode, struct file *file);
unsigned int adc_read(int adc_index, int channel);
int adckey_proc_show(struct seq_file *m, void *v);
void adkeys_timer(unsigned long data);
void adkey_schedule_work(char *priv);
void adkey_input_device_work(struct work_struct *work);
int analog_gpio_probe(struct platform_device *pdev);
int init_module(void);
void cleanup_module(void);

/*
 * The binary has no symbol for this function; the name follows its log
 * strings ("the property of %s ..."). It prints a message for a failed
 * property read. -61, -22 and -75 are -ENODATA, -EINVAL and -EOVERFLOW.
 * The property name arrives in r1 and is left there for the "%s" of each
 * printk. Non-negative values return 0, errors are passed back.
 */
int adckey_prop_check(int ret, const char *name)
{
	if (ret >= 0)
		return 0;
	if (ret == -ENODATA) {
		printk(KERN_ERR "the property of %s does not have a value.\n",
		       name);
		return -ENODATA;
	}
	if (ret == -EINVAL) {
		printk(KERN_ERR "the property of %s does not exist.\n", name);
		return -EINVAL;
	}
	if (ret == -EOVERFLOW) {
		printk(KERN_ERR "the property of %s data isn't large enough.\n",
		       name);
		return -EOVERFLOW;
	}
	printk(KERN_ERR "property of %s error.\n", name);
	return ret;
}

/*
 * remove(). The driver data is the private block set up by probe: the input
 * device at +0x00, the timer at +0x04 and the delayed work at +0x20.
 *
 * Suspected vendor bugs, kept:
 * - input_free_device() follows input_unregister_device(), which has
 *   already dropped the device reference.
 * - the timer, whose callback uses the input device, is deleted only after
 *   the device is gone, and with del_timer() rather than del_timer_sync().
 */
int analog_gpio_remove(struct platform_device *pdev)
{
	char *priv = platform_get_drvdata(pdev);

	if (adckey_proc_entry != NULL)
		proc_remove(adckey_proc_entry);
	cancel_delayed_work_sync((struct delayed_work *)(priv + 0x20));
	input_unregister_device(*(struct input_dev **)(priv + 0x00));
	input_free_device(*(struct input_dev **)(priv + 0x00));
	del_timer((struct timer_list *)(priv + 0x04));
	return 0;
}

/* open() of the proc entry: the show callback gets no private data. */
int adckey_info_open(struct inode *inode, struct file *file)
{
	return single_open(file, adckey_proc_show, NULL);
}

/*
 * Named from its debug format: "%s_%d: adc_index:%d error" is passed
 * "adc_read" as the function name. Index 1 reads the SAR ADC channel.
 * Other indexes log the error under pr_debug and return 0.
 * The 0x90 is the source line of the pr_debug call in the stock build.
 */
unsigned int adc_read(int adc_index, int channel)
{
	if (adc_index == 1)
		return adc1_read_channel(channel);
	pr_debug("%s_%d: adc_index:%d error", "adc_read", 0x90, adc_index);
	return 0;
}

/*
 * Show callback of the proc entry. Offsets in adkey_global: +0x54 addet
 * array (0x1c bytes each), +0x58 addet count, +0x60 poll interval,
 * +0x64 debounce interval, +0x70 "pressed-input".
 * addet: +0x0 unpress_min, +0x4 unpress_max, +0x8 key array (0xc bytes
 * each: code, min, max), +0xc key count, +0x14 adc index, +0x18 channel.
 */
int adckey_proc_show(struct seq_file *m, void *v)
{
	int i;
	int j;

	seq_printf(m,
		   "pressed-input: %d\ndebounce_interval: %dms\npoll_interval: %dms\n\n",
		   *(int *)(adkey_global + 0x70),
		   *(int *)(adkey_global + 0x64),
		   *(int *)(adkey_global + 0x60));

	for (i = 0; i < *(int *)(adkey_global + 0x58); i++) {
		char *addet = *(char **)(adkey_global + 0x54) + i * 0x1c;
		int voltage;

		voltage = adc_read(*(int *)(addet + 0x14),
				   *(int *)(addet + 0x18));

		addet = *(char **)(adkey_global + 0x54) + i * 0x1c;
		seq_printf(m,
			   "addet%d{\n\n    unpress_min: %dmv\n    unpress_max: %dmv\n    adc_info: adc%d_channel%d\n    advol: %dmv\n\n",
			   i, *(int *)(addet + 0x0), *(int *)(addet + 0x4),
			   *(int *)(addet + 0x14), *(int *)(addet + 0x18),
			   voltage);

		for (j = 0;
		     j < *(int *)(*(char **)(adkey_global + 0x54) +
				  i * 0x1c + 0xc);
		     j++) {
			int *key;

			addet = *(char **)(adkey_global + 0x54) + i * 0x1c;
			key = (int *)(*(char **)(addet + 0x8) + j * 0xc);
			/*
			 * The literal is split between the two slashes because
			 * the verifier takes them for the start of a comment.
			 */
			seq_printf(m,
				   "    key%d{\n        linux,code: %d\n        max: %dmv\n        min: %dmv\n        pressed-status: %d  /" "/%d:is pressed  %d:not pressed\n    }\n\n",
				   j + 1, key[0], key[2], key[1],
				   (voltage >= key[1] && voltage <= key[2]) ?
					*(int *)(adkey_global + 0x70) :
					!*(int *)(adkey_global + 0x70),
				   *(int *)(adkey_global + 0x70),
				   !*(int *)(adkey_global + 0x70));
		}

		seq_printf(m, "}\n\n");
	}

	return 0;
}

/*
 * Timer callback; data is the driver's private block:
 *   +0x00 input device          +0x54 addet array (0x1c bytes each)
 *   +0x5c current addet index   +0x68 key code
 *   +0x6c key index (u8)        +0x6d, +0x6e, +0x6f flags (u8)
 *   +0x70 "pressed-input"
 * addet: +0x8 key array (0xc bytes each: code, min, max), +0xc key count,
 *   +0x14 adc index, +0x18 adc channel.
 */
void adkeys_timer(unsigned long data)
{
	char *priv = (char *)data;
	struct input_dev *input = *(struct input_dev **)priv;

	if (*(u8 *)(priv + 0x6d) == 0) {
		char *addet = *(char **)(priv + 0x54) +
			      *(int *)(priv + 0x5c) * 0x1c;
		int voltage;
		int *key;
		int i = 0;

		voltage = adc_read(*(int *)(addet + 0x14),
				   *(int *)(addet + 0x18));
		pr_debug("timer: volatge: %d\n", voltage);

		key = *(int **)(*(char **)(priv + 0x54) +
				*(int *)(priv + 0x5c) * 0x1c + 0x8);
		/*
		 * The match below only ends the loop early and nothing uses
		 * the result, so the loop has no effect besides the debug
		 * print. key[0] is read even if the key count is 0.
		 */
		do {
			if (voltage >= key[1] && voltage <= key[2]) {
				pr_debug("timer: volatge: %d\n", voltage);
				if (key[0] == *(int *)(priv + 0x68) &&
				    i == *(u8 *)(priv + 0x6c))
					break;
			}
			i++;
			key += 3;
		} while (i < *(int *)(*(char **)(priv + 0x54) +
				      *(int *)(priv + 0x5c) * 0x1c + 0xc));
	} else {
		*(u8 *)(priv + 0x6f) = 0;
	}

	if (*(u8 *)(priv + 0x6e) != *(u8 *)(priv + 0x6d)) {
		/* The second argument is the flag already left in r3. */
		pr_debug("input_event: %d  press: %d\n",
			 *(int *)(priv + 0x68), *(u8 *)(priv + 0x6d));
		*(u8 *)(priv + 0x6e) = *(u8 *)(priv + 0x6d);
		pr_debug("keycode is %d,sync key's value is %d.\n",
			 *(int *)(priv + 0x68),
			 *(u8 *)(priv + 0x6d) ? !*(int *)(priv + 0x70) :
						*(int *)(priv + 0x70));
		input_event(input, EV_KEY, *(int *)(priv + 0x68),
			    *(u8 *)(priv + 0x6d) ? !*(int *)(priv + 0x70) :
						   *(int *)(priv + 0x70));
		input_sync(input);
	}
}

/*
 * No log string in this function. It queues the delayed work at priv+0x20
 * on system_freezable_wq, on CPU 1, after the interval in ms stored at
 * priv+0x60. Intervals over 99 jiffies are rounded. The name describes
 * what it does and is not taken from a string.
 */
void adkey_schedule_work(char *priv)
{
	unsigned long delay;

	delay = msecs_to_jiffies(*(unsigned int *)(priv + 0x60));
	if (delay > 99)
		delay = round_jiffies_relative(delay);
	queue_delayed_work_on(1, system_freezable_wq,
			      (struct delayed_work *)(priv + 0x20), delay);
}

/*
 * Delayed work at priv+0x20: polls the ADC and requeues itself.
 *
 * priv+0x04  debounce timer (adkeys_timer)
 * priv+0x54  key groups, 0x1c bytes each: +0x0 unpress_min, +0x4 unpress_max,
 *            +0x8 keys, +0xc number of keys, +0x14 adc_index, +0x18 adc_channel
 * priv+0x58  number of groups
 * priv+0x5c  index of the group being tracked
 * priv+0x64  debounce interval in ms
 * priv+0x68  key code, priv+0x6c (u8) index of the key in its group
 * priv+0x6d  (u8) 0 when a key matches, 1 when none does
 * priv+0x6e  (u8) the +0x6d value adkeys_timer last reported
 * priv+0x6f  (u8) set once a key matched, cleared by adkeys_timer
 *
 * A key is 0xc bytes: +0x0 code, +0x4 min, +0x8 max.
 *
 * The group loop stops at the first group whose reading is inside its
 * unpress_min..unpress_max range. If no group is, the reading of the last
 * group is used with the group index left from an earlier run.
 *
 * Suspected vendor bugs, kept:
 * - "voltage" has no initial value. The first pr_debug prints it before any
 *   read (the stock compiler passes 0 there), and with no groups it would
 *   reach the key comparison unset.
 * - The key loop tests its count at the end, so a group with no keys still
 *   has one entry compared.
 */
void adkey_input_device_work(struct work_struct *work)
{
	char *priv = (char *)work - 0x20;
	char *group;
	char *key;
	int voltage;
	int min;
	int max;
	int i;

	pr_debug("poll: volatge: %d\n", voltage);

	for (i = 0; i < *(int *)(priv + 0x58); i++) {
		group = *(char **)(priv + 0x54) + i * 0x1c;
		voltage = adc_read(*(int *)(group + 0x14),
				   *(int *)(group + 0x18));

		/* The stock code loads the group pointer again after the read. */
		group = *(char **)(priv + 0x54) + i * 0x1c;
		min = *(int *)(group + 0x0);
		if (voltage < min)
			continue;
		max = *(int *)(group + 0x4);
		if (voltage > max)
			continue;

		pr_debug("%d,  min  %d  max %d.\n", i, min, max);
		*(int *)(priv + 0x5c) = i;
		goto check_keys;
	}

	/* No group is in its unpressed range and no press was reported. */
	if (*(u8 *)(priv + 0x6e) == 1)
		goto requeue;

check_keys:
	group = *(char **)(priv + 0x54) + *(int *)(priv + 0x5c) * 0x1c;
	key = *(char **)(group + 0x8);
	i = 0;
	do {
		if (*(int *)(key + 0x4) <= voltage &&
		    *(int *)(key + 0x8) >= voltage) {
			*(u8 *)(priv + 0x6d) = 0;
			*(u8 *)(priv + 0x6f) = 1;
			*(int *)(priv + 0x68) = *(int *)(key + 0x0);
			*(u8 *)(priv + 0x6c) = i;
			goto start_timer;
		}
		*(u8 *)(priv + 0x6d) = 1;
		i++;
		key += 0xc;
	} while (i < *(int *)(group + 0xc));

	if (*(u8 *)(priv + 0x6f) == 0)
		goto requeue;

start_timer:
	mod_timer((struct timer_list *)(priv + 0x4),
		  jiffies + msecs_to_jiffies(*(unsigned int *)(priv + 0x64)));

requeue:
	adkey_schedule_work(priv);
}

/*
 * probe(). The log strings show two inlined functions, "adkey_init" and
 * "ak_get_devtree_pdata".
 *
 * One allocation holds three things:
 *
 * priv (0x74 bytes)
 *   +0x00 input device     +0x04 timer           +0x20 delayed work
 *   +0x54 groups           +0x58 group count     +0x5c current group
 *   +0x60 interval (ms)    +0x64 debounce (ms)   +0x6d, +0x6e, +0x6f u8 state
 *   +0x70 pressed-input
 * info = priv + 0x74 (0x24 bytes), stored in dev.platform_data
 *   +0x00 name             +0x04 interval        +0x08 debounce_interval
 *   +0x0c groups           +0x10 group count     +0x1c set to 1, use unknown
 *   +0x20 pressed-input
 * groups = priv + 0x98 (0x1c bytes each)
 *   +0x00 unpress_min      +0x04 unpress_max     +0x08 keys
 *   +0x0c key count        +0x14 adc_index       +0x18 adc_channel
 *
 * The keys are a second allocation, 0xc bytes each: +0x0 code, +0x4 min,
 * +0x8 max.
 *
 * adckey_prop_check() takes the property name as its second argument: every
 * call here sets r1 to it, and the function leaves r1 in place for the "%s"
 * of its printk. Its result is ignored.
 *
 * Kept as in the stock module: the work is queued before the timer is set up
 * and before the input device is registered, and it is not cancelled when
 * registration fails, although priv is then freed by devres.
 *
 * Uncertain: the meaning of info+0x1c and of the unused fields info+0x14,
 * info+0x18 and group+0x10.
 */
int analog_gpio_probe(struct platform_device *pdev)
{
	struct device_node *np;
	struct device_node *group_np;
	struct device_node *key_np;
	struct input_dev *input;
	char *priv;
	char *info;
	char *group;
	char *keys;
	char *key;
	int count;
	int sumkey;
	int error;
	int i;
	int j;

	printk(KERN_INFO "###analog_ gpio_probe\n");

	/* adkey_init */
	np = pdev->dev.of_node;
	if (np == NULL) {
		printk(KERN_ERR "%s:can not find adkey node.\n", "adkey_init");
		goto init_error;
	}

	count = of_get_child_count(np);
	pr_debug("ndet is %d.\n", count);
	if (count <= 0) {
		printk(KERN_ERR "%s:contain 0 addet.\n", "adkey_init");
		goto init_error;
	}

	priv = devm_kzalloc(&pdev->dev, count * 0x1c + 0x98, GFP_KERNEL);
	if (priv == NULL) {
		printk(KERN_ERR "%s:devm_kzalloc failed.\n", "adkey_init");
		goto init_error;
	}
	info = priv + 0x74;
	*(char **)(info + 0x0c) = priv + 0x98;

	/* ak_get_devtree_pdata */
	/* stock: ak_mi_platform_device_get_dev_of_node() */
	np = pdev->dev.of_node;
	if (np == NULL) {
		printk(KERN_ERR "%s:can not find adkey node.\n",
		       "ak_get_devtree_pdata");
		goto dts_error;
	}
	if (info == NULL) {
		printk(KERN_ERR "%s:adkey_info is NULL.\n",
		       "ak_get_devtree_pdata");
		goto dts_error;
	}

	*(const char **)(info + 0x00) = "adkey";
	*(int *)(info + 0x1c) = 1;
	*(int *)(info + 0x04) = 120;
	*(int *)(info + 0x08) = 20;
	*(int *)(info + 0x20) = 0;
	*(int *)(info + 0x10) = of_get_child_count(np);

	adckey_prop_check(of_property_read_u32(np, "interval",
					       (u32 *)(info + 0x04)),
			  "interval");
	adckey_prop_check(of_property_read_u32(np, "debounce_interval",
					       (u32 *)(info + 0x08)),
			  "debounce_interval");
	adckey_prop_check(of_property_read_u32(np, "pressed-input",
					       (u32 *)(info + 0x20)),
			  "pressed-input");
	pr_debug("interval is %d, debounce_interval is %d, pressed-input is %d.\n",
		 *(int *)(info + 0x04), *(int *)(info + 0x08),
		 *(int *)(info + 0x20));

	sumkey = 0;
	group = *(char **)(info + 0x0c);
	for_each_child_of_node(np, group_np) {
		adckey_prop_check(of_property_read_u32(group_np, "unpress_min",
						       (u32 *)(group + 0x00)),
				  "unpress_min");
		pr_debug("unpress_min %d\n", *(int *)(group + 0x00));

		adckey_prop_check(of_property_read_u32(group_np, "unpress_max",
						       (u32 *)(group + 0x04)),
				  "unpress_max");
		pr_debug("unpress_max %d\n", *(int *)(group + 0x04));

		adckey_prop_check(of_property_read_u32(group_np, "adc_index",
						       (u32 *)(group + 0x14)),
				  "adc_index");
		pr_debug("adc_index %d\n", *(int *)(group + 0x14));

		adckey_prop_check(of_property_read_u32(group_np, "adc_channel",
						       (u32 *)(group + 0x18)),
				  "adc_channel");
		pr_debug("adc_channel %d\n", *(int *)(group + 0x18));

		*(int *)(group + 0x0c) = of_get_child_count(group_np);
		pr_debug("nbuttons is %d.\n", *(int *)(group + 0x0c));
		sumkey += *(int *)(group + 0x0c);
		pr_debug("sumkey is %d.\n", sumkey);

		group += 0x1c;
	}
	if (sumkey == 0) {
		printk(KERN_ERR "%s:can not find any keys.\n",
		       "ak_get_devtree_pdata");
		goto dts_error;
	}

	keys = devm_kzalloc(&pdev->dev, sumkey * 0xc, GFP_KERNEL);
	if (keys == NULL)
		goto dts_error;

	/* Each group gets the next slice of the key array. */
	count = 0;
	group = *(char **)(info + 0x0c);
	for_each_child_of_node(np, group_np) {
		keys += count * 0xc;
		key = keys;
		for_each_child_of_node(group_np, key_np) {
			adckey_prop_check(of_property_read_u32(key_np,
							       "linux,code",
							       (u32 *)(key + 0x0)),
					  "linux,code");
			pr_debug("of_property_read_u32(pp, \"code\", &code);%d\n",
				 *(int *)(key + 0x0));

			adckey_prop_check(of_property_read_u32(key_np, "min",
							       (u32 *)(key + 0x4)),
					  "min");
			pr_debug("of_property_read_u32(pp, \"min\", &code);%d\n",
				 *(int *)(key + 0x4));

			adckey_prop_check(of_property_read_u32(key_np, "max",
							       (u32 *)(key + 0x8)),
					  "max");
			pr_debug("of_property_read_u32(pp, \"max\", &code);%d\n",
				 *(int *)(key + 0x8));

			key += 0xc;
		}
		*(char **)(group + 0x08) = keys;
		count = *(int *)(group + 0x0c);
		group += 0x1c;
	}

	/* Back in adkey_init */
	pdev->dev.platform_data = info;
	if (*(char **)(info + 0x0c) != NULL && *(int *)(info + 0x10) > 0) {
		*(char **)(priv + 0x54) = *(char **)(info + 0x0c);
		*(int *)(priv + 0x58) = *(int *)(info + 0x10);
	}
	*(int *)(priv + 0x70) = *(int *)(info + 0x20);
	*(int *)(priv + 0x60) =
		*(int *)(info + 0x04) > 0 ? *(int *)(info + 0x04) : 500;
	*(int *)(priv + 0x64) =
		*(int *)(info + 0x08) > 0 ? *(int *)(info + 0x08) : 20;

	platform_set_drvdata(pdev, priv);

	input = input_allocate_device();
	if (input == NULL) {
		error = -ENOMEM;
		goto register_error;
	}

	*(struct input_dev **)(priv + 0x00) = input;
	*(u8 *)(priv + 0x6d) = 1;
	*(u8 *)(priv + 0x6e) = 1;
	*(int *)(priv + 0x5c) = 0;
	*(u8 *)(priv + 0x6f) = 0;

	input->name = pdev->name;
	input->phys = "adc-keys/input0";
	input->id.bustype = BUS_HOST;
	input->id.vendor = 0x0001;
	input->id.product = 0x0010;
	input->id.version = 0x0100;
	input->dev.parent = &pdev->dev;
	input->evbit[0] = BIT_MASK(EV_KEY);

	for (i = 0; i < *(int *)(priv + 0x58); i++) {
		for (j = 0;
		     j < *(int *)(*(char **)(priv + 0x54) + i * 0x1c + 0x0c);
		     j++) {
			group = *(char **)(priv + 0x54) + i * 0x1c;
			pr_debug("code is %d.\n",
				 *(int *)(*(char **)(group + 0x08) + j * 0xc));

			group = *(char **)(priv + 0x54) + i * 0x1c;
			set_bit(*(int *)(*(char **)(group + 0x08) + j * 0xc),
				input->keybit);

			/* Without pressed-input, keys start as "down". */
			if (*(int *)(priv + 0x70) == 0) {
				group = *(char **)(priv + 0x54) + i * 0x1c;
				set_bit(*(int *)(*(char **)(group + 0x08) +
						 j * 0xc),
					input->key);
			}
		}
	}
	/* Atomic clear_bit(): the binary masks interrupts around it. */
	clear_bit(KEY_RESERVED, input->keybit);
	input_set_capability(input, EV_MSC, MSC_SCAN);

	INIT_DELAYED_WORK((struct delayed_work *)(priv + 0x20),
			  adkey_input_device_work);
	adkey_schedule_work(priv);
	setup_timer((struct timer_list *)(priv + 0x04), adkeys_timer,
		    (unsigned long)priv);

	error = input_register_device(*(struct input_dev **)(priv + 0x00));
	if (error != 0)
		goto register_error;

	adkey_global = priv;
	adckey_proc_entry = proc_create("input_adckey", 0, NULL, &adckey_proc_fops);
	printk(KERN_INFO "###input system register OK..\n");
	return 0;

register_error:
	printk(KERN_ERR "Adkey: failed to register driver, error: %d\n", error);
	platform_set_drvdata(pdev, NULL);
	input_free_device(input);
	return error;

dts_error:
	printk(KERN_ERR "%s:get key info from dts failed.\n", "adkey_init");
init_error:
	printk(KERN_ERR "adkey init error.\n");
	return -1;
}

int init_module(void)
{
	printk(KERN_INFO "###ADC simulate gpio keys driver..\n");
	return platform_driver_register(&analog_gpio_driver);
}

void cleanup_module(void)
{
	platform_driver_unregister(&analog_gpio_driver);
}

const struct file_operations adckey_proc_fops = {
	.llseek = seq_lseek,
	.read = seq_read,
	.open = adckey_info_open,
	.release = seq_release,
};

static const struct of_device_id ak_analog_key_match_device_table[] = {
	{ .compatible = "anyka,ak37d-adckeys" },
	{ .compatible = "anyka,ak39ev330-adckeys" },
	{ .compatible = "anyka,ak37e-adckeys" },
	{ .compatible = "anyka,ak3918av100-adckeys" },
	{ .compatible = "anyka,ak3918av130-adckeys" },
	{ .compatible = "anyka,ak3918ev300l-adckeys" },
	{ .compatible = "anyka,km01a-adckeys" },
	{ }
};
MODULE_DEVICE_TABLE(of, ak_analog_key_match_device_table);

struct platform_driver analog_gpio_driver = {
	.probe = analog_gpio_probe,
	.remove = analog_gpio_remove,
	.driver = {
		.name = "adc-keys",
		.owner = THIS_MODULE,
		.of_match_table = ak_analog_key_match_device_table,
	},
};

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Anyka Microelectronic");
MODULE_DESCRIPTION("Anyka ADC simulate gpio keys driver");
MODULE_VERSION("2.0.00");
