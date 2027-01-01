// SPDX-License-Identifier: GPL-2.0
/*
 * ak_udc for the Anyka AK3918AV130, Linux 4.4.
 * Reconstructed from the machine code of the vendor's ak_udc.ko, which is
 * published without its source.
 */
#include <linux/bitops.h>
#include <linux/clk.h>
#include <linux/delay.h>
#include <linux/device.h>
#include <linux/err.h>
#include <linux/errno.h>
#include <linux/fs.h>
#include <linux/init.h>
#include <linux/interrupt.h>
#include <linux/io.h>
#include <linux/ioport.h>
#include <linux/irqflags.h>
#include <linux/kernel.h>
#include <linux/list.h>
#include <linux/log2.h>
#include <linux/module.h>
#include <linux/of.h>
#include <linux/platform_device.h>
#include <linux/printk.h>
#include <linux/proc_fs.h>
#include <linux/reset.h>
#include <linux/seq_file.h>
#include <linux/slab.h>
#include <linux/types.h>
#include <linux/usb/ch9.h>
#include <linux/usb/gadget.h>
#include <linux/module.h>
#include <linux/moduleparam.h>

/* One endpoint: struct usb_ep followed by the driver's own fields. */
struct akudc_ep_slot {
	struct usb_ep ep;
	u8 priv_2c[0x14];
	void *udc;		/* +0x40 */
	u32 word_44;		/* +0x44: 0x40 for ep0, 0x1200 for the others */
	u8 priv_48[0x14];
	u8 field_5c;
	u8 index;		/* +0x5d: endpoint number */
	u8 priv_5e[0x68 - 0x5e];
};

/* The stock .data object at offset 0, which the translations address by byte
 * offset. +0x41c holds the register block found at probe time. */
union akudc_object {
	u8 bytes[0x430];
	struct {
		void *driver;			/* +0x000 */
		struct akudc_ep_slot ep[7];	/* +0x004 */
		u8 state_2dc[0x16];
		u16 selfpowered;		/* +0x2f2 */
		u8 state_2f4[0x0c];
		struct usb_gadget gadget;	/* +0x300 */
		u8 state_418[0x18];
	} s;
};

_Static_assert(offsetof(struct akudc_ep_slot, udc) == 0x40, "ep udc");
_Static_assert(offsetof(struct akudc_ep_slot, index) == 0x5d, "ep index");
_Static_assert(sizeof(struct akudc_ep_slot) == 0x68, "ep size");
_Static_assert(offsetof(union akudc_object, s.selfpowered) == 0x2f2, "selfpowered");
_Static_assert(offsetof(union akudc_object, s.gadget) == 0x300, "gadget");
_Static_assert(sizeof(union akudc_object) == 0x430, "udc object");

extern union akudc_object akudc;

static struct proc_dir_entry *akudc_proc_entry;
static int full_speed;
static u32 akudc_condition;
static u32 usb_controller_on;
/* In the stock .bss; no function refers to them. */
u32 phys_tx, phys_rx, dma_tx, dma_rx, usb_detect;

extern struct platform_driver akudc_driver;
extern const struct file_operations akudc_proc_fops;

static const char *const akudc_ep_free_request_file =
	"/home/luosha/workspace/AV130_temp/os/driver/ak_udc/ak_usb_slave.c";

void nop_release(void);
void akudc_udc_shutdown(void);
int akudc_vbus_session(void);
int akudc_set_selfpowered(void *arg0, int value);
int akudc_wakeup(void);
int akudc_get_frame(void);
void done(struct usb_ep *ep, struct list_head *entry, int status);
int akudc_ep_dequeue(struct usb_ep *ep, struct usb_request *req);
void udc_reinit(void *arg0);
int akudc_ep_set_halt(struct usb_ep *ep, int value);
int write_ep0_fifo(struct usb_ep *ep, struct list_head *queue);
int read_ep0_fifo(struct usb_ep *ep, struct list_head *queue);
void handle_ep_work(struct usb_ep *ep);
int akudc_ep_queue(struct usb_ep *ep, struct usb_request *req, gfp_t gfp_flags);
void akudc_ep_free_request(void *arg0, void *req);
void *akudc_ep_alloc_request(void *arg0, gfp_t flags);
static inline void ep_irq_disable(struct usb_ep *ep);
int akudc_ep_disable(struct usb_ep *ep);
int akudc_ep_enable(struct usb_ep *_ep, const struct usb_endpoint_descriptor *desc);
int ion_info_open(struct inode *inode, struct file *file);
int proc_usb_show(struct seq_file *m, void *v);
static inline int akudc_get_status(u8 *udc, struct usb_ctrlrequest *ctrl);
static inline void akudc_udc_handle_ep0_idle(u8 *udc);
static inline void handle_ep0(u8 *udc);
static inline void handle_ep(struct usb_ep *ep);
irqreturn_t udc_irqhandler(int irq, void *dev_id);
void akudc_udelay(unsigned int us);
void akudc_pr_err(const char *fmt, ...);
void usbcontroller_enable(int arg0);
void set_condition(u32 *arg0);
int akudc_start(void *arg0, void *driver);
void clear_condition(u32 *arg0);
int akudc_stop(void);
int akudc_pullup(void *arg0, int arg1);
u32 ak_udc_if_version(void);
void ak_udc_set_index(void **arg0, u8 arg1);
void ak_udc_set_function_addr(void **arg0, u8 arg1);
u8 ak_udc_get_function_addr(u32 *arg0);
void ak_udc_disable_epx_tx_interrupt(void **arg0, u32 arg1);
void ak_udc_enable_epx_tx_interrupt(void **arg0, u32 arg1);
void ak_udc_enable_epx_rx_interrupt(void **arg0, u32 arg1);
void ak_udc_disable_epx_rx_interrupt(void **arg0, u32 arg1);
void ak_udc_disable_all_rx_interrupt(void **arg0);
void ak_udc_disable_all_tx_interrupt(void **arg0);
void ak_udc_enable_ep0_interrupt(void **arg0);
void ak_udc_enable_suspenddm_and_high_speed(void **arg0);
void ak_udc_enable_suspenddm(void **arg0);
void ak_udc_reset_power(void **arg0);
void ak_udc_ep0_clear_rxpktrdy(void **arg0);
void ak_udc_ep0_set_tx_data_end(void **arg0);
void ak_udc_ep0_set_txpktrdy(void **arg0);
void ak_udc_ep0_set_rx_data_end(void **arg0);
void ak_udc_ep0_set_rx_data_end_with_sendstall(void *arg0);
unsigned int ak_udc_ep0_is_tx_transmitted(unsigned int csr);
unsigned int ak_udc_ep0_is_rx_received(unsigned int csr);
void ak_udc_ep0_send_stall(void *arg0);
unsigned int ak_udc_ep0_is_stall_transmitted(unsigned int csr);
unsigned int ak_udc_ep0_is_stall_sent(unsigned int csr);
void ak_udc_ep0_clear_stall_sent(void *arg0);
unsigned int ak_udc_ep0_is_data_end(unsigned int csr);
unsigned int ak_udc_ep0_is_setup_end(unsigned int csr);
void ak_udc_ep0_clear_setup_end(void *arg0);
void ak_udc_epx_set_txpktrdy(void *arg0);
unsigned int ak_udc_epx_is_tx_transmitted(unsigned int arg0);
void ak_udc_epx_flush_tx_fifo(void *arg0);
void ak_udc_epx_tx_clear_data_toggle(void *arg0);
void ak_udc_epx_tx_set_dir(int *arg0, int arg1);
void ak_udc_epx_tx_set_iso(void *arg0);
void ak_udc_epx_tx_set_bulk_or_interrupt(void *arg0);
void ak_udc_epx_tx_set_max_packetsize(void *arg0, u16 max_packetsize);
void ak_udc_epx_rx_set_max_packetsize(void *arg0, u16 max_packetsize);
void ak_udc_epx_flush_rx_fifo(void *arg0);
void ak_udc_epx_rx_clear_data_toggle(void *arg0);
void ak_udc_epx_rx_set_iso(void *arg0);
void ak_udc_epx_rx_set_bulk_or_interrupt(void *arg0);
void ak_udc_epx_rx_clear_rxpdtrdy(void *arg0);
unsigned int ak_udc_epx_rx_is_rxpdtrdy(unsigned int arg0);
unsigned int ak_udc_epx_rx_is_fifofull(unsigned int arg0);
unsigned int ak_udc_epx_rx_is_overrun(unsigned int arg0);
void ak_udc_epx_rx_clear_overrun(void *arg0);
unsigned int ak_udc_epx_tx_is_underrun(unsigned int arg0);
void ak_udc_epx_tx_clear_underrun(void *arg0);
u8 ak_udc_get_power(void *arg0);
u16 ak_udc_get_frame_number(void *arg0);
void ak_udc_write_fifo(int *arg0, int arg1, const u8 *buf, int len);
void ak_udc_read_fifo(int *arg0, int arg1, u8 *buf, unsigned int arg3, unsigned int arg4);
u8 ak_udc_get_rxcsr(void *arg0);
u8 ak_udc_get_txcsr(void *arg0);
u16 ak_udc_epx_get_count(void *arg0);
void ak_udc_reset_fifo_addr_and_size(void *arg0);
void ak_udc_set_fifo_addr_and_size(void **arg0, int arg1, u32 arg2, int arg3);
u32 ak_udc_get_fifo_addr(void **arg0);
u16 ak_udc_get_fifo_size(void **arg0);
void ak_udc_epx_tx_send_stall(void *arg0);
void ak_udc_epx_tx_clear_send_stall(void *arg0);
u32 ak_udc_epx_tx_is_send_stall(u32 arg0);
void ak_udc_epx_tx_clear_stall_sent(void *arg0);
u32 ak_udc_epx_tx_is_stall_sent(u32 arg0);
void ak_udc_epx_rx_send_stall(void *arg0);
u32 ak_udc_epx_rx_is_send_stall(u32 arg0);
void ak_udc_epx_rx_clear_send_stall(void *arg0);
void ak_udc_epx_rx_clear_stall_sent(void *arg0);
u32 ak_udc_epx_rx_is_stall_sent(u32 arg0);
u8 ak_udc_is_ep0_interrupt_active(void **arg0);
void ak_udc_enable_common_intr_without_sof(void *arg0);
u8 ak_udc_is_high_speed(void **arg0);
void ak_udc_enable_supenddm_and_high_speed(void *arg0);
u8 ak_udc_get_common_intr(void **arg0);
u16 ak_udc_get_tx_intr(void **arg0);
u16 ak_udc_get_rx_intr(void **arg0);
u32 ak_udc_is_reset_intr(u32 arg0);
u32 ak_udc_is_resume_intr(u32 arg0);
u32 ak_udc_is_suspend_intr(u32 arg0);
int __init akudc_udc_probe(struct platform_device *pdev);
int __init init_module(void);
int __exit akudc_udc_remove(struct platform_device *pdev);
void __exit cleanup_module(void);

void nop_release(void)
{
}

void akudc_udc_shutdown(void)
{
}

int akudc_vbus_session(void)
{
	pr_debug("%s: \n", __func__);
	return 0;
}

/* Self-powered flag: bit 0 of the halfword at .data + 0x2f2. The binary
 * reads it, clears or sets bit 0, and stores it back. */
int akudc_set_selfpowered(void *arg0, int value)
{
	pr_debug("%s: value %d\n", __func__, value);

	if (value == 0)
		akudc.s.selfpowered = akudc.s.selfpowered & 0xfffe;
	else
		akudc.s.selfpowered = akudc.s.selfpowered | 1;
	return 0;
}

int akudc_wakeup(void)
{
	pr_debug("%s: \n", __func__);
	return 0;
}

int akudc_get_frame(void)
{
	pr_debug("%s: \n", __func__);
	return 0;
}

/*
 * No symbol in the binary; the name is the __func__ string it logs.
 *
 * ep is the start of the driver's endpoint object. The word at +0x58 is set
 * to 1 while the completion callback runs and then restored. entry is the
 * list node at the start of a request block; the struct usb_request follows
 * it (see akudc_ep_alloc_request()).
 */
void done(struct usb_ep *ep, struct list_head *entry, int status)
{
	struct usb_request *req = (struct usb_request *)(entry + 1);
	u32 saved = *(u32 *)((u8 *)ep + 0x58);

	list_del_init(entry);
	if (req->status == -EINPROGRESS)
		req->status = status;

	*(u32 *)((u8 *)ep + 0x58) = 1;
	pr_debug("%s: %s req.status(%d)\n", __func__, ep->name, req->status);
	if (req->complete != NULL)
		req->complete(ep, req);
	*(u32 *)((u8 *)ep + 0x58) = saved;
}

/*
 * Word 0 of the controller object g_data_0000 is the bound gadget driver
 * (see akudc_start()). The endpoint's request queue is at ep + 0x34; each
 * struct usb_request directly follows its queue node.
 */
int akudc_ep_dequeue(struct usb_ep *ep, struct usb_request *req)
{
	struct list_head *queue;
	struct list_head *entry;
	unsigned long flags;

	pr_debug("%s: dequeue\n", __func__);

	if (*(void **)akudc.bytes == NULL)
		return -ESHUTDOWN;
	if (ep == NULL || req == NULL)
		return -EINVAL;

	local_irq_save(flags);

	/* make sure the request is queued on this endpoint */
	queue = (struct list_head *)((u8 *)ep + 0x34);
	list_for_each(entry, queue) {
		if ((struct usb_request *)(entry + 1) == req)
			break;
	}
	/* if the loop ran out, entry is the queue head itself here */
	if ((struct usb_request *)(entry + 1) != req) {
		local_irq_restore(flags);
		return -EINVAL;
	}

	done(ep, entry, -ECONNRESET);
	local_irq_restore(flags);
	return 0;
}

/*
 * arg0 is the controller object. It holds 7 endpoint objects of 0x68 bytes
 * from +0x4 and the struct usb_gadget at +0x300; the word at +0x41c is the
 * first argument of the ak_udc_* register helpers. Each endpoint object
 * starts with its usb_ep, has its request queue at +0x34 and its packet size
 * at +0x44.
 */
void udc_reinit(void *arg0)
{
	u8 *udc = arg0;
	struct usb_gadget *gadget = (struct usb_gadget *)(udc + 0x300);
	int i;

	INIT_LIST_HEAD(&gadget->ep_list);
	INIT_LIST_HEAD(&gadget->ep0->ep_list);
	*(u32 *)(udc + 0x2f4) = 0;

	for (i = 0; i < 7; i++) {
		u8 *base = udc + 4 + i * 0x68;
		struct usb_ep *ep = (struct usb_ep *)base;

		if (i != 0)
			list_add_tail(&ep->ep_list, &gadget->ep_list);

		*(u32 *)(base + 0x30) = 0;
		*(u32 *)(base + 0x58) = 0;
		ep->maxpacket = *(u32 *)(base + 0x44);
		usb_ep_set_maxpacket_limit(ep, *(u32 *)(base + 0x44));
		INIT_LIST_HEAD((struct list_head *)(base + 0x34));

		if (i != 0) {
			ak_udc_set_index(*(void ***)(udc + 0x41c), i);
			ak_udc_reset_fifo_addr_and_size(*(void **)(udc + 0x41c));
		}
	}
}

/*
 * The endpoint object begins with a struct usb_ep. Past it, +0x30 is tested
 * like a descriptor pointer, +0x58 is a stopped flag, bit 0 of +0x5c selects
 * TX (IN) and +0x5d is the endpoint number. The controller object is
 * g_data_0000; +0x41c is the handle the register helpers take.
 */
int akudc_ep_set_halt(struct usb_ep *ep, int value)
{
	u8 *p = (u8 *)ep;
	unsigned long flags;

	/* Vendor bug: ep->name is read before the NULL check below. */
	pr_debug("%s: %s value %d\n", __func__, ep->name, value);

	if (ep == NULL || (*(void **)(p + 0x30) == NULL && p[0x5d] != 0)) {
		pr_debug("%s: invalid ep\n", __func__);
		return -EINVAL;
	}

	local_irq_save(flags);
	if (p[0x5d] == 0) {
		/* On endpoint 0 only setting the halt does anything. */
		if (value == 0)
			goto out;
		ak_udc_set_index(*(void **)(akudc.bytes + 0x41c), 0);
		ak_udc_ep0_set_rx_data_end_with_sendstall(
			*(void **)(akudc.bytes + 0x41c));
	} else if (p[0x5c] & 1) {
		ak_udc_set_index(*(void **)(akudc.bytes + 0x41c), p[0x5d]);
		if (value != 0) {
			ak_udc_epx_tx_send_stall(
				*(void **)(akudc.bytes + 0x41c));
		} else {
			ak_udc_epx_tx_clear_send_stall(
				*(void **)(akudc.bytes + 0x41c));
			ak_udc_epx_tx_clear_stall_sent(
				*(void **)(akudc.bytes + 0x41c));
			ak_udc_epx_tx_clear_data_toggle(
				*(void **)(akudc.bytes + 0x41c));
		}
	} else {
		ak_udc_set_index(*(void **)(akudc.bytes + 0x41c), p[0x5d]);
		if (value != 0) {
			ak_udc_epx_rx_send_stall(
				*(void **)(akudc.bytes + 0x41c));
		} else {
			ak_udc_epx_rx_clear_send_stall(
				*(void **)(akudc.bytes + 0x41c));
			ak_udc_epx_rx_clear_stall_sent(
				*(void **)(akudc.bytes + 0x41c));
			ak_udc_epx_rx_clear_data_toggle(
				*(void **)(akudc.bytes + 0x41c));
		}
	}

	if (p[0x5d] != 0)
		*(u32 *)(p + 0x58) = (value != 0);
out:
	local_irq_restore(flags);
	return 0;
}

/*
 * queue is the list_head 8 bytes in front of the struct usb_request. The
 * controller object is at ep + 0x40; +0x2f4 in it is ep0state and +0x41c
 * the handle the register helpers take. Returns nonzero when this was the
 * last packet.
 */
int write_ep0_fifo(struct usb_ep *ep, struct list_head *queue)
{
	u8 *udc = *(u8 **)((u8 *)ep + 0x40);
	struct usb_request *req = (struct usb_request *)((u8 *)queue + 8);
	unsigned int total, count;
	int is_last;

	total = req->length - req->actual;
	count = ep->maxpacket;
	if (total > count) {
		is_last = 0;
	} else {
		if (total < count)
			is_last = 1;
		else
			is_last = !req->zero;
		count = total;
	}

	pr_debug("%s: req(%p), is_last(%d), count(%d), total(%d), actual(%d), length(%d)\n",
		 __func__, queue, is_last, count, total, req->actual,
		 req->length);

	ak_udc_set_index(*(void **)(udc + 0x41c), 0);

	if (count == 0) {
		pr_debug("%s: count == 0\n", __func__);
		ak_udc_ep0_set_tx_data_end(*(void **)(udc + 0x41c));
		*(u32 *)(udc + 0x2f4) = 0;
		done(ep, queue, 0);
		return 1;
	}

	ak_udc_write_fifo(*(void **)(udc + 0x41c), 0,
			  (u8 *)req->buf + req->actual, count);
	if (is_last) {
		ak_udc_ep0_set_tx_data_end(*(void **)(udc + 0x41c));
		req->actual += count;
		*(u32 *)(udc + 0x2f4) = 0;
		done(ep, queue, 0);
	} else {
		ak_udc_ep0_set_txpktrdy(*(void **)(udc + 0x41c));
		req->actual += count;
	}
	*(u32 *)((u8 *)ep + 0x48) = is_last;
	return is_last;
}

/*
 * queue is the list_head 8 bytes in front of the struct usb_request. The
 * controller object is at ep + 0x40; +0x2f4 in it is ep0state and +0x41c
 * the handle the register helpers take. Returns nonzero when this was the
 * last packet. The byte count comes from the request and the packet size,
 * not from the controller's receive count.
 */
int read_ep0_fifo(struct usb_ep *ep, struct list_head *queue)
{
	u8 *udc = *(u8 **)((u8 *)ep + 0x40);
	struct usb_request *req = (struct usb_request *)((u8 *)queue + 8);
	unsigned int total, count;
	int is_last;

	total = req->length - req->actual;
	count = ep->maxpacket;
	if (total > count) {
		is_last = 0;
	} else {
		if (total < count)
			is_last = 1;
		else
			is_last = !req->zero;
		count = total;
	}

	pr_debug("%s: is_last(%d), count(%d), total(%d), actual(%d), length(%d)\n",
		 __func__, is_last, count, total, req->actual, req->length);

	ak_udc_set_index(*(void **)(udc + 0x41c), 0);

	if (count == 0) {
		pr_debug("%s:  count == 0 \n", __func__);
		ak_udc_ep0_set_rx_data_end(*(void **)(udc + 0x41c));
		*(u32 *)(udc + 0x2f4) = 0;
		done(ep, queue, 0);
		return 1;
	}

	ak_udc_read_fifo(*(void **)(udc + 0x41c), 0,
			 (u8 *)req->buf + req->actual, count, count);
	if (is_last) {
		ak_udc_ep0_set_rx_data_end(*(void **)(udc + 0x41c));
		req->actual += count;
		*(u32 *)(udc + 0x2f4) = 0;
		done(ep, queue, 0);
	} else {
		ak_udc_ep0_clear_rxpktrdy(*(void **)(udc + 0x41c));
		req->actual += count;
	}
	*(u32 *)((u8 *)ep + 0x48) = is_last;
	return is_last;
}

/*
 * Moves one packet for the first request queued on a non-zero endpoint.
 * The list at ep + 0x34 holds the list_heads that sit 8 bytes in front of
 * each struct usb_request. At ep + 0x40 is the controller object (+0x41c in
 * it is the handle the register helpers take); bit 0 of ep + 0x5c selects
 * TX (IN), bit 1 selects the iso setup, and ep + 0x5d is the endpoint number.
 * The two directions log as write_epx_fifo and read_epx_fifo.
 */
void handle_ep_work(struct usb_ep *ep)
{
	u8 *p = (u8 *)ep;
	struct list_head *head = (struct list_head *)(p + 0x34);
	struct list_head *queue = head->next;
	struct usb_request *req;
	u8 *udc;

	if (queue == head || queue == NULL) {
		pr_debug("%s: something happend\n", __func__);
		return;
	}
	req = (struct usb_request *)((u8 *)queue + 8);

	if (p[0x5c] & 1) {
		unsigned int total, count;
		int is_last;

		udc = *(u8 **)(p + 0x40);
		total = req->length - req->actual;
		count = ep->maxpacket;
		if (total < count) {
			count = total;
			is_last = 1;
		} else if (total == count) {
			is_last = !req->zero;
		} else {
			is_last = 0;
		}

		pr_debug("%s: %s: length(%d), actual(%d), total(%d), count(%d), is_last(%d), done(%d)\n",
			 "write_epx_fifo", ep->name, req->length, req->actual,
			 total, count, is_last, *(u32 *)(p + 0x48));

		ak_udc_set_index(*(void **)(udc + 0x41c), p[0x5d]);

		if (count == 0) {
			pr_debug("%s: count == 0\n", "write_epx_fifo");
			ak_udc_epx_set_txpktrdy(*(void **)(udc + 0x41c));
			done(ep, queue, 0);
			return;
		}

		ak_udc_write_fifo(*(void **)(udc + 0x41c), p[0x5d],
				  (u8 *)req->buf + req->actual, count);
		ak_udc_epx_set_txpktrdy(*(void **)(udc + 0x41c));
		if (p[0x5c] & 2) {
			ak_udc_epx_tx_set_dir(*(void **)(udc + 0x41c), 0);
			ak_udc_epx_tx_set_iso(*(void **)(udc + 0x41c));
		}
		req->actual += count;
		if (is_last)
			done(ep, queue, 0);
	} else {
		unsigned int length, actual, bufferspace, count;
		u16 csr;

		udc = *(u8 **)(p + 0x40);
		length = req->length;
		actual = req->actual;

		ak_udc_set_index(*(void **)(udc + 0x41c), p[0x5d]);
		csr = ak_udc_get_rxcsr(*(void **)(udc + 0x41c));

		if (!ak_udc_epx_rx_is_rxpdtrdy(csr)) {
			pr_debug("%s: %s: no rxpktrdy\n", "read_epx_fifo",
				 ep->name);
			return;
		}
		if (ak_udc_epx_rx_is_fifofull(csr))
			pr_debug("%s: %s fifo full!\n", "read_epx_fifo",
				 ep->name);
		if (ak_udc_epx_rx_is_overrun(csr)) {
			pr_debug("%s: %s overrun!\n", "read_epx_fifo",
				 ep->name);
			ak_udc_epx_rx_clear_overrun(*(void **)(udc + 0x41c));
		}

		bufferspace = length - actual;
		count = ak_udc_epx_get_count(*(void **)(udc + 0x41c));
		if (count == 0) {
			pr_debug("%s: USB_CTRL_2(0x%x), USB_EP_COUNT(%d), bufferspace(%d)\n",
				 "read_epx_fifo", csr, 0, bufferspace);
		} else {
			if (count >= ep->maxpacket)
				count = ep->maxpacket;
			if (count > bufferspace) {
				printk(KERN_ERR "%s: %s buffer overflow\n",
				       "read_epx_fifo", ep->name);
				req->status = -EOVERFLOW;
				count = bufferspace;
			}
			pr_debug("%s: USB_CTRL_2(0x%x), USB_EP_COUNT(%d), bufferspace(%d)\n",
				 "read_epx_fifo", csr, count, bufferspace);
			ak_udc_read_fifo(*(void **)(udc + 0x41c), p[0x5d],
					 (u8 *)req->buf + req->actual, count,
					 count);
		}

		ak_udc_epx_rx_clear_rxpdtrdy(*(void **)(udc + 0x41c));
		req->actual += count;
		if (bufferspace == count || count < ep->maxpacket)
			done(ep, queue, 0);
	}
}

/*
 * queue is the list_head 8 bytes in front of the struct usb_request. In the
 * endpoint object, +0x30 is tested like a descriptor pointer, +0x34 is the
 * request list, +0x40 the controller object, +0x58 a stopped flag, bit 0 of
 * +0x5c selects TX (IN) and +0x5d is the endpoint number. In the controller
 * object, word 0 is the gadget driver, +0x2f4 ep0state, +0x300 the struct
 * usb_gadget and +0x41c the handle the register helpers take.
 */
int akudc_ep_queue(struct usb_ep *ep, struct usb_request *req, gfp_t gfp_flags)
{
	struct list_head *queue = (struct list_head *)((u8 *)req - 8);
	u8 *p = (u8 *)ep;
	u8 *udc;
	unsigned long flags;

	if (ep == NULL)
		return -EINVAL;
	if (*(void **)(p + 0x30) == NULL && p[0x5d] != 0)
		return -ESHUTDOWN;

	udc = *(u8 **)(p + 0x40);
	if (udc == NULL || *(void **)udc == NULL ||
	    ((struct usb_gadget *)(udc + 0x300))->speed == USB_SPEED_UNKNOWN) {
		printk(KERN_ERR "invalid device\n");
		return -EINVAL;
	}

	local_irq_save(flags);

	if (req == NULL || req->complete == NULL || req->buf == NULL ||
	    !list_empty(queue)) {
		printk(KERN_ERR "%s invalid request\n", ep->name);
		local_irq_restore(flags);
		return -EINVAL;
	}

	req->status = -EINPROGRESS;
	req->actual = 0;

	pr_debug("%s: %s length %d req %p %s\n", __func__, ep->name,
		 req->length, queue, *(u32 *)(p + 0x58) ? "stop" : "");

	if (!list_empty((struct list_head *)(p + 0x34)) ||
	    *(u32 *)(p + 0x58) != 0) {
		list_add_tail(queue, (struct list_head *)(p + 0x34));
	} else if (p[0x5d] == 0) {
		u16 csr;

		ak_udc_set_index(*(void **)(udc + 0x41c), 0);
		pr_debug("%s: ep0state %d\n", __func__,
			 *(int *)(udc + 0x2f4));
		csr = ak_udc_get_txcsr(*(void **)(udc + 0x41c));

		switch (*(int *)(udc + 0x2f4)) {
		case 1:
			if (ak_udc_ep0_is_tx_transmitted(csr) &&
			    write_ep0_fifo(ep, queue)) {
				*(int *)(udc + 0x2f4) = 0;
				goto out;
			}
			break;
		case 2:
			if (req->length == 0 ||
			    (ak_udc_ep0_is_rx_received(csr) &&
			     read_ep0_fifo(ep, queue))) {
				*(int *)(udc + 0x2f4) = 0;
				goto out;
			}
			break;
		case 0:
			local_irq_restore(flags);
			return req->length ? -EL2HLT : 0;
		default:
			local_irq_restore(flags);
			return -EL2HLT;
		}

		if (queue != NULL)
			list_add_tail(queue, (struct list_head *)(p + 0x34));
	} else {
		u16 txcsr, rxcsr;

		list_add_tail(queue, (struct list_head *)(p + 0x34));
		ak_udc_set_index(*(void **)(udc + 0x41c), p[0x5d]);
		txcsr = ak_udc_get_txcsr(*(void **)(udc + 0x41c));
		rxcsr = ak_udc_get_rxcsr(*(void **)(udc + 0x41c));

		if (((p[0x5c] & 1) && ak_udc_epx_is_tx_transmitted(txcsr)) ||
		    (!(p[0x5c] & 1) && ak_udc_epx_rx_is_rxpdtrdy(rxcsr)))
			handle_ep_work(ep);
	}

out:
	local_irq_restore(flags);
	return 0;
}

void akudc_ep_free_request(void *arg0, void *req)
{
	struct list_head *head = (struct list_head *)((u8 *)req - 8);

	pr_debug("%s: %s\n", __func__, *(const char **)((u8 *)arg0 + 4));
	/* The block header is the two self-pointers written by
	 * akudc_ep_alloc_request(); the binary tests the first one. This is
	 * the WARN_ON() of ak_usb_slave.c line 985, written out as the call it
	 * expands to. */
	if (head->next != head)
		warn_slowpath_null(akudc_ep_free_request_file, 0x3d9);
	kfree(head);
}

void *akudc_ep_alloc_request(void *arg0, gfp_t flags)
{
	struct list_head *head;

	pr_debug("%s: %s\n", __func__, *(const char **)((u8 *)arg0 + 4));
	if ((flags & 1) == 0)
		head = kmem_cache_alloc(kmalloc_caches[6], flags | __GFP_ZERO);
	else
		head = __kmalloc(0x40, flags | 0x8000);
	if (head == NULL)
		return NULL;
	/* Both words point at the block itself: INIT_LIST_HEAD(). The caller
	 * gets the block 8 bytes in. */
	INIT_LIST_HEAD(head);
	return (u8 *)head + 8;
}

/*
 * Offsets in the driver's endpoint object, which starts with the usb_ep:
 * bit 0 of the byte at +0x5c selects the TX interrupt, the byte at +0x5d is
 * the endpoint number. The word at controller + 0x41c is the first argument
 * of the ak_udc_* register helpers.
 */
static inline void ep_irq_disable(struct usb_ep *ep)
{
	u8 *base = (u8 *)ep;

	pr_debug("%s: %s\n", __func__, ep->name);
	if (base[0x5c] & 1)
		ak_udc_disable_epx_tx_interrupt(
			*(void ***)(akudc.bytes + 0x41c), base[0x5d]);
	else
		ak_udc_disable_epx_rx_interrupt(
			*(void ***)(akudc.bytes + 0x41c), base[0x5d]);
}

int akudc_ep_disable(struct usb_ep *ep)
{
	struct list_head *queue;
	unsigned long flags;

	if (ep == NULL || ep->desc == NULL) {
		printk(KERN_ERR "%s not enabled\n", ep ? ep->name : NULL);
		return -EINVAL;
	}

	pr_debug("%s: %s\n", __func__, ep->name);

	local_irq_save(flags);

	/* note that ep->desc, tested above, is not cleared here */
	*(u32 *)((u8 *)ep + 0x30) = 0;
	*(u32 *)((u8 *)ep + 0x58) = 1;

	queue = (struct list_head *)((u8 *)ep + 0x34);
	while (!list_empty(queue))
		done(ep, queue->next, -ESHUTDOWN);

	ep_irq_disable(ep);

	local_irq_restore(flags);
	return 0;
}

/*
 * Endpoint object (struct usb_ep first): +0x30 descriptor, +0x40 controller,
 * +0x44 hardware maxpacket limit, +0x58 cleared here, +0x5c bit 0 is_in and
 * bit 1 is_iso, +0x5d endpoint number, +0x60 FIFO start, +0x64 FIFO size.
 * Controller: word 0 bound driver, endpoint array at +4 with stride 0x68,
 * struct usb_gadget at +0x300, hardware handle at +0x41c.
 */
int akudc_ep_enable(struct usb_ep *_ep,
		    const struct usb_endpoint_descriptor *desc)
{
	u8 *ep = (u8 *)_ep;
	u8 *udc;
	unsigned long flags;
	int maxpacket;
	int type;
	int is_in;
	int is_iso;

	if (!_ep || !desc ||
	    *(const struct usb_endpoint_descriptor **)(ep + 0x30) ||
	    !ep[0x5d] ||
	    desc->bDescriptorType != USB_DT_ENDPOINT ||
	    (maxpacket = usb_endpoint_maxp(desc)) == 0 ||
	    maxpacket > *(int *)(ep + 0x44)) {
		pr_debug("%s: bad ep or descriptor\n", __func__);
		pr_debug("%s: %p, %p, %p, %p\n", __func__, _ep, ep, desc,
			 *(const struct usb_endpoint_descriptor **)(ep + 0x30));
		return -EINVAL;
	}

	udc = *(u8 **)(ep + 0x40);
	if (*(void **)udc == NULL ||
	    ((struct usb_gadget *)(udc + 0x300))->speed == USB_SPEED_UNKNOWN) {
		pr_debug("%s: bad udc state\n\n", __func__);
		return -ESHUTDOWN;
	}

	/*
	 * Suspected vendor bug: every error return below this point leaves
	 * interrupts disabled. Only the success path restores them.
	 */
	local_irq_save(flags);

	type = usb_endpoint_type(desc);
	switch (type) {
	case USB_ENDPOINT_XFER_CONTROL:
		pr_debug("%s: only one control endpoint\n\n", __func__);
		return -EINVAL;
	case USB_ENDPOINT_XFER_INT:
		/* Only logged; the endpoint is still enabled. */
		if (maxpacket > 0x1200)
			pr_debug("%s: maxpacket too large\n", __func__);
		break;
	case USB_ENDPOINT_XFER_BULK:
		switch (maxpacket) {
		case 8:
		case 16:
		case 32:
		case 64:
		case 512:
			break;
		default:
			pr_debug("%s: bad maxpacket %d\n\n", __func__,
				 maxpacket);
			return -EINVAL;
		}
		_ep->maxpacket = maxpacket & 0x7ff;
		break;
	}

	is_in = usb_endpoint_dir_in(desc);
	is_iso = type == USB_ENDPOINT_XFER_ISOC;
	ep[0x5c] = (ep[0x5c] & 0xfc) | is_in | (is_iso << 1);
	*(u32 *)(ep + 0x58) = 0;
	*(const struct usb_endpoint_descriptor **)(ep + 0x30) = desc;

	pr_debug("%s: %s maxpacket %d, bEndpointAddress 0x%x, is_in %d, is_iso %d\n",
		 __func__, _ep->name, maxpacket, desc->bEndpointAddress,
		 is_in, is_iso);

	/* FIFO allocation: an inlined akudc_ep_alloc_fifo() and its caller */
	if (maxpacket < 8 || maxpacket > 4096 || !is_power_of_2(maxpacket)) {
		pr_debug("%s: alloc fifo %d failed!\n", __func__, maxpacket);
	} else {
		unsigned int size = maxpacket;
		int fifo_start = 0x40;
		int tries;
		int i;

		/* move past every enabled endpoint whose FIFO overlaps */
		for (tries = 0; tries < 6; tries++) {
			for (i = 1; i < 7; i++) {
				u8 *other = udc + 4 + i * 0x68;

				if (((struct usb_ep *)other)->enabled &&
				    (u32)*(int *)(other + 0x60) <
						fifo_start + size &&
				    fifo_start < *(int *)(other + 0x60) +
						*(int *)(other + 0x64)) {
					fifo_start = *(int *)(other + 0x60) +
						     *(int *)(other + 0x64);
					break;
				}
			}
			if (i == 7) {
				/* no room: any negative value, no message */
				if (fifo_start + size >= 0x1240)
					fifo_start = -1;
				break;
			}
		}

		/* a failed allocation does not fail the enable */
		if (fifo_start >= 0) {
			int is_out = !(ep[0x5c] & 1);

			*(int *)(ep + 0x60) = fifo_start;
			*(int *)(ep + 0x64) = maxpacket;
			ak_udc_set_index(*(void ***)(udc + 0x41c), ep[0x5d]);
			ak_udc_set_fifo_addr_and_size(*(void ***)(udc + 0x41c),
						      is_out,
						      (u16)*(int *)(ep + 0x60),
						      maxpacket);
			pr_debug("%s: ep%d fifo_start %d fifo_size %d\n",
				 "akudc_ep_alloc_fifo", ep[0x5d],
				 *(int *)(ep + 0x60), *(int *)(ep + 0x64));
			pr_debug("%s: USB_FIFOADDR_CFG 0x%x USB_FIFOSIZE_CFG 0x%x\n",
				 "akudc_ep_alloc_fifo",
				 ak_udc_get_fifo_addr(*(void ***)(udc + 0x41c)),
				 ak_udc_get_fifo_size(*(void ***)(udc + 0x41c)));
		}
	}

	if (ep[0x5d] >= 7) {
		printk(KERN_ERR "invalid ep");
		return -EINVAL;
	}

	ak_udc_set_index(*(void ***)(udc + 0x41c), ep[0x5d]);
	if (ep[0x5c] & 1) {
		ak_udc_epx_flush_tx_fifo(*(void ***)(udc + 0x41c));
		ak_udc_epx_tx_clear_data_toggle(*(void ***)(udc + 0x41c));
		ak_udc_epx_tx_set_dir(*(int **)(udc + 0x41c), 0);
		if (ep[0x5c] & 2)
			ak_udc_epx_tx_set_iso(*(void ***)(udc + 0x41c));
		else
			ak_udc_epx_tx_set_bulk_or_interrupt(*(void ***)(udc + 0x41c));
		ak_udc_epx_tx_set_max_packetsize(*(void ***)(udc + 0x41c),
						 maxpacket);
	} else {
		ak_udc_epx_tx_clear_data_toggle(*(void ***)(udc + 0x41c));
		ak_udc_epx_tx_set_dir(*(int **)(udc + 0x41c), 1);
		ak_udc_epx_rx_set_max_packetsize(*(void ***)(udc + 0x41c),
						 maxpacket);
		ak_udc_epx_rx_clear_rxpdtrdy(*(void ***)(udc + 0x41c));
		ak_udc_epx_flush_rx_fifo(*(void ***)(udc + 0x41c));
		ak_udc_epx_rx_clear_data_toggle(*(void ***)(udc + 0x41c));
		if (ep[0x5c] & 2)
			ak_udc_epx_rx_set_iso(*(void ***)(udc + 0x41c));
		else
			ak_udc_epx_rx_set_bulk_or_interrupt(*(void ***)(udc + 0x41c));
	}

	/* inlined ep_irq_enable(): uses the global controller, not ep's */
	pr_debug("%s: %s\n", "ep_irq_enable", _ep->name);
	if (ep[0x5c] & 1)
		ak_udc_enable_epx_tx_interrupt(*(void ***)(akudc.bytes + 0x41c),
					       ep[0x5d]);
	else
		ak_udc_enable_epx_rx_interrupt(*(void ***)(akudc.bytes + 0x41c),
					       ep[0x5d]);

	local_irq_restore(flags);
	return 0;
}

/* The binary returns single_open()'s r0 unchanged, so the result is returned. */
int ion_info_open(struct inode *inode, struct file *file)
{
	return single_open(file, proc_usb_show, NULL);
}

/* The role is bits 13:12 of the word at 0xf0008000 + 0x58. */
int proc_usb_show(struct seq_file *m, void *v)
{
	const char *role;

	if (((*(volatile u32 *)(0xf0008000 + 0x58)) >> 12 & 3) == 1)
		role = "host";
	else
		role = "unknown";
	if (((*(volatile u32 *)(0xf0008000 + 0x58)) >> 12 & 3) == 3)
		role = "slave";

	seq_printf(m, "usb_role: %s\n", role);
	return 0;
}

/*
 * The binary has one function here, with handle_ep0(), handle_ep() and
 * akudc_udc_handle_ep0_idle() inlined into it: those are the names their log
 * messages pass. akudc_get_status() logs nothing, so its name and its being a
 * separate function are assumptions.
 *
 * Controller object (udc, the dev_id):
 *   +0x000  bound struct usb_gadget_driver
 *   +0x004  7 endpoint objects of 0x68 bytes
 *   +0x2f0  u8, the USB address
 *   +0x2f2  u16, the device status word returned by GET_STATUS
 *   +0x2f4  ep0state: 0 idle, 1 IN data, 2 OUT data, 3 end of transfer,
 *           4 stall
 *   +0x2f8  flag byte: bit 0 standard request, bit 1 configuration or
 *           interface change, bit 3 high speed (the bits' names are not known)
 *   +0x300  struct usb_gadget
 *   +0x41c  handle the register helpers take
 *
 * Endpoint object, starting with its struct usb_ep:
 *   +0x34 request list, +0x40 controller object, +0x48 "done" flag in the log,
 *   +0x5c bit 0 selects TX (IN), +0x5d endpoint number.
 * A request is passed around as its list node, 8 bytes in front of the
 * struct usb_request.
 */
/* Answers a standard GET_STATUS. Returns 0 if the reply was sent. */
static inline int akudc_get_status(u8 *udc, struct usb_ctrlrequest *ctrl)
{
	u16 status = 0;
	u8 ep_num = ctrl->wIndex & 0x7f;
	u16 is_in = ctrl->wIndex & USB_DIR_IN;

	switch (ctrl->bRequestType & USB_RECIP_MASK) {
	case USB_RECIP_INTERFACE:
		break;
	case USB_RECIP_DEVICE:
		status = *(u16 *)(udc + 0x2f2);
		break;
	case USB_RECIP_ENDPOINT:
		if (ep_num > 6 || ctrl->wLength > 2)
			return 1;
		if (ep_num == 0) {
			ak_udc_set_index(*(void **)(udc + 0x41c), ep_num);
			/* the helper returns 1 while SendStall is clear */
			status = !ak_udc_ep0_is_stall_transmitted(
				ak_udc_get_txcsr(*(void **)(udc + 0x41c)));
		} else {
			ak_udc_set_index(*(void **)(udc + 0x41c), ep_num);
			if (is_in)
				status = ak_udc_epx_tx_is_send_stall(
					ak_udc_get_txcsr(
						*(void **)(udc + 0x41c)));
			else
				status = ak_udc_epx_rx_is_send_stall(
					ak_udc_get_rxcsr(
						*(void **)(udc + 0x41c)));
		}
		status = status ? 1 : 0;
		break;
	default:
		return 1;
	}

	ak_udc_set_index(*(void **)(udc + 0x41c), 0);
	ak_udc_write_fifo(*(void **)(udc + 0x41c), 0, (u8 *)&status, 2);
	ak_udc_ep0_set_tx_data_end(*(void **)(udc + 0x41c));
	*(u32 *)(udc + 0x2f4) = 3;
	return 0;
}

/* Reads a SETUP packet, handles some requests and passes the rest on. */
static inline void akudc_udc_handle_ep0_idle(u8 *udc)
{
	struct usb_gadget_driver *driver;
	struct usb_ctrlrequest ctrl;
	unsigned int count, len;
	int handled = 0;
	int timeout;
	int ret;
	u8 addr;

	count = ak_udc_epx_get_count(*(void **)(udc + 0x41c));
	len = count > 8 ? 8 : count;
	ak_udc_read_fifo(*(void **)(udc + 0x41c), 0, (u8 *)&ctrl, len, len);
	if (len != 8) {
		pr_debug("%s: setup begin: fifo READ ERROR wanted %d bytes got %d. Stalling out...\n",
			 __func__, 8, len);
		ak_udc_ep0_send_stall(*(void **)(udc + 0x41c));
		return;
	}

	pr_debug("%s: bRequestType 0x%x bRequest 0x%x wValue 0x%x wIndex 0x%x wLength %d\n",
		 __func__, ctrl.bRequestType, ctrl.bRequest, ctrl.wValue,
		 ctrl.wIndex, ctrl.wLength);

	udc[0x2f8] &= ~1;
	if ((ctrl.bRequestType & USB_TYPE_MASK) == USB_TYPE_STANDARD)
		udc[0x2f8] |= 1;
	udc[0x2f8] &= ~2;

	switch (ctrl.bRequest) {
	case USB_REQ_SET_CONFIGURATION:
		if (ctrl.bRequestType == USB_RECIP_DEVICE) {
			udc[0x2f8] |= 2;
			ak_udc_ep0_set_rx_data_end(*(void **)(udc + 0x41c));
		}
		break;
	case USB_REQ_SET_INTERFACE:
		if (ctrl.bRequestType == USB_RECIP_INTERFACE) {
			udc[0x2f8] |= 2;
			ak_udc_ep0_set_rx_data_end(*(void **)(udc + 0x41c));
		}
		break;
	case USB_REQ_SET_ADDRESS:
		if (ctrl.bRequestType != USB_RECIP_DEVICE)
			break;
		addr = ctrl.wValue & 0x7f;
		ak_udc_ep0_set_rx_data_end(*(void **)(udc + 0x41c));
		/* a timeout is not reported */
		timeout = 20000;
		while (!ak_udc_is_ep0_interrupt_active(
				*(void **)(udc + 0x41c)) && timeout != 0)
			timeout--;
		ak_udc_set_function_addr(*(void **)(udc + 0x41c), addr);
		udc[0x2f0] = addr;
		return;
	case USB_REQ_GET_STATUS:
		ak_udc_ep0_clear_rxpktrdy(*(void **)(udc + 0x41c));
		if ((udc[0x2f8] & 1) && akudc_get_status(udc, &ctrl) == 0)
			return;
		break;
	case USB_REQ_CLEAR_FEATURE:
		ak_udc_ep0_clear_rxpktrdy(*(void **)(udc + 0x41c));
		if (ctrl.bRequestType != USB_RECIP_ENDPOINT)
			break;
		if (ctrl.wValue != USB_ENDPOINT_HALT || ctrl.wLength != 0)
			break;
		/* Vendor bug: the endpoint number from the host is not
		 * checked against the 7 endpoints, here and below. */
		akudc_ep_set_halt((struct usb_ep *)(udc + 4 +
				  (ctrl.wIndex & 0x7f) * 0x68), 0);
		ak_udc_set_index(*(void **)(udc + 0x41c), 0);
		ak_udc_ep0_set_rx_data_end(*(void **)(udc + 0x41c));
		/* setup() is still called, but its error is ignored */
		handled = 1;
		break;
	case USB_REQ_SET_FEATURE:
		ak_udc_ep0_clear_rxpktrdy(*(void **)(udc + 0x41c));
		if (ctrl.bRequestType != USB_RECIP_ENDPOINT)
			break;
		if (ctrl.wValue != USB_ENDPOINT_HALT || ctrl.wLength != 0)
			break;
		akudc_ep_set_halt((struct usb_ep *)(udc + 4 +
				  (ctrl.wIndex & 0x7f) * 0x68), 1);
		ak_udc_set_index(*(void **)(udc + 0x41c), 0);
		ak_udc_ep0_set_rx_data_end(*(void **)(udc + 0x41c));
		return;
	default:
		ak_udc_ep0_clear_rxpktrdy(*(void **)(udc + 0x41c));
		break;
	}

	if (ctrl.bRequestType & USB_DIR_IN)
		*(u32 *)(udc + 0x2f4) = 1;
	else if ((ctrl.bRequestType == USB_RECIP_INTERFACE &&
		  ctrl.bRequest == USB_REQ_SET_INTERFACE) ||
		 (ctrl.bRequestType == USB_RECIP_ENDPOINT &&
		  ctrl.bRequest == USB_REQ_CLEAR_FEATURE &&
		  ctrl.wValue == USB_ENDPOINT_HALT))
		*(u32 *)(udc + 0x2f4) = 0;
	else
		*(u32 *)(udc + 0x2f4) = 2;

	driver = *(struct usb_gadget_driver **)udc;
	if (driver == NULL) {
		printk(KERN_ERR "%s: udc->driver is NULL\n", __func__);
		return;
	}

	ret = driver->setup((struct usb_gadget *)(udc + 0x300), &ctrl);
	if (ret >= 0 || handled)
		return;

	if (udc[0x2f8] & 2) {
		pr_debug("%s: config change %02x fail %d?\n", __func__,
			 ctrl.bRequest, ret);
		return;
	}
	if (ret == -EOPNOTSUPP)
		pr_debug("%s: Operation not supported\n", __func__);
	else
		pr_debug("%s: udc->driver->setup failed. (%d)\n", __func__,
			 ret);
	ak_udc_ep0_set_rx_data_end_with_sendstall(*(void **)(udc + 0x41c));
	*(u32 *)(udc + 0x2f4) = 0;
}

static inline void handle_ep0(u8 *udc)
{
	struct usb_ep *ep = (struct usb_ep *)(udc + 4);
	struct list_head *head = (struct list_head *)((u8 *)ep + 0x34);
	struct list_head *req;
	int setup_end = 0;
	u16 csr;

	req = list_empty(head) ? NULL : head->next;

	ak_udc_set_index(*(void **)(udc + 0x41c), 0);
	csr = ak_udc_get_txcsr(*(void **)(udc + 0x41c));
	pr_debug("%s: csr(0x%x)\n", __func__, csr);

	if (ak_udc_ep0_is_data_end(csr))
		pr_debug("%s: data end\n", __func__);

	if (ak_udc_ep0_is_setup_end(csr)) {
		pr_debug("%s: A control transaction ends before the DataEnd bit has been set\n",
			 __func__);
		ak_udc_ep0_clear_setup_end(*(void **)(udc + 0x41c));
		*(u32 *)(udc + 0x2f4) = 0;
		setup_end = 1;
	}

	if (ak_udc_ep0_is_stall_sent(csr)) {
		ak_udc_ep0_clear_stall_sent(*(void **)(udc + 0x41c));
		*(u32 *)(udc + 0x2f4) = 0;
	}

	switch (*(u32 *)(udc + 0x2f4)) {
	case 0:
		if (csr & 1)
			akudc_udc_handle_ep0_idle(udc);
		break;
	case 1:
		pr_debug("%s: EP0_IN_DATA_PHASE\n", __func__);
		if (ak_udc_ep0_is_tx_transmitted(csr) && !setup_end &&
		    req != NULL)
			write_ep0_fifo(ep, req);
		break;
	case 2:
		pr_debug("%s: EP0_OUT_DATA_PHASE\n", __func__);
		if (ak_udc_ep0_is_rx_received(csr) && req != NULL)
			read_ep0_fifo(ep, req);
		break;
	case 3:
		pr_debug("%s: EP0_END_XFER\n", __func__);
		*(u32 *)(udc + 0x2f4) = 0;
		break;
	case 4:
		pr_debug("%s: EP0_STALL\n", __func__);
		*(u32 *)(udc + 0x2f4) = 0;
		break;
	}
}

static inline void handle_ep(struct usb_ep *ep)
{
	u8 *p = (u8 *)ep;
	u8 *udc = *(u8 **)(p + 0x40);
	struct list_head *head = (struct list_head *)(p + 0x34);
	struct list_head *req = head->next;
	u16 csr;

	if (req == head) {
		pr_debug("%s: %s: no req waiting\n", __func__, ep->name);
		req = NULL;
	}

	if (p[0x5c] & 1) {
		ak_udc_set_index(*(void **)(udc + 0x41c), p[0x5d]);
		csr = ak_udc_get_txcsr(*(void **)(udc + 0x41c));
		pr_debug("%s: %s in csr(0x%x), req(0x%p), done(%d)\n",
			 __func__, ep->name, csr, req, *(u32 *)(p + 0x48));

		if (ak_udc_epx_tx_is_underrun(csr)) {
			pr_debug("%s: clear underrun\n", __func__);
			ak_udc_epx_tx_clear_underrun(*(void **)(udc + 0x41c));
		}
		if (ak_udc_epx_tx_is_stall_sent(csr)) {
			pr_debug("%s: clear sentstall\n", __func__);
			ak_udc_epx_tx_clear_stall_sent(
				*(void **)(udc + 0x41c));
			return;
		}
		if (req == NULL)
			return;

		if (*(u32 *)(p + 0x48) != 0) {
			done(ep, req, 0);
			req = head->next;
			if (req == head)
				return;
			pr_debug("%s: do next req %p\n", __func__, req);
			if (ak_udc_epx_is_tx_transmitted(csr))
				handle_ep_work(ep);
		} else if (ak_udc_epx_is_tx_transmitted(csr)) {
			handle_ep_work(ep);
		}
	} else {
		ak_udc_set_index(*(void **)(udc + 0x41c), p[0x5d]);
		csr = ak_udc_get_rxcsr(*(void **)(udc + 0x41c));
		pr_debug("%s: %s out csr(0x%x), req(%px)\n", __func__,
			 ep->name, csr, req);

		/* unlike the TX side, this does not return */
		if (ak_udc_epx_rx_is_stall_sent(csr)) {
			pr_debug("%s: clear sentstall\n", __func__);
			ak_udc_epx_rx_clear_stall_sent(
				*(void **)(udc + 0x41c));
		}
		if (req != NULL && ak_udc_epx_rx_is_rxpdtrdy(csr))
			handle_ep_work(ep);
	}
}

irqreturn_t udc_irqhandler(int irq, void *dev_id)
{
	u8 *udc = dev_id;
	struct usb_gadget *gadget = (struct usb_gadget *)(udc + 0x300);
	u32 status_int;
	short status_1, status_2;
	int i;

	status_int = ak_udc_get_common_intr(*(void **)(udc + 0x41c));

	if (ak_udc_is_reset_intr(status_int)) {
		pr_debug("%s: RESET, status_int(0x%x)\n", __func__, status_int);

		ak_udc_set_function_addr(*(void **)(udc + 0x41c), 0);
		ak_udc_enable_common_intr_without_sof(*(void **)(udc + 0x41c));
		ak_udc_disable_all_tx_interrupt(*(void **)(udc + 0x41c));
		ak_udc_enable_ep0_interrupt(*(void **)(udc + 0x41c));
		ak_udc_disable_all_rx_interrupt(*(void **)(udc + 0x41c));

		if (ak_udc_is_high_speed(*(void **)(udc + 0x41c))) {
			ak_udc_enable_suspenddm_and_high_speed(
				*(void **)(udc + 0x41c));
			gadget->speed = USB_SPEED_HIGH;
			udc[0x2f8] |= 8;
		} else {
			ak_udc_reset_power(*(void **)(udc + 0x41c));
			gadget->speed = USB_SPEED_FULL;
			udc[0x2f8] &= ~8;
		}

		/* results unused; presumably the reads clear the status */
		ak_udc_get_common_intr(*(void **)(udc + 0x41c));
		ak_udc_get_tx_intr(*(void **)(udc + 0x41c));
		ak_udc_get_rx_intr(*(void **)(udc + 0x41c));

		*(u32 *)(udc + 0x2f4) = 0;
		for (i = 0; i < 7; i++) {
			u8 *ep = udc + 4 + i * 0x68;
			struct list_head *head = (struct list_head *)(ep + 0x34);

			while (!list_empty(head))
				done((struct usb_ep *)ep, head->next,
				     -ECONNRESET);
		}
		return IRQ_HANDLED;
	}

	if (ak_udc_is_resume_intr(status_int)) {
		pr_debug("%s: RESUME, status_int(0x%x)\n", __func__,
			 status_int);
		return IRQ_HANDLED;
	}

	if (ak_udc_is_suspend_intr(status_int)) {
		pr_debug("%s: SUSPEND, status_int(0x%x)\n", __func__,
			 status_int);
		return IRQ_HANDLED;
	}

	status_1 = ak_udc_get_tx_intr(*(void **)(udc + 0x41c));
	status_2 = ak_udc_get_rx_intr(*(void **)(udc + 0x41c));
	pr_debug("%s: status_int 0x%x status_1 0x%x status_2 0x%x\n", __func__,
		 status_int, status_1, status_2);

	if (status_1 & 1)
		handle_ep0(udc);

	for (i = 1; i < 7; i++) {
		if (((status_2 >> i) | (status_1 >> i)) & 1)
			handle_ep((struct usb_ep *)(udc + 4 + i * 0x68));
	}

	return IRQ_HANDLED;
}

/* Delay hook: akudc_udc_probe() takes its address. */
void akudc_udelay(unsigned int us)
{
	udelay(us);
}

void akudc_pr_err(const char *fmt, ...)
{
	va_list args;

	va_start(args, fmt);
	vprintk_emit(0, 3, NULL, 0, fmt, args);
	va_end(args);
}

/*
 * Offsets into the controller object g_data_0000: +0x2ec the clock, +0x41c
 * the hardware handle. The register is the word at 0xf0008000 + 0x58.
 */
void usbcontroller_enable(int arg0)
{
	u8 *udc = akudc.bytes;

	if (arg0 == 0) {
		clk_disable_unprepare(*(struct clk **)(udc + 0x2ec));
		*(volatile u32 *)(0xf0008000 + 0x58) =
			(*(volatile u32 *)(0xf0008000 + 0x58) & ~0x7) | 0x1;
		ak_udc_reset_power(*(void ***)(udc + 0x41c));
		return;
	}

	/* the result is ignored */
	clk_prepare_enable(*(struct clk **)(udc + 0x2ec));
	*(volatile u32 *)(0xf0008000 + 0x58) =
		(*(volatile u32 *)(0xf0008000 + 0x58) & ~0x7) | 0xe;
	*(volatile u32 *)(0xf0008000 + 0x58) =
		(*(volatile u32 *)(0xf0008000 + 0x58) & ~0x3fc0) | 0x35c0;

	if (full_speed == 0)
		ak_udc_enable_suspenddm_and_high_speed(*(void ***)(udc + 0x41c));
	else
		ak_udc_enable_suspenddm(*(void ***)(udc + 0x41c));

	ak_udc_disable_all_rx_interrupt(*(void ***)(udc + 0x41c));
	ak_udc_disable_all_tx_interrupt(*(void ***)(udc + 0x41c));
	ak_udc_enable_ep0_interrupt(*(void ***)(udc + 0x41c));
}

/*
 * arg0 is the flag word. The stock callers pass &g_bss_0008, so the store
 * below and the test of g_bss_0008 read the same word. The test therefore
 * never fails for those callers, and the enable call depends only on
 * usb_controller_on. The binary does exactly this; kept as is.
 */
void set_condition(u32 *arg0)
{
	*arg0 = 1;
	if (akudc_condition != 1)
		return;
	if (usb_controller_on == 0) {
		usb_controller_on = 1;
		usbcontroller_enable(1);
		return;
	}
}

/*
 * arg0 is unused. driver is the gadget driver being bound: word +0x10 is its
 * setup callback, word +4 its speed, word +0xc its unbind callback, and the
 * string pointer at +0x24 is its name. Offsets into the controller object
 * g_data_0000: word 0 holds the bound driver, +0x2e4 the IRQ, +0x37c the
 * driver name pointer.
 */
int akudc_start(void *arg0, void *driver)
{
	u8 *udc = akudc.bytes;

	printk(KERN_INFO "akudc start() '%s'\n", *(char **)((u8 *)driver + 0x24));
	if (*(void **)((u8 *)driver + 0x10) == NULL ||
	    *(unsigned int *)((u8 *)driver + 4) < 2) {
		printk(KERN_ERR "invalid driver: setup %p speed %d\n",
		       *(void **)((u8 *)driver + 0x10),
		       *(int *)((u8 *)driver + 4));
		return -EINVAL;
	}
	if (*(void **)((u8 *)driver + 0xc) == NULL) {
		printk(KERN_ERR "invalid driver: no unbind method\n");
		return -EINVAL;
	}

	*(void **)udc = driver;
	*(void **)(udc + 0x37c) = (u8 *)driver + 0x24;
	disable_irq(*(unsigned int *)(udc + 0x2e4));
	set_condition(&akudc_condition);
	enable_irq(*(unsigned int *)(udc + 0x2e4));
	printk(KERN_INFO "binding gadget driver '%s'\n",
	       *(char **)((u8 *)driver + 0x24));
	return 0;
}

/*
 * Mirror of set_condition(). The stock callers pass &g_bss_0008, so the
 * store below and the test of g_bss_0008 read the same word; the test
 * never fails for them. Kept as in the binary.
 */
void clear_condition(u32 *arg0)
{
	*arg0 = 0;
	if (akudc_condition != 0)
		return;
	if (usb_controller_on == 1) {
		usb_controller_on = 0;
		usbcontroller_enable(0);
		return;
	}
}

/*
 * Stops the gadget driver held in the controller object g_data_0000 (see
 * akudc_start()). The driver's unbind word (+0xc) must be set.
 */
int akudc_stop(void)
{
	u8 *udc = akudc.bytes;
	void *driver = *(void **)udc;

	if (driver == NULL)
		return -EINVAL;
	if (*(void **)((u8 *)driver + 0xc) == NULL)
		return -EINVAL;

	printk(KERN_INFO "akudc_stop() '%s'\n", *(char **)((u8 *)driver + 0x24));
	*(void **)(udc + 0x37c) = NULL;
	*(void **)udc = NULL;
	disable_irq(*(unsigned int *)(udc + 0x2e4));
	clear_condition(&akudc_condition);
	enable_irq(*(unsigned int *)(udc + 0x2e4));
	pr_debug("%s: unbound from '%s'\n\n", __func__,
		 *(char **)((u8 *)driver + 0x24));
	udc_reinit(udc);
	return 0;
}

/* arg0 is unused. The callback returns 0 in both branches. */
int akudc_pullup(void *arg0, int arg1)
{
	if (arg1 == 0)
		clear_condition(&akudc_condition);
	else
		set_condition(&akudc_condition);
	return 0;
}

u32 ak_udc_if_version(void)
{
	return 0x10000;
}

void ak_udc_set_index(void **arg0, u8 arg1)
{
	u8 *base = *(u8 **)arg0;

	*(u8 *)(base + 0xe) = arg1;
}

void ak_udc_set_function_addr(void **arg0, u8 arg1)
{
	u8 *base = *(u8 **)arg0;

	*(u8 *)base = arg1;
}

/*
 * Reads one byte from the address stored in *arg0 (ldr r3, [r0];
 * ldrb r0, [r3]). The name suggests a function address, but the binary
 * only loads a byte, so the code is kept as-is.
 */
u8 ak_udc_get_function_addr(u32 *arg0)
{
	return *(u8 *)(unsigned long)*arg0;
}

/*
 * Clears bit (arg1 & 0xff) in the 16-bit register at offset 6.
 * The stock code uses a register-specified shift (1 << n), which yields 0 for
 * n >= 32 on ARM. C leaves that case undefined; callers pass endpoint numbers
 * below 16, where it does not matter.
 */
void ak_udc_disable_epx_tx_interrupt(void **arg0, u32 arg1)
{
	u8 *base = *(u8 **)arg0;
	u16 *reg = (u16 *)(base + 6);

	*reg = *reg & ~(u16)(1U << (arg1 & 0xff));
}

/*
 * Sets bit (arg1 & 0xff) in the 16-bit register at offset 6.
 * Register-specified shift as in the stock code: see the note in
 * ak_udc_disable_epx_tx_interrupt() for counts >= 32.
 */
void ak_udc_enable_epx_tx_interrupt(void **arg0, u32 arg1)
{
	u8 *base = *(u8 **)arg0;
	u16 *reg = (u16 *)(base + 6);

	*reg = (u16)(*reg | (1U << (arg1 & 0xff)));
}

/*
 * Sets bit (arg1 & 0xff) in the 16-bit register at offset 8.
 * Register-specified shift as in the stock code: see the note in
 * ak_udc_disable_epx_tx_interrupt() for counts >= 32.
 */
void ak_udc_enable_epx_rx_interrupt(void **arg0, u32 arg1)
{
	u8 *base = *(u8 **)arg0;
	u16 *reg = (u16 *)(base + 8);

	*reg = (u16)(*reg | (1U << (arg1 & 0xff)));
}

/*
 * Clears bit (arg1 & 0xff) in the 16-bit register at offset 8.
 * Register-specified shift as in the stock code: see the note in
 * ak_udc_disable_epx_tx_interrupt() for counts >= 32.
 */
void ak_udc_disable_epx_rx_interrupt(void **arg0, u32 arg1)
{
	u8 *base = *(u8 **)arg0;
	u16 *reg = (u16 *)(base + 8);

	*reg = *reg & ~(u16)(1U << (arg1 & 0xff));
}

/* Writes 0 to the 16-bit register at offset 8, clearing all RX interrupt bits. */
void ak_udc_disable_all_rx_interrupt(void **arg0)
{
	u8 *base = *(u8 **)arg0;
	u16 *reg = (u16 *)(base + 8);

	*reg = 0;
}

/* Writes 0 to the 16-bit register at offset 6, clearing all TX interrupt bits. */
void ak_udc_disable_all_tx_interrupt(void **arg0)
{
	u8 *base = *(u8 **)arg0;
	u16 *reg = (u16 *)(base + 6);

	*reg = 0;
}

void ak_udc_enable_ep0_interrupt(void **arg0)
{
	ak_udc_enable_epx_tx_interrupt(arg0, 0);
}

/* Writes 0x21 to the byte at offset 1. */
void ak_udc_enable_suspenddm_and_high_speed(void **arg0)
{
	u8 *base = *(u8 **)arg0;

	base[1] = 0x21;
}

/* Writes 1 to the byte at offset 1. */
void ak_udc_enable_suspenddm(void **arg0)
{
	u8 *base = *(u8 **)arg0;

	base[1] = 1;
}

/* Writes 0 to the byte at offset 1. */
void ak_udc_reset_power(void **arg0)
{
	u8 *base = *(u8 **)arg0;

	base[1] = 0;
}

/* Writes 0x40 to the byte at offset 0x12. */
void ak_udc_ep0_clear_rxpktrdy(void **arg0)
{
	u8 *base = *(u8 **)arg0;

	base[0x12] = 0x40;
}

/* Writes 10 to the byte at offset 0x12. */
void ak_udc_ep0_set_tx_data_end(void **arg0)
{
	u8 *base = *(u8 **)arg0;

	base[0x12] = 10;
}

/* Writes 2 to the byte at offset 0x12. */
void ak_udc_ep0_set_txpktrdy(void **arg0)
{
	u8 *base = *(u8 **)arg0;

	base[0x12] = 2;
}

/* Writes 0x48 to the byte at offset 0x12. */
void ak_udc_ep0_set_rx_data_end(void **arg0)
{
	u8 *base = *(u8 **)arg0;

	base[0x12] = 0x48;
}

/* arg0 points to a structure whose first word is the base of the
 * controller registers; EP0 CSR0 is the byte at register offset 0x12.
 * Writes 0x68 (no read-modify-write). */
void ak_udc_ep0_set_rx_data_end_with_sendstall(void *arg0)
{
	void *regs = *(void **)arg0;

	*((u8 *)regs + 0x12) = 0x68;
}

unsigned int ak_udc_ep0_is_tx_transmitted(unsigned int csr)
{
	return ((csr >> 1) ^ 1) & 1;
}

unsigned int ak_udc_ep0_is_rx_received(unsigned int csr)
{
	return csr & 1;
}

/* arg0 points to a structure whose first word is the base of the
 * controller registers; EP0 CSR0 is the byte at register offset 0x12. */
void ak_udc_ep0_send_stall(void *arg0)
{
	void *regs = *(void **)arg0;

	*((u8 *)regs + 0x12) |= 0x20;
}

unsigned int ak_udc_ep0_is_stall_transmitted(unsigned int csr)
{
	return ((csr >> 5) ^ 1) & 1;
}

unsigned int ak_udc_ep0_is_stall_sent(unsigned int csr)
{
	return csr & 4;
}

/* arg0 points to a structure whose first word is the base of the
 * controller registers; EP0 CSR0 is the byte at register offset 0x12. */
void ak_udc_ep0_clear_stall_sent(void *arg0)
{
	void *regs = *(void **)arg0;

	*((u8 *)regs + 0x12) &= 0xfb;
}

unsigned int ak_udc_ep0_is_data_end(unsigned int csr)
{
	return csr & 8;
}

unsigned int ak_udc_ep0_is_setup_end(unsigned int csr)
{
	return csr & 0x10;
}

/* arg0 points to a structure whose first word is the base of the
 * controller registers; EP0 CSR0 is the byte at register offset 0x12.
 * Writes 0x80 (no read-modify-write). */
void ak_udc_ep0_clear_setup_end(void *arg0)
{
	void *regs = *(void **)arg0;

	*((u8 *)regs + 0x12) = 0x80;
}

/* arg0 points to a structure whose first word is the base of the
 * controller registers; EP x TX CSR is the byte at register offset 0x12.
 * Writes 1 (TXPKTRDY, no read-modify-write). */
void ak_udc_epx_set_txpktrdy(void *arg0)
{
	void *regs = *(void **)arg0;

	*((u8 *)regs + 0x12) = 1;
}

unsigned int ak_udc_epx_is_tx_transmitted(unsigned int arg0)
{
	return (arg0 ^ 1) & 1;
}

/* arg0 points to a structure whose first word is the base of the
 * controller registers; TX CSR is the byte at register offset 0x12.
 * Writes 0x08 (flush FIFO) twice, as the binary does. */
void ak_udc_epx_flush_tx_fifo(void *arg0)
{
	void *regs = *(void **)arg0;

	*((u8 *)regs + 0x12) = 0x08;
	*((u8 *)regs + 0x12) = 0x08;
}

/* arg0 points to a structure whose first word is the base of the
 * controller registers; EP x TX CSR is the byte at register offset 0x12.
 * Writes 0x40 (clear data toggle, no read-modify-write). */
void ak_udc_epx_tx_clear_data_toggle(void *arg0)
{
	void *regs = *(void **)arg0;

	*((u8 *)regs + 0x12) = 0x40;
}

void ak_udc_epx_tx_set_dir(int *arg0, int arg1)
{
	u8 *reg = (u8 *)(*arg0 + 0x13);
	u8 bits = (arg1 == 0) ? 0x20 : 0;

	*reg = bits | (*reg & 0xdf);
}

/* arg0 points to a structure whose first word is the base of the
 * controller registers; EP x TX CSR2 is the byte at register offset 0x13. */
void ak_udc_epx_tx_set_iso(void *arg0)
{
	void *regs = *(void **)arg0;

	*((u8 *)regs + 0x13) |= 0x40;
}

/* arg0 points to a structure whose first word is the base of the
 * controller registers; EP x TX CSR2 is the byte at register offset 0x13. */
void ak_udc_epx_tx_set_bulk_or_interrupt(void *arg0)
{
	void *regs = *(void **)arg0;

	*((u8 *)regs + 0x13) &= 0xbf;
}

/* arg0 points to a structure whose first word is the base of the
 * controller registers; EP x TX max packet size is the halfword at
 * register offset 0x10. */
void ak_udc_epx_tx_set_max_packetsize(void *arg0, u16 max_packetsize)
{
	void *regs = *(void **)arg0;

	*(u16 *)((u8 *)regs + 0x10) = max_packetsize;
}

/* arg0 points to a structure whose first word is the base of the
 * controller registers; EP x RX max packet size is the halfword at
 * register offset 0x14. */
void ak_udc_epx_rx_set_max_packetsize(void *arg0, u16 max_packetsize)
{
	void *regs = *(void **)arg0;

	*(u16 *)((u8 *)regs + 0x14) = max_packetsize;
}

/* arg0 points to a structure whose first word is the base of the
 * controller registers; RX CSR is the byte at register offset 0x16.
 * Writes 0x10 (flush FIFO) twice, as the binary does. */
void ak_udc_epx_flush_rx_fifo(void *arg0)
{
	void *regs = *(void **)arg0;

	*((u8 *)regs + 0x16) = 0x10;
	*((u8 *)regs + 0x16) = 0x10;
}

/* arg0 points to a structure whose first word is the base of the
 * controller registers; writes 0x80 (whole byte, not read-modify-write)
 * to register offset 0x16. */
void ak_udc_epx_rx_clear_data_toggle(void *arg0)
{
	void *regs = *(void **)arg0;

	*((u8 *)regs + 0x16) = 0x80;
}

/* arg0 points to a structure whose first word is the base of the
 * controller registers; sets bit 0x40 in the byte at register offset 0x17. */
void ak_udc_epx_rx_set_iso(void *arg0)
{
	void *regs = *(void **)arg0;

	*((u8 *)regs + 0x17) |= 0x40;
}

/* arg0 points to a structure whose first word is the base of the
 * controller registers; clears bit 0x40 in the byte at register offset 0x17. */
void ak_udc_epx_rx_set_bulk_or_interrupt(void *arg0)
{
	void *regs = *(void **)arg0;

	*((u8 *)regs + 0x17) &= 0xbf;
}

/* arg0 points to a structure whose first word is the base of the
 * controller registers; clears bit 0x01 in the RX CSR byte at register offset 0x16. */
void ak_udc_epx_rx_clear_rxpdtrdy(void *arg0)
{
	void *regs = *(void **)arg0;

	*((u8 *)regs + 0x16) &= 0xfe;
}

unsigned int ak_udc_epx_rx_is_rxpdtrdy(unsigned int arg0)
{
	return arg0 & 1;
}

unsigned int ak_udc_epx_rx_is_fifofull(unsigned int arg0)
{
	return arg0 & 2;
}

unsigned int ak_udc_epx_rx_is_overrun(unsigned int arg0)
{
	return arg0 & 4;
}

/* arg0 points to a structure whose first word is the base of the
 * controller registers; clears bit 0x04 in the RX CSR byte at register offset 0x16. */
void ak_udc_epx_rx_clear_overrun(void *arg0)
{
	void *regs = *(void **)arg0;

	*((u8 *)regs + 0x16) &= 0xfb;
}

unsigned int ak_udc_epx_tx_is_underrun(unsigned int arg0)
{
	return arg0 & 4;
}

/* arg0 points to a structure whose first word is the base of the
 * controller registers; clears bit 0x04 in the TX CSR byte at register offset 0x12. */
void ak_udc_epx_tx_clear_underrun(void *arg0)
{
	void *regs = *(void **)arg0;

	*((u8 *)regs + 0x12) &= 0xfb;
}

/* arg0 points to a structure whose first word is the base of the
 * controller registers; power is the byte at register offset 1. */
u8 ak_udc_get_power(void *arg0)
{
	void *regs = *(void **)arg0;

	return *((u8 *)regs + 1);
}

/* arg0 points to a structure whose first word is the base of the
 * controller registers; frame number is the halfword at register offset 0xc. */
u16 ak_udc_get_frame_number(void *arg0)
{
	void *regs = *(void **)arg0;

	return *(u16 *)((u8 *)regs + 0xc);
}

/* The FIFO register of endpoint arg1 is at base + (arg1 + 8) * 4. The base
 * pointer is reloaded on every byte, as in the binary. */
void ak_udc_write_fifo(int *arg0, int arg1, const u8 *buf, int len)
{
	const u8 *end;

	if (len == 0)
		return;
	end = buf + len;
	do {
		*(u8 *)(*arg0 + (arg1 + 8) * 4) = *buf;
		buf++;
	} while (buf != end);
}

/* Loops arg4 times over the FIFO register of endpoint arg1 (at base +
 * (arg1 + 8) * 4). Only the first arg3 iterations read the register and
 * store a byte into buf; later iterations do nothing. */
void ak_udc_read_fifo(int *arg0, int arg1, u8 *buf, unsigned int arg3,
		      unsigned int arg4)
{
	unsigned int i;

	if (arg4 == 0)
		return;
	i = 0;
	do {
		if (i < arg3) {
			*buf = *(u8 *)(*arg0 + (arg1 + 8) * 4);
			buf++;
		}
		i++;
	} while (arg4 != i);
}

/* arg0 points to a structure whose first word is the base of the
 * controller registers; RX CSR is the byte at register offset 0x16. */
u8 ak_udc_get_rxcsr(void *arg0)
{
	void *regs = *(void **)arg0;

	return *((u8 *)regs + 0x16);
}

/* arg0 points to a structure whose first word is the base of the
 * controller registers; TX CSR is the byte at register offset 0x12. */
u8 ak_udc_get_txcsr(void *arg0)
{
	void *regs = *(void **)arg0;

	return *((u8 *)regs + 0x12);
}

/* arg0 points to a structure whose first word is the base of the
 * controller registers; the count is the halfword at register offset 0x18. */
u16 ak_udc_epx_get_count(void *arg0)
{
	void *regs = *(void **)arg0;

	return *(u16 *)((u8 *)regs + 0x18);
}

/* arg0 points to a structure whose first word is the base of the
 * controller registers. Clears the halfword at register offset 0x62
 * and the word at register offset 0x64. Their meaning is not known
 * from the binary alone, so they are kept as offsets. */
void ak_udc_reset_fifo_addr_and_size(void *arg0)
{
	void *regs = *(void **)arg0;

	*(u16 *)((u8 *)regs + 0x62) = 0;
	*(u32 *)((u8 *)regs + 0x64) = 0;
}

/*
 * arg0 points to a structure whose first word is the base of the controller
 * registers. The FIFO size field is the bit length of arg3 (fls, which is 0
 * for 0), less 4. arg1 selects the packing: 0 writes the low halfword of the
 * size field and the word at 0x64 unshifted, otherwise the size goes in the
 * high byte and the address word is shifted up by 16. The stock code writes
 * these without read-modify-write.
 */
void ak_udc_set_fifo_addr_and_size(void **arg0, int arg1, u32 arg2, int arg3)
{
	u8 *regs = *(u8 **)arg0;
	u16 size = (u16)(fls(arg3) - 4);

	if (arg1 == 0) {
		*(u16 *)(regs + 0x62) = size;
		*(u32 *)(regs + 0x64) = arg2 >> 3;
	} else {
		*(u16 *)(regs + 0x62) = (u16)((size & 0xff) << 8);
		*(u32 *)(regs + 0x64) = (arg2 >> 3) << 16;
	}
}

/* Reads the 32-bit FIFO address field at *arg0 + 0x64. */
u32 ak_udc_get_fifo_addr(void **arg0)
{
	return *(u32 *)((u8 *)*arg0 + 0x64);
}

/* Reads the 16-bit FIFO size field at *arg0 + 0x62. */
u16 ak_udc_get_fifo_size(void **arg0)
{
	return *(u16 *)((u8 *)*arg0 + 0x62);
}

/* arg0 points to a structure whose first word is the base of the
 * controller registers; sets bit 0x10 in the TX CSR byte at register offset 0x12. */
void ak_udc_epx_tx_send_stall(void *arg0)
{
	void *regs = *(void **)arg0;

	*((u8 *)regs + 0x12) |= 0x10;
}

/* arg0 points to a structure whose first word is the base of the
 * controller registers; clears bit 0x10 in the TX CSR byte at register offset 0x12. */
void ak_udc_epx_tx_clear_send_stall(void *arg0)
{
	void *regs = *(void **)arg0;

	*((u8 *)regs + 0x12) &= 0xef;
}

/* Tests bit 4 of the value passed in. The caller passes the register byte. */
u32 ak_udc_epx_tx_is_send_stall(u32 arg0)
{
	return arg0 & 0x10;
}

/* arg0 points to a structure whose first word is the base of the
 * controller registers; clears bit 0x20 in the TX CSR byte at register offset 0x12. */
void ak_udc_epx_tx_clear_stall_sent(void *arg0)
{
	void *regs = *(void **)arg0;

	*((u8 *)regs + 0x12) &= 0xdf;
}

/* Tests bit 5 of the value passed in. */
u32 ak_udc_epx_tx_is_stall_sent(u32 arg0)
{
	return arg0 & 0x20;
}

/* arg0 points to a structure whose first word is the base of the
 * controller registers; sets bit 0x20 in the RX CSR byte at register offset 0x16. */
void ak_udc_epx_rx_send_stall(void *arg0)
{
	void *regs = *(void **)arg0;

	*((u8 *)regs + 0x16) |= 0x20;
}

/* Tests bit 5 of the value passed in. */
u32 ak_udc_epx_rx_is_send_stall(u32 arg0)
{
	return arg0 & 0x20;
}

/* arg0 points to a structure whose first word is the base of the
 * controller registers; RX CSR is the byte at register offset 0x16.
 * Clears bit 0x20 of RX CSR (the send-stall bit, per the function name). */
void ak_udc_epx_rx_clear_send_stall(void *arg0)
{
	void *regs = *(void **)arg0;

	*((u8 *)regs + 0x16) &= 0xdf;
}

/* arg0 points to a structure whose first word is the base of the
 * controller registers; RX CSR is the byte at register offset 0x16.
 * Clears bit 0x40 of RX CSR (the stall-sent bit, per the function name). */
void ak_udc_epx_rx_clear_stall_sent(void *arg0)
{
	void *regs = *(void **)arg0;

	*((u8 *)regs + 0x16) &= 0xbf;
}

/* Tests bit 6 of the value passed in. */
u32 ak_udc_epx_rx_is_stall_sent(u32 arg0)
{
	return arg0 & 0x40;
}

/* Returns bit 0 of the byte at *arg0 + 2. */
u8 ak_udc_is_ep0_interrupt_active(void **arg0)
{
	return *(u8 *)((u8 *)*arg0 + 2) & 1;
}

/* arg0 points to a structure whose first word is the base of the
 * controller registers; the byte at register offset 0x0b is the
 * interrupt-USB enable register. Writes 0xf7, which enables every
 * interrupt except SOF (bit 0x08), per the function name. */
void ak_udc_enable_common_intr_without_sof(void *arg0)
{
	void *regs = *(void **)arg0;

	*((u8 *)regs + 0x0b) = 0xf7;
}

/* Returns bit 4 of the byte at *arg0 + 1. */
u8 ak_udc_is_high_speed(void **arg0)
{
	return (*(u8 *)((u8 *)*arg0 + 1) >> 4) & 1;
}

/* arg0 points to a structure whose first word is the base of the
 * controller registers; the byte at register offset 0x01 is the power
 * register. Writes 0x21, which sets bits 0x01 and 0x20 (suspend-DM and
 * high-speed enable, per the function name). */
void ak_udc_enable_supenddm_and_high_speed(void *arg0)
{
	void *regs = *(void **)arg0;

	*((u8 *)regs + 0x01) = 0x21;
}

/* Reads the 8-bit common interrupt status at *arg0 + 10. */
u8 ak_udc_get_common_intr(void **arg0)
{
	return *(u8 *)((u8 *)*arg0 + 10);
}

/* Reads the 16-bit TX interrupt status at *arg0 + 2. */
u16 ak_udc_get_tx_intr(void **arg0)
{
	return *(u16 *)((u8 *)*arg0 + 2);
}

/* Returns the 16-bit interrupt register at offset 4 of the controller block. */
u16 ak_udc_get_rx_intr(void **arg0)
{
	u8 *base = *(u8 **)arg0;

	return *(u16 *)(base + 4);
}

u32 ak_udc_is_reset_intr(u32 arg0)
{
	return arg0 & 4;
}

u32 ak_udc_is_resume_intr(u32 arg0)
{
	return arg0 & 2;
}

u32 ak_udc_is_suspend_intr(u32 arg0)
{
	return arg0 & 1;
}

/*
 * Offsets into the controller object g_data_0000: +0x2e0 register base,
 * +0x2e4 IRQ, +0x2ec clock, +0x300 struct usb_gadget, +0x418 reset control,
 * +0x41c hardware handle, which points at the three words at +0x420
 * (registers, error printer, delay function).
 */
int __init akudc_udc_probe(struct platform_device *pdev)
{
	u8 *udc = akudc.bytes;
	struct usb_gadget *gadget = (struct usb_gadget *)(akudc.bytes + 0x300);
	struct device *dev;
	struct resource *res;
	void __iomem *regs;
	struct clk *clk;
	struct reset_control *rstc;
	int irq;
	int ret;

	/* stock: ak_mi_platform_device_get_num_resources() */
	if (pdev->num_resources < 2) {
		pr_debug("%s: invalid num_resources\n\n", __func__);
		return -ENODEV;
	}

	/* stock: ak_mi_platform_device_get_resource() returns pdev->resource */
	if (pdev->resource[0].flags != IORESOURCE_MEM ||
	    pdev->resource[1].flags != IORESOURCE_IRQ) {
		pr_debug("%s: invalid resource type\n\n", __func__);
		return -ENODEV;
	}

	res = platform_get_resource(pdev, IORESOURCE_MEM, 0);
	if (!res)
		return -ENXIO;

	if (!request_mem_region(res->start, resource_size(res), "ak-hsudc")) {
		pr_debug("%s: someone's using UDC memory\n\n", __func__);
		return -EBUSY;
	}

	regs = ioremap(res->start, resource_size(res));
	*(void __iomem **)(udc + 0x2e0) = regs;
	if (!regs) {
		ret = -ENOMEM;
		goto release;
	}

	dev = &pdev->dev;
	gadget->dev.parent = dev;

	clk = devm_clk_get(dev, NULL);
	*(struct clk **)(udc + 0x2ec) = clk;
	if (IS_ERR(clk)) {
		printk(KERN_ERR "clocks missing\n");
		ret = -ENODEV;
		goto unmap;
	}

	/* stock: ak_mi_platform_device_get_dev_of_node() */
	rstc = devm_reset_control_get(dev, pdev->dev.of_node->name);
	*(struct reset_control **)(udc + 0x418) = rstc;
	if (IS_ERR(rstc)) {
		printk(KERN_ERR "%s: No reset controller specified\n",
		       __func__);
		ret = PTR_ERR(*(struct reset_control **)(udc + 0x418));
		goto unmap;
	}

	*(void **)(udc + 0x41c) = udc + 0x420;
	*(void **)(udc + 0x420) = *(void **)(udc + 0x2e0);
	*(void **)(udc + 0x424) = akudc_pr_err;
	*(void **)(udc + 0x428) = akudc_udelay;

	/* inlined akudc_conctrol_reset(); failures are only reported */
	if (reset_control_assert(*(struct reset_control **)(udc + 0x418)))
		printk(KERN_ERR "%s: unable to reset_control_assert\n",
		       "akudc_conctrol_reset");
	udelay(1);
	if (reset_control_deassert(*(struct reset_control **)(udc + 0x418)))
		printk(KERN_ERR "%s: unable to reset_control_deassert\n",
		       "akudc_conctrol_reset");

	*(volatile u32 *)(0xf0008000 + 0x58) =
		*(volatile u32 *)(0xf0008000 + 0x58) & ~0xff;

	udc_reinit(udc);

	irq = platform_get_irq(pdev, 0);
	*(int *)(udc + 0x2e4) = irq;
	ret = devm_request_irq(dev, irq, udc_irqhandler, 0, "ak-hsudc", udc);
	if (ret < 0) {
		printk(KERN_ERR "request irq %d failed\n",
		       *(int *)(udc + 0x2e4));
		goto unregister;
	}

	platform_set_drvdata(pdev, udc);
	ret = usb_add_gadget_udc(dev, gadget);
	if (ret)
		goto unregister;

	akudc_proc_entry = proc_create("usb", 0, NULL, &akudc_proc_fops);
	return 0;

unregister:
	/*
	 * Suspected vendor bug: both paths here reach this with gadget->dev
	 * not registered (or already torn down by usb_add_gadget_udc()).
	 */
	device_unregister(&gadget->dev);
unmap:
	iounmap(*(void __iomem **)(udc + 0x2e0));
release:
	release_mem_region(res->start, resource_size(res));
	return ret;
}

/* The binary returns __platform_driver_probe()'s r0 unchanged, so the
 * result is returned. */
int __init init_module(void)
{
	printk(KERN_INFO "udc driver initialize, (c) 2013 Anyka\n");
	return __platform_driver_probe(&akudc_driver, akudc_udc_probe, THIS_MODULE);
}

/*
 * The controller is g_data_0000. Its first word is the gadget driver that
 * akudc_start() stored; the remove path refuses to run while it is set.
 * Offsets 0x2e0 (register base), 0x300 (struct usb_gadget) are kept as
 * offsets because no struct is defined for this object.
 */
int __exit akudc_udc_remove(struct platform_device *pdev)
{
	u8 *udc = dev_get_drvdata(&pdev->dev);
	struct resource *res;

	if (*(void **)udc != NULL)
		return -EBUSY;

	usb_del_gadget_udc((struct usb_gadget *)(udc + 0x300));
	clear_condition(&akudc_condition);
	iounmap(*(void __iomem **)(udc + 0x2e0));
	res = platform_get_resource(pdev, IORESOURCE_MEM, 0);
	__release_region(&iomem_resource, res->start,
			 (res->end + 1) - res->start);
	proc_remove(akudc_proc_entry);
	return 0;
}

void __exit cleanup_module(void)
{
	platform_driver_unregister(&akudc_driver);
}

/* The (void *) casts: the translations type unused callback arguments as
 * void * or leave them out, which the ARM calling convention allows. */
static const struct usb_ep_ops akudc_ep_ops = {
	.enable = akudc_ep_enable,
	.disable = akudc_ep_disable,
	.alloc_request = (void *)akudc_ep_alloc_request,
	.free_request = (void *)akudc_ep_free_request,
	.queue = akudc_ep_queue,
	.dequeue = akudc_ep_dequeue,
	.set_halt = akudc_ep_set_halt,
};

static const struct usb_gadget_ops akudc_gadget_ops = {
	.get_frame = (void *)akudc_get_frame,
	.wakeup = (void *)akudc_wakeup,
	.set_selfpowered = (void *)akudc_set_selfpowered,
	.vbus_session = (void *)akudc_vbus_session,
	.pullup = (void *)akudc_pullup,
	.udc_start = (void *)akudc_start,
	.udc_stop = (void *)akudc_stop,
};

union akudc_object akudc = { .s = {
	.ep = {
		{ .ep = { .name = "ep0", .ops = &akudc_ep_ops,
			  .caps = { .type_control = 1, .dir_in = 1, .dir_out = 1 } },
		  .udc = &akudc, .word_44 = 0x40 },
		{ .ep = { .name = "ep1", .ops = &akudc_ep_ops,
			  .caps = { .type_iso = 1, .type_bulk = 1, .type_int = 1,
				    .dir_in = 1, .dir_out = 1 } },
		  .udc = &akudc, .word_44 = 0x1200, .index = 1 },
		{ .ep = { .name = "ep2", .ops = &akudc_ep_ops,
			  .caps = { .type_iso = 1, .type_bulk = 1, .type_int = 1,
				    .dir_in = 1, .dir_out = 1 } },
		  .udc = &akudc, .word_44 = 0x1200, .index = 2 },
		{ .ep = { .name = "ep3", .ops = &akudc_ep_ops,
			  .caps = { .type_iso = 1, .type_bulk = 1, .type_int = 1,
				    .dir_in = 1, .dir_out = 1 } },
		  .udc = &akudc, .word_44 = 0x1200, .index = 3 },
		{ .ep = { .name = "ep4", .ops = &akudc_ep_ops,
			  .caps = { .type_iso = 1, .type_bulk = 1, .type_int = 1,
				    .dir_in = 1, .dir_out = 1 } },
		  .udc = &akudc, .word_44 = 0x1200, .index = 4 },
		{ .ep = { .name = "ep5", .ops = &akudc_ep_ops,
			  .caps = { .type_iso = 1, .type_bulk = 1, .type_int = 1,
				    .dir_in = 1, .dir_out = 1 } },
		  .udc = &akudc, .word_44 = 0x1200, .index = 5 },
		{ .ep = { .name = "ep6", .ops = &akudc_ep_ops,
			  .caps = { .type_iso = 1, .type_bulk = 1, .type_int = 1,
				    .dir_in = 1, .dir_out = 1 } },
		  .udc = &akudc, .word_44 = 0x1200, .index = 6 },
	},
	.gadget = {
		.ops = &akudc_gadget_ops,
		.ep0 = &akudc.s.ep[0].ep,
		.max_speed = USB_SPEED_HIGH,
		.name = "ak-hsudc",
		.dev = {
			.init_name = "gadget",
			.release = (void *)nop_release,
		},
	},
} };

const struct file_operations akudc_proc_fops = {
	.llseek = seq_lseek,
	.read = seq_read,
	.open = ion_info_open,
	/* ion_info_open() uses single_open(): vendor bug, kept */
	.release = seq_release,
};

static const struct of_device_id ak_udc_dt_ids_device_table[] = {
	{ .compatible = "anyka,ak37d-usb" },
	{ .compatible = "anyka,ak37e-usb" },
	{ .compatible = "anyka,ak39ev330-usb" },
	{ .compatible = "anyka,ak3918av100-usb" },
	{ .compatible = "anyka,ak3918av130-usb" },
	{ .compatible = "anyka,km01a-usb" },
	{ .compatible = "anyka,ak3918ev300l-usb" },
	{ }
};
MODULE_DEVICE_TABLE(of, ak_udc_dt_ids_device_table);

struct platform_driver akudc_driver = {
	.remove = akudc_udc_remove,
	.shutdown = (void *)akudc_udc_shutdown,
	.driver = {
		.name = "ak-hsudc",
		.of_match_table = ak_udc_dt_ids_device_table,
	},
};

module_param(full_speed, int, 0644);
MODULE_PARM_DESC(full_speed, "select full speed.(default:0|high speed)");

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Anyka Microelectronic");
MODULE_DESCRIPTION("Anyka UDC driver");
MODULE_VERSION("2.0.05");
MODULE_ALIAS("platform: usb-slave");
