// MODE: run
// FEATURES: lang.decl.vla lang.expr.sizeof-vla lang.stmt.for
// VLAs in nested scopes: each inner VLA is allocated per iteration and released at
// scope exit, while the outer VLA's size and contents stay intact across the loop.
#include <stdio.h>
static long sq(long x) { return x * x; }
int main(void) {
  int n = 5;
  int outer[n];
  for (int i = 0; i < n; i++) outer[i] = i + 1;
  long outerBytes = sizeof outer;
  long innerBytesSum = 0;
  for (int k = 1; k <= 3; k++) {
    int inner[k * 2];
    innerBytesSum += sizeof inner;
    for (int j = 0; j < k * 2; j++) inner[j] = sq(j + k);
    outer[0] += inner[0];
  }
  printf("%ld %ld %ld %ld\n", outerBytes, innerBytesSum, (long)outer[0], (long)outer[4]);
  return 0;
}
