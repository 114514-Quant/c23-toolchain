// FEATURES: libc.stdio.fflush libc.stdio.fputs libc.stdio.fopen libc.stdio.fgets libc.stdio.fclose
#include <stdio.h>
int main(void) {
  FILE *w = fopen("t30.dat", "w");
  if (w == NULL) return 1;
  if (fputs("flushed", w) < 0) return 2;
  /* data must be visible to a separate handle after fflush (7.31.5.6) */
  if (fflush(w) != 0) return 3;
  FILE *r = fopen("t30.dat", "r");
  if (r == NULL) return 3;
  char buf[16];
  if (fgets(buf, 16, r) != buf) return 4;
  for (int i = 0; i < 7; i++)
    if (buf[i] != "flushed"[i]) return 5;
  if (fclose(r) != 0) return 6;
  if (fclose(w) != 0) return 7;
  return 0;
}
