/* fcntl.h — POSIX file control (phase 2, ELEC-500; task PH2-POSIX-FS).
 *
 * File open flags and fcntl() commands use the Linux x86-64 ABI values so
 * that they can be passed to SYS_openat / SYS_fcntl unchanged (see
 * libc/src/internal/syscall.h).  The types shared with <sys/types.h>
 * (provided by task PH2-POSIX-UNISTD) are defined here with the agreed
 * __C23_DEFINED_<name> guards so that both inclusion orders work.
 */
#ifndef _C23_FCNTL_H
#define _C23_FCNTL_H

#ifdef __cplusplus
extern "C" {
#endif

/* Types POSIX requires <fcntl.h> to define (identical to <sys/types.h>). */
#ifndef __C23_DEFINED_mode_t
#define __C23_DEFINED_mode_t
typedef unsigned int mode_t;
#endif
#ifndef __C23_DEFINED_off_t
#define __C23_DEFINED_off_t
typedef long off_t;             /* LP64: 64-bit file offsets */
#endif
#ifndef __C23_DEFINED_pid_t
#define __C23_DEFINED_pid_t
typedef int pid_t;
#endif
#ifndef NULL
#define NULL ((void *)0)
#endif

/* fcntl.h flags (Linux x86-64, from <asm/fcntl.h>). */
#define O_RDONLY        00
#define O_WRONLY        01
#define O_RDWR          02
#define O_ACCMODE       0000003

#define O_CREAT         0100
#define O_EXCL          0200
#define O_NOCTTY        0400
#define O_TRUNC         01000
#define O_APPEND        02000
#define O_NONBLOCK      04000
#define O_DSYNC         010000
#define O_SYNC          04010000
#define O_RSYNC         O_SYNC

#define O_DIRECTORY     0200000
#define O_NOFOLLOW      0400000
#define O_CLOEXEC       02000000
#define O_ASYNC         020000  /* SIGIO when the fd becomes readable */

/* fcntl() commands (Linux). */
#define F_DUPFD         0
#define F_GETFD         1
#define F_SETFD         2
#define F_GETFL         3
#define F_SETFL         4

/* Record locking (Linux x86-64 values; the third argument of fcntl() is a
 * `struct flock *`). */
#define F_GETLK         5       /* test for a conflicting lock */
#define F_SETLK         6       /* set or clear a lock; fail with EAGAIN */
#define F_SETLKW        7       /* set or clear a lock; wait for it */
#define F_RDLCK         0       /* shared read lock */
#define F_WRLCK         1       /* exclusive write lock */
#define F_UNLCK         2       /* release the lock */

/* x86-64 `struct flock` (the kernel ABI layout fcntl() passes through). */
struct flock {
	short l_type;          /* F_RDLCK, F_WRLCK or F_UNLCK */
	short l_whence;        /* SEEK_SET, SEEK_CUR or SEEK_END */
	off_t l_start;         /* offset from l_whence */
	off_t l_len;           /* 0 locks to end of file */
	pid_t l_pid;           /* holder of a conflicting lock (F_GETLK) */
};

#define F_SETOWN        8       /* SIGIO owner (process id) */
#define F_GETOWN        9       /* get the SIGIO owner */

#define F_LINUX_SPECIFIC_BASE 1024
#define F_DUPFD_CLOEXEC 1030    /* F_LINUX_SPECIFIC_BASE + 6 */

#define FD_CLOEXEC      1

/* *at() directory file descriptors (Linux). */
#define AT_FDCWD                (-100)  /* relative to the cwd */
#define AT_SYMLINK_NOFOLLOW     0x100   /* do not follow symbolic links */
#define AT_SYMLINK_FOLLOW       0x400
#define AT_REMOVEDIR            0x200   /* rmdir instead of unlink */
#define AT_EMPTY_PATH           0x1000  /* allow empty pathname */

int open(const char *path, int flags, ...);
int openat(int dirfd, const char *path, int flags, ...);
int creat(const char *path, mode_t mode);
int fcntl(int fd, int cmd, ...);

#ifdef __cplusplus
}
#endif

#endif /* _C23_FCNTL_H */
