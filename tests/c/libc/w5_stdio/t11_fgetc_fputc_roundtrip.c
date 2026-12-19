// FEATURES: libc.stdio.fgetc libc.stdio.fputc libc.stdio.fflush
#include <stdio.h>
int main(void) {
  FILE *f = fopen("t11.dat", "w+b");
  if (f == NULL) return 1;
  for (int i = 0; i < 256; i++) {
    int r = fputc((unsigned char)i, f);
    if (r != (unsigned char)i) return 2;
  }
  if (fflush(f) != 0) return 3;
  if (fseek(f, 0, SEEK_SET) != 0) return 4;
  for (int i = 0; i < 256; i++)
    if (fgetc(f) != i) return 5;
  if (fgetc(f) != EOF) return 6;
  if (fclose(f) != 0) return 7;
  return 0;
}
