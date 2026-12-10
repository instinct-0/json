#include "json.h"
#include "json_utils.h"

#ifdef DEBUG
#include <stdio.h>
#endif


/**
 * @brief Create a new JSON literal.
 */
JSON_LITERAL *json_literal_new(void)
{
    JSON_LITERAL *json_literal = json_malloc(sizeof(JSON_LITERAL));

    if (json_literal == NULL)
        return NULL;

    json_literal->value = JSON_LITERAL_NULL;
    return json_literal;
}


/**
 * @brief Set JSON literal value.
 *
 * @param json_literal JSON literal.
 * @param literal_value Literal value.
 * @return If success JSON\_SUCCESS, otherwise check ret value.
 */
JSON_STATUS json_literal_set(JSON_LITERAL *json_literal, JSON_LITERAL_VALUE literal_value)
{
    if (json_literal == NULL)
        return JSON_INVALID_ARGS;

    json_literal->value = literal_value;
    return JSON_SUCCESS;
}

/**
 * @brief Parse JSON literal.
 *
 * @param json_literal JSON literal.
 * @param[in] src String to be parsed.
 * @param[out] offset Address to the starting string offset.
 * @return If success returns JSON\_SUCCESS, otherwise check the ret value.
 */
JSON_STATUS json_literal_parse(JSON_LITERAL *json_literal, const char *src, size_t *offset)
{
    char *literal, *literals[] = {"true", "false", "null"};
    uint8_t i, size;
    JSON_LITERAL_VALUE literal_value;
    
    if (src == NULL || offset == NULL || json_literal == NULL)
        return JSON_INVALID_ARGS;

#ifdef DEBUG
    printf("[DEBUG] Literal parsing: '%s'\n", src + *offset);
#endif
    
    switch (*(src + *offset)) {
        case 't':
            literal = literals[0];
            size = 4;
            literal_value = JSON_LITERAL_TRUE;
            break;

        case 'f':
            literal = literals[1];
            size = 5;
            literal_value = JSON_LITERAL_FALSE;
            break;
            
        case 'n':
            literal = literals[2];
            size = 4;
            literal_value = JSON_LITERAL_NULL;
            break;
            
        default:
            return JSON_INVALID_LITERAL;
    }
    
    for (i = 0; i < size ; i++, (*offset)++) {
        if (*(src + *offset) != literal[i])
            return JSON_INVALID_LITERAL;

        if (*offset == SIZE_MAX)
            return JSON_TOO_BIG;
    }

    json_literal->value = literal_value;
    return JSON_SUCCESS;
}


/**
 * @brief Serialize JSON literal.
 *
 * @param json_literal Literal to be parsed.
 * @param[out] dst Serialized string (not null-byte terminated).
 * @param[out] len Serialized string lenght.
 */
JSON_STATUS json_literal_serialize(JSON_LITERAL *json_literal, char **dst, size_t *len)
{
    if (json_literal == NULL || dst == NULL || len == NULL)
        return JSON_INVALID_ARGS;
    
    else if ((*dst = json_malloc(6)) == NULL)
        return JSON_OOM;

    switch (json_literal->value) {
        case JSON_LITERAL_TRUE:
            *len = 4;
            
            (*dst)[0] = 't';
            (*dst)[1] = 'r';
            (*dst)[2] = 'u';
            (*dst)[3] = 'e';
            (*dst)[4] = '\0';

            break;

        case JSON_LITERAL_FALSE:
            *len = 5;
            
            (*dst)[0] = 'f';
            (*dst)[1] = 'a';
            (*dst)[2] = 'l';
            (*dst)[3] = 's';
            (*dst)[4] = 'e';
            (*dst)[5] = '\0';
            
            break;

        case JSON_LITERAL_NULL:
            *len = 4;
            
            (*dst)[0] = 'n';
            (*dst)[1] = 'u';
            (*dst)[2] = 'l';
            (*dst)[3] = 'l';
            (*dst)[4] = '\0';
            
            break;
    }
    
    return JSON_SUCCESS;
}


/**
 * @brief Creates a JSON literal copy.
 */
JSON_STATUS json_literal_copy(JSON_LITERAL *json_literal, JSON_LITERAL **dst)
{
    if (json_literal == NULL || dst == NULL)
        return JSON_INVALID_ARGS;
  
    else if ((*dst = json_literal_new()) == NULL)
        return JSON_OOM;
    
    (*dst)->value = json_literal->value;    
    return JSON_SUCCESS;
}


/**
 * @brief Checks if @p json_literal->value is @p literal_value .
 * @return If equals 0,  else 1.
 */
int json_literal_compare(JSON_LITERAL *json_literal1, JSON_LITERAL *json_literal2)
{
#ifdef DEBUG
    char *s1, *s2;
    size_t s1_len = 0, s2_len = 0;
#endif
    
    if (json_literal1 == NULL || json_literal2 == NULL)
        return 1;
    
#ifdef DEBUG
    json_literal_serialize(json_literal1, &s1, &s1_len);
    json_literal_serialize(json_literal2, &s2, &s2_len);
    
    printf("[DEBUG] Comparing literals:\n"
        "\t>%s\n"
        "\t>%s\n",
        s1, s2
    );
    
    free(s1);
    free(s2);
#endif
    
    return json_literal1->value != json_literal2->value;
}


/**
 * @brief Free JSON literal.
 */
void json_literal_free(JSON_LITERAL **json_literal)
{
    if (json_literal == NULL || *json_literal == NULL)
        return;
    
    free(*json_literal);
    *json_literal = NULL;
}

