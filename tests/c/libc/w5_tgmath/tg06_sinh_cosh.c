// ORACLE: none — exact C23 values (7.12.5.2 cosh, 7.12.5.3 sinh)
// FEATURES: libc.tgmath.cosh libc.tgmath.sinh
#include <tgmath.h>
#include <stdio.h>
// EXIT: 0
#define CHK(cond) do { if (!(cond)) return 1; } while (0)
int main(void) {
    CHK(sinh(0.0) == 0.0);
    CHK(cosh(0.0) == 1.0);
    CHK(sinh(0.0f) == 0.0f);
    CHK(cosh(0.0f) == 1.0f);
    CHK(sinh(0.0L) == 0.0L);
    CHK(cosh(0.0L) == 1.0L);
    /* sinh(1) == (e - 1/e)/2, cosh(1) == (e + 1/e)/2 */
    {
        double e = 2.71828182845904523536;
        double sh = sinh(1.0), ch = cosh(1.0);
        double shx = (e - 1.0 / e) / 2.0, chx = (e + 1.0 / e) / 2.0;
        CHK(sh - shx < 1e-12 && shx - sh < 1e-12);
        CHK(ch - chx < 1e-12 && chx - ch < 1e-12);
    }
    /* odd / even */
    CHK(sinh(-1.0) == -sinh(1.0));
    CHK(cosh(-1.0) == cosh(1.0));
    CHK(_Generic(sinh(0.0f), float: 1, default: 0));
    CHK(_Generic(cosh(0.0L), long double: 1, default: 0));
    printf("0\n");
    return 0;
}
