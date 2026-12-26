// FEATURES: lang.decl.static-local lang.init.zero-fill
// ORACLE: any
#include <stdio.h>
int next(void) {
  static int counter = 100;
  static int fresh;
  counter++;
  fresh += 2;
  return counter * 1000 + fresh;
}
int main(void) {
  printf("%d\n", next());
  printf("%d\n", next());
  printf("%d\n", next());
  return 0;
}
