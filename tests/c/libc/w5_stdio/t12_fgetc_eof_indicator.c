// FEATURES: libc.stdio.fgetc libc.stdio.feof
#include <stdio.h>
int main(void) {
  FILE *f = fopen("t12_empty.dat", "wb");
  if (f == NULL) return 1;
  fclose(f);
  f = fopen("t12_empty.dat", "r");
  if (f == NULL) return 2;
  /* empty file: first read hits EOF and sets the indicator (7.31.7.9) */
  if (fgetc(f) != EOF) return 3;
  if (!feof(f)) return 4;
  /* the indicator stays set; a repeated read still returns EOF */
  if (fgetc(f) != EOF) return 5;
  if (!feof(f)) return 6;
  if (fclose(f) != 0) return 7;
  return 0;
}
