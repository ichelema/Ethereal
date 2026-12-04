#include <signal.h>
#include <stdio.h>
#include <string.h>

int main(int argc, char *argv[])
{
    /* Without this, a write to a closed pipe kills the process before it can return 1 or 2. */
    (void)signal(SIGPIPE, SIG_IGN);

    if (argc == 2 && strcmp(argv[1], "--version") == 0) {
        /* Report a failed write (for example stdout on /dev/full) instead of exiting 0. */
        if (printf("agentctl %s\n", ETHEREAL_VERSION) < 0 || fflush(stdout) == EOF) {
            return 1;
        }
        return 0;
    }

    /* A usage error exits with 2 even if stderr cannot be written. */
    (void)fputs("usage: agentctl --version\n", stderr);
    return 2;
}
