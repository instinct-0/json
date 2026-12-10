#ifndef __JSON_H__
#define __JSON_H__

#include <stdlib.h>

/**
 * @enum JSON\_STATUS
 */
typedef enum {
    JSON_SUCCESS,

    JSON_FAILURE,           /*!< Generic failure. */
    JSON_INVALID_ARGS,      /*!< Invalid function argument(s). */
    JSON_TOO_BIG,           /*!< JSON too big (i.e. offset reached SIZE_MAX) */
    JSON_OOM,               /*!< Failed to (re)allocate memory. */
    JSON_PARSE_FAIL,
    JSON_SERIALIZE_FAIL,

    /* objects */
    JSON_INVALID_OBJECT,    /*!< The parser got an invalid JSON object. */
    JSON_INVALID_OBJECT_NAME,
    JSON_OBJECT_NAME_TOO_BIG,

    /* array */
    JSON_INVALID_ARRAY,     /*!< The parser got an invalid JSON array. */
    JSON_INVALID_ARRAY_IDX, /*!< Invalid array index. */

    /* strings */
    JSON_INVALID_STRING,    /*!< The parser got an invalid JSON string. */
    JSON_INVALID_ESCAPING,  /*!< The parser got am invalid escaping sequence. */
    JSON_STRING_TOO_BIG,    /*!< The parser got a string bigger than the defined limit. */

    /* numbers */
    JSON_INVALID_NUMBER,    /*!< The parser got an invalid JSON number. */
    JSON_INT64_TOO_BIG,     /*!< Integer's bigger than INT64_MAX. */
    JSON_DOUBLE_TOO_BIG,    /*!< Double's bigger than DBL_MAX. */

    /* literals */
    JSON_INVALID_LITERAL   /*!< The parser got an invalid JSON literal. */
} JSON_STATUS;


/**
 * @enum JSON\_DATA\_FORMAT
 * JSON data types.
 */
typedef enum {
    JSON_VALUE_EMPTY,
    JSON_VALUE_OBJECT,
    JSON_VALUE_ARRAY,
    JSON_VALUE_STRING,
    JSON_VALUE_NUMBER,
    JSON_VALUE_LITERAL,
    JSON_VALUE_INVALID
} JSON_VALUE_TYPE;


/**
 * @struct JSON
 */
typedef struct {
    void *value;
    JSON_VALUE_TYPE value_type;
} JSON;


#ifndef JSON_MAX_STRING_LEN
#define JSON_MAX_STRING_LEN 128
#endif

#ifndef JSON_DOUBLE_EPSILON
#define JSON_DOUBLE_EPSILON 0.0001
#endif


/**
 * @brief Parse raw string into
 */
JSON_STATUS json_parser(const char *src, void **value, JSON_VALUE_TYPE *value_type);



/**
 * @enum JSON\_NUMBER\_TYPE
 */
typedef enum {
    JSON_NUMBER_INT64,
    JSON_NUMBER_DOUBLE
} JSON_NUMBER_TYPE;


/**
 * @enum JSON\_LITERAL\_VALUE
 */
typedef enum {
    JSON_LITERAL_TRUE,
    JSON_LITERAL_FALSE,
    JSON_LITERAL_NULL
} JSON_LITERAL_VALUE;


/**
 * @struct JSON\_OBJECT
 * Implemented as a single linked list.
 */
typedef struct JSON_OBJECT {
    struct JSON_OBJECT *next;
    char *name;
    void *value;
    JSON_VALUE_TYPE value_type;
} JSON_OBJECT;


/**
 * @struct JSON\_ARRAY
 * Implemented as a double linked list.
 */
typedef struct JSON_ARRAY {
    struct JSON_ARRAY *prev, *next; /*!< Next/Previous array node. */
    void *value;
    JSON_VALUE_TYPE value_type;
} JSON_ARRAY;


/**
 * @struct JSON\_STRING
 */
typedef struct JSON_STRING {
    char *value;
    size_t len;
} JSON_STRING;


/**
 * @struct JSON\_NUMBER
 */
typedef struct JSON_NUMBER {
    uint8_t value[8]; /*!< double or int64_t */
    JSON_NUMBER_TYPE type;
} JSON_NUMBER;


/**
 * @struct JSON\_LITERAL
 */
typedef struct JSON_LITERAL {
    JSON_LITERAL_VALUE value;
} JSON_LITERAL;



/**
 * @defgroup JSON Object
 * @{  */
JSON_OBJECT *json_object_new(void);

JSON_STATUS json_object_set_raw(JSON_OBJECT *json_object, char *name, char *raw);
JSON_STATUS json_object_set_object(JSON_OBJECT *json_object, char *name, JSON_OBJECT *value);
JSON_STATUS json_object_set_array(JSON_OBJECT *json_object, char *name, JSON_ARRAY *value);
JSON_STATUS json_object_set_string(JSON_OBJECT *json_object, char *name, JSON_STRING *value);
JSON_STATUS json_object_set_number(JSON_OBJECT *json_object, char *name, JSON_NUMBER *value);
JSON_STATUS json_object_set_literal(JSON_OBJECT *json_object, char *name, JSON_LITERAL *value);

JSON_STATUS json_object_get_value(JSON_OBJECT *json_object, char *name, void **value, JSON_VALUE_TYPE *value_type);
JSON_STATUS json_object_delete_member(JSON_OBJECT **json_object, char *name);

JSON_STATUS json_object_parse(JSON_OBJECT *json_object, const char *src, size_t *offset);
JSON_STATUS json_object_serialize(JSON_OBJECT *json_object, char **dst, size_t *len);

JSON_STATUS json_object_copy(JSON_OBJECT *json_object, JSON_OBJECT **dst);
int json_object_compare(JSON_OBJECT *json_object1, JSON_OBJECT *json_object2);

void json_object_free(JSON_OBJECT **json_object);
/** @} */



/**
 * @defgroup JSON Array
 * @{  */
JSON_ARRAY *json_array_new(void);

JSON_STATUS json_array_add_raw(JSON_ARRAY *array, void *raw);
JSON_STATUS json_array_add_value(JSON_ARRAY *array, void *value, JSON_VALUE_TYPE value_type);
JSON_STATUS json_array_get_value(JSON_ARRAY *array, size_t index, void **value, JSON_VALUE_TYPE *value_type);

JSON_STATUS json_array_parse(JSON_ARRAY *json_array, const char *src, size_t *offset);
JSON_STATUS json_array_serialize(JSON_ARRAY *json_array, char **dst, size_t *len);

JSON_STATUS json_array_copy(JSON_ARRAY *json_array, JSON_ARRAY **dst);
int json_array_compare(JSON_ARRAY *json_array1, JSON_ARRAY *json_array2);

void json_array_free(JSON_ARRAY **json_array);
/** @} */



/**
 * @defgroup JSON String
 * @{  */
JSON_STRING *json_string_new(void);

JSON_STATUS json_string_set(JSON_STRING *json_string, const char *src);
JSON_STATUS json_string_get(JSON_STRING *json_string, char *dst, size_t *len);

JSON_STATUS json_string_parse(JSON_STRING *json_string, const char *src, size_t *offset);
JSON_STATUS json_string_serialize(JSON_STRING *json_string, char **dst, size_t *size);

JSON_STATUS json_string_copy(JSON_STRING *json_string, JSON_STRING **dst);
int json_string_compare(JSON_STRING *json_str1, JSON_STRING *json_str2);

void json_string_free(JSON_STRING **json_string);
/** @} */



/**
 * @defgroup JSON Number
 * @{  */
JSON_NUMBER *json_number_new(void);

JSON_STATUS json_number_set_int64(JSON_NUMBER *json_number, int64_t value);
JSON_STATUS json_number_set_double(JSON_NUMBER *json_number, double value);

JSON_STATUS json_number_parse(JSON_NUMBER *json_number, const char *src, size_t *offset);
JSON_STATUS json_number_serialize(JSON_NUMBER *json_number, char **dst, size_t *size);

JSON_STATUS json_number_copy(JSON_NUMBER *json_number, JSON_NUMBER **dst);
int json_number_compare(JSON_NUMBER *number1, JSON_NUMBER *number2);

void json_number_free(JSON_NUMBER **json_number);
/** @} */



/**
 * @defgroup JSON Literal
 * @{  */
JSON_LITERAL *json_literal_new(void);

JSON_STATUS json_literal_set(JSON_LITERAL *json_literal, JSON_LITERAL_VALUE literal_value);

JSON_STATUS json_literal_parse(JSON_LITERAL *json_literal, const char *src, size_t *offset);
JSON_STATUS json_literal_serialize(JSON_LITERAL *json_literal, char **dst, size_t *len);

JSON_STATUS json_literal_copy(JSON_LITERAL *json_literal, JSON_LITERAL **dst);
int json_literal_compare(JSON_LITERAL *literal1, JSON_LITERAL *literal2);

void json_literal_free(JSON_LITERAL **json_literal);
/** @} */

#endif
