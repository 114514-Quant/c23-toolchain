// FEATURES: libc.stdio.fgets libc.stdio.fputs
#include <stdio.h>
#include <string.h>
int main(void) {
  FILE *f = fopen("t24.dat", "wb");
  if (f == NULL) return 1;
  if (fwrite("one\ntwo\n", 1, 8, f) != 8) return 2;
  if (fclose(f) != 0) return 3;
  f = fopen("t24.dat", "r");
  if (f == NULL) return 4;
  char buf[32];
  if (fgets(buf, sizeof buf, f) != buf) return 5;
  if (strcmp(buf, "one\n") != 0) return 6;
  if (fgets(buf, sizeof buf, f) != buf) return 7;
  if (strcmp(buf, "two\n") != 0) return 8;
  /* at end-of-file with nothing read, fgets returns NULL */
  if (fgets(buf, sizeof buf, f) != NULL) return 9;
  if (fclose(f) != 0) return 10;
  return 0;
}
