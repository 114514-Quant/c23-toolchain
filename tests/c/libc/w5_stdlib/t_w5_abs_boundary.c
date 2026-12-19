// FEATURES: libc.stdlib.abs libc.stdlib.labs libc.stdlib.llabs
// MODE: run
// EXIT: 0
// ORACLE: any
/* C23 7.22.6.1: abs, labs, llabs negate a negative argument; the most
 * negative value is not representable as a positive value (UB) and is
 * excluded — the tests stop one short of it. */
#include <stdlib.h>
#include <limits.h>

int main(void)
{
    if (abs(0) != 0 || abs(1) != 1 || abs(-1) != 1)
        return 1;
    if (abs(12345) != 12345 || abs(-12345) != 12345)
        return 2;
    if (abs(INT_MAX) != INT_MAX || abs(INT_MIN + 1) != INT_MAX)
        return 3;
    if (labs(0L) != 0L || labs(-7L) != 7L || labs(7L) != 7L)
        return 4;
    if (labs(LONG_MAX) != LONG_MAX || labs(LONG_MIN + 1L) != LONG_MAX)
        return 5;
    if (llabs(0LL) != 0LL || llabs(-9LL) != 9LL || llabs(9LL) != 9LL)
        return 6;
    if (llabs(LLONG_MAX) != LLONG_MAX || llabs(LLONG_MIN + 1LL) != LLONG_MAX)
        return 7;
    return 0;
}
