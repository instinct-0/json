#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stdint.h>

#include "json.h"

struct args {
    char *src;
    size_t *offset;
    JSON_ARRAY *array;
};

/* json_array_parse(const char *src, size_t *offset, JSON_ARRAY *json_array) */


const char *valid_array_string[] = {
    "[]",
    "[1, 2, 3, 4, 5, 6]",
    "[1.01, 2.02, 3.03, 4.04, 5.05, 6.07]",
    "[\"a\", \"b\", \"c\", \"d\", \"e\"]",
    "[true, false, null]",
    "[10, 23.15, \"string\", true, false, null]",
    "[\"string\", 1234, 5678.9, true, false, null]",
    "[\"escaped \\r\\t\\n\", 9786, -56.9, null, false, true]",
    "[\"escaped \\r\\t\\n\", [\"inner\", 980, 291.2], true]",
    "[\"escaped \\r\\t\\n\", [\"inner\", 980, 291.2, [\"inner\", 980, 291.2]], true]",
    "[{\"k1\": \"v1\", \"k2\": 123, \"k3\": true, \"k4\": {\"hello\": true}}, [\"inner\", 980, 291.2], null]",
};

const char *invalid_array_string[] = {
    "[1,]",
    "[,1.01, 2.02]",
    "[\"a\", \"b\", \"c\", \"d, \"e\"]",
    "[true, false, null",
    "10, 23.15, \"string\", true, false, null]"
};


void test_array_parser(void)
{
    struct args arguments[] = {
        {NULL, NULL, NULL},
        {NULL, NULL, NULL},
        {NULL, NULL, NULL},
        {NULL, NULL, NULL}
    };
    
    JSON_ARRAY array = {NULL, NULL, NULL, JSON_VALUE_EMPTY};
    char *src = "\0";
    size_t offset = 0;
    uint8_t i;
    

    arguments[1].src = src;
    arguments[2].offset = &offset;
    arguments[3].array = &array;
    for (i = 0; i < 3; i++) {
        if (json_array_parse(arguments[i].array, arguments[i].src, arguments[i].offset) != JSON_INVALID_ARGS) {
            fprintf(stderr, "Failed to reject invalid args\n");
            exit(1);
        }
    }
    

    for (i = 0; i < sizeof(valid_array_string)/sizeof(void*); i++) {
        JSON_ARRAY *array = json_array_new();
        offset = 0;

        if (json_array_parse(array, valid_array_string[i], &offset) != JSON_SUCCESS) {
            fprintf(stderr, "Failed to parse a valid json array\n");
            exit(2);
        }
        
        json_array_free(&array);
    }
    
    
    for (i = 0; i < sizeof(invalid_array_string)/sizeof(void*); i++) {
        size_t offset = 0;
        
        if (json_array_parse(&array, invalid_array_string[i], &offset) == JSON_SUCCESS) {
            fprintf(stderr, "Failed to reject a invalid json array\n");
            exit(3);
        }
    }
}


void test_array_serializer(void)
{
    uint8_t i;
    JSON_STATUS status;

    for (i = 0; i < sizeof(valid_array_string)/sizeof(void*); i++) {
        JSON_ARRAY *json_array = json_array_new();
        const char *src = valid_array_string[i];
        char *dst = NULL;
        size_t len = 0, offset = 0;
        
        
        if (json_array == NULL) {
            fprintf(stderr, "Failed to create a array");
            exit(1);
            
        } else if (json_array->prev != NULL || json_array->next != NULL  ||
                json_array->value != NULL || json_array->value_type != JSON_VALUE_EMPTY) {
            fprintf(stderr, "Failed to initialize array\n");
            exit(2);
            
        } else if (json_array_parse(json_array, src, &offset) != JSON_SUCCESS) {
            fprintf(stderr, "Failed to parse array: '%s'\n", src);
            exit(3);
        }

        offset = 0;
        if ((status = json_array_serialize(json_array, &dst, &len)) != JSON_SUCCESS ||
                dst[0] != '[' || dst[len - 1] != ']' ||
                strlen(src) != len ||
                strcmp(src, dst)
        ) {
            fprintf(stderr,
                "Failed to serialize array\n"
                "Expected (%li bytes): '%s'\n"
                "Got (%li bytes):      '%s'\n",
                strlen(src), src,
                len, dst
            );

            exit(4);
        }

        json_array_free(&json_array);
    }
}


void test_array_copy(void)
{
    JSON_ARRAY *array_1 = json_array_new();
    JSON_ARRAY *array_2 = NULL;

    
    char *arr1_str, *arr2_str;
    size_t arr1_str_len = 0, arr2_str_len = 0;
    
    int status;

    if (array_1 == NULL) {
        fprintf(stderr, "Failed to create array\n");
        exit(1);

    } else if (json_array_add_raw(array_1, "[{\"inner\": 1}, {}, [], \"\", \"str\", 1234, 5678.90, true, false, null]") != JSON_SUCCESS) {
        fprintf(stderr, "failed to set array value\n");
        exit(2);

    } else if ((status = json_array_copy(array_1, &array_2)) != JSON_SUCCESS || array_2 == NULL) {
        fprintf(stderr, "Failed to copy array (%i)\n", status);
        exit(3);

    } else if (array_1 == array_2) {
        fprintf(stderr, "Copied pointer, not the content\n");
        exit(4);

    } else if ((status = json_array_compare(array_1, array_2)) != 0) {
        json_array_serialize(array_1, &arr1_str, &arr1_str_len);
        json_array_serialize(array_2, &arr2_str, &arr2_str_len);
        
        fprintf(stderr, "Failed to copy content (%i)\n"
                "Expected (type: %i, %lu bytes): %s\n"
                "Got (type: %i, %lu bytes):      %s\n",
                status,
                array_1->value_type, arr1_str_len, arr1_str,
                array_2->value_type, arr2_str_len, arr2_str
        );
        exit(5);
    }
}


int main(int argc, char **argv)
{
    int test_number = 0;


    if (argc == 2)
        test_number = atoi(argv[1]);


    switch (test_number) {
        case 1:
            test_array_parser();
            break;

        case 2:
            test_array_serializer();
            break;
            
        case 3:
            test_array_copy();
            break;
            
        default:
            fprintf(stderr, "Invalid test number");
            return 1;
    }
    
    return 0;
}
