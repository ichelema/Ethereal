/*
 * Tests of the PTY module of agentd on real PTYs and processes.
 * Usage: pty_session_test <case> <path of pty_program>
 *
 * The time that the module sees is simulated: it starts at T0 and only the tests of the deadlines
 * move it. The tests wait for events, and WAIT_MS only bounds a wait that would never end.
 */
#include "pty_program.h"
#include "pty_session.h"

#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <signal.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/pidfd.h>
#include <sys/prctl.h>
#include <sys/resource.h>
#include <sys/syscall.h>
#include <sys/wait.h>
#include <unistd.h>

#define T0 ((int64_t)1000000)
#define WAIT_MS 8000

#define HANGUP_BYTES 1000000

/* The sessions that the tests with many sessions keep open together. */
#define BATCH 10

/* A session with the output that the test has read from it. */
struct run {
    struct pty_session session;
    size_t length;
    char output[HANGUP_BYTES + 4096];
};

static const char *program;
static int report_fd;
static bool failed;
static struct run run;

__attribute__((format(printf, 1, 2))) static void fail(const char *format, ...)
{
    va_list arguments;
    va_start(arguments, format);
    (void)vdprintf(report_fd, format, arguments);
    va_end(arguments);
    failed = true;
}

#define CHECK(condition) check((condition), #condition, __LINE__)
static bool check(bool passed, const char *condition, int line)
{
    if (!passed) {
        fail("line %d: failed: %s\n", line, condition);
    }
    return passed;
}

#define CHECK_VALUE(actual, expected) check_value((actual), (expected), #actual, __LINE__)
static void check_value(int64_t actual, int64_t expected, const char *expression, int line)
{
    if (actual != expected) {
        fail("line %d: %s is %jd, expected %jd\n", line, expression, (intmax_t)actual,
             (intmax_t)expected);
    }
}

#define CHECK_ERROR(call, error) check_error((call), (error), #call, __LINE__)
static void check_error(int result, int error, const char *call, int line)
{
    if (result != -1 || errno != error) {
        fail("line %d: %s returned %d with errno %d, expected -1 with errno %d\n", line, call,
             result, errno, error);
    }
}

#define CHECK_OUTPUT(expected) check_output((expected), __LINE__)
static bool check_output(const char *expected, int line)
{
    const bool same =
        (bool)(run.length == strlen(expected) && memcmp(run.output, expected, run.length) == 0);
    if (!same) {
        fail("line %d: the output is\n%.*s\nexpected\n%s\n", line, (int)run.length, run.output,
             expected);
    }
    return same;
}

#define CHECK_EXIT(session, kind, value) check_exit((session), (kind), (value), __LINE__)
static void check_exit(const struct pty_session *session, enum pty_exit_kind kind, int value,
                       int line)
{
    if (session->exit.kind != kind || session->exit.value != value) {
        fail("line %d: the exit is kind %d with value %d, expected kind %d with value %d\n", line,
             (int)session->exit.kind, session->exit.value, (int)kind, value);
    }
}

static bool is_pattern(const char *bytes, size_t length)
{
    for (size_t i = 0; i < length; i++) {
        if ((unsigned char)bytes[i] != i % PATTERN_PERIOD) {
            return false;
        }
    }
    return true;
}

static int count_descriptors(void)
{
    int count = 0;
    for (int fd = 0; fd < 1024; fd++) {
        count += fcntl(fd, F_GETFD) >= 0;
    }
    return count;
}

/* Compares the PIDs of the child processes, zombies too, each followed by a space. */
static void check_children(const char *expected)
{
    char list[256] = "";
    FILE *children = fopen("/proc/thread-self/children", "re");
    if (!CHECK(children != NULL)) {
        return;
    }
    (void)fgets(list, sizeof list, children);
    (void)fclose(children);
    if (strcmp(list, expected) != 0) {
        fail("the child processes are \"%s\", expected \"%s\"\n", list, expected);
    }
}

/* The state letter of /proc/<pid>/stat, or 0 if the process does not exist. */
static char process_state(pid_t pid)
{
    char path[64];
    (void)snprintf(path, sizeof path, "/proc/%d/stat", (int)pid);
    FILE *file = fopen(path, "re");
    if (file == NULL) {
        return '\0';
    }
    char line[256] = "";
    (void)fgets(line, sizeof line, file);
    (void)fclose(file);
    const char *name_end = strrchr(line, ')');
    return (name_end != NULL && name_end[1] == ' ') ? name_end[2] : '\0';
}

/* A job is not our child: a zombie that nobody has collected yet counts as dead. */
static bool is_alive(pid_t pid)
{
    const char state = process_state(pid);
    return (bool)(state != '\0' && state != 'Z');
}

/* Tells if a signal sent to the whole process is waiting: only for a signal that it blocks. */
static bool is_pending(pid_t pid, int number)
{
    char path[64];
    (void)snprintf(path, sizeof path, "/proc/%d/status", (int)pid);
    FILE *file = fopen(path, "re");
    if (!CHECK(file != NULL)) {
        return false;
    }
    unsigned long long pending = 0;
    char line[256];
    while (fgets(line, sizeof line, file) != NULL) {
        if (strncmp(line, "ShdPnd:", 7) == 0) {
            pending = strtoull(line + 7, NULL, 16);
        }
    }
    (void)fclose(file);
    return ((pending >> (unsigned int)(number - 1)) & 1U) != 0;
}

static bool has_event(const struct pollfd *entry, unsigned int event)
{
    return ((unsigned int)entry->revents & event) != 0;
}

static bool wait_ready(int fd, int timeout_ms)
{
    struct pollfd entry = {.fd = fd, .events = POLLIN};
    return (bool)(poll(&entry, 1, timeout_ms) == 1 && has_event(&entry, POLLIN));
}

/* Opens a session on `path` with up to two arguments and one environment variable. */
static bool open_path(struct pty_session *session, const char *path, const char *mode,
                      const char *argument)
{
    /* execve() takes strings that are not const, and does not change them. */
    char *const argv[] = {(char *)path, (char *)mode, (char *)argument, NULL};
    char *const envp[] = {"ETHEREAL_TEST=1", NULL};
    const struct pty_command command = {
        .path = path, .argv = argv, .envp = envp, .rows = 33, .columns = 77,
    };
    return CHECK(pty_session_open(session, &command) == 0) &&
           CHECK(session->state == PTY_SESSION_RUNNING);
}

/* Starts pty_program in the global run. */
static bool start(const char *mode, const char *argument)
{
    run.length = 0;
    return open_path(&run.session, program, mode, argument);
}

/* Reads until there is nothing left to read now. */
static void read_ready(void)
{
    ssize_t count = 0;
    do {
        count = pty_session_read(&run.session, run.output + run.length,
                                 sizeof run.output - run.length, T0);
        CHECK(count >= 0);
        run.length += count > 0 ? (size_t)count : 0;
    } while (count > 0);
}

/* Waits for an event and reads the output. Returns false if no event arrives or the program has
 * exited. */
static bool follow(void)
{
    struct pollfd entries[] = {
        {.fd = run.session.pidfd, .events = POLLIN},
        {.fd = run.session.master, .events = POLLIN},
    };
    if (!CHECK(poll(entries, 2, WAIT_MS) > 0)) {
        return false;
    }
    read_ready();
    if (entries[0].revents == 0 && has_event(&entries[1], POLLHUP)) {
        /* No process holds the terminal open: the master stays ready, so wait for the exit. */
        (void)poll(entries, 1, 5);
    }
    return entries[0].revents == 0;
}

/* Reads until the output is `expected`. */
static bool wait_output(const char *expected)
{
    const size_t length = strlen(expected);
    while (run.length < length && follow()) {
    }
    return CHECK_OUTPUT(expected);
}

/* Collects a program that has exited and reads its last output. */
static void close_exited(void)
{
    CHECK_VALUE(pty_session_collect(&run.session, T0), 1);
    CHECK_VALUE(run.session.state, PTY_SESSION_DRAINING);
    read_ready();
    CHECK_VALUE(run.session.state, PTY_SESSION_CLOSED);
}

static void finish(void)
{
    while (follow()) {
    }
    close_exited();
}

/* Collects the process of a session that was given up. */
static void reap(struct pty_session *session)
{
    CHECK_VALUE(session->state, PTY_SESSION_REAPING);
    CHECK_VALUE(session->master, -1);
    CHECK_VALUE(session->status_fd, -1);
    CHECK_VALUE(pty_session_deadline(session), PTY_SESSION_NO_DEADLINE);
    for (int i = 0; i < WAIT_MS && pty_session_collect(session, T0) == 0; i++) {
        (void)poll(NULL, 0, 1);
    }
    CHECK_VALUE(session->state, PTY_SESSION_CLOSED);
    CHECK_VALUE(session->pidfd, -1);
}

/* A pipe that the program inherits: the only descriptors here that are not close-on-exec. */
struct report_pipe {
    int ends[2];
    char name[16];
};

static bool open_report(struct report_pipe *report)
{
    if (!CHECK(pipe2(report->ends, 0) == 0)) {
        return false;
    }
    (void)snprintf(report->name, sizeof report->name, "%d", report->ends[1]);
    return true;
}

static struct job_report read_report(const struct report_pipe *report)
{
    struct job_report result = {0};
    if (CHECK(wait_ready(report->ends[0], 0))) {
        CHECK(read(report->ends[0], &result, sizeof result) == (ssize_t)sizeof result);
    }
    (void)close(report->ends[0]);
    (void)close(report->ends[1]);
    return result;
}

static void end_job(pid_t job)
{
    /* The module closes the PTY and must not end the job. */
    if (CHECK(job > 0) && CHECK(is_alive(job))) {
        (void)kill(job, SIGKILL);
    }
}

/* agentd inherits descriptor 7 without close-on-exec. */
static void before_start(void)
{
    CHECK(dup2(STDIN_FILENO, 7) == 7);
}

static void test_start(void)
{
    static struct pty_session other;
    if (!open_path(&other, program, "wait", NULL) || !start("state", NULL)) {
        return;
    }
    finish();
    CHECK_OUTPUT("session leader\ncontrolling terminal\nfd 0\nfd 1\nfd 2\nenv ETHEREAL_TEST=1\n");
    CHECK_EXIT(&run.session, PTY_EXIT_CODE, 0);
    CHECK(fcntl(7, F_GETFD) >= 0);
    pty_session_abandon(&other);
    reap(&other);
}

static void test_signals(void)
{
    /* The preparation ignores SIGPIPE, and the program must not inherit that. */
    struct sigaction current;
    CHECK(sigaction(SIGPIPE, NULL, &current) == 0 && current.sa_handler == SIG_IGN);
    (void)signal(SIGHUP, SIG_IGN);
    sigset_t blocked;
    (void)sigemptyset(&blocked);
    (void)sigaddset(&blocked, SIGTERM);
    (void)sigaddset(&blocked, SIGCHLD);
    (void)pthread_sigmask(SIG_SETMASK, &blocked, NULL);
    if (!start("signals", NULL)) {
        return;
    }
    sigset_t mask;
    (void)pthread_sigmask(SIG_SETMASK, NULL, &mask);
    for (int number = 1; number < SIGRTMAX; number++) {
        CHECK_VALUE(sigismember(&mask, number), number == SIGTERM || number == SIGCHLD);
    }
    finish();
    CHECK_OUTPUT("SigBlk:\t0000000000000000\nSigIgn:\t0000000000000000\n");
}

static void test_size(void)
{
    char *const argv[] = {"", NULL};
    char *const envp[] = {NULL};
    struct pty_command command = {.path = program, .argv = argv, .envp = envp, .columns = 80};
    CHECK_ERROR(pty_session_open(&run.session, &command), EINVAL);
    CHECK_VALUE(run.session.state, PTY_SESSION_CLOSED);
    command.rows = 24;
    command.columns = 0;
    CHECK_ERROR(pty_session_open(&run.session, &command), EINVAL);

    if (!start("size", NULL) || !wait_output("size 33 77, pixels 640 480\n")) {
        return;
    }
    /* The pixels are still there: the module did not set the size again, so no signal was sent. */
    struct winsize size = {0};
    CHECK_VALUE(pty_session_resize(&run.session, 33, 77), 0);
    CHECK(ioctl(run.session.master, TIOCGWINSZ, &size) == 0);
    CHECK_VALUE(size.ws_xpixel, 640);
    CHECK_VALUE(size.ws_ypixel, 480);
    CHECK_VALUE(pty_session_resize(&run.session, 50, 200), 0);
    if (!wait_output("size 33 77, pixels 640 480\nchanged 50 200, pixels 0 0\n")) {
        return;
    }
    CHECK_VALUE(pty_session_resize(&run.session, 50, 200), 0);
    CHECK_ERROR(pty_session_resize(&run.session, 0, 80), EINVAL);
    CHECK_ERROR(pty_session_resize(&run.session, 24, 0), EINVAL);
    CHECK(kill(run.session.pid, SIGUSR1) == 0);
    finish();
    CHECK_OUTPUT("size 33 77, pixels 640 480\nchanged 50 200, pixels 0 0\nend\n");
    CHECK_ERROR(pty_session_resize(&run.session, 24, 80), EBADF);
}

static void test_not_started(void)
{
    run.length = 0;
    if (open_path(&run.session, "/nonexistent/program", NULL, NULL)) {
        finish();
        CHECK_EXIT(&run.session, PTY_EXIT_NOT_STARTED, ENOENT);
        CHECK_VALUE(run.session.exit.step, PTY_START_EXECVE);
    }
    /* A directory cannot be executed, and this one always exists. */
    if (open_path(&run.session, "/", NULL, NULL)) {
        finish();
        CHECK_EXIT(&run.session, PTY_EXIT_NOT_STARTED, EACCES);
        CHECK_VALUE(run.session.exit.step, PTY_START_EXECVE);
    }
    if (start("exit", "127")) {
        finish();
        CHECK_EXIT(&run.session, PTY_EXIT_CODE, 127);
    }
    if (start("terminate", NULL)) {
        finish();
        CHECK_EXIT(&run.session, PTY_EXIT_SIGNAL, SIGTERM);
    }
}

/* Programs that fill the PTY and exit while a silent job keeps it open. Nothing is read before. */
static void test_exit_output(void)
{
    static struct pty_session sessions[BATCH];
    static struct report_pipe reports[BATCH];
    for (int round = 0; round < 300 / BATCH && !failed; round++) {
        for (int i = 0; i < BATCH; i++) {
            if (!open_report(&reports[i]) ||
                !open_path(&sessions[i], program, "fill", reports[i].name)) {
                return;
            }
        }
        for (int i = 0; i < BATCH; i++) {
            CHECK(wait_ready(sessions[i].pidfd, WAIT_MS));
            const struct job_report report = read_report(&reports[i]);
            run.session = sessions[i];
            run.length = 0;
            close_exited();
            CHECK_EXIT(&run.session, PTY_EXIT_CODE, 0);
            CHECK(report.written > 8192);
            CHECK_VALUE((int64_t)run.length, (int64_t)report.written);
            CHECK(is_pattern(run.output, run.length));
            end_job(report.job);
        }
    }
}

/* Starts a program that exits and leaves a job that writes without a pause. */
static pid_t start_flood(void)
{
    struct report_pipe report;
    if (!open_report(&report) || !start("flood", report.name)) {
        return -1;
    }
    CHECK(wait_ready(run.session.pidfd, WAIT_MS));
    CHECK_VALUE(pty_session_collect(&run.session, T0), 1);
    CHECK_VALUE(run.session.state, PTY_SESSION_DRAINING);
    CHECK_VALUE(pty_session_deadline(&run.session), T0 + 5000);
    return read_report(&report).job;
}

/* Reads the output of the job when there is some: a reader that is faster than the job finds the
 * PTY empty, and that ends the session before either limit. */
static ssize_t read_flood(int64_t now_ms)
{
    CHECK(wait_ready(run.session.master, WAIT_MS));
    return pty_session_read(&run.session, run.output, sizeof run.output, now_ms);
}

static void test_drain_bytes(void)
{
    const pid_t job = start_flood();
    size_t total = 0;
    while (run.session.state == PTY_SESSION_DRAINING && !failed) {
        const ssize_t count = read_flood(T0);
        CHECK(count > 0);
        total += count > 0 ? (size_t)count : 0;
    }
    CHECK_VALUE((int64_t)total, 65536);
    CHECK_VALUE(run.session.state, PTY_SESSION_CLOSED);
    end_job(job);
}

static void test_drain_time(void)
{
    pid_t job = start_flood();
    CHECK(read_flood(T0 + 4999) > 0);
    CHECK_VALUE(pty_session_check_time(&run.session, T0 + 4999), 0);
    CHECK_VALUE(run.session.state, PTY_SESSION_DRAINING);
    CHECK_VALUE(pty_session_check_time(&run.session, T0 + 5000), 0);
    CHECK_VALUE(run.session.state, PTY_SESSION_CLOSED);
    CHECK_VALUE(pty_session_deadline(&run.session), PTY_SESSION_NO_DEADLINE);
    end_job(job);

    job = start_flood();
    CHECK(read_flood(T0 + 5000) > 0);
    CHECK_VALUE(run.session.state, PTY_SESSION_CLOSED);
    end_job(job);
}

static void test_reopen(void)
{
    if (!start("reopen", NULL) || !wait_output("closing\n")) {
        return;
    }
    struct pollfd master = {.fd = run.session.master};
    CHECK(poll(&master, 1, WAIT_MS) == 1 && has_event(&master, POLLHUP));
    read_ready();
    CHECK_VALUE(run.session.state, PTY_SESSION_RUNNING);
    CHECK_VALUE(pty_session_collect(&run.session, T0), 0);
    CHECK(kill(run.session.pid, SIGUSR1) == 0);
    finish();
    CHECK_OUTPUT("closing\nback\n");
    CHECK_EXIT(&run.session, PTY_EXIT_CODE, 0);
}

/* Starts a program that prints "ready" and then asks it to close. */
static bool start_closing(const char *mode, const char *argument)
{
    if (!start(mode, argument) || !wait_output("ready\n")) {
        return false;
    }
    CHECK_VALUE(pty_session_request_close(&run.session, T0), 0);
    CHECK_VALUE(run.session.state, PTY_SESSION_CLOSING);
    CHECK_VALUE(pty_session_deadline(&run.session), T0 + 5000);
    return true;
}

static void test_close_hup(void)
{
    if (start_closing("wait", NULL)) {
        finish();
        CHECK_EXIT(&run.session, PTY_EXIT_SIGNAL, SIGHUP);
    }
}

static void test_close_kill(void)
{
    if (!start_closing("ignore-hangup", NULL)) {
        return;
    }
    CHECK_VALUE(pty_session_check_time(&run.session, T0 + 4999), 0);
    CHECK_VALUE(run.session.state, PTY_SESSION_CLOSING);
    CHECK_VALUE(pty_session_check_time(&run.session, T0 + 5000), 0);
    CHECK_VALUE(run.session.state, PTY_SESSION_KILLED);
    CHECK_VALUE(pty_session_deadline(&run.session), PTY_SESSION_NO_DEADLINE);
    finish();
    CHECK_EXIT(&run.session, PTY_EXIT_SIGNAL, SIGKILL);
}

/* The signals go to the main process only, not to a child in its process group. */
static void test_close_group(void)
{
    struct report_pipe report;
    if (!open_report(&report) || !start("share-group", report.name) || !wait_output("ready\n")) {
        return;
    }
    /* The child is stopped: a SIGCONT for the whole group would wake it. */
    const pid_t child = read_report(&report).job;
    if (!CHECK(child > 0)) {
        return;
    }
    CHECK(kill(child, SIGSTOP) == 0);
    for (int i = 0; i < WAIT_MS && process_state(child) != 'T'; i++) {
        (void)poll(NULL, 0, 1);
    }
    CHECK_VALUE(pty_session_request_close(&run.session, T0), 0);
    CHECK(is_pending(run.session.pid, SIGHUP));
    CHECK(!is_pending(child, SIGHUP));
    CHECK_VALUE(process_state(child), 'T');
    /* A stopped process does not act on its alarm(): if the test dies, it would stay forever. */
    CHECK(kill(child, SIGCONT) == 0);
    const int child_pidfd = pidfd_open(child, 0);
    CHECK_VALUE(pty_session_check_time(&run.session, T0 + 5000), 0);
    finish();
    CHECK_EXIT(&run.session, PTY_EXIT_SIGNAL, SIGKILL);
    /* A child that is dying needs a moment to exit. */
    CHECK(!wait_ready(child_pidfd, 50));
    (void)close(child_pidfd);
    end_job(child);
}

static void test_close_stopped(void)
{
    if (!start("wait", NULL) || !wait_output("ready\n")) {
        return;
    }
    siginfo_t info;
    CHECK(kill(run.session.pid, SIGSTOP) == 0);
    CHECK(waitid(P_PID, (id_t)run.session.pid, &info, WSTOPPED) == 0);
    CHECK_VALUE(pty_session_request_close(&run.session, T0), 0);
    finish();
    CHECK_EXIT(&run.session, PTY_EXIT_SIGNAL, SIGHUP);
}

static void test_close_output(void)
{
    if (!start_closing("write-on-hangup", "1000000")) {
        return;
    }
    finish();
    CHECK_EXIT(&run.session, PTY_EXIT_CODE, 5);
    const size_t greeting = strlen("ready\n");
    CHECK_VALUE((int64_t)run.length, (int64_t)greeting + HANGUP_BYTES);
    CHECK(is_pattern(run.output + greeting, run.length - greeting));
}

static void test_close_twice(void)
{
    if (!start_closing("ignore-hangup", NULL)) {
        return;
    }
    CHECK_VALUE(pty_session_request_close(&run.session, T0 + 3000), 0);
    CHECK_VALUE(pty_session_deadline(&run.session), T0 + 5000);
    CHECK_VALUE(pty_session_check_time(&run.session, T0 + 5000), 0);
    CHECK_VALUE(pty_session_request_close(&run.session, T0 + 6000), 0);
    CHECK_VALUE(run.session.state, PTY_SESSION_KILLED);
    CHECK(wait_ready(run.session.pidfd, WAIT_MS));
    CHECK_VALUE(pty_session_collect(&run.session, T0 + 7000), 1);
    CHECK_VALUE(pty_session_request_close(&run.session, T0 + 8000), 0);
    CHECK_VALUE(run.session.state, PTY_SESSION_DRAINING);
    CHECK_VALUE(pty_session_deadline(&run.session), T0 + 12000);
    read_ready();
    CHECK_VALUE(pty_session_request_close(&run.session, T0 + 9000), 0);
    CHECK_VALUE(run.session.state, PTY_SESSION_CLOSED);
}

/* Raises the limit of descriptors one by one, until a session opens: every open before it fails
 * at a later step, and the last failure is pidfd_open() with the child already started. */
static void test_open_errors(void)
{
    struct rlimit limit;
    CHECK(getrlimit(RLIMIT_NOFILE, &limit) == 0);
    const rlim_t normal = limit.rlim_cur;
    char *const argv[] = {(char *)program, "exit", "0", NULL};
    char *const envp[] = {NULL};
    const struct pty_command command = {
        .path = program, .argv = argv, .envp = envp, .rows = 24, .columns = 80,
    };
    const int descriptors = count_descriptors();
    int closed = 0;
    int reaped = 0;
    int result = -1;
    for (limit.rlim_cur = 3; limit.rlim_cur < 64; limit.rlim_cur++) {
        CHECK(setrlimit(RLIMIT_NOFILE, &limit) == 0);
        result = pty_session_open(&run.session, &command);
        if (result == 0) {
            break;
        }
        CHECK_VALUE(errno, EMFILE);
        CHECK_VALUE(count_descriptors(), descriptors);
        if (run.session.state == PTY_SESSION_REAPING) {
            reap(&run.session);
            reaped++;
        } else {
            CHECK_VALUE(run.session.state, PTY_SESSION_CLOSED);
            closed++;
        }
    }
    CHECK_VALUE(result, 0);
    CHECK_VALUE(reaped, 1);
    /* posix_openpt() with no free descriptor, pipe2() with none and with one. */
    CHECK(closed >= 3);
    run.length = 0;
    finish();
    CHECK_EXIT(&run.session, PTY_EXIT_CODE, 0);
    limit.rlim_cur = normal;
    CHECK(setrlimit(RLIMIT_NOFILE, &limit) == 0);
    CHECK_VALUE(count_descriptors(), descriptors);
    check_children("");
}

static void test_abandon(void)
{
    const int descriptors = count_descriptors();
    if (!start("ignore-hangup", NULL) || !wait_output("ready\n")) {
        return;
    }
    pty_session_abandon(&run.session);
    /* Only the pidfd is left, to collect the program. */
    CHECK_VALUE(count_descriptors(), descriptors + 1);
    CHECK_VALUE(pty_session_read(&run.session, run.output, 1, T0), 0);
    CHECK_ERROR(pty_session_resize(&run.session, 24, 80), EBADF);
    reap(&run.session);
    CHECK_VALUE(count_descriptors(), descriptors);
    pty_session_abandon(&run.session);
    CHECK_VALUE(run.session.state, PTY_SESSION_CLOSED);

    /* After the exit there is nothing left to collect. */
    if (!start("exit", "0")) {
        return;
    }
    CHECK(wait_ready(run.session.pidfd, WAIT_MS));
    CHECK_VALUE(pty_session_collect(&run.session, T0), 1);
    pty_session_abandon(&run.session);
    CHECK_VALUE(run.session.state, PTY_SESSION_CLOSED);
    CHECK_VALUE(count_descriptors(), descriptors);
    check_children("");
}

/* Collects the program outside the module, against the contract. Then the session gets the PID of
 * the stranger, as if the kernel had given the free PID to it. */
static void steal_exit(pid_t stranger)
{
    siginfo_t info;
    CHECK(waitid(P_PID, (id_t)run.session.pid, &info, WEXITED) == 0);
    run.session.pid = stranger;
}

static void check_stolen_exit(pid_t stranger)
{
    if (!start("exit", "3")) {
        return;
    }
    steal_exit(stranger);
    CHECK_ERROR(pty_session_request_close(&run.session, T0), ESRCH);
    CHECK_VALUE(run.session.state, PTY_SESSION_RUNNING);
    close_exited();
    CHECK_EXIT(&run.session, PTY_EXIT_UNKNOWN, 0);

    if (!start_closing("wait", NULL)) {
        return;
    }
    steal_exit(stranger);
    CHECK_ERROR(pty_session_check_time(&run.session, T0 + 5000), ESRCH);
    CHECK_VALUE(run.session.state, PTY_SESSION_RUNNING);
    CHECK_VALUE(pty_session_deadline(&run.session), PTY_SESSION_NO_DEADLINE);
    close_exited();
    CHECK_EXIT(&run.session, PTY_EXIT_UNKNOWN, 0);

    if (!start("exit", "3")) {
        return;
    }
    steal_exit(stranger);
    pty_session_abandon(&run.session);
    /* By PID this would wait for the stranger, and then collect it. */
    reap(&run.session);
}

static void test_stolen_exit(void)
{
    const pid_t stranger = fork();
    if (stranger == 0) {
        /* It holds the output of CTest, so it must die with the test, also if the test crashes. */
        (void)prctl(PR_SET_PDEATHSIG, SIGKILL);
        (void)alarm(LIFETIME);
        for (;;) {
            (void)pause();
        }
    }
    /* kill() with -1 would signal every process of the user. */
    if (!CHECK(stranger > 0)) {
        return;
    }
    check_stolen_exit(stranger);
    /* The first deadly signal decides the status: none came from the module. */
    siginfo_t info;
    CHECK(kill(stranger, SIGTERM) == 0);
    CHECK(waitid(P_PID, (id_t)stranger, &info, WEXITED) == 0);
    CHECK_VALUE(info.si_status, SIGTERM);
}

static void test_leaks(void)
{
    static struct pty_session sessions[BATCH];
    const pid_t stranger = fork();
    if (stranger == 0) {
        _exit(42);
    }
    const int descriptors = count_descriptors();
    for (int round = 0; round < 1000 / BATCH && !failed; round++) {
        for (int i = 0; i < BATCH; i++) {
            if (!open_path(&sessions[i], "/usr/bin/true", NULL, NULL)) {
                return;
            }
        }
        CHECK_VALUE(count_descriptors(), descriptors + (3 * BATCH));
        for (int i = 0; i < BATCH; i++) {
            run.session = sessions[i];
            finish();
            CHECK_EXIT(&run.session, PTY_EXIT_CODE, 0);
        }
    }
    CHECK_VALUE(count_descriptors(), descriptors);

    char expected[32];
    (void)snprintf(expected, sizeof expected, "%d ", (int)stranger);
    check_children(expected);
    siginfo_t info;
    CHECK(waitid(P_PID, (id_t)stranger, &info, WEXITED) == 0);
    CHECK_VALUE(info.si_status, 42);
}

static void before_prepare_sigchld(void)
{
    (void)signal(SIGCHLD, SIG_IGN);
}

/* Only the system call can ignore the signals that glibc keeps for itself. */
static void before_prepare_signals(void)
{
    const unsigned long ignored[4] = {(unsigned long)SIG_IGN};
    for (int number = __SIGRTMIN; number < SIGRTMIN; number++) {
        CHECK(syscall(SYS_rt_sigaction, number, ignored, NULL, sizeof ignored[3]) == 0);
    }
}

static void before_prepare_closed_fds(void)
{
    (void)close(STDIN_FILENO);
    (void)close(STDOUT_FILENO);
    (void)close(STDERR_FILENO);
}

/* Shared by the two tests that prepare an unusual process. */
static void test_prepare(void)
{
    for (int fd = 0; fd <= 2; fd++) {
        CHECK(fcntl(fd, F_GETFD) >= 0);
    }
    if (start("exit", "7")) {
        finish();
        CHECK_EXIT(&run.session, PTY_EXIT_CODE, 7);
    }
    if (open_path(&run.session, "/nonexistent/program", NULL, NULL)) {
        finish();
        CHECK_EXIT(&run.session, PTY_EXIT_NOT_STARTED, ENOENT);
    }
}

/* A program that is alive and silent: a call that waits hits the timeout of CTest. */
static void test_idle(void)
{
    if (!start("wait", NULL) || !wait_output("ready\n")) {
        return;
    }
    for (int i = 0; i < 100; i++) {
        CHECK_VALUE(pty_session_read(&run.session, run.output, sizeof run.output, T0), 0);
        CHECK_VALUE(pty_session_collect(&run.session, T0), 0);
        CHECK_VALUE(pty_session_check_time(&run.session, INT64_MAX), 0);
        CHECK_VALUE(pty_session_deadline(&run.session), PTY_SESSION_NO_DEADLINE);
        CHECK_VALUE(pty_session_resize(&run.session, 24, 80), 0);
        CHECK_VALUE(run.session.state, PTY_SESSION_RUNNING);
    }
    CHECK_ERROR((int)pty_session_read(&run.session, run.output, 0, T0), EINVAL);
    CHECK_VALUE(pty_session_request_close(&run.session, T0), 0);
    finish();
}

struct test_case {
    const char *name;
    void (*before_prepare)(void);
    void (*run)(void);
};

static const struct test_case cases[] = {
    {"start", before_start, test_start},
    {"signals", NULL, test_signals},
    {"size", NULL, test_size},
    {"not-started", NULL, test_not_started},
    {"exit-output", NULL, test_exit_output},
    {"drain-bytes", NULL, test_drain_bytes},
    {"drain-time", NULL, test_drain_time},
    {"reopen", NULL, test_reopen},
    {"close-hup", NULL, test_close_hup},
    {"close-kill", NULL, test_close_kill},
    {"close-group", NULL, test_close_group},
    {"close-stopped", NULL, test_close_stopped},
    {"close-output", NULL, test_close_output},
    {"close-twice", NULL, test_close_twice},
    {"open-errors", NULL, test_open_errors},
    {"abandon", NULL, test_abandon},
    {"stolen-exit", NULL, test_stolen_exit},
    {"leaks", NULL, test_leaks},
    {"prepare-sigchld", before_prepare_sigchld, test_prepare},
    {"prepare-signals", before_prepare_signals, test_signals},
    {"prepare-closed-fds", before_prepare_closed_fds, test_prepare},
    {"idle", NULL, test_idle},
};

int main(int argc, char *argv[])
{
    /* The reports must work also in the test that closes 0, 1 and 2. */
    report_fd = fcntl(STDERR_FILENO, F_DUPFD_CLOEXEC, 10);
    if (argc != 3 || report_fd < 0) {
        return 2;
    }
    program = argv[2];
    for (size_t i = 0; i < sizeof cases / sizeof cases[0]; i++) {
        if (strcmp(argv[1], cases[i].name) == 0) {
            /* The test can inherit SIGPIPE ignored, and that would hide a missing preparation. */
            (void)signal(SIGPIPE, SIG_DFL);
            if (cases[i].before_prepare != NULL) {
                cases[i].before_prepare();
            }
            CHECK(agentd_prepare_process() == 0);
            cases[i].run();
            return failed ? 1 : 0;
        }
    }
    return 2;
}
