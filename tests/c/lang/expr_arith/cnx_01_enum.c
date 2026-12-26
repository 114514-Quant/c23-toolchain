// FEATURES: lang.expr.const-expr lang.decl.enum
// ORACLE: any
#include <stdio.h>
enum Color { RED, GREEN = 10, BLUE };
int main(void) {
  printf("%d %d %d\n", RED, GREEN, BLUE);
  /* enum constants are integer constant expressions */
  _Static_assert(BLUE == 11, "enum");
  int arr[GREEN - 8];
  printf("%d\n", (int)(sizeof arr / sizeof arr[0]));
  /* case labels */
  switch (2) {
    case RED: printf("r\n"); break;
    case BLUE - 9: printf("g\n"); break;   /* case 2 */
    default: printf("d\n"); break;
  }
  /* static initializer with enum arithmetic */
  static int s = GREEN * 2 + 1;
  printf("%d\n", s);
  return 0;
}
