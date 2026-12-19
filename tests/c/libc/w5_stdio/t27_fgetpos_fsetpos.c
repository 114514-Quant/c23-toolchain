// FEATURES: libc.stdio.fgetpos libc.stdio.fsetpos libc.stdio.fgetc
#include <stdio.h>
int main(void) {
  FILE *f = fopen("t27.dat", "w+b");
  if (f == NULL) return 1;
  if (fwrite("abcdef", 1, 6, f) != 6) return 2;
  if (fseek(f, 2, SEEK_SET) != 0) return 3;
  fpos_t pos;
  /* 7.21.9.1: fgetpos stores an opaque position indicator */
  if (fgetpos(f, &pos) != 0) return 4;
  if (fgetc(f) != 'c') return 5;
  if (fgetc(f) != 'd') return 6;
  /* 7.21.9.3: fsetpos restores it */
  if (fsetpos(f, &pos) != 0) return 7;
  if (fgetc(f) != 'c') return 8;
  if (fclose(f) != 0) return 9;
  return 0;
}
