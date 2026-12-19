#define _DEFAULT_SOURCE
// FEATURES: libc.sys_stat.stat libc.sys_stat.fstat libc.fcntl.open
// ORACLE: any
#include <sys/stat.h>
#include <stdio.h>
#include <fcntl.h>

int main(void) {
    /* empty file */
    FILE *f = fopen("empty.txt", "w");
    if (f == 0) return 1;
    if (fclose(f) != 0) return 2;
    struct stat st;
    if (stat("empty.txt", &st) != 0) return 3;
    if (st.st_size != 0) return 4;

    /* 1000 bytes */
    f = fopen("big.txt", "w");
    if (f == 0) return 5;
    for (int i = 0; i < 100; i++) {
        if (fputs("0123456789", f) < 0) return 6;
    }
    if (fclose(f) != 0) return 7;
    if (stat("big.txt", &st) != 0) return 8;
    if (st.st_size != 1000) return 9;

    /* fstat through a descriptor sees the same size */
    int fd = open("big.txt", O_RDONLY);
    if (fd < 0) return 10;
    if (fstat(fd, &st) != 0) return 11;
    if (st.st_size != 1000) return 12;
    return 0;
}
