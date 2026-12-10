#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stdint.h>

#include "json.h"
#include "json_object.h"
#include "json_utils.h"

struct args {
    char *src;
    size_t *offset;
    JSON_OBJECT *object;
};

const char *valid_object_strings[] = {
    "{}",
    "{\"k1\": 1, \"k2\": 2, \"k3\": 3, \"k4\": 4, \"k5\": 5, \"k6\": 6}",
    "{\"k1\": 1.01, \"k2\": 2.02, \"k3\": 3.03, \"k4\": 4.04, \"k5\": 5.05, \"k6\": 6.07}",
    "{\"k1\": \"a\", \"k2\": \"b\", \"k3\": \"c\", \"k4\": \"d\", \"k5\": \"e\"}",
    "{\"k1\": true, \"k2\": false, \"k3\": null}",
    "{\"k1\": 10, \"k2\": 23.15, \"k3\": \"string \\\"\", \"k4\": true, \"k5\": null}",
    "{\"k1\": {\"inner_k1\": 123, \"inner_k2\": [1, 2, 3, 4]}}"
};

const char *invalid_object_strings[] = {
    "{\"k1\": 1,}",
    "{\"k1\": , \"k2\":1.01, \"k3\": 2.02}",
    "{\"k1\": \"a\", \"k2\":\"b\", \"k3\":\"c\", \"d, \"k5\": \"e\"}",
    "\"k1\": true, false, null}",
    "10, 23.15, \"string\", \"k1\": true, false, null}",
    "{,}",
    "{\"k1\": \\u000z}"
};



void test_object_parser(void)
{
    struct args arguments[] = {
        {NULL, NULL, NULL},
        {NULL, NULL, NULL},
        {NULL, NULL, NULL},
        {NULL, NULL, NULL}
    };

    JSON_OBJECT object = {NULL, NULL, NULL, JSON_VALUE_EMPTY};
    char *src = "\0";
    size_t offset = 0;
    uint8_t i;


    arguments[1].src = src;
    arguments[2].offset = &offset;
    arguments[3].object = &object;
    for (i = 0; i < 3; i++) {
        if (json_object_parse(arguments[i].object, arguments[i].src, arguments[i].offset) != JSON_INVALID_ARGS) {
            fprintf(stderr, "Parser didn't reject invalid args\n");
            exit(1);
        }
    }


    for (i = 0; i < sizeof(valid_object_strings)/sizeof(void*); i++) {
        offset = 0;
        
        if (json_object_parse(&object, valid_object_strings[i], &offset) != JSON_SUCCESS) {
            fprintf(stderr, "Failed to parse a valid object string\n");
            exit(1);
        }
        
        free(object.name);
        json_free_value(&object.value, object.value_type);
        json_object_free(&object.next);
    }
    

    for (i = 0; i < sizeof(invalid_object_strings)/sizeof(void*); i++) {
        offset = 0;
        
        if (json_object_parse(&object, invalid_object_strings[i], &offset) == JSON_SUCCESS) {
            fprintf(stderr, "Failed to reject invalid object string\n");
            exit(1);
        }
    }
}


void test_object_serializer(void)
{
    size_t i;
    
    for (i = 0; i < sizeof(valid_object_strings)/sizeof(void*); i++) {
        JSON_OBJECT *object = json_object_new();
        const char *src = valid_object_strings[i];
        char *dst = NULL;
        size_t len = 0, offset = 0;


        if (object->next != NULL || object->value != NULL || object->value_type != JSON_VALUE_EMPTY) {
            fprintf(stderr, "Failed to initialize object\n");
            exit(1);
            
        } else if (json_object_parse(object, src, &offset) != JSON_SUCCESS) {
            fprintf(stderr, "Failed to parse object\n");
            exit(2);
            
        } else if (json_object_serialize(object, &dst, &len) != JSON_SUCCESS ||
                strlen(src) != len ||
                strncmp(src, dst, len)) {
            fprintf(stderr,
                    "Expected (%li bytes): '%s'\n"
                    "Got      (%li bytes): '%s'\n",
                    strlen(src), src,
                    len, dst
            );
            
            exit(3);
        }

        json_object_free(&object);
    }
}


void test_object_set(void)
{
    JSON_OBJECT *obj = json_object_new();
    JSON_OBJECT *obj2 = NULL;
    JSON_ARRAY *array = NULL;
    JSON_STRING *string = NULL;
    JSON_NUMBER *number = NULL;
    JSON_LITERAL *literal = NULL;
    JSON_LITERAL *literal_overwrite = NULL;

    void *tmp, *tmp2;
    JSON_VALUE_TYPE vtype;


    if (obj == NULL) {
        fprintf(stderr, "Failed to create a object\n");
        exit(1);
    }

    
    /* Test object value */
    tmp = NULL;
    vtype = JSON_VALUE_INVALID;
    if ((obj2 = json_object_new()) == NULL) {
        fprintf(stderr, "Failed to create the object value\n");
        exit(2);

    } else if (json_object_set_object(obj, "key1", obj2) != JSON_SUCCESS ||
           json_object_get_value(obj, "key1", &tmp, &vtype) != JSON_SUCCESS ||
           tmp != obj2 || vtype != JSON_VALUE_OBJECT
    ) {
        fprintf(stderr, "Failed to set object value\n");
        exit(3);
    }

    /* Test array value */
    tmp = NULL;
    if ((array = json_array_new()) == NULL) {
        fprintf(stderr, "Failed to create an array\n");
        exit(4);
        
    } else if (json_object_set_array(obj, "key2", array) != JSON_SUCCESS ||
           json_object_get_value(obj, "key2", &tmp, &vtype) != JSON_SUCCESS ||
            tmp != array || vtype != JSON_VALUE_ARRAY
    ) {
        fprintf(stderr, "Failed to set array value\n");
        exit(5);
    }

    /* Test string value */
    tmp = NULL;
    if ((string = json_string_new()) == NULL) {
        fprintf(stderr, "Failed to create a string\n");
        exit(6);
        
    } else if (json_object_set_string(obj, "key3", string) != JSON_SUCCESS ||
           json_object_get_value(obj, "key3", &tmp, &vtype) != JSON_SUCCESS ||
            tmp != string || vtype != JSON_VALUE_STRING
    ) {
        fprintf(stderr, "Failed to set string value\n");
        exit(7);
    }
    
    /* Test number value */
    tmp = NULL;
    if ((number = json_number_new()) == NULL) {
        fprintf(stderr, "Failed to create a number\n");
        exit(8);
        
    } else if (json_object_set_number(obj, "key4", number) != JSON_SUCCESS ||
           json_object_get_value(obj, "key4", &tmp, &vtype) != JSON_SUCCESS ||
            tmp != number || vtype != JSON_VALUE_NUMBER
    ) {
        fprintf(stderr, "Failed to set number value\n");
        exit(9);
    }

    /* Test literal value */
    tmp = NULL;
    if ((literal = json_literal_new()) == NULL) {
        fprintf(stderr, "Failed to create a literal\n");
        exit(10);
        
    } else if (json_object_set_literal(obj, "key5", literal) != JSON_SUCCESS ||
           json_object_get_value(obj, "key5", &tmp, &vtype) != JSON_SUCCESS ||
            tmp != literal || vtype != JSON_VALUE_LITERAL
    ) {
        fprintf(stderr, "Failed to set literal value\n");
        exit(11);
    }

    /* Test overwrite */
    tmp = NULL;
    if ((literal_overwrite = json_literal_new()) == NULL) {
        fprintf(stderr, "Failed to create the second literal value\n");
        exit(12);
        
    }
    
    tmp2 = literal; /* literal before overwrite */
    if (json_object_set_literal(obj, "key5", literal_overwrite) != JSON_SUCCESS) {
        fprintf(stderr, "Failed to set overwrite literal\n");
        exit(13);
        
    } else if (json_object_get_value(obj, "key5", &tmp, &vtype) != JSON_SUCCESS ||
           tmp == tmp2) {
        fprintf(stderr, "Failed to overwrite member value: %p // %p\n", tmp, tmp2);
        exit(14);
    }
    
    
    /* test delete */
    if (json_object_delete_member(&obj, "key5") != JSON_SUCCESS ||
            json_object_get_value(obj, "key5", &tmp, &vtype) != JSON_INVALID_OBJECT_NAME) {
        fprintf(stderr, "Failed to delete memeber\n");
        exit(15);
    }
}


void test_object_copy(void)
{
    JSON_OBJECT *object_1 = json_object_new();
    JSON_OBJECT *object_2 = NULL;
    
    char *obj1_str, *obj2_str;
    size_t obj1_str_len = 0, obj2_str_len = 0;
    int status;

    if (object_1 == NULL) {
        fprintf(stderr, "Failed to create object\n");
        exit(1);

    } else if (json_object_set_raw(object_1, "key1", "[{\"inner\": 1}, {}, [], \"\", \"str\", 1234, 5678.90, true, false, null]") != JSON_SUCCESS ||
           json_object_set_raw(object_1, "key2", "{\"what\": 2, \"is\": {\"a\": null}, \"this\": []}") != JSON_SUCCESS) {
        fprintf(stderr, "failed to set object values\n");
        exit(2);

    } else if ((status = json_object_copy(object_1, &object_2)) != JSON_SUCCESS || object_2 == NULL) {
        fprintf(stderr, "Failed to copy object (%i)\n", status);
        exit(3);

    } else if (object_1 == object_2) {
        fprintf(stderr, "Copied pointer, not the content\n");
        exit(4);

    } else if ((status = json_object_compare(object_1, object_2)) != 0) {
        json_object_serialize(object_1, &obj1_str, &obj1_str_len);
        json_object_serialize(object_2, &obj2_str, &obj2_str_len);
        
        fprintf(stderr, "Failed to copy content (%i)\n"
                "Expected (type: %i, %lu bytes): %s\n"
                "Got (type: %i, %lu bytes):      %s\n",
                status,
                object_1->value_type, obj1_str_len, obj1_str,
                object_2->value_type, obj2_str_len, obj2_str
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
            test_object_parser();
            break;

        case 2:
            test_object_serializer();
            break;
            
        case 3:
            test_object_set();
            break;
            
        case 4:
            test_object_copy();
            break;
            
        default:
            fprintf(stderr, "Invalid test number");
            return 1;
    }
    
    return 0;
}
