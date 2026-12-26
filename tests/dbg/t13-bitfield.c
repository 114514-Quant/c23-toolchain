/* L3-DBG2-CG: bit-fields carry DW_AT_data_bit_offset / DW_AT_bit_size
   following the gcc x86_64 little-endian layout (LSB-first inside the
   storage unit, data_bit_offset = 8*byte + bit). */
#include <stdio.h>
struct bf { int a:3; unsigned int b:5; int c; long long d:33; };
int main(void) {
  struct bf x;
  x.a = 1; x.b = 7; x.c = 42; x.d = 1000000000LL;
  x.a = -2; x.b++; x.d /= 2;
  printf("%d %u %d %lld\n", x.a, x.b, x.c, x.d);
  return 0;
}
/* EXPECT: -2 8 42 500000000 */
