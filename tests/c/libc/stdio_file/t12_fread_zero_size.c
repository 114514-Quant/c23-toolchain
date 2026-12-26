// FEATURES: libc.stdio.fread libc.stdio.fwrite libc.stdio.ferror
#include <stdio.h>
int main(void) {
  FILE *f = fopen("t12.dat", "wb");
  if (f == NULL) return 1;
  char buf[4] = {0, 0, 0, 0};
  /* zero size or zero count: no data, no error, return value zero */
  if (fread(buf, 0, 5, f) != 0) return 2;
  if (fwrite(buf, 5, 0, f) != 0) return 3;
  if (ferror(f)) return 4;
  if (fclose(f) != 0) return 5;
  return 0;
}
