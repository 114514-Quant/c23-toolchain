// FEATURES: libc.stdlib.rand libc.stdlib.srand libc.stdlib.RAND_MAX
// MODE: run
// EXIT: 0
// ORACLE: none
/* Pins the exact pseudo-random sequence agreed for this libc: the C
 * standard's example generator (footnote to 7.22.2.1), RAND_MAX = 2^31-1:
 *   next = next * 6364136223846793005 + 1442695040888963407  (mod 2^64)
 *   rand() = (int)((next >> 32) & RAND_MAX)
 *   srand(seed) sets next = seed
 * The Wave-2 libc implements exactly this sequence (see W2-LIBC-MALLOC).
 * ORACLE: none because glibc's rand() uses a different algorithm; the
 * values below were verified against an independent implementation. */
#include <stdlib.h>

int main(void)
{
    srand(1);
    if (rand() != 1817669548)
        return 1;
    if (rand() != 40404659)
        return 2;
    if (rand() != 637198745)
        return 3;
    if (rand() != 1644385741)
        return 4;
    if (rand() != 1268938420)
        return 5;
    if (rand() != 2195942)
        return 6;
    srand(2);
    if (rand() != 1151951833)
        return 7;
    if (rand() != 1791500117)
        return 8;
    if (rand() != 822037264)
        return 9;
    if (rand() != 1565561008)
        return 10;
    srand(0);
    if (rand() != 335903614)
        return 11;
    if (rand() != 436792849)
        return 12;
    if (rand() != 452360226)
        return 13;
    srand(42);
    if (rand() != 293047021)
        return 14;
    if (rand() != 968358053)
        return 15;
    if (rand() != 1773127077)
        return 16;
    if (rand() != 560055359)
        return 17;
    return 0;
}
