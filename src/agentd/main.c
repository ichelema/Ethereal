#include <stdio.h>
#include <string.h>

int main(int argc, char *argv[])
{
    if (argc == 2 && strcmp(argv[1], "--version") == 0) {
        /* Report a failed write (for example stdout on /dev/full) instead of exiting 0. */
        if (printf("agentd %s\n", ETHEREAL_VERSION) < 0 || fflush(stdout) == EOF) {
            return 1;
        }
        return 0;
    }

    /* A usage error exits with 2 even if stderr cannot be written. */
    (void)fputs("usage: agentd --version\n", stderr);
    return 2;
}
