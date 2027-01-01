#ifndef ETHEREAL_PTY_SESSION_H
#define ETHEREAL_PTY_SESSION_H

#include <stddef.h>
#include <stdint.h>
#include <sys/types.h>

/*
 * One program in one PTY, from start to close: rules R4 to R7 of
 * docs/adr/0003-agentd-threading-model.md.
 *
 * No function waits. Each one does a single step and returns, and the caller watches `master` and
 * `pidfd`. The caller must:
 *
 * - call agentd_prepare_process() once, before the first session and the first thread;
 * - pass as `now_ms` the CLOCK_MONOTONIC time in milliseconds, never another clock;
 * - call pty_session_read() after every event of `master`, until it returns 0 or the caller's own
 *   quota is used up. A short read is not the end of the output;
 * - call pty_session_collect() after every event of `pidfd`. When it returns 1, call
 *   pty_session_read() without waiting for an event: an idle master gives none;
 * - call pty_session_check_time() when pty_session_deadline() has passed;
 * - keep the memory of the session until the state is PTY_SESSION_CLOSED;
 * - never collect the child processes of the module elsewhere, and create its own descriptors
 *   close-on-exec.
 *
 * The module closes descriptors inside open, abandon, read, collect and check_time, and sets each
 * one to -1. Until the child of another session has finished its execve(), that child holds a copy
 * of every master: an event can still arrive for a session that is closed, and a background job of
 * that session sees its terminal close only then. Look a session up by ID when an event arrives.
 */

/* After the exit of the program, the module reads up to this much output, for up to this long.
 * A PTY holds at most 22510 bytes (measured), so only a background job reaches the first limit. */
#define PTY_SESSION_DRAIN_BYTES 65536
#define PTY_SESSION_DRAIN_MS 5000

/* How long a program may live after SIGHUP, before SIGKILL. */
#define PTY_SESSION_CLOSE_MS 5000

#define PTY_SESSION_NO_DEADLINE (-1)

enum pty_session_state {
    PTY_SESSION_CLOSED = 0, /* no descriptor and no process; also the state of a zeroed struct */
    PTY_SESSION_RUNNING,    /* the program is alive */
    PTY_SESSION_CLOSING,    /* SIGHUP and SIGCONT sent, SIGKILL follows at the deadline */
    PTY_SESSION_KILLED,     /* SIGKILL sent, the program has not exited yet */
    PTY_SESSION_DRAINING,   /* the program has exited, its last output is being read */
    PTY_SESSION_REAPING,    /* the session is given up, only the process is left to collect */
};

enum pty_exit_kind {
    PTY_EXIT_NONE = 0,    /* the program has not exited, or the session is given up */
    PTY_EXIT_CODE,        /* `value` is the exit code */
    PTY_EXIT_SIGNAL,      /* `value` is the signal that killed the program */
    PTY_EXIT_NOT_STARTED, /* `value` is the errno of `step`: the program never ran */
    PTY_EXIT_UNKNOWN,     /* another part of the process collected the child */
};

/* The steps of the child that can fail before the program runs. */
enum pty_start_step {
    PTY_START_NONE = 0,
    PTY_START_SETSID,
    PTY_START_OPEN,
    PTY_START_DUP2,
    PTY_START_EXECVE,
};

struct pty_exit {
    enum pty_exit_kind kind;
    enum pty_start_step step;
    int value;
};

/* The module does not search PATH and adds nothing to the environment. */
struct pty_command {
    const char *path;
    char *const *argv;
    char *const *envp;
    unsigned short rows;
    unsigned short columns;
};

/* The caller owns the memory and only reads the fields. */
struct pty_session {
    int64_t deadline_ms;
    size_t drained; /* bytes read after the exit of the program */
    enum pty_session_state state;
    pid_t pid; /* the process is gone in DRAINING and CLOSED: never signal it there */
    int master;
    int pidfd;
    int status_fd;        /* the child reports here a program that did not start */
    struct pty_exit exit; /* set by pty_session_collect(), still valid when the session is closed */
};

/*
 * Prepares the whole process: opens 0, 1 and 2 on /dev/null if they are closed, makes every other
 * inherited descriptor close-on-exec, sets SIGCHLD and the signals reserved by glibc to their
 * default action and ignores SIGPIPE. Returns 0, or -1 with errno.
 */
int agentd_prepare_process(void);

/*
 * Opens a PTY and starts the program in it. Returns 0 with the state RUNNING, or -1 with errno.
 * After -1 the state is CLOSED, or REAPING if the child exists but cannot be observed: call
 * pty_session_collect() at short intervals until the state is CLOSED. A size of 0 gives EINVAL.
 * A program that cannot be executed is not an error here: it is an exit, PTY_EXIT_NOT_STARTED.
 */
int pty_session_open(struct pty_session *session, const struct pty_command *command);

/*
 * Gives up a session, for a caller that cannot observe its pidfd: kills the program and closes the
 * PTY without reading it. Then collect the process as after a failed pty_session_open(): the pidfd
 * stays open until the process is collected. A program that refuses the signal (EPERM) can stay
 * alive, without a terminal.
 */
void pty_session_abandon(struct pty_session *session);

/*
 * Sets the size of the terminal. If rows or columns change, the program gets SIGWINCH and the size
 * in pixels becomes 0, unknown; otherwise nothing happens.
 * Returns 0, or -1 with errno: EINVAL for a size of 0, EBADF when the PTY is closed.
 */
int pty_session_resize(struct pty_session *session, unsigned short rows, unsigned short columns);

/*
 * Reads output, at most once. Returns the number of bytes, 0 if there is nothing to read now, or
 * -1 with errno; `size` must not be 0 (EINVAL). In DRAINING it closes the session when there is
 * nothing left to read or a limit is reached: the state then is CLOSED, also with a result above 0.
 */
ssize_t pty_session_read(struct pty_session *session, void *buffer, size_t size, int64_t now_ms);

/*
 * Asks the program to exit: SIGHUP and SIGCONT now, SIGKILL after PTY_SESSION_CLOSE_MS, always and
 * only to the main process. Keep reading its output. Returns 0, or -1 with errno if the kernel
 * refuses the signal: the session stays open. It does nothing in any state but RUNNING.
 */
int pty_session_request_close(struct pty_session *session, int64_t now_ms);

/*
 * Collects the program if it has exited. Returns 1 if the process is collected, now or before, and
 * 0 if it is not. 0 is possible even if the pidfd is ready, for example under a debugger.
 */
int pty_session_collect(struct pty_session *session, int64_t now_ms);

/*
 * Applies the deadline, if it has passed: CLOSING sends SIGKILL, DRAINING closes the session.
 * Returns 0, or -1 with errno if the kernel refuses SIGKILL: the session is then RUNNING again.
 */
int pty_session_check_time(struct pty_session *session, int64_t now_ms);

/* The time of the next pty_session_check_time(), or PTY_SESSION_NO_DEADLINE. */
int64_t pty_session_deadline(const struct pty_session *session);

#endif
