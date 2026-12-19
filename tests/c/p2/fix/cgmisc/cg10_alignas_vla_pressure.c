// cg10: a VLA (dynamic %rsp) combined with an over-aligned local and several
// values live across calls: the realigned frame base must survive the dynamic
// stack adjustment and the aligned object must keep its alignment.
// FEATURES: lang.decl.vla lang.decl.alignas
// MODE: run
#include <stdio.h>
#include <stdint.h>

static int mix(int x) { return x * 3 + 1; }

int probe(int n) {
  _Alignas(32) char b32[32];
  int v0 = n + 1, v1 = n + 2, v2 = n + 3, v3 = n + 4;
  int v4 = n + 5, v5 = n + 6, v6 = n + 7, v7 = n + 8;
  for (int i = 0; i < 32; i++) b32[i] = (char)(v0 + i);
  if ((uintptr_t)b32 % 32 != 0) return 1;
  char vla[n + 8];
  for (int i = 0; i < n + 8; i++) vla[i] = (char)(v1 + i);
  int s = mix(v0) + mix(v1) + mix(v2) + mix(v3)
        + mix(v4) + mix(v5) + mix(v6) + mix(v7);
  /* the aligned object and the VLA must both survive the calls */
  for (int i = 0; i < 32; i++)
    if (b32[i] != (char)(v0 + i)) return 2;
  for (int i = 0; i < n + 8; i++)
    if (vla[i] != (char)(v1 + i)) return 3;
  if ((uintptr_t)b32 % 32 != 0) return 4;
  return s == 236 ? 0 : 5;
}

int main(void) {
  int r = probe(5);
  /* mix(v) = 3v+1 over v = 6..13: 3*76 + 8 = 236 */
  printf("%d\n", r);
  return r;
}
