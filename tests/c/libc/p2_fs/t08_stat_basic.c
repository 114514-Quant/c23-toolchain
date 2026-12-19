#define _DEFAULT_SOURCE
// FEATURES: libc.sys_stat.stat libc.sys_stat.struct_stat libc.sys_stat.S_ISREG libc.sys_stat.S_ISDIR
// ORACLE: any
#include <sys/stat.h>
#include <stdio.h>
#include <fcntl.h>
#include <errno.h>

int main(void) {
    FILE *f = fopen("f.txt", "w");
    if (f == 0) return 1;
    if (fputs("12345", f) < 0) return 2;
    if (fclose(f) != 0) return 3;

    struct stat st;
    if (stat("f.txt", &st) != 0) return 4;
    if (!S_ISREG(st.st_mode)) return 5;
    if (st.st_size != 5) return 6;
    if (st.st_nlink < 1) return 7;

    /* a directory: S_ISDIR and size is non-negative */
    if (stat(".", &st) != 0) return 8;
    if (!S_ISDIR(st.st_mode)) return 9;

    /* nonexistent path: -1 and ENOENT */
    errno = 0;
    if (stat("no-such-file", &st) >= 0) return 10;
    if (errno != ENOENT) return 11;

    /* trailing component missing through a file: ENOTDIR */
    errno = 0;
    if (stat("f.txt/nope", &st) >= 0) return 12;
    if (errno != ENOTDIR) return 13;
    return 0;
}
