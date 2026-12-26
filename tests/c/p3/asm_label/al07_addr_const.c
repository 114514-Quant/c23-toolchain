#include <stdio.h>
// FEATURES: lang.gnu.alt-keywords lang.gnu.asm-basic
// ORACLE: gcc
// a static table of function pointers holds the renamed symbol of a static
// function; the C address and the asm symbol must be the same object.
static int one(void) __asm__("al07_one");
static int one(void) { return 1; }
static int (*tab[1])(void) = { one };
int main(void) {
  void *p = (void *)tab[0];
  void *q;
  __asm__ ("leaq al07_one(%%rip), %0" : "=r"(q));
  printf("%s\n", p == q ? "same" : "diff");
  return 0;
}
