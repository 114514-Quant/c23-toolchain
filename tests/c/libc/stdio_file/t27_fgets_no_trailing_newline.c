// FEATURES: libc.stdio.fgets
#include <stdio.h>
#include <string.h>
int main(void) {
  /* a final line without a trailing newline is still returned */
  FILE *f = fopen("t27.dat", "wb");
  if (f == NULL) return 1;
  if (fwrite("abc", 1, 3, f) != 3) return 2;
  if (fclose(f) != 0) return 3;
  f = fopen("t27.dat", "r");
  if (f == NULL) return 4;
  char buf[16];
  if (fgets(buf, sizeof buf, f) != buf) return 5;
  if (strcmp(buf, "abc") != 0) return 6;
  if (fgets(buf, sizeof buf, f) != NULL) return 7;
  if (fclose(f) != 0) return 8;
  return 0;
}
