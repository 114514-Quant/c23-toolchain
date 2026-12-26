// FEATURES: lang.diag.warning lang.diag.wextra
// MODE: compile
// CFLAGS: -Wall -Wextra
// NODIAG: warning
// Every quiet-comparison macro of <math.h> (float/double/long double): the
// inline helpers' __x/__y parameters are read by the quiet builtins, so no
// -Wunused-parameter may fire, and the builtins' '.Lcl' temporaries are not
// reported either.
#include <math.h>
int main(void) {
  float f1 = 1.0f, f2 = 2.0f;
  double d1 = 1.0, d2 = 2.0;
  long double l1 = 1.0L, l2 = 2.0L;
  int r = 0;
  r += isgreater(f1, f2) + isgreaterequal(f1, f2) + isless(f1, f2)
     + islessequal(f1, f2) + islessgreater(f1, f2) + isunordered(f1, f2);
  r += isgreater(d1, d2) + isgreaterequal(d1, d2) + isless(d1, d2)
     + islessequal(d1, d2) + islessgreater(d1, d2) + isunordered(d1, d2);
  r += isgreater(l1, l2) + isgreaterequal(l1, l2) + isless(l1, l2)
     + islessequal(l1, l2) + islessgreater(l1, l2) + isunordered(l1, l2);
  return r > 0 ? 0 : 1;
}
