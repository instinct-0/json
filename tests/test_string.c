#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stdint.h>

#include "json.h"
#include "json_string.h"
#include "json_utils.h"


char *valid_string[] = {
    "\"\"",
    "\"This is a valid string \\\\u0041 \"",
    "\"Unicoded string \\uffff\"",
    "\"Unicoded string \\uFFFF\"",
    "\"Not unicode \\\\uqqqq\"",
    "\"Also not unicode \\\\u00F\"",
    "\"Escaping \\r\\t\\n\\uafaf\"",
    "\"A bit more escaping \\\\\\b\\f\\n\\r\\t\\\"\"",
    "\"\""
};

char *invalid_string[] = {
    "\"missing closure",
    "missing opening\"",
    "\"Invalid unicode \\ua\"",
    "\"Invalid unicode \\uabc\"",
    "\"Invalid unicode \\uabcq\"",
    "invalid",
    "\"back bar \\",
    "1234",
    "-1234",
    "true",
    "false",
    "null",
    "{",
    "[",
    "}",
    "]",
    "\0"
};



void test_string_parser(void)
{
    uint8_t i;

    
    for (i = 0; i <= 0x7f; i++) {
        JSON_STRING json_string = {NULL, 0};
        uint8_t bytes[2] = {0, 0};
        size_t offset = 0;
        
        bytes[0] = i;
        if (i != '"' && json_string_parse(&json_string, (char*)&bytes, &offset) != JSON_INVALID_STRING) {
            fprintf(stderr, "Failed to reject invalid string byte\n");
            exit(1);
        }
    }
    
    for (i = 0; i < sizeof(valid_string)/sizeof(void*); i++) {
        JSON_STRING *json_string = json_string_new();
        char *src = valid_string[i];
        size_t offset = 0, src_len = strlen(src);
        
        if (json_string == NULL) {
            fprintf(stderr, "Failed to create a new string\n");
            exit(2);
            
        } else if (json_string->value != NULL || json_string->len != 0) {
            fprintf(stderr, "Failed to initialize string\n");
            exit(3);
            
        } else if (json_string_parse(json_string, src, &offset) != JSON_SUCCESS) {
            fprintf(stderr, "Failed to parse a valid string\n");
            exit(4);
            
        } else if (json_string->len != src_len - 2) {
            fprintf(stderr, "Failed to set string length:\n"
                "Expected: %lu\n"
                "Got:      %lu\n",
                src_len, json_string->len);
            exit(5);
            
        } else if (offset != src_len) {
            fprintf(stderr, "Failed to set offset\n");
            exit(7);
        }
        
        json_string_free(&json_string);
    }
    
    
    for (i = 0; i < sizeof(invalid_string)/sizeof(void*); i++) {
        JSON_STRING *json_string = json_string_new();
        size_t offset = 0;
        
        if (json_string_parse(json_string, invalid_string[i], &offset) == JSON_SUCCESS) {
            fprintf(stderr, "Failed to reject a invalid string: '%s'\n", invalid_string[i]);

            json_string_free(&json_string);
            exit(8);
        }
        
        json_string_free(&json_string);
    }
}


void test_string_serialize(void)
{
    const char *tests[] = {
        "\"Stringing on\"",
        "\"Escaping on \\b \\f \\n \\r \\t \\u0041 \\\\ \\\"\"", /* \\ \" */
        "\"\""
    };
    uint8_t i;

    
    for (i = 0; i < sizeof(tests)/sizeof(void*); i++) {
        JSON_STRING json_string = {NULL, 0};
        const char *test = tests[i];
        char *result = NULL;
        size_t result_len = 0;
        size_t offset = 0;


        if (json_string_parse(&json_string, test, &offset) != JSON_SUCCESS) {
            fprintf(stderr, "Failed to parse string\n");
            exit(1);
            
        } else if (json_string_serialize(&json_string, &result, &result_len) != JSON_SUCCESS ||
            strlen(test) != result_len ||
            strncmp(test, result, result_len)
        ) {
            fprintf(stderr,
                "Failed to serialize string\n"
                "\tExpected (%li bytes): '%s'\n"
                "\tResult (%li bytes):   '%s'\n"
                "\tjson_string.value:     '%s'\n",
                    strlen(test), test,
                    result_len, result,
                    json_string.value
            );
            free(json_string.value);
            free(result);
            exit(1);
        }

        free(json_string.value);
        free(result);
    }
}


void test_string_set(void)
{
    JSON_STRING *json_string = json_string_new();
    const char *test = "This is my test";


    if (json_string_set(json_string, test) != JSON_SUCCESS ||
            strncmp(test, json_string->value, json_string->len) != 0
    ) {
        fprintf(stderr, "Invalid string set\n");
        exit(1);
        
    } else if (strlen(test) != json_string->len) {
        fprintf(stderr, "Invalid string lenght\n");
        exit(2);
    }
    
    json_string_free(&json_string);
}


void test_string_copy(void)
{
    JSON_STRING *string_1 = json_string_new();
    JSON_STRING *string_2 = NULL;
        

    if (string_1 == NULL) {
        fprintf(stderr, "Failed to create string\n");
        exit(1);
    }
    
    if (json_string_set(string_1, "omg") != JSON_SUCCESS) {
        fprintf(stderr, "Failed to set string\n");
        exit(2);

    } else if (json_string_copy(string_1, &string_2) != JSON_SUCCESS || string_2 == NULL) {
        fprintf(stderr, "Failed to copy string\n");
        exit(3);
        
    } else if (string_1 == string_2) {
        fprintf(stderr, "Copied pointer, not the content\n");
        exit(4);
        
    } else if (json_string_compare(string_1, string_2) != 0) {
        fprintf(stderr, "Failed to copy content\n");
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
            test_string_parser();
            break;
            
        case 2:
            test_string_serialize();
            break;
            
        case 3:
            test_string_set();
            break;
            
        case 4:
            test_string_copy();
            break;

        default:
            fprintf(stderr, "Invalid test number");
            return 1;
    }
    
    return 0;
}
