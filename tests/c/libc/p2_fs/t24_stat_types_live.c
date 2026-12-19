#define _DEFAULT_SOURCE
// FEATURES: libc.sys_stat.stat libc.sys_stat.S_ISDIR libc.sys_stat.S_ISREG libc.sys_stat.S_ISFIFO libc.sys_stat.S_ISCHR
// ORACLE: any
#include <sys/stat.h>
#include <stdio.h>
#include <fcntl.h>

int main(void) {
    struct stat st;
    /* directory */
    if (stat(".", &st) != 0) return 1;
    if (!S_ISDIR(st.st_mode)) return 2;
    if (S_ISREG(st.st_mode) || S_ISFIFO(st.st_mode)) return 3;

    /* regular file */
    FILE *f = fopen("f.txt", "w");
    if (f == 0) return 4;
    if (fclose(f) != 0) return 5;
    if (stat("f.txt", &st) != 0) return 6;
    if (!S_ISREG(st.st_mode)) return 7;
    if (S_ISDIR(st.st_mode) || S_ISCHR(st.st_mode)) return 8;

    /* the type bits are exactly S_IFMT-masked */
    if ((st.st_mode & S_IFMT) != S_IFREG) return 9;
    if (stat(".", &st) != 0) return 10;
    if ((st.st_mode & S_IFMT) != S_IFDIR) return 11;
    return 0;
}
