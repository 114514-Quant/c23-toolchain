// FEATURES: lang.gnu.asm-constraints
// MODE: run
#include <stdio.h>
int main(void) {
  /* a string literal decays to a link-time address constant under "i" */
  const char *t = 0;
  __asm__ ("leaq %p1(%%rip), %0" : "=r"(t) : "i"("hi"));
  int ok = (t[0] == 'h' && t[1] == 'i');
  printf("%d\n", ok);
  return 0;
}
