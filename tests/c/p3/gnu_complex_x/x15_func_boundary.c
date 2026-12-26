// xtest-cplx-15: parts across function boundaries: parts passed as arguments,
// parts of returned complex values, parts of call results (rvalues).
// FEATURES: lang.func.float-args lang.expr.member lang.decl.complex-declarator
#include <stdio.h>
static double _Complex mk(double r, double im) {
  double _Complex z = r + im * 1.0i;
  return z;
}
static double getr(double _Complex z) { return __real__ z; }
static double geti(double _Complex z) { return __imag__ z; }
static double _Complex swap(double _Complex z) {
  double r = __real__ z, im = __imag__ z;
  __real__ z = im;
  __imag__ z = r;
  return z;
}
int main(void) {
  double _Complex z = mk(3.0, 4.0);
  printf("%d %d\n", (int)getr(z), (int)geti(z));
  double _Complex w = swap(z);
  printf("%d %d\n", (int)__real__ w, (int)__imag__ w);
  printf("%d %d\n", (int)__real__ swap(w), (int)__imag__ swap(w));
  double _Complex q = mk(__real__ z, __imag__ z);
  printf("%d %d\n", (int)__real__ q, (int)__imag__ q);
  return 0;
}
