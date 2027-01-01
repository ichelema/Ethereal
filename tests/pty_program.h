#ifndef ETHEREAL_PTY_PROGRAM_H
#define ETHEREAL_PTY_PROGRAM_H

/* What pty_program and pty_session_test must agree on. */

#include <stddef.h>
#include <sys/types.h>

/* The seconds after which a process left behind by a failed test ends by itself. */
#define LIFETIME 30

/* The byte at offset i of the output pattern is i % PATTERN_PERIOD. */
#define PATTERN_PERIOD 251

/* What `fill`, `flood` and `share-group` write to the descriptor of their argument. */
struct job_report {
    pid_t job;
    size_t written;
};

#endif
