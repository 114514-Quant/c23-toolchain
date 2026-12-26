#define _DEFAULT_SOURCE
// FEATURES: libc.dirent.dirfd libc.dirent.fdopendir libc.dirent.opendir libc.dirent.readdir libc.fcntl.O_DIRECTORY
// ORACLE: any
#include <dirent.h>
#include <sys/stat.h>
#include <stdio.h>
#include <fcntl.h>
#include <string.h>

int main(void) {
    if (mkdir("d", 0755) != 0) return 1;
    FILE *f = fopen("d/x.txt", "w");
    if (f == 0) return 2;
    if (fclose(f) != 0) return 3;

    /* dirfd() exposes the descriptor opendir() uses */
    DIR *dp = opendir("d");
    if (dp == 0) return 4;
    int fd = dirfd(dp);
    if (fd < 0) return 5;

    /* fdopendir() adopts an existing O_DIRECTORY descriptor */
    int fd2 = open("d", O_RDONLY | O_DIRECTORY);
    if (fd2 < 0) return 6;
    DIR *dp2 = fdopendir(fd2);
    if (dp2 == 0) return 7;
    if (dirfd(dp2) != fd2) return 8;

    /* both streams see the same entries */
    int n1 = 0, n2 = 0;
    while (readdir(dp) != 0) n1++;
    while (readdir(dp2) != 0) n2++;
    if (n1 != n2 || n1 != 3) return 9;   /* . .. x.txt */
    if (closedir(dp) != 0) return 10;
    if (closedir(dp2) != 0) return 11;
    return 0;
}
