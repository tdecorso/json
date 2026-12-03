#include "json.h"

#include <string.h>
#include <stdio.h>
#include <stdlib.h>

int main(void) {
    const char *buffer = "\"\\uD834\\uDD1E\"";
    struct json_value v;
    if (json_value_parse(buffer, strlen(buffer), &v)) {
        printf("Error: could not parse json value.\n");
        return 1;
    }

    if (v.type == JSON_TYPE_STRING) {
        char *out;
        if (utf8_string_serialize(&v.as.string, &out)) {
            json_value_free(&v);
        } else {
            printf("%s\n", out);
            free(out);
        }
    }

    json_value_free(&v);
    return 0;
}
