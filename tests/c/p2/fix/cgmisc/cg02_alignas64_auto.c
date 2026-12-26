// cg02: _Alignas(64) automatic arrays get 64-byte alignment (frame realigned
// with `andq $-64, %rsp`), and a struct with an over-aligned member keeps the
// member's alignment when the struct itself is an automatic object.
// FEATURES: lang.decl.alignas lang.gnu.attr-aligned
// MODE: run
#include <stdio.h>
#include <stdint.h>

struct Over { char c; _Alignas(32) char big[32]; };

int probe(int seed) {
  _Alignas(64) char buf[64];
  struct Over s;
  for (int i = 0; i < 64; i++) buf[i] = (char)(i ^ seed);
  s.c = (char)seed;
  for (int i = 0; i < 32; i++) s.big[i] = (char)(i + seed);
  if ((uintptr_t)buf % 64 != 0) return 1;
  if ((uintptr_t)&s.big[0] % 32 != 0) return 2;
  for (int i = 0; i < 64; i++) if (buf[i] != (char)(i ^ seed)) return 3;
  if (s.c != (char)seed) return 4;
  for (int i = 0; i < 32; i++) if (s.big[i] != (char)(i + seed)) return 5;
  return 0;
}

int main(void) {
  for (int i = 0; i < 50; i++)
    if (probe(i) != 0) { printf("fail\n"); return 1; }
  printf("ok\n");
  return 0;
}
