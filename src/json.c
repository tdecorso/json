#include "json.h"
#include "array.h"
#include "utf8.h"

#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <stdlib.h>

typedef uint16_t u16;
typedef uint32_t u32;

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
    size_t depth;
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
    if (json_string_init(&s)) return 1;
    while (1) {
        utf8_char c;
        if (parser_advance_cp(p, &c)) {
            utf8_string_free(&s);
            return 1;
        }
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
                    if (array_push(&s, &cp)) {
                        utf8_string_free(&s);
                        return 1;
                    }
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
                if (array_push(&s, &cp)) {
                    utf8_string_free(&s);
                    return 1;
                }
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

static int is_digit1_9(char c) {
    return c >= '1' && c <= '9';
}

static int is_digit(char c) {
    return c >= '0' && c <= '9';
}

static int parser_number(struct parser *p, struct json_value *out) {
    const char *start = p->cur;
    char c = peek(p);
    if (c == '-') {
        advance(p);
        c = peek(p);
    }
    if (c == '0') {
        advance(p);
        c = peek(p);
    } else if (is_digit1_9(c)) {
        advance(p);
        c = peek(p);
        while (is_digit(c)) {
            advance(p);
            c = peek(p);
        }
    } else return 1;
    if (c == '.') {
        advance(p);
        c = peek(p);
        if (!is_digit(c)) return 1;
        while (is_digit(c)) {
            advance(p);
            c = peek(p);
        }
    }
    if (c == 'e' || c == 'E') {
        advance(p);
        c = peek(p);
        if (c == '+' || c == '-') {
            advance(p);
            c = peek(p);
        }
        if (!is_digit(c)) return 1;
        while (is_digit(c)) {
            advance(p);
            c = peek(p);
        }
    }
    size_t len = (size_t) (p->cur - start);
    if (len > 63) return 1;
    char buf[64] = {0};
    memcpy(buf, start, len);
    buf[63] = '\0';
    out->type = JSON_TYPE_NUMBER;
    out->as.number = strtod(buf, NULL);
    return 0;
}

static int parser_literal(struct parser *p, const char *literal, size_t len, struct json_value *out) {
    for (size_t i = 0; i < len; i++) {
        char c = peek(p);
        if (c != literal[i]) return 1;
        advance(p);
    }
    if (literal[0] == 'n') {
        out->type = JSON_TYPE_NULL;
        return 0;
    }
    out->type = JSON_TYPE_BOOL;
    out->as.boolean = literal[0] == 't';
    return 0;
}

static int parser_value(struct parser *p, struct json_value *out);

static int parser_array(struct parser *p, struct json_value *out) {
    if (p->depth >= JSON_MAX_DEPTH) return 1;
    if (array_init(&out->as.array, sizeof(struct json_value), 4)) return 1;
    p->depth++;
    advance(p);
    skip_ws(p);
    char c = peek(p);
    if (c == ']') {
        advance(p);
        p->depth--;
        out->type = JSON_TYPE_ARRAY;
        return 0;
    }

    while (1) {
        struct json_value v;
        if (parser_value(p, &v)) goto fail;
        if (array_push(&out->as.array, &v)) {
            json_value_free(&v);
            goto fail;
        }
        skip_ws(p);
        c = peek(p);
        if (c == ']') {
            advance(p);
            p->depth--;
            out->type = JSON_TYPE_ARRAY;
            return 0;
        }
        if (c != ',') goto fail;
        advance(p);
        skip_ws(p);
    }

fail:
    for (u32 i = 0; i < out->as.array.count; i++) {
        json_value_free(array_at(&out->as.array, i));
    }
    array_free(&out->as.array);
    p->depth--;
    return 1;
}

static int parser_member(struct parser *p, struct json_member *out) {
    struct json_member m = {0};
    struct json_value v;
    skip_ws(p);
    if (parser_value(p, &v)) return 1;
    if (v.type != JSON_TYPE_STRING) {
        json_value_free(&v);
        return 1;
    }
    m.key = v.as.string;
    skip_ws(p);
    if (peek(p) != ':') {
        array_free(&m.key);
        return 1;
    }
    advance(p);
    skip_ws(p);
    if (parser_value(p, &v)) {
        array_free(&m.key);
        return 1;
    }
    m.value = v;
    *out = m;
    return 0;
}

static void member_free(struct json_member *m) {
    utf8_string_free(&m->key);
    json_value_free(&m->value);
}

static int parser_object(struct parser *p, struct json_value *out) {
    if (p->depth >= JSON_MAX_DEPTH) return 1;
    if (array_init(&out->as.object, sizeof(struct json_member), 4)) return 1;
    p->depth++;
    advance(p);
    skip_ws(p);
    char c = peek(p);
    if (c == '}') {
        advance(p);
        p->depth--;
        out->type = JSON_TYPE_OBJECT;
        return 0;
    }

    while (1) {
        struct json_member m;
        if (parser_member(p, &m)) goto fail;
        if (array_push(&out->as.object, &m)) {
            member_free(&m);
            goto fail;
        }
        skip_ws(p);
        c = peek(p);
        if (c == '}') {
            advance(p);
            p->depth--;
            out->type = JSON_TYPE_OBJECT;
            return 0;
        }
        if (c != ',') goto fail;
        advance(p);
        skip_ws(p);
    }

fail:
    for (u32 i = 0; i < out->as.object.count; i++) {
        member_free(array_at(&out->as.object, i));
    }
    array_free(&out->as.object);
    p->depth--;
    return 1;
}

static int parser_value(struct parser *p, struct json_value *out) {
    char c = peek(p);
    switch (c) {
    case '"': return parser_string(p, out);
    case '-':
    case '0': return parser_number(p, out);
    case 'n': return parser_literal(p, "null",  4, out);
    case 't': return parser_literal(p, "true",  4, out);
    case 'f': return parser_literal(p, "false", 5, out);
    case '[': return parser_array(p, out);
    case '{': return parser_object(p, out);
    default: break;
    }
    if (is_digit1_9(c)) return parser_number(p, out);
    return 1;
}

int json_value_parse(const char* buffer, size_t len, struct json_value *out) {
    if ((len && !buffer) || !out) return 1;
    struct parser p = {.start = buffer, .cur = buffer, .end = buffer + len, .line = 1, .col = 0};
    skip_ws(&p);
    if (parser_value(&p, out)) return 1;
    skip_ws(&p);
    if (!at_end(&p)) {
        json_value_free(out);
        return 1;
    }
    return 0;
}

void json_value_free(struct json_value *v) {
    if (!v) return;
    switch (v->type) {
    case JSON_TYPE_STRING: {
        utf8_string_free(&v->as.string);
        break;
    }
    case JSON_TYPE_ARRAY: {
        for (u32 i = 0; i < v->as.array.count; i++) {
            json_value_free(array_at(&v->as.array, i));
        }
        array_free(&v->as.array);
        break;
    }
    case JSON_TYPE_OBJECT: {
        for (u32 i = 0; i < v->as.object.count; i++) {
            member_free(array_at(&v->as.object, i));
        }
        array_free(&v->as.object);
        break;
    }
    default: break;
    }
}

static size_t escaped_len(utf8_char c) {
    if (c > 0x10FFFF || (c >= 0xD800 && c <= 0xDFFF)) return SIZE_MAX;
    if (c == '"' || c == '\\') return 2;
    switch (c) {
    case 0x08:
    case 0x09:
    case 0x0A:
    case 0x0C:
    case 0x0D:
        return 2;
    default:
        if (c < 0x20) return 6;
        return utf8_char_len(c);
    }
}

static size_t escape_u(char *out, utf8_char c) {
    static const char hex[] = "0123456789abcdef";
    out[0] = '\\';
    out[1] = 'u';
    out[2] = '0';
    out[3] = '0';
    out[4] = hex[(c >> 4) & 0xF];
    out[5] = hex[c & 0xF];
    return 6;
}

static int write_cp(char *buf, size_t cap, size_t *at, utf8_char c) {
    switch (c) {
    case '"' :  buf[(*at)++] = '\\'; buf[(*at)++] = '"';  return 0;
    case '\\':  buf[(*at)++] = '\\'; buf[(*at)++] = '\\'; return 0;
    case 0x08:  buf[(*at)++] = '\\'; buf[(*at)++] = 'b';  return 0;
    case 0x09:  buf[(*at)++] = '\\'; buf[(*at)++] = 't';  return 0;
    case 0x0A:  buf[(*at)++] = '\\'; buf[(*at)++] = 'n';  return 0;
    case 0x0C:  buf[(*at)++] = '\\'; buf[(*at)++] = 'f';  return 0;
    case 0x0D:  buf[(*at)++] = '\\'; buf[(*at)++] = 'r';  return 0;
    default:
        if (c < 0x20) {
            *at += escape_u(buf + *at, c);
            return 0;
        }
        return utf8_encode(c, buf, at, cap);
    }
}

static int write_value(struct array *w, const struct json_value *v, int pretty, size_t indent);

static int write_char(struct array *w, char c) {
    return array_push(w, &c);
}

static int write_mem(struct array *w, const char *s, size_t n) {
    for (size_t i = 0; i < n; i++) {
        char c = s[i];
        if (array_push(w, &c)) return 1;
    }
    return 0;
}

static int write_str(struct array *w, const char *s) {
    return write_mem(w, s, strlen(s));
}

static int write_array(struct array *w, const json_array *a, int pretty, size_t indent) {
    if (write_char(w, '[')) return 1;

    for (u32 i = 0; i < a->count; i++) {
        if (i > 0 && write_char(w, ',')) return 1;
        if (pretty) {
            if (write_char(w, '\n')) return 1;
            for (size_t j = 0; j < (indent + 1) * 2; j++) {
                if (write_char(w, ' ')) return 1;
            }
        }
        const struct json_value *child = array_at(a, i);
        if (write_value(w, child, pretty, indent + 1)) return 1;
    }

    if (pretty && a->count > 0) {
        if (write_char(w, '\n')) return 1;
        for (size_t j = 0; j < indent * 2; j++) {
            if (write_char(w, ' ')) return 1;
        }
    }

    return write_char(w, ']');
}

static int write_string(struct array *w, const json_string *s) {
    if (write_char(w, '"')) return 1;

    for (u32 i = 0; i < s->count; i++) {
        const utf8_char *cp = array_at(s, i);
        char tmp[6];
        size_t at = 0;

        if (escaped_len(*cp) == SIZE_MAX) return 1;
        if (write_cp(tmp, sizeof(tmp), &at, *cp)) return 1;
        if (write_mem(w, tmp, at)) return 1;
    }

    return write_char(w, '"');
}

static int write_object(struct array *w, const json_object *o, int pretty, size_t indent) {
    if (write_char(w, '{')) return 1;

    for (u32 i = 0; i < o->count; i++) {
        if (i > 0 && write_char(w, ',')) return 1;
        if (pretty) {
            if (write_char(w, '\n')) return 1;
            for (size_t j = 0; j < (indent + 1) * 2; j++) {
                if (write_char(w, ' ')) return 1;
            }
        }
        const struct json_member *child = array_at(o, i);
        if (write_string(w, &child->key)) return 1;
        if (write_str(w, pretty ? ": " : ":")) return 1;
        if (write_value(w, &child->value, pretty, indent + 1)) return 1;
    }

    if (pretty && o->count > 0) {
        if (write_char(w, '\n')) return 1;
        for (size_t j = 0; j < indent * 2; j++) {
            if (write_char(w, ' ')) return 1;
        }
    }

    return write_char(w, '}');
}

static int write_value(struct array *w, const struct json_value *v, int pretty, size_t indent) {
    switch (v->type) {
    case JSON_TYPE_NULL: return write_str(w, "null");
    case JSON_TYPE_BOOL: return write_str(w, v->as.boolean ? "true" : "false");
    case JSON_TYPE_NUMBER: {
        char buf[64];
        int n = snprintf(buf, sizeof(buf), "%.17g", v->as.number);
        if (n < 0 || (size_t) n >= sizeof(buf)) return 1;
        return write_mem(w, buf, (size_t) n);
    }
    case JSON_TYPE_STRING: return write_string(w, &v->as.string);
    case JSON_TYPE_ARRAY: return write_array(w, &v->as.array, pretty, indent);
    case JSON_TYPE_OBJECT: return write_object(w, &v->as.object, pretty, indent);
    default: return 1;
    }
}

int json_value_serialize(const struct json_value *v, char **out, int pretty) {
    if (!v || !out) return 1;
    *out = NULL;
    struct array w;
    if (array_init(&w, sizeof(char), 64)) return 1;
    if (write_value(&w, v, pretty, 0)) {
        array_free(&w);
        return 1;
    }
    if (write_char(&w, '\0')) {
        array_free(&w);
        return 1;
    }

    *out = w.data;
    w.data = NULL;
    array_free(&w);
    return 0;
}
