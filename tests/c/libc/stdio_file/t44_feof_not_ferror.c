// FEATURES: libc.stdio.ferror libc.stdio.feof libc.stdio.fgetc
#include <stdio.h>
int main(void) {
  /* reaching end-of-file sets feof, not ferror */
  FILE *f = fopen("t44.dat", "wb");
  if (f == NULL) return 1;
  if (fwrite("ab", 1, 2, f) != 2) return 2;
  if (fclose(f) != 0) return 3;
  f = fopen("t44.dat", "rb");
  if (f == NULL) return 4;
  if (fgetc(f) != 'a') return 5;
  if (fgetc(f) != 'b') return 6;
  if (fgetc(f) != EOF) return 7;
  if (!feof(f)) return 8;
  if (ferror(f)) return 9;
  if (fclose(f) != 0) return 10;
  return 0;
}
