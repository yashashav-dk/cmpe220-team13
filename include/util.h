/*
 * util.h -- our own string, character, memory and number helpers.
 *
 * The course allows no C library functions except for printing, so the
 * tools use these instead of <string.h>, <ctype.h> and <stdlib.h>.
 * Characters are ASCII; bytes 0x80-0xFF are not letters, digits or space.
 */
#ifndef T13_UTIL_H
#define T13_UTIL_H

#include <stddef.h>

/* Length of s, not counting the terminating 0. */
size_t t13_strlen(const char *s);

/* Compare as unsigned bytes: <0, 0 or >0, like strcmp. */
int t13_strcmp(const char *a, const char *b);

/* Like t13_strcmp, but looks at no more than n characters. */
int t13_strncmp(const char *a, const char *b, size_t n);

/* Like t13_strcmp, but 'A'-'Z' compare equal to 'a'-'z'. */
int t13_strcasecmp(const char *a, const char *b);

/* First c in s, or NULL. c == 0 finds the terminating 0. */
char *t13_strchr(const char *s, int c);

/* First character of s that is in set, or NULL. */
char *t13_strpbrk(const char *s, const char *set);

/* Copy src into dst[cap], always 0-terminated when cap > 0.
 * Returns t13_strlen(src); a result >= cap means src was cut short. */
size_t t13_strlcpy(char *dst, const char *src, size_t cap);

/* Append src to the string in dst[cap]; 0-terminated if dst was.
 * Returns the length it tried to make; >= cap means it was cut short. */
size_t t13_strlcat(char *dst, const char *src, size_t cap);

/* Copy n bytes from src to dst (they must not overlap). Returns dst. */
void *t13_memcpy(void *dst, const void *src, size_t n);

/* Set n bytes of dst to (unsigned char)c. Returns dst. */
void *t13_memset(void *dst, int c, size_t n);

/* Character classes, for c in 0..255 (ASCII only). */
int t13_isspace(int c);  /* ' ' \t \n \v \f \r */
int t13_isdigit(int c);  /* 0-9 */
int t13_isxdigit(int c); /* 0-9 a-f A-F */
int t13_isalpha(int c);  /* a-z A-Z */
int t13_isalnum(int c);  /* a-z A-Z 0-9 */
int t13_toupper(int c);  /* a-z -> A-Z, anything else unchanged */
int t13_tolower(int c);  /* A-Z -> a-z, anything else unchanged */

/* Parse the whole of s as decimal digits (no sign, no spaces) into *out.
 * Returns 0, or -1 if s is empty, has a non-digit, or the value is
 * above max; *out is untouched on failure. */
int t13_parse_ulong(const char *s, unsigned long max, unsigned long *out);

#endif /* T13_UTIL_H */
