// SPDX-License-Identifier: GPL-2.0
/*
 * ak_mci for the Anyka AK3918AV130, Linux 4.4.
 * Reconstructed from the machine code of the vendor's ak_mci.ko, which is
 * published without its source.
 */
#include <linux/bitops.h>
#include <linux/bug.h>
#include <linux/clk-provider.h>
#include <linux/clk.h>
#include <linux/compiler.h>
#include <linux/delay.h>
#include <linux/device.h>
#include <linux/dma-mapping.h>
#include <linux/err.h>
#include <linux/errno.h>
#include <linux/gpio.h>
#include <linux/gpio/consumer.h>
#include <linux/init.h>
#include <linux/interrupt.h>
#include <linux/io.h>
#include <linux/ioport.h>
#include <linux/irqflags.h>
#include <linux/jiffies.h>
#include <linux/kernel.h>
#include <linux/kobject.h>
#include <linux/lockdep.h>
#include <linux/mmc/core.h>
#include <linux/mmc/host.h>
#include <linux/mmc/sdio.h>
#include <linux/module.h>
#include <linux/of.h>
#include <linux/of_gpio.h>
#include <linux/pinctrl/consumer.h>
#include <linux/pinctrl/devinfo.h>
#include <linux/platform_device.h>
#include <linux/printk.h>
#include <linux/reset.h>
#include <linux/scatterlist.h>
#include <linux/sched.h>
#include <linux/stat.h>
#include <linux/sysfs.h>
#include <linux/timer.h>
#include <linux/types.h>
#include <linux/wait.h>
#include <linux/module.h>
#include <linux/moduleparam.h>

/* The stock variables are local: their names come from the parameters and use. */
static int force_mode;
static struct mmc_host *sdio_mmc_host;
static struct kobject *mmc_en_kobj;
static int power_alway;
static int sdio_clk_mode;
static unsigned int retry_count = 10;

static const char *const akmci_detect_modes[4] = {
	"plugin alway", "clk detect", "gpio detect", "d3 detect",
};

extern const struct attribute_group akmci_attr_group;
extern struct platform_driver akmci_driver;
extern struct mmc_host_ops akmci_ops;
extern u8 l2_alloc(int device);
extern void l2_clr_status(u8 buf_id);
extern void l2_combuf_cpu(unsigned long ram_addr, u8 buf_id, unsigned int bytes, int dir);
extern void l2_combuf_dma(unsigned long ram_addr, u8 buf_id, unsigned int bytes, int dir, int intr);
extern bool l2_combuf_wait_dma_finish(u8 buf_id);
extern void l2_free(int device);
extern void l2_set_dma_callback(u8 buf_id, void (*func)(void *host), void *data);

void akmci_stop_data(void *host);
static int akmci_get_ro(struct mmc_host *host);
void config_plugoff_int(void *host, int enable);
void config_plugin_int(void *host, int enable);
static void akmci_log_data(struct mmc_data *data, u32 status, const char *arg2);
int ak_sdio_rescan(int slot);
void akmci_start_command(void *host, struct mmc_command *cmd);
void akmci_l2xfer(void *host);
void L2DMA_isr(void *host);
void L2DMA_res_isr(void *host);
static int akmci_card_busy(struct mmc_host *host);
static void akmci_enable_sdio_irq(struct mmc_host *host, int enable);
static int akmci_card_present(struct mmc_host *host);
static ssize_t akmci_show_power_status(struct device *dev, struct device_attribute *attr, char *buf);
static ssize_t akmci_show_force_mode(struct device *dev, struct device_attribute *attr, char *buf);
static ssize_t akmci_show_detect_mode(struct device *dev, struct device_attribute *attr, char *buf);
static ssize_t akmci_show_f_max(struct device *dev, struct device_attribute *attr, char *buf);
static ssize_t akmci_show_f_min(struct device *dev, struct device_attribute *attr, char *buf);
static ssize_t akmci_show_mci_mode(struct device *dev, struct device_attribute *attr, char *buf);
static ssize_t akmci_show_bus_width(struct device *dev, struct device_attribute *attr, char *buf);
static ssize_t akmci_show_bus_mode(struct device *dev, struct device_attribute *attr, char *buf);
static ssize_t akmci_show_bus_clock(struct device *dev, struct device_attribute *attr, char *buf);
static ssize_t akmci_show_card_status(struct device *dev, struct device_attribute *attr, char *buf);
static ssize_t mmc_card_pwr_enable_read(void *arg1, u8 *host, char *buf);
static ssize_t akmci_store_f_max(struct device *dev, struct device_attribute *attr, const char *buf, size_t count);
void akmci_pinctrl_idle(void *host);
void akmci_pinctrl_default(void *host);
int akmci_remove(struct platform_device *pdev);
static irqreturn_t akmci_irq(int irq, void *dev_id);
ssize_t mmc_card_pwr_enable_write(struct kobject *kobj, struct kobj_attribute *attr, const char *buf, size_t count);
void akmci_power_off(void *host);
void akmci_power_on(void *host);
void config_pluginoff_detect_mode(void *host);
static void akmci_set_ios(struct mmc_host *mmc, struct mmc_ios *ios);
int akmci_wait_data_complete(void *host);
int akmci_wait_cmd_complete(void *host);
static int akmci_wait_card_busy_complete(void *host);
bool _get_card_status(void *host);
static void akmci_detect_change(void *host);
unsigned int get_card_status(void *host);
static int akmci_probe(struct platform_device *pdev);
static void akmci_hw_reset(struct mmc_host *mmc);
static void akmci_request(struct mmc_host *mmc, struct mmc_request *mrq);
static void akmci_init_sg(u8 *arg1, const u8 *arg2);
static int akmci_next_sg(u8 *arg1);
int __init init_module(void);
void __exit cleanup_module(void);

/* No symbol in the binary and no log string; the name describes what it does.
 * Masks the data interrupts, clears the registers at +0x3c and +0x2c, unmaps
 * the scatterlist and forgets the current data. host is the mmc_host private
 * area: +0x04 mmc_host, +0x08 current data, +0x10 register base, +0xd4 sg_len,
 * +0xd8 sg_ptr, +0xdc offset, +0xf0 flag bits. The unmap is skipped when
 * g_bss_0000 or the word at +0x60 is nonzero. */
void akmci_stop_data(void *host)
{
	void __iomem *base = *(void __iomem **)(host + 0x10);
	struct mmc_data *data;

	writel(0, base + 0x3c);
	writel(0, base + 0x2c);
	writel(readl(base + 0x38) & ~0x304a, base + 0x38);
	clear_bit(2, (unsigned long *)(host + 0xf0));

	if (!force_mode && !*(u32 *)(host + 0x60)) {
		data = *(struct mmc_data **)(host + 0x8);
		if (data->flags & MMC_DATA_WRITE) {
			dma_sync_sg_for_cpu(mmc_dev(*(struct mmc_host **)(host + 0x4)),
					    data->sg, data->sg_len,
					    DMA_TO_DEVICE);
			data = *(struct mmc_data **)(host + 0x8);
			dma_unmap_sg(mmc_dev(*(struct mmc_host **)(host + 0x4)),
				     data->sg, data->sg_len, DMA_TO_DEVICE);
		} else {
			dma_sync_sg_for_cpu(mmc_dev(*(struct mmc_host **)(host + 0x4)),
					    data->sg, data->sg_len,
					    DMA_FROM_DEVICE);
			data = *(struct mmc_data **)(host + 0x8);
			dma_unmap_sg(mmc_dev(*(struct mmc_host **)(host + 0x4)),
				     data->sg, data->sg_len, DMA_FROM_DEVICE);
		}
	}

	*(struct scatterlist **)(host + 0xd8) = NULL;
	*(unsigned int *)(host + 0xd4) = 0;
	*(unsigned int *)(host + 0xdc) = 0;
	*(struct mmc_data **)(host + 0x8) = NULL;
}

/* Callback with no body beyond the return value. The binary never reads the
 * host argument. Returns -ENOSYS (0xffffffda), so get_ro is unsupported. */
static int akmci_get_ro(struct mmc_host *host)
{
	return -ENOSYS;
}

/* No symbol in the binary; named from its "config_plugoff_int" debug record.
 * Sets bit 21 (0x200000) of the register at host+0x10 +0x38 when enable is
 * nonzero, clears it otherwise, with interrupts disabled. host is the
 * mmc_host private area. */
void config_plugoff_int(void *host, int enable)
{
	unsigned long flags;
	void __iomem *base;
	u32 val;

	local_irq_save(flags);

	pr_debug("%s:%s\n", __func__, enable ? "enable" : "disable");

	base = *(void __iomem **)((u8 *)host + 0x10);
	val = readl(base + 0x38);
	if (enable)
		val |= 0x200000;
	else
		val &= 0xffdfffff;
	writel(val, base + 0x38);

	local_irq_restore(flags);
}

/* No symbol in the binary; named from its "config_plugin_int" debug record.
 * Sets bit 20 (0x100000) of the register at host+0x10 +0x38 when enable is
 * nonzero, clears it otherwise, with interrupts disabled. host is the
 * mmc_host private area. */
void config_plugin_int(void *host, int enable)
{
	unsigned long flags;
	void __iomem *base;
	u32 val;

	local_irq_save(flags);

	pr_debug("%s:%s\n", __func__, enable ? "enable" : "disable");

	base = *(void __iomem **)((u8 *)host + 0x10);
	val = readl(base + 0x38);
	if (enable)
		val |= 0x100000;
	else
		val &= 0xffefffff;
	writel(val, base + 0x38);

	local_irq_restore(flags);
}

/* No symbol in the binary; named from its "akmci: data(read|write)" log
 * lines. Logs the status word and the mmc_data block count and block size.
 * Read is MMC_DATA_READ (0x200); write is MMC_DATA_WRITE (0x100). */
static void akmci_log_data(struct mmc_data *data, u32 status,
			   const char *arg2)
{
	if (data->flags & MMC_DATA_READ) {
		printk(KERN_ERR "akmci: data(read) status=0x%x data_blocks=%d             data_blocksize=%d %s\n",
		       status, data->blocks, data->blksz, arg2);
		return;
	}
	if (data->flags & MMC_DATA_WRITE)
		printk(KERN_ERR "akmci: data(write) status=0x%x data_blocks=%d             data_blocksize=%d %s\n",
		       status, data->blocks, data->blksz, arg2);
}

/* Asks the core to rescan the SDIO slot. slot is only logged. Returns
 * -EINVAL when there is no host, or when the host has no card pointer at
 * +0xb0 (the card-missing message). */
int ak_sdio_rescan(int slot)
{
	struct mmc_host *mmc = sdio_mmc_host;

	pr_debug("%s slot:%d\n", __func__, slot);
	if (!mmc) {
		printk(KERN_ERR "invalid mmc, please check the argument\n");
		return -EINVAL;
	}
	/* mmc +0xb0: pointer inside struct mmc_host, NULL when no card */
	if (!*(void **)((u8 *)mmc + 0xb0)) {
		printk(KERN_ERR "%s: error, sdio card not exist! slot:%d\n",
		       __func__, slot);
		return -EINVAL;
	}
	mmc_detect_change(mmc, 0);
	return 0;
}

EXPORT_SYMBOL_GPL(ak_sdio_rescan);

/* No symbol in the binary; the name is the __func__ in its dynamic debug
 * records. host is the mmc_host private area: +0x00 platform_device,
 * +0x0c current command, +0x10 register base. */
void akmci_start_command(void *host, struct mmc_command *cmd)
{
	struct platform_device *pdev = *(struct platform_device **)host;
	void __iomem *base;
	u32 command;

	dev_dbg(&pdev->dev,
		"mci send cmd: op %i arg 0x%08x         flags 0x%08x.%s data.\n",
		cmd->opcode, cmd->arg, cmd->flags,
		cmd->data ? "contain" : "no");

	base = *(void __iomem **)(host + 0x10);
	/* argument register */
	writel(cmd->arg, base + 0x8);
	/* interrupt mask: response CRC fail, response timeout, response end,
	 * command sent */
	writel(readl(base + 0x38) | 0x35, base + 0x38);

	if (cmd->flags & (MMC_RSP_SPI_BUSY | MMC_RSP_BUSY)) {
		dev_dbg(&pdev->dev, "R1B opcode:%d,data0 interrupt enable\n",
			cmd->opcode);
		base = *(void __iomem **)(host + 0x10);
		/* interrupt mask: data0 rising */
		writel(readl(base + 0x38) | 0x800000, base + 0x38);
	}

	command = (cmd->opcode & 0x3f) << 1;
	if (!(cmd->flags & MMC_RSP_PRESENT))
		command |= 0x1;		/* CPSM enable */
	else if (!(cmd->flags & MMC_RSP_136))
		command |= 0x81;	/* enable, response */
	else
		command |= 0x181;	/* enable, long response */

	if (cmd->data)
		command |= 0x800;	/* with data */

	/* I/O abort: function 0 write to the SDIO CCCR abort register.
	 * Suspected vendor quirk: the opcode is not checked, so any command
	 * with such an argument gets the bit. */
	if (!(cmd->arg & 0x70000000) &&
	    ((cmd->arg >> 9) & 0x1ffff) == SDIO_CCCR_ABORT)
		command |= 0x2000;

	*(struct mmc_command **)(host + 0xc) = cmd;
	/* response CRC no-check (0x400), response wait cycles (0xff0000) */
	writel(command | 0xff0400, *(void __iomem **)(host + 0x10) + 0xc);
}

/* No symbol in the binary; the name is the __func__ in its dynamic debug
 * records. Transfers the rest of the current scatterlist entry through the L2
 * buffer. host is the mmc_host private area: +0x00 platform_device, +0x08
 * current data, +0x64 error flag, +0x70 L2 buffer id, +0xd0 data_xfered,
 * +0xd4 sg_len, +0xd8 sg_ptr, +0xdc offset in the entry. */
void akmci_l2xfer(void *host)
{
	struct platform_device *pdev = *(struct platform_device **)host;
	int write = ((*(struct mmc_data **)(host + 0x8))->flags &
		     MMC_DATA_WRITE) ? 1 : 0;
	struct scatterlist *sg = *(struct scatterlist **)(host + 0xd8);
	unsigned int len = sg->length - *(u32 *)(host + 0xdc);
	unsigned long addr;

	if (!len) {
		dev_dbg(&pdev->dev, "##akmci_l2xfer %s xferlen==0\n",
			write ? "write" : "read");
		return;
	}

	if (!force_mode && len >= 512 && !(len & 511)) {
		/* DMA mode: the whole rest of the entry */
		addr = sg->dma_address + *(u32 *)(host + 0xdc);
		*(u32 *)(host + 0xdc) = sg->length;
		*(u32 *)(host + 0xd0) += len;

		if (*(unsigned int *)(host + 0xd4) > 1) {
			dev_dbg(&pdev->dev, "##sg_num>1, set dam callback\n");
			l2_set_dma_callback(*(u8 *)(host + 0x70), L2DMA_isr,
					    host);
			l2_combuf_dma(addr, *(u8 *)(host + 0x70), len, write,
				      1);
		} else {
			dev_dbg(&pdev->dev, "##sg_num==1\n");
			l2_combuf_dma(addr, *(u8 *)(host + 0x70), len, write,
				      0);
		}
	} else if (!force_mode && len > 512 && (len & 511)) {
		dev_dbg(&pdev->dev,
			"##akmci transfer data: DMA AND CPU mode.\n");
		addr = (*(struct scatterlist **)(host + 0xd8))->dma_address +
		       *(u32 *)(host + 0xdc);

		/* DMA an aligned part now; L2DMA_res_isr sends the rest */
		if (len > 8192) {
			len &= ~511;
		} else if (len < 8192 && (len & 63)) {
			len &= ~63;
		} else {
			*(u32 *)(host + 0xdc) += len;
			*(u32 *)(host + 0xd0) += len;
			l2_combuf_dma(addr, *(u8 *)(host + 0x70), len, write,
				      0);
			goto done;
		}
		*(u32 *)(host + 0xdc) += len;
		*(u32 *)(host + 0xd0) += len;
		l2_set_dma_callback(*(u8 *)(host + 0x70), L2DMA_res_isr, host);
		l2_combuf_dma(addr, *(u8 *)(host + 0x70), len, write, 1);
	} else {
		dev_dbg(&pdev->dev, "##akmci transfer data: CPU mode.\n");
		sg = *(struct scatterlist **)(host + 0xd8);
		addr = (unsigned long)sg_virt(sg) + *(u32 *)(host + 0xdc);
		*(u32 *)(host + 0xdc) += len;
		*(u32 *)(host + 0xd0) += len;
		l2_combuf_cpu(addr, *(u8 *)(host + 0x70), len, write);
	}

done:
	if (*(int *)(host + 0x64) > 0)
		dev_dbg(&pdev->dev,
			"mci_xfer transfered: xferptr = 0x%p,             xfer_offset=%d, xfer_bytes=%d\n",
			sg_virt(*(struct scatterlist **)(host + 0xd8)) +
			*(u32 *)(host + 0xdc),
			*(u32 *)(host + 0xdc), *(u32 *)(host + 0xd0));
}

/* L2 DMA interrupt. Advances host->sg_ptr to the next scatterlist entry and
 * counts host->sg_len down. Clears the offset at +0xdc. While entries remain,
 * starts the next transfer. host is the mmc_host private area: +0x00
 * platform_device, +0xd4 sg_len, +0xd8 sg_ptr, +0xdc offset. */
void L2DMA_isr(void *host)
{
	struct platform_device *pdev = *(struct platform_device **)host;
	struct scatterlist *sg;
	unsigned int sg_len;

	if (!*(struct scatterlist **)(host + 0xd8)) {
		dev_err(&pdev->dev, "##L2DMA_isr host->sg_ptr==null\n");
		return;
	}

	sg = sg_next(*(struct scatterlist **)(host + 0xd8));
	*(struct scatterlist **)(host + 0xd8) = sg;
	sg_len = *(unsigned int *)(host + 0xd4) - 1;
	*(unsigned int *)(host + 0xd4) = sg_len;
	*(unsigned int *)(host + 0xdc) = 0;
	if (sg_len == 0)
		return;

	/* The stock call passes the decremented sg_len as its only vararg. */
	dev_dbg(&pdev->dev, "###L2DMA_isr host->sg_len: %u\n", sg_len);
	akmci_l2xfer(host);
}

void L2DMA_res_isr(void *host)
{
	if (*(u32 *)((u8 *)host + 0x8) == 0) {
		struct platform_device *pdev = *(struct platform_device **)host;

		dev_err(&pdev->dev, "##L2DMA_res_isr host->data==null\n");
		return;
	}
	akmci_l2xfer(host);
}

/* Returns the inverse of bit 25 of the register at host->private->+0x10 + 0x34,
 * read with interrupts disabled (local_irq_save/restore in the binary). */
static int akmci_card_busy(struct mmc_host *host)
{
	void *priv;
	unsigned long flags;
	u32 status;

	/* stock: ak_mi_mmc_host_get_private() returns host->private */
	priv = mmc_priv(host);
	local_irq_save(flags);
	status = *(u32 *)(*(u8 **)((u8 *)priv + 0x10) + 0x34);
	local_irq_restore(flags);
	return ((status >> 25) ^ 1) & 1;
}

/* Sets or clears the SDIO card interrupt. The debug line is printed first, then
 * the registers are changed with interrupts masked (local_irq_save/restore in
 * the binary). The pseudo-C left out the interrupt masking.
 * stock: ak_mi_mmc_host_get_private() returns host->private */
static void akmci_enable_sdio_irq(struct mmc_host *host, int enable)
{
	void *priv = mmc_priv(host);
	struct platform_device *pdev = *(struct platform_device **)priv;
	void __iomem *base;
	unsigned long flags;
	u32 ctrl;

	dev_dbg(&pdev->dev, "%s the sdio interrupt.\n",
		enable ? "enable" : "disable");

	local_irq_save(flags);
	base = *(void __iomem **)((u8 *)priv + 0x10);
	if (enable) {
		writel(readl(base + 0x00) & ~0x100, base + 0x00);
		writel((readl(base + 0x38) & ~0x20000) | 0xc0000, base + 0x38);
		/* pulse bit 14 of the register at +0x0c: set, then clear */
		ctrl = readl(base + 0x0c);
		writel(ctrl | 0x4000, base + 0x0c);
		writel(ctrl & ~0x4000, base + 0x0c);
	} else {
		writel(readl(base + 0x38) & ~0x80000, base + 0x38);
	}
	local_irq_restore(flags);
}

/* Returns whether the card status word in the host private area is nonzero.
 * The stock passes its own argument straight to the helper. */
static int akmci_card_present(struct mmc_host *host)
{
	u8 *priv;

	/* stock: ak_mi_mmc_host_get_private() returns host->private */
	priv = mmc_priv(host);
	pr_debug("akmci_card_present, card_pwr_en=%d,         card_status=%d(1=CARD_PLUGED, 0=CARD_UNPLUGED)\n",
		 1, *(u32 *)(priv + 0x74));
	return *(u32 *)(priv + 0x74) != 0;
}

/* sysfs show: "power_on" when the power state word at dev->driver_data+0x318
 * is 1, otherwise "power_off". The stock reads that field directly, without
 * ak_mi_mmc_host_get_private(). Returns sprintf()'s result. */
static ssize_t akmci_show_power_status(struct device *dev,
				       struct device_attribute *attr, char *buf)
{
	const char *state = "power_on";

	if (*(u32 *)((u8 *)dev->driver_data + 0x318) != 1)
		state = "power_off";
	return sprintf(buf, "%s\n", state);
}

/* sysfs show: prints the force_mode flag. The binary returns sprintf()'s result. */
static ssize_t akmci_show_force_mode(struct device *dev,
				     struct device_attribute *attr, char *buf)
{
	return sprintf(buf, "force_mode:%d\n", force_mode);
}

/* sysfs show of the detect mode at priv+0x5c: 0 non-removable, 1 clk, 2 gpio,
 * 3 d3, anything else detect_mode_error. Returns sprintf()'s result. */
static ssize_t akmci_show_detect_mode(struct device *dev,
				      struct device_attribute *attr, char *buf)
{
	void *priv;
	int mode;

	/* stock: ak_mi_mmc_host_get_private() returns host->private */
	priv = mmc_priv(dev_get_drvdata(dev));
	mode = *(int *)((u8 *)priv + 0x5c);

	if (mode == 0)
		return sprintf(buf, "%s\n", "non-removable");
	if (mode == 1)
		return sprintf(buf, "%s\n", "clk_detect_mode");
	if (mode == 2)
		return sprintf(buf, "%s\n", "gpio_detect_mode");
	if (mode == 3)
		return sprintf(buf, "%s\n", "d3_detect_mode");
	return sprintf(buf, "%s\n", "detect_mode_error");
}

/* sysfs show: the value at (mmc_priv(host)->+4)->+0x14 in Hz. */
static ssize_t akmci_show_f_max(struct device *dev, struct device_attribute *attr,
				char *buf)
{
	void *priv;
	u8 *sub;

	/* stock: ak_mi_mmc_host_get_private() returns host->private */
	priv = mmc_priv(dev->driver_data);
	sub = *(u8 **)((u8 *)priv + 0x4);
	return sprintf(buf, "%uHz\n", *(u32 *)(sub + 0x14));
}

/* sysfs show: the value at (mmc_priv(host)->+4)->+0x10 in Hz. */
static ssize_t akmci_show_f_min(struct device *dev, struct device_attribute *attr,
				char *buf)
{
	void *priv;
	u8 *sub;

	/* stock: ak_mi_mmc_host_get_private() returns host->private */
	priv = mmc_priv(dev->driver_data);
	sub = *(u8 **)((u8 *)priv + 0x4);
	return sprintf(buf, "%uHz\n", *(u32 *)(sub + 0x10));
}

/* sysfs show: mode byte at mmc_priv(host)+0x78. 1 is "sdio_mode", 0 is
 * "sd_mode", 2 is "mmc_mode", anything else is "mci_mode_error".
 * Returns sprintf()'s result. */
static ssize_t akmci_show_mci_mode(struct device *dev,
				   struct device_attribute *attr, char *buf)
{
	u8 *priv;

	/* stock: ak_mi_mmc_host_get_private() returns host->private */
	priv = mmc_priv(dev->driver_data);
	if (priv[0x78] == 1)
		return sprintf(buf, "%s\n", "sdio_mode");
	if (priv[0x78] == 0)
		return sprintf(buf, "%s\n", "sd_mode");
	return sprintf(buf, "%s\n",
		       priv[0x78] == 2 ? "mmc_mode" : "mci_mode_error");
}

/* sysfs show: bus width byte at mmc_priv(host)+0x21. 0 is "bus_width_1",
 * 2 is "bus_width_4", 3 is "bus_width_8", anything else is
 * "bus_width_error". Returns sprintf()'s result. */
static ssize_t akmci_show_bus_width(struct device *dev,
				    struct device_attribute *attr, char *buf)
{
	u8 *priv;

	/* stock: ak_mi_mmc_host_get_private() returns host->private */
	priv = mmc_priv(dev->driver_data);
	if (priv[0x21] == 0)
		return sprintf(buf, "%s\n", "bus_width_1");
	if (priv[0x21] == 2)
		return sprintf(buf, "%s\n", "bus_width_4");
	return sprintf(buf, "%s\n",
		       priv[0x21] == 3 ? "bus_width_8" : "bus_width_error");
}

/* sysfs show: bus mode byte at mmc_priv(host)+0x20. 1 is open-drain, 2 is
 * push-pull, anything else is an error string. Returns sprintf()'s result. */
static ssize_t akmci_show_bus_mode(struct device *dev,
				   struct device_attribute *attr, char *buf)
{
	u8 *priv;

	/* stock: ak_mi_mmc_host_get_private() returns host->private */
	priv = mmc_priv(dev->driver_data);
	if (priv[0x20] == 1)
		return sprintf(buf, "%s\n", "busmode_opendrain");
	return sprintf(buf, "%s\n",
		       priv[0x20] == 2 ? "busmode_pushpull" : "busmode_error");
}

/* sysfs show: the word at mmc_priv(host)+0x24 in Hz. */
static ssize_t akmci_show_bus_clock(struct device *dev, struct device_attribute *attr,
				    char *buf)
{
	void *priv;

	/* stock: ak_mi_mmc_host_get_private() returns host->private */
	priv = mmc_priv(dev->driver_data);
	return sprintf(buf, "%uHz\n", *(u32 *)((u8 *)priv + 0x24));
}

/* sysfs show: logs retry_count, then prints the card state word at
 * dev->driver_data+0x294: 1 is "card_pluged!", 0 is "card_unpluged!", any
 * other value is "card_status_error!". Returns sprintf()'s result. */
static ssize_t akmci_show_card_status(struct device *dev,
				      struct device_attribute *attr, char *buf)
{
	u8 *host = dev->driver_data;

	printk(KERN_INFO "retry_count = %d\n", retry_count);
	if (*(u32 *)(host + 0x294) == 1)
		return sprintf(buf, "%s\n", "card_pluged!");
	return sprintf(buf, "%s\n",
		       *(u32 *)(host + 0x294) == 0 ? "card_unpluged!"
						   : "card_status_error!");
}

/* sysfs-style read of the gpio_power state of the host: prints the power_invert
 * byte at +0x18 and the value word at +0x14, returns sprintf() of their XOR. */
static ssize_t mmc_card_pwr_enable_read(void *arg1, u8 *host, char *buf)
{
	printk(KERN_INFO "host->gpio_power.power_invert=%d, host->gpio_power.value=%d\n",
	       host[0x18], *(u32 *)(host + 0x14));
	return sprintf(buf, "%u\n", host[0x18] ^ *(u32 *)(host + 0x14));
}

/* sysfs store for f_max. Parses a frequency in Hz, warns above 50 MHz, and
 * clamps it to half of the value at priv+0x18. Stores the result at host+0x14
 * and returns count. The sscanf() result is not checked (suspected vendor
 * bug): on a bad string, freq keeps its uninitialised value. The show side
 * reads f_max through priv+0x4 instead of host+0x14. */
static ssize_t akmci_store_f_max(struct device *dev, struct device_attribute *attr,
				 const char *buf, size_t count)
{
	struct mmc_host *host = dev_get_drvdata(dev);
	void *priv;
	unsigned int freq;
	unsigned int limit;

	/* stock: ak_mi_mmc_host_get_private() returns host->private */
	priv = mmc_priv(host);
	sscanf(buf, "%u", &freq);
	if (freq > 50000000)
		printk(KERN_ERR "mmc max frequecy is 50MHz\n");

	limit = *(u32 *)((u8 *)priv + 0x18) >> 1;
	if (freq <= limit)
		limit = freq;
	*(u32 *)((u8 *)host + 0x14) = limit;
	return count;
}

/* Selects the "idle" pinctrl state of the host's platform device. host is the
 * mmc_host private area: +0x00 platform_device. Logs when there is no idle
 * state. The name comes from the log string "akmci_pinctrl_idle". */
void akmci_pinctrl_idle(void *host)
{
	struct platform_device *pdev = *(struct platform_device **)host;
	struct dev_pin_info *pins;
	struct pinctrl_state *state;

	/* stock: ak_mi_platform_device_get_dev_pins(pdev) */
	pins = pdev->dev.pins;
	if (pins == NULL)
		return;
	state = pinctrl_lookup_state(pins->p, "idle");
	if (!IS_ERR(state)) {
		pinctrl_select_state(pins->p, state);
		return;
	}
	printk(KERN_ERR "%s no idle state\n", "akmci_pinctrl_idle");
}

/* Selects the "default" pinctrl state of the host's platform device. host is
 * the mmc_host private area: +0x00 platform_device. */
void akmci_pinctrl_default(void *host)
{
	struct platform_device *pdev = *(struct platform_device **)host;
	struct dev_pin_info *pins;
	struct pinctrl_state *state;

	/* stock: ak_mi_platform_device_get_dev_pins() returns pdev->dev.pins */
	pins = pdev->dev.pins;
	if (!pins)
		return;

	state = pinctrl_lookup_state(pins->p, "default");
	if (!IS_ERR(state)) {
		pinctrl_select_state(pins->p, state);
		return;
	}
	printk(KERN_ERR "%s no default state\n", "akmci_pinctrl_default");
}

int akmci_remove(struct platform_device *pdev)
{
	struct mmc_host *mmc = dev_get_drvdata(&pdev->dev);
	void *priv;
	struct clk *clk;

	/* stock: ak_mi_mmc_host_get_private() returns host->private */
	priv = mmc_priv(mmc);

	sysfs_remove_group(&pdev->dev.kobj, &akmci_attr_group);
	if (*(int *)((u8 *)priv + 0x5c) == 2)
		del_timer((struct timer_list *)((u8 *)priv + 0xb4));
	mmc_remove_host(mmc);

	clk = *(struct clk **)((u8 *)priv + 0x14);
	if (!IS_ERR(clk) && __clk_is_enabled(clk)) {
		clk_disable(clk);
		clk_unprepare(clk);
	}

	akmci_pinctrl_idle(priv);

	if (*(int *)((u8 *)priv + 0x40) >= 0)
		sysfs_remove_file_ns(mmc_en_kobj,
				     &((struct kobj_attribute *)((u8 *)priv + 0x30))->attr,
				     NULL);
	mmc_free_host(*(struct mmc_host **)((u8 *)priv + 0x4));
	return 0;
}

/* Interrupt handler. dev_id is the mmc_host private area: +0x00
 * platform_device, +0x04 mmc_host, +0x08 current data, +0x0c current command,
 * +0x10 register base, +0x74 card status, +0x7c card detect delay in ms,
 * +0xe4 data wait queue, +0xec saved interrupt status, +0xf0 flag bits
 * (bit 1: command, bit 2: data, bit 4: data0 busy). */
static irqreturn_t akmci_irq(int irq, void *dev_id)
{
	void *host = dev_id;
	struct platform_device *pdev = *(struct platform_device **)host;
	unsigned long flags;
	u32 status;

	local_irq_save(flags);
	status = readl(*(void __iomem **)(host + 0x10) + 0x34);
	dev_dbg(&pdev->dev, "###akmci_irq status(0x34) : 0x%x\n", status);
	local_irq_restore(flags);

	if (status & 0x20000) {		/* SDIO interrupt */
		mmc_signal_sdio_irq(*(struct mmc_host **)(host + 0x4));
		*(u32 *)(host + 0xec) |= status;
	}

	if ((status & 0x35) && *(void **)(host + 0xc)) {
		*(u32 *)(host + 0xec) = status;
		set_bit(1, (unsigned long *)(host + 0xf0));
	}

	if (status & 0x800000) {	/* data0 busy */
		*(u32 *)(host + 0xec) = status;
		set_bit(4, (unsigned long *)(host + 0xf0));
	}

	if ((status & 0x4a) && *(void **)(host + 0x8)) {
		*(u32 *)(host + 0xec) = status;
		set_bit(2, (unsigned long *)(host + 0xf0));
		wake_up((wait_queue_head_t *)(host + 0xe4));
	}

	/* Card detect. Bit 22 is the detect level: nonzero means present. */
	if (status & 0x200000) {
		dev_dbg(&pdev->dev, "###akmci_irq %s irq generated\n",
			"plugoff");
		if (!(status & 0x400000)) {
			*(int *)(host + 0x74) = 0;
			config_plugoff_int(host, 0);
			config_plugin_int(host, 1);
			mmc_detect_change(*(struct mmc_host **)(host + 0x4),
					  msecs_to_jiffies(*(u32 *)(host + 0x7c)));
		}
	} else if (status & 0x100000) {
		dev_dbg(&pdev->dev, "###akmci_irq %s irq generated\n",
			"plugin");
		if (status & 0x400000) {
			*(int *)(host + 0x74) = 1;
			config_plugoff_int(host, 1);
			config_plugin_int(host, 0);
			mmc_detect_change(*(struct mmc_host **)(host + 0x4),
					  msecs_to_jiffies(*(u32 *)(host + 0x7c)));
		}
	}

	return IRQ_HANDLED;
}

/* sysfs store. attr is embedded in the host private area at +0x30:
 * host +0x04 mmc_host, +0x40 power gpio, +0x44 gpio value, +0x48 invert byte,
 * +0x74 card status, +0x78 slot type byte, +0xf8 power state. */
ssize_t mmc_card_pwr_enable_write(struct kobject *kobj,
				  struct kobj_attribute *attr,
				  const char *buf, size_t count)
{
	void *host = (void *)attr - 0x30;
	unsigned int on;
	unsigned int value;

	/* Suspected vendor bug: the result is not checked, so "on" is
	 * uninitialised if buf holds no number. */
	sscanf(buf, "%u", &on);
	value = *(u8 *)(host + 0x48);
	if (on)
		value ^= 1;
	*(unsigned int *)(host + 0x44) = value;

	printk(KERN_INFO "%s %s using gpio%d with gpio_val %d.",
	       on ? "enable" : "disable",
	       *(u8 *)(host + 0x78) == 0 ? "tf_card circuit" :
	       *(u8 *)(host + 0x78) == 1 ? "sdio_card circuit" :
					   "mmc_card circuit",
	       *(int *)(host + 0x40), value);

	if (*(int *)(host + 0x74) == 1) {
		gpio_direction_output(*(int *)(host + 0x40),
				      *(unsigned int *)(host + 0x44));
		if (on) {
			akmci_pinctrl_default(host);
			*(int *)(host + 0xf8) = 1;
		} else {
			akmci_pinctrl_idle(host);
			*(int *)(host + 0xf8) = 0;
		}
	}

	mmc_detect_change(*(struct mmc_host **)(host + 0x4), 30);
	return count;
}

/* No symbol in the binary; named after its "mci power off" message, the
 * counterpart of akmci_power_on(). host is the mmc_host private area:
 * +0x00 platform_device, +0x40 power gpio, +0x48 gpio "power-inverted" byte,
 * +0xf8 power state (1 = on). */
void akmci_power_off(void *host)
{
	struct platform_device *pdev = *(struct platform_device **)host;
	int gpio = *(int *)(host + 0x40);
	struct gpio_desc *desc;

	if (gpio < 0)
		return;
	if (*(int *)(host + 0xf8) == 0)
		return;

	desc = gpio_to_desc(gpio);
	gpiod_direction_output_raw(desc, *(u8 *)(host + 0x48));
	*(int *)(host + 0xf8) = 0;
	dev_info(&pdev->dev, "mci power off, power pins:%d\n", gpio);
}

/* No symbol in the binary; named from its "mci power on" message.
 * host is the mmc_host private area: +0x00 platform_device, +0x40 power gpio,
 * +0x48 gpio "power-inverted" byte, +0xf8 power state (1 = on). */
void akmci_power_on(void *host)
{
	if (*(int *)(host + 0x40) < 0)
		return;
	if (*(int *)(host + 0xf8) == 1)
		return;

	gpio_direction_output(*(int *)(host + 0x40),
			      *(u8 *)(host + 0x48) ^ 1);
	*(int *)(host + 0xf8) = 1;
	mdelay(1);
	dev_info(&(*(struct platform_device **)host)->dev,
		 "mci power on, power pins:%d\n", *(int *)(host + 0x40));
}

/* No symbol in the binary; named from its "config_pluginoff_detect_mode"
 * debug record. Acts only in detect modes 1 and 3 (host +0x5c). With
 * interrupts disabled it rewrites the register at +0x44 of the register base
 * at host+0x10: the upper half gets the mode's bits, the low half is set to
 * 0x00ff. In mode 3 it also powers the card on (akmci_power_on() is called
 * with interrupts still disabled, although it busy-waits with mdelay(1)).
 * host is the mmc_host private area. */
void config_pluginoff_detect_mode(void *host)
{
	unsigned long flags;
	u32 reg;

	if ((*(u32 *)((u8 *)host + 0x5c) & 0xfffffffd) != 1)
		return;

	local_irq_save(flags);

	reg = readl(*(void __iomem **)((u8 *)host + 0x10) + 0x44);
	pr_debug("%s, MCI_PLUGINOFF_REG0:%x-->\n", __func__, reg);

	if (*(u32 *)((u8 *)host + 0x5c) == 1) {
		reg = (reg & 0xf6ffffff) | 0x2000000;
	} else if (*(u32 *)((u8 *)host + 0x5c) == 3) {
		reg = (reg & 0xfdffffff) | 0x5000000;
		power_alway = 1;
		akmci_power_on(host);
	}
	writel((reg & 0xffff0000) | 0xff,
	       *(void __iomem **)((u8 *)host + 0x10) + 0x44);

	local_irq_restore(flags);
}

/* .set_ios callback. The mmc_host private area holds: +0x00 platform_device,
 * +0x10 register base, +0x18 controller input clock in Hz, +0x20 bus mode
 * byte, +0x21 bus width byte, +0x24 current bus clock in Hz, +0x5c detect
 * mode, +0x6c copy of the clock register, +0x78 card mode byte (0 sd, 1 sdio,
 * 2 mmc).
 *
 * Uncertain: the hardware meaning of bits 16, 17 and 19 of register +0x4 and
 * of bits 24 and 25 of register +0x44 is not named by anything in the binary.
 * Bits 24 and 25 are the ones config_pluginoff_detect_mode() sets up. */
static void akmci_set_ios(struct mmc_host *mmc, struct mmc_ios *ios)
{
	/* stock: ak_mi_mmc_host_get_private() returns host->private */
	void *host = mmc_priv(mmc);
	struct platform_device *pdev = *(struct platform_device **)host;
	unsigned int clock = ios->clock;
	unsigned long flags;
	void __iomem *base;
	u32 reg;

	switch (ios->power_mode) {
	case MMC_POWER_ON:
		dev_dbg(&pdev->dev, "<%s> mci power on.\n", __func__);
		akmci_pinctrl_default(host);
		break;

	case MMC_POWER_UP:
		dev_dbg(&pdev->dev, "<%s> mci power up.\n", __func__);
		akmci_power_on(host);
		break;

	case MMC_POWER_OFF:
		dev_dbg(&pdev->dev, "<%s> mci power off.\n", __func__);

		if (*(int *)(host + 0x5c) == 3) {
			local_irq_save(flags);
			base = *(void __iomem **)(host + 0x10);
			writel(readl(base + 0x44) & ~0x3000000, base + 0x44);
			local_irq_restore(flags);
		}

		akmci_pinctrl_idle(host);

		if (*(int *)(host + 0x5c) != 0) {
			akmci_power_off(host);

			if (*(int *)(host + 0x5c) == 3) {
				akmci_power_on(host);

				/* detect modes 1 and 3 */
				if ((*(unsigned int *)(host + 0x5c) & ~2u) == 1) {
					local_irq_save(flags);
					base = *(void __iomem **)(host + 0x10);
					reg = readl(base + 0x44);
					if (*(int *)(host + 0x5c) == 1)
						reg = (reg & ~0x1000000) | 0x2000000;
					else if (*(int *)(host + 0x5c) == 3)
						reg = (reg & ~0x2000000) | 0x1000000;
					writel(reg, base + 0x44);
					local_irq_restore(flags);
				}
			}
		}

		if (power_alway == 1)
			akmci_power_on(host);
		break;

	default:
		break;
	}

	*(u8 *)(host + 0x20) = ios->bus_mode;
	*(u8 *)(host + 0x21) = ios->bus_width;
	dev_dbg(&pdev->dev,
		"ios->bus_mode = %d, ios->bus_width =%d,         ios->clock=%u\n",
		ios->bus_mode, ios->bus_width, ios->clock);

	if (ios->clock != *(unsigned int *)(host + 0x24)) {
		if (ios->clock == 0) {
			base = *(void __iomem **)(host + 0x10);
			reg = readl(base + 0x4) & ~0x10000;
			writel(reg, base + 0x4);
			*(unsigned int *)(host + 0x24) = 0;
		} else {
			unsigned long gclk;
			unsigned int div, div_l, div_h;

			base = *(void __iomem **)(host + 0x10);
			reg = readl(base + 0x4);
			if (ios->timing == MMC_TIMING_SD_HS)
				reg &= ~0x80000;
			if (*(u8 *)(host + 0x78) == 1 && sdio_clk_mode != 0)
				reg |= 0x10000;
			else
				reg |= 0x30000;
			reg &= 0xffff0000;

			gclk = *(unsigned long *)(host + 0x18);
			div = gclk / ios->clock;
			if (gclk % ios->clock)
				div++;

			/* Suspected vendor bug: div is 1 when ios->clock >=
			 * gclk, and div - 2 then wraps around. */
			div_h = (div - 2) / 2;
			div_l = (div - 2) - div_h;
			reg |= (div_l & 0xff) | ((div_h & 0xff) << 8);
			writel(reg, base + 0x4);

			*(unsigned int *)(host + 0x24) = gclk / div;
			dev_info(&pdev->dev,
				 "gclk = %lu Hz. div_l=%u, div_h=%u\n",
				 gclk, div_l, div_h);
			dev_info(&pdev->dev,
				 "ios->clock = %u Hz. host->bus_clock = %u Hz\n",
				 ios->clock, *(unsigned int *)(host + 0x24));
		}
		*(u32 *)(host + 0x6c) = reg;
	}

	/* Clear bit 17 for at least 1 ms while the bus runs at 400 kHz or
	 * less, unless the card is sdio with sdio_clk_mode set. */
	if ((*(u8 *)(host + 0x78) & 0xfd) == 0 ||
	    (*(u8 *)(host + 0x78) == 1 && sdio_clk_mode == 0)) {
		if (clock > 0 && clock <= 400000 &&
		    ios->power_mode == MMC_POWER_ON) {
			local_irq_save(flags);
			base = *(void __iomem **)(host + 0x10);
			writel(readl(base + 0x4) & ~0x20000, base + 0x4);
			local_irq_restore(flags);

			msleep(1);

			local_irq_save(flags);
			base = *(void __iomem **)(host + 0x10);
			writel(readl(base + 0x4) | 0x20000, base + 0x4);
			local_irq_restore(flags);
		}
	}
}

/* No symbol in the binary; the name is the __func__ in its dynamic debug
 * record. host is the mmc_host private area: +0x00 platform_device, +0x08
 * current data, +0x10 register base, +0x64 error flag, +0x70 L2 buffer id,
 * +0xd0 data_xfered, +0xe0 size, +0xe4 data wait queue, +0xec saved interrupt
 * status, +0xf0 flag bits (bit 2: data interrupt seen). */
int akmci_wait_data_complete(void *host)
{
	struct platform_device *pdev = *(struct platform_device **)host;
	struct mmc_data *data = *(struct mmc_data **)(host + 0x8);
	void __iomem *base;
	u32 status;
	long time_left;

	time_left = wait_event_timeout(*(wait_queue_head_t *)(host + 0xe4),
				       test_bit(2, (unsigned long *)(host + 0xf0)),
				       msecs_to_jiffies(5000));

	base = *(void __iomem **)(host + 0x10);
	/* mask off the data interrupts */
	writel(readl(base + 0x38) & ~0x304a, base + 0x38);

	if (time_left <= 0) {
		dev_err(&pdev->dev,
			"##wait data %s complete is timeout host->size:%u,             host->data_xfered: %u!\n",
			((*(struct mmc_data **)(host + 0x8))->flags &
			 MMC_DATA_WRITE) ? "write" : "read",
			*(u32 *)(host + 0xe0), *(u32 *)(host + 0xd0));
		status = 0x8;	/* handled as a data timeout */
	} else {
		status = *(u32 *)(host + 0xec);
		dev_dbg(&pdev->dev,
			"##wait data %s complete! host->size: %u,             host->data_xfered: %u!\n",
			((*(struct mmc_data **)(host + 0x8))->flags &
			 MMC_DATA_WRITE) ? "write" : "read",
			*(u32 *)(host + 0xe0), *(u32 *)(host + 0xd0));

		if (status & 0x40) {
			/* Suspected vendor bug: a failed L2 DMA wait still
			 * returns success. */
			if (!force_mode &&
			    !l2_combuf_wait_dma_finish(*(u8 *)(host + 0x70))) {
				clear_bit(2, (unsigned long *)(host + 0xf0));
				return 0;
			}

			if (data->flags & MMC_DATA_WRITE)
				l2_clr_status(*(u8 *)(host + 0x70));

			if (*(u32 *)(host + 0xe0) != *(u32 *)(host + 0xd0) &&
			    !force_mode) {
				u32 size = *(u32 *)(host + 0xe0);

				if ((size >= 512 && !(size & 511)) ||
				    (size > 512 && (size & 511))) {
					dev_err(&pdev->dev,
						"## %s host->size : %u ,                     host->data_xfered : %u wait...\n",
						((*(struct mmc_data **)(host + 0x8))->flags &
						 MMC_DATA_WRITE) ? "write" : "read",
						size, *(u32 *)(host + 0xd0));
					while (*(u32 *)(host + 0xd0) !=
					       *(u32 *)(host + 0xe0))
						schedule();
				}
			}
			goto out;
		} else if (!(status & 0xa)) {
			/* Returns with flag bit 2 still set and data->error
			 * unchanged. */
			akmci_log_data(data, status, "transfer data err!");
			return -EIO;
		}
	}

	if (status & 0x2) {
		data->error = -EILSEQ;
		akmci_log_data(data, status, "illeage byte sequence");
		*(u32 *)(host + 0x64) = 1;
		clear_bit(2, (unsigned long *)(host + 0xf0));
		return -EILSEQ;
	}
	if (status & 0x8) {
		data->error = -ETIMEDOUT;
		akmci_log_data(data, status, "transfer timeout");
		*(u32 *)(host + 0x64) = 1;
		clear_bit(2, (unsigned long *)(host + 0xf0));
		return -ETIMEDOUT;
	}

out:
	clear_bit(2, (unsigned long *)(host + 0xf0));
	return 0;
}

/* No symbol in the binary; the name is the __func__ in its dynamic debug
 * records. host is the mmc_host private area: +0x00 platform_device,
 * +0x0c current command, +0x10 register base, +0xec saved interrupt status,
 * +0xf0 flag bits (bit 1: command interrupt seen). */
int akmci_wait_cmd_complete(void *host)
{
	struct platform_device *pdev = *(struct platform_device **)host;
	struct mmc_command *cmd = *(struct mmc_command **)(host + 0xc);
	unsigned long timeout = jiffies + msecs_to_jiffies(5000);
	unsigned long flags;
	unsigned int status;
	unsigned int count = 0;
	void __iomem *base;
	int ret;

	while (time_before(jiffies, timeout)) {
		do {
			local_irq_save(flags);
			if (test_bit(1, (unsigned long *)(host + 0xf0))) {
				status = *(u32 *)(host + 0xec);
				local_irq_restore(flags);
				goto complete;
			}
			local_irq_restore(flags);
		} while (++count < retry_count);
		schedule();
	}

	(*(struct mmc_command **)(host + 0xc))->error = -ETIMEDOUT;
	dev_err(&pdev->dev, "##wait cmd request complete is timeout!\n");
	return -ETIMEDOUT;

complete:
	cmd->resp[0] = readl(*(void __iomem **)(host + 0x10) + 0x14);
	cmd->resp[1] = readl(*(void __iomem **)(host + 0x10) + 0x18);
	cmd->resp[2] = readl(*(void __iomem **)(host + 0x10) + 0x1c);
	cmd->resp[3] = readl(*(void __iomem **)(host + 0x10) + 0x20);
	dev_dbg(&pdev->dev,
		"resp[0]=0x%x, [1]=0x%x, resp[2]=0x%x,                     [3]=0x%x\n",
		cmd->resp[0], cmd->resp[1], cmd->resp[2], cmd->resp[3]);

	if (status & 0x4) {		/* response timeout */
		(*(struct mmc_command **)(host + 0xc))->error = -ETIMEDOUT;
		dev_dbg(&pdev->dev, "CMD: send timeout\n");
		ret = -ETIMEDOUT;
	} else if ((status & 0x1) &&	/* response CRC fail */
		   ((*(struct mmc_command **)(host + 0xc))->flags & MMC_RSP_CRC)) {
		(*(struct mmc_command **)(host + 0xc))->error = -EILSEQ;
		dev_dbg(&pdev->dev, "CMD: illegal byte sequence\n");
		ret = -EILSEQ;
	} else {
		ret = 0;
	}

	base = *(void __iomem **)(host + 0x10);
	/* mask off the four command interrupts again */
	writel(readl(base + 0x38) & ~0x35, base + 0x38);
	clear_bit(1, (unsigned long *)(host + 0xf0));
	*(struct mmc_command **)(host + 0xc) = NULL;

	dev_dbg(&pdev->dev, "end akmci_wait_cmd_complete ret=%d\n", ret);
	return ret;
}

/* No symbol in the binary; named from its "##wait card busy complete" message.
 * Waits up to 500 jiffies (a raw tick count, not msecs_to_jiffies) for the
 * data0 busy interrupt, which the interrupt handler reports by setting bit 4 of
 * the flags word at +0xf0. host is the mmc_host private area: +0x00
 * platform_device, +0x10 register base, +0x68 error flag, +0xf0 flag bits. */
static int akmci_wait_card_busy_complete(void *host)
{
	struct platform_device *pdev = *(struct platform_device **)host;
	void __iomem *base = *(void __iomem **)((u8 *)host + 0x10);
	unsigned long timeout = jiffies + 500;
	unsigned long flags;
	unsigned int count = 0;

	if (!(readl(base + 0x38) & 0x800000))
		return 0;

	if (time_before(jiffies, timeout)) {
		do {
			local_irq_save(flags);
			if (*(u32 *)((u8 *)host + 0xf0) & 0x10) {
				local_irq_restore(flags);
				/* mask the data0 busy interrupt; the flag bit is
				 * cleared again with interrupts off */
				writel(readl(base + 0x38) & ~0x800000, base + 0x38);
				local_irq_save(flags);
				*(u32 *)((u8 *)host + 0xf0) &= ~0x10;
				local_irq_restore(flags);
				return 0;
			}
			local_irq_restore(flags);
			count++;
		} while (count < retry_count ||
			 (schedule(), time_before(jiffies, timeout)));
	}

	dev_err(&pdev->dev, "##wait card busy complete is timeout!\n");
	*(u32 *)((u8 *)host + 0x68) = 1;
	return -ETIMEDOUT;
}

/* Takes three card-detect samples 10 us apart until they agree, five tries at
 * most. host is the mmc_host private area: +0x00 platform_device, +0x10
 * register base, +0x50 detect gpio, +0x54 plug-in level, +0x5c detect mode. */
bool _get_card_status(void *host)
{
	struct platform_device *pdev = *(struct platform_device **)host;
	unsigned int status[3] = { 0 };
	unsigned long flags;
	int retry = 5;
	int i;

	while (1) {
		for (i = 0; i < 3; i++) {
			if (*(int *)(host + 0x5c) == 1) {
				local_irq_save(flags);
				status[i] = readl(*(void __iomem **)(host + 0x10) + 0x34);
				local_irq_restore(flags);
				status[i] &= 0x400000;
			} else if (*(int *)(host + 0x5c) == 3) {
				local_irq_save(flags);
				status[i] = readl(*(void __iomem **)(host + 0x10) + 0x34);
				local_irq_restore(flags);
				status[i] &= 0x400000;
			} else if (*(int *)(host + 0x5c) == 2) {
				status[i] = gpio_get_value(*(int *)(host + 0x50));
			}
			udelay(10);
		}

		if (status[0] == status[1] && status[0] == status[2])
			break;

		if (--retry == 0) {
			dev_err(&pdev->dev,
				"this is a dithering,card detect error!\n");
			return false;
		}
	}

	/* modes 1 and 3 use the status register, the others the plug-in level */
	if ((*(unsigned int *)(host + 0x5c) & ~2u) == 1)
		return status[2] != 0;

	return *(unsigned int *)(host + 0x54) == status[2];
}

/* Polls the card detect state, reports a change to the MMC core, and re-arms
 * the detect timer at +0xb4 for 50 jiffies. host is the mmc_host private area:
 * +0x04 mmc_host, +0x74 last card status, +0xb4 detect timer. */
static void akmci_detect_change(void *host)
{
	int card_status;

	pr_debug("card detect change.\n");

	/* _get_card_status() returns a bool, so the "> -1" test always passes */
	card_status = _get_card_status(host);
	if (card_status > -1 && card_status != *(int *)((u8 *)host + 0x74)) {
		*(int *)((u8 *)host + 0x74) = card_status;
		mmc_detect_change(*(struct mmc_host **)((u8 *)host + 0x04), 30);
	}

	mod_timer((struct timer_list *)((u8 *)host + 0xb4), jiffies + 50);
}

/* Returns 1 when the card is plugged in. Detect mode 0 always reports plugged.
 * Other modes use _get_card_status(). host is the mmc_host private area:
 * +0x00 platform_device, +0x5c detect mode. The debug line is printed through
 * dev_dbg, which tests the same __verbose flag as the binary. */
unsigned int get_card_status(void *host)
{
	struct platform_device *pdev = *(struct platform_device **)host;
	unsigned int status;

	if (*(int *)((u8 *)host + 0x5c) == 0)
		status = 1;
	else
		status = _get_card_status(host) & 1;

	dev_dbg(&pdev->dev, "@get_card_status, card %s\n",
		status ? "PLUGED" : "UNPLUGED");
	return status;
}

/* Probe. host is the mmc_host private area (0xfc bytes):
 *   +0x00 platform_device      +0x04 mmc_host         +0x10 register base
 *   +0x14 clock                +0x18 clock rate       +0x1c reset control
 *   +0x28 irq                  +0x30 kobj_attribute   +0x40 power gpio
 *   +0x44 power gpio value     +0x48 power-inverted   +0x4c rst gpio
 *   +0x50 detect gpio          +0x54 plug-in level    +0x5c detect mode
 *   +0x60 set to 0 here        +0x64, +0x68 error flags
 *   +0x70 L2 buffer id (0xff = none)                  +0x74 card status
 *   +0x78 card type byte (0 sd, 1 sdio, 2 mmc)
 *   +0x7c debounce interval    +0xb4 detect timer     +0xe4 data wait queue
 *   +0xf4 card recovery time   +0xf8 power state (1 = on)
 *
 * Suspected vendor bugs, kept as they are:
 * - When mmc_alloc_host() fails, the exit path reads host->mmc through an
 *   uninitialised host pointer.
 * - When there is no device node, host is ERR_PTR(-EINVAL) and the exit path
 *   reads host->mmc through it.
 * - The reset control errors return without freeing the mmc_host or stopping
 *   the clock.
 * - The later error paths leave the detect timer running and the sysfs file
 *   in place.
 * - The second "gpio_power.gpio" debug line follows the "rst-pins" lookup but
 *   still prints the power gpio.
 *
 * Uncertain: nothing names the meaning of register +0x4 = 0xb80000. Register
 * +0x38 is the interrupt mask; only its bit 17 (SDIO) is kept. */
static int akmci_probe(struct platform_device *pdev)
{
	static struct lock_class_key intr_data_wait_key;	/* .bss+0x14 */
	struct device_node *of_node;
	struct device_node *np;
	struct platform_device *host_pdev;
	struct mmc_host *mmc;
	struct mmc_host *host_mmc;
	struct resource *res;
	struct reset_control *reset;
	struct clk *clk;
	struct kobj_attribute *attr;
	struct timer_list *timer;
	void __iomem *base;
	void *uninitialized_var(host);
	enum of_gpio_flags flags;
	int ret;
	int err;

	/* stock: ak_mi_platform_device_get_dev_of_node() */
	of_node = pdev->dev.of_node;

	mmc = mmc_alloc_host(0xfc, &pdev->dev);
	if (!mmc) {
		ret = -ENOMEM;
		goto free_host;
	}

	mmc->pm_caps |= MMC_PM_KEEP_POWER;
	host = mmc_priv(mmc);
	*(struct mmc_host **)(host + 0x4) = mmc;
	*(struct platform_device **)host = pdev;
	*(int *)(host + 0x64) = 0;
	*(int *)(host + 0x68) = 0;
	*(u8 *)(host + 0x70) = 0xff;

	/* Device tree settings; inlined in the binary. */
	np = pdev->dev.of_node;
	if (!np) {
		dev_err(&pdev->dev, "device node not found\n");
		host = ERR_PTR(-EINVAL);
		goto parsed;
	}

	if (of_find_property(np, "non-removable", NULL)) {
		*(int *)(host + 0x5c) = 0;
	} else if (of_find_property(np, "cd_clk", NULL)) {
		*(int *)(host + 0x5c) = 1;
	} else if (of_find_property(np, "detect-gpio", NULL) ||
		   of_find_property(np, "detect-gpios", NULL)) {
		*(int *)(host + 0x5c) = 2;
		*(int *)(host + 0x50) =
			of_get_named_gpio_flags(np, "detect-gpio", 0, &flags);
		if (*(int *)(host + 0x50) < 0)
			*(int *)(host + 0x50) =
				of_get_named_gpio_flags(np, "detect-gpios", 0,
							&flags);
		*(unsigned int *)(host + 0x54) =
			(flags ^ OF_GPIO_ACTIVE_LOW) & OF_GPIO_ACTIVE_LOW;
		dev_info(&pdev->dev, "host->gpio_cd.gpio=%d plugin_level:%d\n",
			 *(int *)(host + 0x50), *(unsigned int *)(host + 0x54));
	} else if (of_find_property(np, "cd_d3", NULL)) {
		*(int *)(host + 0x5c) = 3;
	} else {
		*(int *)(host + 0x5c) = 0;
	}

	*(u32 *)(host + 0x60) = 0;
	*(u8 *)(host + 0x78) =
		of_find_property(np, "cap-sdio-irq", NULL) ? 1 : 0;
	if (of_find_property(np, "cap-mmc-highspeed", NULL))
		*(u8 *)(host + 0x78) = 2;

	if (of_property_read_u32(np, "debounce-interval", (u32 *)(host + 0x7c)))
		*(u32 *)(host + 0x7c) = 300;
	if (of_property_read_u32(np, "card-recovery-time", (u32 *)(host + 0xf4)))
		*(u32 *)(host + 0xf4) = 200;

	*(int *)(host + 0x40) = of_get_named_gpio_flags(np, "power-pins", 0, NULL);
	dev_dbg(&pdev->dev, "host->gpio_power.gpio = %d\n",
		*(int *)(host + 0x40));
	*(u8 *)(host + 0x48) =
		of_find_property(np, "power-inverted", NULL) ? 1 : 0;
	*(int *)(host + 0x4c) = of_get_named_gpio_flags(np, "rst-pins", 0, NULL);
	dev_dbg(&pdev->dev, "host->gpio_power.gpio = %d\n",
		*(int *)(host + 0x40));

parsed:
	if (IS_ERR(host)) {
		dev_err(&pdev->dev, "platform data not available\n");
		ret = PTR_ERR(host);
		goto free_host;
	}

	pdev->id = of_alias_get_id(of_node, "mmc");
	dev_info(&pdev->dev, "akmci_probe : %s\n",
		 *(u8 *)(host + 0x78) == 0 ? "SD" :
		 *(u8 *)(host + 0x78) == 1 ? "SDIO" : "MMC");

	res = platform_get_resource(pdev, IORESOURCE_MEM, 0);
	base = devm_ioremap_resource(&pdev->dev, res);
	*(void __iomem **)(host + 0x10) = base;
	if (IS_ERR(base)) {
		ret = PTR_ERR(base);
		goto free_host;
	}

	clk = devm_clk_get(&pdev->dev, NULL);
	*(struct clk **)(host + 0x14) = clk;
	if (IS_ERR(clk)) {
		dev_err(&pdev->dev, "failed to find clock source.\n");
		ret = PTR_ERR(*(struct clk **)(host + 0x14));
		goto free_host;
	}

	ret = clk_prepare_enable(clk);
	if (ret) {
		dev_err(&pdev->dev, "failed to enable clock source.\n");
		goto free_host;
	}

	reset = devm_reset_control_get(&pdev->dev, of_node->name);
	*(struct reset_control **)(host + 0x1c) = reset;
	if (IS_ERR(reset)) {
		dev_err(&pdev->dev, "No reset controller specified\n");
		return PTR_ERR(*(struct reset_control **)(host + 0x1c));
	}
	if (reset) {
		ret = reset_control_assert(reset);
		if (ret) {
			dev_err(&pdev->dev, "unable to reset_control_assert\n");
			return ret;
		}
		udelay(1);
		ret = reset_control_deassert(*(struct reset_control **)(host + 0x1c));
		if (ret) {
			dev_err(&pdev->dev, "unable to reset_control_deassert\n");
			return ret;
		}
	}

	*(unsigned long *)(host + 0x18) =
		clk_get_rate(*(struct clk **)(host + 0x14));

	*(int *)(host + 0x28) = platform_get_irq(pdev, 0);
	if (*(int *)(host + 0x28) <= 0) {
		dev_err(&pdev->dev, "failed to get interrupt resouce.\n");
		ret = -EINVAL;
		goto stop_clk;
	}

	/* init_waitqueue_head(&host->intr_data_wait), written out to keep the
	 * stock lock name */
	__init_waitqueue_head((wait_queue_head_t *)(host + 0xe4),
			      "&host->intr_data_wait", &intr_data_wait_key);

	base = *(void __iomem **)(host + 0x10);
	writel(0xb80000, base + 0x4);
	writel(readl(base + 0x38) & 0x20000, base + 0x38);

	config_pluginoff_detect_mode(host);
	mdelay(1);
	*(int *)(host + 0x74) = get_card_status(host);

	if (*(int *)(host + 0x40) < 0)
		*(int *)(host + 0xf8) = 1;
	else
		*(int *)(host + 0xf8) = gpio_get_value(*(int *)(host + 0x40)) ^
					*(u8 *)(host + 0x48);

	printk(KERN_INFO "card_status@probe =%d.(1=CARD_PLUGED, 0=CARD_UNPLUGED)\n",
	       *(int *)(host + 0x74));
	akmci_pinctrl_idle(host);

	/* detect modes 1 and 3 */
	if ((*(unsigned int *)(host + 0x5c) & ~2u) == 1) {
		if (*(int *)(host + 0x74) == 1) {
			config_plugoff_int(host, 1);
			config_plugin_int(host, 0);
		} else {
			config_plugoff_int(host, 0);
			config_plugin_int(host, 1);
		}
	} else if (*(int *)(host + 0x5c) == 2 && *(int *)(host + 0x50) >= 0) {
		timer = (struct timer_list *)(host + 0xb4);
		setup_timer(timer, (void (*)(unsigned long))akmci_detect_change,
			    (unsigned long)host);
		timer->expires = jiffies + 50;
		add_timer(timer);
	}

	err = devm_request_irq(&pdev->dev, *(int *)(host + 0x28), akmci_irq, 0,
			       pdev->name, host);
	if (err) {
		dev_err(&pdev->dev, "failed to request mci interrupt.\n");
		ret = -ENOENT;
		goto stop_clk;
	}

	if (*(int *)(host + 0x40) >= 0) {
		dev_dbg(&pdev->dev, "gpio_power.power_invert=%d\n",
			*(u8 *)(host + 0x48));

		if (*(int *)(host + 0x74) == 0) {
			if (power_alway != 1 && *(int *)(host + 0x5c) != 0)
				akmci_power_off(host);
			msleep(3);
		} else {
			*(unsigned int *)(host + 0x44) = *(u8 *)(host + 0x48) ^ 1;
			printk(KERN_INFO "[default setting] %s %s using gpio%d                 with gpio_val %d\n",
			       "enable",
			       *(u8 *)(host + 0x78) == 0 ? "tf_card circuit" :
			       *(u8 *)(host + 0x78) == 1 ? "sdio_card circuit" :
							   "mmc_card circuit",
			       *(int *)(host + 0x40),
			       *(unsigned int *)(host + 0x44));
			if (*(u8 *)(host + 0x78) != 0)
				akmci_power_on(host);
		}

		attr = (struct kobj_attribute *)(host + 0x30);
		/* Any other id leaves the name unset. */
		if (pdev->id == 0)
			attr->attr.name = "mmc0_card_pwr_en";
		else if (pdev->id == 1)
			attr->attr.name = "mmc1_card_pwr_en";
		else if (pdev->id == 2)
			attr->attr.name = "mmc2_card_pwr_en";
		attr->attr.mode = S_IRUGO | S_IWUGO;
		/* cast: the finished file gives its second argument as u8 * */
		attr->show = (ssize_t (*)(struct kobject *,
					  struct kobj_attribute *,
					  char *))mmc_card_pwr_enable_read;
		attr->store = mmc_card_pwr_enable_write;
		if (sysfs_create_file(mmc_en_kobj, &attr->attr)) {
			dev_err(&pdev->dev, "Create mmc_gpio sysfs file failed\n");
			kobject_put(mmc_en_kobj);
		}
	}

	if ((*(u8 *)(host + 0x78) == 1 || *(u8 *)(host + 0x78) == 2) &&
	    *(int *)(host + 0x4c) >= 0)
		gpio_direction_output(*(int *)(host + 0x4c), 1);

	/* mmc_host setup; inlined in the binary. */
	host_mmc = *(struct mmc_host **)(host + 0x4);
	host_pdev = *(struct platform_device **)host;
	if (host_pdev->dev.of_node)
		mmc_of_parse(host_mmc);
	host_mmc->ops = &akmci_ops;
	host_mmc->ocr_avail = MMC_VDD_32_33 | MMC_VDD_33_34;
	host_mmc->f_min = *(unsigned long *)(host + 0x18) >> 9;
	host_mmc->f_max = min_t(unsigned int, host_mmc->f_max,
				*(unsigned long *)(host + 0x18) >> 1);
	dev_dbg(&host_pdev->dev, "fmin=%d, fmax=%d,", host_mmc->f_min,
		host_mmc->f_max);
	host_mmc->caps |= MMC_CAP_HW_RESET | MMC_CAP_ERASE |
			  MMC_CAP_WAIT_WHILE_BUSY;
	host_mmc->caps2 |= MMC_CAP2_NO_PRESCAN_POWERUP;
	host_mmc->max_segs = 1;
	host_mmc->max_req_size = 65536;
	host_mmc->max_seg_size = 65536;
	host_mmc->max_blk_size = 512;
	host_mmc->max_blk_count = 128;

	if (*(u8 *)(host + 0x78) == 1)
		sdio_mmc_host = *(struct mmc_host **)(host + 0x4);
	if (*(u8 *)(host + 0x78) != 0 && *(int *)(host + 0x74) == 1)
		akmci_pinctrl_default(host);

	platform_set_drvdata(pdev, mmc);
	ret = mmc_add_host(mmc);
	if (ret)
		goto stop_clk;

	/* the result is not checked in the binary */
	if (sysfs_create_group(&pdev->dev.kobj, &akmci_attr_group))
		;

	dev_info(&pdev->dev, "Mci%d Interface.using %s.%s detect mode:%s.\n",
		 pdev->id, "l2dma",
		 (mmc->caps & MMC_CAP_SDIO_IRQ) ? "sdio irq" : "",
		 *(int *)(host + 0x5c) <= 3 ?
			akmci_detect_modes[*(int *)(host + 0x5c)] : "NotValid");
	return 0;

stop_clk:
	if (!IS_ERR(*(struct clk **)(host + 0x14)) &&
	    __clk_is_enabled(*(struct clk **)(host + 0x14)))
		clk_disable_unprepare(*(struct clk **)(host + 0x14));
free_host:
	mmc_free_host(*(struct mmc_host **)(host + 0x4));
	return ret;
}

/* .hw_reset callback. Gates the clock, pulses the reset line and reprograms the
 * register at +0x4. The mmc_host private area holds: +0x00 platform_device,
 * +0x10 register base, +0x14 clock, +0x1c reset control, +0x5c detect mode,
 * +0x6c bits ORed into register +0x4, +0x74 card status. */
static void akmci_hw_reset(struct mmc_host *mmc)
{
	void *host = mmc_priv(mmc);
	struct platform_device *pdev;
	void __iomem *base;
	int ret;

	if (!IS_ERR(*(struct clk **)(host + 0x14)) &&
	    __clk_is_enabled(*(struct clk **)(host + 0x14)))
		clk_disable_unprepare(*(struct clk **)(host + 0x14));

	mdelay(1);

	pdev = *(struct platform_device **)host;
	if (!IS_ERR(*(struct clk **)(host + 0x14)) &&
	    !__clk_is_enabled(*(struct clk **)(host + 0x14)))
		clk_prepare_enable(*(struct clk **)(host + 0x14));

	if (*(struct reset_control **)(host + 0x1c)) {
		ret = reset_control_assert(*(struct reset_control **)(host + 0x1c));
		if (ret) {
			dev_err(&pdev->dev,
				"unable to reset_control_assert, ret = %d\n",
				ret);
			goto detect;
		}
		udelay(1);
		ret = reset_control_deassert(*(struct reset_control **)(host + 0x1c));
		if (ret) {
			dev_err(&pdev->dev,
				"unable to reset_control_deassert, ret = %d\n",
				ret);
			goto detect;
		}
	}

	base = *(void __iomem **)(host + 0x10);
	writel(0xb80000, base + 0x4);
	writel(readl(base + 0x4) | *(u32 *)(host + 0x6c), base + 0x4);

detect:
	/* detect modes 1 and 3 */
	if ((*(unsigned int *)(host + 0x5c) & ~2u) == 1) {
		config_pluginoff_detect_mode(host);
		mdelay(1);
		*(int *)(host + 0x74) = get_card_status(host);
		if (*(int *)(host + 0x74) == 1) {
			config_plugoff_int(host, 1);
			config_plugin_int(host, 0);
		} else {
			config_plugoff_int(host, 0);
			config_plugin_int(host, 1);
		}
	}

	printk(KERN_INFO "%s done\n", __func__);
}

/* .request callback. The binary has akmci_setup_data(),
 * akmci_read_by_cpu_mode(), akmci_write_by_cpu_mode() and akmci_request_end()
 * inlined here; their names come from the log strings. host is the mmc_host
 * private area:
 *   +0x00 platform_device   +0x04 mmc_host          +0x08 current data
 *   +0x0c current command   +0x10 register base     +0x21 bus width byte
 *   +0x24 bus clock in Hz   +0x60 nonzero: no DMA mapping
 *   +0x64 data error flag   +0x68 busy error flag   +0x70 L2 buffer id
 *   +0x74 card status       +0x78 card type byte (2 = mmc)
 *   +0xd0 data_xfered       +0xd4 sg_len            +0xd8 sg_ptr
 *   +0xdc offset in entry   +0xe0 request size      +0xec saved status
 *   +0xf0 flag bits (bit 2: data interrupt seen)
 *
 * Registers, named from their use: +0x24 data timeout, +0x28 data length,
 * +0x2c data control, +0x34 status, +0x38 interrupt mask, +0x3c DMA control,
 * +0x40 data. Uncertain: +0x30 looks like a remaining-data counter. The single
 * bits of +0x3c and the bus width bits of +0x2c are not named in the binary.
 *
 * Suspected vendor bugs, kept as they are:
 * - In force_mode 2 the pr_debug() lines read the opcode through the current
 *   command, which akmci_wait_cmd_complete() has already set to NULL. With the
 *   debug line enabled this is a NULL dereference.
 * - A request above 64 KiB is only logged.
 * - Several register polls have no timeout. */
static void akmci_request(struct mmc_host *mmc, struct mmc_request *mrq)
{
	/* stock: ak_mi_mmc_host_get_private() returns host->private */
	void *host = mmc_priv(mmc);
	struct platform_device *pdev = *(struct platform_device **)host;
	struct platform_device *data_pdev;
	struct mmc_data *data;
	struct scatterlist *sg;
	void __iomem *base;
	u32 *buf;
	u32 datactrl;
	u32 dmacon;
	u32 status;
	u32 size;
	u8 buf_id;
	int retry;

	*(int *)(host + 0x64) = 0;
	*(int *)(host + 0x68) = 0;
	dev_dbg(&pdev->dev,
		"start the mci request.host->card_status=%d         (0=plugoff,1=plugin)\n",
		*(int *)(host + 0x74));

	if (!akmci_card_present(mmc)) {
		dev_dbg(&pdev->dev, "%s: no medium present.\n", __func__);
		mrq->cmd->error = -ENOMEDIUM;
		goto request_end;
	}

	data = mrq->data;
	if (data) {
		/* akmci_setup_data() */
		data_pdev = *(struct platform_device **)host;
		dev_dbg(&data_pdev->dev, "%s: blksz %04x blks %04x flags %08x\n",
			"akmci_setup_data", data->blksz, data->blocks,
			data->flags);

		BUG_ON((data->flags & (MMC_DATA_READ | MMC_DATA_WRITE)) ==
		       (MMC_DATA_READ | MMC_DATA_WRITE));

		/* L2 device number: 4 is MMC0 */
		buf_id = l2_alloc((*(struct platform_device **)host)->id + 4);
		*(u8 *)(host + 0x70) = buf_id;
		if (buf_id == 0xff) {
			dev_err(&data_pdev->dev,
				"##############L2 buffer malloc fail!\n");
			mrq->data->error = -ENOMEM;
			dev_err(&pdev->dev, "data setup is error!\n");
			goto request_end;
		}
		dev_dbg(&data_pdev->dev, "#############L2 buffer id : %d\n",
			buf_id);

		*(struct mmc_data **)(host + 0x8) = data;
		*(u32 *)(host + 0xe0) = data->blksz * data->blocks;
		*(u32 *)(host + 0xd0) = 0;
		dev_dbg(&data_pdev->dev,
			"dir : %s, data->blksz : %u, data->blocks : %u,         host->size : %u\n",
			(data->flags & MMC_DATA_READ) ? "read" : "write",
			data->blksz, data->blocks, *(u32 *)(host + 0xe0));

		if (*(u32 *)(host + 0xe0) > 65536)
			dev_err(&data_pdev->dev,
				"Err: %s %d akmci %s to long: %d.\n",
				"akmci_setup_data", 1390,
				(data->flags & MMC_DATA_WRITE) ? "write" : "read",
				*(u32 *)(host + 0xe0));

		*(unsigned int *)(host + 0xd4) = data->sg_len;
		*(struct scatterlist **)(host + 0xd8) = data->sg;
		*(unsigned int *)(host + 0xdc) = 0;

		if (!force_mode && !*(u32 *)(host + 0x60)) {
			/* The result is not checked in the binary. */
			if (data->flags & MMC_DATA_WRITE)
				dma_map_sg(mmc_dev(*(struct mmc_host **)(host + 0x4)),
					   data->sg, data->sg_len,
					   DMA_TO_DEVICE);
			else
				dma_map_sg(mmc_dev(*(struct mmc_host **)(host + 0x4)),
					   data->sg, data->sg_len,
					   DMA_FROM_DEVICE);
		}

		if (*(u8 *)(host + 0x78) == 2)
			writel(*(unsigned int *)(host + 0x24) << 1,
			       *(void __iomem **)(host + 0x10) + 0x24);
		else
			writel(25000000, *(void __iomem **)(host + 0x10) + 0x24);

		base = *(void __iomem **)(host + 0x10);
		writel(*(u32 *)(host + 0xe0), base + 0x28);

		if (force_mode == 2)
			dmacon = 0;
		else if (force_mode == 0 && !*(u32 *)(host + 0x60))
			dmacon = 0x01010001;
		else
			dmacon = 0x01000001;
		writel(dmacon, base + 0x3c);

		/* data interrupts; force_mode 2 polls the status instead */
		if (force_mode != 2)
			writel(readl(base + 0x38) | 0x4a, base + 0x38);

		if (*(u8 *)(host + 0x21) == MMC_BUS_WIDTH_4)
			datactrl = 0x9;
		else if (*(u8 *)(host + 0x21) == MMC_BUS_WIDTH_8)
			datactrl = 0x11;
		else
			datactrl = 0x1;

		if (data->flags & MMC_DATA_STREAM) {
			dev_dbg(&data_pdev->dev, "STREAM Data\n");
			datactrl |= 0x4;
		} else {
			dev_dbg(&data_pdev->dev, "BLOCK Data: %u x %u\n",
				data->blksz, data->blocks);
			datactrl |= (data->blksz & 0xfff) << 16;
			if (data->blocks > 1)
				datactrl |= 0x40;
		}

		if (data->flags & MMC_DATA_READ)
			datactrl |= 0x2;
		else if (data->flags & MMC_DATA_WRITE)
			datactrl &= ~0x2;

		base = *(void __iomem **)(host + 0x10);
		writel(datactrl, base + 0x2c);
		dev_dbg(&data_pdev->dev,
			"r DATA IRQ, datactrl: 0x%08x, timeout: 0x%08x,         len: %u, dmacon:0x%08x,host->bus_width=%d\n",
			datactrl, readl(base + 0x24), *(u32 *)(host + 0xe0),
			dmacon, *(u8 *)(host + 0x21));

		/* A read that uses DMA starts before the command is sent. */
		if ((mrq->data->flags & MMC_DATA_READ) && !force_mode) {
			size = *(u32 *)(host + 0xe0);
			if ((size >= 512 && !(size & 511)) ||
			    (size > 512 && (size & 511)))
				akmci_l2xfer(host);
		}
	}

	akmci_start_command(host, mrq->cmd);

	if (akmci_wait_cmd_complete(host)) {
		if (mrq->data)
			akmci_stop_data(host);
		goto request_end;
	}
	if (akmci_wait_card_busy_complete(host)) {
		if (mrq->data)
			akmci_stop_data(host);
		goto request_end;
	}

	if (!mrq->data || mrq->cmd->error)
		goto request_end;

	if (mrq->data->flags & MMC_DATA_READ) {
		dev_dbg(&pdev->dev, "MMC_DATA_READ\n");

		if (force_mode == 1) {
			if (*(u32 *)(host + 0xe0) < 64) {
				base = *(void __iomem **)(host + 0x10);
				while (readl(base + 0x30))
					;
			}
			akmci_l2xfer(host);
			if (akmci_wait_data_complete(host))
				goto stop_data;
		} else if (force_mode == 2) {
			/* akmci_read_by_cpu_mode() */
			sg = *(struct scatterlist **)(host + 0xd8);
			buf = sg_virt(sg) + *(u32 *)(host + 0xdc);
			pr_debug("%s %d, data size:%d,opcode:%i\n",
				 "akmci_read_by_cpu_mode", 1710,
				 *(u32 *)(host + 0xe0),
				 (*(struct mmc_command **)(host + 0xc))->opcode);

			retry = 0x2ffffff;
			while (1) {
				if (test_bit(2, (unsigned long *)(host + 0xf0))) {
					clear_bit(2, (unsigned long *)(host + 0xf0));
					status = *(u32 *)(host + 0xec);
				} else {
					status = readl(*(void __iomem **)(host + 0x10) + 0x34);
				}

				if (status & 0xa) {
					*(u32 *)(host + 0xec) = status;
					set_bit(2, (unsigned long *)(host + 0xf0));
					printk(KERN_ERR "%s %d, illegal byte sequence or timeout, size:%d,xfered:%d, stat:0x%x\n",
					       "akmci_read_by_cpu_mode", 1727,
					       *(u32 *)(host + 0xe0),
					       *(u32 *)(host + 0xd0), status);
					break;
				}

				if (status & 0x1000) {
					*buf++ = readl(*(void __iomem **)(host + 0x10) + 0x40);
					*(u32 *)(host + 0xdc) += 4;
					*(u32 *)(host + 0xd0) += 4;
					if (*(u32 *)(host + 0xd0) ==
					    *(u32 *)(host + 0xe0)) {
						/* wait for the data end bit */
						base = *(void __iomem **)(host + 0x10);
						while (!(status & 0x40))
							status = readl(base + 0x34);
						*(u32 *)(host + 0xec) |= 0x40;
						set_bit(2, (unsigned long *)(host + 0xf0));
						break;
					}
					retry = 0x2ffffff;
				} else if (retry-- < 0) {
					*(u32 *)(host + 0xec) = 0x8;
					set_bit(2, (unsigned long *)(host + 0xf0));
					printk(KERN_ERR "%s %d timeout, size:%d,xfered:%d, stat:0x%x\n",
					       "akmci_read_by_cpu_mode", 1754,
					       *(u32 *)(host + 0xe0),
					       *(u32 *)(host + 0xd0), status);
					break;
				}
			}
			if (akmci_wait_data_complete(host))
				goto stop_data;
		} else {
			if (akmci_wait_data_complete(host))
				goto stop_data;
			size = *(u32 *)(host + 0xe0);
			if (force_mode != 0 || (size > 0 && size < 512)) {
				dev_dbg(&pdev->dev,
					"want cpu mode, host->size : %d \n",
					*(u32 *)(host + 0xe0));
				akmci_l2xfer(host);
			}
		}
	} else if (mrq->data->flags & MMC_DATA_WRITE) {
		dev_dbg(&pdev->dev, "MMC_DATA_WRITE\n");

		if (force_mode == 2) {
			/* akmci_write_by_cpu_mode() */
			sg = *(struct scatterlist **)(host + 0xd8);
			buf = sg_virt(sg) + *(u32 *)(host + 0xdc);
			pr_debug("%s %d, data size:%d,opcode:%i\n",
				 "akmci_write_by_cpu_mode", 1767,
				 *(u32 *)(host + 0xe0),
				 (*(struct mmc_command **)(host + 0xc))->opcode);

			retry = 0x2ffffff;
			while (1) {
				if (test_bit(2, (unsigned long *)(host + 0xf0))) {
					clear_bit(2, (unsigned long *)(host + 0xf0));
					status = *(u32 *)(host + 0xec);
				} else {
					status = readl(*(void __iomem **)(host + 0x10) + 0x34);
				}

				if (status & 0xa) {
					*(u32 *)(host + 0xec) = status;
					set_bit(2, (unsigned long *)(host + 0xf0));
					printk(KERN_ERR "%s %d, illegal byte sequence or timeout, size:%d,xfered:%d, stat:0x%x\n",
					       "akmci_write_by_cpu_mode", 1783,
					       *(u32 *)(host + 0xe0),
					       *(u32 *)(host + 0xd0), status);
					break;
				}

				if (status & 0x2000) {
					base = *(void __iomem **)(host + 0x10);
					writel(*buf++, base + 0x40);
					*(u32 *)(host + 0xdc) += 4;
					*(u32 *)(host + 0xd0) += 4;
					if (*(u32 *)(host + 0xd0) ==
					    *(u32 *)(host + 0xe0)) {
						/* wait for the data end bit */
						while (!(status & 0x40))
							status = readl(base + 0x34);
						*(u32 *)(host + 0xec) |= 0x40;
						set_bit(2, (unsigned long *)(host + 0xf0));
						break;
					}
					retry = 0x2ffffff;
				} else if (retry-- < 0) {
					*(u32 *)(host + 0xec) = 0x8;
					set_bit(2, (unsigned long *)(host + 0xf0));
					printk(KERN_ERR "%s %d timeout, size:%d,xfered:%d, stat:0x%x\n",
					       "akmci_write_by_cpu_mode", 1810,
					       *(u32 *)(host + 0xe0),
					       *(u32 *)(host + 0xd0), status);
					break;
				}
			}
		} else {
			akmci_l2xfer(host);
		}
		if (akmci_wait_data_complete(host))
			goto stop_data;
	}

	if (mrq->stop) {
		dev_dbg(&pdev->dev, "write stop cmd\n");
		akmci_start_command(host, mrq->stop);
		if (!akmci_wait_cmd_complete(host))
			akmci_wait_card_busy_complete(host);
	}

stop_data:
	akmci_stop_data(host);

request_end:
	/* akmci_request_end() */
	pdev = *(struct platform_device **)host;
	writel(0xff0000, *(void __iomem **)(host + 0x10) + 0xc);
	*(struct mmc_command **)(host + 0xc) = NULL;

	if (*(int *)(host + 0x64) > 0 || *(int *)(host + 0x68) > 0) {
		printk(KERN_INFO "%s, data_err_flag = %d\n",
		       "akmci_request_end", *(int *)(host + 0x64));
		akmci_hw_reset(*(struct mmc_host **)(host + 0x4));
		mdelay(1);
	}

	dev_dbg(&pdev->dev, "akmci_request_end. buf_id=%d\n",
		*(u8 *)(host + 0x70));
	if (*(u8 *)(host + 0x70) != 0xff) {
		l2_free((*(struct platform_device **)host)->id + 4);
		*(u8 *)(host + 0x70) = 0xff;
	}

	if (mrq->data)
		mrq->data->bytes_xfered = *(u32 *)(host + 0xd0);
	mmc_request_done(*(struct mmc_host **)(host + 0x4), mrq);
	dev_dbg(&pdev->dev, "finalize the mci request.\n");
}

/* Copies two words from arg2 into arg1 and clears the third field. */
static void akmci_init_sg(u8 *arg1, const u8 *arg2)
{
	*(u32 *)(arg1 + 0xd4) = *(u32 *)(arg2 + 0x24);
	*(u32 *)(arg1 + 0xd8) = *(u32 *)(arg2 + 0x2c);
	*(u32 *)(arg1 + 0xdc) = 0;
}

/* Advances the field at +0xd8 by 16, clears +0xdc, decrements +0xd4 and
 * returns it: the binary leaves the new count in r0. */
static int akmci_next_sg(u8 *arg1)
{
	*(u32 *)(arg1 + 0xd8) += 0x10;
	*(u32 *)(arg1 + 0xdc) = 0;
	return --*(u32 *)(arg1 + 0xd4);
}

int __init init_module(void)
{
	printk("AK MCI Driver  Module_init\n");
	mmc_en_kobj = kobject_create_and_add("mmc_en", NULL);
	if (mmc_en_kobj == NULL) {
		printk(KERN_ERR "cant not creat mmc_en!\n");
		return -1;
	}
	return __platform_driver_register(&akmci_driver, THIS_MODULE);
}

void __exit cleanup_module(void)
{
	platform_driver_unregister(&akmci_driver);
	kobject_put(mmc_en_kobj);
}

struct mmc_host_ops akmci_ops = {
	.request = akmci_request,
	.set_ios = akmci_set_ios,
	.get_ro = akmci_get_ro,
	.get_cd = akmci_card_present,
	.enable_sdio_irq = akmci_enable_sdio_irq,
	.card_busy = akmci_card_busy,
	.hw_reset = akmci_hw_reset,
};

static struct device_attribute dev_attr_power_status = __ATTR(power_status, 0600, akmci_show_power_status, NULL);
static struct device_attribute dev_attr_force_mode = __ATTR(force_mode, 0600, akmci_show_force_mode, NULL);
static struct device_attribute dev_attr_detect_mode = __ATTR(detect_mode, 0600, akmci_show_detect_mode, NULL);
static struct device_attribute dev_attr_f_max = __ATTR(f_max, 0600, akmci_show_f_max, akmci_store_f_max);
static struct device_attribute dev_attr_f_min = __ATTR(f_min, 0444, akmci_show_f_min, NULL);
static struct device_attribute dev_attr_mci_mode = __ATTR(mci_mode, 0444, akmci_show_mci_mode, NULL);
static struct device_attribute dev_attr_bus_width = __ATTR(bus_width, 0444, akmci_show_bus_width, NULL);
static struct device_attribute dev_attr_bus_mode = __ATTR(bus_mode, 0444, akmci_show_bus_mode, NULL);
static struct device_attribute dev_attr_bus_clock = __ATTR(bus_clock, 0444, akmci_show_bus_clock, NULL);
static struct device_attribute dev_attr_card_status = __ATTR(card_status, 0444, akmci_show_card_status, NULL);

static struct attribute *akmci_attrs[] = {
	&dev_attr_card_status.attr,
	&dev_attr_bus_clock.attr,
	&dev_attr_bus_mode.attr,
	&dev_attr_bus_width.attr,
	&dev_attr_mci_mode.attr,
	&dev_attr_f_min.attr,
	&dev_attr_f_max.attr,
	&dev_attr_detect_mode.attr,
	&dev_attr_force_mode.attr,
	&dev_attr_power_status.attr,
	NULL
};

const struct attribute_group akmci_attr_group = {
	.attrs = akmci_attrs,
};

static const struct of_device_id akmci_match_device_table[] = {
	{ .compatible = "anyka,ak37d-mmc0" },
	{ .compatible = "anyka,ak37d-mmc1" },
	{ .compatible = "anyka,ak37d-mmc2" },
	{ .compatible = "anyka,ak39ev330-mmc0" },
	{ .compatible = "anyka,ak39ev330-mmc1" },
	{ .compatible = "anyka,ak37e-mmc0" },
	{ .compatible = "anyka,ak37e-mmc1" },
	{ .compatible = "anyka,ak37e-mmc2" },
	{ .compatible = "anyka,ak3918av100-mmc0" },
	{ .compatible = "anyka,ak3918av100-mmc1" },
	{ .compatible = "anyka,ak3918av100-mmc2" },
	{ .compatible = "anyka,km01a-mmc0" },
	{ .compatible = "anyka,km01a-mmc1" },
	{ .compatible = "anyka,km01a-mmc2" },
	{ .compatible = "anyka,ak3918ev300l-mmc0" },
	{ .compatible = "anyka,ak3918ev300l-mmc1" },
	{ .compatible = "anyka,ak3918ev300l-mmc2" },
	{ .compatible = "anyka,ak3918av130-mmc0" },
	{ .compatible = "anyka,ak3918av130-mmc1" },
	{ .compatible = "anyka,ak3918av130-mmc2" },
	{ }
};
MODULE_DEVICE_TABLE(of, akmci_match_device_table);

struct platform_driver akmci_driver = {
	.probe = akmci_probe,
	.remove = akmci_remove,
	.driver = {
		.name = "akmci",
		.owner = THIS_MODULE,
		.of_match_table = akmci_match_device_table,
	},
};

module_param(force_mode, int, 0644);
MODULE_PARM_DESC(force_mode, "0: L2_DMA, 1: L2_CPU, 2: MCI_CPU");
module_param(power_alway, int, 0644);
module_param(sdio_clk_mode, int, 0644);
module_param(retry_count, uint, 0600);
MODULE_PARM_DESC(retry_count, "retry count times (default:10))");

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Anyka Microelectronic Ltd.");
MODULE_DESCRIPTION("Anyka MCI driver");
MODULE_VERSION("2.0.09");
