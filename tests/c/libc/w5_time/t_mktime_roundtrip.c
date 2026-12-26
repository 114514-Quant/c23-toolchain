// FEATURES: libc.time.mktime libc.time.gmtime
// MODE: run
#include <stdio.h>
#include <time.h>

/* C23 7.27.2.3: mktime(tminv) is the inverse of gmtime() on a UTC-only
 * library: encoding the fields gmtime() produced must give back t. */
int main(void) {
  long long vs[9];
  int i;
  vs[0] = 0; vs[1] = 1; vs[2] = -1; vs[3] = 86399; vs[4] = 86400;
  vs[5] = 951782400; vs[6] = 1600000000; vs[7] = 2147483647;
  vs[8] = -86400;
  for (i = 0; i < 9; i++) {
    time_t t = (time_t)vs[i];
    struct tm *tm = gmtime(&t);
    if (tm == 0) return 1;
    if (mktime(tm) != t) { printf("fail %d\n", i); return 2; }
  }
  printf("ok\n");
  return 0;
}
