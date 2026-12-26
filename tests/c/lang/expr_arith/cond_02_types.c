// FEATURES: lang.expr.conditional lang.type.uac
// ORACLE: any
#include <stdio.h>
int main(void) {
  /* int and unsigned -> unsigned */
  int i = -1;
  printf("%lu\n", sizeof(1 ? i : 1u));
  unsigned u = 1 ? i : 1u;   /* -1 converted to unsigned */
  printf("%u\n", u);
  /* int and double -> double */
  double d = 1 ? 1 : 2.5;
  printf("%d\n", (int)d);
  printf("%d\n", (int)(0 ? 1 : 2.5));
  /* pointer branches */
  int a = 3, b = 4;
  int *p = 1 ? &a : &b;
  printf("%d\n", *p);
  p = 0 ? &a : &b;
  printf("%d\n", *p);
  /* void* branches */
  void *v = 1 ? (void*)&a : (void*)&b;
  printf("%d\n", *(int*)v);
  /* conditional result is rvalue */
  printf("%d\n", (1 ? 10 : 20) + 5);
  return 0;
}
