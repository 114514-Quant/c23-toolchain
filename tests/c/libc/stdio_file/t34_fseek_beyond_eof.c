// FEATURES: libc.stdio.fseek libc.stdio.ftell libc.stdio.fgetc libc.stdio.feof
#include <stdio.h>
int main(void) {
  FILE *f = fopen("t34.dat", "wb");
  if (f == NULL) return 1;
  if (fwrite("0123456789", 1, 10, f) != 10) return 2;
  if (fclose(f) != 0) return 3;
  f = fopen("t34.dat", "rb");
  if (f == NULL) return 4;
  /* seeking beyond the end is allowed; reads there hit end-of-file */
  if (fseek(f, 1000, SEEK_SET) != 0) return 5;
  if (ftell(f) != 1000) return 6;
  if (fgetc(f) != EOF) return 7;
  if (!feof(f)) return 8;
  if (fclose(f) != 0) return 9;
  return 0;
}
