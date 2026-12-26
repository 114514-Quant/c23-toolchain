// FEATURES: libc.stdio.fgets
#include <stdio.h>
#include <string.h>
int main(void) {
  /* a line longer than the buffer is split: fgets reads n-1 chars */
  FILE *f = fopen("t25.dat", "wb");
  if (f == NULL) return 1;
  if (fwrite("abcdefghij\nklm\n", 1, 15, f) != 15) return 2;
  if (fclose(f) != 0) return 3;
  f = fopen("t25.dat", "r");
  if (f == NULL) return 4;
  char buf[6];
  if (fgets(buf, sizeof buf, f) != buf) return 5;
  if (strcmp(buf, "abcde") != 0) return 6;
  if (fgets(buf, sizeof buf, f) != buf) return 7;
  if (strcmp(buf, "fghij") != 0) return 8;
  if (fgets(buf, sizeof buf, f) != buf) return 9;
  if (strcmp(buf, "\n") != 0) return 10;
  if (fgets(buf, sizeof buf, f) != buf) return 11;
  if (strcmp(buf, "klm\n") != 0) return 12;
  if (fclose(f) != 0) return 13;
  return 0;
}
