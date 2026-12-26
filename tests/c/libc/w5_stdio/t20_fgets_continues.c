// FEATURES: libc.stdio.fgets
#include <stdio.h>
#include <string.h>
int main(void) {
  FILE *f = fopen("t20.dat", "wb");
  if (f == NULL) return 1;
  if (fwrite("abc", 1, 3, f) != 3) return 2;
  if (fclose(f) != 0) return 3;
  f = fopen("t20.dat", "rb");
  if (f == NULL) return 3;
  char a[3], b[3];
  if (fgets(a, 3, f) != a) return 4;
  if (strcmp(a, "ab") != 0) return 5;
  if (fgets(b, 3, f) != b) return 6;
  if (strcmp(b, "c") != 0) return 7;
  /* EOF after the last line: NULL */
  if (fgets(b, 3, f) != NULL) return 8;
  if (fclose(f) != 0) return 9;
  return 0;
}
