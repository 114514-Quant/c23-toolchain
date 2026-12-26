// self_w129: _BitInt(129) - three limbs (192 bits of storage, 63 padding bits
// in the top limb).  Wider than 128 bits, so the value is MEMORY class:
// arguments pass on the stack, the return value goes through the hidden sret
// pointer, and a struct of one _BitInt(129) is 24 bytes, also by memory.
// ORACLE: none
// (clang-15 has no _BitInt(N) for N > 128)
// FEATURES: lang.type.bitint lang.func.many-args lang.func.struct-arg lang.func.struct-ret
#include <stdio.h>
typedef unsigned _BitInt(129) u129;
typedef _BitInt(129) b129;
union v129 { b129 v; unsigned long l[3]; };
static void pl(const char *tag, b129 v) {
  union v129 u;
  u.v = v;
  printf("%s %016lx %016lx %016lx\n", tag, u.l[2] & 1UL, u.l[1], u.l[0]);
}
static b129 addmul(b129 a, b129 b, b129 c) { return a * b + c; }
struct one29 { b129 v; };                        /* 24 bytes, MEMORY class */
static struct one29 bump(struct one29 s, b129 d) {
  s.v = s.v + d;
  return s;
}
int main(void) {
  b129 min = (b129)-((u129)1 << 128);            /* -2^128, the minimum */
  b129 max = (b129)(((u129)-1) >> 1);            /* 2^128-1 */
  pl("min", min);
  pl("max", max);
  pl("m1", (b129)-1);
  pl("sq", addmul((b129)1 << 63, (b129)1 << 63, 0));       /* 2^126 */
  pl("sqmin", addmul((b129)1 << 63, (b129)1 << 63, min));  /* 2^126-2^128 */
  struct one29 s;
  s.v = min + ((b129)1 << 77);
  struct one29 t = bump(s, (b129)1 << 77);
  pl("t", t.v);
  int ok = min + max == -1;
  ok &= min < 0 && max > 0 && (min >> 128) == -1;
  ok &= addmul((b129)1 << 63, (b129)1 << 63, 0) == ((b129)1 << 126);
  ok &= addmul((b129)1 << 63, (b129)1 << 63, min) == ((b129)1 << 126) + min;
  ok &= t.v == min + ((b129)1 << 78);
  printf("ok=%d\n", ok);
  return ok ? 0 : 1;
}
