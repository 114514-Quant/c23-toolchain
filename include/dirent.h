/* dirent.h — POSIX directory entries (phase 2, ELEC-500; task PH2-POSIX-FS).
 *
 * Directory iteration is built on SYS_getdents64: the kernel's
 * linux_dirent64 records are parsed into struct dirent, so d_type carries
 * the kernel's DT_* value directly.  DIR is opaque; its contents are
 * defined in libc/src/posix/fs/dirent.c.
 */
#ifndef _C23_DIRENT_H
#define _C23_DIRENT_H

#include <stddef.h>             /* size_t */

#ifdef __cplusplus
extern "C" {
#endif

/* Types POSIX requires <dirent.h> to define (identical to <sys/types.h>). */
#ifndef __C23_DEFINED_ino_t
#define __C23_DEFINED_ino_t
typedef unsigned long ino_t;    /* file serial number */
#endif
#ifndef __C23_DEFINED_off_t
#define __C23_DEFINED_off_t
typedef long off_t;             /* LP64: 64-bit file offsets */
#endif

/* File types for d_type (Linux values). */
#define DT_UNKNOWN      0
#define DT_FIFO         1
#define DT_CHR          2
#define DT_DIR          4
#define DT_BLK          6
#define DT_REG          8
#define DT_LNK          10
#define DT_SOCK         12

struct dirent {
  ino_t d_ino;                  /* file serial number */
  off_t d_off;                  /* offset to the next dirent */
  unsigned short d_reclen;      /* length of this dirent */
  unsigned char d_type;         /* file type (DT_*) */
  char d_name[256];             /* file name, NUL-terminated */
};

typedef struct __c23_DIR DIR;

DIR *opendir(const char *name);
DIR *fdopendir(int fd);
struct dirent *readdir(DIR *dir);
int closedir(DIR *dir);
void rewinddir(DIR *dir);
int dirfd(DIR *dir);
int scandir(const char *dir, struct dirent ***namelist,
            int (*sel)(const struct dirent *),
            int (*cmp)(const struct dirent **, const struct dirent **));
int alphasort(const struct dirent **a, const struct dirent **b);

#ifdef __cplusplus
}
#endif

#endif /* _C23_DIRENT_H */
