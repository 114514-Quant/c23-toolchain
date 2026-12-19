// FEATURES: libc.stdio.ferror libc.stdio.clearerr libc.stdio.fgetc
#include <stdio.h>
int main(void) {
  /* a directory cannot be read: the read fails, which sets the error
     indicator (a legitimate read error, not end-of-file) */
  FILE *f = fopen(".", "rb");
  if (f == NULL) return 1;
  int c = fgetc(f);
  if (c != EOF) return 2;
  if (!ferror(f)) return 3;
  if (feof(f)) return 4;
  /* clearerr clears the error indicator */
  clearerr(f);
  if (ferror(f)) return 5;
  if (fclose(f) != 0) return 6;
  return 0;
}
