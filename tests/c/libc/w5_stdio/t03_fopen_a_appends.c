// FEATURES: libc.stdio.fopen libc.stdio.fwrite libc.stdio.fread libc.stdio.fclose
#include <stdio.h>
int main(void) {
  FILE *f = fopen("t03.dat", "wb");
  if (f == NULL) return 1;
  if (fwrite("abc", 1, 3, f) != 3) return 2;
  if (fclose(f) != 0) return 3;
  /* "a" preserves existing content and positions writes at end (7.31.5.3) */
  f = fopen("t03.dat", "ab");
  if (f == NULL) return 4;
  if (fwrite("def", 1, 3, f) != 3) return 5;
  if (fclose(f) != 0) return 6;
  f = fopen("t03.dat", "rb");
  if (f == NULL) return 7;
  char buf[7] = {0};
  if (fread(buf, 1, 6, f) != 6) return 8;
  if (buf[0] != 'a' || buf[5] != 'f') return 9;
  if (fgetc(f) != EOF) return 10;
  if (fclose(f) != 0) return 11;
  return 0;
}
