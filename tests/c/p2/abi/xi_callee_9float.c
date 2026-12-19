// p2/abi/xi_callee_9float: clang-compiled callee, 9 float args (1 on the stack)
// FEATURES: lang.func.float-args lang.func.many-args lang.type.float-arith
// FILES: aux/xi_callee_9float.s
#include <stdio.h>
extern float f9(float a1, float a2, float a3, float a4, float a5,
                float a6, float a7, float a8, float a9);
int main(void) {
  float r1 = f9(1, 2, 3, 4, 5, 6, 7, 8, 9);
  float r2 = f9(9, 8, 7, 6, 5, 4, 3, 2, 1);
  printf("%d %d %d %d\n", (int)r1, r1 == 285.0f, (int)r2, r2 == 165.0f);
  return 0;
}
