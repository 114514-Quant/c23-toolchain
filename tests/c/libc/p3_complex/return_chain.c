// FEATURES: lang.func.float-args lang.decl.complex-declarator
// ORACLE: any
#include <complex.h>
#include <stdio.h>
double _Complex f(double x) { return x * I; }
double _Complex g(void) { return f(2.0) + f(3.0); }
int main(void) {
  double _Complex r = g();
  printf("%.1f %.1f\n", creal(r), cimag(r));
  return 0;
}
