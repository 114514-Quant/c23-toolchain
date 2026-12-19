// FEATURES: libc.stdio.fseek libc.stdio.ftell libc.stdio.fread libc.stdio.feof
#include <stdio.h>
int main(void) {
  /* positioning on an empty file */
  FILE *f = fopen("t42.dat", "wb");
  if (f == NULL) return 1;
  if (fclose(f) != 0) return 2;
  f = fopen("t42.dat", "rb");
  if (f == NULL) return 3;
  if (ftell(f) != 0) return 4;
  if (fseek(f, 0, SEEK_END) != 0) return 5;
  if (ftell(f) != 0) return 6;
  char buf[4];
  if (fread(buf, 1, 4, f) != 0) return 7;
  if (!feof(f)) return 8;
  if (fseek(f, 0, SEEK_SET) != 0) return 9;
  if (feof(f)) return 10;
  if (fclose(f) != 0) return 11;
  return 0;
}
