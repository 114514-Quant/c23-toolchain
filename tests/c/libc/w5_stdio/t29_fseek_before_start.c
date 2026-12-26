// FEATURES: libc.stdio.fseek
#include <stdio.h>
int main(void) {
  FILE *f = fopen("t29.dat", "wb");
  if (f == NULL) return 1;
  if (fwrite("abc", 1, 3, f) != 3) return 2;
  if (fclose(f) != 0) return 3;
  f = fopen("t29.dat", "rb");
  if (f == NULL) return 3;
  /* seeking before the beginning fails */
  if (fseek(f, -1, SEEK_SET) == 0) return 4;
  if (fseek(f, -100, SEEK_CUR) == 0) return 5;
  if (fclose(f) != 0) return 6;
  return 0;
}
