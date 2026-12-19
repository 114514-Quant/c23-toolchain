// FEATURES: libc.stdio.fopen libc.stdio.fputc libc.stdio.fgetc libc.stdio.ftell libc.stdio.fclose
#include <stdio.h>
int main(void) {
  FILE *f = fopen("t02.dat", "w");
  if (f == NULL) return 1;
  if (fputc('a', f) == EOF) return 2;
  if (fclose(f) != 0) return 3;
  /* reopening with "w" truncates to zero length (7.31.5.3: discard contents) */
  f = fopen("t02.dat", "w");
  if (f == NULL) return 4;
  if (ftell(f) != 0) return 4;
  if (fclose(f) != 0) return 5;
  f = fopen("t02.dat", "r");
  if (f == NULL) return 6;
  if (fgetc(f) != EOF) return 7;
  if (fclose(f) != 0) return 8;
  return 0;
}
