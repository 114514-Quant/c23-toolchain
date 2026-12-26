#define _DEFAULT_SOURCE
// FEATURES: libc.sys_stat.mkdir libc.sys_stat.mkdirat libc.fcntl.AT_FDCWD libc.sys_stat.S_ISDIR
// ORACLE: any
#include <sys/stat.h>
#include <fcntl.h>
#include <dirent.h>
#include <errno.h>

int main(void) {
    umask(0);
    if (mkdir("d1", 0700) != 0) return 1;
    struct stat st;
    if (stat("d1", &st) != 0) return 2;
    if (!S_ISDIR(st.st_mode)) return 3;
    if ((st.st_mode & 07777) != 0700) return 4;

    /* creating it again fails with EEXIST */
    errno = 0;
    if (mkdir("d1", 0700) >= 0) return 5;
    if (errno != EEXIST) return 6;
    errno = 0;
    if (mkdir("d1", 0700) >= 0) return 7;
    if (errno != EEXIST) return 8;

    /* mkdirat with AT_FDCWD behaves like mkdir */
    if (mkdirat(AT_FDCWD, "d2", 0755) != 0) return 9;
    if (stat("d2", &st) != 0) return 10;
    if (!S_ISDIR(st.st_mode)) return 11;

    /* mkdirat relative to a directory descriptor */
    DIR *dp = opendir("d1");
    if (dp == 0) return 12;
    if (mkdirat(dirfd(dp), "sub", 0755) != 0) return 13;
    closedir(dp);
    if (stat("d1/sub", &st) != 0) return 14;
    if (!S_ISDIR(st.st_mode)) return 15;

    /* mkdir through a regular file: ENOTDIR */
    if (creat("f.txt", 0600) < 0) return 16;
    errno = 0;
    if (mkdir("f.txt", 0700) >= 0) return 17;
    if (errno != EEXIST) return 18;
    if (mkdir("f.txt/under", 0700) >= 0) return 19;
    if (errno != ENOTDIR) return 20;
    return 0;
}
