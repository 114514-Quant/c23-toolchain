// MODE: run
// FEATURES: lang.decl.vla lang.expr.sizeof-vla lang.expr.arith
// VLAs with odd, unrounded sizes: each alloca must still be 16-byte aligned and the
// objects must not overlap, including a char VLA next to a long VLA.
#include <stdio.h>
static long mix(long seed) {
  char c[seed + 1];
  long l[seed * 2];
  for (long i = 0; i < seed + 1; i++) c[i] = (char)(i + 1);
  for (long i = 0; i < seed * 2; i++) l[i] = i * 3 + seed;
  c[0] += 10;
  l[0] += 100;
  return (long)c[0] + l[0] + (long)(sizeof c) + (long)(sizeof l);
}
int main(void) {
  long a = mix(3);
  long b = mix(7);
  printf("%ld %ld\n", a, b);
  return 0;
}
