// FEATURES: lang.lex.int-dec lang.lex.int-type
// ORACLE: any
// C23 6.4.4.1: the type of an integer constant is the first of the
// corresponding list in which its value fits (decimal: int, long, long long).
#include <stdio.h>
int main(void) {
  printf("%d %d %d %d\n", (int)sizeof(1), (int)sizeof(2147483648),
         (int)sizeof(4294967296), (int)sizeof(9223372036854775807));
  printf("%d %d\n", (int)sizeof(2147483647), (int)sizeof(4294967295));
  printf("%d %d\n", 2147483648 > 2147483647, 0x80000000 > 0);
  return 0;
}
