// FEATURES: libc.stdio.fputs libc.stdio.fread
#include <stdio.h>
#include <string.h>
int main(void) {
  FILE *f = fopen("t28.dat", "wb");
  if (f == NULL) return 1;
  /* fputs returns a non-negative value on success */
  if (fputs("hello ", f) < 0) return 2;
  if (fputs("world", f) < 0) return 3;
  if (fclose(f) != 0) return 4;
  f = fopen("t28.dat", "rb");
  if (f == NULL) return 5;
  char buf[16];
  if (fread(buf, 1, 11, f) != 11) return 6;
  if (memcmp(buf, "hello world", 11) != 0) return 7;
  if (fgetc(f) != EOF) return 8;
  if (fclose(f) != 0) return 9;
  return 0;
}
