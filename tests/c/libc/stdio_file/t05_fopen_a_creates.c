// FEATURES: libc.stdio.fopen libc.stdio.fwrite libc.stdio.fread
#include <stdio.h>
int main(void) {
  /* "a" creates the file when it does not exist */
  FILE *f = fopen("t05.dat", "ab");
  if (f == NULL) return 1;
  if (fwrite("xyz", 1, 3, f) != 3) return 2;
  if (fclose(f) != 0) return 3;
  f = fopen("t05.dat", "rb");
  if (f == NULL) return 4;
  char buf[4];
  if (fread(buf, 1, 3, f) != 3) return 5;
  if (buf[0] != 'x' || buf[1] != 'y' || buf[2] != 'z') return 6;
  if (fclose(f) != 0) return 7;
  return 0;
}
