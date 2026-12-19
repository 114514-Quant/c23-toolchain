// cg05: recursion with an _Alignas(64) local at every level: the alignment
// must hold at each stack depth, and each level's object must not be
// clobbered by the deeper frames (the realigned area sits above %rsp).
// CHECKED AGAINST: gcc 13 (same program, same output).
// FEATURES: lang.decl.alignas
// MODE: run
#include <stdio.h>
#include <stdint.h>

int rec(int depth, int seed) {
  _Alignas(64) char buf[64];
  if ((uintptr_t)buf % 64 != 0) return 1000 + depth;
  for (int i = 0; i < 64; i++) buf[i] = (char)(depth + i);
  if (depth == 0) {
    for (int i = 0; i < 64; i++) if (buf[i] != (char)i) return 2000;
    return 0;
  }
  int below = rec(depth - 1, seed);
  for (int i = 0; i < 64; i++) if (buf[i] != (char)(depth + i)) return 3000 + depth;
  return below;
}

int main(void) {
  int r = rec(12, 7);
  printf("%d\n", r);
  return r == 0 ? 0 : 1;
}
