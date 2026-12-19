#define _DEFAULT_SOURCE
// FEATURES: libc.fcntl.fcntl libc.fcntl.F_DUPFD libc.fcntl.F_DUPFD_CLOEXEC libc.fcntl.F_GETFD libc.fcntl.F_SETFD libc.fcntl.FD_CLOEXEC
// ORACLE: any
#include <stdio.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <errno.h>

int main(void) {
    FILE *f = fopen("f.txt", "w");
    if (f == 0) return 1;
    if (fputs("z", f) < 0) return 2;
    if (fclose(f) != 0) return 3;
    int fd = open("f.txt", O_RDONLY);
    if (fd < 0) return 4;

    /* F_DUPFD: new descriptor >= arg, sharing the file description */
    int dup = fcntl(fd, F_DUPFD, 0);
    if (dup < 0) return 5;
    if (dup == fd) return 6;
    int dup2 = fcntl(fd, F_DUPFD, 100);
    if (dup2 < 100) return 7;

    struct stat s1, s2;
    if (fstat(fd, &s1) != 0 || fstat(dup, &s2) != 0) return 8;
    if (s1.st_size != s2.st_size) return 9;

    /* F_DUPFD_CLOEXEC sets FD_CLOEXEC on the new descriptor */
    int dup3 = fcntl(fd, F_DUPFD_CLOEXEC, 0);
    if (dup3 < 0) return 10;
    if ((fcntl(dup3, F_GETFD) & FD_CLOEXEC) == 0) return 11;

    /* F_GETFD / F_SETFD round-trip of the descriptor flags */
    if (fcntl(fd, F_SETFD, FD_CLOEXEC) != 0) return 12;
    if (fcntl(fd, F_GETFD) != FD_CLOEXEC) return 13;
    if (fcntl(fd, F_SETFD, 0) != 0) return 14;
    if (fcntl(fd, F_GETFD) != 0) return 15;

    /* bad descriptor: EBADF */
    errno = 0;
    if (fcntl(-1, F_GETFD) >= 0) return 16;
    if (errno != EBADF) return 17;
    return 0;
}
