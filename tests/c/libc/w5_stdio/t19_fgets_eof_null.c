// FEATURES: libc.stdio.fgets
#include <stdio.h>
int main(void) {
  FILE *f = fopen("t19.dat", "wb");
  if (f == NULL) return 1;
  if (fclose(f) != 0) return 2;
  f = fopen("t19.dat", "rb");
  if (f == NULL) return 3;
  /* 7.31.7.2p3: EOF with no characters read -> NULL */
  char buf[8];
  if (fgets(buf, 8, f) != NULL) return 4;
  if (fclose(f) != 0) return 5;
  return 0;
}
