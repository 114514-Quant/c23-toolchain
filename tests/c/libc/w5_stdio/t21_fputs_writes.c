// FEATURES: libc.stdio.fputs libc.stdio.fopen libc.stdio.fgetc libc.stdio.fclose
#include <stdio.h>
int main(void) {
  FILE *f = fopen("t21.dat", "w");
  if (f == NULL) return 1;
  /* 7.31.7.3: fputs returns a nonnegative value on success */
  if (fputs("hello", f) < 0) return 2;
  if (fputs("", f) < 0) return 3;
  if (fclose(f) != 0) return 4;
  f = fopen("t21.dat", "r");
  if (f == NULL) return 5;
  if (fgetc(f) != 'h') return 6;
  if (fgetc(f) != 'e') return 7;
  if (fclose(f) != 0) return 8;
  return 0;
}
