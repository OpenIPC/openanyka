// SPDX-License-Identifier: MIT
/* libakaudiofilter/sdgraph.c: reconstructed from the machine code of Anyka's AK3918AV130
 * libakaudiofilter, which is published without its source.
 */
#include <stdint.h>
#include <string.h>

static int traverse_upwards(void *graph, void *node, int (*visit)(void *, void *));
static int method_process_downwards(void *graph, void *node);
static int method_print_proc_status(void *graph, void *proc);
static int do_module_filter(void *audio_filter, void *graph_buf);
static int method_reset(void *graph, void *node);
void SD_Graph_SetDebugZones(uint32_t debugZones);
void *SD_Graph_Create(void *graph_info, void *port_meta, uint16_t chunk_size);
void SD_Graph_Destroy(void *graph);
int SD_Graph_Attach_Module(void *module, int type, void *filter);
void *SD_Graph_Detach_Module(void *module);
static int method_destroy(void *graph, void *module);
void *SD_Graph_Get_Module_Handle(void *module);
void *SD_Graph_Add_Processor(void *graph, void *proc_info, void *prev);
int SD_Graph_Set_Meta(void *module, void *in_meta, void *out_meta);
void SD_Graph_Construct(void *graph);
void *SD_Graph_Get_InPort(void *graph, unsigned int index);
void *SD_Graph_Get_OutPort(void *graph);
void *SD_Graph_Get_Port_Meta(void *port);
int SD_Graph_Connect_Port(void *port, void *peer);
void SD_Graph_Disconnect_Port(void *port);
void SD_Graph_Process(void *graph);
void SD_Graph_Reset(void *graph);
void SD_Graph_Reset_From(void *graph, void *port);
void SD_Graph_Print_Status(void *graph);
static void prepare_node(void *graph, void *port);
static int method_process(void *graph, void *proc);

static int method_process(void *graph, void *proc);
extern uintptr_t **g_sdlib_cb_V2_2;
extern int _SD_Filter_Control(void *audio_filter, void *audio_filter_buf);
extern uint32_t sdgraph_global_zone_mask;
extern int AK_FD_fifo_push_1_1(void *fifo, void *item, void **cb);
static int traverse_upwards(void *graph, void *node, int (*visit)(void *, void *));
static int method_destroy(void *graph, void *node);
extern void sdbuf_destroy__1_2(int *buf, void **cb);
extern uint32_t AK_FD_fifo_pop_1_1(uint32_t *fifo, uint32_t *out);
extern void AK_FD_fifo_destroy_1_1(uint32_t *fifo, void *cb_funs);
extern const char *_SD_Filter_GetName(void *filter);
extern void *SD_Graph_Detach_Module(void *module);
extern int _SD_Filter_Close(void *audio_filter);
static int do_module_filter(void *audio_filter, void *graph_buf);
extern void *AK_FD_fifo_create_1_1(int nslots, void **cb);
extern int sdbuf_init__1_2(int *buf, int size, void **cb);
static int method_process_downwards(void *graph, void *node);
static int method_reset(void *graph, void *node);
static int method_print_proc_status(void *graph, void *proc);
extern void SD_Graph_Print_Status(void *graph);
static void prepare_node(void *graph, void *port);
extern int _SD_Filter_GetDataSize(void *audio_filter);

/* SDK sdgraph.o: data, in the stock object's order */
uint32_t sdgraph_global_zone_mask = 3;

static int traverse_upwards(void *graph, void *node, int (*visit)(void *, void *))
{
	void *proc;
	void *left;
	void *right;
	signed char n_in;
	int count;
	int ret;

	if (node == 0)
		return 0;
	proc = *(void **)((char *)node + 0xc);
	if (proc == 0)
		return 0;
	count = 0;
	for (;;) {
		left = *(void **)((char *)proc + 0x10);
		right = *(void **)((char *)proc + 0x14);
		n_in = *(signed char *)((char *)proc + 0xe);
		do {
			ret = visit(graph, proc);
			count += (ret != 0);
		} while (ret != 0);
		if (n_in != 1) {
			count += traverse_upwards(graph, right, visit);
			count += traverse_upwards(graph, left, visit);
			return count;
		}
		if (left == 0)
			return count;
		proc = *(void **)((char *)left + 0xc);
		if (proc == 0)
			return count;
	}
}

static int method_process_downwards(void *graph, void *node)
{
	void *in0;
	void *proc;
	void *out;
	int total;
	int ret;

	in0 = *(void **)((char *)node + 0x10);
	if (in0 == 0)
		return 0;
	proc = *(void **)((char *)in0 + 0x10);
	if (proc == 0)
		return 0;
	total = 0;
	for (;;) {
		out = *(void **)((char *)proc + 0x18);
		ret = method_process(graph, proc);
		total = total + ret;
		if (ret == 0)
			return total;
		if (out == 0)
			return total;
		proc = *(void **)((char *)out + 0x10);
		if (proc == 0)
			return total;
	}
}

static int method_print_proc_status(void *graph, void *proc)
{
	void (*printf_cb)(const char *, ...);
	const char *name;
	const char *attach;
	const char *idle;
	void *out;
	void *chunk;
	void *in;
	signed char n_in;
	int i;

	(void)graph;
	name = *(const char **)((char *)proc + 8);
	if (name == 0)
		name = "unknown";
	if (*(void **)proc == 0)
		attach = "bypass";
	else
		attach = "attached";
	if (*(signed char *)((char *)proc + 0xd) == 0)
		idle = "not ";
	else
		idle = "";
	printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
	printf_cb("## PROC %p: type %d(%s), %d in_node, %s, %sidle\n",
		  proc, *(int *)((char *)proc + 4), name,
		  *(signed char *)((char *)proc + 0xe), attach, idle);

	out = *(void **)((char *)proc + 0x18);
	chunk = *(void **)((char *)out + 0x14);
	printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
	printf_cb("##\t OUT_NODE %p: %s, (ch%d, bps%d, sr%d), flush %p\n",
		  out, *(int *)out != 0 ? "internal" : "out port",
		  *(signed char *)((char *)out + 4),
		  *(signed char *)((char *)out + 5),
		  *(int *)((char *)out + 8),
		  *(void **)((char *)out + 0x18));
	if (chunk != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("##\t\t CHUNK %p: size %d, |%d %d|, ts %u\n",
			  chunk, *(int *)((char *)chunk + 8),
			  *(int *)chunk, *(int *)((char *)chunk + 4),
			  *(uint32_t *)((char *)chunk + 0x10) / 1000u);
	}

	n_in = *(signed char *)((char *)proc + 0xe);
	for (i = 0; i < n_in; i++) {
		in = *(void **)((char *)proc + 0x10 + i * 4);
		if (*(int *)in != 0) {
			printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
			printf_cb("##\t IN_NODE %d %p: internal\n", i, in);
		} else {
			chunk = *(void **)((char *)in + 0x14);
			printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
			printf_cb("##\t IN_NODE %d %p: in port, (ch%d, bps%d, sr%d), flush %p\n",
				  i, in,
				  *(signed char *)((char *)in + 4),
				  *(signed char *)((char *)in + 5),
				  *(int *)((char *)in + 8),
				  *(void **)((char *)in + 0x18));
			if (chunk != 0) {
				printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
				printf_cb("##\t\t CHUNK %p: size %d, |%d %d|, ts %u\n",
					  chunk, *(int *)((char *)chunk + 8),
					  *(int *)chunk, *(int *)((char *)chunk + 4),
					  *(uint32_t *)((char *)chunk + 0x10) / 1000u);
			}
		}
	}
	return 0;
}

static int do_module_filter(void *audio_filter, void *graph_buf)
{
	unsigned char filter_buf[36];
	uint32_t end_flag;
	int ret;

	memset(filter_buf, 0, 36);
	end_flag = *(uint32_t *)((char *)graph_buf + 0x28) & 1;
	*(void **)(filter_buf + 0) = *(void **)graph_buf;
	*(uint32_t *)(filter_buf + 4) = *(uint32_t *)((char *)graph_buf + 8);
	*(uint32_t *)(filter_buf + 8) = end_flag;
	*(void **)(filter_buf + 28) = *(void **)((char *)graph_buf + 4);
	*(uint32_t *)(filter_buf + 32) = *(uint32_t *)((char *)graph_buf + 12);
	*(void **)(filter_buf + 16) = *(void **)((char *)graph_buf + 0x2c);
	*(uint32_t *)(filter_buf + 20) = *(uint32_t *)((char *)graph_buf + 0x30);
	ret = _SD_Filter_Control(audio_filter, filter_buf);
	*(void **)graph_buf = *(void **)(filter_buf + 0);
	*(uint32_t *)((char *)graph_buf + 8) = *(uint32_t *)(filter_buf + 4);
	*(void **)((char *)graph_buf + 4) = *(void **)(filter_buf + 28);
	*(uint32_t *)((char *)graph_buf + 12) = *(uint32_t *)(filter_buf + 32);
	*(uint32_t *)((char *)graph_buf + 0x38) = 0xffffffff;
	*(uint32_t *)((char *)graph_buf + 0x3c) = 0xffffffff;
	if (end_flag != 0 &&
	    (ret == -9 || (*(uint32_t *)(filter_buf + 8) & 1) == 0))
		*(uint32_t *)((char *)graph_buf + 0x28) &= ~1u;
	return ret;
}

static int method_reset(void *graph, void *node)
{
	const char *name;
	void (*printf_cb)(const char *, ...);
	signed char n_in;
	int i;
	void *port;
	void *buf;

	if ((sdgraph_global_zone_mask & 0x20) != 0) {
		name = *(const char **)((char *)node + 8);
		if (name == 0)
			name = "unknown";
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## Graph: reset module %d(%s)\n",
			  *(int *)((char *)node + 4), name);
	}
	*((unsigned char *)node + 0xd) = 0;
	*(uint32_t *)((char *)node + 0x24) = 0;
	*(uint32_t *)((char *)node + 0x28) = 0;
	*(uint32_t *)((char *)node + 0x2c) = 0;
	n_in = *(signed char *)((char *)node + 0xe);
	for (i = 0; i < n_in; i++) {
		port = *(void **)((char *)node + 0x10 + i * 4);
		buf = *(void **)((char *)port + 0x14);
		if (buf != 0) {
			*(uint32_t *)buf = 0;
			*((uint32_t *)buf + 1) = 0;
			if (*(int *)port != 0) {
				AK_FD_fifo_push_1_1(*(void **)((char *)graph + 0x18),
						    buf, (void **)g_sdlib_cb_V2_2);
				*(void **)((char *)port + 0x14) = 0;
			}
		}
		*(uint32_t *)((char *)port + 0x18) = 0;
	}
	return 0;
}

void SD_Graph_SetDebugZones(uint32_t debugZones)
{
	void (*printf_cb)(const char *, ...) =
		(void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];

	if (printf_cb != 0)
		printf_cb("## SD_Graph_SetDebugZones 0x%x\n", debugZones);
	sdgraph_global_zone_mask = debugZones;
}

void *SD_Graph_Create(void *graph_info, void *port_meta, uint16_t chunk_size)
{
	void *(*malloc_cb)(unsigned int);
	unsigned char *graph;
	unsigned char *port;
	int sample_bits;
	int sample_bytes;

	malloc_cb = (void *(*)(unsigned int))((uintptr_t *)g_sdlib_cb_V2_2)[0];
	graph = malloc_cb(0x1c);
	memset(graph, 0, 0x1c);
	malloc_cb = (void *(*)(unsigned int))((uintptr_t *)g_sdlib_cb_V2_2)[0];
	port = malloc_cb(0x24);
	memset(port, 0, 0x24);

	*(uint32_t *)port = 0;
	*(uint32_t *)(port + 4) = *(uint32_t *)port_meta;
	*(uint32_t *)(port + 8) = *((uint32_t *)port_meta + 1);

	sample_bits = *(signed char *)(port + 5);
	if (sample_bits < 0)
		sample_bits += 7;
	sample_bytes = sample_bits >> 3;
	if (sample_bytes == 3)
		sample_bytes = 4;
	port[6] = (unsigned char)sample_bytes;
	port[6] = (unsigned char)(port[6] * port[4]);

	port[0x1c] = 1;
	*(void **)(port + 0x20) = graph;
	*(void **)(graph + 0x14) = port;

	*(uint32_t *)graph = *(uint32_t *)graph_info;
	*(uint32_t *)(graph + 4) = *((uint32_t *)graph_info + 1);
	graph[9] = 0;
	*(uint16_t *)(graph + 10) = chunk_size;
	return graph;
}

void SD_Graph_Destroy(void *graph)
{
	void **cb;
	void (*free_cb)(void *);
	void *out;
	void *in0;
	void *in1;
	void *item;

	cb = (void **)g_sdlib_cb_V2_2;
	out = *(void **)((char *)graph + 0x14);
	if (out != 0) {
		traverse_upwards(graph, out, method_destroy);
		free_cb = (void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[1];
		free_cb(out);
	}
	in0 = *(void **)((char *)graph + 0xc);
	if (in0 != 0) {
		free_cb = (void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[1];
		free_cb(in0);
		in1 = *(void **)((char *)graph + 0x10);
		if (in1 != 0) {
			free_cb = (void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[1];
			free_cb(in1);
		}
	}
	if (*(void **)((char *)graph + 0x18) != 0) {
		while (AK_FD_fifo_pop_1_1(*(uint32_t **)((char *)graph + 0x18),
					  (uint32_t *)&item) == 1) {
			sdbuf_destroy__1_2(item, cb);
			free_cb = (void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[1];
			free_cb(item);
		}
		AK_FD_fifo_destroy_1_1(*(uint32_t **)((char *)graph + 0x18), cb);
		*(void **)((char *)graph + 0x18) = 0;
	}
	free_cb = (void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[1];
	free_cb(graph);
}

int SD_Graph_Attach_Module(void *module, int type, void *filter)
{
	const char *name;
	void (*printf_cb)(const char *, ...);

	if (*(int *)((char *)module + 4) == -1) {
		if ((sdgraph_global_zone_mask & 1) == 0)
			return 0;
		name = *(const char **)((char *)module + 8);
		if (name == 0)
			name = "unknown";
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## ERROR: Graph: cannot attach module %d to tranparent proc (%s)\n",
			  type, name);
		return 0;
	}
	if (*(void **)module != 0)
		return 1;
	*(int *)((char *)module + 4) = type;
	*(void **)module = filter;
	if (*(signed char *)((char *)module + 12) != 0) {
		name = *(const char **)((char *)module + 8);
		if (name != 0) {
			if ((sdgraph_global_zone_mask & 0x20) == 0)
				return 1;
			printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
			printf_cb("## Graph: attach module %d(%s)\n", type, name);
			return 1;
		}
		*(const char **)((char *)module + 8) = _SD_Filter_GetName(filter);
	}
	if ((sdgraph_global_zone_mask & 0x20) == 0)
		return 1;
	name = *(const char **)((char *)module + 8);
	if (name == 0)
		name = "unknown";
	printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
	printf_cb("## Graph: attach module %d(%s)\n", type, name);
	return 1;
}

void *SD_Graph_Detach_Module(void *module)
{
	void *handle;
	const char *name;
	void (*printf_cb)(const char *, ...);

	handle = *(void **)module;
	if (handle == 0)
		return handle;
	if ((sdgraph_global_zone_mask & 0x20) != 0) {
		name = *(const char **)((char *)module + 8);
		if (name == 0)
			name = "unknown";
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## Graph: detach module %d(%s)\n",
			  *(int *)((char *)module + 4), name);
	}
	*(void **)module = 0;
	*(void **)((char *)module + 0x24) = 0;
	return handle;
}

static int method_destroy(void *graph, void *module)
{
	void **cb;
	const char *name;
	void (*printf_cb)(const char *, ...);
	void (*free_cb)(void *);
	void *port;
	void *buf;
	void *handle;

	cb = (void **)g_sdlib_cb_V2_2;
	if ((sdgraph_global_zone_mask & 0x20) != 0) {
		name = *(const char **)((char *)module + 8);
		if (name == 0)
			name = "unknown";
		printf_cb = (void (*)(const char *, ...))cb[2];
		printf_cb("## Graph: destroy proc %d(%s)\n",
			  *(int *)((char *)module + 4), name);
	}
	port = *(void **)((char *)module + 0x18);
	buf = *(void **)((char *)port + 0x14);
	if (*(int *)port != 0 && buf != 0) {
		AK_FD_fifo_push_1_1(*(void **)((char *)graph + 0x18), buf, cb);
		*(void **)((char *)port + 0x14) = 0;
	}
	handle = SD_Graph_Detach_Module(module);
	if (handle != 0) {
		if (*(signed char *)((char *)module + 0xc) != 0) {
			_SD_Filter_Close(handle);
		} else if ((sdgraph_global_zone_mask & 2) != 0) {
			printf_cb = (void (*)(const char *, ...))
				((uintptr_t *)g_sdlib_cb_V2_2)[2];
			printf_cb("## WARN: graph_destroy leaves an unhandled module (%d)\n",
				  *(int *)((char *)module + 4));
		}
	}
	free_cb = (void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[1];
	free_cb(module);
	*(void **)((char *)port + 0xc) = 0;
	if (*(int *)port != 0) {
		free_cb = (void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[1];
		free_cb(port);
	}
	return 0;
}

void *SD_Graph_Get_Module_Handle(void *module)
{
	return *(void **)module;
}

void *SD_Graph_Add_Processor(void *graph, void *proc_info, void *prev)
{
	void *(*malloc_cb)(unsigned int);
	unsigned char *proc;
	unsigned char *out_port;
	unsigned char *in_port;
	int slot;
	int type;
	signed char n_in;
	int i;

	malloc_cb = (void *(*)(unsigned int))((uintptr_t *)g_sdlib_cb_V2_2)[0];
	proc = malloc_cb(0x30);
	memset(proc, 0, 0x30);
	if (prev == 0) {
		out_port = *(unsigned char **)((char *)graph + 0x14);
	} else {
		malloc_cb = (void *(*)(unsigned int))((uintptr_t *)g_sdlib_cb_V2_2)[0];
		out_port = malloc_cb(0x1c);
		memset(out_port, 0, 0x1c);
		*(uint32_t *)out_port = 1;
		*(void **)(out_port + 0x10) = prev;
		n_in = *(signed char *)((char *)prev + 0xe);
		if (n_in > 0) {
			in_port = *(unsigned char **)((char *)prev + 0x10);
			if (*(void **)(in_port + 0xc) == 0) {
				slot = 0;
			} else if (n_in < 2) {
				goto linked;
			} else {
				in_port = *(unsigned char **)((char *)prev + 0x14);
				if (*(void **)(in_port + 0xc) != 0)
					goto linked;
				slot = 1;
			}
			*(uint32_t *)(out_port + 4) = *(uint32_t *)(in_port + 4);
			*(uint32_t *)(out_port + 8) = *(uint32_t *)(in_port + 8);
			*(void **)((char *)prev + (slot + 4) * 4) = out_port;
			*(void **)(in_port + 0x10) = proc;
			*(void **)(proc + 0x10) = in_port;
		}
	}
linked:
	*(void **)(out_port + 0xc) = proc;
	*(void **)(proc + 0x18) = out_port;
	type = *(int *)proc_info;
	*(int *)(proc + 4) = type;
	*(uint32_t *)proc = 0;
	*(void **)(proc + 0x20) = *(void **)((char *)proc_info + 12);
	*(void **)(proc + 8) = *(void **)((char *)proc_info + 16);
	if (*(int *)out_port != 0)
		*((unsigned char *)graph + 9) =
			(unsigned char)(*((unsigned char *)graph + 9) + 1);
	if (type != -1) {
		if (*(void **)((char *)proc_info + 8) != 0) {
			*(void **)(proc + 0x1c) = *(void **)((char *)proc_info + 8);
		} else {
			proc[0xc] = (unsigned char)((uint32_t)(type - 1) <= 32);
			*(void **)(proc + 0x1c) = (void *)do_module_filter;
		}
	}
	n_in = *(signed char *)((char *)proc_info + 4);
	*(signed char *)(proc + 0xe) = n_in;
	if (n_in > 0) {
		for (i = 0; i < n_in; i++) {
			if (*(void **)(proc + 0x10 + i * 4) != 0)
				continue;
			malloc_cb = (void *(*)(unsigned int))((uintptr_t *)g_sdlib_cb_V2_2)[0];
			in_port = malloc_cb(0x24);
			memset(in_port, 0, 0x24);
			*(uint32_t *)in_port = 0;
			*(uint32_t *)(in_port + 4) = *(uint32_t *)(out_port + 4);
			*(uint32_t *)(in_port + 8) = *(uint32_t *)(out_port + 8);
			in_port[0x1c] = 0;
			*(void **)(in_port + 0x20) = graph;
			*(void **)(in_port + 0x10) = proc;
			*(void **)(proc + 0x10 + i * 4) = in_port;
			if (*(void **)((char *)graph + 0xc) == 0)
				*(void **)((char *)graph + 0xc) = in_port;
			else
				*(void **)((char *)graph + 0x10) = in_port;
			n_in = *(signed char *)(proc + 0xe);
		}
	}
	return proc;
}

int SD_Graph_Set_Meta(void *module, void *in_meta, void *out_meta)
{
	int ret;
	int i;
	signed char n_in;
	void *port;
	int sample_bits;
	int sample_bytes;

	if (module == 0)
		return 0;
	if (in_meta == 0) {
		ret = 0;
	} else if (*(signed char *)((char *)module + 0xe) < 1) {
		ret = 0;
	} else {
		n_in = *(signed char *)((char *)module + 0xe);
		for (i = 0; i < n_in; i++) {
			port = *(void **)((char *)module + 0x10 + i * 4);
			*(uint32_t *)((char *)port + 4) =
				*(uint32_t *)((char *)in_meta + i * 8);
			*(uint32_t *)((char *)port + 8) =
				*((uint32_t *)((char *)in_meta + i * 8) + 1);
			sample_bits = *(signed char *)((char *)port + 5);
			if (sample_bits < 0)
				sample_bits += 7;
			sample_bytes = sample_bits >> 3;
			if (sample_bytes == 3)
				*((unsigned char *)port + 6) = 4;
			else
				*((unsigned char *)port + 6) = (unsigned char)sample_bytes;
			*((unsigned char *)port + 6) =
				(unsigned char)(*((unsigned char *)port + 6) *
						*((unsigned char *)port + 4));
			n_in = *(signed char *)((char *)module + 0xe);
		}
		ret = 1;
	}
	if (out_meta == 0)
		return ret;
	port = *(void **)((char *)module + 0x18);
	*(uint32_t *)((char *)port + 4) = *(uint32_t *)out_meta;
	*(uint32_t *)((char *)port + 8) = *((uint32_t *)out_meta + 1);
	port = *(void **)((char *)module + 0x18);
	sample_bits = *(signed char *)((char *)port + 5);
	if (sample_bits < 0)
		sample_bits += 7;
	sample_bytes = sample_bits >> 3;
	if (sample_bytes == 3)
		sample_bytes = 4;
	*((unsigned char *)port + 6) = (unsigned char)sample_bytes;
	*((unsigned char *)port + 6) =
		(unsigned char)(*((unsigned char *)port + 6) *
				*((unsigned char *)port + 4));
	return 1;
}

void SD_Graph_Construct(void *graph)
{
	void **cb;
	void *(*malloc_cb)(unsigned int);
	void (*printf_cb)(const char *, ...);
	void *fifo;
	void *sdbuf;
	unsigned int i;
	unsigned int ntrunks;
	unsigned int chunk_size;

	cb = (void **)g_sdlib_cb_V2_2;
	if ((sdgraph_global_zone_mask & 0x40) != 0) {
		printf_cb = (void (*)(const char *, ...))cb[2];
		printf_cb("## Graph: using %d internal trunks\n",
			  *((unsigned char *)graph + 9));
	}
	ntrunks = *((unsigned char *)graph + 9);
	fifo = AK_FD_fifo_create_1_1((int)ntrunks, cb);
	*(void **)((char *)graph + 0x18) = fifo;
	chunk_size = *(uint16_t *)((char *)graph + 10);
	for (i = 0; i < ntrunks; i++) {
		malloc_cb = (void *(*)(unsigned int))((uintptr_t *)g_sdlib_cb_V2_2)[0];
		sdbuf = malloc_cb(0x18);
		memset(sdbuf, 0, 0x18);
		sdbuf_init__1_2(sdbuf, (int)chunk_size, cb);
		AK_FD_fifo_push_1_1(*(void **)((char *)graph + 0x18), sdbuf, cb);
	}
	*((unsigned char *)graph + 8) = 1;
}

void *SD_Graph_Get_InPort(void *graph, unsigned int index)
{
	if (index > 1)
		return 0;
	return *(void **)((char *)graph + index * 4 + 0xc);
}

void *SD_Graph_Get_OutPort(void *graph)
{
	return *(void **)((char *)graph + 0x14);
}

void *SD_Graph_Get_Port_Meta(void *port)
{
	return (char *)port + 4;
}

int SD_Graph_Connect_Port(void *port, void *peer)
{
	if (*(signed char *)((char *)port + 0x1c) != 0) {
		*(void **)((char *)port + 0x14) = peer;
		return 1;
	}
	if (*(void **)((char *)port + 0x18) != 0)
		return 0;
	*(void **)((char *)port + 0x14) = peer;
	*(void **)((char *)port + 0x18) = *(void **)((char *)peer + 0x18);
	*(void **)((char *)peer + 0x18) = 0;
	return 1;
}

void SD_Graph_Disconnect_Port(void *port)
{
	void *peer;

	peer = *(void **)((char *)port + 0x14);
	*(void **)((char *)port + 0x14) = 0;
	if (peer == 0 || *(signed char *)((char *)port + 0x1c) != 1)
		return;
	if (*(void **)((char *)port + 0x18) != 0) {
		*(void **)((char *)peer + 0x18) = *(void **)((char *)port + 0x18);
		*(void **)((char *)port + 0x18) = 0;
	}
}

void SD_Graph_Process(void *graph)
{
	void *out;

	out = *(void **)((char *)graph + 0x14);
	while (traverse_upwards(graph, out, method_process_downwards) != 0)
		;
}

void SD_Graph_Reset(void *graph)
{
	void *out;
	void *buf;

	out = *(void **)((char *)graph + 0x14);
	buf = *(void **)((char *)out + 0x14);
	if (buf != 0) {
		*(int *)buf = 0;
		*((int *)buf + 1) = 0;
	}
	*(int *)((char *)out + 0x18) = 0;
	traverse_upwards(graph, out, method_reset);
}

void SD_Graph_Reset_From(void *graph, void *port)
{
	traverse_upwards(graph, *(void **)((char *)port + 0x18), method_reset);
}

void SD_Graph_Print_Status(void *graph)
{
	void (*printf_cb)(const char *, ...);
	void *out;
	const char *state;

	out = *(void **)((char *)graph + 0x14);
	printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
	printf_cb("## *** Graph Status start ***\n");
	if (*((unsigned char *)graph + 8) != 0)
		state = "constructed";
	else
		state = "not constructed";
	printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
	printf_cb("## GRAPH %p: %s, %d internal trunks, chunk size %d\n",
		  graph, state, *((unsigned char *)graph + 9),
		  *(uint16_t *)((char *)graph + 10));
	traverse_upwards(graph, out, method_print_proc_status);
	printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
	printf_cb("## *** Graph Status end ***\n");
}

static void prepare_node(void *graph, void *port)
{
	void (*printf_cb)(const char *, ...);
	void *buf;

	if (*(int *)port == 0)
		return;
	if (*(void **)((char *)port + 0x14) != 0)
		return;
	if (AK_FD_fifo_pop_1_1(*(uint32_t **)((char *)graph + 0x18),
			       (uint32_t *)&buf) == 1) {
		*(int *)buf = 0;
		*((int *)buf + 1) = 0;
		*((int *)buf + 4) = 0;
		*((int *)buf + 5) = 0;
		*(void **)((char *)port + 0x14) = buf;
		return;
	}
	if ((sdgraph_global_zone_mask & 2) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## node %p has no resource\n", port);
	}
	if ((sdgraph_global_zone_mask & 0x10000) != 0)
		SD_Graph_Print_Status(graph);
}

/*
 * Uncertain: port+0x14 is used here as the sdbuf pointer; Connect_Port can
 * store a peer on graph-owned ports. The transfer/discard flush logs pass
 * only the processor name even though the format strings contain %p.
 */
static int method_process(void *graph, void *proc)
{
	void (*printf_cb)(const char *, ...);
	void (*filter_cb)(void *, void *);
	void (*dump_cb)(void *, int, void *, void *, void *);
	struct {
		void *data[2];
		int size[2];
		void *fmt[2];
		int64_t ts[2];
		uint32_t flush;
		void *out_data;
		int out_size;
		void *out_fmt;
		int64_t out_ts;
	} in_buf, work;
	struct {
		unsigned char meta[8];
		int64_t ts;
	} dump_meta;
	void *out;
	void *in0;
	void *in_chunk;
	void *out_chunk;
	void *port;
	void *chunk;
	const char *name;
	int ret;
	int n;
	int space;
	int samples;
	int rate;
	int dur;
	int64_t ts;
	int n_in;
	int i;
	int any_in;
	int out_space;
	int produced;
	int consumed;
	int data_size;
	signed char sample_bytes;

	if (*(void **)proc == 0) {
		out = *(void **)((char *)proc + 0x18);
		if (*(void **)((char *)out + 0x18) != 0)
			return 0;
		in0 = *(void **)((char *)proc + 0x10);
		in_chunk = *(void **)((char *)in0 + 0x14);
		if (in_chunk == 0 ||
		    *(int *)((char *)in_chunk + 4) == *(int *)in_chunk) {
			if (*(void **)((char *)in0 + 0x18) == 0)
				return 0;
			ret = 0;
			goto bypass_flush;
		}
		if ((sdgraph_global_zone_mask & 0x20) != 0) {
			name = *(const char **)((char *)proc + 8);
			if (name == 0)
				name = "unknown";
			printf_cb = (void (*)(const char *, ...))
				((uintptr_t *)g_sdlib_cb_V2_2)[2];
			printf_cb("## Graph: bypass  proc %2d(%s)\t--> ",
				  *(int *)((char *)proc + 4), name);
		}
		if (*(int *)in0 == 0 || *(int *)in_chunk != 0)
			prepare_node(graph, out);
		out_chunk = *(void **)((char *)out + 0x14);
		if (out_chunk == 0) {
			if (*(int *)out == 0) {
				ret = 0;
				goto bypass_store_log;
			}
			n = *(int *)((char *)in_chunk + 4) - *(int *)in_chunk;
			out_chunk = in_chunk;
			in_chunk = 0;
			if (n == 0) {
				ret = 1;
				goto bypass_newline;
			}
			goto bypass_debug_copy;
		}
		space = *(int *)((char *)out_chunk + 8) -
			*(int *)((char *)out_chunk + 4);
		n = *(int *)((char *)in_chunk + 4) - *(int *)in_chunk;
		if (n >= space)
			n = space;
		if (n == 0) {
			ret = 0;
			goto bypass_store_log;
		}
		memcpy(*(char **)((char *)out_chunk + 0xc) +
			       *(int *)((char *)out_chunk + 4),
		       *(char **)((char *)in_chunk + 0xc) + *(int *)in_chunk,
		       (unsigned int)n);
		*(int *)((char *)out_chunk + 4) =
			*(int *)((char *)out_chunk + 4) + n;
		*(int *)in_chunk = *(int *)in_chunk + n;
		sample_bytes = *(signed char *)((char *)in0 + 6);
		samples = (int)((unsigned int)(*(int *)((char *)in_chunk + 4) -
					       *(int *)in_chunk) /
				(unsigned int)sample_bytes);
		ts = *(int64_t *)((char *)in_chunk + 0x10);
		rate = *(int *)((char *)in0 + 8);
		if ((unsigned int)samples + 0x862u > 0x10c4u)
			dur = (int)((float)samples * 1000000.0f / (float)rate);
		else
			dur = samples * 1000000 / rate;
		ts = ts - dur;
		*(int64_t *)((char *)out_chunk + 0x10) = ts;
		*(int64_t *)((char *)proc + 0x28) = ts;
		if (*(int *)in0 != 0 &&
		    *(int *)((char *)in_chunk + 4) == *(int *)in_chunk) {
			AK_FD_fifo_push_1_1(*(void **)((char *)graph + 0x18),
					    in_chunk, (void **)g_sdlib_cb_V2_2);
			in_chunk = 0;
		}
bypass_debug_copy:
		if ((sdgraph_global_zone_mask & 0x20) != 0) {
			sample_bytes = *(signed char *)((char *)in0 + 6);
			printf_cb = (void (*)(const char *, ...))
				((uintptr_t *)g_sdlib_cb_V2_2)[2];
			printf_cb("[in][out] %d samples, ts %u",
				  n / sample_bytes,
				  *(uint32_t *)((char *)out_chunk + 0x10) / 1000u);
			ret = 1;
			goto bypass_newline;
		}
		ret = 1;
		goto bypass_store;
bypass_newline:
		if ((sdgraph_global_zone_mask & 0x20) != 0) {
			printf_cb = (void (*)(const char *, ...))
				((uintptr_t *)g_sdlib_cb_V2_2)[2];
			printf_cb("\n");
		}
bypass_store:
		*(void **)((char *)in0 + 0x14) = in_chunk;
		*(void **)((char *)out + 0x14) = out_chunk;
		if (*(void **)((char *)in0 + 0x18) == 0)
			return ret;
		chunk = *(void **)((char *)in0 + 0x14);
		if (chunk != 0 &&
		    *(int *)((char *)chunk + 4) != *(int *)chunk)
			return ret;
bypass_flush:
		if ((sdgraph_global_zone_mask & 0x100) != 0) {
			name = *(const char **)((char *)proc + 8);
			if (name == 0)
				name = "unknown";
			printf_cb = (void (*)(const char *, ...))
				((uintptr_t *)g_sdlib_cb_V2_2)[2];
			printf_cb("Graph: bypass  proc (%s) transfer flush flag\n",
				  name);
		}
		*(void **)((char *)out + 0x18) = *(void **)((char *)in0 + 0x18);
		*(void **)((char *)in0 + 0x18) = 0;
		return ret + 1;
bypass_store_log:
		goto bypass_newline;
	}

	out = *(void **)((char *)proc + 0x18);
	if (*(void **)((char *)out + 0x18) != 0)
		return 0;

	memset(&in_buf, 0, 0x2c);
	n_in = *(signed char *)((char *)proc + 0xe);
	any_in = 0;
	if (n_in > 0) {
		for (i = 0; i < n_in; i++) {
			port = *(void **)((char *)proc + 0x10 + i * 4);
			chunk = *(void **)((char *)port + 0x14);
			if (chunk != 0 &&
			    *(int *)((char *)chunk + 4) != *(int *)chunk) {
				in_buf.data[i] = *(char **)((char *)chunk + 0xc) +
						 *(int *)chunk;
				in_buf.size[i] = *(int *)((char *)chunk + 4) -
						 *(int *)chunk;
				in_buf.fmt[i] = (char *)port + 4;
				in_buf.ts[i] = *(int64_t *)((char *)chunk + 0x10);
				any_in = 1;
			}
			if (*(void **)((char *)port + 0x18) != 0)
				in_buf.flush |= 1u << i;
		}
	}

	if (any_in == 0) {
		if (in_buf.flush == 0 &&
		    *(signed char *)((char *)proc + 0xd) != 0)
			return 0;
		memset(&work, 0, 0x40);
		work.flush = in_buf.flush;
	} else {
		memset(&work, 0, 0x40);
		work.flush = in_buf.flush;
		memcpy(&work, &in_buf, 0x2c);
	}

	prepare_node(graph, out);
	out_chunk = *(void **)((char *)out + 0x14);
	out_space = 0;
	if (out_chunk != 0) {
		if (*(int *)((char *)out_chunk + 8) !=
		    *(int *)((char *)out_chunk + 4)) {
			work.out_data = *(char **)((char *)out_chunk + 0xc) +
					*(int *)((char *)out_chunk + 4);
			work.out_size = *(int *)((char *)out_chunk + 8) -
					*(int *)((char *)out_chunk + 4);
			work.out_fmt = (char *)out + 4;
			out_space = 1;
		}
	}
	if (out_space == 0 && any_in == 0)
		return 0;

	if ((sdgraph_global_zone_mask & 0x20) != 0) {
		name = *(const char **)((char *)proc + 8);
		if (name == 0)
			name = "unknown";
		printf_cb = (void (*)(const char *, ...))
			((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## Graph: default proc %2d(%s)\t--> ",
			  *(int *)((char *)proc + 4), name);
	}

	*(unsigned char *)((char *)proc + 0xd) = 0;
	filter_cb = *(void (**)(void *, void *))((char *)proc + 0x1c);
	produced = ((int (*)(void *, void *))filter_cb)(*(void **)proc, &work);
	if (produced == 0 && out_space != 0)
		*(unsigned char *)((char *)proc + 0xd) = 1;

	ret = 0;
	n_in = *(signed char *)((char *)proc + 0xe);
	if (n_in > 0) {
		for (i = 0; i < n_in; i++) {
			port = *(void **)((char *)proc + 0x10 + i * 4);
			chunk = *(void **)((char *)port + 0x14);
			if (any_in != 0 && in_buf.size[i] != 0) {
				consumed = in_buf.size[i] - work.size[i];
				if (consumed != 0) {
					*(int *)chunk = *(int *)chunk + consumed;
					sample_bytes = *(signed char *)((char *)port + 6);
					samples = consumed / sample_bytes;
					ret++;
					if (i == 0) {
						*(int *)((char *)proc + 0x24) =
							*(int *)((char *)proc + 0x24) +
							samples;
						sample_bytes = *(signed char *)
							((char *)port + 6);
						samples = (int)((unsigned int)
							(*(int *)((char *)chunk + 4) -
							 *(int *)chunk) /
							(unsigned int)sample_bytes);
						ts = *(int64_t *)((char *)chunk + 0x10);
						rate = *(int *)((char *)port + 8);
						if ((unsigned int)samples + 0x862u >
						    0x10c4u)
							dur = (int)((float)samples *
								    1000000.0f /
								    (float)rate);
						else
							dur = samples * 1000000 / rate;
						ts = ts - dur;
						*(int64_t *)((char *)proc + 0x28) = ts;
						if ((sdgraph_global_zone_mask & 0x20) != 0) {
							printf_cb = (void (*)(const char *, ...))
								((uintptr_t *)g_sdlib_cb_V2_2)[2];
							printf_cb("[in0] %d samples, ts %u | ",
								  consumed / *(signed char *)
									  ((char *)port + 6),
								  (uint32_t)ts / 1000u);
						}
					} else if ((sdgraph_global_zone_mask & 0x20) != 0) {
						printf_cb = (void (*)(const char *, ...))
							((uintptr_t *)g_sdlib_cb_V2_2)[2];
						printf_cb("[in1] %d samples | ", samples);
					}
				}
			}
			if (chunk != 0 && *(int *)port != 0 &&
			    *(int *)((char *)chunk + 4) == *(int *)chunk) {
				AK_FD_fifo_push_1_1(*(void **)((char *)graph + 0x18),
						    chunk, (void **)g_sdlib_cb_V2_2);
				*(void **)((char *)port + 0x14) = 0;
			}
			if (*(void **)((char *)port + 0x18) != 0 &&
			    (work.flush & (1u << i)) == 0) {
				if (i == 0) {
					if ((sdgraph_global_zone_mask & 0x100) != 0) {
						name = *(const char **)((char *)proc + 8);
						if (name == 0)
							name = "unknown";
						printf_cb = (void (*)(const char *, ...))
							((uintptr_t *)g_sdlib_cb_V2_2)[2];
						printf_cb("## Graph: default proc (%s) transfer flush handle %p\n",
							  name,
							  *(void **)((char *)port + 0x18));
					}
					*(void **)((char *)out + 0x18) =
						*(void **)((char *)port + 0x18);
					*(void **)((char *)port + 0x18) = 0;
				} else {
					if ((sdgraph_global_zone_mask & 0x100) != 0) {
						name = *(const char **)((char *)proc + 8);
						if (name == 0)
							name = "unknown";
						printf_cb = (void (*)(const char *, ...))
							((uintptr_t *)g_sdlib_cb_V2_2)[2];
						printf_cb("## Graph: default proc (%s) discard flush handle %p\n",
							  name,
							  *(void **)((char *)port + 0x18));
					}
					*(void **)((char *)port + 0x18) = 0;
				}
				ret++;
			}
		}
	}

	if (produced > 0) {
		sample_bytes = *(signed char *)((char *)out + 6);
		samples = produced / sample_bytes;
		ret++;
		*(int *)((char *)out_chunk + 4) =
			*(int *)((char *)out_chunk + 4) + produced;
		if (work.out_ts == -1) {
			*(int *)((char *)proc + 0x24) =
				*(int *)((char *)proc + 0x24) - samples;
			if (*(signed char *)((char *)proc + 0xc) != 0) {
				data_size = _SD_Filter_GetDataSize(*(void **)proc);
				if (data_size >= 0) {
					sample_bytes = *(signed char *)((char *)out + 6);
					*(int *)((char *)proc + 0x24) =
						data_size / sample_bytes;
				}
			}
			ts = *(int64_t *)((char *)proc + 0x28);
			samples = *(int *)((char *)proc + 0x24);
			rate = *(int *)((char *)out + 8);
			if ((unsigned int)samples + 0x862u > 0x10c4u)
				dur = (int)((float)samples * 1000000.0f / (float)rate);
			else
				dur = samples * 1000000 / rate;
			*(int64_t *)((char *)out_chunk + 0x10) = ts - dur;
		} else {
			*(int *)((char *)proc + 0x24) = 0;
			*(int64_t *)((char *)out_chunk + 0x10) = work.out_ts;
		}
		if (*(void **)((char *)proc + 0x20) != 0) {
			memcpy(dump_meta.meta, (char *)out + 4, 8);
			ts = *(int64_t *)((char *)out_chunk + 0x10);
			sample_bytes = *(signed char *)((char *)out + 6);
			samples = produced / sample_bytes;
			rate = *(int *)((char *)out + 8);
			if ((unsigned int)samples + 0x862u > 0x10c4u)
				dur = (int)((float)samples * 1000000.0f / (float)rate);
			else
				dur = samples * 1000000 / rate;
			dump_meta.ts = ts - dur;
			dump_cb = *(void (**)(void *, int, void *, void *, void *))graph;
			dump_cb(*(void **)((char *)proc + 0x20), produced,
				work.out_data, &dump_meta,
				*(void **)((char *)graph + 4));
		}
		if ((sdgraph_global_zone_mask & 0x20) != 0) {
			printf_cb = (void (*)(const char *, ...))
				((uintptr_t *)g_sdlib_cb_V2_2)[2];
			printf_cb("[out] %d samples, ts %u",
				  produced / *(signed char *)((char *)out + 6),
				  *(uint32_t *)((char *)out_chunk + 0x10) / 1000u);
		}
	}
	if ((sdgraph_global_zone_mask & 0x20) != 0) {
		printf_cb = (void (*)(const char *, ...))
			((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("\n");
	}
	if (out_chunk != 0 && *(int *)out != 0 &&
	    *(int *)((char *)out_chunk + 4) == *(int *)out_chunk) {
		AK_FD_fifo_push_1_1(*(void **)((char *)graph + 0x18), out_chunk,
				    (void **)g_sdlib_cb_V2_2);
		*(void **)((char *)out + 0x14) = 0;
	}
	return ret;
}

/* hidden in the stock object */
__asm__(".hidden SD_Graph_SetDebugZones");
__asm__(".hidden SD_Graph_Create");
__asm__(".hidden SD_Graph_Destroy");
__asm__(".hidden SD_Graph_Attach_Module");
__asm__(".hidden SD_Graph_Detach_Module");
__asm__(".hidden SD_Graph_Get_Module_Handle");
__asm__(".hidden SD_Graph_Add_Processor");
__asm__(".hidden SD_Graph_Set_Meta");
__asm__(".hidden SD_Graph_Construct");
__asm__(".hidden SD_Graph_Get_InPort");
__asm__(".hidden SD_Graph_Get_OutPort");
__asm__(".hidden SD_Graph_Get_Port_Meta");
__asm__(".hidden SD_Graph_Connect_Port");
__asm__(".hidden SD_Graph_Disconnect_Port");
__asm__(".hidden SD_Graph_Process");
__asm__(".hidden SD_Graph_Reset");
__asm__(".hidden SD_Graph_Reset_From");
__asm__(".hidden SD_Graph_Print_Status");
__asm__(".hidden sdgraph_global_zone_mask");
