#define _DEFAULT_SOURCE
// FEATURES: libc.fcntl.open libc.fcntl.O_CREAT libc.fcntl.O_EXCL libc.fcntl.O_TRUNC libc.sys_stat.umask libc.sys_stat.fstat
// ORACLE: any
#include <stdio.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <errno.h>

int main(void) {
    umask(0);

    /* O_CREAT on a missing file creates it with the given mode */
    int fd = open("new.txt", O_CREAT | O_WRONLY, 0644);
    if (fd < 0) return 1;
    struct stat st;
    if (fstat(fd, &st) != 0) return 2;
    if (!S_ISREG(st.st_mode)) return 3;
    if ((st.st_mode & 07777) != 0644) return 4;

    /* O_EXCL on an existing file must fail with EEXIST */
    errno = 0;
    if (open("new.txt", O_CREAT | O_EXCL | O_WRONLY, 0644) >= 0) return 5;
    if (errno != EEXIST) return 6;

    /* O_TRUNC empties an existing file */
    FILE *f = fopen("trunc.txt", "w");
    if (f == 0) return 7;
    if (fputs("0123456789", f) < 0) return 8;
    if (fclose(f) != 0) return 9;
    fd = open("trunc.txt", O_WRONLY | O_TRUNC);
    if (fd < 0) return 10;
    if (fstat(fd, &st) != 0) return 11;
    if (st.st_size != 0) return 12;

    /* O_CREAT without O_EXCL on an existing file keeps the old mode */
    if (open("new.txt", O_CREAT | O_WRONLY, 0600) < 0) return 13;
    if (stat("new.txt", &st) != 0) return 14;
    if ((st.st_mode & 07777) != 0644) return 15;
    return 0;
}
