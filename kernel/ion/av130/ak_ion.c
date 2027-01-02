// SPDX-License-Identifier: GPL-2.0
/*
 * ak_ion for the Anyka AK3918AV130, Linux 4.4.
 * Reconstructed from the machine code of the vendor's ak_ion.ko, which is
 * published without its source.
 */
#include <linux/err.h>
#include <linux/fs.h>
#include <linux/module.h>
#include <linux/of.h>
#include <linux/of_reserved_mem.h>
#include <linux/platform_device.h>
#include <linux/printk.h>
#include <linux/proc_fs.h>
#include <linux/seq_file.h>
#include <linux/slab.h>
#include <linux/types.h>
#include <linux/module.h>
#include <linux/moduleparam.h>

struct ion_device;
struct ion_client;
struct ion_heap;
struct ion_platform_heap;

/* The five-word driver state in the stock .bss. */

unsigned char ak_ion[20] __aligned(4);

extern struct platform_driver ak_ion_driver;
extern void ion_device_add_heap(struct ion_device *dev, struct ion_heap *heap);
extern struct ion_device *ion_device_create(long (*custom_ioctl)(struct ion_client *, unsigned int, unsigned long));
extern void ion_device_destroy(struct ion_device *dev);
extern struct ion_heap *ion_heap_create(struct ion_platform_heap *data);
extern void ion_heap_destroy(struct ion_heap *heap);
extern const struct file_operations ion_proc_fops;

struct ion_device *ak_ion_get_idev(void);
int ion_info_open(struct inode *inode, struct file *file);
int ion_proc_show(struct seq_file *m, void *v);
int ak_ion_probe(struct platform_device *pdev);
int ak_ion_remove(struct platform_device *pdev);
int init_module(void);
void cleanup_module(void);

struct ion_device *ak_ion_get_idev(void)
{
	return *(struct ion_device **)ak_ion;
}

EXPORT_SYMBOL(ak_ion_get_idev);

int ion_info_open(struct inode *inode, struct file *file)
{
	return single_open(file, ion_proc_show, NULL);
}

int ion_proc_show(struct seq_file *m, void *v)
{
	int i;

	for (i = 0; i < *(int *)(ak_ion + 4); i++) {
		unsigned char *heap = (*(unsigned char ***)(ak_ion + 8))[i];
		unsigned char *data = (*(unsigned char ***)(ak_ion + 12))[i];
		const char *type = *(int *)data == 4 ? "cma" : "prereserved";

		seq_printf(m, "heap-name: %s\nheap-id: %d\nbase-address: 0x%lx\nsize: 0x%x\ntype: %s\n",
			   *(char **)(heap + 0x28), *(int *)(heap + 0x24),
			   *(unsigned long *)(data + 0xc), *(unsigned int *)(data + 0x10), type);
	}
	return 0;
}

int ak_ion_probe(struct platform_device *pdev)
{
	struct device_node *np = pdev->dev.of_node; /* stock: ak_mi_platform_device_get_dev_of_node() */
	struct device_node *child;
	struct ion_device *idev;
	struct ion_heap **heaps;
	unsigned char **heap_data;
	u32 type, base, size, align;
	int i = 0, ret;

	pr_debug("ak_ion: ak_ion_probe entry\n");
	of_property_read_u32(np, "heaps-nr", (u32 *)(ak_ion + 4));
	*(struct ion_heap ***)(ak_ion + 8) = kzalloc(*(u32 *)(ak_ion + 4) * 4, GFP_KERNEL);
	*(unsigned char ***)(ak_ion + 12) = kzalloc(*(u32 *)(ak_ion + 4) * 4, GFP_KERNEL);
	idev = ion_device_create(NULL);
	*(struct ion_device **)ak_ion = idev;
	if (IS_ERR_OR_NULL(idev)) {
		kfree(*(void **)(ak_ion + 8));
		return (int)idev;
	}

	of_reserved_mem_device_init_by_idx(&pdev->dev, pdev->dev.of_node, 0);
	for_each_available_child_of_node(np, child) {
		unsigned char *data;
		struct ion_heap *heap;

		heap_data = *(unsigned char ***)(ak_ion + 12);
		data = kzalloc(28, GFP_KERNEL);
		heap_data[i] = data;
		of_property_read_u32(child, "ion-id", (u32 *)(data + 4));
		of_property_read_u32(child, "ion-type", &type);
		of_property_read_u32(child, "base-address", &base);
		of_property_read_u32(child, "size", &size);
		of_property_read_u32(child, "align", &align);
		*(u32 *)(data + 12) = base;
		*(u32 *)(data + 16) = size;
		*(u32 *)(data + 20) = align;
		if (type == 0)
			*(u32 *)data = 4;
		if (type == 1)
			*(u32 *)data = 2;
		*(const char **)(data + 8) = child->name;
		*(struct device **)(data + 24) = &pdev->dev;
		heaps = *(struct ion_heap ***)(ak_ion + 8);
		heap = ion_heap_create((struct ion_platform_heap *)data);
		heaps[i] = heap;
		if (IS_ERR_OR_NULL(heap)) {
			ret = (int)heap;
			goto err_heaps;
		}
		ion_device_add_heap(*(struct ion_device **)ak_ion, heap);
		i++;
	}
	if (*(int *)(ak_ion + 4) < i) {
		ret = 0;
		goto err_heaps;
	}
	platform_set_drvdata(pdev, *(struct ion_device **)ak_ion);
	*(struct proc_dir_entry **)(ak_ion + 16) = proc_create_data("ion", 0, NULL, &ion_proc_fops, NULL);
	pr_debug("ak_ion: ak_ion_probe exit\n");
	return 0;

err_heaps:
	/* Stock also attempts to destroy non-NULL error pointers. */
	for (i = 0; i < *(int *)(ak_ion + 4); i++) {
		heaps = *(struct ion_heap ***)(ak_ion + 8);
		if (heaps[i])
			ion_heap_destroy(heaps[i]);
	}
	kfree(*(void **)(ak_ion + 8));
	return ret;
}

int ak_ion_remove(struct platform_device *pdev)
{
	void *idev = platform_get_drvdata(pdev);
	int heaps_nr;
	int i;
	void **heaps;
	void **heap_data;

	of_reserved_mem_device_release(&pdev->dev);
	ion_device_destroy(idev);
	heaps_nr = *(int *)(ak_ion + 4);
	if (heaps_nr > 0) {
		heaps = *(void ***)(ak_ion + 8);
		heap_data = *(void ***)(ak_ion + 12);
		for (i = 0; i < heaps_nr; i++) {
			kfree(heap_data[i]);
			ion_heap_destroy(heaps[i]);
		}
	}
	kfree(*(void **)(ak_ion + 12));
	kfree(*(void **)(ak_ion + 8));
	proc_remove(*(struct proc_dir_entry **)(ak_ion + 16));
	return 0;
}

int init_module(void)
{
	return __platform_driver_register(&ak_ion_driver, THIS_MODULE);
}

void cleanup_module(void)
{
	platform_driver_unregister(&ak_ion_driver);
}

const struct file_operations ion_proc_fops = {
	.llseek = seq_lseek,
	.read = seq_read,
	.open = ion_info_open,
	.release = single_release,
};

static const struct of_device_id ak_ion_match_device_table[] = {
	{ .compatible = "anyka,ak39-ion-reserve" },
	{ .compatible = "anyka,ak37d-ion-reserve" },
	{ .compatible = "anyka,ak37e-ion-reserve" },
	{ .compatible = "anyka,ak39ev330-ion-reserve" },
	{ .compatible = "anyka,ak3918av100-ion-reserve" },
	{ .compatible = "anyka,ak3918ev300l-ion-reserve" },
	{ .compatible = "anyka,km01a-ion-reserve" },
	{ .compatible = "anyka,ak3918av130-ion-reserve" },
	{ }
};
MODULE_DEVICE_TABLE(of, ak_ion_match_device_table);

struct platform_driver ak_ion_driver = {
	.probe = ak_ion_probe,
	.remove = ak_ion_remove,
	.driver = {
		.name = "ak-ion",
		.owner = THIS_MODULE,
		.of_match_table = ak_ion_match_device_table,
	},
};

MODULE_AUTHOR("Anyka Microelectronic Ltd.");
MODULE_DESCRIPTION("Anyka ION driver");
MODULE_LICENSE("GPL");
MODULE_VERSION("2.0.00");
