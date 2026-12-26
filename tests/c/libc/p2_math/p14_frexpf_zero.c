/* frexpf/frexp/frexpl on signed zeros (frexpf(-0) used to loop forever). */
#include <math.h>
// FEATURES: libc.math.frexpf libc.math.frexp libc.math.frexpl
// EXIT: 0
int main(void) {
  int e;
  volatile float fz = 0.0f, fnz = -0.0f, f8 = 8.0f, fsub = 0x1p-140f, fn35 = -3.5f;
  volatile double dz = 0.0;
  volatile long double lz = 0.0L;
  float m;

  m = frexpf(fz, &e);
  if (m != 0.0f || e != 0 || signbit(m)) return 1;

  m = frexpf(fnz, &e);                     /* -0: sign preserved, no loop */
  if (m != 0.0f || e != 0 || !signbit(m)) return 2;

  if (frexp(dz, &e) != 0.0 || e != 0) return 3;
  if (frexpl(lz, &e) != 0.0L || e != 0) return 4;

  m = frexpf(f8, &e);
  if (m != 0.5f || e != 4) return 5;

  m = frexpf(fsub, &e);                    /* 2^-140 = 0.5 * 2^-139 */
  if (m != 0.5f || e != -139) return 6;

  m = frexpf(fn35, &e);                    /* -3.5 = -0.875 * 2^2 */
  if (m != -0.875f || e != 2) return 7;
  return 0;
}
