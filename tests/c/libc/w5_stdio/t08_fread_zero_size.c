// FEATURES: libc.stdio.fread libc.stdio.fwrite
#include <stdio.h>
int main(void) {
  FILE *f = fopen("t08.dat", "wb");
  if (f == NULL) return 1;
  /* size==0 or nmemb==0 -> 0, no error (7.31.5.4.2p4) */
  if (fread(NULL, 0, 10, f) != 0) return 2;
  if (fread(NULL, 10, 0, f) != 0) return 3;
  if (fwrite("x", 1, 0, f) != 0) return 4;
  if (fwrite(NULL, 0, 5, f) != 0) return 5;
  if (fclose(f) != 0) return 6;
  return 0;
}
