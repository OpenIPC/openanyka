// SPDX-License-Identifier: MIT
/* libplat_osal/ak_osal_linux.c: reconstructed from the machine code of Anyka's AK3918AV130
 * libplat_osal, which is published without its source.
 */

const char *osal_get_version(void);

static const char osal_version[];

/* SDK ak_osal_linux.o: .rodata+0x0, osal_version (21 bytes). */
static const char osal_version[] = "libplat_osal V2.0.05";

const char *osal_get_version(void)
{
	return osal_version;
}

