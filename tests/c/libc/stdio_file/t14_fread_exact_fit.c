// FEATURES: libc.stdio.fread libc.stdio.fgetc libc.stdio.feof
#include <stdio.h>
int main(void) {
  /* reading exactly to end-of-file does not set the indicator; only an
     attempt to read past the end does. */
  FILE *f = fopen("t14.dat", "wb");
  if (f == NULL) return 1;
  if (fwrite("0123456789", 1, 10, f) != 10) return 2;
  if (fclose(f) != 0) return 3;
  f = fopen("t14.dat", "rb");
  if (f == NULL) return 4;
  char buf[16];
  if (fread(buf, 1, 10, f) != 10) return 5;
  if (feof(f)) return 6;
  if (fgetc(f) != EOF) return 7;
  if (!feof(f)) return 8;
  if (fclose(f) != 0) return 9;
  return 0;
}
