// FEATURES: libc.stdio.ungetc libc.stdio.fgetc
#include <stdio.h>
int main(void) {
  /* pushback is available before any read on a fresh stream */
  FILE *f = fopen("t20.dat", "wb");
  if (f == NULL) return 1;
  if (fwrite("abc", 1, 3, f) != 3) return 2;
  if (fclose(f) != 0) return 3;
  f = fopen("t20.dat", "rb");
  if (f == NULL) return 4;
  if (ungetc('z', f) != 'z') return 5;
  if (fgetc(f) != 'z') return 6;
  if (fgetc(f) != 'a') return 7;
  if (fclose(f) != 0) return 8;
  return 0;
}
