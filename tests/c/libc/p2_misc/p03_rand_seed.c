// FEATURES: libc.stdlib.rand libc.stdlib.srand libc.stdlib.RAND_MAX
// MODE: run
// EXIT: 0
// ORACLE: none
// C23 7.22.2.1: rand behaves as if the sequence produced by srand(1) were
// produced at program start.  The concrete values are implementation-defined
// (glibc's rand differs), so only the seeding contract is checked.
#include <stdlib.h>

int main(void) {
    int a[8], b[8], c[8];
    int i, diff = 0;

    for (i = 0; i < 8; i++) {
        a[i] = rand();
        if (a[i] < 0 || a[i] > RAND_MAX) return 1;
    }
    /* the default sequence is the srand(1) sequence */
    srand(1);
    for (i = 0; i < 8; i++)
        b[i] = rand();
    for (i = 0; i < 8; i++)
        if (a[i] != b[i]) return 2;
    /* a different seed gives a different sequence */
    srand(2);
    for (i = 0; i < 8; i++)
        c[i] = rand();
    for (i = 0; i < 8; i++)
        if (c[i] != b[i]) diff = 1;
    if (!diff) return 3;
    /* srand(1) restarts the default sequence */
    srand(1);
    for (i = 0; i < 8; i++)
        if (rand() != b[i]) return 4;
    return 0;
}
