// FEATURES: lang.lex.float-suffix
// ORACLE: any
#include <stdio.h>
#include <string.h>
#include <stdint.h>
int main(void) {
  printf("%d %d\n", (int)1.5f, (int)2.5f);
  printf("%d %d\n", 1.5f == 1.5, 0.1f == 0.1);
  printf("%d %d\n", (int)(0.1f * 10), (int)(0.5f * 4));
  {
    float f = 16777217.0f;
    uint32_t b; memcpy(&b, &f, 4);
    printf("%08x %d\n", b, f == 16777216.0f);
  }
  return 0;
}
