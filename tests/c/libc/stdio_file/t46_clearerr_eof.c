// FEATURES: libc.stdio.clearerr libc.stdio.feof libc.stdio.ferror libc.stdio.fgetc
#include <stdio.h>
int main(void) {
  FILE *f = fopen("t46.dat", "wb");
  if (f == NULL) return 1;
  if (fwrite("ab", 1, 2, f) != 2) return 2;
  if (fclose(f) != 0) return 3;
  f = fopen("t46.dat", "rb");
  if (f == NULL) return 4;
  if (fgetc(f) != 'a') return 5;
  if (fgetc(f) != 'b') return 6;
  if (fgetc(f) != EOF) return 7;
  if (!feof(f)) return 8;
  /* clearerr clears the end-of-file indicator too */
  clearerr(f);
  if (feof(f)) return 9;
  if (ferror(f)) return 10;
  /* after clearerr the end-of-file condition can be detected again */
  if (fgetc(f) != EOF) return 11;
  if (!feof(f)) return 12;
  if (fclose(f) != 0) return 13;
  return 0;
}
