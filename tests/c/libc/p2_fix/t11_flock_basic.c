#define _DEFAULT_SOURCE 1 /* POSIX declarations in strict ISO modes */
// FEATURES: libc.fcntl.fcntl libc.fcntl.open libc.fcntl.O_RDWR libc.fcntl.O_CREAT
// MODE: run
// EXIT: 0
// ORACLE: gcc
// PH2-FIX-LIBC-REV D2: fcntl() record locks — F_GETLK/F_SETLK/F_SETLKW
// with struct flock (Linux ABI values).  Single-process checks: setting,
// querying and releasing locks on the same descriptor.
#include <fcntl.h>
#include <unistd.h>
#include <stddef.h>
#include <string.h>

#if F_RDLCK != 0 || F_WRLCK != 1 || F_UNLCK != 2
#error "lock type values must match the Linux ABI"
#endif
#if F_GETLK != 5 || F_SETLK != 6 || F_SETLKW != 7
#error "fcntl lock command values must match the Linux ABI"
#endif

int main(void) {
    int fd = open("t11.dat", O_RDWR | O_CREAT | O_TRUNC, 0644);
    if (fd < 0) return 1;
    if (write(fd, "0123456789", 10) != 10) return 2;

    struct flock l;
    memset(&l, 0, sizeof l);

    /* set a write lock on the whole file */
    l.l_type = F_WRLCK;
    l.l_whence = SEEK_SET;
    l.l_start = 0;
    l.l_len = 0;      /* to end of file */
    if (fcntl(fd, F_SETLK, &l) != 0) return 3;

    /* F_GETLK on our own lock reports no conflict */
    struct flock q;
    memset(&q, 0, sizeof q);
    q.l_type = F_WRLCK;
    q.l_whence = SEEK_SET;
    q.l_start = 0;
    q.l_len = 0;
    if (fcntl(fd, F_GETLK, &q) != 0) return 4;
    if (q.l_type != F_UNLCK) return 5;

    /* release it */
    l.l_type = F_UNLCK;
    if (fcntl(fd, F_SETLK, &l) != 0) return 6;

    /* after release, F_GETLK still reports no conflict */
    q.l_type = F_WRLCK;
    if (fcntl(fd, F_GETLK, &q) != 0) return 7;
    if (q.l_type != F_UNLCK) return 8;

    /* a read lock can be set and cleared too */
    l.l_type = F_RDLCK;
    if (fcntl(fd, F_SETLK, &l) != 0) return 9;
    l.l_type = F_UNLCK;
    if (fcntl(fd, F_SETLK, &l) != 0) return 10;

    return 0;
}
