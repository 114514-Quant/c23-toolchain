// FEATURES: libc.time.strftime
// MODE: run
#include <stdio.h>
#include <time.h>

/* Clock conversions: %I %p %r %R %T %X %c %x %X. */
static void show(const struct tm *tm, const char *fmt) {
  char b[128];
  size_t n = strftime(b, sizeof b, fmt, tm);
  printf("%s\n", n ? b : "ERR");
}

int main(void) {
  time_t t = 1797292800 + 45296;   /* 2026-12-15 12:34:56 */
  struct tm *tm = gmtime(&t);
  if (tm == 0) return 1;
  show(tm, "%I");
  show(tm, "%p");
  show(tm, "%r");
  show(tm, "%R");
  show(tm, "%T");
  show(tm, "%X");
  show(tm, "%c");
  show(tm, "%x");
  /* midnight: 12 AM */
  {
    time_t m = 1797292800;
    struct tm mm, *p = gmtime_r(&m, &mm);
    show(p, "%I %p %r");
  }
  /* 13:00 -> 01 PM */
  {
    time_t h = 1797292800 + 46800;
    struct tm mm, *p = gmtime_r(&h, &mm);
    show(p, "%I %p");
  }
  return 0;
}
