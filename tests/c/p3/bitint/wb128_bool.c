// FEATURES: lang.type.bitint
// MODE: run
// ORACLE: clang
// _BitInt(128) in boolean contexts: !, &&, ||, if, while.
#include <stdio.h>
int main(void) {
  _BitInt(128) z = 0;
  _BitInt(128) nz = -1234567890123456789012345678wb;
  int r = 0;
  if (nz) r += 1;
  if (!z) r += 2;
  if (nz && 1) r += 4;
  if (z || nz) r += 8;
  while (z) { r += 16; break; }
  printf("%d %d %d\n", !nz, !z, r);
  return 0;
}
