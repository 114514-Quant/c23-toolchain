// FEATURES: libc.stdlib_posix.random libc.stdlib_posix.srandom
// MODE: run
// EXIT: 0
// ORACLE: gcc
#define _DEFAULT_SOURCE 1 /* POSIX declarations in strict ISO modes */
#include <stdlib.h>

int main(void) {
    /* glibc TYPE_3 generator: exact sequence for srandom(1) */
    static const long want[10] = {
        1804289383L, 846930886L, 1681692777L, 1714636915L, 1957747793L,
        424238335L, 719885386L, 1649760492L, 596516649L, 1189641421L
    };
    srandom(1);
    for (int i = 0; i < 10; i++)
        if (random() != want[i]) return 1;
    /* reseed restarts the sequence */
    srandom(1);
    for (int i = 0; i < 10; i++)
        if (random() != want[i]) return 2;
    /* a different seed gives a different first value */
    srandom(2);
    if (random() == want[0]) return 3;
    return 0;
}
