// SPDX-License-Identifier: MIT
/* libplat_dbg/dbg_json.c: reconstructed from the machine code of Anyka's AK3918AV130
 * libplat_dbg, which is published without its source.
 */
#include <stdlib.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <limits.h>
#include <stdio.h>
#include <float.h>
#include <math.h>
#include <ctype.h>
#include <stdbool.h>

/* uClibc's isnan() and isinf() call these functions for a double; musl has no
 * such symbols and tests the bits inline. */
#define __isnan(x) isnan(x)
#define __isinf(x) isinf(x)
/*
 * cJSON node layout as the binary uses it: next at +0x0, prev at +0x4.
 * The parent's child pointer is at +0x8.
 */
#define NODE_NEXT(n)     (*(void **)((char *)(n) + 0x0))
#define NODE_PREV(n)     (*(void **)((char *)(n) + 0x4))
#define PARENT_CHILD(p)  (*(void **)((char *)(p) + 0x8))

/* musl has no __ctype_tolower. The SDK's uClibc table equals tolower() for 0..255. */
typedef struct internal_hooks
{
    void *(*allocate)(size_t size);
    void (*deallocate)(void *pointer);
    void *(*reallocate)(void *pointer, size_t size);
} internal_hooks;
typedef struct
{
    const unsigned char *content;
    size_t length;
    size_t offset;
    size_t depth;
    internal_hooks hooks;
} parse_buffer;
typedef struct
{
    unsigned char *buffer;
    size_t length;
    size_t offset;
    size_t depth;
    int noalloc;
    int format;
    internal_hooks hooks;
} printbuffer;
typedef struct cJSON
{
    struct cJSON *next;
    struct cJSON *prev;
    struct cJSON *child;
    int type;
    char *valuestring;
    int valueint;
    double valuedouble;
    char *string;
} cJSON;

static int parse_hex4(const char *s);
static parse_buffer *buffer_skip_whitespace(parse_buffer *buffer);
static void update_offset(void *desc);
static unsigned char *ensure(printbuffer *p, size_t needed);
static int print_string_ptr(const unsigned char *input, printbuffer *output_buffer);
static int parse_string(cJSON *item, parse_buffer *input_buffer);
static void *cJSON_New_Item(void *(*malloc_fn)(size_t size));
static int print_value(const cJSON *item, printbuffer *output_buffer);
static int compare_strings(const unsigned char *s1, const unsigned char *s2);
static void *get_object_item(const void *object, const char *name);
static unsigned char *print(const void *item, int format);
static unsigned char *cJSON_strdup(const unsigned char *string);
static int add_item_to_object(void *parent_object, const char *string, void *item_object, int constant_key);
static cJSON *sort_list(cJSON *list);
char *ak_cJSON_Version(void);
void ak_cJSON_Delete(void *object);
static int parse_value(cJSON *item, parse_buffer *input_buffer);
void *ak_cJSON_ParseWithLengthOpts(const char *value, size_t buffer_length, const char **return_parse_end, int require_null_terminated);
void *ak_cJSON_ParseWithOpts(const char *value, const char **return_parse_end, int require_null_terminated);
void *ak_cJSON_Parse(const char *value);
void *ak_cJSON_ParseWithLength(const char *value, size_t buffer_length);
char *ak_cJSON_Print(const void *item);
char *ak_cJSON_PrintUnformatted(const void *item);
void *ak_cJSON_GetObjectItem(const void *object, const char *string);
int ak_cJSON_HasObjectItem(const void *object, const char *string);
int ak_cJSON_AddItemToObject(void *object, const char *string, void *item);
int ak_cJSON_AddItemToObjectCS(void *object, const char *string, void *item);
void *ak_cJSON_AddNullToObject(void *object, const char *name);
void *ak_cJSON_AddTrueToObject(void *object, const char *name);
void *ak_cJSON_AddFalseToObject(void *object, const char *name);
void *ak_cJSON_AddBoolToObject(void *object, const char *name, int boolean);
void *ak_cJSON_DetachItemViaPointer(void *parent, void *item);
void *ak_cJSON_DetachItemFromObject(void *object, const char *string);
void ak_cJSON_DeleteItemFromObject(void *object, const char *string);
int ak_cJSON_ReplaceItemViaPointer(void *parent_object, void *item_object, void *replacement_object);
int ak_cJSON_ReplaceItemInObject(void *object, const char *string, void *newitem);
void *ak_cJSON_CreateNull(void);
void *ak_cJSON_CreateTrue(void);
void *ak_cJSON_CreateFalse(void);
void *ak_cJSON_CreateBool(int boolean);
void *ak_cJSON_CreateNumber(double num);
void *ak_cJSON_AddNumberToObject(void *object, const char *name, double number);
void *ak_cJSON_CreateString(const char *string);
void *ak_cJSON_AddStringToObject(void *object, const char *name, const char *string);
void *ak_cJSON_CreateRaw(const char *raw);
void *ak_cJSON_CreateArray(void);
void *ak_cJSON_CreateObject(void);
bool ak_cJSON_IsInvalid(const void *item);
bool ak_cJSON_IsFalse(const void *item);
bool ak_cJSON_IsTrue(const void *item);
bool ak_cJSON_IsBool(const void *item);
bool ak_cJSON_IsNull(const void *item);
bool ak_cJSON_IsNumber(const void *item);
bool ak_cJSON_IsString(const void *item);
bool ak_cJSON_IsArray(const void *item);
bool ak_cJSON_IsObject(const void *item);
bool ak_cJSON_IsRaw(const void *item);
void *ak_cJSON_malloc(size_t size);
void ak_cJSON_free(void *object);
void ak_cJSONUtils_SortObject(cJSON *object);

static unsigned char *ensure(printbuffer *p, size_t needed);
static int parse_hex4(const char *s);
static void update_offset(void *desc);
static int print_string_ptr(const unsigned char *input, printbuffer *output_buffer);
static internal_hooks global_hooks;
static int print_value(const cJSON *item, printbuffer *output_buffer);
static unsigned char *cJSON_strdup(const unsigned char *string);
static int compare_strings(const unsigned char *s1, const unsigned char *s2);
static char version_5698[15];
static parse_buffer *buffer_skip_whitespace(parse_buffer *buffer);
static int parse_string(cJSON *item, parse_buffer *input_buffer);
static void *cJSON_New_Item(void *(*malloc_fn)(size_t size));
extern void ak_cJSON_Delete(void *object);
static int parse_value(cJSON *item, parse_buffer *input_buffer);
extern void *ak_cJSON_ParseWithLengthOpts(const char *value, size_t buffer_length,
                                          const char **return_parse_end,
                                          int require_null_terminated);
extern void *ak_cJSON_ParseWithOpts(const char *value, const char **return_parse_end,
                                    int require_null_terminated);
static unsigned char *print(const void *item, int format);
static void *get_object_item(const void *object, const char *name);
static int add_item_to_object(void *object, const char *string, void *item, int constant_key);
extern void *ak_cJSON_DetachItemViaPointer(void *parent, void *item);
extern void *ak_cJSON_DetachItemFromObject(void *object, const char *string);
extern void ak_cJSON_Delete(void *item);
extern int ak_cJSON_ReplaceItemViaPointer(void *parent_object,
                                          void *item_object,
                                          void *replacement_object);
extern void *ak_cJSON_CreateNumber(double num);
extern void *ak_cJSON_CreateString(const char *string);
static cJSON *sort_list(cJSON *list);

/* SDK dbg_json.o .data+0x0 (12 bytes, three relocations) */
static internal_hooks global_hooks = { malloc, free, realloc };
/* SDK dbg_json.o .bss+0x0, static buffer of ak_cJSON_Version() */
static char version_5698[15];

/* Parses exactly four hex digits starting at s. Returns 0 at the first
 * character that is not a hex digit. */
static int parse_hex4(const char *s)
{
	const unsigned char *p = (const unsigned char *)s;
	const unsigned char *end = (const unsigned char *)s + 3;
	int acc = 0;

	for (;;) {
		int c = *p;

		if (c >= '0' && c <= '9')
			acc += c - '0';
		else if (c >= 'A' && c <= 'F')
			acc += c - 55;
		else if (c >= 'a' && c <= 'f')
			acc += c - 87;
		else
			return 0;

		if (p == end)
			return acc;
		acc <<= 4;
		p++;
	}
}

static parse_buffer *buffer_skip_whitespace(parse_buffer *buffer)
{
    if (buffer == NULL || buffer->content == NULL)
        return NULL;

    if (buffer->offset >= buffer->length)
        return buffer;

    while (buffer->offset < buffer->length &&
           buffer->content[buffer->offset] <= 32)
        buffer->offset++;

    /* step back onto the last byte if only whitespace remained */
    if (buffer->offset == buffer->length)
        buffer->offset--;

    return buffer;
}

/*
 * Buffer descriptor as used here: char *buf at +0x0 and a 32-bit fill
 * offset at +0x8. Only these two fields are touched.
 */
static void update_offset(void *desc)
{
	char *buf;
	uint32_t off;
	uint32_t len;

	if (desc == NULL)
		return;
	buf = *(char **)desc;
	if (buf == NULL)
		return;
	off = *(uint32_t *)((char *)desc + 0x8);
	len = strlen(buf + off);
	*(uint32_t *)((char *)desc + 0x8) = off + len;
}

/*
 * Makes room for needed more bytes (plus a terminator) in the print buffer and
 * returns the current write position, or NULL. A failed (re)allocation frees
 * the buffer.
 */
static unsigned char *ensure(printbuffer *p, size_t needed)
{
    unsigned char *newbuffer;
    size_t newsize;

    if (p == NULL || p->buffer == NULL)
        return NULL;

    if (p->length > 0 && p->offset >= p->length)
        return NULL;

    if (needed > INT_MAX)
        return NULL;

    needed += p->offset + 1;
    if (needed <= p->length)
        return p->buffer + p->offset;

    if (p->noalloc)
        return NULL;

    if (needed > INT_MAX / 2) {
        if (needed > INT_MAX)
            return NULL;
        newsize = INT_MAX;
    } else {
        newsize = needed * 2;
    }

    if (p->hooks.reallocate != NULL) {
        newbuffer = p->hooks.reallocate(p->buffer, newsize);
        if (newbuffer == NULL) {
            p->hooks.deallocate(p->buffer);
            p->length = 0;
            p->buffer = NULL;
            return NULL;
        }
    } else {
        newbuffer = p->hooks.allocate(newsize);
        if (newbuffer == NULL) {
            p->hooks.deallocate(p->buffer);
            p->length = 0;
            p->buffer = NULL;
            return NULL;
        }
        memcpy(newbuffer, p->buffer, p->offset + 1);
        p->hooks.deallocate(p->buffer);
    }

    p->length = newsize;
    p->buffer = newbuffer;

    return newbuffer + p->offset;
}

/*
 * Writes input to the print buffer as a quoted JSON string, escaping quotes,
 * backslashes and control characters. A NULL input is written as "".
 * Returns 1 on success, 0 on failure. The buffer offset is not advanced.
 */
static int print_string_ptr(const unsigned char *input, printbuffer *output_buffer)
{
    const unsigned char *input_pointer;
    unsigned char *output;
    unsigned char *output_pointer;
    size_t output_length;
    size_t escape_characters = 0; /* extra bytes needed for escaping */

    if (output_buffer == NULL)
        return 0;

    if (input == NULL) {
        output = ensure(output_buffer, sizeof("\"\""));
        if (output == NULL)
            return 0;
        strcpy((char *)output, "\"\"");
        return 1;
    }

    for (input_pointer = input; *input_pointer != '\0'; input_pointer++) {
        switch (*input_pointer) {
        case '\"':
        case '\\':
        case '\b':
        case '\f':
        case '\n':
        case '\r':
        case '\t':
            /* one character escape sequence */
            escape_characters++;
            break;
        default:
            /* \uXXXX */
            if (*input_pointer < 32)
                escape_characters += 5;
            break;
        }
    }
    output_length = (size_t)(input_pointer - input) + escape_characters;

    output = ensure(output_buffer, output_length + sizeof("\"\""));
    if (output == NULL)
        return 0;

    if (escape_characters == 0) {
        output[0] = '\"';
        memcpy(output + 1, input, output_length);
        output[output_length + 1] = '\"';
        output[output_length + 2] = '\0';
        return 1;
    }

    output[0] = '\"';
    output_pointer = output + 1;
    for (input_pointer = input; *input_pointer != '\0';
         input_pointer++, output_pointer++) {
        if (*input_pointer > 31 && *input_pointer != '\"' &&
            *input_pointer != '\\') {
            *output_pointer = *input_pointer;
            continue;
        }

        *output_pointer++ = '\\';
        switch (*input_pointer) {
        case '\\':
            *output_pointer = '\\';
            break;
        case '\"':
            *output_pointer = '\"';
            break;
        case '\b':
            *output_pointer = 'b';
            break;
        case '\f':
            *output_pointer = 'f';
            break;
        case '\n':
            *output_pointer = 'n';
            break;
        case '\r':
            *output_pointer = 'r';
            break;
        case '\t':
            *output_pointer = 't';
            break;
        default:
            sprintf((char *)output_pointer, "u%04x", *input_pointer);
            output_pointer += 4;
            break;
        }
    }
    output[output_length + 1] = '\"';
    output[output_length + 2] = '\0';

    return 1;
}

/*
 * Unescapes the quoted string at the buffer's offset into a new allocation,
 * converting \uXXXX (and surrogate pairs) to UTF-8. Returns 1 on success.
 *
 * stock: parse_string.isra.0, which receives &item->type and
 * &item->valuestring in place of item; utf16_literal_to_utf8 is inlined.
 */
static int parse_string(cJSON *item, parse_buffer *input_buffer)
{
    const unsigned char *input_pointer =
        input_buffer->content + input_buffer->offset + 1;
    const unsigned char *input_end =
        input_buffer->content + input_buffer->offset + 1;
    unsigned char *output_pointer;
    unsigned char *output = NULL;
    size_t skipped_bytes = 0;

    if (input_buffer->content[input_buffer->offset] != '\"')
        goto fail;

    /* find the closing quote */
    while ((size_t)(input_end - input_buffer->content) < input_buffer->length &&
           *input_end != '\"') {
        if (*input_end == '\\') {
            if ((size_t)(input_end + 1 - input_buffer->content) >=
                input_buffer->length)
                goto fail;
            skipped_bytes++;
            input_end++;
        }
        input_end++;
    }
    if ((size_t)(input_end - input_buffer->content) >= input_buffer->length ||
        *input_end != '\"')
        goto fail;

    output = input_buffer->hooks.allocate(
        (size_t)(input_end - (input_buffer->content + input_buffer->offset)) -
        skipped_bytes + 1);
    if (output == NULL)
        goto fail;

    output_pointer = output;
    while (input_pointer < input_end) {
        unsigned char sequence_length = 2;

        if (*input_pointer != '\\') {
            *output_pointer++ = *input_pointer++;
            continue;
        }

        if (input_end - input_pointer < 1)
            goto fail;

        switch (input_pointer[1]) {
        case 'b':
            *output_pointer++ = '\b';
            break;
        case 'f':
            *output_pointer++ = '\f';
            break;
        case 'n':
            *output_pointer++ = '\n';
            break;
        case 'r':
            *output_pointer++ = '\r';
            break;
        case 't':
            *output_pointer++ = '\t';
            break;
        case '\"':
        case '\\':
        case '/':
            *output_pointer++ = input_pointer[1];
            break;
        case 'u': {
            unsigned int first_code;
            unsigned long codepoint;
            unsigned char utf8_length;
            unsigned char utf8_position;
            unsigned char first_byte_mark = 0;

            if (input_end - input_pointer < 6)
                goto fail;
            first_code = parse_hex4((const char *)(input_pointer + 2));
            /* a low surrogate cannot come first */
            if (first_code >= 0xdc00 && first_code <= 0xdfff)
                goto fail;

            if (first_code >= 0xd800 && first_code <= 0xdbff) {
                const unsigned char *second = input_pointer + 6;
                unsigned int second_code;

                sequence_length = 12;
                if (input_end - second < 6)
                    goto fail;
                if (second[0] != '\\' || second[1] != 'u')
                    goto fail;
                second_code = parse_hex4((const char *)(second + 2));
                if (second_code < 0xdc00 || second_code > 0xdfff)
                    goto fail;
                codepoint = 0x10000 + (((first_code & 0x3ff) << 10) |
                                       (second_code & 0x3ff));
            } else {
                sequence_length = 6;
                codepoint = first_code;
            }

            if (codepoint < 0x80) {
                utf8_length = 1;
            } else if (codepoint < 0x800) {
                utf8_length = 2;
                first_byte_mark = 0xc0;
            } else if (codepoint < 0x10000) {
                utf8_length = 3;
                first_byte_mark = 0xe0;
            } else if (codepoint <= 0x10ffff) {
                utf8_length = 4;
                first_byte_mark = 0xf0;
            } else {
                goto fail;
            }

            for (utf8_position = utf8_length - 1; utf8_position > 0;
                 utf8_position--) {
                output_pointer[utf8_position] = (codepoint | 0x80) & 0xbf;
                codepoint >>= 6;
            }
            if (utf8_length > 1)
                output_pointer[0] = (codepoint | first_byte_mark) & 0xff;
            else
                output_pointer[0] = codepoint & 0x7f;
            output_pointer += utf8_length;
            break;
        }
        default:
            goto fail;
        }
        input_pointer += sequence_length;
    }

    *output_pointer = '\0';
    item->type = 0x10; /* cJSON_String */
    item->valuestring = (char *)output;
    input_buffer->offset = (size_t)(input_end - input_buffer->content) + 1;
    return 1;

fail:
    if (output != NULL)
        input_buffer->hooks.deallocate(output);
    if (input_pointer != NULL)
        input_buffer->offset =
            (size_t)(input_pointer - input_buffer->content);
    return 0;
}

/* stock: cJSON_New_Item.isra.1, malloc hook passed directly in r0; 0x28 = sizeof(cJSON) */
static void *cJSON_New_Item(void *(*malloc_fn)(size_t size))
{
    void *item = malloc_fn(40);

    if (item != NULL)
        memset(item, 0, 40);
    return item;
}

/*
 * Renders one item as JSON text at the current write position of the print
 * buffer. Returns 1 on success, 0 on failure. As in stock, the buffer offset
 * is not always advanced past the text; callers use update_offset().
 *
 * stock: print_value.part.4. The number, array and object printers are inlined
 * in it. The compiler split the item == NULL test off into the caller, so item
 * must not be NULL here.
 */
static int print_value(const cJSON *item, printbuffer *output_buffer)
{
    unsigned char *output;

    switch (item->type & 0xff) {
    case 0x04: /* null */
        output = ensure(output_buffer, sizeof("null"));
        if (output == NULL)
            return 0;
        strcpy((char *)output, "null");
        return 1;

    case 0x01: /* false */
        output = ensure(output_buffer, sizeof("false"));
        if (output == NULL)
            return 0;
        strcpy((char *)output, "false");
        return 1;

    case 0x02: /* true */
        output = ensure(output_buffer, sizeof("true"));
        if (output == NULL)
            return 0;
        strcpy((char *)output, "true");
        return 1;

    case 0x08: { /* number */
        double number = item->valuedouble;
        unsigned char number_buffer[26] = {0};
        double test = 0.0;
        int length;
        size_t i;

        if (output_buffer == NULL)
            return 0;

        if (__isnan(number) || __isinf(number)) {
            length = sprintf((char *)number_buffer, "null");
        } else if (number == (double)item->valueint) {
            length = sprintf((char *)number_buffer, "%d", item->valueint);
        } else {
            int exact = 0;

            /* 15 digits when they read back as the same value, else 17 */
            length = sprintf((char *)number_buffer, "%1.15g", number);
            if (sscanf((char *)number_buffer, "%lg", &test) == 1) {
                double abs_test = fabs(test);
                double max_value = fabs(number);

                if (abs_test > max_value)
                    max_value = abs_test;
                exact = fabs(test - number) <= max_value * DBL_EPSILON;
            }
            if (!exact)
                length = sprintf((char *)number_buffer, "%1.17g", number);
        }

        /* one unsigned compare in stock: also rejects a negative length */
        if ((unsigned int)length > sizeof(number_buffer) - 1)
            return 0;

        output = ensure(output_buffer, (size_t)length + 1);
        if (output == NULL)
            return 0;
        for (i = 0; i < (size_t)length; i++)
            output[i] = number_buffer[i];
        output[i] = '\0';
        output_buffer->offset += (size_t)length;
        return 1;
    }

    case 0x80: { /* raw */
        size_t raw_length;

        if (item->valuestring == NULL)
            return 0;
        raw_length = strlen(item->valuestring) + 1;
        output = ensure(output_buffer, raw_length);
        if (output == NULL)
            return 0;
        memcpy(output, item->valuestring, raw_length);
        return 1;
    }

    case 0x10: /* string */
        return print_string_ptr((const unsigned char *)item->valuestring,
                                output_buffer);

    case 0x20: { /* array */
        const cJSON *element = item->child;

        if (output_buffer == NULL)
            return 0;

        output = ensure(output_buffer, 1);
        if (output == NULL)
            return 0;
        *output = '[';
        output_buffer->offset++;
        output_buffer->depth++;

        while (element != NULL) {
            if (!print_value(element, output_buffer))
                return 0;
            update_offset(output_buffer);
            if (element->next != NULL) {
                size_t length = output_buffer->format ? 2 : 1;

                output = ensure(output_buffer, length + 1);
                if (output == NULL)
                    return 0;
                *output++ = ',';
                if (output_buffer->format)
                    *output++ = ' ';
                *output = '\0';
                output_buffer->offset += length;
            }
            element = element->next;
        }

        output = ensure(output_buffer, 2);
        if (output == NULL)
            return 0;
        *output++ = ']';
        *output = '\0';
        output_buffer->depth--;
        return 1;
    }

    case 0x40: { /* object */
        const cJSON *member = item->child;
        size_t length;
        size_t i;

        if (output_buffer == NULL)
            return 0;

        length = output_buffer->format ? 2 : 1;
        output = ensure(output_buffer, length + 1);
        if (output == NULL)
            return 0;
        *output++ = '{';
        output_buffer->depth++;
        if (output_buffer->format)
            *output++ = '\n';
        output_buffer->offset += length;

        while (member != NULL) {
            if (output_buffer->format) {
                output = ensure(output_buffer, output_buffer->depth);
                if (output == NULL)
                    return 0;
                for (i = 0; i < output_buffer->depth; i++)
                    *output++ = '\t';
                output_buffer->offset += output_buffer->depth;
            }

            /* key */
            if (!print_string_ptr((const unsigned char *)member->string,
                                  output_buffer))
                return 0;
            update_offset(output_buffer);

            length = output_buffer->format ? 2 : 1;
            output = ensure(output_buffer, length);
            if (output == NULL)
                return 0;
            *output++ = ':';
            if (output_buffer->format)
                *output++ = '\t';
            output_buffer->offset += length;

            /* value */
            if (!print_value(member, output_buffer))
                return 0;
            update_offset(output_buffer);

            /* separator */
            length = (size_t)(output_buffer->format ? 1 : 0) +
                     (size_t)(member->next != NULL ? 1 : 0);
            output = ensure(output_buffer, length + 1);
            if (output == NULL)
                return 0;
            if (member->next != NULL)
                *output++ = ',';
            if (output_buffer->format)
                *output++ = '\n';
            *output = '\0';
            output_buffer->offset += length;

            member = member->next;
        }

        output = ensure(output_buffer,
                        output_buffer->format ? output_buffer->depth + 1 : 2);
        if (output == NULL)
            return 0;
        if (output_buffer->format) {
            for (i = 0; i < output_buffer->depth - 1; i++)
                *output++ = '\t';
        }
        *output++ = '}';
        *output = '\0';
        output_buffer->depth--;
        return 1;
    }

    default:
        return 0;
    }
}

/* Case-insensitive string compare. Returns the difference of the first
 * pair of lowercased characters that differ, or 0. */
static int compare_strings(const unsigned char *s1, const unsigned char *s2)
{
	int t1 = tolower(*s1);
	int t2 = tolower(*s2);

	if (t1 == t2) {
		if (*s1 == 0)
			return 0;
		for (;;) {
			s1++;
			s2++;
			t1 = tolower(*s1);
			t2 = tolower(*s2);
			if (t1 != t2)
				break;
			if (*s1 == 0)
				return 0;
		}
	}
	return t1 - t2;
}

/*
 * Returns the first child of object whose name matches, ignoring case.
 * stock: get_object_item.constprop.15 (case_sensitive folded to false, the
 * case-insensitive compare inlined).
 */
static void *get_object_item(const void *object, const char *name)
{
    cJSON *current;

    if (object == NULL || name == NULL)
        return NULL;

    for (current = ((const cJSON *)object)->child; current != NULL; current = current->next) {
        const unsigned char *wanted = (const unsigned char *)name;
        const unsigned char *have = (const unsigned char *)current->string;

        if (have == NULL)
            continue;
        if (wanted == have)
            return current;

        while (tolower(*have) == tolower(*wanted)) {
            if (*wanted == '\0')
                return current;
            wanted++;
            have++;
        }
    }

    return NULL;
}

/*
 * Renders item as JSON text, indented when format is nonzero. Returns an
 * allocated string trimmed to its length, or NULL on failure.
 *
 * stock: print.constprop.16, the hooks argument folded to &global_hooks
 */
static unsigned char *print(const void *item, int format)
{
    printbuffer buffer;
    unsigned char *printed;
    size_t size;

    memset(&buffer, 0, sizeof(buffer));

    buffer.buffer = global_hooks.allocate(256);
    buffer.length = 256;
    buffer.format = format;
    buffer.hooks = global_hooks;
    if (buffer.buffer == NULL)
        return NULL;

    /* stock: the NULL test is split off print_value (.part.4) */
    if (item == NULL || !print_value(item, &buffer))
        goto fail;

    /* stock: update_offset() inlined */
    if (buffer.buffer != NULL)
        buffer.offset += strlen((const char *)buffer.buffer + buffer.offset);

    if (global_hooks.reallocate != NULL) {
        printed = global_hooks.reallocate(buffer.buffer, buffer.offset + 1);
        if (printed == NULL)
            goto fail;
        return printed;
    }

    printed = global_hooks.allocate(buffer.offset + 1);
    if (printed == NULL)
        goto fail;

    size = buffer.offset + 1;
    if (size >= buffer.length)
        size = buffer.length;
    memcpy(printed, buffer.buffer, size);
    printed[buffer.offset] = '\0';
    global_hooks.deallocate(buffer.buffer);
    return printed;

fail:
    /* print_value clears the pointer if growing the buffer failed */
    if (buffer.buffer != NULL)
        global_hooks.deallocate(buffer.buffer);
    return NULL;
}

/* stock: cJSON_strdup.isra.2.constprop.17, global_hooks folded in */
static unsigned char *cJSON_strdup(const unsigned char *string)
{
    size_t length;
    unsigned char *copy;

    if (string == NULL)
        return NULL;

    length = strlen((const char *)string) + 1;
    copy = global_hooks.allocate(length);
    if (copy == NULL)
        return NULL;

    memcpy(copy, string, length);
    return copy;
}

/*
 * Names item and appends it to object's children. A constant key is stored
 * as is, any other key is copied. Returns 1 on success, 0 on a bad argument
 * or a failed copy.
 * stock: add_item_to_object.constprop.14 (hooks folded to &global_hooks,
 * add_item_to_array inlined).
 */
static int add_item_to_object(void *parent_object, const char *string,
                       void *item_object, int constant_key)
{
    cJSON *object = parent_object;
    cJSON *item = item_object;
    char *new_key;
    int new_type;
    cJSON *child;

    if (object == NULL || string == NULL || item == NULL || object == item)
        return 0;

    /* 0x200 = cJSON_StringIsConst */
    if (constant_key) {
        new_key = (char *)string;
        new_type = item->type | 0x200;
    } else {
        new_key = (char *)cJSON_strdup((const unsigned char *)string);
        if (new_key == NULL)
            return 0;
        new_type = item->type & ~0x200;
    }

    if (!(item->type & 0x200) && item->string != NULL)
        global_hooks.deallocate(item->string);

    item->string = new_key;
    item->type = new_type;

    child = object->child;
    if (child == NULL) {
        /* a sole child's prev points to itself */
        object->child = item;
        item->prev = item;
        item->next = NULL;
    } else if (child->prev != NULL) {
        /* the head's prev tracks the tail */
        child->prev->next = item;
        item->prev = child->prev;
        child->prev = item;
    }
    /* stock also returns 1 when the head has no prev and nothing is linked */
    return 1;
}

/*
 * Merge sort of a sibling list by name, ignoring case. Returns the new head.
 * stock: sort_list.constprop.11 (case_sensitive folded to false). The NULL and
 * same-pointer tests of compare_strings are inlined at both calls; either one
 * counts as "not smaller".
 *
 * The new head's prev is not set to the tail, as in stock.
 */
static cJSON *sort_list(cJSON *list)
{
    cJSON *first = list;
    cJSON *second;
    cJSON *current_item;
    cJSON *smaller;
    cJSON *result = NULL;
    cJSON *result_tail = NULL;

    if (list == NULL || list->next == NULL)
        return list;

    /* nothing to do if the list is already strictly ascending */
    current_item = list;
    while (current_item->next != NULL) {
        const char *name = current_item->string;
        const char *next_name = current_item->next->string;

        if (name == NULL || next_name == NULL || name == next_name ||
            compare_strings((const unsigned char *)name,
                            (const unsigned char *)next_name) >= 0)
            break;
        current_item = current_item->next;
    }
    if (current_item->next == NULL)
        return list;

    /* current_item advances twice as fast, leaving second at the middle */
    second = list;
    current_item = list;
    while (current_item != NULL) {
        second = second->next;
        current_item = current_item->next;
        if (current_item != NULL)
            current_item = current_item->next;
    }
    if (second != NULL && second->prev != NULL) {
        second->prev->next = NULL;
        second->prev = NULL;
    }

    first = sort_list(first);
    second = sort_list(second);

    while (first != NULL && second != NULL) {
        if (first->string != NULL && second->string != NULL &&
            first->string != second->string &&
            compare_strings((const unsigned char *)first->string,
                            (const unsigned char *)second->string) < 0)
            smaller = first;
        else
            smaller = second;

        if (result == NULL) {
            result = smaller;
        } else {
            result_tail->next = smaller;
            smaller->prev = result_tail;
        }
        result_tail = smaller;

        if (first == smaller)
            first = first->next;
        else
            second = second->next;
    }

    if (first != NULL) {
        if (result == NULL)
            return first;
        result_tail->next = first;
        first->prev = result_tail;
    }
    if (second != NULL) {
        if (result == NULL)
            return second;
        result_tail->next = second;
        second->prev = result_tail;
    }
    return result;
}

char *ak_cJSON_Version(void)
{
    sprintf(version_5698, "%i.%i.%i", 1, 7, 15);
    return version_5698;
}

void ak_cJSON_Delete(void *object)
{
    cJSON *item = object;
    cJSON *next;

    while (item != NULL) {
        next = item->next;
        /* 0x100 = cJSON_IsReference */
        if (!(item->type & 0x100) && item->child != NULL)
            ak_cJSON_Delete(item->child);
        if (!(item->type & 0x100) && item->valuestring != NULL)
            global_hooks.deallocate(item->valuestring);
        /* 0x200 = cJSON_StringIsConst */
        if (!(item->type & 0x200) && item->string != NULL)
            global_hooks.deallocate(item->string);
        global_hooks.deallocate(item);
        item = next;
    }
}

/*
 * Parses the JSON value at the buffer's offset into item and moves the offset
 * past it. Returns 1 on success, 0 on failure.
 *
 * stock: parse_number, parse_array and parse_object are inlined here. As in
 * stock, a failure inside an array or object does not lower depth again.
 */
static int parse_value(cJSON *item, parse_buffer *input_buffer)
{
    cJSON *head = NULL;
    cJSON *current_item = NULL;
    cJSON *new_item;
    unsigned char first;

    if (input_buffer == NULL || input_buffer->content == NULL)
        return 0;

    if (input_buffer->offset + 4 <= input_buffer->length &&
        strncmp((const char *)input_buffer->content + input_buffer->offset,
                "null", 4) == 0) {
        item->type = 4; /* cJSON_NULL */
        input_buffer->offset += 4;
        return 1;
    }
    if (input_buffer->offset + 5 <= input_buffer->length &&
        strncmp((const char *)input_buffer->content + input_buffer->offset,
                "false", 5) == 0) {
        item->type = 1; /* cJSON_False */
        input_buffer->offset += 5;
        return 1;
    }
    if (input_buffer->offset + 4 <= input_buffer->length &&
        strncmp((const char *)input_buffer->content + input_buffer->offset,
                "true", 4) == 0) {
        item->type = 2; /* cJSON_True */
        item->valueint = 1;
        input_buffer->offset += 4;
        return 1;
    }

    if (input_buffer->offset >= input_buffer->length)
        return 0;
    first = input_buffer->content[input_buffer->offset];

    if (first == '\"')
        return parse_string(item, input_buffer);

    if (first == '-' || (first >= '0' && first <= '9')) {
        char number_c_string[64];
        char *after_end = NULL;
        double number;
        size_t i;

        /* strtod needs a terminated copy; at most 63 characters are used */
        for (i = 0; i < sizeof(number_c_string) - 1 &&
                    input_buffer->offset + i < input_buffer->length;
             i++) {
            unsigned char c = input_buffer->content[input_buffer->offset + i];

            /* stock stores '.' through a separate case, as the decimal point */
            if (!((c >= '0' && c <= '9') || c == '+' || c == '-' ||
                  c == 'e' || c == 'E' || c == '.'))
                break;
            number_c_string[i] = c;
        }
        number_c_string[i] = '\0';

        number = strtod(number_c_string, &after_end);
        if (after_end == number_c_string)
            return 0;

        item->valuedouble = number;
        /* saturate valueint */
        if (number >= INT_MAX)
            item->valueint = INT_MAX;
        else if (number <= (double)INT_MIN)
            item->valueint = INT_MIN;
        else
            item->valueint = (int)number;

        item->type = 8; /* cJSON_Number */
        input_buffer->offset += (size_t)(after_end - number_c_string);
        return 1;
    }

    if (first == '[') {
        /* 1000 = CJSON_NESTING_LIMIT */
        if (input_buffer->depth >= 1000)
            return 0;
        input_buffer->depth++;

        /* stock tests for '[' again here */
        input_buffer->offset++;
        buffer_skip_whitespace(input_buffer);
        if (input_buffer->offset >= input_buffer->length) {
            input_buffer->offset--;
            return 0;
        }

        if (input_buffer->content[input_buffer->offset] != ']') {
            /* step back so that the loop can skip a comma every time */
            input_buffer->offset--;
            do {
                new_item = cJSON_New_Item(input_buffer->hooks.allocate);
                if (new_item == NULL)
                    goto fail;

                if (head == NULL) {
                    head = new_item;
                } else {
                    current_item->next = new_item;
                    new_item->prev = current_item;
                }
                current_item = new_item;

                input_buffer->offset++;
                buffer_skip_whitespace(input_buffer);
                if (!parse_value(current_item, input_buffer))
                    goto fail;
                buffer_skip_whitespace(input_buffer);
            } while (input_buffer->offset < input_buffer->length &&
                     input_buffer->content[input_buffer->offset] == ',');

            if (input_buffer->offset >= input_buffer->length ||
                input_buffer->content[input_buffer->offset] != ']')
                goto fail;
        }

        input_buffer->depth--;
        /* the head's prev tracks the tail */
        if (head != NULL)
            head->prev = current_item;
        item->type = 0x20; /* cJSON_Array */
        item->child = head;
        input_buffer->offset++;
        return 1;
    }

    if (first == '{') {
        if (input_buffer->depth >= 1000)
            return 0;
        input_buffer->depth++;

        /* stock tests for '{' again here */
        input_buffer->offset++;
        buffer_skip_whitespace(input_buffer);
        if (input_buffer->offset >= input_buffer->length) {
            input_buffer->offset--;
            return 0;
        }

        if (input_buffer->content[input_buffer->offset] != '}') {
            input_buffer->offset--;
            do {
                new_item = cJSON_New_Item(input_buffer->hooks.allocate);
                if (new_item == NULL)
                    goto fail;

                if (head == NULL) {
                    head = new_item;
                } else {
                    current_item->next = new_item;
                    new_item->prev = current_item;
                }
                current_item = new_item;

                input_buffer->offset++;
                buffer_skip_whitespace(input_buffer);
                if (!parse_string(current_item, input_buffer))
                    goto fail;
                buffer_skip_whitespace(input_buffer);

                /* the string just parsed is the member's name */
                current_item->string = current_item->valuestring;
                current_item->valuestring = NULL;

                if (input_buffer->offset >= input_buffer->length ||
                    input_buffer->content[input_buffer->offset] != ':')
                    goto fail;

                input_buffer->offset++;
                buffer_skip_whitespace(input_buffer);
                if (!parse_value(current_item, input_buffer))
                    goto fail;
                buffer_skip_whitespace(input_buffer);
            } while (input_buffer->offset < input_buffer->length &&
                     input_buffer->content[input_buffer->offset] == ',');

            if (input_buffer->offset >= input_buffer->length ||
                input_buffer->content[input_buffer->offset] != '}')
                goto fail;
        }

        input_buffer->depth--;
        if (head != NULL)
            head->prev = current_item;
        item->type = 0x40; /* cJSON_Object */
        item->child = head;
        input_buffer->offset++;
        return 1;
    }

    return 0;

fail:
    if (head != NULL)
        ak_cJSON_Delete(head);
    return 0;
}

/*
 * Parses at most buffer_length bytes of value and returns the root item, or
 * NULL on failure. With require_null_terminated set, only whitespace and then
 * a NUL inside the buffer may follow the value.
 *
 * If return_parse_end is not NULL it receives the end of the parsed text, or
 * the position of the error on failure. It is not written if value is NULL.
 */
void *ak_cJSON_ParseWithLengthOpts(const char *value, size_t buffer_length,
                                   const char **return_parse_end,
                                   int require_null_terminated)
{
    parse_buffer buffer = { 0 };
    cJSON *item = NULL;
    size_t position;

    if (value == NULL || buffer_length == 0)
        goto fail;

    buffer.content = (const unsigned char *)value;
    buffer.length = buffer_length;
    buffer.offset = 0;
    buffer.hooks = global_hooks;

    item = cJSON_New_Item(global_hooks.allocate);
    if (item == NULL)
        goto fail;

    /*
     * Skip a UTF-8 byte order mark. stock: helper inlined, with NULL content
     * and nonzero offset tests that cannot be true here.
     */
    if (buffer.length > 4 &&
        strncmp((const char *)buffer.content, "\xEF\xBB\xBF", 3) == 0)
        buffer.offset = 3;

    if (!parse_value(item, buffer_skip_whitespace(&buffer)))
        goto fail;

    if (require_null_terminated) {
        buffer_skip_whitespace(&buffer);
        if (buffer.offset >= buffer.length ||
            buffer.content[buffer.offset] != '\0')
            goto fail;
    }

    if (return_parse_end != NULL)
        *return_parse_end = (const char *)buffer.content + buffer.offset;
    return item;

fail:
    if (item != NULL)
        ak_cJSON_Delete(item);

    if (value != NULL) {
        if (buffer.offset < buffer.length)
            position = buffer.offset;
        else if (buffer.length > 0)
            position = buffer.length - 1;
        else
            position = 0;

        if (return_parse_end != NULL)
            *return_parse_end = value + position;
    }
    return NULL;
}

/*
 * Parses the terminated string value. Returns the root item, or NULL on
 * failure. A NULL value returns before return_parse_end is written.
 */
void *ak_cJSON_ParseWithOpts(const char *value, const char **return_parse_end,
                             int require_null_terminated)
{
    if (value == NULL)
        return NULL;

    /* the length includes the terminator */
    return ak_cJSON_ParseWithLengthOpts(value, strlen(value) + 1,
                                        return_parse_end,
                                        require_null_terminated);
}

/* Parses the terminated string value. Returns the root item, or NULL on failure. */
void *ak_cJSON_Parse(const char *value)
{
    return ak_cJSON_ParseWithOpts(value, NULL, 0);
}

/* Parses at most buffer_length bytes of value; no terminating NUL is required. */
void *ak_cJSON_ParseWithLength(const char *value, size_t buffer_length)
{
    return ak_cJSON_ParseWithLengthOpts(value, buffer_length, NULL, 0);
}

/* Returns item as formatted JSON text in an allocated string, NULL on failure. */
char *ak_cJSON_Print(const void *item)
{
    return (char *)print(item, 1);
}

/*
 * Renders item as JSON text without whitespace. Returns an allocated string,
 * or NULL on failure.
 */
char *ak_cJSON_PrintUnformatted(const void *item)
{
    return (char *)print(item, 0);
}

void *ak_cJSON_GetObjectItem(const void *object, const char *string)
{
    return get_object_item(object, string);
}

/* Returns 1 when object has a member called string, otherwise 0. */
int ak_cJSON_HasObjectItem(const void *object, const char *string)
{
    return get_object_item(object, string) != NULL;
}

/*
 * Appends item to object under a copy of string. Returns 1 on success, 0 on a
 * bad argument or a failed copy.
 */
int ak_cJSON_AddItemToObject(void *object, const char *string, void *item)
{
    return add_item_to_object(object, string, item, 0);
}

/*
 * Adds item to object under string without copying the key, so string must
 * outlive item. Returns 1 on success, otherwise 0.
 */
int ak_cJSON_AddItemToObjectCS(void *object, const char *string, void *item)
{
    return add_item_to_object(object, string, item, 1);
}

/*
 * Adds a null item to object under a copy of name. Returns the new item, or
 * NULL when it cannot be created or added.
 */
void *ak_cJSON_AddNullToObject(void *object, const char *name)
{
    /* ak_cJSON_CreateNull() inlined */
    cJSON *null_item = cJSON_New_Item(global_hooks.allocate);

    if (null_item != NULL)
        null_item->type = 4; /* cJSON_NULL */

    /* a NULL item is rejected by add_item_to_object() */
    if (add_item_to_object(object, name, null_item, 0))
        return null_item;

    ak_cJSON_Delete(null_item);
    return NULL;
}

/*
 * Adds a true item to object under a copy of name. Returns the new item, or
 * NULL when it cannot be created or added.
 */
void *ak_cJSON_AddTrueToObject(void *object, const char *name)
{
    /* ak_cJSON_CreateTrue() inlined */
    cJSON *true_item = cJSON_New_Item(global_hooks.allocate);

    if (true_item != NULL)
        true_item->type = 2; /* cJSON_True */

    /* a NULL item is rejected by add_item_to_object() */
    if (add_item_to_object(object, name, true_item, 0))
        return true_item;

    ak_cJSON_Delete(true_item);
    return NULL;
}

/*
 * Adds a false item to object under a copy of name. Returns the new item, or
 * NULL when it cannot be created or added.
 * stock: ak_cJSON_CreateFalse() inlined.
 */
void *ak_cJSON_AddFalseToObject(void *object, const char *name)
{
    cJSON *false_item = cJSON_New_Item(global_hooks.allocate);

    if (false_item != NULL)
        false_item->type = 1; /* cJSON_False */

    if (add_item_to_object(object, name, false_item, 0))
        return false_item;

    ak_cJSON_Delete(false_item);
    return NULL;
}

/*
 * Adds a true or false item to object under a copy of name. Returns the new
 * item, or NULL when it cannot be created or added.
 * stock: ak_cJSON_CreateBool() inlined.
 */
void *ak_cJSON_AddBoolToObject(void *object, const char *name, int boolean)
{
    cJSON *bool_item = cJSON_New_Item(global_hooks.allocate);

    if (bool_item != NULL)
        bool_item->type = boolean ? 2 : 1; /* cJSON_True : cJSON_False */

    if (add_item_to_object(object, name, bool_item, 0))
        return bool_item;

    ak_cJSON_Delete(bool_item);
    return NULL;
}

/*
 * Unlinks item from the sibling list of parent. Head and tail cases are
 * handled as in stock. Stock does not check prev for NULL in the non-head
 * case; this keeps that behaviour.
 */
void *ak_cJSON_DetachItemViaPointer(void *parent, void *item)
{
	void *head;
	void *next;
	void *prev;

	if (item == NULL || parent == NULL)
		return NULL;

	head = PARENT_CHILD(parent);
	if (item == head) {
		next = NODE_NEXT(item);
		if (next != NULL)
			NODE_PREV(next) = NODE_PREV(item);
		PARENT_CHILD(parent) = next;
	} else {
		next = NODE_NEXT(item);
		prev = NODE_PREV(item);
		NODE_NEXT(prev) = next;
		if (next != NULL)
			NODE_PREV(next) = prev;
		else
			NODE_PREV(head) = prev;
	}
	NODE_PREV(item) = NULL;
	NODE_NEXT(item) = NULL;
	return item;
}

void *ak_cJSON_DetachItemFromObject(void *object, const char *string)
{
    return ak_cJSON_DetachItemViaPointer(object,
                                         get_object_item(object, string));
}

void ak_cJSON_DeleteItemFromObject(void *object, const char *string)
{
    ak_cJSON_Delete(ak_cJSON_DetachItemFromObject(object, string));
}

/*
 * Puts replacement in item's place among parent's children and deletes item.
 * Returns 1 on success, 0 if an argument is NULL.
 */
int ak_cJSON_ReplaceItemViaPointer(void *parent_object, void *item_object,
                                   void *replacement_object)
{
    cJSON *parent = parent_object;
    cJSON *item = item_object;
    cJSON *replacement = replacement_object;
    cJSON *child;

    if (parent == NULL || item == NULL || replacement == NULL)
        return 0;

    if (replacement == item)
        return 1;

    replacement->next = item->next;
    replacement->prev = item->prev;
    child = parent->child;

    if (replacement->next != NULL)
        replacement->next->prev = replacement;

    if (item == child) {
        /* a sole child's prev points to itself */
        if (item->prev == item)
            replacement->prev = replacement;
        parent->child = replacement;
    } else {
        if (replacement->prev != NULL)
            replacement->prev->next = replacement;
        /* replacing the last child: the head's prev tracks the tail */
        if (replacement->next == NULL)
            child->prev = replacement;
    }

    item->next = NULL;
    item->prev = NULL;
    ak_cJSON_Delete(item);

    return 1;
}

/*
 * Renames newitem to a copy of string and puts it in place of object's member
 * of that name, ignoring case. Returns 1 on success, 0 on a bad argument, a
 * failed copy or when there is no such member. newitem keeps its new name in
 * the last case.
 */
int ak_cJSON_ReplaceItemInObject(void *object, const char *string,
                                 void *newitem)
{
    cJSON *replacement = newitem;

    if (string == NULL || replacement == NULL)
        return 0;

    /* 0x200 = cJSON_StringIsConst */
    if (!(replacement->type & 0x200) && replacement->string != NULL)
        global_hooks.deallocate(replacement->string);

    replacement->string = (char *)cJSON_strdup((const unsigned char *)string);
    if (replacement->string == NULL)
        return 0;
    replacement->type &= ~0x200;

    return ak_cJSON_ReplaceItemViaPointer(object,
                                          get_object_item(object, string),
                                          replacement);
}

/* Returns the new item, or NULL when the allocation fails. */
void *ak_cJSON_CreateNull(void)
{
    cJSON *item = cJSON_New_Item(global_hooks.allocate);

    if (item != NULL)
        item->type = 4; /* cJSON_NULL */
    return item;
}

/* Returns the new item, or NULL when the allocation fails. */
void *ak_cJSON_CreateTrue(void)
{
    cJSON *item = cJSON_New_Item(global_hooks.allocate);

    if (item != NULL)
        item->type = 2; /* cJSON_True */
    return item;
}

void *ak_cJSON_CreateFalse(void)
{
    void *item = cJSON_New_Item(global_hooks.allocate);

    if (item)
        *(int *)((char *)item + 0xc) = 1; /* type: cJSON_False */
    return item;
}

/* Returns the new item, or NULL when the allocation fails. */
void *ak_cJSON_CreateBool(int boolean)
{
    cJSON *item = cJSON_New_Item(global_hooks.allocate);

    if (item != NULL)
        item->type = boolean ? 2 : 1; /* cJSON_True : cJSON_False */
    return item;
}

/*
 * Returns a number item, or NULL when the allocation fails. valueint is num
 * saturated to the int range.
 */
void *ak_cJSON_CreateNumber(double num)
{
    cJSON *item = cJSON_New_Item(global_hooks.allocate);

    if (item != NULL) {
        item->type = 8; /* cJSON_Number */
        item->valuedouble = num;
        if (num >= INT_MAX)
            item->valueint = INT_MAX;
        else if (num <= (double)INT_MIN)
            item->valueint = INT_MIN;
        else
            item->valueint = (int)num;
    }
    return item;
}

/*
 * Adds a number item to object under a copy of name. Returns the new item, or
 * NULL when it cannot be created or added.
 */
void *ak_cJSON_AddNumberToObject(void *object, const char *name, double number)
{
    void *number_item = ak_cJSON_CreateNumber(number);

    if (add_item_to_object(object, name, number_item, 0))
        return number_item;

    ak_cJSON_Delete(number_item);
    return NULL;
}

/*
 * Returns a string item holding a copy of string, or NULL when an allocation
 * fails or string is NULL.
 */
void *ak_cJSON_CreateString(const char *string)
{
    cJSON *item = cJSON_New_Item(global_hooks.allocate);

    if (item != NULL) {
        item->type = 0x10; /* cJSON_String */
        item->valuestring = (char *)cJSON_strdup((const unsigned char *)string);
        if (item->valuestring == NULL) {
            ak_cJSON_Delete(item);
            return NULL;
        }
    }
    return item;
}

/*
 * Adds a string item to object under a copy of name. Returns the new item, or
 * NULL when it cannot be created or added.
 */
void *ak_cJSON_AddStringToObject(void *object, const char *name, const char *string)
{
    void *string_item = ak_cJSON_CreateString(string);

    if (add_item_to_object(object, name, string_item, 0))
        return string_item;

    ak_cJSON_Delete(string_item);
    return NULL;
}

/*
 * Returns a raw JSON item holding a copy of raw, or NULL when an allocation
 * fails or raw is NULL.
 */
void *ak_cJSON_CreateRaw(const char *raw)
{
    cJSON *item = cJSON_New_Item(global_hooks.allocate);

    if (item != NULL) {
        item->type = 0x80; /* cJSON_Raw */
        item->valuestring = (char *)cJSON_strdup((const unsigned char *)raw);
        if (item->valuestring == NULL) {
            ak_cJSON_Delete(item);
            return NULL;
        }
    }
    return item;
}

void *ak_cJSON_CreateArray(void)
{
    void *item = cJSON_New_Item(global_hooks.allocate);

    if (item)
        *(int *)((char *)item + 0xc) = 0x20; /* type: cJSON_Array */
    return item;
}

/* Returns the new item, or NULL when the allocation fails. */
void *ak_cJSON_CreateObject(void)
{
    cJSON *item = cJSON_New_Item(global_hooks.allocate);

    if (item != NULL)
        item->type = 0x40; /* cJSON_Object */
    return item;
}

bool ak_cJSON_IsInvalid(const void *item)
{
    if (!item)
        return false;
    return *((const unsigned char *)item + 0xc) == 0;
}

bool ak_cJSON_IsFalse(const void *item)
{
    if (!item)
        return false;
    return *((const unsigned char *)item + 0xc) == 1;
}

/*
 * Type test on a cJSON item: NULL gives false, otherwise the type byte at
 * item+0x0c (ldrb) is compared with 0x02.
 */
bool ak_cJSON_IsTrue(const void *item)
{
	bool result = false;

	if (item != NULL)
		result = *((const unsigned char *)item + 0xc) == 0x02;
	return result;
}

bool ak_cJSON_IsBool(const void *item)
{
    if (!item)
        return false;
    return (*(const uint32_t *)((const char *)item + 0xc) & 3) != 0;
}

/*
 * Type test on a cJSON item: NULL gives false, otherwise the type byte at
 * item+0x0c (ldrb) is compared with 0x04.
 */
bool ak_cJSON_IsNull(const void *item)
{
	bool result = false;

	if (item != NULL)
		result = *((const unsigned char *)item + 0xc) == 0x04;
	return result;
}

/*
 * Type test on a cJSON item: NULL gives false, otherwise the type byte at
 * item+0x0c (ldrb) is compared with 0x08.
 */
bool ak_cJSON_IsNumber(const void *item)
{
	bool result = false;

	if (item != NULL)
		result = *((const unsigned char *)item + 0xc) == 0x08;
	return result;
}

/*
 * Type test on a cJSON item: NULL gives false, otherwise the type byte at
 * item+0x0c (ldrb) is compared with 0x10.
 */
bool ak_cJSON_IsString(const void *item)
{
	bool result = false;

	if (item != NULL)
		result = *((const unsigned char *)item + 0xc) == 0x10;
	return result;
}

/*
 * Type test on a cJSON item: NULL gives false, otherwise the type byte at
 * item+0x0c (ldrb) is compared with 0x20.
 */
bool ak_cJSON_IsArray(const void *item)
{
	bool result = false;

	if (item != NULL)
		result = *((const unsigned char *)item + 0xc) == 0x20;
	return result;
}

/*
 * Type test on a cJSON item: NULL gives false, otherwise the type byte at
 * item+0x0c (ldrb) is compared with 0x40.
 */
bool ak_cJSON_IsObject(const void *item)
{
	bool result = false;

	if (item != NULL)
		result = *((const unsigned char *)item + 0xc) == 0x40;
	return result;
}

/*
 * Type test on a cJSON item: NULL gives false, otherwise the type byte at
 * item+0x0c (ldrb) is compared with 0x80.
 */
bool ak_cJSON_IsRaw(const void *item)
{
	bool result = false;

	if (item != NULL)
		result = *((const unsigned char *)item + 0xc) == 0x80;
	return result;
}

void *ak_cJSON_malloc(size_t size)
{
    return global_hooks.allocate(size);
}

void ak_cJSON_free(void *object)
{
    global_hooks.deallocate(object);
}

/* Sorts the members of object by name. */
void ak_cJSONUtils_SortObject(cJSON *object)
{
    if (object == NULL)
        return;

    object->child = sort_list(object->child);
}

