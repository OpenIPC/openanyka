// SPDX-License-Identifier: GPL-2.0
/*
 * ImageDesign MIS2006 on a two-lane MIPI CSI-2 bus, 1920x1080 RAW at 20 fps.
 *
 * Reconstructed from the machine code of the sensor_mis2006.ko of an
 * AK3918EV330 camera's stock firmware (Linux 4.4.192), which is published
 * without source. The register list that starts the sensor is not here: as for
 * the other drivers, the ISP passes it in from the tuning file.
 */
#include "ak_sensor_common.h"

/* 8-bit write address; 7-bit 0x30 */
#define SENSOR_I2C_ADDR			0x60
#define SENSOR_ID			0x2006
#define SENSOR_MCLK			24
#define SENSOR_OUTPUT_WIDTH		1920
#define SENSOR_OUTPUT_HEIGHT		1080
#define MIPI_MHZ			312
#define MIPI_LANES			2
#define MAX_FPS				20
/* 1080 of the 1406 lines of a frame at 20 fps */
#define VSYNC_ACTIVE_MS			38

#define REG_CHIP_ID_HI			0x3000
#define REG_CHIP_ID_LO			0x3001
#define REG_EXP_HI			0x3100
#define REG_EXP_LO			0x3101
#define REG_AGAIN			0x3102
#define REG_VTS_HI			0x3200
#define REG_VTS_LO			0x3201
#define REG_HTS_HI			0x3202
#define REG_HTS_LO			0x3203

/* frame length the vendor driver sets after the tuning's register list */
#define SENSOR_VTS_20FPS		1406
#define SENSOR_VTS_MAX			0xffff

static int g_fps = MAX_FPS;
static int to_fps;
static unsigned int g_vts = SENSOR_VTS_20FPS;	/* in the sensor now */
static unsigned int g_exp;			/* last asked for, in lines */
static unsigned int g_hts;

static int mis2006_sensor_write_register(int reg, int data)
{
	struct ak_sensor_i2c_data i2cdata = {
		.u8DevAddr		= SENSOR_I2C_ADDR,
		.u32RegAddr		= reg,
		.u32RegAddrByteNum	= 2,
		.u32Data		= data,
		.u32DataByteNum		= 1,
	};

	return ak_sensor_write_register(&i2cdata);
}

static int mis2006_sensor_read_register(const int reg)
{
	struct ak_sensor_i2c_data i2cdata = {
		.u8DevAddr		= SENSOR_I2C_ADDR,
		.u32RegAddr		= reg,
		.u32RegAddrByteNum	= 2,
		.u32DataByteNum		= 1,
	};
	int ret = ak_sensor_read_register(&i2cdata);

	return ret < 0 ? -1 : ret & 0xff;
}

static int mis2006_read_id(void)
{
	return SENSOR_ID;
}

static int mis2006_probe_id(void)
{
	int id = ((mis2006_sensor_read_register(REG_CHIP_ID_HI) & 0xff) << 8) |
		 (mis2006_sensor_read_register(REG_CHIP_ID_LO) & 0xff);

	return id == SENSOR_ID ? id : 0;
}

static int mis2006_init(const AK_ISP_SENSOR_INIT_PARA *para)
{
	const AK_ISP_SENSOR_REG_INFO *reg = para->reg_info;
	int i;

	for (i = 0; i < para->num; i++)
		mis2006_sensor_write_register(reg[i].reg_addr, reg[i].value);

	mis2006_sensor_write_register(REG_VTS_HI, SENSOR_VTS_20FPS >> 8);
	mis2006_sensor_write_register(REG_VTS_LO, SENSOR_VTS_20FPS & 0xff);
	g_vts = ((mis2006_sensor_read_register(REG_VTS_HI) & 0xff) << 8) |
		(mis2006_sensor_read_register(REG_VTS_LO) & 0xff);
	g_hts = ((mis2006_sensor_read_register(REG_HTS_HI) & 0xff) << 8) |
		(mis2006_sensor_read_register(REG_HTS_LO) & 0xff);
	ak_sensor_print("mis2006: hts %u vts %u\n", g_hts, g_vts);

	g_fps = MAX_FPS;
	to_fps = 0;
	g_exp = 0;
	mis2006_sensor_write_register(0x3b01, 0xff);

	return 0;
}

/* @gain is Q8: 0x100 is 1x. Four ranges of 32 steps, each twice the last. */
static int mis2006_update_a_gain(const unsigned int gain)
{
	unsigned int value = max(gain, 0x100u);
	unsigned int range, step;

	if (value >= 0x1000) {
		range = 3;
		step = 0x1f;
	} else {
		range = value >= 0x800 ? 3 : value >= 0x400 ? 2 : value >= 0x200 ? 1 : 0;
		step = (value - (0x100u << range)) >> (3 + range);
	}
	mis2006_sensor_write_register(REG_AGAIN, (range << 5) | (step & 0x1f));

	return 0;
}

static int mis2006_update_d_gain(const unsigned int gain)
{
	return 0;
}

static void mis2006_write_exposure(unsigned int exp)
{
	mis2006_sensor_write_register(REG_EXP_HI, (exp >> 8) & 0xff);
	mis2006_sensor_write_register(REG_EXP_LO, exp & 0xff);
}

static void mis2006_write_vts(unsigned int vts)
{
	mis2006_sensor_write_register(REG_VTS_HI, (vts >> 8) & 0xff);
	mis2006_sensor_write_register(REG_VTS_LO, vts & 0xff);
	g_vts = vts;
}

/*
 * Exposure must stay below the frame length, so whichever makes room goes
 * first. The registers set past 100 and under 80 lines are the vendor's,
 * including its writes to the analogue gain register.
 */
static void mis2006_apply(unsigned int vts)
{
	unsigned int exp = clamp(g_exp, 1u, vts - 1);

	if (vts < g_vts) {
		mis2006_write_exposure(exp);
		mis2006_write_vts(vts);
	} else {
		if (vts != g_vts)
			mis2006_write_vts(vts);
		mis2006_write_exposure(exp);
	}

	if (exp > 100) {
		mis2006_sensor_write_register(0x3a18, 4);
		mis2006_sensor_write_register(0x3a19, 8);
		mis2006_sensor_write_register(0x3944, 2);
		mis2006_sensor_write_register(0x3945, 0x20);
		mis2006_sensor_write_register(REG_AGAIN, 0);
	} else if (exp < 80) {
		mis2006_sensor_write_register(0x3a18, 0);
		mis2006_sensor_write_register(0x3a19, 0x2f);
		mis2006_sensor_write_register(0x3944, 1);
		mis2006_sensor_write_register(0x3945, 0xff);
		mis2006_sensor_write_register(REG_AGAIN, 4);
	}
}

static int mis2006_update_exp_time(unsigned int exp)
{
	g_exp = exp;
	mis2006_apply(g_vts);

	return 1;
}

/* The ISP may call this where I2C cannot sleep: the timer applies it. */
static int mis2006_set_fps(int fps)
{
	if (fps < 1 || fps > MAX_FPS)
		return -EINVAL;

	to_fps = fps;

	return 0;
}

static int mis2006_timer(void)
{
	/* 12 and 14 stand for 12.5 and 100/7 fps, as in the vendor's driver */
	unsigned int fps100;

	if (!to_fps)
		return 0;

	fps100 = to_fps == 12 ? 1250 : to_fps == 14 ? 1428 : to_fps * 100;
	mis2006_apply(min_t(unsigned int, SENSOR_VTS_20FPS * MAX_FPS * 100 / fps100,
			    SENSOR_VTS_MAX));
	g_fps = to_fps;
	to_fps = 0;

	return 0;
}

static int mis2006_get_resolution(int *width, int *height)
{
	*width = SENSOR_OUTPUT_WIDTH;
	*height = SENSOR_OUTPUT_HEIGHT;

	return 0;
}

static int mis2006_get_mclk(void)
{
	return SENSOR_MCLK;
}

static int mis2006_get_fps(void)
{
	return g_fps;
}

static int mis2006_get_valid_coordinate(int *x, int *y)
{
	*x = 0;
	*y = 0;

	return 0;
}

static enum sensor_bus_type mis2006_get_bus_type(void)
{
	return BUS_TYPE_RAW;
}

static int mis2006_get_parameter(int param, void *value)
{
	int *out = value;

	switch ((enum sensor_get_param)param) {
	case GET_MIPI_MHZ:
		*out = MIPI_MHZ;
		break;
	case GET_MIPI_LANE:
		*out = MIPI_LANES;
		break;
	case GET_INTERFACE:
		*out = MIPI_INTERFACE;
		break;
	case GET_SENSOR_IO_LEVEL:
		*out = SENSOR_IO_LEVEL_3V3;
		break;
	case GET_VSYNC_ACTIVE_MS:
		*out = VSYNC_ACTIVE_MS;
		break;
	case GET_CUR_FPS:
		*out = g_fps;
		break;
	default:
		return -1;
	}

	return 0;
}

static int mis2006_set_power_on(const int pwdn_pin, const int reset_pin)
{
	ak_sensor_set_pin_as_gpio(pwdn_pin);
	ak_sensor_set_pin_dir(pwdn_pin, 1);
	ak_sensor_set_pin_level(pwdn_pin, 1);

	ak_sensor_set_pin_as_gpio(reset_pin);
	ak_sensor_set_pin_dir(reset_pin, 1);
	ak_sensor_set_pin_level(reset_pin, 1);
	ak_sensor_mdelay(50);
	ak_sensor_set_pin_level(reset_pin, 0);
	ak_sensor_mdelay(50);
	ak_sensor_set_pin_level(reset_pin, 1);
	ak_sensor_mdelay(100);

	return 0;
}

/* The vendor releases both lines. */
static int mis2006_set_power_off(const int pwdn_pin, const int reset_pin)
{
	ak_sensor_set_pin_dir(pwdn_pin, 0);
	ak_sensor_set_pin_dir(reset_pin, 0);

	return 0;
}

static int mis2006_set_standby(const int pwdn_pin, const int reset_pin)
{
	return 0;
}

static AK_ISP_SENSOR_CB mis2006_callback = {
	.sensor_init_func		= mis2006_init,
	.sensor_read_reg_func		= mis2006_sensor_read_register,
	.sensor_write_reg_func		= mis2006_sensor_write_register,
	.sensor_read_id_func		= mis2006_read_id,
	.sensor_update_a_gain_func	= mis2006_update_a_gain,
	.sensor_update_d_gain_func	= mis2006_update_d_gain,
	.sensor_updata_exp_time_func	= mis2006_update_exp_time,
	.sensor_timer_func		= mis2006_timer,

	.sensor_probe_id_func		= mis2006_probe_id,
	.sensor_get_resolution_func	= mis2006_get_resolution,
	.sensor_get_mclk_func		= mis2006_get_mclk,
	.sensor_get_fps_func		= mis2006_get_fps,
	.sensor_get_valid_coordinate_func = mis2006_get_valid_coordinate,
	.sensor_get_bus_type_func	= mis2006_get_bus_type,
	.sensor_get_parameter_func	= mis2006_get_parameter,

	.sensor_set_power_on_func	= mis2006_set_power_on,
	.sensor_set_power_off_func	= mis2006_set_power_off,
	.sensor_set_fps_func		= mis2006_set_fps,
	.sensor_set_standby_in_func	= mis2006_set_standby,
	.sensor_set_standby_out_func	= mis2006_set_standby,
};

AK_SENSOR_MODULE_NAMED(mis2006_callback, mis2006)
