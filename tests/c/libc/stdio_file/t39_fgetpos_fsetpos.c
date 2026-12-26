// FEATURES: libc.stdio.fgetpos libc.stdio.fsetpos libc.stdio.ftell libc.stdio.fgetc
#include <stdio.h>
int main(void) {
  FILE *f = fopen("t39.dat", "wb");
  if (f == NULL) return 1;
  if (fwrite("0123456789", 1, 10, f) != 10) return 2;
  if (fclose(f) != 0) return 3;
  f = fopen("t39.dat", "rb");
  if (f == NULL) return 4;
  if (fgetc(f) != '0') return 5;
  if (fgetc(f) != '1') return 6;
  fpos_t pos;
  if (fgetpos(f, &pos) != 0) return 7;
  if (ftell(f) != 2) return 8;
  if (fgetc(f) != '2') return 9;
  if (fgetc(f) != '3') return 10;
  /* fsetpos restores the recorded position */
  if (fsetpos(f, &pos) != 0) return 11;
  if (ftell(f) != 2) return 12;
  if (fgetc(f) != '2') return 13;
  if (fclose(f) != 0) return 14;
  return 0;
}
