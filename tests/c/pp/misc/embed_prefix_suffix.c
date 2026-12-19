// FEATURES: pp.embed-params
// ORACLE: none
// (no oracle: gcc 13 / clang 15 predate #embed)
// prefix tokens precede and suffix tokens follow the embedded bytes. C23 6.10.4.3-4 inserts no
// commas between prefix, data and suffix: the separating commas are written in the parameters.
#include <stdio.h>
static const unsigned char a[] = {
#embed "aux/emb_abc.bin" prefix(0, 1,) suffix(, 2, 3)
};
int main(void) {
  if (sizeof a != 7) return 1;
  if (a[0] != 0 || a[1] != 1) return 2;
  if (a[2] != 'A' || a[3] != 'B' || a[4] != 'C') return 3;
  if (a[5] != 2 || a[6] != 3) return 4;
  puts("embed prefix suffix ok");
  return 0;
}
