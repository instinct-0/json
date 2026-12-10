#include "json.h"
#include "json_string.h"
#include "json_utils.h"

#ifdef DEBUG
#include <stdio.h>
#endif


/**
 * @def JSON\_MAX\_STRING\_LEN
 */
#ifndef JSON_MAX_STRING_LEN
#define JSON_MAX_STRING_LEN 128
#endif


static __inline__ JSON_STATUS json_string_realloc(JSON_STRING *json_string, size_t len)
{
    void *new_ptr;

    if (json_string == NULL || len == 0)
        return JSON_INVALID_ARGS;
    
    else if ((new_ptr = json_realloc(json_string->value, len)) == NULL)
        return JSON_OOM;
    
    json_string->len = len;
    json_string->value = new_ptr;
    return JSON_SUCCESS;
}


/**
 * @brief Checks if that's a valid JSON escape.
 */
int json_string_is_valid_escape(char c)
{
    char escaped[] = "\"\\/bfnrtu";
    uint8_t i;

    for (i = 0; i < sizeof(escaped); i++)
        if (c == escaped[i])
            return 1;

    return 0;
}


/**
 * @brief Validade unicode
 * @note @p s MUST be null-byte terminated and points to 'u'.
 */
int json_string_is_valid_unicode(const char *s)
{
    uint8_t i;
    
    if (s == NULL || *s != 'u')
        return 0;
    
    for (i = 1; i < 5; i++) {
        char c = *(s + i);
        if (!(c >= '0' && c <= '9') && !(c >= 'a' && c <= 'f') && !(c >= 'A' && c <= 'F'))
            return 0;
    }
    
    return 1;
}


/**
 * @brief Create a new JSON string.
 */
JSON_STRING *json_string_new(void)
{
    JSON_STRING *json_string = json_malloc(sizeof(JSON_STRING));
    
    if (json_string == NULL)
        return NULL;

    json_string->value = NULL;
    json_string->len = 0;
    return json_string;
}


/**
 * @brief Set JSON string value.
 * This function creates a copy of @p src into @p json_string->value.
 *
 * @param[in] src String to be copied (MUST be null-byte terminated).
 * @param[out] json_string JSON string.
 * @return If success, returns JSON\_SUCCESS, otherwise check status.
 */
JSON_STATUS json_string_set(JSON_STRING *json_string, const char *src)
{
    size_t len, nchunks = 1;


    if (src == NULL || json_string == NULL)
        return JSON_FAILURE;


    if (json_string->value != NULL)
        free(json_string->value);
    json_string->value = NULL;

    if ((json_string->value = json_malloc(1)) == NULL)
        return JSON_OOM;


    for (len = 0; len < JSON_MAX_STRING_LEN && len < SIZE_MAX; len++) {
        size_t required_chunks = len > 0 ? json_get_nchunks(len + 1) : nchunks;
        uint8_t current_char = *(src + len);
        
        if (current_char == '\0')
            break;

        if (len > 0 && nchunks < required_chunks) {
            JSON_STATUS status;

            if ((status = json_string_realloc(json_string, len + 1)) != JSON_SUCCESS)
                return status;

            nchunks = required_chunks;
        }

        json_string->value[len] = current_char;
    }
    
    if (len == JSON_MAX_STRING_LEN || len == SIZE_MAX)
        return JSON_STRING_TOO_BIG;

    json_string->len = len;
    return JSON_SUCCESS;
}


/**
 * @brief Parse JSON string.
 * @note @p str->string MUST be freed/NULL, otherwise it 's memory will leak.
 * @note If string is greater than MAX\_JSON\_STRING\_LEN so it returns JSON\_INVALID\_STRING.
 * @note The resulting @p json_string->value is null-byte terminated.
 *
 * @param[in] src String to be parsed.
 * @param[out] offset Address to the starting string offset.
 * @param[out] json_string JSON string.
 * @return If success returns JSON\_SUCCESS, otherwise check the ret value.
 */
JSON_STATUS json_string_parse(JSON_STRING *json_string, const char *src, size_t *offset)
{
    size_t len, nchunks = 1;
    uint8_t is_escaped = 0;
    JSON_STATUS status = JSON_SUCCESS;


    if (src == NULL || offset == NULL || json_string == NULL)
        return JSON_INVALID_ARGS;
    
#ifdef DEBUG
    printf("[DEBUG] String parsing: '%s'\n", src + *offset);
#endif
    if (*src == '\0' || *(src + *offset) != '"')
        return JSON_INVALID_STRING;

    else if ((json_string->value = json_malloc(1)) == NULL)
        return JSON_OOM;


    /**
     * Length calculation considers the null-byte
     */
    (*offset)++; /* skip '"' */
    for (len = 0; len < JSON_MAX_STRING_LEN && *offset < SIZE_MAX; len++, (*offset)++) {
        size_t required_chunks = len > 0 ? json_get_nchunks(len + 1) : nchunks;
        uint8_t current_char = *(src + *offset);

        if (!is_escaped && current_char == '"') {
            (*offset)++;
            break;
        }

        if (current_char == '\0') {
            status = JSON_INVALID_STRING;
            goto error;
        }

        /**
         * Memory hungry string
         */
        if (len > 0 && nchunks < required_chunks) {
            if ((status = json_string_realloc(json_string, len + 1)) != JSON_SUCCESS)
                goto error;
            nchunks = required_chunks;
        }

        if (is_escaped) {
            is_escaped = 0;
            if (!json_string_is_valid_escape(current_char) ||
                    (current_char == 'u' && !json_string_is_valid_unicode(src + *offset))) {
                status = JSON_INVALID_ESCAPING;
                goto error;
            }
        } else if (current_char == '\\') {
            is_escaped = 1;

        }

        json_string->value[len] = current_char;
    }
    
    if (len == JSON_MAX_STRING_LEN) {
        status = JSON_STRING_TOO_BIG;
        goto error;

    } else if (*offset == SIZE_MAX) {
        status = JSON_TOO_BIG;
        goto error;
    }
    
    json_string->value[len] = 0;
    json_string->len = len;
    return JSON_SUCCESS;

error:
    /* json_string->value always allocated */
    free(json_string->value);
    json_string->value = NULL;
    json_string->len = 0;
    return status;
}


/**
 * @brief Serialize a JSON string.
 * @note @p *dst MUST be freed/NULL or memory will be leaked.
 * @note @p *dst is null-byte terminated.
 *
 * @param[in] json_string Source JSON string.
 * @param[out] dst Serialized string (not null-byte terminated).
 * @param[out] len Serialized string lenght.
 */
JSON_STATUS json_string_serialize(JSON_STRING *json_string, char **dst, size_t *len)
{
    size_t i;

    if (json_string == NULL || dst == NULL || len == NULL)
        return JSON_INVALID_ARGS;

    /* len: '"' + json_string->value + '"' + '\0' */
    *len = json_string->len + 2;
    if ((*dst = json_malloc(*len + 1)) == NULL)
        return JSON_OOM;

    for (i = 0; i < json_string->len; i++)
        (*dst)[i + 1] = json_string->value[i];

    (*dst)[0] = '"';
    (*dst)[*len - 1] = '"';
    (*dst)[*len] = 0;

    return JSON_SUCCESS;
}


/**
 * @brief Creates a JSON string copy.
 */
JSON_STATUS json_string_copy(JSON_STRING *json_string, JSON_STRING **dst)
{
    if (json_string == NULL || dst == NULL)
        return JSON_INVALID_ARGS;
    
    else if ((*dst = json_string_new()) == NULL)
        return JSON_OOM;
    
    else if (((*dst)->value = json_malloc(json_string->len + 1)) == NULL) {
        json_string_free(dst);
        return JSON_OOM;
    }

    (*dst)->len = json_string->len;
    json_strncpy(json_string->value, (*dst)->value, json_string->len);
    
    return JSON_SUCCESS;
}


/**
 * @brief Compare two JSON strings.
 *
 * @param[in] json_str1 First string.
 * @param[in] json_str2 Second string.
 * @return If equals 0, otherwise 1.
 */
int json_string_compare(JSON_STRING *json_str1, JSON_STRING *json_str2)
{
    size_t i, len;
#ifdef DEBUG
    char *s1, *s2;
    size_t s1_len = 0, s2_len = 0;
#endif

    if (json_str1 == NULL || json_str2 == NULL || json_str1->len != json_str2->len)
        return 1;

#ifdef DEBUG
    json_string_serialize(json_str1, &s1, &s1_len);
    json_string_serialize(json_str2, &s2, &s2_len);
    
    printf("[DEBUG] Comparing objects:\n"
        "\t>%s\n"
        "\t>%s\n",
        s1, s2
    );
    
    free(s1);
    free(s2);
#endif
    
    len = json_str1->len;
    for (i = 0; i < len; i++) {
        if (json_str1->value[i] != json_str2->value[i])
            return 1;
    }

    return 0;
}


/**
 * @brief Free JSON string.
 * @param json_string JSON String to be freed.
 */
void json_string_free(JSON_STRING **json_string)
{
    if (json_string == NULL || *json_string == NULL)
        return;

    if ((*json_string)->value != NULL)
        free((*json_string)->value);
    
    free(*json_string);
    *json_string = NULL;
}
