// FEATURES: libc.stdio.puts
#include <stdio.h>
int main(void) {
  /* data buffered on stdout must be flushed at exit */
  if (puts("bye") < 0) return 1;
  return 0;
}
