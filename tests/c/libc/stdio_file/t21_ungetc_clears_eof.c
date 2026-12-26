// FEATURES: libc.stdio.ungetc libc.stdio.feof libc.stdio.fgetc
#include <stdio.h>
int main(void) {
  FILE *f = fopen("t21.dat", "wb");
  if (f == NULL) return 1;
  if (fwrite("ab", 1, 2, f) != 2) return 2;
  if (fclose(f) != 0) return 3;
  f = fopen("t21.dat", "rb");
  if (f == NULL) return 4;
  if (fgetc(f) != 'a') return 5;
  if (fgetc(f) != 'b') return 6;
  if (fgetc(f) != EOF) return 7;
  if (!feof(f)) return 8;
  /* a successful ungetc clears the end-of-file indicator */
  if (ungetc('q', f) != 'q') return 9;
  if (feof(f)) return 10;
  if (fgetc(f) != 'q') return 11;
  /* hitting the end again re-sets the indicator */
  if (fgetc(f) != EOF) return 12;
  if (!feof(f)) return 13;
  if (fclose(f) != 0) return 14;
  return 0;
}
