// self_wfunptr: wide _BitInt parameters called through function pointers - the
// indirect call must use the same register/stack placement as the direct one,
// including the 1-GP-register-left stack fallback for _BitInt(128)
// ORACLE: clang
// FEATURES: lang.type.bitint lang.func.func-pointer-call lang.func.many-args
#include <stdio.h>
typedef _BitInt(128) b128;
typedef unsigned _BitInt(128) u128;
static int ok_sum, ok_pick;
static b128 add128(b128 a, b128 b) { return a + b; }
static b128 pick128(int a1, int a2, int a3, int a4, int a5, b128 w, int last) {
  return w + (b128)(a1 + a2 + a3 + a4 + a5 + last);
}
static b128 (*fp2)(b128, b128) = add128;
static b128 (*fp7)(int, int, int, int, int, b128, int) = pick128;
int main(void) {
  u128 wu = (u128)0x123456789abcdef0UL | ((u128)0x0fedcba987654321UL << 64);
  b128 w = (b128)wu;
  b128 s = fp2(w, w);
  b128 p = fp7(11, 22, 33, 44, 55, w, 66);
  u128 su = (u128)s, pu = (u128)p;
  ok_sum = su == wu + wu;
  ok_pick = pu == wu + (u128)(11 + 22 + 33 + 44 + 55 + 66);
  printf("%d %d\n", ok_sum, ok_pick);
  return ok_sum && ok_pick ? 0 : 1;
}
