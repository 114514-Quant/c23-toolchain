// FEATURES: libc.stdio.vscanf_s libc.stdio.vsscanf_s libc.stdio.vfscanf_s libc.stdio.remove
// MODE: run
// EXIT: 0
// ORACLE: none
// STDIN: ak_stdin_scan.txt
/* K.3.5.3.15 vsscanf_s / K.3.5.3.10 vfscanf_s / K.3.5.3.12 vscanf_s: va_list forms of the narrow formatted input functions */
#define __STDC_WANT_LIB_EXT1__ 1
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>

static int hits;
static void cnt(const char *restrict m, void *restrict p, errno_t e) { (void)m; (void)p; (void)e; hits++; }
#define CHECK(c, n) do { if (!(c)) return (n); } while (0)

#include <stdarg.h>
static int vss(const char *s, const char *fmt, ...) {
  va_list ap; int r;
  va_start(ap, fmt);
  r = vsscanf_s(s, fmt, ap);
  va_end(ap);
  return r;
}
static int vfs(FILE *f, const char *fmt, ...) {
  va_list ap; int r;
  va_start(ap, fmt);
  r = vfscanf_s(f, fmt, ap);
  va_end(ap);
  return r;
}
static int vsc(const char *fmt, ...) {
  va_list ap; int r;
  va_start(ap, fmt);
  r = vscanf_s(fmt, ap);
  va_end(ap);
  return r;
}
int main(void) {
  int d = 0, d2 = 0;
  char b[16] = {0};
  FILE *f;
  CHECK(vss("7 v", "%d %s", &d, b, (rsize_t)sizeof b) == 2, 1);
  CHECK(d == 7 && strcmp(b, "v") == 0, 2);
  f = fopen("ak_vs.txt", "w");
  fputs("9 w", f);
  fclose(f);
  f = fopen("ak_vs.txt", "r");
  CHECK(vfs(f, "%d %s", &d2, b, (rsize_t)sizeof b) == 2, 3);
  fclose(f);
  remove("ak_vs.txt");
  CHECK(vsc("%d %s", &d, b, (rsize_t)sizeof b) == 2, 4);
  CHECK(d == 42 && strcmp(b, "ok") == 0, 5);
  return 0;
}
