// FEATURES: lang.type.nullptr-t
// MODE: run
// ORACLE: any
// C23 nullptr converts to any pointer type
#include <stdio.h>
int main(void) {
  int *p = nullptr;
  typeof(nullptr) n = nullptr;
  int *q = n;
  printf("%d\n", p == nullptr);
  printf("%d\n", q == nullptr);
  printf("%d\n", n == nullptr);
  printf("%d\n", p == (int *)0);
  return 0;
}
