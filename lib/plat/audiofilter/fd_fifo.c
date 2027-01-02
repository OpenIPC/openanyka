// SPDX-License-Identifier: MIT
/* libakaudiofilter/fd_fifo.c: reconstructed from the machine code of Anyka's AK3918AV130
 * libakaudiofilter, which is published without its source.
 */
#include <stdint.h>
#include <string.h>

void *AK_FD_fifo_create_1_1(int nslots, void **cb);
void AK_FD_fifo_destroy_1_1(uint32_t *fifo, void *cb_funs);
uint32_t AK_FD_fifo_push_1_1(uint32_t *fifo, uint32_t item);
uint32_t AK_FD_fifo_withdraw_1_1(uint32_t *fifo, uint32_t *out);
uint32_t AK_FD_fifo_get_tail_1_1(uint32_t *fifo, uint32_t *out);
uint32_t AK_FD_fifo_remove_tail_1_1(uint32_t *fifo);
uint32_t AK_FD_fifo_pop_1_1(uint32_t *fifo, uint32_t *out);

extern uint32_t AK_FD_fifo_get_tail_1_1(uint32_t *fifo, uint32_t *out);

void *AK_FD_fifo_create_1_1(int nslots, void **cb)
{
	void *(*malloc_cb)(unsigned int);
	uint32_t *fifo;
	void *buf;
	unsigned int nbytes;

	malloc_cb = (void *(*)(unsigned int))cb[0];
	fifo = malloc_cb(0x10);
	nbytes = (unsigned int)nslots << 2;
	malloc_cb = (void *(*)(unsigned int))cb[0];
	buf = malloc_cb(nbytes);
	*(void **)fifo = buf;
	memset(buf, 0, nbytes);
	*((unsigned char *)fifo + 4) = (unsigned char)nslots;
	fifo[2] = 0;
	fifo[3] = 0;
	return fifo;
}

void AK_FD_fifo_destroy_1_1(uint32_t *fifo, void *cb_funs)
{
	void (*Free)(void *);

	Free = *(void (**)(void *))((char *)cb_funs + 4);
	Free((void *)fifo[0]);
	Free = *(void (**)(void *))((char *)cb_funs + 4);
	Free(fifo);
}

uint32_t AK_FD_fifo_push_1_1(uint32_t *fifo, uint32_t item)
{
	unsigned char nslots;
	uint32_t head;
	uint32_t tail;
	uint32_t *slots;

	nslots = *((unsigned char *)fifo + 4);
	head = fifo[2];
	tail = fifo[3];
	if (head - tail == nslots)
		return 2;
	slots = (uint32_t *)fifo[0];
	slots[head % nslots] = item;
	head = head + 1;
	fifo[2] = head;
	if (head == 0x80000000u) {
		tail = fifo[3];
		fifo[3] = tail % nslots;
		fifo[2] = 0x80000000u - (tail - fifo[3]);
	}
	return 1;
}

uint32_t AK_FD_fifo_withdraw_1_1(uint32_t *fifo, uint32_t *out)
{
	unsigned char nslots;
	uint32_t head;
	uint32_t *slots;

	head = fifo[2];
	if (head == fifo[3])
		return 0;
	head = head - 1;
	fifo[2] = head;
	nslots = *((unsigned char *)fifo + 4);
	slots = (uint32_t *)fifo[0];
	*out = slots[head % nslots];
	return 1;
}

uint32_t AK_FD_fifo_get_tail_1_1(uint32_t *fifo, uint32_t *out)
{
	uint32_t tail;
	uint32_t idx;

	if (fifo[2] == fifo[3])
		return 0;
	tail = fifo[3];
	idx = tail % *((unsigned char *)fifo + 4);
	*out = ((uint32_t *)(uintptr_t)fifo[0])[idx];
	return 1;
}

uint32_t AK_FD_fifo_remove_tail_1_1(uint32_t *fifo)
{
    ++fifo[3];
    return 1;
}

uint32_t AK_FD_fifo_pop_1_1(uint32_t *fifo, uint32_t *out)
{
	uint32_t ok;

	ok = AK_FD_fifo_get_tail_1_1(fifo, out);
	if (ok == 1)
		fifo[3] = fifo[3] + 1;
	return ok;
}

