// FEATURES: libc.stdio.ungetc libc.stdio.fgetc
#include <stdio.h>
int main(void) {
  FILE *f = fopen("t19.dat", "wb");
  if (f == NULL) return 1;
  if (fwrite("ab", 1, 2, f) != 2) return 2;
  if (fclose(f) != 0) return 3;
  f = fopen("t19.dat", "rb");
  if (f == NULL) return 4;
  if (fgetc(f) != 'a') return 5;
  /* ungetc returns the character pushed back */
  if (ungetc('x', f) != 'x') return 6;
  if (fgetc(f) != 'x') return 7;
  /* reading continues with the original stream content */
  if (fgetc(f) != 'b') return 8;
  if (fgetc(f) != EOF) return 9;
  if (fclose(f) != 0) return 10;
  return 0;
}
