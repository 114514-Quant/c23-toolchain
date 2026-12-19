// FEATURES: libc.stdlib.abs libc.stdlib.labs libc.stdlib.llabs
// MODE: run
// EXIT: 0
// ORACLE: any
/* abs/labs/llabs on well-defined inputs (INT_MIN is UB, so it is avoided). */
#include <stdlib.h>

int main(void)
{
    if (abs(0) != 0)
        return 1;
    if (abs(5) != 5)
        return 2;
    if (abs(-5) != 5)
        return 3;
    if (abs(-2147483647 - 1 + 1) != 2147483647)
        return 4;
    if (labs(0L) != 0)
        return 5;
    if (labs(-1234567890123L) != 1234567890123L)
        return 6;
    if (labs(1234567890123L) != 1234567890123L)
        return 7;
    if (llabs(0LL) != 0)
        return 8;
    if (llabs(-5000000000LL) != 5000000000LL)
        return 9;
    if (llabs(9000000000000000000LL) != 9000000000000000000LL)
        return 10;
    return 0;
}
