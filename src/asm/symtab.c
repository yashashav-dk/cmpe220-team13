/*
 * symtab.c -- the assembler's symbol table: labels and .equ constants.
 *
 * A fixed array searched linearly. Programs for a 1 KiB machine have a few
 * dozen symbols at most, so nothing faster is needed.
 */

#include "asm.h"

/* Empty the table (count 0, all names cleared). */
void symtab_init(symtab *t)
{
    t13_memset(t, 0, sizeof *t);
}

/* Add a symbol; 1 added, 0 name already defined, -1 table full (asm.h). */
int symtab_define(symtab *t, const char *name, uint16_t value, int line, int is_label)
{
    symbol *s;

    if (symtab_find(t, name) != NULL)
        return 0;
    if (t->count >= ASM_MAX_SYMS)
        return -1;

    s = &t->syms[t->count++];
    t13_strlcpy(s->name, name, sizeof s->name);
    s->value = value;
    s->line = line;
    s->is_label = is_label;
    return 1;
}

/* Linear search, exact (case-sensitive) match; NULL if not defined. */
const symbol *symtab_find(const symtab *t, const char *name)
{
    int i;

    for (i = 0; i < t->count; i++)
        if (t13_strcmp(t->syms[i].name, name) == 0)
            return &t->syms[i];
    return NULL;
}
