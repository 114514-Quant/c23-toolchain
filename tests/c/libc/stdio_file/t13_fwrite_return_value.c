// FEATURES: libc.stdio.fwrite
#include <stdio.h>
int main(void) {
  FILE *f = fopen("t13.dat", "wb");
  if (f == NULL) return 1;
  /* fwrite returns the number of complete elements written */
  if (fwrite("abcdef", 2, 3, f) != 3) return 2;
  if (fwrite("gh", 1, 2, f) != 2) return 3;
  if (fwrite("ijk", 3, 1, f) != 1) return 4;
  if (fclose(f) != 0) return 5;
  return 0;
}
