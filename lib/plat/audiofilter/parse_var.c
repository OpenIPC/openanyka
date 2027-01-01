// SPDX-License-Identifier: MIT
/* libakaudiofilter/parse_var.c: reconstructed from the machine code of Anyka's AK3918AV130
 * libakaudiofilter, which is published without its source.
 */
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <math.h>

struct S_NAME_MAP {
	const char *name;
	int32_t val;
};

const char *print_map_names(const struct S_NAME_MAP *map, const char *delimit);
int32_t name_to_int(const struct S_NAME_MAP *map, const char *name);
const char *int_to_name(const struct S_NAME_MAP *map, int32_t value);
int str_to_int(const char *str);
double str_to_float(const char *str);
int str_to_pcm(char *str);

static char name_cache[256];

/* SDK parse_var.o: data, in the stock object's order */
static char name_cache[256];

const char *print_map_names(const struct S_NAME_MAP *map, const char *delimit)
{
	size_t delimit_len;
	size_t offset;
	int i;

	delimit_len = strlen(delimit);
	if (map->name != 0) {
		offset = 0;
		i = 0;
		for (;;) {
			sprintf(name_cache + offset, "%s", map[i].name);
			offset += strlen(map[i].name);
			i++;
			if (map[i].name == 0)
				break;
			if (i > 0) {
				sprintf(name_cache + offset, "%s", delimit);
				offset += delimit_len;
			}
		}
	}
	return name_cache;
}

int32_t name_to_int(const struct S_NAME_MAP *map, const char *name)
{
	const char *entry;
	size_t n;
	unsigned char next;

	if (name == 0)
		return 0;
	entry = map->name;
	while (entry != 0) {
		n = strlen(entry);
		if (strncmp(entry, name, n) == 0) {
			next = (unsigned char)name[n];
			if (next != '_' && next != '-' &&
			    (unsigned int)((next & ~0x20) - 'A') > 25 &&
			    (unsigned int)(next - '0') > 9)
				return map->val;
		}
		map++;
		entry = map->name;
	}
	return (int32_t)strtol(name, 0, 0);
}

const char *int_to_name(const struct S_NAME_MAP *map, int32_t value)
{
	while (map->name != 0) {
		if (map->val == value)
			return map->name;
		map++;
	}
	return 0;
}

int str_to_int(const char *str)
{
	if (str == 0)
		return 0;
	return (int)strtol(str, 0, 0);
}

double str_to_float(const char *str)
{
	if (str == 0)
		return 0.0;
	return atof(str);
}

int str_to_pcm(char *str)
{
	char *space;
	int pcm;

	if (str == 0)
		return 0;
	space = strstr(str, " ");
	if (space != 0)
		*space = '\0';
	if (strstr(str, "dB") != 0) {
		pcm = (int)(powf(10.0f, (float)atof(str) / 20.0f) * 32768.0f);
	} else if (strstr(str, "FS") != 0) {
		pcm = (int)(atof(str) * 32768.0);
	} else {
		pcm = (int)strtol(str, 0, 0);
	}
	if (space != 0)
		*space = ' ';
	return pcm;
}

