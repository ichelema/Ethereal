/*
 * Sanitizer control test: overflows a signed integer on purpose.
 * The test passes only if UndefinedBehaviorSanitizer reports the overflow.
 */
#include <limits.h>

int main(void)
{
    /* volatile keeps the compiler from folding the overflow at compile time. */
    volatile int value = INT_MAX;
    int result = value + 1;

    (void)result;
    return 0;
}
