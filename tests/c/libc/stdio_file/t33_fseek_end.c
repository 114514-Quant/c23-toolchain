// FEATURES: libc.stdio.fseek libc.stdio.ftell libc.stdio.fgetc
#include <stdio.h>
int main(void) {
  FILE *f = fopen("t33.dat", "wb");
  if (f == NULL) return 1;
  if (fwrite("0123456789", 1, 10, f) != 10) return 2;
  if (fclose(f) != 0) return 3;
  f = fopen("t33.dat", "rb");
  if (f == NULL) return 4;
  if (fseek(f, 0, SEEK_END) != 0) return 5;
  if (ftell(f) != 10) return 6;
  if (fgetc(f) != EOF) return 7;
  if (fseek(f, -5, SEEK_END) != 0) return 8;
  if (ftell(f) != 5) return 9;
  if (fgetc(f) != '5') return 10;
  if (fclose(f) != 0) return 11;
  return 0;
}
