#define _DEFAULT_SOURCE
// FEATURES: libc.sys_stat.stat libc.sys_stat.fstat libc.dirent.opendir libc.fcntl.open libc.sys_stat.mkdir
// ORACLE: any
#include <sys/stat.h>
#include <stdio.h>
#include <fcntl.h>
#include <dirent.h>
#include <errno.h>

int main(void) {
    struct stat st;
    /* stat on a missing file */
    errno = 0;
    if (stat("missing", &st) >= 0) return 1;
    if (errno != ENOENT) return 2;

    /* fstat on a bad descriptor */
    errno = 0;
    if (fstat(9999, &st) >= 0) return 3;
    if (errno != EBADF) return 4;

    /* opendir on a regular file: ENOTDIR */
    FILE *fp = fopen("reg.txt", "w");
    if (fp == 0) return 5;
    if (fclose(fp) != 0) return 6;
    errno = 0;
    DIR *dp = opendir("reg.txt");
    if (dp != 0) return 7;
    if (errno != ENOTDIR) return 8;

    /* opendir on a missing directory: ENOENT */
    errno = 0;
    dp = opendir("missing-dir");
    if (dp != 0) return 9;
    if (errno != ENOENT) return 10;

    /* open for writing a directory fails */
    if (mkdir("d", 0755) != 0) return 11;
    errno = 0;
    if (open("d", O_WRONLY) >= 0) return 12;
    if (errno != EISDIR) return 13;

    /* open with O_DIRECTORY on a regular file: ENOTDIR */
    errno = 0;
    if (open("reg.txt", O_RDONLY | O_DIRECTORY) >= 0) return 14;
    if (errno != ENOTDIR) return 15;
    return 0;
}
