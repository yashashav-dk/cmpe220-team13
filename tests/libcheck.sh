#!/bin/sh
# libcheck.sh -- the course allows no C library functions except for
# printing.  This check fails if src/ or include/ uses anything else.
#
#   sh tests/libcheck.sh [ROOT]        (ROOT defaults to .)
#
# Allowed library calls (everything else is ours, in src/common/util.c):
#   output:     printf fprintf snprintf vsnprintf fputs fputc putchar fwrite
#   file input: fopen fclose fgetc fread ferror
# Allowed headers: <stdio.h> <stdint.h> <stddef.h> <stdarg.h>
#
# Two checks, over every .c and .h file:
#   1. every #include <...> names an allowed header;
#   2. no call to a C library function outside the allowed list
#      (comment-only lines are skipped).
# Exit 0 when clean, 1 with one "file:line: text" per finding otherwise.

root=${1:-.}
files=$(find "$root/src" "$root/include" -type f \( -name '*.c' -o -name '*.h' \) 2>/dev/null | sort)
if [ -z "$files" ]; then
    echo "libcheck: no C files under $root/src or $root/include" >&2
    exit 1
fi

bad=0

# 1. headers
hits=$(grep -nE '^[[:space:]]*#[[:space:]]*include[[:space:]]*<' $files |
       grep -vE '<(stdio|stdint|stddef|stdarg)\.h>')
if [ -n "$hits" ]; then
    echo "$hits" | sed 's/^/libcheck: header not allowed: /'
    bad=1
fi

# 2. calls.  NAME followed by "(" and not preceded by an identifier
# character, so t13_strlen( and vw_free( do not match.
names='str[a-z]*|mem[a-z]*|is(alpha|alnum|digit|xdigit|space|upper|lower|print|punct|cntrl|graph)|to(upper|lower)'
names="$names|malloc|calloc|realloc|free|exit|_Exit|abort|atexit|atoi|atol|atof|strtol|strtoul|strtod|qsort|bsearch|abs|labs|rand|srand|getenv|system"
names="$names|sprintf|vsprintf|sscanf|fscanf|scanf|gets|fgets|getc|getchar|ungetc|puts|fflush|fseek|ftell|rewind"
names="$names|remove|rename|tmpfile|tmpnam|setvbuf|setbuf|perror|freopen|feof|clearerr|fgetpos|fsetpos|vprintf|vfprintf"
# Character and string literals and same-line comments are blanked first,
# so "outside memory (0x0000-0x03FF)" in a message is not a call.
strip="s/'([^'\\\\]|\\\\.)'/0/g; s/\"([^\"\\\\]|\\\\.)*\"/\"\"/g; s#/\\*.*\\*/##g; s#//.*\$##"
hits=$(for f in $files; do
           sed -E "$strip" "$f" | grep -nE "(^|[^A-Za-z0-9_])($names)[[:space:]]*\(" | sed "s|^|$f:|"
       done | grep -vE '^[^:]*:[0-9]+:[[:space:]]*(\*|/\*)')
if [ -n "$hits" ]; then
    echo "$hits" | sed 's/^/libcheck: library call not allowed: /'
    bad=1
fi

if [ "$bad" -ne 0 ]; then
    exit 1
fi
echo "libcheck: src/ uses only printing and file-input library calls"
