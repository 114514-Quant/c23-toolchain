// FEATURES: lang.gnu.builtins
// __builtin_memset maps to the library memset
#include <stdio.h>
int main(void) {
  char buf[7] = "hello!";
  __builtin_memset(buf, '*', 3);
  printf("%s\n", buf);
  unsigned char u[4];
  __builtin_memset(u, 0, sizeof u);
  printf("%u%u%u%u\n", u[0], u[1], u[2], u[3]);
  return 0;
}
