// FEATURES: libc.stdio.fopen libc.stdio.fread libc.stdio.fseek libc.stdio.fwrite
#include <stdio.h>
int main(void) {
  FILE *f = fopen("t07.dat", "w+b");
  if (f == NULL) return 1;
  if (fwrite("abcdefgh", 1, 8, f) != 8) return 2;
  if (fflush(f) != 0) return 3;
  if (fseek(f, 0, SEEK_SET) != 0) return 4;
  /* "r+" style update: read, reposition, then overwrite in the middle */
  char b[8];
  if (fread(b, 1, 3, f) != 3) return 5;
  if (b[0] != 'a' || b[1] != 'b' || b[2] != 'c') return 6;
  if (fseek(f, 0, SEEK_CUR) != 0) return 7;
  if (fwrite("XY", 1, 2, f) != 2) return 8;
  if (fflush(f) != 0) return 9;
  if (fseek(f, 0, SEEK_SET) != 0) return 10;
  if (fread(b, 1, 8, f) != 8) return 11;
  if (b[0] != 'a' || b[1] != 'b' || b[2] != 'c' || b[3] != 'X' || b[4] != 'Y'
      || b[5] != 'f' || b[6] != 'g' || b[7] != 'h') return 12;
  if (fclose(f) != 0) return 13;
  return 0;
}
