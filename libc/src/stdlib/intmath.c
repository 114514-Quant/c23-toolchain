/*
 * intmath.c — C23 integer arithmetic (7.22.6): abs, labs, llabs,
 * div, ldiv, lldiv.
 *
 * Division truncates toward zero and the sign of the remainder follows the
 * dividend (C99+).  The INT_MIN/-1 style overflow cases (mathematically
 * out-of-range quotients) are handled explicitly instead of executing a
 * trapping hardware division.
 *
 * C23 only, no builtins beyond docs/DESIGN.md §3, no inline assembly.
 */
#include <limits.h>
#include <stdlib.h>

int abs(int j)
{
    return j < 0 ? -j : j;
}

long labs(long j)
{
    return j < 0 ? -j : j;
}

long long llabs(long long j)
{
    return j < 0 ? -j : j;
}

/* Overflow corner (|quotient| out of range, e.g. INT_MIN / -1): the
 * mathematical result wraps like the two's complement machine division
 * would, without executing the trapping instruction. */
div_t div(int numer, int denom)
{
    div_t r;
    if (numer == INT_MIN && denom == -1) {
        r.quot = INT_MIN;
        r.rem = 0;
        return r;
    }
    r.quot = numer / denom;
    r.rem = numer % denom;
    return r;
}

ldiv_t ldiv(long numer, long denom)
{
    ldiv_t r;
    if (numer == LONG_MIN && denom == -1) {
        r.quot = LONG_MIN;
        r.rem = 0;
        return r;
    }
    r.quot = numer / denom;
    r.rem = numer % denom;
    return r;
}

lldiv_t lldiv(long long numer, long long denom)
{
    lldiv_t r;
    if (numer == LLONG_MIN && denom == -1) {
        r.quot = LLONG_MIN;
        r.rem = 0;
        return r;
    }
    r.quot = numer / denom;
    r.rem = numer % denom;
    return r;
}
