#include "json.h"
#include "json_utils.h"


JSON_STATUS json_parser(const char *src, void **value, JSON_VALUE_TYPE *value_type)
{
    size_t offset = 0;
    return json_parse_value(src, &offset, value, value_type);
}
