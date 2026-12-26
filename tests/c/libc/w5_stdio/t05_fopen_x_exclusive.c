// FEATURES: libc.stdio.fopen
#include <stdio.h>
int main(void) {
  /* C11/C23 "x": exclusive create, fails when the file exists (7.31.5.3p6) */
  FILE *f = fopen("t05.dat", "wx");
  if (f == NULL) return 1;
  if (fclose(f) != 0) return 2;
  if (fopen("t05.dat", "wx") != NULL) return 3;
  if (fopen("t05.dat", "wbx") != NULL) return 4;
  return 0;
}
