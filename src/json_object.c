#include "json.h"
#include "json_string.h"
#include "json_number.h"
#include "json_utils.h"

#ifdef DEBUG
#include <stdio.h>
#endif

#include <stdio.h>
/**
 * @brief Create a new JSON object.
 * @return JSON\_ARRAY pointer or NULL if failed to allocate memory.
 */
JSON_OBJECT *json_object_new(void)
{
    JSON_OBJECT *json_object = json_malloc(sizeof(JSON_OBJECT));

    if (json_object == NULL)
        return NULL;

    json_object->next = NULL;
    json_object->name = NULL;
    json_object->value = NULL;
    json_object->value_type = JSON_VALUE_EMPTY;
    return json_object;
}


/**
 * @brief Set member name/value.
 * This function, if name/value already set updates, otherwise creates a new node.
 *
 * @param json_object JSON object.
 * @param[in] name Member name.
 * @param[in] value Member value
 * @param[in] value_type Member value type.
 * @return If found JSON\_SUCCES, otherwise check ret value.
 */
JSON_STATUS json_object_set_value(JSON_OBJECT *json_object, char *name, void *value, JSON_VALUE_TYPE value_type)
{
    JSON_OBJECT *new_node, *current_node = NULL;
    size_t len = 0; /* name length */
    
    
    if (json_object == NULL || name == NULL)
        return JSON_INVALID_ARGS;


    /* Get name lenght */
    while (name[len] != '\0')
        len++;
    
    if (json_object->value_type == JSON_VALUE_EMPTY) {
        new_node = json_object;
        goto set_name;
    }
    
    if ((new_node = json_object_new()) == NULL)
        return JSON_OOM;
    
    current_node = json_object;
    do {
        size_t i = 0;

        
        while (current_node->name[i] != '\0') {
            if (current_node->name[i] != name[i])
                break;
            i++;
        }
        
        /**
         * If the object value is already set, free value, set node
         * and them procceed to the flow.
         */
        if (current_node->name[i] == '\0' ) {
            json_free_value(&current_node->value, current_node->value_type);
            new_node = current_node;
            goto set_value;
        }
        
        if (current_node->next == NULL)
            break;
        
        current_node = current_node->next;
    } while (1);

    current_node->next = new_node; /* chain nodes */
    
set_name:
    if ((new_node->name = json_malloc(len + 1)) == NULL)
        return JSON_OOM;
    
    json_strncpy(name, new_node->name, len);
    new_node->name[len] = '\0';

set_value:
    new_node->value = value;
    new_node->value_type = value_type;
    
    return JSON_SUCCESS;
}


/**
 * @brief Set member name/value.
 * This function updates the value if name/value already set or adds a new node.
 *
 * @param json_object JSON object.
 * @param[in] name Member name.
 * @param[in] raw_value String to be parsed.
 * @return If found JSON\_SUCCES, otherwise check ret value.
 */
JSON_STATUS json_object_set_raw(JSON_OBJECT *json_object, char *name, char *raw_value)
{
    void *parsed_value;
    size_t offset = 0;
    JSON_VALUE_TYPE vtype;
    JSON_STATUS status;
    
    if (json_object == NULL || name == NULL || raw_value == NULL)
        return JSON_INVALID_ARGS;

    /* Parse value */
    if ((status = json_parse_value(raw_value, &offset, &parsed_value, &vtype)) != JSON_SUCCESS ||
            (status = json_object_set_value(json_object, name, parsed_value, vtype)) != JSON_SUCCESS)
        return status;

    return JSON_SUCCESS;
}


/**
 * @brief Set a member object.
 *
 * @param json_object JSON object.
 * @param[in] name Member name.
 * @param[in] value Member value.
 * @return If found JSON\_SUCCES, otherwise check ret value.
 */
JSON_STATUS json_object_set_object(JSON_OBJECT *json_object, char *name, JSON_OBJECT *value)
{
    return json_object_set_value(json_object, name, (void*)value, JSON_VALUE_OBJECT);
}


/**
 * @brief Set member int64 value.
 *
 * @param json_object JSON object.
 * @param[in] name Member name.
 * @param[in] value Member value.
 * @return If found JSON\_SUCCES, otherwise check ret value.
 */
JSON_STATUS json_object_set_array(JSON_OBJECT *json_object, char *name, JSON_ARRAY *value)
{
    return json_object_set_value(json_object, name, (void*)value, JSON_VALUE_ARRAY);
}


/**
 * @brief Set member int64 value.
 *
 * @param json_object JSON object.
 * @param[in] name Member name.
 * @param[in] value Member value.
 * @return If found JSON\_SUCCES, otherwise check ret value.
 */
JSON_STATUS json_object_set_string(JSON_OBJECT *json_object, char *name, JSON_STRING *value)
{
    return json_object_set_value(json_object, name, (void*)value, JSON_VALUE_STRING);
}


/**
 * @brief Set member int64 value.
 *
 * @param json_object JSON object.
 * @param[in] name Member name.
 * @param[in] value Member value.
 * @return If found JSON\_SUCCES, otherwise check ret value.
 */
JSON_STATUS json_object_set_number(JSON_OBJECT *json_object, char *name, JSON_NUMBER *value)
{
    return json_object_set_value(json_object, name, (void*)value, JSON_VALUE_NUMBER);
}


/**
 * @brief Set member int64 value.
 *
 * @param json_object JSON object.
 * @param[in] name Member name.
 * @param[in] value Member value.
 * @return If found JSON\_SUCCES, otherwise check ret value.
 */
JSON_STATUS json_object_set_literal(JSON_OBJECT *json_object, char *name, JSON_LITERAL *value)
{
    return json_object_set_value(json_object, name, (void*)value, JSON_VALUE_LITERAL);
}


/**
 * @brief Get object member value.
 *
 * @param json_object JSON object.
 * @param[in] name Member name.
 * @param[out] value Member value
 * @param[out] value_type Member value type.
 * @return If found JSON\_SUCCES, otherwise check ret value.
 */
JSON_STATUS json_object_get_value(JSON_OBJECT *json_object, char *name, void **value, JSON_VALUE_TYPE *value_type)
{
    JSON_OBJECT *node;
    size_t len = 0;


    if (json_object == NULL || name == NULL || value == NULL || value_type == NULL)
        return JSON_INVALID_ARGS;

    node = json_object;
    *value = NULL;

    while (name[len] != '\0')
        len++;
    
    do {
        size_t i = 0;

        while (node->name[i] != '\0')
            i++;

        if (len == i && json_strncmp(name, node->name, len) == 0) {
            *value = node->value;
            *value_type = node->value_type;
            return JSON_SUCCESS;
        }
        
    } while ((node = node->next) != NULL);

    return JSON_INVALID_OBJECT_NAME;
}


/**
 * @brief Delete object member.
 *
 * @param json_object JSON object.
 * @param[in] name Member name.
 * @return If found JSON\_SUCCES, otherwise check ret value.
 */
JSON_STATUS json_object_delete_member(JSON_OBJECT **json_object, char *name)
{
    JSON_OBJECT *node, *last_node = NULL;
    size_t len = 0;


    if (json_object == NULL || *json_object == NULL || name == NULL)
        return JSON_INVALID_ARGS;

    node = *json_object;
    while (name[len] != '\0')
        len++;

    do {
        size_t i = 0;

        while (node->name[i] != '\0')
            i++;

        if (len == i && json_strncmp(name, node->name, len) == 0) {
            if (last_node == NULL)
                *json_object = node->next; /* next node or null */
            else {
                last_node->next = node->next; /* unchain current node */
            }

            node->next = NULL;
            json_object_free(&node);

            return JSON_SUCCESS;
        }
        
        last_node = node;
    } while ((node = node->next) != NULL);

    return JSON_INVALID_OBJECT_NAME;
}


/**
 * @brief Parse JSON object.
 *
 * @param src String to be parsed.
 * @param[out] offset Address to the starting string offset.
 * @param[out] json_object JSON array.
 * @return If success returns JSON\_SUCCESS, otherwise check the ret value.
 */
JSON_STATUS json_object_parse(JSON_OBJECT *json_object, const char *src, size_t *offset)
{
    char *name = NULL;
    size_t i;
    uint8_t is_name = 1, last_char = '\0';
    JSON_STATUS status;


    if (src == NULL || offset == NULL || json_object == NULL)
        return JSON_INVALID_ARGS;
    
#ifdef DEBUG
    printf("[DEBUG] Object parsing: '%s'\n", src + *offset);
#endif

    if (*(src + *offset) != '{')
        return JSON_INVALID_OBJECT;

    json_object->value_type = JSON_VALUE_EMPTY;
    (*offset)++; /* skip '{' byte */
    for (i = 0; *offset < SIZE_MAX; i++, (*offset)++) {
        void *value;
        JSON_VALUE_TYPE value_type;
        uint8_t current_char;


        if ((status = json_consume_whitespaces(src, offset)) != JSON_SUCCESS)
            goto error;

        /**
         * Check if JSON Object is valid.
         * First it checks if it got a comma as first char or if that's a double comma
         * Second it checks when the object ends if there's a trailing comma or a comma
         * between the name-sep ':' and the value (string name-separator value).
         */
        current_char = *(src + *offset);
        if ((current_char == ',' && (i == 0 || last_char == ',')) ||
                (current_char == '}' && (last_char == ',' || !is_name))) {
            status = JSON_INVALID_OBJECT;
            goto error;
        }

        if (current_char == '}')
            break;

        /**
         * It'll be parsing the  JSON object name/key using the json\_string\_parse().
         * After successfull parse the key, it consumes all white spaces until the name-sep.
         */
        if (is_name) {
            JSON_STRING key_string = {NULL, 0};
            
            if ((status = json_string_parse(&key_string, src, offset)) != JSON_SUCCESS ||
                    (status = json_consume_whitespaces(src, offset)) != JSON_SUCCESS)
                goto error;

            else if (*(src + *offset) != ':') {
                status = JSON_INVALID_OBJECT;
                goto error;
            }

            (*offset)++; /* skip: ':' */
            name = key_string.value;
            is_name = 0;

        } else {
            if ((status = json_parse_value(src, offset, &value, &value_type)) != JSON_SUCCESS ||
                    (status = json_object_set_value(json_object, name, value, value_type)) ||
                    (status = json_consume_whitespaces(src, offset)) != JSON_SUCCESS)
                goto error;
            is_name = 1;
        }

        last_char = *(src + *offset);
        if (last_char == '\0') {
            status = JSON_INVALID_OBJECT;
            goto error;

        } else if (last_char == '}') {
            break;

        }
    }

    if (*offset == SIZE_MAX || ++(*offset) == SIZE_MAX)
        return JSON_TOO_BIG;
    return JSON_SUCCESS;
error:

    json_object_free(&json_object->next);
    if (json_object->value != NULL) {
        free(json_object->value);
        json_object->value = NULL;
    }

    json_object->value_type = JSON_VALUE_EMPTY;
    return status;
}


/**
 * @brief Serialize JSON object.
 *
 * @param json_object JSON object to be serialized.
 * @param[out] dst Serialized string (not null-byte terminated).
 * @param[out] len Serialized string length.
 */
JSON_STATUS json_object_serialize(JSON_OBJECT *json_object, char **dst, size_t *len)
{
    JSON_OBJECT *node;
    size_t dst_index = 1, nchunks = 1;
    JSON_STATUS status;


    if (json_object == NULL || dst == NULL || len == NULL)
        return JSON_INVALID_ARRAY;

    else if (((*dst) = json_malloc((*len = 2) + 1)) == NULL) /* "{}\0" */
        return JSON_OOM;

    node = json_object;
    if (node->value_type == JSON_VALUE_EMPTY)
        goto ret;
    
    do {
        char *str;
        size_t str_len;

        /* Serialize name */ {
            JSON_STRING name;

            name.value = node->name;
            name.len = 0;
            for (name.len = 0; name.len < JSON_MAX_STRING_LEN; name.len++) {
                if (node->name[name.len] == '\0')
                    break;
            }

            if (name.len == JSON_MAX_STRING_LEN) {
                status = JSON_STRING_TOO_BIG;
                goto error;
            }

            *len += 2;
            if ((status = json_string_serialize(&name, &str, &str_len)) != JSON_SUCCESS ||
                    (status = json_strcat(str, str_len, dst, len, &dst_index, &nchunks)) != JSON_SUCCESS) {
                goto error;
            }

            (*dst)[dst_index++] = ':';
            (*dst)[dst_index++] = ' ';
        }

        /* Serialize value */ {
            *len += node->next ? 2 : 0;
            if ((status = json_serialize_value(node->value, node->value_type, &str, &str_len)) != JSON_SUCCESS ||
                    (status = json_strcat(str, str_len, dst, len, &dst_index, &nchunks)) != JSON_SUCCESS) {
                goto error;
            }
            
            if (node->next != NULL) {
                (*dst)[dst_index++] = ',';
                (*dst)[dst_index++] = ' ';
            }
        }
    } while ((node = node->next) != NULL);

ret:
    (*dst)[0] = '{';
    (*dst)[dst_index++] = '}';
    (*dst)[dst_index] = '\0';
    
    return JSON_SUCCESS;
error:
    free(*dst);
    (*dst) = NULL;

    return status;
}


/**
 * @brief Create a JSON object copy.
 */
JSON_STATUS json_object_copy(JSON_OBJECT *json_object, JSON_OBJECT **dst)
{
    JSON_OBJECT *src_node, *dst_node;
    JSON_STATUS status;


    if (json_object == NULL || dst == NULL)
        return JSON_INVALID_ARGS;

    else if ((*dst = json_object_new()) == NULL)
        return JSON_OOM;

    else if (json_object->value_type == JSON_VALUE_EMPTY)
        return JSON_SUCCESS;
    

    dst_node = *dst;
    src_node = json_object;
    do {
        size_t name_len = 0;

        while (src_node->name[name_len] != '\0')
            name_len++;
        
        /* Set name */
        if ((dst_node->name = json_malloc(name_len + 1)) == NULL) {
            status = JSON_OOM;
            goto error;
        }

        json_strncpy(src_node->name, dst_node->name, name_len);
        dst_node->name[name_len] = '\0';

        /* Set value */
        if ((status = json_copy_value(src_node->value, src_node->value_type, &dst_node->value, &dst_node->value_type)) != JSON_SUCCESS)
            goto error;

        if ((src_node = src_node->next) != NULL) {
            JSON_OBJECT *next_node;
            
            if ((next_node = json_object_new()) == NULL) {
                status = JSON_OOM;
                goto error;
            }
            
            /* link the new node to current node and step. */
            dst_node->next = next_node;
            dst_node = next_node;
        }
    } while (src_node != NULL);

    return JSON_SUCCESS;
error:
    json_object_free(dst);
    return status;
}


/**
 * @brief Compare two objects.
 *
 * @return If equal 0, else 1.
 */
int json_object_compare(JSON_OBJECT *json_object1, JSON_OBJECT *json_object2)
{
    JSON_OBJECT *n1, *n2;
#ifdef DEBUG
    char *s1, *s2;
    size_t s1_len = 0, s2_len = 0;
#endif
    
    if (json_object1 == NULL || json_object2 == NULL)
        return 1;

#ifdef DEBUG
    json_object_serialize(json_object1, &s1, &s1_len);
    json_object_serialize(json_object2, &s2, &s2_len);
    
    printf("[DEBUG] Comparing objects:\n"
        "\t>%s\n"
        "\t>%s\n",
        s1, s2
    );
    
    free(s1);
    free(s2);
#endif
    
    
    if (json_object1->value_type != json_object2->value_type)
        return 1;
    
    else if (json_object1->value_type == JSON_VALUE_EMPTY)
        return 0;
    
    n1 = json_object1;
    n2 = json_object2;
    do {
        size_t len = 0;
        
        while (n1->name[len] != '\0' && n2->name[len] != '\0') {
            if (n1->name[len] != n2->name[len])
                return 1;
            len++;
        }
        
        if (n1->name[len] != '\0' || n2->name[len] != '\0' ||
                json_strncmp(n1->name, n2->name, len) ||
            
            n1->value_type != n2->value_type ||
                json_compare_value(n1->value, n1->value_type, n2->value, n2->value_type) != 0) {
            return 1;
        }
        
        n1 = n1->next;
        n2 = n2->next;

        if (n1 == NULL && n2 == NULL)
            break;

        else if (n1 == NULL || n2 == NULL)
            return 4;
        
    } while (1);
    
    return 0;
}


/**
 * @brief Free JSON object.
 * @param json_object JSON object to be freed.
 */
void json_object_free(JSON_OBJECT **json_object)
{
    JSON_OBJECT *node;

    if (json_object == NULL || *json_object == NULL)
        return;

    node = *json_object;
    do {
        JSON_OBJECT *tmp_node = node->next;
        
        if (node->name != NULL)
            free(node->name);
        
        json_free_value(&node->value, node->value_type);
        
        free(node);
        node = tmp_node;
    } while (node != NULL);

    *json_object = NULL;
}
