// FEATURES: libc.tgmath.sin libc.tgmath.sqrt libc.tgmath.fabs libc.tgmath.cbrt
// FEATURES: libc.tgmath.exp libc.tgmath.log
#include <tgmath.h>
#include <stdio.h>
// EXIT: 0
/* _Generic sees the type the tgmath macro produced, for every argument kind. */
#define RET_TYPE(expr) _Generic((expr), \
    float: 'f', double: 'd', long double: 'l', default: '?')
int main(void) {
    /* one real argument */
    if (RET_TYPE(sin(1.0f)) != 'f') return 1;
    if (RET_TYPE(sin(1.0)) != 'd') return 2;
    if (RET_TYPE(sin(1.0L)) != 'l') return 3;
    if (RET_TYPE(sqrt(2u)) != 'd') return 4;
    if (RET_TYPE(fabs(-1.0f)) != 'f') return 5;
    if (RET_TYPE(cbrt(8.0L)) != 'l') return 6;
    if (RET_TYPE(exp(0)) != 'd') return 7;
    if (RET_TYPE(log(1.0f)) != 'f') return 8;
    /* the dispatched function also computes the right values */
    if (sqrt(2.25f) != 1.5f) return 9;
    if (cbrt(27.0L) != 3.0L) return 10;
    if (log(1.0) != 0.0) return 11;
    printf("0\n");
    return 0;
}
