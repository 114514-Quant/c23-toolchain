// FEATURES: libc.stdio.fwrite libc.stdio.fread libc.stdio.fseek
#include <stdio.h>
int main(void) {
  FILE *f = fopen("t40.dat", "w+b");
  if (f == NULL) return 1;
  /* element-based I/O: 4 ints */
  int out[4] = {10, 20, 30, 40};
  if (fwrite(out, sizeof(int), 4, f) != 4) return 2;
  if (fseek(f, 0, SEEK_SET) != 0) return 3;
  int in_[5] = {0};
  if (fread(in_, sizeof(int), 4, f) != 4) return 4;
  for (int i = 0; i < 4; i++)
    if (in_[i] != out[i]) return 5;
  /* a partial element is not counted */
  if (fread(in_, sizeof(int), 4, f) != 0) return 6;
  if (fclose(f) != 0) return 7;
  return 0;
}
