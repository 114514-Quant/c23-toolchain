/* int (*(*fp)(int))[3] : pointer to a function returning a pointer
   to an array of three ints. */
// FEATURES: lang.decl.complex-declarator lang.decl.func-ptr
// ORACLE: any
#include <stdio.h>
static int g[3] = {7, 8, 9};
static int (*fp_arr(int i))[3] {
  g[0] += i;
  return &g;
}
int main(void) {
  int (*(*fp)(int))[3] = fp_arr;
  int (*p)[3] = fp(5);
  printf("%d %d\n", (*p)[0], (*p)[2]);
  return 0;
}
