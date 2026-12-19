// FEATURES: libc.stdio.remove libc.stdio.fopen
#include <stdio.h>
int main(void) {
  FILE *f = fopen("t48.dat", "wb");
  if (f == NULL) return 1;
  if (fclose(f) != 0) return 2;
  /* removing an existing file succeeds; the name is gone afterwards */
  if (remove("t48.dat") != 0) return 3;
  if (fopen("t48.dat", "rb") != NULL) return 4;
  /* removing a nonexistent file fails */
  if (remove("t48.dat") == 0) return 5;
  return 0;
}
