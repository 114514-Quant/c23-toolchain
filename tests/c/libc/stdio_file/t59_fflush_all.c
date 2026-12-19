// FEATURES: libc.stdio.fflush libc.stdio.fopen libc.stdio.fread
#include <stdio.h>
#include <string.h>
int main(void) {
  /* fflush(NULL) flushes every open output stream */
  FILE *f = fopen("t59.dat", "wb");
  if (f == NULL) return 1;
  if (fwrite("buffered", 1, 8, f) != 8) return 2;
  if (fflush(NULL) != 0) return 3;
  /* a second handle on the same path sees the flushed bytes */
  FILE *g = fopen("t59.dat", "rb");
  if (g == NULL) return 4;
  char buf[16];
  if (fread(buf, 1, 8, g) != 8) return 5;
  if (memcmp(buf, "buffered", 8) != 0) return 6;
  if (fclose(g) != 0) return 7;
  if (fclose(f) != 0) return 8;
  return 0;
}
