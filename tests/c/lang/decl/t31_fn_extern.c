// FILES: aux/decl_helper.c
// FEATURES: lang.decl.function-declarator
// ORACLE: any
#include <stdio.h>
extern int decl_helper_sum(int a, int b);
extern int decl_helper_g;
int main(void) {
  printf("%d %d\n", decl_helper_sum(20, 22), decl_helper_g);
  return 0;
}
