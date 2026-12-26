// FEATURES: libc.math.fmod libc.math.fmodf libc.math.fmodl
#include <math.h>
// EXIT: 0
int main(void) {
  if (fmod(5.0, 3.0) != 2.0) return 1;
  if (fmod(-5.0, 3.0) != -2.0) return 2;
  if (fmod(5.0, -3.0) != 2.0) return 3;
  if (fmod(-5.0, -3.0) != -2.0) return 4;
  if (fmod(6.0, 3.0) != 0.0) return 5;
  if (fmod(5.5, 2.0) != 1.5) return 6;
  if (fmodf(7.5f, 2.5f) != 0.0f) return 7;
  if (fmodf(-7.5f, 2.5f) != -0.0f) return 8;
  if (fmodl(5.5L, 2.0L) != 1.5L) return 9;
  if (fmodl(-5.5L, 2.0L) != -1.5L) return 10;
  return 0;
}
