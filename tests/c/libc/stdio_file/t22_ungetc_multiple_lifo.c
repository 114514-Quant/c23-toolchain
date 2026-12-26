// FEATURES: libc.stdio.ungetc libc.stdio.fgetc
#include <stdio.h>
int main(void) {
  /* several pushed-back characters are returned in reverse order (LIFO) */
  FILE *f = fopen("t22.dat", "wb");
  if (f == NULL) return 1;
  if (fwrite("abc", 1, 3, f) != 3) return 2;
  if (fclose(f) != 0) return 3;
  f = fopen("t22.dat", "rb");
  if (f == NULL) return 4;
  if (fgetc(f) != 'a') return 5;
  if (ungetc('1', f) != '1') return 6;
  if (ungetc('2', f) != '2') return 7;
  if (ungetc('3', f) != '3') return 8;
  if (fgetc(f) != '3') return 9;
  if (fgetc(f) != '2') return 10;
  if (fgetc(f) != '1') return 11;
  if (fgetc(f) != 'b') return 12;
  if (fgetc(f) != 'c') return 13;
  if (fclose(f) != 0) return 14;
  return 0;
}
