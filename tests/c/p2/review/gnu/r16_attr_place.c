// r16: __attribute__ placement — leading declaration position, trailing declarator
// position, and on a local declaration are all accepted; the program's behaviour is
// unchanged by the attributes.
// FEATURES: lang.gnu.attribute
#include <stdio.h>

__attribute__((noinline)) static int f(void) { return 1; }
static int g(void) __attribute__((noinline));
static int g(void) { return 2; }
__attribute__((unused)) static int h(void) { return 3; }

int main(void) {
  __attribute__((unused)) int local = f() + g();
  printf("%d %d\n", f() + g(), (int)(h() == 3));
  return 0;
}
