// FEATURES: libc.stdio.fwrite libc.stdio.ftell libc.stdio.fclose
#include <stdio.h>
int main(void) {
  FILE *f = fopen("t06.dat", "wb");
  if (f == NULL) return 1;
  /* 7.31.5.4.1: fwrite returns the number of elements written */
  if (fwrite("abcdef", 1, 6, f) != 6) return 2;
  if (fwrite("abcdef", 2, 3, f) != 3) return 3;
  if (fwrite("ab", 1, 0, f) != 0) return 4;
  /* 12 bytes written so far */
  if (ftell(f) != 12) return 5;
  if (fclose(f) != 0) return 6;
  return 0;
}
