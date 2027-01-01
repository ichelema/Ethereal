#include "pty_session.h"

#include <errno.h>
#include <fcntl.h>
#include <pthread.h>
#include <signal.h>
#include <stdbool.h>
#include <stdlib.h>
#include <sys/ioctl.h>
#include <sys/pidfd.h>
#include <sys/syscall.h>
#include <sys/wait.h>
#include <unistd.h>

/* glibc keeps the signals below SIGRTMIN for itself and its sigaction() refuses them. The process
 * can still inherit them as ignored, and then every program would. */
static int reset_libc_signals(void)
{
    /* The sigaction of the kernel on x86_64: handler, flags, restorer, mask. Zeros are SIG_DFL. */
    const unsigned long by_default[4] = {0};
    for (int number = __SIGRTMIN; number < SIGRTMIN; number++) {
        if (syscall(SYS_rt_sigaction, number, by_default, NULL, sizeof by_default[3]) != 0) {
            return -1;
        }
    }
    return 0;
}

int agentd_prepare_process(void)
{
    /* open() returns the lowest free descriptor: here, the closed one. */
    for (int fd = STDIN_FILENO; fd <= STDERR_FILENO; fd++) {
        if (fcntl(fd, F_GETFD) < 0 && open("/dev/null", O_RDWR) < 0) {
            return -1;
        }
    }
    if (close_range(STDERR_FILENO + 1, ~0U, CLOSE_RANGE_CLOEXEC) != 0) {
        return -1;
    }
    const struct sigaction by_default = {.sa_handler = SIG_DFL};
    const struct sigaction ignored = {.sa_handler = SIG_IGN};
    if (reset_libc_signals() != 0 || sigaction(SIGCHLD, &by_default, NULL) != 0) {
        return -1;
    }
    return sigaction(SIGPIPE, &ignored, NULL);
}

static void close_descriptor(int *fd)
{
    if (*fd >= 0) {
        const int error = errno;
        (void)close(*fd);
        errno = error;
        *fd = -1;
    }
}

static bool has_pty(const struct pty_session *session)
{
    return (bool)(session->state != PTY_SESSION_CLOSED && session->state != PTY_SESSION_REAPING);
}

/* Signals the program and nothing else. Through the pidfd a signal never reaches a process that
 * has taken over the PID. Without a pidfd, the child has just been started and nobody has
 * collected it. */
static int signal_program(const struct pty_session *session, int number)
{
    if (session->pidfd < 0) {
        return kill(session->pid, number);
    }
    return pidfd_send_signal(session->pidfd, number, NULL, 0);
}

static void finish_draining(struct pty_session *session)
{
    close_descriptor(&session->master);
    session->state = PTY_SESSION_CLOSED;
}

/* The size in pixels becomes 0, which means unknown. */
static int set_size(int master, unsigned short rows, unsigned short columns)
{
    const struct winsize size = {.ws_row = rows, .ws_col = columns};
    return ioctl(master, TIOCSWINSZ, &size);
}

/* Returns the master, with the path of its slave in `slave`, or -1 with errno. */
static int open_master(const struct pty_command *command, char *slave, size_t slave_size)
{
    int master = posix_openpt(O_RDWR | O_NOCTTY | O_NONBLOCK | O_CLOEXEC);
    if (master < 0) {
        return -1;
    }
    if (grantpt(master) != 0 || unlockpt(master) != 0 ||
        ptsname_r(master, slave, slave_size) != 0 ||
        set_size(master, command->rows, command->columns) != 0) {
        close_descriptor(&master);
    }
    return master;
}

/* From here to execve() the child calls only async-signal-safe functions. */

_Noreturn static void fail_child(int status_fd, enum pty_start_step step)
{
    const struct pty_exit failure = {PTY_EXIT_NOT_STARTED, step, errno};
    (void)!write(status_fd, &failure, sizeof failure);
    _exit(127);
}

_Noreturn static void run_child(const struct pty_command *command, const char *slave, int status_fd)
{
    /* First the actions, then the mask: a signal that is already pending finds its default action.
     * The call fails for SIGKILL and SIGSTOP, which never change, and for the signals of glibc,
     * which agentd_prepare_process() has reset. */
    const struct sigaction by_default = {.sa_handler = SIG_DFL};
    for (int number = 1; number < NSIG; number++) {
        (void)sigaction(number, &by_default, NULL);
    }
    sigset_t none;
    (void)sigemptyset(&none);
    (void)pthread_sigmask(SIG_SETMASK, &none, NULL);

    if (setsid() < 0) {
        fail_child(status_fd, PTY_START_SETSID);
    }
    /* Without O_NOCTTY the slave becomes the controlling terminal. */
    const int fd = open(slave, O_RDWR | O_CLOEXEC);
    if (fd < 0) {
        fail_child(status_fd, PTY_START_OPEN);
    }
    if (dup2(fd, STDIN_FILENO) < 0 || dup2(fd, STDOUT_FILENO) < 0 || dup2(fd, STDERR_FILENO) < 0) {
        fail_child(status_fd, PTY_START_DUP2);
    }
    (void)execve(command->path, command->argv, command->envp);
    fail_child(status_fd, PTY_START_EXECVE);
}

/* Starts the child with every signal blocked: no handler of the caller can run in it. */
static pid_t start_child(const struct pty_command *command, const char *slave, int status_fd)
{
    sigset_t all;
    sigset_t previous;
    (void)sigfillset(&all);
    (void)pthread_sigmask(SIG_SETMASK, &all, &previous);
    const pid_t pid = fork();
    if (pid == 0) {
        run_child(command, slave, status_fd);
    }
    (void)pthread_sigmask(SIG_SETMASK, &previous, NULL);
    return pid;
}

int pty_session_open(struct pty_session *session, const struct pty_command *command)
{
    *session = (struct pty_session){.master = -1, .pidfd = -1, .status_fd = -1};
    if (command->rows == 0 || command->columns == 0) {
        errno = EINVAL;
        return -1;
    }
    char slave[64];
    int master = open_master(command, slave, sizeof slave);
    if (master < 0) {
        return -1;
    }
    int status[2] = {-1, -1};
    pid_t pid = -1;
    if (pipe2(status, O_CLOEXEC | O_NONBLOCK) == 0) {
        pid = start_child(command, slave, status[1]);
    }
    if (pid < 0) {
        close_descriptor(&master);
        close_descriptor(&status[0]);
        close_descriptor(&status[1]);
        return -1;
    }
    session->state = PTY_SESSION_RUNNING;
    session->pid = pid;
    session->master = master;
    session->status_fd = status[0];
    session->pidfd = pidfd_open(pid, 0);
    close_descriptor(&status[1]);
    if (session->pidfd < 0) {
        const int error = errno;
        pty_session_abandon(session);
        errno = error;
        return -1;
    }
    return 0;
}

void pty_session_abandon(struct pty_session *session)
{
    if (!has_pty(session)) {
        return;
    }
    const bool collected = session->state == PTY_SESSION_DRAINING;
    if (!collected) {
        (void)signal_program(session, SIGKILL);
    }
    close_descriptor(&session->master);
    close_descriptor(&session->pidfd);
    close_descriptor(&session->status_fd);
    session->state = collected ? PTY_SESSION_CLOSED : PTY_SESSION_REAPING;
}

int pty_session_resize(struct pty_session *session, unsigned short rows, unsigned short columns)
{
    if (rows == 0 || columns == 0) {
        errno = EINVAL;
        return -1;
    }
    if (!has_pty(session)) {
        errno = EBADF;
        return -1;
    }
    /* The kernel compares the pixels too, and the program can have set them. */
    struct winsize size;
    if (ioctl(session->master, TIOCGWINSZ, &size) != 0) {
        return -1;
    }
    if (size.ws_row == rows && size.ws_col == columns) {
        return 0;
    }
    return set_size(session->master, rows, columns);
}

ssize_t pty_session_read(struct pty_session *session, void *buffer, size_t size, int64_t now_ms)
{
    if (size == 0) {
        errno = EINVAL;
        return -1;
    }
    if (!has_pty(session)) {
        return 0;
    }
    const bool draining = session->state == PTY_SESSION_DRAINING;
    if (draining && size > PTY_SESSION_DRAIN_BYTES - session->drained) {
        size = PTY_SESSION_DRAIN_BYTES - session->drained;
    }
    ssize_t count = read(session->master, buffer, size);
    if (count < 0) {
        /* EIO: no process holds the terminal open now, but the program can open it again. */
        if (errno != EAGAIN && errno != EIO) {
            return -1;
        }
        count = 0;
    }
    if (draining) {
        session->drained += (size_t)count;
        if (count == 0 || session->drained == PTY_SESSION_DRAIN_BYTES ||
            now_ms >= session->deadline_ms) {
            finish_draining(session);
        }
    }
    return count;
}

int pty_session_request_close(struct pty_session *session, int64_t now_ms)
{
    if (session->state != PTY_SESSION_RUNNING) {
        return 0;
    }
    if (signal_program(session, SIGHUP) != 0) {
        return -1;
    }
    /* A stopped program acts on SIGHUP only when it continues. */
    (void)signal_program(session, SIGCONT);
    session->state = PTY_SESSION_CLOSING;
    session->deadline_ms = now_ms + PTY_SESSION_CLOSE_MS;
    return 0;
}

/* `info` is NULL when the exit status is lost. */
static struct pty_exit read_exit(int status_fd, const siginfo_t *info)
{
    /* The write end is closed: the pipe has the whole report of fail_child() or nothing. The report
     * wins over the exit status, because it says why the program did not run. */
    struct pty_exit failure;
    if (read(status_fd, &failure, sizeof failure) == (ssize_t)sizeof failure) {
        return failure;
    }
    if (info == NULL) {
        return (struct pty_exit){.kind = PTY_EXIT_UNKNOWN};
    }
    return (struct pty_exit){
        .kind = info->si_code == CLD_EXITED ? PTY_EXIT_CODE : PTY_EXIT_SIGNAL,
        .value = info->si_status,
    };
}

int pty_session_collect(struct pty_session *session, int64_t now_ms)
{
    if (session->state == PTY_SESSION_CLOSED || session->state == PTY_SESSION_DRAINING) {
        return 1;
    }
    const bool given_up = session->state == PTY_SESSION_REAPING;
    siginfo_t info = {0};
    const int result = given_up
                           ? waitid(P_PID, (id_t)session->pid, &info, WEXITED | WNOHANG)
                           : waitid(P_PIDFD, (id_t)session->pidfd, &info, WEXITED | WNOHANG);
    if (result == 0 && info.si_pid == 0) {
        return 0;
    }
    /* An error is final (ECHILD): the process is no longer ours, so the session must not wait for
     * it or signal it. */
    if (given_up) {
        session->state = PTY_SESSION_CLOSED;
        return 1;
    }
    session->exit = read_exit(session->status_fd, result == 0 ? &info : NULL);
    close_descriptor(&session->pidfd);
    close_descriptor(&session->status_fd);
    session->state = PTY_SESSION_DRAINING;
    session->deadline_ms = now_ms + PTY_SESSION_DRAIN_MS;
    return 1;
}

int pty_session_check_time(struct pty_session *session, int64_t now_ms)
{
    const int64_t deadline_ms = pty_session_deadline(session);
    if (deadline_ms == PTY_SESSION_NO_DEADLINE || now_ms < deadline_ms) {
        return 0;
    }
    if (session->state == PTY_SESSION_DRAINING) {
        finish_draining(session);
        return 0;
    }
    if (signal_program(session, SIGKILL) != 0) {
        /* A deadline that stays in the past would keep the caller busy for nothing. */
        session->state = PTY_SESSION_RUNNING;
        return -1;
    }
    session->state = PTY_SESSION_KILLED;
    return 0;
}

int64_t pty_session_deadline(const struct pty_session *session)
{
    if (session->state == PTY_SESSION_CLOSING || session->state == PTY_SESSION_DRAINING) {
        return session->deadline_ms;
    }
    return PTY_SESSION_NO_DEADLINE;
}
