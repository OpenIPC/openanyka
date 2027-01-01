// SPDX-License-Identifier: GPL-2.0
/*
 * ak_motor for the Anyka AK3918AV130, Linux 4.4.
 * Reconstructed from the machine code of the vendor's ak_motor.ko, which is
 * published without its source.
 */
#include <linux/cdev.h>
#include <linux/delay.h>
#include <linux/device.h>
#include <linux/err.h>
#include <linux/errno.h>
#include <linux/fs.h>
#include <linux/gpio.h>
#include <linux/gpio/consumer.h>
#include <linux/ioctl.h>
#include <linux/irqflags.h>
#include <linux/kdev_t.h>
#include <linux/kernel.h>
#include <linux/list.h>
#include <linux/lockdep.h>
#include <linux/mm.h>
#include <linux/module.h>
#include <linux/mutex.h>
#include <linux/of.h>
#include <linux/platform_device.h>
#include <linux/sched.h>
#include <linux/slab.h>
#include <linux/stat.h>
#include <linux/string.h>
#include <linux/sysfs.h>
#include <linux/types.h>
#include <linux/uaccess.h>
#include <linux/wait.h>
#include <linux/module.h>
#include <linux/moduleparam.h>

/* Commands and argument structs as in the vendor's ak_motor.h. */
#define AK_MOTOR_IOC_MAGIC	'm'
#define MOTOR_PARM		_IOW(AK_MOTOR_IOC_MAGIC, 0x00, int)
#define MOTOR_SPEED_STEP	_IOW(AK_MOTOR_IOC_MAGIC, 0x20, int)
#define MOTOR_SPEED_ANGLE	_IOW(AK_MOTOR_IOC_MAGIC, 0x21, int)
#define MOTOR_MOVE_LIMIT	_IOW(AK_MOTOR_IOC_MAGIC, 0x40, int)
#define MOTOR_MOVE_NOLIMIT	_IOW(AK_MOTOR_IOC_MAGIC, 0x41, int)
#define MOTOR_STOP		_IOW(AK_MOTOR_IOC_MAGIC, 0x42, int)
#define MOTOR_GET_STATUS	_IOW(AK_MOTOR_IOC_MAGIC, 0x43, int)
#define MOTOR_RESET		_IOW(AK_MOTOR_IOC_MAGIC, 0x60, int)
#define MOTOR_MIDDLE		_IOW(AK_MOTOR_IOC_MAGIC, 0x61, int)
#define MOTOR_CRUISE		_IOW(AK_MOTOR_IOC_MAGIC, 0x62, int)
#define MOTOR_BOUNDARY		_IOW(AK_MOTOR_IOC_MAGIC, 0x63, int)

enum motor_status {
	MOTOR_IS_STOP = 0,
	MOTOR_IS_RUNNING,
};
struct motor_parm {
	int pos;
	int speed_step;
	int steps_one_circle;
	int total_steps;
	int boundary_steps;
};
struct motor_message {
	enum motor_status status;
	int pos;
	int speed_step;
	int speed_angle;
	int steps_one_circle;
	int total_steps;
	int boundary_steps;
	int attach_timer;
};
struct motor_reset_data {
	int total_steps;
	int cur_step;
};

static u32 motor_major;
static int motors_mutex;
struct list_head motor_list = LIST_HEAD_INIT(motor_list);

/* Coil pattern of the eight half steps. */
const u8 motor_step_table[8] = { 0x09, 0x01, 0x03, 0x02, 0x06, 0x04, 0x0c, 0x08 };

extern struct platform_driver ak_motor_driver;
extern struct file_operations ak_motor_fops;
extern void *ak_timer_probe(int which_timer);
extern int ak_timer_remove(void *priv);
extern int ak_timer_start(int (*handler)(void *data), void *data, void *priv, int hz);
extern int ak_timer_stop(void *priv);

int motor_stop(char *priv);
int motor_unregister_cdev(char *priv);
static int ak_motor_remove(struct platform_device *pdev);
static int motor_print_array(const u32 *words, int count);
static int ak_motor_probe(struct platform_device *pdev);
static int ak_motor_release(struct inode *inode, struct file *file);
static int ak_motor_open(struct inode *inode, struct file *file);
int motor_turn(char *priv, int dir, int steps, int done_steps);
void turn_middle(char *priv);
static int acc(char *priv);
static int dec(char *priv);
static int is_move(char *priv, int tick, int total, int cur);
static int motor_hw_timer_handler(void *data);
int motor_move(char *priv, int val);
static long ak_motor_ioctl(struct file *file, unsigned int cmd, unsigned long arg);
static ssize_t part_number_show(struct device *dev, struct device_attribute *attr, char *buf);
static ssize_t boundary_steps_show(struct device *dev, struct device_attribute *attr, char *buf);
static ssize_t current_pos_show(struct device *dev, struct device_attribute *attr, char *buf);
static ssize_t total_steps_show(struct device *dev, struct device_attribute *attr, char *buf);
static ssize_t speed_step_show(struct device *dev, struct device_attribute *attr, char *buf);
static ssize_t hw_timer_show(struct device *dev, struct device_attribute *attr, char *buf);
static ssize_t pwm_tbl_show(struct device *dev, struct device_attribute *attr, char *buf);
static ssize_t gpio_show(struct device *dev, struct device_attribute *attr, char *buf);
int sys_init(struct device **priv);
int sys_exit(struct device **priv);
int init_module(void);
void cleanup_module(void);

/*
 * Named from the string it logs. Fields of priv: 0x44 dest_steps,
 * 0x48 remain_steps, 0x5c status (2 = stopped), 0x60 stop request,
 * 0x64 ioctl command, 0x24c * 0x250 number of deceleration steps.
 * 0x40046d41 is MOTOR_MOVE_NOLIMIT and 0x40046d62 MOTOR_CRUISE in ak_motor.h.
 * With these two commands the timer handler is asked to stop
 * at once; otherwise the move is shortened to its deceleration steps. Then
 * waits until the status becomes 2.
 */
int motor_stop(char *priv)
{
	unsigned long flags;
	int steps;
	long ret;

	pr_debug("%s %d\n", __func__, 0xd0);

	mutex_lock((struct mutex *)(priv + 0x74));
	local_irq_save(flags);
	if (*(int *)(priv + 0x5c) == 2) {
		local_irq_restore(flags);
		mutex_unlock((struct mutex *)(priv + 0x74));
		return 0;
	}

	if (*(int *)(priv + 0x64) == 0x40046d41 ||
	    *(int *)(priv + 0x64) == 0x40046d62) {
		*(int *)(priv + 0x60) = 1;
	} else {
		steps = *(int *)(priv + 0x24c) * *(int *)(priv + 0x250);
		if (*(int *)(priv + 0x48) > steps) {
			*(int *)(priv + 0x48) = steps;
			*(int *)(priv + 0x44) = steps;
		}
	}
	local_irq_restore(flags);
	mutex_unlock((struct mutex *)(priv + 0x74));

	do {
		ret = wait_event_timeout(*(wait_queue_head_t *)(priv + 0x80),
					 *(int *)(priv + 0x5c) == 2,
					 1000);
	} while (ret == -ERESTARTSYS);

	return 0;
}

/*
 * Unnamed helper: no log or assert strings in the binary, so it keeps a
 * neutral name. Body: device_destroy(class, MKDEV(g_bss_0000, minor)),
 * class_destroy(class), cdev_del(&priv->cdev). class = priv+0x258,
 * minor = priv+0x180, cdev = priv+4.
 */
int motor_unregister_cdev(char *priv)
{
	device_destroy(*(struct class **)(priv + 0x258),
		       MKDEV(motor_major, *(u32 *)(priv + 0x180)));
	class_destroy(*(struct class **)(priv + 0x258));
	cdev_del((struct cdev *)(priv + 4));
	return 0;
}

/*
 * The "ak_motor_dev_close" log and the NULL check come from a helper of that
 * name inlined here. The check follows uses of priv, as in the stock module.
 */
static int ak_motor_remove(struct platform_device *pdev)
{
	char *priv = platform_get_drvdata(pdev);

	pr_debug("%s %d\n", __func__, 0x5dc);

	sys_exit((struct device **)priv);
	ak_timer_remove(*(void **)(priv + 0x264));

	if (priv == NULL)
		BUG();
	pr_debug("%s\n", "ak_motor_dev_close");
	motor_stop(priv);
	pr_debug("close ak motor device success.\n");

	motor_unregister_cdev(priv);
	list_del((struct list_head *)(priv + 0x25c));
	devm_kfree(*(struct device **)priv, priv);
	return 0;
}

/*
 * Unnamed helper: the only string is the "%s" passed to printk, so it keeps a
 * neutral name. It formats count u32 words as "0x%02x " into one buffer and
 * prints it at KERN_INFO, returning printk's result.
 * Suspected vendor bug: tmp is 8 bytes, but a word above 0xff formats to more
 * than 8 bytes with its NUL, so sprintf overflows tmp.
 */
static int motor_print_array(const u32 *words, int count)
{
	char tmp[8];
	char out[1024];
	int i;

	out[0] = '\0';
	for (i = 0; i < count; i++) {
		sprintf(tmp, "0x%02x ", words[i]);
		strcat(out, tmp);
	}
	return printk(KERN_INFO "%s", out);
}

/*
 * stock: ak_mi_platform_device_get_dev_of_node() reads pdev->dev.of_node
 *
 * Device tree parsing and chrdev registration are helpers named
 * "motor_node_parse" and "motor_register_cdev" in their logs, inlined here.
 *
 * Fields of priv: 0x00 struct device pointer, 0x04 cdev, 0x50 speed step,
 * 0x5c run state (2 = stopped), 0x74 mutex, 0x80 stop wait queue, 0x88 part
 * number, 0xc8 pwm table with its count at 0x128, 0x12c pins with their count
 * at 0x16c, 0x170 steps per circle, 0x174 total steps, 0x178 boundary steps,
 * 0x17c attached timer, 0x180 motor index, 0x254 open count, 0x258 class,
 * 0x25c list node, 0x264 hw timer handle.
 *
 * Uncertain: the size of name[] (the stack frame allows 21 to 28 bytes), and
 * what the two step tables at 0x184 and 0x1ec with their word pairs at 0x1e4
 * and 0x24c are called.
 *
 * Suspected vendor bugs, kept: the part number is copied with an unbounded
 * strcpy; the pwm-tbl-cw and pwm-pins entry counts are not checked against the
 * tables; the hw timer is not removed when sys_init() fails.
 */
static int ak_motor_probe(struct platform_device *pdev)
{
	static struct lock_class_key stop_wait_key;
	static struct lock_class_key dev_mutex_key;
	struct device_node *np;
	struct property *prop;
	struct device *dev;
	const char *part_number;
	char *priv;
	dev_t devno;
	int count;
	int ret;
	int i;

	printk(KERN_ERR "%s\n", __func__);

	priv = devm_kzalloc(&pdev->dev, 0x3fc, GFP_KERNEL);
	if (!priv) {
		printk(KERN_ERR "%s alloc the motor device fail.\n", __func__);
		return -ENOMEM;
	}

	/* defaults, partly replaced from the device tree below */
	{
		int table_184[4] = { 8, 4, 3, 2 };
		int table_1ec[4] = { 2, 3, 4, 8 };
		u8 pwm_tbl[8];

		memcpy(pwm_tbl, motor_step_table, sizeof(pwm_tbl));
		for (i = 0; i < 8; i++)
			((u32 *)(priv + 0xc8))[i] = pwm_tbl[i];
		*(int *)(priv + 0x128) = 8;
		*(int *)(priv + 0x170) = 4096;
		*(int *)(priv + 0x174) = 2000;
		*(int *)(priv + 0x178) = 20;

		for (i = 0; i < 4; i++)
			((int *)(priv + 0x184))[i] = table_184[i];
		*(int *)(priv + 0x1e4) = 4;
		*(int *)(priv + 0x1e8) = 1;

		for (i = 0; i < 4; i++)
			((int *)(priv + 0x1ec))[i] = table_1ec[i];
		*(int *)(priv + 0x24c) = 4;
		*(int *)(priv + 0x250) = 1;
	}

	/* motor_node_parse */
	np = pdev->dev.of_node;

	prop = of_find_property(np, "part-number", NULL);
	if (prop) {
		part_number = of_prop_next_string(prop, NULL);
		printk(KERN_INFO "part_number: %s\b", part_number);
		strcpy(priv + 0x88, part_number);
	} else {
		*(priv + 0x88) = '\0';
	}

	count = 0;
	prop = of_find_property(np, "pwm-tbl-cw", NULL);
	if (prop) {
		count = prop->length / (int)sizeof(u32);
		if (count < 0)
			count = 0;
		for (i = 0; i < count; i++) {
			u32 value;

			if (of_property_read_u32_index(np, "pwm-tbl-cw", i,
						       &value)) {
				printk(KERN_ERR "%s node parse fail\n",
				       "motor_node_parse");
				return -1;
			}
			((u32 *)(priv + 0xc8))[i] = value;
		}
	}
	*(int *)(priv + 0x128) = count;
	printk(KERN_INFO "pwm_tbl_cw:\n");
	motor_print_array((u32 *)(priv + 0xc8), *(int *)(priv + 0x128));

	count = 0;
	prop = of_find_property(np, "pwm-pins", NULL);
	if (prop) {
		count = prop->length / (int)sizeof(u32);
		if (count < 0)
			count = 0;
		for (i = 0; i < count; i++) {
			u32 value;

			if (of_property_read_u32_index(np, "pwm-pins", i,
						       &value)) {
				printk(KERN_ERR "%s node parse fail\n",
				       "motor_node_parse");
				return -1;
			}
			((u32 *)(priv + 0x12c))[i] = value;
			gpio_direction_output(value, 0);
		}
	}
	*(int *)(priv + 0x16c) = count;
	printk(KERN_INFO "pwm_pins:\n");
	motor_print_array((u32 *)(priv + 0x12c), *(int *)(priv + 0x16c));

	of_property_read_u32(np, "steps-one-circle", (u32 *)(priv + 0x170));
	of_property_read_u32(np, "total--steps", (u32 *)(priv + 0x174));
	of_property_read_u32(np, "boundary-steps", (u32 *)(priv + 0x178));
	of_property_read_u32(np, "attach-timer", (u32 *)(priv + 0x17c));
	*(int *)(priv + 0x180) = of_alias_get_id(np, "motor");
	of_property_read_u32(np, "speed-step", (u32 *)(priv + 0x50));

	printk(KERN_INFO "steps-one-circle:%d\n", *(int *)(priv + 0x170));
	printk(KERN_INFO "total-steps:%d\n", *(int *)(priv + 0x174));
	printk(KERN_INFO "boundary-steps:%d\n", *(int *)(priv + 0x178));
	printk(KERN_INFO "attac-timer:%d\n", *(int *)(priv + 0x17c));
	printk(KERN_INFO "index:%d\n", *(int *)(priv + 0x180));
	printk(KERN_INFO "speed-step:%d\n", *(int *)(priv + 0x50));

	/* init_waitqueue_head() and mutex_init(), written out to keep the
	 * vendor's names */
	__init_waitqueue_head((wait_queue_head_t *)(priv + 0x80),
			      "&motor->runtime.stop_wait", &stop_wait_key);
	__mutex_init((struct mutex *)(priv + 0x74),
		     "&motor->runtime.dev_mutex", &dev_mutex_key);

	*(struct device **)priv = &pdev->dev;
	*(int *)(priv + 0x5c) = 2;
	*(int *)(priv + 0x254) = 0;

	/* motor_register_cdev */
	if (motor_major == 0) {
		ret = alloc_chrdev_region(&devno, 0, 4, "motor");
		if (ret < 0) {
			printk(KERN_ERR "%s alloc chrdev region fail, index:%d\n",
			       "motor_register_cdev", *(int *)(priv + 0x180));
			goto err_free;
		}
		motor_major = MAJOR(devno);
	}
	devno = MKDEV(motor_major, *(int *)(priv + 0x180));

	cdev_init((struct cdev *)(priv + 4), &ak_motor_fops);
	((struct cdev *)(priv + 4))->owner = THIS_MODULE;
	ret = cdev_add((struct cdev *)(priv + 4), devno, 1);
	if (ret) {
		printk(KERN_ERR "%s err:%d adding cdevice err, index:%d\n",
		       "motor_register_cdev", ret, *(int *)(priv + 0x180));
		goto err_free;
	}

	{
		char name[24];

		sprintf(name, "motor%d", *(int *)(priv + 0x180));
		*(struct class **)(priv + 0x258) = class_create(THIS_MODULE,
								name);
		if (IS_ERR(*(struct class **)(priv + 0x258))) {
			ret = PTR_ERR(*(struct class **)(priv + 0x258));
			printk(KERN_ERR "%s can't register class, index:%d\n",
			       "motor_register_cdev", *(int *)(priv + 0x180));
			goto err_cdev;
		}

		/* stock: the name is passed as the format string */
		dev = device_create(*(struct class **)(priv + 0x258), NULL,
				    devno, NULL, name);
		if (IS_ERR(dev)) {
			ret = PTR_ERR(dev);
			printk(KERN_ERR "%s can't create device files, index:%d\n",
			       "motor_register_cdev", *(int *)(priv + 0x180));
			class_destroy(*(struct class **)(priv + 0x258));
			goto err_cdev;
		}
	}

	*(void **)(priv + 0x264) = ak_timer_probe(*(int *)(priv + 0x17c));
	if (!*(void **)(priv + 0x264)) {
		printk(KERN_ERR "get hw timer for ptz fail.\n");
		ret = -ENOENT;
		goto err_unregister;
	}

	platform_set_drvdata(pdev, priv);
	list_add_tail((struct list_head *)(priv + 0x25c), &motor_list);

	ret = sys_init((struct device **)priv);
	if (ret) {
		printk(KERN_ERR "%s sys_init fail\n", __func__);
		list_del((struct list_head *)(priv + 0x25c));
		ret = -ENODEV;
		goto err_unregister;
	}

	pr_debug("%s success.\n", __func__);
	return 0;

err_cdev:
	cdev_del((struct cdev *)(priv + 4));
	goto err_free;
err_unregister:
	motor_unregister_cdev(priv);
err_free:
	devm_kfree(*(struct device **)priv, priv);
	return ret;
}

/* stock: ak_mi_file_get_private_data() reads file->private_data */
static int ak_motor_release(struct inode *inode, struct file *file)
{
	char *priv = file->private_data;

	pr_debug("%s %d\n", "ak_motor_release", 0x12a);
	if (priv == NULL)
		BUG();

	motor_stop(priv);
	*(int *)(priv + 0x254) -= 1;
	return 0;
}

/*
 * stock: ak_mi_inode_get_i_cdev() reads inode->i_cdev
 * stock: ak_mi_file_set_private_data() writes file->private_data
 * The device struct sits 4 bytes before its embedded cdev (cdev = priv + 4),
 * so the mutex is at cdev + 0x70 = priv + 0x74 and the open count at
 * cdev + 0x250 = priv + 0x254.
 */
static int ak_motor_open(struct inode *inode, struct file *file)
{
	struct cdev *cdev;
	char *priv;

	pr_debug("%s %d\n", "ak_motor_open", 0x104);
	cdev = inode->i_cdev;
	priv = (char *)cdev - 4;

	mutex_lock((struct mutex *)(priv + 0x74));
	file->private_data = priv;
	*(int *)(priv + 0x254) += 1;
	mutex_unlock((struct mutex *)(priv + 0x74));

	pr_debug("open ak motor device success.\n");
	return 0;
}

/*
 * Named from the string it logs. Fields of priv: 0x40 dir, 0x44 dest_steps,
 * 0x48 remain_steps, 0x50 hz, 0x264 hw timer handle.
 */
int motor_turn(char *priv, int dir, int steps, int done_steps)
{
	struct list_head *list = (struct list_head *)(priv + 0x25c);
	int hz;
	int ret;

	pr_debug("%s %d, motor:%d, cur_step:%d\n", __func__, 0x1a3,
		 motor_list.next != list, *(int *)(priv + 0x4c));

	if (motors_mutex) {
		struct list_head *other = motor_list.next;

		if (other == list)
			other = list->next;
		/* refuse to start while the other motor's 0x5c is not 2 */
		if (*(int *)((char *)other - 0x25c + 0x5c) != 2) {
			*(int *)(priv + 0x68) = 1;
			return 0;
		}
		*(int *)(priv + 0x68) = 0;
	}

	if (*(int *)(priv + 0x5c) != 2)
		ak_timer_stop(*(void **)(priv + 0x264));

	*(int *)(priv + 0x68) = 0;
	*(int *)(priv + 0x40) = dir;
	*(int *)(priv + 0x44) = steps + done_steps;
	*(int *)(priv + 0x48) = steps;
	*(int *)(priv + 0x5c) = 1;
	*(int *)(priv + 0x54) = done_steps;
	hz = *(int *)(priv + 0x50);

	pr_debug("%s hz=%d, dest_steps:%d, ramean_steps:%d\n", __func__, hz,
		 steps + done_steps, steps);

	ret = ak_timer_start(motor_hw_timer_handler, priv,
			     *(void **)(priv + 0x264), hz);
	if (ret)
		printk(KERN_ERR "%s open timer for ptz failed!\n", __func__);
	return ret;
}

/*
 * Named from the string it logs. Turns the motor from the current position
 * (priv + 0x4c) to half of total steps (priv + 0x174) and waits until
 * priv + 0x5c becomes 2.
 */
void turn_middle(char *priv)
{
	unsigned long flags;
	int total;
	int diff;
	long ret;

	pr_debug("%s %d\n", __func__, 0x1d2);

	total = *(int *)(priv + 0x174);
	mutex_lock((struct mutex *)(priv + 0x74));
	local_irq_save(flags);
	*(int *)(priv + 0x60) = 0;
	diff = total / 2 - *(int *)(priv + 0x4c);
	if (diff > 0) {
		motor_turn(priv, 0, diff, 0);
	} else if (diff < 0) {
		motor_turn(priv, 1, -diff, 0);
	} else {
		local_irq_restore(flags);
		mutex_unlock((struct mutex *)(priv + 0x74));
		return;
	}
	local_irq_restore(flags);
	mutex_unlock((struct mutex *)(priv + 0x74));

	do {
		ret = wait_event_timeout(*(wait_queue_head_t *)(priv + 0x80),
					 *(int *)(priv + 0x5c) == 2,
					 1000);
	} while (ret == -ERESTARTSYS);
}

/*
 * acc(), dec() and is_move() are inlined in the stock handler. Their names are
 * the function names in its dynamic debug records; how the stock source splits
 * the work and the arguments between them is inferred.
 *
 * Fields of priv: 0x40 dir, 0x44 dest_steps, 0x48 remain_steps, 0x4c current
 * position, 0x50 hz, 0x54 tick count, 0x58 index in the phase table,
 * 0x5c status (1 = running, 2 = stopped), 0x60 stop request, 0x64 ioctl
 * command, 0x68 start postponed by motor_turn(), 0x6c speed state (10 short
 * move, 11 acceleration, 12 deceleration, 13 constant speed), 0x70 ticks in
 * that state, 0xc8 phase table (count at 0x128), 0x12c gpios (count at 0x16c),
 * 0x174 total steps, 0x178 boundary steps, 0x264 hw timer handle.
 */
/*
 * Acceleration table at priv + 0x184: 0x1e4 entries, each used 0x1e8 times.
 * An entry is the number of ticks per step. Returns 1 on the last tick of a
 * step, and also when the tick count is past the end of the table.
 */
static int acc(char *priv)
{
	const int *tbl = (const int *)(priv + 0x184);
	int num = *(int *)(priv + 0x1e4);
	int repeat = *(int *)(priv + 0x1e8);
	int mc = *(int *)(priv + 0x70);
	int sum = 0;
	int ret = 1;
	int i, j;

	for (i = 0; i < num; i++) {
		for (j = 0; j < repeat; j++) {
			sum += tbl[i];
			if (mc == sum - 1)
				goto out;
			if (mc < sum) {
				ret = 0;
				goto out;
			}
		}
	}
out:
	pr_debug("acc i:%d,r:%d,mc:%d\n", i, ret, mc);
	return ret;
}

/*
 * Same as acc(), with the deceleration table at priv + 0x1ec: 0x24c entries,
 * each used 0x250 times.
 */
static int dec(char *priv)
{
	const int *tbl = (const int *)(priv + 0x1ec);
	int num = *(int *)(priv + 0x24c);
	int repeat = *(int *)(priv + 0x250);
	int mc = *(int *)(priv + 0x70);
	int sum = 0;
	int ret = 1;
	int i, j;

	for (i = 0; i < num; i++) {
		for (j = 0; j < repeat; j++) {
			sum += tbl[i];
			if (mc == sum - 1)
				goto out;
			if (mc < sum) {
				ret = 0;
				goto out;
			}
		}
	}
out:
	pr_debug("%s i:%d,r:%d,mc:%d\n", __func__, i, ret, mc);
	return ret;
}

/* Returns nonzero when the motor has to make a step on this tick. */
static int is_move(char *priv, int tick, int total, int cur)
{
	int acc_steps;
	int dec_steps;
	int ret;

	pr_debug("%s t:%d,c:%d\n", __func__, total, cur);

	acc_steps = *(int *)(priv + 0x1e8) * *(int *)(priv + 0x1e4);
	dec_steps = *(int *)(priv + 0x250) * *(int *)(priv + 0x24c);

	if (total < acc_steps + dec_steps) {
		/* too short to reach full speed: one step every 4 ticks */
		if (*(int *)(priv + 0x6c) != 10) {
			*(int *)(priv + 0x70) = 0;
			*(int *)(priv + 0x6c) = 10;
		}
		if (total == cur)
			return 0;
		return (tick & 3) == 0;
	}

	if (cur <= acc_steps) {
		if (*(int *)(priv + 0x6c) != 11) {
			/* the first tick steps and leaves the tick count at 0 */
			*(int *)(priv + 0x70) = 0;
			*(int *)(priv + 0x6c) = 11;
			return 1;
		}
		ret = acc(priv);
		*(int *)(priv + 0x70) += 1;
		return ret;
	}

	if (total - cur <= dec_steps) {
		if (*(int *)(priv + 0x6c) != 12) {
			*(int *)(priv + 0x70) = 0;
			*(int *)(priv + 0x6c) = 12;
		}
		if (total == cur)
			ret = 0;
		else
			ret = dec(priv);
		*(int *)(priv + 0x70) += 1;
		return ret;
	}

	if (*(int *)(priv + 0x6c) != 13) {
		*(int *)(priv + 0x70) = 0;
		*(int *)(priv + 0x6c) = 13;
	}
	return 1;
}

/*
 * Timer callback started by motor_turn(). Returns 1 while the motor runs and
 * 0 once it has stopped the timer. With 0x40046d62 (MOTOR_CRUISE) it turns
 * back at the limits instead of stopping; with 0x40046d41
 * (MOTOR_MOVE_NOLIMIT) the limits are not
 * checked.
 */
static int motor_hw_timer_handler(void *data)
{
	char *priv = data;
	int phase;
	int idx;
	int i;

	if (*(int *)(priv + 0x64) == 0x40046d62 &&
	    *(int *)(priv + 0x60) == 0 && *(int *)(priv + 0x5c) == 1) {
		int dir = *(int *)(priv + 0x40);

		if ((dir == 0 && *(int *)(priv + 0x4c) >=
		     *(int *)(priv + 0x174) - *(int *)(priv + 0x178)) ||
		    (dir == 1 &&
		     *(int *)(priv + 0x4c) <= *(int *)(priv + 0x178))) {
			*(int *)(priv + 0x40) = 1 - dir;
			*(int *)(priv + 0x54) = 0;
			*(int *)(priv + 0x48) = *(int *)(priv + 0x174);
			*(int *)(priv + 0x44) = *(int *)(priv + 0x174);
		}
	} else if (*(int *)(priv + 0x48) <= 0 || *(int *)(priv + 0x60) != 0 ||
		   (*(int *)(priv + 0x64) != 0x40046d41 &&
		    ((*(int *)(priv + 0x40) == 0 && *(int *)(priv + 0x4c) >=
		      *(int *)(priv + 0x174) - *(int *)(priv + 0x178)) ||
		     (*(int *)(priv + 0x40) == 1 &&
		      *(int *)(priv + 0x4c) <= *(int *)(priv + 0x178)))) ||
		   *(int *)(priv + 0x5c) != 1) {
		pr_debug("motor will stop. steps=%d, status=%d\n",
			 *(int *)(priv + 0x44), *(int *)(priv + 0x5c));
		*(int *)(priv + 0x5c) = 2;
		for (i = 0; i < *(int *)(priv + 0x16c); i++)
			gpiod_set_value(gpio_to_desc(((u32 *)(priv + 0x12c))[i]),
					0);
		pr_debug("finish! remain_steps:%d\n", *(int *)(priv + 0x48));

		wake_up_all((wait_queue_head_t *)(priv + 0x80));
		*(int *)(priv + 0x60) = 0;
		*(int *)(priv + 0x5c) = 2;
		*(int *)(priv + 0x68) = 0;
		ak_timer_stop(*(void **)(priv + 0x264));
		pr_debug("motor is stop now\n");

		if (motors_mutex) {
			struct list_head *list =
				(struct list_head *)(priv + 0x25c);
			struct list_head *next = motor_list.next;
			char *other;

			if (next == list)
				next = next->next;
			other = (char *)next - 0x25c;
			/* start the other motor if motor_turn() postponed it */
			if (*(int *)(other + 0x68)) {
				ak_timer_start(motor_hw_timer_handler, other,
					       *(void **)(other + 0x264),
					       *(int *)(other + 0x50));
				*(int *)(other + 0x68) = 0;
			}
		}
		return 0;
	}

	*(int *)(priv + 0x54) += 1;
	if (!is_move(priv, *(int *)(priv + 0x54), *(int *)(priv + 0x44),
		     *(int *)(priv + 0x44) - *(int *)(priv + 0x48)))
		return 1;

	idx = *(int *)(priv + 0x58);
	phase = ((int *)(priv + 0xc8))[idx];
	if (*(int *)(priv + 0x40) == 1)
		*(int *)(priv + 0x58) = (idx + *(int *)(priv + 0x128) - 1) %
					*(int *)(priv + 0x128);
	else
		*(int *)(priv + 0x58) = (idx + 1) % *(int *)(priv + 0x128);

	for (i = 0; i < *(int *)(priv + 0x16c); i++)
		gpiod_set_value(gpio_to_desc(((u32 *)(priv + 0x12c))[i]),
				(phase >> i) & 1);

	*(int *)(priv + 0x48) -= 1;
	if (*(int *)(priv + 0x40) == 0)
		*(int *)(priv + 0x4c) += 1;
	else
		*(int *)(priv + 0x4c) -= 1;
	return 1;
}

/*
 * Named from the string it logs. val > 0 turns with dir 0 and val < 0 with
 * dir 1. priv + 0x64 holds the ioctl command; with 0x40046d41 the limits at
 * boundary steps (priv + 0x178) and total steps (priv + 0x174) are not checked.
 */
int motor_move(char *priv, int val)
{
	unsigned long flags;
	int done_steps;
	long ret;

	pr_debug("%s, val:%d\n", __func__, val);
	if (val == 0)
		return 0;

	mutex_lock((struct mutex *)(priv + 0x74));
	local_irq_save(flags);
	*(int *)(priv + 0x60) = 0;

	if (*(int *)(priv + 0x5c) == 2) {
		done_steps = 0;
	} else if ((*(int *)(priv + 0x40) == 0 && val > 0) ||
		   (*(int *)(priv + 0x40) == 1 && val < 0)) {
		/* same direction as the running move */
		done_steps = min(*(int *)(priv + 0x44) - *(int *)(priv + 0x48),
				 *(int *)(priv + 0x1e8) * *(int *)(priv + 0x1e4));
	} else {
		/* other direction: shorten the running move and wait for it */
		int steps = *(int *)(priv + 0x24c) * *(int *)(priv + 0x250);

		if (steps < *(int *)(priv + 0x48)) {
			*(int *)(priv + 0x48) = steps;
			*(int *)(priv + 0x44) = steps;
		}
		local_irq_restore(flags);

		do {
			ret = wait_event_timeout(*(wait_queue_head_t *)(priv + 0x80),
						 *(int *)(priv + 0x5c) == 2,
						 1000);
		} while (ret == -ERESTARTSYS);
		msleep(10);

		local_irq_save(flags);
		done_steps = 0;
	}

	if (val > 0) {
		if (*(int *)(priv + 0x64) != 0x40046d41 &&
		    *(int *)(priv + 0x4c) >=
		    *(int *)(priv + 0x174) - *(int *)(priv + 0x178)) {
			pr_debug("hit total_steps, don't mov\n");
			val = 0;
		}
		motor_turn(priv, 0, val, done_steps);
	} else {
		if (val < 0) {
			if (*(int *)(priv + 0x64) != 0x40046d41 &&
			    *(int *)(priv + 0x4c) <= *(int *)(priv + 0x178)) {
				pr_debug("hit 0_steps, don't mov\n");
				val = 0;
			} else {
				val = -val;
			}
		}
		motor_turn(priv, 1, val, done_steps);
	}

	local_irq_restore(flags);
	mutex_unlock((struct mutex *)(priv + 0x74));
	return 0;
}

/*
 * stock: ak_mi_file_get_private_data() reads file->private_data
 *
 * Fields of priv: 0x4c current position, 0x50 speed in steps (hz), 0x5c run
 * state (2 = stopped), 0x64 last move command, 0x74 mutex, 0x80 stop wait
 * queue, 0x170 steps per circle, 0x174 total steps, 0x178 boundary steps,
 * 0x17c attached timer. The meaning of 0x60 is not known: it is cleared before
 * each move, and motor_stop() sets it to 1 for some commands.
 *
 * The MOTOR_RESET and MOTOR_CRUISE bodies are helpers named "motor_reset" and
 * "motor_cruise" in their logs, inlined here.
 *
 * Suspected vendor bugs, kept: MOTOR_PARM stores user values unchecked, so
 * MOTOR_GET_STATUS can divide by a zero steps_one_circle, and the results of
 * motor_move() are dropped for MOTOR_CRUISE and MOTOR_BOUNDARY. MOTOR_RESET
 * also carries on when a wait times out.
 */
static long ak_motor_ioctl(struct file *file, unsigned int cmd,
			   unsigned long arg)
{
	char *priv = file->private_data;
	void __user *argp = (void __user *)arg;
	unsigned long flags;
	int val;

	pr_debug("%s %d\n", __func__, 0x2e9);

	switch (cmd) {
	case MOTOR_PARM: {
		struct motor_parm parm;

		if (copy_from_user(&parm, argp, sizeof(parm))) {
			printk(KERN_ERR "[%s][%d] copy to user error\n",
			       __func__, 0x2f1);
			return -EFAULT;
		}
		*(int *)(priv + 0x4c) = parm.pos;
		*(int *)(priv + 0x50) = parm.speed_step;
		*(int *)(priv + 0x170) = parm.steps_one_circle;
		*(int *)(priv + 0x174) = parm.total_steps;
		*(int *)(priv + 0x178) = parm.boundary_steps;
		return 0;
	}

	case MOTOR_SPEED_STEP:
		if (get_user(val, (int __user *)argp)) {
			printk(KERN_ERR "[%s][%d] copy to user error\n",
			       __func__, 0x302);
			return -EFAULT;
		}
		*(int *)(priv + 0x50) = val;
		return 0;

	case MOTOR_SPEED_ANGLE:
		if (get_user(val, (int __user *)argp)) {
			printk(KERN_ERR "[%s][%d] copy to user error\n",
			       __func__, 0x30b);
			return -EFAULT;
		}
		if (val <= 0) {
			printk(KERN_ERR "%s set spped_angle:%d is wrong\n",
			       __func__, val);
			return -EINVAL;
		}
		*(int *)(priv + 0x50) = val * *(int *)(priv + 0x170) / 360;
		return 0;

	case MOTOR_MOVE_LIMIT:
		if (get_user(val, (int __user *)argp)) {
			printk(KERN_ERR "[%s][%d] copy to user error\n",
			       __func__, 0x31d);
			return -EFAULT;
		}
		*(int *)(priv + 0x64) = MOTOR_MOVE_LIMIT;
		return motor_move(priv, val);

	case MOTOR_MOVE_NOLIMIT:
		if (get_user(val, (int __user *)argp)) {
			printk(KERN_ERR "[%s][%d] copy to user error\n",
			       __func__, 0x329);
			return -EFAULT;
		}
		*(int *)(priv + 0x64) = MOTOR_MOVE_NOLIMIT;
		return motor_move(priv, val);

	case MOTOR_STOP:
		return motor_stop(priv);

	case MOTOR_GET_STATUS: {
		struct motor_message msg;

		mutex_lock((struct mutex *)(priv + 0x74));
		local_irq_save(flags);
		msg.pos = *(int *)(priv + 0x4c);
		msg.status = *(int *)(priv + 0x5c) == 2 ?
			     MOTOR_IS_STOP : MOTOR_IS_RUNNING;
		msg.speed_step = *(int *)(priv + 0x50);
		msg.steps_one_circle = *(int *)(priv + 0x170);
		msg.speed_angle = msg.speed_step * 360 / msg.steps_one_circle;
		msg.total_steps = *(int *)(priv + 0x174);
		msg.boundary_steps = *(int *)(priv + 0x178);
		msg.attach_timer = *(int *)(priv + 0x17c);
		local_irq_restore(flags);
		mutex_unlock((struct mutex *)(priv + 0x74));

		if (copy_to_user(argp, &msg, sizeof(msg))) {
			printk(KERN_ERR "[%s][%d] copy to user error\n",
			       __func__, 0x34a);
			return -EFAULT;
		}
		return 0;
	}

	case MOTOR_RESET: {
		struct motor_reset_data data;
		int boundary_steps;
		int total_steps;
		int extra_steps;
		long ret;

		*(int *)(priv + 0x64) = MOTOR_RESET;
		pr_debug("%s %d\n", "motor_reset", 0x20a);

		mutex_lock((struct mutex *)(priv + 0x74));

		/* dir 0: all steps, plus 100 on the first motor of the list
		 * or 50 on any other */
		local_irq_save(flags);
		extra_steps = motor_list.next ==
			      (struct list_head *)(priv + 0x25c) ? 100 : 50;
		boundary_steps = *(int *)(priv + 0x178);
		total_steps = *(int *)(priv + 0x174);
		*(int *)(priv + 0x4c) = -extra_steps;
		*(int *)(priv + 0x60) = 0;
		motor_turn(priv, 0, extra_steps + total_steps, 0);
		local_irq_restore(flags);

		do {
			ret = wait_event_timeout(*(wait_queue_head_t *)(priv + 0x80),
						 *(int *)(priv + 0x5c) == 2,
						 5000);
		} while (ret == -ERESTARTSYS);
		msleep(10);

		/* dir 1: back by the boundary steps */
		local_irq_save(flags);
		*(int *)(priv + 0x60) = 0;
		motor_turn(priv, 1, boundary_steps, 0);
		local_irq_restore(flags);

		do {
			ret = wait_event_timeout(*(wait_queue_head_t *)(priv + 0x80),
						 *(int *)(priv + 0x5c) == 2,
						 5000);
		} while (ret == -ERESTARTSYS);

		*(int *)(priv + 0x4c) = total_steps - boundary_steps;
		mutex_unlock((struct mutex *)(priv + 0x74));
		msleep(10);

		turn_middle(priv);

		data.total_steps = *(int *)(priv + 0x174);
		data.cur_step = *(int *)(priv + 0x4c);
		if (copy_to_user(argp, &data, sizeof(data))) {
			printk(KERN_ERR "[%s][%d] copy to user error\n",
			       __func__, 0x35b);
			return -EFAULT;
		}
		return 0;
	}

	case MOTOR_MIDDLE:
		*(int *)(priv + 0x64) = MOTOR_MIDDLE;
		turn_middle(priv);
		return 0;

	case MOTOR_CRUISE:
		*(int *)(priv + 0x64) = MOTOR_CRUISE;
		pr_debug("%s %d\n", "motor_cruise", 0x2c2);
		*(int *)(priv + 0x60) = 0;
		motor_move(priv, -*(int *)(priv + 0x174));
		return 0;

	case MOTOR_BOUNDARY:
		/* the command is stored before the argument is read */
		*(int *)(priv + 0x64) = MOTOR_BOUNDARY;
		if (get_user(val, (int __user *)argp)) {
			printk(KERN_ERR "[%s][%d] copy to user error\n",
			       __func__, 0x36f);
			return -EFAULT;
		}
		motor_move(priv, val < 0 ? -*(int *)(priv + 0x174) :
					   *(int *)(priv + 0x174));
		return 0;

	default:
		return 0;
	}
}

static ssize_t part_number_show(struct device *dev, struct device_attribute *attr, char *buf)
{
	char *priv = dev->driver_data;

	return snprintf(buf, PAGE_SIZE, "part-number:%s\n ", priv + 0x88);
}

static ssize_t boundary_steps_show(struct device *dev, struct device_attribute *attr, char *buf)
{
	char *priv = dev->driver_data;

	return snprintf(buf, PAGE_SIZE, "boundary-steps:%d\n ", *(int *)(priv + 0x178));
}

static ssize_t current_pos_show(struct device *dev, struct device_attribute *attr, char *buf)
{
	char *priv = dev->driver_data;

	return snprintf(buf, PAGE_SIZE, "current-pos:%d\n ", *(int *)(priv + 0x4c));
}

static ssize_t total_steps_show(struct device *dev, struct device_attribute *attr, char *buf)
{
	char *priv = dev->driver_data;

	return snprintf(buf, PAGE_SIZE, "total-steps:%d\n ", *(int *)(priv + 0x174));
}

static ssize_t speed_step_show(struct device *dev, struct device_attribute *attr, char *buf)
{
	char *priv = dev->driver_data;

	return snprintf(buf, PAGE_SIZE, "speed-hz:%d\n ", *(int *)(priv + 0x50));
}

static ssize_t hw_timer_show(struct device *dev, struct device_attribute *attr, char *buf)
{
	char *priv = dev->driver_data;

	return snprintf(buf, PAGE_SIZE, "hw-timer:%d\n ", *(int *)(priv + 0x17c));
}

/*
 * Table at priv + 0xc8: count at priv + 0x128, u32 entries follow.
 * The string "\n" is copied with its NUL (2 bytes) as in the stock module.
 */
static ssize_t pwm_tbl_show(struct device *dev, struct device_attribute *attr, char *buf)
{
	char *priv = dev->driver_data;
	u32 *tbl = (u32 *)(priv + 0xc8);
	char item[64];
	size_t len;
	int i;

	snprintf(buf, PAGE_SIZE, "table-num:%d, table-list: ", *(int *)(priv + 0x128));
	for (i = 0; i < *(int *)(priv + 0x128); i++) {
		snprintf(item, sizeof(item), "[0x%02x]", tbl[i]);
		strcat(buf, item);
	}
	len = strlen(buf);
	memcpy(buf + len, "\n", 2);
	return strlen(buf);
}

/*
 * Table at priv + 0x12c: count at priv + 0x16c, int entries follow.
 * The string "\n" is copied with its NUL (2 bytes) as in the stock module.
 */
static ssize_t gpio_show(struct device *dev, struct device_attribute *attr, char *buf)
{
	char *priv = dev->driver_data;
	int *tbl = (int *)(priv + 0x12c);
	char item[64];
	size_t len;
	int i;

	snprintf(buf, PAGE_SIZE, "gpio-num:%d, gpio-list: ", *(int *)(priv + 0x16c));
	for (i = 0; i < *(int *)(priv + 0x16c); i++) {
		snprintf(item, sizeof(item), "[%d]", tbl[i]);
		strcat(buf, item);
	}
	len = strlen(buf);
	memcpy(buf + len, "\n", 2);
	return strlen(buf);
}

/*
 * The first word of the object is a struct device pointer. It embeds eight
 * device attributes at 0x268, the attribute pointer list at 0x2e8 and the
 * attribute group at 0x3e8.
 */
int sys_init(struct device **priv)
{
	struct device_attribute gpio_attr =
		__ATTR(gpio, 0644, gpio_show, NULL);
	struct device_attribute pwm_tbl_attr =
		__ATTR(pwm_tbl, 0644, pwm_tbl_show, NULL);
	struct device_attribute hw_timer_attr =
		__ATTR(hw_timer, 0644, hw_timer_show, NULL);
	struct device_attribute speed_step_attr =
		__ATTR(speed_step, 0644, speed_step_show, NULL);
	struct device_attribute total_steps_attr =
		__ATTR(total_steps, 0644, total_steps_show, NULL);
	struct device_attribute current_pos_attr =
		__ATTR(current_pos, 0644, current_pos_show, NULL);
	struct device_attribute boundary_steps_attr =
		__ATTR(boundary_steps, 0644, boundary_steps_show, NULL);
	struct device_attribute part_number_attr =
		__ATTR(part_numpber, 0644, part_number_show, NULL);	/* sic: the stock attribute name */
	struct device_attribute *dev_attrs =
		(struct device_attribute *)((char *)priv + 0x268);
	struct attribute **attrs = (struct attribute **)((char *)priv + 0x2e8);
	struct attribute_group *group =
		(struct attribute_group *)((char *)priv + 0x3e8);

	dev_attrs[0] = gpio_attr;
	dev_attrs[1] = pwm_tbl_attr;
	dev_attrs[2] = hw_timer_attr;
	dev_attrs[3] = speed_step_attr;
	dev_attrs[4] = total_steps_attr;
	dev_attrs[5] = current_pos_attr;
	dev_attrs[6] = boundary_steps_attr;
	dev_attrs[7] = part_number_attr;

	attrs[0] = &dev_attrs[0].attr;
	attrs[1] = &dev_attrs[1].attr;
	attrs[2] = &dev_attrs[2].attr;
	attrs[3] = &dev_attrs[3].attr;
	attrs[4] = &dev_attrs[4].attr;
	attrs[5] = &dev_attrs[5].attr;
	attrs[6] = &dev_attrs[6].attr;
	attrs[7] = &dev_attrs[7].attr;
	attrs[8] = NULL;

	group->name = "motor";
	group->attrs = attrs;

	return sysfs_create_group(&(*priv)->kobj, group);
}

/*
 * The first word of the object is a struct device pointer; +8 is its kobj
 * (struct device: parent, p, then kobj). The attribute group is embedded at
 * byte offset 0x3e8 of the same object.
 */
int sys_exit(struct device **priv)
{
	sysfs_remove_group(&(*priv)->kobj, (const struct attribute_group *)((char *)priv + 0x3e8));
	return 0;
}

/* stock: the result of __platform_driver_register is passed through in r0 */
int init_module(void)
{
	printk(KERN_INFO "ak_motor_init...\n");
	return platform_driver_register(&ak_motor_driver);
}

void cleanup_module(void)
{
	platform_driver_unregister(&ak_motor_driver);
}

struct file_operations ak_motor_fops = {
	.owner = THIS_MODULE,
	.unlocked_ioctl = ak_motor_ioctl,
	.open = ak_motor_open,
	.release = ak_motor_release,
};

static const struct of_device_id ak_motor_of_ids_device_table[] = {
	{ .compatible = "anyka,ak16ev300-motor0" },
	{ .compatible = "anyka,ak16ev300-motor1" },
	{ .compatible = "anyka,ak37d-motor0" },
	{ .compatible = "anyka,ak37d-motor1" },
	{ .compatible = "anyka,ak37d-motor" },
	{ .compatible = "anyka,ak39ev330-motor0" },
	{ .compatible = "anyka,ak39ev330-motor1" },
	{ .compatible = "anyka,ak39ev330-motor" },
	{ .compatible = "anyka,ak37e-motor0" },
	{ .compatible = "anyka,ak37e-motor1" },
	{ .compatible = "anyka,ak37e-motor" },
	{ .compatible = "anyka,ak3918av100-motor0" },
	{ .compatible = "anyka,ak3918av100-motor1" },
	{ .compatible = "anyka,ak3918ev300l-motor0" },
	{ .compatible = "anyka,ak3918ev300l-motor1" },
	{ .compatible = "anyka,km01a-motor0" },
	{ .compatible = "anyka,km01a-motor1" },
	{ .compatible = "anyka,ak3918av130-motor0" },
	{ .compatible = "anyka,ak3918av130-motor1" },
	{ }
};
MODULE_DEVICE_TABLE(of, ak_motor_of_ids_device_table);

struct platform_driver ak_motor_driver = {
	.probe = ak_motor_probe,
	.remove = ak_motor_remove,
	.driver = {
		.name = "ak-motor",
		.owner = THIS_MODULE,
		.of_match_table = ak_motor_of_ids_device_table,
	},
};

module_param(motors_mutex, int, 0644);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Anyka Microelectronic Ltd.");
MODULE_DESCRIPTION("Anyka Motor driver");
MODULE_VERSION("2.0.00");
