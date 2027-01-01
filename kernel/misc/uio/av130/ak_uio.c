// SPDX-License-Identifier: GPL-2.0
/*
 * ak_uio for the Anyka AK3918AV130, Linux 4.4.
 * Reconstructed from the machine code of the vendor's ak_uio.ko, which is
 * published without its source.
 */
#include <linux/device.h>
#include <linux/interrupt.h>
#include <linux/irqflags.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/of.h>
#include <linux/platform_device.h>
#include <linux/pm.h>
#include <linux/slab.h>
#include <linux/sysfs.h>
#include <linux/types.h>
#include <linux/uio_driver.h>
#include <linux/module.h>
#include <linux/moduleparam.h>

/*
 * Private data of one UIO device. The reserved words are never accessed here;
 * open_count and irq_disabled are the fields ak_uio_open() and
 * vcodec_irq_handler() reach by offset.
 */
struct ak_uio_probe_priv {
	struct uio_info *info;			/* +0x00 */
	u32 reserved0;
	struct platform_device *pdev;		/* +0x08 */
	int irq;				/* +0x0c */
	u32 reserved1[3];
	int open_count;				/* +0x1c */
	u32 irq_disabled;			/* +0x20 */
};

/* Driver tables recovered from the SDK module's data and relocations. */

extern struct platform_driver ak_uio_driver;
extern const struct attribute_group ak_uio_group;

int ak_uio_runtime_nop(struct device *dev);
irqreturn_t vcodec_irq_handler(int irq, struct uio_info *info);
int ak_uio_irqcontrol(struct uio_info *info, s32 irq_on);
int ak_uio_remove(struct platform_device *pdev);
ssize_t uio_mmap_show(struct device *dev, struct device_attribute *attr, char *buf);
int ak_uio_release(struct uio_info *info, struct inode *inode);
int ak_uio_open(struct uio_info *info, struct inode *inode);
int ak_uio_probe(struct platform_device *pdev);
int init_module(void);
void cleanup_module(void);

int ak_uio_runtime_nop(struct device *dev)
{
	return 0;
}

irqreturn_t vcodec_irq_handler(int irq, struct uio_info *info)
{
	unsigned long flags;
	u32 *irq_disabled = (u32 *)((char *)info->priv + 0x20);
	u32 previous;

	local_irq_save(flags);
	previous = *irq_disabled;
	*irq_disabled = previous | 1;
	local_irq_restore(flags);
	if (!(previous & 1))
		disable_irq_nosync(irq);
	return IRQ_HANDLED;
}

int ak_uio_irqcontrol(struct uio_info *info, s32 irq_on)
{
	u32 *irq_disabled = (u32 *)((char *)info->priv + 0x20);
	int irq = info->irq;
	unsigned long flags;
	u32 previous;

	local_irq_save(flags);
	previous = *irq_disabled;
	if (!irq_on)
		*irq_disabled = previous | 1;
	else
		*irq_disabled = previous & ~1U;

	/* Stock changes the interrupt before it restores, holding its lock. */
	if (!irq_on) {
		if (!(previous & 1))
			disable_irq_nosync(irq);
	} else if (previous & 1) {
		enable_irq(irq);
	}
	local_irq_restore(flags);
	return 0;
}

int ak_uio_remove(struct platform_device *pdev)
{
	struct uio_info **info = platform_get_drvdata(pdev);

	sysfs_remove_group(&pdev->dev.kobj, &ak_uio_group);
	uio_unregister_device(*info);
	kfree(*info);
	kfree(info);
	return 0;
}

ssize_t uio_mmap_show(struct device *dev, struct device_attribute *attr,
		      char *buf)
{
	struct uio_info **priv = dev_get_drvdata(dev);
	struct uio_info *info = *priv;

	return sprintf(buf, "address:0x%x size:0x%x.\n",
		       (u32)info->mem[0].addr, (u32)info->mem[0].size);
}

int ak_uio_release(struct uio_info *info, struct inode *inode)
{
	int *open_count = (int *)((char *)info->priv + 0x1c);

	--*open_count;
	if (*open_count != 0)
		pr_debug("ak_uio: uio does's closed to 0! open_count=%d\n",
			 *open_count);
	return 0;
}

int ak_uio_open(struct uio_info *info, struct inode *inode)
{
	int *open_count = (int *)((char *)info->priv + 0x1c);
	int previous = *open_count;
	int new_count = previous + 1;

	*open_count = new_count;
	if (previous != 0)
		pr_debug("ak_uio: uio has opened! open_count=%d\n", new_count);
	return 0;
}

/*
 * Registers a UIO device for the platform device: every resource whose flags
 * are exactly IORESOURCE_MEM becomes a physical memory map, up to
 * MAX_UIO_MAPS. A platform_get_irq() result of 0 fails the probe; a negative
 * one is not checked (suspected vendor bug). irq_disabled is left as kzalloc()
 * cleared it.
 */
int ak_uio_probe(struct platform_device *pdev)
{
	/* ak_mi_platform_device_get_dev_of_node() */
	struct device_node *np = pdev->dev.of_node;
	struct ak_uio_probe_priv *priv;
	struct uio_info *info;
	struct uio_mem *mem;
	struct resource *res;
	unsigned int i;
	int ret;

	pr_debug("ak_uio: enter %s", __func__);

	priv = kzalloc(sizeof(*priv), GFP_KERNEL);
	if (!priv) {
		dev_err(&pdev->dev, "%s: err_alloc struct ak_uio_pirv\n",
			__func__);
		return -ENOMEM;
	}

	info = kzalloc(sizeof(*info), GFP_KERNEL);
	if (!info) {
		dev_err(&pdev->dev, "%s: err_alloc struct uioinfo\n", __func__);
		ret = -ENOMEM;
		goto free_priv;
	}

	priv->irq = platform_get_irq(pdev, 0);
	if (!priv->irq) {
		dev_err(&pdev->dev, "failed to get IRQ\n");
		ret = -EINVAL;
		goto free_info;
	}

	mem = info->mem;
	for (i = 0; i < pdev->num_resources; i++) {
		res = &pdev->resource[i];
		if (res->flags != IORESOURCE_MEM)
			continue;
		if (mem >= &info->mem[MAX_UIO_MAPS]) {
			dev_warn(&pdev->dev,
				 "device has more than 5 I/O memory resources.\n");
			goto setup;
		}
		mem->memtype = UIO_MEM_PHYS;
		mem->addr = res->start;
		mem->size = res->end + 1 - res->start;
		mem->name = res->name;
		mem++;
	}
	for (; mem < &info->mem[MAX_UIO_MAPS]; mem++)
		mem->size = 0;

setup:
	info->irq = priv->irq;
	info->irq_flags = 0;
	info->priv = priv;
	info->name = np->name;
	info->version = "0.1.0";
	info->handler = vcodec_irq_handler;
	info->open = ak_uio_open;
	info->release = ak_uio_release;
	info->irqcontrol = ak_uio_irqcontrol;

	priv->info = info;
	priv->open_count = 0;

	ret = uio_register_device(&pdev->dev, info);
	if (ret) {
		dev_err(&pdev->dev, "unable to register uio device\n");
		goto free_info;
	}

	platform_set_drvdata(pdev, priv);
	priv->pdev = pdev;
	sysfs_create_group(&pdev->dev.kobj, &ak_uio_group);
	printk(KERN_ERR "ak_uio: register uio device successfully with irq: %d!\n",
	       priv->irq);
	return 0;

free_info:
	kfree(info);
free_priv:
	kfree(priv);
	return ret;
}

int init_module(void)
{
	return __platform_driver_register(&ak_uio_driver, THIS_MODULE);
}

void cleanup_module(void)
{
	platform_driver_unregister(&ak_uio_driver);
}

static struct device_attribute dev_attr_uio_mmap =
	__ATTR(uio_mmap, 0400, uio_mmap_show, NULL);

static struct attribute *ak_uio_attrs[] = {
	&dev_attr_uio_mmap.attr,
	NULL,
};

const struct attribute_group ak_uio_group = {
	.attrs = ak_uio_attrs,
};

static const struct dev_pm_ops ak_uio_pm_ops = {
	.runtime_suspend = ak_uio_runtime_nop,
	.runtime_resume = ak_uio_runtime_nop,
};

static const struct of_device_id ak_uio_match_device_table[] = {
	{ .compatible = "anyka,ak39-uio-vencoder" },
	{ .compatible = "anyka,ak39-uio-vdecoder" },
	{ .compatible = "anyka,ak37d-uio-vencoder" },
	{ .compatible = "anyka,ak37d-uio-vdecoder" },
	{ .compatible = "anyka,ak37e-uio-vencoder" },
	{ .compatible = "anyka,ak37e-uio-vdecoder" },
	{ .compatible = "anyka,ak39ev330-uio-vencoder" },
	{ .compatible = "anyka,ak3918av100-uio-cnn" },
	{ .compatible = "anyka,km01a-uio-cnn" },
	{ }
};
MODULE_DEVICE_TABLE(of, ak_uio_match_device_table);

struct platform_driver ak_uio_driver = {
	.probe = ak_uio_probe,
	.remove = ak_uio_remove,
	.driver = {
		.name = "ak-uio",
		.owner = THIS_MODULE,
		.of_match_table = ak_uio_match_device_table,
		.pm = &ak_uio_pm_ops,
	},
};

MODULE_AUTHOR("Anyka Microelectronic");
MODULE_DESCRIPTION("Anyka UIO driver");
MODULE_LICENSE("GPL");
MODULE_VERSION("2.0.00");
