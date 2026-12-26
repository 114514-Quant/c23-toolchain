// FEATURES: pp.defined
#define X 1
#include <stdio.h>
int main(void) {
#if defined X && defined ( X ) && defined(X)
  printf("ok\n");
#endif
#if !defined( Y ) && !defined Y && !defined ( Z )
  printf("no-y\n");
#endif
  return 0;
}
