// FEATURES: libc.stdio.fopen libc.stdio.fwrite libc.stdio.fread libc.stdio.fclose
#include <stdio.h>
int main(void) {
  FILE *f = fopen("t04.dat", "wb");
  if (f == NULL) return 1;
  if (fwrite("abc", 1, 3, f) != 3) return 2;
  if (fclose(f) != 0) return 3;
  /* "a" opens at end-of-file: existing content is preserved */
  f = fopen("t04.dat", "ab");
  if (f == NULL) return 4;
  if (fwrite("def", 1, 3, f) != 3) return 5;
  if (fclose(f) != 0) return 6;
  f = fopen("t04.dat", "rb");
  if (f == NULL) return 7;
  char buf[8];
  if (fread(buf, 1, 6, f) != 6) return 8;
  for (int i = 0; i < 6; i++)
    if (buf[i] != "abcdef"[i]) return 9;
  if (fgetc(f) != EOF) return 10;
  if (fclose(f) != 0) return 11;
  return 0;
}
