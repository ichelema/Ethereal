/*
 * Sanitizer control test: overflows a signed integer on purpose.
 * The test passes only if UndefinedBehaviorSanitizer reports the overflow
 * and stops the program there.
 */
#include <limits.h>
#include <stdio.h>

int main(void)
{
    /* volatile keeps the compiler from folding the overflow at compile time. */
    volatile int value = INT_MAX;
    int result = value + 1;

    (void)result;
    /* Reached only if the sanitizer let the program continue: this line fails the test. */
    (void)puts("still running after the signed integer overflow");
    return 0;
}
