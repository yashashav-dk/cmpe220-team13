/*
 * main.c -- the t13view command line.
 *
 *   t13view trace.trc [VIEW] [--html] [--name NAME] [-o out]
 *
 * VIEW is one of:
 *   --summary      end state and the words that changed (default)
 *   --waterfall    one row per executed instruction
 *   --grid         the memory block after loading and at the end
 *   --blocks       the memory block after loading and after every
 *                  instruction: hex, binary and ASCII, one word per row
 *   --loaded       the executable as loaded: binary, hex and decoded
 *   --segments     Text / Data / Heap / Stack at load, each CALL, RET, HALT
 *   --peek EXPR    print EXPR=value for EXPR = NAME (M[NAME]) or *NAME
 *
 * --html writes HTML (a <pre> or <figure>s) for the report instead of text;
 * --name sets the program name used in its captions.
 *
 * Exit 0: done. Exit 1: --peek could not evaluate EXPR. Exit 2: usage
 * error, or the trace cannot be read or is malformed (path:line: message).
 */
#include <stdio.h>

#include "view.h"

/* Largest trace file accepted, in bytes (16 MiB). */
enum { TRACE_MAX = 16 << 20 };

/* The whole trace file; the extra byte lets fread spot a file that is too
 * big. */
static char text[TRACE_MAX + 1];
static vw_trace trace;

/* Print the usage line to stderr; returns exit status 2. */
static int usage(void)
{
    fprintf(stderr, "usage: t13view trace.trc [--summary|--waterfall|--grid|--blocks|--loaded|--segments|"
                    "--peek EXPR] [--html] [--name NAME] [-o out]\n");
    return 2;
}

/* Read the options, read and check the trace, then print one view or the
 * --peek value. Exit status as in the header; -o write errors also exit 2. */
int main(int argc, char **argv)
{
    void (*view)(const vw_trace *, FILE *, vw_format) = vw_summary;
    const char *src = NULL, *out_path = NULL, *name = NULL, *peek = NULL;
    vw_format fmt = VW_TEXT;
    char err[160];
    FILE *f, *out = stdout;
    size_t n;
    int i, line, rc = 0, nviews = 0;

    /* Options in any order. At most one view (--peek counts as one). An
     * option missing its value, an unknown option or a second file name is
     * a usage error. */
    for (i = 1; i < argc; i++) {
        const char *a = argv[i];
        if (t13_strcmp(a, "--summary") == 0) view = vw_summary, nviews++;
        else if (t13_strcmp(a, "--waterfall") == 0) view = vw_waterfall, nviews++;
        else if (t13_strcmp(a, "--grid") == 0) view = vw_grid, nviews++;
        else if (t13_strcmp(a, "--blocks") == 0) view = vw_blocks, nviews++;
        else if (t13_strcmp(a, "--loaded") == 0) view = vw_loaded, nviews++;
        else if (t13_strcmp(a, "--segments") == 0) view = vw_segments, nviews++;
        else if (t13_strcmp(a, "--peek") == 0 && i + 1 < argc) peek = argv[++i], nviews++;
        else if (t13_strcmp(a, "--html") == 0) fmt = VW_HTML;
        else if (t13_strcmp(a, "--name") == 0 && i + 1 < argc) name = argv[++i];
        else if (t13_strcmp(a, "-o") == 0 && i + 1 < argc) out_path = argv[++i];
        else if (a[0] == '-' || src != NULL) return usage();
        else src = a;
    }
    if (src == NULL || nviews > 1)
        return usage();

    /* read the whole trace file into text[] */
    if ((f = fopen(src, "rb")) == NULL) {
        fprintf(stderr, "t13view: cannot open '%s'\n", src);
        return 2;
    }
    n = fread(text, 1, TRACE_MAX + 1, f);
    if (ferror(f) || n > TRACE_MAX) {
        fprintf(stderr, "t13view: cannot read '%s' (error or larger than %d bytes)\n", src, TRACE_MAX);
        fclose(f);
        return 2;
    }
    fclose(f);
    /* parse and check; an error prints as path:line: error: message */
    if ((line = vw_read(&trace, text, n, err, sizeof err)) != 0) {
        fprintf(stderr, "%s:%d: error: %s\n", src, line, err);
        return 2;
    }
    /* set after vw_read, which clears the whole trace */
    snprintf(trace.name, sizeof trace.name, "%s", name ? name : "");

    /* -o is opened only now, so a bad trace leaves the old file intact */
    if (out_path != NULL && (out = fopen(out_path, "wb")) == NULL) {
        fprintf(stderr, "t13view: cannot write '%s'\n", out_path);
        vw_free(&trace);
        return 2;
    }
    /* --peek prints EXPR=value (exit 1 if it fails); it ignores --html and
     * --name */
    if (peek != NULL) {
        if (vw_peek(&trace, peek, out, err, sizeof err) != 0) {
            fprintf(stderr, "t13view: %s\n", err);
            rc = 1;
        }
    } else {
        view(&trace, out, fmt);
    }
    /* closing the -o file flushes it; a failure there exits 2 */
    if (out != stdout && fclose(out) != 0) {
        fprintf(stderr, "t13view: error writing '%s'\n", out_path);
        rc = 2;
    }
    vw_free(&trace);
    return rc;
}
