// v01: a volatile global is stored and loaded exactly as written (PH2-FIX-VOLATILE).
// Before the fix GVN merged the two loads of g into one and the SSA passes could
// sink the store past the loads; every access must execute in program order.
// FEATURES: lang.type.qualifiers libc.stdio.printf
// MODE: run
#include <stdio.h>
volatile int g;
int main(void) {
  g = 10;
  int a = g;
  int b = g;
  printf("%d %d\n", a, b);
  return 0;
}
