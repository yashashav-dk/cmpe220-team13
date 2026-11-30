/*
 * test_util.c -- unit tests for our own string, character and number
 * helpers (src/common/util.c).  The ctype and string checks compare
 * against the C library on purpose: the library is the reference.
 *
 * Plain C, no framework: every CHECK that fails prints file:line and the
 * expression, and the program exits non-zero if anything failed.
 * Run with `make test`.
 */
#include <ctype.h>
#include <stdio.h>
#include <string.h>

#include "util.h"

static int checks = 0;
static int failures = 0;

#define CHECK(cond)                                                      \
    do {                                                                 \
        checks++;                                                        \
        if (!(cond)) {                                                   \
            failures++;                                                  \
            printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);       \
        }                                                                \
    } while (0)

static int sign(int v) { return (v > 0) - (v < 0); }

static void test_strings(void)
{
    static const char *words[] = { "", "a", "b", "ab", "abc", "abd", "B", "mov", "MOV", "\x80", "zz" };
    char buf[8];
    unsigned i, j;
    const char *s = "a,b";

    CHECK(t13_strlen("") == 0);
    CHECK(t13_strlen("hello") == 5);

    for (i = 0; i < sizeof words / sizeof *words; i++)
        for (j = 0; j < sizeof words / sizeof *words; j++) {
            CHECK(sign(t13_strcmp(words[i], words[j])) == sign(strcmp(words[i], words[j])));
            CHECK(sign(t13_strncmp(words[i], words[j], 2)) == sign(strncmp(words[i], words[j], 2)));
        }
    CHECK(t13_strcmp("a", "b") < 0);
    CHECK(t13_strcmp("b", "a") > 0);
    CHECK(t13_strcmp("", "") == 0);
    CHECK(t13_strncmp("abcX", "abcY", 3) == 0);
    CHECK(t13_strncmp("abcX", "abcY", 4) < 0);
    CHECK(t13_strncmp("x", "y", 0) == 0);

    CHECK(t13_strcasecmp("MoV", "mov") == 0);
    CHECK(t13_strcasecmp("mov", "movx") < 0);
    CHECK(t13_strcasecmp("R1", "r2") < 0);

    CHECK(t13_strchr(s, ',') == s + 1);
    CHECK(t13_strchr("ab", 'z') == NULL);
    CHECK(t13_strchr(s, 0) == s + 3);
    CHECK(t13_strpbrk("a b;c", " ;") != NULL && *t13_strpbrk("a b;c", " ;") == ' ');
    CHECK(t13_strpbrk("abc", ";") == NULL);

    CHECK(t13_strlcpy(buf, "hello", 4) == 5);
    CHECK(strcmp(buf, "hel") == 0);
    CHECK(t13_strlcpy(buf, "hi", sizeof buf) == 2);
    CHECK(strcmp(buf, "hi") == 0);
    buf[0] = 'X';
    CHECK(t13_strlcpy(buf, "abc", 0) == 3);
    CHECK(buf[0] == 'X');

    t13_strlcpy(buf, "ab", sizeof buf);
    CHECK(t13_strlcat(buf, "cd", 4) == 4);
    CHECK(strcmp(buf, "abc") == 0);
    t13_strlcpy(buf, "ab", sizeof buf);
    CHECK(t13_strlcat(buf, "cd", sizeof buf) == 4);
    CHECK(strcmp(buf, "abcd") == 0);
}

static void test_memory(void)
{
    unsigned char a[17], b[17];
    unsigned i;

    CHECK(t13_memset(a, 0xA5, sizeof a) == a);
    for (i = 0; i < sizeof a; i++)
        CHECK(a[i] == 0xA5);
    for (i = 0; i < sizeof a; i++)
        a[i] = (unsigned char)(i * 7 + 1);
    CHECK(t13_memcpy(b, a, sizeof a) == b);
    CHECK(memcmp(a, b, sizeof a) == 0);
    t13_memset(b, 0, 0);
    CHECK(b[0] == a[0]);
}

static void test_ctype(void)
{
    int c;

    for (c = 0; c < 256; c++) {
        CHECK(!t13_isspace(c) == !isspace(c));
        CHECK(!t13_isdigit(c) == !isdigit(c));
        CHECK(!t13_isxdigit(c) == !isxdigit(c));
        CHECK(!t13_isalpha(c) == !(c < 128 && isalpha(c)));
        CHECK(!t13_isalnum(c) == !(c < 128 && isalnum(c)));
        CHECK(t13_toupper(c) == (c < 128 ? toupper(c) : c));
        CHECK(t13_tolower(c) == (c < 128 ? tolower(c) : c));
    }
    CHECK(t13_isspace(' ') && t13_isspace('\t') && t13_isspace('\n') && t13_isspace('\v'));
    CHECK(t13_isspace('\f') && t13_isspace('\r') && !t13_isspace('_'));
    CHECK(t13_isdigit('0') && t13_isdigit('9') && !t13_isdigit('a'));
    CHECK(t13_isxdigit('a') && t13_isxdigit('F') && !t13_isxdigit('g'));
    CHECK(!t13_isalpha(0x80) && !t13_isalpha(0xFF) && !t13_isalnum('_'));
    CHECK(t13_toupper('a') == 'A' && t13_toupper('{') == '{');
    CHECK(t13_tolower('Q') == 'q' && t13_tolower('@') == '@');
}

static void test_parse_ulong(void)
{
    unsigned long v = 7;

    CHECK(t13_parse_ulong("0", 10, &v) == 0 && v == 0);
    CHECK(t13_parse_ulong("10000", 10000000ul, &v) == 0 && v == 10000);
    CHECK(t13_parse_ulong("10000000", 10000000ul, &v) == 0 && v == 10000000ul);
    v = 7;
    CHECK(t13_parse_ulong("", 100, &v) == -1 && v == 7);
    CHECK(t13_parse_ulong("12abc", 100, &v) == -1);
    CHECK(t13_parse_ulong("-1", 100, &v) == -1);
    CHECK(t13_parse_ulong("+1", 100, &v) == -1);
    CHECK(t13_parse_ulong(" 1", 100, &v) == -1);
    CHECK(t13_parse_ulong("10000001", 10000000ul, &v) == -1);
    CHECK(t13_parse_ulong("99999999999999999999", 10000000ul, &v) == -1);
    CHECK(t13_parse_ulong("99999999999999999999999999", (unsigned long)-1, &v) == -1);
    CHECK(v == 7);
}

int main(void)
{
    test_strings();
    test_memory();
    test_ctype();
    test_parse_ulong();
    printf("%d checks, %d failed\n", checks, failures);
    return failures ? 1 : 0;
}
