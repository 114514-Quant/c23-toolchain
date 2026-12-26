// FEATURES: libc.stdio.fopen libc.stdio.fseek libc.stdio.fwrite libc.stdio.fread
#include <stdio.h>
#include <string.h>
int main(void) {
  /* in append mode every write goes to the end, regardless of fseek */
  FILE *f = fopen("t40.dat", "wb");
  if (f == NULL) return 1;
  if (fwrite("aaa", 1, 3, f) != 3) return 2;
  if (fclose(f) != 0) return 3;
  f = fopen("t40.dat", "ab");
  if (f == NULL) return 4;
  if (fseek(f, 0, SEEK_SET) != 0) return 5;
  if (fwrite("bb", 1, 2, f) != 2) return 6;
  if (fclose(f) != 0) return 7;
  f = fopen("t40.dat", "rb");
  if (f == NULL) return 8;
  char buf[8];
  if (fread(buf, 1, 5, f) != 5) return 9;
  if (memcmp(buf, "aaabb", 5) != 0) return 10;
  if (fclose(f) != 0) return 11;
  return 0;
}
