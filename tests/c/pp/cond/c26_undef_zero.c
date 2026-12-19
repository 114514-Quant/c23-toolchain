// FEATURES: pp.if-arith
#if UNDEFINED_IDENT_XYZ == 0
int a = 1;
#endif
#if UNDEF_A + UNDEF_B == 0
int b = 2;
#endif
#include <stdio.h>
int main(void) { printf("%d%d\n", a, b); return 0; }
