// p2/abi/xi_caller_9float: c23cc callee, clang-compiled caller passes 9 floats
// FEATURES: lang.func.float-args lang.func.many-args lang.type.float-arith
// FILES: aux/xi_caller_9float.s
#include <stdio.h>
extern long run(void);
float f9(float a1, float a2, float a3, float a4, float a5,
         float a6, float a7, float a8, float a9) {
  return a1 + a2 * 2 + a3 * 3 + a4 * 4 + a5 * 5 + a6 * 6 + a7 * 7 + a8 * 8 + a9 * 9;
}
int main(void) {
  long r = run();
  printf("%ld %d\n", r, r == 165285);
  return 0;
}
