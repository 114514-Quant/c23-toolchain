#define _DEFAULT_SOURCE
// FEATURES: libc.fcntl.creat libc.sys_stat.fstat
// ORACLE: any
#include <stdio.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <errno.h>

int main(void) {
    umask(0);
    int fd = creat("c.txt", 0600);
    if (fd < 0) return 1;
    struct stat st;
    if (fstat(fd, &st) != 0) return 2;
    if (!S_ISREG(st.st_mode)) return 3;
    if (st.st_size != 0) return 4;

    int fl = fcntl(fd, F_GETFL);
    if (fl < 0) return 5;
    if ((fl & O_ACCMODE) != O_WRONLY) return 6;

    /* creat on an existing file truncates it (O_CREAT|O_WRONLY|O_TRUNC) */
    FILE *f = fopen("c2.txt", "w");
    if (f == 0) return 7;
    if (fputs("abcdef", f) < 0) return 8;
    if (fclose(f) != 0) return 9;
    fd = creat("c2.txt", 0600);
    if (fd < 0) return 10;
    if (fstat(fd, &st) != 0) return 11;
    if (st.st_size != 0) return 12;
    return 0;
}
