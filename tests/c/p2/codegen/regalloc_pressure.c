// MODE: run
// FEATURES: lang.expr.arith lang.func.definition
// Many simultaneously-live values across a call: the allocator must keep every live
// range intact (spilling as needed) instead of reusing a register still in use.
#include <stdio.h>
static long mix(long x) { return x * 1103515245L + 12345L; }
int main(void) {
  long v0 = 1, v1 = 2, v2 = 3, v3 = 5, v4 = 7, v5 = 11, v6 = 13, v7 = 17, v8 = 19, v9 = 23;
  long r = mix(v0 + v1 + v2 + v3 + v4 + v5 + v6 + v7 + v8 + v9);
  long s = v0 * v1 + v2 * v3 + v4 * v5 + v6 * v7 + v8 * v9;
  long t = v9 - v8 + v7 - v6 + v5 - v4 + v3 - v2 + v1 - v0;
  printf("%ld %ld %ld\n", r, s, t);
  return 0;
}
