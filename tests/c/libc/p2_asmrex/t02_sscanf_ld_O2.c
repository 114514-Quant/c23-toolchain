// t02: the same long double sscanf repro compiled at -O2, where the compiler
// actually allocates r12-r15 to the pointer variables (ELEC-605 SIGSEGV).
#include <stdio.h>
// FEATURES: libc.stdio.sscanf libc.stdio.printf lang.type.long-double lang.func.varargs
// MODE: run
// CFLAGS: -O2
int main(void) {
  long double x = 0;
  double d = 0;
  float f = 0;
  int r = sscanf("3.14159 2.71828 1.41421", "%Lf %lf %f", &x, &d, &f);
  int ok = r == 3
        && x > 3.14158L && x < 3.14160L
        && d > 2.7182 && d < 2.7184
        && f > 1.4141f && f < 1.4143f;
  printf("r=%d x=%.4Lf d=%.3f f=%.3f ok=%d\n", r, x, d, f, ok);
  return ok ? 0 : 1;
}
