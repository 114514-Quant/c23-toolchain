// FEATURES: libc.stdio.vfprintf_s libc.stdio.vsprintf_s libc.stdio.vsnprintf_s libc.stdio.fopen_s libc.stdio.fclose libc.stdio.fgetc libc.stdio.remove
// MODE: run
// EXIT: 0
// ORACLE: none
/* K.3.5.3.9 vfprintf_s / K.3.5.3.14 vsprintf_s / K.3.5.3.13 vsnprintf_s */
#define __STDC_WANT_LIB_EXT1__ 1
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>

static int hits;
static void cnt(const char *restrict m, void *restrict p, errno_t e) { (void)m; (void)p; (void)e; hits++; }
#define CHECK(c, n) do { if (!(c)) return (n); } while (0)

#include <stdarg.h>
static int vfmt(FILE *f, const char *fmt, ...) {
  va_list ap; int r;
  va_start(ap, fmt);
  r = vfprintf_s(f, fmt, ap);
  va_end(ap);
  return r;
}
static int vspr(char *b, rsize_t n, const char *fmt, ...) {
  va_list ap; int r;
  va_start(ap, fmt);
  r = vsprintf_s(b, n, fmt, ap);
  va_end(ap);
  return r;
}
static int vsnpr(char *b, rsize_t n, const char *fmt, ...) {
  va_list ap; int r;
  va_start(ap, fmt);
  r = vsnprintf_s(b, n, fmt, ap);
  va_end(ap);
  return r;
}
int main(void) {
  FILE *f = fopen("ak_vf.txt", "w");
  char b[32];
  CHECK(f != NULL, 1);
  CHECK(vfmt(f, "%d/%s", 3, "v") == 3, 2);
  fclose(f);
  f = fopen("ak_vf.txt", "r");
  CHECK(fgetc(f) == '3', 3);
  fclose(f);
  remove("ak_vf.txt");
  CHECK(vspr(b, sizeof b, "%s-%d", "w", 9) == 3, 4);
  CHECK(strcmp(b, "w-9") == 0, 5);
  CHECK(vsnpr(b, 3, "%s", "abcd") == 4, 6);
  CHECK(strcmp(b, "ab") == 0, 7);
  return 0;
}
