#define _DEFAULT_SOURCE
// FEATURES: libc.fcntl.openat libc.fcntl.AT_FDCWD libc.dirent.opendir libc.dirent.dirfd
// ORACLE: any
#include <stdio.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <dirent.h>
#include <errno.h>

int main(void) {
    if (mkdir("d", 0755) != 0) return 1;
    FILE *f = fopen("d/inner.txt", "w");
    if (f == 0) return 2;
    if (fputs("x", f) < 0) return 3;
    if (fclose(f) != 0) return 4;

    /* AT_FDCWD resolves relative to the cwd, like open() */
    int a = openat(AT_FDCWD, "d/inner.txt", O_RDONLY);
    if (a < 0) return 5;

    /* a directory descriptor resolves relative names inside it */
    DIR *dp = opendir("d");
    if (dp == 0) return 6;
    int dfd = dirfd(dp);
    if (dfd < 0) return 7;
    int b = openat(dfd, "inner.txt", O_RDONLY);
    if (b < 0) return 8;

    struct stat sa, sb;
    if (fstat(a, &sa) != 0 || fstat(b, &sb) != 0) return 9;
    if (sa.st_size != sb.st_size) return 10;

    /* missing file relative to the dir fd: ENOENT, not created */
    errno = 0;
    if (openat(dfd, "missing.txt", O_RDONLY) >= 0) return 11;
    if (errno != ENOENT) return 12;

    /* O_DIRECTORY on a regular file must fail with ENOTDIR */
    errno = 0;
    if (openat(AT_FDCWD, "d/inner.txt", O_RDONLY | O_DIRECTORY) >= 0) return 13;
    if (errno != ENOTDIR) return 14;
    return 0;
}
