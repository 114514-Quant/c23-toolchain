// FEATURES: libc.stdio.fopen libc.stdio.fwrite libc.stdio.ftell libc.stdio.fgetc libc.stdio.feof
#include <stdio.h>
int main(void) {
  FILE *f = fopen("t03.dat", "wb");
  if (f == NULL) return 1;
  for (int i = 0; i < 100; i++)
    if (fputc('a' + i % 26, f) == EOF) return 2;
  if (fclose(f) != 0) return 3;
  /* reopening an existing file with "w" truncates it to zero length */
  f = fopen("t03.dat", "wb");
  if (f == NULL) return 4;
  if (ftell(f) != 0) return 5;
  if (fclose(f) != 0) return 6;
  f = fopen("t03.dat", "rb");
  if (f == NULL) return 7;
  if (fgetc(f) != EOF) return 8;
  if (!feof(f)) return 9;
  if (fclose(f) != 0) return 10;
  return 0;
}
