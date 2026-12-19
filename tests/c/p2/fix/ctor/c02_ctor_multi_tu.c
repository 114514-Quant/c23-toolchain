// c02: constructors from every translation unit run before main, in link
// order of the input objects (PH2 fix: multi-TU .init_array collection).
// FEATURES: lang.decl.linkage-multi-tu lang.gnu.attr-ctor libc.stdio.printf
// FILES: aux/mt_a.c aux/mt_b.c
// MODE: run
#include <stdio.h>
extern int a_val, b_val;
int main(void) {
  printf("main %d %d\n", a_val, b_val);
  return 0;
}
