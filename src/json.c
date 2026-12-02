#include "json.h"
#include "utf8.h"

struct json_member {
    json_string key;
    struct json_value value;
};

struct parser {
    const char* start;
    const char* cur;
    const char* end;
    size_t line;
    size_t col;
};

static int at_end(struct parser *p) {
    return p->cur >= p->end;
}

static char peek(struct parser *p) {
    return at_end(p) ? '\0' : *p->cur;
}

static void advance(struct parser *p) {
    char c = peek(p);
    if (c == '\0') return;
    if (c == '\n') {
        p->line++;
        p->col = 0;
    }
    p->col++;
    p->cur++;
}

static void skip_ws(struct parser *p) {
    char c = peek(p);
    while (c == 0x20 || c == 0x09 || c == 0x0A || c == 0x0D) {
        advance(p);
    }
}

static int parser_utf8_cp(struct parser *p, utf8_char *out) {
    size_t at = (size_t) (p->cur - p->start);
    size_t before = at;
    size_t len = (size_t) (p->end - p->start);
    if (utf8_decode(p->start, len, &at, out)) return 1;
    if (*out == '\n') {
        p->line++;
        p->col = 0;
    }
    p->cur += (at - before);
    p->col++;
    return 0;
}

static int is_unescaped(utf8_char c) {
    return (c >= 0x20 && c <= 0x21) ||
           (c >= 0x23 && c <= 0x5B) ||
           (c >= 0x5D && c <= 0x10FFFF);
}

static int json_string_push(json_string *s, utf8_char *c) {
    return array_push(s, c);
}

static int json_string_init(json_string *s) {
    return array_init(s, sizeof(utf8_char), 4);
}

static int parser_string(struct parser *p, struct json_value *out) {
    advance(p);
    json_string s;
    json_string_init(&s);
    while (1) {
        utf8_char c;
        if (parser_utf8_cp(p, &c)) return 1;
        if (c == '"') break;
        if (is_unescaped(c)) {
            if (json_string_push(&s, &c)) {
                utf8_string_free(&s);
                return 1;
            }
        }
    }
    out->type = JSON_TYPE_STRING;
    out->as.string = s;
    return 0;
}

static int parser_parse(struct parser *p, struct json_value *out) {
    char c = peek(p);
    switch (c) {
    case '"': return parser_string(p, out);
    default: break;
    }
    return 1;
}

int json_value_parse(const char* buffer, size_t len, struct json_value *out) {
    if ((len && !buffer) || !out) return 1;
    struct parser p = {.start = buffer, .cur = buffer, .end = buffer + len, .line = 1, .col = 0};
    skip_ws(&p);
    if (parser_parse(&p, out)) return 1;
    skip_ws(&p);
    if (!at_end(&p)) return 1;
    return 0;
}

void json_value_free(struct json_value *v) {
    if (!v) return;
    if (v->type == JSON_TYPE_STRING) {
        utf8_string_free(&v->as.string);
    }
}
