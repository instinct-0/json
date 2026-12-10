#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stdint.h>
#include <math.h>

#include "json.h"
#include "json_number.h"

/* json_number_parse(const char *src, ssize_t *offset, JSON_NUMBER *json_number) */

struct string_int {
    const char *str;
    int64_t num;
    
} valid_int[] = {
    {"0", 0},
    {"1234", 1234},
    {"-1234", -1234},
    
    /* int64 limits */
    {"9223372036854775807", 9223372036854775807},
    {"-9223372036854775807", -9223372036854775807}
};

struct string_double {
    const char *str;
    double num;
    
} valid_double[] = {
    {"0.0", 0.0},
    {"1234.56", 1234.56},
    {"-1234.56", -1234.56},
    
    {"1234.56e5", 1234.56e5},
    {"1234.56e-5", 1234.56e-5},
    
    {"-1234.56e5", -1234.56e5},
    {"-1234.56e-5", -1234.56e-5},
    
    {"1.7976931348623157e+308", 1.7976931348623157e+308},
    {"-1.7976931348623157e+308", -1.7976931348623157e+308}
};

const char *invalid_numbers[] = {
    "invalid",
    "\"missing closure",
    "missing opening\"",
    
    /* int64_t overflow */
    "9223372036854775808",
    "-9223372036854775808",
    "19223372036854775808",
    "-19223372036854775808",
            
    "1234.ee",
    "-1234.ee",
    "1234.56ee",
    "-1234.56ee",
    "e1234.567",
    "e1234.567",
    "12345e12345-",
    "-",
    "--"

    "1234.EE",
    "-1234.EE",
    "1234.56EE",
    "-1234.56EE",
    "E1234.567",
    "E1234.567",
    "12345E12345-",

    /* Double overflow */
    "1.7976931348623159e+308",
    "-1.7976931348623159e+308",
    "1.7976931348623158e+318",
    "-1.7976931348623158e+318",

    "true",
    "false",
    "null",
    "{",
    "[",
    "}",
    "]",
    "\0",
    NULL
};




void test_number_parser(void)
{
    JSON_NUMBER json_number;
    size_t i, offset = 0;
    char c = 0;
    
    if (json_number_parse(NULL, NULL, NULL) != JSON_INVALID_ARGS ||
            json_number_parse(&json_number, NULL, NULL) != JSON_INVALID_ARGS ||
            json_number_parse(NULL, &c, NULL) != JSON_INVALID_ARGS ||
            json_number_parse(NULL, NULL, &offset) != JSON_INVALID_ARGS
    ) {
        fprintf(stderr, "Failed to reject invalid args\n");
        exit(1);
    }

    for (i = 0; i < sizeof(valid_int)/sizeof(struct string_int); i++) {
        const char *src_str = valid_int[i].str;
        int64_t src_num = valid_int[i].num;
        
        JSON_NUMBER json_number;
        size_t offset = 0;
        
        memset(&json_number.value, 0, 8);
        if (json_number_parse(&json_number, src_str, &offset) != JSON_SUCCESS ||
                *(int64_t*)&json_number.value != src_num)
        {
            fprintf(stderr, "Failed to parse '%s'\n"
                "\tExpected: '%lli'\n"
                "\tGot:      '%lli'\n",
                src_str,
                src_num,
                *(int64_t*)&json_number.value
            );

            exit(2);
        }
    }
    
    for (i = 0; i < sizeof(valid_double)/sizeof(struct string_double); i++) {
        const char *src_str = valid_double[i].str;
        /*double src_num = valid_double[i].num;*/
        
        JSON_NUMBER json_number;
        size_t offset = 0;
        
        memset(&json_number.value, 0, 8);
        if (json_number_parse(&json_number, src_str, &offset) != JSON_SUCCESS) {
            fprintf(stderr, "Failed to parse '%s': %.6f\n", src_str, *(double*)&json_number.value);
            exit(3);
        }
    }
    
    
    for (i = 0; i < sizeof(invalid_numbers)/sizeof(void*); i++) {
        JSON_NUMBER json_number;
        size_t offset = 0;

        if (json_number_parse(&json_number, invalid_numbers[i], &offset) == JSON_SUCCESS) {
            fprintf(stderr, "Failed to reject invalid number\n");
            exit(4);
        }
    }
}


void test_number_serializer(void)
{
    size_t i;
    
    for (i = 0; i < sizeof(valid_int)/sizeof(struct string_int); i++) {
        JSON_NUMBER *json_number = json_number_new();
        const char *src = valid_int[i].str;
        char *dst = NULL;
        size_t len, offset = 0;

        
        if (json_number == NULL) {
            fprintf(stderr, "Failed to create a json_number\n");
            exit(1);
            
        } else if (json_number_parse(json_number, src, &offset) != JSON_SUCCESS) {
            fprintf(stderr, "Failed to parse number\n");
            exit(2);

        } else if (json_number_serialize(json_number, &dst, &len) != JSON_SUCCESS ||
                strlen(src) != len ||
                strncmp(src, dst, len))
        {
            fprintf(stderr,
                    "Failed to serialize int64 number\n"
                    "\tSource (%lli): '%s'\n"
                    "\tResult:        '%s'\n",
                    valid_int[i].num, valid_int[i].str,
                    dst
            );
            exit(3);
        }
        
        json_number_free(&json_number);
    }


    for (i = 0; i < sizeof(valid_double)/sizeof(struct string_double); i++) {
        JSON_NUMBER tmp_number, *json_number = json_number_new();
        const char *src = valid_double[i].str;
        char *dst = NULL;
        size_t len, offset = 0;
        double v1, v2;


        if (json_number == NULL) {
            fprintf(stderr, "Failed to create a json_number\n");
            exit(4);

        } else if (json_number_parse(json_number, src, &offset) != JSON_SUCCESS) {
            fprintf(stderr, "Failed to parse number\n");
            exit(5);
        }

        offset = 0;
        if (json_number_serialize(json_number, &dst, &len) != JSON_SUCCESS ||
                json_number_parse(&tmp_number, dst, &offset) != JSON_SUCCESS) {
            fprintf(stderr,
                    "Failed to serialize double number\n"
                    "\tSource (%g): '%s'\n"
                    "\tResult (%g): '%s'\n",
                    valid_double[i].num, valid_double[i].str,
                    *(double*)&tmp_number.value, dst
            );
            exit(6);
        }

        v1 = *(double*)&tmp_number.value;
        v2 = *(double*)&json_number->value;
        if (v1 != 0 && v2 != 0 && v1 != v2 && fabs(v1 - v2) < JSON_DOUBLE_EPSILON) {
            fprintf(stderr, "Check difference: %g - %g = %g\n", v1, v2, v1 - v2);
            exit(7);
        }

        json_number_free(&json_number);
    }
}


void test_number_set(void)
{
    int64_t int_values[] = {1234, 5678, 9012, -1234, -5678, -9012};
    double double_values[] = {1234.567, 5678.7e10, 9012.345e7, -1234.567, -5678.78e10, -9012.345e7};
    uint8_t i;

    
    for (i = 0; i < sizeof(int_values)/sizeof(int64_t); i++) {
        JSON_NUMBER *json_number = json_number_new();
        
        if (json_number == NULL) {
            fprintf(stderr, "Failed to create a number\n");
            exit(1);
            
        } else if (json_number_set_int64(json_number, int_values[i]) != JSON_SUCCESS ||
               *(int64_t*)&json_number->value != int_values[i]) {
            fprintf(stderr, "Failed to set int64 value\n");
            exit(1);
            
        } else if (json_number->type != JSON_NUMBER_INT64) {
            fprintf(stderr, "Failed to mark number as int\n");
            exit(1);
        }
        
        json_number_free(&json_number);
    }

    
    for (i = 0; i < sizeof(double_values)/sizeof(double); i++) {
        JSON_NUMBER *json_number = json_number_new();
        
        if (json_number == NULL) {
            fprintf(stderr, "Failed to create a number\n");
            exit(1);
            
        } else if (json_number_set_double(json_number, double_values[i]) != JSON_SUCCESS ||
               *(double*)&json_number->value != double_values[i]) {
            fprintf(stderr, "Failed to set double value\n");
            exit(1);
            
        } else if (json_number->type != JSON_NUMBER_DOUBLE) {
            fprintf(stderr, "Failed to mark number as double\n");
            exit(1);
        }
        
        json_number_free(&json_number);
    }
}


void test_number_copy(void)
{
    JSON_NUMBER *number_1 = json_number_new();
    JSON_NUMBER *number_2 = NULL;


    if (number_1 == NULL) {
        fprintf(stderr, "Failed to create string\n");
        exit(1);
    }
    
    if (json_number_set_int64(number_1, -29385) != JSON_SUCCESS) {
        fprintf(stderr, "Failed to set number\n");
        exit(2);

    } else if (json_number_copy(number_1, &number_2) != JSON_SUCCESS || number_2 == NULL) {
        fprintf(stderr, "Failed to copy number\n");
        exit(3);
        
    } else if (number_1 == number_2) {
        fprintf(stderr, "Copied pointer, not the content\n");
        exit(4);

    } else if (json_number_compare(number_1, number_2) != 0) {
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
            test_number_parser();
            break;

        case 2:
            test_number_serializer();
            break;
            
        case 3:
            test_number_set();
            break;
            
        case 4:
            test_number_copy();
            break;
            
        default:
            fprintf(stderr, "Invalid test number");
            return 1;
    }
    
    return 0;
}
