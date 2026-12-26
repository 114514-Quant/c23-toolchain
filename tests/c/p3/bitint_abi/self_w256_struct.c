// FEATURES: lang.type.bitint lang.func.struct-ret
// self_w256_struct: _BitInt(256) and a struct containing _BitInt(200) - MEMORY-class
// wide values inside aggregates: the struct passes by address, the 4-limb return
// through the hidden sret pointer
// ORACLE: none
// (clang-15 has no _BitInt(N) for N > 128)
#include <stdio.h>
typedef _BitInt(200) b200;
typedef _BitInt(256) b256;
struct wrap { int tag; b200 v; };   /* 4 + pad4 + 32 = 40 bytes, align 8 */
static void pl(const char *tag, const b256 *v) {
  union { b256 w; unsigned long long l[4]; } u;
  u.w = *v;                    /* object representation via union, no aliasing UB */
  printf("%s %016llx %016llx %016llx %016llx\n", tag, u.l[3], u.l[2], u.l[1],
         u.l[0]);
}
static b256 widen(struct wrap w) { return (b256)w.v * ((b256)1 << 50) + w.tag; }
int main(void) {
  struct wrap w;
  w.tag = 5;
  w.v = (b200)-((unsigned _BitInt(200))1 << 199);   /* -2^199, the minimum */
  b256 r = widen(w);           /* -2^199 * 2^50 + 5 = -2^249 + 5, representable */
  pl("r", &r);
  b256 z = (b256)-((unsigned _BitInt(256))1 << 255);   /* -2^255, the minimum */
  pl("z", &z);
  printf("sizes %zu %zu\n", sizeof(struct wrap), sizeof(b256));
  int ok = r == -((b256)1 << 249) + 5;
  b256 half = (b256)1 << 254;  /* 2^254, representable; -half - half = -2^255 */
  ok &= z == -half - half;
  printf("ok=%d\n", ok);
  return ok ? 0 : 1;
}
