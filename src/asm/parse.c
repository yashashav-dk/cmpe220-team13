/*
 * parse.c -- turn one line of T13 assembly into a stmt.
 *
 *   [label:]  [mnemonic  operand, operand, ...]  [; comment]
 *
 * Only syntax is checked here: numbers, registers, brackets, names. Whether
 * an instruction accepts those operands is select.c's job, and symbols are
 * resolved by assemble.c. The grammar is in docs/asm.md section 3.
 */
#include <stdarg.h>
#include <stdio.h>

#include "asm.h"

/* Write a message into err and return 0, so callers can `return fail(...)`. */
static int fail(char *err, size_t errcap, const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(err, errcap, fmt, ap);
    va_end(ap);
    return 0;
}

/* Strip leading and trailing blanks in place; returns the new start. */
static char *trim(char *s)
{
    char *end;

    while (t13_isspace((unsigned char)*s))
        s++;
    end = s + t13_strlen(s);
    while (end > s && t13_isspace((unsigned char)end[-1]))
        *--end = '\0';
    return s;
}

/* Case-insensitive string equality (strcasecmp is not C99). */
static int same_ci(const char *a, const char *b)
{
    while (*a && *b) {
        if (t13_toupper((unsigned char)*a) != t13_toupper((unsigned char)*b))
            return 0;
        a++;
        b++;
    }
    return *a == *b;
}

/* [A-Za-z_][A-Za-z0-9_]*, shorter than ASM_NAME_LEN. */
static int is_ident(const char *s)
{
    size_t i;

    if (!t13_isalpha((unsigned char)s[0]) && s[0] != '_')
        return 0;
    for (i = 1; s[i]; i++)
        if (!t13_isalnum((unsigned char)s[i]) && s[i] != '_')
            return 0;
    return i < ASM_NAME_LEN;
}

/* "R" followed by digits only, e.g. R16: meant as a register but invalid. */
static int looks_like_register(const char *s)
{
    size_t i;

    if (t13_toupper((unsigned char)s[0]) != 'R' || s[1] == '\0')
        return 0;
    for (i = 1; s[i]; i++)
        if (!t13_isdigit((unsigned char)s[i]))
            return 0;
    return 1;
}

/* 1 ok, 0 malformed, -1 well formed but outside -32768 .. 65535. */
static int number_status(const char *text, uint16_t *out)
{
    const char *p = text;
    unsigned long v = 0;
    int neg = 0, base = 10, digits = 0;

    if (*p == '-') {
        neg = 1;
        p++;
    }
    /* 0x only without a sign: "-0x10" falls through and fails on the x. */
    if (!neg && p[0] == '0' && (p[1] == 'x' || p[1] == 'X')) {
        base = 16;
        p += 2;
    }
    for (; *p; p++) {
        int d;
        if (t13_isdigit((unsigned char)*p))
            d = *p - '0';
        else if (base == 16 && t13_isxdigit((unsigned char)*p))
            d = t13_toupper((unsigned char)*p) - 'A' + 10;
        else
            return 0;
        if (v <= 0xFFFFFul) /* stop growing once clearly out of range */
            v = v * (unsigned long)base + (unsigned long)d;
        digits++;
    }
    if (digits == 0)
        return 0;
    /* Range check, then negatives become two's complement. */
    if (neg ? v > 32768ul : v > 65535ul)
        return -1;
    *out = (uint16_t)(neg ? (0x10000ul - v) & 0xFFFFul : v);
    return 1;
}

/* See asm.h: number_status() without the out-of-range distinction. */
int parse_number(const char *text, uint16_t *out)
{
    return number_status(text, out) == 1;
}

/* See asm.h. FP is R13 and SP is R14; R16, R01 and the like are not
 * registers. */
int parse_is_register(const char *name, uint8_t *reg)
{
    const char *d = name + 1;

    if (same_ci(name, "FP")) {
        *reg = REG_FP;
        return 1;
    }
    if (same_ci(name, "SP")) {
        *reg = REG_SP;
        return 1;
    }
    if (t13_toupper((unsigned char)name[0]) != 'R' || !t13_isdigit((unsigned char)d[0]))
        return 0;
    if (d[1] == '\0') { /* R0 .. R9 */
        *reg = (uint8_t)(d[0] - '0');
        return 1;
    }
    if (d[0] == '1' && d[1] >= '0' && d[1] <= '5' && d[2] == '\0') { /* R10 .. R15 */
        *reg = (uint8_t)(10 + d[1] - '0');
        return 1;
    }
    return 0;
}

/* A number or a symbol name. `whole` is the full operand, for messages. */
static int parse_value(const char *text, const char *whole, operand *o, char *err, size_t errcap)
{
    uint8_t r;
    int st;

    /* Empty value, as in "#", "[]" or "[FP+]". */
    if (text[0] == '\0')
        return fail(err, errcap, "bad number ''");
    if (t13_isdigit((unsigned char)text[0]) || text[0] == '-') {
        st = number_status(text, &o->value);
        if (st == 1)
            return 1;
        if (st < 0)
            return fail(err, errcap, "constant out of range '%s'", text);
        return fail(err, errcap, "bad number '%s'", text);
    }
    if (is_ident(text) && !parse_is_register(text, &r)) {
        o->is_sym = 1;
        t13_strlcpy(o->sym, text, sizeof o->sym); /* fits: is_ident checked the length */
        return 1;
    }
    return fail(err, errcap, "bad operand '%s'", whole);
}

/* One trimmed, non-empty operand. */
static int parse_operand(char *text, operand *o, char *err, size_t errcap)
{
    char inner[ASM_MAX_LINE];
    size_t n = t13_strlen(text), i, j;
    char *plus;

    t13_memset(o, 0, sizeof *o);

    if (text[0] == '#') { /* #k */
        o->kind = OPD_IMM;
        return parse_value(trim(text + 1), text, o, err, errcap);
    }

    if (text[0] == '[') { /* [Rb], [Rb+k], [addr] */
        if (text[n - 1] != ']')
            return fail(err, errcap, "expected ']'");
        for (i = 1, j = 0; i + 1 < n; i++) /* copy the inside without blanks */
            if (!t13_isspace((unsigned char)text[i]))
                inner[j++] = text[i];
        inner[j] = '\0';

        /* [Rb+k]: a register before the '+', a value after it. */
        plus = t13_strchr(inner, '+');
        if (plus != NULL) {
            *plus = '\0';
            if (!parse_is_register(inner, &o->reg))
                return fail(err, errcap, "bad register '%s'", inner);
            o->kind = OPD_MEM_REG_OFF;
            return parse_value(plus + 1, text, o, err, errcap);
        }
        if (parse_is_register(inner, &o->reg)) {
            o->kind = OPD_MEM_REG;
            return 1;
        }
        /* Not a register: [addr], unless it looks like a bad one (R16). */
        if (looks_like_register(inner))
            return fail(err, errcap, "bad register '%s'", inner);
        o->kind = OPD_MEM_ABS;
        return parse_value(inner, text, o, err, errcap);
    }

    /* Bare operand: one token, either a register or a value. */
    if (t13_strpbrk(text, " \t") != NULL)
        return fail(err, errcap, "bad operand '%s'", text);
    if (parse_is_register(text, &o->reg)) {
        o->kind = OPD_REG;
        return 1;
    }
    if (looks_like_register(text))
        return fail(err, errcap, "bad register '%s'", text);
    o->kind = OPD_VALUE; /* jump target, .word item, .equ/.org value */
    return parse_value(text, text, o, err, errcap);
}

/* Split "a, [b+c], d" at top-level commas and parse each operand. */
static int parse_operands(char *rest, stmt *out, char *err, size_t errcap)
{
    char *start = rest, *c;
    int depth = 0;

    /* depth > 0 inside brackets, where a comma does not end the operand. */
    for (c = rest;; c++) {
        if (*c == '[')
            depth++;
        else if (*c == ']')
            depth--;
        if ((*c == ',' && depth <= 0) || *c == '\0') {
            char was = *c;
            char *t;

            *c = '\0';
            t = trim(start);
            if (*t == '\0')
                return fail(err, errcap, "empty operand");
            if (out->nopd == ASM_MAX_OPDS)
                return fail(err, errcap, "too many operands (max %d)", ASM_MAX_OPDS);
            if (!parse_operand(t, &out->opd[out->nopd], err, errcap))
                return 0;
            out->nopd++;
            if (was == '\0')
                return 1;
            start = c + 1;
        }
    }
}

int parse_line(const char *text, int line, stmt *out, char *err, size_t errcap)
{
    char buf[ASM_MAX_LINE];
    char *p, *q, *semi;
    size_t i, len;

    /* Start empty; work on a copy with the comment cut off. */
    t13_memset(out, 0, sizeof *out);
    out->line = line;
    t13_strlcpy(buf, text, sizeof buf);
    semi = t13_strchr(buf, ';');
    if (semi != NULL)
        *semi = '\0';

    p = buf;
    while (t13_isspace((unsigned char)*p))
        p++;

    /* Label: the first token, if it ends in ':'. */
    for (q = p; *q && !t13_isspace((unsigned char)*q) && *q != ':'; q++)
        ;
    if (*q == ':') {
        *q = '\0';
        if (!is_ident(p))
            return fail(err, errcap, "bad label '%s'", p);
        t13_strlcpy(out->label, p, sizeof out->label);
        p = q + 1;
        while (t13_isspace((unsigned char)*p))
            p++;
        /* A second label (next token ending in ':') is an error. */
        for (q = p; *q && !t13_isspace((unsigned char)*q) && *q != ':'; q++)
            ;
        if (*q == ':')
            return fail(err, errcap, "only one label per line");
    }
    /* Blank, comment-only or label-only line. */
    if (*p == '\0')
        return 1;

    /* Mnemonic or .directive, upper-cased. */
    for (q = p; *q && !t13_isspace((unsigned char)*q); q++)
        ;
    len = (size_t)(q - p);
    if (len >= ASM_NAME_LEN)
        return fail(err, errcap, "bad mnemonic '%.*s'", (int)len, p);
    for (i = 0; i < len; i++) {
        unsigned char ch = (unsigned char)p[i];
        if (!(t13_isalnum(ch) || (i == 0 && ch == '.')))
            return fail(err, errcap, "bad mnemonic '%.*s'", (int)len, p);
        out->mnem[i] = (char)t13_toupper(ch);
    }
    out->mnem[len] = '\0';

    /* The rest of the line, if any, is the operand list. */
    p = trim(q);
    if (*p == '\0')
        return 1;
    return parse_operands(p, out, err, errcap);
}
