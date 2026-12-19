// p2/abi/xi_longdouble: long double args/returns via x87, clang callee and caller
// FEATURES: lang.func.float-args lang.func.many-args lang.type.long-double
// FILES: aux/xi_longdouble.s
#include <stdio.h>
extern long double ld3(long double a, long double b, long double c);
extern long double ld10(long double a1, long double a2, long double a3, long double a4,
                        long double a5, long double a6, long double a7, long double a8,
                        long double a9, long double a10);
extern long run(void);
int main(void) {
  long a = (long)ld3(1.0L, 2.0L, 3.0L);
  long b = (long)ld10(1, 2, 3, 4, 5, 6, 7, 8, 9, 10);
  printf("%ld %ld %ld %d\n", a, b, run(), run() == 5506);
  return 0;
}
