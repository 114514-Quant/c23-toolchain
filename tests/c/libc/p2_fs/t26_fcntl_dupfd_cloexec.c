#define _DEFAULT_SOURCE
// FEATURES: libc.fcntl.F_DUPFD_CLOEXEC libc.fcntl.FD_CLOEXEC libc.fcntl.F_GETFD
// ORACLE: any
#include <stdio.h>
#include <fcntl.h>
#include <sys/stat.h>

int main(void) {
    FILE *f = fopen("f.txt", "w");
    if (f == 0) return 1;
    if (fclose(f) != 0) return 2;
    int fd = open("f.txt", O_RDONLY);
    if (fd < 0) return 3;

    /* dup'd descriptors start without FD_CLOEXEC */
    int d1 = fcntl(fd, F_DUPFD, 0);
    if (d1 < 0) return 4;
    if (fcntl(d1, F_GETFD) & FD_CLOEXEC) return 5;

    /* F_DUPFD_CLOEXEC always sets it, whatever the starting fd flags */
    if (fcntl(fd, F_SETFD, FD_CLOEXEC) != 0) return 6;
    int d2 = fcntl(fd, F_DUPFD_CLOEXEC, 0);
    if (d2 < 0) return 7;
    if (!(fcntl(d2, F_GETFD) & FD_CLOEXEC)) return 8;

    /* the dup'd descriptor still reads the same file */
    struct stat s1, s2;
    if (fstat(fd, &s1) != 0 || fstat(d2, &s2) != 0) return 9;
    if (s1.st_size != s2.st_size) return 10;
    return 0;
}
