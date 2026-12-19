// FEATURES: libc.stdio.fflush libc.stdio.fputs libc.stdio.fread
#include <stdio.h>
int main(void) {
  FILE *a = fopen("t33a.dat", "w");
  FILE *b = fopen("t33b.dat", "w");
  if (a == NULL || b == NULL) return 1;
  if (fputs("AAA", a) < 0) return 2;
  if (fputs("BBB", b) < 0) return 3;
  /* fflush(NULL) flushes all output streams (7.21.5.6p3) */
  if (fflush(NULL) != 0) return 4;
  FILE *ra = fopen("t33a.dat", "r");
  FILE *rb = fopen("t33b.dat", "r");
  if (ra == NULL || rb == NULL) return 4;
  char buf[4] = {0};
  if (fread(buf, 1, 3, ra) != 3) return 5;
  if (buf[0] != 'A' || buf[2] != 'A') return 6;
  if (fread(buf, 1, 3, rb) != 3) return 7;
  if (buf[0] != 'B' || buf[2] != 'B') return 8;
  if (fclose(ra) != 0) return 9;
  if (fclose(rb) != 0) return 10;
  if (fclose(a) != 0) return 10;
  if (fclose(b) != 0) return 11;
  return 0;
}
