#!/bin/sh
# libcheck.sh -- the course allows no C library functions except for
# printing.  This check fails if src/, include/ or programs/ uses
# anything else.
#
#   sh tests/libcheck.sh [ROOT]        (ROOT defaults to .)
#
# Allowed library calls (everything else is ours, in src/common/util.c):
#   output:     printf fprintf snprintf vsnprintf fputs fputc putchar fwrite
#   file input: fopen fclose fgetc fread ferror     (the tools only)
# Allowed headers: <stdio.h> <stdint.h> <stddef.h> <stdarg.h>
#
# Every .c and .h file is first stripped of comments (including ones that
# span lines), string literals and character literals, keeping line
# numbers. Then:
#   1. every #include <...> must name an allowed header, and no
#      #include "..." may name another C standard header;
#   2. no call to a C library function outside the allowed list, and no
#      __builtin_ call.
# Exit 0 when clean, 1 with one "file:line: text" per finding otherwise.

root=${1:-.}
files=$(find "$root/src" "$root/include" "$root/programs" -type f \( -name '*.c' -o -name '*.h' \) 2>/dev/null | sort)
if [ -z "$files" ]; then
    echo "libcheck: no C files under $root/src, $root/include or $root/programs" >&2
    exit 1
fi

# Blank comments, strings and character literals; one output line per input
# line. Strings become "" and characters '' so the code shape stays.
strip='
{
    out = ""; i = 1; n = length($0)
    while (i <= n) {
        c = substr($0, i, 1); c2 = substr($0, i, 2)
        if (incom) {
            if (c2 == "*/") { incom = 0; i += 2 } else i++
            continue
        }
        if (c2 == "/*") { incom = 1; out = out " "; i += 2; continue }
        if (c2 == "//") break
        if (c == "\"" || c == "\047") {
            q = c; out = out q q; i++
            while (i <= n) {
                d = substr($0, i, 1)
                if (d == "\\") { i += 2; continue }
                i++
                if (d == q) break
            }
            continue
        }
        out = out c; i++
    }
    print out
}'

std='assert|complex|ctype|errno|fenv|float|inttypes|iso646|limits|locale|math|setjmp|signal|stdbool|stdlib|string|tgmath|time|wchar|wctype|unistd|fcntl|malloc|strings|memory|alloca'
names='str[a-z]*|mem[a-z]*|is(alpha|alnum|digit|xdigit|space|upper|lower|print|punct|cntrl|graph|blank)|to(upper|lower)'
names="$names|malloc|calloc|realloc|free|alloca|exit|_Exit|abort|atexit|atoi|atol|atoll|atof|strtol|strtoul|strtoll|strtoull|strtod|qsort|bsearch|abs|labs|rand|srand|getenv|system"
names="$names|sprintf|vsprintf|sscanf|fscanf|scanf|vsscanf|vfscanf|vscanf|gets|fgets|getc|getchar|ungetc|getline|getdelim|puts|fflush|fseek|ftell|rewind"
names="$names|remove|rename|tmpfile|tmpnam|setvbuf|setbuf|perror|freopen|feof|clearerr|fgetpos|fsetpos|vprintf|vfprintf|read|write|open|close"
names="$names|__builtin_[A-Za-z0-9_]*"

bad=0
for f in $files; do
    hits=$(awk "$strip" "$f" | grep -nE \
        -e '^[[:space:]]*#[[:space:]]*include[[:space:]]*<' \
        -e "(^|[^A-Za-z0-9_])($names)[[:space:]]*\\(")
    # #include "x.h" lines are blanked by the strip; check them on the raw file.
    quoted=$(grep -nE "^[[:space:]]*#[[:space:]]*include[[:space:]]*\"($std)\\.h\"" "$f")
    hits=$(printf '%s\n%s\n' "$hits" "$quoted" |
           grep -vE '^[0-9]+:[[:space:]]*#[[:space:]]*include[[:space:]]*<(stdio|stdint|stddef|stdarg)\.h>' |
           grep -v '^$')
    if [ -n "$hits" ]; then
        echo "$hits" | sed "s|^|libcheck: not allowed: $f:|"
        bad=1
    fi
done

if [ "$bad" -ne 0 ]; then
    exit 1
fi
echo "libcheck: src/, include/ and programs/ use only printing and file-input library calls"
