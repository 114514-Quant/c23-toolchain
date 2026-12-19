// FEATURES: libc.time.strftime
// MODE: run
#include <stdio.h>
#include <time.h>

/* %U/%W at year edges. 2019-01-01 was a Tuesday (both 00);
 * 2018-12-31 was a Monday (both 52); 2024-02-29: %U 08, %W 09. */
static void show(long long tt) {
  time_t t = (time_t)tt;
  struct tm m, *tm = gmtime_r(&t, &m);
  char b[64];
  if (tm == 0) { printf("null\n"); return; }
  fputs(strftime(b, sizeof b, "%U %W", tm) ? b : "ERR", stdout);
  fputs("\n", stdout);
}

int main(void) {
  show(1546300800);   /* 2019-01-01 Tue */
  show(1546214400);   /* 2018-12-31 Mon */
  show(1546128000);   /* 2018-12-30 Sun */
  show(1709164800);   /* 2024-02-29 Thu */
  return 0;
}
