// FEATURES: lang.gnu.alt-keywords lang.gnu.asm-basic
// MODE: run
// CFLAGS: -std=gnu2x
#include <stdio.h>
int main(void) {
  int out;
  __asm__ ("movl $1, %0" : "=r"(out));
  asm ("movl $2, %0" : "+r"(out));
  __asm ("addl $3, %0" : "+r"(out));
  printf("%d\n", out);
  return 0;
}
