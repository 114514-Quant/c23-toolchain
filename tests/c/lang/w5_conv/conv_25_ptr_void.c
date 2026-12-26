// FEATURES: lang.type.void-ptr
// MODE: run
// ORACLE: any
// 6.3.2.3: object pointers convert to void* and back implicitly
#include <stdio.h>
int main(void) {
  int x = 42;
  int *p = &x;
  void *v = p;
  int *q = v;
  printf("%d\n", *q);
  printf("%d\n", v == (void *)&x);
  char c = 'A';
  void *cv = &c;
  char *cp = cv;
  printf("%c\n", *cp);
  printf("%d\n", q == p);
  return 0;
}
