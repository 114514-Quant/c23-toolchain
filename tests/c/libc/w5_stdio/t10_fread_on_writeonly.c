// FEATURES: libc.stdio.fread libc.stdio.ferror
#include <stdio.h>
int main(void) {
  char rb;
  FILE *f = fopen("t10.dat", "w");
  if (f == NULL) return 1;
  if (fread(&rb, 1, 1, f) != 0) return 2;
  if (!ferror(f)) return 3;
  if (fclose(f) != 0) return 4;
  return 0;
}
