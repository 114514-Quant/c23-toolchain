// FEATURES: lang.debug.line-table lang.debug.subprogram
// CFLAGS: -g
#include <stdio.h>

/* Many simultaneously live values: at -O2 the register allocator keeps some of
   them in callee-saved registers (rbx, r12-r15), whose saves/restores carry
   .cfi_offset rules in the call frame information. */
int mix(int a, int b, int c, int d, int e, int f) {
  int u = a * 3 + c;
  int v = b - d + e;
  int w = f * 2 - a;
  int x = u + v * 2;
  int y = w - v + u;
  int z = x ^ y;
  return z + u - v + w;
}

int main(void) {
  printf("%d\n", mix(1, 2, 3, 4, 5, 6));
  return 0;
}
