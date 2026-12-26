/* <unistd.h> — POSIX standard symbolic constants and functions (phase 2,
 * ELEC-500, task PH2-POSIX-UNISTD).  Target: x86-64 Linux; every function is
 * implemented directly on the Linux system call ABI
 * (libc/src/posix/unistd/, libc/src/internal/syscall.h).
 *
 * POSIX/GNU declarations that are not part of ISO C are visible unless the
 * program is compiled in a strict ISO mode without _POSIX_C_SOURCE /
 * _XOPEN_SOURCE / _GNU_SOURCE / _DEFAULT_SOURCE (see <bits/features.h>).
 */
#ifndef _UNISTD_H
#define _UNISTD_H

#include <bits/features.h>

#if __C23_POSIX_VISIBLE

#include <stddef.h>        /* size_t */
#include <sys/types.h>     /* ssize_t, off_t, pid_t, uid_t, gid_t, useconds_t */

#ifdef __cplusplus
extern "C" {
#endif

/* The process environment block (defined in libc/src/process/env.c). */
extern char **environ;

/* Standard file descriptor numbers. */
#define STDIN_FILENO  0
#define STDOUT_FILENO 1
#define STDERR_FILENO 2

/* access()/faccessat() mode bits. */
#define F_OK 0
#define X_OK 1
#define W_OK 2
#define R_OK 4

/* lseek()/fseek-style origins (also in <stdio.h>; guarded there). */
#ifndef SEEK_SET
#define SEEK_SET 0
#define SEEK_CUR 1
#define SEEK_END 2
#endif

/* POSIX version this libc conforms to (POSIX.1-2008, like glibc). */
#define _POSIX_VERSION 200809L

/* Values for sysconf().  The numbers are this implementation's own (the
 * names are POSIX); programs must use the macros, never the numbers. */
#define _SC_ARG_MAX          1
#define _SC_CHILD_MAX        2
#define _SC_CLK_TCK          3
#define _SC_NGROUPS_MAX      4
#define _SC_OPEN_MAX         5
#define _SC_STREAM_MAX       6
#define _SC_TZNAME_MAX       7
#define _SC_JOB_CONTROL      8
#define _SC_SAVED_IDS        9
#define _SC_VERSION          10
#define _SC_PAGESIZE         11
#define _SC_PAGE_SIZE        _SC_PAGESIZE
#define _SC_NPROCESSORS_CONF 12
#define _SC_NPROCESSORS_ONLN 13
#define _SC_PHYS_PAGES       14
#define _SC_AVPHYS_PAGES     15

/* Process termination that runs no atexit handlers and no signal handlers. */
void _exit(int status);

/* File descriptor operations. */
int    close(int fd);
ssize_t read(int fd, void *buf, size_t count);
ssize_t write(int fd, const void *buf, size_t count);
off_t  lseek(int fd, off_t offset, int whence);
ssize_t pread(int fd, void *buf, size_t count, off_t offset);
ssize_t pwrite(int fd, const void *buf, size_t count, off_t offset);
int    dup(int fd);
int    dup2(int fd, int fd2);
int    dup3(int fd, int fd2, int flags);
int    pipe(int pipefd[2]);
int    pipe2(int pipefd[2], int flags);
int    fsync(int fd);
int    fdatasync(int fd);
int    ftruncate(int fd, off_t length);
int    truncate(const char *path, off_t length);

/* File system operations. */
int    access(const char *path, int mode);
int    faccessat(int dirfd, const char *path, int mode, int flags);
int    unlink(const char *path);
int    unlinkat(int dirfd, const char *path, int flags);
int    rmdir(const char *path);
int    link(const char *oldpath, const char *newpath);
int    linkat(int olddirfd, const char *oldpath, int newdirfd, const char *newpath, int flags);
int    symlink(const char *target, const char *linkpath);
int    symlinkat(const char *target, int newdirfd, const char *linkpath);
ssize_t readlink(const char *path, char *buf, size_t bufsiz);
ssize_t readlinkat(int dirfd, const char *path, char *buf, size_t bufsiz);
int    chdir(const char *path);
int    fchdir(int fd);
char  *getcwd(char *buf, size_t size);
int    chown(const char *path, uid_t owner, gid_t group);
int    fchown(int fd, uid_t owner, gid_t group);
int    lchown(const char *path, uid_t owner, gid_t group);

/* Process identity and control. */
pid_t  getpid(void);
pid_t  getppid(void);
uid_t  getuid(void);
uid_t  geteuid(void);
gid_t  getgid(void);
gid_t  getegid(void);
int    setuid(uid_t uid);
int    setgid(gid_t gid);
pid_t  setsid(void);
pid_t  getsid(pid_t pid);
pid_t  getpgrp(void);
int    setpgid(pid_t pid, pid_t pgid);
pid_t  getpgid(pid_t pid);

/* Process creation and execution. */
pid_t  fork(void);
pid_t  vfork(void);
int    execve(const char *path, char *const argv[], char *const envp[]);
int    execv(const char *path, char *const argv[]);
int    execvp(const char *file, char *const argv[]);
int    execvpe(const char *file, char *const argv[], char *const envp[]);
int    execl(const char *path, const char *arg, ... /* (char *) NULL */);
int    execlp(const char *file, const char *arg, ... /* (char *) NULL */);
int    execle(const char *path, const char *arg, ... /*, (char *) NULL, char *const envp[] */);

/* System configuration. */
long   sysconf(int name);
int    getpagesize(void);
int    gethostname(char *name, size_t len);

/* Terminals. */
int    isatty(int fd);
char  *ttyname(int fd);
int    ttyname_r(int fd, char *buf, size_t buflen);

/* Sleeping and signals. */
unsigned int sleep(unsigned int seconds);
int    usleep(useconds_t usec);
unsigned int alarm(unsigned int seconds);
int    pause(void);

/* Raw system call entry: the first argument is the kernel call number
 * (<sys/syscall.h>), the rest are the call's arguments (up to six, each of
 * pointer or long size).  Returns the kernel result, or -1 with errno set. */
long   syscall(long number, ...);

/* getopt() — POSIX option parsing; the variables are shared with <getopt.h>. */
extern char *optarg;
extern int   optind, opterr, optopt;
int    getopt(int argc, char *const argv[], const char *optstring);

#ifdef __cplusplus
}
#endif

#endif /* __C23_POSIX_VISIBLE */

#endif /* !_UNISTD_H */
