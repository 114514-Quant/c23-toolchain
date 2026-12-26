// FEATURES: libc.stdio.fwrite libc.stdio.fread
#include <stdio.h>
#include <string.h>
int main(void) {
  /* 8 KiB roundtrip: larger than the stdio buffer, exercises refilling */
  static unsigned char out[8192], in[8192];
  for (size_t i = 0; i < 8192; i++) out[i] = (unsigned char)(i * 31 + (i >> 5));
  FILE *f = fopen("t15.dat", "wb");
  if (f == NULL) return 1;
  if (fwrite(out, 1, 8192, f) != 8192) return 2;
  if (fclose(f) != 0) return 3;
  f = fopen("t15.dat", "rb");
  if (f == NULL) return 4;
  if (fread(in, 1, 8192, f) != 8192) return 5;
  if (memcmp(out, in, 8192) != 0) return 6;
  if (fgetc(f) != EOF) return 7;
  if (fclose(f) != 0) return 8;
  return 0;
}
