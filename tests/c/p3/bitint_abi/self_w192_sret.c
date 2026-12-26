// FEATURES: lang.type.bitint lang.func.struct-ret
// self_w192_sret: _BitInt(192) - wider than 128 bits, so it is MEMORY class:
// arguments pass on the stack, the return value goes through the hidden sret
// pointer (psABI 3.2.3); 3 limbs of 64 bits, little-endian
// ORACLE: none
// (clang-15 has no _BitInt(N) for N > 128)
#include <stdio.h>
typedef _BitInt(192) b192;
static void pl(const char *tag, const b192 *v) {
  union { b192 w; unsigned long long l[3]; } u;
  u.w = *v;                    /* object representation via union, no aliasing UB */
  printf("%s %016llx %016llx %016llx\n", tag, u.l[2], u.l[1], u.l[0]);
}
static b192 muladd(b192 a, b192 b, b192 c) { return a * b + c; }
int main(void) {
  b192 a = (b192)1 << 189;     /* 3*a + 7 stays inside the signed range */
  b192 r = muladd(a, 3, 7);
  pl("r", &r);
  b192 half = (b192)1 << 189;
  b192 s = half + half;        /* 2^190, representable */
  pl("s", &s);
  b192 neg = -s;
  pl("neg", &neg);
  b192 q = (b192)123456789123456789wb * (b192)987654321987654321wb;
  pl("q", &q);
  int ok = r == ((b192)3 << 189) + 7;
  ok &= s == ((b192)1 << 190);
  ok &= neg == -((b192)1 << 190);
  printf("ok=%d\n", ok);
  return ok ? 0 : 1;
}
