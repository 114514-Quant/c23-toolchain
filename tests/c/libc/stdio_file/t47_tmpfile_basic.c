// FEATURES: libc.stdio.tmpfile libc.stdio.fwrite libc.stdio.rewind libc.stdio.fread libc.stdio.fclose
#include <stdio.h>
#include <string.h>
int main(void) {
  /* tmpfile creates a temporary binary stream removed on close */
  FILE *f = tmpfile();
  if (f == NULL) return 1;
  if (fwrite("temp data", 1, 9, f) != 9) return 2;
  rewind(f);
  char buf[16];
  if (fread(buf, 1, 9, f) != 9) return 3;
  if (memcmp(buf, "temp data", 9) != 0) return 4;
  if (fgetc(f) != EOF) return 5;
  if (fclose(f) != 0) return 6;
  return 0;
}
