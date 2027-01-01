// SPDX-License-Identifier: MIT
/* libplat_dbg/dbg_inner.c: reconstructed from the machine code of Anyka's AK3918AV130
 * libplat_dbg, which is published without its source.
 */
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include <stddef.h>
#include <stdint.h>
#include <ctype.h>
#include <sys/types.h>
#include <ak_common.h>
#include <ak_dbg.h>

static void *dbg_file_data(unsigned int module_id, int type, char *path, int *len, char read_data);
static void *dbg_get_json(unsigned int module_id, int type, char *path);
static int rtrim(char *s);
static void *ltrim(char *s);
static ssize_t dbg_write_file(const char *path, const void *buf, size_t len);
int dbg_add_str(unsigned int module_id, int type, const char *key, const char *value);
int dbg_info(enum module_id module_id_param, enum dbg_type dbg_type_param, char *str);
int dbg_add_num(unsigned int module_id, int type, const char *key, double value);
int dbg_add_obj(unsigned int module_id, int type, const char *key, const char *value);
int dbg_drop(unsigned int module_id, int type, const char *key);
int dbg_read(unsigned int module_id, int type, int is_json, char *buf, int size);

extern const char *ak_get_module_name(unsigned int module_id);
static void *dbg_file_data(unsigned int module_id, int type, char *path,
                           int *len, char read_data);
extern void *ak_cJSON_CreateObject(void);
extern void *ak_cJSON_Parse(const char *value);
static void *dbg_get_json(unsigned int module_id, int type, char *path);
static ssize_t dbg_write_file(const char *path, const void *buf, size_t len);
extern int ak_cJSON_HasObjectItem(const void *object, const char *string);
extern void *ak_cJSON_CreateString(const char *string);
extern int ak_cJSON_ReplaceItemInObject(void *object, const char *string,
                                        void *newitem);
extern void *ak_cJSON_AddStringToObject(void *object, const char *name,
                                        const char *string);
extern char *ak_cJSON_Print(const void *item);
extern void ak_cJSON_Delete(void *item);
static int rtrim(char *s);
static void *ltrim(char *s);
extern int dbg_add_str(unsigned int module_id, int type, const char *key,
                       const char *value);
extern void *ak_cJSON_CreateNumber(double num);
extern void *ak_cJSON_AddNumberToObject(void *object, const char *name,
                                        double number);
extern int ak_cJSON_AddItemToObject(void *object, const char *string,
                                    void *item);
extern void ak_cJSON_DeleteItemFromObject(void *object, const char *string);
static void *dbg_file_data(unsigned int module_id, int type, char *path,
                           int *len, char create);
extern void ak_cJSONUtils_SortObject(void *object);

/*
 * Locates the module's "param" (type 0) or "stat" file under /var/platform,
 * then /tmp/platform, and stores its path in path (1024 bytes).
 *
 * If the file does not exist, the module directory is created and NULL is
 * returned; the next base directory is tried only if that fails. Otherwise,
 * when read_data is set, the whole file is returned in a calloc'd,
 * NUL-terminated buffer and its size is stored in *len.
 */
static void *dbg_file_data(unsigned int module_id, int type, char *path, int *len,
                    char read_data)
{
    const char *base_dirs[2] = { "/var/platform", "/tmp/platform" };
    char dir_path[1024];
    struct stat path_stat;
    int i;

    memset(dir_path, 0, sizeof(dir_path));
    memset(&path_stat, 0, sizeof(path_stat));
    *len = 0;

    for (i = 0; i < 2; i++) {
        snprintf(path, 1024, "%s/%s/%s", base_dirs[i],
                 ak_get_module_name(module_id), type ? "stat" : "param");

        if (stat(path, &path_stat) != 0 && errno == ENOENT) {
            char partial[1024];
            char *p, *last;
            size_t length;
            int count;

            snprintf(dir_path, 1024, "%s/%s/", base_dirs[i],
                     ak_get_module_name(module_id));
            memset(partial, 0, sizeof(partial));
            length = strlen(dir_path);
            if (length >= sizeof(partial))
                continue;
            memcpy(partial, dir_path, length);
            count = strlen(partial);
            if (count <= 1)
                return NULL;

            /* create each missing component up to every later '/' */
            p = partial;
            last = partial + count - 1;
            do {
                p++;
                if (*p != '/')
                    continue;
                *p = '\0';
                if (access(partial, F_OK) != 0 && mkdir(partial, 0777) != 0)
                    goto next_dir;
                *p = '/';
            } while (p != last);
            return NULL;
        } else {
            struct stat file_stat;
            char *data;
            ssize_t got;
            int size;
            int fd;

            if (!read_data)
                return NULL;

            memset(&file_stat, 0, sizeof(file_stat));
            if (stat(path, &file_stat) < 0 || file_stat.st_size == 0) {
                *len = 0;
                return NULL;
            }
            fd = open(path, O_RDONLY);
            if (fd <= 0)
                return NULL;

            size = file_stat.st_size;
            *len = size;
            /* vendor bug: the calloc result is not checked */
            data = calloc(1, size + 1);
            got = read(fd, data, size);
            close(fd);
            if (got != size) {
                free(data);
                return NULL;
            }
            return data;
        }
next_dir:
        ;
    }

    return NULL;
}

/*
 * Loads the module's debug file and parses it as JSON; path receives the
 * file's path (1024 bytes). An empty object is returned when the file is
 * missing, empty or not valid JSON.
 */
static void *dbg_get_json(unsigned int module_id, int type, char *path)
{
    int len = 0;
    void *json = NULL;
    char *data;

    data = dbg_file_data(module_id, type, path, &len, 1);
    /*
     * vendor bug: only len is tested. dbg_file_data leaves len set when it
     * returns NULL after a short or failed read, so NULL can reach the parser.
     */
    if (len != 0)
        json = ak_cJSON_Parse(data);
    if (json == NULL)
        json = ak_cJSON_CreateObject();
    if (data != NULL)
        free(data);
    return json;
}

/* Strips trailing blanks in place. Stock always returns 0. */
static int rtrim(char *s)
{
	unsigned int i;

	i = (unsigned int)strlen(s) - 1;
	/* Carry out of s + i: an empty string wraps the index, stock returns 0. */
	if ((uintptr_t)s + i < (uintptr_t)s)
		return 0;
	if (!isspace((unsigned char)s[i]))
		return 0;
	do {
		s[i] = 0;
		if (i == 0)
			return 0;
		i--;
	} while (isspace((unsigned char)s[i]));
	return 0;
}

/*
 * Strips leading blanks in place: memmove(s, first_non_blank, strlen(s) + 1 - skip).
 * The stock tail call returns memmove's result, so this does too.
 */
static void *ltrim(char *s)
{
	unsigned int skip = 0;
	unsigned char *p = (unsigned char *)s;

	if (*s != 0 && isspace((unsigned char)*s)) {
		do {
			p++;
			skip = (unsigned int)(p - (unsigned char *)s);
			if (*p == 0)
				break;
		} while (isspace(*p));
	}
	return memmove(s, p, strlen(s) + 1 - skip);
}

/*
 * Creates or truncates path with mode 0666 and writes len bytes from buf.
 * Stock treats a descriptor of 0 as a failed open (test is "< 1").
 */
static ssize_t dbg_write_file(const char *path, const void *buf, size_t len)
{
	int fd;
	ssize_t ret;

	fd = open(path, O_WRONLY | O_CREAT | O_TRUNC, 0666);
	if (fd <= 0)
		return 0;
	ret = write(fd, buf, len);
	close(fd);
	return ret;
}

/*
 * Sets key to the string value in the module's JSON debug file and rewrites
 * the file. Returns 0 when the whole text was written, otherwise -1.
 */
int dbg_add_str(unsigned int module_id, int type, const char *key,
                const char *value)
{
    char path[1024];
    void *json;
    char *text;
    int len;
    int written = 0;

    memset(path, 0, sizeof(path));
    json = dbg_get_json(module_id, type, path);

    /* stock ignores the results of the replace and add calls */
    if (ak_cJSON_HasObjectItem(json, key))
        ak_cJSON_ReplaceItemInObject(json, key, ak_cJSON_CreateString(value));
    else
        ak_cJSON_AddStringToObject(json, key, value);

    text = ak_cJSON_Print(json);
    /* vendor bug: the ak_cJSON_Print result is not checked for NULL */
    len = strlen(text);
    /* stock: dbg_write_file.part.2, with this length check inlined here */
    if (len > 0)
        written = dbg_write_file(path, text, len);
    free(text);

    if (json != NULL)
        ak_cJSON_Delete(json);

    /* an empty text writes nothing and still returns 0 */
    return len == written ? 0 : -1;
}

/*
 * Splits a "title=value" text, trims blanks around both parts and stores the
 * pair in the module's JSON debug file.
 *
 * dbg_add_str()'s r0 is left untouched up to the return, and the ak_dbg.c
 * callers pass it on as their own documented result (0 success, other
 * failed), so it is returned here.
 */
int dbg_info(enum module_id module_id_param, enum dbg_type dbg_type_param,
             char *str)
{
    char title[1024];
    char value[1024];

    memset(title, 0, sizeof(title));
    memset(value, 0, sizeof(value));

    /* vendor bug: no field widths, so a part of 1024 bytes or more overflows */
    sscanf(str, "%[^=]=%[^=]", title, value);

    /* rtrim() can leave an empty string, so the first byte is tested again */
    if (title[0] != '\0') {
        rtrim(title);
        if (title[0] != '\0')
            ltrim(title);
    }
    if (value[0] != '\0') {
        rtrim(value);
        if (value[0] != '\0')
            ltrim(value);
    }

    return dbg_add_str(module_id_param, dbg_type_param, title, value);
}

/*
 * Sets key to value in the module's JSON debug file, adding the key when it is
 * missing, and rewrites the file. Returns 0 when the whole text was written,
 * otherwise -1.
 */
int dbg_add_num(unsigned int module_id, int type, const char *key, double value)
{
    char path[1024];
    void *json;
    char *text;
    int len;
    int written;

    memset(path, 0, sizeof(path));
    json = dbg_get_json(module_id, type, path);

    /* the results of the replace and add calls are ignored in stock */
    if (ak_cJSON_HasObjectItem(json, key))
        ak_cJSON_ReplaceItemInObject(json, key, ak_cJSON_CreateNumber(value));
    else
        ak_cJSON_AddNumberToObject(json, key, value);

    text = ak_cJSON_Print(json);
    /* vendor bug: the ak_cJSON_Print result is not checked for NULL */
    len = strlen(text);
    /* stock: dbg_write_file.part.2, with this length test split off inline */
    if (len > 0)
        written = dbg_write_file(path, text, len);
    else
        written = 0;

    free(text);
    if (json != NULL)
        ak_cJSON_Delete(json);

    return len == written ? 0 : -1;
}

/*
 * Parses value as JSON and stores it under key in the module's JSON debug
 * file, replacing an existing entry. With a NULL key the parsed value replaces
 * the whole content. If value does not parse and key is set, the file is
 * rewritten without a new entry and that still counts as success.
 *
 * Returns 0 when everything was written, -1 otherwise.
 */
int dbg_add_obj(unsigned int module_id, int type, const char *key,
                const char *value)
{
    char path[1024];
    void *json;
    char *text;
    int len;
    int written;

    memset(path, 0, sizeof(path));

    if (key == NULL) {
        int file_len;

        /* only the path is wanted here; the file is not read */
        dbg_file_data(module_id, type, path, &file_len, 0);
        json = ak_cJSON_Parse(value);
    } else {
        void *item;

        json = dbg_get_json(module_id, type, path);
        item = ak_cJSON_Parse(value);
        if (item != NULL) {
            if (ak_cJSON_HasObjectItem(json, key))
                ak_cJSON_ReplaceItemInObject(json, key, item);
            else
                ak_cJSON_AddItemToObject(json, key, item);
        }
    }

    text = ak_cJSON_Print(json);
    /*
     * vendor bug: the ak_cJSON_Print result is not checked. It is NULL when
     * key is NULL and value does not parse, so strlen gets a NULL pointer.
     */
    len = strlen(text);
    /* stock has this length test inlined from dbg_write_file (.part.2) */
    if (len > 0)
        written = dbg_write_file(path, text, len);
    else
        written = 0;
    free(text);
    if (json != NULL)
        ak_cJSON_Delete(json);

    return len == written ? 0 : -1;
}

/*
 * Removes key from the module's JSON debug file and rewrites the file. With a
 * NULL key the whole content is replaced by an empty object.
 *
 * Returns 0 when everything was written, -1 otherwise.
 */
int dbg_drop(unsigned int module_id, int type, const char *key)
{
    char path[1024];
    void *json;
    char *text;
    int len;
    int written;

    memset(path, 0, sizeof(path));

    if (key == NULL) {
        int file_len;

        /* only the path is wanted here; the file is not read */
        dbg_file_data(module_id, type, path, &file_len, 0);
        json = ak_cJSON_CreateObject();
    } else {
        json = dbg_get_json(module_id, type, path);
        if (ak_cJSON_HasObjectItem(json, key))
            ak_cJSON_DeleteItemFromObject(json, key);
    }

    text = ak_cJSON_Print(json);
    /* vendor bug: the ak_cJSON_Print result is not checked for NULL */
    len = strlen(text);
    /* stock has this length test inlined from dbg_write_file (.part.2) */
    if (len > 0)
        written = dbg_write_file(path, text, len);
    else
        written = 0;
    free(text);
    if (json != NULL)
        ak_cJSON_Delete(json);

    return len == written ? 0 : -1;
}

int dbg_read(unsigned int module_id, int type, int is_json, char *buf,
             int size)
{
    char path[1024];
    int len;
    char *data;

    memset(path, 0, sizeof(path));
    len = 0;

    if (is_json == 1) {
        void *json = dbg_get_json(module_id, type, path);

        ak_cJSONUtils_SortObject(json);
        data = ak_cJSON_Print(json);
        if (json != NULL)
            ak_cJSON_Delete(json);
        /* vendor bug: the ak_cJSON_Print result is not checked for NULL */
        len = strlen(data);
    } else {
        data = dbg_file_data(module_id, type, path, &len, 1);
    }

    if (len < size) {
        memcpy(buf, data, len);
        buf[len] = 0;
    } else {
        /* vendor bug: size <= 0 is only rejected after this copy */
        memcpy(buf, data, size - 1);
        buf[size - 1] = 0;
    }
    free(data);

    return size > 0 ? 0 : -1;
}

