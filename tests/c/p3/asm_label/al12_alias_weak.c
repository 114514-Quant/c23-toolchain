// FEATURES: lang.gnu.alt-keywords lang.gnu.asm-basic
// ORACLE: gcc
// a weak alias may also target an assembly name.
#include <stdio.h>
int foo(void) __asm__("al12_bar");
int foo(void) { return 7; }
extern int a(void) __attribute__((weak, alias("al12_bar")));
int main(void) {
  printf("%d\n", a());
  return 0;
}
