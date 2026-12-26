// cg06: a struct with an over-aligned member, used as an automatic object and
// passed/returned by value around realigned frames: the member keeps its
// alignment and the copies stay intact.
// CHECKED AGAINST: gcc 13 (same program, same output).
// FEATURES: lang.decl.alignas lang.gnu.attr-aligned
// MODE: run
#include <stdio.h>
#include <stdint.h>

struct Vec { int n; _Alignas(32) int v[8]; };

struct Vec scale(struct Vec in, int k) {
  _Alignas(32) struct Vec out;
  out.n = in.n;
  for (int i = 0; i < in.n; i++) out.v[i] = in.v[i] * k;
  if ((uintptr_t)&out.v[0] % 32 != 0) { out.n = -1; return out; }
  return out;
}

int main(void) {
  for (int run = 0; run < 20; run++) {
    _Alignas(32) struct Vec a;
    a.n = 8;
    for (int i = 0; i < 8; i++) a.v[i] = i + run;
    if ((uintptr_t)&a.v[0] % 32 != 0) { printf("fail\n"); return 1; }
    struct Vec b = scale(a, 3);
    if (b.n < 0) { printf("fail\n"); return 2; }
    for (int i = 0; i < 8; i++)
      if (b.v[i] != 3 * (i + run)) { printf("fail\n"); return 3; }
  }
  printf("ok\n");
  return 0;
}
