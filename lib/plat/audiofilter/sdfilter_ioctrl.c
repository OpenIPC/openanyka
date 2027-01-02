// SPDX-License-Identifier: MIT
/* libakaudiofilter/sdfilter_ioctrl.c: reconstructed from the machine code of Anyka's AK3918AV130
 * libakaudiofilter, which is published without its source.
 */
#include <stdint.h>

int _SD_Filter_PcmBuf_GetFreeSize(void *audio_filter);

extern int _SD_Filter_IOControl(void *audio_filter, void *param);

int _SD_Filter_PcmBuf_GetFreeSize(void *audio_filter)
{
	struct {
		uint32_t cmd;
		int32_t size;
	} ctrl;

	ctrl.cmd = 0x11000001;
	ctrl.size = 0;
	if (_SD_Filter_IOControl(audio_filter, &ctrl) == 0)
		return -1;
	return ctrl.size;
}

