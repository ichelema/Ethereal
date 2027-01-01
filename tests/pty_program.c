/*
 * The program that pty_session_test runs in a PTY: one behaviour for each mode.
 * Usage: pty_program <mode> [argument]
 *
 * It installs no signal handler: a mode that reacts to a signal blocks it and waits for it.
 */
#include "pty_program.h"

#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <signal.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <termios.h>
#include <unistd.h>

#define CHUNK 1023

/* Ends the program after LIFETIME, also if a broken module started it with SIGALRM blocked. */
static void limit_lifetime(void)
{
    sigset_t set;
    (void)sigemptyset(&set);
    (void)sigaddset(&set, SIGALRM);
    (void)pthread_sigmask(SIG_UNBLOCK, &set, NULL);
    (void)alarm(LIFETIME);
}

/* Turns off the output processing of the terminal: the test reads the bytes as written. */
static bool make_raw(void)
{
    struct termios settings;
    if (tcgetattr(STDIN_FILENO, &settings) != 0) {
        return false;
    }
    cfmakeraw(&settings);
    return tcsetattr(STDIN_FILENO, TCSANOW, &settings) == 0;
}

/* The signals that wait_signal() waits for. */
static sigset_t expected;

/* Blocks a signal, so that it stays pending until wait_signal(). */
static void expect_signal(int number)
{
    (void)sigaddset(&expected, number);
    (void)pthread_sigmask(SIG_BLOCK, &expected, NULL);
}

static int wait_signal(void)
{
    return sigwaitinfo(&expected, NULL);
}

/* Writes the byte pattern from `offset` on, at most one chunk. */
static ssize_t write_pattern(size_t offset, size_t size)
{
    static unsigned char pattern[PATTERN_PERIOD + CHUNK];
    if (pattern[1] == 0) {
        for (size_t i = 0; i < sizeof pattern; i++) {
            pattern[i] = (unsigned char)(i % PATTERN_PERIOD);
        }
    }
    return write(STDOUT_FILENO, pattern + (offset % PATTERN_PERIOD), size < CHUNK ? size : CHUNK);
}

static int print_state(void)
{
    if (getsid(0) == getpid()) {
        (void)puts("session leader");
    }
    const int terminal = open("/dev/tty", O_RDWR | O_CLOEXEC);
    if (terminal >= 0 && tcgetsid(STDIN_FILENO) == getpid()) {
        (void)puts("controlling terminal");
    }
    (void)close(terminal);
    for (int fd = 0; fd < 1024; fd++) {
        if (fcntl(fd, F_GETFD) >= 0) {
            (void)printf("fd %d\n", fd);
        }
    }
    for (char **entry = environ; *entry != NULL; entry++) {
        (void)printf("env %s\n", *entry);
    }
    return 0;
}

static int print_signals(void)
{
    FILE *status = fopen("/proc/self/status", "re");
    if (status == NULL) {
        return 1;
    }
    char line[256];
    while (fgets(line, sizeof line, status) != NULL) {
        if (strncmp(line, "SigBlk:", 7) == 0 || strncmp(line, "SigIgn:", 7) == 0) {
            (void)fputs(line, stdout);
        }
    }
    (void)fclose(status);
    return 0;
}

static void print_size(const char *label)
{
    struct winsize size = {0};
    (void)ioctl(STDIN_FILENO, TIOCGWINSZ, &size);
    (void)printf("%s %d %d, pixels %d %d\n", label, size.ws_row, size.ws_col, size.ws_xpixel,
                 size.ws_ypixel);
}

/* Sets the size in pixels, prints the size, then prints it again at every SIGWINCH until SIGUSR1. */
static int follow_size(void)
{
    struct winsize size = {0};
    (void)ioctl(STDIN_FILENO, TIOCGWINSZ, &size);
    size.ws_xpixel = 640;
    size.ws_ypixel = 480;
    (void)ioctl(STDIN_FILENO, TIOCSWINSZ, &size);
    expect_signal(SIGWINCH);
    expect_signal(SIGUSR1);
    print_size("size");
    while (wait_signal() == SIGWINCH) {
        print_size("changed");
    }
    /* SIGUSR1 has the lower number and comes first: a SIGWINCH before it is still pending. */
    sigset_t pending;
    (void)sigpending(&pending);
    if (sigismember(&pending, SIGWINCH) == 1) {
        print_size("changed");
    }
    (void)puts("end");
    return 0;
}

static _Noreturn void wait_forever(void)
{
    (void)puts("ready");
    for (;;) {
        (void)pause();
    }
}

/* Starts a child in the process group of the program. */
static pid_t start_child(bool writes)
{
    const pid_t child = fork();
    if (child == 0) {
        (void)alarm(LIFETIME);
        while (writes && write_pattern(0, CHUNK) > 0) {
        }
        for (;;) {
            (void)pause();
        }
    }
    return child;
}

/* Starts a background job in its own process group, as an interactive shell does. */
static pid_t start_job(bool writes)
{
    const pid_t job = start_child(writes);
    (void)setpgid(job, job);
    return job;
}

static int send_report(const char *descriptor, struct job_report report)
{
    const int fd = (int)strtol(descriptor, NULL, 10);
    return write(fd, &report, sizeof report) == (ssize_t)sizeof report ? 0 : 1;
}

/* Waits with a child in the same process group. In both a SIGHUP stays pending and does nothing. */
static int share_group(const char *descriptor)
{
    expect_signal(SIGHUP);
    if (send_report(descriptor, (struct job_report){.job = start_child(false)}) != 0) {
        return 1;
    }
    wait_forever();
}

/* Fills the PTY until it takes no more bytes, then exits at once. A silent job keeps it open. */
static int fill(const char *descriptor)
{
    struct job_report report = {.job = start_job(false)};
    if (fcntl(STDOUT_FILENO, F_SETFL, O_RDWR | O_NONBLOCK) != 0) {
        return 1;
    }
    struct pollfd terminal = {.fd = STDOUT_FILENO, .events = POLLOUT};
    for (;;) {
        const ssize_t count = write_pattern(report.written, CHUNK);
        if (count > 0) {
            report.written += (size_t)count;
        } else if (count == 0 || errno != EAGAIN) {
            return 1;
        } else if (poll(&terminal, 1, 5) == 0) {
            break; /* The first EAGAIN is often temporary, this one is not. */
        }
    }
    return send_report(descriptor, report);
}

/* Closes the terminal, waits for SIGUSR1, then opens it again. */
static int reopen(void)
{
    expect_signal(SIGUSR1);
    if (write(STDOUT_FILENO, "closing\n", 8) != 8) {
        return 1;
    }
    (void)close(STDIN_FILENO);
    (void)close(STDOUT_FILENO);
    (void)close(STDERR_FILENO);
    (void)wait_signal();
    const int terminal = open("/dev/tty", O_RDWR | O_CLOEXEC);
    return terminal >= 0 && write(terminal, "back\n", 5) == 5 ? 0 : 1;
}

/* Waits for SIGHUP, then writes `size` bytes and exits with 5. */
static int write_on_hangup(const char *size)
{
    const size_t total = strtoul(size, NULL, 10);
    expect_signal(SIGHUP);
    (void)puts("ready");
    (void)wait_signal();
    for (size_t written = 0; written < total;) {
        const ssize_t count = write_pattern(written, total - written);
        if (count <= 0) {
            return 1;
        }
        written += (size_t)count;
    }
    return 5;
}

static int run_simple(const char *mode)
{
    if (strcmp(mode, "state") == 0) {
        return print_state();
    }
    if (strcmp(mode, "signals") == 0) {
        return print_signals();
    }
    if (strcmp(mode, "size") == 0) {
        return follow_size();
    }
    if (strcmp(mode, "reopen") == 0) {
        return reopen();
    }
    if (strcmp(mode, "terminate") == 0) {
        return raise(SIGTERM);
    }
    if (strcmp(mode, "ignore-hangup") == 0) {
        (void)signal(SIGHUP, SIG_IGN);
        wait_forever();
    }
    if (strcmp(mode, "wait") == 0) {
        wait_forever();
    }
    return 2;
}

static int run_with_argument(const char *mode, const char *argument)
{
    if (strcmp(mode, "exit") == 0) {
        return (int)strtol(argument, NULL, 10);
    }
    if (strcmp(mode, "fill") == 0) {
        return fill(argument);
    }
    if (strcmp(mode, "flood") == 0) {
        return send_report(argument, (struct job_report){.job = start_job(true)});
    }
    if (strcmp(mode, "share-group") == 0) {
        return share_group(argument);
    }
    if (strcmp(mode, "write-on-hangup") == 0) {
        return write_on_hangup(argument);
    }
    return 2;
}

int main(int argc, char *argv[])
{
    (void)setvbuf(stdout, NULL, _IOLBF, BUFSIZ);
    if (argc < 2 || !make_raw()) {
        return 2;
    }
    /* `signals` prints the mask as it got it, and does not wait. */
    if (strcmp(argv[1], "signals") != 0) {
        limit_lifetime();
    }
    const int code = argc == 2 ? run_simple(argv[1]) : run_with_argument(argv[1], argv[2]);
    (void)fflush(stdout);
    /* Skips the work of the sanitizers at exit: the last output must be close to the exit. */
    _exit(code);
}
