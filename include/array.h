#ifndef H_ARRAY
#define H_ARRAY

#include <stddef.h>
#include <stdint.h>

struct array {
    void *data;
    uint32_t count;
    size_t cap;
    size_t elemsz;
};

/*
 *  Initializes a stack-allocated array with given element size and capacity.
 *  Returns 0 on success, 1 otherwise.
 */
int array_init(struct array *a, size_t elemsz, size_t capacity);

/*
 *  Creates a new array on the heap with given element size and capacity.
 *  Returns NULL on failures.
 */
struct array *array_create(size_t elemsz, size_t capacity);

/*
 *  Releases the heap-allocated array. Use array_free for stack-allocated arrays.
 */
void array_destroy(struct array *a);

/*
 *  Releases the stack-allocated array. Use array_destroy for heap-allocated arrays.
 */
void array_free(struct array *a);

/*
 *  Push an item to the back of the array.
 *  Returns 0 on success, 1 otherwise.
 */
int array_push(struct array *a, void *item);

/*
 *  Pops the last item of the array and copies it into 'item', if the pointer is not NULL.
 *  Returns 0 on success, 1 otherwise.
 */
int array_pop(struct array *a, void *item);

/*
 *  Inserts 'item' at given location 'i'. Returns 0 on success, 1 otherwise.
 */
int array_insert(struct array *a, void *item, size_t i);

/*
 *  Returns pointer to the element at index 'i'. Null on failures.
 */
void *array_at(const struct array *a, size_t i);

#endif // H_ARRAY
