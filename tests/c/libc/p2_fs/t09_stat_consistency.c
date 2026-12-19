#define _DEFAULT_SOURCE
// FEATURES: libc.sys_stat.stat libc.sys_stat.fstat libc.sys_stat.lstat libc.sys_stat.fstatat libc.fcntl.AT_FDCWD
// ORACLE: any
#include <sys/stat.h>
#include <stdio.h>
#include <fcntl.h>

int main(void) {
    FILE *f = fopen("f.txt", "w");
    if (f == 0) return 1;
    if (fputs("abcdef", f) < 0) return 2;
    if (fclose(f) != 0) return 3;

    struct stat s1, s2, s3, s4;
    if (stat("f.txt", &s1) != 0) return 4;
    if (lstat("f.txt", &s2) != 0) return 5;
    if (fstatat(AT_FDCWD, "f.txt", &s3, 0) != 0) return 6;

    int fd = open("f.txt", O_RDONLY);
    if (fd < 0) return 7;
    if (fstat(fd, &s4) != 0) return 8;

    /* all four views agree on the stable fields */
    if (s1.st_mode != s2.st_mode || s1.st_mode != s3.st_mode ||
        s1.st_mode != s4.st_mode) return 9;
    if (s1.st_size != s2.st_size || s1.st_size != s3.st_size ||
        s1.st_size != s4.st_size) return 10;
    if (s1.st_nlink != s4.st_nlink) return 11;
    return 0;
}
