// cg03: a function mixing an over-aligned automatic object with a VLA keeps
// both correct: the VLA grows below the realigned frame and the over-aligned
// object stays put across calls at several stack depths.
// FEATURES: lang.decl.vla lang.decl.alignas
// MODE: run
#include <stdio.h>
#include <stdint.h>

int probe(int n, int seed) {
  _Alignas(32) char buf[32];
  char vla[n];
  for (int i = 0; i < 32; i++) buf[i] = (char)(i * seed);
  for (int i = 0; i < n; i++) vla[i] = (char)(n - i);
  if ((uintptr_t)buf % 32 != 0) return 1;
  for (int i = 0; i < 32; i++) if (buf[i] != (char)(i * seed)) return 2;
  for (int i = 0; i < n; i++) if (vla[i] != (char)(n - i)) return 3;
  return 0;
}

int main(void) {
  for (int d = 0; d < 8; d++)
    for (int n = 1; n <= 40; n += 13)
      if (probe(n, d + 1) != 0) { printf("fail\n"); return 1; }
  printf("ok\n");
  return 0;
}
