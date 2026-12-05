#ifndef H_JSON
#define H_JSON

#include "utf8.h"

#ifndef JSON_MAX_DEPTH
#define JSON_MAX_DEPTH 2000
#endif

enum json_type {
    JSON_TYPE_NULL,
    JSON_TYPE_BOOL,
    JSON_TYPE_NUMBER,
    JSON_TYPE_STRING,
    JSON_TYPE_ARRAY,
    JSON_TYPE_OBJECT,
};

typedef utf8_string  json_string;
typedef struct array json_array;
typedef struct array json_object;

struct json_value {
    enum json_type type;
    union {
        int boolean;
        double number;
        json_string string;
        json_array array;
        json_object object;
    } as;
};

int json_value_parse(const char* buffer, size_t len, struct json_value *out);
void json_value_free(struct json_value *v);

int json_value_serialize(const struct json_value *v, char **out, int pretty);

#endif // H_JSON
