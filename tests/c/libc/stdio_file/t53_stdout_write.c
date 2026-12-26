// FEATURES: libc.stdio.stdout libc.stdio.putchar libc.stdio.fputs libc.stdio.puts
#include <stdio.h>
int main(void) {
  if (putchar('H') != 'H') return 1;
  if (fputs("i\n", stdout) < 0) return 2;
  if (puts("there") < 0) return 3;
  if (fflush(stdout) != 0) return 4;
  return 0;
}
