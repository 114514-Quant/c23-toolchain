// FEATURES: lang.lex.predef-constants lang.type.nullptr-t
// ORACLE: none
#include <stdio.h>
#include <stddef.h>
int main(void) {
  nullptr_t n = nullptr;
  printf("%d %d\n", n == nullptr, (int)sizeof(nullptr_t));
  printf("%d\n", (int)sizeof(nullptr));
  return 0;
}
