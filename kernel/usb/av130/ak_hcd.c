// SPDX-License-Identifier: GPL-2.0
/*
 * ak_hcd for the Anyka AK3918AV130, Linux 4.4.
 * Reconstructed from the machine code of the vendor's ak_hcd.ko, which is
 * published without its source.
 */
#include <asm/unaligned.h>
#include <linux/bitops.h>
#include <linux/bug.h>
#include <linux/clk.h>
#include <linux/delay.h>
#include <linux/device.h>
#include <linux/dma-mapping.h>
#include <linux/err.h>
#include <linux/errno.h>
#include <linux/fs.h>
#include <linux/interrupt.h>
#include <linux/io.h>
#include <linux/ioport.h>
#include <linux/irqflags.h>
#include <linux/jiffies.h>
#include <linux/kernel.h>
#include <linux/list.h>
#include <linux/module.h>
#include <linux/of.h>
#include <linux/platform_device.h>
#include <linux/prefetch.h>
#include <linux/printk.h>
#include <linux/proc_fs.h>
#include <linux/reset.h>
#include <linux/seq_file.h>
#include <linux/slab.h>
#include <linux/string.h>
#include <linux/timer.h>
#include <linux/types.h>
#include <linux/usb.h>
#include <linux/usb/ch11.h>
#include <linux/usb/ch9.h>
#include <linux/usb/hcd.h>
#include <linux/workqueue.h>
#include <linux/module.h>
#include <linux/moduleparam.h>

/* .bss+0x8, the object akotg_usb_if points at. The files reach its members
 * through that pointer and by their own addresses. */
static struct {
	void __iomem *base;
	u8 fifo_count;
	void (*udelay)(unsigned int us);
} akotg_controller;
void *akotg_usb_if = &akotg_controller;

static struct proc_dir_entry *akotg_proc_entry;
void __iomem *usb_hc_base_addr;
u8 akotg_epfifo_mapping[0x90];
static int cpu_mode;
unsigned long in_packets, in_bytes, out_packets, out_bytes;
unsigned long ep0_irq, rx_dma_irq, tx_dma_irq, tx_irq, rx_irq, dma_irq;
struct delayed_work g_otg_rest;
struct workqueue_struct *g_otghc_wq;
static int test_packet;

static int bulk_nak_timeout_disabled = 1;
static int control_nak_timeout_disabled = 1;
static char *host_sw = "onboard";

static const char *const akotg_pipe_names[4] = { "iso", "int", "ctrl", "bulk" };

static const u8 akotg_test_packet[53] = {
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0xaa, 0xaa, 0xaa, 0xaa, 0xaa, 0xaa, 0xaa,
	0xaa, 0xee, 0xee, 0xee, 0xee, 0xee, 0xee, 0xee,
	0xee, 0xfe, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
	0xff, 0xff, 0xff, 0xff, 0xff, 0x7f, 0xbf, 0xdf,
	0xef, 0xf7, 0xfb, 0xfd, 0xfc, 0x7e, 0xbf, 0xdf,
	0xef, 0xf7, 0xfb, 0xfd, 0x7e
};

extern struct platform_driver akotg_hc_driver;
extern struct hc_driver akotg_hcd_driver;
extern const struct file_operations akotg_proc_fops;
extern unsigned long ep0_irq;
extern unsigned long in_bytes;
extern unsigned long in_packets;
extern unsigned long out_packets;
extern unsigned long rx_dma_irq;
extern unsigned long rx_irq;
extern unsigned long tx_dma_irq;
extern unsigned long tx_irq;

int akotg_hc_remove(struct platform_device *pdev);
int ion_info_open(struct inode *inode, struct file *file);
int proc_usb_show(struct seq_file *m, void *v);
void akotg_hc_udelay(unsigned int us);
int akotg_hc_probe(struct platform_device *pdev);
void finish_request_ep0(void *arg0, u8 *ep, struct urb *urb, int status);
void finish_request_epx(void *arg0, u8 *qh, struct urb *urb, int status);
int done(u8 *priv, u8 *ep, int arg2);
void ak_usb_reset_fifo_state(u8 *arg0);
void in_packet(u8 *arg0, u8 *arg1, u8 *arg2);
void out_packet(u8 *arg0, u8 *arg1, u8 *arg2);
void ak_usb_send_setup_packet(unsigned int arg0, u8 *arg1, u8 *arg2);
void ak_usb_send_status_packet(unsigned int arg0, u8 *arg1, u8 *arg2);
u8 *start_ep0(u8 *priv);
u8 *start_epx(u8 *priv, unsigned int fifo);
irqreturn_t akotg_usbhc_irq(void *arg0);
void reset_otg(void);
void port_power(char *arg0, int arg1);
bool akotg_dma_irq(u32 arg0, void *arg1);
int akotg_usbhc_urb_dequeue(struct usb_hcd *hcd, struct urb *urb, int status);
int akotg_usbhc_urb_enqueue(struct usb_hcd *hcd, struct urb *urb, gfp_t mem_flags);
void akotg_usbhc_endpoint_reset(struct usb_hcd *hcd, struct usb_host_endpoint *ep);
void akotg_usbhc_endpoint_disable(struct usb_hcd *hcd, struct usb_host_endpoint *ep);
u16 akotg_usbhc_get_frame(void *arg1);
int akotg_usbhc_hub_status_data(struct usb_hcd *hcd, char *buf);
void akotg_usbhc_hub_descriptor(u32 arg0, u8 *arg1);
void akotg_usbhc_timer(unsigned long data);
int akotg_usbhc_hub_control(struct usb_hcd *hcd, u16 typeReq, u16 wValue, u16 wIndex, char *buf, u16 wLength);
int akotg_usbhc_bus_suspend(struct usb_hcd *hcd);
int akotg_usbhc_bus_resume(struct usb_hcd *hcd);
void akotg_usbhc_stop(struct usb_hcd *hcd);
int akotg_usbhc_reset(struct usb_hcd *hcd);
int akotg_usbhc_start(struct usb_hcd *hcd);
u32 ak_usb_if_version(void);
void ak_usb_set_function_addr(void **arg0, u8 arg1);
void ak_usb_write_fifo(void **arg0, unsigned int arg1, const u8 *buf, unsigned int len);
void ak_usb_epx_tx_csr_reset_all(void **arg0, u8 arg1);
void ak_usb_epx_tx_csr_reset(void **arg0, u8 arg1);
void ak_usb_ep0_csr_reset(void **arg0);
void ak_usb_epx_tx_csr_close_dma(void **arg0, u8 arg1);
void ak_usb_epx_rx_csr_reset_all(void **arg0, u8 arg1);
void ak_usb_epx_rx_csr_close_dma(void **arg0, u8 arg1);
void ak_usb_send_setup_token(void **arg0);
void ak_usb_send_status_token(void **arg0, int arg1);
void ak_usb_send_in_token(void **arg0, int arg1);
void ak_usb_send_out_token(void **arg0, unsigned int arg1);
void ak_usb_enable_rx_dma_request(void **arg0, u8 arg1, int arg2);
void ak_usb_set_rx_rqpktcount(void **arg0, unsigned int arg1, u16 arg2);
u16 ak_usb_get_rx_rqpktcount(void **arg1, int arg2);
void ak_usb_dma_set_address(void **arg0, unsigned int arg1, u32 arg2);
u32 ak_usb_dma_get_address(void **arg1, int arg2);
void ak_usb_dma_set_count(void **arg0, unsigned int arg1, u32 arg2);
u32 ak_usb_dma_get_count(void **arg1, int arg2);
u32 ak_usb_dma_get_control(void **arg1, int arg2);
void ak_usb_dma_enable(void **arg0, u32 arg1, int arg2, int arg3, u8 arg4, u8 arg5);
void ak_usb_dma_disable(void **arg0, unsigned int arg1);
u8 ak_usb_is_tx_packet_transmitted(void **arg0, u8 ep);
u8 ak_usb_is_tx_fifo_not_empty(void **arg0, u8 ep);
void ak_usb_enable_tx_dma_request(void **arg0, u8 arg1, int arg2);
void ak_usb_disable_epx_tx_interrupt(void **arg0, unsigned int ep);
void ak_usb_enable_epx_tx_interrupt(void **arg0, unsigned int ep);
void ak_usb_enable_epx_rx_interrupt(void **arg0, unsigned int ep);
void ak_usb_disable_epx_rx_interrupt(void **arg0, unsigned int ep);
void ak_usb_set_epx_tx_mode(void **arg0, u8 ep);
void ak_usb_set_epx_rx_mode(void **arg0, u8 ep);
void ak_usb_sof_irq_on(void **arg0);
void ak_usb_sof_irq_off(void **arg0);
u16 ak_usb_get_tx_csr(void **arg0, u8 arg1);
u16 ak_usb_get_rx_csr(void **arg0, u8 arg1);
unsigned int ak_usb_is_stall(int arg0, unsigned int arg1, unsigned int arg2);
unsigned int ak_usb_is_nak_timeout(int arg0, int arg1, u32 arg2, u32 arg3);
unsigned int ak_usb_is_time_expired(int arg0, unsigned int arg1, unsigned int arg2, unsigned int arg3);
unsigned int ak_usb_is_rx_iso_data_error(int arg0, int arg1, u32 arg2);
unsigned int ak_usb_is_rx_iso_incomplete(int arg0, int arg1, u32 arg2);
unsigned int ak_usb_is_rx_iso_pid_error(int arg0, int arg1, u32 arg2);
unsigned int ak_usb_is_tx_iso_incomplete(int arg0, int arg1, u32 arg2);
void ak_usb_ep0_flush_fifo(void **arg0);
void ak_usb_epx_flush_tx_fifo(void **arg0, u8 ep);
void ak_usb_reset_tx_data_toggle(void **arg0, u8 arg1);
void ak_usb_reset_rx_data_toggle(void **arg0, u8 arg1);
void ak_usb_epx_flush_rx_fifo(void **arg0, u8 ep);
u16 ak_usb_get_rx_receviced_bytes(void **arg0, u8 arg1);
void ak_usb_read_fifo(void **arg0, unsigned int arg1, u8 *buf, unsigned int avail, unsigned int len);
void ak_usb_clear_rxpktrdy(void **arg0, int arg1);
void ak_usb_generate_reset_signal(void **arg0);
void ak_usb_hold_reset_signal(void **arg0);
void ak_usb_release_reset_signal(void **arg0);
u8 ak_usb_get_common_intr_status(void **arg1);
u16 ak_usb_get_tx_intr_status(void **arg1);
u16 ak_usb_get_rx_intr_status(void **arg1);
u32 ak_usb_get_dma_intr_status(void **arg1);
unsigned int ak_usb_is_session_request_intr(unsigned int intr);
unsigned int ak_usb_is_suspend_intr(unsigned int intr);
unsigned int ak_usb_is_ep0_intr(unsigned int intr);
unsigned int ak_usb_is_epx_intr(unsigned int ep, unsigned int intr);
unsigned int ak_usb_is_sof_intr(unsigned int intr);
unsigned int ak_usb_is_connect_intr(unsigned int intr);
unsigned int ak_usb_is_disconnect_intr(unsigned int intr);
unsigned int ak_usb_is_babble_intr(unsigned int intr);
unsigned int ak_usb_is_vbus_error_intr(unsigned int intr);
unsigned int ak_usb_is_resume_intr(unsigned int intr);
void ak_usb_host_session_end(void **arg0);
void ak_usb_host_session_start(void **arg0);
void ak_usb_enable_suspenddm_and_high_speed(void **arg0);
void ak_usb_enable_common_intr_without_sof(void **arg0);
void ak_usb_disable_ep0_interrupt(void **arg0);
u32 ak_usb_get_ep_type(int arg0);
void ak_usb_set_epx_tx_type(void **arg0, u8 arg1, u8 arg2, u8 arg3);
void ak_usb_set_epx_rx_type(void **arg0, u8 arg1, u8 arg2, u8 arg3);
void ak_usb_set_tx_max_packetsize(void **arg0, u8 arg1, u16 arg2);
void ak_usb_set_tx_nak_timeout(void **arg0, u8 arg1, u8 arg2);
void ak_usb_disable_tx_nak_timeout(void **arg0, u8 arg1);
void ak_usb_set_tx_polling_interval(void **arg0, u8 arg1, u8 arg2);
void ak_usb_set_rx_max_packetsize(void **arg0, u8 ep, u16 max_packetsize);
void ak_usb_set_rx_nak_timeout(void **arg0, u8 ep, u8 nak_timeout);
void ak_usb_disable_rx_nak_timeout(void **arg0, u8 ep);
void ak_usb_set_rx_polling_interval(void **arg0, u8 ep, u8 interval);
u8 ak_usb_is_full_or_high_speed(void **arg0);
bool ak_usb_is_high_speed(void **arg0);
void ak_usb_disable_common_intr(void **arg0);
void ak_usb_generate_resume_signal(void **arg0);
void ak_usb_enter_suspend(void **arg0);
void ak_usb_clear_all_interrupts(void **arg0);
void ak_usb_generate_test_packet(void **arg0);
void ak_usb_clear_epx_tx_data_toggle(void **arg0, u8 ep);
void ak_usb_clear_epx_rx_data_toggle(void **arg0, u8 ep);
void ak_usb_reset_fifo_addr_and_size(void **arg0, u8 arg1);
void ak_usb_set_fifo_addr_and_size(void **arg0, u8 ep, int is_rx, u16 addr, u16 size);
void ak_usb_enable_ep0_interrupt(void **arg0);
void ak_usb_disable_epx_interrupt(void **arg0, unsigned int ep);
void ak_usb_disable_ep_interrupt(void **arg0, unsigned int ep);
void ak_usb_epx_flush_fifo(void **arg0, u8 ep);
void ak_usb_flush_ep_fifo(void **arg0, u8 ep);
void ak_usb_reset_endpoint(void **arg0, u8 ep);
void ak_usb_reset_endpoints(void **arg0);
u8 ak_usb_get_power(void **arg0);
u8 ak_usb_get_devctl(void **arg0);
int init_module(void);
void cleanup_module(void);

int akotg_hc_remove(struct platform_device *pdev)
{
	struct usb_hcd *hcd = platform_get_drvdata(pdev);
	u8 *priv = (u8 *)hcd->hcd_priv;
	int i;

	if (g_otghc_wq != NULL) {
		cancel_delayed_work_sync(&g_otg_rest);
		flush_workqueue(g_otghc_wq);
		destroy_workqueue(g_otghc_wq);
		g_otghc_wq = NULL;
	}

	usb_remove_hcd(hcd);
	if (*(int *)(priv + 0x5c) > 0) {
		free_irq(*(int *)(priv + 0x5c), hcd);
		*(int *)(priv + 0x5c) = -1;
	}

	/* Six 0x10-byte entries at +0x60: state at +1, ep index at +3. */
	for (i = 0; i < 6; i++) {
		u8 *ch = priv + 0x60 + i * 0x10;

		if (ch[1] == 2) {
			u8 *ep = *(u8 **)(priv + 0x3c + ch[3] * 4);

			if (ep != NULL) {
				int retry = 21;

				do {
					if (*(int *)(ep + 0x20) == 0)
						break;
					udelay(100);
				} while (--retry);
			}
		}
		ch[1] = 0;
	}

	/* +0 holds the clk pointer. */
	*(u32 *)priv = 0;
	proc_remove(akotg_proc_entry);
	usb_put_hcd(hcd);
	return 0;
}

/* The binary returns single_open()'s r0 unchanged, so the result is returned. */
int ion_info_open(struct inode *inode, struct file *file)
{
	return single_open(file, proc_usb_show, NULL);
}

/*
 * seq_file show callback. The stock function only reads its first argument,
 * the seq_file, so v is unused.
 * The role is bits 12..13 of the word at 0xf0008000 + 0x58, read with a
 * plain load as in the binary. A value of 1 means "host".
 */
int proc_usb_show(struct seq_file *m, void *v)
{
	const char *role;
	unsigned int i;

	if (((*(u32 *)(0xf0008000 + 0x58)) >> 12 & 3) == 1)
		role = "host";
	else
		role = "unknown";

	seq_printf(m,
		   "usb_role: %s\nin_packets:         %lu\nout_packets:    %lu\ntx_irq:         %lu\nrx_irq:         %lu\nep0_irq:        %lu\ndma_irq:        %lu\nin_bytes:       %lu\nout_bytes:      %lu\nrx_dma_irq:         %lu\ntx_dma_irq:         %lu\n",
		   role, in_packets, out_packets, tx_irq, rx_irq, ep0_irq, dma_irq,
		   in_bytes, out_bytes, rx_dma_irq, tx_dma_irq);

	for (i = 0; i < 6; i++)
		pr_debug("dma_ctl_reg[%x] = 0x%x\n", i,
			 ak_usb_dma_get_control(akotg_usb_if, i & 0xff));

	return 0;
}

/* Delay hook: its address is stored by the probe code (literal at .text+0x67c). */
void akotg_hc_udelay(unsigned int us)
{
	udelay(us);
}

int akotg_hc_probe(struct platform_device *pdev)
{
	struct device *dev = &pdev->dev;
	struct reset_control **rst;
	struct resource *res;
	struct list_head *lists;
	struct timer_list *timer;
	struct usb_hcd *hcd;
	struct clk **clk;
	unsigned int dma_irq;
	u8 **qh_slot;
	u8 *priv;
	int irq;
	int ret;
	int i;

	res = platform_get_resource(pdev, IORESOURCE_MEM, 0);
	if (!res)
		return -ENODEV;

	usb_hc_base_addr = devm_ioremap_resource(dev, res);
	if (IS_ERR(usb_hc_base_addr)) {
		printk(KERN_ERR "usb_hc_base_addr ioremap failed %ld!\n",
		       PTR_ERR(usb_hc_base_addr));
		return -ENODEV;
	}

	/*
	 * stock: ak_mi_platform_device_get_dev_coherent_dma_mask()
	 * stock: ak_mi_platform_device_set_dev_coherent_dma_mask()
	 */
	if (!pdev->dev.coherent_dma_mask)
		pdev->dev.coherent_dma_mask = DMA_BIT_MASK(32);
	/*
	 * stock: ak_mi_platform_device_get_dev_dma_mask()
	 * stock: ak_mi_platform_device_get_dev_coherent_dma_mask_ptr()
	 * stock: ak_mi_platform_device_set_dev_dma_mask()
	 */
	if (!pdev->dev.dma_mask)
		pdev->dev.dma_mask = &pdev->dev.coherent_dma_mask;

	hcd = usb_create_hcd(&akotg_hcd_driver, dev, akotg_hcd_driver.product_desc);
	if (!hcd) {
		ret = -ENOMEM;
		goto err;
	}
	priv = (u8 *)hcd->hcd_priv;

	hcd->rsrc_start = res->start;
	hcd->rsrc_len = resource_size(res);

	/*
	 * The reset, deassert and clock failures below all return 0 and do not
	 * release hcd. Suspected vendor bug, kept.
	 */
	rst = (struct reset_control **)(priv + 0x104);
	/* stock: ak_mi_platform_device_get_dev_of_node() */
	*rst = devm_reset_control_get(dev, pdev->dev.of_node->name);
	if (IS_ERR(*rst)) {
		dev_err(dev, "No reset controller specified\n");
		ret = 0;
		goto err;
	}
	ret = reset_control_assert(*rst);
	if (ret) {
		dev_err(dev, "unable to reset_control_assert\n");
		ret = 0;
		goto err;
	}
	udelay(1);
	ret = reset_control_deassert(*rst);
	if (ret) {
		dev_err(dev, "unable to reset_control_deassert\n");
		ret = 0;
		goto err;
	}

	clk = (struct clk **)priv;
	*clk = devm_clk_get(dev, NULL);
	if (IS_ERR(*clk)) {
		dev_err(dev, "usb otg hs clocks missing\n");
		*clk = NULL;
		ret = 0;
		goto err;
	}
	clk_prepare(*clk);

	irq = platform_get_irq(pdev, 0);
	if (irq <= 0) {
		dev_err(dev, "Found HC with no IRQ. Check %s setup!\n",
			dev_name(dev));
		ret = -ENODEV;
		goto err;
	}
	*(int *)(priv + 0x58) = irq;

	INIT_LIST_HEAD((struct list_head *)(priv + 0xc8));
	lists = (struct list_head *)(priv + 0xd0);
	for (i = 0; i < 6; i++)
		INIT_LIST_HEAD(&lists[i]);

	qh_slot = (u8 **)(priv + 0x3c);
	for (i = 0; i < 7; i++)
		qh_slot[i] = NULL;

	timer = (struct timer_list *)(priv + 4);
	setup_timer(timer, akotg_usbhc_timer, (unsigned long)priv);

	INIT_LIST_HEAD((struct list_head *)(priv + 0x108));

	hcd->speed = HCD_USB2;

	akotg_controller.base = usb_hc_base_addr;
	akotg_controller.udelay = akotg_hc_udelay;
	akotg_controller.fifo_count = 6;

	ret = usb_add_hcd(hcd, irq, IRQF_SHARED);
	if (ret) {
		usb_put_hcd(hcd);
		goto err;
	}

	/* Six 0x18-byte entries; the first word is the number 1..6. */
	for (i = 0; i < 6; i++) {
		u32 *map = (u32 *)(akotg_epfifo_mapping + i * 0x18);

		map[0] = i + 1;
		map[1] = 0;
		map[2] = 0;
		map[3] = 0;
		map[4] = 0;
		map[5] = 0;
		ak_usb_reset_fifo_addr_and_size(akotg_usb_if, (i + 1) & 0xff);
	}

	/* Six 16-byte entries at priv + 0x60. */
	memset(priv + 0x60, 0, 0x60);
	for (i = 0; i < 6; i++) {
		u8 *ch = priv + 0x60 + i * 0x10;

		ch[0] = i;
		ch[1] = 0;
	}

	dma_irq = platform_get_irq(pdev, 1);
	ret = request_irq(dma_irq, (irq_handler_t)akotg_dma_irq, IRQF_SHARED,
			  "otgdma", hcd);
	if (ret < 0) {
		*(int *)(priv + 0x5c) = -1;
		dev_err(dev, "request irq %d failed\n", dma_irq);
	} else {
		*(int *)(priv + 0x5c) = dma_irq;
	}

	akotg_proc_entry = proc_create_data("usb", 0, NULL, &akotg_proc_fops, NULL);
	dev_info(dev, "Usb otg-hs controller driver initialized\n");
	/* A failed request_irq() is returned although the hcd stays added. */
	return ret;

err:
	dev_err(dev, "Usb otg-hs controller driver initialized error\n");
	return ret;
}

/*
 * No symbol; the name is the function name in the pr_debug() descriptor.
 * arg0 is the hcd private data (hcd->hcd_priv). In ep, +0x00 is the
 * usb_host_endpoint, +0x0c is nextpid and +0x24 is a list node.
 */
void finish_request_ep0(void *arg0, u8 *ep, struct urb *urb, int status)
{
	struct usb_hcd *hcd = container_of(arg0, struct usb_hcd, hcd_priv);
	struct list_head *node;

	pr_debug("USBHS: Finishing EP0 URB Request..., urb %p actual_length %d\n",
		 urb, urb->actual_length);

	if (usb_pipecontrol(urb->pipe))
		*(u8 *)(ep + 0xc) = USB_PID_SETUP;

	usb_hcd_unlink_urb_from_ep(hcd, urb);
	usb_hcd_giveback_urb(hcd, urb, status);

	/* leave the endpoint in place while it still has URBs queued */
	if (!list_empty(&(*(struct usb_host_endpoint **)ep)->urb_list))
		return;

	node = (struct list_head *)(ep + 0x24);
	if (!list_empty(node)) {
		list_del_init(node);
		if (ep == *(u8 **)((u8 *)arg0 + 0x20))
			*(u8 **)((u8 *)arg0 + 0x20) = NULL;
	}
}

/*
 * FUN_00010788. No symbol; the name is the function name in the pr_debug()
 * descriptor.
 * arg0 is the hcd private data (hcd->hcd_priv). The first word of qh is the
 * usb_host_endpoint.
 */
void finish_request_epx(void *arg0, u8 *qh, struct urb *urb, int status)
{
	struct usb_hcd *hcd = container_of(arg0, struct usb_hcd, hcd_priv);
	u8 *priv = arg0;
	struct usb_host_endpoint *hep;
	struct list_head *entry;
	u8 **slot;

	pr_debug("USBHS: Finishing EP%d URB Request..., urb %p actual_length %d\n",
		 usb_pipeendpoint(urb->pipe), urb, urb->actual_length);
	usb_hcd_unlink_urb_from_ep(hcd, urb);
	usb_hcd_giveback_urb(hcd, urb, status);

	hep = *(struct usb_host_endpoint **)qh;
	if (!list_empty(&hep->urb_list)) {
		struct urb *next = list_first_entry(&hep->urb_list, struct urb,
						    urb_list);

		*(u8 *)(qh + 0xc) = usb_pipein(next->pipe) ?
				    USB_PID_IN : USB_PID_OUT;
		return;
	}

	entry = (struct list_head *)(qh + 0x24);
	if (list_empty(entry))
		return;
	list_del_init(entry);

	slot = (u8 **)(priv + 0x20) + *(u8 *)(qh + 0xb);
	if (qh == *slot)
		*slot = NULL;

	/*
	 * Suspected vendor bug: urb->pipe is read after the urb was given
	 * back.
	 */
	if (usb_pipeint(urb->pipe) || usb_pipeisoc(urb->pipe)) {
		if (--*(int *)(priv + 0x100) == 0)
			ak_usb_sof_irq_off(akotg_usb_if);
	}
}

/*
 * FUN_000108a4. No symbol; the name is the __func__ string in its
 * "USBHS: %s: ep %p" log.
 *
 * priv (hcd->hcd_priv): active ep per FIFO at +0x3c; six 16-byte DMA channel
 * entries at +0x60 (+0 channel, +1 state, 2 = in use, +3 FIFO number,
 * +4 size, +8 DMA address).
 *
 * ep: +0 usb_host_endpoint, +8 max packet size, +0xa endpoint number,
 * +0xb FIFO number, +0xc next PID, +0x12 length of the current packet,
 * +0x14 DMA in use, +0x18 DMA packet count, +0x1c current iso packet,
 * +0x20 busy flag.
 *
 * Returns 1 after a stall, NAK timeout or expired retries, else 0.
 *
 * Uncertain: the meaning of arg2. The irq handler passes the ep's DMA flag
 * (+0x14) for a TX interrupt and 0 otherwise. When it is set, the busy flag
 * is kept and only errors and unlinked urbs are handled. The names of the
 * DMA channel fields are inferred from how they are used here.
 */
int done(u8 *priv, u8 *ep, int arg2)
{
	struct usb_iso_packet_descriptor **iso =
		(struct usb_iso_packet_descriptor **)(ep + 0x1c);
	struct usb_device *udev;
	struct urb *urb;
	unsigned int fifo = 0;
	unsigned int is_out;
	unsigned int type;
	int status = -EINPROGRESS;
	int error = 0;
	int is_in;
	u8 num;
	u8 tx_csr;
	u8 rx_csr;
	int i;

	if (!ep)
		return 0;

	pr_debug("USBHS: %s: ep %p\n", __func__, ep);

	if (!arg2)
		*(u32 *)(ep + 0x20) = 0;

	urb = list_entry((*(struct usb_host_endpoint **)ep)->urb_list.next,
			 struct urb, urb_list);
	is_in = usb_pipein(urb->pipe);
	is_out = !is_in;
	type = usb_pipetype(urb->pipe);

	if (*(u8 *)(ep + 0xa)) {
		unsigned long flags;

		local_irq_save(flags);
		for (i = 0; i < 6; i++) {
			u8 *map = akotg_epfifo_mapping + i * 0x18;

			if (*(u32 *)(map + 4) &&
			    *(u8 *)(ep + 0xa) == *(u32 *)(map + 8) &&
			    is_out == *(u32 *)(map + 0xc))
				break;
		}
		if (i == 6) {
			local_irq_restore(flags);
			BUG();
		}
		fifo = *(u32 *)(akotg_epfifo_mapping + i * 0x18);
		local_irq_restore(flags);
	}
	num = fifo;

	tx_csr = ak_usb_get_tx_csr(akotg_usb_if, num);
	rx_csr = ak_usb_get_rx_csr(akotg_usb_if, num);

	if (ak_usb_is_stall(num, rx_csr, tx_csr)) {
		printk(KERN_ERR "STALL\n");
		status = -EPIPE;
		error = 1;
	}
	if (ak_usb_is_nak_timeout(num, type, rx_csr, tx_csr)) {
		printk(KERN_ERR "NAK timeout\n");
		status = -ETIMEDOUT;
		error = 1;
	}
	if (ak_usb_is_time_expired(num, type, rx_csr, tx_csr)) {
		printk(KERN_ERR "Error, times expired\n");
		status = -EPROTO;
		error = 1;
	}
	/* The iso errors are only logged. */
	if (ak_usb_is_rx_iso_data_error(num, type, rx_csr))
		printk(KERN_ERR "Data Error\n");
	if (ak_usb_is_rx_iso_incomplete(num, type, rx_csr))
		printk(KERN_ERR "Incomplete RX\n");
	if (ak_usb_is_rx_iso_pid_error(num, type, rx_csr))
		printk(KERN_ERR "PID Error\n");
	if (ak_usb_is_tx_iso_incomplete(num, type, tx_csr))
		printk(KERN_ERR "Incomplete TX\n");

	if (error) {
		printk(KERN_ERR "error: epfifo %x, is_out %x, urbstat %d\n",
		       fifo, is_out, status);
		*(u32 *)(ep + 0x20) = 0;
		if (usb_pipeisoc(urb->pipe))
			(*iso)->status = status;

		if (fifo == 0) {
			ak_usb_ep0_flush_fifo(akotg_usb_if);
			ak_usb_ep0_csr_reset(akotg_usb_if);
		} else if (is_in) {
			if (status == -EPIPE) {
				ak_usb_reset_rx_data_toggle(akotg_usb_if, num);
			} else {
				ak_usb_epx_flush_rx_fifo(akotg_usb_if, num);
				ak_usb_epx_rx_csr_reset_all(akotg_usb_if, num);
			}
		} else if (status == -EPIPE) {
			ak_usb_reset_tx_data_toggle(akotg_usb_if, num);
		} else {
			ak_usb_epx_flush_tx_fifo(akotg_usb_if, num);
			ak_usb_epx_tx_csr_reset_all(akotg_usb_if, num);

			/* Release the FIFO's DMA channels, used or not. */
			for (i = 0; i < 6; i++) {
				u8 *ch = priv + 0x60 + i * 0x10;

				if (num != 0 && ch[3] != num)
					continue;

				if (ch[1] == 2) {
					u8 *active = ((u8 **)(priv + 0x3c))[ch[3]];

					if (active) {
						int timeout = 21;

						while (*(u32 *)(active + 0x20)) {
							udelay(100);
							if (--timeout == 0)
								break;
						}
					}
				}
				ch[1] = 0;
			}
		}

		if (*(u8 *)(ep + 0x14)) {
			for (i = 0; i < 6; i++) {
				u8 *ch = priv + 0x60 + i * 0x10;

				if (num != 0 && ch[3] != num)
					continue;

				if (ch[1] == 2) {
					u8 *active = ((u8 **)(priv + 0x3c))[ch[3]];

					if (active) {
						int timeout = 21;

						while (*(u32 *)(active + 0x20)) {
							udelay(100);
							if (--timeout == 0)
								break;
						}
					}
				}
				ch[1] = 0;
			}
			*(u8 *)(ep + 0x14) = 0;
		}
		goto check_status;
	}

	if (arg2)
		goto check_status;

	udev = urb->dev;
	type = usb_pipetype(urb->pipe);

	switch (*(u8 *)(ep + 0xc)) {
	case USB_PID_OUT:
		urb->actual_length += *(u16 *)(ep + 0x12);
		pr_debug("USBHS: out urb %p actual_length %d\n", urb,
			 urb->actual_length);

		if (type == PIPE_ISOCHRONOUS) {
			(*iso)->actual_length += *(u16 *)(ep + 0x12);
			if ((*iso)->actual_length == (*iso)->length) {
				(*iso)->status = 0;
				(*iso)++;
				if (*iso - urb->iso_frame_desc >=
				    urb->number_of_packets) {
					*iso = NULL;
					status = 0;
				}
			}
			break;
		}

		usb_dotoggle(udev, *(u8 *)(ep + 0xa), 1);
		if (urb->actual_length == urb->transfer_buffer_length) {
			if (usb_pipecontrol(urb->pipe)) {
				pr_debug("USBHS: NEXT Packet: Status Packet.\n");
				*(u8 *)(ep + 0xc) = USB_PID_ACK;
			} else if (*(u16 *)(ep + 0x12) < *(u16 *)(ep + 8) ||
				   !(urb->transfer_flags & URB_ZERO_PACKET)) {
				status = 0;
			}
		}
		break;

	case USB_PID_IN: {
		u8 *buf;
		int len;
		int count;

		if (*(u8 *)(ep + 0x14)) {
			int dma_len = 0;

			for (i = 0; i < 6; i++) {
				u8 *ch = priv + 0x60 + i * 0x10;
				int left;
				u32 addr;

				if (ch[3] != *(u8 *)(ep + 0xb) || ch[1] != 2)
					continue;

				left = ak_usb_get_rx_rqpktcount(akotg_usb_if,
							*(u8 *)(ep + 0xb));
				/*
				 * Wait, without a timeout, until the DMA
				 * address matches the packets received.
				 */
				do {
					addr = ak_usb_dma_get_address(akotg_usb_if,
								      ch[0]);
					dma_len = (*(int *)(ep + 0x18) - 1 -
						   left) * *(u16 *)(ep + 8);
				} while (addr - *(u32 *)(ch + 8) != dma_len);
				break;
			}

			urb->actual_length += dma_len;
			if (type == PIPE_ISOCHRONOUS)
				(*iso)->actual_length += dma_len;

			for (i = 0; i < 6; i++) {
				u8 *ch = priv + 0x60 + i * 0x10;

				if (fifo == ch[3] && ch[1] == 2) {
					dma_unmap_single(NULL,
							 *(dma_addr_t *)(ch + 8),
							 *(u32 *)(ch + 4),
							 DMA_FROM_DEVICE);
					break;
				}
			}

			for (i = 0; i < 6; i++) {
				u8 *ch = priv + 0x60 + i * 0x10;

				if (num != 0 && ch[3] != num)
					continue;

				if (ch[1] == 2) {
					u8 *active = ((u8 **)(priv + 0x3c))[ch[3]];

					if (active) {
						int timeout = 21;

						while (*(u32 *)(active + 0x20)) {
							udelay(100);
							if (--timeout == 0)
								break;
						}
					}
				}
				ch[1] = 0;
			}
			*(u8 *)(ep + 0x14) = 0;
		}

		/* The last packet, or the only one without DMA, is in the FIFO. */
		if (type == PIPE_ISOCHRONOUS)
			buf = (u8 *)urb->transfer_buffer + (*iso)->offset;
		else
			buf = (u8 *)urb->transfer_buffer + urb->actual_length;
		prefetchw(buf);

		len = ak_usb_get_rx_receviced_bytes(akotg_usb_if, num);
		count = len;
		if (len > *(u16 *)(ep + 0x12)) {
			printk(KERN_ERR "USB_PID_IN(OverFlow): len=%d, ep->length=%d\n",
			       len, *(u16 *)(ep + 0x12));
			count = *(u16 *)(ep + 0x12);
			status = -EOVERFLOW;
			if (type == PIPE_ISOCHRONOUS)
				(*iso)->status = -EOVERFLOW;
		}
		urb->actual_length += count;
		if (type == PIPE_ISOCHRONOUS)
			(*iso)->actual_length += count;

		ak_usb_read_fifo(akotg_usb_if, num, buf, count, len);
		pr_debug("USBHS: in urb %p actual_length %d\n", urb,
			 urb->actual_length);
		ak_usb_clear_rxpktrdy(akotg_usb_if, num);

		if (type != PIPE_ISOCHRONOUS)
			usb_dotoggle(udev, *(u8 *)(ep + 0xa), 0);

		if (status != -EINPROGRESS)
			break;

		if (type == PIPE_ISOCHRONOUS) {
			if (count < *(u16 *)(ep + 8) ||
			    (*iso)->actual_length == (*iso)->length) {
				(*iso)->status = 0;
				(*iso)++;
				if (*iso - urb->iso_frame_desc >=
				    urb->number_of_packets) {
					*iso = NULL;
					status = 0;
				}
			}
		} else if (count < *(u16 *)(ep + 8) ||
			   urb->actual_length == urb->transfer_buffer_length) {
			if (usb_pipecontrol(urb->pipe)) {
				pr_debug("USBHS: NEXT Packet: Status Packet.\n");
				*(u8 *)(ep + 0xc) = USB_PID_ACK;
			} else {
				status = 0;
			}
		}
		break;
	}

	case USB_PID_SETUP:
		if (urb->transfer_buffer_length == urb->actual_length) {
			pr_debug("USBHS: NEXT Packet: Status Packet.\n");
			*(u8 *)(ep + 0xc) = USB_PID_ACK;
		} else if (usb_pipeout(urb->pipe)) {
			pr_debug("USBHS: NEXT Packet: OUT Packet.\n");
			usb_settoggle(udev, 0, 1, 1);
			*(u8 *)(ep + 0xc) = USB_PID_OUT;
		} else {
			pr_debug("USBHS: NEXT Packet: IN Packet.\n");
			usb_settoggle(udev, 0, 0, 1);
			*(u8 *)(ep + 0xc) = USB_PID_IN;
		}
		break;

	case USB_PID_ACK:
		if (is_in)
			ak_usb_clear_rxpktrdy(akotg_usb_if, num);
		status = 0;
		break;

	default:
		printk(KERN_ERR "nextpid error 0x%x\n", *(u8 *)(ep + 0xc));
		break;
	}

check_status:
	if (status == -EINPROGRESS && !urb->unlinked)
		return error;

	if (*(u8 *)(ep + 0xa) == 0) {
		finish_request_ep0(priv, ep, urb, status);
		*(u8 **)(priv + 0x3c) = NULL;
	} else {
		finish_request_epx(priv, ep, urb, status);
		*(u8 **)(priv + 0x3c + fifo * 4) = NULL;
	}

	return error;
}

/*
 * No symbol and no strings in this function, so the name comes from its only
 * callee. Clears five u32 fields at +4..+0x14, then resets the FIFO address
 * and size using the byte at +0 as the second argument.
 */
void ak_usb_reset_fifo_state(u8 *arg0)
{
	*(u32 *)(arg0 + 4) = 0;
	*(u32 *)(arg0 + 8) = 0;
	*(u32 *)(arg0 + 0xc) = 0;
	*(u32 *)(arg0 + 0x10) = 0;
	*(u32 *)(arg0 + 0x14) = 0;
	ak_usb_reset_fifo_addr_and_size(akotg_usb_if, *arg0);
}

/*
 * No symbol; named from the __func__ string "in_packet" in its logs.
 *
 * arg0 is the hcd private data. It holds six DMA channel records of 0x10
 * bytes at +0x60, one per epfifo 1..6: channel number at +0, state at +1
 * (0 free, 1 allocated, 2 running), direction at +2 (0 rx, 2 tx), epfifo at
 * +3, byte count at +4, bus address at +8, start time in jiffies at +0xc.
 *
 * arg1 is the endpoint: max packet size (u16) at +8, endpoint number at +0xa,
 * epfifo at +0xb, current transfer length (u16) at +0x12, DMA-in-use flag at
 * +0x14, requested packet count at +0x18, current iso frame descriptor at
 * +0x1c.
 *
 * arg2 is the urb.
 *
 * Uncertain: the field and state names above are inferred from use, the
 * binary has no names for them.
 */
void in_packet(u8 *arg0, u8 *arg1, u8 *arg2)
{
	struct urb *urb = (struct urb *)arg2;
	struct usb_iso_packet_descriptor *desc;
	u32 maxpacket = *(u16 *)(arg1 + 8);
	unsigned int type = usb_pipetype(urb->pipe);
	unsigned int idx;
	u32 packets;
	u32 count;
	u32 len;
	dma_addr_t phyaddr;
	u8 *chan;
	u8 dma_on = 0;
	u8 channel;
	u8 epfifo;
	u8 dir;

	if (type == PIPE_ISOCHRONOUS) {
		desc = *(struct usb_iso_packet_descriptor **)(arg1 + 0x1c);
		len = desc->length - desc->actual_length;
	} else {
		len = urb->transfer_buffer_length - urb->actual_length;
	}

	pr_debug("USBHS: Packet: IN Packet (EP%d FIFO%d %s), Length %d, maxpacket %d, cpu_mode %d\n",
		 arg1[0xa], arg1[0xb], akotg_pipe_names[type], len, maxpacket,
		 cpu_mode);

	*(u16 *)(arg1 + 0x12) = min(len, maxpacket);

	if (type == PIPE_ISOCHRONOUS) {
		desc = *(struct usb_iso_packet_descriptor **)(arg1 + 0x1c);
		pr_debug("USBHS: packet %d: offset 0x%x length %d\n",
			 (int)(desc - urb->iso_frame_desc), desc->offset,
			 desc->length);
	}

	in_packets++;
	in_bytes += *(u16 *)(arg1 + 0x12);

	ak_usb_set_function_addr(akotg_usb_if, usb_pipedevice(urb->pipe));

	if (arg1[0xa] == 0) {
		ak_usb_send_in_token(akotg_usb_if, 0);
		return;
	}

	if (cpu_mode != 0)
		goto send_token;
	if (arg1[0xb] == 0 || len < maxpacket)
		goto send_token;

	/*
	 * Round up to whole packets. Suspected vendor bug: the DMA count can
	 * then exceed the space left in the transfer buffer.
	 */
	count = len - len % maxpacket;
	if (count < len)
		count += maxpacket;

	if (type == PIPE_ISOCHRONOUS) {
		desc = *(struct usb_iso_packet_descriptor **)(arg1 + 0x1c);
		phyaddr = desc->offset + desc->actual_length + urb->transfer_dma;
	} else {
		phyaddr = urb->transfer_dma + urb->actual_length;
	}
	if (phyaddr == 0 || urb->transfer_dma == 0) {
		printk(KERN_ERR "rx phyaddr error!\n");
		goto send_token;
	}
	if (phyaddr & 3)
		goto send_token;

	pr_debug("USBHS: %s: phyaddr 0x%x\n", __func__, phyaddr);

	/* Claim the DMA channel that belongs to this epfifo. */
	chan = NULL;
	idx = arg1[0xb] - 1;
	if (idx < 6 && arg0[0x60 + idx * 0x10 + 1] == 0) {
		arg0[0x60 + idx * 0x10 + 1] = 1;
		chan = arg0 + 0x60 + idx * 0x10;
	}
	if (chan == NULL) {
		printk(KERN_ERR "%s: dma alloc fail. EPFIFO %d\n", __func__,
		       arg1[0xb]);
		goto send_token;
	}

	packets = count / maxpacket;
	ak_usb_enable_rx_dma_request(akotg_usb_if, arg1[0xb], 0);
	*(u32 *)(arg1 + 0x18) = packets;
	ak_usb_set_rx_rqpktcount(akotg_usb_if, arg1[0xb], packets);

	/* The binary reads the epfifo again and repeats the range check. */
	epfifo = arg1[0xb];
	if ((unsigned int)epfifo - 1 < 6) {
		chan[2] = 0;
		*(u32 *)(chan + 4) = count;
		chan[3] = epfifo;
		*(u32 *)(chan + 8) = phyaddr;
	}

	channel = chan[0];
	dir = chan[2];
	epfifo = chan[3];
	ak_usb_dma_set_address(akotg_usb_if, channel, *(u32 *)(chan + 8));
	ak_usb_dma_set_count(akotg_usb_if, channel, *(u32 *)(chan + 4));
	ak_usb_dma_enable(akotg_usb_if, epfifo, channel, dir == 0, 0, 3);
	chan[1] = 2;

	/* The unrounded remaining length, truncated to 16 bits. */
	*(u16 *)(arg1 + 0x12) = len;
	*(u32 *)(chan + 0xc) = jiffies;
	dma_on = 1;

send_token:
	arg1[0x14] = dma_on;
	ak_usb_send_in_token(akotg_usb_if, arg1[0xb]);
}

/*
 * No symbol; named from the __func__ string "out_packet" in its logs.
 *
 * arg0 is the hcd private data. It holds six DMA channel records of 0x10
 * bytes at +0x60, one per epfifo 1..6: channel number at +0, state at +1
 * (0 free, 1 allocated, 2 running), direction at +2 (0 rx, 2 tx), epfifo at
 * +3, byte count at +4, bus address at +8, start time in jiffies at +0xc.
 *
 * arg1 is the endpoint: max packet size (u16) at +8, endpoint number at +0xa,
 * epfifo at +0xb, current transfer length (u16) at +0x12, DMA-in-use flag at
 * +0x14, current iso frame descriptor at +0x1c.
 *
 * arg2 is the urb.
 *
 * Uncertain: the field and state names above are inferred from use, the
 * binary has no names for them. Nothing explains why only epfifo 4 has its tx
 * interrupt disabled when DMA starts.
 */
void out_packet(u8 *arg0, u8 *arg1, u8 *arg2)
{
	struct urb *urb = (struct urb *)arg2;
	struct usb_iso_packet_descriptor *desc;
	u32 maxpacket = *(u16 *)(arg1 + 8);
	unsigned int type = usb_pipetype(urb->pipe);
	unsigned int idx;
	const u8 *buf;
	u16 pio_len;
	u32 count;
	u32 len;
	dma_addr_t phyaddr;
	u8 *chan;
	u8 channel;
	u8 epfifo;
	u8 dir;

	if (type == PIPE_ISOCHRONOUS) {
		desc = *(struct usb_iso_packet_descriptor **)(arg1 + 0x1c);
		buf = (u8 *)urb->transfer_buffer + desc->offset +
		      desc->actual_length;
		prefetch(buf);
		len = desc->length - desc->actual_length;
	} else {
		buf = (u8 *)urb->transfer_buffer + urb->actual_length;
		prefetch(buf);
		len = urb->transfer_buffer_length - urb->actual_length;
	}
	pio_len = min(len, maxpacket);

	pr_debug("USBHS: Packet: OUT Packet (EP%d FIFO%d %s), Length %d, maxpacket %d, cpu_mode %d\n",
		 arg1[0xa], arg1[0xb], akotg_pipe_names[type], len, maxpacket,
		 cpu_mode);

	out_packets++;

	if (type == PIPE_ISOCHRONOUS) {
		desc = *(struct usb_iso_packet_descriptor **)(arg1 + 0x1c);
		pr_debug("USBHS: packet %d: offset 0x%x length %d\n",
			 (int)(desc - urb->iso_frame_desc), desc->offset,
			 desc->length);
	}

	/* A packet still pending in the FIFO is only logged. */
	if (ak_usb_is_tx_packet_transmitted(akotg_usb_if, arg1[0xb]))
		pr_debug("USBHS: %s tx packet is ready!\n", __func__);

	if (cpu_mode != 0)
		goto pio;
	if (arg1[0xb] == 0 || len < maxpacket)
		goto pio;

	/*
	 * Whole packets only. out_bytes is updated here even if the DMA setup
	 * then fails, and the PIO path never updates it.
	 */
	count = len - len % maxpacket;
	out_bytes += count;

	if (type == PIPE_ISOCHRONOUS) {
		desc = *(struct usb_iso_packet_descriptor **)(arg1 + 0x1c);
		phyaddr = desc->offset + desc->actual_length + urb->transfer_dma;
	} else {
		phyaddr = urb->transfer_dma + urb->actual_length;
	}
	if (phyaddr == 0 || urb->transfer_dma == 0) {
		printk(KERN_ERR "tx phyaddr error!\n");
		goto pio;
	}
	if (phyaddr & 3)
		goto pio;

	pr_debug("USBHS: %s: phyaddr 0x%x\n", __func__, phyaddr);

	/* Claim the DMA channel that belongs to this epfifo. */
	chan = NULL;
	idx = arg1[0xb] - 1;
	if (idx < 6 && arg0[0x60 + idx * 0x10 + 1] == 0) {
		arg0[0x60 + idx * 0x10 + 1] = 1;
		chan = arg0 + 0x60 + idx * 0x10;
	}
	if (chan == NULL) {
		printk(KERN_ERR "%s: dma alloc fail. EPFIFO %d\n", __func__,
		       arg1[0xb]);
		goto pio;
	}

	ak_usb_enable_tx_dma_request(akotg_usb_if, arg1[0xb], 0);

	/* The binary reads the epfifo again and repeats the range check. */
	epfifo = arg1[0xb];
	if ((unsigned int)epfifo - 1 < 6) {
		chan[2] = 2;
		*(u32 *)(chan + 4) = count;
		chan[3] = epfifo;
		*(u32 *)(chan + 8) = phyaddr;
	}

	channel = chan[0];
	dir = chan[2];
	epfifo = chan[3];
	ak_usb_dma_set_address(akotg_usb_if, channel, *(u32 *)(chan + 8));
	ak_usb_dma_set_count(akotg_usb_if, channel, *(u32 *)(chan + 4));
	ak_usb_dma_enable(akotg_usb_if, epfifo, channel, dir == 0, 0, 3);
	chan[1] = 2;

	/* Truncated to 16 bits. */
	*(u16 *)(arg1 + 0x12) = count;
	*(u32 *)(chan + 0xc) = jiffies;
	if (arg1[0xb] == 4)
		ak_usb_disable_epx_tx_interrupt(akotg_usb_if, 4);

	/*
	 * Unlike the PIO path, this one never calls
	 * ak_usb_set_function_addr().
	 */
	arg1[0x14] = 1;
	return;

pio:
	arg1[0x14] = 0;
	ak_usb_enable_epx_tx_interrupt(akotg_usb_if, arg1[0xb]);
	ak_usb_set_function_addr(akotg_usb_if, usb_pipedevice(urb->pipe));
	ak_usb_write_fifo(akotg_usb_if, arg1[0xb], buf, pio_len);
	ak_usb_send_out_token(akotg_usb_if, arg1[0xb]);
	*(u16 *)(arg1 + 0x12) = pio_len;
}

/*
 * Named from the log string "USBHS: Packet: Setup Packet (EP %d)".
 * arg0 is unused in the binary.
 */
void ak_usb_send_setup_packet(unsigned int arg0, u8 *arg1, u8 *arg2)
{
	void *buf = *(void **)(arg2 + 0x5c);

	pr_debug("USBHS: Packet: Setup Packet (EP %d)\n", *(u8 *)(arg1 + 10));
	ak_usb_ep0_csr_reset(akotg_usb_if);
	ak_usb_set_function_addr(akotg_usb_if, (*(u32 *)(arg2 + 0x30) >> 8) & 0x7f);
	ak_usb_write_fifo(akotg_usb_if, 0, buf, 8);
	ak_usb_send_setup_token(akotg_usb_if);
	*(u16 *)(arg1 + 0x12) = 0;
}

/*
 * Named from the log string "USBHS: Packet: Status Packet (EP %d)".
 * arg0 is unused in the binary.
 */
void ak_usb_send_status_packet(unsigned int arg0, u8 *arg1, u8 *arg2)
{
	unsigned int bit7 = 0;

	pr_debug("USBHS: Packet: Status Packet (EP %d)\n", *(u8 *)(arg1 + 10));
	if (*(int *)(arg2 + 0x54) != 0)
		bit7 = (*(u32 *)(arg2 + 0x30) >> 7) & 1;
	ak_usb_set_function_addr(akotg_usb_if, (*(u32 *)(arg2 + 0x30) >> 8) & 0x7f);
	ak_usb_send_status_token(akotg_usb_if, bit7);
	*(u16 *)(arg1 + 0x12) = 0;
}

/*
 * Named from the __func__ string in its "USBHS: %s: urb %p" log.
 * priv: active ep0 at +0x3c, next ep0 at +0x20, ep0 schedule list at +0xc8.
 * ep: usb_host_endpoint at +0, next PID at +0xc, busy flag at +0x20,
 * schedule list node at +0x24.
 */
u8 *start_ep0(u8 *priv)
{
	struct list_head *head = (struct list_head *)(priv + 0xc8);
	struct usb_host_endpoint *hep;
	struct urb *urb;
	u8 *ep;

	ep = *(u8 **)(priv + 0x3c);
	if (ep == NULL) {
		ep = *(u8 **)(priv + 0x20);
		if (ep == NULL) {
			if (list_empty(head))
				return NULL;
			ep = (u8 *)head->next - 0x24;
		}
		if (((struct list_head *)(ep + 0x24))->next == head)
			*(u8 **)(priv + 0x20) = NULL;
		else
			*(u8 **)(priv + 0x20) =
				(u8 *)((struct list_head *)(ep + 0x24))->next - 0x24;
	}

	hep = *(struct usb_host_endpoint **)ep;
	if (list_empty(&hep->urb_list)) {
		pr_debug("USBHS: empty ep0 urb list!\n");
		return NULL;
	}

	if (*(int *)(ep + 0x20) != 0) {
		pr_debug("USBHS: epfifo0 busy...\n");
		return ep;
	}

	urb = list_first_entry(&hep->urb_list, struct urb, urb_list);
	pr_debug("USBHS: %s: urb %p\n", __func__, urb);
	*(int *)(ep + 0x20) = 1;

	switch (ep[0xc]) {
	case USB_PID_SETUP:
		ak_usb_send_setup_packet((unsigned int)priv, ep, (u8 *)urb);
		break;
	case USB_PID_IN:
		in_packet(priv, ep, (u8 *)urb);
		break;
	case USB_PID_ACK:
		ak_usb_send_status_packet((unsigned int)priv, ep, (u8 *)urb);
		break;
	case USB_PID_OUT:
		out_packet(priv, ep, (u8 *)urb);
		break;
	default:
		pr_debug("USBHS: bad ep0 nextpid 0x%x\n", ep[0xc]);
		*(int *)(ep + 0x20) = 0;
		return NULL;
	}

	return ep;
}

/*
 * Named from the __func__ string in its "USBHS: %s: ep%d fifo%d urb %p" log.
 * priv: active[] at +0x3c, next[] at +0x20, per-fifo schedule lists at
 * +0xc8 + fifo * 8, and one more schedule list at +0x108 that is searched
 * first.
 * ep: usb_host_endpoint at +0, ep number at +0xa, fifo at +0xb, next PID at
 * +0xc, next iso packet at +0x1c, busy flag at +0x20, schedule list node at
 * +0x24.
 */
u8 *start_epx(u8 *priv, unsigned int fifo)
{
	struct usb_host_endpoint *hep;
	struct urb *urb;
	u8 *ep;

	ep = *(u8 **)(priv + 0x3c + fifo * 4);
	if (ep == NULL) {
		struct list_head *pos;

		list_for_each(pos, (struct list_head *)(priv + 0x108)) {
			if (*((u8 *)pos - 0x24 + 0xb) == fifo) {
				ep = (u8 *)pos - 0x24;
				break;
			}
		}

		if (ep == NULL) {
			struct list_head *head =
				(struct list_head *)(priv + 0xc8 + fifo * 8);

			ep = *(u8 **)(priv + 0x20 + fifo * 4);
			if (ep == NULL) {
				if (list_empty(head))
					return NULL;
				ep = (u8 *)head->next - 0x24;
			}
			if (((struct list_head *)(ep + 0x24))->next == head)
				*(u8 **)(priv + 0x20 + fifo * 4) = NULL;
			else
				*(u8 **)(priv + 0x20 + fifo * 4) =
					(u8 *)((struct list_head *)(ep + 0x24))->next - 0x24;
		}
	}

	hep = *(struct usb_host_endpoint **)ep;
	if (list_empty(&hep->urb_list)) {
		pr_debug("USBHS: empty ep%d urb list!\n", ep[0xa]);
		return NULL;
	}

	if (*(int *)(ep + 0x20) != 0) {
		pr_debug("USBHS: epfifo%d busy...\n", ep[0xb]);
		return ep;
	}

	urb = list_first_entry(&hep->urb_list, struct urb, urb_list);
	pr_debug("USBHS: %s: ep%d fifo%d urb %p\n", __func__, ep[0xa], ep[0xb],
		 urb);

	if (usb_pipeisoc(urb->pipe) &&
	    *(struct usb_iso_packet_descriptor **)(ep + 0x1c) == NULL) {
		if (urb->number_of_packets != 0)
			*(struct usb_iso_packet_descriptor **)(ep + 0x1c) =
				urb->iso_frame_desc;
		if (*(struct usb_iso_packet_descriptor **)(ep + 0x1c) == NULL)
			pr_debug("USBHS: next_iso_packet is NULL!\n");
	}

	*(int *)(ep + 0x20) = 1;

	switch (ep[0xc]) {
	case USB_PID_SETUP:
		ak_usb_send_setup_packet((unsigned int)priv, ep, (u8 *)urb);
		break;
	case USB_PID_IN:
		in_packet(priv, ep, (u8 *)urb);
		break;
	case USB_PID_ACK:
		ak_usb_send_status_packet((unsigned int)priv, ep, (u8 *)urb);
		break;
	case USB_PID_OUT:
		out_packet(priv, ep, (u8 *)urb);
		break;
	default:
		pr_debug("USBHS: bad ep%d nextpid 0x%x\n", ep[0xa], ep[0xc]);
		*(int *)(ep + 0x20) = 0;
		return NULL;
	}

	return ep;
}

/*
 * Host controller interrupt handler. arg0 is the struct usb_hcd.
 *
 * priv (hcd->hcd_priv): clk at +0, active endpoint per fifo at +0x3c (entry 0
 * is EP0), six 16-byte DMA channels at +0x60, port status at +0xc0, EP0
 * schedule list at +0xc8, six more schedule lists at +0xd0, count of
 * scheduled int/iso endpoints at +0x100, reset control at +0x104.
 * DMA channel: +0 channel number, +1 state (0 idle, 2 is waited on),
 * +2 nonzero for TX, +3 fifo, +4 length, +8 DMA address.
 * endpoint (qh): usb_host_endpoint at +0, max packet at +8, fifo at +0xb,
 * packet length at +0x12, DMA in use at +0x14, current iso packet at +0x1c,
 * busy at +0x20.
 *
 * Uncertain:
 * - The field meanings above come from how this module uses them; no string
 *   names them.
 * - done() has no translation yet. Its int return type is inferred: this
 *   caller normalises the result to 0/1 before it compares it.
 * - The DMA part is an inlined function called "handle_dma_irq" and the
 *   restart code is another inlined helper, both merged here. Tests left
 *   over from inlining that cannot fail are omitted: DMA channel number > 6
 *   and priv == NULL in the DMA loops, fifo == 0 in the 1..6 restart loop.
 */
irqreturn_t akotg_usbhc_irq(void *arg0)
{
	struct usb_hcd *hcd = arg0;
	u8 *priv = (u8 *)hcd->hcd_priv;
	u8 **active = (u8 **)(priv + 0x3c);
	u32 *port_status = (u32 *)(priv + 0xc0);
	volatile u32 *op_mod_reg = (volatile u32 *)(0xf0008000 + 0x58);
	int pending[7] = { 0 };
	irqreturn_t handled;
	unsigned long flags;
	unsigned int common;
	unsigned int tx_status;
	unsigned int rx_status;
	u32 dma_status;
	int i;

	common = ak_usb_get_common_intr_status(akotg_usb_if);
	tx_status = ak_usb_get_tx_intr_status(akotg_usb_if);
	rx_status = ak_usb_get_rx_intr_status(akotg_usb_if);
	dma_status = ak_usb_get_dma_intr_status(akotg_usb_if);

	if (ak_usb_is_session_request_intr(common)) {
		unsigned long now = jiffies;
		u32 op_mod = *op_mod_reg;
		u8 power = ak_usb_get_power(akotg_usb_if);
		u8 devctl = ak_usb_get_devctl(akotg_usb_if);

		printk(KERN_ERR "#### session request @ %lu,USB_OP_MOD_REG 0x%x,USB_REG_POWER 0x%x,DEVCTL 0x%x\n",
		       now, op_mod, power, devctl);
	}

	if (ak_usb_is_suspend_intr(common)) {
		unsigned long now = jiffies;
		u32 op_mod = *op_mod_reg;
		u8 power = ak_usb_get_power(akotg_usb_if);
		u8 devctl = ak_usb_get_devctl(akotg_usb_if);

		printk(KERN_ERR "#### suspend @ %lu,USB_OP_MOD_REG 0x%x,USB_REG_POWER 0x%x,DEVCTL 0x%x\n",
		       now, op_mod, power, devctl);
	}

	if (ak_usb_is_ep0_intr(tx_status)) {
		pr_debug("USBHS: #### ep0\n");
		pending[0] = 1;
		ep0_irq++;
		done(priv, active[0], 0);
	}

	/* Inlined handle_dma_irq(). */
	if (dma_status) {
		pr_debug("USBHS: #### dma 0x%x\n", dma_status);

		for (i = 0; i < 6; i++) {
			const char *const func = "handle_dma_irq";
			struct usb_iso_packet_descriptor *iso;
			struct usb_host_endpoint *hep;
			struct urb *urb;
			unsigned int is_iso;
			int status;
			u8 chan;
			u8 fifo;
			u32 len;
			u8 *ch;
			u8 *qh;

			if (!(dma_status & (1 << i)))
				continue;

			ch = priv + 0x60 + i * 0x10;
			fifo = ch[3];
			chan = ch[0];
			if (ch[1] == 0)
				pr_debug("USBHS: epfifo%d dma %d is idle!\n",
					 fifo, chan);

			if (ch[2] == 0) {
				ak_usb_epx_rx_csr_close_dma(akotg_usb_if, fifo);
				len = ak_usb_dma_get_address(akotg_usb_if, chan) -
				      *(u32 *)(ch + 8);
				rx_dma_irq++;
				dma_unmap_single(NULL, *(dma_addr_t *)(ch + 8),
						 *(u32 *)(ch + 4),
						 DMA_FROM_DEVICE);
			} else {
				if (ak_usb_is_tx_fifo_not_empty(akotg_usb_if, fifo))
					pr_debug("USBHS: at lease 1 packet in TX FIFO\n");
				ak_usb_epx_tx_csr_close_dma(akotg_usb_if, fifo);
				len = *(u32 *)(ch + 4);
				tx_dma_irq++;
				dma_unmap_single(NULL, *(dma_addr_t *)(ch + 8),
						 len, DMA_TO_DEVICE);
			}
			ch[1] = 0;

			qh = active[fifo];
			if (!qh)
				continue;

			if (*(int *)(qh + 0x20) == 0)
				pr_debug("USBHS: epfifo%d is not busy!\n", fifo);
			*(u8 *)(qh + 0x14) = 0;
			ak_usb_enable_epx_tx_interrupt(akotg_usb_if, fifo);
			*(int *)(qh + 0x20) = 0;

			/* An empty list is only logged; its head is then used as a urb. */
			hep = *(struct usb_host_endpoint **)qh;
			if (list_empty(&hep->urb_list))
				pr_debug("USBHS: epfifo%d urb_list empty!\n", fifo);
			hep = *(struct usb_host_endpoint **)qh;
			urb = list_first_entry(&hep->urb_list, struct urb,
					       urb_list);

			is_iso = usb_pipeisoc(urb->pipe);
			urb->actual_length += len;
			if (is_iso) {
				iso = *(struct usb_iso_packet_descriptor **)(qh + 0x1c);
				iso->actual_length += len;
			}
			pr_debug("USBHS: %s: urb %p actual_length %d\n", func,
				 urb, urb->actual_length);

			status = 0;
			if (is_iso) {
				iso = *(struct usb_iso_packet_descriptor **)(qh + 0x1c);
				if (urb->actual_length > urb->transfer_buffer_length ||
				    iso->actual_length > iso->length) {
					printk(KERN_ERR "%s:OVERFLOW! actual_length %d transfer_buffer_length %dpacket actual_length %d length %d\n",
					       func, urb->actual_length,
					       urb->transfer_buffer_length,
					       iso->actual_length, iso->length);
					status = -EOVERFLOW;
				}
			} else if (urb->actual_length > urb->transfer_buffer_length) {
				printk(KERN_ERR "%s:OVERFLOW! actual_length %d transfer_buffer_length %d\n",
				       func, urb->actual_length,
				       urb->transfer_buffer_length);
				status = -EOVERFLOW;
			}

			*(u16 *)(qh + 0x12) = 0;

			/*
			 * A bulk/int/ctrl OUT urb that needs a trailing zero
			 * packet is left active; no packet is sent here. 1250
			 * is the vendor's __LINE__.
			 */
			if ((urb->transfer_flags & URB_ZERO_PACKET) && !is_iso &&
			    usb_pipeout(urb->pipe) &&
			    urb->transfer_buffer_length != 0 &&
			    !(urb->transfer_buffer_length &
			      (*(u16 *)(qh + 8) - 1))) {
				pr_debug("USBHS: %s[%d]: Sending ZERO packet!\n",
					 func, 1250);
				continue;
			}

			if (!is_iso) {
				if (urb->actual_length == urb->transfer_buffer_length ||
				    status || urb->unlinked) {
					finish_request_epx(priv, qh, urb, status);
					active[fifo] = NULL;
				}
				continue;
			}

			iso = *(struct usb_iso_packet_descriptor **)(qh + 0x1c);
			if (iso->actual_length == iso->length || status ||
			    urb->unlinked) {
				iso->status = status;
				iso++;
				*(struct usb_iso_packet_descriptor **)(qh + 0x1c) = iso;
				if (iso - urb->iso_frame_desc >=
				    urb->number_of_packets) {
					*(struct usb_iso_packet_descriptor **)(qh + 0x1c) = NULL;
					finish_request_epx(priv, qh, urb, status);
					active[fifo] = NULL;
				}
			}
		}
	}

	for (i = 1; i < 7; i++) {
		if (ak_usb_is_epx_intr(i & 0xff, tx_status)) {
			u8 *qh;

			pr_debug("USBHS: #### tx %d\n", i);
			qh = active[i];
			if (qh) {
				int failed;

				pending[i] = 1;
				tx_irq++;
				failed = done(priv, qh, *(u8 *)(qh + 0x14)) != 0;
				/* Kept active only when DMA is in use and done() returned 0. */
				if (*(u8 *)(qh + 0x14) <= failed)
					active[i] = NULL;
			}
		}

		if (ak_usb_is_epx_intr(i & 0xff, rx_status)) {
			pr_debug("USBHS: #### rx %d\n", i);
			pending[i] = 1;
			rx_irq++;
			done(priv, active[i], 0);
		}
	}

	/* The result is not used. */
	ak_usb_is_sof_intr(common);

	if (ak_usb_is_connect_intr(common) ||
	    ak_usb_is_disconnect_intr(common) ||
	    ak_usb_is_babble_intr(common) ||
	    ak_usb_is_vbus_error_intr(common)) {
		if (active[0]) {
			struct usb_host_endpoint *hep;

			pr_debug("USBHS: Finishing EP0 Active URBs...\n");
			ak_usb_ep0_csr_reset(akotg_usb_if);
			ak_usb_ep0_flush_fifo(akotg_usb_if);
			hep = *(struct usb_host_endpoint **)active[0];
			finish_request_ep0(priv, active[0],
					   list_first_entry(&hep->urb_list,
							    struct urb, urb_list),
					   -ESHUTDOWN);
			if (active[0])
				*(int *)(active[0] + 0x20) = 0;
			active[0] = NULL;
		}

		for (i = 1; i < 7; i++) {
			struct usb_host_endpoint *hep;
			struct urb *urb;

			if (!active[i])
				continue;

			pr_debug("USBHS: Finishing EPx Active URBs...\n");
			hep = *(struct usb_host_endpoint **)active[i];
			urb = list_first_entry(&hep->urb_list, struct urb,
					       urb_list);
			if (usb_pipein(urb->pipe))
				ak_usb_epx_flush_rx_fifo(akotg_usb_if,
							 *(u8 *)(active[i] + 0xb));
			else
				ak_usb_epx_flush_tx_fifo(akotg_usb_if,
							 *(u8 *)(active[i] + 0xb));

			hep = *(struct usb_host_endpoint **)active[i];
			finish_request_epx(priv, active[i],
					   list_first_entry(&hep->urb_list,
							    struct urb, urb_list),
					   -ESHUTDOWN);
			if (active[i])
				*(int *)(active[i] + 0x20) = 0;
			active[i] = NULL;
		}

		if (ak_usb_is_connect_intr(common)) {
			printk(KERN_INFO "####connent happen @ %lu\n", jiffies);
			*port_status |= (USB_PORT_STAT_C_CONNECTION << 16) |
					USB_PORT_STAT_CONNECTION;
		} else {
			struct reset_control *rst;
			const char *reason;

			if (ak_usb_is_vbus_error_intr(common))
				reason = "vbuserror";
			else if (ak_usb_is_babble_intr(common))
				reason = "babble";
			else
				reason = "disconnect";
			printk(KERN_ERR "####%s happen @ %lu\n", reason, jiffies);

			for (i = 0; i < 6; i++) {
				u8 *ch = priv + 0x60 + i * 0x10;

				if (ch[1] == 2) {
					u8 *qh = active[ch[3]];

					if (qh) {
						int timeout = 21;

						while (*(volatile int *)(qh + 0x20)) {
							udelay(100);
							if (--timeout == 0)
								break;
						}
					}
				}
				ch[1] = 0;
			}

			*port_status = (*port_status &
					~(USB_PORT_STAT_CONNECTION |
					  USB_PORT_STAT_ENABLE)) |
				       (USB_PORT_STAT_C_CONNECTION << 16);

			/* Six 0x18-byte entries; the first word is the number 1..6. */
			for (i = 0; i < 6; i++) {
				u8 *map = akotg_epfifo_mapping + i * 0x18;

				*(u32 *)map = i + 1;
				ak_usb_reset_fifo_state(map);
			}
			ak_usb_reset_endpoints(akotg_usb_if);

			*op_mod_reg &= ~0x3fc0;
			*op_mod_reg |= 0x7c0;

			clk_disable(*(struct clk **)priv);
			rst = *(struct reset_control **)(priv + 0x104);
			if (reset_control_assert(rst))
				pr_debug("USBHS: unable to reset usb controller!\n");
			udelay(1);
			rst = *(struct reset_control **)(priv + 0x104);
			if (reset_control_deassert(rst))
				pr_debug("USBHS: unable to dereset usb controller!\n");
			/* The result is not checked. */
			clk_enable(*(struct clk **)priv);

			ak_usb_host_session_end(akotg_usb_if);
			ak_usb_set_function_addr(akotg_usb_if, 0);

			*op_mod_reg |= 7;
			*op_mod_reg = (*op_mod_reg & ~0x3fc0) | 0x17c0;
			*op_mod_reg &= ~1;

			ak_usb_enable_suspenddm_and_high_speed(akotg_usb_if);
			ak_usb_enable_common_intr_without_sof(akotg_usb_if);
			ak_usb_host_session_start(akotg_usb_if);
			queue_delayed_work(g_otghc_wq, &g_otg_rest, 0);
		}
	}

	if (ak_usb_is_resume_intr(common)) {
		printk(KERN_ERR "#### resume @ %lu\n", jiffies);
		if (*port_status & USB_PORT_STAT_SUSPEND) {
			pr_debug("USBHS: wakeup\n");
			*port_status |= USB_PORT_STAT_C_SUSPEND << 16;
		}
		common &= 0xfd;
	}

	handled = IRQ_NONE;
	if (*port_status & USB_PORT_STAT_ENABLE) {
		if (pending[0]) {
			local_irq_save(flags);
			if (*port_status & USB_PORT_STAT_SUSPEND)
				pr_debug("USBHS: epfifo 0 suspended port_status 0x%x\n",
					 *port_status);
			else
				active[0] = start_ep0(priv);
			local_irq_restore(flags);
			handled = IRQ_HANDLED;
		}

		/* The SOF bit, tested without the helper. */
		if (common & 8)
			handled = IRQ_HANDLED;

		for (i = 1; i < 7; i++) {
			if (!pending[i])
				continue;

			local_irq_save(flags);
			if (*port_status & USB_PORT_STAT_SUSPEND)
				pr_debug("USBHS: epfifo %d suspended port_status 0x%x\n",
					 i, *port_status);
			else
				active[i] = start_epx(priv, i);
			local_irq_restore(flags);
			handled = IRQ_HANDLED;
		}

		for (i = 0; i < 6; i++) {
			u8 fifo;

			if (!(dma_status & (1 << i)))
				continue;

			fifo = *(u8 *)(priv + 0x60 + i * 0x10 + 3);
			local_irq_save(flags);
			if (fifo == 0) {
				if (*port_status & USB_PORT_STAT_SUSPEND)
					pr_debug("USBHS: epfifo 0 suspended port_status 0x%x\n",
						 *port_status);
				else
					active[0] = start_ep0(priv);
			} else {
				if (*port_status & USB_PORT_STAT_SUSPEND)
					pr_debug("USBHS: epfifo %d suspended port_status 0x%x\n",
						 fifo, *port_status);
				else
					active[fifo] = start_epx(priv, fifo);
			}
			local_irq_restore(flags);
			handled = IRQ_HANDLED;
		}
	} else if (tx_status & 1) {
		pr_debug("USB_INTR_EP0 happen!,but port_status is not USB_PORT_FEAT_ENABLE\n");
	}

	/* Nothing is scheduled any more: stop the SOF interrupt. */
	if (*(int *)(priv + 0x100) == 0 &&
	    list_empty((struct list_head *)(priv + 0xc8))) {
		struct list_head *lists = (struct list_head *)(priv + 0xd0);

		for (i = 0; i < 6; i++) {
			if (!list_empty(&lists[i]))
				break;
		}
		if (i == 6)
			ak_usb_sof_irq_off(akotg_usb_if);
	}

	return handled;
}

EXPORT_SYMBOL(akotg_usbhc_irq);

/* Passes the value stored in akotg_usb_if (the stock code loads it with *&akotg_usb_if). */
void reset_otg(void)
{
	ak_usb_generate_reset_signal(akotg_usb_if);
}

/*
 * arg1 == 0: power close. Clears the port status word at +0xc0 and the
 * word at -8, then logs "port power close" if its debug flag is enabled.
 * Otherwise, if either word is clear, power open: sets +0xc0 to 0x100 and
 * -8 to 1, then logs "port power open". If both are already set, log
 * "port power already open".
 *
 * Suspected vendor bug: the "already open" message has two %x conversions
 * but the binary passes no varargs to the debug call, so the printed values
 * are whatever is in r2/r3. Kept as in the binary; the -Wformat warning for
 * that one call is suppressed locally.
 */
void port_power(char *arg0, int arg1)
{
	if (arg1 == 0) {
		*(u32 *)(arg0 + 0xc0) = 0;
		*(u32 *)(arg0 - 8) = 0;
		pr_debug("USBHS: port power close, port_status 0x%x, hcd state 0x%x\n",
			 0, 0);
		return;
	}
	if ((*(u32 *)(arg0 + 0xc0) & 0x100) == 0 || (*(u32 *)(arg0 - 8) & 1) == 0) {
		*(u32 *)(arg0 + 0xc0) = 0x100;
		*(u32 *)(arg0 - 8) = 1;
		pr_debug("USBHS: port power open, port_status 0x%x, hcd state 0x%x\n",
			 0x100, 1);
		return;
	}
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wformat"
	pr_debug("USBHS: port power already open, port_status 0x%x, hcd state 0x%x\n");
#pragma GCC diagnostic pop
}

bool akotg_dma_irq(u32 arg0, void *arg1)
{
	unsigned long flags;
	bool handled;

	local_irq_save(flags);
	dma_irq += 1;
	if ((*(u32 *)((char *)arg1 + 0xbc) & 0x41) == 1) {
		handled = akotg_usbhc_irq(arg1) != 0;
	} else {
		handled = false;
	}
	local_irq_restore(flags);
	return handled;
}

int akotg_usbhc_urb_dequeue(struct usb_hcd *hcd, struct urb *urb, int status)
{
	static const char *const type_names[] = {
		"iso", "int", "ctrl", "bulk"
	};
	u8 *priv = (u8 *)hcd->hcd_priv;
	/* Entry 0 is EP0, entries 1..6 are the other endpoints. */
	u8 **qh_slot = (u8 **)(priv + 0x3c);
	struct usb_host_endpoint *hep;
	unsigned long flags;
	unsigned int pipe;
	int is_in;
	int ret;
	int i;
	u8 *qh;

	if (!urb) {
		printk(KERN_ERR "urb is NULL!\n");
		return -EINVAL;
	}

	pipe = urb->pipe;
	is_in = usb_pipein(pipe);
	pr_debug("USBHS: Dequeue: Direction=%s, Type=%s, EP Num=%d, urb=%p\n",
		 is_in ? "IN" : "OUT", type_names[usb_pipetype(pipe)],
		 usb_pipeendpoint(pipe), urb);

	local_irq_save(flags);

	ret = usb_hcd_check_unlink_urb(hcd, urb, status);
	if (ret) {
		pr_debug("USBHS: Dequeue: check and unlink urb failed(%d)!\n",
			 ret);
		goto out;
	}

	hep = urb->hcpriv;
	if (!hep) {
		printk(KERN_ERR "urb->hcpriv is NULL!\n");
		/* Vendor bug: returns with IRQs still disabled. */
		return -EINVAL;
	}

	qh = hep->hcpriv;
	if (!qh) {
		ret = -EINVAL;
		goto out;
	}

	/* Only the urb at the head of the endpoint queue touches hardware. */
	if ((*(struct usb_host_endpoint **)qh)->urb_list.next ==
	    &urb->urb_list) {
		if (qh == qh_slot[0]) {
			ak_usb_ep0_csr_reset(akotg_usb_if);
			ak_usb_ep0_flush_fifo(akotg_usb_if);
			*(u32 *)(qh + 0x20) = 0;
			qh_slot[0] = NULL;
			/* The stock code finishes this EP0 urb as an EPx one. */
			goto finish_epx;
		}

		for (i = 1; i <= 6; i++) {
			if (qh != qh_slot[i])
				continue;

			if (is_in)
				ak_usb_epx_flush_rx_fifo(akotg_usb_if,
							 *(u8 *)(qh + 0xb));
			else
				ak_usb_epx_flush_tx_fifo(akotg_usb_if,
							 *(u8 *)(qh + 0xb));

			if (*(u8 *)(qh + 0x14)) {
				u8 ep = *(u8 *)(qh + 0xb);
				int j;

				/* Six 16-byte entries at priv + 0x60. */
				for (j = 0; j < 6; j++) {
					u8 *ch = priv + 0x60 + j * 0x10;

					if (ep != 0 && ch[3] != ep)
						continue;

					if (ch[1] == 2) {
						u8 *active = qh_slot[ch[3]];

						if (active) {
							int timeout = 21;

							while (*(u32 *)(active + 0x20)) {
								udelay(100);
								if (--timeout == 0)
									break;
							}
						}
					}
					ch[1] = 0;
				}
				*(u8 *)(qh + 0x14) = 0;
			}

			if (qh_slot[i])
				*(u32 *)(qh_slot[i] + 0x20) = 0;
			qh_slot[i] = NULL;
		}
	}

	/* The urb is given back with status 0, not with the status argument. */
	if (qh == qh_slot[0]) {
		finish_request_ep0(priv, qh, urb, 0);
		goto out;
	}

finish_epx:
	finish_request_epx(priv, qh, urb, 0);
out:
	local_irq_restore(flags);
	return ret;
}

/*
 * akotg_epfifo_mapping: six 0x18-byte entries. +0 FIFO number, +4 in-use flag,
 * +8 endpoint number, +0xc set for OUT, +0x10 FIFO RAM start, +0x14 size.
 *
 * priv (hcd->hcd_priv): next ep per FIFO at +0x20, active ep per FIFO at
 * +0x3c, port status at +0xc0, schedule lists per FIFO at +0xc8, number of
 * periodic endpoints at +0x100, periodic schedule list at +0x108.
 *
 * qh (0x2c bytes, stored in usb_host_endpoint.hcpriv): +0 usb_host_endpoint,
 * +4 usb_device, +8 max packet size, +0xa endpoint number, +0xb FIFO number,
 * +0xc next PID, +0x24 schedule list node.
 *
 * Uncertain: the source probably split the mapping code into helpers; they
 * are inlined in the binary and have no names there, so they are written out.
 *
 * The binary's two warn_slowpath_null() calls (usb.h lines 0x769 and 0x76c)
 * are the WARN_ON()s inlined from usb_maxpacket(). They can never fire here,
 * because is_out comes from the same pipe, so a newer compiler drops them.
 */
int akotg_usbhc_urb_enqueue(struct usb_hcd *hcd, struct urb *urb,
			    gfp_t mem_flags)
{
	static const char *const type_names[] = {
		"iso", "int", "ctrl", "bulk"
	};
	u8 *priv = (u8 *)hcd->hcd_priv;
	u32 *port_status = (u32 *)(priv + 0xc0);
	struct usb_device *udev = urb->dev;
	unsigned int pipe = urb->pipe;
	int is_in = usb_pipein(pipe);
	unsigned int is_out = !is_in;
	unsigned int type = usb_pipetype(pipe);
	unsigned int epnum = usb_pipeendpoint(pipe);
	int maxpacket = usb_maxpacket(udev, pipe, is_out);
	struct usb_host_endpoint *hep = urb->ep;
	struct list_head *node;
	unsigned long flags;
	unsigned long flags2;
	unsigned int fifo;
	u8 *map;
	u8 *qh;
	int retval;
	int i;

	pr_debug("USBHS: Enqueue: Dir=%s, Type=%s, EP Num=%d, transfer_buffer_length=%d, urb=%p\n",
		 is_in ? "IN" : "OUT", type_names[type], epnum,
		 urb->transfer_buffer_length, urb);

	local_irq_save(flags);

	if (epnum == 0) {
		if (control_nak_timeout_disabled)
			ak_usb_disable_tx_nak_timeout(akotg_usb_if, 0);
		else
			ak_usb_set_tx_nak_timeout(akotg_usb_if, 0, 0x10);
		fifo = 0;
		goto mapped;
	}

	/* Is this endpoint and direction mapped to a FIFO already? */
	for (i = 0; i < 6; i++) {
		map = akotg_epfifo_mapping + i * 0x18;
		if (*(u32 *)(map + 4) && epnum == *(u32 *)(map + 8) &&
		    is_out == *(u32 *)(map + 0xc))
			break;
	}
	if (i < 6) {
		/* The binary looks the entry up a second time. */
		local_irq_save(flags2);
		for (i = 0; i < 6; i++) {
			map = akotg_epfifo_mapping + i * 0x18;
			if (*(u32 *)(map + 4) && epnum == *(u32 *)(map + 8) &&
			    is_out == *(u32 *)(map + 0xc))
				break;
		}
		if (i == 6) {
			local_irq_restore(flags2);
			BUG();
		}
		fifo = *(u32 *)(akotg_epfifo_mapping + i * 0x18);
		local_irq_restore(flags2);
		goto mapped;
	}

	/* Map a new FIFO. The binary checks again for an existing mapping. */
	for (i = 0; i < 6; i++) {
		map = akotg_epfifo_mapping + i * 0x18;
		if (*(u32 *)(map + 4) && epnum == *(u32 *)(map + 8) &&
		    is_out == *(u32 *)(map + 0xc))
			goto no_fifo;
	}

	/* The size must be a power of two from 8 to 4096. */
	if ((u16)(maxpacket - 8) > 0xff8 || (maxpacket & (maxpacket - 1)))
		goto no_fifo;

	for (i = 0; i < 6; i++) {
		if (!*(u32 *)(akotg_epfifo_mapping + i * 0x18 + 4))
			break;
	}
	if (i == 6)
		goto no_fifo;
	map = akotg_epfifo_mapping + i * 0x18;

	{
		int start = 0x40;
		int tries;

		/*
		 * First-fit search of the FIFO RAM. Suspected vendor bug: when
		 * the sixth try still overlaps an entry, the end of that entry
		 * is used without another overlap or upper limit check.
		 */
		for (tries = 6; tries; tries--) {
			int end = 0;
			int j;

			for (j = 0; j < 6; j++) {
				u8 *other = akotg_epfifo_mapping + j * 0x18;

				if (!*(u32 *)(other + 4) ||
				    *(int *)(other + 0x10) >= start + maxpacket)
					continue;
				end = *(int *)(other + 0x10) +
				      *(int *)(other + 0x14);
				if (start < end)
					break;
			}
			if (j == 6) {
				if (start + maxpacket >= 0x1240)
					start = -1;
				break;
			}
			start = end;
		}

		*(int *)(map + 0x10) = start;
		if (start < 0)
			goto no_fifo;

		*(u32 *)(map + 4) = 1;
		*(u32 *)(map + 8) = epnum;
		*(u32 *)(map + 0xc) = is_out;
		*(int *)(map + 0x14) = maxpacket;
		fifo = *(u32 *)map;

		ak_usb_set_fifo_addr_and_size(akotg_usb_if, fifo, is_in != 0,
					      start, maxpacket);
	}

	printk(KERN_INFO "start 0x%x epnum %d direction %d size %d epfifo %d\n",
	       *(int *)(map + 0x10), *(u32 *)(map + 8), *(u32 *)(map + 0xc),
	       *(int *)(map + 0x14), fifo);
	pr_debug("USBHS: ###EPNum%d %s mapping EPFIFO %d maxpacket %d\n",
		 epnum, is_in ? "IN" : "OUT", fifo, maxpacket);

	{
		u8 ep_type = ak_usb_get_ep_type(type);
		u8 num = fifo;

		if (is_in) {
			ak_usb_disable_epx_rx_interrupt(akotg_usb_if, num);
			ak_usb_set_epx_rx_type(akotg_usb_if, num, epnum,
					       ep_type);
			ak_usb_set_rx_max_packetsize(akotg_usb_if, num,
					le16_to_cpu(hep->desc.wMaxPacketSize));
			/* Bit 0 is set for iso (1) and interrupt (3). */
			if (hep->desc.bmAttributes & 1)
				ak_usb_set_rx_polling_interval(akotg_usb_if,
						num, hep->desc.bInterval);
			else
				ak_usb_disable_rx_nak_timeout(akotg_usb_if,
							      num);
			ak_usb_set_epx_rx_mode(akotg_usb_if, num);
			ak_usb_clear_epx_rx_data_toggle(akotg_usb_if, num);
			ak_usb_epx_flush_rx_fifo(akotg_usb_if, num);
			ak_usb_enable_epx_rx_interrupt(akotg_usb_if, num);
		} else {
			ak_usb_disable_epx_tx_interrupt(akotg_usb_if, num);
			ak_usb_set_epx_tx_type(akotg_usb_if, num, epnum,
					       ep_type);
			ak_usb_set_tx_max_packetsize(akotg_usb_if, num,
					le16_to_cpu(hep->desc.wMaxPacketSize));
			if (type == PIPE_BULK) {
				if (bulk_nak_timeout_disabled)
					ak_usb_disable_tx_nak_timeout(akotg_usb_if,
								      num);
				else
					ak_usb_set_tx_nak_timeout(akotg_usb_if,
								  num, 0x10);
			} else if (type == PIPE_ISOCHRONOUS ||
				   type == PIPE_INTERRUPT) {
				ak_usb_set_tx_polling_interval(akotg_usb_if,
						num, hep->desc.bInterval);
			}
			ak_usb_clear_epx_tx_data_toggle(akotg_usb_if, num);
			ak_usb_set_epx_tx_mode(akotg_usb_if, num);
			ak_usb_epx_flush_tx_fifo(akotg_usb_if, num);
			ak_usb_enable_epx_tx_interrupt(akotg_usb_if, num);
		}
	}

mapped:
	local_irq_restore(flags);

	local_irq_save(flags);

	if (!(*port_status & USB_PORT_STAT_ENABLE) ||
	    !HC_IS_RUNNING(hcd->state)) {
		pr_debug("USBHS: ep%d dead or disabled port, port_status %x, hcd->state %x!\n",
			 epnum, *port_status, hcd->state);
		retval = -ENODEV;
		goto out;
	}

	retval = usb_hcd_link_urb_to_ep(hcd, urb);
	if (retval) {
		pr_debug("USBHS: EPNum%d usb_hcd_link_urb_to_ep fail!, retval=%d\n",
			 epnum, retval);
		goto out;
	}

	qh = hep->hcpriv;
	if (!qh) {
		qh = kzalloc(0x2c, mem_flags);
		if (!qh) {
			usb_hcd_unlink_urb_from_ep(hcd, urb);
			retval = -ENOMEM;
			goto out;
		}
		INIT_LIST_HEAD((struct list_head *)(qh + 0x24));
		*(struct usb_device **)(qh + 4) = udev;
		*(u8 *)(qh + 0xa) = epnum;
		*(u8 *)(qh + 0xb) = fifo;
		*(u16 *)(qh + 8) = maxpacket;
		usb_settoggle(udev, epnum, is_out, 0);

		if (type == PIPE_CONTROL)
			*(u8 *)(qh + 0xc) = USB_PID_SETUP;
		else
			*(u8 *)(qh + 0xc) = is_in ? USB_PID_IN : USB_PID_OUT;

		*(struct usb_host_endpoint **)qh = hep;
		hep->hcpriv = qh;
	}

	node = (struct list_head *)(qh + 0x24);
	switch (type) {
	case PIPE_ISOCHRONOUS:
		pr_debug("USBHS: transfer_flags 0x%x packets %d\n",
			 urb->transfer_flags, urb->number_of_packets);
		/* fall through */
	case PIPE_INTERRUPT:
		pr_debug("USBHS: interval %d\n", urb->interval);
		if (list_empty(node)) {
			list_add_tail(node, (struct list_head *)(priv + 0x108));
			*(int *)(priv + 0x100) += 1;
		}
		break;
	case PIPE_CONTROL:
	case PIPE_BULK:
		if (list_empty(node)) {
			if (epnum == 0)
				list_add_tail(node,
					      (struct list_head *)(priv + 0xc8));
			else
				list_add_tail(node,
					      (struct list_head *)(priv + 0xc8 +
								   fifo * 8));
		}
		break;
	}

	urb->hcpriv = hep;

	local_irq_save(flags2);
	if (fifo == 0) {
		if (*port_status & USB_PORT_STAT_SUSPEND)
			pr_debug("USBHS: epfifo 0 suspended port_status 0x%x\n",
				 *port_status);
		else
			*(u8 **)(priv + 0x3c) = start_ep0(priv);
	} else {
		if (*port_status & USB_PORT_STAT_SUSPEND)
			pr_debug("USBHS: epfifo %d suspended port_status 0x%x\n",
				 fifo, *port_status);
		else
			*(u8 **)(priv + 0x3c + fifo * 4) =
				start_epx(priv, fifo);
	}
	local_irq_restore(flags2);
out:
	local_irq_restore(flags);
	return retval;

no_fifo:
	local_irq_restore(flags);
	pr_debug("USBHS: ep%d can not mapping, maxpacket %d\n", epnum,
		 maxpacket);
	return -ENOSPC;
}

void akotg_usbhc_endpoint_reset(struct usb_hcd *hcd,
				struct usb_host_endpoint *ep)
{
	static const char *const type_names[] = {
		"ctrl", "iso", "bulk", "int"
	};
	u8 *priv = (u8 *)hcd->hcd_priv;
	unsigned int num = usb_endpoint_num(&ep->desc);
	unsigned long flags;

	local_irq_save(flags);

	pr_debug("USBHS: Resetting EP %d, Type=%s, Dir=%s\n", num,
		 type_names[usb_endpoint_type(&ep->desc)],
		 usb_endpoint_dir_in(&ep->desc) ? "IN" : "OUT");

	if (num == 0) {
		ak_usb_disable_tx_nak_timeout(akotg_usb_if, 0);
		ak_usb_epx_tx_csr_reset_all(akotg_usb_if, 0);
		ak_usb_ep0_flush_fifo(akotg_usb_if);
		ak_usb_enable_ep0_interrupt(akotg_usb_if);
	} else {
		int i;

		/*
		 * Every 0x18-byte mapping entry with this endpoint number at
		 * +8 is reset, whatever its direction.
		 */
		for (i = 0; i < 6; i++) {
			u8 *map = akotg_epfifo_mapping + i * 0x18;
			u8 fifo;
			int j;

			if (num != *(u32 *)(map + 8))
				continue;

			ak_usb_reset_fifo_state(map);
			ak_usb_reset_endpoint(akotg_usb_if, *map);
			fifo = *map;

			/* Six 16-byte entries at priv + 0x60. */
			for (j = 0; j < 6; j++) {
				u8 *ch = priv + 0x60 + j * 0x10;

				if (fifo != 0 && ch[3] != fifo)
					continue;

				if (ch[1] == 2) {
					u8 *active = ((u8 **)(priv + 0x3c))[ch[3]];

					if (active) {
						int timeout = 21;

						while (*(u32 *)(active + 0x20)) {
							udelay(100);
							if (--timeout == 0)
								break;
						}
					}
				}
				ch[1] = 0;
			}
		}
	}

	local_irq_restore(flags);
}

/*
 * akotg_epfifo_mapping: six 0x18-byte entries. Words used here are +0 the
 * FIFO number, +4 an in-use flag, +8 the endpoint number, +0xc set for OUT.
 */
void akotg_usbhc_endpoint_disable(struct usb_hcd *hcd,
				  struct usb_host_endpoint *ep)
{
	void *qh = ep->hcpriv;
	unsigned int num = usb_endpoint_num(&ep->desc);
	unsigned int fifo = 0;
	unsigned long flags;

	if (!qh)
		return;

	if (num != 0) {
		unsigned int is_out = usb_endpoint_dir_out(&ep->desc);
		bool mapped = false;
		int i;

		local_irq_save(flags);
		for (i = 0; i < 6; i++) {
			u8 *map = akotg_epfifo_mapping + i * 0x18;

			if (*(u32 *)(map + 4) && num == *(u32 *)(map + 8) &&
			    is_out == *(u32 *)(map + 0xc))
				break;
		}
		if (i == 6) {
			/* qh is not freed on this path. */
			local_irq_restore(flags);
			return;
		}
		fifo = *(u32 *)(akotg_epfifo_mapping + i * 0x18);
		local_irq_restore(flags);

		local_irq_save(flags);
		for (i = 0; i < 6; i++) {
			u8 *map = akotg_epfifo_mapping + i * 0x18;

			if (*(u32 *)(map + 4) && num == *(u32 *)(map + 8) &&
			    is_out == *(u32 *)(map + 0xc)) {
				mapped = true;
				break;
			}
		}
		local_irq_restore(flags);

		if (!mapped)
			goto drain;
	}

	ak_usb_disable_ep_interrupt(akotg_usb_if, fifo & 0xff);
	ak_usb_flush_ep_fifo(akotg_usb_if, fifo & 0xff);
drain:
	if (!list_empty(&ep->urb_list)) {
		msleep(3);
		if (!list_empty(&ep->urb_list))
			pr_debug("USBHS: ep %p not empty?\n", qh);
	}

	kfree(qh);
	ep->hcpriv = NULL;
}

/* Reads the 16-bit frame number at arg1 + 0x20c. */
u16 akotg_usbhc_get_frame(void *arg1)
{
	return *(u16 *)((u8 *)arg1 + 0x20c);
}

/*
 * The binary masks IRQs from entry to the irq/debug check. The pr_debug()
 * test reads the same _ddebug flag the stock code reads.
 */
int akotg_usbhc_hub_status_data(struct usb_hcd *hcd, char *buf)
{
	unsigned long flags;
	bool has_change;

	local_irq_save(flags);
	if (*(int *)((char *)hcd + 0x150) == 0 &&
	    akotg_usbhc_irq(hcd) != 0)
		pr_debug("akotg_usbhc_hub_status_data call akotg_usbhc_irq return IRQ_HANDLED\n");
	local_irq_restore(flags);

	has_change = (*(u32 *)((char *)hcd + 0x208) >> 16) != 0;
	if (has_change)
		*buf = 2;
	return has_change;
}

/*
 * Fills a 9-byte USB hub class descriptor at arg1: bDescLength 9,
 * bDescriptorType 0x29, bNbrPorts 1, wHubCharacteristics 0x0010,
 * bPwrOn2PwrGood 0, bHubContrCurrent 0, DeviceRemovable 0, and
 * PortPwrCtrlMask 0xff.
 */
void akotg_usbhc_hub_descriptor(u32 arg0, u8 *arg1)
{
	arg1[1] = 0x29;
	arg1[6] = 0;
	arg1[2] = 1;
	arg1[0] = 9;
	arg1[5] = 0;
	arg1[3] = 0x10;
	arg1[4] = 0;
	arg1[7] = 0;
	arg1[8] = 0xff;
}

/*
 * Timer callback; data is the hcd private area. The u32 at +0xc0 is the
 * root hub port status.
 */
void akotg_usbhc_timer(unsigned long data)
{
	u8 *priv = (u8 *)data;
	unsigned long flags;

	local_irq_save(flags);

	BUG_ON(!(*(u32 *)(priv + 0xc0) & USB_PORT_STAT_RESET));

	*(u32 *)(priv + 0xc0) =
		(*(u32 *)(priv + 0xc0) &
		 ~(USB_PORT_STAT_RESET | USB_PORT_STAT_LOW_SPEED |
		   USB_PORT_STAT_HIGH_SPEED)) |
		(USB_PORT_STAT_C_RESET << 16) | USB_PORT_STAT_POWER;

	if (*(u32 *)(priv + 0xc0) & USB_PORT_STAT_CONNECTION)
		*(u32 *)(priv + 0xc0) |= USB_PORT_STAT_ENABLE;
	else
		*(u32 *)(priv + 0xc0) &= ~USB_PORT_STAT_ENABLE;

	if (*(u32 *)(priv + 0xc0) & USB_PORT_STAT_CONNECTION) {
		pr_debug("USBHS: DEVCTL %x POWER %x\n",
			 ak_usb_get_devctl(akotg_usb_if),
			 ak_usb_get_power(akotg_usb_if));

		if (!ak_usb_is_full_or_high_speed(akotg_usb_if))
			*(u32 *)(priv + 0xc0) |= USB_PORT_STAT_LOW_SPEED;
		else if (ak_usb_is_high_speed(akotg_usb_if))
			*(u32 *)(priv + 0xc0) |= USB_PORT_STAT_HIGH_SPEED;
	}

	local_irq_restore(flags);
}

int akotg_usbhc_hub_control(struct usb_hcd *hcd, u16 typeReq, u16 wValue,
			    u16 wIndex, char *buf, u16 wLength)
{
	char *priv = (char *)hcd->hcd_priv;
	u32 *port_status = (u32 *)(priv + 0xc0);
	unsigned long flags;
	int retval = 0;
	u32 status;
	int i;

	pr_debug("USBHS: %s(): typeReq=0x%x, wValue=%d, wIndex=%d, wLength=%d\t",
		 __func__, typeReq, wValue, wIndex, wLength);

	local_irq_save(flags);

	switch (typeReq) {
	case ClearHubFeature:
	case SetHubFeature:
		/* C_HUB_LOCAL_POWER (0) and C_HUB_OVER_CURRENT (1) */
		if (wValue > 1)
			retval = -EPIPE;
		break;
	case ClearPortFeature:
		if (wIndex != 1 || wLength != 0) {
			retval = -EPIPE;
			break;
		}
		switch (wValue) {
		case USB_PORT_FEAT_ENABLE:
			pr_debug("USBHS: ClearPortFeature: USB_PORT_FEAT_ENABLE\n");
			break;
		case USB_PORT_FEAT_SUSPEND:
			pr_debug("USBHS: ClearPortFeature: USB_PORT_FEAT_SUSPEND\n");
			if (*port_status & USB_PORT_STAT_SUSPEND) {
				pr_debug("USBHS:     start resume...\n");
				ak_usb_disable_common_intr(akotg_usb_if);
				ak_usb_generate_resume_signal(akotg_usb_if);
			}
			break;
		case USB_PORT_FEAT_POWER:
			port_power(priv, 0);
			break;
		case USB_PORT_FEAT_C_CONNECTION:
		case USB_PORT_FEAT_C_ENABLE:
		case USB_PORT_FEAT_C_SUSPEND:
		case USB_PORT_FEAT_C_OVER_CURRENT:
		case USB_PORT_FEAT_C_RESET:
			break;
		default:
			retval = -EPIPE;
			goto out;
		}
		*port_status &= ~(1 << wValue);
		pr_debug("USBHS: ClearPortFeature: port_status is 0x%x, wValue = %d\n",
			 *port_status, wValue);
		break;
	case GetHubDescriptor:
		akotg_usbhc_hub_descriptor((u32)priv, (u8 *)buf);
		break;
	case GetHubStatus:
		put_unaligned_le32(0, buf);
		break;
	case GetPortStatus:
		if (wIndex != 1) {
			retval = -EPIPE;
			break;
		}
		status = *port_status;
		put_unaligned_le32(status, buf);
		pr_debug("USBHS: \tGetPortStatus 0x%04x\n", *port_status);
		break;
	case SetPortFeature:
		if (wIndex != 1 || wLength != 0) {
			retval = -EPIPE;
			break;
		}
		switch (wValue) {
		case USB_PORT_FEAT_SUSPEND:
			pr_debug("USBHS: SetPortFeature: USB_PORT_FEAT_SUSPEND\n");
			if ((*port_status & USB_PORT_STAT_RESET) ||
			    !(*port_status & USB_PORT_STAT_ENABLE)) {
				retval = -EPIPE;
				goto out;
			}
			ak_usb_enter_suspend(akotg_usb_if);
			break;
		case USB_PORT_FEAT_POWER:
			pr_debug("USBHS: SetPortFeature: USB_PORT_FEAT_POWER\n");
			port_power(priv, 1);
			break;
		case USB_PORT_FEAT_RESET:
			pr_debug("USBHS: SetPortFeature: USB_PORT_FEAT_RESET, Port Status=0x%04x\n",
				 *port_status);
			if (*port_status & USB_PORT_STAT_SUSPEND) {
				pr_debug("USBHS:     USB_PORT_FEAT_SUSPEND ....\n");
				retval = -EPIPE;
				goto out;
			}
			if (!(*port_status & USB_PORT_STAT_POWER)) {
				pr_debug("USBHS:     USB_PORT_FEAT_POWER NOT SET.\n");
				break;
			}
			/* Six 16-byte entries starting at priv + 0x60. */
			for (i = 0; i < 6; i++) {
				u8 *entry = (u8 *)priv + 0x60 + i * 0x10;

				if (entry[1] == 2) {
					char *ep = *(char **)(priv + 0x3c +
							      entry[3] * 4);

					if (ep) {
						int tries;

						for (tries = 21; tries; tries--) {
							if (!*(u32 *)(ep + 0x20))
								break;
							udelay(100);
						}
					}
				}
				entry[1] = 0;
			}
			ak_usb_clear_all_interrupts(akotg_usb_if);
			for (i = 0; i < 6; i++) {
				u8 *fifo = akotg_epfifo_mapping + i * 24;

				*(u32 *)fifo = i + 1;
				ak_usb_reset_fifo_state(fifo);
			}
			ak_usb_reset_endpoints(akotg_usb_if);
			ak_usb_generate_reset_signal(akotg_usb_if);
			ak_usb_enable_common_intr_without_sof(akotg_usb_if);
			ak_usb_disable_tx_nak_timeout(akotg_usb_if, 0);
			ak_usb_epx_tx_csr_reset_all(akotg_usb_if, 0);
			ak_usb_ep0_flush_fifo(akotg_usb_if);
			ak_usb_enable_ep0_interrupt(akotg_usb_if);
			*port_status |= USB_PORT_STAT_RESET;
			mod_timer((struct timer_list *)(priv + 4), jiffies);
			if (test_packet) {
				ak_usb_generate_test_packet(akotg_usb_if);
				/*
				 * Never returns, and interrupts are still
				 * masked here (suspected vendor bug).
				 */
				while (1)
					msleep(100);
			}
			break;
		default:
			retval = -EPIPE;
			goto out;
		}
		*port_status |= 1 << wValue;
		break;
	default:
		/* Unknown requests return 0, not -EPIPE. */
		break;
	}
out:
	local_irq_restore(flags);
	return retval;
}

/* Nothing in the stock module references this function. The argument is the
 * hc_driver.bus_suspend one and is unused. */
int akotg_usbhc_bus_suspend(struct usb_hcd *hcd)
{
	unsigned long flags;

	printk(KERN_INFO "enter %s...\n", __func__);
	msleep(10);

	local_irq_save(flags);
	ak_usb_enter_suspend(akotg_usb_if);
	local_irq_restore(flags);

	msleep(20);
	return 0;
}

/* Nothing in the stock module references this function. The argument is the
 * hc_driver.bus_resume one and is unused. */
int akotg_usbhc_bus_resume(struct usb_hcd *hcd)
{
	unsigned long flags;

	printk(KERN_INFO "enter %s... nothing\n", __func__);

	local_irq_save(flags);
	ak_usb_generate_resume_signal(akotg_usb_if);
	local_irq_restore(flags);

	msleep(100);
	return 0;
}

void akotg_usbhc_stop(struct usb_hcd *hcd)
{
	u8 *priv = (u8 *)hcd->hcd_priv;
	unsigned long flags;
	int i;

	del_timer(&hcd->rh_timer);
	clk_disable(*(struct clk **)priv);

	/* Six 0x10-byte entries at +0x60: state at +1, ep index at +3. */
	for (i = 0; i < 6; i++) {
		u8 *ch = priv + 0x60 + i * 0x10;

		if (ch[1] == 2) {
			u8 *ep = *(u8 **)(priv + 0x3c + ch[3] * 4);

			if (ep != NULL) {
				int retry = 21;

				do {
					if (*(int *)(ep + 0x20) == 0)
						break;
					udelay(100);
				} while (--retry);
			}
		}
		ch[1] = 0;
	}

	*(u32 *)(0xf0008000 + 0x58) =
		(*(u32 *)(0xf0008000 + 0x58) & ~7) | 1;

	local_irq_save(flags);
	port_power((char *)priv, 0);
	local_irq_restore(flags);
}

int akotg_usbhc_reset(struct usb_hcd *hcd)
{
	u8 *priv = (u8 *)hcd->hcd_priv;
	void __iomem *reg = (void __iomem *)(0xf0008000 + 0x58);
	int i;

	disable_irq(*(u32 *)(priv + 0x58));

	/* Six 24-byte entries; the first word of each is set to 1..6. */
	for (i = 0; i < 6; i++) {
		u8 *fifo = akotg_epfifo_mapping + i * 24;

		*(u32 *)fifo = i + 1;
		ak_usb_reset_fifo_state(fifo);
	}
	ak_usb_reset_endpoints(akotg_usb_if);

	clk_disable(*(struct clk **)priv);
	clk_enable(*(struct clk **)priv);

	__raw_writel(__raw_readl(reg) & ~0x3fc0, reg);
	__raw_writel(__raw_readl(reg) | 0x7c0, reg);
	ak_usb_host_session_end(akotg_usb_if);
	ak_usb_set_function_addr(akotg_usb_if, 0);
	ak_usb_hold_reset_signal(akotg_usb_if);
	__raw_writel(__raw_readl(reg) | 7, reg);
	__raw_writel((__raw_readl(reg) & ~0x3fc0) | 0x17c0, reg);
	__raw_writel((__raw_readl(reg) & ~1) | 6, reg);
	ak_usb_release_reset_signal(akotg_usb_if);
	ak_usb_enable_suspenddm_and_high_speed(akotg_usb_if);
	ak_usb_enable_common_intr_without_sof(akotg_usb_if);
	ak_usb_host_session_start(akotg_usb_if);

	enable_irq(*(u32 *)(priv + 0x58));
	return 0;
}

int akotg_usbhc_start(struct usb_hcd *hcd)
{
	char *priv = (char *)hcd->hcd_priv;
	void __iomem *reg = (void __iomem *)(0xf0008000 + 0x58);
	unsigned long flags;

	g_otghc_wq = create_singlethread_workqueue("usb_otg_wq");
	if (!g_otghc_wq) {
		printk(KERN_ERR "akotg_usbhc couldn't create workqueue\n");
		return -ENOMEM;
	}
	INIT_DELAYED_WORK(&g_otg_rest, (work_func_t)reset_otg);

	hcd->state = HC_STATE_RUNNING;
	disable_irq(*(u32 *)(priv + 0x58));
	disable_irq(*(u32 *)(priv + 0x5c));
	clk_enable(*(struct clk **)priv);

	local_irq_save(flags);
	port_power(priv, 1);
	__raw_writel((__raw_readl(reg) & ~0x3fc0) | 0x17c0, reg);
	__raw_writel((__raw_readl(reg) & ~7) | 1, reg);
	ak_usb_clear_all_interrupts(akotg_usb_if);
	ak_usb_reset_endpoints(akotg_usb_if);
	ak_usb_set_function_addr(akotg_usb_if, 0);
	__raw_writel((__raw_readl(reg) & ~7) | 6, reg);
	ak_usb_enable_suspenddm_and_high_speed(akotg_usb_if);
	ak_usb_enable_common_intr_without_sof(akotg_usb_if);
	local_irq_restore(flags);

	ak_usb_host_session_start(akotg_usb_if);
	enable_irq(*(u32 *)(priv + 0x58));
	enable_irq(*(u32 *)(priv + 0x5c));
	return 0;
}

/* Returns the USB interface version constant 1.0 (0x10000). */
u32 ak_usb_if_version(void)
{
	return 0x10000;
}

void ak_usb_set_function_addr(void **arg0, u8 arg1)
{
	u8 *base = *arg0;

	*(u8 *)base = arg1;
}

/*
 * Copies len bytes from buf into the FIFO register for arg1.
 * The FIFO register is at base + (arg1 + 8) * 4, i.e. 0x20 + arg1 * 4.
 */
void ak_usb_write_fifo(void **arg0, unsigned int arg1, const u8 *buf, unsigned int len)
{
	u8 *base = *arg0;
	const u8 *p;

	if (len == 0)
		return;

	p = buf;
	do {
		base[(arg1 + 8) << 2] = *p;
		p++;
	} while (p != buf + len);
}

void ak_usb_epx_tx_csr_reset_all(void **arg0, u8 arg1)
{
	u8 *base = *arg0;

	*(u8 *)(base + 0xe) = arg1;
	*(u16 *)(base + 0x12) = 0;
}

void ak_usb_epx_tx_csr_reset(void **arg0, u8 arg1)
{
	u8 *base = *arg0;

	*(u8 *)(base + 0xe) = arg1;
	*(u8 *)(base + 0x12) = 0;
}

void ak_usb_ep0_csr_reset(void **arg0)
{
	u8 *base = *arg0;

	*(u8 *)(base + 0xe) = 0;
	*(u8 *)(base + 0x12) = 0;
}

void ak_usb_epx_tx_csr_close_dma(void **arg0, u8 arg1)
{
	u8 *base = *arg0;

	*(u8 *)(base + 0xe) = arg1;
	*(u8 *)(base + 0x13) = 0x20;
}

void ak_usb_epx_rx_csr_reset_all(void **arg0, u8 arg1)
{
	u8 *base = *arg0;

	*(u8 *)(base + 0xe) = arg1;
	*(u16 *)(base + 0x16) = 0;
}

void ak_usb_epx_rx_csr_close_dma(void **arg0, u8 arg1)
{
	u8 *base = *arg0;

	*(u8 *)(base + 0xe) = arg1;
	*(u8 *)(base + 0x17) = 0;
}

/* Clears the byte at base + 0xe and sets the byte at base + 0x12 to 10. */
void ak_usb_send_setup_token(void **arg0)
{
	u8 *base = *arg0;

	*(u8 *)(base + 0xe) = 0;
	*(u8 *)(base + 0x12) = 10;
}

void ak_usb_send_status_token(void **arg0, int arg1)
{
	u8 *base = *arg0;
	u8 val;

	*(u8 *)(base + 0xe) = 0;
	if (arg1 == 0)
		val = 0x60;
	else
		val = 0x42;
	*(u8 *)(base + 0x12) = val;
}

/*
 * arg1 == 0: clears the byte at base + 0xe and sets the byte at base + 0x12 to 0x20.
 * Otherwise: stores arg1 in the byte at base + 0xe and sets the byte at base + 0x16 to 0x20.
 */
void ak_usb_send_in_token(void **arg0, int arg1)
{
	u8 *base = *arg0;

	if (arg1 == 0) {
		*(u8 *)(base + 0xe) = 0;
		*(u8 *)(base + 0x12) = 0x20;
	} else {
		*(u8 *)(base + 0xe) = (u8)arg1;
		*(u8 *)(base + 0x16) = 0x20;
	}
}

void ak_usb_send_out_token(void **arg0, unsigned int arg1)
{
	u8 *base = *arg0;
	u8 val;

	if (arg1 == 0) {
		*(u8 *)(base + 0xe) = 0;
		val = 2;
	} else {
		*(u8 *)(base + 0xe) = (u8)arg1;
		val = 1;
	}
	*(u8 *)(base + 0x12) = val;
}

void ak_usb_enable_rx_dma_request(void **arg0, u8 arg1, int arg2)
{
	u8 *base = *arg0;
	u8 val;
	u8 bits;

	base[0xe] = arg1;
	val = base[0x17];
	if (arg2 == 0)
		bits = 0xe8;
	else
		bits = 0xe0;
	base = *arg0;
	base[0xe] = arg1;
	base[0x17] = val | bits;
}

void ak_usb_set_rx_rqpktcount(void **arg0, unsigned int arg1, u16 arg2)
{
	u8 *base = *arg0;

	/* Entry index (arg1 + 0xc0), scaled by 4 bytes per entry. */
	*(u16 *)(base + ((arg1 + 0xc0) << 2)) = arg2;
}

/* Reads the 16-bit entry at (*arg1 + (arg2 + 0xc0) * 4). */
u16 ak_usb_get_rx_rqpktcount(void **arg1, int arg2)
{
	return *(u16 *)((u8 *)*arg1 + (arg2 + 0xc0) * 4);
}

void ak_usb_dma_set_address(void **arg0, unsigned int arg1, u32 arg2)
{
	u8 *base = *arg0;

	/* DMA channel arg1, 16-byte stride, address register at +0x208. */
	*(u32 *)(base + 0x208 + arg1 * 0x10) = arg2;
}

/* Reads the 32-bit DMA address at *arg1 + 0x208 + arg2 * 16. */
u32 ak_usb_dma_get_address(void **arg1, int arg2)
{
	return *(u32 *)((u8 *)*arg1 + 0x208 + arg2 * 16);
}

void ak_usb_dma_set_count(void **arg0, unsigned int arg1, u32 arg2)
{
	u8 *base = *arg0;

	/* DMA channel arg1, 16-byte stride, count register at +0x20c. */
	*(u32 *)(base + 0x20c + arg1 * 0x10) = arg2;
}

/* Reads the 32-bit DMA count at *arg1 + 0x20c + arg2 * 16. */
u32 ak_usb_dma_get_count(void **arg1, int arg2)
{
	return *(u32 *)((u8 *)*arg1 + 0x20c + arg2 * 16);
}

/* Reads the 32-bit DMA control word at *arg1 + 0x204 + arg2 * 16. */
u32 ak_usb_dma_get_control(void **arg1, int arg2)
{
	return *(u32 *)((u8 *)*arg1 + 0x204 + arg2 * 16);
}

/*
 * Writes the DMA channel control word at base + 0x204 + arg2 * 0x10.
 * arg3 == 0 selects 3, else 1. arg4 == 0 selects 4, else 0.
 */
void ak_usb_dma_enable(void **arg0, u32 arg1, int arg2, int arg3, u8 arg4, u8 arg5)
{
	u8 *base = *arg0;
	u32 val;
	u32 mode;
	u32 flag;

	if (arg3 == 0)
		mode = 3;
	else
		mode = 1;
	if (arg4 == 0)
		flag = 4;
	else
		flag = 0;
	val = ((arg5 & 3) << 9) | 8 | ((arg1 & 0xf) << 4) | mode | flag;
	*(u32 *)(base + 0x204 + arg2 * 0x10) = val;
}

void ak_usb_dma_disable(void **arg0, unsigned int arg1)
{
	u8 *base = *arg0;

	/* DMA channel arg1, 16-byte stride, control register at +0x204. */
	*(u32 *)(base + 0x204 + arg1 * 0x10) = 0;
}

/* +0x0e is the endpoint index register; ep is written there first. */
u8 ak_usb_is_tx_packet_transmitted(void **arg0, u8 ep)
{
	u8 *base = *arg0;

	*(u8 *)(base + 0xe) = ep;
	return *(u8 *)(base + 0x12) & 0x1;
}

/* +0x0e is the endpoint index register; ep is written there first. */
u8 ak_usb_is_tx_fifo_not_empty(void **arg0, u8 ep)
{
	u8 *base = *arg0;

	*(u8 *)(base + 0xe) = ep;
	return *(u8 *)(base + 0x12) & 0x2;
}

void ak_usb_enable_tx_dma_request(void **arg0, u8 arg1, int arg2)
{
	u8 *base = *arg0;
	u8 val;
	u8 bits;

	base[0xe] = arg1;
	val = base[0x13];
	if (arg2 == 0)
		bits = 0xb4;
	else
		bits = 0xb0;
	base = *arg0;
	base[0xe] = arg1;
	base[0x13] = val | bits;
}

void ak_usb_disable_epx_tx_interrupt(void **arg0, unsigned int ep)
{
	u8 *base = *arg0;

	*(u16 *)(base + 6) = *(u16 *)(base + 6) & ~(u16)(1 << (ep & 0xff));
}

void ak_usb_enable_epx_tx_interrupt(void **arg0, unsigned int ep)
{
	u8 *base = *arg0;

	*(u16 *)(base + 6) = *(u16 *)(base + 6) | (u16)(1 << (ep & 0xff));
}

void ak_usb_enable_epx_rx_interrupt(void **arg0, unsigned int ep)
{
	u8 *base = *arg0;

	*(u16 *)(base + 8) = *(u16 *)(base + 8) | (u16)(1 << (ep & 0xff));
}

void ak_usb_disable_epx_rx_interrupt(void **arg0, unsigned int ep)
{
	u8 *base = *arg0;

	*(u16 *)(base + 8) = *(u16 *)(base + 8) & ~(u16)(1 << (ep & 0xff));
}

/* +0x0e is the endpoint index register; ep is written there first. */
void ak_usb_set_epx_tx_mode(void **arg0, u8 ep)
{
	u8 *base = *arg0;

	*(u8 *)(base + 0xe) = ep;
	*(u8 *)(base + 0x13) = *(u8 *)(base + 0x13) | 0x20;
}

/* +0x0e is the endpoint index register; ep is written there first. */
void ak_usb_set_epx_rx_mode(void **arg0, u8 ep)
{
	u8 *base = *arg0;

	*(u8 *)(base + 0xe) = ep;
	*(u8 *)(base + 0x13) = *(u8 *)(base + 0x13) & 0xdf;
}

void ak_usb_sof_irq_on(void **arg0)
{
	u8 *base = *arg0;

	*(u8 *)(base + 0xb) = *(u8 *)(base + 0xb) | 8;
}

void ak_usb_sof_irq_off(void **arg0)
{
	u8 *base = *arg0;

	*(u8 *)(base + 0xb) = *(u8 *)(base + 0xb) & 0xf7;
}

u16 ak_usb_get_tx_csr(void **arg0, u8 arg1)
{
	u8 *base = *arg0;

	*(u8 *)(base + 0xe) = arg1;
	return *(u16 *)(base + 0x12);
}

u16 ak_usb_get_rx_csr(void **arg0, u8 arg1)
{
	u8 *base = *arg0;

	*(u8 *)(base + 0xe) = arg1;
	return *(u16 *)(base + 0x16);
}

/*
 * When arg0 is 0, the result is bit 2 of arg2. Otherwise it is bit 6 of
 * arg1 when bit 5 of arg2 is clear, and 1 when bit 5 is set.
 */
unsigned int ak_usb_is_stall(int arg0, unsigned int arg1, unsigned int arg2)
{
	if (arg0 == 0)
		return (arg2 >> 2) & 1;
	if ((arg2 & 0x20) == 0)
		return (arg1 >> 6) & 1;
	return 1;
}

/*
 * With arg0 == 0, returns bit 7 of arg3. With arg1 != 3, returns 0.
 * Otherwise returns 1 when bit 7 of arg3 is set, and bit 3 of arg2 when not.
 */
unsigned int ak_usb_is_nak_timeout(int arg0, int arg1, u32 arg2, u32 arg3)
{
	if (arg0 == 0)
		return (arg3 >> 7) & 1;
	if (arg1 != 3)
		return 0;
	if ((arg3 & 0x80) == 0)
		return (arg2 >> 3) & 1;
	return 1;
}

/*
 * When arg0 is 0, the result is bit 4 of arg3. Otherwise the result is 0
 * unless bit 2 of (arg3 | arg2) is set, and then it is 1 when
 * (arg1 & 0xfd) equals 1.
 */
unsigned int ak_usb_is_time_expired(int arg0, unsigned int arg1,
				    unsigned int arg2, unsigned int arg3)
{
	if (arg0 == 0)
		return (arg3 >> 4) & 1;
	if (((arg3 | arg2) & 4) == 0)
		return 0;
	return (arg1 & 0xfd) == 1;
}

/* Returns bit 3 of arg2 when arg1 is 0 and arg0 is non-null, otherwise 0. */
unsigned int ak_usb_is_rx_iso_data_error(int arg0, int arg1, u32 arg2)
{
	if (arg1 == 0 && arg0 != 0)
		return (arg2 >> 3) & 1;
	return 0;
}

/* Returns bit 8 of arg2 when arg1 is 0 and arg0 is non-null, otherwise 0. */
unsigned int ak_usb_is_rx_iso_incomplete(int arg0, int arg1, u32 arg2)
{
	if (arg1 == 0 && arg0 != 0)
		return (arg2 >> 8) & 1;
	return 0;
}

/* Returns bit 12 of arg2 when arg1 is 0 and arg0 is non-null, otherwise 0. */
unsigned int ak_usb_is_rx_iso_pid_error(int arg0, int arg1, u32 arg2)
{
	if (arg1 == 0 && arg0 != 0)
		return (arg2 >> 12) & 1;
	return 0;
}

/* Returns bit 7 of arg2 when arg1 is 1 and arg0 is non-null, otherwise 0. */
unsigned int ak_usb_is_tx_iso_incomplete(int arg0, int arg1, u32 arg2)
{
	if (arg1 == 1 && arg0 != 0)
		return (arg2 >> 7) & 1;
	return 0;
}

/* Clears the byte at base + 0xe. If the low two bits of base + 0x12 are set,
 * sets the byte at base + 0x13 to 1. */
void ak_usb_ep0_flush_fifo(void **arg0)
{
	u8 *base = *arg0;

	*(u8 *)(base + 0xe) = 0;
	if ((*(u8 *)(base + 0x12) & 3) != 0)
		*(u8 *)(base + 0x13) = 1;
}

/*
 * +0x0e is the endpoint index register; ep is written there first.
 * If bit 0 of the status byte at +0x12 is set, the binary stores 8 there
 * twice. The second store reloads the base pointer from *arg0, as the
 * binary does (ldrne r3, [r0]). The repeated store may be a vendor
 * redundancy, so it is kept as-is.
 */
void ak_usb_epx_flush_tx_fifo(void **arg0, u8 ep)
{
	u8 *base = *arg0;

	*(u8 *)(base + 0xe) = ep;
	if (*(u8 *)(base + 0x12) & 1) {
		*(u8 *)(base + 0x12) = 8;
		base = *arg0;
		*(u8 *)(base + 0x12) = 8;
	}
}

/* Stores arg1 at base + 0xe and sets the halfword at base + 0x12 to 0x40. */
void ak_usb_reset_tx_data_toggle(void **arg0, u8 arg1)
{
	u8 *base = *arg0;

	*(u8 *)(base + 0xe) = arg1;
	*(u16 *)(base + 0x12) = 0x40;
}

/* Stores arg1 at base + 0xe and sets the halfword at base + 0x16 to 0x80. */
void ak_usb_reset_rx_data_toggle(void **arg0, u8 arg1)
{
	u8 *base = *arg0;

	*(u8 *)(base + 0xe) = arg1;
	*(u16 *)(base + 0x16) = 0x80;
}

/*
 * +0x0e is the endpoint index register; ep is written there first.
 * If bit 0 of the status byte at +0x16 is set, the binary stores 0x10 there
 * twice. The second store reloads the base pointer from *arg0, as the
 * binary does (ldrne r3, [r0]). The repeated store may be a vendor
 * redundancy, so it is kept as-is.
 */
void ak_usb_epx_flush_rx_fifo(void **arg0, u8 ep)
{
	u8 *base = *arg0;

	*(u8 *)(base + 0xe) = ep;
	if (*(u8 *)(base + 0x16) & 1) {
		*(u8 *)(base + 0x16) = 0x10;
		base = *arg0;
		*(u8 *)(base + 0x16) = 0x10;
	}
}

u16 ak_usb_get_rx_receviced_bytes(void **arg0, u8 arg1)
{
	u8 *base = *arg0;

	*(u8 *)(base + 0xe) = arg1;
	return *(u16 *)(base + 0x18);
}

/*
 * Reads len bytes from the FIFO register for arg1 into buf.
 * The binary reads the FIFO register on every iteration, and only the
 * first 'avail' iterations store the value. The read is kept unconditionally
 * because reading the FIFO may have side effects.
 */
void ak_usb_read_fifo(void **arg0, unsigned int arg1, u8 *buf,
		      unsigned int avail, unsigned int len)
{
	u8 *base = *arg0;
	unsigned int i;
	u8 val;

	if (len == 0)
		return;

	for (i = 0; i != len; i++) {
		val = base[(arg1 + 8) << 2];
		if (i < avail) {
			*buf = val;
			buf++;
		}
	}
}

/*
 * Clears RXPKTRDY (bit 0). For arg1 == 0 the register is at 0x12 (ep0 CSR),
 * otherwise at 0x16 with arg1 written to the index register first.
 */
void ak_usb_clear_rxpktrdy(void **arg0, int arg1)
{
	u8 *base;
	u8 val;

	if (arg1 == 0) {
		base = *arg0;
		base[0xe] = 0;
		val = base[0x12];
		base = *arg0;
		base[0xe] = 0;
		base[0x12] = val & 0xfe;
		return;
	}
	base = *arg0;
	base[0xe] = (u8)arg1;
	val = base[0x16];
	base = *arg0;
	base[0xe] = (u8)arg1;
	base[0x16] = val & 0xfe;
}

/*
 * Sets bit 3 at base + 1, calls the delay hook stored in arg0[2] with 20000,
 * then clears the bit again.
 */
void ak_usb_generate_reset_signal(void **arg0)
{
	u8 *base = *arg0;

	*(u8 *)(base + 1) |= 0x08;
	((void (*)(unsigned int))arg0[2])(20000);
	base = *arg0;
	*(u8 *)(base + 1) &= ~0x08;
}

void ak_usb_hold_reset_signal(void **arg0)
{
	u8 *base = *arg0;

	*(u8 *)(base + 1) = *(u8 *)(base + 1) | 8;
}

void ak_usb_release_reset_signal(void **arg0)
{
	u8 *base = *arg0;

	*(u8 *)(base + 1) = *(u8 *)(base + 1) & 0xf7;
}

/* Reads the 8-bit common interrupt status at *arg1 + 10. */
u8 ak_usb_get_common_intr_status(void **arg1)
{
	return *(u8 *)((u8 *)*arg1 + 10);
}

/* Reads the 16-bit TX interrupt status at *arg1 + 2. */
u16 ak_usb_get_tx_intr_status(void **arg1)
{
	return *(u16 *)((u8 *)*arg1 + 2);
}

/* Reads the 16-bit RX interrupt status at *arg1 + 4. */
u16 ak_usb_get_rx_intr_status(void **arg1)
{
	return *(u16 *)((u8 *)*arg1 + 4);
}

/* Reads the 32-bit DMA interrupt status at *arg1 + 0x200. */
u32 ak_usb_get_dma_intr_status(void **arg1)
{
	return *(u32 *)((u8 *)*arg1 + 0x200);
}

/* Tests the session-request bit (0x40) of the USB interrupt status. */
unsigned int ak_usb_is_session_request_intr(unsigned int intr)
{
	return intr & 0x40;
}

/* Tests the suspend bit (0x01) of the USB interrupt status. */
unsigned int ak_usb_is_suspend_intr(unsigned int intr)
{
	return intr & 0x01;
}

/* Tests the EP0 bit (0x01) of the USB interrupt status. */
unsigned int ak_usb_is_ep0_intr(unsigned int intr)
{
	return intr & 0x01;
}

/*
 * Tests bit (ep & 0xff) of the second argument. The binary uses an ARM
 * register shift (LSL by register), which yields 0 for shift counts of 32
 * or more; that is kept explicitly here to avoid an undefined C shift.
 */
unsigned int ak_usb_is_epx_intr(unsigned int ep, unsigned int intr)
{
	unsigned int shift = ep & 0xff;

	return intr & (shift < 32 ? 1u << shift : 0);
}

/* Tests the SOF bit (0x08) of the USB interrupt status. */
unsigned int ak_usb_is_sof_intr(unsigned int intr)
{
	return intr & 0x08;
}

/* Tests the connect bit (0x10) of the USB interrupt status. */
unsigned int ak_usb_is_connect_intr(unsigned int intr)
{
	return intr & 0x10;
}

/* Tests the disconnect bit (0x20) of the USB interrupt status. */
unsigned int ak_usb_is_disconnect_intr(unsigned int intr)
{
	return intr & 0x20;
}

/* Tests the babble bit (0x04) of the USB interrupt status. */
unsigned int ak_usb_is_babble_intr(unsigned int intr)
{
	return intr & 0x04;
}

/* Tests the VBUS error bit (0x80) of the USB interrupt status. */
unsigned int ak_usb_is_vbus_error_intr(unsigned int intr)
{
	return intr & 0x80;
}

/* Tests the resume bit (0x02) of the USB interrupt status. */
unsigned int ak_usb_is_resume_intr(unsigned int intr)
{
	return intr & 0x02;
}

void ak_usb_host_session_end(void **arg0)
{
	u8 *base = *arg0;

	*(u8 *)(base + 0x60) = 0;
}

void ak_usb_host_session_start(void **arg0)
{
	u8 *base = *arg0;

	*(u8 *)(base + 0x60) = 1;
}

void ak_usb_enable_suspenddm_and_high_speed(void **arg0)
{
	u8 *base = *arg0;

	*(u8 *)(base + 0x1) = 0x21;
}

void ak_usb_enable_common_intr_without_sof(void **arg0)
{
	u8 *base = *arg0;

	*(u8 *)(base + 0xb) = 0xf7;
}

void ak_usb_disable_ep0_interrupt(void **arg0)
{
	u8 *base = *arg0;

	*(u8 *)(base + 0x6) = *(u8 *)(base + 0x6) & 0xfe;
}

u32 ak_usb_get_ep_type(int arg0)
{
	if (arg0 == 1)
		return 3;
	if (arg0 == 0)
		return 1;
	if (arg0 == 3)
		return 2;
	return 0;
}

/* Stores arg1 at base + 0xe. The byte at base + 0x1a holds arg2 in its low
 * nibble and arg3 (low two bits) in bits 4-5. */
void ak_usb_set_epx_tx_type(void **arg0, u8 arg1, u8 arg2, u8 arg3)
{
	u8 *base = *arg0;

	*(u8 *)(base + 0xe) = arg1;
	*(u8 *)(base + 0x1a) = (arg2 & 0xf) | ((arg3 & 3) << 4);
}

/* Stores arg1 at base + 0xe. The byte at base + 0x1c holds arg2 in its low
 * nibble and arg3 (low two bits) in bits 4-5. */
void ak_usb_set_epx_rx_type(void **arg0, u8 arg1, u8 arg2, u8 arg3)
{
	u8 *base = *arg0;

	*(u8 *)(base + 0xe) = arg1;
	*(u8 *)(base + 0x1c) = (arg2 & 0xf) | ((arg3 & 3) << 4);
}

/* Stores arg1 at base + 0xe and arg2 as a halfword at base + 0x10. */
void ak_usb_set_tx_max_packetsize(void **arg0, u8 arg1, u16 arg2)
{
	u8 *base = *arg0;

	*(u8 *)(base + 0xe) = arg1;
	*(u16 *)(base + 0x10) = arg2;
}

/* Stores arg1 at base + 0xe and arg2 at base + 0x1b. */
void ak_usb_set_tx_nak_timeout(void **arg0, u8 arg1, u8 arg2)
{
	u8 *base = *arg0;

	*(u8 *)(base + 0xe) = arg1;
	*(u8 *)(base + 0x1b) = arg2;
}

/* Stores arg1 at base + 0xe and sets the byte at base + 0x1b to 1. */
void ak_usb_disable_tx_nak_timeout(void **arg0, u8 arg1)
{
	u8 *base = *arg0;

	*(u8 *)(base + 0xe) = arg1;
	*(u8 *)(base + 0x1b) = 1;
}

/* Stores arg1 at base + 0xe and arg2 at base + 0x1b. */
void ak_usb_set_tx_polling_interval(void **arg0, u8 arg1, u8 arg2)
{
	u8 *base = *arg0;

	*(u8 *)(base + 0xe) = arg1;
	*(u8 *)(base + 0x1b) = arg2;
}

/* +0x0e is the endpoint index register; ep is written there first. */
void ak_usb_set_rx_max_packetsize(void **arg0, u8 ep, u16 max_packetsize)
{
	u8 *base = *arg0;

	*(u8 *)(base + 0xe) = ep;
	*(u16 *)(base + 0x14) = max_packetsize;
}

/* +0x0e is the endpoint index register; ep is written there first. */
void ak_usb_set_rx_nak_timeout(void **arg0, u8 ep, u8 nak_timeout)
{
	u8 *base = *arg0;

	*(u8 *)(base + 0xe) = ep;
	*(u8 *)(base + 0x1d) = nak_timeout;
}

/* +0x0e is the endpoint index register; ep is written there first.
 * The value 1 stored at +0x1d is the literal from the binary. */
void ak_usb_disable_rx_nak_timeout(void **arg0, u8 ep)
{
	u8 *base = *arg0;

	*(u8 *)(base + 0xe) = ep;
	*(u8 *)(base + 0x1d) = 1;
}

/* +0x0e is the endpoint index register; ep is written there first. */
void ak_usb_set_rx_polling_interval(void **arg0, u8 ep, u8 interval)
{
	u8 *base = *arg0;

	*(u8 *)(base + 0xe) = ep;
	*(u8 *)(base + 0x1d) = interval;
}

u8 ak_usb_is_full_or_high_speed(void **arg0)
{
	u8 *base = *arg0;

	return *(u8 *)(base + 0x60) & 0x40;
}

bool ak_usb_is_high_speed(void **arg0)
{
	u8 *base = *arg0;

	return (*(u8 *)(base + 1) & 0x30) == 0x30;
}

void ak_usb_disable_common_intr(void **arg0)
{
	u8 *base = *arg0;

	*(u8 *)(base + 0xb) = 0;
}

/*
 * Sets bit 2 at base + 1, calls the delay hook stored in arg0[2] with 20000,
 * then clears the bit again.
 */
void ak_usb_generate_resume_signal(void **arg0)
{
	u8 *base = *arg0;

	*(u8 *)(base + 1) |= 0x04;
	((void (*)(unsigned int))arg0[2])(20000);
	base = *arg0;
	*(u8 *)(base + 1) &= ~0x04;
}

void ak_usb_enter_suspend(void **arg0)
{
	u8 *base = *arg0;

	*(u8 *)(base + 0x1) = *(u8 *)(base + 0x1) | 0x2;
}

void ak_usb_clear_all_interrupts(void **arg0)
{
	u8 *base = *arg0;

	*(u8 *)(base + 0xb) = 0;
	*(u16 *)(base + 6) = 0;
	*(u16 *)(base + 8) = 0;

	/*
	 * The binary then loads three status registers (base + 0xa, + 2, + 4)
	 * and discards the results. Kept as volatile reads: they may be
	 * read-to-clear accesses.
	 */
	(void)*(volatile u8 *)(base + 0xa);
	(void)*(volatile u16 *)(base + 2);
	(void)*(volatile u16 *)(base + 4);
}

/*
 * Loads the 53-byte USB 2.0 TEST_PACKET from .rodata and writes it byte by
 * byte to the FIFO data port at +0x20. The stock loop reloads *arg0 on each
 * store, and this version does the same.
 */
void ak_usb_generate_test_packet(void **arg0)
{
	u8 pkt[53];
	int i;

	memcpy(pkt, akotg_test_packet, 53);
	ak_usb_clear_all_interrupts(arg0);
	ak_usb_ep0_flush_fifo(arg0);
	for (i = 0; i < 53; i++)
		*((u8 *)*arg0 + 0x20) = pkt[i];
	*((u8 *)*arg0 + 0xf) = 8;
	*((u8 *)*arg0 + 0xe) = 0;
	*((u8 *)*arg0 + 0x12) = 2;
}

/* +0x0e is the endpoint index register; ep is written there first.
 * Byte 0x40 at +0x12 is the literal from the binary. */
void ak_usb_clear_epx_tx_data_toggle(void **arg0, u8 ep)
{
	u8 *base = *arg0;

	*(u8 *)(base + 0xe) = ep;
	*(u8 *)(base + 0x12) = 0x40;
}

/* +0x0e is the endpoint index register; ep is written there first.
 * The binary stores a byte: mvn #0x7f gives 0xffffff80, and strb keeps 0x80. */
void ak_usb_clear_epx_rx_data_toggle(void **arg0, u8 ep)
{
	u8 *base = *arg0;

	*(u8 *)(base + 0xe) = ep;
	*(u8 *)(base + 0x16) = 0x80;
}

/*
 * Stores arg1 at base + 0xe, clears the u16 at base + 0x62 and the u32 at
 * base + 0x64. The stock code stores base + 0xe a second time after the
 * u16 clear; that repeat is kept.
 */
void ak_usb_reset_fifo_addr_and_size(void **arg0, u8 arg1)
{
	u8 *base = *arg0;

	*(u8 *)(base + 0xe) = arg1;
	*(u16 *)(base + 0x62) = 0;
	base = *arg0;
	*(u8 *)(base + 0xe) = arg1;
	*(u32 *)(base + 0x64) = 0;
}

/*
 * Writes the endpoint index to base + 0xe, then the FIFO size code
 * (fls(size) - 4) at base + 0x62 and the FIFO address (addr / 8) at
 * base + 0x64. For is_rx != 0 both values are shifted into the upper half
 * of the access (bytes +0x63 and +0x66). The other half is written as zero.
 */
void ak_usb_set_fifo_addr_and_size(void **arg0, u8 ep, int is_rx, u16 addr,
				   u16 size)
{
	u8 *base = *arg0;

	if (!is_rx) {
		*(u8 *)(base + 0xe) = ep;
		*(u16 *)(base + 0x62) = fls(size) - 4;
		base = *arg0;
		*(u8 *)(base + 0xe) = ep;
		*(u32 *)(base + 0x64) = addr >> 3;
	} else {
		*(u8 *)(base + 0xe) = ep;
		*(u16 *)(base + 0x62) = (fls(size) - 4) << 8;
		base = *arg0;
		*(u8 *)(base + 0xe) = ep;
		*(u32 *)(base + 0x64) = (addr >> 3) << 16;
	}
}

void ak_usb_enable_ep0_interrupt(void **arg0)
{
	u8 *base = *arg0;

	*(u8 *)(base + 0x6) = *(u8 *)(base + 0x6) | 0x1;
}

void ak_usb_disable_epx_interrupt(void **arg0, unsigned int ep)
{
	ak_usb_disable_epx_tx_interrupt(arg0, ep);
	ak_usb_disable_epx_rx_interrupt(arg0, ep);
}

void ak_usb_disable_ep_interrupt(void **arg0, unsigned int ep)
{
	if (ep == 0) {
		ak_usb_disable_ep0_interrupt(arg0);
		return;
	}
	ak_usb_disable_epx_interrupt(arg0, ep);
}

void ak_usb_epx_flush_fifo(void **arg0, u8 ep)
{
	ak_usb_epx_flush_tx_fifo(arg0, ep);
	ak_usb_epx_flush_rx_fifo(arg0, ep);
}

void ak_usb_flush_ep_fifo(void **arg0, u8 ep)
{
	if (ep == 0) {
		ak_usb_ep0_flush_fifo(arg0);
		return;
	}
	ak_usb_epx_flush_fifo(arg0, ep);
}

void ak_usb_reset_endpoint(void **arg0, u8 ep)
{
	u8 *base;

	ak_usb_disable_ep_interrupt(arg0, ep);
	if (ep == 0) {
		ak_usb_ep0_flush_fifo(arg0);
		return;
	}
	ak_usb_epx_flush_fifo(arg0, ep);

	base = *arg0;
	*(u8 *)(base + 0xe) = ep;
	*(u8 *)(base + 0x1c) = 0;

	base = *arg0;
	*(u8 *)(base + 0xe) = ep;
	*(u8 *)(base + 0x1a) = 0;
}

void ak_usb_reset_endpoints(void **arg0)
{
	unsigned int ep = 0;

	do {
		ak_usb_reset_endpoint(arg0, ep & 0xff);
		ep++;
	} while (ep < *((u8 *)arg0 + 4) + 1);
}

u8 ak_usb_get_power(void **arg0)
{
	u8 *base = *arg0;

	return *(u8 *)(base + 1);
}

u8 ak_usb_get_devctl(void **arg0)
{
	u8 *base = *arg0;

	return *(u8 *)(base + 0x60);
}

/* Registers the platform driver unless USB is disabled on the command line. */
int init_module(void)
{
	int ret;

	ret = usb_disabled();
	if (ret == 0)
		return platform_driver_register(&akotg_hc_driver);
	return -ENODEV;
}

void cleanup_module(void)
{
	platform_driver_unregister(&akotg_hc_driver);
	if (g_otghc_wq == NULL)
		return;
	cancel_delayed_work_sync(&g_otg_rest);
	flush_workqueue(g_otghc_wq);
	destroy_workqueue(g_otghc_wq);
	g_otghc_wq = NULL;
}

const struct file_operations akotg_proc_fops = {
	.llseek = seq_lseek,
	.read = seq_read,
	.open = ion_info_open,
	.release = single_release,
};

struct hc_driver akotg_hcd_driver = {
	.description = "ak-hshcd",
	.product_desc = "Anyka usb host controller",
	.hcd_priv_size = 0x110,
	/* the translations type these two with void * */
	.irq = (irqreturn_t (*)(struct usb_hcd *))akotg_usbhc_irq,
	.flags = HCD_USB2 | HCD_MEMORY,
	.start = akotg_usbhc_start,
	.stop = akotg_usbhc_stop,
	.get_frame_number = (int (*)(struct usb_hcd *))akotg_usbhc_get_frame,
	.urb_enqueue = akotg_usbhc_urb_enqueue,
	.urb_dequeue = akotg_usbhc_urb_dequeue,
	.endpoint_disable = akotg_usbhc_endpoint_disable,
	.endpoint_reset = akotg_usbhc_endpoint_reset,
	.hub_status_data = akotg_usbhc_hub_status_data,
	.hub_control = akotg_usbhc_hub_control,
};

static const struct of_device_id akotg_hc_match_device_table[] = {
	{ .compatible = "anyka,ak37d-usb" },
	{ .compatible = "anyka,ak37e-usb" },
	{ .compatible = "anyka,ak39ev330-usb" },
	{ .compatible = "anyka,ak3918av100-usb" },
	{ .compatible = "anyka,ak3918av130-usb" },
	{ .compatible = "anyka,km01a-usb" },
	{ .compatible = "anyka,ak3918ev300l-usb" },
	{ }
};
MODULE_DEVICE_TABLE(of, akotg_hc_match_device_table);

static const struct dev_pm_ops akotg_hc_pm_ops;

struct platform_driver akotg_hc_driver = {
	.probe = akotg_hc_probe,
	.remove = akotg_hc_remove,
	.driver = {
		.name = "ak-hshcd",
		.owner = THIS_MODULE,
		.of_match_table = akotg_hc_match_device_table,
		.pm = &akotg_hc_pm_ops,
	},
};

module_param(host_sw, charp, 0444);
module_param(test_packet, int, 0644);
MODULE_PARM_DESC(test_packet, "enable TEST_PACKET test mode.(default:0|disable)");
module_param(control_nak_timeout_disabled, int, 0644);
MODULE_PARM_DESC(control_nak_timeout_disabled,
		 "disable control transfer NAK timeout.(default:1|disable)");
module_param(bulk_nak_timeout_disabled, int, 0644);
MODULE_PARM_DESC(bulk_nak_timeout_disabled,
		 "disable bulk transfer NAK timeout.(default:1|disable)");
module_param(cpu_mode, int, 0644);
MODULE_PARM_DESC(cpu_mode, "select cpu mode or dma mode.(default:0|dma mode)");

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Anyka Microelectronic");
MODULE_DESCRIPTION("Anyka USB Host driver");
MODULE_VERSION("2.0.06");
