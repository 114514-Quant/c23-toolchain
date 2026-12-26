// FEATURES: libc.errno.EDOM libc.errno.EILSEQ libc.errno.ERANGE
// EXIT: 0
// ORACLE: any
#include <errno.h>

int main(void) {
    if (EDOM == 0) return 1;
    if (EILSEQ == 0) return 2;
    if (ERANGE == 0) return 3;
    if (EDOM == EILSEQ) return 4;
    if (EDOM == ERANGE) return 5;
    if (EILSEQ == ERANGE) return 6;
    return 0;
}
