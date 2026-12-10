#ifndef __JSON_NUMBER_H__
#define __JSON_NUMBER_H__

#include <stdint.h>
#include "json.h"

uint64_t json_pow(uint8_t base, uint8_t exp);
int json_is_number(char c);
int json_is_number_end(char c);

#endif
