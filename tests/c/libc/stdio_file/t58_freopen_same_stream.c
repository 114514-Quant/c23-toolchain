// FEATURES: libc.stdio.freopen libc.stdio.fwrite libc.stdio.fread
#include <stdio.h>
#include <string.h>
int main(void) {
  /* freopen closes the old association and returns the same stream */
  FILE *f = fopen("t58.dat", "wb");
  if (f == NULL) return 1;
  if (fwrite("0123456789", 1, 10, f) != 10) return 2;
  FILE *g = freopen("t58.dat", "rb", f);
  if (g != f) return 3;
  if (g == NULL) return 4;
  char buf[16];
  if (fread(buf, 1, 10, g) != 10) return 5;
  if (memcmp(buf, "0123456789", 10) != 0) return 6;
  if (fgetc(g) != EOF) return 7;
  if (fclose(g) != 0) return 8;
  return 0;
}
