// FEATURES: libc.stdio.fread libc.stdio.fgetc libc.stdio.feof
#include <stdio.h>
int main(void) {
  /* 13-byte file, 4-byte elements: fread returns 3 complete elements; the
     partial 4th element is consumed (its value is indeterminate), so the
     stream is at end-of-file afterwards. */
  FILE *f = fopen("t11.dat", "wb");
  if (f == NULL) return 1;
  if (fwrite("abcdefghijklm", 1, 13, f) != 13) return 2;
  if (fclose(f) != 0) return 3;
  f = fopen("t11.dat", "rb");
  if (f == NULL) return 4;
  char buf[40];
  if (fread(buf, 4, 10, f) != 3) return 5;
  if (buf[0] != 'a' || buf[4] != 'e' || buf[8] != 'i') return 6;
  if (!feof(f)) return 7;
  if (fgetc(f) != EOF) return 8;
  if (fclose(f) != 0) return 9;
  return 0;
}
