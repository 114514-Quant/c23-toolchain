// FEATURES: lang.gnu.builtins
// __builtin_fabs / __builtin_fabsf map to the library fabs functions
#include <float.h>
int main(void) {
  if (__builtin_fabs(-2.5) != 2.5) return 1;
  if (__builtin_fabs(0.0) != 0.0) return 2;
  if (__builtin_fabs(-0.0) != 0.0) return 3;
  if (__builtin_fabs(-DBL_MAX) != DBL_MAX) return 4;
  if (__builtin_fabsf(-1.5f) != 1.5f) return 5;
  if (__builtin_fabsf(-FLT_MIN) != FLT_MIN) return 6;
  return 0;
}
// EXIT: 0
