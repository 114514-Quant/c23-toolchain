/* g25: statement expressions and __alignof__ combined: over-aligned locals inside ({...}) */
// FEATURES: lang.gnu.stmt-expr lang.gnu.alignof-expr lang.decl.alignas
#include <stdio.h>
int main(void) {
  int a = ({ _Alignas(16) char b = 1; (int)__alignof__(b) + (int)sizeof(b); });
  printf("%d\n", a);
  int c = ({ int arr[3] = { 1, 2, 3 }; arr[0] + arr[2]; });
  printf("%d\n", c);
  return 0;
}
