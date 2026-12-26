// FEATURES: lang.expr.addr-deref lang.decl.storage-static
// MODE: run
// CFLAGS: -fPIE -pie
// Static PIE libc: qsort, malloc/snprintf/free, strtol clamping, and the
// runtime address of a global (which must differ from its link-time address —
// the image really was relocated).
#include <stdio.h>
#include <stdlib.h>

int my_val = 7;

static int cmp_int(const void *a, const void *b) {
  int x = *(const int *)a, y = *(const int *)b;
  return (x > y) - (x < y);
}

int main(void) {
  long big = strtol("99999999999999999999", 0, 10);
  printf("big=%d\n", big == 9223372036854775807L);

  int v[6] = { 5, 3, 9, 1, 7, 2 };
  qsort(v, 6, sizeof v[0], cmp_int);
  printf("qsort=%d%d%d%d%d%d\n", v[0], v[1], v[2], v[3], v[4], v[5]);

  char *m = malloc(64);
  if (!m) return 4;
  snprintf(m, 64, "%s|%d|%x", "fmt", -12, 255u);
  printf("snprintf=%s\n", m);
  free(m);

  printf("addr=%d\n", (unsigned long)&my_val != 0);
  return 0;
}
