// FEATURES: libc.stdio.stdin libc.stdio.getchar libc.stdio.feof
// STDIN: stdin_data.txt
#include <stdio.h>
int main(void) {
  /* getchar reads the standard input stream byte by byte */
  if (getchar() != 'h') return 1;
  if (getchar() != 'e') return 2;
  if (getchar() != 'l') return 3;
  if (getchar() != 'l') return 4;
  if (getchar() != 'o') return 5;
  if (getchar() != '\n') return 6;
  if (getchar() != 'w') return 7;
  int count = 0;
  for (;;) {
    int c = getchar();
    if (c == EOF) break;
    count++;
  }
  /* stdin_data.txt holds "hello\nworld\n": 5 more bytes after 'w' */
  if (count != 5) return 8;
  if (!feof(stdin)) return 9;
  if (ferror(stdin)) return 10;
  return 0;
}
