// FEATURES: libc.stdio.tmpfile libc.stdio.fwrite libc.stdio.fread libc.stdio.rewind
#include <stdio.h>
int main(void) {
  /* 7.21.10.1: tmpfile creates a temporary binary file removed at close */
  FILE *f = tmpfile();
  if (f == NULL) return 1;
  if (fwrite("temp", 1, 4, f) != 4) return 2;
  if (fflush(f) != 0) return 3;
  rewind(f);
  char buf[5] = {0};
  if (fread(buf, 1, 4, f) != 4) return 4;
  if (buf[0] != 't' || buf[3] != 'p') return 5;
  if (fclose(f) != 0) return 6;
  return 0;
}
