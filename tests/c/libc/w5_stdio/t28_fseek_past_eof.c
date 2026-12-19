// FEATURES: libc.stdio.fseek libc.stdio.ftell libc.stdio.fgetc
#include <stdio.h>
int main(void) {
  FILE *f = fopen("t28.dat", "wb");
  if (f == NULL) return 1;
  if (fwrite("abc", 1, 3, f) != 3) return 2;
  if (fclose(f) != 0) return 3;
  /* binary stream: seeking beyond EOF is allowed; reads hit EOF */
  f = fopen("t28.dat", "rb");
  if (f == NULL) return 3;
  if (fseek(f, 0, SEEK_END) != 0) return 4;
  if (ftell(f) != 3) return 5;
  if (fseek(f, 10, SEEK_END) != 0) return 6;
  if (ftell(f) != 13) return 7;
  if (fgetc(f) != EOF) return 8;
  if (fclose(f) != 0) return 9;
  return 0;
}
