// FEATURES: lang.lex.int-hex
// ORACLE: any
#include <stdio.h>
int main(void) {
  printf("%d %d %d\n", 0x0, 0xFF, 0xabc);
  printf("%u %u %u\n", 0XABCDEF, 0xabcdef, 0xDeadBeef);
  printf("%d %d\n", 0x7FFFFFFF, 0x10);
  return 0;
}
