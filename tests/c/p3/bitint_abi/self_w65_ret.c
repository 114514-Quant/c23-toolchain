// self_w65_ret: 65..128-bit return values travel in rax:rdx (INTEGER,INTEGER) -
// exercise both limbs of returned values and the value semantics around the
// unspecified padding (bits 65..127)
// ORACLE: clang
// FEATURES: lang.func.prototype-conv lang.type.bitint
#include <stdio.h>
typedef _BitInt(65) b65;
typedef unsigned _BitInt(65) u65;
static b65 id65(b65 x) { return x; }
static u65 idu65(u65 x) { return x; }
static void limbs(const char *tag, const void *p) {
  const unsigned long long *l = (const unsigned long long *)p;
  printf("%s %016llx %016llx\n", tag, l[1], l[0]);
}
int main(void) {
  b65 a = id65(-1wb);
  b65 b = id65((b65)-((u65)1 << 64));   /* the minimum, -2^64 */
  u65 c = idu65((u65)1 << 64);
  u65 d = idu65(~(u65)0);
  /* the padding bits of a freshly returned wide _BitInt are unspecified, so the
     raw limbs are only printed through an unsigned view, whose padding is zero
     in every conforming compiler */
  unsigned _BitInt(128) ua = (u65)a;
  unsigned _BitInt(128) ub = (u65)b;
  unsigned _BitInt(128) uc = (u65)c;
  unsigned _BitInt(128) ud = (u65)d;
  limbs("a", &ua);
  limbs("b", &ub);
  limbs("c", &uc);
  limbs("d", &ud);
  printf("ok %d %d %d %d\n", a == -1wb, b == (b65)-((u65)1 << 64), c == (u65)1 << 64, d == ~(u65)0);
  return 0;
}
