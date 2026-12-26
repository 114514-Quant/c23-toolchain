// FEATURES: libc.stdio.fgetc libc.stdio.EOF
#include <stdio.h>
int main(void) {
  FILE *f = fopen("t16.dat", "wb");
  if (f == NULL) return 1;
  if (fwrite("abc", 1, 3, f) != 3) return 2;
  if (fclose(f) != 0) return 3;
  f = fopen("t16.dat", "rb");
  if (f == NULL) return 4;
  if (fgetc(f) != 'a') return 5;
  if (fgetc(f) != 'b') return 6;
  if (fgetc(f) != 'c') return 7;
  if (fgetc(f) != EOF) return 8;
  if (fgetc(f) != EOF) return 9;
  if (fclose(f) != 0) return 10;
  return 0;
}
