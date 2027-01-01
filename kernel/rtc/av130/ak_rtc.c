// SPDX-License-Identifier: GPL-2.0
/*
 * ak_rtc for the Anyka AK3918AV130, Linux 4.4.
 * Reconstructed from the machine code of the vendor's ak_rtc.ko, which is
 * published without its source.
 */
#include <linux/delay.h>
#include <linux/device.h>
#include <linux/err.h>
#include <linux/errno.h>
#include <linux/io.h>
#include <linux/irqflags.h>
#include <linux/jiffies.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/of.h>
#include <linux/platform_device.h>
#include <linux/printk.h>
#include <linux/rtc.h>
#include <linux/signal.h>
#include <linux/sysfs.h>
#include <linux/time.h>
#include <linux/types.h>
#include <linux/uaccess.h>
#include <linux/workqueue.h>
#include <linux/module.h>
#include <linux/moduleparam.h>

#define RTC_TIMER_WK_SET        _IOW('p', 0x20, u16)
#define RTC_TIMER_WK_START      _IO('p', 0x21)
#define RTC_TIMER_WK_STOP       _IO('p', 0x22)
#define INTENAL_RTC_ADJUST      _IO('p', 0x23)
#define INTENAL_RTC_ADJUST_READ _IO('p', 0x24)

/* Driver tables and initializers recovered from the SDK module. */

int sys_startup = -1;
int mem_alarm_set_second = 1;

int standby_alarm_start;
int rtc_wait_timeout;
int standby_time_start;
bool adjust_base_on_timer;
int adjust_time;
int rtc_power_count; /* RTC power use count */
sigset_t rtc_saved_sigmask;
struct delayed_work rtc_calib_work;
u32 osc_select;
struct delayed_work ak_osc_adjust_work;

const char *const rtc_threshold_names[4] = {
	"2.75V ~ 3.04V", "2.65V ~ 2.85V", "2.55V ~ 2.75V", "2.46V ~ 2.65V",
};
const int days_in_month[13] = { 0, 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };

extern const struct rtc_class_ops ak_rtc_ops;
extern struct attribute_group rtc_attr_group;
extern struct platform_driver rtc_platform_driver;

void ak_rtc_release(struct device *dev);
int ak_rtc_open(struct device *dev);
ssize_t rtc_sys_startup_show(struct device *dev, struct device_attribute *attr, char *buf);
ssize_t mem_alarm_set_second_show(struct device *dev, struct device_attribute *attr, char *buf);
ssize_t aov_alarm_select_show(struct device *dev, struct device_attribute *attr, char *buf);
ssize_t rtc_wait_timeout_show(struct device *dev, struct device_attribute *attr, char *buf);
ssize_t aov_time_select_show(struct device *dev, struct device_attribute *attr, char *buf);
ssize_t adjust_base_on_timer_show(struct device *dev, struct device_attribute *attr, char *buf);
ssize_t adjust_time_show(struct device *dev, struct device_attribute *attr, char *buf);
ssize_t mem_alarm_set_second_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t count);
ssize_t aov_alarm_select_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t count);
ssize_t aov_time_select_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t count);
ssize_t adjust_base_on_timer_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t count);
void ak_rtc_power(int enable);
int test_rtc_inter_reg(void);
u32 ak_rtc_read(u32 address);
ssize_t osc_select_show(struct device *dev, struct device_attribute *attr, char *buf);
u32 ak_rtc_alarm_is_enabled(void);
int ak_rtc_write(u32 address, u32 value);
void ak_tsensor_clear_hw_trimming(void);
void ak_rtc_alarm_enable(void);
void ak_rtc_alarm_disable(void);
int ak_rtc_clear_alarm_status(void);
int ak_rtc_alarm_wakeup_enable(struct device *dev, unsigned int enable);
int ak_rtc_clear_timer_status(void);
int ak_rtc_set_wpin(int arg);
int ak_reboot_sys_by_wakeup(void);
int ak_rtc_rc_adjust_write(u32 address, u32 value);
void ak_rtc_rc_adjust_start(void);
int ak_rtc_probe(struct platform_device *pdev);
void ak_osc_adjust_handler(struct work_struct *work);
u32 ak_rtc_rc_adjust_read(int address);
void ak_rtc_rc_adjust_wait(void);
void ak_rtc_shutdown(struct platform_device *pdev);
int ak_rtc_remove(struct platform_device *pdev);
void ak_rtc_calib_handler(struct work_struct *work);
int ak_rtc_set_alarm(struct device *dev, struct rtc_wkalrm *alarm);
int ak_rtc_read_alarm(struct device *dev, struct rtc_wkalrm *alarm);
int ak_rtc_settime(struct device *dev, struct rtc_time *time);
int ak_rtc_gettime(struct device *dev, struct rtc_time *tm);
int ak_rtc_ioctl(struct device *dev, unsigned int cmd, unsigned long arg);
int init_module(void);
void cleanup_module(void);

void ak_rtc_release(struct device *dev)
{
	pr_debug("Entering %s\n", "ak_rtc_release");
}

int ak_rtc_open(struct device *dev)
{
	pr_debug("Entering %s\n", "ak_rtc_open");
	return 0;
}

ssize_t rtc_sys_startup_show(struct device *dev, struct device_attribute *attr, char *buf)
{
    return sprintf(buf, "%d\n", sys_startup);
}

ssize_t mem_alarm_set_second_show(struct device *dev, struct device_attribute *attr, char *buf)
{
    return sprintf(buf, "%d\n", mem_alarm_set_second);
}

ssize_t aov_alarm_select_show(struct device *dev, struct device_attribute *attr, char *buf)
{
    return sprintf(buf, "%d\n", standby_alarm_start);
}

ssize_t rtc_wait_timeout_show(struct device *dev, struct device_attribute *attr, char *buf)
{
    return sprintf(buf, "%d\n", rtc_wait_timeout);
}

ssize_t aov_time_select_show(struct device *dev, struct device_attribute *attr, char *buf)
{
    return sprintf(buf, "%d\n", standby_time_start);
}

ssize_t adjust_base_on_timer_show(struct device *dev, struct device_attribute *attr, char *buf)
{
    return sprintf(buf, "%d\n", (u32)adjust_base_on_timer);
}

ssize_t adjust_time_show(struct device *dev, struct device_attribute *attr, char *buf)
{
    return sprintf(buf, "Time adjustment:%d ms.\n", adjust_time);
}

ssize_t mem_alarm_set_second_store(struct device *dev,
				   struct device_attribute *attr,
				   const char *buf, size_t count)
{
	sscanf(buf, "%d", &mem_alarm_set_second);
	return count;
}

ssize_t aov_alarm_select_store(struct device *dev,
			       struct device_attribute *attr,
			       const char *buf, size_t count)
{
	sscanf(buf, "%d", &standby_alarm_start);
	return count;
}

ssize_t aov_time_select_store(struct device *dev,
			      struct device_attribute *attr,
			      const char *buf, size_t count)
{
	sscanf(buf, "%d", &standby_time_start);
	return count;
}

ssize_t adjust_base_on_timer_store(struct device *dev,
				   struct device_attribute *attr,
				   const char *buf, size_t count)
{
	int value;

	sscanf(buf, "%d", &value);
	adjust_base_on_timer = value != 0;
	return count;
}

void ak_rtc_power(int enable)
{
    u32 value;

    if (enable == 0) {
        rtc_power_count--;
        if (rtc_power_count == 0) {
            value = readl((void __iomem *)0xf0008050);
            writel(value & 0xfeffffff, (void __iomem *)0xf0008050);
        }
        return;
    }
    if (enable != 1) {
        printk("Error RTC power operation.\n");
        return;
    }
    rtc_power_count++;
    if (rtc_power_count == 1) {
        value = readl((void __iomem *)0xf0008050);
        writel(value | 0x03000000, (void __iomem *)0xf0008050);
    }
}

int test_rtc_inter_reg(void)
{
	volatile u32 *regs = (volatile u32 *)0xf0008000;
	int count, ret = 0;

	regs[0x2c / 4] |= 0x80;
	if (!(regs[0x30 / 4] & 0x80)) {
		for (count = 0xc3501; count != 0; count--) {
			udelay(1);
			if (regs[0x30 / 4] & 0x80)
				break;
		}
		if (!count) {
			printk("\0013%s %d: timeout\n", "test_rtc_inter_reg", 0x1d9);
			ret = -1;
		}
	}
	regs[0x2c / 4] &= ~0x80U;
	return ret;
}

u32 ak_rtc_read(u32 address)
{
	volatile u32 *regs = (volatile u32 *)0xf0008000;
	int count;

	if (address > 0x12) {
		printk("%s(): Invalid RTC Register, address=%d\n", "ak_rtc_read", address);
		return ~0U;
	}
	if (!(regs[0x30 / 4] & 0x80)) {
		for (count = 1; count != 1000; count++) {
			udelay(10);
			if (regs[0x30 / 4] & 0x80)
				break;
		}
		if (count == 1000)
			printk("\0013ak_rtc_wait_ready timeout:%lu ms\n", 10UL);
	}
	regs[0x50 / 4] |= 0x2000000;
	regs[0x50 / 4] = (address << 14) | 0xa80000 |
				 (regs[0x50 / 4] & 0xffc00000);
	if (!(regs[0x30 / 4] & 0x80)) {
		for (count = 1; count != 1000; count++) {
			udelay(10);
			if (regs[0x30 / 4] & 0x80)
				break;
		}
		if (count == 1000)
			printk("\0013ak_rtc_wait_ready timeout:%lu ms\n", 10UL);
	}
	regs[0x50 / 4] &= ~0x2000000U;
	return regs[0x54 / 4] & 0x3fff;
}

ssize_t osc_select_show(struct device *dev, struct device_attribute *attr,
                        char *buf)
{
    const char *selection = (ak_rtc_read(8) & 0x2000) ?
                            "RTC INTERNAL RC OSC" : "RTC EXTERNAL XTAL";

    return sprintf(buf, "%s.\n", selection);
}

u32 ak_rtc_alarm_is_enabled(void)
{
    u32 second = ak_rtc_read(3);
    u32 minute = ak_rtc_read(4);
    u32 hour = ak_rtc_read(5);

    return (second | minute | hour) >> 13 & 1;
}

int ak_rtc_write(u32 address, u32 value)
{
	volatile u32 *regs = (volatile u32 *)0xf0008000;
	int count;

	if (address > 0x12) {
		printk("%s(): Invalid RTC Register, address=%d\n", "ak_rtc_write", address);
		return -1;
	}
	if (!(regs[0x30 / 4] & 0x80)) {
		for (count = 1; count != 1000; count++) {
			udelay(10);
			if (regs[0x30 / 4] & 0x80)
				break;
		}
		if (count == 1000)
			printk("\0013ak_rtc_wait_ready timeout:%lu ms\n", 10UL);
	}
	regs[0x50 / 4] |= 0x2000000;
	regs[0x50 / 4] = value | 0xa00000 | (address << 14) |
				 (regs[0x50 / 4] & 0xffc00000);
	if (!(regs[0x30 / 4] & 0x80)) {
		for (count = 1; count != 1000; count++) {
			udelay(10);
			if (regs[0x30 / 4] & 0x80)
				break;
		}
		if (count == 1000)
			printk("\0013ak_rtc_wait_ready timeout:%lu ms\n", 10UL);
	}
	regs[0x50 / 4] &= ~0x2000000U;
	return 0;
}

void ak_tsensor_clear_hw_trimming(void)
{
	u32 chip = *(volatile u32 *)0xf00083fc;
	u32 value, result;

	ak_rtc_write(0x13, 0x1ae7);
	value = ak_rtc_read(0x11);
	if (chip == 0x56573500) {
		ak_rtc_write(0x11, (value & 0xfffffe00) | 0x180);
		ak_rtc_write(0x13, 0x1ae7);
		if (ak_rtc_read(0x11) & 0x3f)
			printk("\0013ErrA: clear tsensor hw trimming failed\n");
	} else if (chip == 0x56573502) {
		ak_rtc_write(0x11, (value & 0xfffffe30) | 0x180);
		ak_rtc_write(0x13, 0x1ae7);
		result = ak_rtc_read(0x11);
		if (result & 0xf)
			printk("\0013ErrB: clear tsensor hw trimming failed reg_val:%x\n", result);
		if ((value & 0x30) != (result & 0x30))
			printk("\0013ErrB: bit4_5 value wrong!\n");
	} else {
		ak_rtc_write(0x13, 0x1ae7);
		ak_rtc_read(0x11);
	}
}

EXPORT_SYMBOL_GPL(ak_tsensor_clear_hw_trimming);

void ak_rtc_alarm_enable(void)
{
    u32 second = ak_rtc_read(3);
    u32 minute = ak_rtc_read(4);
    u32 hour = ak_rtc_read(5);

    ak_rtc_write(3, second | 0x2000);
    ak_rtc_write(4, minute | 0x2000);
    ak_rtc_write(5, hour | 0x2000);
}

void ak_rtc_alarm_disable(void)
{
    u32 second = ak_rtc_read(3);
    u32 minute = ak_rtc_read(4);
    u32 hour = ak_rtc_read(5);

    ak_rtc_write(3, second & 0xffffdfff);
    ak_rtc_write(4, minute & 0xffffdfff);
    ak_rtc_write(5, hour & 0xffffdfff);
}

int ak_rtc_clear_alarm_status(void)
{
    u32 value = ak_rtc_read(10);

    ak_rtc_write(10, value | 1);
    while (readl((void __iomem *)0xf0008030) & 0x100)
        ;
    return 0;
}

int ak_rtc_alarm_wakeup_enable(struct device *dev, unsigned int enable)
{
    u32 value;
    sigset_t set = { .sig = { 0xfffffeff, 0xffffffff } };

    if (enable == 0) {
        if (standby_alarm_start != 0) {
            value = ak_rtc_read(10);
            ak_rtc_write(10, (value & 0xfffffffb) | 0x100);
            ak_rtc_alarm_disable();
            ak_rtc_clear_alarm_status();
            sigprocmask(2, &rtc_saved_sigmask, NULL);
        }
    } else {
        sigprocmask(0, &set, &rtc_saved_sigmask);
        ak_rtc_clear_alarm_status();
        ak_rtc_alarm_enable();
        value = ak_rtc_read(10);
        ak_rtc_write(10, value | 0x84);
        writel(readl((void __iomem *)0xf0008050) & 0xfdffffff,
               (void __iomem *)0xf0008050);
    }
    return 0;
}

int ak_rtc_clear_timer_status(void)
{
    u32 value = ak_rtc_read(10);

    ak_rtc_write(10, value | 2);
    while (readl((void __iomem *)0xf0008030) & 0x200)
        ;
    return 0;
}

int ak_rtc_set_wpin(int arg)
{
    u32 value;
    int bit;

    ak_rtc_power(1);
    if (test_rtc_inter_reg() < 0) {
        printk("Board has not RTC support. exit %s\n", "ak_rtc_set_wpin");
        ak_rtc_power(0);
        return -19;
    }

    bit = arg ? 8 : 7;
    printk("---ak_rtc_set_wpin:%d---\r\n", bit);
    value = ak_rtc_read(10);
    ak_rtc_write(10, value | (1U << bit));
    do {
        value = ak_rtc_read(10);
    } while (value & (1U << bit));

    return 0;
}

int ak_reboot_sys_by_wakeup(void)
{
	unsigned long flags;
	struct rtc_time tm;
	u32 sec, date, year, alarm_sec, alarm_date, alarm_year;
	u32 value, control, seconds;

	local_irq_save(flags);
	ak_rtc_power(1);
	value = ak_rtc_read(10);
	ak_rtc_write(10, value | 0x10);
	sec = ak_rtc_read(0);
	date = ak_rtc_read(1);
	year = ak_rtc_read(2);
	tm.tm_year = ((year >> 4) & 0x7f) + 100;
	tm.tm_mon = (year & 0xf) - 1;
	tm.tm_mday = (date >> 5) & 0x1f;
	tm.tm_hour = date & 0x1f;
	tm.tm_min = (sec >> 6) & 0x3f;
	tm.tm_sec = sec & 0x3f;
	tm.tm_wday = (date >> 10) & 7;
	tm.tm_isdst = -1;
	alarm_sec = ak_rtc_read(3);
	alarm_date = ak_rtc_read(4);
	alarm_year = ak_rtc_read(5);
	/* The stock code discards the upper word before adding five seconds. */
	seconds = (u32)rtc_tm_to_time64(&tm) + 5;
	rtc_time64_to_tm((u64)seconds, &tm);
	ak_rtc_write(3, (tm.tm_sec + tm.tm_min * 0x40) | (alarm_sec & 0xfffff000));
	ak_rtc_write(4, (tm.tm_hour + tm.tm_mday * 0x20) | (alarm_date & 0xfffffc00));
	ak_rtc_write(5, (tm.tm_mon + 1 + (tm.tm_year - 100) * 0x10) | (alarm_year & 0xfffff800));
	control = *(volatile u32 *)0xf0008034;
	value = ak_rtc_read(10);
	*(volatile u32 *)0xf0008034 = control | 0x1000;
	ak_rtc_write(10, value | 4);
	alarm_sec = ak_rtc_read(3);
	alarm_date = ak_rtc_read(4);
	alarm_year = ak_rtc_read(5);
	ak_rtc_write(3, alarm_sec | 0x2000);
	ak_rtc_write(4, alarm_date | 0x2000);
	ak_rtc_write(5, alarm_year | 0x2000);
	local_irq_restore(flags);
	return ak_rtc_set_wpin(0);
}

int ak_rtc_rc_adjust_write(u32 address, u32 value)
{
	volatile u32 *regs = (volatile u32 *)0xf0008000;
	int count;

	if (!(regs[0x30 / 4] & 0x80)) {
		for (count = 1; count != 1000; count++) {
			udelay(10);
			if (regs[0x30 / 4] & 0x80)
				break;
		}
		if (count == 1000)
			printk("\0013ak_rtc_wait_ready timeout:%lu ms\n", 10UL);
	}
	(void)regs[0x50 / 4];
	regs[0x50 / 4] = (value & 0x3fff) | 0x3a00000 |
				 ((address & 0x1f) << 14);
	return 0;
}

void ak_rtc_rc_adjust_start(void)
{
	u32 value = ak_rtc_read(9);

	ak_rtc_rc_adjust_write(9, value | 0x2000);
	queue_delayed_work_on(1, system_wq, &rtc_calib_work, 0x28);
}

int ak_rtc_probe(struct platform_device *pdev)
{
	struct device_node *node = pdev->dev.of_node; /* stock: ak_mi_platform_device_get_dev_of_node() */
	struct rtc_device *rtc;
	u32 threshold = 0, value, code, chip;
	int ret;

	printk("\0016rtc register framework...\n");
	ak_rtc_power(1);
	ret = of_property_read_u32(node, "osc-select", &osc_select);
	if (ret < 0)
		dev_warn(&pdev->dev, "Could not read osc-select property\n");
	if (osc_select == 1) {
		value = ak_rtc_read(10);
		ak_rtc_write(10, value | 7);
		value = ak_rtc_read(11);
		ak_rtc_write(11, value & ~0x10);
		value = ak_rtc_read(8);
		ak_rtc_write(8, value | 0x2000);
		printk("We're Using Internal RC OSC.\n");
	}
	if (osc_select == 0) {
		value = ak_rtc_read(10);
		ak_rtc_write(10, value | 7);
		value = ak_rtc_read(11);
		ak_rtc_write(11, value | 1);
		value = ak_rtc_read(8);
		ak_rtc_write(8, value & ~0x2000);
		printk("We're Using External 32K XTAL.\n");
	}
	ret = of_property_read_u32(node, "threshold", &threshold);
	if (ret < 0) {
		printk("\0016could not read threshold property of_uv_det_pd\n");
	} else {
		chip = *(volatile u32 *)0xf00083fc;
		if (threshold >= 4) {
			printk("\0013threshold error!\n");
			printk("\0013trimming for UV_SEN error!\n");
			ret = -EINVAL;
		} else {
			printk("\0016threshold: %s\n", rtc_threshold_names[threshold]);
			value = ak_rtc_read(11);
			if (threshold == 2)
				code = 3;
			else if (threshold == 3)
				code = 2;
			else
				code = threshold == 0;
			if (chip == 0x56573502)
				code = ~code & 3;
			ak_rtc_write(11, (value & ~0x1800) | (code << 11));
			ret = 0;
		}
	}
	adjust_base_on_timer = of_find_property(node, "adjust-based-on-timer", NULL) != NULL;
	printk("\0016rtc adjust_base_on_timer %d\n", adjust_base_on_timer);
	if (test_rtc_inter_reg() < 0) {
		printk("\0013Board has not RTC support.exit %s\n", "ak_rtc_probe");
		ak_rtc_power(0);
		return -ENODEV;
	}
	value = ak_rtc_read(10);
	ak_rtc_write(10, value | 0x10);
	while (ak_rtc_read(10) & 0x10)
		;
	value = ak_rtc_read(2);
	if (value & 0x7f0) {
		sys_startup = 1;
		printk("\0016ak system startup is : watchdog or soft reset\n");
	} else {
		sys_startup = 0;
		printk("\0016ak system startup is : POR or hard reset\n");
	}
	ak_rtc_write(2, 0x1a1);
	value = ak_rtc_read(10);
	ak_rtc_write(10, value | 8);
	while (ak_rtc_read(10) & 8)
		;
	rtc = rtc_device_register("ak-rtc", &pdev->dev, &ak_rtc_ops, THIS_MODULE);
	if (IS_ERR(rtc)) {
		dev_err(&pdev->dev, "cannot attach rtc\n");
		return -1;
	}
	rtc->max_user_freq = 0x80;
	platform_set_drvdata(pdev, rtc);
	if (osc_select == 1) {
		INIT_DELAYED_WORK(&rtc_calib_work, ak_rtc_calib_handler);
		ak_rtc_rc_adjust_start();
		ret = of_property_read_u32(node, "adjust-time", (u32 *)&adjust_time);
		if (ret < 0 || adjust_time < 120000) {
			adjust_time = 120000;
			dev_err(&pdev->dev, "Could not read adjust-time property or adjust_time < 120000ms,                         set default 120000ms\n");
			ret = 0;
		}
		printk("\0016adjust_time:%d ms\n", adjust_time);
		INIT_DELAYED_WORK(&ak_osc_adjust_work, ak_osc_adjust_handler);
		queue_delayed_work_on(1, system_wq, &ak_osc_adjust_work, msecs_to_jiffies(adjust_time));
	}
	sysfs_create_group(&pdev->dev.kobj, &rtc_attr_group);
	return ret;
}

void ak_osc_adjust_handler(struct work_struct *work)
{
	pr_debug("ak_osc_source_adjust_enable\n");
	ak_rtc_rc_adjust_start();
	queue_delayed_work_on(1, system_wq, &ak_osc_adjust_work,
			     msecs_to_jiffies(adjust_time));
}

u32 ak_rtc_rc_adjust_read(int address)
{
	volatile u32 *regs = (volatile u32 *)0xf0008000;
	int count;

	for (count = 4000; count != 0; count--) {
		if (regs[0x30 / 4] & 0x80)
			break;
		udelay(100);
	}
	if (!count)
		printk("\0013ak_rtc_rc_adjust_read timeout\n");
	regs[0x50 / 4] = ((u32)address << 14) | 0x2a80000 |
				 (regs[0x50 / 4] & 0xffc00000);
	if (!(regs[0x30 / 4] & 0x80)) {
		for (count = 1; count != 1000; count++) {
			udelay(10);
			if (regs[0x30 / 4] & 0x80)
				break;
		}
		if (count == 1000)
			printk("\0013ak_rtc_wait_ready timeout:%lu ms\n", 10UL);
	}
	regs[0x50 / 4] &= ~0x2000000U;
	return regs[0x54 / 4] & 0x3fff;
}

void ak_rtc_rc_adjust_wait(void)
{
    unsigned long deadline = jiffies + 0x32;

    while ((long)(jiffies - deadline) < 0 &&
           (ak_rtc_rc_adjust_read(9) & 0x2000))
        msleep(10);

    if ((long)(jiffies - deadline) < 0)
        return;

    printk("\0013RTC 32K adjust timeout!\n");
}

void ak_rtc_shutdown(struct platform_device *pdev)
{
	printk("\0013Entering %s\n", "ak_rtc_shutdown");
	if (osc_select != 1)
		return;
	if (delayed_work_pending(&rtc_calib_work)) {
		cancel_delayed_work_sync(&rtc_calib_work);
		printk("\0016cancel_delayed_work_sync ak_rtc_calib_work\n");
	}
	if (delayed_work_pending(&ak_osc_adjust_work)) {
		cancel_delayed_work_sync(&ak_osc_adjust_work);
		printk("\0016cancel_delayed_work_sync ak_osc_adjust_work\n");
	}
	ak_rtc_rc_adjust_wait();
}

int ak_rtc_remove(struct platform_device *pdev)
{
    struct rtc_device *rtc = platform_get_drvdata(pdev);

    pr_debug("Entering %s\n", "ak_rtc_remove");
    if (osc_select == 1) {
        if (delayed_work_pending(&rtc_calib_work)) {
            cancel_delayed_work_sync(&rtc_calib_work);
            printk("\0016cancel_delayed_work_sync ak_rtc_calib_work\n");
        }
        if (delayed_work_pending(&ak_osc_adjust_work)) {
            cancel_delayed_work_sync(&ak_osc_adjust_work);
            printk("\0016cancel_delayed_work_sync ak_osc_adjust_work\n");
        }
        ak_rtc_rc_adjust_wait();
    }
    sysfs_remove_group(&pdev->dev.kobj, &rtc_attr_group);
    ak_rtc_power(0);
    platform_set_drvdata(pdev, NULL);
    rtc_device_unregister(rtc);
    return 0;
}

void ak_rtc_calib_handler(struct work_struct *work)
{
    ak_rtc_rc_adjust_wait();
}

int ak_rtc_set_alarm(struct device *dev, struct rtc_wkalrm *alarm)
{
    struct rtc_time *time = &alarm->time;
    int alarm_enabled;
    int result;

    ak_rtc_rc_adjust_wait();
    alarm_enabled = ak_rtc_alarm_is_enabled();
    if (alarm_enabled)
        ak_rtc_alarm_disable();

    if ((unsigned int)(time->tm_year - 100) < 0x80) {
        ak_rtc_write(3, time->tm_sec | (time->tm_min << 6));
        ak_rtc_write(4, (time->tm_mday << 5) | (time->tm_wday << 10) |
                         time->tm_hour);
        ak_rtc_write(5, (time->tm_mon + 1) | ((time->tm_year - 100) * 0x10));
        result = 0;
    } else {
        printk("%s(): RTC Year must between (%d ~ %d)\n",
               "ak_rtc_set_alarm_time", 2000, 0x84f);
        result = -1;
    }

    if (alarm_enabled)
        ak_rtc_alarm_enable();
    return result;
}

int ak_rtc_read_alarm(struct device *dev, struct rtc_wkalrm *alarm)
{
    u32 seconds, minutes, hours;

    ak_rtc_rc_adjust_wait();
    alarm->enabled = ak_rtc_alarm_is_enabled();
    seconds = ak_rtc_read(3);
    minutes = ak_rtc_read(4);
    hours = ak_rtc_read(5);
    alarm->time.tm_year = (hours >> 4 & 0x7f) + 100;
    alarm->time.tm_mon = (hours & 0xf) - 1;
    alarm->time.tm_mday = minutes >> 5 & 0x1f;
    alarm->time.tm_hour = minutes & 0x1f;
    alarm->time.tm_min = seconds >> 6 & 0x3f;
    alarm->time.tm_sec = seconds & 0x3f;
    alarm->time.tm_wday = -1;
    alarm->time.tm_isdst = -1;
    return 0;
}

int ak_rtc_settime(struct device *dev, struct rtc_time *time)
{
    u32 value;

    ak_rtc_rc_adjust_wait();
    pr_debug("Entering %s\n", "ak_rtc_settime");
    pr_debug("%s: %d-%d-%d %d:%d:%d\n", "ak_rtc_settime",
             time->tm_year, time->tm_mon + 1, time->tm_mday,
             time->tm_hour, time->tm_min, time->tm_sec);

    if ((unsigned int)(time->tm_year - 100) >= 0x80) {
        printk("%s(): RTC Year must between (%d ~ %d)\n",
               "ak_rtc_settime", 2000, 0x84f);
        return -1;
    }

    ak_rtc_write(0, time->tm_sec | (time->tm_min << 6));
    ak_rtc_write(1, (time->tm_mday << 5) | (time->tm_wday << 10) |
                    time->tm_hour);
    ak_rtc_write(2, (time->tm_mon + 1) | ((time->tm_year - 100) * 0x10));
    value = ak_rtc_read(10);
    ak_rtc_write(10, value | 8);
    do {
        value = ak_rtc_read(10);
    } while (value & 8);

    return 0;
}

int ak_rtc_gettime(struct device *dev, struct rtc_time *tm)
{
	struct timeval tv;
	struct rtc_time now;
	u32 sec, date, year;

	ak_rtc_rc_adjust_wait();
	if (adjust_base_on_timer) {
		do_gettimeofday(&tv);
		rtc_time64_to_tm(tv.tv_sec, &now);
		tm->tm_year = now.tm_year;
		tm->tm_mon = now.tm_mon;
		tm->tm_mday = now.tm_mday;
		tm->tm_hour = now.tm_hour;
		tm->tm_min = now.tm_min;
		tm->tm_sec = now.tm_sec;
		tm->tm_wday = now.tm_wday;
		tm->tm_isdst = now.tm_isdst;
		pr_debug("[%d-%02d-%02d %02d:%02d:%02d(%d %d)]\n",
			 now.tm_year + 1900, now.tm_mon + 1, now.tm_mday,
			 now.tm_hour, now.tm_min, now.tm_sec, now.tm_wday, now.tm_yday);
	} else {
		sec = ak_rtc_read(10);
		ak_rtc_write(10, sec | 0x10);
		while (ak_rtc_read(10) & 0x10)
			;
		sec = ak_rtc_read(0);
		date = ak_rtc_read(1);
		year = ak_rtc_read(2);
		tm->tm_year = ((year >> 4) & 0x7f) + 100;
		tm->tm_mon = (year & 0xf) - 1;
		tm->tm_mday = (date >> 5) & 0x1f;
		tm->tm_hour = date & 0x1f;
		tm->tm_min = (sec >> 6) & 0x3f;
		tm->tm_sec = sec & 0x3f;
		tm->tm_wday = (date >> 10) & 7;
		tm->tm_isdst = -1;
		pr_debug("Current RTC date/time is %d-%d-%d, %02d:%02d:%02d.\n",
			 tm->tm_year + 1900, tm->tm_mon + 1, tm->tm_mday,
			 tm->tm_hour, tm->tm_min, tm->tm_sec);
	}
	return 0;
}

int ak_rtc_ioctl(struct device *dev, unsigned int cmd, unsigned long arg)
{
	volatile u32 *regs = (volatile u32 *)0xf0008000;
	unsigned long flags;
	u32 value, sec_reg, date_reg, year_reg;
	u32 alarm_enabled, timer_value;
	int ret, second, minute, hour, day, month, year, weekday, days;
	sigset_t set;

	ak_rtc_rc_adjust_wait();
	switch (cmd) {
	case RTC_AIE_OFF:
		pr_debug("RTC_AIE_OFF\n");
		ak_rtc_alarm_disable();
		return 0;
	case RTC_AIE_ON:
		pr_debug("RTC_AIE_ON\n");
		ak_rtc_alarm_enable();
		return 0;
	case RTC_RD_TIME:
		pr_debug("Read Time\n");
		return -ENOIOCTLCMD;
	case RTC_SET_TIME:
		pr_debug("Set Time\n");
		return -ENOIOCTLCMD;
	case RTC_ALM_SET:
		pr_debug("Set alarm\n");
		return -ENOIOCTLCMD;
	case RTC_WKALM_SET:
		pr_debug("Set alarm\n");
		return -ENOIOCTLCMD;
	case RTC_ALM_READ:
		pr_debug("Read alarm\n");
		return -ENOIOCTLCMD;
	case RTC_WKALM_RD:
		pr_debug("Read alarm\n");
		return -ENOIOCTLCMD;
	case RTC_TIMER_WK_SET:
		pr_debug("Set timer wakeup time\n");
		/* The stock ioctl fetches four bytes and discards the value. */
		ret = get_user(timer_value, (u32 __user *)arg);
		return ret ? ret : -ENODEV;
	case RTC_TIMER_WK_START:
		pr_debug("Set timer wakeup start\n");
		ret = ak_rtc_clear_timer_status();
		value = ak_rtc_read(6);
		ak_rtc_write(6, value | 0x2000);
		return ret;
	case RTC_TIMER_WK_STOP:
		pr_debug("Set timer wakeup stop\n");
		value = ak_rtc_read(6);
		ak_rtc_write(6, value & ~0x2000U);
		ak_rtc_clear_timer_status();
		return -ENODEV;
	case INTENAL_RTC_ADJUST:
		pr_debug("internal RC OSC\n");
		value = ak_rtc_read(9);
		ak_rtc_rc_adjust_write(9, value | 0x2000);
		return 0;
	case INTENAL_RTC_ADJUST_READ:
		pr_debug("read internal RC OSC\n");
		while (ak_rtc_rc_adjust_read(9) & 0x2000)
			;
		return 0;
	case _IO('p', 0x25):
		pr_debug("Set RTC ALARM \n");
		break;
	default:
		return -ENOTTY;
	}

	alarm_enabled = ak_rtc_alarm_is_enabled();
	if (alarm_enabled)
		ak_rtc_alarm_disable();

	if (standby_alarm_start) {
		value = ak_rtc_read(10);
		ak_rtc_write(10, value | 0x10);
		while (ak_rtc_read(10) & 0x10)
			;
		sec_reg = ak_rtc_read(0);
		date_reg = ak_rtc_read(1);
		year_reg = ak_rtc_read(2);
		ak_rtc_write(0, sec_reg & 0xfff);
		ak_rtc_write(1, date_reg & 0x1fff);
		ak_rtc_write(2, year_reg & 0x7ff);
		value = ak_rtc_read(10);
		ak_rtc_write(10, value | 8);
		while (ak_rtc_read(10) & 8)
			;
	}

	value = ak_rtc_read(10);
	ak_rtc_write(10, value | 0x10);
	while (ak_rtc_read(10) & 0x10)
		;
	sec_reg = ak_rtc_read(0);
	date_reg = ak_rtc_read(1);
	year_reg = ak_rtc_read(2);
	second = sec_reg & 0x3f;
	minute = (sec_reg >> 6) & 0x3f;
	hour = date_reg & 0x1f;
	day = (date_reg >> 5) & 0x1f;
	weekday = (date_reg >> 10) & 7;
	month = year_reg & 0xf;
	year = ((year_reg >> 4) & 0x7f) + 2000;

	printk(KERN_INFO "[%s %d]mem_alarm_set_second:%d\n",
	       "rtc_increment_time", 0x50a, mem_alarm_set_second);
	local_irq_save(flags);
	printk(KERN_EMERG "current rtc time: %d-%d-%d, %02d:%02d:%02d.\n",
	       year, month, day, hour, minute, second);

	/* The vendor's increment drops excess seconds at each rollover. */
	second += mem_alarm_set_second;
	if (second >= 60) {
		second = 0;
		if (++minute >= 60) {
			minute = 0;
			if (++hour >= 24) {
				hour = 0;
				++day;
				if (month == 2 &&
				    ((year % 4 == 0 && year % 100 != 0) ||
				     year % 400 == 0))
					days = 29;
				else
					/* Stock trusts the month read from the RTC. */
					days = days_in_month[month];
				if (day > days) {
					day = 1;
					if (month >= 12) {
						++year;
						month = 1;
					} else {
						++month;
					}
				}
			}
		}
	}
	local_irq_restore(flags);

	printk(KERN_EMERG "wakeup rtc time:  %d-%d-%d, %02d:%02d:%02d.\n",
	       year, month, day, hour, minute, second);
	ak_rtc_write(3, (u32)second | ((u32)minute << 6));
	ak_rtc_write(4, hour | (weekday << 10) | (day << 5));
	ak_rtc_write(5, month | ((year - 2000) << 4));
	if (alarm_enabled)
		ak_rtc_alarm_enable();

	siginitsetinv(&set, sigmask(SIGKILL));
	sigprocmask(SIG_BLOCK, &set, &rtc_saved_sigmask);
	ak_rtc_clear_alarm_status();
	ak_rtc_alarm_enable();
	value = ak_rtc_read(10);
	ak_rtc_write(10, value | 0x84);
	regs[0x50 / 4] &= ~0x2000000U;
	return 0;
}

int init_module(void)
{
	printk("\0016AK RTC, (c) 2018 ANYKA \n");
	return __platform_driver_register(&rtc_platform_driver, THIS_MODULE);
}

void cleanup_module(void)
{
    platform_driver_unregister(&rtc_platform_driver);
}

static struct device_attribute dev_attr_sys_startup =
	__ATTR(sys_startup, 0644, rtc_sys_startup_show, NULL);
static struct device_attribute dev_attr_mem_alarm_set_second =
	__ATTR(mem_alarm_set_second, 0644, mem_alarm_set_second_show, mem_alarm_set_second_store);
static struct device_attribute dev_attr_standby_alarm_start =
	__ATTR(standby_alarm_start, 0644, aov_alarm_select_show, aov_alarm_select_store);
static struct device_attribute dev_attr_rtc_wait_timeout =
	__ATTR(rtc_wait_timeout, 0644, rtc_wait_timeout_show, NULL);
static struct device_attribute dev_attr_standby_time_start =
	__ATTR(standby_time_start, 0644, aov_time_select_show, aov_time_select_store);
static struct device_attribute dev_attr_adjust_base_on_timer =
	__ATTR(adjust_base_on_timer, 0644, adjust_base_on_timer_show, adjust_base_on_timer_store);
static struct device_attribute dev_attr_adjust_time =
	__ATTR(adjust_time, 0644, adjust_time_show, NULL);
static struct device_attribute dev_attr_osc_select =
	__ATTR(osc_select, 0644, osc_select_show, NULL);
static struct attribute *ak_rtc_attrs[] = {
	&dev_attr_osc_select.attr,
	&dev_attr_adjust_time.attr,
	&dev_attr_adjust_base_on_timer.attr,
	&dev_attr_standby_time_start.attr,
	&dev_attr_rtc_wait_timeout.attr,
	&dev_attr_standby_alarm_start.attr,
	&dev_attr_mem_alarm_set_second.attr,
	&dev_attr_sys_startup.attr,
	NULL,
};
struct attribute_group rtc_attr_group = {
	.name = "ak_rtc",
	.attrs = ak_rtc_attrs,
};

const struct rtc_class_ops ak_rtc_ops = {
	.open = ak_rtc_open,
	.release = ak_rtc_release,
	.ioctl = ak_rtc_ioctl,
	.read_time = ak_rtc_gettime,
	.set_time = ak_rtc_settime,
	.read_alarm = ak_rtc_read_alarm,
	.set_alarm = ak_rtc_set_alarm,
	.alarm_irq_enable = ak_rtc_alarm_wakeup_enable,
};

static const struct of_device_id ak_rtc_of_ids[] = {
	{ .compatible = "anyka,ak37d-rtc" },
	{ .compatible = "anyka,ak39ev330-rtc" },
	{ .compatible = "anyka,ak37e-rtc" },
	{ .compatible = "anyka,ak3918av100-rtc" },
	{ .compatible = "anyka,km01a-rtc" },
	{ .compatible = "anyka,ak3918av130-rtc" },
	{ }
};
MODULE_DEVICE_TABLE(of, ak_rtc_of_ids);

struct platform_driver rtc_platform_driver = {
	.probe = ak_rtc_probe,
	.remove = ak_rtc_remove,
	.shutdown = ak_rtc_shutdown,
	.driver = {
		.name = "ak-rtc",
		.owner = THIS_MODULE,
		.of_match_table = ak_rtc_of_ids,
	},
};
MODULE_AUTHOR("Anyka Microelectronic Ltd.");
MODULE_DESCRIPTION("Anyka RTC driver");
MODULE_LICENSE("GPL");
MODULE_VERSION("2.0.06");
