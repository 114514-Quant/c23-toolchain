// FEATURES: libc.stdio.fgets
#include <stdio.h>
#include <string.h>
int main(void) {
  /* fgets stops at newline only; NUL bytes are ordinary data */
  FILE *f = fopen("t26.dat", "wb");
  if (f == NULL) return 1;
  if (fwrite("a\0b\nc", 1, 6, f) != 6) return 2;
  if (fclose(f) != 0) return 3;
  f = fopen("t26.dat", "rb");
  if (f == NULL) return 4;
  char buf[32];
  memset(buf, '#', sizeof buf);
  if (fgets(buf, sizeof buf, f) != buf) return 5;
  if (memcmp(buf, "a\0b\n\0", 5) != 0) return 6;
  if (fgets(buf, sizeof buf, f) != buf) return 7;
  if (strcmp(buf, "c") != 0) return 8;
  if (fclose(f) != 0) return 9;
  return 0;
}
