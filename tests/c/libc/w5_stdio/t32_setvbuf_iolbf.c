// FEATURES: libc.stdio.setvbuf libc.stdio.fputs libc.stdio.fgets
#include <stdio.h>
int main(void) {
  FILE *w = fopen("t32.dat", "w");
  if (w == NULL) return 1;
  char mybuf[32];
  if (setvbuf(w, mybuf, _IOLBF, sizeof mybuf) != 0) return 2;
  if (fputs("ab\n", w) < 0) return 3;
  /* a line-buffered stream is flushed at the newline */
  FILE *in = fopen("t32.dat", "r");
  if (in == NULL) return 3;
  char buf[8] = {0};
  if (fgets(buf, 16, in) != buf) return 4;
  if (buf[0] != 'a' || buf[1] != 'b' || buf[2] != '\n') return 5;
  if (fclose(in) != 0) return 6;
  if (fclose(w) != 0) return 7;
  return 0;
}
