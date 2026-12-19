#define _DEFAULT_SOURCE
// FEATURES: libc.sys_stat.chmod libc.sys_stat.fchmod libc.sys_stat.fchmodat libc.fcntl.AT_FDCWD libc.sys_stat.stat
// ORACLE: any
#include <sys/stat.h>
#include <stdio.h>
#include <fcntl.h>

int main(void) {
    umask(0);
    FILE *f = fopen("f.txt", "w");
    if (f == 0) return 1;
    if (fclose(f) != 0) return 2;

    struct stat st;
    if (chmod("f.txt", 0640) != 0) return 3;
    if (stat("f.txt", &st) != 0) return 4;
    if ((st.st_mode & 07777) != 0640) return 5;

    if (fchmodat(AT_FDCWD, "f.txt", 0604, 0) != 0) return 6;
    if (stat("f.txt", &st) != 0) return 7;
    if ((st.st_mode & 07777) != 0604) return 8;

    int fd = open("f.txt", O_RDONLY);
    if (fd < 0) return 9;
    if (fchmod(fd, 0400) != 0) return 10;
    if (fstat(fd, &st) != 0) return 11;
    if ((st.st_mode & 07777) != 0400) return 12;

    /* S_ISUID / S_ISGID round-trip through chmod */
    if (chmod("f.txt", S_ISUID | S_ISGID | 0644) != 0) return 13;
    if (stat("f.txt", &st) != 0) return 14;
    if ((st.st_mode & 07777) != (S_ISUID | S_ISGID | 0644)) return 15;
    return 0;
}
