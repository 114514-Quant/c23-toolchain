// FEATURES: libc.stdio.ftell libc.stdio.fwrite libc.stdio.fread libc.stdio.fclose
#include <stdio.h>
int main(void) {
  FILE *f = fopen("t25.dat", "w+b");
  if (f == NULL) return 1;
  /* ftell after writes (7.31.9.4) */
  if (fputs("hello", f) < 0) return 2;
  if (ftell(f) != 5) return 3;
  /* switching to read keeps the position */
  if (fseek(f, 0, SEEK_SET) != 0) return 4;
  char buf[3];
  if (fread(buf, 1, 2, f) != 2) return 5;
  if (ftell(f) != 2) return 6;
  if (fclose(f) != 0) return 7;
  return 0;
}
