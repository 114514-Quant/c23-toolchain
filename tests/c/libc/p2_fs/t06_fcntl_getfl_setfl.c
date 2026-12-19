#define _DEFAULT_SOURCE
// FEATURES: libc.fcntl.fcntl libc.fcntl.F_GETFL libc.fcntl.F_SETFL libc.fcntl.O_APPEND libc.fcntl.O_NONBLOCK
// ORACLE: any
#include <stdio.h>
#include <fcntl.h>
#include <errno.h>

int main(void) {
    FILE *f = fopen("f.txt", "w");
    if (f == 0) return 1;
    if (fclose(f) != 0) return 2;
    int fd = open("f.txt", O_RDONLY);
    if (fd < 0) return 3;

    int fl = fcntl(fd, F_GETFL);
    if (fl < 0) return 4;
    if (fl & O_APPEND) return 5;
    if (fl & O_NONBLOCK) return 6;

    /* F_SETFL can set the changeable status flags and read them back */
    if (fcntl(fd, F_SETFL, fl | O_APPEND | O_NONBLOCK) != 0) return 7;
    fl = fcntl(fd, F_GETFL);
    if (!(fl & O_APPEND)) return 8;
    if (!(fl & O_NONBLOCK)) return 9;

    /* and clear them again */
    if (fcntl(fd, F_SETFL, fl & ~(O_APPEND | O_NONBLOCK)) != 0) return 10;
    fl = fcntl(fd, F_GETFL);
    if (fl & (O_APPEND | O_NONBLOCK)) return 11;

    /* O_APPEND is rejected on a read-only descriptor by F_SETFL? no:
     * the kernel allows setting it; only check the flag round-trips. */
    errno = 0;
    if (fcntl(-1, F_GETFL) >= 0) return 12;
    if (errno != EBADF) return 13;
    return 0;
}
