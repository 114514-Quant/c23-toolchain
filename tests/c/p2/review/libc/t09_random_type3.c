/* t09_random_type3.c — PH2-REV-LIBC behavior pin (PH2-POSIX-STDIO).
 *
 * srandom()/random() must reproduce glibc's TYPE_3 additive-feedback
 * generator exactly (state[31], feedback 3 slots ahead, first 310 outputs
 * discarded).  libc/src/posix/stdlib rand_posix.c matches — pinned here.
 * rand_r() is a defect repro: glibc's rand_r runs THREE LCG steps per
 * call (x = x*1103515245 + 12345) and assembles an 11+10+10-bit result;
 * this libc uses the single-step POSIX-sample LCG (result bits 16..30),
 * so the sequences diverge from glibc from the first call.
 */
// FEATURES: libc.stdlib_posix.random libc.stdlib_posix.srandom libc.stdlib_posix.rand_r
// MODE: run
// EXIT: 0
// ORACLE: gcc
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern long random(void);
extern void srandom(unsigned);
extern int rand_r(unsigned *);

int main(void) {
    static const long want[5] = {
        1804289383L, 846930886L, 1681692777L, 1714636915L, 1957747793L
    };
    srandom(1);
    for (int i = 0; i < 5; i++)
        if (random() != want[i])
            return 1;
    /* rand_r: glibc (2.39) measured values for seed 1, two consecutive
     * calls (Leader's gcc 13 / glibc 2.39 machine).  This libc's
     * single-step LCG returns 16838 here instead -> defect repro. */
    unsigned s = 1;
    if (rand_r(&s) != 476707713)
        return 2;
    if (rand_r(&s) != 1186278907)
        return 3;
    return 0;
}
