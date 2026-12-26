// FEATURES: libc.stdio.ftell libc.stdio.fwrite libc.stdio.fgetc
#include <stdio.h>
int main(void) {
  /* on a binary stream, ftell reports the number of bytes written so far */
  FILE *f = fopen("t38.dat", "wb");
  if (f == NULL) return 1;
  if (ftell(f) != 0) return 2;
  if (fwrite("01234", 1, 5, f) != 5) return 3;
  if (ftell(f) != 5) return 4;
  if (fputc('5', f) != '5') return 5;
  if (ftell(f) != 6) return 6;
  if (fwrite("789", 1, 3, f) != 3) return 7;
  if (ftell(f) != 9) return 8;
  if (fclose(f) != 0) return 9;
  f = fopen("t38.dat", "rb");
  if (f == NULL) return 10;
  if (fgetc(f) != '0') return 11;
  if (ftell(f) != 1) return 12;
  if (fclose(f) != 0) return 13;
  return 0;
}
