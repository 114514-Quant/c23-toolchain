// FEATURES: libc.stdio.ungetc libc.stdio.fgetc
#include <stdio.h>
int main(void) {
  FILE *f = fopen("t13.dat", "wb");
  if (f == NULL) return 1;
  if (fwrite("abc", 1, 3, f) != 3) return 2;
  if (fclose(f) != 0) return 3;
  f = fopen("t13.dat", "rb");
  if (f == NULL) return 4;
  if (fgetc(f) != 'a') return 5;
  /* 7.31.7.11: ungetc returns the pushed-back char; the next read returns it */
  if (ungetc('a', f) != 'a') return 6;
  if (fgetc(f) != 'a') return 7;
  if (fgetc(f) != 'b') return 8;
  /* one pushback is guaranteed even without a prior read */
  if (ungetc('z', f) != 'z') return 9;
  if (fgetc(f) != 'z') return 10;
  if (fgetc(f) != 'c') return 11;
  if (fclose(f) != 0) return 12;
  return 0;
}
