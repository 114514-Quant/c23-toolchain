// MODE: run
// FEATURES: lang.gnu.asm-constraints
// Multi-letter constraints ("rm", "rq", "ri") are single alternatives: the
// operand is resolved to the first letter that can hold it (gcc 13 accepts).
#include <stdio.h>
int main(void) {
  int x = 7, o = 0;
  __asm__ ("movl %1, %0" : "=rm"(o) : "r"(x));
  int y = 0;
  __asm__ ("addl $3, %0" : "+rq"(y) : "ri"(3));   /* "+": the template reads %0 */
  long l = 0, m = 11;
  __asm__ ("movq %1, %0" : "=r"(l) : "rm"(m));
  printf("%d %d %ld\n", o, y, l);
  return 0;
}
