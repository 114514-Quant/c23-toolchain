// EXIT: 0
// FEATURES: libc.math.modf libc.math.modff libc.math.modfl libc.math.logb libc.math.logbf libc.math.logbl
#include <math.h>
int main(void) {
  double i;
  if (modf(3.5, &i) != 0.5 || i != 3.0) return 1;
  if (modf(-3.5, &i) != -0.5 || i != -3.0) return 2;
  if (modf(2.0, &i) != 0.0 || i != 2.0) return 3;
  float fi;
  if (modff(2.5f, &fi) != 0.5f || fi != 2.0f) return 4;
  long double di;
  if (modfl(-2.5L, &di) != -0.5L || di != -2.0L) return 5;
  if (logb(12.0) != 3.0) return 6;
  if (logb(0.5) != -1.0) return 7;
  if (logb(64.0) != 6.0) return 8;
  if (logbf(8.0) != 3.0f) return 9;
  if (logbl(0.5L) != -1.0L) return 10;
  return 0;
}
