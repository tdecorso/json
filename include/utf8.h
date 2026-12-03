#ifndef H_UTF8
#define H_UTF8

#include <stdint.h>
#include <stddef.h>

#include "array.h"

typedef uint32_t utf8_char;

/*
 *  Encode an utf8 codepoint in a char buffer. Returns 0 on success and 1 otherwise.
 *  The 'at' pointer gets incremented according to the number of octects of the codepoint.
 */
int utf8_encode(utf8_char c, char *out, size_t* at, size_t len);

/*
 *  Decode a char buffer of length 'len' at position 'at' into a utf8 codepoint.
 *  Returns 0 on success and 1 otherwise.
 *  The 'at' pointer gets incremented according to the number of octects of the codepoint.
 */
int utf8_decode(const char* buffer, size_t len, size_t* at, utf8_char *out);

/*
 *  Dynamic array of UTF-8 codepoints.
 */
typedef struct array utf8_string;

/*
 *  Creates a new utf8 string on the heap decoding given buffer.
 *  Returns NULL on failures.
 */
utf8_string *utf8_string_create(const char* buffer, size_t len);

/*
 *  Initializes an allocated string decoding given buffer.
 *  Returns 0 on success, 1 otherwise.
 */
int utf8_string_init(utf8_string *s, const char* buffer, size_t len);

/*
 *  Releases memory for heap-allocated string. Use 'utf8_string_free' for stack-allocated strings. Safe on NULL.
 */
void utf8_string_destroy(utf8_string *s);

/*
 *  Releases memory for stack-allocated string. Use 'utf8_string_destroy' for heap-allocated strings. Safe on NULL.
 */
void utf8_string_free(utf8_string *s);

/*
 *  Encode the given utf-8 string in a heap-allocated char buffer.
 *  Returns 0 on success, 1 otherwise.
 */
int utf8_string_serialize(const utf8_string *s, char **out);

/*
 *  Returns the number of bytes of given UTF-8 character.
 *  Returns SIZE_MAX for invalid characters.
 */
size_t utf8_char_len(utf8_char c);
#endif // H_UTF8
