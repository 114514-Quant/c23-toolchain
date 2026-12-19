#define _DEFAULT_SOURCE
// FEATURES: libc.sys_stat.umask libc.fcntl.open libc.fcntl.O_CREAT libc.sys_stat.fstat libc.sys_stat.mkdir
// ORACLE: any
#include <fcntl.h>
#include <sys/stat.h>

int main(void) {
    /* umask returns the previous mask */
    mode_t old = umask(0);
    (void)old;
    if (umask(0022) != 0) return 1;

    /* O_CREAT mode is masked by the umask */
    int fd = open("m.txt", O_CREAT | O_WRONLY, 0666);
    if (fd < 0) return 2;
    struct stat st;
    if (fstat(fd, &st) != 0) return 3;
    if ((st.st_mode & 07777) != 0644) return 4;

    if (mkdir("d", 0777) != 0) return 5;
    if (stat("d", &st) != 0) return 6;
    if ((st.st_mode & 07777) != 0755) return 7;

    /* a restrictive mask strips even the owner bits */
    if (umask(0077) != 0022) return 8;
    fd = open("m2.txt", O_CREAT | O_WRONLY, 0666);
    if (fd < 0) return 9;
    if (fstat(fd, &st) != 0) return 10;
    if ((st.st_mode & 07777) != 0600) return 11;
    return 0;
}
