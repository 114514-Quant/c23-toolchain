// FEATURES: libc.inttypes.strtoimax
// MODE: run
// EXIT: 0
// C23 7.8.1.4: on overflow strtoimax returns INTMAX_MAX/INTMAX_MIN and sets
// errno to ERANGE.
#include <errno.h>
#include <inttypes.h>
#include <stdio.h>
int main(void) {
  char *e;
  intmax_t v;
  errno = 0;
  v = strtoimax("9223372036854775808", &e, 10);
  printf("%" PRIdMAX " %d\n", v, errno == ERANGE);
  errno = 0;
  v = strtoimax("-9223372036854775809", &e, 10);
  printf("%" PRIdMAX " %d\n", v, errno == ERANGE);
  errno = 0;
  v = strtoimax("99999999999999999999999", &e, 10);
  printf("%" PRIdMAX " %d\n", v, errno == ERANGE);
  errno = 0;
  v = strtoimax("123", &e, 10);
  printf("%" PRIdMAX " %d\n", v, errno == ERANGE);
  return 0;
}
