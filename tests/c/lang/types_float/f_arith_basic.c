// FEATURES: lang.type.float-arith
// MODE: run
// basic float arithmetic
#include <stdio.h>

int main(void) {
  float a = 2.5f, b = 0.5f;
  printf("%d\n", (int)(a + b == 3.0f));
  printf("%d\n", (int)(a - b == 2.0f));
  printf("%d\n", (int)(a * b == 1.25f));
  printf("%d\n", (int)(a / b == 5.0f));
  printf("%d\n", (int)(a * 2.0f == 5.0f));
  printf("%d\n", (int)(1.0f / 4.0f == 0.25f));
  printf("%d\n", (int)(-a == -2.5f));
  printf("%d\n", (int)(a + -b == 2.0f));
  printf("%d\n", (int)(10.0f / 4.0f == 2.5f));
  printf("%d\n", (int)(0.5f * 0.5f == 0.25f));
  float c = 10.0f;
  c += 2.5f;
  printf("%d\n", (int)(c == 12.5f));
  c -= 0.5f;
  printf("%d\n", (int)(c == 12.0f));
  c *= 2.0f;
  printf("%d\n", (int)(c == 24.0f));
  c /= 8.0f;
  printf("%d\n", (int)(c == 3.0f));
  return 0;
}
