// FEATURES: pp.embed
// ORACLE: none
// C23 6.10.9: #embed expands to a comma-separated list of character
// constants, one per byte; aux/bytes3.bin holds 'A' 'B' 'C'.
static const unsigned char abc[] = {
#embed "aux/bytes3.bin"
};
#include <stdio.h>
int main(void) {
  if (sizeof abc != 3) return 1;
  if (abc[0] != 'A' || abc[1] != 'B' || abc[2] != 'C') return 2;
  puts("embed basic ok");
  return 0;
}
