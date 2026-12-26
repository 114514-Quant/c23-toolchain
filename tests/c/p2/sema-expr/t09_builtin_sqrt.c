// FEATURES: lang.gnu.builtins
// ORACLE: none (the freestanding oracle runtime has no libm to link)
// __builtin_sqrt / __builtin_sqrtf map to the library sqrt functions
#include <float.h>
int main(void) {
  if (__builtin_sqrt(2.25) != 1.5) return 1;
  if (__builtin_sqrt(0.0) != 0.0) return 2;
  if (__builtin_sqrt(1.0) != 1.0) return 3;
  if (__builtin_sqrtf(4.0f) != 2.0f) return 4;
  if (__builtin_sqrtf(0.25f) != 0.5f) return 5;
  return 0;
}
// EXIT: 0
