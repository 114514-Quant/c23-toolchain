// FEATURES: libc.stdio.fflush libc.stdio.fread
#include <stdio.h>
int main(void) {
  FILE *f = fopen("t34.dat", "w+b");
  if (f == NULL) return 1;
  if (fwrite("0123456789", 1, 10, f) != 10) return 2;
  if (fseek(f, 0, SEEK_SET) != 0) return 3;
  char buf[3];
  if (fread(buf, 1, 2, f) != 2) return 4;
  /* fflush on a read stream returns 0 and keeps the read position */
  if (fflush(f) != 0) return 5;
  if (ftell(f) != 2) return 6;
  if (fread(buf, 1, 1, f) != 1) return 7;
  if (buf[0] != '2') return 8;
  if (fclose(f) != 0) return 9;
  return 0;
}
