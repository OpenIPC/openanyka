// SPDX-License-Identifier: GPL-2.0
/*
 * ak_efuse for the Anyka AK3918AV130, Linux 4.4.
 * Reconstructed from the machine code of the vendor's ak_efuse.ko, which is
 * published without its source.
 */
#include <linux/cdev.h>
#include <linux/delay.h>
#include <linux/device.h>
#include <linux/err.h>
#include <linux/fs.h>
#include <linux/kernel.h>
#include <linux/kobject.h>
#include <linux/module.h>
#include <linux/of.h>
#include <linux/platform_device.h>
#include <linux/printk.h>
#include <linux/string.h>
#include <linux/sysfs.h>
#include <linux/types.h>
#include <linux/uaccess.h>
#include <linux/module.h>
#include <linux/moduleparam.h>

#define DO_GLOBE_ID_GET_LEN       0x80044701U
#define DO_GLOBE_ID_GET           0x80044702U
#define DO_CUSTOMER_DATA_GET_LEN  0x80044703U
#define DO_CUSTOMER_DATA_GET      0x80044704U
#define DO_CUSTOMER_DATA_SET      0x40044705U
#define DO_BURN_AES256_KEY        0x40014706U
#define DO_BURN_PUBLIC_SHA256     0x40014707U
#define DO_BURN_SECURE_LEVEL      0x40044708U
#define DO_BURN_ONEBYONE_BOND     0x00004709U
#define DO_WRITE_FINISH           0x0000470aU
#define DO_READ_SECURE_LEVEL      0x8004470bU
#define DO_READ_LOCK              0x8001470cU
#define DO_CUSTOMER_DATA_LOCK     0x4001470dU
#define DO_READ_CUSTOMER_DATA_LOCK 0x4001470eU
#define ERR_LOCKED 3
#define ERR_OTHER  4
#define ERR_BURN   5

/* Globals, operation tables and platform registration recovered from the SDK ELF. */

u32 temperature_calibration; /* cached temperature calibration */
struct device *efuse_device;
struct class *efuse_class;
struct cdev *efuse_cdev;
u8 efuse_cache_valid; /* cache valid */
u8 general_lock; /* general lock */
u8 custom_data_cache[32] __aligned(4); /* custom data */
u8 global_id_cache[6] __aligned(4); /* global ID */
u8 custom_data_lock; /* custom data lock */
u32 secure_level_cache; /* cached secure level */
u32 efuse_interface[6]; /* initialized EFUSE interface */
u8 efuse_written;

extern struct attribute_group efuse_attr_group;
extern const struct file_operations efuse_fops;
extern u32 efuse_if_callbacks[6];
extern struct platform_driver efuse_platform_driver;

int ak_efuse_read_temp_calibration_val(u32 *value);
int ak_efuse_open(struct inode *inode, struct file *file);
int ak_efuse_release(struct inode *inode, struct file *file);
u32 reg_read(const volatile u32 *reg);
void reg_write(u32 value, volatile u32 *reg);
int ak_efuse_remove(struct platform_device *pdev);
int efuse_load_cache(void);
void efuse_format_hex(const u8 *data, int length, char *buffer, int *offset);
ssize_t efuse_show(struct device *dev, struct device_attribute *attr, char *buffer);
void sys_err_print(const char *message);
void sys_info_print(const char *message);
long ak_efuse_ioctl(struct file *file, unsigned int cmd, unsigned long arg);
void sys_mdelay(u32 msecs);
int ak_efuse_probe(struct platform_device *pdev);
void efuse_burn_begin(void);
void efuse_burn_end(void);
int efuse_wait_idle(void);
void efuse_write_data(u32 addr, int arg2);
void efuse_burn_byte(u32 start, int mask);
int efuse_wait_read_done(void);
int efuse_read_data(u32 addr, int mode, u32 *value);
int efuse_simple_read_secure_level(u32 *level);
int efuse_burn_secure_level(u32 level);
int efuse_burn_aes256_key(void *key);
int efuse_burn_publickey_sha256_hash(void *hash);
int efuse_read_globe_id(void *id);
int efuse_burn_onebyone_bonding(void);
int efuse_simple_read_temp_calibration_val(u32 *value);
int efuse_burn_custom_data(void *data);
int efuse_read_custom_data(void *data);
int efuse_read_custom_data_lock(u8 *value);
int efuse_burn_custom_data_lock(void);
int efuse_read_lock(u8 *value);
int efuse_burn_lock(void);
int efuse_do_cache(void *arg1, void *custom_data, u8 *lock, u32 *secure_level, u32 *temp_calibration);
void ak_trigger_vcm2_with_bits(void);
void ak_trigger_vcm2(void);
u32 efuse_version(void);
void efuse_if_init(const u32 callbacks[6]);
int init_module(void);
void cleanup_module(void);

int ak_efuse_read_temp_calibration_val(u32 *value)
{
	*value = temperature_calibration;
	return 0;
}

EXPORT_SYMBOL(ak_efuse_read_temp_calibration_val);

int ak_efuse_open(struct inode *inode, struct file *file)
{
	return 0;
}

int ak_efuse_release(struct inode *inode, struct file *file)
{
	return 0;
}

u32 reg_read(const volatile u32 *reg)
{
	return *reg;
}

void reg_write(u32 value, volatile u32 *reg)
{
	*reg = value;
	(void)*(volatile u32 *)0xf0008000;
}

int ak_efuse_remove(struct platform_device *pdev)
{
	sysfs_remove_group(kernel_kobj, &efuse_attr_group);
	if (efuse_device) {
		if (!efuse_class)
			goto remove_cdev;
		device_destroy(efuse_class, 0x5500000);
		efuse_device = NULL;
	}
	if (efuse_class) {
		class_destroy(efuse_class);
		efuse_class = NULL;
	}
remove_cdev:
	if (efuse_cdev) {
		cdev_del(efuse_cdev);
		unregister_chrdev_region(0x5500000, 1);
		efuse_cdev = NULL;
	}
	return 0;
}

int efuse_load_cache(void)
{
	u32 secure_level, temp_calibration;
	int result;

	if (efuse_cache_valid == 1)
		return 0;

	result = efuse_do_cache(global_id_cache, custom_data_cache, &general_lock,
				&secure_level, &temp_calibration);
	efuse_read_custom_data_lock(&custom_data_lock);
	efuse_cache_valid = 1;
	return result;
}

void efuse_format_hex(const u8 *data, int length, char *buffer, int *offset)
{
	int pos = *offset;
	int i;

	for (i = 0; i < length; i++) {
		if ((i & 15) == 0) {
			if (i != 0) {
				memcpy(buffer + pos, "\n", 2);
				pos++;
			}
			pos += sprintf(buffer + pos, "/*%02xH:*/", i);
		}
		if ((i & 3) == 0) {
			memcpy(buffer + pos, "  ", 3);
			pos += 2;
		}
		pos += sprintf(buffer + pos, "0x%02x,", data[i]);
	}
	memcpy(buffer + pos, "\n", 2);
	*offset = pos + 1;
}

ssize_t efuse_show(struct device *dev, struct device_attribute *attr, char *buffer)
{
	const char *levels[8];
	int offset = 0;

	memset(levels, 0, sizeof(levels));
	levels[0] = "LEVEL4_SPECIAL_SECURE";
	levels[1] = "LEVEL0_NO_SECURE";
	levels[3] = "LEVEL1_RSA2048";
	levels[5] = "LEVEL2_AES256";
	levels[7] = "LEVEL3_RSA2048_AES256";
	efuse_load_cache();
	offset += sprintf(buffer + offset, "%s\n", "--------------------------------------- GlobalID -----------------------------------------");
	efuse_format_hex(global_id_cache, 6, buffer, &offset);
	offset += sprintf(buffer + offset, "TotalBits:%d\n", 48);
	offset += sprintf(buffer + offset, "%s\n", "BitEndian:Little");
	offset += sprintf(buffer + offset, "%s\n", "ByteEndian:Little");
	offset += sprintf(buffer + offset, "%s\n", "--------------------------------------- Custom -------------------------------------------");
	efuse_format_hex(custom_data_cache, 32, buffer, &offset);
	offset += sprintf(buffer + offset, "TotalBits:%d\n", 256);
	offset += sprintf(buffer + offset, "%s\n", "BitEndian:Little");
	offset += sprintf(buffer + offset, "%s\n", "ByteEndian:Little");
	offset += sprintf(buffer + offset, "CustomLock:%d(%s)\n", general_lock, general_lock ? "lock" : "unlock");
	offset += sprintf(buffer + offset, "CustomDataLock:%d(%s)\n", custom_data_lock, custom_data_lock ? "lock" : "unlock");
	offset += sprintf(buffer + offset, "%s\n", "--------------------------------------- Secure -------------------------------------------");
	offset += sprintf(buffer + offset, "SecureLevel:%d(%s)\n", secure_level_cache, levels[secure_level_cache]);
	return offset;
}

void sys_err_print(const char *message)
{
	printk(KERN_ERR "%s", message);
}

void sys_info_print(const char *message)
{
	printk(KERN_INFO "%s", message);
}

long ak_efuse_ioctl(struct file *file, unsigned int cmd, unsigned long arg)
{
	void __user *user_data = (void __user *)arg;
	u32 data[8];

	efuse_load_cache();
	/* The custom data write uses the general lock in the stock driver. */
	switch (cmd) {
	case DO_GLOBE_ID_GET_LEN:
		return sizeof(global_id_cache);
	case DO_GLOBE_ID_GET:
		return copy_to_user(user_data, global_id_cache, sizeof(global_id_cache)) ? -ERR_OTHER : 0;
	case DO_CUSTOMER_DATA_GET_LEN:
		return sizeof(custom_data_cache);
	case DO_CUSTOMER_DATA_GET:
		return copy_to_user(user_data, custom_data_cache, sizeof(custom_data_cache)) ? -ERR_OTHER : 0;
	case DO_CUSTOMER_DATA_SET:
		if (general_lock == 1) {
			printk(KERN_ERR "custom area is locked!\n");
			return -ERR_LOCKED;
		}
		if (copy_from_user(data, user_data, sizeof(data)))
			return -ERR_OTHER;
		if (!efuse_burn_custom_data(data)) {
			printk(KERN_ERR "ERR: fail to burn efuse\n");
			return -ERR_OTHER;
		}
		memcpy(custom_data_cache, data, sizeof(data));
		return 0;
	case DO_BURN_AES256_KEY:
		if (general_lock == 1) {
			printk(KERN_ERR "area is locked!\n");
			return -ERR_LOCKED;
		}
		if (copy_from_user(data, user_data, sizeof(data)))
			return -ERR_OTHER;
		return efuse_burn_aes256_key(data) ? 0 : -ERR_BURN;
	case DO_BURN_PUBLIC_SHA256:
		if (general_lock == 1) {
			printk(KERN_ERR "area is locked!\n");
			return -ERR_LOCKED;
		}
		if (copy_from_user(data, user_data, sizeof(data)))
			return -ERR_OTHER;
		return efuse_burn_publickey_sha256_hash(data) ? 0 : -ERR_BURN;
	case DO_BURN_SECURE_LEVEL:
		if (general_lock == 1) {
			printk(KERN_ERR "area is locked!\n");
			return -ERR_LOCKED;
		}
		if (copy_from_user(data, user_data, sizeof(data[0])))
			return -ERR_OTHER;
		if (!efuse_burn_secure_level(data[0]))
			return -ERR_BURN;
		secure_level_cache = data[0];
		return 0;
	case DO_BURN_ONEBYONE_BOND:
		if (general_lock == 1) {
			printk(KERN_ERR "area is locked!\n");
			return -ERR_LOCKED;
		}
		return efuse_burn_onebyone_bonding() ? 0 : -ERR_BURN;
	case DO_WRITE_FINISH:
		if (general_lock == 1) {
			printk(KERN_ERR "area is locked!\n");
			return -ERR_LOCKED;
		}
		if (!efuse_burn_lock())
			return -ERR_BURN;
		general_lock = 1;
		return 0;
	case DO_READ_SECURE_LEVEL:
		return copy_to_user(user_data, &secure_level_cache, sizeof(secure_level_cache)) ? -ERR_OTHER : 0;
	case DO_READ_LOCK:
		return copy_to_user(user_data, &general_lock, sizeof(general_lock)) ? -ERR_OTHER : 0;
	case DO_CUSTOMER_DATA_LOCK:
		if (custom_data_lock == 1) {
			printk(KERN_ERR "area is locked!\n");
			return -ERR_LOCKED;
		}
		if (!efuse_burn_custom_data_lock())
			return -ERR_BURN;
		custom_data_lock = 1;
		return 0;
	case DO_READ_CUSTOMER_DATA_LOCK:
		return copy_to_user(user_data, &custom_data_lock, sizeof(custom_data_lock)) ? -ERR_OTHER : 0;
	default:
		printk(KERN_ERR "%s: unknow 0x%x\n", "ak_efuse_ioctl_3918av100", cmd);
		return -ERR_OTHER;
	}
}

void sys_mdelay(u32 msecs)
{
	if (msecs > 4)
		msleep(msecs);
	else
		mdelay(msecs);
}

int ak_efuse_probe(struct platform_device *pdev)
{
	u32 version;
	int ret;

	efuse_if_init(efuse_if_callbacks);
	version = efuse_version();
	printk(KERN_INFO "eFuse library version: %d.%02d.%02d\n",
	       (version >> 16) & 0xff, (version >> 8) & 0xff, version & 0xff);
	ret = register_chrdev_region(0x5500000, 1, "ak_efuse_chrdev");
	if (ret) {
		printk(KERN_ERR "EFUSE:fail to register chrdev\n");
		return ret;
	}
	efuse_cdev = cdev_alloc();
	if (!efuse_cdev) {
		printk(KERN_ERR "EFUSE:fail to alloc chrdev\n");
		ret = -ENOMEM;
		goto unregister;
	}
	efuse_cdev->ops = &efuse_fops;
	efuse_cdev->owner = THIS_MODULE;
	ret = cdev_add(efuse_cdev, 0x5500000, 1);
	if (ret < 0) {
		printk(KERN_ERR "EFUSE:fail to add chrdev\n");
		goto unregister;
	}
	efuse_class = class_create(THIS_MODULE, "ak_efuse_class");
	if (IS_ERR(efuse_class)) {
		printk(KERN_ERR "EFUSE:fail to create class\n");
		ret = PTR_ERR(efuse_class);
		goto del_cdev;
	}
	efuse_device = device_create(efuse_class, NULL, 0x5500000, NULL, "efuse");
	if (IS_ERR(efuse_device)) {
		printk(KERN_ERR "EFUSE:fail to create device\n");
		ret = PTR_ERR(efuse_device);
		goto destroy_class;
	}
	ret = sysfs_create_group(kernel_kobj, &efuse_attr_group);
	if (ret)
		printk("Create efuse sysfs file failed\n");
	efuse_simple_read_temp_calibration_val(&temperature_calibration);
	efuse_simple_read_secure_level(&secure_level_cache);
	ak_trigger_vcm2();
	if (!ret)
		return 0;
	printk(KERN_ERR "%s do cache fail, ret=%d\n", "ak_efuse_probe", ret);
	sysfs_remove_group(kernel_kobj, &efuse_attr_group);
	device_destroy(efuse_class, 0x5500000);
destroy_class:
	class_destroy(efuse_class);
	efuse_class = NULL;
del_cdev:
	cdev_del(efuse_cdev);
	efuse_cdev = NULL;
unregister:
	unregister_chrdev_region(0x5500000, 1);
	return ret;
}

void efuse_burn_begin(void)
{
	u32 value;

	value = ((u32 (*)(u32))efuse_interface[1])(efuse_interface[0] + 0xa0);
	((void (*)(u32, u32))efuse_interface[2])((value & 0xffffc3ff) | 0x408, efuse_interface[0] + 0xa0);
	value = ((u32 (*)(u32))efuse_interface[1])(efuse_interface[0] + 0x9c);
	((void (*)(u32, u32))efuse_interface[2])(value | 1, efuse_interface[0] + 0x9c);
	value = ((u32 (*)(u32))efuse_interface[1])(efuse_interface[0] + 0x9c);
	((void (*)(u32, u32))efuse_interface[2])(value & 0xfffff83f, efuse_interface[0] + 0x9c);
	value = ((u32 (*)(u32))efuse_interface[1])(efuse_interface[0] + 0xa4);
	((void (*)(u32, u32))efuse_interface[2])((value & 0xf7ffffff) | 0x80000000, efuse_interface[0] + 0xa4);
	((void (*)(u32))efuse_interface[3])(0x50);
}

void efuse_burn_end(void)
{
	u32 value;

	value = ((u32 (*)(u32))efuse_interface[1])(efuse_interface[0] + 0xa4);
	((void (*)(u32, u32))efuse_interface[2])(value & 0x7fffffff, efuse_interface[0] + 0xa4);
	((void (*)(u32, u32))efuse_interface[2])(0xffffc3ff, efuse_interface[0] + 0xa0);
	value = ((u32 (*)(u32))efuse_interface[1])(efuse_interface[0] + 0x9c);
	((void (*)(u32, u32))efuse_interface[2])(value & 0xfffffff8, efuse_interface[0] + 0x9c);
	value = ((u32 (*)(u32))efuse_interface[1])(efuse_interface[0] + 0x9c);
	((void (*)(u32, u32))efuse_interface[2])(value | 0x7c0, efuse_interface[0] + 0x9c);
	((void (*)(u32))efuse_interface[3])(3);
}

int efuse_wait_idle(void)
{
	int retries = 200;
	char message[256];

	do {
		if (!(((u32 (*)(u32))efuse_interface[1])(efuse_interface[0] + 0x8c) & 0xc0000000))
			return 1;
		((void (*)(u32))efuse_interface[3])(1);
	} while (--retries);
	strcpy(message, "waiting read & write idle timeout!\n");
	((void (*)(char *))efuse_interface[5])(message);
	return 0;
}

void efuse_write_data(u32 addr, int arg2)
{
	u32 value;
	int retries = 200;
	char message[256];

	efuse_written = 1;
	value = ((u32 (*)(u32))efuse_interface[1])(efuse_interface[0] + 0x9c);
	((void (*)(u32, u32))efuse_interface[2])(value | 0xd, efuse_interface[0] + 0x9c);
	((void (*)(u32))efuse_interface[3])(3);
	efuse_wait_idle();
	value = ((u32 (*)(u32))efuse_interface[1])(efuse_interface[0] + 0x8c);
	((void (*)(u32, u32))efuse_interface[2])((value & 0xfffc03ff) | 0xbc00, efuse_interface[0] + 0x8c);
	value = ((u32 (*)(u32))efuse_interface[1])(efuse_interface[0] + 0x8c);
	((void (*)(u32, u32))efuse_interface[2])(value & 0xfffffc00, efuse_interface[0] + 0x8c);
	value = ((u32 (*)(u32))efuse_interface[1])(efuse_interface[0] + 0x8c);
	((void (*)(u32, u32))efuse_interface[2])(value | addr, efuse_interface[0] + 0x8c);
	value = ((u32 (*)(u32))efuse_interface[1])(efuse_interface[0] + 0x8c);
	((void (*)(u32, u32))efuse_interface[2])(value | 0x40000000, efuse_interface[0] + 0x8c);
	do {
		value = ((u32 (*)(u32))efuse_interface[1])(efuse_interface[0] + 0x8c);
		if (!(value & 0x40000000))
			break;
		((void (*)(u32))efuse_interface[3])(1);
	} while (--retries);
	if (!retries) {
		strcpy(message, "waiting write complete timeout!\n");
		((void (*)(char *))efuse_interface[5])(message);
	}
	((void (*)(u32, u32))efuse_interface[2])(0, efuse_interface[0] + 0x9c);
	if (arg2) {
		value = ((u32 (*)(u32))efuse_interface[1])(efuse_interface[0] + 0x9c);
		((void (*)(u32, u32))efuse_interface[2])(value | 0x7c1, efuse_interface[0] + 0x9c);
	}
}

void efuse_burn_byte(u32 start, int mask)
{
	u32 bit;

	efuse_written = 1;
	efuse_burn_begin();
	for (bit = 0; bit != 8; bit++) {
		if ((mask >> (bit & 0xff)) & 1U)
			efuse_write_data(start * 8 + bit, 0);
	}
	efuse_burn_end();
}

int efuse_wait_read_done(void)
{
	int remaining = 200;
	char message[256] = "waiting read complete timeout!\n";

	do {
		if ((s32)((u32 (*)(u32))efuse_interface[1])(efuse_interface[0] + 0x8c) >= 0)
			return 1;
		((void (*)(u32))efuse_interface[3])(1);
	} while (--remaining);
	((void (*)(char *))efuse_interface[5])(message);
	return 0;
}

int efuse_read_data(u32 addr, int mode, u32 *value)
{
	u32 part, data;
	int result = 1;
	char message[256];

	if (addr >= 0x80) {
		snprintf(message, sizeof(message), "error in addr: %x\n", addr);
		((void (*)(char *))efuse_interface[5])(message);
		return 0;
	}
	*value = 0;
	if (addr == 1)
		return 1;
	if (addr == 0) {
		for (part = 0; part != 2; part++) {
			efuse_wait_idle();
			((void (*)(u32, u32))efuse_interface[2])((part << 3) | 0x80000000, efuse_interface[0] + 0x8c);
			result = efuse_wait_read_done();
			if (!result)
				return 0;
			if (mode == 1) {
				data = ((u32 (*)(u32))efuse_interface[1])(efuse_interface[0] + 0x94);
				*value |= data & (0xffU << (part * 8));
			}
		}
	} else {
		for (part = 0; part != 32; part += 8, addr++) {
			efuse_wait_idle();
			((void (*)(u32, u32))efuse_interface[2])((addr << 3) | 0x80000000, efuse_interface[0] + 0x8c);
			result = efuse_wait_read_done();
			if (!result)
				return 0;
			if (mode == 0 || mode == 2) {
				data = ((u32 (*)(u32))efuse_interface[1])(efuse_interface[0] + (mode == 0 ? 0x90 : 0x98));
				*value |= (data & 0xff) << part;
			}
		}
	}
	return result;
}

int efuse_simple_read_secure_level(u32 *level)
{
	u32 value;

	efuse_wait_idle();
	value = ((u32 (*)(u32))efuse_interface[1])(efuse_interface[0] + 0x94);
	*level = (value >> 16) & 7;
	return 1;
}

int efuse_burn_secure_level(u32 level)
{
	union {
		u32 value;
		char message[256];
	} buffer;
	u32 read_level, bit;
	int result;
	int attempts = 2;

	do {
		efuse_burn_begin();
		for (bit = 0; bit < 3; bit++) {
			if (level & (1U << bit))
				efuse_write_data(bit + 0x340, 0);
		}
		efuse_burn_end();
		result = efuse_read_data(0x68, 2, &buffer.value);
		if (!result)
			return 0;
		read_level = buffer.value & 7;
		if (level == read_level) {
			snprintf(buffer.message, sizeof(buffer.message), "burn secure level: %x\n", level);
			((void (*)(char *))efuse_interface[4])(buffer.message);
			snprintf(buffer.message, sizeof(buffer.message), "read secure level: %x\n", read_level);
			((void (*)(char *))efuse_interface[4])(buffer.message);
			strcpy(buffer.message, "read secure level success!\n");
			((void (*)(char *))efuse_interface[4])(buffer.message);
			return result;
		}
	} while (--attempts);

	snprintf(buffer.message, sizeof(buffer.message), "burn secure level: %x\n", level);
	((void (*)(char *))efuse_interface[4])(buffer.message);
	snprintf(buffer.message, sizeof(buffer.message), "read secure level: %x\n", read_level);
	((void (*)(char *))efuse_interface[4])(buffer.message);
	strcpy(buffer.message, "burn secure level fail!\n");
	((void (*)(char *))efuse_interface[5])(buffer.message);
	return 0;
}

int efuse_burn_aes256_key(void *key)
{
	u32 readback[8] = { 0 };
	const u8 *bytes = key;
	int attempt, i, result;

	for (attempt = 0; attempt < 2; attempt++) {
		for (i = 0; i < 32; i++)
			efuse_burn_byte(8 + i, bytes[i]);
		for (i = 0; i < 8; i++) {
			result = efuse_read_data(8 + i * 4, 2, &readback[i]);
			if (!result)
				return 0;
		}
		if (!memcmp(readback, key, 32))
			return result;
	}
	return 0;
}

int efuse_burn_publickey_sha256_hash(void *hash)
{
	u32 readback[8];
	const u8 *bytes = hash;
	int attempt, i, result;

	for (attempt = 0; attempt < 2; attempt++) {
		for (i = 0; i < 32; i++)
			efuse_burn_byte(0x28 + i, bytes[i]);
		for (i = 0; i < 8; i++) {
			result = efuse_read_data(0x28 + i * 4, 2, &readback[i]);
			if (!result)
				return 0;
		}
		if (!memcmp(readback, hash, 32))
			return result;
	}
	return 0;
}

int efuse_read_globe_id(void *id)
{
	u32 value;

	if (!efuse_read_data(2, 0, &value))
		return -1;
	memcpy(id, &value, 4);

	if (!efuse_read_data(6, 0, &value))
		return -1;
	memcpy((u8 *)id + 4, &value, 2);
	return 0;
}

int efuse_burn_onebyone_bonding(void)
{
	u32 value = 0;
	int attempts = 2;
	int result;

	for (;;) {
		efuse_burn_begin();
		efuse_write_data(0x3fc, 0);
		efuse_burn_end();
		result = efuse_read_data(0x7c, 2, &value);
		if (!result)
			return 0;
		if (value & 0x10000000)
			return result;
		if (--attempts == 0)
			return 0;
	}
}

int efuse_simple_read_temp_calibration_val(u32 *value)
{
	u32 raw;

	*value = 0;
	efuse_wait_idle();
	raw = ((u32 (*)(u32))efuse_interface[1])(efuse_interface[0] + 0x94);
	if (((u32 (*)(u32))efuse_interface[1])(efuse_interface[0] + 0x3fc) == 0x56573500) {
		*value = raw & 0xff;
		return 1;
	}
	if (((u32 (*)(u32))efuse_interface[1])(efuse_interface[0] + 0x3fc) == 0x56573502) {
		*value = ((raw & 0xffff) >> 2 & 0x30) |
			 ((raw & 0xffff) >> 7 & 0xc0) | (raw & 0xf);
		return 1;
	}
	return 0;
}

int efuse_burn_custom_data(void *data)
{
	u32 readback[8];
	const u8 *bytes = data;
	int attempt, i, result;

	for (attempt = 0; attempt < 2; attempt++) {
		for (i = 0; i < 32; i++)
			efuse_burn_byte(0x48 + i, bytes[i]);
		for (i = 0; i < 8; i++) {
			result = efuse_read_data(0x48 + i * 4, 2, &readback[i]);
			if (!result)
				return 0;
		}
		if (!memcmp(readback, data, 32))
			return result;
	}
	return 0;
}

int efuse_read_custom_data(void *data)
{
	u32 words[8];
	u32 addr;
	int result;

	for (addr = 0x48; addr != 0x68; addr += 4) {
		result = efuse_read_data(addr, 2, &words[(addr - 0x48) / 4]);
		if (!result)
			return 0;
	}

	memcpy(data, words, 0x20);
	return result;
}

int efuse_read_custom_data_lock(u8 *value)
{
	u32 data;
	int result;

	result = efuse_read_data(0x7c, 2, &data);
	if (result)
		*value = (data >> 29) & 1;
	return result;
}

int efuse_burn_custom_data_lock(void)
{
	u32 value = 0;
	int attempts = 2;
	int result;

	for (;;) {
		efuse_burn_begin();
		efuse_write_data(0x3fd, 0);
		efuse_burn_end();
		result = efuse_read_data(0x7c, 2, &value);
		if (!result)
			return 0;
		if (value & 0x20000000)
			return result;
		if (--attempts == 0)
			return 0;
	}
}

int efuse_read_lock(u8 *value)
{
	u32 data;
	int result;

	result = efuse_read_data(0x7c, 2, &data);
	if (result)
		*value = (data >> 30) & 1;
	return result;
}

int efuse_burn_lock(void)
{
	u32 value = 0;
	int attempts = 2;
	int result;

	for (;;) {
		efuse_burn_begin();
		efuse_write_data(0x3fe, 0);
		efuse_burn_end();
		result = efuse_read_data(0x7c, 2, &value);
		if (result == 0)
			return 0;
		if (value & 0x40000000)
			break;
		if (--attempts == 0)
			return 0;
	}

	return result;
}

int efuse_do_cache(void *arg1, void *custom_data, u8 *lock,
		   u32 *secure_level, u32 *temp_calibration)
{
	if (efuse_read_globe_id(arg1))
		return -1;
	if (!efuse_read_lock(lock))
		return -2;
	if (!efuse_read_custom_data(custom_data))
		return -3;
	if (!efuse_simple_read_secure_level(secure_level))
		return -4;
	if (!efuse_simple_read_temp_calibration_val(temp_calibration))
		return -5;
	return 0;
}

void ak_trigger_vcm2_with_bits(void)
{
}

void ak_trigger_vcm2(void)
{
}

u32 efuse_version(void)
{
	return 0x00010009;
}

void efuse_if_init(const u32 callbacks[6])
{
	int i;

	for (i = 0; i < 6; i++)
		efuse_interface[i] = callbacks[i];
}

int init_module(void)
{
	return __platform_driver_register(&efuse_platform_driver, THIS_MODULE);
}

void cleanup_module(void)
{
	platform_driver_unregister(&efuse_platform_driver);
}

static struct device_attribute dev_attr_efuse_OR =
	__ATTR(efuse_OR, 0440, efuse_show, NULL);
static struct attribute *efuse_attrs[] = {
	&dev_attr_efuse_OR.attr,
	NULL,
};
struct attribute_group efuse_attr_group = {
	.name = "efuse",
	.attrs = efuse_attrs,
};

/* Six words copied by efuse_if_init(). */
u32 efuse_if_callbacks[6] = {
	0xf0008000, (u32)reg_read, (u32)reg_write, (u32)sys_mdelay,
	(u32)sys_info_print, (u32)sys_err_print,
};

const struct file_operations efuse_fops = {
	.owner = THIS_MODULE,
	.unlocked_ioctl = ak_efuse_ioctl,
	.open = ak_efuse_open,
	.release = ak_efuse_release,
};

static const struct of_device_id ak_efuse_match[] = {
	{ .compatible = "anyka,ak37d-efuse" },
	{ .compatible = "anyka,ak39ev330-efuse" },
	{ .compatible = "anyka,ak37e-efuse" },
	{ .compatible = "anyka,ak3918av100-efuse" },
	{ .compatible = "anyka,km01a-efuse" },
	{ .compatible = "anyka,ak3918av130-efuse" },
	{ }
};
MODULE_DEVICE_TABLE(of, ak_efuse_match);

struct platform_driver efuse_platform_driver = {
	.probe = ak_efuse_probe,
	.remove = ak_efuse_remove,
	.driver = {
		.name = "ak_efuse",
		.owner = THIS_MODULE,
		.of_match_table = ak_efuse_match,
	},
};
MODULE_AUTHOR("Anyka Microelectronic");
MODULE_DESCRIPTION("Anyka efuse driver");
MODULE_LICENSE("GPL");
MODULE_VERSION("2.0.02");
