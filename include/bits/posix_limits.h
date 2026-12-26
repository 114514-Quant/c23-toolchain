/* <bits/posix_limits.h> — POSIX/GNU extensions of <limits.h> (phase 2, ELEC-500).
 * Included by <limits.h> only when __C23_POSIX_VISIBLE (see <bits/features.h>); never include it
 * directly.  Values are the Linux x86-64 limits (the same numbers glibc's
 * <limits.h> / <linux/limits.h> expose).
 * OWNER: task PH2-POSIX-UNISTD. */
#ifndef _C23_POSIX_LIMITS_H
#define _C23_POSIX_LIMITS_H

/* Maximum length (including the terminating NUL) of a pathname.  Linux
 * hard-codes 4096 (<linux/limits.h> PATH_MAX). */
#define PATH_MAX 4096

/* Maximum length of a file name (one path component), NUL included. */
#define NAME_MAX 255

/* Maximum amount of a pipe write that is atomic (POSIX: >= _POSIX_PIPE_BUF). */
#define PIPE_BUF 4096

/* Maximum number of iovec structures per readv/writev (Linux UIO_MAXIOV). */
#define IOV_MAX 1024

/* Maximum value of an object of type ssize_t (LP64: LONG_MAX; <limits.h> is
 * always included before this file by <limits.h> itself). */
#ifndef SSIZE_MAX
#define SSIZE_MAX LONG_MAX
#endif

/* Maximum host name length (not including the NUL), <linux/limits.h>. */
#define HOST_NAME_MAX 64

/* Maximum length of one input line (POSIX minimum 2048; glibc's value). */
#define LINE_MAX 2048

/* Maximum number of supplementary group IDs (Linux NGROUPS_MAX). */
#define NGROUPS_MAX 65536

/* Maximum length of a login name (glibc <bits/local_lim.h>). */
#define LOGIN_NAME_MAX 256

/* Maximum number of bytes in a terminal device pathname (glibc). */
#define TTY_NAME_MAX 32

/* Maximum number of bytes in a timezone name (glibc, POSIX minimum). */
#define TZNAME_MAX 6

#endif /* !_C23_POSIX_LIMITS_H */
