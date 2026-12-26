// FEATURES: lang.gnu.alt-keywords
// ORACLE: gcc
// a function pointer initialized with the address of a renamed libc function:
// the address constant must use the asm symbol or the link fails.
#include <stdio.h>
int myputs(const char *s) __asm__("puts");
int (*fp)(const char *) = myputs;
int main(void) {
  fp("al06 ok");
  return 0;
}
