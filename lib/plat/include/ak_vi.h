// SPDX-License-Identifier: MIT
/*
 * The interface of Anyka's AK3918AV130 libraries, as programs built for the
 * SDK expect it: the declarations of the SDK's ak_vi.h without its comments.
 */
#ifndef _AK_VIDEO_INPUT_H_
#define _AK_VIDEO_INPUT_H_

typedef int VI_DEV;
typedef int VI_CHN;

#define VIDEO_DEV0	    0
#define VIDEO_DEV1	    1
#define VIDEO_DEV2	    2
#define VIDEO_DEV3	    3
#define VIDEO_DEV_MUX	4

#define BOX_COLOR_NUM   3
#define BOX_MAX_NUM     10

enum ak_vi_chn_enum{
    VIDEO_CHN0	=	0,
    VIDEO_CHN1,
    VIDEO_CHN2,
    VIDEO_CHN3,
    VIDEO_CHN4,
    VIDEO_CHN5,
    VIDEO_CHN6,
    VIDEO_CHN7,
    VIDEO_CHN_TOTAL,
    VIDEO_CHN16 = 16,
    VIDEO_CHN17,
    VIDEO_CHN18,
    VIDEO_CHN19,
    VIDEO_CHN24 = 24,
    VIDEO_CHN25,
    VIDEO_CHN26,
    VIDEO_CHN31 = 31
};

enum video_channel {
    VIDEO_CHN_MAIN,
    VIDEO_CHN_SUB,
    VIDEO_CHN_NUM
};

enum ak_vi_errno {
    ERROR_VI_INVALID_DEVID					= ( MODULE_ID_VI << 24 ) + 0,
    ERROR_VI_DEVID_NOT_OPEN					= ( MODULE_ID_VI << 24 ) + 1,
    ERROR_VI_DEVID_NOT_MATCH				= ( MODULE_ID_VI << 24 ) + 2,
    ERROR_VI_ATTR_PARM_WRONG				= ( MODULE_ID_VI << 24 ) + 3,
    ERROR_VI_INVALID_CHNID					= ( MODULE_ID_VI << 24 ) + 4,
    ERROR_VI_DEV_NOT_ENABLE					= ( MODULE_ID_VI << 24 ) + 5,
    ERROR_VI_DEV_NOT_DISABLE				= ( MODULE_ID_VI << 24 ) + 6,
    ERROR_VI_DEV_REGISTER_FAIL				= ( MODULE_ID_VI << 24 ) + 7,
    ERROR_VI_CHANNEL_REGISTER_FAIL			= ( MODULE_ID_VI << 24 ) + 8,
    ERROR_VI_CHANNEL_DEVICE_NOT_OPEN		= ( MODULE_ID_VI << 24 ) + 9,
    ERROR_VI_CHANNEL_NOT_EXIST				= ( MODULE_ID_VI << 24 ) + 10,
    ERROR_VI_CHANNEL_NOT_ENABLE				= ( MODULE_ID_VI << 24 ) + 11,
    ERROR_VI_CHANNEL_NOT_DISABLE			= ( MODULE_ID_VI << 24 ) + 12,
    ERROR_VI_CHANNEL_ID_NOT_MATCH			= ( MODULE_ID_VI << 24 ) + 13,
    ERROR_VI_SET_BOX_COLOR_TABLE_ERROR     	= ( MODULE_ID_VI << 24 ) + 14,
    ERROR_VI_DRAW_BOX_ERROR     			= ( MODULE_ID_VI << 24 ) + 15,
    ERROR_VI_ISP_CONF_NOT_LOADED   			= ( MODULE_ID_VI << 24 ) + 16,
    ERROR_VI_SET_CHN_STATUS		   			= ( MODULE_ID_VI << 24 ) + 17,
    ERROR_VI_RESET_CHN_CROP_FAIL            = ( MODULE_ID_VI << 24 ) + 18,
};

typedef enum AK_VI_DATA_PATH {
    VI_PATH_BYPASS = 0,
    VI_PATH_ISP,
    VI_PATH_RAW,
    VI_PATH_TOTAL
}VI_DATA_PATH_E;

typedef enum AK_VI_DATA_TYPE {
    VI_DATA_TYPE_YUV420SP = 0,
    VI_DATA_TYPE_YUV420P,
    VI_DATA_TYPE_RGB ,
    VI_DATA_TYPE_RAW,
    VI_DATA_TYPE_RGB_LINEINTL,
    VI_DATA_TYPE_TOTAL
}VI_DATA_TYPE_E;

typedef enum AK_VI_INTF_MODE {
    VI_INTF_DVP = 0,
    VI_INTF_MIPI_1,
    VI_INTF_MIPI_2,
    VI_INTF_DUAL_DVP,
    VI_INTF_DUAL_MIPI_1,
    VI_INTF_DUAL_MIPI_2,
    VI_INTF_TOTAL
}VI_INTF_MODE_E;

typedef enum
{
    FRAME_MODE = 0x0,
    SLICE_MODE,
}VI_CHN_MODE_E;

enum ak_vi_daynight_mode {
    VI_MODE_DAY_OUTDOOR,
    VI_MODE_NIGHTTIME,
    VI_MODE_USR_DEFINE_1,
    VI_MODE_USR_DEFINE_2,
    VI_MODE_USR_DEFINE_3,
    VI_MODE_NUM
};

struct crop_info {
    int		left;
    int		top;
    int		width;
    int		height;
};

typedef struct AK_VI_DEV_ATTR{
    VI_DEV 				dev_id;
    VI_INTF_MODE_E 		interf_mode;
    int					fd;
    VI_DATA_PATH_E		data_path;
    VI_DATA_TYPE_E		data_type;
    struct crop_info	crop;
    int 				max_width;
    int					max_height;
    int					frame_rate;
    int 				sub_max_width;
    int					sub_max_height;
}VI_DEV_ATTR;

typedef struct AK_VI_RECTANGLE{
    int		width;
    int		height;
}RECTANGLE_S;

typedef struct AK_VI_CHN_ATTR {
    VI_CHN			chn_id;
    int				frame_rate;
    RECTANGLE_S		res;
    int				frame_depth;
}VI_CHN_ATTR;

typedef struct AK_VI_CHN_ATTR_EX {
    VI_CHN			chn_id;
    int				frame_rate;
    RECTANGLE_S		res;
    int				frame_depth;
    VI_DATA_TYPE_E	data_type;
    VI_CHN_MODE_E		mode;
    struct crop_info crop;
    RECTANGLE_S		max_res;
}VI_CHN_ATTR_EX;

struct video_input_frame {
    struct frame vi_frame;
    unsigned long phyaddr;
    int	type;
    void *mdinfo;
};

typedef struct ak_vi_box {
    unsigned short left;
    unsigned short top;
    unsigned short width;
    unsigned short height;

    unsigned char  enable;

    unsigned short color_id;
    unsigned short line_width;
}VI_BOX;

typedef struct ak_vi_box_group {
    struct ak_vi_box box[BOX_MAX_NUM];
    int draw_frame_num;
}VI_BOX_GROUP;

typedef enum{
    DISABLED_STITCH	= 0x0,
    VERTICAL_STITCH,
    HORIZONTAL_STITCH,
}VI_STITCH_MODE_E;

#define MAX_STITCH_BIND_CHN_NUM	4
typedef struct ak_vi_stitch_attr{
    VI_STITCH_MODE_E	mode;
    unsigned int 		stitch_chn_num;
    unsigned int 		stitch_bind_chn[MAX_STITCH_BIND_CHN_NUM];
}VI_STITCH_ATTR;

const char* ak_vi_get_version(void);

int  ak_vi_open(VI_DEV dev_id);

int  ak_vi_close(VI_DEV dev_id);

int ak_vi_load_sensor_cfg(VI_DEV dev_id, const char *config_file);

int ak_vi_load_sensor_cfg_ex(VI_DEV dev_id, const char *config_file, enum ak_vi_daynight_mode mode);

int ak_vi_get_sensor_resolution(VI_DEV dev_id, RECTANGLE_S *res);

int ak_vi_set_dev_attr(VI_DEV dev_id,  VI_DEV_ATTR *dev_attr);

int ak_vi_get_dev_attr(VI_DEV dev_id, VI_DEV_ATTR *dev_attr);

int ak_vi_set_chn_attr(VI_CHN chn_id, VI_CHN_ATTR *chn_attr);

int ak_vi_get_chn_attr(VI_CHN chn_id, VI_CHN_ATTR *chn_attr);

int ak_vi_set_chn_attr_ex(VI_CHN chn_id, VI_CHN_ATTR_EX *chn_attr);

int ak_vi_get_chn_attr_ex(VI_CHN chn_id, VI_CHN_ATTR_EX *chn_attr);

int ak_vi_enable_dev(VI_DEV dev_id);

int ak_vi_disable_dev(VI_DEV dev_id);

int ak_vi_enable_chn(VI_CHN chn_id);

int ak_vi_disable_chn(VI_CHN chn_id);

int ak_vi_get_frame(VI_CHN chn_id, struct video_input_frame *frame);

int ak_vi_release_frame(VI_CHN chn_id, struct video_input_frame *frame);

int ak_vi_change_chn_fps(VI_CHN chn_id, int frame_rate);

int ak_vi_change_dev_fps(VI_DEV dev_id, int frame_rate);

int ak_vi_switch_mode(VI_DEV dev_id, enum ak_vi_daynight_mode mode);

int ak_vi_get_sensor_id(int dev, int *id);

int ak_vi_set_box_color_table(VI_DEV dev_id, unsigned int *p_color_table);

int ak_vi_draw_box(VI_CHN chn_id, struct ak_vi_box_group *box_group);

int ak_vi_set_cfg_file_path(VI_DEV dev_id, const char *config_file);

int ak_vi_reset_chn_crop(VI_CHN chn_id, struct crop_info *crop, int step);

int ak_vi_create_stitch_chn(VI_CHN chn_id, VI_CHN_ATTR_EX *chn_attr,
                                        VI_STITCH_ATTR *stitch_attr);

int ak_vi_destroy_stitch_chn(VI_CHN chn_id);

int ak_vi_set_dev_3DNR_memsize(VI_DEV dev_id, const int mem_size);

int ak_vi_get_dev_3DNR_memsize(VI_DEV dev_id, int *mem_size);

int ak_vi_set_dev_3DNR_YUVsize(VI_DEV dev_id, const int y_size, const int u_size, const int v_size);

int ak_vi_get_dev_3DNR_YUVsize(VI_DEV dev_id, int *y_size, int *u_size, int *v_size);

int ak_vi_get_y_data(VI_CHN chn_id, struct crop_info *rect, unsigned char *buf, unsigned int buf_len);

#endif
