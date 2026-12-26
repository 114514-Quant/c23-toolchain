// FEATURES: libc.stdio.puts
#include <stdio.h>
int main(void) {
  /* 7.31.7.4: puts writes the string and appends a newline */
  if (puts("hi") < 0) return 1;
  return 0;
}
