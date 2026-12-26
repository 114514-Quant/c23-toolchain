/* g22: __alignof__ of expressions of the basic types matches _Alignof of the type */
// FEATURES: lang.gnu.alignof-expr lang.decl.alignof
#include <stdio.h>
int main(void) {
  char c = 0;
  short s = 0;
  int i = 0;
  long l = 0;
  double d = 0;
  printf("%d %d %d\n", (int)__alignof__(c), (int)__alignof__(s), (int)__alignof__(i));
  printf("%d %d\n", (int)__alignof__(l), (int)__alignof__(d));
  printf("%d %d\n", (int)_Alignof(long), (int)_Alignof(double));
  return 0;
}
