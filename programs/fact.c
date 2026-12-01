/*
 * fact.c -- 8! by a loop inside a function. Program B for Part 1: written
 * in C, then translated by hand into T13 assembly (programs/fact.s), one
 * C line at a time.
 *
 * Segments used (no Heap):
 *   Text   the code of main and fact
 *   Data   the global result
 *   Stack  one 4-word frame for the call of fact
 *
 * The T13 machine is 16-bit and unsigned, so every value here is a
 * uint16_t: 8! = 40320 = 0x9D80 fits.
 *
 * Native check: the file also compiles with an ordinary C compiler. From
 * the project root, `cc programs/fact.c -o fact && ./fact` prints
 * result=40320, the value t13sim leaves in result.
 * The printf is the only line not translated (the T13 has no I/O).
 */
#include <stdint.h>
#include <stdio.h>

uint16_t result; /* Data: 0x0100 */

/* n! by a loop, in 16-bit unsigned arithmetic. In fact.s, r and n are kept
 * in registers R0 and R1. */
uint16_t fact(uint16_t n)
{
    uint16_t r = 1;

    while (n > 1) {
        r = (uint16_t)(r * n);
        n = (uint16_t)(n - 1);
    }
    return r;
}

/* Stores 8! in result and prints "result=40320". */
int main(void)
{
    result = fact(8);
    printf("result=%u\n", (unsigned)result);
    return 0;
}
