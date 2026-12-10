#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stdint.h>

#include "json.h"


/* json_literal_parse(const char *src, size_t *offset, JSON_NUMBER *json_number) */

struct args {
    char *arg1;
    size_t *arg2;
    JSON_LITERAL *arg3;
};

struct literal {
    const char *src;
    JSON_LITERAL_VALUE value;
} literal_check[] = {
    {"true",    JSON_LITERAL_TRUE},
    {"false",   JSON_LITERAL_FALSE},
    {"null",    JSON_LITERAL_NULL}
};


const char *valid_literal_string[] = {"true", "false", "null"};


void test_literal_parser(void)
{
    char *src = "";
    size_t offset = 0;
    JSON_LITERAL json_value_type;
    
    struct args arguments[] = {
        {NULL, NULL, NULL},
        {NULL, NULL, NULL},
        {NULL, NULL, NULL},
        {NULL, NULL, NULL}
    };
    uint8_t i;
    
    
    arguments[1].arg1 = src;
    arguments[2].arg2 = &offset;
    arguments[3].arg3 = &json_value_type;
    for (i = 0; i < sizeof(arguments)/sizeof(struct args); i++) {
        if (json_literal_parse(arguments[i].arg3, arguments[i].arg1, arguments[i].arg2) != JSON_INVALID_ARGS) {
            fprintf(stderr, "Failed to reject invalid args\n");
            exit(1);
        }
    }

    for (i = 0; i < sizeof(literal_check)/sizeof(struct literal); i++) {
        JSON_LITERAL literal;
        size_t offset = 0;

        if (json_literal_parse(&literal, literal_check[i].src, &offset) != JSON_SUCCESS || literal.value != literal_check[i].value) {
            fprintf(stderr, "Failed to parse a valid literal\n");
            exit(2);
        }
    }

    
    for (i = 0; i < sizeof(valid_literal_string)/sizeof(void*); i++) {
        char tmp[6];
        uint8_t j, len = strlen(valid_literal_string[i]);
        JSON_LITERAL literal;

        /* Tests upper char */
        for (j = 0; j < len; j++) {
            size_t offset = 0;

            strncpy(tmp, valid_literal_string[i], 6);
            tmp[j] = tmp[j] + ('A' - 'a');

            if (json_literal_parse(&literal, tmp, &offset) == JSON_SUCCESS) {
                fprintf(stderr, "Parsed a invalid literal: %s", tmp);
                exit(1);
            }
        }
    }
}


void test_literal_serializer(void)
{
    uint8_t i;

    for (i = 0; i < sizeof(literal_check)/sizeof(struct literal); i++) {
        const char *src = literal_check[i].src;
        JSON_LITERAL json_literal;
        char *dst = NULL;
        size_t offset = 0, len = 0;


        if (json_literal_parse(&json_literal, src, &offset) != JSON_SUCCESS) {
            fprintf(stderr, "Failed to parse literal\n");
            exit(1);

        } else if (json_literal_serialize(&json_literal, &dst, &len) != JSON_SUCCESS ||
                strlen(dst) != strlen(src) ||
                strncmp(dst, src, len))
        {
            fprintf(stderr, "Failed to serialize literal\n");
            exit(1);
            
        }
    }
}


void test_literal_copy(void)
{
    JSON_LITERAL *literal_1 = json_literal_new();
    JSON_LITERAL *literal_2 = NULL;
        
    if (literal_1 == NULL) {
        fprintf(stderr, "Failed to create literal\n");
        exit(1);
    }
    
    literal_1->value = JSON_LITERAL_TRUE;
    if (json_literal_copy(literal_1, &literal_2) != JSON_SUCCESS || literal_2 == NULL) {
        fprintf(stderr, "Failed to copy literal\n");
        exit(2);

    } else if (literal_1 == literal_2) {
        fprintf(stderr, "Failed to copied pointer, not the contenta\n");
        exit(3);
        
    } else if (literal_1->value != literal_2->value) {
        fprintf(stderr, "Failed to copy literal content\n");
        exit(4);
    }
}


int main(int argc, char **argv)
{
    int test_number = 0;


    if (argc == 2)
        test_number = atoi(argv[1]);


    switch (test_number) {
        case 1:
            test_literal_parser();
            break;

        case 2:
            test_literal_serializer();
            break;
            
        case 3:
            test_literal_copy();
            break;
            
        default:
            fprintf(stderr, "Invalid test number");
            return 1;
    }
    
    return 0;
}
