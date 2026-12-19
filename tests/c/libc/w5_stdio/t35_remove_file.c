// FEATURES: libc.stdio.remove libc.stdio.fopen
#include <stdio.h>
int main(void) {
  FILE *f = fopen("t35.dat", "w");
  if (f == NULL) return 1;
  if (fclose(f) != 0) return 2;
  /* 7.21.4.1: remove returns 0 on success */
  if (remove("t35.dat") != 0) return 3;
  f = fopen("t35.dat", "r");
  if (f != NULL) { fclose(f); return 4; }
  /* removing a nonexistent file fails */
  if (remove("t35_no_such.dat") == 0) return 5;
  return 0;
}
