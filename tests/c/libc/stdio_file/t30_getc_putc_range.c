// FEATURES: libc.stdio.fgetc libc.stdio.getc libc.stdio.putc libc.stdio.fputc
#include <stdio.h>
int main(void) {
  /* getc/putc behave like fgetc/fputc; results are unsigned char values */
  FILE *f = fopen("t30.dat", "wb");
  if (f == NULL) return 1;
  if (fputc(0, f) != 0) return 2;
  if (fputc(127, f) != 127) return 3;
  if (fputc(200, f) != 200) return 4;
  if (fputc(255, f) != 255) return 5;
  if (fclose(f) != 0) return 6;
  f = fopen("t30.dat", "rb");
  if (f == NULL) return 7;
  int c;
  for (int expect = 0; expect <= 255; ) {
    c = getc(f);
    if (c != expect) return 8;
    if (c < 0 || c > 255) return 9;
    expect = expect == 0 ? 127 : expect == 127 ? 200 : expect == 200 ? 255 : 256;
  }
  if (getc(f) != EOF) return 10;
  if (fclose(f) != 0) return 11;
  return 0;
}
