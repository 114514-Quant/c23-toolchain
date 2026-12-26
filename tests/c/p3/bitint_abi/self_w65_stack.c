// self_w65_stack: the 1-GP-register-left fallback - a 16-byte _BitInt(65) argument
// needs two consecutive GP registers; with only one left the WHOLE argument goes to
// the stack (all-or-nothing, psABI 3.2.3 step 5)
// ORACLE: clang
// FEATURES: lang.type.bitint lang.func.many-args
#include <stdio.h>
typedef _BitInt(65) b65;
static b65 pick(int a1, int a2, int a3, int a4, int a5, int a6, b65 w) {
  return w + (a1 + a2 + a3 + a4 + a5 + a6);
}
static b65 pick2(int a1, int a2, int a3, int a4, int a5, int a6, b65 w1, b65 w2) {
  /* w1 takes the last GP register pair? no: 6 ints eat all 6 GPs, both wide args
     spill to the stack in declaration order (w1 below w2) */
  return w1 * 2 + w2 + a1 - a6;
}
int main(void) {
  b65 r1 = pick(1, 2, 3, 4, 5, 6, (_BitInt(65))1000000000000000000wb);
  b65 r2 = pick2(1, 2, 3, 4, 5, 6, (_BitInt(65))1000000000000wb, (_BitInt(65))7wb);
  int ok = r1 == 1000000000000000021wb;
  ok &= r2 == (b65)2000000000000wb + 7wb + 1wb - 6wb;
  printf("%d %d\n", (int)(r1 == 1000000000000000021wb), (int)ok);
  return ok ? 0 : 1;
}
