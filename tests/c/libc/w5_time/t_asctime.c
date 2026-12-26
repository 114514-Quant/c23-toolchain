// FEATURES: libc.time.asctime libc.time.struct_tm
// MODE: run
#include <stdio.h>
#include <string.h>
#include <time.h>

/* C23 7.27.3.1: "Www Mmm dd hh:mm:ss yyyy\n" (25 chars + NUL). */
static void chk(const struct tm *tm, const char *want) {
  const char *s = asctime(tm);
  if (s == NULL) { printf("ret\n"); return; }
  if (strcmp(s, want) != 0) { printf("MISMATCH\n"); return; }
  fputs(s, stdout);
}

int main(void) {
  struct tm tm;
  /* 1970-01-01 00:00:00 Thursday */
  memset(&tm, 0, sizeof tm);
  tm.tm_year = 70; tm.tm_mday = 1; tm.tm_wday = 4;
  chk(&tm, "Thu Jan  1 00:00:00 1970\n");
  /* 2026-12-15 12:34:56 Tuesday */
  memset(&tm, 0, sizeof tm);
  tm.tm_year = 126; tm.tm_mon = 11; tm.tm_mday = 15;
  tm.tm_hour = 12; tm.tm_min = 34; tm.tm_sec = 56; tm.tm_wday = 2;
  chk(&tm, "Tue Dec 15 12:34:56 2026\n");
  /* 1969-12-31 23:59:59 Wednesday */
  memset(&tm, 0, sizeof tm);
  tm.tm_year = 69; tm.tm_mon = 11; tm.tm_mday = 31;
  tm.tm_hour = 23; tm.tm_min = 59; tm.tm_sec = 59; tm.tm_wday = 3;
  chk(&tm, "Wed Dec 31 23:59:59 1969\n");
  return 0;
}
