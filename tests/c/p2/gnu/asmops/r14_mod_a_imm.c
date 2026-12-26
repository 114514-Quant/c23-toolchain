// FEATURES: lang.gnu.asm-extended
// MODE: run
// %a on a plain integer constant prints the bare constant (gcc 13:
// "i"(16) renders as 16); the template prefixes $ to make it an
// immediate load that can actually run.
#include <stdio.h>
int main(void) {
  int x = 0;
  __asm__ ("movl $%" "a1, %0" : "=r"(x) : "i"(16));
  printf("%d\n", x);
  return 0;
}
