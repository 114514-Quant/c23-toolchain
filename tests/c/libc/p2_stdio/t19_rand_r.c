// FEATURES: libc.stdlib_posix.rand_r
// MODE: run
// EXIT: 0
// ORACLE: gcc
/* rand_r() produces implementation-defined values, so only properties are
 * asserted: determinism for a given seed, an advancing seed, and a
 * sequence that is not constant.  No specific value is checked. */
#define _DEFAULT_SOURCE 1 /* POSIX declarations in strict ISO modes */
#include <stdlib.h>

int main(void) {
    unsigned s = 1;
    int v0 = rand_r(&s);
    if (s == 1) return 1;                 /* the seed must advance */

    /* reproducible: same seed, same sequence */
    unsigned a = 42, b = 42;
    for (int i = 0; i < 50; i++)
        if (rand_r(&a) != rand_r(&b)) return 2;

    /* not a constant sequence */
    unsigned c = 7;
    int constant = 1;
    for (int i = 0; i < 50; i++)
        if (rand_r(&c) != v0) { constant = 0; break; }
    if (constant) return 3;
    return 0;
}
