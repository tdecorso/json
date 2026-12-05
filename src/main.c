#include "json.h"

#include <string.h>
#include <stdio.h>
#include <stdlib.h>

int main(void) {
    const char *buffer = "{\"hello\": [1, 2.15, true], \"world 🌐\": null}";
    struct json_value v;
    if (json_value_parse(buffer, strlen(buffer), &v)) {
        printf("Error: could not parse json value.\n");
        return 1;
    }

    char *out;
    if (json_value_serialize(&v, &out, 1)) {
        printf("Error: could not serialize json value.\n");
    } else {
        printf("%s\n", out);
        free(out);
    }

    json_value_free(&v);
    return 0;
}
