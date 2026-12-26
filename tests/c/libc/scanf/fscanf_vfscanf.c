// FEATURES: libc.stdio.vfscanf libc.stdio.fscanf libc.stdio.fopen libc.stdio.fclose libc.stdio.fprintf
// ORACLE: any
#include <stdio.h>
#include <stdarg.h>
static int vfscan(FILE *f, const char *fmt, ...) {
  va_list ap;
  int r;
  va_start(ap, fmt);
  r = vfscanf(f, fmt, ap);
  va_end(ap);
  return r;
}
int main(void) {
  FILE *f;
  int a = 0, b = 0;
  f = fopen("fscanf_vfscanf.dat", "w");
  if (!f) return 1;
  if (fprintf(f, "7 8") < 0) return 2;
  fclose(f);
  f = fopen("fscanf_vfscanf.dat", "r");
  if (!f) return 3;
  if (vfscan(f, "%d %d", &a, &b) != 2 || a != 7 || b != 8) return 4;
  if (vfscan(f, "%d", &a) != EOF) return 5;
  fclose(f);
  return 0;
}
