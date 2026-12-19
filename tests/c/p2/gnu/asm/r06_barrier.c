// MODE: run
// FEATURES: lang.gnu.asm-extended
#include <stdio.h>
int gdata = 0, gflag = 0;
int main(void) {
  /* an empty volatile asm with a "memory" clobber is a compiler barrier */
  gdata = 41;
  __asm__ volatile ("" ::: "memory");
  gflag = gdata + 1;
  __asm__ volatile ("" ::: "memory");
  printf("%d\n", gflag);
  return 0;
}
