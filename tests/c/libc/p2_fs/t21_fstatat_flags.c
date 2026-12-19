#define _DEFAULT_SOURCE
// FEATURES: libc.sys_stat.fstatat libc.fcntl.AT_FDCWD libc.fcntl.AT_SYMLINK_NOFOLLOW libc.sys_stat.lstat
// ORACLE: any
#include <sys/stat.h>
#include <stdio.h>
#include <fcntl.h>

int main(void) {
    FILE *f = fopen("f.txt", "w");
    if (f == 0) return 1;
    if (fclose(f) != 0) return 2;

    struct stat s1, s2;
    if (fstatat(AT_FDCWD, "f", 0, 0) == 0) return 3;   /* NULL buf: invalid */
    if (fstatat(AT_FDCWD, "f.txt", &s1, 0) != 0) return 4;
    /* AT_SYMLINK_NOFOLLOW on a non-symlink behaves like plain stat */
    if (fstatat(AT_FDCWD, "f.txt", &s2, AT_SYMLINK_NOFOLLOW) != 0) return 5;
    if (s1.st_mode != s2.st_mode) return 6;
    if (lstat("f.txt", &s2) != 0) return 7;
    if (s1.st_mode != s2.st_mode) return 8;
    return 0;
}
