/*
 * Sanitizer control test: writes one byte past a heap block on purpose.
 * The test passes only if AddressSanitizer reports the overflow.
 */
#include <stdlib.h>

int main(void)
{
    /* volatile keeps the compiler from seeing the out-of-bounds index at compile time. */
    volatile size_t size = 4;
    char *block = malloc(size);

    if (block == NULL) {
        return 2;
    }
    block[size] = 1;
    free(block);
    return 0;
}
