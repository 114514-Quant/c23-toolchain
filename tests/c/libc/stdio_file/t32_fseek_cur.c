// FEATURES: libc.stdio.fseek libc.stdio.ftell libc.stdio.fgetc
#include <stdio.h>
int main(void) {
  FILE *f = fopen("t32.dat", "wb");
  if (f == NULL) return 1;
  if (fwrite("0123456789", 1, 10, f) != 10) return 2;
  if (fclose(f) != 0) return 3;
  f = fopen("t32.dat", "rb");
  if (f == NULL) return 4;
  if (fgetc(f) != '0') return 5;
  if (fgetc(f) != '1') return 6;
  /* SEEK_CUR moves relative to the current position, forward and back */
  if (fseek(f, 5, SEEK_CUR) != 0) return 7;
  if (ftell(f) != 7) return 8;
  if (fgetc(f) != '7') return 9;
  if (fseek(f, -3, SEEK_CUR) != 0) return 10;
  if (ftell(f) != 5) return 11;
  if (fgetc(f) != '5') return 12;
  if (fclose(f) != 0) return 13;
  return 0;
}
