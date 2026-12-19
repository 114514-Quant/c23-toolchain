// FEATURES: libc.stdio.feof libc.stdio.ferror libc.stdio.fopen
#include <stdio.h>
int main(void) {
  /* a freshly opened stream has neither indicator set */
  FILE *f = fopen("t43.dat", "wb");
  if (f == NULL) return 1;
  if (fwrite("ab", 1, 2, f) != 2) return 2;
  if (fclose(f) != 0) return 3;
  f = fopen("t43.dat", "rb");
  if (f == NULL) return 4;
  if (feof(f)) return 5;
  if (ferror(f)) return 6;
  if (fgetc(f) != 'a') return 7;
  if (feof(f)) return 8;
  if (ferror(f)) return 9;
  if (fclose(f) != 0) return 10;
  return 0;
}
