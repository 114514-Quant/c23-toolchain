// FEATURES: libc.stdio.fputs libc.stdio.ftell
#include <stdio.h>
int main(void) {
  FILE *f = fopen("t29.dat", "wb");
  if (f == NULL) return 1;
  if (ftell(f) != 0) return 2;
  if (fputs("", f) < 0) return 3;
  if (ftell(f) != 0) return 4;
  if (fputs("x", f) < 0) return 5;
  if (ftell(f) != 1) return 6;
  if (fclose(f) != 0) return 7;
  return 0;
}
