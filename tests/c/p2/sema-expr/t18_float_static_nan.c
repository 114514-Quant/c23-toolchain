// FEATURES: lang.type.nan-inf lang.expr.const-expr
// __builtin_nanf keeps its bit pattern in static initializers
#include <float.h>
static double dq = __builtin_nan("");
static float fq = __builtin_nanf("");
static double qa[2] = {__builtin_nan(""), 0.5};
int main(void) {
  if (dq == dq) return 1;   /* NaN compares unequal to itself */
  if (fq == fq) return 2;
  if (qa[0] == qa[0]) return 3;
  if (qa[1] != 0.5) return 4;
  return 0;
}
// EXIT: 0
