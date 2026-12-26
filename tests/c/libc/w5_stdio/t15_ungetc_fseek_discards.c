// FEATURES: libc.stdio.ungetc libc.stdio.fseek libc.stdio.fgetc
#include <stdio.h>
int main(void) {
  FILE *f = fopen("t15.dat", "wb");
  if (f == NULL) return 1;
  if (fwrite("abcdef", 1, 6, f) != 6) return 2;
  if (fclose(f) != 0) return 3;
  f = fopen("t15.dat", "rb");
  if (f == NULL) return 4;
  if (fgetc(f) != 'a') return 5;
  if (ungetc('q', f) != 'q') return 6;
  /* 7.31.7.11p3: a successful positioning call discards pushed-back chars */
  if (fseek(f, 1, SEEK_SET) != 0) return 7;
  if (fgetc(f) != 'b') return 8;
  if (fclose(f) != 0) return 9;
  return 0;
}
