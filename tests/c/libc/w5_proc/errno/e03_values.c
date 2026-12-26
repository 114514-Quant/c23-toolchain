// FEATURES: libc.errno.EDOM libc.errno.EILSEQ libc.errno.ERANGE
// MODE: run
// EXIT: 0
#include <errno.h>

/* the Linux x86-64 ABI error numbers used by the whole toolchain */
int main(void) {
    if (EDOM != 33) return 1;
    if (ERANGE != 34) return 2;
    if (EILSEQ != 84) return 3;
    if (EDOM == ERANGE || EDOM == EILSEQ || ERANGE == EILSEQ) return 4;
    return 0;
}
