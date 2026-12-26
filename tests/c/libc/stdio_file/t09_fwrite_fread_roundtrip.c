// FEATURES: libc.stdio.fopen libc.stdio.fwrite libc.stdio.fread libc.stdio.fclose
#include <stdio.h>
#include <string.h>
int main(void) {
  unsigned char out[300], in[300];
  for (int i = 0; i < 300; i++) out[i] = (unsigned char)(i * 7 + 3);
  FILE *f = fopen("t09.dat", "wb");
  if (f == NULL) return 1;
  if (fwrite(out, 1, 300, f) != 300) return 2;
  if (fclose(f) != 0) return 3;
  f = fopen("t09.dat", "rb");
  if (f == NULL) return 4;
  if (fread(in, 1, 300, f) != 300) return 5;
  if (memcmp(out, in, 300) != 0) return 6;
  if (fgetc(f) != EOF) return 7;
  if (fclose(f) != 0) return 8;
  return 0;
}
