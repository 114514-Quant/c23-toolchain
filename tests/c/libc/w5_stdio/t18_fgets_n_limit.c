// FEATURES: libc.stdio.fgets
#include <stdio.h>
#include <string.h>
int main(void) {
  FILE *f = fopen("t18.dat", "wb");
  if (f == NULL) return 1;
  if (fwrite("abcdef", 1, 6, f) != 6) return 2;
  if (fclose(f) != 0) return 3;
  f = fopen("t18.dat", "rb");
  if (f == NULL) return 3;
  char buf[8];
  /* at most n-1 chars are read, always NUL-terminated */
  if (fgets(buf, 3, f) != buf) return 4;
  if (strcmp(buf, "ab") != 0) return 5;
  if (buf[2] != '\0') return 6;
  /* n == 1 reads nothing but still NUL-terminates */
  char one[2] = { 'Z', 'Z' };
  if (fgets(one, 1, f) != one) return 7;
  if (one[0] != '\0') return 8;
  if (fclose(f) != 0) return 9;
  return 0;
}
