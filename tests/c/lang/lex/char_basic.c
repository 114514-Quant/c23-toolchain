// FEATURES: lang.lex.char-const
// ORACLE: any
#include <stdio.h>
int main(void) {
  printf("%d %d %d %d\n", 'a', 'z' - 'a', '0', '\0');
  printf("%d %d %d\n", 'A' < 'a', 'a' + 1 == 'b', 'Z' - 'A');
  printf("%d %d\n", (int)sizeof('a'), (int)sizeof(char));
  return 0;
}
