// FEATURES: libc.stdio.fwrite libc.stdio.ferror libc.stdio.fopen
#include <stdio.h>
int main(void) {
  /* create the file, then reopen it read-only */
  FILE *w = fopen("t09.dat", "w");
  if (w == NULL) return 1;
  if (fclose(w) != 0) return 2;
  FILE *f = fopen("t09.dat", "r");
  if (f == NULL) return 3;
  /* writing to a read-only stream fails and sets the error indicator */
  if (fwrite("x", 1, 1, f) != 0) return 4;
  if (!ferror(f)) return 5;
  if (fclose(f) != 0) return 6;
  return 0;
}
