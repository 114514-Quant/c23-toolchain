// FEATURES: pp.embed-params
// ORACLE: none
// C23 6.10.9.1: limit(N) takes at most the first N bytes; the operand is a
// constant expression. aux/bytes5.bin holds the bytes 1..5.
static const unsigned char a[] = {
#embed "aux/bytes5.bin" limit(2)
};
static const unsigned char b[] = {
#embed "aux/bytes5.bin" limit(1 + 2)
};
#include <stdio.h>
int main(void) {
  if (sizeof a != 2 || a[0] != 1 || a[1] != 2) return 1;
  if (sizeof b != 3 || b[0] != 1 || b[1] != 2 || b[2] != 3) return 2;
  puts("embed limit ok");
  return 0;
}
