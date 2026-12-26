// FEATURES: libc.stdio.ungetc libc.stdio.fgetc
#include <stdio.h>
int main(void) {
  FILE *f = fopen("t14.dat", "wb");
  if (f == NULL) return 1;
  if (fwrite("xy", 1, 2, f) != 2) return 2;
  if (fclose(f) != 0) return 3;
  f = fopen("t14.dat", "rb");
  if (f == NULL) return 4;
  /* 7.31.7.11p2: pushed-back chars are returned in reverse order of pushing */
  if (fgetc(f) != 'x') return 5;
  if (ungetc('1', f) != '1') return 6;
  if (ungetc('2', f) != '2') return 7;
  if (fgetc(f) != '2') return 8;
  if (fgetc(f) != '1') return 9;
  if (fgetc(f) != 'y') return 10;
  return 0;
}
