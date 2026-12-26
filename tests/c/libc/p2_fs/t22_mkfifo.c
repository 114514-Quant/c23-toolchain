#define _DEFAULT_SOURCE
// FEATURES: libc.sys_stat.mkfifo libc.sys_stat.S_ISFIFO
// ORACLE: any
#include <sys/stat.h>
#include <fcntl.h>
#include <errno.h>

int main(void) {
    umask(0);
    if (mkfifo("p1", 0600) != 0) return 1;
    struct stat st;
    if (stat("p1", &st) != 0) return 2;
    if (!S_ISFIFO(st.st_mode)) return 3;
    if ((st.st_mode & 07777) != 0600) return 4;

    /* creating it again fails with EEXIST */
    errno = 0;
    if (mkfifo("p1", 0600) == 0) return 5;
    if (errno != EEXIST) return 6;

    /* mkfifoat with AT_FDCWD */
    if (mkfifoat(AT_FDCWD, "p2", 0644) != 0) return 7;
    if (stat("p2", &st) != 0) return 8;
    if (!S_ISFIFO(st.st_mode)) return 9;
    return 0;
}
