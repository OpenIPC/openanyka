// SPDX-License-Identifier: MIT
/* libplat_osal/osal_thread.c: reconstructed from the machine code of Anyka's AK3918AV130
 * libplat_osal, which is published without its source.
 */
#include <sys/prctl.h>
#include <sys/syscall.h>
#include <unistd.h>

int osal_thread_set_name(const char *name);
int osal_thread_get_tid(void);

int osal_thread_set_name(const char *name)
{
	return prctl(PR_SET_NAME, name);
}

int osal_thread_get_tid(void)
{
	return (int)syscall(SYS_gettid);
}

