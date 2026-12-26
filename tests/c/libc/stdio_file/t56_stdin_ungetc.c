// FEATURES: libc.stdio.stdin libc.stdio.ungetc libc.stdio.getchar
// STDIN: stdin_data.txt
#include <stdio.h>
int main(void) {
  if (getchar() != 'h') return 1;
  if (getchar() != 'e') return 2;
  /* pushback works on stdin as well */
  if (ungetc('e', stdin) != 'e') return 3;
  if (getchar() != 'e') return 4;
  if (getchar() != 'l') return 5;
  if (ungetc('X', stdin) != 'X') return 6;
  if (getchar() != 'X') return 7;
  if (getchar() != 'l') return 8;
  return 0;
}
