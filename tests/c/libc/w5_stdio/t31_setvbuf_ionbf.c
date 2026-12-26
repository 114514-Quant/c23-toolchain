// FEATURES: libc.stdio.setvbuf libc.stdio.fputs libc.stdio.fgets
#include <stdio.h>
int main(void) {
  FILE *w = fopen("t31.dat", "w");
  if (w == NULL) return 1;
  /* _IONBF: no buffering, data is delivered immediately (7.21.5.6) */
  if (setvbuf(w, NULL, _IONBF, 0) != 0) return 2;
  if (fputs("now", w) < 0) return 3;
  FILE *r = fopen("t31.dat", "r");
  if (r == NULL) return 3;
  char buf[8] = {0};
  if (fgets(buf, 8, r) != buf) return 4;
  if (buf[0] != 'n' || buf[1] != 'o' || buf[2] != 'w') return 4;
  if (fclose(r) != 0) return 5;
  if (fclose(w) != 0) return 6;
  return 0;
}
