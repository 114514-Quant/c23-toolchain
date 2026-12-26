// FEATURES: libc.errno.EDOM libc.errno.EILSEQ libc.errno.ERANGE
// EXIT: 0
// ORACLE: any
#include <errno.h>

/* the Linux x86-64 ABI error numbers used by the whole toolchain */
int main(void) {
    if (EDOM != 33) return 1;
    if (ERANGE != 34) return 2;
    if (EILSEQ != 84) return 3;
    if (EINVAL != 22) return 4;
    if (ENOENT != 2) return 5;
    if (EAGAIN != EWOULDBLOCK) return 6;
    return 0;
}
