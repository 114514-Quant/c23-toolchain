// self_w1000: _BitInt(1000) - sixteen limbs (1024 bits of storage, 24 padding
// bits in the top limb).  MEMORY class: stack arguments, sret return, and a
// 128-byte struct of one _BitInt(1000) passed by value on the stack.
// ORACLE: none
// (clang-15 has no _BitInt(N) for N > 128)
// FEATURES: lang.type.bitint lang.func.many-args lang.func.struct-arg lang.func.struct-ret
#include <stdio.h>
typedef unsigned _BitInt(1000) u1000;
typedef _BitInt(1000) b1000;
union v1000 { b1000 v; unsigned long l[16]; };
static void pl(const char *tag, b1000 v) {
  union v1000 u;
  u.v = v;
  /* top limb masked to its 40 value bits: padding is unspecified */
  printf("%s %016lx %016lx %016lx %016lx %016lx\n", tag,
         u.l[15] & 0xFFFFFFFFFFUL, u.l[14], u.l[13], u.l[1], u.l[0]);
}
static b1000 addmul(b1000 a, b1000 b, b1000 c) { return a * b + c; }
static b1000 pick(int a1, int a2, int a3, int a4, int a5, int a6, b1000 w,
                  int last) {
  return w + (b1000)(a1 + a2 + a3 + a4 + a5 + a6 + last);
}
struct one1000 { b1000 v; };                     /* 128 bytes, MEMORY class */
static struct one1000 bump(struct one1000 s, b1000 d) {
  s.v = s.v + d;
  return s;
}
int main(void) {
  b1000 min = (b1000)-((u1000)1 << 999);         /* -2^999, the minimum */
  b1000 max = (b1000)(((u1000)-1) >> 1);         /* 2^999-1 */
  pl("min", min);
  pl("max", max);
  pl("sq", (b1000)1 << 500);                     /* 2^500 */
  pl("sum", addmul((b1000)1 << 499, (b1000)1 << 499, min)); /* 2^998-2^999 */
  struct one1000 s;
  s.v = min + ((b1000)1 << 900);
  struct one1000 t = bump(s, (b1000)1 << 900);
  pl("t", t.v);
  pl("w", pick(1, 2, 3, 4, 5, 6, min + ((b1000)1 << 800), 7));
  int ok = min + max == -1;
  ok &= min < 0 && (min >> 999) == -1 && ((b1000)1 << 500) > 0;
  ok &= addmul((b1000)1 << 499, (b1000)1 << 499, 0) == ((b1000)1 << 998);
  ok &= addmul((b1000)1 << 499, (b1000)1 << 499, min) == ((b1000)1 << 998) + min;
  ok &= t.v == min + ((b1000)1 << 901);
  ok &= pick(1, 2, 3, 4, 5, 6, min + ((b1000)1 << 800), 7)
        == min + ((b1000)1 << 800) + 28;
  printf("ok=%d\n", ok);
  return ok ? 0 : 1;
}
