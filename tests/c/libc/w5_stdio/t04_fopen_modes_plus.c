// FEATURES: libc.stdio.fopen libc.stdio.fputc libc.stdio.fgetc libc.stdio.fclose
#include <stdio.h>
int main(void) {
  /* "r+" does not create (7.31.5.3) */
  if (fopen("t04_missing.dat", "r+") != NULL) return 1;
  /* "w+" creates and allows both directions */
  FILE *f = fopen("t04.dat", "w+");
  if (f == NULL) return 2;
  if (fputc('x', f) == EOF) return 3;
  if (fclose(f) != 0) return 4;
  f = fopen("t04.dat", "r+");
  if (f == NULL) return 5;
  if (fgetc(f) != 'x') return 6;
  if (fclose(f) != 0) return 7;
  /* (other mode strings: undefined behavior, 7.23.5.3p3 — not tested) */
  return 0;
}
