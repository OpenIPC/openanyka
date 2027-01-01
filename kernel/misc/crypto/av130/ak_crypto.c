// SPDX-License-Identifier: GPL-2.0
/*
 * ak_crypto for the Anyka AK3918AV130, Linux 4.4.
 * Reconstructed from the machine code of the vendor's ak_crypto.ko, which is
 * published without its source.
 */
#include <crypto/aead.h>
#include <crypto/algapi.h>
#include <crypto/internal/aead.h>
#include <linux/bottom_half.h>
#include <linux/bug.h>
#include <linux/clk.h>
#include <linux/compiler.h>
#include <linux/completion.h>
#include <linux/crypto.h>
#include <linux/delay.h>
#include <linux/device.h>
#include <linux/dma-mapping.h>
#include <linux/err.h>
#include <linux/errno.h>
#include <linux/interrupt.h>
#include <linux/io.h>
#include <linux/irqflags.h>
#include <linux/kernel.h>
#include <linux/list.h>
#include <linux/module.h>
#include <linux/of.h>
#include <linux/platform_device.h>
#include <linux/printk.h>
#include <linux/reset.h>
#include <linux/scatterlist.h>
#include <linux/sched.h>
#include <linux/semaphore.h>
#include <linux/slab.h>
#include <linux/smp.h>
#include <linux/string.h>
#include <linux/types.h>
#include <linux/wait.h>
#include <linux/module.h>
#include <linux/moduleparam.h>

/* One algorithm ak_crypto_probe() registers: a cipher or an AEAD. */
struct ak_crypto_template {
	u32 blocksize;
	const char *name;
	const char *driver;
	u32 encrypt_mode;
	u32 decrypt_mode;
	u32 is_aead;
	struct ablkcipher_alg cipher;	/* +0x18 */
	u32 reserved;
	struct aead_alg aead;		/* +0x40 */
};

/* The stock .data object at offset 0, addressed by byte offset in the code. */
union ak_crypto_object {
	u8 bytes[0x14c0];
	struct {
		struct list_head algs;
		struct list_head devices;
		wait_queue_head_t wait_10;
		wait_queue_head_t wait_18;
		struct ak_crypto_template templates[15];
	} s;
};

_Static_assert(sizeof(struct ak_crypto_template) == 0x160, "template size");
_Static_assert(offsetof(struct ak_crypto_template, aead) == 0x40, "aead offset");
_Static_assert(offsetof(union ak_crypto_object, s.templates) == 0x20, "templates");
_Static_assert(sizeof(union ak_crypto_object) == 0x14c0, "object size");

extern union ak_crypto_object ak_crypto_data;

int debug_level;

extern struct platform_driver ak_crypto_driver;

int ak_cipher_cra_init(void *ctx);
void ak_cipher_cra_exit(void);
int ak_aead_init_tfm(struct crypto_aead *tfm);
void ak_aead_exit_tfm(void);
int ak_aes_setauthsize(void *ctx, unsigned int authsize);
int ak_aead_decrypt(struct aead_request *req);
void ak_crypto_unregister_algs(u8 *arg1);
int ak_crypto_remove(struct platform_device *pdev);
int ak_3des_setkey(u32 *ctx, const void *key, unsigned int keylen);
int ak_des_setkey(u32 *ctx, const void *key, unsigned int keylen);
int ak_aes_setkey(void *ctx, const void *key, unsigned int keylen);
int ak_aes_aead_setkey(void *ctx, const void *key, unsigned int keylen);
int ak_crypto_find_dev(int *slot);
int ak_skcipher_select_chn(u8 *arg1, unsigned int arg2, unsigned int flags);
int ak_crypto_probe(struct platform_device *pdev);
void ak_crypto_set_adata(u8 *arg1, int channel);
void hex_dump(void *arg1, unsigned int arg2);
static inline u32 ak_chan_bit(unsigned int n);
void ak_cipher_Interrupt_Mask(u8 *arg1, unsigned int channel, unsigned int arg3);
void ak_control_config(u8 *arg1, int channel);
void ak_cipher_dequeue_request(u8 *arg1, int channel);
int ak_cipher_decrypt(struct ablkcipher_request *req);
int ak_aead_encrypt(struct aead_request *req);
int ak_cipher_encrypt(struct ablkcipher_request *req);
void READ_TAG(void *arg1, int channel);
irqreturn_t ak_crypto_irq(int irq, void *dev_id);
int init_module(void);
void cleanup_module(void);

int ak_cipher_cra_init(void *ctx)
{
	*(u32 *)((u8 *)ctx + 0x20) = 0x30;
	return 0;
}

/* stock: the function is empty, it only returns. */
void ak_cipher_cra_exit(void)
{
}

int ak_aead_init_tfm(struct crypto_aead *tfm)
{
	u8 *ctx = (u8 *)tfm;
	int ret;

	ret = ak_crypto_find_dev((int *)(ctx + 0x60));
	*(int *)(ctx + 0x60) = ret;
	if (ret == 0)
		return -EBUSY; /* stock: -16 */
	*(u32 *)(ctx + 0x4) = 0x30;
	return 0;
}

/* stock: the function is empty, it only returns. */
void ak_aead_exit_tfm(void)
{
}

int ak_aes_setauthsize(void *ctx, unsigned int authsize)
{
	*(unsigned int *)((u8 *)ctx + 0x8c) = authsize;
	return 0;
}

int ak_aead_decrypt(struct aead_request *req)
{
	struct crypto_tfm *tfm = req->base.tfm;
	struct crypto_alg *alg = tfm->__crt_alg;
	int *slot = crypto_tfm_ctx(tfm);
	u32 *rctx = aead_request_ctx(req);
	unsigned long irq_flags;
	u8 *dd;
	int chn;
	int ret;

	/*
	 * alg + 0xe8 and + 0xec are the module's type words behind the
	 * registered alg. The message prints the word at 0xe8.
	 */
	if (debug_level > 0)
		printk(KERN_EMERG "crypto_driver: %s[%u] (%s:%u): [crypto_alg name:%s][enc_type:0x%08x]\n\n",
		       current->comm, current->pid, __func__, 2439,
		       alg->cra_name, *(u32 *)((u8 *)alg + 0xe8));

	if (!(*(u32 *)((u8 *)alg + 0xec) & 0x100)) {
		printk(KERN_ERR "fail! not FLAGS_DECRYPT \n");
		return -EINVAL;
	}
	*rctx = *(u32 *)((u8 *)alg + 0xec) | 0x100000;

	dd = (u8 *)*slot;
	if (!dd) {
		printk("warning!!\n");
		dd = (u8 *)ak_crypto_find_dev(slot);
		*slot = (int)dd;
		if (!dd) {
			printk("ak crypto: not found the crypto dev.\n");
			return -ENODEV;
		}
	}

	chn = ak_skcipher_select_chn(dd, req->cryptlen, *rctx);
	if (chn < 0) {
		printk(KERN_ERR "[%s line:%d] chn_num error\n", __func__, 2466);
		return -1;
	}

	*(u32 *)(dd + chn * 0x48 + 0x58) = req->cryptlen;

	if (chn > 0) {
		u32 count = req->cryptlen >> 12;
		void *desc;

		*(u32 *)(dd + chn * 0x48 + 0x44) = count ? count : 1;
		desc = dma_alloc_coherent(*(struct device **)(dd + 0x10),
					  *(u32 *)(dd + chn * 0x48 + 0x44) << 4,
					  (dma_addr_t *)(dd + chn * 0x48 + 0x40),
					  GFP_KERNEL);
		*(void **)(dd + chn * 0x48 + 0x3c) = desc;
		/* Suspected vendor bug: execution continues after a failure. */
		if (!desc)
			printk(KERN_ERR "[%s line:%d]dma_alloc_coherent error\n",
			       __func__, 2484);
	}

	*(u32 *)(dd + chn * 0x48 + 0x68) = 1;

	local_irq_save(irq_flags);
	ret = crypto_enqueue_request((struct crypto_queue *)(dd + chn * 0x48 + 0x6c),
				     &req->base);
	local_irq_restore(irq_flags);

	ak_cipher_dequeue_request(dd, chn);
	return ret;
}

/*
 * Module data at .data+0. It holds two list heads: the one at +0 is walked
 * here, the one at +8 by ak_crypto_find_dev.
 */
/*
 * Stock: no symbol and no log strings, so the name is neutral.
 * Unregisters and frees every entry on list A. An entry is the container of a
 * list_head at +0x200; it has a crypto_alg at +0, an aead_alg at +0xe0 and a
 * type word at +0x208. Both callers pass the device structure, which is unused.
 */
void ak_crypto_unregister_algs(u8 *arg1)
{
	struct list_head *head = (struct list_head *)ak_crypto_data.bytes;
	struct list_head *pos, *next;

	(void)arg1;

	list_for_each_safe(pos, next, head) {
		u8 *entry = (u8 *)pos - 0x200;

		if (*(u32 *)(entry + 0x208) & 0x60)
			crypto_unregister_alg(&((struct aead_alg *)(entry + 0xe0))->base);
		else
			crypto_unregister_alg((struct crypto_alg *)entry);
		list_del(pos);
		kfree(entry);
	}
}

int ak_crypto_remove(struct platform_device *pdev)
{
	u8 *dd = platform_get_drvdata(pdev);

	if (!dd)
		return -ENODEV;

	ak_crypto_unregister_algs(dd);
	list_del((struct list_head *)(dd + 0x24));
	clk_disable_unprepare(*(struct clk **)(dd + 0x14));
	devm_clk_put(&pdev->dev, *(struct clk **)(dd + 0x14));
	/*
	 * Suspected vendor bug: the probe maps this with devm_ioremap_resource(),
	 * so the devres release unmaps it a second time.
	 */
	iounmap(*(void __iomem **)(dd + 0x1c));
	kfree(dd);
	return 0;
}

int ak_3des_setkey(u32 *ctx, const void *key, unsigned int keylen)
{
	/* 16 or 24 bytes: keylen & ~8 == 16 */
	if ((keylen & ~8U) == 16) {
		memcpy(ctx + 0x11, key, keylen);
		ctx[0x19] = keylen;
		return 0;
	}
	ctx[0] |= CRYPTO_TFM_RES_BAD_KEY_LEN;
	return -EINVAL;
}

int ak_des_setkey(u32 *ctx, const void *key, unsigned int keylen)
{
	if (keylen == 8) {
		memcpy(ctx + 0x11, key, 8);
		ctx[0x19] = 8;
		return 0;
	}
	ctx[0] |= CRYPTO_TFM_RES_BAD_KEY_LEN;
	return -EINVAL;
}

int ak_aes_setkey(void *ctx, const void *key, unsigned int keylen)
{
	if ((keylen & ~8U) == 16 || keylen == 32) {
		memcpy((u8 *)ctx + 0x44, key, keylen);
		*(unsigned int *)((u8 *)ctx + 0x64) = keylen;
		return 0;
	}
	return -EINVAL;
}

int ak_aes_aead_setkey(void *ctx, const void *key, unsigned int keylen)
{
	if ((keylen & ~8U) == 16 || keylen == 32) {
		memcpy((u8 *)ctx + 0x64, key, keylen);
		*(unsigned int *)((u8 *)ctx + 0x84) = keylen;
		return 0;
	}
	return -EINVAL;
}

/*
 * Module data at .data+0. It holds two list heads: the one at +0 is walked by
 * FUN_00010320, the one at +8 by this function.
 */
/*
 * Stock: no symbol and no log strings, so the name is neutral.
 * Disables bottom halves (the stock binary takes no lock), then, if *slot is
 * still empty, stores the first entry of list B there. The entry is the
 * container of a list_head at +0x24 and is not unlinked here.
 * Suspected vendor bug: with no lock this is not safe on SMP.
 */
int ak_crypto_find_dev(int *slot)
{
	struct list_head *head = (struct list_head *)(ak_crypto_data.bytes + 8);
	struct list_head *first;
	int entry;

	local_bh_disable();
	entry = *slot;
	if (entry == 0) {
		first = head->next;
		if (first != head)
			entry = (int)((u8 *)first - 0x24);
		*slot = entry;
	}
	local_bh_enable();
	return entry;
}

/*
 * Stock: no symbol; the name is the one its log strings pass.
 * A channel is 0x48 bytes; the word at arg1 + 0x38 + n * 0x48 is -1 while
 * channel n is free. Without flag 0x100000 channel 0 is taken, otherwise the
 * first free one of channels 1 to 7. arg2 (the request length) is unused.
 */
int ak_skcipher_select_chn(u8 *arg1, unsigned int arg2, unsigned int flags)
{
	int ret;
	int i;

	(void)arg2;

	down((struct semaphore *)(arg1 + 0x2c));

	if (!(flags & 0x100000)) {
		if (*(int *)(arg1 + 0x38) == -1) {
			*(int *)(arg1 + 0x38) = 0;
			if (debug_level > 0)
				printk(KERN_EMERG "crypto_driver: %s[%u] (%s:%u): [success current select chn_num %d] [cpu:%d]\n",
				       current->comm, current->pid, __func__,
				       1683, 0, smp_processor_id());
			ret = 0;
			goto out;
		}

		printk(KERN_ERR "[%s line:%d ][warning current chn_num %d is selected] now wait_event [cpu:%d]\n",
		       __func__, 1659, 0, smp_processor_id());
		*(int *)(arg1 + 4) = 0;
		ret = wait_event_interruptible(ak_crypto_data.s.wait_10,
					       *(int *)(arg1 + 4) != 0);
		if (ret < 0) {
			printk(KERN_ERR "[%s line:%d ] wait_event_interruptible cpu error.....:%d \n",
			       __func__, 1665, ret);
			ret = -2;
			goto out;
		}
		/*
		 * Suspected vendor bug: 0 is returned even if channel 0 is
		 * still not free here.
		 */
		if (*(int *)(arg1 + 0x38) == -1) {
			*(int *)(arg1 + 0x38) = 0;
			printk(KERN_ERR "[%s line:%d ] [success current select chn_num %d] [cpu:%d]\n",
			       __func__, 1675, 0, smp_processor_id());
		}
		ret = 0;
		*(int *)(arg1 + 4) = 0;
		goto out;
	}

	for (;;) {
		for (i = 1; i != 8; i++)
			if (*(int *)(arg1 + i * 0x48 + 0x38) == -1)
				goto found;

		*(u32 *)(arg1 + 0xc) |= 4;
		if (debug_level > 0)
			printk(KERN_EMERG "crypto_driver: %s[%u] (%s:%u): warning wait_event\n",
			       current->comm, current->pid, __func__, 1702);
		ret = wait_event_interruptible(ak_crypto_data.s.wait_18,
					       *(int *)arg1 != 0);
		if (ret < 0) {
			printk(KERN_ERR "[%s line:%d ] wait_event_interruptible dma error.....:%d \n",
			       __func__, 1706, ret);
			ret = -2;
			goto out;
		}
		*(int *)arg1 = 0;
		*(u32 *)(arg1 + 0xc) &= ~4;
	}

found:
	*(int *)(arg1 + i * 0x48 + 0x38) = i;
	if (debug_level > 0)
		printk(KERN_EMERG "crypto_driver: %s[%u] (%s:%u):  [success current select chn_num %d] [cpu:%d]\n",
		       current->comm, current->pid, __func__, 1695, i,
		       smp_processor_id());
	*(u32 *)(arg1 + 0xc) &= ~4;
	ret = i;
out:
	up((struct semaphore *)(arg1 + 0x2c));
	return ret;
}

int ak_crypto_probe(struct platform_device *pdev)
{
	struct device *dev = &pdev->dev;
	/* stock: ak_mi_platform_device_get_dev_of_node() */
	struct device_node *np = pdev->dev.of_node;
	struct resource *res;
	struct reset_control *rst;
	struct crypto_alg *alg;
	u8 *dd;
	u8 *tmpl;
	int ret;
	int i;

	dev_err(dev, "enter ak_crypto_probe.\n");

	/* The stock size is in the 1024-byte slab; the exact value is unknown. */
	dd = kzalloc(0x280, GFP_KERNEL);
	if (!dd) {
		dev_err(dev, "unable to alloc data struct.\n");
		return 0; /* suspected vendor bug: reports success */
	}
	*(struct device **)(dd + 0x10) = dev;
	platform_set_drvdata(pdev, dd);

	res = platform_get_resource(pdev, IORESOURCE_MEM, 0);
	*(void __iomem **)(dd + 0x1c) = devm_ioremap_resource(dev, res);
	if (IS_ERR(*(void **)(dd + 0x1c))) {
		dev_err(dev, "Cannot map IO\n");
		ret = PTR_ERR(*(void **)(dd + 0x1c));
		goto err_free;
	}

	*(struct clk **)(dd + 0x14) = devm_clk_get(dev, NULL);
	if (IS_ERR(*(struct clk **)(dd + 0x14))) {
		dev_err(dev, "failed to find clock source\n");
		ret = PTR_ERR(*(struct clk **)(dd + 0x14));
		goto err_free;
	}

	ret = clk_prepare_enable(*(struct clk **)(dd + 0x14));
	if (ret) {
		dev_err(dev, "failed to enable clock source.\n");
		goto err_free;
	}

	/*
	 * Suspected vendor bug: the reset and alloc error paths up to the
	 * platform_get_irq() call leave the clock enabled.
	 */
	rst = devm_reset_control_get(dev, np->name);
	*(struct reset_control **)(dd + 0x18) = rst;
	if (IS_ERR(rst)) {
		dev_err(dev, "No reset controller specified\n");
		ret = PTR_ERR(*(struct reset_control **)(dd + 0x18));
		goto err_free;
	}
	if (rst) {
		ret = reset_control_assert(rst);
		if (ret) {
			dev_err(dev, "unable to reset_control_assert\n");
			goto err_free;
		}
		udelay(1);
		ret = reset_control_deassert(*(struct reset_control **)(dd + 0x18));
		if (ret) {
			dev_err(dev, "unable to reset_control_deassert\n");
			goto err_free;
		}
	}

	*(int *)(dd + 0x8) = platform_get_irq(pdev, 0);
	if (*(int *)(dd + 0x8) < 0) {
		dev_err(dev, "No IRQ specified\n");
		ret = -ENOENT;
		goto err_clk;
	}

	ret = devm_request_threaded_irq(dev, *(int *)(dd + 0x8), ak_crypto_irq,
					NULL, 0, pdev->name, dd);
	if (ret) {
		dev_err(dev, "Cannot claim %d\n", *(int *)(dd + 0x8));
		goto err_clk;
	}

	/* 8 channels of 0x48 bytes; +0x38 == -1 marks a free one. */
	for (i = 0; i < 8; i++) {
		u8 *chan = dd + i * 0x48;

		*(int *)(chan + 0x38) = -1;
		crypto_init_queue((struct crypto_queue *)(chan + 0x6c), 5);
		init_completion((struct completion *)(chan + 0x5c));
	}

	sema_init((struct semaphore *)(dd + 0x2c), 1);
	INIT_LIST_HEAD((struct list_head *)(dd + 0x24));
	list_add_tail((struct list_head *)(dd + 0x24),
		      (struct list_head *)(ak_crypto_data.bytes + 8));

	/*
	 * An allocated entry has a crypto_alg at +0, an aead_alg at
	 * +0xe0, a list_head at +0x200 and the type words at +0x208 and +0x20c.
	 * dd + 0x278 holds the entry being registered.
	 */
	for (i = 0; i < 15; i++) {
		tmpl = ak_crypto_data.bytes + 0x20 + i * 0x160;

		alg = kzalloc(0x220, GFP_KERNEL);
		*(struct crypto_alg **)(dd + 0x278) = alg;
		if (!alg) {
			ret = -ENOMEM;
			goto err_unregister;
		}

		if (*(u32 *)(tmpl + 0x14)) {
			struct aead_alg *tmpl_aead = (struct aead_alg *)(tmpl + 0x40);

			memcpy((u8 *)alg + 0xe0, tmpl_aead, sizeof(struct aead_alg));
			*(u32 *)(*(u8 **)(dd + 0x278) + 0x208) = *(u32 *)(tmpl + 0xc);
			*(u32 *)(*(u8 **)(dd + 0x278) + 0x20c) = *(u32 *)(tmpl + 0x10);
			list_add((struct list_head *)(*(u8 **)(dd + 0x278) + 0x200),
				 (struct list_head *)ak_crypto_data.bytes);

			ret = crypto_register_aead((struct aead_alg *)
						   (*(u8 **)(dd + 0x278) + 0xe0));
			if (ret) {
				printk(KERN_ERR "%s alg registration failed\n",
				       tmpl_aead->base.cra_name);
				goto err_alg;
			}
			printk(KERN_INFO "%s alg registered\n",
			       tmpl_aead->base.cra_name);
		} else {
			snprintf(alg->cra_name, CRYPTO_MAX_ALG_NAME, "%s",
				 *(char **)(tmpl + 0x4));
			snprintf(alg->cra_driver_name, CRYPTO_MAX_ALG_NAME, "ak-%s",
				 *(char **)(tmpl + 0x8));
			alg->cra_priority = 50;
			alg->cra_flags = CRYPTO_ALG_TYPE_ABLKCIPHER | CRYPTO_ALG_ASYNC;
			alg->cra_blocksize = 16;
			alg->cra_ctxsize = 48;
			alg->cra_type = &crypto_ablkcipher_type;
			alg->cra_u.ablkcipher = *(struct ablkcipher_alg *)(tmpl + 0x18);
			alg->cra_init = (int (*)(struct crypto_tfm *))ak_cipher_cra_init;
			alg->cra_exit = (void (*)(struct crypto_tfm *))ak_cipher_cra_exit;
			alg->cra_module = THIS_MODULE;
			*(u32 *)(*(u8 **)(dd + 0x278) + 0x208) = *(u32 *)(tmpl + 0xc);
			*(u32 *)(*(u8 **)(dd + 0x278) + 0x20c) = *(u32 *)(tmpl + 0x10);
			list_add((struct list_head *)(*(u8 **)(dd + 0x278) + 0x200),
				 (struct list_head *)ak_crypto_data.bytes);

			ret = crypto_register_alg(alg);
			if (ret) {
				printk(KERN_ERR "%s alg registration failed\n",
				       alg->cra_name);
				goto err_alg;
			}
			printk(KERN_INFO "%s alg registered\n", alg->cra_name);
		}
	}

	dev_info(dev, "Anyka crypto driver registered.\n");
	return 0;

err_alg:
	list_del((struct list_head *)(*(u8 **)(dd + 0x278) + 0x200));
	kfree(*(u8 **)(dd + 0x278));
err_unregister:
	ak_crypto_unregister_algs(dd);
err_clk:
	clk_disable_unprepare(*(struct clk **)(dd + 0x14));
err_free:
	kfree(dd);
	return ret;
}

/*
 * Stock: no symbol and no function name in its strings, so the name is neutral
 *. Maps the source and destination of the channel's
 * current AEAD request and writes the source address and length to the
 * channel registers at +0x7c and +0x78.
 */
void ak_crypto_set_adata(u8 *arg1, int channel)
{
	struct aead_request *req =
		*(struct aead_request **)(arg1 + (channel + 1) * 0x48 + 4);
	struct scatterlist *src = req->src;
	u8 *regs;

	/*
	 * The udf after each map is the BUG_ON() inside dma_map_sg(). The outer
	 * BUG_ON() here repeats that test and compiles to nothing.
	 */
	BUG_ON(dma_map_sg(*(struct device **)(arg1 + 0x10), src, 1,
			  DMA_TO_DEVICE) < 0);
	BUG_ON(dma_map_sg(*(struct device **)(arg1 + 0x10), req->dst, 1,
			  DMA_FROM_DEVICE) < 0);

	regs = *(u8 **)(arg1 + 0x1c);
	*(u32 *)(regs + channel * 0x100 + 0x7c) = sg_dma_address(src);
	*(u32 *)(regs + channel * 0x100 + 0x78) = sg_dma_len(src);

	if (debug_level) {
		unsigned int i;

		printk(KERN_ERR "Channel %d Cipher ADATA_SRC: ", channel);
		/* Inlined hex_dump(): the stock loop has no observable effect. */
		if (sg_dma_len(src)) {
			i = 0;
			do {
				i += 16;
			} while (i < sg_dma_len(src));
		}
		printk(KERN_ERR "\n");
		msleep(5);
	}
}

/*
 * Stock loop with no observable effect: it steps a 16-byte counter up to
 * arg2 and returns. The dump body is not present in the binary.
 */
void hex_dump(void *arg1, unsigned int arg2)
{
	unsigned int i;

	(void)arg1;
	if (arg2 == 0)
		return;
	i = 0;
	do {
		i += 16;
	} while (i < arg2);
}

/* ARM LSL by register: a shift amount of 32 or more gives 0. */
static inline u32 ak_chan_bit(unsigned int n)
{
	n &= 0xff;
	return n < 32 ? 1U << n : 0;
}

void ak_cipher_Interrupt_Mask(u8 *arg1, unsigned int channel, unsigned int arg3)
{
	u8 *regs;
	u32 mask;
	u32 mode = *(u32 *)(arg1 + channel * 0x48 + 0x68);

	if (mode == 1)
		mask = ak_chan_bit(channel + 16) | ak_chan_bit(channel + 8) |
		       ak_chan_bit(channel);
	else if ((arg3 & 0x100000) == 0)
		mask = ak_chan_bit(channel);
	else
		mask = ak_chan_bit(channel + 16) | ak_chan_bit(channel + 8) |
		       ak_chan_bit(channel);

	regs = *(u8 **)(arg1 + 0x1c);
	*(u32 *)(regs + 8) = mask;

	if (debug_level > 0)
		printk(KERN_EMERG "crypto_driver: %s[%u] (%s:%u): \nChannel %d Interrupt_Mask REG:0x%08x\n\n",
		       current->comm, current->pid, "ak_cipher_Interrupt_Mask",
		       963 /* stock constant 0x3c3 */, channel,
		       *(u32 *)(*(u8 **)(arg1 + 0x1c) + 8));
}

/*
 * Builds the cipher control word of a channel from the flags in the request
 * context and writes it to the channel register at +0x30.
 */
void ak_control_config(u8 *arg1, int channel)
{
	u8 *chan = arg1 + channel * 0x48;
	u8 *req;
	u32 *rctx;
	u8 *ctx;
	u32 *reg;
	u32 flags, keylen, cfg, key_bits, mode_bits;

	/* +0x68 == 1: the AEAD request at +0x4c, else the one at +0x48. */
	if (*(u32 *)(chan + 0x68) == 1)
		req = *(u8 **)(chan + 0x4c);
	else
		req = *(u8 **)(chan + 0x48);

	/* Both request types keep the crypto_async_request first, context at +0x40. */
	rctx = (u32 *)(req + 0x40);
	ctx = crypto_tfm_ctx(((struct crypto_async_request *)req)->tfm);
	flags = *rctx;

	cfg = (flags & 0x1800) ? 0x3a800 : 0x32800;
	if (flags & 0x20)
		cfg |= 0x600000;
	else if (flags & 0x40)
		cfg |= 0x200000;

	keylen = *(u32 *)(ctx + 0x24);
	if (flags & 0x400) {
		if (keylen == 32) {
			key_bits = 0x280;
			if (debug_level > 0)
				printk(KERN_EMERG "crypto_driver: %s[%u] (%s:%u):  akenc_alg_sel :0x%08x\n",
				       current->comm, current->pid,
				       "akenc_alg_sel", 742, key_bits);
		} else if (keylen == 24) {
			key_bits = 0x200;
		} else {
			key_bits = 0x180;
		}
	} else if (flags & 0x800) {
		key_bits = 0;
	} else if (flags & 0x1000) {
		key_bits = keylen == 16 ? 0x100 : 0x80;
	} else {
		key_bits = 0;
	}
	cfg |= key_bits;

	switch (flags & 0x7f) {
	case 0x01:
		mode_bits = 0;
		break;
	case 0x02:
		mode_bits = 0x4;
		break;
	case 0x04:
		mode_bits = 0x8;
		break;
	case 0x08:
		mode_bits = 0xc;
		break;
	case 0x10:
		mode_bits = 0x10;
		break;
	case 0x20:
		mode_bits = 0x18;
		break;
	case 0x40:
		mode_bits = 0x14;
		break;
	default:
		BUG();
	}
	cfg |= mode_bits;

	if (flags & 0x100000)
		cfg |= 0x40000;
	/* The stock binary reads the request context again here. */
	if (*rctx & 0x100)
		cfg |= 0x2;
	else
		cfg &= ~0x2;

	reg = (u32 *)(*(u8 **)(arg1 + 0x1c) + channel * 0x100 + 0x30);
	*reg = cfg;

	if (debug_level > 0)
		printk(KERN_EMERG "crypto_driver: %s[%u] (%s:%u): Channel:%d Cipher Control  REG::0x%08x\n\n",
		       current->comm, current->pid, __func__, 1439, channel, *reg);
}

/*
 * Stock: no symbol; the name is the one its first log string passes. The log
 * strings also name two helpers the compiler inlined here,
 * ak_cipher_crypto_start (up to the block size) and akenc_start_encrypt (from
 * the data setup to the start bit).
 *
 * Takes the next request of a channel, programs the hardware, waits for the
 * interrupt and releases the channel. Channel state (0x48 bytes each):
 *   +0x38 owner (-1 = free), +0x3c / +0x40 descriptor buffer and its DMA
 *   address, +0x44 descriptor count, +0x48 ablkcipher request, +0x4c AEAD
 *   request, +0x50 / +0x54 first mapped source / destination entry,
 *   +0x5c completion, +0x68 mode (1 = AEAD), +0x6c request queue.
 *
 * Uncertain:
 * - The meaning of the descriptor bits is not known, only their values.
 * - The stock code leaves req unset in AEAD mode and aead_req unset in the
 *   other mode, yet some flag combinations would use them (AEAD without 0x60 or
 *   without 0x100000, ablkcipher with 0x60). Here they are NULL. The AEAD entry
 *   points always set 0x100000.
 */
void ak_cipher_dequeue_request(u8 *arg1, int channel)
{
	u8 *chan = arg1 + channel * 0x48;
	u32 chan_regs = channel * 0x100;
	struct crypto_async_request *async_req;
	struct ablkcipher_request *req = NULL;
	struct aead_request *aead_req = NULL;
	struct scatterlist *sg;
	unsigned long irq_flags;
	unsigned int ivsize;
	u32 **descs;
	u32 *rctx;
	u32 *reg;
	u32 flags;
	u8 *ctx;
	int count;
	int i;

	local_irq_save(irq_flags);
	async_req = crypto_dequeue_request((struct crypto_queue *)(chan + 0x6c));
	if (!async_req) {
		/* Suspected vendor bug: returns with interrupts still disabled. */
		printk(KERN_ERR "[%s  line:%d] crypto_dequeue_request error!\n",
		       "ak_cipher_dequeue_request", 1601);
		return;
	}
	local_irq_restore(irq_flags);

	if (*(u32 *)(chan + 0x68) == 0)
		*(struct crypto_async_request **)(chan + 0x48) = async_req;
	else
		*(struct crypto_async_request **)(chan + 0x4c) = async_req;

	if (*(u32 *)(chan + 0x68) == 1) {
		aead_req = *(struct aead_request **)(chan + 0x4c);
		rctx = aead_request_ctx(aead_req);
		ctx = crypto_tfm_ctx(aead_req->base.tfm);
		ivsize = crypto_aead_ivsize(crypto_aead_reqtfm(aead_req));
	} else {
		req = *(struct ablkcipher_request **)(chan + 0x48);
		rctx = ablkcipher_request_ctx(req);
		ctx = crypto_tfm_ctx(req->base.tfm);
		ivsize = crypto_ablkcipher_ivsize(crypto_ablkcipher_reqtfm(req));
	}
	flags = *rctx;

	/* The stock code only warns and goes on. */
	if (*(u32 *)(*(u8 **)(arg1 + 0x1c) + chan_regs + 0x30) & 1)
		printk(KERN_ERR "[%s line:%d ] [fail current chn_num %d is used] [cpu:%d]\n",
		       "ak_cipher_crypto_start", 1502, channel,
		       smp_processor_id());

	ak_cipher_Interrupt_Mask(arg1, channel, flags);

	/* ctx + 0x4 is the key, + 0x24 its length, + 0x28 the block size. */
	if ((flags & 0x400) && *(u32 *)(ctx + 0x24)) {
		memcpy(*(u8 **)(arg1 + 0x1c) + chan_regs + 0x34, ctx + 0x4,
		       *(u32 *)(ctx + 0x24));
		if (debug_level) {
			for (i = 1; i != 9; i++)
				printk(KERN_ERR "Channel %d Cipher Key REG(%d):[%08x], ",
				       channel, i,
				       *(u32 *)(*(u8 **)(arg1 + 0x1c) + chan_regs +
						0x34 + (i - 1) * 4));
			printk(KERN_ERR "\n");
			msleep(5);
		}
	}
	if ((flags & 0x1800) && *(u32 *)(ctx + 0x24)) {
		memcpy(*(u8 **)(arg1 + 0x1c) + chan_regs + 0x34, ctx + 0x4,
		       *(u32 *)(ctx + 0x24));
		if (debug_level) {
			for (i = 1; i != 9; i++)
				printk(KERN_ERR "Channel %d Cipher Key REG(%d):[%08x], ",
				       channel, i,
				       *(u32 *)(*(u8 **)(arg1 + 0x1c) + chan_regs +
						0x34 + (i - 1) * 4));
			printk(KERN_ERR "\n");
			msleep(5);
		}
	}

	if (flags & 0x20) {
		if (ivsize)
			memcpy(*(u8 **)(arg1 + 0x1c) + chan_regs + 0x54,
			       aead_req->iv, ivsize);
		if (debug_level) {
			for (i = 0; i != 4; i++)
				printk(KERN_ERR "Channel %d IV Counter  REG (%d):[%08x], ",
				       channel, i,
				       *(u32 *)(*(u8 **)(arg1 + 0x1c) + chan_regs +
						0x54 + i * 4));
			printk(KERN_ERR "\n");
			msleep(5);
		}
		ak_crypto_set_adata(arg1, channel);
	} else if (flags & 0x40) {
		u8 b0[16] __aligned(4);
		u32 len;

		/*
		 * Replaces the first source entry (the associated data) with a
		 * zero-padded copy that starts with its big-endian 16-bit length.
		 * Suspected vendor bugs: neither buffer is checked or freed, and
		 * a length of 0xfffe or 0xffff wraps the 16-bit size, so the copy
		 * overruns the buffer.
		 */
		sg = aead_req->src;
		if (sg->length - 1 <= 0xfffe) {
			u32 size = ALIGN((u32)(u16)(sg->length + 2), 16);
			u8 *buf = kmalloc(size, GFP_KERNEL);
			void *data;
			void *tmp;

			memset(buf, 0, size);
			data = sg_virt(sg);
			tmp = kmalloc(sg->length, GFP_KERNEL);
			memcpy(tmp, data, sg->length);

			len = sg->length;
			*(__be16 *)buf = cpu_to_be16((u16)len);
			memcpy(buf + 2, tmp, (u16)len);
			/* The udf here is the BUG_ON() inside sg_assign_page(). */
			sg_set_buf(aead_req->src, buf, size);
		}
		ak_crypto_set_adata(arg1, channel);

		/*
		 * Block B0 of CCM: flags, nonce, message length.
		 * Suspected vendor bugs: the tag length bits are computed from the
		 * length of the (padded) associated data entry, and the message
		 * length is that of the second source entry only. An IV size above
		 * 15 would overrun b0; one other than 11, 12 or 13 leaves the
		 * message length out.
		 */
		memset(b0, 0, sizeof(b0));
		sg = (*(struct aead_request **)(chan + 0x4c))->src;
		b0[0] = (((sg->length - 2) >> 1) & 0xff) << 3 | 0x40;
		if (ivsize == 11) {
			b0[0] |= 3;
			memcpy(b0 + 1, aead_req->iv, 11);
			len = sg_next(sg)->length;
			b0[12] = len >> 24;
			b0[13] = len >> 16;
			b0[14] = len >> 8;
			b0[15] = len;
		} else if (ivsize == 12) {
			b0[0] |= 2;
			memcpy(b0 + 1, aead_req->iv, 12);
			len = sg_next(sg)->length;
			b0[13] = len >> 16;
			b0[14] = len >> 8;
			b0[15] = len;
		} else {
			if (ivsize == 13)
				b0[0] |= 1;
			memcpy(b0 + 1, aead_req->iv, ivsize);
			sg = sg_next(sg);
			if (ivsize == 13) {
				len = sg->length;
				b0[14] = len >> 8;
				b0[15] = len;
			}
		}
		memcpy(*(u8 **)(arg1 + 0x1c) + chan_regs + 0x54, b0, 16);
		if (debug_level) {
			for (i = 0; i != 4; i++)
				printk(KERN_ERR "Channel %d B0 Control of CCM Mode  (%d):[%08x], ",
				       channel, i,
				       *(u32 *)(*(u8 **)(arg1 + 0x1c) + chan_regs +
						0x54 + i * 4));
			printk(KERN_ERR "\n");
			msleep(5);
		}
	} else {
		if (ivsize)
			memcpy(*(u8 **)(arg1 + 0x1c) + chan_regs + 0x54,
			       req->info, ivsize);
		if (debug_level) {
			for (i = 0; i != 4; i++)
				printk(KERN_ERR "Channel %d IV Counter  REG (%d):[%08x], ",
				       channel, i,
				       *(u32 *)(*(u8 **)(arg1 + 0x1c) + chan_regs +
						0x54 + i * 4));
			printk(KERN_ERR "\n");
			msleep(5);
		}
	}

	*(u32 *)(ctx + 0x28) = (flags & 0x400) ? 16 : 8;

	/*
	 * The udf after each map below is the BUG_ON() inside dma_map_sg(). The
	 * outer BUG_ON() here repeats that test and compiles to nothing.
	 * Suspected vendor bug in both DMA branches: a failed descs allocation is
	 * only logged, then written through.
	 */
	if (*(u32 *)(chan + 0x68) == 1) {
		aead_req = *(struct aead_request **)(chan + 0x4c);
		ctx = crypto_tfm_ctx(aead_req->base.tfm);
		if (!(*(u32 *)aead_request_ctx(aead_req) & 0x100000))
			goto cpu_data;

		/* The first entry is the associated data, mapped above. */
		*(struct scatterlist **)(chan + 0x50) = aead_req->src;
		*(struct scatterlist **)(chan + 0x54) = aead_req->dst;
		aead_req->src = sg_next(aead_req->src);
		aead_req->dst = sg_next(aead_req->dst);
		BUG_ON(dma_map_sg(*(struct device **)(arg1 + 0x10), aead_req->src, 1,
				  DMA_TO_DEVICE) < 0);
		BUG_ON(dma_map_sg(*(struct device **)(arg1 + 0x10), aead_req->dst, 1,
				  DMA_FROM_DEVICE) < 0);

		count = *(int *)(chan + 0x44);
		descs = kzalloc(count * 4, GFP_KERNEL);
		if (!descs)
			printk(KERN_ERR " kzalloc va_addr fail\n");

		for (i = 0; i < count; i++) {
			descs[i] = (u32 *)(*(u8 **)(chan + 0x3c) + i * 16);
			descs[i][2] = sg_dma_address(aead_req->src);
			descs[i][3] = sg_dma_address(aead_req->dst);
			if (sg_is_last(aead_req->src)) {
				descs[i][1] |= 0x2000000;
				descs[i][1] &= ~0x1000000;
			} else {
				descs[i][1] &= ~0x2000000;
				descs[i][1] |= 0x1000000;
			}
			descs[i][0] |= i << 19;
			descs[i][1] |= sg_dma_len(aead_req->src);
			descs[i][0] |= 0x80000000;

			if (!sg_is_last(aead_req->src)) {
				aead_req->src = sg_next(aead_req->src);
				BUG_ON(dma_map_sg(*(struct device **)(arg1 + 0x10),
						  aead_req->src, 1, DMA_TO_DEVICE) < 0);
			}
			if (!sg_is_last(aead_req->dst)) {
				aead_req->dst = sg_next(aead_req->dst);
				BUG_ON(dma_map_sg(*(struct device **)(arg1 + 0x10),
						  aead_req->dst, 1, DMA_FROM_DEVICE) < 0);
			}
		}
	} else {
		req = *(struct ablkcipher_request **)(chan + 0x48);
		ctx = crypto_tfm_ctx(req->base.tfm);
		if (!(*(u32 *)ablkcipher_request_ctx(req) & 0x100000))
			goto cpu_data;

		BUG_ON(dma_map_sg(*(struct device **)(arg1 + 0x10), req->src, 1,
				  DMA_TO_DEVICE) < 0);
		BUG_ON(dma_map_sg(*(struct device **)(arg1 + 0x10), req->dst, 1,
				  DMA_FROM_DEVICE) < 0);
		*(struct scatterlist **)(chan + 0x50) = req->src;
		*(struct scatterlist **)(chan + 0x54) = req->dst;

		count = *(int *)(chan + 0x44);
		descs = kzalloc(count * 4, GFP_KERNEL);
		if (!descs)
			printk(KERN_ERR " kzalloc va_addr fail\n");

		for (i = 0; i < count; i++) {
			descs[i] = (u32 *)(*(u8 **)(chan + 0x3c) + i * 16);
			descs[i][2] = sg_dma_address(req->src);
			descs[i][3] = sg_dma_address(req->dst);
			if (sg_is_last(req->src)) {
				descs[i][1] |= 0x2000000;
				descs[i][1] &= ~0x1000000;
			} else {
				descs[i][1] &= ~0x2000000;
				descs[i][1] |= 0x1000000;
			}
			descs[i][0] |= i << 19;
			descs[i][1] |= sg_dma_len(req->src);
			descs[i][0] |= 0x80000000;

			if (!sg_is_last(req->src)) {
				req->src = sg_next(req->src);
				BUG_ON(dma_map_sg(*(struct device **)(arg1 + 0x10),
						  req->src, 1, DMA_TO_DEVICE) < 0);
			}
			if (!sg_is_last(req->dst)) {
				req->dst = sg_next(req->dst);
				BUG_ON(dma_map_sg(*(struct device **)(arg1 + 0x10),
						  req->dst, 1, DMA_FROM_DEVICE) < 0);
			}
		}
	}

	*(u32 *)(*(u8 **)(arg1 + 0x1c) + chan_regs + 0x70) = *(u32 *)(chan + 0x40);
	kfree(descs);
	goto start;

cpu_data:
	/* Always the channel 0 data registers, and at most one block. */
	memcpy(*(u8 **)(arg1 + 0x1c) + 0x10, sg_virt(req->src),
	       min_t(u32, req->src->length, *(u32 *)(ctx + 0x28)));
	if (debug_level) {
		for (i = 1; i != 5; i++)
			printk(KERN_ERR "Channel0 Data Input (%d):[%08x], ", i,
			       *(u32 *)(*(u8 **)(arg1 + 0x1c) + 0xc + i * 4));
		printk(KERN_ERR "\n");
		msleep(5);
	}

start:
	ak_control_config(arg1, channel);
	reg = (u32 *)(*(u8 **)(arg1 + 0x1c) + chan_regs + 0x30);
	*reg |= 1;
	if (debug_level > 0)
		printk(KERN_EMERG "crypto_driver: %s[%u] (%s:%u): [0x%08x]\n",
		       current->comm, current->pid, "akenc_start_encrypt", 1451,
		       *reg);

	wait_for_completion((struct completion *)(chan + 0x5c));

	/*
	 * Suspected vendor bugs: the interrupt handler has already called the
	 * request's completion callback, so rctx may point to freed memory; and
	 * the unmaps cover count entries from the first one, whatever was mapped.
	 */
	if (*rctx & 0x100000) {
		dma_unmap_sg(*(struct device **)(arg1 + 0x10),
			     *(struct scatterlist **)(chan + 0x50),
			     *(int *)(chan + 0x44), DMA_TO_DEVICE);
		dma_unmap_sg(*(struct device **)(arg1 + 0x10),
			     *(struct scatterlist **)(chan + 0x54),
			     *(int *)(chan + 0x44), DMA_FROM_DEVICE);
		/* The warning in the binary is the one inside dma_free_attrs(). */
		dma_free_coherent(*(struct device **)(arg1 + 0x10),
				  *(u32 *)(chan + 0x44) << 4,
				  *(void **)(chan + 0x3c),
				  *(dma_addr_t *)(chan + 0x40));
	}

	*(int *)(chan + 0x38) = -1;
	if ((*rctx & 0x100000) && (*(u32 *)(arg1 + 0xc) & 4)) {
		*(int *)arg1 = 1;
		wake_up_interruptible(&ak_crypto_data.s.wait_18);
		*(u32 *)(arg1 + 0xc) &= ~4;
	}
}

int ak_cipher_decrypt(struct ablkcipher_request *req)
{
	struct crypto_tfm *tfm = req->base.tfm;
	struct crypto_alg *alg = tfm->__crt_alg;
	int *slot = crypto_tfm_ctx(tfm);
	u32 *rctx = ablkcipher_request_ctx(req);
	unsigned long irq_flags;
	u8 *dd;
	int chn;
	int ret;

	/*
	 * alg + 0x208 and + 0x20c are the module's type words behind the
	 * registered alg. The message prints the word at 0x208.
	 */
	if (debug_level > 0)
		printk(KERN_EMERG "crypto_driver: %s[%u] (%s:%u): [crypto_alg name:%s][enc_type:0x%08x][req->src->length:%d]\n\n",
		       current->comm, current->pid, __func__, 1827,
		       alg->cra_name, *(u32 *)((u8 *)alg + 0x208),
		       req->src->length);

	if (!(*(u32 *)((u8 *)alg + 0x20c) & 0x100)) {
		printk(KERN_ERR "fail! not FLAGS_DECRYPT \n");
		return -EINVAL;
	}
	*rctx = *(u32 *)((u8 *)alg + 0x20c);

	dd = (u8 *)*slot;
	if (!dd) {
		printk("warning!!\n");
		dd = (u8 *)ak_crypto_find_dev(slot);
		*slot = (int)dd;
		if (!dd) {
			printk("ak crypto: not found the crypto dev.\n");
			return -ENODEV;
		}
	}

	/* Short DES/3DES and AES-flag requests clear bit 20. */
	if (((*rctx & 0x400) && req->nbytes <= 16) ||
	    ((*rctx & 0x1800) && req->nbytes <= 8))
		*rctx &= ~0x100000;
	else
		*rctx |= 0x100000;

	chn = ak_skcipher_select_chn(dd, req->nbytes, *rctx);
	if (chn < 0) {
		printk(KERN_ERR "[%s line:%d] chn_num error\n", __func__, 1874);
		return -1;
	}

	*(u32 *)(dd + chn * 0x48 + 0x68) = 0;
	*(u32 *)(dd + chn * 0x48 + 0x58) = req->nbytes;

	/* Channel 0 gets no descriptor buffer. */
	if (chn > 0) {
		void *desc;

		*(u32 *)(dd + chn * 0x48 + 0x44) = req->nbytes >> 12;
		if (req->nbytes & 0xfff)
			*(u32 *)(dd + chn * 0x48 + 0x44) = (req->nbytes >> 12) + 1;
		desc = dma_alloc_coherent(*(struct device **)(dd + 0x10),
					  *(u32 *)(dd + chn * 0x48 + 0x44) << 4,
					  (dma_addr_t *)(dd + chn * 0x48 + 0x40),
					  GFP_KERNEL);
		*(void **)(dd + chn * 0x48 + 0x3c) = desc;
		/* Suspected vendor bug: execution continues after a failure. */
		if (!desc)
			printk(KERN_ERR "[%s line:%d]dma_alloc_coherent error\n",
			       __func__, 1905);
	}

	local_irq_save(irq_flags);
	ret = crypto_enqueue_request((struct crypto_queue *)(dd + chn * 0x48 + 0x6c),
				     &req->base);
	local_irq_restore(irq_flags);

	ak_cipher_dequeue_request(dd, chn);
	return ret;
}

int ak_aead_encrypt(struct aead_request *req)
{
	struct crypto_tfm *tfm = req->base.tfm;
	struct crypto_alg *alg = tfm->__crt_alg;
	int *slot = crypto_tfm_ctx(tfm);
	u32 *rctx = aead_request_ctx(req);
	unsigned long irq_flags;
	u8 *dd;
	int chn;
	int ret;

	/* alg + 0xe8 is the module's type word behind the registered alg. */
	if (debug_level > 0)
		printk(KERN_EMERG "crypto_driver: %s[%u] (%s:%u): [crypto_alg name:%s][enc_type:0x%08x]\n\n",
		       current->comm, current->pid, __func__, 2519,
		       alg->cra_name, *(u32 *)((u8 *)alg + 0xe8));

	if (!(*(u32 *)((u8 *)alg + 0xe8) & 0x80)) {
		printk(KERN_ERR "fail! not FLAGS_ENCRYPT \n");
		return -EINVAL;
	}
	*rctx = *(u32 *)((u8 *)alg + 0xe8) | 0x100000;

	dd = (u8 *)*slot;
	if (!dd) {
		dd = (u8 *)ak_crypto_find_dev(slot);
		*slot = (int)dd;
		if (!dd) {
			printk("ak crypto: not found the crypto dev.\n");
			return -ENODEV;
		}
	}

	chn = ak_skcipher_select_chn(dd, req->cryptlen, *rctx);
	if (chn < 0) {
		printk(KERN_ERR "[%s line:%d] chn_num error\n", __func__, 2547);
		return -1;
	}

	*(u32 *)(dd + chn * 0x48 + 0x68) = 1;
	*(u32 *)(dd + chn * 0x48 + 0x58) = req->cryptlen;

	if (chn > 0) {
		u32 count = req->cryptlen >> 12;
		void *desc;

		*(u32 *)(dd + chn * 0x48 + 0x44) = count ? count : 1;
		desc = dma_alloc_coherent(*(struct device **)(dd + 0x10),
					  *(u32 *)(dd + chn * 0x48 + 0x44) << 4,
					  (dma_addr_t *)(dd + chn * 0x48 + 0x40),
					  GFP_KERNEL);
		*(void **)(dd + chn * 0x48 + 0x3c) = desc;
		/* Suspected vendor bug: execution continues after a failure. */
		if (!desc)
			printk(KERN_ERR "[%s line:%d]dma_alloc_coherent error\n",
			       __func__, 2571);
	}

	local_irq_save(irq_flags);
	ret = crypto_enqueue_request((struct crypto_queue *)(dd + chn * 0x48 + 0x6c),
				     &req->base);
	local_irq_restore(irq_flags);

	ak_cipher_dequeue_request(dd, chn);
	return ret;
}

int ak_cipher_encrypt(struct ablkcipher_request *req)
{
	struct crypto_tfm *tfm = req->base.tfm;
	struct crypto_alg *alg = tfm->__crt_alg;
	int *slot = crypto_tfm_ctx(tfm);
	u32 *rctx = ablkcipher_request_ctx(req);
	unsigned long irq_flags;
	u8 *dd;
	int chn;
	int ret;

	/* alg + 0x208 is the module's type word behind the registered alg. */
	if (debug_level > 0)
		printk(KERN_EMERG "crypto_driver: %s[%u] (%s:%u): [crypto_alg name:%s][enc_type:0x%08x]\n\n",
		       current->comm, current->pid, __func__, 1742,
		       alg->cra_name, *(u32 *)((u8 *)alg + 0x208));

	if (!(*(u32 *)((u8 *)alg + 0x208) & 0x80))
		return -EINVAL;

	dd = (u8 *)*slot;
	if (!dd) {
		dd = (u8 *)ak_crypto_find_dev(slot);
		*slot = (int)dd;
		if (!dd) {
			printk("ak crypto: not found the crypto dev.\n");
			return -ENODEV;
		}
	}

	*rctx = *(u32 *)((u8 *)alg + 0x208);

	/* Short DES/3DES and AES-flag requests clear bit 20. */
	if (((*rctx & 0x400) && req->nbytes <= 16) ||
	    ((*rctx & 0x1800) && req->nbytes <= 8))
		*rctx &= ~0x100000;
	else
		*rctx |= 0x100000;

	chn = ak_skcipher_select_chn(dd, req->nbytes, *rctx);
	if (chn < 0) {
		printk(KERN_ERR "[%s line:%d] chn_num error\n", __func__, 1781);
		return -1;
	}

	*(u32 *)(dd + chn * 0x48 + 0x68) = 0;
	*(u32 *)(dd + chn * 0x48 + 0x58) = req->nbytes;

	/* Channel 0 gets no descriptor buffer. */
	if (chn > 0) {
		void *desc;

		*(u32 *)(dd + chn * 0x48 + 0x44) = req->nbytes >> 12;
		if (req->nbytes & 0xfff)
			*(u32 *)(dd + chn * 0x48 + 0x44) = (req->nbytes >> 12) + 1;
		desc = dma_alloc_coherent(*(struct device **)(dd + 0x10),
					  *(u32 *)(dd + chn * 0x48 + 0x44) << 4,
					  (dma_addr_t *)(dd + chn * 0x48 + 0x40),
					  GFP_KERNEL);
		*(void **)(dd + chn * 0x48 + 0x3c) = desc;
		/* Suspected vendor bug: execution continues after a failure. */
		if (!desc)
			printk(KERN_ERR "[%s line:%d]dma_alloc_coherent error\n",
			       __func__, 1806);
	}

	local_irq_save(irq_flags);
	ret = crypto_enqueue_request((struct crypto_queue *)(dd + chn * 0x48 + 0x6c),
				     &req->base);
	local_irq_restore(irq_flags);

	ak_cipher_dequeue_request(dd, chn);
	return ret;
}

void READ_TAG(void *arg1, int channel)
{
	int i;

	for (i = 0; i != 4; i++)
		printk(KERN_ERR "Channel %d Tag_Data_REGT REG (%d):[%08x], ",
		       channel, i,
		       *(u32 *)(*(u8 **)((u8 *)arg1 + 0x1c) +
				channel * 0x100 + 0x80 + i * 4));
	printk(KERN_ERR "\n");
}

/*
 * dev + 4 is set before the wait queue is woken; dev + 0x1c is the register
 * base. Each of the 8 channels has 0x48 bytes of state in dev:
 *   +0x48 ablkcipher request, +0x4c aead request, +0x5c completion,
 *   +0x68 mode (1 selects the aead request).
 */
irqreturn_t ak_crypto_irq(int irq, void *dev_id)
{
	u8 *dev = dev_id;
	u32 status = __raw_readl(*(u8 **)(dev + 0x1c) + 4);
	unsigned int chn_num;

	for (chn_num = 0; chn_num != 8; chn_num++) {
		u8 *chan = dev + chn_num * 0x48;
		struct completion *done = (struct completion *)(chan + 0x5c);
		u32 bit = 1U << chn_num;
		u8 *regs;

		if (!(status & bit))
			continue;

		if (debug_level > 0)
			printk(KERN_EMERG "crypto_driver: %s[%u] (%s:%u):  [chn_num:%d]success ENCRYPT_DONE [interrupt status:0x%08x]\n",
			       current->comm, current->pid, "ak_crypto_irq",
			       2263 /* stock constant 0x8d7 */, chn_num, status);

		status |= bit | (1U << (chn_num + 8));
		regs = *(u8 **)(dev + 0x1c);
		__raw_writel(status, regs + 4);

		if (*(u32 *)(chan + 0x68) != 1) {
			struct ablkcipher_request *req =
				*(struct ablkcipher_request **)(chan + 0x48);

			memcpy(req->info, regs + 0x54 + chn_num * 0x100,
			       crypto_ablkcipher_ivsize(crypto_ablkcipher_reqtfm(req)));
		}

		if (debug_level != 0 && *(u32 *)(chan + 0x68) != 0)
			READ_TAG(dev, chn_num);

		if (*(u32 *)(chan + 0x68) == 1) {
			struct aead_request *req =
				*(struct aead_request **)(chan + 0x4c);

			complete(done);
			req->base.complete(&req->base, 0);
		} else {
			struct ablkcipher_request *req =
				*(struct ablkcipher_request **)(chan + 0x48);
			u32 *req_flags = ablkcipher_request_ctx(req);
			struct crypto_ablkcipher *tfm;
			void *out;
			u32 len;

			if (*req_flags & 0x100000) {
				req->base.complete(&req->base, 0);
				complete(done);
				continue;
			}

			out = sg_virt(req->dst);
			tfm = crypto_ablkcipher_reqtfm(req);
			len = min_t(u32,
				    *(u32 *)((u8 *)crypto_ablkcipher_ctx(tfm) + 0x28),
				    req->dst->length);

			if (debug_level != 0) {
				int i;

				/* Always the channel 0 data registers. */
				for (i = 1; i != 5; i++)
					printk(KERN_ERR "Channel0 Data output (%d):[%08x], ",
					       i,
					       __raw_readl(*(u8 **)(dev + 0x1c) +
							   0x1c + i * 4));
				printk(KERN_ERR "\n");
			}

			/*
			 * Suspected vendor bug: the output is read from
			 * regs + 0x20 whatever chn_num is.
			 */
			memcpy(out, *(u8 **)(dev + 0x1c) + 0x20, len);
			req->base.complete(&req->base, 0);
			complete(done);

			*(u32 *)(dev + 4) = 1;
			wake_up_interruptible(&ak_crypto_data.s.wait_10);

			/* The log name is that of an inlined stock helper. */
			if (debug_level > 0)
				printk(KERN_EMERG "crypto_driver: %s[%u] (%s:%u):  cpu crypto wake_up\n",
				       current->comm, current->pid,
				       "akenc_grp_outdata",
				       2190 /* stock constant 0x88e */);
		}
	}

	return IRQ_HANDLED;
}

int init_module(void)
{
	printk("AK Crypto Driver (c) 2020 ANYKA\n");
	return platform_driver_register(&ak_crypto_driver);
}

void cleanup_module(void)
{
	platform_driver_unregister(&ak_crypto_driver);
}

/* The (void *) casts: the translations type these callback arguments as void *. */
union ak_crypto_object ak_crypto_data = { .s = {
	.algs = LIST_HEAD_INIT(ak_crypto_data.s.algs),
	.devices = LIST_HEAD_INIT(ak_crypto_data.s.devices),
	.wait_10 = __WAIT_QUEUE_HEAD_INITIALIZER(ak_crypto_data.s.wait_10),
	.wait_18 = __WAIT_QUEUE_HEAD_INITIALIZER(ak_crypto_data.s.wait_18),
	.templates = {
		{ .encrypt_mode = 0x4a0, .decrypt_mode = 0x520, .is_aead = 0x1,
		  .aead = { .setkey = (void *)ak_aes_aead_setkey, .setauthsize = (void *)ak_aes_setauthsize, .encrypt = ak_aead_encrypt, .decrypt = ak_aead_decrypt, .init = (void *)ak_aead_init_tfm, .exit = (void *)ak_aead_exit_tfm, .ivsize = 0xc, .maxauthsize = 0x10,
			    .base = { .cra_flags = 0x80, .cra_blocksize = 0x10, .cra_ctxsize = 0x30, .cra_alignmask = 0xf, .cra_priority = 0x32, .cra_name = "gcm(aes)", .cra_driver_name = "gcm-aes-ak", .cra_module = THIS_MODULE } } },
		{ .encrypt_mode = 0x4c0, .decrypt_mode = 0x540, .is_aead = 0x1,
		  .aead = { .setkey = (void *)ak_aes_aead_setkey, .setauthsize = (void *)ak_aes_setauthsize, .encrypt = ak_aead_encrypt, .decrypt = ak_aead_decrypt, .init = (void *)ak_aead_init_tfm, .exit = (void *)ak_aead_exit_tfm, .ivsize = 0xc, .maxauthsize = 0x10,
			    .base = { .cra_flags = 0x80, .cra_blocksize = 0x10, .cra_ctxsize = 0x30, .cra_alignmask = 0xf, .cra_priority = 0x32, .cra_name = "ccm(aes)", .cra_driver_name = "ccm-aes-ak", .cra_module = THIS_MODULE } } },
		{ .blocksize = 0x10, .name = "ecb(aes)", .driver = "ecb-aes", .encrypt_mode = 0x481, .decrypt_mode = 0x501,
		  .cipher = { .setkey = (void *)ak_aes_setkey, .encrypt = ak_cipher_encrypt, .decrypt = ak_cipher_decrypt, .min_keysize = 0x10, .max_keysize = 0x20, .ivsize = 0x10 } },
		{ .blocksize = 0x10, .name = "cbc(aes)", .driver = "cbc-aes", .encrypt_mode = 0x482, .decrypt_mode = 0x502,
		  .cipher = { .setkey = (void *)ak_aes_setkey, .encrypt = ak_cipher_encrypt, .decrypt = ak_cipher_decrypt, .min_keysize = 0x10, .max_keysize = 0x20, .ivsize = 0x10 } },
		{ .blocksize = 0x10, .name = "cfb(aes)", .driver = "cfb-aes", .encrypt_mode = 0x484, .decrypt_mode = 0x504,
		  .cipher = { .setkey = (void *)ak_aes_setkey, .encrypt = ak_cipher_encrypt, .decrypt = ak_cipher_decrypt, .min_keysize = 0x10, .max_keysize = 0x20, .ivsize = 0x10 } },
		{ .blocksize = 0x10, .name = "ofb(aes)", .driver = "ofb-aes", .encrypt_mode = 0x488, .decrypt_mode = 0x508,
		  .cipher = { .setkey = (void *)ak_aes_setkey, .encrypt = ak_cipher_encrypt, .decrypt = ak_cipher_decrypt, .min_keysize = 0x10, .max_keysize = 0x20, .ivsize = 0x10 } },
		{ .blocksize = 0x10, .name = "ctr(aes)", .driver = "ctr-aes", .encrypt_mode = 0x490, .decrypt_mode = 0x510,
		  .cipher = { .setkey = (void *)ak_aes_setkey, .encrypt = ak_cipher_encrypt, .decrypt = ak_cipher_decrypt, .min_keysize = 0x10, .max_keysize = 0x20, .ivsize = 0x10 } },
		{ .blocksize = 0x8, .name = "ecb(des)", .driver = "ecb-des", .encrypt_mode = 0x881, .decrypt_mode = 0x901,
		  .cipher = { .setkey = (void *)ak_des_setkey, .encrypt = ak_cipher_encrypt, .decrypt = ak_cipher_decrypt, .min_keysize = 0x8, .max_keysize = 0x8, .ivsize = 0x8 } },
		{ .blocksize = 0x8, .name = "cbc(des)", .driver = "cbc-des", .encrypt_mode = 0x882, .decrypt_mode = 0x902,
		  .cipher = { .setkey = (void *)ak_des_setkey, .encrypt = ak_cipher_encrypt, .decrypt = ak_cipher_decrypt, .min_keysize = 0x8, .max_keysize = 0x8, .ivsize = 0x8 } },
		{ .blocksize = 0x8, .name = "cfb(des)", .driver = "cfb-des", .encrypt_mode = 0x884, .decrypt_mode = 0x904,
		  .cipher = { .setkey = (void *)ak_des_setkey, .encrypt = ak_cipher_encrypt, .decrypt = ak_cipher_decrypt, .min_keysize = 0x8, .max_keysize = 0x8, .ivsize = 0x8 } },
		{ .blocksize = 0x8, .name = "ofb(des)", .driver = "ofb-des", .encrypt_mode = 0x888, .decrypt_mode = 0x908,
		  .cipher = { .setkey = (void *)ak_des_setkey, .encrypt = ak_cipher_encrypt, .decrypt = ak_cipher_decrypt, .min_keysize = 0x8, .max_keysize = 0x8, .ivsize = 0x8 } },
		{ .blocksize = 0x8, .name = "ecb(des3_ede)", .driver = "ecb-des3-ede", .encrypt_mode = 0x1081, .decrypt_mode = 0x1101,
		  .cipher = { .setkey = (void *)ak_3des_setkey, .encrypt = ak_cipher_encrypt, .decrypt = ak_cipher_decrypt, .min_keysize = 0x10, .max_keysize = 0x18, .ivsize = 0x8 } },
		{ .blocksize = 0x8, .name = "cbc(des3_ede)", .driver = "cbc-des3-ede", .encrypt_mode = 0x1082, .decrypt_mode = 0x1102,
		  .cipher = { .setkey = (void *)ak_3des_setkey, .encrypt = ak_cipher_encrypt, .decrypt = ak_cipher_decrypt, .min_keysize = 0x10, .max_keysize = 0x18, .ivsize = 0x8 } },
		{ .blocksize = 0x8, .name = "cfb(des3_ede)", .driver = "cfb-des3-ede", .encrypt_mode = 0x1084, .decrypt_mode = 0x1104,
		  .cipher = { .setkey = (void *)ak_3des_setkey, .encrypt = ak_cipher_encrypt, .decrypt = ak_cipher_decrypt, .min_keysize = 0x10, .max_keysize = 0x18, .ivsize = 0x8 } },
		{ .blocksize = 0x8, .name = "ofb(des3_ede)", .driver = "ofb-des3-ede", .encrypt_mode = 0x1088, .decrypt_mode = 0x1108,
		  .cipher = { .setkey = (void *)ak_3des_setkey, .encrypt = ak_cipher_encrypt, .decrypt = ak_cipher_decrypt, .min_keysize = 0x10, .max_keysize = 0x18, .ivsize = 0x8 } },
	},
} };

static const struct of_device_id ak_crypto_match_device_table[] = {
	{ .compatible = "anyka,ak37d-encrypt" },
	{ .compatible = "anyka,ak39ev330-encrypt" },
	{ .compatible = "anyka,ak3918av100-encrypt" },
	{ .compatible = "anyka,ak3918ev300l-encrypt" },
	{ .compatible = "anyka,ak3918av130-encrypt" },
	{ .compatible = "anyka,km01a-encrypt" },
	{ }
};
MODULE_DEVICE_TABLE(of, ak_crypto_match_device_table);

struct platform_driver ak_crypto_driver = {
	.probe = ak_crypto_probe,
	.remove = ak_crypto_remove,
	.driver = {
		.name = "ak-crypto",
		.owner = THIS_MODULE,
		.of_match_table = ak_crypto_match_device_table,
	},
};

module_param(debug_level, int, 0644);
MODULE_PARM_DESC(debug_level, "0: normal, 1: debug");

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Anyka Microelectronic");
MODULE_DESCRIPTION("Anyka hardware crypto Driver");
MODULE_VERSION("1.0.07");
