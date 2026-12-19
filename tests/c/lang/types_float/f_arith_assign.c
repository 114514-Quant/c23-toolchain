// FEATURES: lang.type.float-arith
// MODE: run
// compound assignment and ++/-- on floats
#include <stdio.h>

int main(void) {
  float f = 1.5f;
  f += 0.5f;
  printf("%d\n", (int)(f == 2.0f));
  f *= 3.0f;
  printf("%d\n", (int)(f == 6.0f));
  f -= 0.25f;
  printf("%d\n", (int)(f == 5.75f));
  f /= 2.5f;
  printf("%d\n", (int)(f == 2.3f));
  f = 1.5f;
  printf("%d\n", (int)(f++ == 1.5f));
  printf("%d\n", (int)(f == 2.5f));
  printf("%d\n", (int)(f-- == 2.5f));
  printf("%d\n", (int)(f == 1.5f));
  printf("%d\n", (int)(++f == 2.5f));
  printf("%d\n", (int)(--f == 1.5f));
  double d = 0.5;
  d += 0.25;
  printf("%d\n", (int)(d == 0.75));
  d -= 1.0;
  printf("%d\n", (int)(d == -0.25));
  int i = 1;
  i += 0.5f; /* (int)((float)1 + 0.5f) == 1 */
  printf("%d\n", i);
  return 0;
}
