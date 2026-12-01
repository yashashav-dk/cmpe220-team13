/*
 * recfact.c -- recursive factorial, the Part 2 program: main and one
 * recursive function. Translated by hand into T13 assembly
 * (programs/recfact.s), one C line at a time.
 *
 * It uses all four segments of the program layout:
 *   Text   the code of main and fact
 *   Data   the globals n, result and heap_top
 *   Heap   one word taken by a bump allocator (no malloc: the course
 *          allows no library functions except printing); the answer
 *          is stored there
 *   Stack  one 4-word frame per active call of fact
 *
 * Native check: the file also compiles with an ordinary C compiler. From
 * the project root, `cc programs/recfact.c -o rf && ./rf` prints
 * *result=120, the value t13sim leaves in *result.
 * The printf is the only line not translated (the T13 has no I/O).
 */
#include <stdint.h>
#include <stdio.h>

uint16_t heap[128];          /* Heap: 0x0180-0x027F */

uint16_t n = 5;              /* Data: 0x0100 */
uint16_t *result;            /* Data: 0x0102, points into the Heap */
uint16_t *heap_top = heap;   /* Data: 0x0104, first free Heap word */

/* k! by recursion, in 16-bit unsigned arithmetic: 1 for k <= 1. */
uint16_t fact(uint16_t k)
{
    if (k <= 1)
        return 1;
    return (uint16_t)(k * fact((uint16_t)(k - 1)));
}

/* Takes one Heap word from the bump allocator, stores fact(n) = 5! there
 * and prints "*result=120". */
int main(void)
{
    result = heap_top;
    heap_top = heap_top + 1;
    *result = fact(n);
    printf("*result=%u\n", (unsigned)*result);
    return 0;
}
