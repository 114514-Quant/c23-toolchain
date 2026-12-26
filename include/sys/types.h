/* <sys/types.h> — POSIX basic system data types (phase 2, ELEC-500, task
 * PH2-POSIX-UNISTD).  Target: x86-64 Linux, LP64 (docs/DESIGN.md §2), the
 * sizes and layouts match the x86-64 Linux kernel ABI and glibc.
 *
 * Every type is guarded so that other headers (<unistd.h>, <sys/stat.h>, ...)
 * can include this file or repeat the typedef without conflicts; C23 allows
 * repeated typedefs of the same type anyway.
 */
#ifndef _SYS_TYPES_H
#define _SYS_TYPES_H

#include <stddef.h>      /* size_t */
#include <bits/features.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Signed result of a read/write/... byte count, or -1 on error. */
typedef long ssize_t;

/* File offset (lseek, pread, ...); 64 bits on LP64. */
typedef long off_t;

/* Process ID and process group ID. */
#ifndef __C23_PID_T_DEFINED
#define __C23_PID_T_DEFINED
typedef int pid_t;
#endif

/* User ID, group ID (unsigned in the kernel ABI). */
typedef unsigned int uid_t;
typedef unsigned int gid_t;

/* General-purpose ID (e.g. for getpriority); <sys/wait.h> repeats it. */
#ifndef __C23_ID_T_DEFINED
#define __C23_ID_T_DEFINED
typedef unsigned int id_t;
#endif

/* File mode (st_mode); 32 bits. */
typedef unsigned int mode_t;

/* Device number (st_dev), inode number (st_ino), link count (st_nlink). */
typedef unsigned long dev_t;
typedef unsigned long ino_t;
typedef unsigned long nlink_t;

/* Preferred I/O block size (st_blksize) and block count (st_blocks). */
typedef long blksize_t;
typedef long blkcnt_t;

/* Microsecond and signed-microsecond time intervals (gettimeofday, usleep). */
typedef unsigned int useconds_t;
typedef long suseconds_t;

/* Clock identifier for clock_gettime / clock_nanosleep (kernel ABI: int). */
typedef int clockid_t;

/* Calendar time in seconds; same type <time.h> defines. */
typedef long time_t;

/* Processor time; same type <time.h> defines. */
typedef long clock_t;

/* IPC key (XSI); not used by this libc, provided for completeness. */
typedef int key_t;

#ifdef __cplusplus
}
#endif

#endif /* !_SYS_TYPES_H */
