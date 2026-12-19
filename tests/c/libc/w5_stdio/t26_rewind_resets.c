// FEATURES: libc.stdio.rewind libc.stdio.fseek libc.stdio.ftell libc.stdio.fgetc libc.stdio.feof
#include <stdio.h>
int main(void) {
  FILE *f = fopen("t26.dat", "w+b");
  if (f == NULL) return 1;
  if (fwrite("abcdef", 1, 6, f) != 6) return 2;
  if (fseek(f, 0, SEEK_SET) != 0) return 3;
  /* hit EOF */
  for (int i = 0; i < 6; i++)
    if (fgetc(f) == EOF) return 4;
  if (fgetc(f) != EOF) return 5;
  if (!feof(f)) return 6;
  /* 7.31.9.5: rewind sets the position to the beginning and clears EOF+error */
  rewind(f);
  if (ftell(f) != 0) return 7;
  if (feof(f)) return 8;
  if (fgetc(f) != 'a') return 9;
  if (fclose(f) != 0) return 10;
  return 0;
}
