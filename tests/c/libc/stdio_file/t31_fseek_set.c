// FEATURES: libc.stdio.fseek libc.stdio.ftell libc.stdio.fgetc
#include <stdio.h>
int main(void) {
  FILE *f = fopen("t31.dat", "wb");
  if (f == NULL) return 1;
  for (int i = 0; i < 100; i++)
    if (fputc('A' + i % 26, f) == EOF) return 2;
  if (fclose(f) != 0) return 3;
  f = fopen("t31.dat", "rb");
  if (f == NULL) return 4;
  if (fseek(f, 40, SEEK_SET) != 0) return 5;
  if (ftell(f) != 40) return 6;
  if (fgetc(f) != 'A' + 40 % 26) return 7;
  if (fseek(f, 0, SEEK_SET) != 0) return 8;
  if (ftell(f) != 0) return 9;
  if (fgetc(f) != 'A') return 10;
  if (fclose(f) != 0) return 11;
  return 0;
}
