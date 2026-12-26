// FEATURES: libc.stdio.fopen libc.stdio.fclose
#include <stdio.h>
int main(void) {
  FILE *f = fopen("t01.dat", "wb");
  if (f == NULL) return 1;
  if (fclose(f) != 0) return 2;
  /* the file must now exist and open for reading */
  f = fopen("t01.dat", "rb");
  if (f == NULL) return 3;
  if (fclose(f) != 0) return 4;
  return 0;
}
