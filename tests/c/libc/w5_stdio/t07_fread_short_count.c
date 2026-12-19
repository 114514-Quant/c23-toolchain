// FEATURES: libc.stdio.fread libc.stdio.fclose
#include <stdio.h>
int main(void) {
  FILE *f = fopen("t07_src.dat", "wb");
  if (f == NULL) return 1;
  if (fwrite("abcdefghij", 1, 10, f) != 10) return 2;
  if (fclose(f) != 0) return 3;
  f = fopen("t07_src.dat", "rb");
  if (f == NULL) return 4;
  char buf[16];
  /* 7.31.5.4.2: partial element at EOF is consumed but not counted */
  if (fread(buf, 4, 3, f) != 2) return 5;
  if (fread(buf, 4, 3, f) != 0) return 6;
  if (fclose(f) != 0) return 7;
  return 0;
}
