/* C23 7.21.6.1: printf stdout output and return value */
// FEATURES: libc.stdio.snprintf
// MODE: run
// EXIT: 0
// ORACLE: any
#include <stdio.h>
int main(void) {
  int r;
  r = printf("Hello %s %d\n", "World", 42);
  if (r != 15)
    return 1;
  r = printf("%c=%d, %c=%d\n", 'a', 97, 'A', 65);
  if (r != 11)
    return 2;
  r = printf("");
  if (r != 0)
    return 3;
  r = printf("%s\n", "");
  if (r != 1)
    return 4;
  return 0;
}
