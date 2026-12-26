// FEATURES: libc.stdio.putchar libc.stdio.fputc
#include <stdio.h>
int main(void) {
  /* 7.31.7.8/9: putchar returns the char written as unsigned char */
  if (putchar('A') != 'A') return 1;
  if (putchar('\n') != '\n') return 2;
  return 0;
}
