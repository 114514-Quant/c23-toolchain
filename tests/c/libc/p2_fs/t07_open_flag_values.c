#define _DEFAULT_SOURCE
// FEATURES: libc.fcntl.O_RDONLY libc.fcntl.O_WRONLY libc.fcntl.O_RDWR libc.fcntl.O_CREAT libc.fcntl.O_EXCL libc.fcntl.O_NOCTTY libc.fcntl.O_TRUNC libc.fcntl.O_APPEND libc.fcntl.O_NONBLOCK libc.fcntl.O_DIRECTORY libc.fcntl.O_NOFOLLOW libc.fcntl.O_CLOEXEC
// ORACLE: any
#include <stdio.h>
#include <fcntl.h>

/* Linux x86-64 flag values, checked at compile time. */
_Static_assert(O_RDONLY == 0, "O_RDONLY");
_Static_assert(O_WRONLY == 1, "O_WRONLY");
_Static_assert(O_RDWR == 2, "O_RDWR");
_Static_assert(O_ACCMODE == 0000003, "O_ACCMODE");
_Static_assert(O_CREAT == 0100, "O_CREAT");
_Static_assert(O_EXCL == 0200, "O_EXCL");
_Static_assert(O_NOCTTY == 0400, "O_NOCTTY");
_Static_assert(O_TRUNC == 01000, "O_TRUNC");
_Static_assert(O_APPEND == 02000, "O_APPEND");
_Static_assert(O_NONBLOCK == 04000, "O_NONBLOCK");
_Static_assert(O_DIRECTORY == 0200000, "O_DIRECTORY");
_Static_assert(O_NOFOLLOW == 0400000, "O_NOFOLLOW");
_Static_assert(O_CLOEXEC == 02000000, "O_CLOEXEC");

int main(void) {
    /* the flags must be usable in an actual open() */
    FILE *f = fopen("f.txt", "w");
    if (f == 0) return 1;
    if (fclose(f) != 0) return 2;
    int fd = open("f.txt", O_RDONLY | O_CLOEXEC);
    if (fd < 0) return 3;
    if ((fcntl(fd, F_GETFL) & O_ACCMODE) != O_RDONLY) return 4;
    return 0;
}
