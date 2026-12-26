// FEATURES: libc.stdio.fopen libc.stdio.fwrite libc.stdio.fflush libc.stdio.fseek libc.stdio.fread
#include <stdio.h>
int main(void) {
  /* "w+" opens for update, truncating/creating */
  FILE *f = fopen("t06.dat", "w+b");
  if (f == NULL) return 1;
  if (fwrite("0123456789", 1, 10, f) != 10) return 2;
  /* output must not be directly followed by input without positioning */
  if (fflush(f) != 0) return 3;
  if (fseek(f, 0, SEEK_SET) != 0) return 4;
  char buf[16];
  if (fread(buf, 1, 10, f) != 10) return 5;
  for (int i = 0; i < 10; i++)
    if (buf[i] != '0' + i) return 6;
  if (fclose(f) != 0) return 7;
  return 0;
}
