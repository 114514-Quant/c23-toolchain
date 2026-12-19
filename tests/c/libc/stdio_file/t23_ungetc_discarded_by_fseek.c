// FEATURES: libc.stdio.ungetc libc.stdio.fseek libc.stdio.fgetc
#include <stdio.h>
int main(void) {
  /* a successful file positioning call discards any pushed-back characters */
  FILE *f = fopen("t23.dat", "wb");
  if (f == NULL) return 1;
  if (fwrite("abc", 1, 3, f) != 3) return 2;
  if (fclose(f) != 0) return 3;
  f = fopen("t23.dat", "rb");
  if (f == NULL) return 4;
  if (fgetc(f) != 'a') return 5;
  if (ungetc('x', f) != 'x') return 6;
  if (fseek(f, 0, SEEK_SET) != 0) return 7;
  if (fgetc(f) != 'a') return 8;
  if (fgetc(f) != 'b') return 9;
  if (fclose(f) != 0) return 10;
  return 0;
}
