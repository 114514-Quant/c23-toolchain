/* pipe_util.h - shared pipe/read/write/close helpers for the p2_time tests.
 * The helpers map to the real <unistd.h> functions, which both the
 * toolchain libc (POSIX-UNISTD) and a glibc oracle provide. */
#ifndef T_PIPE_UTIL_H
#define T_PIPE_UTIL_H
int t_pipe(int fds[2]);
long t_write(int fd, const void *buf, unsigned long n);
long t_read(int fd, void *buf, unsigned long n);
int t_close(int fd);
#endif
