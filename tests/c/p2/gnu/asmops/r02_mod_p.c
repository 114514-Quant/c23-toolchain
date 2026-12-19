// FEATURES: lang.gnu.asm-extended
// MODE: run
#include <stdio.h>
static int gvar = 7;
static int get7(void) { return 7; }
int main(void) {
  /* %p / %P print a symbol or constant bare, with no '$' and no PIC suffix */
  int *p = 0;
  __asm__ ("leaq %p1(%%rip), %0" : "=r"(p) : "i"(&gvar));
  int ok1 = (p == &gvar);
  int val = 0;
  __asm__ ("movl %p1(%%rip), %0" : "=r"(val) : "i"(&gvar));
  int ok2 = (val == 7);
  int ret = 0;
  __asm__ ("call %P1" : "=a"(ret) : "i"(get7) : "rcx", "rdx", "memory");
  int ok3 = (ret == 7);
  printf("%d %d %d\n", ok1, ok2, ok3);
  return 0;
}
