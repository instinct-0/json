#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <errno.h>

#include "json.h"
#include "json_number.h"
#include "json_utils.h"


#define INT64_MAX_DIGITS 19 /* 9223372036854775807 */
#define DEBUG 1

const JSON_NUMBER initalized_number = {
    {0, 0, 0, 0, 0, 0, 0, 0},
    JSON_NUMBER_INT64
};


/**
 * @brief Checks is #p c is a number.
 * RFC says:
 *
 *      number = [ minus ] int [ frac ] [ exp ]
 *      decimal-point = %x2E    ; .
 *      digit1-9 = %x31-39      ; 1-9
 *      e = %x65 / %x45         ; e E
 *
 *      exp = e [ minus / plus ] 1\*DIGIT
 *      frac = decimal-point 1\*DIGIT
 *      int = zero / ( digit1-9 \*DIGIT )
 *
 *      minus = %x2D            ; -
 *      plus = %x2B             ; +
 *      zero = %x30             ; 0
 *
 * @param c Byte to be checked.
 * @return If it's a number 1, otherwise 0.
 */
int json_is_number(char c)
{
    return c == '.' || IS_NUMBER(c) || (c == 'e' || c == 'E') || (c == '-' || c == '+');
}


/**
 * @brief Checks if the number has ended.
 */
int json_is_number_end(char c)
{
    return c == '}' || c == ']' || c == ',' || c == '\0';
}


/**
 * @brief Get power
 * @note I'm using this to convert a string to a integer and int to string.
 */
uint64_t json_pow(uint8_t base, uint8_t exp)
{
    uint64_t result = 1;
    
    for (; exp > 0; exp--)
        result *= base;
        
    return result;
}


/**
 * @brief Create a new JSON number
 */
JSON_NUMBER *json_number_new(void)
{
    JSON_NUMBER *json_number = json_malloc(sizeof(JSON_NUMBER));
    
    if (json_number == NULL)
        return NULL;

    *json_number = initalized_number;
    return json_number;
}


/**
 * @brief Set a int64\_t in @p json_number .
 *
 * @param json_number JSON number.
 * @param value int64_t value.
 * @return If success JSON\_SUCCESS, otherwise check ret value.
 */
JSON_STATUS json_number_set_int64(JSON_NUMBER *json_number, int64_t value)
{
    if (json_number == NULL)
        return JSON_INVALID_ARGS;
    
    *(int64_t*)&json_number->value = value;
    json_number->type = JSON_NUMBER_INT64;
    return JSON_SUCCESS;
}


/**
 * @brief Set a int64\_t in @p json_number .
 *
 * @param json_number JSON number.
 * @param value double value.
 * @return If success JSON\_SUCCESS, otherwise check ret value.
 */
JSON_STATUS json_number_set_double(JSON_NUMBER *json_number, double value)
{
    if (json_number == NULL)
        return JSON_INVALID_ARGS;
    
    *(double*)&json_number->value = value;
    json_number->type = JSON_NUMBER_DOUBLE;
    return JSON_SUCCESS;
}


/**
 * @brief Parse JSON number.
 *
 * @param json_number JSON number.
 * @param[in] src String to be parsed.
 * @param[out] offset Address to the starting string offset.
 * @return If success returns JSON\_SUCCESS, otherwise check the ret value.
 */
JSON_STATUS json_number_parse(JSON_NUMBER *json_number, const char *src, size_t *offset)
{
    uint8_t number[25];
    size_t starting_offset, i;
    uint8_t is_negative = 0, frac_found = 0, exp_found = 0, exp_signal_found = 0;
    char current_char;

    
    if (src == NULL || offset == NULL || json_number == NULL)
        return JSON_INVALID_ARGS;
    
    else if ((current_char = *(src + *offset)) == '\0' || (current_char != '-' && !IS_NUMBER(current_char)))
        return JSON_INVALID_NUMBER;


#ifdef DEBUG
    printf("[DEBUG] Number parsing: '%s'\n", src + *offset);
#endif
    
    starting_offset = *offset;
    if (*(src + *offset) == '-') {
        is_negative = 1;
        (*offset)++;
    }

    /**
     * My loop is simple, runs counting and saving the digits in the ""number" variable until the it ends or an error occurs.
     * Every char is converted to number (c - 0x30) before being stored in "number[i]"
     * - int64\_t can't have more than 19 digits and can't exceed INT64_MAX
     * - double ... I'll use stdlib to convert :(
     */
    *json_number = initalized_number;
    for (i = 0; i <= 25; i++, (*offset)++) {
        uint8_t last_char = i > 0 ? *(src + (*offset) - 1) : 0;
        current_char = *(src + *offset);

        if (*offset == SIZE_MAX)
            return JSON_TOO_BIG;

        if (i > 0 && json_is_number_end(current_char))
            break;

        /* RFC: Leading zeros are not allowed. */
        if ((i == 1 && number[0] == 0 && current_char == '0') || json_is_number(current_char) == 0)
            return JSON_INVALID_NUMBER;

        /* It's int64_t until ... */
        if (json_number->type == JSON_NUMBER_INT64) {
            if (current_char == '.' || current_char == 'e' || current_char == 'E') {
                json_number->type = JSON_NUMBER_DOUBLE;

            } else if (!(current_char >= '0' && current_char <= '9') || i == 19) { /* int64_t limits */
                return JSON_INVALID_NUMBER;
            }
        }

        if (json_number->type == JSON_NUMBER_DOUBLE) {
            /* Lets """double""" (xD) check
             * RFC:
             * number = [ minus ] int [ frac ] [ exp ]
             * frac = decimal-point 1*DIGIT
             * exp = e [ minus / plus ] 1*DIGIT
             * int = zero / ( digit1-9 *DIGIT )
             *
             * digit1-9 = %x31-39         ; 1-9
             * e = %x65 / %x45            ; e E
             */
            
            if (i == 24)
                return JSON_DOUBLE_TOO_BIG;
            
            if (current_char == '.') {
                /* there's a single decimal point MUST followed by a digit */
                if (frac_found || !(last_char >= '0' && last_char <= '9'))
                    return JSON_INVALID_NUMBER;
                frac_found = 1;
                
            } else if (current_char == 'e' || current_char == 'E') {
                /* there's a single "e" that MUST follows and be followed by a digit or zero */
                if (exp_found || !(last_char >= '0' && last_char <= '9'))
                    return JSON_INVALID_NUMBER;
                exp_found = 1;
                
            } else if (current_char == '+' || current_char == '-') {
                /* there's a single sign that must be followed by 'e' or 'E' */
                if (exp_signal_found || (last_char != 'e' && last_char != 'E'))
                    return JSON_INVALID_NUMBER;
                exp_signal_found = 1;
            }

            continue; /* I'll convert using strtod() */
        }

        number[i] = current_char - 0x30;
    } /* loop */

    if (json_number->type == JSON_NUMBER_INT64) {
        /**
         * Converts the bytes to a real int64.
         * If it got 19 digits, the limit will be checked by index
         * https://www.bbc.co.uk/bitesize/guides/zsnbr82/revision/3
         */
        const uint8_t int64_limit[19] = {
            9, 2, 2, 3, 3, 7, 2, 0, 3, 6,
            8, 5, 4, 7, 7, 5, 8, 0, 7
        };
        uint64_t *value = (uint64_t*)&json_number->value;
        uint8_t ndigits = i, check_limit = (ndigits == 19);

        for (i = 0; ndigits > 0; i++, ndigits--) {
            uint64_t n = number[i]*json_pow(10, ndigits - 1);

            if (check_limit && number[i] > int64_limit[i])
                /* Damn, that's a big number */
                return JSON_INVALID_NUMBER;

            *value += (is_negative ? ~n + 1 : n);
        }
    } else {
        /**
         * I didn't reflect long enough to think on how to convert it
         */
        double value = *(double*)&json_number->value = strtod(src + starting_offset, NULL);

        if (errno == ERANGE || !isfinite(value))
            return JSON_INVALID_NUMBER;
    }

    return JSON_SUCCESS;
}


/**
 * @brief Serialize JSON number.
 */
JSON_STATUS json_number_serialize(JSON_NUMBER *json_number, char **dst, size_t *len)
{
    if (json_number == NULL || dst == NULL || len == NULL)
        return JSON_INVALID_ARGS;

    if (json_number->type == JSON_NUMBER_INT64) {
        uint8_t number[INT64_MAX_DIGITS];
        int64_t is_negative, value = *(int64_t*)&json_number->value;
        int64_t sum = 0;
        uint8_t ndigits, i;

        is_negative = value < 0;
        value = is_negative ? ~value + 1 : value;
        for (ndigits = 0; sum < value; ndigits++) {
            int64_t power = json_pow(10, ndigits);
            uint8_t current_value = ((value - sum) % json_pow(10, ndigits + 1))/power;

            sum += current_value*power;
            number[ndigits] = current_value + 0x30;
        }

        if (ndigits == 0) {
            if ((*dst = json_malloc(2)) == NULL)
                return JSON_OOM;

            (*dst)[0] = '0';
            (*dst)[1] = '\0';
            *len = 1;

            return JSON_SUCCESS;
        }
        
        if ((*dst = json_malloc(ndigits + (is_negative ? 1 : 0))) == NULL)
            return JSON_OOM;
        
        
        for (i = 0; i < ndigits; i++) {
            uint8_t dst_index = i + (is_negative ? 1 : 0);
            uint8_t src_index = ndigits - i - 1;

            (*dst)[dst_index] = number[src_index];
        };

        if (is_negative)
            (*dst)[0] = '-';

        *len = ndigits + (is_negative ? 1 : 0);
        (*dst)[ndigits + (is_negative ? 1 : 0)] = 0;

    } else {
        /** Once again I'll use the std to convert :( */
        if ((*dst = json_malloc(24)) == NULL)
            return JSON_OOM;

        if (snprintf(*dst, 24, "%g", *(double*)&json_number->value) > 24) {
            free(*dst);
            *dst = NULL;
            return JSON_DOUBLE_TOO_BIG;
        }

        *len = strlen(*dst);
    }

    return JSON_SUCCESS;
}


/**
 * @brief Creates a JSON number copy.
 */
JSON_STATUS json_number_copy(JSON_NUMBER *json_number, JSON_NUMBER **dst)
{
    if (json_number == NULL || dst == NULL)
        return JSON_INVALID_ARGS;
    
    else if ((*dst = json_number_new()) == NULL)
        return JSON_OOM;

    (*dst)->type = json_number->type;
    *(uint64_t*)&(*dst)->value = *(uint64_t*)&json_number->value;
    
    return JSON_SUCCESS;
}


/**
 * @brief Compare JSON numbers.
 *
 * @return If equals 0, otherwise 1.
 */
int json_number_compare(JSON_NUMBER *json_number1, JSON_NUMBER *json_number2)
{
#ifdef DEBUG
    char *s1, *s2;
    size_t s1_len = 0, s2_len = 0;
#endif
    
    if (json_number1 == NULL || json_number2 == NULL || json_number1->type != json_number2->type)
        return 1;
    
#ifdef DEBUG
    json_number_serialize(json_number1, &s1, &s1_len);
    json_number_serialize(json_number2, &s2, &s2_len);
    
    printf("[DEBUG] Comparing numbers (%s):\n"
        "\t>%s\n"
        "\t>%s\n",
        json_number1->type == JSON_NUMBER_DOUBLE ? "double" : "int64",
        s1, s2
    );
    
    free(s1);
    free(s2);
#endif

    return json_number1->type == JSON_NUMBER_DOUBLE ?
        fabs(*(double*)&json_number2->value - *(double*)json_number2->value) > JSON_DOUBLE_EPSILON :
        *(int64_t*)&json_number1->value != *(int64_t*)&json_number2->value;
}


/**
 * @brief Free JSON number.
 *
 * @param json_number JSON number to be freed.
 */
void json_number_free(JSON_NUMBER **json_number)
{
    if (json_number == NULL || *json_number == NULL)
        return;

    free(*json_number);
    *json_number = NULL;
}
