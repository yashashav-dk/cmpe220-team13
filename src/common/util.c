/*
 * util.c -- our own string, character, memory and number helpers.
 *
 * The course allows no C library functions except for printing, so the
 * assembler, simulator and viewer call these instead of the ones in
 * <string.h>, <ctype.h> and <stdlib.h>. Each one is a short loop.
 */
#include <stddef.h>

#include "util.h"

size_t t13_strlen(const char *s)
{
    size_t n = 0;
    while (s[n] != '\0')
        n++;
    return n;
}

int t13_strcmp(const char *a, const char *b)
{
    while (*a != '\0' && *a == *b)
        a++, b++;
    return (int)(unsigned char)*a - (int)(unsigned char)*b;
}

int t13_strncmp(const char *a, const char *b, size_t n)
{
    for (; n > 0; n--, a++, b++)
        if (*a != *b || *a == '\0')
            return (int)(unsigned char)*a - (int)(unsigned char)*b;
    return 0;
}

int t13_strcasecmp(const char *a, const char *b)
{
    int ca, cb;
    do {
        ca = t13_tolower((unsigned char)*a++);
        cb = t13_tolower((unsigned char)*b++);
    } while (ca != '\0' && ca == cb);
    return ca - cb;
}

char *t13_strchr(const char *s, int c)
{
    for (;; s++) {
        if (*s == (char)c)
            return (char *)s;
        if (*s == '\0')
            return NULL;
    }
}

char *t13_strpbrk(const char *s, const char *set)
{
    for (; *s != '\0'; s++)
        if (t13_strchr(set, (unsigned char)*s) != NULL)
            return (char *)s;
    return NULL;
}

size_t t13_strlcpy(char *dst, const char *src, size_t cap)
{
    size_t len = t13_strlen(src), n;
    if (cap > 0) {
        n = len < cap - 1 ? len : cap - 1;
        t13_memcpy(dst, src, n);
        dst[n] = '\0';
    }
    return len;
}

size_t t13_strlcat(char *dst, const char *src, size_t cap)
{
    size_t used = 0;
    while (used < cap && dst[used] != '\0')
        used++;
    if (used == cap)                       /* dst was not terminated */
        return cap + t13_strlen(src);
    return used + t13_strlcpy(dst + used, src, cap - used);
}

void *t13_memcpy(void *dst, const void *src, size_t n)
{
    unsigned char *d = dst;
    const unsigned char *s = src;
    while (n-- > 0)
        *d++ = *s++;
    return dst;
}

void *t13_memset(void *dst, int c, size_t n)
{
    unsigned char *d = dst;
    while (n-- > 0)
        *d++ = (unsigned char)c;
    return dst;
}

int t13_isspace(int c) { return c == ' ' || (c >= '\t' && c <= '\r'); }
int t13_isdigit(int c) { return c >= '0' && c <= '9'; }
int t13_isxdigit(int c) { return t13_isdigit(c) || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F'); }
int t13_isalpha(int c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z'); }
int t13_isalnum(int c) { return t13_isalpha(c) || t13_isdigit(c); }
int t13_toupper(int c) { return c >= 'a' && c <= 'z' ? c - 'a' + 'A' : c; }
int t13_tolower(int c) { return c >= 'A' && c <= 'Z' ? c - 'A' + 'a' : c; }

int t13_parse_ulong(const char *s, unsigned long max, unsigned long *out)
{
    unsigned long v = 0, d;
    if (*s == '\0')
        return -1;
    for (; *s != '\0'; s++) {
        if (!t13_isdigit((unsigned char)*s))
            return -1;
        d = (unsigned long)(*s - '0');
        if (d > max || v > (max - d) / 10)   /* v * 10 + d would pass max */
            return -1;
        v = v * 10 + d;
    }
    *out = v;
    return 0;
}
