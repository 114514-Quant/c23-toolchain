/* pipe_util.c - see pipe_util.h.  pipe/read/write/close come from
 * <unistd.h>, which both the toolchain libc (POSIX-UNISTD) and a glibc
 * oracle provide.  The feature macro is required by the toolchain libc's
 * strict-ISO default (see bits/features.h); glibc ignores it. */
#define _DEFAULT_SOURCE 1
#include <unistd.h>
int t_pipe(int fds[2]) { return pipe(fds); }
long t_write(int fd, const void *buf, unsigned long n) { return (long) write(fd, buf, n); }
long t_read(int fd, void *buf, unsigned long n) { return (long) read(fd, buf, n); }
int t_close(int fd) { return close(fd); }
