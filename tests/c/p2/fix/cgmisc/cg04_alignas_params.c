// cg04: incoming parameters are still addressed via %rbp in a realigned
// frame: a function with eight parameters (two arrive on the stack) and an
// _Alignas(32) local must see every argument correctly.
// FEATURES: lang.decl.alignas
// MODE: run
#include <stdio.h>
#include <stdint.h>

int probe(int a, int b, int c, int d, int e, int f, int g, int h) {
  _Alignas(32) char buf[32];
  for (int i = 0; i < 32; i++) buf[i] = (char)(a + i);
  if ((uintptr_t)buf % 32 != 0) return -1;
  return a + 2 * b + 3 * c + 4 * d + 5 * e + 6 * f + 7 * g + 8 * h + buf[7];
}

int main(void) {
  int r = probe(1, 2, 3, 4, 5, 6, 7, 8);
  /* 1+4+9+16+25+36+49+64 = 204, buf[7] = 8 */
  printf("%d\n", r);
  return r == 212 ? 0 : 1;
}
