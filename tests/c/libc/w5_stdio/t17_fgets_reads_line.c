// FEATURES: libc.stdio.fgets
#include <stdio.h>
#include <string.h>
int main(void) {
  FILE *f = fopen("t17.dat", "wb");
  if (f == NULL) return 1;
  if (fwrite("ab\ncd", 1, 5, f) != 5) return 2;
  if (fclose(f) != 0) return 3;
  f = fopen("t17.dat", "rb");
  if (f == NULL) return 3;
  char buf[8];
  memset(buf, 'Q', sizeof buf);
  /* the newline is read and stored (7.31.7.2) */
  if (fgets(buf, 8, f) != buf) return 4;
  if (strcmp(buf, "ab\n") != 0) return 5;
  if (fclose(f) != 0) return 6;
  return 0;
}
