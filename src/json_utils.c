#include "json.h"
#include "json_object.h"
#include "json_string.h"
#include "json_number.h"
#include "json_utils.h"

#include <stdio.h>

/**
 * @def JSON\_STRING\_CHUNK\_SIZE
 * All JSON\_STRING.string allocation memory will be in chunks.
 */
#define JSON_MEMORY_CHUNK_SIZE sizeof(JSON_OBJECT)


/**
 * @brief Get number of chunks to fit @p len bytes.
 */
size_t json_get_nchunks(size_t len)
{
    return (len + JSON_MEMORY_CHUNK_SIZE - (len % JSON_MEMORY_CHUNK_SIZE))/JSON_MEMORY_CHUNK_SIZE;
}


/**
 * @brief Allocate memory in JSON\_MEMORY\_CHUNK\_SIZE chunks.
 * @param len Memory size.
 * @return Address pointer (malloc()) or NULL if fails.
 */
void *json_malloc(size_t len)
{
    return malloc(json_get_nchunks(len)*JSON_MEMORY_CHUNK_SIZE);
}


/**
 * @brief Reallocate memory in JSON\_MEMORY\_CHUNK\_SIZE chunks.
 * @param len Memory size.
 * @return Address pointer (malloc()) or NULL if fails.
 */
void *json_realloc(void *ptr, size_t len)
{
    return realloc(ptr, json_get_nchunks(len)*JSON_MEMORY_CHUNK_SIZE);
}


/**
 * @brief Identify data type.
 * This function checks the first byte of something and tells the data type.
 */
JSON_VALUE_TYPE json_get_type(char c)
{
    if (c == '{')
        return JSON_VALUE_OBJECT;

    else if (c == '[')
        return JSON_VALUE_ARRAY;

    else if (c == '"')
        return JSON_VALUE_STRING;

    else if (json_is_number(c))
        return JSON_VALUE_NUMBER;

    else if (c == 't' || c == 'f' || c == 'n')
        return JSON_VALUE_LITERAL;

    return JSON_VALUE_INVALID;
}


/**
 * @brief Serialize @p item .
 *
 * @param[in] value JSON value to be parsed
 * @param[in] value_type JSON value type
 * @param[out] dst Serialize destination.
 * @param[out] len Serialize length.
 * @return JSON\_STATUS
 */
JSON_STATUS json_serialize_value(void *value, JSON_VALUE_TYPE value_type, char **dst, size_t *len)
{
    JSON_STATUS status;
    
    if (value == NULL)
        return JSON_INVALID_ARGS;
    
    switch (value_type) {
        case JSON_VALUE_OBJECT:
            status = json_object_serialize(value, dst, len);
            break;
            
        case JSON_VALUE_ARRAY:
            status = json_array_serialize(value, dst, len);
            break;
            
        case JSON_VALUE_STRING:
            status = json_string_serialize(value, dst, len);
            break;
            
        case JSON_VALUE_NUMBER:
            status = json_number_serialize(value, dst, len);
            break;
            
        case JSON_VALUE_LITERAL:
            status = json_literal_serialize(value, dst, len);
            break;
            
        default:
            return JSON_SERIALIZE_FAIL;
    }
    
    return status;
}


/**
 * @brief Parse the first item in \*(src + \*offeset).
 */
JSON_STATUS json_parse_value(const char *src, size_t *offset, void **item, JSON_VALUE_TYPE *item_type)
{
    JSON_STATUS status;


    if (src == NULL || offset == NULL || item == NULL || item_type == NULL)
        return JSON_INVALID_ARGS;
    
    json_consume_whitespaces(src, offset);
    switch ((*item_type = json_get_type(*(src + *offset)))) {
        case JSON_VALUE_OBJECT:
            if ((*item = json_object_new()) == NULL) {
                status = JSON_OOM;
                goto error;
                
            } else if ((status = json_object_parse(*item, src, offset)) != JSON_SUCCESS) {
                json_object_free((JSON_OBJECT**)item);
                goto error;
            }

            break;

        case JSON_VALUE_ARRAY:
            if ((*item = json_array_new()) == NULL) {
                status = JSON_OOM;
                goto error;
                
            } else if ((status = json_array_parse(*item, src, offset)) != JSON_SUCCESS) {
                json_array_free((JSON_ARRAY**)item);
                goto error;
            }

            break;

        case JSON_VALUE_STRING:
            if ((*item = json_string_new()) == NULL){
                status = JSON_OOM;
                goto error;
                
            } else if ((status = json_string_parse(*item, src, offset)) != JSON_SUCCESS) {
                json_string_free((JSON_STRING**)item);
                goto error;
            }

            break;

        case JSON_VALUE_NUMBER:
            if ((*item = json_number_new()) == NULL){
                
                status = JSON_OOM;
                goto error;
                
            } else if ((status = json_number_parse(*item, src, offset)) != JSON_SUCCESS) {
                json_number_free((JSON_NUMBER**)item);
                goto error;
            }

            break;
            
        case JSON_VALUE_LITERAL:
            if ((*item = json_literal_new()) == NULL) {
                status = JSON_OOM;
                goto error;
                
            } else if ((status = json_literal_parse(*item, src, offset))) {
                json_literal_free((JSON_LITERAL**)item);
                goto error;
            }
            
            break;
            
        default:
            status = JSON_PARSE_FAIL;
            goto error;
    }
    
    json_consume_whitespaces(src, offset);
    
    return JSON_SUCCESS;
error:
    return status;
}


/**
 * @brief Creates a copy of the given JSON value.
 */
JSON_STATUS json_copy_value(void *src, JSON_VALUE_TYPE src_type, void **dst, JSON_VALUE_TYPE *dst_type)
{
    if ((src == NULL && src_type != JSON_VALUE_EMPTY) || dst == NULL || dst_type == NULL)
        return JSON_INVALID_ARGS;
    
    switch (src_type) {
        case JSON_VALUE_OBJECT:
            *dst_type = JSON_VALUE_OBJECT;
            return json_object_copy((JSON_OBJECT*)src, (JSON_OBJECT**)dst);
            
        case JSON_VALUE_ARRAY:
            *dst_type = JSON_VALUE_ARRAY;
            return json_array_copy((JSON_ARRAY*)src, (JSON_ARRAY**)dst);
            
        case JSON_VALUE_STRING:
            *dst_type = JSON_VALUE_STRING;
            return json_string_copy((JSON_STRING*)src, (JSON_STRING**)dst);
            
        case JSON_VALUE_NUMBER:
            *dst_type = JSON_VALUE_NUMBER;
            return json_number_copy((JSON_NUMBER*)src, (JSON_NUMBER**)dst);
            
        case JSON_VALUE_LITERAL:
            *dst_type = JSON_VALUE_LITERAL;
            return json_literal_copy((JSON_LITERAL*)src, (JSON_LITERAL**)dst);

        case JSON_VALUE_EMPTY:
            *dst = NULL;
            *dst_type = JSON_VALUE_EMPTY;
            return JSON_SUCCESS;
            
        default:
            break;
    }
    
    return JSON_FAILURE;
}


/**
 * @brief Compare two JSON values.
 *
 * @return If equals 0 else 1.
 */
int json_compare_value(void *v1, JSON_VALUE_TYPE v1_type, void *v2, JSON_VALUE_TYPE v2_type)
{
    if (v1 == NULL || v2 == NULL || v1_type != v2_type)
        return 1;

    switch (v1_type) {
        case JSON_VALUE_OBJECT:
            return json_object_compare((JSON_OBJECT*)v1, (JSON_OBJECT*)v2);
            
        case JSON_VALUE_ARRAY:
            return json_array_compare((JSON_ARRAY*)v1, (JSON_ARRAY*)v2);
            
        case JSON_VALUE_STRING:
            return json_string_compare((JSON_STRING*)v1, (JSON_STRING*)v2);
            
        case JSON_VALUE_NUMBER:
            return json_number_compare((JSON_NUMBER*)v1, (JSON_NUMBER*)v2);
            
        case JSON_VALUE_LITERAL:
            return json_literal_compare((JSON_LITERAL*)v1, (JSON_LITERAL*)v2);
            
        case JSON_VALUE_EMPTY:
            return 0;
            
        default:
            break;
    }

    return 1;
}


/**
 * @brief Free JSON item
 */
void json_free_value(void **item, JSON_VALUE_TYPE item_type)
{
    if (item == NULL || *item == NULL)
        return;
    
    switch (item_type) {
        case JSON_VALUE_OBJECT:
            json_object_free((JSON_OBJECT**)item);
            break;
            
        case JSON_VALUE_ARRAY:
            json_array_free((JSON_ARRAY**)item);
            break;
            
        case JSON_VALUE_STRING:
            json_string_free((JSON_STRING**)item);
            break;
            
        case JSON_VALUE_NUMBER:
            json_number_free((JSON_NUMBER**)item);
            break;
            
        case JSON_VALUE_LITERAL:
            json_literal_free((JSON_LITERAL**)item);
            break;
            
        default:
            break;
    }
}


/**
 * @brief Copy string from @p src to @p dst .
 */
JSON_STATUS json_strncpy(const char *src, char *dst, size_t len)
{
    size_t i;
    
    if (src == NULL || dst == NULL)
        return JSON_INVALID_ARGS;
    
    for (i = 0; len - i >= 4; i += 4) {
        dst[i + 0] = src[i + 0];
        dst[i + 1] = src[i + 1];
        dst[i + 2] = src[i + 2];
        dst[i + 3] = src[i + 3];
    }

    for (; i < len; i++)
        dst[i] = src[i];
    
    return JSON_SUCCESS;
}


/**
 * @brief Concat strings.
 *
 * @param[in] src Source string.
 * @param[in] src_len Source string length.
 * @param[out] dst Destine string.
 * @param[out] dst_len Destine length.
 * @param[out] dst_index Destine current index.
 * @param[out] nchunks Number of chunks in use to hold @p *dst.
 */
JSON_STATUS json_strcat(const char *src, size_t src_len, char **dst, size_t *dst_len, size_t *dst_index, size_t *nchunks)
{
    size_t i, required_chunks;


    if (src == NULL || dst == NULL || dst_len == NULL || dst_index == NULL || nchunks == NULL)
        return JSON_INVALID_ARGS;

    
    /* Checks if reallocation is needed */
    *dst_len += src_len;
    required_chunks = json_get_nchunks(*dst_len + 1);
    if (*nchunks < required_chunks) {
        void *ptr;

        if ((ptr = json_realloc(*dst, *dst_len + 1)) == NULL)
            return JSON_OOM;

        *dst = ptr;
        *nchunks = required_chunks;
    }

    for (i = 0; i < src_len && *dst_index < JSON_MAX_STRING_LEN; i++)
        (*dst)[(*dst_index)++] = src[i];

    if (*dst_index == JSON_MAX_STRING_LEN)
        return JSON_STRING_TOO_BIG;
    
    (*dst)[*dst_index] = '\0';
    
    return JSON_SUCCESS;
}


/**
 * @brief Compare two strings.
 * @note @p s1 and @p s2 must have the same length.
 */
int json_strncmp(const char *s1, const char *s2, size_t len)
{
    size_t i;

    /* 0000 0000  0000 0000 */
    for (i = 0; len - i >= 4; i += 4) {
        if ((*(uint32_t*)&s1[i] ^ *(uint32_t*)&s2[i]) != 0)
            return 1;
    }

    for (; i < len; i++) {
        if (s1[i] != s2[i])
            return 1;
    }

    return 0;
}


/**
 * @brief Consumes white space.
 * This function skips all @p src whitespaces , updating @p offset .
 *
 * @param[in] src String to be consumed
 * @param[out] offset Current src offset.
 */
JSON_STATUS json_consume_whitespaces(const char *src, size_t *offset)
{
    if (src == NULL || offset == NULL)
        return JSON_INVALID_ARGS;
    
    while (*(src + *offset) == ' ' && *offset < SIZE_MAX) {
        if (*offset == SIZE_MAX)
            return JSON_TOO_BIG;
        (*offset)++;
    }
    
    return JSON_SUCCESS;
}
