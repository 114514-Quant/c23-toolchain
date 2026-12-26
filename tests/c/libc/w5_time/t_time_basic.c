// FEATURES: libc.time.time
// MODE: run
// EXIT: 0
#include <stdio.h>
#include <time.h>

/* C23 7.27.2.4: time() returns the calendar time and stores it through a
 * non-null argument. Consecutive calls never go backwards. */
int main(void) {
  time_t a, b, c;
  a = time(&b);
  if (a != b) return 1;
  c = time(0);
  if (c < a) return 2;
  /* sanity: well past 2000-01-01 (946684800) and below 2100-01-01 */
  if (a < (time_t)946684800 || a > (time_t)4102444800) return 3;
  printf("ok\n");
  return 0;
}
