// FEATURES: lang.gnu.alt-keywords lang.gnu.asm-basic
// ORACLE: gcc
// the alias target is written as the assembly name of a labeled entity.
#include <stdio.h>
int foo(void) __asm__("al11_bar");
int foo(void) { return 42; }
int a(void) __attribute__((alias("al11_bar")));
int main(void) {
  printf("%d\n", a());
  return 0;
}
