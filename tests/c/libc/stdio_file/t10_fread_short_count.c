// FEATURES: libc.stdio.fread libc.stdio.fgetc libc.stdio.feof
#include <stdio.h>
int main(void) {
  /* 10-byte file; fread of 3-byte elements reads 3 complete elements */
  FILE *f = fopen("t10.dat", "wb");
  if (f == NULL) return 1;
  if (fwrite("0123456789", 1, 10, f) != 10) return 2;
  if (fclose(f) != 0) return 3;
  f = fopen("t10.dat", "rb");
  if (f == NULL) return 4;
  char buf[30];
  if (fread(buf, 3, 10, f) != 3) return 5;
  if (buf[0] != '0' || buf[3] != '3' || buf[6] != '6') return 6;
  /* the partial 4th element is consumed (value indeterminate): stream at EOF */
  if (fgetc(f) != EOF) return 7;
  if (!feof(f)) return 8;
  if (fclose(f) != 0) return 9;
  return 0;
}
