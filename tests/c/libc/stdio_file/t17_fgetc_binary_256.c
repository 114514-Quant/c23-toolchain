// FEATURES: libc.stdio.fputc libc.stdio.fgetc
#include <stdio.h>
int main(void) {
  /* every byte value 0..255 must survive a write/read roundtrip */
  FILE *f = fopen("t17.dat", "wb");
  if (f == NULL) return 1;
  for (int i = 0; i < 256; i++)
    if (fputc(i, f) != i) return 2;
  if (fclose(f) != 0) return 3;
  f = fopen("t17.dat", "rb");
  if (f == NULL) return 4;
  for (int i = 0; i < 256; i++) {
    int c = fgetc(f);
    if (c != i) return 5;
  }
  if (fgetc(f) != EOF) return 6;
  if (fclose(f) != 0) return 7;
  return 0;
}
