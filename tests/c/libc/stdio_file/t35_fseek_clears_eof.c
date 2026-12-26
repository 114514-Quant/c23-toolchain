// FEATURES: libc.stdio.fseek libc.stdio.feof libc.stdio.fgetc
#include <stdio.h>
int main(void) {
  FILE *f = fopen("t35.dat", "wb");
  if (f == NULL) return 1;
  if (fwrite("abc", 1, 3, f) != 3) return 2;
  if (fclose(f) != 0) return 3;
  f = fopen("t35.dat", "rb");
  if (f == NULL) return 4;
  if (fgetc(f) != 'a') return 5;
  if (fgetc(f) != 'b') return 6;
  if (fgetc(f) != 'c') return 7;
  if (fgetc(f) != EOF) return 8;
  if (!feof(f)) return 9;
  /* fseek clears the end-of-file indicator */
  if (fseek(f, 0, SEEK_SET) != 0) return 10;
  if (feof(f)) return 11;
  if (fgetc(f) != 'a') return 12;
  if (fclose(f) != 0) return 13;
  return 0;
}
