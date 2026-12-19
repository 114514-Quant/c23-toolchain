// MODE: run
// FEATURES: lang.func.struct-arg lang.func.many-args
// A struct too large for registers travels on the stack in 8-byte chunks: every chunk
// of every call must carry the caller's current bytes (no cross-call staging reuse).
#include <stdio.h>
struct Big { long a[26]; };
static long sum(struct Big s, int k) {
  long t = 0;
  for (int i = 0; i < 26; i++) t += s.a[i] * (i + 1);
  return t + k;
}
int main(void) {
  struct Big b;
  for (int i = 0; i < 26; i++) b.a[i] = i;
  long r = 0;
  for (int k = 0; k < 3; k++) {
    for (int i = 0; i < 26; i++) b.a[i] += 1;
    r += sum(b, k);
  }
  printf("%ld\n", r);
  return 0;
}
