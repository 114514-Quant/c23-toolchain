// g12: __alignof__ / _Alignof on an expression: declared alignment of a named object
// FEATURES: lang.gnu.alignof-expr lang.decl.alignas lang.decl.alignof
#include <stdio.h>
int main(void) {
  _Alignas(16) char b;
  _Alignas(32) int i;
  char c;
  printf("%d %d %d\n", (int)__alignof__(b), (int)__alignof__(i), (int)__alignof__(c));
  printf("%d %d\n", (int)_Alignof(char), (int)_Alignof(int));
  return 0;
}
