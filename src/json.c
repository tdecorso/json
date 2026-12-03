#include "json.h"
#include "utf8.h"
#include <stdint.h>

typedef uint16_t u16;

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
        c = peek(p);
    }
}

static int parser_advance_cp(struct parser *p, utf8_char *out) {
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

static int json_string_init(json_string *s) {
    return array_init(s, sizeof(utf8_char), 4);
}

static int hex_value(char c) {
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    if (c >= '0' && c <= '9') return c - '0';
    return -1;
}

static int parser_hexdig(struct parser *p, u16 *out) {
    for (size_t i = 0; i < 4; i++) {
        char c = peek(p);
        int v = hex_value(c);
        if (v == -1) return 1;
        advance(p);
        *out = (*out << 4) | (v & 0xFF);
    }
    return 0;
}

static int is_simple_escape(utf8_char c, utf8_char *out) {
    switch (c) {
    case '"' : *out = 0x22; return 1;
    case '\\': *out = 0x5C; return 1;
    case '/' : *out = 0x2F; return 1;
    case 'b' : *out = 0x08; return 1;
    case 'f' : *out = 0x0C; return 1;
    case 'n' : *out = 0x0A; return 1;
    case 'r' : *out = 0x0D; return 1;
    case 't' : *out = 0x09; return 1;
    default: return 0;
    }
}

static int parser_string(struct parser *p, struct json_value *out) {
    advance(p);
    json_string s;
    json_string_init(&s);
    while (1) {
        utf8_char c;
        if (parser_advance_cp(p, &c)) return 1;
        if (c == '"') break;
        if (is_unescaped(c)) {
            if (array_push(&s, &c)) {
                utf8_string_free(&s);
                return 1;
            }
            continue;
        }
        if (c == 0x5C) {
            c = (utf8_char) peek(p);
            utf8_char decoded;
            if (is_simple_escape(c, &decoded)) {
                advance(p);
                if (array_push(&s, &decoded)) {
                    utf8_string_free(&s);
                    return 1;
                }
                continue;
            }
            if (c == 0x75) {
                advance(p);
                u16 hi = 0;
                if (parser_hexdig(p, &hi)) {
                    utf8_string_free(&s);
                    return 1;
                }
                utf8_char cp;
                if (hi < 0xD800 || hi > 0xDFFF) {
                    cp = (utf8_char) hi;
                    array_push(&s, &cp);
                    continue;
                }
                if (hi < 0xD800 || hi > 0xDBFF) {
                    utf8_string_free(&s);
                    return 1;
                }
                c = (utf8_char) peek(p);
                if (c != 0x5C) {
                    utf8_string_free(&s);
                    return 1;
                }
                advance(p);
                c = (utf8_char) peek(p);
                if (c != 0x75) {
                    utf8_string_free(&s);
                    return 1;
                }
                advance(p);
                u16 lo = 0;
                if (parser_hexdig(p, &lo)) {
                    utf8_string_free(&s);
                    return 1;
                }
                if (lo < 0xDC00 || lo > 0xDFFF) {
                    utf8_string_free(&s);
                    return 1;
                }
                cp = 0x10000 + (((utf8_char)(hi - 0xD800)) << 10) + (utf8_char)(lo - 0xDC00);
                array_push(&s, &cp);
                continue;
            }
        }
        utf8_string_free(&s);
        return 1;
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
