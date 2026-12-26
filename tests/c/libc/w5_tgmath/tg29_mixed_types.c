// FEATURES: libc.tgmath.hypot libc.tgmath.pow libc.tgmath.fmod libc.tgmath.atan2
#include <tgmath.h>
#include <stdio.h>
// EXIT: 0
#define CHK(cond) do { if (!(cond)) return 1; } while (0)
int main(void) {
    /* 7.22 p4: for two-argument macros the usual arithmetic conversions of
     * both arguments select the function; the result type follows. */
    /* float + float -> float */
    CHK(_Generic(hypot(1.0f, 2.0f), float: 1, double: 0, long double: 0, default: 0));
    /* any double -> double */
    CHK(_Generic(hypot(1.0f, 2.0), double: 1, default: 0));
    CHK(_Generic(hypot(1.0, 2.0f), double: 1, default: 0));
    /* any long double -> long double */
    CHK(_Generic(hypot(1.0L, 2.0f), long double: 1, default: 0));
    CHK(_Generic(hypot(1.0, 2.0L), long double: 1, default: 0));
    /* integer + float -> double (7.27p3: an integer argument counts as double) */
    CHK(_Generic(hypot(1, 2.0f), double: 1, default: 0));
    /* integer + double -> double */
    CHK(_Generic(pow(2, 3.0), double: 1, default: 0));
    /* values agree across the mixed-type calls */
    CHK(hypot(3.0f, 4.0) == 5.0);
    CHK(hypot(3.0L, 4.0f) == 5.0L);
    CHK(fmod(7.5f, 2.5) == 0.0);
    CHK(atan2(0.0f, 1.0) == 0.0);
    printf("0\n");
    return 0;
}
