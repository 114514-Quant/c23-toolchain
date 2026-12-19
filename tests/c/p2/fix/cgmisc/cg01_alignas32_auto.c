// cg01: _Alignas(32) automatic variables are 32-byte aligned on every run: the
// frame is realigned in the prologue (gcc: `andq $-32, %rsp`), so the check
// must not depend on where the stack happens to land.
// FEATURES: lang.decl.alignas
// MODE: run
#include <stdio.h>
#include <stdint.h>

int probe(int seed) {
  _Alignas(32) char buf[32];
  _Alignas(32) int x;
  for (int i = 0; i < 32; i++) buf[i] = (char)(i + seed);
  x = seed * 3 - 7;
  if ((uintptr_t)buf % 32 != 0) return 1;
  if ((uintptr_t)&x % 32 != 0) return 2;
  for (int i = 0; i < 32; i++) if (buf[i] != (char)(i + seed)) return 3;
  if (x != seed * 3 - 7) return 4;
  return 0;
}

int main(void) {
  for (int i = 0; i < 50; i++)
    if (probe(i) != 0) { printf("fail %d\n", probe(i)); return 1; }
  printf("ok\n");
  return 0;
}
