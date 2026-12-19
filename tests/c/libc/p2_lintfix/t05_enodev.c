// t05_enodev: strerror(ENODEV) uses the glibc wording (it used to fall
// through to "Unknown error 19").
// FEATURES: libc.string.strerror libc.errno.errno
#include <errno.h>
#include <string.h>

int main(void)
{
    if (ENODEV != 19)
        return 1;
    if (strcmp(strerror(ENODEV), "No such device") != 0)
        return 2;
    if (strcmp(strerror(19), "No such device") != 0)
        return 3;
    return 0;
}
