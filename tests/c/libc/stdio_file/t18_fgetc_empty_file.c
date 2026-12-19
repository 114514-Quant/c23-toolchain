// FEATURES: libc.stdio.fgetc libc.stdio.feof
#include <stdio.h>
int main(void) {
  FILE *f = fopen("t18.dat", "wb");
  if (f == NULL) return 1;
  if (fclose(f) != 0) return 2;
  f = fopen("t18.dat", "rb");
  if (f == NULL) return 3;
  if (fgetc(f) != EOF) return 4;
  if (!feof(f)) return 5;
  /* repeated reads at end-of-file keep returning EOF */
  if (fgetc(f) != EOF) return 6;
  if (!feof(f)) return 7;
  if (fclose(f) != 0) return 8;
  return 0;
}
