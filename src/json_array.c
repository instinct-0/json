#include "json.h"
#include "json_string.h"
#include "json_number.h"
#include "json_utils.h"

#include <stdio.h>


/**
 * @brief Create a new JSON array.
 * @return JSON\_ARRAY pointer or NULL if failed to allocate memory.
 */
JSON_ARRAY *json_array_new(void)
{
    JSON_ARRAY *json_array = json_malloc(sizeof(JSON_ARRAY));

    if (json_array == NULL)
        return NULL;
    
    json_array->prev = NULL;
    json_array->next = NULL;
    json_array->value = NULL;
    json_array->value_type = JSON_VALUE_EMPTY;
    return json_array;
}


/**
 * @brief Add raw value (i.e. string that will be parsed)
 */
JSON_STATUS json_array_add_raw(JSON_ARRAY *array, void *raw)
{
    void *parsed_value;
    size_t offset = 0;
    JSON_VALUE_TYPE vtype;
    JSON_STATUS status;


    if (array == NULL || raw == NULL)
        return JSON_INVALID_ARGS;

    /* Parse value */
    if ((status = json_parse_value(raw, &offset, &parsed_value, &vtype)) != JSON_SUCCESS ||
            (status = json_array_add_value(array, parsed_value, vtype)) != JSON_SUCCESS)
        return status;

    return JSON_SUCCESS;
}


/**
 * @brief Add item after the last array node.
 * This function creates a new node, after the @p json_array's last node.
 * @note Item won't be copied, so modifing item will affect the node.
 *
 * @param json_array JSON array.
 * @param[in] value Value to be added.
 * @param[in] value_type Value type.
 */
JSON_STATUS json_array_add_value(JSON_ARRAY *json_array, void *value, JSON_VALUE_TYPE value_type)
{
    if (json_array == NULL || value == NULL)
        return JSON_INVALID_ARGS;

    if (json_array->value_type == JSON_VALUE_EMPTY) {
        json_array->value = value;
        json_array->value_type = value_type;
        
    } else {
        JSON_ARRAY *last_node, *node;
        
        if ((node = json_malloc(sizeof(JSON_ARRAY))) == NULL)
            return JSON_OOM;
        
        last_node = json_array;
        while (last_node->next)
            last_node = last_node->next;

        last_node->next = node;
        node->prev = last_node;
        node->next = NULL;
        node->value = value;
        node->value_type = value_type;
    }
    
    return JSON_SUCCESS;
}


/**
 * @brief Get value by index.
 *
 * @param json_array Array to be searched.
 * @param[in] index Index of value.
 * @param[out] value Value to be added.
 * @param[out] value_type Value type.
 */
JSON_STATUS json_array_get_value(JSON_ARRAY *json_array, size_t index, void **value, JSON_VALUE_TYPE *value_type)
{
    JSON_ARRAY *node;
    size_t idx = 0;


    if (json_array == NULL || value == NULL || value_type == NULL)
        return JSON_INVALID_ARGS;
    
    node = json_array;
    do {
        if (idx == index) {
            *value = node->value;
            *value_type = node->value_type;
            return JSON_SUCCESS;
        }
            
        idx++;
    } while ((node = node->next) != NULL);
    
    return JSON_INVALID_ARRAY_IDX;
}


/**
 * @brief Parse JSON array.
 * @note If @p json_array is in use
 *
 * @param src String to be parsed.
 * @param[out] offset Address to the starting string offset.
 * @param[out] json_array JSON array.
 * @return If success returns JSON\_SUCCESS, otherwise check the ret value.
 */
JSON_STATUS json_array_parse(JSON_ARRAY *json_array, const char *src, size_t *offset)
{
    size_t i;
    uint8_t last_char = '\0';
    JSON_STATUS status;

    
    if (src == NULL || offset == NULL || json_array == NULL)
        return JSON_INVALID_ARGS;
    
#ifdef DEBUG
    printf("[DEBUG] Array parsing: '%s'\n", src + *offset);
#endif

    if (*(src + *offset) != '[')
        return JSON_INVALID_ARRAY;

    (*offset)++; /* skip '[' byte */
    
    for (i = 0; *offset < SIZE_MAX; i++, (*offset)++) {
        void *value;
        JSON_VALUE_TYPE value_type;
        uint8_t current_char;


        json_consume_whitespaces(src, offset);
        if (*offset == SIZE_MAX) {
            status = JSON_TOO_BIG;
            goto error;
        }
        
        /**
         * Check if the array starts with a comma, has double/trailing comma
         */
        current_char = *(src + *offset);
        if ((current_char == ',' && (i == 0 || last_char == ',')) ||
                (last_char == ',' && current_char == ']')) {
            status = JSON_INVALID_ARRAY;
            goto error;
        }

        if (current_char == ']')
            break;

        if ((status = json_parse_value(src, offset, &value, &value_type)) != JSON_SUCCESS ||
                (status = json_array_add_value(json_array, value, value_type)) != JSON_SUCCESS)
            goto error;

        last_char = *(src + *offset);
        if (last_char == '\0') {
            status = JSON_INVALID_ARRAY;
            goto error;
            
        } else if (last_char == ']') {
            break;

        }
    }

    if (*offset == SIZE_MAX || ++(*offset) == SIZE_MAX)
        return JSON_TOO_BIG;
    return JSON_SUCCESS;

error:
    json_array_free(&json_array->next); /* frees all other nodes */
    
    if (json_array->value != NULL) {
        free(json_array->value);
        json_array->value = NULL;
    }
    json_array->value_type = JSON_VALUE_EMPTY;

    return status;
}


/**
 * @brief Serialize JSON array.
 *
 * @param json_array Array to be parsed.
 * @param[out] dst Serialized string (not null-byte terminated).
 * @param[out] len Serialized string length.
 */
JSON_STATUS json_array_serialize(JSON_ARRAY *json_array, char **dst, size_t *len)
{
    JSON_ARRAY *node;
    size_t dst_index = 1, nchunks = 1;
    JSON_STATUS status;


    if (json_array == NULL || dst == NULL || len == NULL)
        return JSON_INVALID_ARRAY;

    else if (((*dst) = json_malloc(3)) == NULL) /* "[]\0" */
        return JSON_OOM;


    node = json_array;
    *len = 2; /* "[]" */    
    if (node->value_type == JSON_VALUE_EMPTY)
        goto ret;
    
    do {
        char *str;
        size_t str_len;

        if (node->next != NULL)
            *len += 2; /* ", " */
    
        if ((status = json_serialize_value(node->value, node->value_type, &str, &str_len)) != JSON_SUCCESS ||
                (status = json_strcat(str, str_len, dst, len, &dst_index, &nchunks)) != JSON_SUCCESS)
            goto error;

        if ((node = node->next) != NULL) {
            (*dst)[dst_index++] = ',';
            (*dst)[dst_index++] = ' ';
        }
    } while (node);
    
ret:
    (*dst)[0] = '[';
    (*dst)[dst_index++] = ']';
    (*dst)[dst_index] = '\0';

    return JSON_SUCCESS;
error:
    free(*dst);
    (*dst) = NULL;

    return status;
}


/**
 * @brief Creates a JSON array copy.
 */
JSON_STATUS json_array_copy(JSON_ARRAY *json_array, JSON_ARRAY **dst)
{
    JSON_ARRAY *src_node, *dst_node;
    JSON_STATUS status;


    if (json_array == NULL || dst == NULL)
        return JSON_INVALID_ARGS;
    
    else if ((*dst = json_array_new()) == NULL)
        return JSON_OOM;

    else if (json_array->value_type == JSON_VALUE_EMPTY)
        return JSON_SUCCESS;

    dst_node = *dst;
    src_node = json_array;
    do {
        if ((status = json_copy_value(src_node->value, src_node->value_type, &dst_node->value, &dst_node->value_type)) != JSON_SUCCESS)
            goto error;

        if ((src_node = src_node->next) != NULL) {
            if ((dst_node->next = json_array_new()) == NULL) {
                status = JSON_OOM;
                goto error;
            }

            /* link the new node to current node and step. */
            dst_node->next->prev = dst_node;
            dst_node = dst_node->next;
        }
    } while (src_node != NULL);

    return JSON_SUCCESS;
error:
    json_array_free(dst);
    return status;
}


/**
 * @brief Compare two arrays
 *
 * @return If equal 0, else 1.
 */
int json_array_compare(JSON_ARRAY *json_array1, JSON_ARRAY *json_array2)
{
    JSON_ARRAY *n1, *n2;
#ifdef DEBUG
    char *s1, *s2;
    size_t s1_len = 0, s2_len = 0;
#endif
    
    if (json_array1 == NULL || json_array2 == NULL)
        return 1;

#ifdef DEBUG
    json_array_serialize(json_array1, &s1, &s1_len);
    json_array_serialize(json_array2, &s2, &s2_len);
    
    printf("[DEBUG] Comparing arrays:\n"
        "\t>%s\n"
        "\t>%s\n",
        s1, s2
    );
    
    free(s1);
    free(s2);
#endif
    
    if (json_array1->value_type != json_array2->value_type)
        return 2;
    
    else if (json_array1->value_type == JSON_VALUE_EMPTY)
        return 0;

    
    n1 = json_array1;
    n2 = json_array2;
    do {
        int status = 0;

        if (n1->value_type != n2->value_type ||
                (status = json_compare_value(n1->value, n1->value_type, n2->value, n2->value_type)) != 0) {
            return 3;
        }
        
        n1 = n1->next;
        n2 = n2->next;
        
        if (n1 == NULL && n2 == NULL)
            break;
        
        else if (n1 == NULL || n2 == NULL)
            return 4;
        
    } while (1);
    
    return 0; /* must ended */
}


/**
 * @brief Free JSON array.
 * @param json_array JSON array to be freed.
 */
void json_array_free(JSON_ARRAY **json_array)
{
    JSON_ARRAY *node;


    if (json_array == NULL || (node = *json_array) == NULL)
        return;

    do {
        JSON_ARRAY *tmp_node = node->next;
        
        json_free_value(&node->value, node->value_type);
        free(node);
        
        node = tmp_node;
    } while (node != NULL);

    *json_array = NULL;
}

