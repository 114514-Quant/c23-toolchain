// FEATURES: libc.stdio.fseek libc.stdio.ftell libc.stdio.fgetc libc.stdio.fputc libc.stdio.fclose
#include <stdio.h>
int main(void) {
  FILE *f = fopen("t24.dat", "w+b");
  if (f == NULL) return 1;
  for (int i = 0; i < 10; i++)
    if (fputc('a' + i, f) == EOF) return 2;
  /* SEEK_SET: absolute (7.31.9.2) */
  if (fseek(f, 3, SEEK_SET) != 0) return 3;
  if (ftell(f) != 3) return 4;
  if (fgetc(f) != 'd') return 5;
  /* SEEK_CUR: relative to the current position (now 4) */
  if (fseek(f, 2, SEEK_CUR) != 0) return 6;
  if (ftell(f) != 6) return 7;
  if (fgetc(f) != 'g') return 8;
  /* SEEK_END: relative to the end */
  if (fseek(f, 0, SEEK_END) != 0) return 9;
  if (ftell(f) != 10) return 10;
  if (fseek(f, -2, SEEK_END) != 0) return 11;
  if (ftell(f) != 8) return 12;
  if (fgetc(f) != 'i') return 13;
  if (fclose(f) != 0) return 14;
  return 0;
}
