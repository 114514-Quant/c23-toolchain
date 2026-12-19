#define _DEFAULT_SOURCE
// FEATURES: libc.fcntl.open libc.fcntl.O_RDONLY libc.fcntl.O_WRONLY libc.fcntl.O_RDWR
// ORACLE: any
#include <stdio.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <errno.h>

int main(void) {
    /* seed a file through stdio; open() is what we exercise */
    FILE *f = fopen("f1.txt", "w");
    if (f == 0) return 1;
    if (fputs("hello", f) < 0) return 2;
    if (fclose(f) != 0) return 3;

    int fd = open("f1.txt", O_RDONLY);
    if (fd < 0) return 4;
    struct stat st;
    if (fstat(fd, &st) != 0) return 5;
    if (st.st_size != 5) return 6;
    if (!S_ISREG(st.st_mode)) return 7;

    /* access-mode bits of the descriptor match the requested mode */
    int fl = fcntl(fd, F_GETFL);
    if (fl < 0) return 8;
    if ((fl & O_ACCMODE) != O_RDONLY) return 9;

    /* nonexistent file without O_CREAT must fail with ENOENT */
    errno = 0;
    if (open("no-such-file", O_RDONLY) >= 0) return 10;
    if (errno != ENOENT) return 11;

    /* write-only and read-write descriptors open fine on an existing file */
    int fd2 = open("f1.txt", O_WRONLY);
    if (fd2 < 0) return 12;
    int fd3 = open("f1.txt", O_RDWR);
    if (fd3 < 0) return 13;
    fl = fcntl(fd3, F_GETFL);
    if ((fl & O_ACCMODE) != O_RDWR) return 14;
    return 0;
}
