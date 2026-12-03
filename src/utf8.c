#include "utf8.h"
#include "array.h"
#include <stdlib.h>
#include <stdio.h>

size_t utf8_char_len(utf8_char c) {
    if (c <= 0x0007F)                  return 1;
    if (c >= 0x00080 && c <= 0x0007FF) return 2;
    if (c >= 0x00800 && c <= 0x00FFFF) return 3;
    if (c >= 0x10000 && c <= 0x10FFFF) return 4;
    return SIZE_MAX;
}

int utf8_encode(utf8_char c, char *out, size_t* at, size_t len) {
    size_t cp_len = utf8_char_len(c);
    if (cp_len == SIZE_MAX) return 1;
    if (!out || !at || len < cp_len || cp_len > len - *at) return 1;
    switch (cp_len) {
    case 1: {
        out[*at] = (char) c;
        (*at)++;
        return 0;
    }
    case 2: {
        out[(*at)++] = 0b11000000 | ((c >> 6) & 0b00011111);
        out[(*at)++] = 0b10000000 | ((c >> 0) & 0b00111111);
        return 0;
    }
    case 3: {
        out[(*at)++] = 0b11100000 | ((c >> 12) & 0b00001111);
        out[(*at)++] = 0b10000000 | ((c >> 06) & 0b00111111);
        out[(*at)++] = 0b10000000 | ((c >> 00) & 0b00111111);
        return 0;
    }
    case 4: {
        out[(*at)++] = 0b11110000 | ((c >> 18) & 0b00000111);
        out[(*at)++] = 0b10000000 | ((c >> 12) & 0b00111111);
        out[(*at)++] = 0b10000000 | ((c >> 06) & 0b00111111);
        out[(*at)++] = 0b10000000 | ((c >> 00) & 0b00111111);
        return 0;
    }
    default: break;
    }
    return 1;
}

static int is_valid_tail(uint8_t b) {
    return b >= 0x80 && b <= 0xBF;
}

int utf8_decode(const char* buffer, size_t len, size_t* at, utf8_char *out) {
    if (!buffer || len == 0 || !at || !out) return 1;
    if (*at >= len) return 1;
    size_t checkpoint = *at;
    uint8_t b0 = buffer[*at];
    if (b0 <= 0x7F) {
        *out = (utf8_char) b0;
        (*at)++;
        return 0;
    }
    if ((b0 >= 0xC2 && b0 <= 0xDF)) {
        if (++(*at) >= len) goto error;
        uint8_t b1 = buffer[*at];
        if (!is_valid_tail(b1)) goto error;
        *out = ((b0 & 0b00011111) << 6) | (b1 & 0b00111111);
        (*at)++;
        return 0;
    }
    if (b0 == 0xE0) {
        if (++(*at) >= len) goto error;
        uint8_t b1 = buffer[*at];
        if (b1 < 0xA0 || b1 > 0xBF) goto error;
        if (++(*at) >= len) goto error;
        uint8_t b2 = buffer[*at];
        if (!is_valid_tail(b2)) goto error;
        utf8_char cp = ((b0 & 0b00001111) << 12) |
                       ((b1 & 0b00111111) << 06) |
                       ((b2 & 0b00111111) << 00);
        if (cp >= 0xD800 && cp <= 0xDFFF) goto error;
        *out = cp;
        (*at)++;
        return 0;
    }
    if (b0 == 0xED) {
        if (++(*at) >= len) goto error;
        uint8_t b1 = buffer[*at];
        if (b1 < 0x80 || b1 > 0x9F) goto error;
        if (++(*at) >= len) goto error;
        uint8_t b2 = buffer[*at];
        if (!is_valid_tail(b2)) goto error;
        utf8_char cp = ((b0 & 0b00001111) << 12) |
                       ((b1 & 0b00111111) << 06) |
                       ((b2 & 0b00111111) << 00);
        if (cp >= 0xD800 && cp <= 0xDFFF) goto error;
        *out = cp;
        (*at)++;
        return 0;
    }
    if (b0 >= 0xE1 && b0 <= 0xEC) {
        if (++(*at) >= len) goto error;
        uint8_t b1 = buffer[*at];
        if (!is_valid_tail(b1)) goto error;
        if (++(*at) >= len) goto error;
        uint8_t b2 = buffer[*at];
        if (!is_valid_tail(b2)) goto error;
        utf8_char cp = ((b0 & 0b00001111) << 12) |
                       ((b1 & 0b00111111) << 06) |
                       ((b2 & 0b00111111) << 00);
        if (cp >= 0xD800 && cp <= 0xDFFF) goto error;
        *out = cp;
        (*at)++;
        return 0;
    }
    if (b0 >= 0xEE && b0 <= 0xEF) {
        if (++(*at) >= len) goto error;
        uint8_t b1 = buffer[*at];
        if (!is_valid_tail(b1)) goto error;
        if (++(*at) >= len) goto error;
        uint8_t b2 = buffer[*at];
        if (!is_valid_tail(b2)) goto error;
        utf8_char cp = ((b0 & 0b00001111) << 12) |
                       ((b1 & 0b00111111) << 06) |
                       ((b2 & 0b00111111) << 00);
        if (cp >= 0xD800 && cp <= 0xDFFF) goto error;
        *out = cp;
        (*at)++;
        return 0;
    }
    if (b0 == 0xF0) {
        if (++(*at) >= len) goto error;
        uint8_t b1 = buffer[*at];
        if (b1 < 0x90 || b1 > 0xBF) goto error;
        if (++(*at) >= len) goto error;
        uint8_t b2 = buffer[*at];
        if (!is_valid_tail(b2)) goto error;
        if (++(*at) >= len) goto error;
        uint8_t b3 = buffer[*at];
        if (!is_valid_tail(b3)) goto error;
        utf8_char cp = ((b0 & 0b00000111) << 18) |
                       ((b1 & 0b00111111) << 12) |
                       ((b2 & 0b00111111) << 06) |
                       ((b3 & 0b00111111) << 00);
        if (cp >= 0xD800 && cp <= 0xDFFF) goto error;
        *out = cp;
        (*at)++;
        return 0;
    }
    if (b0 >= 0xF1 && b0 <= 0xF3) {
        if (++(*at) >= len) goto error;
        uint8_t b1 = buffer[*at];
        if (!is_valid_tail(b1)) goto error;
        if (++(*at) >= len) goto error;
        uint8_t b2 = buffer[*at];
        if (!is_valid_tail(b2)) goto error;
        if (++(*at) >= len) goto error;
        uint8_t b3 = buffer[*at];
        if (!is_valid_tail(b3)) goto error;
        utf8_char cp = ((b0 & 0b00000111) << 18) |
                       ((b1 & 0b00111111) << 12) |
                       ((b2 & 0b00111111) << 06) |
                       ((b3 & 0b00111111) << 00);
        if (cp >= 0xD800 && cp <= 0xDFFF) goto error;
        *out = cp;
        (*at)++;
        return 0;
    }
    if (b0 == 0xF4) {
        if (++(*at) >= len) goto error;
        uint8_t b1 = buffer[*at];
        if (b1 < 0x80 || b1 > 0x8F) goto error;
        if (++(*at) >= len) goto error;
        uint8_t b2 = buffer[*at];
        if (!is_valid_tail(b2)) goto error;
        if (++(*at) >= len) goto error;
        uint8_t b3 = buffer[*at];
        if (!is_valid_tail(b3)) goto error;
        utf8_char cp = ((b0 & 0b00000111) << 18) |
                       ((b1 & 0b00111111) << 12) |
                       ((b2 & 0b00111111) << 06) |
                       ((b3 & 0b00111111) << 00);
        if (cp >= 0xD800 && cp <= 0xDFFF) goto error;
        *out = cp;
        (*at)++;
        return 0;
    }
    goto error;
error:
    *at = checkpoint;
    return 1;
}

void utf8_string_destroy(utf8_string *s) {
    array_destroy(s);
}

utf8_string *utf8_string_create(const char* buffer, size_t len) {
    if (len && !buffer) return NULL;
    utf8_string *s = array_create(sizeof(utf8_char), len);
    if (!s) return NULL;
    size_t i = 0;
    while (i < len) {
        utf8_char c;
        if (utf8_decode(buffer, len, &i, &c)) {
            array_destroy(s);
            return NULL;
        }
        if (array_push(s, &c)) {
            array_destroy(s);
            return NULL;
        }
    }
    return s;
}

void utf8_string_free(utf8_string *s) {
    array_free(s);
}

int utf8_string_init(utf8_string *s, const char* buffer, size_t len) {
    if (!s || (len && !buffer)) return 1;
    if (array_init(s, sizeof(utf8_char), len)) return 1;
    size_t i = 0;
    while (i < len) {
        utf8_char c;
        if (utf8_decode(buffer, len, &i, &c)) {
            array_free(s);
            return 1;
        }
        if (array_push(s, &c)) {
            array_free(s);
            return 1;
        }
    }
    return 0;
}

int utf8_string_serialize(const utf8_string *s, char **out) {
    if (!s || !out) return 1;
    *out = NULL;
    if (s->count && !s->data) return 1;

    size_t total = 0;
    for (size_t i = 0; i < s->count; i++) {
        utf8_char *c = array_at(s, i);
        if (!c) return 1;
        size_t n = utf8_char_len(*c);
        if (n == SIZE_MAX) return 1;
        if (total > SIZE_MAX - n) return 1;
        total += n;
    }

    if (total == SIZE_MAX) return 1;
    char *buf = malloc(total + 1);
    if (!buf) return 1;

    size_t at = 0;
    for (size_t i = 0; i < s->count; i++) {
        utf8_char *c = array_at(s, i);
        if (!c) {
            free(buf);
            return 1;
        }
        if (utf8_encode(*c, buf, &at, total)) {
            free(buf);
            return 1;
        }
    }
    buf[at] = '\0';
    *out = buf;
    return 0;
}
