// FEATURES: lang.type.nan-inf lang.expr.const-expr
// __builtin_inff / __builtin_inf keep their bit patterns in static initializers
#include <float.h>
static double di = __builtin_inf();
static double dn = -__builtin_inf();
static float fi = __builtin_inff();
static float fn = -__builtin_inff();
static double da[3] = {1.5, __builtin_inf(), -__builtin_inf()};
int main(void) {
  if (!(di > DBL_MAX)) return 1;
  if (!(dn < -DBL_MAX)) return 2;
  if (!(fi > FLT_MAX)) return 3;
  if (!(fn < -FLT_MAX)) return 4;
  if (da[0] != 1.5 || !(da[1] > DBL_MAX) || !(da[2] < -DBL_MAX)) return 5;
  return 0;
}
// EXIT: 0
