// FEATURES: libc.time.strftime
// MODE: run
#include <stdio.h>
#include <time.h>

/* C-locale names (C23 7.27.5.1): %a %A %b %B %h %p. */
static void show(const struct tm *tm, const char *fmt) {
  char b[64];
  size_t n = strftime(b, sizeof b, fmt, tm);
  printf("%s|%d\n", n ? b : "ERR", (int)(n ? n : -1));
}

int main(void) {
  time_t t = 1797292800 + 45296;   /* 2026-12-15 12:34:56, Tuesday */
  struct tm *tm = gmtime(&t);
  if (tm == 0) return 1;
  show(tm, "%a");
  show(tm, "%A");
  show(tm, "%b");
  show(tm, "%B");
  show(tm, "%h");
  show(tm, "%p");
  show(tm, "%A %B %d, %Y");
  return 0;
}
