// FEATURES: lang.func.float-args lang.decl.complex-declarator
// ORACLE: any
#include <complex.h>
#include <stdio.h>
typedef struct { double _Complex lo, hi; } range;
static range mk(double a, double b) {
  range r = { a * I, b * I };
  return r;
}
int main(void) {
  range r = mk(1.0, 2.0);
  printf("%.1f %.1f %.1f %.1f\n", creal(r.lo), cimag(r.lo),
         creal(r.hi), cimag(r.hi));
  return 0;
}
