#ifndef __JSON_UTILS_H__
#define __JSON_UTILS_H__

#include "json.h"

/**
 * @def IS\_NUMBER
 * Checks if a byte is a ASCII number.
 */
#define IS_NUMBER(c) \
    ((char)(c) >= '0' && (char)(c) <= '9')

size_t json_get_nchunks(size_t len);
JSON_VALUE_TYPE json_get_type(char c);
JSON_STATUS json_consume_whitespaces(const char *src, size_t *offset);


void *json_malloc(size_t len);
void *json_realloc(void *ptr, size_t len);


int json_strncmp(const char *s1, const char *s2, size_t len);
JSON_STATUS json_strncpy(const char *src, char *dst, size_t len);
JSON_STATUS json_strcat(const char *src, size_t src_len, char **dst, size_t *dst_len, size_t *dst_index, size_t *nchunks);

JSON_STATUS json_parse_value(const char *src, size_t *offset, void **item, JSON_VALUE_TYPE *value_type);
JSON_STATUS json_serialize_value(void *value, JSON_VALUE_TYPE value_type, char **dst, size_t *len);

JSON_STATUS json_copy_value(void *src, JSON_VALUE_TYPE src_type, void **dst, JSON_VALUE_TYPE *dst_type);
int json_compare_value(void *v1, JSON_VALUE_TYPE v1_type, void *v2, JSON_VALUE_TYPE v2_type);

void json_free_value(void **item, JSON_VALUE_TYPE item_type);

#endif
