// FEATURES: lang.lex.int-hex lang.lex.int-type
// ORACLE: any
// C23 6.4.4.1: hexadecimal constants without a suffix may take unsigned types
// before signed ones (int, unsigned int, long, unsigned long, ...).
#include <stdio.h>
int main(void) {
  printf("%d %d %d %d\n", (int)sizeof(0xFF), (int)sizeof(0xFFFFFFFF),
         (int)sizeof(0xFFFFFFFFFFFFFFFF), (int)sizeof(0x80000000));
  printf("%d %d\n", 0x80000000 > 0, (int)sizeof(0x7FFFFFFF));
  unsigned int u = 0xFFFFFFFFu;
  printf("%u %d\n", u, u + 1u == 0u);
  return 0;
}
