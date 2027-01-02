// SPDX-License-Identifier: MIT
/* libakaudiofilter/sdParamFactory.c: reconstructed from the machine code of Anyka's AK3918AV130
 * libakaudiofilter, which is published without its source.
 */
#include <stdint.h>
#include <string.h>

static void paramFactory_destroy(void *factory);
static int is_header_stop(unsigned char c);
static int ini_enum_section_name(void *ini, void *out);
static int ini_enum_section(void *ini, void *section);
static int add_secondary_factory(void *factory, void *secondary);
static int is_space_or_tab(unsigned char c);
static int is_trim_char(unsigned char c);
static int create_entry_by_line(void *entry, char *line);
static void *paramFactory_create_byCmdLineArgs(int argc, char **argv);
static void *search_param_entry(void *factory, const char *name);
static char *get_param_value(void *factory, const char *name);
void SD_ParamFactory_SetDebugZones(uint32_t debugZones);
void *SD_ParamFactory_Create_ByCmdLineArgs(int argc, char *argv[]);
void *SD_ParamFactory_Create_ByCmdLine(const char *strCmdLine, int size);
int SD_ParamFactory_CfgFile_EnumSectionStart(const char *strCfg, int fileSize);
void *SD_ParamFactory_CfgFile_EnumSection(void);
int SD_ParamFactory_Merge(void *main_factory, void *secondary_factory);
void SD_ParamFactory_Destroy(void *factory);
char *SD_ParamFactory_GetValue(void *param_factory, const char *param_name);
void *paramFactory_create_byIniFile(void *ini, char *strSectionName, int flag);
void *SD_ParamFactory_Create_ByCfgFile(const char *strCfg, int fileSize, char *strSectionName);
const char *SD_ParamFactory_GetValueAsynchronous(void *param_factory, const char *param_name);
int SD_ParamFactory_MaskParam(void *factory, const char *name);
int SD_ParamFactory_UnmaskParam(void *factory, const char *name);
void SD_ParamFactory_Enum_Reset(void *param_factory);
char *SD_ParamFactory_EnumRefCountLessThan(void *factory, int max_count);

extern uintptr_t **g_sdlib_cb_V2_2;
static int ini_enum_section_name(void *ini, void *out);
extern const char STR_MALLOC_FAIL_V2_2[];
extern uint32_t sdparamfactory_zone_mask;
static int create_entry_by_line(void *entry, char *line);
static void paramFactory_destroy(void *factory);
static void *search_param_entry(void *factory, const char *name);
static void *paramFactory_create_byCmdLineArgs(int argc, char *argv[]);
extern const char STR_API_CHECK_FAIL_V2_2[];
extern void sd_parse_cmdline(char *cmdline, char **argv, char *args, int *argc,
			     int *arg_bytes);
static void *paramFactory_create_byCmdLineArgs(int argc, char **argv);
static __thread unsigned char g_iniFile[12] __attribute__((tls_model("local-dynamic")));
static __thread unsigned char g_section[24] __attribute__((tls_model("local-dynamic")));
static int ini_enum_section(void *ini, void *section);
static int add_secondary_factory(void *factory, void *secondary);
static char *get_param_value(void *factory, const char *name);
extern char *SD_ParamFactory_GetValue(void *param_factory, const char *param_name);
extern void *paramFactory_create_byIniFile(void *ini, char *strSectionName,
					   int flag);

/* SDK sdParamFactory.o: data, in the stock object's order */
uint32_t sdparamfactory_zone_mask = 455;
static __thread unsigned char g_iniFile[12] __attribute__((tls_model("local-dynamic")));
static __thread unsigned char g_section[24] __attribute__((tls_model("local-dynamic")));

static void paramFactory_destroy(void *factory)
{
	void (*free_cb)(void *);
	void *buf;
	void **node;
	void **next;
	void *child;

	buf = *(void **)((char *)factory + 4);
	if (buf != 0) {
		free_cb = (void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[1];
		free_cb(buf);
	}
	buf = *(void **)((char *)factory + 8);
	if (buf != 0) {
		free_cb = (void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[1];
		free_cb(buf);
	}
	buf = *(void **)((char *)factory + 0x10);
	if (buf != 0) {
		free_cb = (void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[1];
		free_cb(buf);
	}
	buf = *(void **)((char *)factory + 0x14);
	if (buf != 0) {
		free_cb = (void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[1];
		free_cb(buf);
	}
	node = *(void ***)((char *)factory + 0x24);
	while (node != 0) {
		next = (void **)node[1];
		child = node[0];
		if (child != 0)
			paramFactory_destroy(child);
		free_cb = (void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[1];
		free_cb(node);
		node = next;
	}
	free_cb = (void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[1];
	free_cb(factory);
}

static int is_header_stop(unsigned char c)
{
	/* bitmask 0x02000009 over (c - 10): '\n', '\r', '#' */
	if (c == '\n' || c == '\r' || c == '#')
		return 1;
	return 0;
}

static int ini_enum_section_name(void *ini, void *out)
{
	unsigned char *end;
	unsigned char *pos;
	unsigned char *bracket;
	unsigned char *line;
	unsigned char *stop;
	unsigned char *name;
	unsigned char *close;
	unsigned char *p;

	end = *(unsigned char **)((char *)ini + 4);
	for (;;) {
		pos = *(unsigned char **)((char *)ini + 8);
		if (pos >= end) {
			*(unsigned char **)((char *)ini + 8) = end;
			return 0;
		}

		if (*pos == '[') {
			bracket = pos;
			line = pos;
		} else {
			p = pos + 1;
			while (p != end && *p != '[')
				p++;
			if (p == end) {
				*(unsigned char **)((char *)ini + 8) = end;
				return 0;
			}
			bracket = p;
			if (pos >= bracket) {
				line = bracket;
			} else if (bracket[-1] == '\n' || bracket[-1] == '\r') {
				line = bracket;
			} else {
				line = bracket - 1;
				while (line != pos) {
					if (line[-1] == '\n' || line[-1] == '\r')
						break;
					line--;
				}
			}
		}

		stop = bracket;
		if (!is_header_stop(*stop) && *stop != ';') {
			p = bracket + 1;
			stop = p;
			while (p < end) {
				if (is_header_stop(*p) || *p == ';')
					break;
				p++;
				stop = p;
			}
		}

		if (line < bracket) {
			p = line;
			if (*p != ' ' && *p != '\t')
				goto skip;
			while (p != bracket - 1) {
				p++;
				if (*p != ' ' && *p != '\t')
					goto skip;
			}
		}

		name = bracket + 1;
		if (name >= stop) {
			close = name;
		} else if (bracket[1] == ']') {
			close = name;
		} else {
			close = bracket + 2;
			while (close != stop && *close != ']')
				close++;
		}
		if (close == stop)
			goto skip;

		p = close + 1;
		if (p < stop) {
			if (close[1] != ' ' && close[1] != '\t')
				goto skip;
			while (p != stop - 1) {
				p++;
				if (*p != ' ' && *p != '\t')
					goto skip;
			}
		}

		if (name >= stop)
			goto skip;
		if (bracket[1] == ' ' || bracket[1] == '\t') {
			name = bracket + 2;
			while (name != stop) {
				if (*name != ' ' && *name != '\t')
					break;
				name++;
			}
			if (name == stop)
				goto skip;
		}

		if (name < close) {
			while (close[-1] == ' ' || close[-1] == '\t') {
				close--;
				if (close == name)
					break;
			}
		}

		*(unsigned char **)out = line;
		*(unsigned char **)((char *)out + 8) = name;
		*(int *)((char *)out + 12) = (int)(close - name);
		*(unsigned char **)((char *)ini + 8) = stop;
		return 1;

skip:
		*(unsigned char **)((char *)ini + 8) = stop;
		if (end <= stop) {
			return 0;
		}
	}
}

static int ini_enum_section(void *ini, void *section)
{
	unsigned char *pos;
	unsigned char *end;
	unsigned char *name;
	unsigned char *p;
	unsigned char found[16];
	unsigned char next[16];

	pos = *(unsigned char **)((char *)section + 4);
	if (pos == 0)
		pos = *(unsigned char **)ini;
	*(unsigned char **)((char *)ini + 8) = pos;

	if (ini_enum_section_name(ini, found) == 0)
		return 0;

	*(unsigned char **)section = *(unsigned char **)found;
	*(unsigned char **)((char *)section + 8) = *(unsigned char **)(found + 8);
	*(int *)((char *)section + 12) = *(int *)(found + 12);

	if (ini_enum_section_name(ini, next) != 0)
		end = *(unsigned char **)next;
	else
		end = *(unsigned char **)((char *)ini + 4);
	*(unsigned char **)((char *)section + 4) = end;

	name = *(unsigned char **)((char *)section + 8);
	if (name < end) {
		if (*name != '\n' && *name != '\r') {
			p = name + 1;
			name = p;
			while (name != end) {
				if (*name == '\n' || *name == '\r')
					break;
				p = name + 1;
				name = p;
			}
		}
		if (name < end && (*name == '\r' || *name == '\n')) {
			do {
				name++;
				if (name >= end)
					break;
			} while (*name == '\r' || *name == '\n');
		}
	}

	*(unsigned char **)section = name;
	return 1;
}

static int add_secondary_factory(void *factory, void *secondary)
{
	void *(*malloc_cb)(unsigned int);
	void **node;
	void **slot;
	void (*printf_cb)(const char *, ...);

	malloc_cb = (void *(*)(unsigned int))((uintptr_t *)g_sdlib_cb_V2_2)[0];
	node = malloc_cb(8);
	if (node == 0) {
		if ((sdparamfactory_zone_mask & 1) != 0) {
			printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
			printf_cb(STR_MALLOC_FAIL_V2_2, "secondaryFactory");
		}
		return 0;
	}

	memset(node, 0, 8);
	if (*(void **)((char *)factory + 0x24) == 0) {
		slot = (void **)((char *)factory + 0x24);
	} else {
		slot = *(void ***)((char *)factory + 0x24);
		while (slot[1] != 0)
			slot = slot[1];
		slot = &slot[1];
	}
	node[0] = secondary;
	*slot = node;
	return 1;
}

static int is_space_or_tab(unsigned char c)
{
	return c == 9 || c == 32;
}

static int is_trim_char(unsigned char c)
{
	return c == 9 || (c & 0xfd) == 32;
}

static int create_entry_by_line(void *entry, char *line)
{
	char *start;
	char *end;
	char *eq;
	char *key;
	char *val;
	int len;
	int key_len;
	int trail;
	int lead;

	len = (int)strlen(line);
	start = line;
	end = line + len;
	while (start < end && is_space_or_tab((unsigned char)*start)) {
		start++;
		len--;
	}
	if (len == 0)
		return 0;
	if (start < end && *start == '-') {
		do {
			start++;
			len--;
			if (end <= start) {
				if (len == 0)
					return 0;
				goto parse;
			}
		} while (*start == '-');
		if (len == 0)
			return 0;
	} else if (end <= start) {
		goto parse;
	}

	if (end > start && is_trim_char((unsigned char)end[-1])) {
		do {
			end--;
			len--;
			if (end <= start)
				break;
		} while (is_trim_char((unsigned char)end[-1]));
		if (len == 0)
			return 0;
	}

parse:
	*end = 0;
	eq = start;
	key_len = 0;
	while (*eq != '=') {
		key_len++;
		eq++;
		if (key_len == len)
			return 0;
	}
	if (key_len == 0)
		return 0;

	trail = 0;
	if (is_space_or_tab((unsigned char)start[key_len - 1])) {
		key = start + key_len - 1;
		do {
			trail++;
			key--;
		} while (is_space_or_tab((unsigned char)*key));
	}

	lead = 0;
	val = start + key_len + 1;
	if (val < end) {
		if (is_trim_char((unsigned char)*val)) {
			do {
				val++;
				lead++;
				if (end == val)
					break;
			} while (is_trim_char((unsigned char)*val));
		}
	}

	memset(entry, 0, 12);
	*(char **)entry = start;
	start[key_len - trail] = 0;
	*((char **)entry + 1) = start + key_len + 1 + lead;
	return 1;
}

static void *paramFactory_create_byCmdLineArgs(int argc, char **argv)
{
	void *(*malloc_cb)(unsigned int);
	void (*printf_cb)(const char *, ...);
	void *factory;
	unsigned char *entry;
	int i;

	malloc_cb = (void *(*)(unsigned int))((uintptr_t *)g_sdlib_cb_V2_2)[0];
	factory = malloc_cb(0x28);
	if (factory == 0) {
		if ((sdparamfactory_zone_mask & 1) != 0) {
			printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
			printf_cb(STR_MALLOC_FAIL_V2_2, "paramFactory");
		}
		return 0;
	}

	memset(factory, 0, 0x28);
	*(int *)factory = 1;
	malloc_cb = (void *(*)(unsigned int))((uintptr_t *)g_sdlib_cb_V2_2)[0];
	*(void **)((char *)factory + 0x10) = malloc_cb((unsigned int)(argc + 2) * 12);
	if (*(void **)((char *)factory + 0x10) == 0) {
		if ((sdparamfactory_zone_mask & 1) != 0) {
			printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
			printf_cb(STR_MALLOC_FAIL_V2_2, "entryList");
		}
		paramFactory_destroy(factory);
		return 0;
	}

	*(int *)((char *)factory + 0xc) = 0;
	if ((sdparamfactory_zone_mask & 0x10) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## cmdline param list:\n");
	}
	if (argc <= 0)
		return factory;
	if (argv[0] == 0)
		return factory;

	for (i = 0; i < argc; i++) {
		entry = *(unsigned char **)((char *)factory + 0x10) +
			*(int *)((char *)factory + 0xc) * 12;
		if (create_entry_by_line(entry, argv[i]) == 0) {
			if ((sdparamfactory_zone_mask & 0x10) != 0) {
				printf_cb = (void (*)(const char *, ...))
					((uintptr_t *)g_sdlib_cb_V2_2)[2];
				printf_cb("## x\t%s\n", argv[i]);
			}
		} else {
			if ((sdparamfactory_zone_mask & 0x10) != 0) {
				printf_cb = (void (*)(const char *, ...))
					((uintptr_t *)g_sdlib_cb_V2_2)[2];
				printf_cb("##\t%s=%s\n", *(char **)entry,
					  *((char **)entry + 1));
			}
			*(int *)((char *)factory + 0xc) =
				*(int *)((char *)factory + 0xc) + 1;
		}
		if (i + 1 == argc)
			return factory;
		if (argv[i + 1] == 0)
			return factory;
	}
	return factory;
}

static void *search_param_entry(void *factory, const char *name)
{
	unsigned char *entry;
	int count;
	int i;
	void **node;
	void *found;

	entry = *(unsigned char **)((char *)factory + 0x10);
	count = *(int *)((char *)factory + 0xc);
	if (count > 0) {
		for (i = 0; i < count; i++) {
			if (strcmp(*(char **)entry, name) == 0) {
				if (entry != 0)
					return entry;
				break;
			}
			entry += 12;
		}
	}
	node = *(void ***)((char *)factory + 0x24);
	if (node == 0)
		return 0;
	for (;;) {
		if (node[0] != 0) {
			found = search_param_entry(node[0], name);
			if (found != 0)
				return found;
		}
		node = node[1];
		if (node == 0)
			return 0;
	}
}

static char *get_param_value(void *factory, const char *name)
{
	unsigned char *entry;
	unsigned char flags;
	unsigned char count;

	entry = search_param_entry(factory, name);
	if (entry == 0)
		return 0;
	flags = entry[8];
	if ((flags & 1) != 0)
		return 0;
	count = (unsigned char)(((flags >> 1) & 0xf) + 1);
	entry[8] = (unsigned char)((flags & 0xe1) | ((count & 0xf) << 1));
	return *(char **)(entry + 4);
}

void SD_ParamFactory_SetDebugZones(uint32_t debugZones)
{
	void (*printf_cb)(const char *, ...) =
		(void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];

	if (printf_cb != 0)
		printf_cb("## SD_ParamFactory_SetDebugZones 0x%x\n", debugZones);
	sdparamfactory_zone_mask = debugZones;
}

void *SD_ParamFactory_Create_ByCmdLineArgs(int argc, char *argv[])
{
	void *factory;
	void (*printf_cb)(const char *, ...);

	factory = paramFactory_create_byCmdLineArgs(argc, argv);
	if (factory == 0)
		return 0;
	*(int32_t *)factory = 1;
	if ((sdparamfactory_zone_mask & 0x40) == 0)
		return factory;
	printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
	printf_cb("## %s (%p): %d params\n",
		  "SD_ParamFactory_Create_ByCmdLineArgs", factory,
		  *(int32_t *)((char *)factory + 0xc));
	return factory;
}

void *SD_ParamFactory_Create_ByCmdLine(const char *strCmdLine, int size)
{
	void *(*malloc_cb)(unsigned int);
	void (*free_cb)(void *);
	void (*printf_cb)(const char *, ...);
	char *cmdLine;
	char **argv;
	char *paramBuf;
	void *factory;
	int n;
	int argc;
	int arg_bytes;
	unsigned char c;
	const unsigned int break_mask = 0x2401;

	if (strCmdLine == 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2,
			  "SD_ParamFactory_Create_ByCmdLine", "strCmdLine");
		return 0;
	}
	if (size < -1) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2,
			  "SD_ParamFactory_Create_ByCmdLine", "size >= -1");
		return 0;
	}
	if (size == -1)
		size = (int)strlen(strCmdLine);

	if (size < 1) {
		n = size;
	} else {
		c = (unsigned char)strCmdLine[0];
		if (c <= 13 && ((break_mask >> c) & 1) != 0) {
			n = 0;
		} else {
			n = 0;
			for (;;) {
				n++;
				if (n == size)
					break;
				c = (unsigned char)strCmdLine[n];
				if (c <= 13 && ((break_mask >> c) & 1) != 0)
					break;
			}
		}
	}

	malloc_cb = (void *(*)(unsigned int))((uintptr_t *)g_sdlib_cb_V2_2)[0];
	cmdLine = malloc_cb((unsigned int)(n + 1));
	if (cmdLine == 0) {
		if ((sdparamfactory_zone_mask & 1) != 0) {
			printf_cb = (void (*)(const char *, ...))
				((uintptr_t *)g_sdlib_cb_V2_2)[2];
			printf_cb(STR_MALLOC_FAIL_V2_2, "cmdLine");
		}
		return 0;
	}

	memcpy(cmdLine, strCmdLine, (unsigned int)n);
	cmdLine[n] = 0;
	sd_parse_cmdline(cmdLine, 0, 0, &argc, &arg_bytes);
	if (argc == 0) {
		factory = 0;
		goto free_cmdline;
	}

	malloc_cb = (void *(*)(unsigned int))((uintptr_t *)g_sdlib_cb_V2_2)[0];
	argv = malloc_cb((unsigned int)argc * 4);
	malloc_cb = (void *(*)(unsigned int))((uintptr_t *)g_sdlib_cb_V2_2)[0];
	paramBuf = malloc_cb((unsigned int)arg_bytes);
	if (paramBuf == 0 || argv == 0) {
		if ((sdparamfactory_zone_mask & 1) != 0) {
			printf_cb = (void (*)(const char *, ...))
				((uintptr_t *)g_sdlib_cb_V2_2)[2];
			printf_cb(STR_MALLOC_FAIL_V2_2, "paramBuf");
		}
		factory = 0;
		goto free_bufs;
	}

	sd_parse_cmdline(cmdLine, argv, paramBuf, &argc, &arg_bytes);
	factory = paramFactory_create_byCmdLineArgs(argc, argv);
	if (factory == 0)
		goto free_bufs;
	*(void **)((char *)factory + 8) = paramBuf;
	if (argv != 0) {
		paramBuf = 0;
		free_cb = (void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[1];
		free_cb(argv);
		argv = 0;
	}
	goto maybe_log;

free_bufs:
	if (argv != 0) {
		factory = 0;
		free_cb = (void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[1];
		free_cb(argv);
	} else {
		factory = 0;
	}
	if (paramBuf != 0) {
		free_cb = (void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[1];
		free_cb(paramBuf);
	}

maybe_log:
	if (factory != 0) {
		*(int *)factory = 2;
		if ((sdparamfactory_zone_mask & 0x40) != 0) {
			printf_cb = (void (*)(const char *, ...))
				((uintptr_t *)g_sdlib_cb_V2_2)[2];
			printf_cb("## %s (%p): %d params\n",
				  "SD_ParamFactory_Create_ByCmdLine", factory,
				  *(int *)((char *)factory + 0xc));
		}
	}

free_cmdline:
	free_cb = (void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[1];
	free_cb(cmdLine);
	return factory;
}

int SD_ParamFactory_CfgFile_EnumSectionStart(const char *strCfg, int fileSize)
{
	void (*printf_cb)(const char *, ...);

	if (strCfg == 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2,
			  "SD_ParamFactory_CfgFile_EnumSectionStart", "strCfg");
		return 0;
	}
	if (fileSize <= 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2,
			  "SD_ParamFactory_CfgFile_EnumSectionStart",
			  "fileSize > 0");
		return 0;
	}
	*(const char **)g_iniFile = strCfg;
	*(const char **)(g_iniFile + 4) = strCfg + fileSize;
	*(const char **)(g_iniFile + 8) = strCfg;
	*(void **)g_section = 0;
	*(void **)(g_section + 4) = 0;
	if (ini_enum_section(g_iniFile, g_section) == 0) {
		*(void **)g_section = 0;
		*(void **)(g_section + 4) = 0;
		return 0;
	}
	*(void **)g_section = 0;
	*(void **)(g_section + 4) = 0;
	return 1;
}

void *SD_ParamFactory_CfgFile_EnumSection(void)
{
	if (ini_enum_section(g_iniFile, g_section) == 0)
		return 0;
	return g_section;
}

int SD_ParamFactory_Merge(void *main_factory, void *secondary_factory)
{
	void (*printf_cb)(const char *, ...);

	if (main_factory == 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2, "SD_ParamFactory_Merge",
			  "main_factory");
		return 0;
	}
	if (secondary_factory == 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2, "SD_ParamFactory_Merge",
			  "secondary_factory");
		return 0;
	}
	return add_secondary_factory(main_factory, secondary_factory);
}

void SD_ParamFactory_Destroy(void *factory)
{
	void (*printf_cb)(const char *, ...);

	if (factory == 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2, "SD_ParamFactory_Destroy",
			  "factory");
		return;
	}
	if ((sdparamfactory_zone_mask & 8) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## ++ %s (%p)\n", "SD_ParamFactory_Destroy", factory);
	}
	paramFactory_destroy(factory);
	if ((sdparamfactory_zone_mask & 8) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## -- %s (%p)\n", "SD_ParamFactory_Destroy", factory);
	}
}

char *SD_ParamFactory_GetValue(void *param_factory, const char *param_name)
{
	char *value;
	char *shown;
	char *cache;
	int len;
	void *(*malloc_cb)(unsigned int);
	void (*free_cb)(void *);
	void (*printf_cb)(const char *, ...);

	if (param_factory == 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2, "SD_ParamFactory_GetValue",
			  "param_factory");
		return 0;
	}
	if (param_name == 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2, "SD_ParamFactory_GetValue",
			  "param_name");
		return 0;
	}

	if ((sdparamfactory_zone_mask & 8) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## ++ %s (%p)\n", "SD_ParamFactory_GetValue",
			  param_factory);
	}

	value = get_param_value(param_factory, param_name);
	if ((sdparamfactory_zone_mask & 0x20) != 0) {
		shown = value;
		if (shown == 0)
			shown = "[not found]";
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## %s (%p): %s=%s\n", "SD_ParamFactory_GetValue",
			  param_factory, param_name, shown);
	}

	if (value == 0)
		goto out;

	len = (int)strlen(value) + 1;
	cache = *(char **)((char *)param_factory + 0x14);
	if (cache == 0)
		goto alloc;
	if (len > *(int *)((char *)param_factory + 0x18)) {
		free_cb = (void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[1];
		free_cb(cache);
		*(void **)((char *)param_factory + 0x14) = 0;
		*(int *)((char *)param_factory + 0x18) = 0;
		goto alloc;
	}

copy:
	if (len == 0)
		return 0;
	memcpy(*(void **)((char *)param_factory + 0x14), value,
	       (unsigned int)len);
	value = *(char **)((char *)param_factory + 0x14);

out:
	if ((sdparamfactory_zone_mask & 8) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## -- %s (%p)\n", "SD_ParamFactory_GetValue",
			  param_factory);
	}
	return value;

alloc:
	malloc_cb = (void *(*)(unsigned int))((uintptr_t *)g_sdlib_cb_V2_2)[0];
	cache = malloc_cb((unsigned int)len);
	*(char **)((char *)param_factory + 0x14) = cache;
	if (cache == 0) {
		if ((sdparamfactory_zone_mask & 1) != 0) {
			printf_cb = (void (*)(const char *, ...))
				((uintptr_t *)g_sdlib_cb_V2_2)[2];
			printf_cb(STR_MALLOC_FAIL_V2_2, "value_str_cache");
		}
		return 0;
	}
	*(int *)((char *)param_factory + 0x18) = len;
	goto copy;
}

/*
 * Uncertain: factory+0x1c is unused here (cleared by memset). factory+0x20
 * stores the third argument, which is 0 at the top level and the parent
 * factory pointer when this call is an imported section. Entry-list malloc
 * failure is not checked, matching the stock object.
 */
void *paramFactory_create_byIniFile(void *ini, char *strSectionName, int flag)
{
	void *(*malloc_cb)(unsigned int);
	void (*free_cb)(void *);
	void (*printf_cb)(const char *, ...);
	struct {
		unsigned char *start;
		unsigned char *end;
		unsigned char *name;
		int name_len;
	} section;
	unsigned char *pos;
	unsigned char *stop;
	unsigned char *end;
	unsigned char *line;
	unsigned char c;
	char *param_buf;
	char *cursor;
	char *name_copy;
	char *import_val;
	char *token;
	char *save;
	void *factory;
	void *child;
	unsigned char *entry;
	int found_section;
	int nlines;
	int nbytes;
	int len;
	int name_len;
	const char *shown;

	section.start = 0;
	section.end = 0;
	section.name = 0;
	section.name_len = 0;
	found_section = 0;

	for (;;) {
		if (ini_enum_section(ini, &section) == 0) {
			if (found_section == 0 && strSectionName == 0) {
				section.start = *(unsigned char **)ini;
				section.end = *((unsigned char **)ini + 1);
				section.name = (unsigned char *)"<none>";
				section.name_len = (int)strlen("<none>");
				break;
			}
			if ((sdparamfactory_zone_mask & 1) == 0)
				return 0;
			shown = strSectionName;
			if (shown == 0)
				shown = "<none>";
			printf_cb = (void (*)(const char *, ...))
				((uintptr_t *)g_sdlib_cb_V2_2)[2];
			printf_cb("## err: section [%s] is not found\n", shown);
			return 0;
		}
		if (strSectionName == 0) {
			if ((sdparamfactory_zone_mask & 1) != 0) {
				printf_cb = (void (*)(const char *, ...))
					((uintptr_t *)g_sdlib_cb_V2_2)[2];
				printf_cb("## err: strSection is null when cfg file has sections\n");
			}
			return 0;
		}
		found_section = 1;
		len = (int)strlen(strSectionName);
		if (len == section.name_len &&
		    strncmp((char *)section.name, strSectionName, (unsigned int)len) == 0)
			break;
	}

	pos = section.start;
	end = section.end;
	nlines = 0;
	nbytes = 0;
	while (pos < end) {
		line = pos;
		c = *pos;
		if (c != '\n' && c != '\r' && c != '#' && c != ';') {
			stop = pos + 1;
			while (stop < end) {
				c = *stop;
				if (c == '\n' || c == '\r' || c == '#' || c == ';')
					break;
				stop++;
			}
			if (stop != line) {
				nlines++;
				nbytes += (int)(stop - line);
			}
		} else {
			stop = pos;
		}
		if (stop < end) {
			if (*stop != '\n' && *stop != '\r') {
				stop++;
				while (stop < end && *stop != '\n' && *stop != '\r')
					stop++;
			}
			if (stop < end && (*stop == '\r' || *stop == '\n')) {
				do {
					stop++;
					if (stop >= end)
						break;
				} while (*stop == '\r' || *stop == '\n');
			}
		}
		pos = stop;
	}

	if (nbytes == 0) {
		if ((sdparamfactory_zone_mask & 4) != 0) {
			shown = strSectionName;
			if (shown == 0)
				shown = "<none>";
			printf_cb = (void (*)(const char *, ...))
				((uintptr_t *)g_sdlib_cb_V2_2)[2];
			printf_cb("## section [%s] is emtpy\n", shown);
		}
		return 0;
	}

	malloc_cb = (void *(*)(unsigned int))((uintptr_t *)g_sdlib_cb_V2_2)[0];
	param_buf = malloc_cb((unsigned int)(nbytes + nlines));
	if (param_buf == 0) {
		if ((sdparamfactory_zone_mask & 1) != 0) {
			printf_cb = (void (*)(const char *, ...))
				((uintptr_t *)g_sdlib_cb_V2_2)[2];
			printf_cb(STR_MALLOC_FAIL_V2_2, "paramBuf");
		}
		return 0;
	}
	memset(param_buf, 0, (unsigned int)(nbytes + nlines));

	malloc_cb = (void *(*)(unsigned int))((uintptr_t *)g_sdlib_cb_V2_2)[0];
	factory = malloc_cb(0x28);
	if (factory == 0) {
		if ((sdparamfactory_zone_mask & 1) != 0) {
			printf_cb = (void (*)(const char *, ...))
				((uintptr_t *)g_sdlib_cb_V2_2)[2];
			printf_cb(STR_MALLOC_FAIL_V2_2, "paramFactory");
		}
		goto fail_free_buf;
	}
	memset(factory, 0, 0x28);
	*(int *)factory = 3;

	name_len = section.name_len;
	malloc_cb = (void *(*)(unsigned int))((uintptr_t *)g_sdlib_cb_V2_2)[0];
	name_copy = malloc_cb((unsigned int)(name_len + 1));
	*(char **)((char *)factory + 4) = name_copy;
	if (name_copy == 0) {
		if ((sdparamfactory_zone_mask & 1) != 0) {
			printf_cb = (void (*)(const char *, ...))
				((uintptr_t *)g_sdlib_cb_V2_2)[2];
			printf_cb(STR_MALLOC_FAIL_V2_2, "section_name");
		}
		goto fail_free_buf;
	}
	memcpy(name_copy, section.name, (unsigned int)name_len);
	name_copy[name_len] = 0;

	malloc_cb = (void *(*)(unsigned int))((uintptr_t *)g_sdlib_cb_V2_2)[0];
	*(void **)((char *)factory + 0x10) =
		malloc_cb((unsigned int)(nlines + 2) * 12);
	*(int *)((char *)factory + 0xc) = 0;
	if ((sdparamfactory_zone_mask & 0x10) != 0) {
		printf_cb = (void (*)(const char *, ...))
			((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## ini param list:\n");
	}

	pos = section.start;
	end = section.end;
	cursor = param_buf;
	while (pos < end) {
		line = pos;
		c = *pos;
		if (c != '\n' && c != '\r' && c != '#' && c != ';') {
			stop = pos + 1;
			while (stop < end) {
				c = *stop;
				if (c == '\n' || c == '\r' || c == '#' || c == ';')
					break;
				stop++;
			}
		} else {
			stop = pos;
		}
		len = (int)(stop - line);
		if (len != 0) {
			memcpy(cursor, line, (unsigned int)len);
			entry = *(unsigned char **)((char *)factory + 0x10) +
				*(int *)((char *)factory + 0xc) * 12;
			if (create_entry_by_line(entry, cursor) == 0) {
				if ((sdparamfactory_zone_mask & 2) != 0) {
					printf_cb = (void (*)(const char *, ...))
						((uintptr_t *)g_sdlib_cb_V2_2)[2];
					printf_cb("## x\t%s\n", cursor);
				}
			} else {
				if ((sdparamfactory_zone_mask & 0x10) != 0) {
					printf_cb = (void (*)(const char *, ...))
						((uintptr_t *)g_sdlib_cb_V2_2)[2];
					printf_cb("##\t%s=%s\n", *(char **)entry,
						  *((char **)entry + 1));
				}
				if (search_param_entry(factory, *(char **)entry) != 0 &&
				    (sdparamfactory_zone_mask & 2) != 0) {
					printf_cb = (void (*)(const char *, ...))
						((uintptr_t *)g_sdlib_cb_V2_2)[2];
					printf_cb("## param %s already defined\n",
						  *(char **)entry, section.name);
				}
				*(int *)((char *)factory + 0xc) =
					*(int *)((char *)factory + 0xc) + 1;
			}
			cursor += len + 1;
		}
		if (stop < end) {
			if (*stop != '\r' && *stop != '\n') {
				stop++;
				while (stop < end && *stop != '\n' && *stop != '\r')
					stop++;
			}
			if (stop < end && (*stop == '\n' || *stop == '\r')) {
				do {
					stop++;
					if (stop >= end)
						break;
				} while (*stop == '\r' || *stop == '\n');
			}
		}
		pos = stop;
	}

	*(char **)((char *)factory + 8) = param_buf;
	*(int *)((char *)factory + 0x20) = flag;
	if ((sdparamfactory_zone_mask & 0x40) != 0) {
		shown = strSectionName;
		if (shown == 0)
			shown = "<none>";
		printf_cb = (void (*)(const char *, ...))
			((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## %s (%p): section [%s], %d params\n",
			  "paramFactory_create_byIniFile", factory, shown,
			  *(int *)((char *)factory + 0xc));
	}

	import_val = SD_ParamFactory_GetValue(factory, ".importSection");
	if (import_val == 0)
		return factory;
	if (flag != 0) {
		if ((sdparamfactory_zone_mask & 2) != 0) {
			printf_cb = (void (*)(const char *, ...))
				((uintptr_t *)g_sdlib_cb_V2_2)[2];
			printf_cb("## not support nested import in section %s\n",
				  *(char **)((char *)factory + 4));
		}
		return factory;
	}

	token = strtok_r(import_val, " ,\t", &save);
	while (token != 0) {
		child = paramFactory_create_byIniFile(ini, token, (int)factory);
		if (child != 0)
			add_secondary_factory(factory, child);
		token = strtok_r(0, " ,\t", &save);
	}
	return factory;

fail_free_buf:
	free_cb = (void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[1];
	free_cb(param_buf);
	if (factory != 0) {
		name_copy = *(char **)((char *)factory + 4);
		if (name_copy != 0) {
			free_cb = (void (*)(void *))((uintptr_t *)g_sdlib_cb_V2_2)[1];
			free_cb(name_copy);
		}
		paramFactory_destroy(factory);
	}
	return 0;
}

void *SD_ParamFactory_Create_ByCfgFile(const char *strCfg, int fileSize,
				       char *strSectionName)
{
	void (*printf_cb)(const char *, ...);
	struct {
		const char *start;
		const char *end;
		const char *cur;
	} ini;

	if (strCfg == 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2,
			  "SD_ParamFactory_Create_ByCfgFile", "strCfg");
		return 0;
	}
	if (fileSize <= 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2,
			  "SD_ParamFactory_Create_ByCfgFile", "fileSize > 0");
		return 0;
	}
	ini.start = strCfg;
	ini.end = strCfg + fileSize;
	ini.cur = strCfg;
	return paramFactory_create_byIniFile(&ini, strSectionName, 0);
}

const char *SD_ParamFactory_GetValueAsynchronous(void *param_factory,
						 const char *param_name)
{
	const char *value;
	const char *shown;
	void (*printf_cb)(const char *, ...);

	if (param_factory == 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2,
			  "SD_ParamFactory_GetValueAsynchronous",
			  "param_factory");
		return 0;
	}
	if (param_name == 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2,
			  "SD_ParamFactory_GetValueAsynchronous",
			  "param_name");
		return 0;
	}

	if ((sdparamfactory_zone_mask & 8) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## ++ %s (%p)\n",
			  "SD_ParamFactory_GetValueAsynchronous",
			  param_factory);
	}

	value = get_param_value(param_factory, param_name);
	if ((sdparamfactory_zone_mask & 0x20) != 0) {
		shown = value;
		if (shown == 0)
			shown = "[not found]";
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## %s (%p): %s=%s\n",
			  "SD_ParamFactory_GetValueAsynchronous",
			  param_factory, param_name, shown);
	}

	if ((sdparamfactory_zone_mask & 8) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## -- %s (%p)\n",
			  "SD_ParamFactory_GetValueAsynchronous",
			  param_factory);
	}
	return value;
}

int SD_ParamFactory_MaskParam(void *factory, const char *name)
{
	unsigned char *entry;
	unsigned char flags;
	unsigned char count;
	int result;
	void (*printf_cb)(const char *, ...);

	if (factory == 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2, "SD_ParamFactory_MaskParam",
			  "param_factory");
		return 0;
	}
	if (name == 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2, "SD_ParamFactory_MaskParam",
			  "param_name");
		return 0;
	}

	if ((sdparamfactory_zone_mask & 8) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## ++ %s (%p)\n", "SD_ParamFactory_MaskParam", factory);
	}

	entry = search_param_entry(factory, name);
	if (entry == 0) {
		result = 0;
		if ((sdparamfactory_zone_mask & 0x100) != 0) {
			printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
			printf_cb("## %s (%p): param \"%s\" not found\n",
				  "SD_ParamFactory_MaskParam", factory, name);
		}
	} else {
		if ((sdparamfactory_zone_mask & 0x100) != 0) {
			printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
			printf_cb("## %s (%p): mask param \"%s\"\n",
				  "SD_ParamFactory_MaskParam", factory, name);
		}
		flags = (unsigned char)(entry[8] | 1);
		count = (unsigned char)(((flags >> 1) & 0xf) + 1);
		entry[8] = (unsigned char)((flags & 0xe1) | ((count & 0xf) << 1));
		result = 1;
	}

	if ((sdparamfactory_zone_mask & 8) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## -- %s (%p)\n", "SD_ParamFactory_MaskParam", factory);
	}
	return result;
}

int SD_ParamFactory_UnmaskParam(void *factory, const char *name)
{
	unsigned char *entry;
	unsigned char flags;
	unsigned char count;
	int result;
	void (*printf_cb)(const char *, ...);

	if (factory == 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2, "SD_ParamFactory_UnmaskParam",
			  "param_factory");
		return 0;
	}
	if (name == 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2, "SD_ParamFactory_UnmaskParam",
			  "param_name");
		return 0;
	}

	if ((sdparamfactory_zone_mask & 8) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## ++ %s (%p)\n", "SD_ParamFactory_UnmaskParam", factory);
	}

	entry = search_param_entry(factory, name);
	if (entry == 0) {
		result = 0;
		if ((sdparamfactory_zone_mask & 0x100) != 0) {
			printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
			printf_cb("## %s (%p): %s not found\n",
				  "SD_ParamFactory_UnmaskParam", factory, name);
		}
	} else {
		if ((sdparamfactory_zone_mask & 0x100) != 0) {
			printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
			printf_cb("## %s (%p): unmask %s\n",
				  "SD_ParamFactory_UnmaskParam", factory, name);
		}
		flags = (unsigned char)(entry[8] & 0xfe);
		count = (unsigned char)(((flags >> 1) & 0xf) + 1);
		entry[8] = (unsigned char)((flags & 0xe1) | ((count & 0xf) << 1));
		result = 1;
	}

	if ((sdparamfactory_zone_mask & 8) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## -- %s (%p)\n", "SD_ParamFactory_UnmaskParam", factory);
	}
	return result;
}

void SD_ParamFactory_Enum_Reset(void *param_factory)
{
	void (*printf_cb)(const char *, ...);

	if (param_factory == 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2, "SD_ParamFactory_Enum_Reset",
			  "param_factory");
		return;
	}
	if ((sdparamfactory_zone_mask & 8) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## ++ %s (%p)\n", "SD_ParamFactory_Enum_Reset",
			  param_factory);
	}
	*(uint32_t *)((char *)param_factory + 0x1c) = 0;
	if ((sdparamfactory_zone_mask & 8) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## -- %s (%p)\n", "SD_ParamFactory_Enum_Reset",
			  param_factory);
	}
}

char *SD_ParamFactory_EnumRefCountLessThan(void *factory, int max_count)
{
	char *fac = factory;
	unsigned char *entries;
	unsigned char *entry;
	int count;
	int cursor;
	int i;
	int refcnt;
	char *name;
	void (*printf_cb)(const char *, ...);

	if (factory == 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2,
			  "SD_ParamFactory_EnumRefCountLessThan", "param_factory");
		return 0;
	}
	if (max_count <= 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb(STR_API_CHECK_FAIL_V2_2,
			  "SD_ParamFactory_EnumRefCountLessThan", "max_count > 0");
		return 0;
	}

	if ((sdparamfactory_zone_mask & 8) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## ++ %s (%p)\n", "SD_ParamFactory_EnumRefCountLessThan",
			  factory);
	}

	entries = *(unsigned char **)(fac + 0x10);
	cursor = *(int *)(fac + 0x1c);
	count = *(int *)(fac + 0xc);
	name = 0;
	if (cursor < count) {
		entry = entries + cursor * 12;
		name = *(char **)entry;
		if (name != 0) {
			refcnt = ((int)((unsigned int)entry[8] << 27)) >> 28;
			if (max_count <= refcnt) {
				i = cursor;
				for (;;) {
					i++;
					if (i >= count) {
						name = 0;
						break;
					}
					entry = entries + i * 12;
					name = *(char **)entry;
					if (name == 0)
						break;
					refcnt = ((int)((unsigned int)entry[8] << 27)) >> 28;
					if (max_count > refcnt)
						break;
				}
			}
			if (name != 0)
				*(int *)(fac + 0x1c) = cursor + 1;
		}
	}

	if ((sdparamfactory_zone_mask & 8) != 0) {
		printf_cb = (void (*)(const char *, ...))((uintptr_t *)g_sdlib_cb_V2_2)[2];
		printf_cb("## -- %s (%p)\n", "SD_ParamFactory_EnumRefCountLessThan",
			  factory);
	}
	return name;
}

/* hidden in the stock object */
__asm__(".hidden paramFactory_create_byIniFile");
__asm__(".hidden sdparamfactory_zone_mask");
