// FEATURES: libc.stdio.fopen libc.stdio.fgetc libc.stdio.fwrite libc.stdio.fread
#include <stdio.h>
#include <string.h>
int main(void) {
  /* "a+b": existing content is readable from the start; writes go to the end */
  FILE *f = fopen("t41.dat", "wb");
  if (f == NULL) return 1;
  if (fwrite("abc", 1, 3, f) != 3) return 2;
  if (fclose(f) != 0) return 3;
  f = fopen("t41.dat", "a+b");
  if (f == NULL) return 4;
  if (fgetc(f) != 'a') return 5;
  if (fgetc(f) != 'b') return 6;
  if (fseek(f, 0, SEEK_SET) != 0) return 7;
  if (fwrite("XY", 1, 2, f) != 2) return 8;
  if (fclose(f) != 0) return 9;
  f = fopen("t41.dat", "rb");
  if (f == NULL) return 10;
  char buf[8];
  if (fread(buf, 1, 5, f) != 5) return 11;
  if (memcmp(buf, "abcXY", 5) != 0) return 12;
  if (fclose(f) != 0) return 13;
  return 0;
}
