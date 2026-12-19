// FEATURES: pp.embed
// ORACLE: none
// aux/emb_abc.bin holds the three bytes 'A' 'B' 'C'; #embed expands to a
// comma-separated list of character constants, one per byte.
#include <stdio.h>
static const unsigned char abc[] = {
#embed "aux/emb_abc.bin"
};
int main(void) {
  if (sizeof abc != 3) return 1;
  if (abc[0] != 'A' || abc[1] != 'B' || abc[2] != 'C') return 2;
  puts("embed basic ok");
  return 0;
}
