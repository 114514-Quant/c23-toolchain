// FEATURES: libc.time.gmtime libc.time.struct_tm
// MODE: run
#include <stdio.h>
#include <time.h>

/* Known UTC instants: 1970-01-02, 1970-01-01 23:59:59, 2000-02-29,
 * 2004-02-29, 2020-09-13 12:26:40, 2038-01-19 03:14:08, 2100-01-01. */
int main(void) {
  long long vs[7];
  int i;
  vs[0] = 86400;        /* 1970-01-02 */
  vs[1] = 86399;        /* 1970-01-01 23:59:59 */
  vs[2] = 951782400;    /* 2000-02-29 */
  vs[3] = 1078012800;   /* 2004-02-29 */
  vs[4] = 1600000000;   /* 2020-09-13 12:26:40 */
  vs[5] = 2147483648;   /* 2038-01-19 03:14:08 */
  vs[6] = 4102444800;   /* 2100-01-01 */
  for (i = 0; i < 7; i++) {
    time_t t = (time_t)vs[i];
    struct tm *tm = gmtime(&t);
    if (tm == 0) return 1;
    printf("%d %d %d %d %d %d %d %d\n", tm->tm_year, tm->tm_mon, tm->tm_mday,
           tm->tm_hour, tm->tm_min, tm->tm_sec, tm->tm_wday, tm->tm_yday);
  }
  return 0;
}
