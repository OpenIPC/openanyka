// SPDX-License-Identifier: GPL-2.0
/*
 * ak_quick_start for the Anyka AK3918AV130, Linux 4.4.
 * Reconstructed from the machine code of the vendor's ak_quick_start.ko, which is
 * published without its source.
 */
#include <asm/uaccess.h>
#include <linux/compiler.h>
#include <linux/completion.h>
#include <linux/delay.h>
#include <linux/err.h>
#include <linux/errno.h>
#include <linux/fcntl.h>
#include <linux/fs.h>
#include <linux/gpio.h>
#include <linux/gpio/consumer.h>
#include <linux/init.h>
#include <linux/interrupt.h>
#include <linux/ioctl.h>
#include <linux/irqflags.h>
#include <linux/jiffies.h>
#include <linux/kernel.h>
#include <linux/kthread.h>
#include <linux/ktime.h>
#include <linux/list.h>
#include <linux/lockdep.h>
#include <linux/math64.h>
#include <linux/miscdevice.h>
#include <linux/module.h>
#include <linux/mtd/mtd.h>
#include <linux/mutex.h>
#include <linux/of.h>
#include <linux/platform_device.h>
#include <linux/poll.h>
#include <linux/printk.h>
#include <linux/sched.h>
#include <linux/slab.h>
#include <linux/string.h>
#include <linux/types.h>
#include <linux/uaccess.h>
#include <linux/videodev2.h>
#include <linux/vmalloc.h>
#include <linux/workqueue.h>
#include <linux/module.h>
#include <linux/moduleparam.h>

struct ipi_client;
struct ipi_chan;

#define DECLARE_SETTER(name) extern int isp_qs_set_##name(int index, void *arg2)

/*
 * ak_quick_start.ko: the objects no single function shows. Values, sizes and
 * order come from the stock .data, .rodata and .bss.
 */
//stock: npu_chn_state bss:0610
//stock: npu_module_ready bss:0650

/* .data: register offsets, in the stock .data under this name. */
u16 Isp_module_len[24] = {
	0x013c, 0x00d4, 0x0378, 0x12ac, 0x1ba8, 0x0090, 0x0016, 0x06d6,
	0x0148, 0x00b4, 0x422c, 0xb610, 0x015c, 0x006c, 0x0008, 0x000e,
	0x00d4, 0x05e0, 0x002e, 0x1c28, 0x073c, 0x002a, 0x0132, 0x08a0,
};
DEFINE_MUTEX(npu_lock);
DECLARE_COMPLETION(wait_fastsys_done);
/* Module parameters in stock order; only the last two are registered. */
unsigned short g_model_wait_interval_ms = 10;
unsigned short g_model_wait_timeout_ms = 1000;
unsigned short Process_MaxCount = 5;
unsigned short Process_Interval = 10;
u32 vi_chn_frame_depth[4] = { 2, 2, 2 };

/* .bss, in stock order. */
u8 gpio_init_done[4] __aligned(4);
u8 g_venc_dev[0x284] __aligned(4);
struct file *g_sensor_fd[4];
struct file *g_isp_fd[4];
struct file *g_video_fd[12];
u32 global_stitch_id;
u8 v4l2_buffers[0x330] __aligned(4);
void *isp_quick_priv;
/* State of the four NPU channels: 1 created, -1 failed. */
int npu_chn_state[4];
u8 npu_result_lists[4 * 12] __aligned(4);
u32 npu_module_ready;
void *g_isp_config[4];
u8 fast_ae_tbl[4 * sizeof(void *)] __aligned(4);
u8 venc_stream_info_ptr[4] __aligned(4);
u8 g_fast_ae_info[0xe4] __aligned(4);
u8 npu_works[4 * 3 * 4] __aligned(4);
u8 g_fast_vi_dev_info[0x100] __aligned(4);
u8 npu_ipi_client[12] __aligned(4);
u32 g_isp_config_file_num[4];
struct delayed_work npu_init_work;
/* The NPU user's state: flag, 0x18 bytes per channel from +0x18, file +0xf4. */
struct {
	u32 initialized;
	u8 channels[0xf0];
	struct file *file;
} npu_context;

DECLARE_SETTER(blc_attr);
extern int __aeabi_idiv(int numerator, int denominator);
extern u32 __aeabi_uidiv(u32, u32);
extern unsigned int adc1_read_channel(int channel);
extern void *ak_get_vi_dev_status(void);
extern struct ipi_chan *ak_ipi_request_channel(struct ipi_client *cl, int index);
extern struct platform_driver ak_quick_start_driver;
extern struct miscdevice ak_quick_start_miscdev;
extern void *ak_wait_fast_vi_close(void);
extern u8 fast_ae_tbl[];
extern int get_partition_data(const char *name, unsigned int offset, void *data, unsigned int *size, int write);
extern struct mutex npu_lock;
extern int vfs_ioctl(struct file *file, unsigned int cmd, unsigned long arg);
extern int vfs_sys_unlink(const char __user *pathname);
extern struct completion wait_fastsys_done;

bool is_hw_photosensitivity_enable(int base, int index);
int disable_hw_sensor(int base, int index);
bool is_soft_sensor_enable(int base, int index);
void qs_lc_set_irfeed(int channel, int on_off, u32 value);
void qs_lc_set_ircut(int channel, int arg2, int mode, int arg4);
void isp_quick_start_restore_ircut(int channel);
int timeout_entry(u32 *arg);
int isp_quick_start_gpio_init(int channel);
int qs_lc_get_light_sensor_real_value(void *arg1, void *config, unsigned int *value);
int isp_quick_start_mode_set(int channel, int env);
void ak_qs_ircut_led_info_init(void *priv);
struct file *venc_dev_open_file(const char *path);
int _venc_ioctl(struct file *file, unsigned int cmd, unsigned long arg);
int qs_venc_chn_open(const char *path, void *config, int pool_kb);
int qs_venc_strictlylimit_frameSize(int channel, int maxsize);
int qs_venc_bind_vi_chn(int channel, void *config);
int qs_venc_unbind_vi_chn(int channel);
int qs_venc_bind_activate(int channel, int activate);
int unlink_file(const char __user *pathname);
int qs_access(const char *path);
int kernel_select(void *entries, int count, unsigned int timeout_ms);
int vi_dev_get_sensor_id(int index, u32 *id);
int isp_qs_ioctl(int index, unsigned int command, void *arg2);
int isp_qs_set_exposure_attr(int index, void *arg2);
int isp_qs_get_exposure_attr(int index, void *arg2);
int isp_qs_get_ae_run_info(int index, void *arg2);
int isp_qs_get_ae_stat_info(int index, void *arg2);
int isp_qs_set_ae_init_info(int index, void *arg2);
int isp_qs_get_sensor_ae_info(int index, void *arg2);
int isp_qs_set_frame_rate(int index, void *arg2);
int isp_qs_get_frame_rate(int index, void *arg2);
int isp_qs_set_wb_attr(int index, void *arg2);
int isp_qs_get_wb_attr(int index, void *arg2);
int isp_qs_set_awb_ex_attr(int index, void *arg2);
int isp_qs_get_awb_ex_attr(int index, void *arg2);
int isp_qs_set_awb_calib_info(int index, void *arg2);
int isp_qs_get_awb_calib_info(int index, void *arg2);
int isp_qs_get_awb_stat_info(int index, void *arg2);
int isp_qs_get_awb_run_info(int index, void *arg2);
int isp_qs_set_af_attr(int index, void *arg2);
int isp_qs_get_af_attr(int index, void *arg2);
int isp_qs_get_af_stat_info(int index, void *arg2);
int isp_qs_set_blc_attr(int index, void *arg2);
int isp_qs_get_blc_attr(int index, void *arg2);
int isp_qs_set_lsc_attr(int index, void *arg2);
int isp_qs_get_lsc_attr(int index, void *arg2);
int isp_qs_set_raw_lut_attr(int index, void *arg2);
int isp_qs_get_raw_lut_attr(int index, void *arg2);
int isp_qs_set_dpc_attr(int index, void *arg2);
int isp_qs_get_dpc_attr(int index, void *arg2);
int isp_qs_set_nr1_attr(int index, void *arg2);
int isp_qs_get_nr1_attr(int index, void *arg2);
int isp_qs_set_gb_attr(int index, void *arg2);
int isp_qs_get_gb_attr(int index, void *arg2);
int isp_qs_set_demo_attr(int index, void *arg2);
int isp_qs_get_demo_attr(int index, void *arg2);
int isp_qs_set_ccm_attr(int index, void *arg2);
int isp_qs_get_ccm_attr(int index, void *arg2);
int isp_qs_set_rgb_gamma_attr(int index, void *arg2);
int isp_qs_get_rgb_gamma_attr(int index, void *arg2);
int isp_qs_set_rgb2yuv_attr(int index, void *arg2);
int isp_qs_get_rgb2yuv_attr(int index, void *arg2);
int isp_qs_set_contrast_attr(int index, void *arg2);
int isp_qs_get_contrast_attr(int index, void *arg2);
int isp_qs_set_lce_attr(int index, void *arg2);
int isp_qs_get_lce_attr(int index, void *arg2);
int isp_qs_set_Y_gamma_attr(int index, void *arg2);
int isp_qs_get_Y_gamma_attr(int index, void *arg2);
int isp_qs_set_wdr_attr(int index, void *arg2);
int isp_qs_get_wdr_attr(int index, void *arg2);
int isp_qs_set_saturation_attr(int index, void *arg2);
int isp_qs_get_saturation_attr(int index, void *arg2);
int isp_qs_set_3d_nr_attr(int index, void *arg2);
int isp_qs_get_3d_nr_attr(int index, void *arg2);
int isp_qs_set_3d_nr_ref_attr(int index, void *arg2);
int isp_qs_get_3d_nr_ref_attr(int index, void *arg2);
int isp_qs_get_3d_nr_stat_info(int index, void *arg2);
int isp_qs_get_3d_nr_ref_size(int index, void *arg2);
int isp_qs_set_sharp_attr(int index, void *arg2);
int isp_qs_get_sharp_attr(int index, void *arg2);
int isp_qs_set_sharp_ex_attr(int index, void *arg2);
int isp_qs_get_sharp_ex_attr(int index, void *arg2);
int isp_qs_set_fcs_attr(int index, void *arg2);
int isp_qs_get_fcs_attr(int index, void *arg2);
int isp_qs_set_nr2_attr(int index, void *arg2);
int isp_qs_get_nr2_attr(int index, void *arg2);
int isp_qs_set_uvnr_attr(int index, void *arg2);
int isp_qs_get_uvnr_attr(int index, void *arg2);
int isp_qs_set_hue_attr(int index, void *arg2);
int isp_qs_get_hue_attr(int index, void *arg2);
int isp_qs_set_effect_attr(int index, void *arg2);
int isp_qs_get_effect_attr(int index, void *arg2);
int isp_qs_set_main_chan_mask_area(int index, void *arg2);
int isp_qs_get_main_chan_mask_area(int index, void *arg2);
int isp_qs_set_sub_chan_mask_area(int index, void *arg2);
int isp_qs_get_sub_chan_mask_area(int index, void *arg2);
int isp_qs_set_main_mask_color(int index, void *arg2);
int isp_qs_get_main_mask_color(int index, void *arg2);
int isp_qs_set_sub_mask_color(int index, void *arg2);
int isp_qs_get_sub_mask_color(int index, void *arg2);
int isp_qs_set_main_chan_draw_area(int index, void *arg2);
int isp_qs_get_main_chan_draw_area(int index, void *arg2);
int isp_qs_set_sub_chan_draw_area(int index, void *arg2);
int isp_qs_get_sub_chan_draw_area(int index, void *arg2);
int isp_qs_set_main_chan_draw_info(int index, void *arg2);
int isp_qs_get_main_chan_draw_info(int index, void *arg2);
int isp_qs_set_sub_chan_draw_info(int index, void *arg2);
int isp_qs_get_sub_chan_draw_info(int index, void *arg2);
int isp_qs_Sensor_Set_Reg(int index, void *arg2);
int isp_qs_Sensor_Get_Reg(int index, void *arg2);
int isp_qs_Set_User_Params(int index, void *arg2);
int isp_qs_set_misc_attr(int index, void *arg2);
int isp_qs_get_misc_attr(int index, void *arg2);
int isp_qs_set_isp_capturing(int index, int capturing);
int isp_qs_Set_Flip_Mirror(int index, void *arg2);
int isp_qs_Set_Sensor_Fps(int index, void *arg2);
int isp_qs_set_sensor_fps_direct(int index, void *arg2);
int isp_qs_Set_pwm_and_Fps(int index, void *arg2);
int isp_qs_Get_Sensor_Fps(int index);
int isp_qs_Get_Sensor_Max_Fps(int index);
int isp_qs_Get_Work_Scene(int index);
int isp_qs_Set_Ae_Suspend(int index, void *arg2);
int isp_qs_set_ex_zweight_attr(int index, void *arg2);
int isp_qs_get_ex_zweight_attr(int index, void *arg2);
int isp_qs_ae_work(int index, void *arg2);
int isp_qs_set_isp_mode(int index, void *arg2);
int isp_qs_switch_sensor(int index, int value);
int isp_qs_reinit_sensor(int index, int value);
int isp_qs_standby_in_sensor(int index, int value);
int isp_qs_standby_out_sensor(int index, int value);
int isp_qs_standby_fsync_sensor(int index, int value);
int isp_qs_standby_nigth_info(int index, void *arg2);
int isp_qs_get_bining_info_from_sensor(int index, void *arg2);
int isp_qs_set_normal_to_sensor(int index, void *arg2);
int isp_qs_check_3dnr_format_is_two(int dev_id, u8 *env);
int isp_sensor_ioctl(int index, unsigned int command, void *arg2);
int vi_dev_load_sensor_conf(int index, void *arg2);
int isp_set_attr(int index, unsigned int id, void *attr, size_t size);
int isp_qs_set_fps_max_exptime(int base);
int get_night_mode_fps_from_isp(int device, int base, u8 *buf, unsigned int buf_size, int use_subfile);
int qs_isp_3dnr_switch(int index, u8 *base, int enable);
int isp_module_init(int device, int base, u8 *buf, unsigned int buf_size, int mode);
int isp_module_check_cfg(const void *cfgbuf, unsigned int *size);
int isp_qs_load_cfg(int index, int base, int mode);
int isp_qs_open(int index);
int isp_qs_close(int index);
int quick_start_get_misc_chn_attr(void *arg1, u8 *base);
int isp_get_yuv_vaddr(int device, int channel, unsigned int *vaddr);
int isp_qs_dev_get_sensor_crop(int index, int *width, int *height);
int isp_3D_NR_create(int index, int base, int width, int height);
int vi_dev_set_capture_mode(int device, int channel, unsigned int mode);
int vi_dev_set_quick_start(void);
int vi_dev_set_isp_3dnr_format_type(unsigned int format_type);
int vi_dev_set_chn_mode(int device, int channel, int mode, unsigned int slice_num, unsigned int block_num);
int vi_dev_set_crop_attr(int device, unsigned int left, unsigned int top, unsigned int width, unsigned int height);
int vi_dev_set_chn_crop(int device, int channel, int left, int top, int width, int height);
int vi_dev_set_chn_res(int device, int channel, u32 width, u32 height);
int vi_dev_set_multi_mode(int device, int channel);
int vi_dev_set_chn_buf_size(int device, int channel, unsigned int size);
int vi_dev_set_chn_stitch_mode(int device, int channel, unsigned int arg3, unsigned int mode, unsigned int arg5, unsigned int arg6);
int isp_qs_set_dual_frame_rate(int device, int channel, unsigned int frame_rate);
int vi_dev_set_dual_mode(int device, int channel);
int isp_qs_set_dev_attr(int device, int base, int width, int height);
int isp_qs_set_chn_attr(int device, int base, int arg3);
unsigned int get_chn_buffer(int device, int channel, int index, int base, int length);
int isp_qs_set_dev_enable(int device, int base, int width, int height);
int vi_dev_set_chn_status(int device, int base, int channel, unsigned int buffer_num);
int isp_qs_set_chn_enable(int device, int base);
u32 vi_find_stitch_id(void);
int vi_release_stitch_id(u32 stitch_id);
int isp_qs_create_stitch_chn(unsigned int channel, int base);
int isp_qs_get_max_exp_for_fps(int index, int fps, int *max_exp, u32 *scaled_exp);
int isp_qs_get_slave_max_exp_for_fps_init(int index, u32 arg, u32 *result);
int isp_qs_get_ae_awb_convert_coef(int index, void *coef);
int config_ae_header_info(int index, u32 *header);
int isp_qs_get_cur_fps(int index, u32 *fps);
int isp_qs_light_sensor_update_ae_awb(int dev_id, int base, void *ae_para);
int isp_quick_start_ioctl(int base, unsigned int cmd, unsigned long arg);
void *get_v4l2_ptr(int device, int channel, int base);
int vi_dev_release_frame_by_ispframe(int device, int channel, unsigned long arg);
ssize_t ak_quick_start_write(struct file *file, const char __user *buffer, size_t count, loff_t *position);
ssize_t ak_quick_start_read(struct file *file, char __user *buffer, size_t count, loff_t *position);
int qs_venc_fill_config(void *output, const void *input);
int ak_quick_start_release(struct inode *inode, struct file *file);
int ak_quick_start_open(struct inode *inode, struct file *file);
void qs_npu_work_handler(struct work_struct *work);
void destroy_all_npu_channels(void);
void deinitialize_npu_module(void);
int ak_quick_start_remove(void);
void ak_qs_venc_rx_callback(void *arg, u32 *msg);
int qs_read_dss_from_file(u8 *image, const char *path);
int isp_quick_start_vi_main(int device, int base);
int qs_npu_probe_init(u32 base);
void qs_npu_init_work_handler(void);
void qs_npu_remove_cleanup(void);
int dss_get_qs_vi_info(int base, int index);
int dss_qs_vi_info_get_vi_chn_info(int base, int index);
int dss_get_qs_vi_dev_fastae_info(int base, int index);
int isp_get_qs_vi_drv_ctx(int base, int index);
int reset_crop(int device);
void print_ae_awb_dynamic_map_policy(u32 *policy);
int quick_start_venc_get_chn(void *priv, int channel);
int quick_start_venc_main(int base);
int ak_qs_dss_info_ioctl_part1(void *priv, unsigned int cmd, unsigned long arg);
int ak_qs_dss_info_ioctl_part2(void *priv, unsigned int cmd, unsigned long arg);
long ak_quick_start_ioctl(struct file *file, unsigned int cmd, unsigned long arg);
void print_image_header(u32 *header);
void printf_fast_ae_status(const unsigned int *status, int index);
int print_ipip_vi_dev_status(u8 *status, int index);
int qs_get_dss_vi_dev_enable_num(u8 *base);
int print_ircut_led_status(u8 *status, int index);
int qs_get_dss_vi_chn_stitch(char *dev);
int ak_qs_save_cur_ircut_led_status(void *dst, void *src);
int ak_quick_start_probe(struct platform_device *pdev);
int binning_ae_to_normal(u32 *settings, u32 *map, const u8 *ae, u16 *out);
int ae_transform(u32 *settings, u16 *ae, u16 *out);
int cis_slave_ae_adjust_cascade_gain(u16 *ae, u32 max_exp, u32 max_again, u32 max_dgain, u16 max_isp_gain);
u32 npu_is_initialized(void);
u32 npu_is_channel_active(u32 channel);
int npu_module_init(void);
int npu_create_channel(u32 channel, u32 arg2, char *path);
int npu_destroy_channel(u32 channel);
int npu_process(u32 channel, u32 virt_addr, u32 phys_addr, void *output, u32 width, u32 height);
int npu_module_deinit(void);
void dss_debug_print_nb_value(const int *info, const char *name);
void dss_debug_print_pwm(const int *info, const char *name);
void print_vi_info_detail(const void *info, unsigned int index);
int copy_dss_info_memberwise(const void *src, void *dst);
void print_ak_qs_dss_info(void *info);
void print_dss_info_brief(void *dss_info);
void print_vi_device_detail(const void *info, unsigned int index);
int dss_value_is_valid(int value);
int get_check_sum(const u8 *data, int len);
int ak_image_get_qs_hsum(u8 *image);
int ak_image_get_qs_dsum(u8 *image);
int qs_write_dss_to_flash(void *data);
int __init init_module(void);
void __exit cleanup_module(void);

bool is_hw_photosensitivity_enable(int base, int index)
{
	int vi_info = dss_get_qs_vi_info(base, index);
	unsigned int mode = *(unsigned int *)(vi_info + 0x88);

	return mode - 2U < 2;
}

int disable_hw_sensor(int base, int index)
{
	int vi_info = dss_get_qs_vi_info(base, index);
	unsigned int *mode = (unsigned int *)(vi_info + 0x88);

	*mode &= ~2U;
	return 0;
}

bool is_soft_sensor_enable(int base, int index)
{
	int vi_info = dss_get_qs_vi_info(base, index);

	return *(unsigned int *)(vi_info + 0x88) < 2;
}

void qs_lc_set_irfeed(int channel, int on_off, u32 value)
{
	u8 *priv = *(u8 **)&isp_quick_priv;
	u32 light_index = *(u32 *)(priv + channel * 0x210 + 0x80);
	u32 *gpio_number;

	if (light_index > 3)
		return;

	if (on_off == 0) {
		gpio_number = (u32 *)(priv + light_index * 0x20 + 0xe58);
		*(u32 *)(priv + light_index * 0x10 + 0x85b8) = value;
	} else {
		gpio_number = (u32 *)(priv + (light_index + 0x72) * 0x20 + 8);
		*(u32 *)(priv + (light_index + 0x85b) * 0x10) = value;
	}

	if (*gpio_number < 0x200) {
		gpiod_direction_output_raw(gpio_to_desc(*gpio_number), value);
		printk("\0016light_gpio_nr = %d, on_off = %d \n",
		       *gpio_number, value);
	}
}

void qs_lc_set_ircut(int channel, int arg2, int mode, int arg4)
{
	u8 *priv = isp_quick_priv;
	u32 index = *(u32 *)(priv + channel * 0x210 + 0x7c);
	u8 *entry;
	u32 gpio;
	int *state;
	struct task_struct *task;

	if (index > 3)
		return;
	entry = priv + index * 0x10;
	gpio = *(u32 *)(entry + 0xe04);
	state = (int *)(priv + index * 0xc + 0x8580);
	if (gpio < 512 && *(u32 *)(entry + 0xe0c) < 512 &&
	    *state >= 0 && arg4 > 0)
		return;
	if (*state == mode)
		return;
	*state = mode;
	if (mode == 0) {
		if (gpio < 512)
			gpiod_direction_output_raw(gpio_to_desc(gpio), *(u32 *)(entry + 0xe08) == 0);
		gpio = *(u32 *)(entry + 0xe0c);
		if (gpio < 512)
			gpiod_direction_output_raw(gpio_to_desc(gpio), *(u32 *)(entry + 0xe10));
	} else if (arg2 != 1) {
		if (gpio < 512) {
			printk("\0013set to night mode  %d \n", gpio);
			gpiod_direction_output_raw(gpio_to_desc(*(u32 *)(entry + 0xe04)), *(u32 *)(entry + 0xe08));
		}
		gpio = *(u32 *)(entry + 0xe0c);
		if (gpio < 512)
			gpiod_direction_output_raw(gpio_to_desc(gpio), *(u32 *)(entry + 0xe10) == 0);
	}
	task = kthread_create_on_node((int (*)(void *))timeout_entry, priv + channel * 0x210 + 4, -1, "timeout_entry");
	if (!IS_ERR(task))
		wake_up_process(task);
}

void isp_quick_start_restore_ircut(int channel)
{
	u8 *priv = *(u8 **)&isp_quick_priv;
	u32 light_index = *(u32 *)(priv + channel * 0x210 + 0x7c);
	u8 *state;
	u32 gpio_number;
	u32 value;

	if (light_index > 3)
		return;

	state = priv + light_index * 0x10;
	if (*(u32 *)(state + 0xe0c) > 0x1ff)
		return;

	gpio_number = *(u32 *)(state + 0xe04);
	if (gpio_number < 0x200) {
		value = *(u32 *)(state + 0xe08);
		gpiod_direction_output_raw(gpio_to_desc(gpio_number), value);
		if (*(u32 *)(state + 0xe0c) > 0x1ff)
			return;
	}

	gpio_number = *(u32 *)(state + 0xe0c);
	value = *(int *)(state + 0xe10) == 0;
	gpiod_direction_output_raw(gpio_to_desc(gpio_number), value);
}

int timeout_entry(u32 *arg)
{
	unsigned long deadline = jiffies + 11;

	printk("\0013wait ircut reset %lu0ms\n", deadline - jiffies);
	while (jiffies < deadline)
		msleep(10);

	isp_quick_start_restore_ircut(*arg);
	return 0;
}

int isp_quick_start_gpio_init(int channel)
{
	u8 *priv = isp_quick_priv;
	u8 *entry;
	u32 index, gpio, other;

	if (gpio_init_done[channel])
		return 0;
	gpio_init_done[channel] = 1;
	index = *(u32 *)(priv + channel * 0x210 + 0x7c);
	if (index < 4) {
		entry = priv + index * 0x10;
		gpio = *(u32 *)(entry + 0xe04);
		other = *(u32 *)(entry + 0xe0c);
		if (gpio < 512) {
			if (other >= 512)
				goto irfeed;
			gpiod_direction_output_raw(gpio_to_desc(gpio),
						   *(u32 *)(entry + 0xe08) == 0);
		} else {
			printk("\0013%s ircut_nb invalid!\n", "isp_quick_start_gpio_init");
		}
		if (other < 512)
			gpiod_direction_output_raw(gpio_to_desc(other),
						   *(u32 *)(entry + 0xe10) == 0);
	}
irfeed:
	index = *(u32 *)(priv + channel * 0x210 + 0x80);
	if (index < 4) {
		entry = priv + index * 0x20;
		gpio = *(u32 *)(entry + 0xe48);
		other = *(u32 *)(entry + 0xe58);
		if (gpio < 512)
			gpiod_direction_output_raw(gpio_to_desc(gpio), 0);
		else
			printk("\0013%s irfeed_nb invalid!\n", "isp_quick_start_gpio_init");
		if (other < 512)
			gpiod_direction_output_raw(gpio_to_desc(other), 0);
		else
			printk("\0013%s whiteled_gpio invalid!\n", "isp_quick_start_gpio_init");
	}
	return 0;
}

int qs_lc_get_light_sensor_real_value(void *arg1, void *config, unsigned int *value)
{
	unsigned int adc_value;
	int channel = *(int *)((char *)config + 0xec4);

	adc_value = adc1_read_channel(channel);
	*value = adc_value;
	printk("\0016saradc: ain_index=%d, adc_value=%ld\n", channel,
	       (unsigned long)adc_value);
	return 0;
}

int isp_quick_start_mode_set(int channel, int env)
{
	u8 *priv = isp_quick_priv;
	u8 *ctx = (u8 *)isp_get_qs_vi_drv_ctx((int)priv, channel);
	int pre_mode = *(u8 *)(priv + channel * 0x1ccc + 0x2d74);
	int source, threshold, mode, irfeed, light_select;

	source = *(int *)(priv + channel * 0x210 + 0xa4);
	if (source == -1)
		source = *(int *)(priv + channel * 0x210 + 4);

	threshold = *(int *)(priv + channel * 0x210 + pre_mode * 4 + 0x9c);
	mode = threshold <= env;

	if (source != *(int *)(priv + channel * 0x210 + 4)) {
		u32 index = *(u32 *)(priv + source * 0x210 + 0x7c);

		if (index < 4)
			mode = *(int *)((u8 *)isp_quick_priv + index * 0xc + 0x8580);
	}

	printk("\0016curing_day_night_mode:%d, env:%d, night_threshold:%d, pre_mode:%d\r\n",
	       mode, env, threshold, pre_mode);

	light_select = *(int *)(priv + channel * 0x210 + 0x98);
	if (light_select == 2) {
		irfeed = mode;
		mode = 0;
	} else if (light_select == 3) {
		if (*(int *)(ctx + 0x1c2c) == 1)
			return mode;
		irfeed = 1;
	} else if (light_select == 4) {
		irfeed = 1;
	} else {
		irfeed = mode;
	}

	printk("\0016 %s, night_mode_light_select:%d\r\n", "isp_quick_start_mode_set",
	       light_select);

	if (!is_hw_photosensitivity_enable((int)isp_quick_priv, channel))
		qs_lc_set_ircut(channel, *(int *)(priv + channel * 0x210 + 0x98), mode, 0);

	printk("\0016 %s pre_mode:%d, curing_day_night_mode:%d\r\n",
	       "isp_quick_start_mode_set", pre_mode, mode);

	if (mode != pre_mode &&
	    isp_qs_load_cfg(channel, (int)isp_quick_priv, mode) == -1) {
		printk("\0013 %s isp_qs_load_cfg fail\r\n", "isp_quick_start_mode_set");
		return -1;
	}

	if (!is_hw_photosensitivity_enable((int)isp_quick_priv, channel))
		qs_lc_set_irfeed(channel, *(int *)(priv + channel * 0x210 + 0x98), irfeed);

	return mode;
}

void ak_qs_ircut_led_info_init(void *priv)
{
	u8 *ircut_state = (u8 *)priv + 0x2d74;
	u32 *led_info = (u32 *)((u8 *)priv + 0x8580);
	u32 *led_info_end = (u32 *)((u8 *)priv + 0x85b0);
	u32 *gpio_info;

	while (led_info != led_info_end) {
		led_info[0] = *ircut_state;
		led_info[1] = 0xffffffff;
		led_info[2] = 0xffffffff;
		ircut_state += 0x1ccc;
		led_info += 3;
	}

	for (gpio_info = led_info_end;
	     gpio_info != (u32 *)((u8 *)priv + 0x85f0);
	     gpio_info += 4) {
		gpio_info[0] = 0xffffffff;
		gpio_info[1] = 0xffffffff;
		gpio_info[2] = 0xffffffff;
		gpio_info[3] = 0xffffffff;
	}
}

struct file *venc_dev_open_file(const char *path)
{
	struct file *file = filp_open(path, 2, 0);

	if (!file || IS_ERR(file)) {
		printk("\0013%s filp_open failed, %s\n", "venc_dev_open", path);
		return NULL;
	}
	return file;
}

/* Calls a file's ioctl with kernel pointers. */
int _venc_ioctl(struct file *file, unsigned int cmd, unsigned long arg)
{
	mm_segment_t old_fs = get_fs();
	int ret;

	set_fs(KERNEL_DS);
	ret = vfs_ioctl(file, cmd, arg);
	if (ret < 0) {
		printk("\0013%s, cmd=%d ,ret = %d !\n", "_venc_ioctl", cmd, ret);
		ret = -1;
	}
	set_fs(old_fs);
	return ret;
}

int qs_venc_chn_open(const char *path, void *config, int pool_kb)
{
	struct {
		u32 pool[7];
		u32 size;
		u8 query[0x54];
	} data;
	u8 *cfg = config, *entry;
	struct file *file;
	u32 sum = 0, i;
	int channel, ret, product;
	u16 width, height;

	memset(data.query, 0, sizeof(data.query));
	width = *(u16 *)(cfg + 0xc);
	height = *(u16 *)(cfg + 0xe);
	memset(data.pool, 0, 0x20);
	if (!*(struct file **)g_venc_dev) {
		*(struct file **)g_venc_dev = venc_dev_open_file("/dev/venc");
		if (!*(struct file **)g_venc_dev) {
			printk("\0013%s %s failed\n", "qs_venc_chn_open", "/dev/venc");
			return -1;
		}
		__memzero(g_venc_dev + 4, 0x280);
		channel = 0;
	} else {
		channel = 2;
	}
	file = venc_dev_open_file(path);
	if (!file) {
		printk("\0013%s g_venc_fd null\n", "qs_venc_chn_open");
		goto close_device;
	}
	entry = g_venc_dev + channel * 0xa0;
	*(struct file **)(entry + 4) = file;
	memcpy(entry + 8, cfg, 100);
	if (!*(struct file **)g_venc_dev) {
		printk("\0013Venc device not open !\n");
		goto query_failed;
	}
	*(u32 *)(data.query + 0) = *(u32 *)(cfg + 4);
	*(u32 *)(data.query + 4) = *(u32 *)(cfg + 8);
	*(u16 *)(data.query + 8) = *(u16 *)(cfg + 12);
	*(u16 *)(data.query + 10) = *(u16 *)(cfg + 14);
	*(u16 *)(data.query + 12) = 1;
	*(u16 *)(data.query + 14) = *(u16 *)(cfg + 0x34);
	*(u32 *)(data.query + 16) = *(u32 *)(cfg + 0x4c);
	*(u32 *)(data.query + 20) = *(u32 *)(cfg + 0x50);
	*(u32 *)(data.query + 24) = *(u32 *)(cfg + 0x54);
	data.query[28] = 1;
	data.query[29] = cfg[0x58];
	data.query[32] = cfg[0x5c];
	ret = _venc_ioctl(*(struct file **)g_venc_dev, 0x805456ec, (unsigned long)data.query);
	if (ret < 0)
		printk("\0013Query DMA info failed, ret = %d !\n", ret);
	if (ret) {
query_failed:
		printk("\0013get_req_dma_block err \n");
		goto close_file;
	}
	for (i = 0; i != *(u32 *)data.query; i++)
		sum += (*(u32 *)(data.query + 4 + i * 4) + 31) & ~31U;
	data.size = (sum + 31) & ~31U;
	data.pool[0] = 1;
	data.pool[1] = 0;
	ret = _venc_ioctl(file, 0x402056ed, (unsigned long)data.pool);
	if (ret < 0) {
		printk("\0013Venc [%d] Create INTERNAL_DMA_POOL failed!\n", channel);
		goto close_file;
	}
	entry = g_venc_dev + (channel ? 0x140 : 0);
	*(u32 *)(entry + 0x78) = data.pool[4];
	*(u32 *)(entry + 0x70) = data.pool[5];
	*(u32 *)(entry + 0x84) = 0;
	*(u32 *)(entry + 0x88) = channel;
	if (!pool_kb) {
		product = width * height * 3;
		*(u32 *)(entry + 0x98) = (((product < 0 ? product + 7 : product) >> 3) + 31U) & ~31U;
	} else {
		*(u32 *)(entry + 0x98) = (u32)pool_kb << 10;
	}
	printk("\0013Video encoder external dma pool size [%d]\n", *(u32 *)(entry + 0x98));
	data.size = *(u32 *)(entry + 0x98);
	data.pool[0] = 1;
	data.pool[1] = 1;
	ret = _venc_ioctl(file, 0x402056ed, (unsigned long)data.pool);
	if (ret < 0) {
		printk("\0013Venc [%d] Create DMA Pool failed!\n", channel);
		goto close_file;
	}
	*(u32 *)(entry + 0x94) = data.pool[4];
	*(u32 *)(entry + 0x8c) = data.pool[5];
	*(u32 *)(entry + 0x90) = data.pool[4];
	{
		const char *format = "\0013Alloc external dma memory [%d] bytes vaddr %p .\n";
		printk(format, data.size);
	}
	*(u32 *)(entry + 0xa0) = 1;
	if (!_venc_ioctl(file, 0x406456e0, (unsigned long)config))
		return channel;
	printk("\0013venc create chn err \n");
close_file:
	filp_close(file, NULL);
close_device:
	filp_close(*(struct file **)g_venc_dev, NULL);
	*(struct file **)g_venc_dev = NULL;
	return -1;
}

int qs_venc_strictlylimit_frameSize(int channel, int maxsize)
{
	u8 *dev = g_venc_dev + channel * 0xa0;
	int args[2] = { 0, 0 };
	s32 pixels;

	if (!maxsize)
		return 0;
	pixels = (u32)*(u16 *)(dev + 0x14) * *(u16 *)(dev + 0x16) * 3;
	if (maxsize < 0 || maxsize > (pixels < 0 ? pixels + 0x1fff : pixels) >> 13) {
		printk("\0013%s, maxsize error %d \n", "qs_venc_strictlylimit_frameSize", maxsize);
		return -1;
	}
	args[0] = channel;
	args[1] = maxsize;
	if (_venc_ioctl(*(struct file **)(dev + 4), 0x400856f7, (unsigned long)args)) {
		printk("\0013Encoder [%d] IOC_LIMIT_FRAME_SIZE fail\n", channel);
		return -3;
	}
	return 0;
}

/*
 * config is five words: vi channel id, vi device id, then three words that are
 * copied through. Nothing in the binary names those three.
 */
int qs_venc_bind_vi_chn(int channel, void *config)
{
	u32 *bind = config;
	struct {
		int channel;
		u8 vi_chn;
		u8 vi_dev;
		u32 field_8;
		u32 field_c;
		u32 field_10;
	} args = { 0 };

	if (!bind) {
		printk("\0013The param is NULL!\n");
		return -1;
	}
	args.channel = channel;
	args.vi_chn = bind[0];
	args.vi_dev = bind[1];
	args.field_8 = bind[2];
	args.field_c = bind[3];
	args.field_10 = bind[4];
	if (_venc_ioctl(*(struct file **)(g_venc_dev + channel * 0xa0 + 4),
			0x401456e1, (unsigned long)&args)) {
		printk("\0013Encoder [%d] bind vi chn[%d] fail\n", channel, bind[0]);
		return -1;
	}
	return 0;
}

int qs_venc_unbind_vi_chn(int channel)
{
	struct file *file = *(struct file **)(g_venc_dev + channel * 0xa0 + 4);
	int channel_arg = channel;

	if (_venc_ioctl(file, 0x400456f4, (unsigned long)&channel_arg)) {
		printk("\0013Encoder [%d] unbind vi chn  fail\n", channel);
		return -1;
	}
	return 0;
}

int qs_venc_bind_activate(int channel, int activate)
{
	struct file *file = *(struct file **)(g_venc_dev + channel * 0xa0 + 4);
	int channel_arg = channel;
	int ret;

	ret = _venc_ioctl(file, activate == 1 ? 0x400456e2 : 0x400456f5,
			  (unsigned long)&channel_arg);
	if (ret) {
		printk("\0013Encoder [%d] %s fail\n", channel_arg,
		       activate == 1 ? "start" : "stop");
		ret = -1;
	}
	file = *(struct file **)(g_venc_dev + channel * 0xa0 + 4);
	_venc_ioctl(file, 0x406456c7, activate == 1 ? 2 : 1);
	return ret;
}

int unlink_file(const char __user *pathname)
{
	return vfs_sys_unlink(pathname);
}

int qs_access(const char *path)
{
	struct file *file = filp_open(path, 2, 0);

	if (!file || IS_ERR(file)) {
		printk("\0013%s is not exist\r\n", path);
		return -1;
	}

	filp_close(file, NULL);
	return 0;
}

int kernel_select(void *entries, int count, unsigned int timeout_ms)
{
	struct poll_wqueues wait;
	long timeout = msecs_to_jiffies(timeout_ms);
	int i;

	poll_initwait(&wait);
	do {
		for (i = 0; i < count; i++) {
			char *entry = (char *)entries + i * 12;
			struct file *file = *(struct file **)entry;

			if (file && file->f_op->poll) {
				unsigned int events = file->f_op->poll(file, &wait.pt);
				*(u32 *)(entry + 8) = events;
				if (events & *(u32 *)(entry + 4)) {
					poll_freewait(&wait);
					return i;
				}
			}
		}
		wait.pt._qproc = NULL;
		timeout = schedule_timeout_interruptible(timeout);
	} while (timeout > 0 && !signal_pending(current));
	poll_freewait(&wait);
	return timeout == 0 ? -ETIMEDOUT : -ERESTARTSYS;
}

int vi_dev_get_sensor_id(int index, u32 *id)
{
	u32 control[2];
	mm_segment_t old_fs;
	int ret;

	if (!id) {
		printk("\0013id is null!\n");
		return -1;
	}
	if (IS_ERR_OR_NULL(g_sensor_fd[index])) {
		printk("\0013%s g_sensor_fd null\n", "vi_dev_get_sensor_id");
		return -1;
	}
	__memzero(control, sizeof(control));
	control[0] = 0x910001;
	old_fs = get_fs();
	set_fs(KERNEL_DS);
	ret = vfs_ioctl(g_sensor_fd[index], 0xc008561b, (unsigned long)control);
	if (ret)
		printk("\0013%s: VIDIOC_G_CTRL id=0x%X\n", "SENSOR", control[0]);
	set_fs(old_fs);
	*id = control[1];
	return ret;
}

int isp_qs_ioctl(int index, unsigned int command, void *arg2)
{
	unsigned int payload[51];
	mm_segment_t old_fs;
	int ret;

	memset(payload, 0, sizeof(payload));
	if (IS_ERR_OR_NULL(g_isp_fd[index])) {
		printk("\0013%s isp not open\n", "isp_qs_ioctl");
		return -1;
	}
	__memzero(payload, sizeof(payload));
	payload[0] = 1;
	payload[1] = command;
	payload[2] = (unsigned int)arg2;
	old_fs = get_fs();
	set_fs(KERNEL_DS);
	ret = vfs_ioctl(g_isp_fd[index], 0xc0cc5616, (unsigned long)payload);
	if (ret)
		printk("\0013err:cmd=0x%x,ret:%d\n", command, ret);
	set_fs(old_fs);
	return ret;
}

int isp_qs_set_exposure_attr(int index, void *arg2)
{
	return isp_qs_ioctl(index, 0x8004498a, arg2);
}

int isp_qs_get_exposure_attr(int index, void *arg2)
{
	return isp_qs_ioctl(index, 0x8004498b, arg2);
}

int isp_qs_get_ae_run_info(int index, void *arg2)
{
	return isp_qs_ioctl(index, 0x80044952, arg2);
}

int isp_qs_get_ae_stat_info(int index, void *arg2)
{
	return isp_qs_ioctl(index, 0x80044991, arg2);
}

int isp_qs_set_ae_init_info(int index, void *arg2)
{
	return isp_qs_ioctl(index, 0x40044980, arg2);
}

int isp_qs_get_sensor_ae_info(int index, void *arg2)
{
	return isp_qs_ioctl(index, 0x40044981, arg2);
}

int isp_qs_set_frame_rate(int index, void *arg2)
{
	return isp_qs_ioctl(index, 0x4004494e, arg2);
}

int isp_qs_get_frame_rate(int index, void *arg2)
{
	return isp_qs_ioctl(index, 0x8004494f, arg2);
}

int isp_qs_set_wb_attr(int index, void *arg2)
{
	return isp_qs_ioctl(index, 0x80044986, arg2);
}

int isp_qs_get_wb_attr(int index, void *arg2)
{
	return isp_qs_ioctl(index, 0x80044987, arg2);
}

int isp_qs_set_awb_ex_attr(int index, void *arg2)
{
	return isp_qs_ioctl(index, 0x40044973, arg2);
}

int isp_qs_get_awb_ex_attr(int index, void *arg2)
{
	return isp_qs_ioctl(index, 0x80044974, arg2);
}

int isp_qs_set_awb_calib_info(int index, void *arg2)
{
	return isp_qs_ioctl(index, 0x80044988, arg2);
}

int isp_qs_get_awb_calib_info(int index, void *arg2)
{
	return isp_qs_ioctl(index, 0x80044989, arg2);
}

int isp_qs_get_awb_stat_info(int index, void *arg2)
{
	return isp_qs_ioctl(index, 0x80044959, arg2);
}

int isp_qs_get_awb_run_info(int index, void *arg2)
{
	return isp_qs_ioctl(index, 0x80044990, arg2);
}

int isp_qs_set_af_attr(int index, void *arg2)
{
	return isp_qs_ioctl(index, 0x40044960, arg2);
}

int isp_qs_get_af_attr(int index, void *arg2)
{
	return isp_qs_ioctl(index, 0x80044961, arg2);
}

int isp_qs_get_af_stat_info(int index, void *arg2)
{
	return isp_qs_ioctl(index, 0x80044962, arg2);
}

int isp_qs_set_blc_attr(int index, void *arg2)
{
	return isp_qs_ioctl(index, 0x40044902, arg2);
}

int isp_qs_get_blc_attr(int index, void *arg2)
{
	return isp_qs_ioctl(index, 0x80044901, arg2);
}

int isp_qs_set_lsc_attr(int index, void *arg2)
{
	return isp_qs_ioctl(index, 0x40044904, arg2);
}

int isp_qs_get_lsc_attr(int index, void *arg2)
{
	return isp_qs_ioctl(index, 0x80044903, arg2);
}

int isp_qs_set_raw_lut_attr(int index, void *arg2)
{
	return isp_qs_ioctl(index, 0x4004490a, arg2);
}

int isp_qs_get_raw_lut_attr(int index, void *arg2)
{
	return isp_qs_ioctl(index, 0x80044909, arg2);
}

int isp_qs_set_dpc_attr(int index, void *arg2)
{
	return isp_qs_ioctl(index, 0x40044910, arg2);
}

int isp_qs_get_dpc_attr(int index, void *arg2)
{
	return isp_qs_ioctl(index, 0x8004490f, arg2);
}

int isp_qs_set_nr1_attr(int index, void *arg2)
{
	return isp_qs_ioctl(index, 0x4004490c, arg2);
}

int isp_qs_get_nr1_attr(int index, void *arg2)
{
	return isp_qs_ioctl(index, 0x8004490b, arg2);
}

int isp_qs_set_gb_attr(int index, void *arg2)
{
	return isp_qs_ioctl(index, 0x40044906, arg2);
}

int isp_qs_get_gb_attr(int index, void *arg2)
{
	return isp_qs_ioctl(index, 0x80044905, arg2);
}

int isp_qs_set_demo_attr(int index, void *arg2)
{
	return isp_qs_ioctl(index, 0x4004490e, arg2);
}

int isp_qs_get_demo_attr(int index, void *arg2)
{
	return isp_qs_ioctl(index, 0x8004490d, arg2);
}

int isp_qs_set_ccm_attr(int index, void *arg2)
{
	return isp_qs_ioctl(index, 0x40044912, arg2);
}

int isp_qs_get_ccm_attr(int index, void *arg2)
{
	return isp_qs_ioctl(index, 0x80044911, arg2);
}

int isp_qs_set_rgb_gamma_attr(int index, void *arg2)
{
	return isp_qs_ioctl(index, 0x4004491a, arg2);
}

int isp_qs_get_rgb_gamma_attr(int index, void *arg2)
{
	return isp_qs_ioctl(index, 0x80044919, arg2);
}

int isp_qs_set_rgb2yuv_attr(int index, void *arg2)
{
	return isp_qs_ioctl(index, 0x4004493f, arg2);
}

int isp_qs_get_rgb2yuv_attr(int index, void *arg2)
{
	return isp_qs_ioctl(index, 0x80044940, arg2);
}

int isp_qs_set_contrast_attr(int index, void *arg2)
{
	return isp_qs_ioctl(index, 0x40044939, arg2);
}

int isp_qs_get_contrast_attr(int index, void *arg2)
{
	return isp_qs_ioctl(index, 0x8004493a, arg2);
}

int isp_qs_set_lce_attr(int index, void *arg2)
{
	return isp_qs_ioctl(index, 0x8004498e, arg2);
}

int isp_qs_get_lce_attr(int index, void *arg2)
{
	return isp_qs_ioctl(index, 0x8004498f, arg2);
}

int isp_qs_set_Y_gamma_attr(int index, void *arg2)
{
	return isp_qs_ioctl(index, 0x40044975, arg2);
}

int isp_qs_get_Y_gamma_attr(int index, void *arg2)
{
	return isp_qs_ioctl(index, 0x80044976, arg2);
}

int isp_qs_set_wdr_attr(int index, void *arg2)
{
	return isp_qs_ioctl(index, 0x4004491b, arg2);
}

int isp_qs_get_wdr_attr(int index, void *arg2)
{
	return isp_qs_ioctl(index, 0x8004491c, arg2);
}

int isp_qs_set_saturation_attr(int index, void *arg2)
{
	return isp_qs_ioctl(index, 0x4004493b, arg2);
}

int isp_qs_get_saturation_attr(int index, void *arg2)
{
	return isp_qs_ioctl(index, 0x8004493c, arg2);
}

int isp_qs_set_3d_nr_attr(int index, void *arg2)
{
	return isp_qs_ioctl(index, 0x4004492f, arg2);
}

int isp_qs_get_3d_nr_attr(int index, void *arg2)
{
	return isp_qs_ioctl(index, 0x80044930, arg2);
}

int isp_qs_set_3d_nr_ref_attr(int index, void *arg2)
{
	return isp_qs_ioctl(index, 0x40044967, arg2);
}

int isp_qs_get_3d_nr_ref_attr(int index, void *arg2)
{
	return isp_qs_ioctl(index, 0x80044968, arg2);
}

int isp_qs_get_3d_nr_stat_info(int index, void *arg2)
{
	return isp_qs_ioctl(index, 0x80044970, arg2);
}

int isp_qs_get_3d_nr_ref_size(int index, void *arg2)
{
	return isp_qs_ioctl(index, 0x80044985, arg2);
}

int isp_qs_set_sharp_attr(int index, void *arg2)
{
	return isp_qs_ioctl(index, 0x40044925, arg2);
}

int isp_qs_get_sharp_attr(int index, void *arg2)
{
	return isp_qs_ioctl(index, 0x80044926, arg2);
}

int isp_qs_set_sharp_ex_attr(int index, void *arg2)
{
	return isp_qs_ioctl(index, 0x40044927, arg2);
}

int isp_qs_get_sharp_ex_attr(int index, void *arg2)
{
	return isp_qs_ioctl(index, 0x80044928, arg2);
}

int isp_qs_set_fcs_attr(int index, void *arg2)
{
	return isp_qs_ioctl(index, 0x40044936, arg2);
}

int isp_qs_get_fcs_attr(int index, void *arg2)
{
	return isp_qs_ioctl(index, 0x80044935, arg2);
}

int isp_qs_set_nr2_attr(int index, void *arg2)
{
	return isp_qs_ioctl(index, 0x4004492b, arg2);
}

int isp_qs_get_nr2_attr(int index, void *arg2)
{
	return isp_qs_ioctl(index, 0x8004492c, arg2);
}

int isp_qs_set_uvnr_attr(int index, void *arg2)
{
	return isp_qs_ioctl(index, 0x4004497d, arg2);
}

int isp_qs_get_uvnr_attr(int index, void *arg2)
{
	return isp_qs_ioctl(index, 0x8004497e, arg2);
}

int isp_qs_set_hue_attr(int index, void *arg2)
{
	return isp_qs_ioctl(index, 0x40044977, arg2);
}

int isp_qs_get_hue_attr(int index, void *arg2)
{
	return isp_qs_ioctl(index, 0x80044978, arg2);
}

int isp_qs_set_effect_attr(int index, void *arg2)
{
	return isp_qs_ioctl(index, 0x40044941, arg2);
}

int isp_qs_get_effect_attr(int index, void *arg2)
{
	return isp_qs_ioctl(index, 0x80044942, arg2);
}

int isp_qs_set_main_chan_mask_area(int index, void *arg2)
{
	return isp_qs_ioctl(index, 0x4004495a, arg2);
}

int isp_qs_get_main_chan_mask_area(int index, void *arg2)
{
	return isp_qs_ioctl(index, 0x8004495b, arg2);
}

int isp_qs_set_sub_chan_mask_area(int index, void *arg2)
{
	return isp_qs_ioctl(index, 0x40044965, arg2);
}

int isp_qs_get_sub_chan_mask_area(int index, void *arg2)
{
	return isp_qs_ioctl(index, 0x80044966, arg2);
}

int isp_qs_set_main_mask_color(int index, void *arg2)
{
	return isp_qs_ioctl(index, 0x80044992, arg2);
}

int isp_qs_get_main_mask_color(int index, void *arg2)
{
	return isp_qs_ioctl(index, 0x80044993, arg2);
}

int isp_qs_set_sub_mask_color(int index, void *arg2)
{
	return isp_qs_ioctl(index, 0x80044994, arg2);
}

int isp_qs_get_sub_mask_color(int index, void *arg2)
{
	return isp_qs_ioctl(index, 0x80044995, arg2);
}

int isp_qs_set_main_chan_draw_area(int index, void *arg2)
{
	return isp_qs_ioctl(index, 0x80044996, arg2);
}

int isp_qs_get_main_chan_draw_area(int index, void *arg2)
{
	return isp_qs_ioctl(index, 0x80044997, arg2);
}

int isp_qs_set_sub_chan_draw_area(int index, void *arg2)
{
	return isp_qs_ioctl(index, 0x80044998, arg2);
}

int isp_qs_get_sub_chan_draw_area(int index, void *arg2)
{
	return isp_qs_ioctl(index, 0x80044999, arg2);
}

int isp_qs_set_main_chan_draw_info(int index, void *arg2)
{
	return isp_qs_ioctl(index, 0x8004499a, arg2);
}

int isp_qs_get_main_chan_draw_info(int index, void *arg2)
{
	return isp_qs_ioctl(index, 0x8004499b, arg2);
}

int isp_qs_set_sub_chan_draw_info(int index, void *arg2)
{
	return isp_qs_ioctl(index, 0x8004499c, arg2);
}

int isp_qs_get_sub_chan_draw_info(int index, void *arg2)
{
	return isp_qs_ioctl(index, 0x8004499d, arg2);
}

int isp_qs_Sensor_Set_Reg(int index, void *arg2)
{
	return isp_qs_ioctl(index, 0x4004496b, arg2);
}

int isp_qs_Sensor_Get_Reg(int index, void *arg2)
{
	return isp_qs_ioctl(index, 0x8004496c, arg2);
}

int isp_qs_Set_User_Params(int index, void *arg2)
{
	return isp_qs_ioctl(index, 0x4004496d, arg2);
}

int isp_qs_set_misc_attr(int index, void *arg2)
{
	return isp_qs_ioctl(index, 0x4004496e, arg2);
}

int isp_qs_get_misc_attr(int index, void *arg2)
{
	return isp_qs_ioctl(index, 0x8004496f, arg2);
}

int isp_qs_set_isp_capturing(int index, int capturing)
{
	return isp_qs_ioctl(index, 0x40044972, &capturing);
}

int isp_qs_Set_Flip_Mirror(int index, void *arg2)
{
	return isp_qs_ioctl(index, 0x40044979, arg2);
}

int isp_qs_Set_Sensor_Fps(int index, void *arg2)
{
	return isp_qs_ioctl(index, 0x4004497a, arg2);
}

int isp_qs_set_sensor_fps_direct(int index, void *arg2)
{
	return isp_qs_ioctl(index, 0x800449b2, arg2);
}

int isp_qs_Set_pwm_and_Fps(int index, void *arg2)
{
	return isp_qs_ioctl(index, 0x800449a6, arg2);
}

int isp_qs_Get_Sensor_Fps(int index)
{
	unsigned int value = 0;

	isp_qs_ioctl(index, 0x8004497b, &value);
	/* Stock returns the value the ioctl wrote. */
	return value;
}

int isp_qs_Get_Sensor_Max_Fps(int index)
{
	unsigned int value = 0;

	isp_qs_ioctl(index, 0x800449b1, &value);
	/* Stock returns the value the ioctl wrote. */
	return value;
}

int isp_qs_Get_Work_Scene(int index)
{
	unsigned int value = 0;

	isp_qs_ioctl(index, 0x8004497c, &value);
	/* Stock returns the value the ioctl wrote. */
	return value;
}

int isp_qs_Set_Ae_Suspend(int index, void *arg2)
{
	return isp_qs_ioctl(index, 0x80044984, arg2);
}

int isp_qs_set_ex_zweight_attr(int index, void *arg2)
{
	return isp_qs_ioctl(index, 0x8004499e, arg2);
}

int isp_qs_get_ex_zweight_attr(int index, void *arg2)
{
	return isp_qs_ioctl(index, 0x8004499f, arg2);
}

int isp_qs_ae_work(int index, void *arg2)
{
	return isp_qs_ioctl(index, 0x800449a0, arg2);
}

int isp_qs_set_isp_mode(int index, void *arg2)
{
	return isp_qs_ioctl(index, 0x800449a1, arg2);
}

int isp_qs_switch_sensor(int index, int value)
{
	return isp_qs_ioctl(index, 0x800449a2, &value);
}

int isp_qs_reinit_sensor(int index, int value)
{
	return isp_qs_ioctl(index, 0x800449a3, &value);
}

int isp_qs_standby_in_sensor(int index, int value)
{
	return isp_qs_ioctl(index, 0x800449a4, &value);
}

int isp_qs_standby_out_sensor(int index, int value)
{
	return isp_qs_ioctl(index, 0x800449a5, &value);
}

int isp_qs_standby_fsync_sensor(int index, int value)
{
	return isp_qs_ioctl(index, 0x800449a8, &value);
}

int isp_qs_standby_nigth_info(int index, void *arg2)
{
	return isp_qs_ioctl(index, 0x800449a7, arg2);
}

int isp_qs_get_bining_info_from_sensor(int index, void *arg2)
{
	return isp_qs_ioctl(index, 0x800449af, arg2);
}

int isp_qs_set_normal_to_sensor(int index, void *arg2)
{
	return isp_qs_ioctl(index, 0x800449b0, arg2);
}

int isp_qs_check_3dnr_format_is_two(int dev_id, u8 *env)
{
	int env_id;

	if (*(u16 *)(env + 0x1a8) != 2)
		env_id = 0;
	else {
		for (env_id = 1; env_id < 16; env_id++)
			if (*(u16 *)(env + 0x348 + (env_id - 1) * 0x1a0) != 2)
				break;
		if (env_id == 16)
			return 0;
	}
	printk("\0013The 3DNR refFrame_format in env [%d] of dev [%d] must be format 2, cur is [%d]!\n",
	       env_id, dev_id, *(u16 *)(env + (env_id + 1) * 0x1a0 + 8));
	return -1;
}

int isp_sensor_ioctl(int index, unsigned int command, void *arg2)
{
	mm_segment_t old_fs;
	int ret;

	if (!arg2)
		return -1;
	if (IS_ERR_OR_NULL(g_sensor_fd[index])) {
		printk("\0013%s g_video_fd[chn_id] NULL!\n", "isp_sensor_ioctl");
		return -1;
	}
	old_fs = get_fs();
	set_fs(KERNEL_DS);
	ret = vfs_ioctl(g_sensor_fd[index], command, (unsigned long)arg2);
	if (ret)
		printk("\0013sys_ioctl cmd=0x%x fail\n", command);
	set_fs(old_fs);
	return ret;
}

int vi_dev_load_sensor_conf(int index, void *arg2)
{
	return isp_sensor_ioctl(index, 0x40085301, arg2);
}

int isp_set_attr(int index, unsigned int id, void *attr, size_t size)
{
 u8 *copy, *nr;
 int ret;

 if (!attr) {
  printk("\0013param err\n");
  return -1;
 }
 if (id < 24 && Isp_module_len[id] != size) {
  printk("\0013size err\n");
  return -1;
 }
 copy = kmalloc(size, GFP_KERNEL);
 memcpy(copy, attr, size);
 switch (id) {
 case 0: ret = isp_qs_set_blc_attr(index, copy + 4); break;
 case 1: ret = isp_qs_set_lsc_attr(index, copy + 4); break;
 case 2: ret = isp_qs_set_raw_lut_attr(index, copy + 4); break;
 case 3:
  ret = isp_qs_set_nr1_attr(index, copy + 4);
  ret |= isp_qs_set_nr2_attr(index, copy + 0xbfc);
  ret |= isp_qs_set_uvnr_attr(index, copy + 0xfdc);
  break;
 case 4:
  nr = kzalloc(0x1c0c, GFP_KERNEL);
  memcpy(nr + 4, copy + 8, 0x1a0);
  memcpy(nr + 0x1a4, copy + 0x1a8, 0x1a00);
  *(u32 *)nr = *(u32 *)(copy + 4);
  ret = isp_qs_set_3d_nr_attr(index, nr);
  kfree(nr);
  break;
 case 5: ret = isp_qs_set_gb_attr(index, copy + 4); break;
 case 6: ret = isp_qs_set_demo_attr(index, copy + 4); break;
 case 7: ret = isp_qs_set_rgb_gamma_attr(index, copy + 4); break;
 case 8: ret = isp_qs_set_ccm_attr(index, copy + 4); break;
 case 9: ret = isp_qs_set_fcs_attr(index, copy + 4); break;
 case 10: ret = isp_qs_set_wdr_attr(index, copy + 4); break;
 case 11:
  ret = isp_qs_set_sharp_attr(index, copy + 4);
  ret |= isp_qs_set_sharp_ex_attr(index, copy + 0xb5fc);
  break;
 case 12: ret = isp_qs_set_saturation_attr(index, copy + 4); break;
 case 13: ret = isp_qs_set_contrast_attr(index, copy + 4); break;
 case 14: ret = isp_qs_set_rgb2yuv_attr(index, copy + 4); break;
 case 15: ret = isp_qs_set_effect_attr(index, copy + 4); break;
 case 16: ret = isp_qs_set_dpc_attr(index, copy + 4); break;
 case 17: ret = isp_qs_set_lce_attr(index, copy + 4); break;
 case 18: ret = isp_qs_set_af_attr(index, copy + 4); break;
 case 19:
  ret = isp_qs_set_wb_attr(index, copy + 4);
  ret |= isp_qs_set_awb_ex_attr(index, copy + 0x7e4);
  ret |= isp_qs_set_awb_calib_info(index, copy + 0x1be8);
  break;
 case 20:
  ret = isp_qs_set_exposure_attr(index, copy + 4);
  ret |= isp_qs_set_frame_rate(index, copy + 0x724);
  break;
 case 21: ret = isp_qs_set_misc_attr(index, copy + 4); break;
 case 22: ret = isp_qs_set_Y_gamma_attr(index, copy + 4); break;
 case 23: ret = isp_qs_set_hue_attr(index, copy + 4); break;
 case 29:
  isp_qs_set_frame_rate(index, copy);
  /* Stock returns an error even if the setter succeeds. */
  ret = -1;
  break;
 default:
  printk("\0013param err\n");
  ret = -1;
  break;
 }
 kfree(copy);
 return ret;
}

int isp_qs_set_fps_max_exptime(int base)
{
 u8 *ctx = (u8 *)isp_get_qs_vi_drv_ctx(base, 0);
 int fps = *(int *)(ctx + 8), max_exp = *(int *)(ctx + 12);
 u32 exposure[0x720 / 4];
 if (!fps) { printk("\0013fps == 0\n"); return -1; }
 printk("\0013%s, fps:%d\n", "isp_qs_set_fps_max_exptime", fps);
 if (isp_qs_Set_Sensor_Fps(0, &fps) == -1) {
  printk("\0013isp_qs_Set_Sensor_Fps fail\n"); return -1;
 }
 isp_qs_get_exposure_attr(0, exposure);
 printk("\0016exp_type = %d, man_exp = %d, auto_exp = %d, new_exp = %d \n", exposure[2], exposure[3], exposure[7], max_exp);
 exposure[7] = max_exp;
 if (isp_qs_set_exposure_attr(0, exposure) == -1) {
  printk("\0013isp_qs_Set_Sensor_Fps fail\n"); return -1;
 }
 return 0;
}

int get_night_mode_fps_from_isp(int device, int base, u8 *buf, unsigned int buf_size, int use_subfile)
{
 int fastae = dss_get_qs_vi_dev_fastae_info(base, device);
 u32 offset = 0, result = 0;
 unsigned int i;
 u16 id = 0, length = 0;
 if (use_subfile) {
  offset = *(u32 *)(buf + 0x24);
  if (*(int *)(fastae + 0x10) == 1) {
   offset += *(u32 *)(buf + offset + 0x24);
   if (buf_size < offset + 0x200) {
    printk("\0013no third subfile. cfg_buf_size:%d. third subfile offset:%d\n", buf_size, offset);
    offset = 0;
   } else {
    printk("\0013headinfo.subfile_id:%d\n", buf[offset + 0x1f]);
    if (buf[offset + 0x1f] != 2)
     offset = 0;
   }
  }
 }
 offset += 0x200;
 for (i = 0; ; i++) {
  memcpy(&id, buf + offset, 2);
  memcpy(&length, buf + offset + 2, 2);
  if (id != (u16)i || length != Isp_module_len[i]) {
   printk("\0013checkdata1 module id error: %d != %d length: %d offset: %d \n", id != (u16)i ? (u16)i : id, id, length, offset);
   return -1;
  }
  if (id == 0x14)
   result = *(u32 *)(buf + offset + 0x724);
  else if ((u16)(i + 1) > 0x17)
   return result;
  offset += Isp_module_len[i];
 }
}

int qs_isp_3dnr_switch(int index, u8 *base, int enable)
{
	void *attr = base + index * 0x1ccc + 0x1160;
	void *copy;

	if (enable) {
		isp_qs_set_3d_nr_attr(index, attr);
		return 0;
	}
	isp_qs_get_3d_nr_attr(index, attr);
	copy = kmalloc(0x1c0c, GFP_KERNEL);
	if (!copy)
		return -1;
	memcpy(copy, attr, 0x1c0c);
	{
		u16 *field;

		for (field = (u16 *)((u8 *)copy + 0x1a4);
		     field != (u16 *)((u8 *)copy + 0x1ba4); field += 0xd0)
			*field = 0;
	}
	isp_qs_set_3d_nr_attr(index, copy);
	kfree(copy);
	return 0;
}

/*
 * The config file starts with a 0x200-byte head (+0x1f subfile id, +0x24
 * offset of the next subfile), followed by 24 ISP modules and the sensor
 * module. Each module starts with a u16 id and a u16 length.
 *
 * Uncertain: the names of the context words at +0x1c38 and +0x1c3c. From the
 * way they are filled, they hold the fps of the main file and of the night
 * subfile. The meaning of fastae +0x10 == 1 (use the third subfile) is known
 * only from the log strings.
 */
int isp_module_init(int device, int base, u8 *buf, unsigned int buf_size, int mode)
{
	struct {
		u16 count;
		void *data;
	} sensor_conf = { 0, NULL };
	struct fps_words {
		u32 word[6];
	};
	u8 head[0x200];
	u16 id = 0, length = 0, sensor_length = 0;
	u32 fps = 0;
	u32 subfile_offset, offset;
	unsigned int i;
	u8 *vi, *ctx, *module;
	int fastae, ret;

	vi = (u8 *)dss_get_qs_vi_info(base, device);
	fastae = dss_get_qs_vi_dev_fastae_info(base, device);
	ctx = (u8 *)isp_get_qs_vi_drv_ctx(base, device);

	memcpy(head, buf, sizeof(head));
	if (!mode) {
		subfile_offset = 0;
	} else {
		subfile_offset = *(u32 *)(head + 0x24);
		if (*(int *)(fastae + 0x10) == 1) {
			/* Stock does not check this offset against buf_size. */
			memset(head, 0, sizeof(head));
			memcpy(head, buf + subfile_offset, sizeof(head));
			subfile_offset += *(u32 *)(head + 0x24);
			if (subfile_offset + 0x200 > buf_size) {
				printk("\0013no third subfile. cfg_buf_size:%d. third subfile offset:%d\n",
				       buf_size, subfile_offset);
				subfile_offset = 0;
			} else {
				memset(head, 0, sizeof(head));
				memcpy(head, buf + subfile_offset, sizeof(head));
				printk("\0013headinfo.subfile_id:%d\n", head[0x1f]);
				if (head[0x1f] != 2)
					subfile_offset = 0;
			}
		}
	}

	offset = subfile_offset + 0x200;
	for (i = 0; i < 24; i++) {
		module = buf + offset;
		memcpy(&id, module, 2);
		memcpy(&length, buf + offset + 2, 2);
		if (id != (u16)i || length != Isp_module_len[i]) {
			printk("\0013dev%d checkdata1 module id error: %d != %d length: %d offset: %d \n",
			       device, (u16)i, id, length, offset);
			return -1;
		}

		if (id == 0x15) {
			/* misc attr: 2 in the vi info keeps the file's value */
			if (*(int *)(vi + 0x64) != 2)
				*(u16 *)(module + 0x16) = *(int *)(vi + 0x64);
			if (*(int *)(vi + 0x60) != 2)
				*(u16 *)(module + 0x18) = *(int *)(vi + 0x60);
			printk("\0013%s, mirror_en = %d ,flip_en =%d\n", "isp_module_init",
			       *(u16 *)(module + 0x16), *(u16 *)(module + 0x18));
		} else if (id == 0x14) {
			/* exposure attr, with the frame rate block at +0x724 */
			memcpy((u8 *)base + device * 0x73c + 0x85f0, module, 0x73c);
			*(struct fps_words *)(ctx + 8) = *(struct fps_words *)(module + 0x724);
		} else if (id == 4) {
			if (isp_qs_check_3dnr_format_is_two(device, module + 4) == -1) {
				printk("\0013 isp conf 3DNR format is 0 \r\n");
				*(u32 *)(ctx + 0x1cb8) = 0;
			} else {
				printk("\0013isp conf 3DNR format is 2 \r\n");
				*(u32 *)(ctx + 0x1cb8) = 1;
			}
		}

		if (isp_set_attr(device, i, module, Isp_module_len[i]) == -1)
			return -1;
		offset += Isp_module_len[i];
	}

	if (!mode) {
		*(u32 *)(ctx + 0x1c38) = *(u32 *)(ctx + 8);
		*(u32 *)(ctx + 0x1c3c) = get_night_mode_fps_from_isp(device, base, buf, buf_size, 1);
		fps = *(u32 *)(ctx + 0x1c38);
	} else {
		*(u32 *)(ctx + 0x1c38) = get_night_mode_fps_from_isp(device, base, buf, buf_size, 0);
		fps = *(u32 *)(ctx + 8);
		*(u32 *)(ctx + 0x1c3c) = fps;
	}
	if (isp_qs_Set_pwm_and_Fps(device, &fps)) {
		printk("\0013err: isp_qs_Set_pwm_and_Fps fail \n");
		return -1;
	}

	/* The sensor module is always taken from the main file, not the subfile. */
	offset -= subfile_offset;
	memcpy(&sensor_length, buf + offset + 2, 2);
	sensor_conf.count = sensor_length >> 2;
	sensor_conf.data = buf + offset + 4;
	printk("\0013before load_sensor_conf \n");
	ret = vi_dev_load_sensor_conf(device, &sensor_conf);
	printk("\0013after load_sensor_conf \n");
	return ret;
}

int isp_module_check_cfg(const void *cfgbuf, unsigned int *size)
{
	const u8 *buf = cfgbuf;
	unsigned int input_size, offset = 0, total = 0;
	u16 id = 0, length = 0;
	unsigned int i;

	if (!cfgbuf || !*size) {
		printk("\0013cfgbuf is null or size is 0, size:%u!\n", *size);
		return -1;
	}
	input_size = *size;
	for (i = 0; i < 24; i++) {
		/* Stock reads the header before checking the remaining size. */
		memcpy(&id, buf + offset, 2);
		memcpy(&length, buf + offset + 2, 2);
		if (id != i || length != Isp_module_len[i]) {
			printk("\0013data err!\n");
			return -1;
		}
		offset += length;
		total += length;
		if (input_size < offset) {
			printk("\0013size err:%u!\n", input_size);
			return -1;
		}
	}
	memcpy(&id, buf + offset, 2);
	if (id != 0x1c) {
		printk("\0013sensor id err!\n");
		return -1;
	}
	memcpy(&length, buf + offset + 2, 2);
	if (input_size < offset + length + 4) {
		printk("\0013size err:%u!\n", input_size);
		return -1;
	}
	*size = total + length + 4;
	return 0;
}

/*
 * Load the ISP config file of one sensor into its context, unless it is loaded
 * already, and apply it with isp_module_init().
 *
 * The context starts with the config buffer (+0) and its size (+4). Each
 * g_isp_config[] entry is a path; the byte at +0x100 caches its length. A
 * sensor with the same path as sensor 0 copies the buffer of sensor 0.
 *
 * Suspected vendor bugs, kept:
 *  - any filp_open() error other than -ENOENT is used as a file pointer;
 *  - the buffer of sensor 0 is copied without checking that it was loaded;
 *  - after a short read the freed buffer stays in the context, so the next call
 *    takes it for a loaded config.
 *
 * Uncertain: whether stock compares the two paths in an inlined helper of its
 * own; no string names one.
 */
int isp_qs_load_cfg(int index, int base, int mode)
{
	u8 **ctx = (u8 **)isp_get_qs_vi_drv_ctx(base, index);
	int *ctx_size = (int *)(ctx + 1);
	char *path;
	struct file *file;
	mm_segment_t old_fs;
	int len, ret;

	if (*ctx)
		goto init;

	path = g_isp_config[index];
	*(u8 *)(path + 0x100) = strlen(path);

	if (index) {
		const char *path0 = g_isp_config[0];
		int path_len = *(u8 *)(path0 + 0x100);

		if (path_len == *(u8 *)(path + 0x100)) {
			int i;

			for (i = 0; i < path_len; i++) {
				if (path0[i] != path[i])
					break;
			}
			if (i == path_len) {
				/* base + 0x1140 is the context of sensor 0. */
				*ctx_size = *(int *)(base + 0x1144);
				*ctx = kmalloc(*ctx_size + 0x10, GFP_KERNEL);
				if (!*ctx) {
					printk("\0013%s, malloc buf fail\n", "isp_qs_load_cfg");
					return -1;
				}
				memset(*ctx + *ctx_size, 0, 0x10);
				memcpy(*ctx, *(u8 **)(base + 0x1140), *ctx_size);
				goto init;
			}
		}
	}

	file = filp_open(path, O_RDONLY, 0);
	if ((long)file == -ENOENT || !file) {
		printk("\0013open %s failed\n", path);
		return -1;
	}

	/* Stock seeks to the end twice and uses the second result. */
	vfs_llseek(file, 0, SEEK_END);
	len = vfs_llseek(file, 0, SEEK_END);
	if (len == 0 || len == -1) {
		filp_close(file, NULL);
		printk("\0013open %s file lenth is error, file_size:%d\n", path, len);
		return -1;
	}
	vfs_llseek(file, 0, SEEK_SET);

	*ctx = kmalloc(len + 0x10, GFP_KERNEL);
	if (!*ctx) {
		printk("\0013%s, malloc buf fail\n", "isp_qs_load_cfg");
		filp_close(file, NULL);
		return -1;
	}
	memset(*ctx, 0, len + 0x10);

	old_fs = get_fs();
	set_fs(KERNEL_DS);
	ret = vfs_read(file, (char __user *)*ctx, len, &file->f_pos);
	if (ret != len) {
		kfree(*ctx);
		set_fs(old_fs);
		filp_close(file, NULL);
		printk("\0013read size %d failed, ret: %d\n", len, ret);
		return -1;
	}
	set_fs(old_fs);
	filp_close(file, NULL);
	*ctx_size = len;

init:
	if (isp_module_init(index, base, *ctx, *ctx_size, mode) == -1) {
		printk("\0013%s, isp_module_init fail\n", "isp_qs_load_cfg");
		return -1;
	}
	return 0;
}

int isp_qs_open(int index)
{
	char isp_name[17], sensor_name[17], video_name[16];
	int channel;

	memset(isp_name, 0, sizeof(isp_name));
	memset(sensor_name, 0, sizeof(sensor_name));
	memset(video_name, 0, sizeof(video_name));
	sprintf(isp_name, "/dev/isp-param-%d", index);
	if (IS_ERR_OR_NULL(g_isp_fd[index])) {
		printk("\0016isp_param_name:%s\r\n", isp_name);
		g_isp_fd[index] = filp_open(isp_name, 2, 0);
		if (IS_ERR_OR_NULL(g_isp_fd[index])) {
			printk("\0013%s filp_open failed, %s\n", "isp_qs_open", isp_name);
			return -1;
		}
		printk("\0016g_isp_fd[%d]:%p\r\n", index, g_isp_fd[index]);
	}
	sprintf(sensor_name, "/dev/v4l-subdev%d", index);
	if (IS_ERR_OR_NULL(g_sensor_fd[index])) {
		printk("\0016sensor_name:%s\r\n", sensor_name);
		g_sensor_fd[index] = filp_open(sensor_name, 2, 0);
		if (IS_ERR_OR_NULL(g_sensor_fd[index])) {
			printk("\0013%s filp_open failed, %s\n", "isp_qs_open", sensor_name);
			return -1;
		}
		printk("\0016g_sensor_fd[%d]:%p\r\n", index, g_sensor_fd[index]);
	}
	for (channel = 0; channel < 3; channel++) {
		sprintf(video_name, "/dev/video-%d-%d", index, channel);
		if (IS_ERR_OR_NULL(g_video_fd[index * 3 + channel])) {
			printk("\0016video_dev_name:%s\r\n", video_name);
			g_video_fd[index * 3 + channel] = filp_open(video_name, 2, 0);
			if (IS_ERR_OR_NULL(g_video_fd[index * 3 + channel])) {
				printk("\0013%s filp_open failed, %s\n", "isp_qs_open", video_name);
				return -1;
			}
		}
		printk("\0016g_video_fd[%d][%d]:%p\r\n", index, channel, g_video_fd[index * 3 + channel]);
	}
	return 0;
}

int isp_qs_close(int index)
{
	int channel;
	struct file **file;

	file = &g_isp_fd[index];
	if (!IS_ERR_OR_NULL(*file)) {
		if (filp_close(*file, NULL)) {
			printk("\0013%s close failed, isp-param-%d\n", "isp_qs_close", index);
			return -1;
		}
		*file = NULL;
	}
	file = &g_sensor_fd[index];
	if (!IS_ERR_OR_NULL(*file)) {
		if (filp_close(*file, NULL)) {
			printk("\0013%s close failed, v4l-subdev-%d\n", "isp_qs_close", index);
			return -1;
		}
		*file = NULL;
	}
	for (channel = 0; channel < 3; channel++) {
		file = &g_video_fd[index * 3 + channel];
		if (!IS_ERR_OR_NULL(*file)) {
			if (filp_close(*file, NULL)) {
				printk("\0013%s os_device_close failed, video-%d-%d\n", "isp_qs_close", index, channel);
				return -1;
			}
			*file = NULL;
		}
	}
	return 0;
}

int quick_start_get_misc_chn_attr(void *arg1, u8 *base)
{
	u8 *vi0 = (u8 *)dss_get_qs_vi_info((int)base, 0);
	u8 *vi1 = (u8 *)dss_get_qs_vi_info((int)base, 1);
	u8 *ctx0 = (u8 *)isp_get_qs_vi_drv_ctx((int)base, 0);
	u8 *ctx1 = (u8 *)isp_get_qs_vi_drv_ctx((int)base, 1);
	u32 size0 = *(u32 *)(vi0 + 0x68);
	u32 size1 = *(u32 *)(vi1 + 0x68);

	if (*(u32 *)(base + 0x1138) == 0 || size0 == size1) {
		*(u32 *)(ctx0 + 0x1cbc) = size0 << 10;
		*(u32 *)(ctx1 + 0x1cbc) = size1 << 10;
	} else {
		*(u32 *)(ctx0 + 0x1cbc) = 0;
		*(u32 *)(ctx1 + 0x1cbc) = 0;
		printk("\0016warring: two SENSOR config 3dnr size is diff, usr 3dnr defult\n");
	}
	printk("\0016qs_vi0_drv_ctx_p->set_3dnr_size:%d\r\n",
	       *(u32 *)(ctx0 + 0x1cbc));
	printk("\0016qs_vi1_drv_ctx_p->set_3dnr_size:%d\r\n",
	       *(u32 *)(ctx1 + 0x1cbc));
	return 0;
}

int isp_get_yuv_vaddr(int device, int channel, unsigned int *vaddr)
{
	unsigned int payload[51];
	mm_segment_t old_fs;
	int ret;

	memset(payload, 0, sizeof(payload));
	if (IS_ERR_OR_NULL(g_video_fd[device * 3 + channel])) {
		printk("\0013%s g_video_fd[chn_id] NULL!\n", "isp_get_yuv_vaddr");
		return -1;
	}
	__memzero(payload, sizeof(payload));
	payload[0] = 1;
	payload[1] = 0x308;
	payload[2] = (unsigned int)vaddr;
	old_fs = get_fs();
	set_fs(KERNEL_DS);
	ret = vfs_ioctl(g_video_fd[device * 3 + channel], 0xc0cc5616, (unsigned long)payload);
	set_fs(old_fs);
	if (ret) {
		printk("\0013isp_qs_dev_get_yuv_vaddr failed\n");
		return -1;
	}
	*vaddr = payload[2];
	printk("\0013vaddr [%x]\n", payload[2]);
	return 0;
}

int isp_qs_dev_get_sensor_crop(int index, int *width, int *height)
{
	u32 crop[11];
	mm_segment_t old_fs;
	int ret = -1;

	if (IS_ERR_OR_NULL(g_video_fd[index * 3])) {
		printk("\0013%s g_video_fd[chn_id] NULL!\n", "isp_qs_dev_get_sensor_crop");
		return -1;
	}
	old_fs = get_fs();
	set_fs(KERNEL_DS);
	crop[0] = 1;
	if (!vfs_ioctl(g_video_fd[index * 3], 0xc02c563a, (unsigned long)crop) && crop[4]) {
		*width = crop[3];
		*height = crop[4];
		ret = 0;
	}
	set_fs(old_fs);
	return ret;
}

int isp_3D_NR_create(int index, int base, int width, int height)
{
	u8 *ctx = (u8 *)isp_get_qs_vi_drv_ctx(base, index);
	int size;
	int pixels3 = height * width * 3;
	int frame_size = pixels3 / 2;
	int attr[6] = { 0 };

	dss_get_qs_vi_info(base, index);
	size = *(int *)(ctx + 0x1cbc);
	if (IS_ERR_OR_NULL(g_isp_fd[index])) {
		printk("\0013%s g_isp_fd[chn_id] NULL!\n", "isp_3D_NR_create");
		return -1;
	}
	if (size) {
		int minimum = frame_size * 7 / 10;

		if (size < minimum || size > pixels3) {
			printk("\0013The 3DNR mem_size[%d] is out of range [%d:%d] bytes,used default value!\n", size, minimum, pixels3);
			printk("\0013create set_3dnr_size:%d\r\n", 0);
		} else {
			printk("\0013create set_3dnr_size:%d\r\n", size);
			if (*(int *)(ctx + 0x1cb8))
				goto set_attr;
		}
	} else {
		printk("\0013create set_3dnr_size:%d\r\n", 0);
	}
	size = frame_size * 5 / 4 + 0x40;
set_attr:
	attr[0] = width;
	attr[1] = height;
	attr[2] = size;
	if (isp_qs_set_3d_nr_ref_attr(index, attr)) {
		printk("\0013%s isp_qs_set_3d_nr_ref_attr fail\n", "isp_3D_NR_create");
		return -1;
	}
	return 0;
}

int vi_dev_set_capture_mode(int device, int channel, unsigned int mode)
{
	unsigned int payload[51];
	mm_segment_t old_fs;
	int ret;

	memset(payload, 0, sizeof(payload));
	__memzero(payload, sizeof(payload));
	if (IS_ERR_OR_NULL(g_video_fd[device * 3 + channel])) {
		printk("\0013%s g_video_fd[chn_id] NULL!\n", "vi_dev_set_capture_mode");
		return -1;
	}
	payload[0] = 1;
	payload[1] = 0x10b;
	payload[2] = mode;
	old_fs = get_fs();
	set_fs(KERNEL_DS);
	ret = vfs_ioctl(g_video_fd[device * 3 + channel], 0xc0cc5616, (unsigned long)payload);
	set_fs(old_fs);
	if (ret) {
		printk("\0013Set capture mode failed\n");
		return -1;
	}
	printk("\0013Set capture mode [%d]\n", mode);
	return 0;
}

int vi_dev_set_quick_start(void)
{
	unsigned int payload[51];
	mm_segment_t old_fs;
	int ret;

	memset(payload, 0, sizeof(payload));
	__memzero(payload, sizeof(payload));
	if (IS_ERR_OR_NULL(g_video_fd[0])) {
		printk("\0013%s g_video_fd[chn_id] NULL!\n", "vi_dev_set_quick_start");
		return -1;
	}
	payload[0] = 1;
	payload[1] = 0x10c;
	payload[2] = 1;
	old_fs = get_fs();
	set_fs(KERNEL_DS);
	ret = vfs_ioctl(g_video_fd[0], 0xc0cc5616, (unsigned long)payload);
	set_fs(old_fs);
	if (ret) {
		printk("\0013Set quick start failed\n");
		return -1;
	}
	printk("\0016Set quick start [%d]\n", payload[2]);
	return 0;
}

int vi_dev_set_isp_3dnr_format_type(unsigned int format_type)
{
	unsigned int payload[51];
	mm_segment_t old_fs;
	int ret;

	memset(payload, 0, sizeof(payload));
	__memzero(payload, sizeof(payload));
	if (IS_ERR_OR_NULL(g_video_fd[0])) {
		printk("\0013%s g_video_fd[chn_id] NULL!\n", "vi_dev_set_isp_3dnr_format_type");
		return -1;
	}
	payload[0] = 1;
	payload[1] = 0x10c;
	payload[2] = format_type;
	old_fs = get_fs();
	set_fs(KERNEL_DS);
	ret = vfs_ioctl(g_video_fd[0], 0xc0cc5616, (unsigned long)payload);
	set_fs(old_fs);
	if (ret) {
		printk("\0013Set quick start failed\n");
		return -1;
	}
	printk("\0013Set quick start [%d]\n", payload[2]);
	return 0;
}

int vi_dev_set_chn_mode(int device, int channel, int mode, unsigned int slice_num, unsigned int block_num)
{
	unsigned int payload[51];
	mm_segment_t old_fs;
	int ret;

	memset(payload, 0, sizeof(payload));
	__memzero(payload, sizeof(payload));
	if (IS_ERR_OR_NULL(g_video_fd[device * 3 + channel])) {
		printk("\0013%s g_video_fd[chn_id] NULL!\n", "vi_dev_set_chn_mode");
		return -1;
	}
	payload[0] = 1;
	payload[1] = 0x103;
	payload[2] = mode;
	old_fs = get_fs();
	set_fs(KERNEL_DS);
	ret = vfs_ioctl(g_video_fd[device * 3 + channel], 0xc0cc5616, (unsigned long)payload);
	set_fs(old_fs);
	if (ret) {
		printk("\0013Set chn mode failed\n");
		return -1;
	}
	printk("\0013Set chn mode [%d]\n", mode);
	if (!mode)
		return 0;
	__memzero(payload, sizeof(payload));
	payload[0] = 1;
	payload[1] = 0x102;
	payload[2] = slice_num;
	old_fs = get_fs();
	set_fs(KERNEL_DS);
	ret = vfs_ioctl(g_video_fd[device * 3 + channel], 0xc0cc5616, (unsigned long)payload);
	set_fs(old_fs);
	if (ret) {
		printk("\0013Set chn slice num failed\n");
		return -1;
	}
	printk("\0013Set chn slice num [%d]\n", payload[2]);
	__memzero(payload, sizeof(payload));
	payload[0] = 1;
	payload[1] = 0x104;
	payload[2] = block_num;
	old_fs = get_fs();
	set_fs(KERNEL_DS);
	ret = vfs_ioctl(g_video_fd[device * 3 + channel], 0xc0cc5616, (unsigned long)payload);
	set_fs(old_fs);
	if (ret) {
		printk("\0013Set chn block num failed\n");
		return -1;
	}
	printk("\0013Set chn block num [%d]\n", payload[2]);
	return 0;
}

int vi_dev_set_crop_attr(int device, unsigned int left, unsigned int top,
			 unsigned int width, unsigned int height)
{
	unsigned int payload[51];
	mm_segment_t old_fs;
	int ret;

	memset(payload, 0, sizeof(payload));
	__memzero(payload, sizeof(payload));
	if (IS_ERR_OR_NULL(g_video_fd[device * 3])) {
		printk("\0013%s g_video_fd[chn_id] NULL!\n", "vi_dev_set_crop_attr");
		return -1;
	}
	payload[0] = 1;
	payload[1] = 0x101;
	payload[3] = left;
	payload[4] = top;
	payload[5] = width;
	payload[6] = height;
	old_fs = get_fs();
	set_fs(KERNEL_DS);
	ret = vfs_ioctl(g_video_fd[device * 3], 0xc0cc5616, (unsigned long)payload);
	if (ret)
		printk("\0013init CROP failed!\n");
	else
		printk("\0013init CROP succeedded! reset to CROP[%d, %d]\n", width, height);
	set_fs(old_fs);
	return ret ? -1 : 0;
}

int vi_dev_set_chn_crop(int device, int channel, int left, int top, int width, int height)
{
	u32 cap[11];
	u32 crop[5] = { 0 };
	mm_segment_t old_fs;
	int ret;

	memset(cap, 0, sizeof(cap));
	if (IS_ERR_OR_NULL(g_video_fd[device * 3 + channel])) {
		printk("\0013%s g_video_fd[chn_id] NULL!\n", "vi_dev_set_chn_crop");
		return -1;
	}
	cap[0] = 1;
	old_fs = get_fs();
	set_fs(KERNEL_DS);
	ret = vfs_ioctl(g_video_fd[device * 3 + channel], 0xc02c563a, (unsigned long)cap);
	if (ret) {
		printk("\0013GET CROP CAP failed!\n");
		ret = -1;
	} else {
		crop[0] = 1;
		crop[1] = left;
		crop[2] = top;
		crop[3] = width;
		crop[4] = height;
		ret = vfs_ioctl(g_video_fd[device * 3 + channel], 0x4014563c, (unsigned long)crop);
		if (ret) {
			printk("\0013init CROP failed!\n");
			ret = -1;
		} else {
			printk("\0016init CROP succeedded! reset to CROP[%d, %d]\n", crop[3], crop[4]);
			ret = 0;
		}
	}
	set_fs(old_fs);
	return ret;
}

int vi_dev_set_chn_res(int device, int channel, u32 width, u32 height)
{
	u32 format[51];
	mm_segment_t old_fs;
	int ret;

	if (IS_ERR_OR_NULL(g_video_fd[device * 3 + channel])) {
		printk("\0013%s g_video_fd[chn_id] NULL!\n", "vi_dev_set_chn_res");
		return -1;
	}
	memset(format, 0, sizeof(format));
	format[0] = 1;
	format[1] = width;
	format[2] = height;
	format[3] = channel == 2 ? 0x31424752 : 0x3231564e;
	format[4] = 4;
	old_fs = get_fs();
	set_fs(KERNEL_DS);
	ret = vfs_ioctl(g_video_fd[device * 3 + channel], 0xc0cc5605, (unsigned long)format);
	if (ret)
		printk("\0013VIDIOC_S_FMT fail\n");
	set_fs(old_fs);
	return ret;
}

int vi_dev_set_multi_mode(int device, int channel)
{
	unsigned int payload[51];
	mm_segment_t old_fs;
	int ret;

	memset(payload, 0, sizeof(payload));
	if (IS_ERR_OR_NULL(g_video_fd[device * 3 + channel])) {
		printk("\0013g_video_fd[%d][%d] == NULL\n", device, channel);
		return -1;
	}
	__memzero(payload, sizeof(payload));
	payload[0] = 1;
	payload[1] = 0x107;
	payload[2] = 1;
	old_fs = get_fs();
	set_fs(KERNEL_DS);
	ret = vfs_ioctl(g_video_fd[device * 3 + channel], 0xc0cc5616, (unsigned long)payload);
	if (ret)
		printk("\0013Set dev [%d] dual mode Failed\n", device);
	else
		printk("\0013Set dev [%d] dual mode\n", device);
	set_fs(old_fs);
	return ret ? -1 : 0;
}

int vi_dev_set_chn_buf_size(int device, int channel, unsigned int size)
{
	unsigned int payload[51];
	mm_segment_t old_fs;
	int ret;

	memset(payload, 0, sizeof(payload));
	if (IS_ERR_OR_NULL(g_video_fd[device * 3 + channel])) {
		printk("\0013g_video_fd[%d][%d] == NULL\n", device, channel);
		return -1;
	}
	__memzero(payload, sizeof(payload));
	payload[0] = 1;
	payload[1] = 0x109;
	payload[2] = size;
	old_fs = get_fs();
	set_fs(KERNEL_DS);
	ret = vfs_ioctl(g_video_fd[device * 3 + channel], 0xc0cc5616, (unsigned long)payload);
	if (ret)
		printk("\0013Set Chn [%d] buf size [%d] Failed\n", channel, size);
	else
		printk("\0016Set Chn [%d] buf size [%d]\n", channel, size);
	set_fs(old_fs);
	return ret ? -1 : 0;
}

int vi_dev_set_chn_stitch_mode(int device, int channel, unsigned int arg3,
			       unsigned int mode, unsigned int arg5, unsigned int arg6)
{
	unsigned int payload[51];
	mm_segment_t old_fs;
	int ret;

	memset(payload, 0, sizeof(payload));
	if (IS_ERR_OR_NULL(g_video_fd[device * 3 + channel])) {
		printk("\0013g_video_fd[%d][%d] == NULL\n", device, channel);
		return -1;
	}
	__memzero(payload, sizeof(payload));
	payload[0] = 1;
	payload[1] = 0x108;
	payload[2] = mode;
	payload[3] = arg5;
	payload[4] = arg3;
	payload[5] = arg6;
	old_fs = get_fs();
	set_fs(KERNEL_DS);
	ret = vfs_ioctl(g_video_fd[device * 3 + channel], 0xc0cc5616, (unsigned long)payload);
	if (ret)
		printk("\0013Set Chn [%d] stitch mode [%d] Failed\n", channel, mode);
	else
		printk("\0013Set Chn [%d] stitch mode [%d]\n", channel, mode);
	set_fs(old_fs);
	return ret ? -1 : 0;
}

int isp_qs_set_dual_frame_rate(int device, int channel, unsigned int frame_rate)
{
	unsigned int payload[51];
	mm_segment_t old_fs;
	int ret;

	memset(payload, 0, sizeof(payload));
	__memzero(payload, sizeof(payload));
	payload[0] = 1;
	payload[1] = 0x106;
	payload[2] = frame_rate;
	old_fs = get_fs();
	set_fs(KERNEL_DS);
	ret = vfs_ioctl(g_video_fd[device * 3 + channel], 0xc0cc5616,
			(unsigned long)payload);
	if (ret) {
		printk("\0013Set dev [%d] frame_rate [%d] Failed\n", device, frame_rate);
		/* Stock returns without restoring the address limit on failure. */
		return -1;
	}
	printk("\0013Set dev [%d] frame_rate [%d]\n", device, frame_rate);
	set_fs(old_fs);
	return 0;
}

int vi_dev_set_dual_mode(int device, int channel)
{
	unsigned int payload[51];
	mm_segment_t old_fs;
	int ret;

	memset(payload, 0, sizeof(payload));
	if (IS_ERR_OR_NULL(g_video_fd[device * 3 + channel])) {
		printk("\0013g_video_fd[%d][%d] == NULL\n", device, channel);
		return -1;
	}
	__memzero(payload, sizeof(payload));
	payload[0] = 1;
	payload[1] = 0x107;
	payload[2] = 1;
	old_fs = get_fs();
	set_fs(KERNEL_DS);
	ret = vfs_ioctl(g_video_fd[device * 3 + channel], 0xc0cc5616, (unsigned long)payload);
	if (ret)
		printk("\0013Set dev [%d] dual mode Failed\n", device);
	else
		printk("\0013Set dev [%d] dual mode\n", device);
	set_fs(old_fs);
	return ret ? -1 : 0;
}

int isp_qs_set_dev_attr(int device, int base, int width, int height)
{
	u8 *vi = (u8 *)dss_get_qs_vi_info(base, device);
	int *fastae = (int *)dss_get_qs_vi_dev_fastae_info(base, device);
	/* crop width, crop height */
	int binning[2] = { 0, 0 };

	if (!*(int *)(vi + 0x54))
		*(int *)(vi + 0x54) = width;
	if (!*(int *)(vi + 0x58))
		*(int *)(vi + 0x58) = height;
	if (*(int *)(vi + 0x4c) < 0)
		*(int *)(vi + 0x4c) = 0;
	if (*(int *)(vi + 0x50) < 0)
		*(int *)(vi + 0x50) = 0;
	if (width < *(int *)(vi + 0x54))
		*(int *)(vi + 0x54) = width;
	if (height < *(int *)(vi + 0x58))
		*(int *)(vi + 0x58) = height;

	if (*fastae && !isp_qs_get_bining_info_from_sensor(device, binning)) {
		*(int *)(vi + 0x54) = binning[0];
		*(int *)(vi + 0x58) = binning[1];
	}

	printk("\0016crop->width:%d\n", *(int *)(vi + 0x54));
	printk("\0016crop->height:%d\n", *(int *)(vi + 0x58));

	if (isp_3D_NR_create(device, base, width, height)) {
		printk("\0013isp_3D_NR_create failed!\n");
		return -1;
	}

	if (*(int *)(base + 0x1138)) {
		if (vi_dev_set_dual_mode(device, 0)) {
			printk("\0013vi_dev_set_dual_mode failed!\n");
			return -1;
		}
		isp_qs_set_dual_frame_rate(device, 0, *(u32 *)(vi + 0x5c));
	}

	if (vi_dev_set_crop_attr(device, *(u32 *)(vi + 0x4c), *(u32 *)(vi + 0x50),
				 *(u32 *)(vi + 0x54), *(u32 *)(vi + 0x58))) {
		printk("\0013vi_dev_set_crop_attr failed!\n");
		return -1;
	}
	return 0;
}

int isp_qs_set_chn_attr(int device, int base, int arg3)
{
 u8 *vi = (u8 *)dss_get_qs_vi_info(base, device);
 unsigned int channel, slices = 0;
 for (channel = 0; channel < 3; channel++) {
  u8 *info = (u8 *)dss_qs_vi_info_get_vi_chn_info((int)vi, channel);
  int width = *(int *)(info + 0x10), height = *(int *)(info + 0x14);
  int count = *(int *)(info + 0x18), crop_w = *(int *)(info + 0x2c);
  int crop_h = *(int *)(info + 0x30), left, top, mode;
  u32 product, size;
  if (!crop_w && !crop_h) {
   crop_w = *(int *)(vi + 0x54); crop_h = *(int *)(vi + 0x58);
   left = top = 0;
  } else { left = *(int *)(info + 0x24); top = *(int *)(info + 0x28); }
  product = (u32)width * (u32)height * 3;
  if (channel < 2 && *(int *)(info + 0x20)) {
   size = (s32)(product + (product >> 31)) >> 1; mode = 1;
  } else if (channel == 2) { size = product; mode = 0; }
  else if (*(int *)(info + 0x3c) == 1 || *(int *)(info + 0x3c) == 2) {
   size = (s32)(product * 2) >> 1; mode = 0;
  } else { size = (s32)(product + (product >> 31)) >> 1; mode = 0; }
  size = (size + 0xfff) & ~0xfffU;
  if (count >= 1 && count <= 4) slices = 5 - count;
  printk("\0016%s buf_len:%d slice_num %d \n", "isp_qs_set_chn_attr", size, slices);
  if (vi_dev_set_chn_mode(device, channel, mode, slices, slices)) {
   printk("\0013Failed to set vi channel[%d] mode:[%d]\n", channel, mode); return -1;
  }
  printk("\0016set vi channel[%d] mode:[%d]\n", channel, mode);
  if (vi_dev_set_chn_crop(device, channel, left, top, crop_w, crop_h)) {
   /* The stock error message uses arg3 in place of crop_w. */
   printk("\0013Failed to set vi channel[%d] crop: left[%d] top[%d] w[%d] h[%d]\n", channel, left, top, arg3, crop_h); return -1;
  }
  printk("\0016set vi channel[%d] crop: left[%d] top[%d] w[%d] h[%d]\n", channel, left, top, crop_w, crop_h);
  if (vi_dev_set_chn_res(device, channel, width, height)) {
   printk("\0013Failed to set vi channel[%d] res w[%d] h[%d]\n", channel, width, height); return -1;
  }
  printk("\0016set vi channel[%d] res w[%d] h[%d]\n", channel, width, height);
  if (vi_dev_set_chn_buf_size(device, channel, size)) {
   printk("\0013Failed to set vi channel[%d] buf size[%d]\n", channel, size); return -1;
  }
  printk("\0016set vi channel[%d] buf size[%d]\n", channel, size);
 }
 return 0;
}

unsigned int get_chn_buffer(int device, int channel, int index, int base, int length)
{
 u8 *ctx = (u8 *)isp_get_qs_vi_drv_ctx(base, device);
 struct v4l2_buffer buf;
 unsigned int addr = 0;
 mm_segment_t old_fs;
 buf.index = index;
 buf.type = 1;
 buf.memory = 1;
 buf.length = length;
 old_fs = get_fs();
 set_fs(KERNEL_DS);
 if (vfs_ioctl(g_video_fd[device * 3 + channel], 0xc0445609, (unsigned long)&buf)) {
  set_fs(old_fs);
  printk("\0013query buffer error\n");
  return 0;
 }
 if (!index) {
  if (isp_get_yuv_vaddr(device, channel, &addr)) {
   set_fs(old_fs);
   printk("\0013isp_get_yuv_vaddr error\n");
   return 0;
  }
 } else {
  addr = *(u32 *)(ctx + (index + channel * 4 + 0x388) * 8) + buf.length;
 }
 printk("\0016start_addr:%p, v4l2_buf.length:%d\n", (void *)addr, buf.length);
 if (!addr) {
  set_fs(old_fs);
  printk("\0013V4L2 mmap buffer [%d] bytes error\n", buf.length);
  return 0;
 }
 set_fs(old_fs);
 return addr;
}

int isp_qs_set_dev_enable(int device, int base, int width, int height)
{
	int vi = dss_get_qs_vi_info(base, device);
	u8 *ctx = (u8 *)isp_get_qs_vi_drv_ctx(base, device);
	unsigned int channel;

	printk("\0013yuv_buffer_addr_base:%lx\r\n",
	       (unsigned long)((height * width * 3 / 2 * 5 / 4 + 95) & ~31));

	for (channel = 0; channel < 3; channel++) {
		u8 *info = (u8 *)dss_qs_vi_info_get_vi_chn_info(vi, channel);
		struct v4l2_requestbuffers req = { 0 };
		mm_segment_t old_fs;
		int count, i;

		if (channel < 2 && *(int *)(info + 0x20) == 1) {
			count = *(int *)(info + 0x18) / 4;
			if (!count)
				count = 1;
		} else {
			count = *(int *)(info + 0x18);
		}

		if (IS_ERR_OR_NULL(g_video_fd[device * 3 + channel])) {
			printk("\0013%s g_video_fd[chn_id] NULL!\n", "set_chn_buffer_size");
			goto size_fail;
		}
		req.count = count;
		req.type = 1;
		req.memory = 1;
		old_fs = get_fs();
		set_fs(KERNEL_DS);
		if (vfs_ioctl(g_video_fd[device * 3 + channel], 0xc0145608, (unsigned long)&req)) {
			/* Stock does not restore the address limit on failure. */
			printk("\0013REQBUFS failed!\n");
			goto size_fail;
		}
		set_fs(old_fs);

		for (i = 0; i < count; i++) {
			u8 *entry = ctx + 0x1c48 + channel * 32 + i * 8;
			int size;

			if (channel == 0)
				size = *(int *)(info + 0x14) * *(int *)(info + 0x10) * 3 / 2;
			else if (channel == 1)
				size = *(int *)(info + 0x14) * *(int *)(info + 0x10) * 3 / 2;
			else
				size = *(int *)(info + 0x14) * *(int *)(info + 0x10) * 3;
			*(u32 *)entry = get_chn_buffer(device, channel, i, base, size);
			if (!*(u32 *)entry) {
				printk("\0013get_chn_buffer fail , chn_id:%d\n", channel);
				goto fail;
			}
			*(int *)(entry + 4) = size;
		}
	}
	return 0;

size_fail:
	printk("\0013set_buffer_size fail , chn_id:%d\n", channel);
fail:
	printk("\0013isp_qs_set_yuv_buffer fail\n");
	return -1;
}

int vi_dev_set_chn_status(int device, int base, int channel, unsigned int buffer_num)
{
 struct v4l2_buffer buf;
 u8 *ctx;
 unsigned int i, type = 1;
 mm_segment_t old_fs;
 int ret = 0;
 if (IS_ERR_OR_NULL(g_video_fd[device * 3 + channel])) {
  printk("\0013%s g_video_fd[chn_id] NULL!\n", "vi_dev_set_chn_status");
  return -1;
 }
 printk("\0016set_v4l2_qbuf, buffer_num:%d\n", buffer_num);
 dss_get_qs_vi_info(base, device);
 ctx = (u8 *)isp_get_qs_vi_drv_ctx(base, device);
 memset(&buf, 0, sizeof(buf));
 if (IS_ERR_OR_NULL(g_video_fd[device * 3 + channel])) {
  printk("\0013%s g_video_fd[chn_id] NULL!\n", "set_v4l2_qbuf");
  printk("\0013set_v4l2_qbuf failed\n");
  return -1;
 }
 old_fs = get_fs();
 set_fs(KERNEL_DS);
 for (i = 0; i < buffer_num; i++) {
  buf.index = i;
  buf.type = 1;
  buf.memory = 1;
  buf.m.userptr = *(u32 *)(ctx + channel * 0x20 + 0x1c48 + i * 8);
  buf.length = *(u32 *)(ctx + channel * 0x20 + 0x1c4c + i * 8);
  if (vfs_ioctl(g_video_fd[device * 3 + channel], 0xc044560f, (unsigned long)&buf)) {
   printk("\0013chn [%d] VIDIOC_QBUF fail\n", channel);
   ret = -1;
   break;
  }
 }
 set_fs(old_fs);
 if (ret == -1) {
  printk("\0013set_v4l2_qbuf failed\n");
  return -1;
 }
 printk("\0016VIDIOC_STREAMON\n");
 old_fs = get_fs();
 set_fs(KERNEL_DS);
 ret = vfs_ioctl(g_video_fd[device * 3 + channel], 0x40045612, (unsigned long)&type);
 if (ret)
  printk("\0013set cmd STREAM_ON failed\n");
 set_fs(old_fs);
 return ret;
}

int isp_qs_set_chn_enable(int device, int base)
{
 int vi = dss_get_qs_vi_info(base, device);
 unsigned int channel;
 for (channel = 0; channel < 3; channel++) {
  u8 *info = (u8 *)dss_qs_vi_info_get_vi_chn_info(vi, channel);
  int count = *(int *)(info + 0x18);
  if (channel < 2 && *(int *)(info + 0x20) == 1) {
   count /= 4;
   if (!count) count = 1;
  }
  printk("\0016vi_dev_set_chn_status, chn_id:%d, buffer_num:%d\n", channel, count);
  if (vi_dev_set_chn_status(device, base, channel, count)) {
   printk("\0013vi_dev_set_chn_status failed\n"); return -1;
  }
 }
 return 0;
}

u32 vi_find_stitch_id(void)
{
	u32 allocated = global_stitch_id;
	u32 id = 0;

	if (allocated & 1) {
		id = 1;
		while ((int)allocated >> id & 1U) {
			id++;
			if (id == 8)
				return (u32)-1;
		}
	}
	global_stitch_id = allocated | (1U << id);
	return id;
}

int vi_release_stitch_id(u32 stitch_id)
{
	if (stitch_id < 1 || stitch_id > 7)
		return -1;
	global_stitch_id &= ~(1U << stitch_id);
	return 0;
}

int isp_qs_create_stitch_chn(unsigned int channel, int base)
{
 int device;
 for (device = 0; device != 4; device++) {
  u8 *info = (u8 *)dss_qs_vi_info_get_vi_chn_info(dss_get_qs_vi_info(base, device), channel);
  int mode = *(int *)(info + 0x3c);
  int width, height, size;
  unsigned int aligned;
  if (!mode || dss_value_is_valid(mode) == -1)
   continue;
  if (vi_dev_set_chn_stitch_mode(device, channel, *(u32 *)(info + 0x48), mode, *(u32 *)(info + 0x44), *(u32 *)(info + 0x4c))) {
   printk("\0013Set src dev[%d] chn[%d] stitch mode [%d] failed!\n", device, channel, *(u32 *)(info + 0x3c));
   return -1;
  }
  width = *(int *)(info + 0x10);
  height = *(int *)(info + 0x14);
  if (channel < 2 && *(int *)(info + 0x20))
   continue;
  if (channel == 2)
   size = width * height * 3;
  else {
   mode = *(int *)(info + 0x3c);
   if (mode == 1 || mode == 2)
    width *= *(int *)(info + 0x44);
   size = width * height * 3 / 2;
  }
  aligned = (size + 0xfffU) & 0xfffff000U;
  if (channel < 2 && !*(int *)(info + 0x20)) {
   if (vi_dev_set_chn_buf_size(device, channel, aligned)) {
    printk("\0013Failed to set stitch vi channel[%d] buf size[%d]\n", 0, aligned);
    return -1;
   }
   printk("\0016set stitch vi channel[%d] buf size[%d]\n", 0, aligned);
  }
 }
 return 0;
}

int isp_qs_get_max_exp_for_fps(int index, int fps, int *max_exp, u32 *scaled_exp)
{
	struct v4l2_control control = { .id = 0x302, .value = fps };
	mm_segment_t old_fs = get_fs();

	set_fs(KERNEL_DS);
	if (vfs_ioctl(g_sensor_fd[index], 0xc008561b, (unsigned long)&control)) {
		printk("\0013%s: VIDIOC_G_CTRL id=0x%X error\n", "SENSOR", control.id);
		/* Stock returns without restoring the address limit on failure. */
		return -1;
	}
	*max_exp = control.value;
	*scaled_exp = ((u32)fps * (u32)control.value) / 100;
	set_fs(old_fs);
	return 0;
}

int isp_qs_get_slave_max_exp_for_fps_init(int index, u32 arg, u32 *result)
{
	u32 data[2] = { 0, 0 };
	mm_segment_t old_fs;
	int ret;

	if (IS_ERR_OR_NULL(g_sensor_fd[index])) {
		printk("\0013%s g_sensor_fd null\n", "isp_qs_get_slave_max_exp_for_fps_init");
		return -1;
	}
	__memzero(data, sizeof(data));
	data[0] = arg;
	old_fs = get_fs();
	set_fs(KERNEL_DS);
	ret = vfs_ioctl(g_sensor_fd[index], 0xc0085301, (unsigned long)data);
	if (ret) {
		printk("\0013%s: subdev_core_ioctl id=0x%X error\n", "SENSOR", 0xc0085301);
		/* Stock returns without restoring the address limit on failure. */
		return -1;
	}
	*result = data[1];
	set_fs(old_fs);
	return 0;
}

int isp_qs_get_ae_awb_convert_coef(int index, void *coef)
{
	unsigned char payload[64];
	mm_segment_t old_fs;

	memset(payload, 0, sizeof(payload));
	if (IS_ERR_OR_NULL(g_sensor_fd[index])) {
		printk("\0013%s g_sensor_fd null\n", "isp_qs_get_ae_awb_convert_coef");
		return -1;
	}
	__memzero(payload, sizeof(payload));
	old_fs = get_fs();
	set_fs(KERNEL_DS);
	if (vfs_ioctl(g_sensor_fd[index], 0xc0405302, (unsigned long)payload)) {
		printk("\0013%s: subdev_core_ioctl id=0x%X error\n", "SENSOR", 0xc0405302);
		/* Stock does not restore the address limit on failure. */
		return -1;
	}
	if (!payload[60]) {
		printk("\0013%s: get ae_awb_dynamic_map_policy_t  error\n", "isp_qs_get_ae_awb_convert_coef");
		/* Stock does not restore the address limit on failure. */
		return -1;
	}
	memcpy(coef, payload, sizeof(payload));
	set_fs(old_fs);
	return 0;
}

int config_ae_header_info(int index, u32 *header)
{
	int checksum;

	memset(header, 0, 0x10);
	header[2] = 0x28a2;
	header[1] = 0x34;
	checksum = get_check_sum((const u8 *)header, 0x10);
	header[0] = checksum;
	checksum = get_check_sum((const u8 *)*(u32 *)(fast_ae_tbl + index * 4),
				 0x1b0);
	header[0] += checksum;
	return 0;
}

int isp_qs_get_cur_fps(int index, u32 *fps)
{
	struct v4l2_control control;
	mm_segment_t old_fs = get_fs();
	int ret;

	set_fs(KERNEL_DS);
	if (IS_ERR_OR_NULL(g_sensor_fd[index])) {
		printk("\0013%s g_sensor_fd null\n", "isp_qs_get_cur_fps");
		/* Stock leaves the address limit changed on this path. */
		return -1;
	}
	__memzero(&control, sizeof(control));
	control.id = 0x304;
	control.value = 0;
	ret = vfs_ioctl(g_sensor_fd[index], 0xc008561b, (unsigned long)&control);
	if (ret) {
		set_fs(old_fs);
		printk("\0013%s: VIDIOC_G_CTRL id=0x%X error\n", "SENSOR", control.id);
		return -1;
	}
	*fps = control.value;
	set_fs(old_fs);
	return 0;
}

/*
 * Refresh the entry of ae_para_table.bin that covers the current light sensor
 * ADC value, then write the table back. Returns 0 on success or when nothing
 * has to change, -1 on any failure.
 *
 * The two local structs follow the vendor's adc_ae_para_table_t and struct
 * ae_fast_struct (SDK ak_sensor_priv_cmd.h, av130/ak_isp_param.h); all offsets
 * and widths match the stock accesses. ae_para points to a struct
 * ae_fast_struct.
 *
 * Uncertain: nothing in this module calls the function, so the parameter names
 * come from its log strings and from the callees. The word at ctx + 0x1cb4 is
 * called the ADC value because the "can not find" message prints it as such.
 */
int isp_qs_light_sensor_update_ae_awb(int dev_id, int base, void *ae_para)
{
	struct ae_fast {
		s32 sensor_exp_time;
		s32 sensor_a_gain;
		s32 sensor_d_gain;
		s32 isp_d_gain;
		u16 r_gain, g_gain, b_gain;
		s16 r_offset, g_offset, b_offset;
	} *cur = ae_para, *ae;
	struct ae_entry {
		s32 less_adc_value;
		s32 top_adc_value;
		struct ae_fast ae;
	} *entry;				/* 0x24 bytes, 12 per table */
	void **table = &((void **)fast_ae_tbl)[dev_id];
	u8 *ctx = (u8 *)isp_get_qs_vi_drv_ctx(base, dev_id);
	char path[64] = { 0 };
	u32 header[4] = { 0 };			/* check_sum, file_size, version, reserved */
	struct file *file;
	mm_segment_t old_fs;
	bool ae_changed;
	int adc, diff, i;

	if (dev_id == 0)
		strcpy(path, "/etc/config/ae_para_table.bin");
	else
		sprintf(path, "%s_%d", "/etc/config/ae_para_table.bin", dev_id);

	file = filp_open(path, O_RDWR, 0);
	if (IS_ERR_OR_NULL(file)) {
		printk("\0013open %s fail\n", path);
		return -1;
	}
	old_fs = get_fs();
	set_fs(KERNEL_DS);
	if (vfs_read(file, (char __user *)header, 0x10, &file->f_pos) != 0x10) {
		printk("\0013read %s header fail\n", path);
		set_fs(old_fs);
		filp_close(file, NULL);
		return -1;
	}
	if (!*table) {
		printk("\0013fast_ae_tbl[%d] == NULL\n", dev_id);
		set_fs(old_fs);
		filp_close(file, NULL);
		return -1;
	}
	/* A short read is accepted, and the checksum is not checked. */
	if ((int)vfs_read(file, (char __user *)*table, 0x1b0, &file->f_pos) <= 0) {
		printk("\0013read %s fail\n", path);
		set_fs(old_fs);
		filp_close(file, NULL);
		return -1;
	}
	set_fs(old_fs);
	filp_close(file, NULL);

	adc = *(int *)(ctx + 0x1cb4);
	entry = *table;
	for (i = 0; i != 12; i++, entry++) {
		if (adc < entry->less_adc_value || adc >= entry->top_adc_value)
			continue;

		ae = &entry->ae;
		printk("\0013dev_id_%d, idx:%d,exp:(%d->%d),a_gain:(%d->%d)\n",
		       dev_id, i, ae->sensor_exp_time, cur->sensor_exp_time,
		       ae->sensor_a_gain, cur->sensor_a_gain);

		/* Any exposure change counts; the gain may drift by up to 255. */
		if (ae->sensor_exp_time > cur->sensor_exp_time)
			diff = ae->sensor_exp_time - cur->sensor_exp_time;
		else
			diff = cur->sensor_exp_time - ae->sensor_exp_time;
		if (diff > 0) {
			ae_changed = true;
		} else {
			if (ae->sensor_a_gain > cur->sensor_a_gain)
				diff = ae->sensor_a_gain - cur->sensor_a_gain;
			else
				diff = cur->sensor_a_gain - ae->sensor_a_gain;
			ae_changed = diff > 0xff;
		}

		/* The limits differ in stock: 32 passes for red, 31 for blue. */
		if (ae->r_gain > cur->r_gain)
			diff = ae->r_gain - cur->r_gain;
		else
			diff = cur->r_gain - ae->r_gain;
		if (diff <= 0x20) {
			if (ae->b_gain > cur->b_gain)
				diff = ae->b_gain - cur->b_gain;
			else
				diff = cur->b_gain - ae->b_gain;
			if (diff < 0x20 && !ae_changed) {
				printk("\0013day mode env ae para is stable, do not need update table\n");
				return 0;
			}
		}

		ae->sensor_exp_time = cur->sensor_exp_time;
		ae->sensor_a_gain = cur->sensor_a_gain;
		ae->sensor_d_gain = cur->sensor_d_gain;
		ae->isp_d_gain = cur->isp_d_gain;
		if (cur->r_gain && cur->g_gain && cur->b_gain) {
			ae->r_gain = cur->r_gain;
			ae->g_gain = cur->g_gain;
			ae->b_gain = cur->b_gain;
			ae->r_offset = cur->r_offset;
			ae->g_offset = cur->g_offset;
			ae->b_offset = cur->b_offset;
		}
		printk("\0013[update_hw_ae] region [%d-%d], exp_time:%d a_gain:%d\n",
		       entry->less_adc_value, entry->top_adc_value,
		       ae->sensor_exp_time, ae->sensor_a_gain);
		printk("\0013WB:%d, %d, %d\n", ae->r_gain, ae->g_gain, ae->b_gain);
		break;
	}
	if (i == 12) {
		printk("\0013can not find suitable ae pare with adc value:%d please check ae_para_table.bin\n",
		       *(int *)(ctx + 0x1cb4));
		return -1;
	}

	file = filp_open(path, O_WRONLY | O_CREAT, 0755);
	if (IS_ERR_OR_NULL(file)) {
		printk("\0013 open %s fail\n", path);
		return -1;
	}
	/*
	 * Suspected vendor bug: header[0] still holds the checksum read from the
	 * file, so the old value is summed into the new one.
	 * config_ae_header_info() clears the header first.
	 */
	header[0] = get_check_sum((const u8 *)header, 0x10);
	header[0] += get_check_sum((const u8 *)*table, 0x1b0);
	old_fs = get_fs();
	set_fs(KERNEL_DS);
	if (vfs_write(file, (const char __user *)header, 0x10, &file->f_pos) != 0x10) {
		printk("\0013write %s header fail\n", path);
		set_fs(old_fs);
		filp_close(file, NULL);
		return -1;
	}
	/* Only an error code fails here; a short write is reported as success. */
	if ((int)vfs_write(file, (const char __user *)*table, 0x1b0, &file->f_pos) < 0) {
		printk("\0013write %s fail\n", path);
		set_fs(old_fs);
		filp_close(file, NULL);
		return -1;
	}
	set_fs(old_fs);
	filp_close(file, NULL);
	return 0;
}

/*
 * Command names are from isp_quick_ioctl.h. Case 0x5118 is the inlined
 * isp_switch_info_save().
 *
 * Uncertain: the second word written to switch_info.bin (always 0), and the
 * name of base + 0x1138, the highest accepted sensor index.
 */
int isp_quick_start_ioctl(int base, unsigned int cmd, unsigned long arg)
{
	void __user *user = (void __user *)arg;

	switch (cmd) {
	case 0x5114: { /* IO_ISP_QUICK_START_GET_VI_DEV_STATUS_ATTR */
		u8 ircut_led_status[0x110];

		if (!arg)
			return 0;
		/* The user's data is read and then overwritten, as in stock. */
		if (copy_from_user(ircut_led_status, user, sizeof(ircut_led_status))) {
			printk("\0013qs_ircut_led_status_ioctl_info copy_from_user fail!\r\n");
			return -EFAULT;
		}
		memcpy(ircut_led_status, (u8 *)base + 0x8470, sizeof(ircut_led_status));
		if (copy_to_user(user, ircut_led_status, sizeof(ircut_led_status))) {
			printk("\0013ircut_led_status_info copy_to_user fail!\r\n");
			return -EFAULT;
		}
		return 0;
	}

	case 0x5116: { /* IO_ISP_QUICK_START_SWITCH_SENSOR */
		int sensor_idex = 0;

		if (copy_from_user(&sensor_idex, user, sizeof(sensor_idex))) {
			printk("SWITCH copy from user for sensor_idex failed\n");
			return -1;
		}
		/* Stock ignores the result. */
		isp_qs_switch_sensor(sensor_idex, sensor_idex);
		return 0;
	}

	case 0x5117: { /* IO_ISP_QUICK_START_REINIT_SENSOR */
		int sensor_idex = 0;

		if (copy_from_user(&sensor_idex, user, sizeof(sensor_idex))) {
			printk("REINIT copy from user for sensor_idex failed\n");
			return -1;
		}
		/* Stock ignores the result. */
		isp_qs_reinit_sensor(sensor_idex, sensor_idex);
		return 0;
	}

	case 0x5118: { /* IO_ISP_QUICK_START_FIRST_RUN_SENSOR */
		const char *const path = "/etc/config/switch_info.bin";
		int first_sensor_idex = 0;
		int switch_info[2];
		struct file *filp;
		mm_segment_t old_fs;

		if (copy_from_user(&first_sensor_idex, user, sizeof(first_sensor_idex))) {
			printk("FIRST copy from user for sensor_idex failed\n");
			return -1;
		}
		switch_info[1] = 0;
		switch_info[0] = first_sensor_idex;
		filp = filp_open(path, O_CREAT | O_WRONLY, 0755);
		if (IS_ERR_OR_NULL(filp)) {
			printk("\0013open %s fail\n", path);
			return 0;
		}
		old_fs = get_fs();
		set_fs(KERNEL_DS);
		if (vfs_write(filp, (const char __user *)switch_info,
			      sizeof(switch_info), &filp->f_pos) < 0) {
			/* Vendor bug: the address limit stays at KERNEL_DS. */
			printk("\0013write %s fail\n", path);
			filp_close(filp, NULL);
			return 0;
		}
		set_fs(old_fs);
		printk("\0013%s switch_info->first_sensor_idex:%d\n",
		       "isp_switch_info_save", switch_info[0]);
		filp_close(filp, NULL);
		return 0;
	}

	case 0x5119: { /* IO_ISP_STANDBY_IN_SENSOR */
		int sensor_idex = 0;

		if (copy_from_user(&sensor_idex, user, sizeof(sensor_idex))) {
			printk("STANDBY_IN copy from user for sensor_idex failed\n");
			return -1;
		}
		/* stock: r1 = sensor_idex too, see above */
		if (isp_qs_standby_in_sensor(sensor_idex, sensor_idex)) {
			printk("\0013%s isp_qs_standby_in_sensor failed\n", "isp_quick_start_ioctl");
			return -1;
		}
		return 0;
	}

	case 0x511a: { /* IO_ISP_STANDBY_OUT_SENSOR */
		int sensor_idex = 0;

		if (copy_from_user(&sensor_idex, user, sizeof(sensor_idex))) {
			printk("STANDBY_OUT copy from user for sensor_idex failed\n");
			return -1;
		}
		/* stock: r1 = sensor_idex too, see above */
		if (isp_qs_standby_out_sensor(sensor_idex, sensor_idex)) {
			printk("\0013%s isp_qs_standby_out_sensor failed\n", "isp_quick_start_ioctl");
			return -1;
		}
		return 0;
	}

	case 0x511b: { /* IO_ISP_STANDBY_NIGTH_INFO */
		u32 info[3] = { 0, 0, 0 };
		u32 *nigth_mode_info; /* mode, led_ctl_mode, pin, sensor_idex */

		nigth_mode_info = vmalloc(16);
		if (!nigth_mode_info) {
			printk("\0013%s nigth_mode_info vmalloc failed\n", "isp_quick_start_ioctl");
			return -1;
		}
		memset(nigth_mode_info, 0, 16);
		if (copy_from_user(nigth_mode_info, user, 16)) {
			printk("\0013%s copy_from_user failed\n", "isp_quick_start_ioctl");
			vfree(nigth_mode_info);
			return -1;
		}
		if (nigth_mode_info[3] > *(u32 *)(base + 0x1138)) {
			printk("\0013err: GET_MISC_CONF sensor_idex:%d\r\n", nigth_mode_info[3]);
			vfree(nigth_mode_info);
			return -1;
		}
		info[0] = nigth_mode_info[0];
		info[1] = nigth_mode_info[1];
		info[2] = nigth_mode_info[2];
		if (isp_qs_standby_nigth_info(nigth_mode_info[3], info)) {
			printk("\0013%s isp_qs_standby_nigth_info failed\n", "isp_quick_start_ioctl");
			vfree(nigth_mode_info);
			return -1;
		}
		vfree(nigth_mode_info);
		return 0;
	}

	case 0x511c: { /* IO_ISP_STANDBY_SENSOR_FSYNC */
		int sensor_idex = 0;

		if (copy_from_user(&sensor_idex, user, sizeof(sensor_idex))) {
			printk("FSYNC copy from user for sensor_idex failed\n");
			return -1;
		}
		printk("\0016%s sensor_idex:%d\n", "isp_quick_start_ioctl", sensor_idex);
		/* stock: r1 = sensor_idex too, see above */
		if (isp_qs_standby_fsync_sensor(sensor_idex, sensor_idex)) {
			printk("\0013%s isp_qs_standby_fsync_sensor failed\n", "isp_quick_start_ioctl");
			return -1;
		}
		return 0;
	}

	case 0x511d: { /* IO_ISP_SET_CAPTURE_MODE */
		u32 *switch_info; /* capture_mode, sensor_idex */

		switch_info = vmalloc(8);
		if (!switch_info) {
			/* Stock reuses the night-info message here. */
			printk("\0013%s nigth_mode_info vmalloc failed\n", "isp_quick_start_ioctl");
			return -1;
		}
		memset(switch_info, 0, 8);
		if (copy_from_user(switch_info, user, 8)) {
			printk("\0013%s copy_from_user failed\n", "isp_quick_start_ioctl");
			vfree(switch_info);
			return -1;
		}
		if (switch_info[1] > *(u32 *)(base + 0x1138)) {
			printk("\0013err: GET_MISC_CONF sensor_idex:%d\r\n", switch_info[1]);
			vfree(switch_info);
			return -1;
		}
		if (vi_dev_set_capture_mode(switch_info[1], 0, switch_info[0])) {
			printk("\0013%s vi_dev_set_capture_mode failed\n", "isp_quick_start_ioctl");
			vfree(switch_info);
			return -1;
		}
		vfree(switch_info);
		return 0;
	}

	default:
		return -EINVAL;
	}
}

void *get_v4l2_ptr(int device, int channel, int base)
{
	struct {
		struct file *file;
		u32 events;
		u32 revents;
	} entry;
	struct file *file;
	u8 *buf;
	int ctx, ret;
	u32 ptr;

	entry.file = g_video_fd[device * 3 + channel];
	entry.events = 1;
	entry.revents = 0;
	ret = kernel_select(&entry, 1, 2000);
	if (ret < 0) {
		if (ret == -ETIMEDOUT) {
			printk("\0016dev%d ch%d Timeout waiting for data\n", device, channel);
		} else {
			const char *format = "\0013dev%d ch%d Error in select: %d\n";
			printk(format, device, channel, ret);
		}
		return NULL;
	}
	file = g_video_fd[device * 3 + channel];
	ctx = isp_get_qs_vi_drv_ctx(base, device);
	buf = v4l2_buffers + device * 0xcc + channel * 0x44;
	__memzero(buf, 0x44);
	*(u32 *)(buf + 4) = 1;
	*(u32 *)(buf + 0x30) = 1;
	*(u32 *)(buf + 0x34) = 0;
	ret = vfs_ioctl(file, 0xc0445611, (unsigned long)buf);
	if (ret == -1) {
		printk("\0013CHN [%d] VIDIOC_DQBUF, error \n", channel);
	} else {
		ptr = *(u32 *)(ctx + (*(u32 *)buf + channel * 4 + 0x389) * 8);
		if (ptr) {
			*(u32 *)(buf + 0x34) = ptr;
			return buf;
		}
	}
	printk("\0013dev%d ch%d read frame failed\n", device, channel);
	return NULL;
}

int vi_dev_release_frame_by_ispframe(int device, int channel, unsigned long arg)
{
	if (vfs_ioctl(g_video_fd[device * 3 + channel], 0xc044560f, arg) == -1) {
		printk("\0013#####  error  CHN [%d] VIDIOC_QBUF, \n", channel);
		return -1;
	}
	return 0;
}

ssize_t ak_quick_start_write(struct file *file, const char __user *buffer,
			     size_t count, loff_t *position)
{
	return 0;
}

ssize_t ak_quick_start_read(struct file *file, char __user *buffer,
			    size_t count, loff_t *position)
{
	return 0;
}

int qs_venc_fill_config(void *output, const void *input)
{
	u8 *out = output;
	const u8 *in = input;
	u32 codec;
#define IN(off) (*(const u32 *)(in + (off)))
#define OUT32(off) (*(u32 *)(out + (off)))
#define OUT16(off) (*(u16 *)(out + (off)))
	OUT32(0x3c) = 1;
	out[0x58] = 1;
	OUT32(8) = 1;
	OUT16(0xc) = IN(4);
	OUT16(0xe) = IN(8);
	codec = IN(0x38);
	if (codec == 0) {
		if (IN(0x1c) == 0) {
			OUT32(4) = 77;
			if (IN(0x1c) == 1)
				OUT32(4) = 100;
		} else if (IN(0x1c) == 1) {
			OUT32(4) = 100;
		} else {
			goto bitrate;
		}
	} else if (codec == 2) {
		if (IN(0x1c) == 4) {
			OUT32(4) = 0x01000001;
			if (IN(0x1c) == 5)
				OUT32(4) = 0x01000003;
		} else if (IN(0x1c) == 5) {
			OUT32(4) = 0x01000003;
		} else {
			goto bitrate;
		}
	} else if (codec == 1) {
		if (IN(0x1c) != 7)
			goto jpeg;
		OUT32(4) = 0x04000000;
		out[0x58] = 0;
		out[0x5c] = 0;
	} else {
		goto bitrate;
	}
	if (IN(0x38) == 1) {
	jpeg:
		OUT16(0x18) = IN(0x24);
	} else {
	bitrate:
		switch (IN(0x20)) {
		case 0:
			OUT32(0x18) = 1;
			OUT16(0x28) = IN(0x14);
			break;
		case 1:
			OUT32(0x18) = 2;
			OUT16(0x28) = IN(0x18);
			OUT16(0x2a) = IN(0x24);
			break;
		case 2:
			OUT32(0x18) = 0;
			OUT16(0x28) = IN(0x24);
			break;
		case 3:
			OUT32(0x18) = 3;
			/* fall through */
		default:
			printk("\0013br_mode error NOT support\n");
			return -1;
		case 4:
			OUT32(0x18) = 5;
			OUT16(0x28) = IN(0x28);
			OUT16(0x2a) = IN(0x2c);
			OUT16(0x2c) = IN(0x18);
			OUT16(0x2e) = IN(0x24);
		}
		OUT16(0x1c) = IN(0xc);
		OUT16(0x1e) = IN(0x10);
		OUT32(0x20) = IN(0x54);
		OUT32(0x24) = IN(0x40);
	}
	OUT16(0x34) = IN(0x44);
	OUT16(0x36) = IN(0x48);
	OUT16(0x3a) = IN(0x50);
	OUT16(0x38) = IN(0x4c);
	return 0;
#undef IN
#undef OUT32
#undef OUT16
}

int ak_quick_start_release(struct inode *inode, struct file *file)
{
	printk("\0013ak_quick_start_release\r\n");
	return 0;
}

int ak_quick_start_open(struct inode *inode, struct file *file)
{
	printk("\0013ak_quick_start_open\r\n");
	return 0;
}

/*
 * Take one frame from a VI channel, run it through every NPU channel bound to
 * it, queue the detections, then schedule the next pass.
 *
 * Work data, filled by qs_npu_probe_init():
 *   +0x00 VI device, +0x04 VI channel, +0x08 npu_chn[4], +0x18 bound count,
 *   +0x1c and +0x20 run flags, +0x24 state (1 while running, 2 after),
 *   +0x28 process count, +0x2c its limit, +0x30 interval in ms,
 *   +0x34 the delayed_work
 *
 * npu_process() output, 0x12c4 bytes: a count, then 0x18-byte entries from +4:
 *   label, four box words, score.
 * Queued result, 0xf0c bytes: count, process count, timestamp in ms, then 64
 * entries of 0x3c bytes from +0xc: four box words, label, score, a zero word
 * and 0x20 zero bytes.
 * npu_result_lists has 12 bytes per NPU channel: list head, then element count.
 *
 * Uncertain: the order inside the four box words, the meaning of the zeroed
 * tail of a queued entry, and the size of the list node (12 bytes are used, the
 * stock allocation comes from the 32-byte cache). Only the last log string
 * names label and score.
 */
void qs_npu_work_handler(struct work_struct *work)
{
	u8 *work_data = (u8 *)work - 0x34;
	struct v4l2_buffer *frame = NULL;
	int *output;
	int timestamp_ms = 0;
	int i;

	if (!work_data)
		return;
	if (!*(int *)(work_data + 0x1c) || !*(int *)(work_data + 0x20))
		return;
	if (*(int *)(work_data + 0x28) >= *(int *)(work_data + 0x2c)) {
		printk("\0016NPU processing reached max count %d, auto stopping\n",
		       *(int *)(work_data + 0x2c));
		*(int *)(work_data + 0x20) = 0;
		*(int *)(work_data + 0x1c) = 0;
		return;
	}

	*(int *)(work_data + 0x24) = 1;
	output = kmalloc(0x12c4, GFP_KERNEL);
	if (!output) {
		printk("\0013Failed to alloc memory for SVP result\n");
		/*
		 * Vendor bug: stock jumps to the loop increment with the index
		 * (r9) never set. If the garbage index + 1 is below the bound
		 * count, the loop goes on with NULL output and frame.
		 * NOT REPRODUCED: the garbage is the caller's r9, which C cannot
		 * name. Leave the loop, as stock does when it is not below the
		 * count; a garbage index chosen by the compiler could instead
		 * dereference the NULL frame.
		 */
		goto done;
	}
	memset(output, 0, 0x12c4);
	(*(int *)(work_data + 0x28))++;

	frame = get_v4l2_ptr(*(int *)work_data, *(int *)(work_data + 4),
			     (int)isp_quick_priv);
	if (!frame) {
		printk("\0013Failed to get frame from VI dev %d chn %d\n",
		       *(int *)work_data, *(int *)(work_data + 4));
		/* Vendor bug: output is leaked on this path. */
		goto reschedule;
	}
	if (frame->flags & V4L2_BUF_FLAG_TIMESTAMP_MONOTONIC)
		timestamp_ms = frame->timestamp.tv_sec * 1000 +
			       frame->timestamp.tv_usec / 1000;

	for (i = 0; i < *(int *)(work_data + 0x18); i++) {
		u32 npu_chn = *(u32 *)(work_data + 8 + i * 4);
		struct list_head *node;
		unsigned long flags;
		u8 *chn_info;
		int *result;
		int j;

		if (npu_chn > 3 || npu_chn_state[npu_chn] != 1)
			goto next_channel;

		memset(output, 0, 0x12c4);
		chn_info = (u8 *)isp_quick_priv + *(int *)work_data * 0x210 +
			   *(int *)(work_data + 4) * 0x64;
		/*
		 * The driver passes the physical address in the sequence field;
		 * get_v4l2_ptr() stores the virtual one in m.
		 */
		if (npu_process(npu_chn, frame->m.userptr, frame->sequence, output,
				*(u32 *)(chn_info + 0xf8), *(u32 *)(chn_info + 0xfc)))
			goto next_channel;
		if (output[0] <= 0)
			goto next_channel;

		result = kmalloc(0xf0c, GFP_KERNEL);
		if (!result) {
			printk("\0013Failed to alloc memory for SVP result\n");
			goto next_channel;
		}
		memset(result, 0, 0xf0c);
		result[0] = output[0];
		result[1] = *(int *)(work_data + 0x28);
		result[2] = timestamp_ms;
		/* The count is not clamped to the 64 entries that are copied. */
		for (j = 0; j < result[0] && j < 64; j++) {
			int *src = output + 1 + j * 6;
			int *dst = result + 3 + j * 15;

			dst[0] = src[1];
			dst[1] = src[2];
			dst[2] = src[3];
			dst[3] = src[4];
			dst[4] = src[0];	/* label */
			dst[5] = src[5];	/* score */
			dst[6] = 0;
			memset(dst + 7, 0, 0x20);
		}

		node = kmalloc(sizeof(*node) + sizeof(void *), GFP_KERNEL);
		if (!node) {
			printk("\0013Failed to alloc memory for SVP node\n");
			kfree(result);
			goto next_channel;
		}
		*(int **)((u8 *)node + 8) = result;
		local_irq_save(flags);
		list_add_tail(node, (struct list_head *)(npu_result_lists + npu_chn * 12));
		(*(u32 *)(npu_result_lists + npu_chn * 12 + 8))++;
		local_irq_restore(flags);
		/* Reads the result after it is on the list, as stock does. */
		result = *(int **)((u8 *)node + 8);
		printk("\0016NPU detection succeeded - chn %d label %d, score %d\n",
		       npu_chn, result[7], result[8]);
next_channel:
		;
	}
done:
	kfree(output);
	if (frame)
		vi_dev_release_frame_by_ispframe(*(int *)work_data,
						 *(int *)(work_data + 4),
						 (unsigned long)frame);

reschedule:
	if (*(int *)(work_data + 0x1c) && *(int *)(work_data + 0x20) &&
	    *(int *)(work_data + 0x28) < *(int *)(work_data + 0x2c)) {
		schedule_delayed_work((struct delayed_work *)work,
				      msecs_to_jiffies(*(u32 *)(work_data + 0x30)));
	} else {
		*(int *)(work_data + 0x1c) = 0;
		*(int *)(work_data + 0x20) = 0;
		printk("\0016NPU work stopped for VI dev %d chn %d\n",
		       *(int *)work_data, *(int *)(work_data + 4));
	}
	*(int *)(work_data + 0x24) = 2;
}

void destroy_all_npu_channels(void)
{
	u32 channel;

	printk("\0016Destroying all NPU channels...\n");
	for (channel = 0; channel < 4; channel++) {
		mutex_lock(&npu_lock);
		if (npu_chn_state[channel] == 1) {
			npu_destroy_channel(channel);
			npu_chn_state[channel] = 0;
			printk("\0016NPU channel %d destroyed\n", channel);
		}
		mutex_unlock(&npu_lock);
	}
	printk("\0016All NPU channels destroyed\n");
}

void deinitialize_npu_module(void)
{
	mutex_lock(&npu_lock);
	if (npu_module_ready == 0) {
		printk("\0016NPU module not initialized, skip deinit\n");
		mutex_unlock(&npu_lock);
		return;
	}
	printk("\0016Deinitializing NPU module...\n");
	npu_module_deinit();
	npu_module_ready = 0;
	printk("\0016NPU module deinitialized\n");
	mutex_unlock(&npu_lock);
}

int ak_quick_start_remove(void)
{
	int count = *(int *)((u8 *)isp_quick_priv + 0x1138) + 1;
	int i;

	for (i = 0; i < count; i++) {
		if (g_isp_config[i]) {
			kfree(g_isp_config[i]);
			g_isp_config[i] = NULL;
		}
		if (((void **)fast_ae_tbl)[i]) {
			kfree(((void **)fast_ae_tbl)[i]);
			((void **)fast_ae_tbl)[i] = NULL;
		}
	}
	if (isp_quick_priv) {
		kfree(isp_quick_priv);
		isp_quick_priv = NULL;
	}
	misc_deregister(&ak_quick_start_miscdev);
	return 0;
}

void ak_qs_venc_rx_callback(void *arg, u32 *msg)
{
	u32 *stream_info;

	printk("\0016venc_rx:%d\n", msg[2]);
	if (msg[2] != 0x81)
		return;
	stream_info = *(u32 **)(venc_stream_info_ptr);
	memcpy(stream_info, (void *)msg[0], 12);
	printk("\0013start get stream pddr[%x]...\n", stream_info[0]);
	printk("\0013start get byte[%d]...\n", stream_info[1]);
	printk("\0013start get size[%d]...\n", stream_info[2]);
	complete(&wait_fastsys_done);
}

int qs_read_dss_from_file(u8 *image, const char *path)
{
	struct file *file;
	mm_segment_t old_fs;
	u32 header[16];
	int checksum;

	file = filp_open(path, 2, 0);
	if (IS_ERR_OR_NULL(file)) {
		printk("\0013%s do not exisit! return -1\n", path);
		return -1;
	}
	old_fs = get_fs();
	set_fs(KERNEL_DS);
	if (vfs_read(file, (char __user *)header, 0x40, &file->f_pos) <= 0) {
		printk("\0013read %s header fail\n", path);
		set_fs(old_fs);
		filp_close(file, NULL);
		return -1;
	}
	memcpy(image + 0x10c8, header, 0x40);
	if (vfs_read(file, (char __user *)image, 0x10c8, &file->f_pos) <= 0) {
		printk("\0013read %s fail\n", path);
	} else {
		printk("\0013read %s file ok\n", path);
		checksum = ak_image_get_qs_dsum(image);
		if (checksum != header[6]) {
			printk("\0013check sum is error, check_sum:%x, %x\n", checksum, header[6]);
			set_fs(old_fs);
			filp_close(file, NULL);
			vfs_sys_unlink((const char __user *)path);
			return -1;
		}
	}
	set_fs(old_fs);
	filp_close(file, NULL);
	return 0;
}

int isp_quick_start_vi_main(int device, int base)
{
	/* g_fast_ae_info: u32 count, then 56-byte records. */
	struct record {
		u32 word[14];
	};
	u16 ae_normal[4] = { 0 };
	u16 ae_new[4] = { 0 };
	int width = 0, height = 0;
	u32 fps = 0;
	/*
	 * ioctl argument: u16 exp_time, again, dgain, isp_d_gain, r_gain,
	 * g_gain, b_gain at 0..13; bytes at 20, 28, 29, 30; u32 at 24.
	 */
	u32 attr[10];
	u8 *attr8 = (u8 *)attr;
	u16 *attr16 = (u16 *)attr;
	u32 coef[16];
	u32 map[7];
	u8 *info;
	u32 mode;
	int i;

	if (vi_dev_set_quick_start()) {
		printk("\0013%s vi_dev_set_quick_start failed\n", "isp_quick_start_vi_main");
		return -1;
	}

	if (device >= *(int *)g_fast_ae_info)
		*(struct record *)(g_fast_ae_info + 4 + device * 56) =
			*(struct record *)(g_fast_ae_info + 4);

	*(u32 *)(base + device * 0x1ccc + 0x2d70) =
		*(u32 *)(g_fast_ae_info + 4 + device * 56 + 0xc);
	printk("\0016%s, mode = %d \n", "isp_quick_start_vi_main",
	       *(u32 *)(g_fast_ae_info + 4 + device * 56 + 0xc));
	mode = *(u32 *)(base + device * 0x1ccc + 0x2d70);
	*(u32 *)(base + 0x8570 + device * 4) = mode;

	if (isp_qs_load_cfg(device, base, mode) == -1) {
		printk("\0013 %s isp_qs_load_cfg fail\r\n", "isp_quick_start_vi_main");
		return -1;
	}

	memset(attr, 0, sizeof(attr));
	attr8[28] = *(u32 *)(base + device * 0x1ccc + 0x2d78);
	attr8[29] = *(u32 *)(base + device * 0x1ccc + 0x2d7c);
	attr[6] = *(u32 *)((u8 *)isp_quick_priv + 0x111c);

	info = g_fast_ae_info + 4 + device * 56;
	attr16[0] = *(u32 *)(info + 0x1c);
	attr16[1] = *(u32 *)(info + 0x20);
	attr16[2] = *(u32 *)(info + 0x24);
	attr16[3] = *(u32 *)(info + 0x28);
	attr16[4] = *(u16 *)(info + 0x2c);
	attr16[5] = *(u16 *)(info + 0x2e);
	attr16[6] = *(u16 *)(info + 0x30);
	printk("\0016%s info.exp_time %d again=%d dgain=%d isp_d_gain=%d\n",
	       "isp_quick_start_vi_main", attr16[0], attr16[1], attr16[2], attr16[3]);
	printk("\0016wb.r_gain %d wb.g_gain=%d wb.b_gain=%d\n",
	       attr16[4], attr16[5], attr16[6]);

	if (is_hw_photosensitivity_enable(base, device)) {
		attr8[20] = mode;
		attr8[30] = 1;
		fps = (u8)mode == 1 ? attr8[29] : attr8[28];
	} else {
		attr8[20] = *(u8 *)(base + device * 0x1ccc + 0x2d70);
		attr8[30] = 0;
		fps = attr8[20] == 1 ? attr8[29] : attr8[28];
	}
	isp_qs_set_sensor_fps_direct(device, &fps);

	/* The return value is ignored; on failure coef stays uninitialised. */
	isp_qs_get_ae_awb_convert_coef(device, coef);
	map[0] = ((u8 *)coef)[60];
	for (i = 0; i < 3; i++) {
		map[1 + i * 2] = coef[i * 2];
		map[2 + i * 2] = coef[i * 2 + 1];
	}

	binning_ae_to_normal((u32 *)((u8 *)isp_quick_priv + device * 0x73c + 0x8610),
			     map, g_fast_ae_info + 4 + device * 56, ae_normal);
	ae_transform((u32 *)((u8 *)isp_quick_priv + device * 0x73c + 0x8610),
		     ae_normal, ae_new);

	attr16[0] = ae_new[3];
	attr16[1] = ae_new[0];
	attr16[2] = ae_new[1];
	attr16[3] = ae_new[2];
	isp_qs_ioctl(device, 0x800449a9, attr);
	printk("\0013%s fast ae init ok\n", "isp_quick_start_vi_main");

	if (isp_qs_dev_get_sensor_crop(device, &width, &height)) {
		printk("\0013%s isp_qs_dev_get_sensor_crop failed\n", "isp_quick_start_vi_main");
		return -1;
	}
	if (isp_qs_set_dev_attr(device, base, width, height)) {
		printk("\0013%s isp_qs_set_dev_attr failed\n", "isp_quick_start_vi_main");
		return -1;
	}
	/* Stock also passes height in r3; the callee does not take it. */
	if (isp_qs_set_chn_attr(device, base, width)) {
		printk("\0013%s isp_qs_set_chn_attr failed\n", "isp_quick_start_vi_main");
		return -1;
	}
	return 0;
}

/*
 * base is the DSS configuration that isp_quick_priv points to. Offsets used
 * here, with the names of the vendor's dss.h:
 *   0x004 + dev * 0x210               struct ak_qs_vi_info (+4: enable)
 *   0x0e8 + dev * 0x210 + chn * 0x64  struct ak_qs_vi_chn_info
 *                                     (+0x50: npu_enable, +0x54: npu_chn_id[4])
 *   0xf68 + i * 0x48                  struct ak_qs_npu_info
 *                                     (chn_id, model_type, model_path[64])
 *
 * Module state behind isp_quick_priv in .bss: npu_chn_state[] (stock
 * .bss+0x610) is the state of each of the four NPU channels (1 created, -1
 * failed), npu_module_ready (.bss+0x650) the "NPU module initialized" flag.
 * g_data_0030 protects both.
 *
 * Uncertain: the exact size of the work data. The stock allocation comes from
 * the 128-byte kmalloc cache and the last field used ends at 0x74.
 */
int qs_npu_probe_init(u32 base)
{
	static struct lock_class_key key;
	u8 *npu_info;
	int enabled, ready, created, works;
	unsigned int i, dev, chn;
	int ret;

	printk("\0016Starting NPU probe initialization...\n");
	/* Four 12-byte entries: list head, then its element count. */
	for (i = 0; i < 4; i++) {
		INIT_LIST_HEAD((struct list_head *)(npu_result_lists + i * 12));
		*(u32 *)(npu_result_lists + i * 12 + 8) = 0;
	}

	printk("\0016Checking model files readiness...\n");
	enabled = 0;
	ready = 0;
	for (i = 0; i < 4; i++) {
		const char *path;
		unsigned int interval;
		int retries;
		bool found = false;

		npu_info = (u8 *)base + 0xf68 + i * 0x48;
		path = (const char *)(npu_info + 8);
		if (*(int *)npu_info < 0)
			continue;
		enabled++;
		/* Module parameters: the interval can be set to zero. */
		interval = g_model_wait_interval_ms;
		retries = __aeabi_idiv(g_model_wait_timeout_ms, interval);
		printk("\0016Waiting for model file: %s\n", path);
		while (retries-- > 0) {
			struct file *file = filp_open(path, 0, 0);

			if (!IS_ERR_OR_NULL(file)) {
				filp_close(file, NULL);
				found = true;
				break;
			}
			msleep(interval);
		}
		if (found) {
			ready++;
			printk("\0016Model %s is ready\n", path);
		} else {
			printk("\0013Model file %s timeout waiting\n", path);
			printk("\0013Model %s is not ready\n", path);
		}
	}
	printk("\0016Model readiness check: %d/%d models ready\n", ready, enabled);
	if (enabled > 0 && ready < enabled) {
		printk("\0013Some enabled NPU models are not ready\n");
		printk("\0013Model files not ready, NPU initialization aborted\n");
		return -ETIMEDOUT;
	}

	mutex_lock(&npu_lock);
	if (npu_module_ready) {
		printk("\0016NPU module already initialized\n");
		mutex_unlock(&npu_lock);
	} else {
		printk("\0016Initializing NPU module...\n");
		ret = npu_module_init();
		if (ret) {
			printk("\0013NPU module initialization failed: %d\n", ret);
			mutex_unlock(&npu_lock);
			printk("\0013NPU module initialization failed\n");
			return ret;
		}
		npu_module_ready = 1;
		printk("\0016NPU module initialized successfully\n");
		mutex_unlock(&npu_lock);
	}

	printk("\0016Initializing all NPU channels...\n");
	created = 0;
	enabled = 0;
	for (i = 0; i != 4; i++) {
		int *state = &npu_chn_state[i];

		npu_info = (u8 *)base + 0xf68 + i * 0x48;
		if (*(int *)npu_info < 0)
			continue;
		enabled++;
		/* Never true here; stock keeps the test of an inlined helper. */
		if (i >= 4) {
			printk("\0013Invalid NPU channel ID: %d\n", i);
			goto channel_failed;
		}
		/*
		 * The state is indexed by the position in the table, while the
		 * channel is created with the configured chn_id.
		 */
		mutex_lock(&npu_lock);
		if (*state == 1) {
			printk("\0016NPU channel %d already created\n", i);
			mutex_unlock(&npu_lock);
			created++;
			continue;
		}
		printk("\0016Creating NPU channel %d with model %s\n",
		       *(int *)npu_info, (char *)(npu_info + 8));
		ret = npu_create_channel(*(u32 *)npu_info, *(u32 *)(npu_info + 4),
					 (char *)(npu_info + 8));
		if (ret) {
			printk("\0013Failed to create NPU channel %d: %d\n",
			       *(int *)npu_info, ret);
			*state = -1;
			mutex_unlock(&npu_lock);
			goto channel_failed;
		}
		*state = 1;
		printk("\0016NPU channel %d created successfully\n", *(int *)npu_info);
		mutex_unlock(&npu_lock);
		created++;
		continue;
channel_failed:
		printk("\0013Failed to initialize NPU channel %d\n", i);
	}
	printk("\0016NPU channels initialization: %d/%d channels successful\n",
	       created, enabled);
	if (created != enabled) {
		printk("\0013NPU channels initialization failed\n");
		/*
		 * This destroys the created channels too, but their state words
		 * in .bss stay 1 (possible vendor bug).
		 */
		deinitialize_npu_module();
		return -1;
	}

	printk("\0016Creating all VI works for NPU processing...\n");
	works = 0;
	for (dev = 0; dev != 4; dev++) {
		u8 *vi_info = (u8 *)base + 4 + dev * 0x210;

		if (!*(u32 *)(vi_info + 4))
			continue;
		for (chn = 0; chn != 3; chn++) {
			u8 *npu_attr = vi_info + 0xe4 + chn * 0x64 + 0x50;
			struct delayed_work *dwork;
			unsigned int j, bound;
			u8 *work_data;

			if (dev > 3 || chn > 2)
				continue;
			if (*(u32 *)npu_attr != 1) {
				printk("\0016NPU not enabled for VI dev %d chn %d\n", dev, chn);
				continue;
			}
			work_data = kzalloc(0x74, GFP_KERNEL);
			if (!work_data) {
				printk("\0013Failed to allocate work data for VI dev %d chn %d\n",
				       dev, chn);
				continue;
			}
			/* mutex_init(), written out to keep the vendor's name */
			__mutex_init((struct mutex *)(work_data + 0x68),
				     "&work_data->lock", &key);

			bound = 0;
			for (j = 0; j < 4; j++) {
				u32 npu_chn = *(u32 *)(npu_attr + 4 + j * 4);

				if (npu_chn > 3)
					continue;
				if (npu_chn_state[npu_chn] == 1) {
					*(u32 *)(work_data + 8 + bound * 4) = npu_chn;
					bound++;
				} else {
					printk("\0014NPU channel %d not initialized, skip binding\n",
					       npu_chn);
				}
			}
			if (!bound) {
				pr_debug("No valid NPU channels for VI dev %d chn %d\n",
					 dev, chn);
				kfree(work_data);
				/* Stock counts this case as a created work too. */
				works++;
				continue;
			}

			*(u32 *)(work_data + 0) = dev;
			*(u32 *)(work_data + 4) = chn;
			*(u32 *)(work_data + 0x18) = bound;
			/* The work handler runs only while both flags are set. */
			*(u32 *)(work_data + 0x1c) = 1;
			*(u32 *)(work_data + 0x20) = 1;
			*(u32 *)(work_data + 0x24) = 0;
			/* Process count, its limit, and the interval in ms. */
			*(u32 *)(work_data + 0x28) = 0;
			*(u32 *)(work_data + 0x2c) = Process_MaxCount;
			*(u32 *)(work_data + 0x30) = Process_Interval;
			dwork = (struct delayed_work *)(work_data + 0x34);
			INIT_DELAYED_WORK(dwork, qs_npu_work_handler);
			*(u8 **)(npu_works + (dev * 3 + chn) * 4) = work_data;
			schedule_delayed_work(dwork, 0);
			printk("\0016Created VI work for dev %d chn %d, bound to %d NPU channels\n",
			       dev, chn, bound);
			works++;
		}
	}
	printk("\0016Created %d VI works for NPU processing\n", works);
	printk("\0016NPU probe initialization completed successfully\n");
	return 0;
}

void qs_npu_init_work_handler(void)
{
	int ret;

	printk("\0016NPU init work handler started\n");
	ret = qs_npu_probe_init((u32)*(unsigned long *)&isp_quick_priv);
	if (ret)
		printk("\0013NPU probe initialization failed in work handler\n");
	else
		printk("\0016NPU probe initialization completed successfully in work handler\n");
}

void qs_npu_remove_cleanup(void)
{
	unsigned int device, channel;
	unsigned long flags;

	printk("\0016Starting NPU remove cleanup...\n");
	printk("\0016Destroying all VI works...\n");
	for (device = 0; device < 4; device++) {
		for (channel = 0; channel < 3; channel++) {
			u8 **slot = (u8 **)(npu_works + (device * 3 + channel) * 4);
			u8 *work = *slot;
			if (!work)
				continue;
			mutex_lock((struct mutex *)(work + 0x68));
			*(u32 *)(work + 0x1c) = 0;
			*(u32 *)(work + 0x20) = 0;
			mutex_unlock((struct mutex *)(work + 0x68));
			if (*(unsigned long *)(work + 0x34) & 1)
				cancel_delayed_work_sync((struct delayed_work *)(work + 0x34));
			kfree(work);
			*slot = NULL;
			printk("\0016Destroyed VI work for dev %d chn %d\n", device, channel);
		}
	}
	printk("\0016All VI works destroyed\n");
	destroy_all_npu_channels();
	for (device = 0; device < 4; device++) {
		u8 *entry = npu_result_lists + device * 12;
		struct list_head *head = (struct list_head *)entry;
		struct list_head *node, *next;

		local_irq_save(flags);
		list_for_each_safe(node, next, head) {
			void **payload = (void **)((u8 *)node + 8);
			list_del(node);
			if (*payload) {
				kfree(*payload);
				*payload = NULL;
			}
			kfree(node);
		}
		*(u32 *)(entry + 8) = 0;
		local_irq_restore(flags);
	}
	deinitialize_npu_module();
	printk("\0016NPU remove cleanup completed\n");
}

int dss_get_qs_vi_info(int base, int index)
{
	return base + index * 0x210 + 4;
}

int dss_qs_vi_info_get_vi_chn_info(int base, int index)
{
	return base + index * 100 + 0xe4;
}

int dss_get_qs_vi_dev_fastae_info(int base, int index)
{
	return base + index * 0x210 + 0x88;
}

int isp_get_qs_vi_drv_ctx(int base, int index)
{
	return base + index * 0x1ccc + 0x1140;
}

int reset_crop(int device)
{
 u8 *vi = (u8 *)isp_quick_priv + device * 0x210;
 int channel;
 *(u32 *)(vi + 0x58) = *(u32 *)(vi + 0x114);
 *(u32 *)(vi + 0x5c) = *(u32 *)(vi + 0x118);
 *(u32 *)(vi + 0x50) = 0;
 *(u32 *)(vi + 0x54) = 0;
 if (vi_dev_set_crop_attr(device, 0, 0, *(u32 *)(vi + 0x114), *(u32 *)(vi + 0x118))) {
  printk("\0013vi_dev_set_crop_attr failed!\n");
  return -1;
 }
 for (channel = 0; channel < 3; channel++) {
  u8 *info = vi + channel * 100;
  u32 width = *(u32 *)(info + 0xf8), height = *(u32 *)(info + 0xfc);
  int left, top, crop_w = *(int *)(info + 0x114), crop_h = *(int *)(info + 0x118);
  if (!crop_w && !crop_h) {
   crop_w = *(int *)(vi + 0x58); crop_h = *(int *)(vi + 0x5c); left = top = 0;
  } else { left = *(int *)(info + 0x10c); top = *(int *)(info + 0x110); }
  printk("\0016chn_crop_left:%d\r\n", left);
  printk("\0016chn_crop_top:%d\r\n", top);
  printk("\0016chn_crop_width:%d\r\n", crop_w);
  printk("\0016chn_crop_height:%d\r\n", crop_h);
  if (vi_dev_set_chn_crop(device, channel, left, top, crop_w, crop_h)) {
   printk("\0013Failed to set vi channel[%d] crop: left[%d] top[%d] w[%d] h[%d]\n", channel, left, top, crop_w, crop_h); return -1;
  }
  printk("\0013set vi channel[%d] crop: left[%d] top[%d] w[%d] h[%d]\n", channel, left, top, crop_w, crop_h);
  if (vi_dev_set_chn_res(device, channel, width, height)) {
   printk("\0013Failed to set vi channel[%d] res w[%d] h[%d]\n", channel, width, height); return -1;
  }
  printk("\0013set vi channel[%d] res w[%d] h[%d]\n", channel, width, height);
 }
 return 0;
}

void print_ae_awb_dynamic_map_policy(u32 *policy)
{
	int i;

	if (!policy) {
		printk("\0016[AE_AWB] Error: policy pointer is NULL!\n");
		return;
	}
	printk("\0016[AE_AWB] ========== Dynamic Map Policy ==========\n");
	printk("\0016[AE_AWB] Dynamic Map Enable : %s\n", *((u8 *)policy + 0x3c) ? "TRUE" : "FALSE");
	printk("\0016[AE_AWB] AE Convert Group Num: %d\n", policy[8]);
	for (i = 0; i < 4 && i < (int)policy[8]; i++)
		printk("\0016[AE_AWB]   [Group %d] Mul: %-6u  Div: %-6u\n", i, policy[i * 2], policy[i * 2 + 1]);
	printk("\0016[AE_AWB] AWB Convert Coef (R/G/B):\n");
	printk("\0016[AE_AWB]   R: Mul=%-6u  Div=%-6u\n", policy[9], policy[10]);
	printk("\0016[AE_AWB]   G: Mul=%-6u  Div=%-6u\n", policy[11], policy[12]);
	printk("\0016[AE_AWB]   B: Mul=%-6u  Div=%-6u\n", policy[13], policy[14]);
	printk("\0016[AE_AWB] ========================================\n");
}

int quick_start_venc_get_chn(void *priv, int channel)
{
	u8 *entry = (u8 *)priv + 0xe8;

	while (entry != (u8 *)priv + 0x928) {
		if (channel == *(int *)(entry + 4))
			return (int)(long)entry;
		if (channel == *(int *)(entry + 0x40))
			return (int)(long)entry;
		if (channel == *(int *)(entry + 0x68))
			return (int)(long)(entry + 100);
		if (channel == *(int *)(entry + 0xa4))
			return (int)(long)(entry + 100);
		if (channel == *(int *)(entry + 0xcc))
			return (int)(long)(entry + 200);
		if (channel == *(int *)(entry + 0x108))
			return (int)(long)(entry + 200);
		entry += 0x210;
	}

	return 0;
}

int quick_start_venc_main(int base)
{
 u8 *p = (u8 *)base, *selected = p + 0x844, *null_base = 0;
 int handles[3] = { -1, -1, -1 }, config[25], bind[5], i, *chn, ret;
 char path[17];
 const char *name = "quick_start_venc_main";
 /* Stock passes a null configuration and reads addresses 0x3c/0x58 on secondary paths. */
 asm volatile("" : "+r" (null_base));
 snprintf(path, sizeof(path), "/dev/venc-chn%d", 0);
 memset(config, 0, sizeof(config));
 printk("\0016%s venc_chn0:(%dx%d),type =%d;venc_chn1:(%dx%d),type =%d\n", name, *(int *)(p+0x848), *(int *)(p+0x84c), *(int *)(p+0x87c), *(int *)(p+0x848), *(int *)(p+0x84c), *(int *)(p+0x87c));
 config[0] = *(int *)(p+0x844);
 qs_venc_fill_config(config, selected);
 handles[0] = qs_venc_chn_open(path, config, *(int *)(p+0x880));
 if (handles[0] == -1) { printk("\0013%s isp_qs_venc_open failed\n", name); return -1; }
 if (*(int *)(p+0x1138) && !*(int *)(p+0x113c) && *(int *)(p+0xb50)) {
  snprintf(path, sizeof(path), "/dev/venc-chn%d", 1);
  memset(config, 0, sizeof(config)); config[0] = *(int *)(p+0x8a0);
  qs_venc_fill_config(config, NULL);
  handles[1] = qs_venc_chn_open(path, config, *(volatile int *)(null_base+0x3c));
  if (handles[1] == -1) { printk("\0013%s isp_qs_venc_open2 failed\n", name); return -1; }
  selected = p+0x8a0;
  if (*(int *)(p+0x1138) == 2) {
   snprintf(path, sizeof(path), "/dev/venc-chn%d", 2);
   memset(config, 0, sizeof(config)); config[0] = *(int *)(p+0x8fc); selected = p+0x8fc;
   qs_venc_fill_config(config, NULL);
   handles[2] = qs_venc_chn_open(path, config, *(volatile int *)(null_base+0x3c));
   if (handles[2] == -1) { printk("\0013%s isp_qs_venc_open3 failed\n", name); return -1; }
  }
 }
 printk("\0016%s handle_id = %d , %d, %d\n", name, handles[0], handles[1], handles[2]);
 for (i = 0; i < 3; i++) {
  int offset = 0xb24 + i * 0x18;
  int limit;
  if (handles[i] == -1) continue;
  limit = i ? *(volatile int *)(null_base+0x58) : *(int *)(selected+0x58);
  if (limit) qs_venc_strictlylimit_frameSize(handles[i], limit);
  chn = (int *)quick_start_venc_get_chn(p, *(int *)(p+offset));
  if (!dss_value_is_valid(chn[1])) {
   if (i == 2) printk("\0013%s vi_chn_info_p->chn_id is invalid\n", name);
   else printk("\0013%s %d vi_chn_info_p->chn_id is invalid\n", name, i ? 0x88d : 0x869);
   return -1;
  }
  bind[0] = chn[1];
  if (!dss_value_is_valid(chn[0])) {
   if (i == 2) printk("\0013%s vi_chn_info_p->dev_id is invalid\n", name);
   else printk("\0013%s %d vi_chn_info_p->dev_id is invalid\n", name, i ? 0x894 : 0x870);
   return -1;
  }
  bind[1] = chn[0]; bind[2] = *(int *)(p+offset+12); bind[3] = *(int *)(p+offset+16); bind[4] = *(int *)(p+offset+20);
  ret = qs_venc_bind_vi_chn(handles[i], bind);
  if (ret == -1) {
   if (i == 2) printk("\0013%s isp_quick_start_venc_bind_vi_chn2 failed\n", name);
   else printk("\0013%s isp_quick_start_venc_bind_vi_chn failed\n", name);
   return -1;
  }
  if (*(int *)(p+offset+8) == 1 && qs_venc_bind_activate(handles[i], 1) == -1) {
   printk("\0013%s isp_quick_start_venc_bind_vi_chn failed\n", name); return -1;
  }
 }
 return handles[0];
}

/*
 * First half of the DSS configuration ioctls. Command names are those of the
 * vendor's isp_quick_ioctl.h, structure names those of its dss.h.
 *
 * Layout of priv used here:
 *   0x0004 + dev * 0x210               struct ak_qs_vi_info, which starts with
 *                                      struct ak_qs_vi_dev_info (0xe4 bytes)
 *   0x00e8 + dev * 0x210 + chn * 0x64  struct ak_qs_vi_chn_info
 *   0x0844 + venc * 0x5c               struct ak_qs_venc_info
 *   0x1108                             mask of modified parts: bit 0 VI device,
 *                                      bit 1 VI channel, bit 2 encoder, bit 31
 *                                      night_mode_light_select changed
 *
 * The meaning of the mask bits is inferred from the commands that set them.
 * -EINVAL is returned for a command that this half does not handle; the caller
 * then tries ak_qs_dss_info_ioctl_part2(). A bad index gives -40 (-ELOOP).
 * A failed copy_from_user() logs in the GET commands only, as in stock.
 */
int ak_qs_dss_info_ioctl_part1(void *priv, unsigned int cmd, unsigned long arg)
{
	u8 *base = priv;
	void __user *user = (void __user *)arg;
	/* Large enough for every GET command; word 0 is the id, word 1 chn_id. */
	u32 info[0x210 / 4];
	u32 *data;
	u8 *entry;

	switch (cmd) {
	case _IO('Q', 2):	/* IO_ISP_QUICK_START_DSS_GET_VI_INFO */
		if (!arg)
			return 0;
		if (copy_from_user(info, user, 0x210)) {
			printk("\0013qs_vi_ioctl_info_t copy_from_user fail!\r\n");
			return -EFAULT;
		}
		if (info[0] > 3) {
			printk("\0013invalid dev_id: %d\n", info[0]);
			return -ELOOP;
		}
		memcpy(info, base + info[0] * 0x210 + 4, 0x210);
		if (copy_to_user(user, info, 0x210)) {
			printk("\0013ak_qs_vi_info copy_to_user fail!\r\n");
			return -EFAULT;
		}
		return 0;

	case _IO('Q', 3):	/* IO_ISP_QUICK_START_DSS_SET_VI_INFO */
		if (!arg)
			return 0;
		data = vmalloc(0x210);
		if (!data) {
			printk("\0013qs_vi_ioctl_info_t vmalloc fail\r\n");
			return -ENOMEM;
		}
		if (copy_from_user(data, user, 0x210)) {
			vfree(data);
			return -EFAULT;
		}
		if (data[0] > 3) {
			printk("\0013invalid dev_id: %d\n", data[0]);
			vfree(data);
			return -ELOOP;
		}
		entry = base + data[0] * 0x210 + 4;
		/* fastae_info.night_mode_light_select */
		if (data[0x94 / 4] != *(u32 *)(entry + 0x94))
			*(u32 *)(base + 0x1108) |= 0x80000000;
		memcpy(entry, data, 0x210);
		*(u32 *)(base + 0x1108) |= 3;
		vfree(data);
		return 0;

	case _IO('Q', 4):	/* IO_ISP_QUICK_START_DSS_GET_VI_DEV_INFO */
		if (!arg)
			return 0;
		if (copy_from_user(info, user, 0xe4)) {
			printk("\0013qs_vi_dev_ioctl_info copy_from_user fail!\r\n");
			return -EFAULT;
		}
		if (info[0] > 3) {
			printk("\0013invalid dev_id: %d\n", info[0]);
			return -ELOOP;
		}
		memcpy(info, base + info[0] * 0x210 + 4, 0xe4);
		if (copy_to_user(user, info, 0xe4)) {
			printk("\0013ak_qs_vi_dev_info copy_to_user fail!\r\n");
			return -EFAULT;
		}
		return 0;

	case _IO('Q', 5):	/* IO_ISP_QUICK_START_DSS_SET_VI_DEV_INFO */
		if (!arg)
			return 0;
		data = vmalloc(0xe4);
		if (!data) {
			printk("\0013qs_vi_dev_ioctl_info vmalloc fail\r\n");
			return -ENOMEM;
		}
		if (copy_from_user(data, user, 0xe4)) {
			vfree(data);
			return -EFAULT;
		}
		if (data[0] > 3) {
			printk("\0013invalid dev_id: %d\n", data[0]);
			vfree(data);
			return -ELOOP;
		}
		entry = base + data[0] * 0x210 + 4;
		/* fastae_info.night_mode_light_select */
		if (data[0x94 / 4] != *(u32 *)(entry + 0x94))
			*(u32 *)(base + 0x1108) |= 0x80000000;
		memcpy(entry, data, 0xe4);
		*(u32 *)(base + 0x1108) |= 1;
		vfree(data);
		return 0;

	case _IO('Q', 6):	/* IO_ISP_QUICK_START_DSS_GET_CHN_ATTR */
		if (!arg)
			return 0;
		if (copy_from_user(info, user, 0x64)) {
			printk("\0013qs_vi_chn_ioctl_info copy_from_user fail!\r\n");
			return -EFAULT;
		}
		if (info[1] > 2 || info[0] > 3) {
			printk("\0013invalid dev_id: %d or chn_id: %d\n", info[0], info[1]);
			return -ELOOP;
		}
		memcpy(info, base + info[0] * 0x210 + info[1] * 0x64 + 0xe8, 0x64);
		if (copy_to_user(user, info, 0x64)) {
			printk("\0013qs_vi_chn_info copy_to_user fail!\r\n");
			return -EFAULT;
		}
		return 0;

	case _IO('Q', 7):	/* IO_ISP_QUICK_START_DSS_SET_CHN_ATTR */
		if (!arg)
			return 0;
		data = vmalloc(0x64);
		if (!data) {
			printk("\0013qs_vi_chn_ioctl_info vmalloc fail\r\n");
			return -ENOMEM;
		}
		if (copy_from_user(data, user, 0x64)) {
			vfree(data);
			return -EFAULT;
		}
		if (data[1] > 2 || data[0] > 3) {
			printk("\0013invalid dev_id: %d or chn_id: %d\n", data[0], data[1]);
			vfree(data);
			return -ELOOP;
		}
		memcpy(base + data[0] * 0x210 + data[1] * 0x64 + 0xe8, data, 0x64);
		*(u32 *)(base + 0x1108) |= 2;
		vfree(data);
		return 0;

	case _IO('Q', 8):	/* IO_ISP_QUICK_START_DSS_GET_VENC_ATTR */
		if (!arg)
			return 0;
		if (copy_from_user(info, user, 0x5c)) {
			printk("\0013qs_venc_ioctl_info copy_from_user fail!\r\n");
			return -EFAULT;
		}
		if (info[0] > 7) {
			printk("\0013invalid venc_id: %d\n", info[0]);
			return -ELOOP;
		}
		memcpy(info, base + info[0] * 0x5c + 0x844, 0x5c);
		if (copy_to_user(user, info, 0x5c)) {
			printk("\0013qs_venc_info copy_to_user fail!\r\n");
			return -EFAULT;
		}
		return 0;

	case _IO('Q', 9):	/* IO_ISP_QUICK_START_DSS_SET_VENC_ATTR */
		if (!arg)
			return 0;
		data = vmalloc(0x5c);
		if (!data) {
			printk("\0013qs_venc_ioctl_info vmalloc fail\r\n");
			return -ENOMEM;
		}
		if (copy_from_user(data, user, 0x5c)) {
			vfree(data);
			return -EFAULT;
		}
		if (data[0] > 7) {
			printk("\0013invalid venc_id: %d\n", data[0]);
			vfree(data);
			return -ELOOP;
		}
		memcpy(base + data[0] * 0x5c + 0x844, data, 0x5c);
		*(u32 *)(base + 0x1108) |= 4;
		vfree(data);
		return 0;

	default:
		return -EINVAL;
	}
}

/*
 * Second half of the DSS configuration ioctls. Command names are those of the
 * vendor's isp_quick_ioctl.h, structure names those of its dss.h.
 *
 * Layout of priv used here:
 *   0x0000              struct ak_qs_dss_info, 0x10c8 bytes
 *   0x0b24 + venc * 0x18  struct ak_qs_video_info
 *   0x0be4 + isp * 0x44   struct ak_qs_isp_info
 *   0x0ec4 + id * 8       struct dss_hw_lumen_sensor
 *   0x0ed4              struct ak_qs_audio_info, 0x94 bytes
 *   0x0f68 + chn * 0x48   struct ak_qs_npu_info
 *   0x10c8              header of dss.bin, 0x40 bytes: word 1 is the header
 *                       checksum, word 6 the data checksum
 *   0x1108              mask of modified parts: bit 3 video, bit 4 ISP, bit 5
 *                       audio, bit 6 NPU, bit 31 also write the MTD partition
 *
 * -EINVAL is returned for a command that this half does not handle. A bad
 * index gives -40 (-ELOOP). A failed copy_from_user() logs in the GET commands
 * only, as in stock.
 *
 * Suspected vendor bugs, kept:
 *  - GET_HW_LUMEN_SENSOR_ATTR copies 0x18 bytes (the size of a video entry)
 *    although an entry has 8. The id at +8 that goes back to user space is then
 *    overwritten with the data that follows the entry;
 *  - COMMIT computes the header checksum from the old header in priv, before
 *    the new data checksum is part of it;
 *  - COMMIT clears the mask of modified parts also when the write failed.
 *
 * Uncertain: the meaning of the mask bits is inferred from the commands that
 * set them.
 */
int ak_qs_dss_info_ioctl_part2(void *priv, unsigned int cmd, unsigned long arg)
{
	u8 *base = priv;
	void __user *user = (void __user *)arg;
	/* Shared by all GET commands and the file header; 0x48 as in stock. */
	u32 info[0x48 / 4];
	struct file *file;
	mm_segment_t old_fs;
	u32 *data;
	int ret;

	switch (cmd) {
	case _IO('Q', 10):	/* IO_ISP_QUICK_START_DSS_GET_VIDEO_INFO */
		if (!arg)
			return 0;
		if (copy_from_user(info, user, 0x1c)) {
			printk("\0013qs_video_ioctl_info copy_from_user fail!\r\n");
			return -EFAULT;
		}
		/* struct ak_qs_video_info, then the venc_id at +0x18 */
		if (info[6] > 7) {
			printk("\0013invalid venc_id: %d\n", info[6]);
			return -ELOOP;
		}
		memcpy(info, base + info[6] * 0x18 + 0xb24, 0x18);
		if (copy_to_user(user, info, 0x1c)) {
			printk("\0013qs_video_info copy_to_user fail!\r\n");
			return -EFAULT;
		}
		return 0;

	case _IO('Q', 11):	/* IO_ISP_QUICK_START_DSS_SET_VIDEO_INFO */
		if (!arg)
			return 0;
		data = vmalloc(0x1c);
		if (!data) {
			printk("\0013qs_video_ioctl_info vmalloc fail\r\n");
			return -ENOMEM;
		}
		if (copy_from_user(data, user, 0x1c)) {
			vfree(data);
			return -EFAULT;
		}
		if (data[6] > 7) {
			printk("\0013invalid venc_id: %d\n", data[6]);
			vfree(data);
			return -ELOOP;
		}
		memcpy(base + data[6] * 0x18 + 0xb24, data, 0x18);
		*(u32 *)(base + 0x1108) |= 8;
		vfree(data);
		return 0;

	case _IO('Q', 12):	/* IO_ISP_QUICK_START_DSS_GET_ISP_INFO */
		if (!arg)
			return 0;
		if (copy_from_user(info, user, 0x44)) {
			printk("\0013qs_isp_ioctl_info_t copy_from_user fail!\r\n");
			return -EFAULT;
		}
		if (info[0] > 7) {
			printk("\0013invalid isp_id: %d\n", info[0]);
			return -ELOOP;
		}
		memcpy(info, base + info[0] * 0x44 + 0xbe4, 0x44);
		if (copy_to_user(user, info, 0x44)) {
			printk("\0013isp_info copy_to_user fail!\r\n");
			return -EFAULT;
		}
		return 0;

	case _IO('Q', 13):	/* IO_ISP_QUICK_START_DSS_SET_ISP_INFO */
		if (!arg)
			return 0;
		data = vmalloc(0x44);
		if (!data) {
			printk("\0013qs_isp_ioctl_info_t vmalloc fail\r\n");
			return -ENOMEM;
		}
		if (copy_from_user(data, user, 0x44)) {
			vfree(data);
			return -EFAULT;
		}
		if (data[0] > 7) {
			printk("\0013invalid isp_id: %d\n", data[0]);
			vfree(data);
			return -ELOOP;
		}
		memcpy(base + data[0] * 0x44 + 0xbe4, data, 0x44);
		*(u32 *)(base + 0x1108) |= 0x10;
		vfree(data);
		return 0;

	case _IO('Q', 14):	/* IO_ISP_QUICK_START_DSS_GET_AUDIO_ATTR */
		if (!arg)
			return 0;
		if (copy_to_user(user, base + 0xed4, 0x94)) {
			printk("\0013audio_info copy_to_user fail!\r\n");
			return -EFAULT;
		}
		return 0;

	case _IO('Q', 15):	/* IO_ISP_QUICK_START_DSS_SET_AUDIO_ATTR */
		if (!arg)
			return 0;
		data = vmalloc(0x94);
		if (!data) {
			printk("\0013qs_audio_ioctl_info vmalloc fail\r\n");
			return -ENOMEM;
		}
		if (copy_from_user(data, user, 0x94)) {
			vfree(data);
			return -EFAULT;
		}
		memcpy(base + 0xed4, data, 0x94);
		*(u32 *)(base + 0x1108) |= 0x20;
		vfree(data);
		return 0;

	case _IO('Q', 16):	/* IO_ISP_QUICK_START_DSS_GET_NPU_ATTR */
		if (!arg)
			return 0;
		if (copy_from_user(info, user, 0x48)) {
			printk("\0013qs_npu_ioctl_info copy_from_user fail!\r\n");
			return -EFAULT;
		}
		if (info[0] > 3) {
			printk("\0013invalid chn_id: %d\n", info[0]);
			return -ELOOP;
		}
		memcpy(info, base + info[0] * 0x48 + 0xf68, 0x48);
		if (copy_to_user(user, info, 0x48)) {
			printk("\0013npu_info copy_to_user fail!\r\n");
			return -EFAULT;
		}
		return 0;

	case _IO('Q', 17):	/* IO_ISP_QUICK_START_DSS_SET_NPU_ATTR */
		if (!arg)
			return 0;
		data = vmalloc(0x48);
		if (!data) {
			printk("\0013qs_npu_ioctl_info vmalloc fail\r\n");
			return -ENOMEM;
		}
		if (copy_from_user(data, user, 0x48)) {
			vfree(data);
			return -EFAULT;
		}
		if (data[0] > 3) {
			printk("\0013invalid chn_id: %d\n", data[0]);
			vfree(data);
			return -ELOOP;
		}
		memcpy(base + data[0] * 0x48 + 0xf68, data, 0x48);
		*(u32 *)(base + 0x1108) |= 0x40;
		vfree(data);
		return 0;

	case _IO('Q', 18):	/* IO_ISP_QUICK_START_DSS_GET_HW_LUMEN_SENSOR_ATTR */
		if (!arg)
			return 0;
		if (copy_from_user(info, user, 0xc)) {
			printk("\0013qs_hw_lumen_sensor_ioctl_info copy_from_user fail!\r\n");
			return -EFAULT;
		}
		/* struct dss_hw_lumen_sensor, then the id at +8 */
		if (info[2] > 1) {
			printk("\0013invalid hw_lumen_sensor_id: %d\n", info[2]);
			return -ELOOP;
		}
		memcpy(info, base + info[2] * 8 + 0xec4, 0x18);
		if (copy_to_user(user, info, 0xc)) {
			printk("\0013qs_hw_lumen_sensor_info copy_to_user fail!\r\n");
			return -EFAULT;
		}
		return 0;

	case _IO('Q', 19):	/* IO_ISP_QUICK_START_DSS_INFO_COMMIT */
		if (!*(u32 *)(base + 0x1108))
			return 0;
		file = filp_open("/etc/config/dss.bin", O_RDWR, 0);
		if (IS_ERR_OR_NULL(file)) {
			printk("\0013creat and open %s fail, fd:%p\n",
			       "/etc/config/dss.bin", file);
			ret = -ENOENT;
		} else {
			old_fs = get_fs();
			set_fs(KERNEL_DS);
			memcpy(info, base + 0x10c8, 0x40);
			info[6] = ak_image_get_qs_dsum(base);
			info[1] = ak_image_get_qs_hsum(base);
			if (vfs_write(file, (const char __user *)info, 0x40,
				      &file->f_pos) < 0) {
				printk("\0013write %s header fail\n",
				       "/etc/config/dss.bin");
				ret = -EIO;
			} else if (vfs_write(file, (const char __user *)base,
					     0x10c8, &file->f_pos) < 0) {
				printk("\0013write %s fail\n",
				       "/etc/config/dss.bin");
				ret = -EIO;
			} else {
				printk("\0016%s update ok\n",
				       "/etc/config/dss.bin");
				ret = 0;
			}
			set_fs(old_fs);
			filp_close(file, NULL);
		}
		if (ret) {
			/* 3061 is the source line stock passes. */
			printk("\0013%s :%d , wirte dss.bin to '%s‘ fail\n",
			       "ak_qs_dss_info_ioctl_part2", 3061,
			       "/etc/config/dss.bin");
			*(u32 *)(base + 0x1108) = 0;
			return ret;
		}
		if (*(s32 *)(base + 0x1108) < 0)
			qs_write_dss_to_flash(base);
		*(u32 *)(base + 0x1108) = 0;
		return 0;

	default:
		return -EINVAL;
	}
}

/*
 * unlocked_ioctl of the quick start device. Three handlers try the command
 * first; -EINVAL from one passes it on to the next. The two SVP (NPU detection)
 * commands are handled here. Command and field names are those of the vendor's
 * isp_quick_ioctl.h.
 *
 * struct quick_start_svp_info, 0x1e18c bytes: chn_id, total_frame, bSvpExit,
 * then 32 results of 0xf0c bytes from +0xc.
 * npu_result_lists has 12 bytes per NPU channel: list head, then element count. A
 * list node holds its result pointer at +8 (see qs_npu_work_handler()).
 * npu_works has the work data pointers, 3 VI channels per device: +0x1c and
 * +0x20 run flags, +0x24 state (1 while running), +0x28 process count, +0x34
 * the delayed_work, +0x68 the mutex.
 *
 * Suspected vendor bugs, kept:
 *  - GET_SVP_INFO does not check chn_id before it indexes npu_result_lists;
 *  - it leaks the info buffer when either user copy fails;
 *  - results after the 32nd are freed without being reported, and total_frame
 *    does not count them;
 *  - a bad argument to SET_SVP_CTRL also logs "unsupported ioctl command".
 *
 * Uncertain: which VI channel types the chn_id values 0 to 7 and 0x10 to 0x13
 * stand for. Only their mapping to the channels 0, 1 and 2 is visible.
 */
long ak_quick_start_ioctl(struct file *file, unsigned int cmd, unsigned long arg)
{
	void __user *user = (void __user *)arg;
	int ret;

	printk("\0016ak_quick_start_ioctl %d\n", _IOC_NR(cmd));

	ret = isp_quick_start_ioctl((int)isp_quick_priv, cmd, arg);
	if (ret != -EINVAL)
		return ret;
	ret = ak_qs_dss_info_ioctl_part1(isp_quick_priv, cmd, arg);
	if (ret != -EINVAL)
		return ret;
	ret = ak_qs_dss_info_ioctl_part2(isp_quick_priv, cmd, arg);
	if (ret != -EINVAL)
		return ret;

	switch (cmd) {
	case _IO('Q', 30): { /* IO_QUICK_START_GET_SVP_INFO */
		struct list_head *head, *node, *next;
		unsigned long flags;
		int chn_id = 0;
		int total_frame = 0;
		u8 *info;

		info = kmalloc(0x1e18c, GFP_KERNEL);
		if (!info) {
			printk("\0013Failed to alloc memory for svp_info in ioctl\n");
			return -ENOMEM;
		}
		if (copy_from_user(&chn_id, user, sizeof(chn_id)))
			return -EFAULT;

		local_irq_save(flags);
		head = (struct list_head *)(npu_result_lists + chn_id * 12);
		list_for_each(node, head) {
			void *result = *(void **)((u8 *)node + 8);

			if (result)
				memcpy(info + 0xc + total_frame * 0xf0c, result, 0xf0c);
			total_frame++;
			if (total_frame >= 32)
				break;
		}
		*(int *)(info + 4) = total_frame;

		list_for_each_safe(node, next, head) {
			void **result = (void **)((u8 *)node + 8);

			list_del(node);
			if (*result) {
				kfree(*result);
				*result = NULL;
			}
			kfree(node);
		}
		*(u32 *)(npu_result_lists + chn_id * 12 + 8) = 0;
		local_irq_restore(flags);

		*(int *)info = chn_id;
		*(int *)(info + 8) = 0;		/* bSvpExit */
		if (copy_to_user(user, info, 0x1e18c))
			return -1;
		kfree(info);
		return 0;
	}

	case _IO('Q', 31): { /* IO_QUICK_START_SET_SVP_CTRL */
		struct {
			unsigned int dev_id;
			unsigned int chn_id;
			int svp_enable;
		} ctrl;
		struct delayed_work *dwork;
		unsigned int chn;
		int count;
		u8 *work;

		if (!arg)
			break;
		if (copy_from_user(&ctrl, user, sizeof(ctrl)))
			return -EFAULT;

		switch (ctrl.chn_id) {
		case 0:
		case 2:
		case 4:
		case 6:
			chn = 0;
			break;
		case 1:
		case 3:
		case 5:
		case 7:
			chn = 1;
			break;
		case 0x10 ... 0x13:
			chn = 2;
			break;
		default:
			chn = ctrl.chn_id;
			break;
		}
		if (chn > 2 || ctrl.dev_id > 3) {
			printk("\0013Invalid device or channel ID: dev %d, chn %d\n",
			       ctrl.dev_id, ctrl.chn_id);
			break;
		}
		work = *(u8 **)(npu_works + (ctrl.dev_id * 3 + chn) * 4);
		if (!work) {
			printk("\0013VI work data not found for dev %d chn %d\n",
			       ctrl.dev_id, chn);
			break;
		}

		mutex_lock((struct mutex *)(work + 0x68));
		*(int *)(work + 0x20) = ctrl.svp_enable;
		if (!ctrl.svp_enable) {
			*(int *)(work + 0x1c) = 0;
			printk("\0016SVP disabled for VI dev %d chn %d\n",
			       ctrl.dev_id, chn);
		} else {
			*(int *)(work + 0x1c) = 1;
			*(int *)(work + 0x28) = 0;
			printk("\0016SVP enabled for VI dev %d chn %d\n",
			       ctrl.dev_id, chn);
		}
		mutex_unlock((struct mutex *)(work + 0x68));

		dwork = (struct delayed_work *)(work + 0x34);
		if (ctrl.svp_enable) {
			if (delayed_work_pending(dwork))
				cancel_delayed_work_sync(dwork);
			schedule_delayed_work(dwork, 0);
			return 0;
		}

		if (delayed_work_pending(dwork))
			cancel_delayed_work_sync(dwork);
		/* Wait up to 100 ms for a pass that is still running. */
		count = 0;
		while (*(int *)(work + 0x24) == 1) {
			if (++count > 10)
				break;
			msleep(10);
		}
		printk("\0016workqueue stat is:[%d], cnt [%d], process_count[%d]\n",
		       *(int *)(work + 0x24), count, *(int *)(work + 0x28));
		return 0;
	}
	}

	printk("\0013unsupported ioctl command: 0x%x\n", cmd);
	return -EINVAL;
}

void print_image_header(u32 *header)
{
	if (!header) {
		printk("\0013image_header is NULL!\n");
		return;
	}

	printk("\0016------ Image Header Info ------\n");
	printk("\0016Magic:     0x%08X\n", header[0]);
	printk("\0016Header CRC: 0x%08X\n", header[1]);
	printk("\0016Timestamp: %u\n", header[2]);
	printk("\0016Data Size: %u bytes\n", header[3]);
	printk("\0016Data CRC:  0x%08X\n", header[6]);
	printk("\0016Load Addr: 0x%08X\n", header[4]);
	printk("\0016Entry Pt:  0x%08X\n", header[5]);
	printk("\0016OS:        %u\n", *(u8 *)&header[7]);
	printk("\0016Arch:      %u\n", *((u8 *)header + 0x1d));
	printk("\0016Type:      %u\n", *((u8 *)header + 0x1e));
	printk("\0016Comp:      %u\n", *((u8 *)header + 0x1f));
	printk("\0016Name:      %.32s\n", (char *)&header[8]);
	printk("\0016-------------------------------\n");
}

void printf_fast_ae_status(const unsigned int *status, int index)
{
	const char *header = "\0016from Efficient Core fast_ae_status[%d]: \n";

	printk(header, index);
	printk("\0016-- fastae_conv_frames %d\n", status[0]);
	printk("\0016-- fastae_max_frames %d\n", status[1]);
	printk("\0016-- fastae_is_timeout %d\n", status[2]);
	printk("\0016-- current_day_night_mode %d\n", status[3]);
	printk("\0016-- isp_sub_file_index %d\n", status[4]);
	printk("\0016-- current_lumi:target_lumi (%d:%d)\n", status[5],
	       status[6]);
}

int print_ipip_vi_dev_status(u8 *status, int index)
{
 u8 *ircut, *led, *state;
 if (!status)
  return printk("\0016status is NULL!\n");
 printk("\0016========================================\n");
 printk("\0016  ipip_vi_dev_status  \n");
 printk("\0016========================================\n\n");
 printk("\0016[IRCUT information] \n");
 printk("\0016----------------------------------------\n");
 printk("\0016IRCUT[%d]:\n", index);
 ircut = status + index * 0x10;
 state = status + index * 4;
 printk("\0016  ircut_a_gpio: gpio=%d, value=%d\n", *(int *)(ircut), *(int *)(ircut + 4));
 printk("\0016  ircut_b_gpio: gpio=%d, value=%d\n", *(int *)(ircut + 8), *(int *)(ircut + 12));
 printk("\0016  ircut_a_curstate[%d] = %d\n", index, *(int *)(state + 0x40));
 printk("\0016  ircut_b_curstate[%d] = %d\n", index, *(int *)(state + 0x50));
 printk("\0016\n");
 printk("\0016[LED information]\n");
 printk("\0016----------------------------------------\n");
 printk("\0016LED[%d]:\n", index);
 led = status + index * 0x20;
 printk("\0016  ircut_led_type = %d\n", *(int *)(led + 0x60));
 if (*(int *)(led + 0x60) == 0) {
  printk("\0016 (GPIO mode)\n");
  printk("\0016    irled_gpio: gpio=%d, value=%d\n", *(int *)(led + 0x64), *(int *)(led + 0x68));
 } else {
  printk("\0016 (PWM mode)\n");
  printk("\0016    irled_pwm: pwm_id=%d, duty_ns=%d, period_ns=%d\n", *(int *)(led + 0x64), *(int *)(led + 0x68), *(int *)(led + 0x6c));
 }
 printk("\0016----------------------------------------\n");
 printk("\0016  whiteled_type = %d", *(int *)(led + 0x70));
 if (*(int *)(led + 0x70) == 0) {
  printk("\0016 (GPIO mode)\n");
  printk("\0016    whiteled_gpio: gpio=%d, value=%d\n", *(int *)(led + 0x74), *(int *)(led + 0x78));
 } else {
  printk("\0016 (PWM mode)\n");
  printk("\0016    whiteled_pwm: pwm_id=%d, duty_ns=%d, period_ns=%d\n", *(int *)(led + 0x74), *(int *)(led + 0x78), *(int *)(led + 0x7c));
 }
 printk("\0016  whiteled_curstate[%d] = %d\n", index, *(int *)(state + 0xe0));
 printk("\0016  irled_curstate[%d] = %d\n", index, *(int *)(state + 0xf0));
 printk("\0016\n");
 return printk("\0016========================================\n");
}

int qs_get_dss_vi_dev_enable_num(u8 *base)
{
	u8 *entry;
	int count = 0;

	for (entry = base; entry != base + 0x840; entry += 0x210) {
		if (dss_value_is_valid(*(u32 *)(entry + 8)) == 1)
			count++;
	}
	pr_debug("%s vi run capture %d cis\n",
		 "qs_get_dss_vi_dev_enable_num", count);
	return count;
}

int print_ircut_led_status(u8 *status, int index)
{
 u8 *ircut, *led, *state;
 if (!status)
  return printk("\0016status is NULL!\n");
 printk("\0016========================================\n");
 printk("\0016  ipip_vi_dev_status  \n");
 printk("\0016========================================\n\n");
 printk("\0016[IRCUT 信息] \n");
 printk("\0016----------------------------------------\n");
 printk("\0016IRCUT[%d]:\n", index);
 ircut = status + index * 0x10;
 state = status + index * 4;
 printk("\0016  ircut_a_gpio: gpio=%d, value=%d\n", *(int *)(ircut), *(int *)(ircut + 4));
 printk("\0016  ircut_b_gpio: gpio=%d, value=%d\n", *(int *)(ircut + 8), *(int *)(ircut + 12));
 printk("\0016  ircut_a_curstate[%d] = %d\n", index, *(int *)(state + 0x40));
 printk("\0016  ircut_b_curstate[%d] = %d\n", index, *(int *)(state + 0x50));
 printk("\0016\n");
 printk("\0016[LED 信息]\n");
 printk("\0016----------------------------------------\n");
 printk("\0016LED[%d]:\n", index);
 led = status + index * 0x20;
 printk("\0016  ircut_led_type = %d\n", *(int *)(led + 0x60));
 if (*(int *)(led + 0x60) == 0) {
  printk("\0016 (GPIO方式)\n");
  printk("\0016    irled_gpio: gpio=%d, value=%d\n", *(int *)(led + 0x64), *(int *)(led + 0x68));
 } else {
  printk("\0016 (PWM方式)\n");
  printk("\0016    irled_pwm: pwm_id=%d, duty_ns=%d, period_ns=%d\n", *(int *)(led + 0x64), *(int *)(led + 0x68), *(int *)(led + 0x6c));
 }
 printk("\0016----------------------------------------\n");
 printk("\0016  whiteled_type = %d", *(int *)(led + 0x70));
 if (*(int *)(led + 0x70) == 0) {
  printk("\0016 (GPIO方式)\n");
  printk("\0016    whiteled_gpio: gpio=%d, value=%d\n", *(int *)(led + 0x74), *(int *)(led + 0x78));
 } else {
  printk("\0016 (PWM方式)\n");
  printk("\0016    whiteled_pwm: pwm_id=%d, duty_ns=%d, period_ns=%d\n", *(int *)(led + 0x74), *(int *)(led + 0x78), *(int *)(led + 0x7c));
 }
 printk("\0016  whiteled_curstate[%d] = %d\n", index, *(int *)(state + 0xe0));
 printk("\0016  irled_curstate[%d] = %d\n", index, *(int *)(state + 0xf0));
 printk("\0016\n");
 return printk("\0016========================================\n");
}

int qs_get_dss_vi_chn_stitch(char *dev)
{
	int count = 0;
	int i;

	for (i = 0; i < 4; i++, dev += 0x210) {
		if (*(int *)(dev + 0x124) || *(int *)(dev + 0x188))
			count++;
	}
	if (count)
		pr_debug("%s vi run stitch\n", __func__);
	return count;
}

int ak_qs_save_cur_ircut_led_status(void *dst, void *src)
{
	u8 *out = dst;
	u8 *in = src;
	int i;

	if (!dst || !src)
		return -1;
	memcpy(out, in, 0x10);
	for (i = 0; i < 4; i++) {
		*(u32 *)(out + 0x40 + i * 4) = *(u32 *)(in + 0x40 + i * 4);
		*(u32 *)(out + 0x50 + i * 4) = *(u32 *)(in + 0x50 + i * 4);
	}
	memcpy(out + 0x60, in + 0x60, 0x20);
	for (i = 0; i < 4; i++) {
		*(u32 *)(out + 0xe0 + i * 4) = *(u32 *)(in + 0xe0 + i * 4);
		*(u32 *)(out + 0xf0 + i * 4) = *(u32 *)(in + 0xf0 + i * 4);
	}
	return 0;
}

/*
 * Probe of the quick start device. Stock has read_args_partition_to_file() and
 * isp_quick_start_vi_enable() inlined; their names come from the log strings.
 *
 * Globals without a symbol of their own:
 *   venc_stream_info_ptr  pointer to the 12-byte stream info that
 *               ak_qs_venc_rx_callback() fills
 *   npu_ipi_client  struct ipi_client of the vendor's ak_ipi.h: tx_block, data,
 *               rx_callback at +8
 *   npu_init_work  delayed work that initialises the NPU
 *
 * isp_quick_priv (0xa460 bytes) starts with struct ak_qs_dss_info. Used here:
 *   0x0010            configuration file name of VI device 0
 *   0x0058, 0x005c    + dev * 0x210, width and height passed to
 *                     isp_qs_set_dev_enable()
 *   0x0100            + dev * 0x210 + chn * 0x64, frame depth of the channel
 *   0x0b38            + venc * 0x18, word +0x14 of a video entry
 *   0x110c..0x1118    four words cleared here
 *   0x1138, 0x113c    multi_mode (enabled VI devices - 1), stitch flag
 *   0x8470            saved IR-cut and LED status
 *
 * NOT REPRODUCED: read_args_partition_to_file() stores the two checksums with
 * the address of its buffer pointer instead of the buffer. In stock the words
 * at &buf + 4 and &buf + 0x18 are the read length, which is dead by then, and
 * the saved r7 of the caller. So stock returns to the driver core with r7 set
 * to the data checksum, and the file keeps the header read from flash. C
 * cannot name the saved register. The struct below gives both stores a place,
 * so the file contents are the same but the caller's r7 survives.
 *
 * Other suspected vendor bugs, kept:
 *  - ak_wait_fast_vi_close() and ak_get_vi_dev_status() can return NULL and the
 *    result is copied unchecked, as is the 12-byte allocation;
 *  - filp_close() is called with the error pointer when filp_open() fails;
 *  - every g_isp_config[] entry gets the file name of device 0, and its length
 *    is not checked against the 0x102-byte buffer;
 *  - a failing isp_quick_start_vi_main() is logged and "OK" follows;
 *  - returning after a failed isp_qs_open() leaves the misc device registered
 *    and the memory allocated.
 */
int ak_quick_start_probe(struct platform_device *pdev)
{
	const char *const dss_path = "/etc/config/dss.bin";
	struct device_node *np;
	s64 start_ms;
	s64 end_ms;
	u8 *priv;
	int multi_mode;
	int count;
	int i, j;

	printk("\0016<%s> enter\n", "ak_quick_start_probe");

	*(void **)venc_stream_info_ptr = kmalloc(12, GFP_KERNEL);
	memset(*(void **)venc_stream_info_ptr, 0, 12);

	{
		void *status = ak_wait_fast_vi_close();

		memset(g_fast_ae_info, 0, 0xe4);
		memcpy(g_fast_ae_info, status, 0xe4);
		status = ak_get_vi_dev_status();
		memset(g_fast_vi_dev_info, 0, 0x100);
		memcpy(g_fast_vi_dev_info, status, 0x100);
	}

	/* g_fast_ae_info: u32 count, then 56-byte records. */
	for (i = 0; i < *(int *)g_fast_ae_info; i++) {
		printf_fast_ae_status((const unsigned int *)(g_fast_ae_info + 4 + i * 56), i);
		print_ipip_vi_dev_status(g_fast_vi_dev_info, i);
	}
	printk("\0016ak_wait_vicap_done ok! AK_ISP_AE_FAST sizeof=%d\n", 0xe4);

	*(void **)(npu_ipi_client + 8) = ak_qs_venc_rx_callback;
	ak_ipi_request_channel((struct ipi_client *)npu_ipi_client, 2);

	start_ms = ktime_to_ms(ktime_get());

	/* stock: ak_mi_platform_device_get_dev_of_node() */
	np = pdev->dev.of_node;
	if (!np || !of_device_is_available(np)) {
		printk("\0013isp do not run fast start task!\n");
		return -1;
	}

	if (!isp_quick_priv) {
		isp_quick_priv = kmalloc(0xa460, GFP_KERNEL);
		if (!isp_quick_priv) {
			printk("\0013err: isp_quick_priv malloc fail\n");
			return -1;
		}
	}
	memset(isp_quick_priv, 0, 0xa460);

	printk("\0016<%s> misc_register\n", "ak_quick_start_probe");
	if (misc_register(&ak_quick_start_miscdev)) {
		printk("\0013<%s> register miscdev failed\n", "ak_quick_start_probe");
		return -1;
	}

	ak_qs_save_cur_ircut_led_status((u8 *)isp_quick_priv + 0x8470,
					g_fast_vi_dev_info);

	if (qs_read_dss_from_file(isp_quick_priv, dss_path)) {
		/* read_args_partition_to_file() */
		struct {
			void *buf;
			size_t retlen;
			u32 pad[5];
		} frame;
		struct mtd_info *mtd;
		struct file *file;
		mm_segment_t old_fs;
		size_t size;
		int ret;

		frame.buf = NULL;
		mtd = get_mtd_device_nm("ARGS");
		if (IS_ERR_OR_NULL(mtd)) {
			printk("\0013get_mtd_device_nm '%s' failed\n", "ARGS");
			goto read_failed;
		}
		printk("\0016%s found MTD partition: %s, size=%llu\n",
		       "read_args_partition_to_file", mtd->name, mtd->size);
		size = (size_t)mtd->size;
		if (size > 0xffff)
			size = 0x10000;
		frame.buf = vmalloc(size);
		if (!frame.buf) {
			printk("\0013vmalloc failed, size=%zu\n", size);
			put_mtd_device(mtd);
			goto read_failed;
		}

		ret = mtd_read(mtd, 0, size, &frame.retlen, frame.buf);
		if (ret) {
			printk("\0013mtd_read failed, ret=%d\n", ret);
		} else if (size != frame.retlen) {
			printk("\0013mtd_read partial, expected=%zu, actual=%zu\n",
			       size, frame.retlen);
			ret = -EIO;
		} else {
			printk("\0016read %zu bytes from partition '%s'\n",
			       size, "ARGS");
			file = filp_open(dss_path, O_RDWR | O_CREAT | O_TRUNC | O_SYNC,
					 0755);
			if (IS_ERR(file)) {
				printk("\0013filp_open '%s' failed\n", dss_path);
				ret = PTR_ERR(file);
			} else {
				/* Vendor bug, see above: meant to be frame.buf. */
				u32 *header = (u32 *)&frame;
				u8 *image = frame.buf;

				header[1] = get_check_sum(image + 8, 0x38);
				header[6] = get_check_sum(image + 0x40, 0x10c8);

				old_fs = get_fs();
				set_fs(KERNEL_DS);
				if (vfs_write(file, (const char __user *)frame.buf,
					      size, &file->f_pos) < 0) {
					printk("\0013write %s header fail\n", dss_path);
					set_fs(old_fs);
					ret = -EIO;
				} else {
					set_fs(old_fs);
					printk("\0016saved %d bytes to '%s'\n",
					       (int)size, dss_path);
				}
			}
			filp_close(file, NULL);
		}
		vfree(frame.buf);
		put_mtd_device(mtd);
		if (ret) {
read_failed:
			printk("\0013Failed to read dss.bin from %s partition and output to %s\n",
			       "ARGS", dss_path);
			goto free_priv;
		}
		if (qs_read_dss_from_file(isp_quick_priv, dss_path)) {
			printk("\0013dss.bin does not exist. Please verify %s existence ...\n",
			       dss_path);
			goto free_priv;
		}
	}

	priv = isp_quick_priv;
	*(int *)(priv + 0x1138) = qs_get_dss_vi_dev_enable_num(priv) - 1;
	*(int *)((u8 *)isp_quick_priv + 0x113c) = qs_get_dss_vi_chn_stitch((char *)priv);
	printk("\0013isp_quick_priv->multi_mode %d \n",
	       *(int *)((u8 *)isp_quick_priv + 0x1138));
	multi_mode = *(int *)((u8 *)isp_quick_priv + 0x1138);
	if (multi_mode > 3) {
		printk("\0013multi_mode is err, multi_mode:%d\r\n", multi_mode);
		goto free_priv;
	}
	for (i = 0; i < 4; i++)
		*(u32 *)((u8 *)isp_quick_priv + 0x110c + i * 4) = 0;

	count = multi_mode + 1;
	for (i = 0; i < count; i++) {
		if (isp_qs_open(i)) {
			printk("\0013%s isp_qs_open failed\n", "ak_quick_start_probe");
			return -1;
		}
	}

	for (i = 0; i < count; i++) {
		const char *cfg_name;

		for (j = 0; j < 3; j++) {
			u32 *depth = (u32 *)((u8 *)isp_quick_priv + i * 0x210 +
					     j * 0x64 + 0x100);

			if (!*depth)
				*depth = vi_chn_frame_depth[j];
		}
		/* Stock logs this line twice. */
		printk("\0016file_num:%d, dev_id:%d szPropName %s\n", 1, i, "isp_cfg_file");
		printk("\0016file_num:%d, dev_id:%d szPropName %s\n", 1, i, "isp_cfg_file");

		g_isp_config[i] = kmalloc(0x102, GFP_KERNEL);
		if (!g_isp_config[i]) {
			printk("\0013g_isp_config[%d] kmalloc fail\n", i);
			goto free_config;
		}
		memset(g_isp_config[i], 0, 0x102);
		g_isp_config_file_num[i] = 1;
		cfg_name = (const char *)isp_quick_priv + 0x10;
		memcpy(g_isp_config[i], cfg_name, strlen(cfg_name));
	}

	if (quick_start_get_misc_chn_attr(np, isp_quick_priv)) {
		printk("\0013%s isp quick start get misc attr fail\n", "ak_quick_start_probe");
		goto free_config;
	}
	printk("\0016%s isp quick start get misc attr OK\n", "ak_quick_start_probe");

	if (*(u32 *)(priv + 0xb38) || *(u32 *)(priv + 0xb50) || *(u32 *)(priv + 0xb68))
		quick_start_venc_main((int)isp_quick_priv);

	printk("\0016%s isp_quick_start_vi_main start\n", "ak_quick_start_probe");
	for (i = 0; i < count; i++) {
		if (isp_quick_start_vi_main(i, (int)isp_quick_priv))
			printk("\0013%s isp_quick_start_vi_main failed\n",
			       "ak_quick_start_probe");
	}
	printk("\0016%s isp_quick_start_vi_main OK\n", "ak_quick_start_probe");

	if (*(int *)((u8 *)isp_quick_priv + 0x113c)) {
		if (isp_qs_create_stitch_chn(0, (int)isp_quick_priv)) {
			printk("\0013%s isp_qs_create_stitch_chn VIDEO_DEV0 failed\n",
			       "ak_quick_start_probe");
			goto free_config;
		}
		if (isp_qs_create_stitch_chn(1, (int)isp_quick_priv)) {
			printk("\0013%s isp_qs_create_stitch_chn VIDEO_DEV0 failed\n",
			       "ak_quick_start_probe");
			goto free_config;
		}
	}

	printk("\0016%s isp_quick_start_vi_enable start\n", "ak_quick_start_probe");
	for (i = 0; i < count; i++) {
		/* isp_quick_start_vi_enable() */
		u8 *base = isp_quick_priv;

		printk("\0016%s isp_qs_set_dev_enable \n", "isp_quick_start_vi_enable");
		if (isp_qs_set_dev_enable(i, (int)base,
					  *(int *)(base + i * 0x210 + 0x58),
					  *(int *)(base + i * 0x210 + 0x5c))) {
			printk("\0013%s isp_qs_set_dev_enable failed\n",
			       "isp_quick_start_vi_enable");
			goto enable_failed;
		}
		printk("\0016%s isp_qs_set_chn_enable\n", "isp_quick_start_vi_enable");
		if (isp_qs_set_chn_enable(i, (int)base)) {
			printk("\0013%s isp_qs_set_chn_enable failed\n",
			       "isp_quick_start_vi_enable");
			goto enable_failed;
		}
	}
	printk("\0016%s isp_quick_start_vi_enable ok\n", "ak_quick_start_probe");

	end_ms = ktime_to_ms(ktime_get());
	printk("\0016quick_isp_timestamp: start:%d ms end:%d ms\r\n",
	       (int)start_ms, (int)end_ms);
	printk("\0016<%s> register miscdev OK\n", "ak_quick_start_probe");

	printk("\0016Scheduling NPU initialization with delayed work\n");
	/* The handler is declared without the work argument that it ignores. */
	INIT_DELAYED_WORK(&npu_init_work, (work_func_t)qs_npu_init_work_handler);
	schedule_delayed_work(&npu_init_work, 0);
	return 0;

enable_failed:
	printk("\0013%s isp_quick_start_vi_enable VIDEO_DEV0 failed\n",
	       "ak_quick_start_probe");
free_config:
	for (i = 0; i < count; i++) {
		if (g_isp_config[i]) {
			kfree(g_isp_config[i]);
			g_isp_config[i] = NULL;
		}
		if (((void **)fast_ae_tbl)[i]) {
			kfree(((void **)fast_ae_tbl)[i]);
			((void **)fast_ae_tbl)[i] = NULL;
		}
	}
free_priv:
	if (isp_quick_priv) {
		kfree(isp_quick_priv);
		isp_quick_priv = NULL;
	}
	misc_deregister(&ak_quick_start_miscdev);
	return -1;
}

int binning_ae_to_normal(u32 *settings, u32 *map, const u8 *ae, u16 *out)
{
	u32 exp, again, dgain, isp_gain, max_gain, max_ev, mul, div, index;
	s32 gain, diff;
	u64 cur_gain, cur_ev;
	u16 converted;

	if (!out || !map || !settings)
		return -EINVAL;
	exp = *(const u32 *)(ae + 0x1c) & 0xffff;
	again = *(const u16 *)(ae + 0x20);
	dgain = *(const u16 *)(ae + 0x24);
	isp_gain = *(const u16 *)(ae + 0x28);
	max_gain = (settings[5] * ((settings[2] * settings[6]) >> 8)) >> 8;
	gain = (s32)(again * dgain) >> 8;
	gain = (s32)(isp_gain * (u32)gain) >> 8;
	cur_gain = (s64)gain;
	if (settings[0x17f])
		max_ev = settings[0x185] * (((settings[0x186] * settings[0x187]) >> 8) * settings[0x188] >> 8);
	else
		max_ev = settings[8] * (((settings[7] * settings[3]) >> 8) * settings[4] >> 8);
	printk("\0016AE: EV_max [a_gain_max:%u, d_gain_max:%u, isp_d_gain_max:%u, exp_max:%u] => EV_max=%llu\n",
	       settings[6], settings[2], settings[5], settings[0], (u64)max_gain);
	printk("\0016AE: CUR_max [a_gain:%u, d_gain:%u, isp_d_gain:%u, exp_time:%u] => EV_cur=%llu\n",
	       again, dgain, isp_gain, exp, cur_gain);
	if ((unsigned long)map + 4 == 0) {
		mul = div = 1;
	} else {
		cur_ev = cur_gain * exp;
		if (!map[0])
			index = 1;
		else if (cur_ev <= max_ev)
			index = 0;
		else if (again < settings[6])
			index = 1;
		else
			index = 2;
		mul = map[1 + index * 2];
		div = map[2 + index * 2];
		printk("\0016%s use dynamic map coef[%d]: mul=%u, div=%u\n", "binning_ae_to_normal", index, mul, div);
		diff = (u32)*(const u32 *)(ae + 0x14) - *(const u32 *)(ae + 0x18);
		if (diff > 0 && (u32)diff > settings[9] + 2) {
			mul *= 99;
			div *= 100;
		} else if (diff < 0 && (0U - (u32)diff) > settings[9] + 2) {
			mul *= 101;
			div *= 100;
		}
		printk("\0016%s after tune: mul=%u, div=%u\n", "binning_ae_to_normal", mul, div);
	}
	converted = __aeabi_uidiv(mul * exp, div);
	out[3] = converted;
	out[0] = again;
	out[1] = dgain;
	out[2] = isp_gain;
	printk("\0016%s converted AE(again-dgain-ispgain-exp): %u-%u-%u-%u\n", "binning_ae_to_normal", again, dgain, isp_gain, (u32)converted);
	return 0;
}

EXPORT_SYMBOL_GPL(binning_ae_to_normal);

/*
 * Convert the AE values of the small kernel to the ones the big kernel uses.
 * ae[] and out[] are { again, dgain, isp_dgain, exp_time }; gains are 8.8 fixed
 * point. The exposure value (EV) is the product of the four.
 *
 * settings[] words read here:
 *   0 exp max, 1 exp min, 2 dgain max, 3 dgain min, 4 isp_dgain min,
 *   5 isp_dgain max, 6 again max, 7 again min, 8 exposure step,
 *   0x17f route enable, 0x180 node count,
 *   0x181.. nodes of { exp_time, again, dgain, isp_dgain }.
 * The min/max/step names are inferred from how each word is used and from the
 * log strings; the struct itself is not in the SDK headers.
 *
 * Uncertain: the purpose of the first six words of the zeroed stack area, which
 * are never read, and whether the stock locals are one struct or separate
 * arrays. The offsets and the total size (0x2c0) are those of the stock frame.
 *
 * Suspected vendor bugs, kept as they are:
 *  - the node count is not checked against the 18-entry tables;
 *  - with the route disabled, the first log and branch 2 still index the tables
 *    with settings[0x180], although only entries 0 and 1 are filled;
 *  - if no segment matches, i ends one past the last segment and the code goes
 *    on with that index;
 *  - the closing log line prints "ae_transform start" again.
 *
 * __aeabi_uidiv is called directly because the step, the gains and the
 * truncated exposure time can be zero.
 */
int ae_transform(u32 *settings, u16 *ae, u16 *out)
{
	struct {
		u32 unused[6];
		u32 exp[18];
		s32 again[18];
		s32 dgain[18];
		s32 isp_dgain[18];
		unsigned long ev[98];
	} r;
	u32 exp_step, node_num, ev, exp;
	unsigned long ev1, ev2, ev3, ev4;
	int seg_num, i, gain;

	memset(&r, 0, sizeof(r));
	exp_step = settings[8];
	printk("\0016ae_transform start\n");

	if (settings[0x17f]) {
		printk("\0016========================= ae_transform start ============================= \n\n");
		node_num = settings[0x180];
		r.exp[0] = settings[1];
		r.again[0] = settings[7];
		r.dgain[0] = settings[3];
		r.isp_dgain[0] = settings[4];

		/* Clamp each node in place, then copy it to the tables. */
		for (i = 0; i != node_num; i++) {
			u32 *node = &settings[0x181 + i * 4];

			if (node[0] > settings[0])
				node[0] = settings[0];
			if (node[0] < settings[1])
				node[0] = settings[1];
			if (node[0] > settings[8])
				node[0] = __aeabi_uidiv(node[0], settings[8]) * settings[8];
			r.exp[i + 1] = node[0];

			if (node[1] > settings[6])
				node[1] = settings[6];
			if (node[1] < settings[7])
				node[1] = settings[7];
			r.again[i + 1] = node[1];

			if (node[2] > settings[2])
				node[2] = settings[2];
			if (node[2] < settings[3])
				node[2] = settings[3];
			r.dgain[i + 1] = node[2];

			if (node[3] > settings[5])
				node[3] = settings[5];
			if (node[3] < settings[4])
				node[3] = settings[4];
			r.isp_dgain[i + 1] = node[3];
		}

		r.exp[node_num + 1] = settings[0];
		if (settings[0] > settings[8])
			r.exp[node_num + 1] =
				__aeabi_uidiv(settings[0], settings[8]) * settings[8];
		r.again[node_num + 1] = settings[6];
		r.dgain[node_num + 1] = settings[2];
		r.isp_dgain[node_num + 1] = settings[5];

		/* Per segment: raise exp, then again, then dgain, then isp_dgain. */
		for (i = 0; i != node_num + 1; i++) {
			gain = ((r.again[i] * r.dgain[i]) >> 8) * r.isp_dgain[i] >> 8;
			r.ev[i * 4] = r.exp[i] * gain;
			r.ev[i * 4 + 1] = r.exp[i + 1] * gain;
			gain = ((r.again[i + 1] * r.dgain[i]) >> 8) * r.isp_dgain[i] >> 8;
			r.ev[i * 4 + 2] = r.exp[i + 1] * gain;
			gain = ((r.again[i + 1] * r.dgain[i + 1]) >> 8) * r.isp_dgain[i] >> 8;
			r.ev[i * 4 + 3] = r.exp[i + 1] * gain;
		}
		gain = ((r.again[i] * r.dgain[i]) >> 8) * r.isp_dgain[i] >> 8;
		r.ev[i * 4] = r.exp[i] * gain;
		seg_num = node_num;
	} else {
		r.exp[0] = settings[1];
		r.again[0] = settings[7];
		r.dgain[0] = settings[3];
		r.isp_dgain[0] = settings[4];
		r.exp[1] = settings[0];
		if (settings[0] > settings[8])
			r.exp[1] = __aeabi_uidiv(settings[0], settings[8]) * settings[8];
		r.again[1] = settings[6];
		r.dgain[1] = settings[2];
		r.isp_dgain[1] = settings[5];

		gain = ((r.again[0] * r.dgain[0]) >> 8) * r.isp_dgain[0] >> 8;
		r.ev[0] = r.exp[0] * gain;
		r.ev[1] = r.exp[1] * gain;
		gain = ((r.again[1] * r.dgain[0]) >> 8) * r.isp_dgain[0] >> 8;
		r.ev[2] = r.exp[1] * gain;
		gain = ((r.again[1] * r.dgain[1]) >> 8) * r.isp_dgain[0] >> 8;
		r.ev[3] = r.exp[1] * gain;
		gain = ((r.again[1] * r.dgain[1]) >> 8) * r.isp_dgain[1] >> 8;
		r.ev[4] = r.exp[1] * gain;
		seg_num = 0;
	}

	ev = (((ae[0] * ae[1]) >> 8) * ae[2] >> 8) * ae[3];
	printk("\0016[ae_transform] EV=%u, rnode_EV[0]=%lu, rnode_EV[max]=%lu, ae_route_en=%d, node_num=%d\n",
	       ev, r.ev[0], r.ev[(settings[0x180] + 1) * 4],
	       settings[0x17f], settings[0x180]);

	if (ev <= r.ev[0]) {
		printk("\0016[ae_transform] Branch 1: EV <= rnode_EV[0] (EV below minimum)\n");
		out[3] = r.exp[0];
		out[0] = r.again[0];
		out[1] = r.dgain[0];
		out[2] = r.isp_dgain[0];
		printk("\0016little kernel:exp:%d,again:%d dgain:%d ispdgain:%d\n",
		       ae[3], ae[0], ae[1], ae[2]);
		printk("\0016big kernel:exp:%d,again:%d dgain:%d ispdgain:%d\n",
		       out[3], out[0], out[1], out[2]);
		return 0;
	}

	seg_num++;
	if (ev >= r.ev[seg_num * 4]) {
		printk("\0016[ae_transform] Branch 2: EV >= rnode_EV[max] (EV above maximum)\n");
		out[3] = r.exp[settings[0x180] + 1];
		out[0] = r.again[settings[0x180] + 1];
		out[1] = r.dgain[settings[0x180] + 1];
		out[2] = r.isp_dgain[settings[0x180] + 1];
		printk("\0016little kernel:exp:%d,again:%d dgain:%d ispdgain:%d\n",
		       ae[3], ae[0], ae[1], ae[2]);
		printk("\0016big kernel:exp:%d,again:%d dgain:%d ispdgain:%d\n",
		       out[3], out[0], out[1], out[2]);
		return 0;
	}

	for (i = 0; i < seg_num; i++) {
		if (ev >= r.ev[i * 4] && ev < r.ev[i * 4 + 4])
			break;
	}
	ev4 = r.ev[i * 4 + 4];
	printk("\0016[ae_transform] Found segment i=%d, EV range[%lu-%lu], EV=%u\n",
	       i, r.ev[i * 4], ev4, ev);
	ev1 = r.ev[i * 4 + 1];
	ev2 = r.ev[i * 4 + 2];
	ev3 = r.ev[i * 4 + 3];
	printk("\0016[ae_transform] EV thresholds: EV[%d]=%lu, EV[%d]=%lu, EV[%d]=%lu, EV[%d]=%lu\n",
	       i * 4 + 1, ev1, i * 4 + 2, ev2, i * 4 + 3, ev3, i * 4 + 4, ev4);

	if (ev < ev1) {
		printk("\0016[ae_transform] Branch 3: EV < rnode_EV[i*4+1] (calc exp time)\n");
		out[1] = r.dgain[i];
		out[2] = r.isp_dgain[i];
		gain = ((r.again[i] * r.dgain[i]) >> 8) * r.isp_dgain[i] >> 8;
		exp = __aeabi_uidiv(ev, gain);
		if (exp >= r.exp[i + 1])
			exp = r.exp[i + 1];
		if (exp_step > 1 && exp > exp_step)
			exp = __aeabi_uidiv(exp, exp_step) * exp_step;
		out[3] = exp;
		out[0] = __aeabi_uidiv(__aeabi_uidiv(__aeabi_uidiv(ev, out[3]) << 8,
						     out[1]) << 8, out[2]);
		if (out[0] < 0x100)
			out[0] = 0x100;
	} else if (ev < ev2) {
		printk("\0016[ae_transform] Branch 4: EV < rnode_EV[i*4+2] (calc again)\n");
		out[1] = r.dgain[i];
		out[2] = r.isp_dgain[i];
		out[3] = r.exp[i + 1];
		out[0] = __aeabi_uidiv(__aeabi_uidiv(__aeabi_uidiv(ev, out[3]) << 8,
						     out[1]) << 8, out[2]);
	} else if (ev < ev3) {
		printk("\0016[ae_transform] Branch 5: EV < rnode_EV[i*4+3] (calc dgain)\n");
		out[0] = r.again[i + 1];
		out[2] = r.isp_dgain[i];
		out[3] = r.exp[i + 1];
		out[1] = __aeabi_uidiv(__aeabi_uidiv(__aeabi_uidiv(ev, out[3]) << 8,
						     out[0]) << 8, out[2]);
	} else if (ev < ev4) {
		printk("\0016[ae_transform] Branch 6: EV < rnode_EV[i*4+4] (calc isp d gain)\n");
		out[0] = r.again[i + 1];
		out[1] = r.dgain[i + 1];
		out[3] = r.exp[i + 1];
		out[2] = __aeabi_uidiv(__aeabi_uidiv(__aeabi_uidiv(ev, out[3]) << 8,
						     out[0]) << 8, out[1]);
	}

	printk("\0016+++little kernel:exp:%d,again:%d dgain:%d ispdgain:%d\n",
	       ae[3], ae[0], ae[1], ae[2]);
	printk("\0016+++big kernel:exp:%d,again:%d dgain:%d ispdgain:%d\n",
	       out[3], out[0], out[1], out[2]);
	printk("\0016========================= ae_transform start ============================= \n\n");
	return 0;
}

EXPORT_SYMBOL_GPL(ae_transform);

int cis_slave_ae_adjust_cascade_gain(u16 *ae, u32 max_exp, u32 max_again, u32 max_dgain, u16 max_isp_gain)
{
	u32 exp, again, dgain, isp_gain;
	u64 value;

	if (!ae) {
		printk("\0013NULL AE parameters pointer\n");
		return -EINVAL;
	}
	if (!max_exp) {
		printk("\0013Invalid maximum exposure time\n");
		return -EINVAL;
	}
	printk("\0016%s: before - exp=%d, again=%d, dgain=%d, isp_dgain=%d, max_exp=%d\n", "cis_slave_ae_adjust_cascade_gain", ae[3], ae[0], ae[1], ae[2], max_exp);
	exp = ae[3];
	if (max_exp >= exp)
		return 0;
	printk("\0016%s: gain ratio = %llu/%llu\n", "cis_slave_ae_adjust_cascade_gain", (u64)exp, (u64)max_exp);
	dgain = ae[1];
	isp_gain = ae[2];
	value = div64_u64((u64)exp * ae[0], max_exp);
	again = value > max_again ? max_again : (u32)value;
	if (again < ae[0])
		again = ae[0];
	if (again >= max_again) {
		value = div64_u64((u64)dgain * exp * ae[0], (u64)max_again * max_exp);
		dgain = value > max_dgain ? max_dgain : (u32)value;
		if (dgain < ae[1])
			dgain = ae[1];
		if (dgain >= max_dgain) {
			value = div64_u64((u64)isp_gain * ae[1] * exp * ae[0], (u64)max_exp * max_dgain * max_again);
			isp_gain = value > max_isp_gain ? max_isp_gain : (u32)value;
			if (isp_gain < ae[2])
				isp_gain = ae[2];
		}
	}
	if (!again) again = 1;
	if (again > max_again) again = max_again;
	if (!dgain) dgain = 1;
	if (dgain > max_dgain) dgain = max_dgain;
	if (!isp_gain) isp_gain = 1;
	if (isp_gain > max_isp_gain) isp_gain = max_isp_gain;
	printk("\0016%s: after - again=%d, dgain=%d, isp_dgain=%d, exp=%d\n", "cis_slave_ae_adjust_cascade_gain", again, dgain, isp_gain, max_exp);
	ae[0] = again;
	ae[1] = dgain;
	ae[2] = isp_gain;
	ae[3] = max_exp;
	return 0;
}

EXPORT_SYMBOL_GPL(cis_slave_ae_adjust_cascade_gain);

u32 npu_is_initialized(void)
{
	return npu_context.initialized;
}

u32 npu_is_channel_active(u32 channel)
{
	if (channel >= 10)
		return 0;
	return *(u32 *)((u8 *)&npu_context.initialized + channel * 0x18 + 0x18);
}

int npu_module_init(void)
{
	struct file **file = (struct file **)((u8 *)&npu_context.initialized + 0xf4);
	unsigned long flags;
	mm_segment_t old_fs;
	char version[10];
	int status;
	int ret;
	u32 initialized;

	local_irq_save(flags);
	initialized = npu_context.initialized;
	if (!initialized)
		npu_context.initialized = 1;
	local_irq_restore(flags);
	if (initialized) {
		printk("\0016NPU already initialized\n");
		return 0;
	}
	*file = filp_open("/dev/npu", 0, 0);
	if (IS_ERR_OR_NULL(*file)) {
		printk("\0013Failed to open %s\n", "/dev/npu");
		npu_context.initialized = 0;
		return (int)*file;
	}
	old_fs = get_fs();
	set_fs(KERNEL_DS);
	ret = vfs_ioctl(*file, 0x4e13, 0);
	if (ret < 0) {
		printk("\0013IOC_NPU_HW_RESET failed: %d\n", ret);
		goto fail;
	}
	printk("\0016NPU HW reset success\n");
	ret = vfs_ioctl(*file, 0xc0044e10, (unsigned long)version);
	if (ret < 0) {
		printk("\0013IOC_NPU_GET_VERSION failed: %d\n", ret);
		goto fail;
	}
	printk("\0016NPU version: %s\n", version);
	ret = vfs_ioctl(*file, 0xc0044e11, (unsigned long)&status);
	if (ret < 0) {
		printk("\0013IOC_NPU_INIT failed: %d\n", ret);
		goto fail;
	}
	if (status) {
		printk("\0013NPU init failed: %d\n", status);
		goto fail;
	}
	set_fs(old_fs);
	printk("\0016NPU module init success\n");
	return 0;
fail:
	set_fs(old_fs);
	filp_close(*file, NULL);
	*file = NULL;
	npu_context.initialized = 0;
	return ret;
}

int npu_create_channel(u32 channel, u32 arg2, char *path)
{
	u8 *entry = (u8 *)&npu_context.initialized + channel * 0x18;
	struct { u32 field0, arg2, field8, fieldc, field10; } config;
	struct {
		u32 count;
		void *config;
		char path[128];
		u32 field88;
		u32 *field8c, *field90, *field94;
		int *result;
		u32 channel;
	} request;
	int result = 0, ret;
	mm_segment_t old_fs;

	if (!npu_context.initialized) {
		printk("\0013NPU not initialized\n");
		return -1;
	}
	if (channel >= 10) {
		printk("\0013Invalid channel ID: %d\n", channel);
		return -EINVAL;
	}
	if (*(u32 *)(entry + 0x18)) {
		printk("\0014Channel %d already active\n", channel);
		return -EEXIST;
	}
	__memzero(&request, sizeof(request));
	__memzero(&config, sizeof(config));
	strncpy(request.path, path, 0x7f);
	request.field88 = 0;
	request.count = 1;
	request.config = &config;
	config.field0 = 0;
	config.arg2 = arg2;
	config.field8 = 0x226;
	config.fieldc = 3;
	config.field10 = 2;
	request.result = &result;
	request.field8c = (u32 *)(entry + 4);
	request.field90 = (u32 *)(entry + 8);
	request.field94 = (u32 *)(entry + 0xc);
	request.channel = channel;
	old_fs = get_fs();
	set_fs(KERNEL_DS);
	ret = vfs_ioctl(*(struct file **)((u8 *)&npu_context.initialized + 0xf4), 0xc0a04e20, (unsigned long)&request);
	set_fs(old_fs);
	if (ret < 0) {
		printk("\0013IOC_NNA_CREATE_CHN failed: %d\n", ret);
		return ret;
	}
	if (result)
		printk("\0013NPU create channel failed: %d\n", result);
	else
		*(u32 *)(entry + 0x18) = 1;
	return result;
}

int npu_destroy_channel(u32 channel)
{
	u8 *entry = (u8 *)&npu_context.initialized + channel * 0x18;
	struct { u32 handle; int *result; } request;
	int result;
	int ret;
	mm_segment_t old_fs;

	if (channel >= 10) {
		printk("\0013Invalid channel ID: %d\n", channel);
		return -EINVAL;
	}
	if (!*(u32 *)(entry + 0x18)) {
		printk("\0014Channel %d not active\n", channel);
		return -ENODEV;
	}
	if (!*(u32 *)(entry + 4)) {
		printk("\0013Invalid handle for channel %d\n", channel);
		return -EINVAL;
	}
	__memzero(&request, sizeof(request));
	request.handle = *(u32 *)(entry + 4);
	request.result = &result;
	old_fs = get_fs();
	set_fs(KERNEL_DS);
	ret = vfs_ioctl(*(struct file **)((u8 *)&npu_context.initialized + 0xf4), 0xc0084e21, (unsigned long)&request);
	if (ret < 0)
		printk("\0013IOC_NNA_DESTROY_CHN failed: %d\n", ret);
	set_fs(old_fs);
	if (result)
		printk("\0014NPU destroy channel warning: %d\n", result);
	*(u32 *)(entry + 4) = 0;
	*(u32 *)(entry + 8) = 0;
	*(u32 *)(entry + 0xc) = 0;
	*(u32 *)(entry + 0x18) = 0;
	printk("\0016NPU channel %d destroyed\n", channel);
	return 0;
}

int npu_process(u32 channel, u32 virt_addr, u32 phys_addr, void *output, u32 width, u32 height)
{
	u8 *entry = (u8 *)&npu_context.initialized + channel * 0x18;
	struct {
		u32 handle, field04, field08, width, height, field14, field18;
		u32 width2, height2, phys, virt, field2c, field30;
		void *output;
		int *result;
	} request;
	void *buffer = kmalloc(0x12c4, GFP_KERNEL);
	int result, ret;
	mm_segment_t old_fs;

	if (!buffer) {
		printk("\0013malloc memory failed!\n!\n");
		return -ENOMEM;
	}
	/* Stock leaks buffer on every error after allocation. */
	if (channel >= 10) {
		printk("\0013Invalid channel ID: %d\n", channel);
		return -EINVAL;
	}
	if (!*(u32 *)(entry + 0x18)) {
		printk("\0013Channel %d not active\n", channel);
		return -ENODEV;
	}
	if (!phys_addr || !virt_addr) {
		printk("\0013Invalid image virt_addr\n");
		return -EINVAL;
	}
	if (!phys_addr) {
		printk("\0013Invalid image phys_addr\n");
		return -EINVAL;
	}
	__memzero(&request, sizeof(request));
	request.handle = *(u32 *)(entry + 4);
	request.field08 = 1;
	request.width = width;
	request.height = height;
	request.width2 = width;
	request.height2 = height;
	request.phys = phys_addr;
	request.virt = virt_addr;
	request.field2c = *(u32 *)(entry + 0x14);
	request.field30 = 4;
	request.output = buffer;
	request.result = &result;
	old_fs = get_fs();
	set_fs(KERNEL_DS);
	ret = vfs_ioctl(*(struct file **)((u8 *)&npu_context.initialized + 0xf4), 0xc03c4e22, (unsigned long)&request);
	set_fs(old_fs);
	if (ret < 0) {
		printk("\0013IOC_NNA_PROCESS failed: %d\n", ret);
		return ret;
	}
	if (result) {
		printk("\0013NPU inference failed: %d\n", result);
		return result;
	}
	if (output)
		memcpy(output, request.output, 0x12c4);
	kfree(buffer);
	return result;
}

int npu_module_deinit(void)
{
	struct file **file = (struct file **)((u8 *)&npu_context.initialized + 0xf4);
	mm_segment_t old_fs;
	int channel, ret;

	if (!npu_context.initialized) {
		printk("\0016NPU not initialized, skip deinit\n");
		return 0;
	}
	for (channel = 0; channel < 10; channel++) {
		if (*(u32 *)((u8 *)&npu_context.initialized + 0x18 + channel * 0x18))
			npu_destroy_channel(channel);
	}
	old_fs = get_fs();
	set_fs(KERNEL_DS);
	ret = vfs_ioctl(*file, 0x4e12, 0);
	if (ret < 0)
		printk("\0013IOC_NPU_DEINIT failed: %d\n", ret);
	set_fs(old_fs);
	if (*file) {
		filp_close(*file, NULL);
		*file = NULL;
	}
	npu_context.initialized = 0;
	printk("\0016NPU module deinit success\n");
	return 0;
}

void dss_debug_print_nb_value(const int *info, const char *name)
{
	if (!info || *info < 0) {
		{
		const char *format = "\0016dss_debug:   %s: not configured\n";
		printk(format);
	}
		return;
	}

	printk("\0016dss_debug:   %s: nb=%d, value=%d\n", name, info[0],
	       info[1]);
}

void dss_debug_print_pwm(const int *info, const char *name)
{
	if (!info || *info < 0) {
		const char *format = "\0016dss_debug:   %s: not configured\n";
		printk(format);
	} else {
		printk("\0016dss_debug:   %s: pwm_id=%d, duty_ns=%d, period_ns=%d\n",
		       name, info[0], info[1], info[2]);
	}
}

void print_vi_info_detail(const void *info, unsigned int index)
{
	const u32 *p = info;
	int i;

	if (!p)
		return;
	printk("\0016dss_debug: === VI_INFO[%d] ===\n", index);
	printk("\0016dss_debug: VI_DEV[%d]:\n", index);
	printk("\0016dss_debug:   dev_id: %d\n", p[0]);
	printk("\0016dss_debug:   enable: %d\n", p[1]);
	printk("\0016dss_debug:   isp_id: %d\n", p[2]);
	printk("\0016dss_debug:   isp_path: %s\n", (const char *)(p + 3));
	if ((unsigned long)p != 0xffffffb4UL)
		printk("\0016dss_debug:   %s: left=%d, top=%d, width=%d, height=%d\n", "global_crop", p[19], p[20], p[21], p[22]);
	printk("\0016dss_debug:   frame_rate: %d\n", p[23]);
	printk("\0016dss_debug:   mirror_en: %u\n", p[24]);
	printk("\0016dss_debug:   flip_en: %u\n", p[25]);
	printk("\0016dss_debug:   ircut_group_id: %d\n", p[30]);
	printk("\0016dss_debug:   led_group_id: %d\n", p[31]);
	printk("\0016dss_debug:   lumen_group_id: %d\n", p[32]);
	if ((unsigned long)p != 0xffffff7cUL) {
		printk("\0016dss_debug:   FastAE Info:\n");
		printk("\0016dss_debug:     bining_mode: %d\n", p[33]);
		printk("\0016dss_debug:     fastae_mode: %d\n", p[34]);
		printk("\0016dss_debug:     ae_stable_range: %d\n", p[35]);
		printk("\0016dss_debug:     night_mode_light_select: %d\n", p[37]);
		printk("\0016dss_debug:     daynight_threshold[0]: %d\n", p[38]);
		printk("\0016dss_debug:     daynight_threshold[1]: %d\n", p[39]);
		printk("\0016dss_debug:     daynight_master_id: %d\n", p[40]);
		printk("\0016dss_debug:     ae_table_file: %s\n", (const char *)(p + 41));
	}
	for (i = 0; i < 3; i++) {
		const u32 *c = (const u32 *)((unsigned long)p + 0xe4 + i * 0x64);
		if (!(unsigned long)c)
			continue;
		printk("\0016dss_debug:   VI_CHN[%d]:\n", i);
		printk("\0016dss_debug:     dev_id: %d\n", c[0]);
		printk("\0016dss_debug:     chn_id: %d\n", c[1]);
		printk("\0016dss_debug:     enable: %d\n", c[2]);
		printk("\0016dss_debug:     frame_rate: %d\n", c[3]);
		printk("\0016dss_debug:     res: width=%d, height=%d\n", c[4], c[5]);
		printk("\0016dss_debug:     frame_depth: %d\n", c[6]);
		printk("\0016dss_debug:     data_type: %u\n", c[7]);
		printk("\0016dss_debug:     mode: %u\n", c[8]);
		if ((unsigned long)c + 0x24)
			printk("\0016dss_debug:   %s: left=%d, top=%d, width=%d, height=%d\n", "chn_crop", c[9], c[10], c[11], c[12]);
		printk("\0016dss_debug:     max_res: width=%d, height=%d\n", c[13], c[14]);
		printk("\0016dss_debug:     stitch_attr:\n");
		printk("\0016dss_debug:       stitch_mode: %d\n", c[15]);
		printk("\0016dss_debug:       stitch_num: %d\n", c[17]);
		printk("\0016dss_debug:       index: %d\n", c[18]);
		printk("\0016dss_debug:       global_id: %d\n", c[19]);
	}
}

int copy_dss_info_memberwise(const void *src, void *dst)
{
	const u8 *s = src;
	u8 *d = dst;
	unsigned int i, j;
	struct words4 { u32 v[4]; };
	struct words2 { u32 v[2]; };

	if (!src || !dst) {
		printk("\0013dss_debug: Error: NULL pointer passed to copy_dss_info_memberwise\n");
		return -1;
	}
	for (i = 0; i < 0x840; i += 0x210) {
		memcpy(d + i + 4, s + i + 4, 0xe4);
		for (j = 0; j < 300; j += 100)
			memcpy(d + i + j + 0xe8, s + i + j + 0xe8, 100);
	}
	for (i = 0; i < 0x2e0; i += 0x5c)
		memcpy(d + i + 0x844, s + i + 0x844, 0x5c);
	for (i = 0; i < 0xc0; i += 0x18) {
		*(struct words4 *)(d + i + 0xb24) = *(const struct words4 *)(s + i + 0xb24);
		*(struct words2 *)(d + i + 0xb34) = *(const struct words2 *)(s + i + 0xb34);
	}
	for (i = 0; i < 0x220; i += 0x44)
		memcpy(d + i + 0xbe4, s + i + 0xbe4, 0x44);
	for (i = 0; i < 0x40; i += 0x10)
		*(struct words4 *)(d + i + 0xe04) = *(const struct words4 *)(s + i + 0xe04);
	for (i = 0; i < 0x80; i += 0x20) {
		*(struct words4 *)(d + i + 0xe44) = *(const struct words4 *)(s + i + 0xe44);
		*(struct words4 *)(d + i + 0xe54) = *(const struct words4 *)(s + i + 0xe54);
	}
	*(struct words2 *)(d + 0xec4) = *(const struct words2 *)(s + 0xec4);
	*(struct words2 *)(d + 0xecc) = *(const struct words2 *)(s + 0xecc);
	return 0;
}

void print_ak_qs_dss_info(void *info)
{
	u8 *base = info, *p;
	int i;
	if (!info) {
		printk("\0013dss_debug: Invalid dss_info pointer\n");
		return;
	}
	printk("\0016dss_debug: ===== DSS INFO DUMP =====\n");
	printk("\0016dss_debug: \n--- VI Information ---\n");
	for (i = 0; i < 4; i++)
		print_vi_info_detail(base + 4 + i * 0x210, i);
	printk("\0016dss_debug: \n--- VENC Information ---\n");
	for (i = 0; i < 8; i++) {
		p = base + 0x844 + i * 0x5c;
		if ((*(int *)p || *(int *)(p + 4)) && (unsigned long)p) {
			printk("\0016dss_debug: VENC[%d]:\n", i);
			printk("\0016dss_debug:   venc_id: %d\n", *(u32 *)(p + 0x0));
			printk("\0016dss_debug:   width: %u\n", *(u32 *)(p + 0x4));
			printk("\0016dss_debug:   height: %u\n", *(u32 *)(p + 0x8));
			printk("\0016dss_debug:   fps: %u\n", *(u32 *)(p + 0xc));
			printk("\0016dss_debug:   goplen: %u\n", *(u32 *)(p + 0x10));
			printk("\0016dss_debug:   target_kbps: %u\n", *(u32 *)(p + 0x14));
			printk("\0016dss_debug:   max_kbps: %u\n", *(u32 *)(p + 0x18));
			printk("\0016dss_debug:   profile: %u\n", *(u32 *)(p + 0x1c));
			printk("\0016dss_debug:   br_mode: %u\n", *(u32 *)(p + 0x20));
			printk("\0016dss_debug:   initqp: %u\n", *(u32 *)(p + 0x24));
			printk("\0016dss_debug:   minqp: %u\n", *(u32 *)(p + 0x28));
			printk("\0016dss_debug:   maxqp: %u\n", *(u32 *)(p + 0x2c));
			printk("\0016dss_debug:   jpeg_qlevel: %u\n", *(u32 *)(p + 0x30));
			printk("\0016dss_debug:   chroma_mode: %u\n", *(u32 *)(p + 0x34));
			printk("\0016dss_debug:   enc_out_type: %u\n", *(u32 *)(p + 0x38));
			printk("\0016dss_debug:   max_picture_size: %u\n", *(u32 *)(p + 0x3c));
			printk("\0016dss_debug:   enc_level: %u\n", *(u32 *)(p + 0x40));
			printk("\0016dss_debug:   smart_mode: %u\n", *(u32 *)(p + 0x44));
			printk("\0016dss_debug:   smart_goplen: %u\n", *(u32 *)(p + 0x48));
			printk("\0016dss_debug:   smart_quality: %u\n", *(u32 *)(p + 0x4c));
			printk("\0016dss_debug:   smart_static_value: %u\n", *(u32 *)(p + 0x50));
			printk("\0016dss_debug:   gdr_mode: %u\n", *(u32 *)(p + 0x54));
			printk("\0016dss_debug:   max_frame_size: %u\n", *(u32 *)(p + 0x58));
		}
	}
	printk("\0016dss_debug: \n--- VIDEO Information ---\n");
	for (i = 0; i < 8; i++) {
		p = base + 0xb24 + i * 0x18;
		if (*(int *)p >= 0 && (unsigned long)p) {
			printk("\0016dss_debug: VIDEO[%d]:\n", i);
			printk("\0016dss_debug:   chn_id: %d\n", *(int *)p);
			printk("\0016dss_debug:   venc_id: %d\n", *(int *)(p + 4));
			printk("\0016dss_debug:   frame_rate: %d\n", *(int *)(p + 12));
			printk("\0016dss_debug:   frame_depth: %d\n", *(int *)(p + 16));
			printk("\0016dss_debug:   venc_encode_mode: %d\n", *(int *)(p + 20));
		}
	}
	printk("\0016dss_debug: \n--- IRCUT Hardware Information ---\n");
	for (i = 0; i < 4; i++) {
		p = base + 0xe04 + i * 0x10;
		if (*(int *)p >= 0 && (unsigned long)p) {
			printk("\0016dss_debug: IRCUT[%d]:\n", i);
			dss_debug_print_nb_value((int *)p, "ircut_a_gpio");
			dss_debug_print_nb_value((int *)(p + 8), "ircut_b_gpio");
		}
	}
	printk("\0016dss_debug: \n--- LED Hardware Information ---\n");
	for (i = 0; i < 4; i++) {
		p = base + 0xe44 + i * 0x20;
		if ((*(int *)p || *(int *)(p + 16)) && (unsigned long)p) {
			printk("\0016dss_debug: LED[%d]:\n", i);
			printk("\0016dss_debug:   ircut_led_type: %d ", *(int *)p);
			if (*(int *)p == 0) {
				printk("(GPIO)\n");
				dss_debug_print_nb_value((int *)(p + 4), "irled_gpio");
			} else if (*(int *)p == 1) {
				printk("(PWM)\n");
				dss_debug_print_pwm((int *)(p + 4), "irled_pwm");
			} else {
				printk("(Unknown)\n");
			}
			printk("\0016dss_debug:   whiteled_type: %d ", *(int *)(p + 16));
			if (*(int *)(p + 16) == 0) {
				printk("(GPIO)\n");
				dss_debug_print_nb_value((int *)(p + 20), "whiteled_gpio");
			} else if (*(int *)(p + 16) == 1) {
				printk("(PWM)\n");
				dss_debug_print_pwm((int *)(p + 20), "whiteled_pwm");
			} else {
				printk("(Unknown)\n");
			}
		}
	}
	printk("\0016dss_debug: \n--- HW Lumen Sensor Information ---\n");
	for (i = 0; i < 2; i++) {
		p = base + 0xec4 + i * 8;
		if (*(int *)p >= 0 && (unsigned long)p)
			printk("\0016dss_debug: HW_LUMEN_SENSOR[%d]: ain_index=%d, daynight_threshold=%d\n", i, *(int *)p, *(int *)(p + 4));
	}
	printk("\0016dss_debug: \n--- ak_qs_isp_info Information ---\n");
	for (i = 0; i < 8; i++) {
		p = base + 0xbe8 + i * 0x44;
		if ((unsigned long)p != 4)
			printk("\0016dss_debug: AK_QS_ISP_INFO[%d]: isp_id=%d, isp_path=%s\n", i, *(int *)(p - 4), p);
	}
	printk("\0016dss_debug: ===== END DSS INFO DUMP =====\n");
}

void print_dss_info_brief(void *dss_info)
{
	u8 *info = dss_info;
	int vi_count = 0, venc_count = 0, i;

	if (!info) {
		printk("\0013dss_debug: Invalid dss_info pointer\n");
		return;
	}
	printk("\0016dss_debug: DSS Info Brief:\n");
	for (i = 0; i < 4; i++)
		if (*(int *)(info + i * 0x210 + 8))
			vi_count++;
	for (i = 0; i < 8; i++)
		if (*(int *)(info + i * 0x5c + 0x844))
			venc_count++;
	printk("\0016dss_debug:   Enabled VI devices: %d/%d\n", vi_count, 4);
	printk("\0016dss_debug:   Enabled VENCs: %d/%d\n", venc_count, 8);
	printk("\0016dss_debug:   IRCUT groups: %d/%d\n", 1, 4);
	printk("\0016dss_debug:   LED groups: %d/%d\n", 1, 4);
}

void print_vi_device_detail(const void *info, unsigned int index)
{
	if (!info || index > 3) {
		printk("\0013dss_debug: Invalid parameters for print_vi_device_detail\n");
		return;
	}

	printk("\0016dss_debug: === VI DEVICE %d DETAIL ===\n", index);
	print_vi_info_detail((const char *)info + index * 0x210 + 4, index);
}

int dss_value_is_valid(int value)
{
	return value < 0 ? -1 : 1;
}

int get_check_sum(const u8 *data, int len)
{
	int sum = 0;
	int i;

	for (i = 0; i < len; i++)
		sum += data[i];
	return sum;
}

int ak_image_get_qs_hsum(u8 *image)
{
	int checksum;

	checksum = get_check_sum(image + 0x10d0, 0x38);
	printk("\0016dss_debug: %s: len %lu check_hsum %lu %u\n",
	       "ak_image_get_qs_hsum", (unsigned long)0x40,
	       (unsigned long)checksum, *(u32 *)(image + 0x10e0));
	return checksum;
}

int ak_image_get_qs_dsum(u8 *image)
{
	u32 length = *(u32 *)(image + 0x10d4);
	int checksum;

	length = (((length ^ (length >> 16 | length << 16)) >> 8) &
		  0xffff00ff) ^ (length >> 8 | length << 24);
	checksum = get_check_sum(image, length);
	printk("\0016dss_debug: %s: len %lu check_dsum %lu %u\n",
	       "ak_image_get_qs_dsum", (unsigned long)length,
	       (unsigned long)checksum,
	       *(u32 *)(image + 0x10cc));
	return checksum;
}

int qs_write_dss_to_flash(void *data)
{
 u8 *image = data, *buffer;
 struct mtd_info *mtd = get_mtd_device_nm("ARGS");
 unsigned int size = 0x2000;
 int ret;
 if (IS_ERR_OR_NULL(mtd)) {
  printk("\0013dss_debug: get_mtd_device_nm '%s' failed\n", "ARGS");
  return -ENODEV;
 }
 printk("\0016dss_debug: %s found MTD partition: %s, size=%llu\n", "qs_write_dss_to_flash", mtd->name, (unsigned long long)mtd->size);
 size = (u32)mtd->size;
 if (size > 0xffff) size = 0x10000;
 buffer = kmalloc(size, GFP_KERNEL);
 if (!buffer) {
  printk("\0013dss_debug: Failed to allocate buffer\n");
  put_mtd_device(mtd); return -ENOMEM;
 }
 *(u32 *)buffer = 0xffffffff;
 *(u32 *)(image + 0x10e0) = ak_image_get_qs_dsum(image);
 *(u32 *)(image + 0x10cc) = ak_image_get_qs_hsum(image);
 memcpy(buffer, image + 0x10c8, 0x40);
 memcpy(buffer + 0x40, image, 0x10c8);
 ret = get_partition_data("ARGS", 0, buffer, &size, 1);
 if (ret < 0)
  printk("\0013dss_debug: %s :%d , wirte dss.bin to '%s‘ fail\n", "qs_write_dss_to_flash", ret, "ARGS");
 kfree(buffer);
 put_mtd_device(mtd);
 return 0;
}

int __init init_module(void)
{
	return __platform_driver_register(&ak_quick_start_driver, &__this_module);
}

void __exit cleanup_module(void)
{
	platform_driver_unregister(&ak_quick_start_driver);
}

static const struct file_operations ak_quick_start_fops = {
	.owner = THIS_MODULE,
	.read = ak_quick_start_read,
	.write = ak_quick_start_write,
	.unlocked_ioctl = ak_quick_start_ioctl,
	.open = ak_quick_start_open,
	.release = ak_quick_start_release,
};

struct miscdevice ak_quick_start_miscdev = {
	.minor = MISC_DYNAMIC_MINOR,
	.name = "quick_start",
	.fops = &ak_quick_start_fops,
};

static struct of_device_id ak_isp_quick_start_match_device_table[] = {
	{ .compatible = "anyka,isp_quick_start" },
	{ }
};
MODULE_DEVICE_TABLE(of, ak_isp_quick_start_match_device_table);

struct platform_driver ak_quick_start_driver = {
	.probe = ak_quick_start_probe,
	/* The handler is declared without the device it ignores. */
	.remove = (void *)ak_quick_start_remove,
	.driver = {
		.name = "quick_start",
		.owner = THIS_MODULE,
		.of_match_table = ak_isp_quick_start_match_device_table,
	},
};

module_param(Process_Interval, ushort, S_IRUSR);
module_param(Process_MaxCount, ushort, S_IRUSR);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Anyka Microelectronic");
MODULE_DESCRIPTION("ANYKA ak quick_start driver");
MODULE_VERSION("1.0.07");
