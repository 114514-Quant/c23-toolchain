/* t04_fcntl_setlk.c — PH2-REV-LIBC defect repro (PH2-POSIX-FS).
 *
 * POSIX <fcntl.h> must define F_GETLK (5), F_SETLK (6), F_SETLKW (7),
 * F_RDLCK/F_WRLCK/F_UNLCK and `struct flock`; glibc's fcntl() supports
 * record locking.  This libc's include/fcntl.h defines none of them and
 * libc/src/posix/fs/fcntl.c only extracts the variadic argument for
 * F_DUPFD/F_DUPFD_CLOEXEC/F_SETFD/F_SETFL — for the lock commands the
 * third syscall argument stays 0 (NULL), so the kernel returns EFAULT.
 *
 * The macros are not defined, so the test uses the POSIX numeric values and
 * a layout-compatible local struct (x86-64: short, short, long, long, int).
 */
// FEATURES: libc.fcntl.fcntl libc.fcntl.open
// MODE: run
// ORACLE: gcc
// EXIT: 0
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern int open(const char *, int, ...);
extern int fcntl(int, int, ...);

struct rv_flock {
    short l_type;   /* Linux: F_RDLCK=0, F_WRLCK=1, F_UNLCK=2 */
    short l_whence; /* SEEK_SET=0 */
    long l_start;
    long l_len;
    int l_pid;
};

int main(void) {
    const char *fn = "rv_t04.tmp";
    remove(fn);
    int fd = open(fn, 0x42 /* O_RDWR|O_CREAT */, 0644);
    if (fd < 0)
        return 9;

    struct rv_flock fl = {1, 0, 0, 0, 0}; /* F_WRLCK, SEEK_SET, whole file */
    /* F_SETLK = 6: must succeed (0) on an unlocked file */
    if (fcntl(fd, 6, &fl) != 0) {
        remove(fn);
        return 1; /* current libc: -1 / EFAULT (NULL flock) */
    }

    /* F_GETLK = 5: must report no conflicting holder (F_UNLCK = 2) */
    struct rv_flock q = {1, 0, 0, 0, 0};
    if (fcntl(fd, 5, &q) != 0 || q.l_type != 2) {
        remove(fn);
        return 2;
    }

    /* F_SETLK with F_UNLCK releases */
    struct rv_flock u = {2, 0, 0, 0, 0};
    if (fcntl(fd, 6, &u) != 0) {
        remove(fn);
        return 3;
    }
    remove(fn);
    return 0;
}
