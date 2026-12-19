// ORACLE: none — exact C23 values (7.12.6.6 log10, 7.12.6.9 log2)
// FEATURES: libc.tgmath.log10 libc.tgmath.log2
#include <tgmath.h>
#include <stdio.h>
// EXIT: 0
#define CHK(cond) do { if (!(cond)) return 1; } while (0)
int main(void) {
    /* log10 of exact powers of ten */
    CHK(log10(1.0) == 0.0);
    CHK(log10(10.0) == 1.0);
    CHK(log10(100.0) == 2.0);
    CHK(log10(1000.0) == 3.0);
    CHK(log10(1.0f) == 0.0f);
    CHK(log10(100.0L) == 2.0L);
    /* log2 of exact powers of two */
    CHK(log2(1.0) == 0.0);
    CHK(log2(2.0) == 1.0);
    CHK(log2(8.0) == 3.0);
    CHK(log2(1024.0) == 10.0);
    CHK(log2(0.25) == -2.0);
    CHK(log2(4.0f) == 2.0f);
    CHK(log2(16.0L) == 4.0L);
    CHK(log2(8) == 3.0);
    printf("0\n");
    return 0;
}
