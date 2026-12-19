// FEATURES: lang.gnu.stmt-expr lang.gnu.alignof-expr
// FEATURES: lang.gnu.stmt-expr lang.gnu.alignof-expr
#include <stdio.h>
int main(void) {
  int n = 0;
  for (int i = ({ 0; }); i < ({ 3; }); i += ({ 1; }))
    n += i;
  printf("%d\n", n);
  int arr[4];
  printf("%d %d\n", (int)__alignof__(arr), (int)__alignof__(arr[0]));
  return 0;
}
