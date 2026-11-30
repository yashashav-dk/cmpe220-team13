#!/bin/sh
# libcheck_test.sh -- tests for tests/libcheck.sh: plants small C files
# that must fail or pass the check, under BUILD/libcheck-test/.
#
#   sh tests/libcheck_test.sh [BUILD]
#
# Prints "libcheck_test: N cases, 0 failed" and exits non-zero on failure.

build=${1:-build}
dir="$build/libcheck-test"
here=$(dirname "$0")
cases=0
failed=0

# case NAME WANT FILE_TEXT: write NAME/src/x.c and expect exit WANT (0 or 1)
case_() {
    name=$1; want=$2; text=$3
    mkdir -p "$dir/$name/src"
    printf '%s\n' "$text" > "$dir/$name/src/x.c"
    sh "$here/libcheck.sh" "$dir/$name" > "$dir/$name.out" 2>&1
    got=$?
    [ "$got" -ne 0 ] && got=1
    cases=$((cases + 1))
    if [ "$got" -ne "$want" ]; then
        failed=$((failed + 1))
        echo "FAIL libcheck_test $name: exit $got, want $want"
        sed 's/^/    /' "$dir/$name.out"
    fi
}

# must fail
case_ header_angle 1 '#include <string.h>'
case_ header_quoted 1 '#include "stdlib.h"'
case_ call_plain 1 'int f(const char *x) { return (int)strlen(x); }'
case_ call_deref 1 'void f(int *c, void *fp)
{
    *c = getc(fp);
    *c += fflush(fp);
}'
case_ call_after_block_comment 1 '/* note */ int f(char *x) { return isdigit(x[0]); }'
case_ call_after_multiline_comment 1 '/*
 * a comment
 */ void f(void *p) { free(p); }'
case_ call_builtin 1 'unsigned long f(const char *x) { return __builtin_strlen(x); }'
case_ call_getline 1 'void f(char **l, unsigned long *n, void *fp) { getline(l, n, fp); }'

# must pass
case_ ok_helpers 0 '#include <stdio.h>
#include "util.h"
int f(const char *x, void *t) { vw_free(t); return (int)t13_strlen(x) + isa_strerror(0)[0]; }'
case_ ok_comment_and_strings 0 '#include <stdio.h>
/*
 * uses strlen( and memcpy( in a comment
 */
int f(void) { printf("strlen(x) outside memory (0x0)\n"); return (int)'"'('"'; } /* memset( */
// free(x)'
case_ ok_printing_and_input 0 '#include <stdio.h>
#include <stdarg.h>
int f(const char *p) { FILE *f = fopen(p, "rb"); char b[4]; int c; if (!f) return 1; c = fgetc(f); fread(b, 1, 4, f); c += ferror(f); fclose(f); fprintf(stderr, "%d", c); return snprintf(b, 4, "x") + fputs("y", stdout) + fputc(10, stdout) + putchar(10); }'

echo "libcheck_test: $cases cases, $failed failed"
[ "$failed" -eq 0 ]
