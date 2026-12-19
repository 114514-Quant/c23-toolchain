// FEATURES: lang.decl.pointer-declarator lang.type.pointer-conv
// ORACLE: any
#include <stdio.h>
int main(void) {
  int x = 42;
  void *v = &x;
  int *p = v;   /* implicit conversion from void* */
  char c = 'A';
  v = &c;
  char *cp = v;
  printf("%d %c\n", *p, *cp);
  return 0;
}
