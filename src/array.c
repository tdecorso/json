#include "array.h"
#include <stdlib.h>
#include <stdint.h>
#include <string.h>

typedef uint8_t u8;

static int data_create(struct array *a, size_t elemsz, size_t cap) {
    a->data = malloc(elemsz * cap);
    if (!a->data) return 1;
    a->count = 0;
    a->cap = cap;
    a->elemsz = elemsz;
    return 0;
}

struct array *array_create(size_t elemsz, size_t cap) {
    if (elemsz == 0) return NULL;
    if (cap == 0) cap = 1;
    struct array *a = malloc(sizeof(struct array));
    if (!a) return NULL;
    if (data_create(a, elemsz, cap)) {
        free(a);
        return NULL;
    }
    return a;
}

int array_init(struct array *a, size_t elemsz, size_t cap) {
    if (!a || elemsz == 0) return 1;
    if (cap == 0) cap = 1;
    return data_create(a, elemsz, cap);
}

void array_free(struct array *a) {
    if (!a) return;
    free(a->data);
    a->data = NULL;
    a->count = 0;
    a->cap = 0;
    a->elemsz = 0;
}

void array_destroy(struct array *a) {
    if (!a) return;
    free(a->data);
    free(a);
}

static int resize(struct array *a, size_t s) {
    if (!a || s == 0) return 1;
    void *d = realloc(a->data, s * a->elemsz);
    if (!d) return 1;
    a->data = d;
    a->cap = s;
    return 0;
}

int array_push(struct array *a, void *item) {
    if (!a || !item) return 1;
    if (a->count == a->cap) {
        if (resize(a, a->cap * 2)) return 1;
    }
    u8 *base = a->data;
    if (!memcpy(base + a->count * a->elemsz, item, a->elemsz)) return 1;
    a->count++;
    return 0;
}

void *array_at(const struct array *a, size_t i) {
    if (!a || i >= a->count) return NULL;
    u8 *base = a->data;
    return base + i * a->elemsz;
}

int array_pop(struct array *a, void *item) {
    if (!a) return 1;
    if (item) {
        void *last = array_at(a, a->count - 1);
        if (!last) return 1;
        if (!memcpy(item, last, a->elemsz)) return 1;
    }
    a->count--;
    return 0;
}

int array_insert(struct array *a, void *item, size_t i) {
    if (!a || !item || i > a->count) return 1;
    if (a->count == a->cap) {
        if (resize(a, a->cap * 2)) return 1;
    }
    u8 *base = a->data;
    if (!memmove(base + (i + 1) * a->elemsz, base + i * a->elemsz, (a->count - i) * a->elemsz)) return 1;
    if (!memcpy(base + i * a->elemsz, item, a->elemsz)) return 1;
    a->count++;
    return 0;
}
