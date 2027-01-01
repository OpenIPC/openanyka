// SPDX-License-Identifier: MIT
/* libakaudiofilter/fd_device_scheduler.c: reconstructed from the machine code of Anyka's AK3918AV130
 * libakaudiofilter, which is published without its source.
 */
#include <stdint.h>

static int _fd_out_dispatch(void *sched);
void Scheduler_Touch_1_0(void *sched);
int Scheduler_Push_1_0(void *sched, void *item);
void *Scheduler_Create_1_0(int nslots, void *ops, void **cb);
void Scheduler_Destroy_1_0(void *sched);
void Scheduler_Reset_1_0(void *sched);

extern int AK_FD_fifo_get_tail_1_1(void *fifo, void *out, void *cb);
extern int AK_FD_fifo_remove_tail_1_1(void *fifo, void *cb);
static int _fd_out_dispatch(void *sched);
extern int AK_FD_fifo_push_1_1(void *fifo, void *item, int size);
extern void Scheduler_Touch_1_0(void *sched);
extern void *AK_FD_fifo_create_1_1(int nslots, void **cb);
extern void AK_FD_fifo_destroy_1_1(uint32_t *fifo, void *cb_funs);
extern int AK_FD_fifo_pop_1_1(void *fifo, void *out, void *cb);

static int _fd_out_dispatch(void *sched)
{
	void *cb;
	void *item;
	void **ops;
	int n;

	cb = *(void **)((char *)sched + 4);
	n = 0;
	while (AK_FD_fifo_get_tail_1_1(*(void **)((char *)sched + 0x10),
				      &item, cb) != 0) {
		ops = *(void ***)sched;
		if (((int (*)(void *))ops[1])(item) == 0)
			break;
		AK_FD_fifo_remove_tail_1_1(*(void **)((char *)sched + 0x10), cb);
		ops = *(void ***)sched;
		((void (*)(void *, int))ops[2])(item, 1);
		n = n + 1;
	}
	return n;
}

void Scheduler_Touch_1_0(void *sched)
{
	void *cb;
	void *item;
	void **ops;

	if (*((unsigned char *)sched + 8) != 0)
		return;
	_fd_out_dispatch(sched);
	cb = *(void **)((char *)sched + 4);
	while (AK_FD_fifo_get_tail_1_1(*(void **)((char *)sched + 0xc),
				      &item, cb) != 0) {
		ops = *(void ***)sched;
		if (((int (*)(void *))ops[0])(item) == 0)
			break;
		AK_FD_fifo_remove_tail_1_1(*(void **)((char *)sched + 0xc), cb);
		AK_FD_fifo_push_1_1(*(void **)((char *)sched + 0x10), item,
				   (int)cb);
	}
}

int Scheduler_Push_1_0(void *sched, void *item)
{
	if (*((unsigned char *)sched + 8) != 0)
		return 0;
	if (AK_FD_fifo_push_1_1(*(void **)((char *)sched + 0xc), item,
			       *(int *)((char *)sched + 4)) == 2)
		return 0;
	Scheduler_Touch_1_0(sched);
	return 1;
}

void *Scheduler_Create_1_0(int nslots, void *ops, void **cb)
{
	void *(*malloc_cb)(unsigned int);
	void **sched;

	malloc_cb = (void *(*)(unsigned int))cb[0];
	sched = malloc_cb(0x14);
	sched[0] = ops;
	sched[1] = cb;
	*((unsigned char *)sched + 8) = 0;
	sched[3] = AK_FD_fifo_create_1_1(nslots, cb);
	sched[4] = AK_FD_fifo_create_1_1(nslots, cb);
	return sched;
}

void Scheduler_Destroy_1_0(void *sched)
{
	void *cb_funs;
	void (*Free)(void *);

	cb_funs = *(void **)((char *)sched + 4);
	AK_FD_fifo_destroy_1_1(*(uint32_t **)((char *)sched + 0xc), cb_funs);
	AK_FD_fifo_destroy_1_1(*(uint32_t **)((char *)sched + 0x10), cb_funs);
	Free = *(void (**)(void *))((char *)cb_funs + 4);
	Free(sched);
}

void Scheduler_Reset_1_0(void *sched)
{
	void *cb;
	void *item;
	void **ops;

	cb = *(void **)((char *)sched + 4);
	*((unsigned char *)sched + 8) = 1;
	_fd_out_dispatch(sched);
	while (AK_FD_fifo_pop_1_1(*(void **)((char *)sched + 0xc), &item, cb) != 0 ||
	       AK_FD_fifo_pop_1_1(*(void **)((char *)sched + 0x10), &item, cb) != 0) {
		ops = *(void ***)sched;
		((void (*)(void *, int))ops[2])(item, 0);
	}
	*((unsigned char *)sched + 8) = 0;
}

