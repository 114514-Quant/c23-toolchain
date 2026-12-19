// FEATURES: lang.type.nullptr-t
// MODE: run
// ORACLE: gcc
#include <stdio.h>
#include <stddef.h>
int main(void) {
  nullptr_t n = nullptr;
  void *v = n;
  int *p = n;
  printf("%d %d %d\n", v == nullptr, p == nullptr, n == nullptr);
  return 0;
}
