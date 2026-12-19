// FEATURES: lang.gnu.asm-constraints
// MODE: run
#include <stdio.h>
static int gcount = 5;
static int table[4] = {10, 20, 30, 40};
static int get42(void) { return 42; }
int main(void) {
  /* "i" accepts link-time address constants: &global, &array[const], functions */
  int *p1 = 0, *p2 = 0;
  __asm__ ("leaq %p1(%%rip), %0" : "=r"(p1) : "i"(&gcount));
  __asm__ ("leaq %p1(%%rip), %0" : "=r"(p2) : "i"(&table[2]));
  int ok1 = (p1 == &gcount);
  int ok2 = (p2 == &table[2]);
  int ok3 = (*p2 == 30);
  int v42 = 0;
  __asm__ ("call %P1" : "=a"(v42) : "i"(get42) : "rcx", "rdx", "memory");
  int ok4 = (v42 == 42);
  printf("%d %d %d %d\n", ok1, ok2, ok3, ok4);
  return 0;
}
