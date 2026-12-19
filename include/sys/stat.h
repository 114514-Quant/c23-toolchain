/* sys/stat.h — POSIX file status (phase 2, ELEC-500; task PH2-POSIX-FS).
 *
 * struct stat uses the Linux x86-64 kernel layout exactly (what SYS_fstat /
 * SYS_newfstatat fill in), so the kernel buffer is used unchanged.  The
 * S_IS* / S_IF* macros take the Linux values.  The types shared with
 * <sys/types.h> (provided by task PH2-POSIX-UNISTD) are defined here with
 * the agreed __C23_DEFINED_<name> guards so that both inclusion orders work.
 */
#ifndef _C23_SYS_STAT_H
#define _C23_SYS_STAT_H

#include <time.h>               /* time_t, struct timespec */

#ifdef __cplusplus
extern "C" {
#endif

/* Types POSIX requires <sys/stat.h> to define (identical to <sys/types.h>). */
#ifndef __C23_DEFINED_dev_t
#define __C23_DEFINED_dev_t
typedef unsigned long dev_t;    /* device id (kernel: unsigned long) */
#endif
#ifndef __C23_DEFINED_ino_t
#define __C23_DEFINED_ino_t
typedef unsigned long ino_t;    /* file serial number */
#endif
#ifndef __C23_DEFINED_mode_t
#define __C23_DEFINED_mode_t
typedef unsigned int mode_t;    /* file mode */
#endif
#ifndef __C23_DEFINED_nlink_t
#define __C23_DEFINED_nlink_t
typedef unsigned long nlink_t;  /* number of hard links */
#endif
#ifndef __C23_DEFINED_uid_t
#define __C23_DEFINED_uid_t
typedef unsigned int uid_t;     /* user id */
#endif
#ifndef __C23_DEFINED_gid_t
#define __C23_DEFINED_gid_t
typedef unsigned int gid_t;     /* group id */
#endif
#ifndef __C23_DEFINED_off_t
#define __C23_DEFINED_off_t
typedef long off_t;             /* file size / offsets (LP64) */
#endif
#ifndef __C23_DEFINED_blksize_t
#define __C23_DEFINED_blksize_t
typedef long blksize_t;         /* preferred block size */
#endif
#ifndef __C23_DEFINED_blkcnt_t
#define __C23_DEFINED_blkcnt_t
typedef long blkcnt_t;          /* 512-byte block count */
#endif

/* struct stat: the Linux x86-64 kernel layout (SYS_fstat / SYS_newfstatat).
 * sizeof == 144; no padding beyond the kernel's own __pad0 and the three
 * trailing reserved longs the kernel leaves untouched. */
struct stat {
  dev_t st_dev;                 /* device */
  ino_t st_ino;                 /* file serial number */
  nlink_t st_nlink;             /* hard link count */
  mode_t st_mode;               /* file mode and type */
  uid_t st_uid;                 /* owner user id */
  gid_t st_gid;                 /* owner group id */
  unsigned int __c23_pad0;      /* kernel layout padding */
  dev_t st_rdev;                /* device number if a device file */
  off_t st_size;                /* size in bytes */
  blksize_t st_blksize;         /* preferred I/O block size */
  blkcnt_t st_blocks;           /* number of 512-byte blocks allocated */
  struct timespec st_atim;      /* last access time */
  struct timespec st_mtim;      /* last data modification time */
  struct timespec st_ctim;      /* last status change time */
  long __c23_unused[3];         /* kernel reserved (layout must be 144 bytes) */
};

/* Old-style names for the timespec fields (glibc-compatible). */
#define st_atime st_atim.tv_sec
#define st_mtime st_mtim.tv_sec
#define st_ctime st_ctim.tv_sec

/* File type (Linux values). */
#define S_IFMT  0170000         /* bits that determine the file type */
#define S_IFBLK 0060000
#define S_IFCHR 0020000
#define S_IFIFO 0010000
#define S_IFREG 0100000
#define S_IFDIR 0040000
#define S_IFLNK 0120000
#define S_IFSOCK 0140000

#define S_ISREG(m)  (((m) & S_IFMT) == S_IFREG)
#define S_ISDIR(m)  (((m) & S_IFMT) == S_IFDIR)
#define S_ISCHR(m)  (((m) & S_IFMT) == S_IFCHR)
#define S_ISBLK(m)  (((m) & S_IFMT) == S_IFBLK)
#define S_ISFIFO(m) (((m) & S_IFMT) == S_IFIFO)
#define S_ISLNK(m)  (((m) & S_IFMT) == S_IFLNK)
#define S_ISSOCK(m) (((m) & S_IFMT) == S_IFSOCK)

/* Permission bits (Linux values). */
#define S_ISUID 04000
#define S_ISGID 02000
#define S_ISVTX 01000
#define S_IRWXU 00700
#define S_IRUSR 00400
#define S_IWUSR 00200
#define S_IXUSR 00100
#define S_IRWXG 00070
#define S_IRGRP 00040
#define S_IWGRP 00020
#define S_IXGRP 00010
#define S_IRWXO 00007
#define S_IROTH 00004
#define S_IWOTH 00002
#define S_IXOTH 00001

int stat(const char *restrict path, struct stat *restrict buf);
int fstat(int fd, struct stat *buf);
int lstat(const char *restrict path, struct stat *restrict buf);
int fstatat(int dirfd, const char *restrict path, struct stat *restrict buf,
            int flags);
int mkdir(const char *path, mode_t mode);
int mkdirat(int dirfd, const char *path, mode_t mode);
int chmod(const char *path, mode_t mode);
int fchmod(int fd, mode_t mode);
int fchmodat(int dirfd, const char *path, mode_t mode, int flags);
mode_t umask(mode_t cmask);
int mkfifo(const char *path, mode_t mode);
int mkfifoat(int dirfd, const char *path, mode_t mode);
int mknod(const char *path, mode_t mode, dev_t dev);
int mknodat(int dirfd, const char *path, mode_t mode, dev_t dev);
int utimensat(int dirfd, const char *path, const struct timespec times[2],
              int flags);
int futimens(int fd, const struct timespec times[2]);

#ifdef __cplusplus
}
#endif

#endif /* _C23_SYS_STAT_H */
