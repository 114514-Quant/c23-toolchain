// FEATURES: lang.gnu.asm-extended
// MODE: run
#include <stdio.h>
int main(void) {
  /* %= expands to a number unique to this asm instance, so each loop below
     is self-consistent (label and jump use the same expansion) while the
     two instances cannot collide; the actual numbering is unspecified, so
     the test only asserts the loops terminate (v, w reach 0). */
  int v = 2;
  __asm__ volatile ("L%=l:\n\tdecl %0\n\tjnz L%=l" : "+r"(v));
  int w = 5;
  __asm__ volatile ("L%=l:\n\tdecl %0\n\tjnz L%=l" : "+r"(w));
  /* numeric local labels 1: / 1b are file-global: fine here because this
     asm is the only user of "1" in the translation unit */
  int u = 3;
  __asm__ volatile ("1:\n\tdecl %0\n\tjnz 1b" : "+r"(u));
  printf("%d %d %d\n", v, w, u);
  return 0;
}
