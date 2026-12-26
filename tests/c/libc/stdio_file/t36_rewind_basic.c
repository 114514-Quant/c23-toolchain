// FEATURES: libc.stdio.rewind libc.stdio.ftell libc.stdio.fgetc
#include <stdio.h>
int main(void) {
  FILE *f = fopen("t36.dat", "wb");
  if (f == NULL) return 1;
  if (fwrite("abcdef", 1, 6, f) != 6) return 2;
  if (fclose(f) != 0) return 3;
  f = fopen("t36.dat", "rb");
  if (f == NULL) return 4;
  if (fgetc(f) != 'a') return 5;
  if (fgetc(f) != 'b') return 6;
  if (fgetc(f) != 'c') return 7;
  rewind(f);
  if (ftell(f) != 0) return 8;
  if (fgetc(f) != 'a') return 9;
  if (fclose(f) != 0) return 10;
  return 0;
}
