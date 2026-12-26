// FEATURES: libc.stdio.ungetc
#include <stdio.h>
int main(void) {
  FILE *f = fopen("t16.dat", "wb");
  if (f == NULL) return 1;
  if (fwrite("abc", 1, 3, f) != 3) return 2;
  if (fclose(f) != 0) return 3;
  /* ungetc(EOF) fails (7.31.7.11) */
  f = fopen("t16.dat", "rb");
  if (f == NULL) return 4;
  if (ungetc(EOF, f) != EOF) return 5;
  if (fclose(f) != 0) return 6;
  return 0;
}
