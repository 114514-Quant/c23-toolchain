#define _DEFAULT_SOURCE
/* dirent.c — directory iteration. phase 2 (ELEC-500, PH2-POSIX-FS).
 *
 * opendir()/readdir()/closedir()/rewinddir()/dirfd()/fdopendir() are built
 * on SYS_getdents64: each refill pulls a block of kernel linux_dirent64
 * records into the DIR buffer, and readdir() parses one record at a time
 * into the DIR's own struct dirent (the only pointer readdir may return).
 * scandir() collects malloc'd copies of the selected entries and sorts them
 * with qsort() and the caller's comparator.
 */

#include <dirent.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <fcntl.h>
#include "../../internal/syscall.h"

/* Kernel linux_dirent64 layout (from <linux/dirent.h>): the record is
 * reclen bytes long, name[] is NUL-terminated and padded to 8 bytes. */
#define D64_INO_OFF    0        /* u64 d_ino */
#define D64_OFF_OFF    8        /* s64 d_off */
#define D64_RECLEN_OFF 16       /* u16 d_reclen */
#define D64_NAME_OFF   19       /* char d_name[] */

struct __c23_DIR {
  int fd;                       /* directory file descriptor */
  int pos;                      /* offset of the next unparsed record */
  int len;                      /* valid bytes in buf */
  struct dirent cur;            /* entry readdir() currently returns */
  char buf[4096];               /* getdents64 refill buffer */
};

DIR *fdopendir(int fd)
{
  DIR *d = malloc(sizeof *d);
  if (d == NULL) {
    errno = ENOMEM;
    return NULL;
  }
  d->fd = fd;
  d->pos = 0;
  d->len = 0;
  return d;
}

DIR *opendir(const char *name)
{
  int fd = (int)__syscall_ret(__syscall4(SYS_openat, (long)AT_FDCWD,
                                         (long)name,
                                         O_RDONLY | O_DIRECTORY | O_CLOEXEC, 0));
  if (fd < 0)
    return NULL;
  return fdopendir(fd);
}

int dirfd(DIR *dir)
{
  return dir->fd;
}

int closedir(DIR *dir)
{
  long r = __syscall1(SYS_close, dir->fd);
  free(dir);
  return (int)__syscall_ret(r);
}

void rewinddir(DIR *dir)
{
  __syscall3(SYS_lseek, dir->fd, 0, 0 /* SEEK_SET */);
  dir->pos = 0;
  dir->len = 0;
}

static int refill(DIR *dir)
{
  long n = __syscall3(SYS_getdents64, dir->fd, (long)dir->buf,
                      (long)sizeof dir->buf);
  if (n < 0) {
    __syscall_ret(n);           /* set errno */
    return -1;
  }
  if (n == 0)
    return 1;                   /* end of directory */
  dir->len = (int)n;
  dir->pos = 0;
  return 0;
}

struct dirent *readdir(DIR *dir)
{
  if (dir == NULL)
    return NULL;
  if (dir->pos >= dir->len) {
    int r = refill(dir);
    if (r != 0)
      return NULL;              /* error (errno set) or end of directory */
  }
  const unsigned char *p = (const unsigned char *)dir->buf + dir->pos;
  unsigned short reclen = (unsigned short)(p[D64_RECLEN_OFF] |
                                           (p[D64_RECLEN_OFF + 1] << 8));
  if (reclen < D64_NAME_OFF + 2 || dir->pos + reclen > dir->len) {
    errno = EINVAL;             /* corrupted stream */
    return NULL;
  }
  memcpy(&dir->cur.d_ino, p + D64_INO_OFF, sizeof dir->cur.d_ino);
  memcpy(&dir->cur.d_off, p + D64_OFF_OFF, sizeof dir->cur.d_off);
  dir->cur.d_reclen = (unsigned short)sizeof(struct dirent);
  dir->cur.d_type = p[D64_NAME_OFF - 1];
  size_t namelen = (size_t)reclen - D64_NAME_OFF;
  if (namelen > sizeof dir->cur.d_name - 1)
    namelen = sizeof dir->cur.d_name - 1;
  memcpy(dir->cur.d_name, p + D64_NAME_OFF, namelen);
  dir->cur.d_name[namelen] = '\0';
  dir->pos += reclen;
  return &dir->cur;
}

int scandir(const char *dir, struct dirent ***namelist,
            int (*sel)(const struct dirent *),
            int (*cmp)(const struct dirent **, const struct dirent **))
{
  DIR *d = opendir(dir);
  if (d == NULL)
    return -1;
  size_t cap = 32, n = 0;
  struct dirent **list = malloc(cap * sizeof *list);
  if (list == NULL) {
    closedir(d);
    errno = ENOMEM;
    return -1;
  }
  struct dirent *e;
  while ((e = readdir(d)) != NULL) {
    if (sel != NULL && !sel(e))
      continue;
    if (n == (int)cap) {
      size_t ncap = cap * 2;
      struct dirent **nl = realloc(list, ncap * sizeof *list);
      if (nl == NULL)
        goto fail;
      list = nl;
      cap = ncap;
    }
    struct dirent *copy = malloc(sizeof *copy);
    if (copy == NULL)
      goto fail;
    memcpy(copy, e, sizeof *copy);
    list[n++] = copy;
  }
  if (cmp != NULL && n > 1)
    qsort(list, (size_t)n, sizeof *list,
          (int (*)(const void *, const void *))cmp);
  closedir(d);
  *namelist = list;
  return (int)n;
fail:
  while (n > 0)
    free(list[--n]);
  free(list);
  closedir(d);
  errno = ENOMEM;
  return -1;
}

int alphasort(const struct dirent **a, const struct dirent **b)
{
  return strcoll((*a)->d_name, (*b)->d_name);
}
