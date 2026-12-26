// FEATURES: lang.gnu.alt-keywords
// ORACLE: gcc
// a libc function renamed through an asm label is still linked and called.
#include <stdio.h>
int myprintf(const char *fmt, ...) __asm__("printf");
int main(void) {
  myprintf("al01 ok\n");
  return 0;
}
