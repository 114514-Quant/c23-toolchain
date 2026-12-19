// FEATURES: lang.std.gnu-ext-pre23 lang.lex.int-bin lang.lex.int-suffix
// ORACLE: any
// gnu11: binary constants with unsigned / long suffixes
#include <stdio.h>
int main(void) {
  printf("%d %u %lu\n", 0b1010, 0b1010u, 0b1010ul);
  printf("%d %d\n", (int)sizeof(0b1), (int)sizeof(0b1u));
  return 0;
}
